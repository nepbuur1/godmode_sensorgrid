// by Marius Versteegen, 2026

#pragma once
#include <Arduino.h>
#include "esp_timer.h"
#include <crt_ISdCard.h>
#include <crt_SdCardFiles.h>

namespace crt
{
	// Orchestrates the use case "prove that the microSD card works":
	// runs the test sequence once at startup and reports the verdict.
	// Works on any ISdCard, so every board gets the same sequence and the measured speeds can be
	// compared. The test app of each board (libs/SdCard_<board>/tests) makes the card object.
	// It writes hello.txt in the root of the card and leaves it there; the two larger test
	// files are deleted again. Nothing else on the card is touched.
	class SdCardTest
	{
	private:
		static const size_t CHUNK_SIZE = 4096;
		static const size_t THROUGHPUT_CHUNK_COUNT = 64;             // 64 * 4kB = 256kB
		static const size_t THROUGHPUT_SIZE = CHUNK_SIZE * THROUGHPUT_CHUNK_COUNT;
		static const size_t BIG_CHUNK_COUNT = 1024;                  // 1024 * 4kB = 4MB
		static const size_t BIG_SIZE = CHUNK_SIZE * BIG_CHUNK_COUNT;
		static const size_t MAX_DIR_ENTRIES = 32;
		static const unsigned long LED_FLASH_INTERVAL_MS = 500;
		static const unsigned long START_DELAY_MS = 4000;            // time for the monitor to open the port

		static constexpr const char* SMALL_FILE = "/sdcard/hello.txt";
		static constexpr const char* LARGE_FILE = "/sdcard/speed.bin";
		static constexpr const char* BIG_FILE = "/sdcard/big4mb.bin";
		static constexpr const char* SMALL_FILE_CONTENTS = "Hello SD card! - written by crt::SdCardTest.";

		ISdCard& sdCard;
		bool allTestsPassed;
		bool testsCompleted;
		uint8_t* chunkBuffer;        // scratch buffer, heap allocated to keep it off the stack
		unsigned long lastLedToggleMs;
		bool ledOn;

	public:
		SdCardTest(ISdCard& sdCard) :
			sdCard(sdCard), allTestsPassed(false), testsCompleted(false),
			chunkBuffer(nullptr), lastLedToggleMs(0), ledOn(false)
		{
		}

		void init()
		{
			neopixelWrite(RGB_BUILTIN, 0, 0, 0);

			// The console is the USB port of the chip itself, and that port disappears and comes
			// back at every reset. Wait until the monitor has it open again; otherwise the first
			// lines (wiring diagnosis, mount) are lost, certainly after a reset with the button.
			delay(START_DELAY_MS);

			chunkBuffer = (uint8_t*)malloc(CHUNK_SIZE);
			if (chunkBuffer == nullptr)
			{
				ESP_LOGE("SdCardTest", "Could not allocate the %u byte scratch buffer", (unsigned)CHUNK_SIZE);
				finish(false);
				return;
			}
			for (size_t i = 0; i < CHUNK_SIZE; i++)
			{
				chunkBuffer[i] = (uint8_t)(i & 0xFF);
			}

			runAllTests();
		}

		void update()
		{
			// Green flashes: everything passed. Red flashes: something failed.
			unsigned long now = millis();
			if (now - lastLedToggleMs >= LED_FLASH_INTERVAL_MS)
			{
				lastLedToggleMs = now;
				ledOn = !ledOn;
				uint8_t brightness = ledOn ? 20 : 0;
				if (allTestsPassed)
				{
					neopixelWrite(RGB_BUILTIN, 0, brightness, 0);
				}
				else
				{
					neopixelWrite(RGB_BUILTIN, brightness, 0, 0);
				}
			}
		}

	private:
		void runAllTests()
		{
			ESP_LOGI("SdCardTest", "Driver: %s", sdCard.getDriverName());
			ESP_LOGI("SdCardTest", "--- 1/8 mounting the card ---");
			// Separates "the board is not electrically there" from "the card is not answering".
			sdCard.logWiringDiagnosis();
			if (!sdCard.mount())
			{
				finish(false);
				return;
			}
			ESP_LOGI("SdCardTest", "Mounted on %s", ISdCard::MOUNT_POINT);

			bool passed = true;
			passed = reportProperties() && passed;
			passed = testSmallFileRoundTrip() && passed;
			passed = testThroughput() && passed;
			bool bigWritten = testWriteBigFile();
			passed = bigWritten && passed;
			passed = testReadBigFile(bigWritten) && passed;
			passed = testRemoveBigFile(bigWritten) && passed;
			passed = listRootDirectory() && passed;

			ESP_LOGI("SdCardTest", "--- unmounting ---");
			sdCard.unmount();
			ESP_LOGI("SdCardTest", "Unmounted cleanly.");

			finish(passed);
		}

		bool reportProperties()
		{
			ESP_LOGI("SdCardTest", "--- 2/8 card properties ---");
			ISdCard::Properties properties = sdCard.getProperties();
			ESP_LOGI("SdCardTest", "Name        : %.8s", properties.name);
			ESP_LOGI("SdCardTest", "Type        : %s", properties.isHighCapacity ? "SDHC/SDXC" : "SDSC");
			ESP_LOGI("SdCardTest", "Capacity    : %llu MB", properties.capacityBytes / (1024ULL * 1024ULL));
			ESP_LOGI("SdCardTest", "Sector size : %u bytes", (unsigned)properties.sectorSizeBytes);
			ESP_LOGI("SdCardTest", "Bus speed   : %d kHz (in use)", properties.busFreqKhz);
			ESP_LOGI("SdCardTest", "Bus width   : %d bit", properties.busWidthBits);
			return (properties.capacityBytes > 0);
		}

		bool testSmallFileRoundTrip()
		{
			ESP_LOGI("SdCardTest", "--- 3/8 write, read back and verify a small file ---");
			size_t length = strlen(SMALL_FILE_CONTENTS);

			if (!SdCardFiles::writeFile(SMALL_FILE, (const uint8_t*)SMALL_FILE_CONTENTS, length))
			{
				return false;
			}
			ESP_LOGI("SdCardTest", "Wrote %u bytes to %s", (unsigned)length, SMALL_FILE);

			char readBuffer[128] = {};
			size_t bytesRead = SdCardFiles::readFile(SMALL_FILE, (uint8_t*)readBuffer, sizeof(readBuffer) - 1);
			if (bytesRead != length)
			{
				ESP_LOGE("SdCardTest", "Read back %u bytes, expected %u", (unsigned)bytesRead, (unsigned)length);
				return false;
			}
			if (strcmp(readBuffer, SMALL_FILE_CONTENTS) != 0)
			{
				ESP_LOGE("SdCardTest", "Contents differ! read: '%s'", readBuffer);
				return false;
			}
			ESP_LOGI("SdCardTest", "Read back and verified: '%s'", readBuffer);
			return true;
		}

		bool testThroughput()
		{
			ESP_LOGI("SdCardTest", "--- 4/8 throughput of a %u kB file ---", (unsigned)(THROUGHPUT_SIZE / 1024));

			int64_t startUs = esp_timer_get_time();
			bool written = SdCardFiles::writeFile(LARGE_FILE, chunkBuffer, CHUNK_SIZE, THROUGHPUT_CHUNK_COUNT);
			int64_t writeUs = esp_timer_get_time() - startUs;
			if (!written)
			{
				return false;
			}
			logThroughput("Write", THROUGHPUT_SIZE, writeUs);

			startUs = esp_timer_get_time();
			size_t bytesRead = SdCardFiles::readEntireFile(LARGE_FILE, chunkBuffer, CHUNK_SIZE);
			int64_t readUs = esp_timer_get_time() - startUs;
			if (bytesRead != THROUGHPUT_SIZE)
			{
				ESP_LOGE("SdCardTest", "Read back %u bytes, expected %u", (unsigned)bytesRead, (unsigned)THROUGHPUT_SIZE);
				return false;
			}
			logThroughput("Read ", THROUGHPUT_SIZE, readUs);

			SdCardFiles::removeFile(LARGE_FILE);   // don't leave a 256kB test file behind
			return true;
		}

		// Times writing a 4MB file, from fopen up to and including the flushing fclose.
		bool testWriteBigFile()
		{
			ESP_LOGI("SdCardTest", "--- 5/8 write a %u MB file ---", (unsigned)(BIG_SIZE / (1024 * 1024)));
			SdCardFiles::removeFile(BIG_FILE);   // a leftover from an aborted run would turn this into an overwrite

			int64_t startUs = esp_timer_get_time();
			bool written = SdCardFiles::writeFile(BIG_FILE, chunkBuffer, CHUNK_SIZE, BIG_CHUNK_COUNT);
			int64_t writeUs = esp_timer_get_time() - startUs;
			if (!written)
			{
				SdCardFiles::removeFile(BIG_FILE);   // don't leave a partial file behind
				return false;
			}
			logThroughput("Write", BIG_SIZE, writeUs);
			return true;
		}

		// Times reading the 4MB file back, from fopen up to and including fclose.
		bool testReadBigFile(bool bigWritten)
		{
			ESP_LOGI("SdCardTest", "--- 6/8 read the %u MB file ---", (unsigned)(BIG_SIZE / (1024 * 1024)));
			if (!bigWritten)
			{
				ESP_LOGE("SdCardTest", "Skipped: the file was not written.");
				return false;
			}

			int64_t startUs = esp_timer_get_time();
			size_t bytesRead = SdCardFiles::readEntireFile(BIG_FILE, chunkBuffer, CHUNK_SIZE);
			int64_t readUs = esp_timer_get_time() - startUs;
			if (bytesRead != BIG_SIZE)
			{
				ESP_LOGE("SdCardTest", "Read back %u bytes, expected %u", (unsigned)bytesRead, (unsigned)BIG_SIZE);
				return false;
			}
			logThroughput("Read ", BIG_SIZE, readUs);
			return true;
		}

		// Times deleting the 4MB file. FAT only frees the clusters in its table and marks the
		// directory entry as deleted; the data sectors themselves are not overwritten.
		bool testRemoveBigFile(bool bigWritten)
		{
			ESP_LOGI("SdCardTest", "--- 7/8 delete the %u MB file ---", (unsigned)(BIG_SIZE / (1024 * 1024)));
			if (!bigWritten)
			{
				ESP_LOGE("SdCardTest", "Skipped: the file was not written.");
				return false;
			}

			int64_t startUs = esp_timer_get_time();
			bool removed = SdCardFiles::removeFile(BIG_FILE);
			int64_t removeUs = esp_timer_get_time() - startUs;
			if (!removed || SdCardFiles::fileExists(BIG_FILE))
			{
				ESP_LOGE("SdCardTest", "Could not delete %s", BIG_FILE);
				return false;
			}
			ESP_LOGI("SdCardTest", "Delete: %u kB in %lld us (%lld ms)",
				(unsigned)(BIG_SIZE / 1024), removeUs, removeUs / 1000);
			return true;
		}

		bool listRootDirectory()
		{
			ESP_LOGI("SdCardTest", "--- 8/8 contents of the root directory ---");

			// On the heap: MAX_DIR_ENTRIES entries outgrow the 3584 byte main task stack.
			SdCardFiles::DirEntry* entries = (SdCardFiles::DirEntry*)malloc(MAX_DIR_ENTRIES * sizeof(SdCardFiles::DirEntry));
			if (entries == nullptr)
			{
				ESP_LOGE("SdCardTest", "Could not allocate room for %u directory entries", (unsigned)MAX_DIR_ENTRIES);
				return false;
			}

			size_t count = SdCardFiles::readRootDirectory(entries, MAX_DIR_ENTRIES);
			for (size_t i = 0; i < count; i++)
			{
				if (entries[i].isDirectory)
				{
					ESP_LOGI("SdCardTest", "  [DIR ] %s", entries[i].name);
				}
				else
				{
					ESP_LOGI("SdCardTest", "  [FILE] %-32s %u bytes", entries[i].name, (unsigned)entries[i].sizeBytes);
				}
			}
			ESP_LOGI("SdCardTest", "%u entries.", (unsigned)count);

			free(entries);
			return true;
		}

		void logThroughput(const char* label, size_t bytes, int64_t elapsedUs)
		{
			if (elapsedUs <= 0)
			{
				return;
			}
			// kB/s = bytes / 1024 / (us / 1e6)
			unsigned kbPerSecond = (unsigned)(((uint64_t)bytes * 1000000ULL) / ((uint64_t)elapsedUs * 1024ULL));
			ESP_LOGI("SdCardTest", "%s: %u kB in %lld ms -> %u kB/s",
				label, (unsigned)(bytes / 1024), elapsedUs / 1000, kbPerSecond);
		}

		void finish(bool passed)
		{
			allTestsPassed = passed;
			testsCompleted = true;
			if (passed)
			{
				ESP_LOGI("SdCardTest", "=== ALL TESTS PASSED (LED flashes green) ===");
			}
			else
			{
				ESP_LOGE("SdCardTest", "=== TESTS FAILED (LED flashes red) ===");
			}
		}
	};
}
