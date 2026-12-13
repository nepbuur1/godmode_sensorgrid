// by Marius Versteegen, 2026

#pragma once
#include <Arduino.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include <crt_ISdCard.h>
#include <crt_SdCardFiles.h>

namespace crt
{
	// Orchestrates the use case "prove that the whole card can be written and read back":
	//   phase 1  fills the card with files of a fixed size (40 MB in the test apps), each with its
	//            own name and its own contents, and logs after every file how much is on the card;
	//   phase 2  reads every file back and compares it with what was written;
	//   phase 3  deletes the files again (only when everything was the same) and writes the
	//            outcome to filltest_result.txt in the root of the card.
	// Works on any ISdCard. It takes long: the whole card is written once and read once.
	//
	// What it touches on the card: its own folder "filltest" (files left there by an earlier run
	// are deleted at the start) and filltest_result.txt. Nothing else is read, changed or deleted,
	// but the card does get full for the duration of the test.
	//
	// The contents of a file are pseudo-random numbers that follow from the number of the run and
	// the number of the file, so phase 2 can make them again without keeping anything in memory.
	// The run number is new at every start and is part of the file names: data left on the card
	// by an earlier run can therefore never pass for data of this run.
	class SdCardFillTest
	{
	private:
		enum class Phase : uint8_t { NotStarted, Writing, Verifying, Finishing, Done };

		static const size_t CHUNK_SIZE = 64 * 1024;                  // per write() / read(); a multiple of 8
		static const uint64_t FREE_MARGIN_BYTES = 2ULL * 1024 * 1024;  // left free: the folder grows, and the result file
		static const size_t MAX_LISTED_BAD_FILES = 10;
		static const unsigned long LED_FLASH_INTERVAL_MS = 500;
		static const unsigned long VERDICT_REPEAT_MS = 30000;
		static const unsigned long START_DELAY_MS = 4000;            // time for the monitor to open the port

		static constexpr const char* FOLDER = "/sdcard/filltest";
		static constexpr const char* RESULT_FILE = "/sdcard/filltest_result.txt";
		static constexpr const char* TAG = "SdCardFillTest";

		struct BadFile
		{
			uint32_t fileNumber;
			uint64_t firstDifferenceOffset;   // in bytes from the start of the file
			uint64_t differingWords;          // words of 8 bytes that differ
		};

		ISdCard& sdCard;
		const uint64_t fileSizeBytes;
		const uint64_t limitBytes;        // 0: fill the whole card; otherwise write no more than this

		Phase phase;
		bool passed;
		uint8_t* chunkBuffer;
		uint32_t runNumber;

		// phase 1
		uint32_t filesWritten;            // complete files on the card
		uint64_t lastFileSizeBytes;       // the last file is as large as what was left
		uint64_t bytesWritten;
		uint64_t freeAtStartBytes;
		uint64_t targetBytes;             // what this run sets out to write
		uint64_t totalBytes;
		int64_t writeStartUs;
		int64_t writeElapsedUs;
		bool writeError;

		// phase 2
		uint32_t filesVerified;
		uint32_t filesWithDifferences;
		uint32_t filesUnreadable;
		uint64_t bytesVerified;
		int64_t verifyStartUs;
		int64_t verifyElapsedUs;
		BadFile badFiles[MAX_LISTED_BAD_FILES];
		size_t badFileCount;

		unsigned long lastLedToggleMs;
		unsigned long lastVerdictMs;
		bool ledOn;

	public:
		// limitBytes: 0 fills the whole card. Another value stops phase 1 after that many bytes; the
		// rest of the test is the same. For a quick check of the test itself, or of part of a card.
		SdCardFillTest(ISdCard& sdCard, uint64_t fileSizeBytes, uint64_t limitBytes = 0) :
			sdCard(sdCard), fileSizeBytes(fileSizeBytes - (fileSizeBytes % CHUNK_SIZE)), limitBytes(limitBytes),
			phase(Phase::NotStarted), passed(false), chunkBuffer(nullptr), runNumber(0),
			filesWritten(0), lastFileSizeBytes(0), bytesWritten(0), freeAtStartBytes(0), targetBytes(0), totalBytes(0),
			writeStartUs(0), writeElapsedUs(0), writeError(false),
			filesVerified(0), filesWithDifferences(0), filesUnreadable(0), bytesVerified(0),
			verifyStartUs(0), verifyElapsedUs(0), badFileCount(0),
			lastLedToggleMs(0), lastVerdictMs(0), ledOn(false)
		{
		}

		void init()
		{
			neopixelWrite(RGB_BUILTIN, 0, 0, 0);
			delay(START_DELAY_MS);   // see SdCardTest::init

			ESP_LOGI(TAG, "Driver: %s", sdCard.getDriverName());
			ESP_LOGI(TAG, "File size: %llu MB. Folder on the card: %s", fileSizeBytes / (1024ULL * 1024ULL), FOLDER);

			// DMA capable, so the driver can hand the buffer to the card without copying.
			chunkBuffer = (uint8_t*)heap_caps_malloc(CHUNK_SIZE, MALLOC_CAP_DMA);
			if (chunkBuffer == nullptr || fileSizeBytes == 0)
			{
				ESP_LOGE(TAG, "Could not allocate the %u byte buffer, or the file size is 0", (unsigned)CHUNK_SIZE);
				finishWithoutCard();
				return;
			}

			sdCard.logWiringDiagnosis();
			if (!sdCard.mount())
			{
				finishWithoutCard();
				return;
			}
			ISdCard::Properties properties = sdCard.getProperties();
			ESP_LOGI(TAG, "Card %.8s, %llu MB, %d kHz, %d bit", properties.name,
				properties.capacityBytes / (1024ULL * 1024ULL), properties.busFreqKhz, properties.busWidthBits);

			mkdir(FOLDER, 0775);   // fails when it is there already: fine
			size_t leftovers = removeTestFiles();
			if (leftovers > 0)
			{
				ESP_LOGW(TAG, "Deleted %u test files that an earlier run left in %s", (unsigned)leftovers, FOLDER);
			}

			uint64_t freeBytes = 0;
			if (esp_vfs_fat_info(ISdCard::MOUNT_POINT, &totalBytes, &freeBytes) != ESP_OK)
			{
				ESP_LOGE(TAG, "Could not read the free space of the card");
				sdCard.unmount();
				finishWithoutCard();
				return;
			}
			freeAtStartBytes = freeBytes;
			targetBytes = (freeBytes > FREE_MARGIN_BYTES) ? (freeBytes - FREE_MARGIN_BYTES) : 0;
			if (limitBytes > 0 && limitBytes < targetBytes)
			{
				targetBytes = limitBytes;
			}
			targetBytes -= (targetBytes % CHUNK_SIZE);
			runNumber = esp_random();
			ESP_LOGI(TAG, "Filesystem: %llu MB, of which %llu MB free. Run number %08X.",
				totalBytes / (1024ULL * 1024ULL), freeBytes / (1024ULL * 1024ULL), (unsigned)runNumber);
			if (targetBytes == 0)
			{
				ESP_LOGE(TAG, "There is no room on the card for a test file.");
			}
			if (limitBytes > 0)
			{
				ESP_LOGW(TAG, "Limited run: at most %llu MB is written, not the whole card.", limitBytes / (1024ULL * 1024ULL));
			}
			ESP_LOGI(TAG, "=== phase 1 of 2: writing %llu MB in files of %llu MB (LED blue) ===",
				targetBytes / (1024ULL * 1024ULL), fileSizeBytes / (1024ULL * 1024ULL));

			neopixelWrite(RGB_BUILTIN, 0, 0, 20);
			writeStartUs = esp_timer_get_time();
			phase = Phase::Writing;
		}

		// One file per call while the test runs, so the test can be followed file by file.
		void update()
		{
			switch (phase)
			{
			case Phase::Writing:
				writeNextFile();
				break;
			case Phase::Verifying:
				verifyNextFile();
				break;
			case Phase::Finishing:
				finish();
				break;
			case Phase::Done:
				showVerdict();
				break;
			default:
				break;
			}
		}

	private:
		// ---------- the contents of a file ----------

		// The start value of the number generator of one file.
		static uint64_t seedOf(uint32_t runNumber, uint32_t fileNumber)
		{
			uint64_t z = (((uint64_t)runNumber) << 32) | fileNumber;   // splitmix64, to spread the bits
			z += 0x9E3779B97F4A7C15ULL;
			z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
			z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
			z ^= (z >> 31);
			return (z == 0) ? 0x9E3779B97F4A7C15ULL : z;               // xorshift must not start at 0
		}

		static inline uint64_t nextWord(uint64_t& state)
		{
			state ^= state << 13;   // xorshift64: period 2^64 - 1
			state ^= state >> 7;
			state ^= state << 17;
			return state;
		}

		void pathOf(uint32_t fileNumber, char* path, size_t pathLength) const
		{
			snprintf(path, pathLength, "%s/fill_%08X_%04u.bin", FOLDER, (unsigned)runNumber, (unsigned)fileNumber);
		}

		uint64_t sizeOf(uint32_t fileNumber) const
		{
			return (fileNumber == filesWritten) ? lastFileSizeBytes : fileSizeBytes;
		}

		// ---------- phase 1 ----------

		void writeNextFile()
		{
			uint64_t total = 0;
			uint64_t freeBytes = 0;
			if (esp_vfs_fat_info(ISdCard::MOUNT_POINT, &total, &freeBytes) != ESP_OK)
			{
				ESP_LOGE(TAG, "Could not read the free space of the card");
				writeError = true;
				startVerifying();
				return;
			}

			// What may still be written: what the card has left (minus the margin), and no more than
			// what is left of the target of this run.
			uint64_t room = (freeBytes > FREE_MARGIN_BYTES) ? (freeBytes - FREE_MARGIN_BYTES) : 0;
			uint64_t leftOfTarget = (targetBytes > bytesWritten) ? (targetBytes - bytesWritten) : 0;
			if (leftOfTarget < room)
			{
				room = leftOfTarget;
			}

			// The last file takes what is left, so that the whole card gets written.
			uint64_t size = fileSizeBytes;
			bool isLastFile = false;
			if (room <= fileSizeBytes)
			{
				isLastFile = true;
				size = room - (room % CHUNK_SIZE);
				if (size == 0)
				{
					startVerifying();
					return;
				}
			}

			uint32_t fileNumber = filesWritten + 1;
			char path[64];
			pathOf(fileNumber, path, sizeof(path));

			int64_t startUs = esp_timer_get_time();
			if (!writeFile(path, fileNumber, size))
			{
				unlink(path);   // a half file is not part of the test
				writeError = true;
				startVerifying();
				return;
			}
			int64_t elapsedUs = esp_timer_get_time() - startUs;

			filesWritten = fileNumber;
			lastFileSizeBytes = size;
			bytesWritten += size;
			writeElapsedUs = esp_timer_get_time() - writeStartUs;

			char elapsedText[24];
			char remainingText[24];
			formatDuration(writeElapsedUs, elapsedText, sizeof(elapsedText));
			uint64_t stillToWrite = (targetBytes > bytesWritten) ? (targetBytes - bytesWritten) : 0;
			formatDuration((int64_t)((double)writeElapsedUs * (double)stillToWrite / (double)bytesWritten), remainingText, sizeof(remainingText));
			ESP_LOGI(TAG, "Written OK: file %u (%s), %llu MB at %u kB/s. Total written: %llu MB of %llu MB (%u%%), busy %s, about %s to go.",
				(unsigned)fileNumber, path + strlen(FOLDER) + 1, size / (1024ULL * 1024ULL), kbPerSecond(size, elapsedUs),
				bytesWritten / (1024ULL * 1024ULL), targetBytes / (1024ULL * 1024ULL),
				(unsigned)(bytesWritten * 100ULL / targetBytes), elapsedText, remainingText);

			if (isLastFile)
			{
				startVerifying();
			}
		}

		bool writeFile(const char* path, uint32_t fileNumber, uint64_t size)
		{
			int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0664);
			if (fd < 0)
			{
				ESP_LOGE(TAG, "Could not create %s (errno %d: %s)", path, errno, strerror(errno));
				return false;
			}
			uint64_t state = seedOf(runNumber, fileNumber);
			uint64_t* words = (uint64_t*)chunkBuffer;
			bool succeeded = true;
			for (uint64_t offset = 0; offset < size && succeeded; offset += CHUNK_SIZE)
			{
				for (size_t i = 0; i < CHUNK_SIZE / sizeof(uint64_t); i++)
				{
					words[i] = nextWord(state);
				}
				size_t done = 0;
				while (done < CHUNK_SIZE)
				{
					ssize_t count = write(fd, chunkBuffer + done, CHUNK_SIZE - done);
					if (count <= 0)
					{
						ESP_LOGE(TAG, "Writing %s failed at byte %llu (errno %d: %s)", path, offset + done, errno, strerror(errno));
						succeeded = false;
						break;
					}
					done += (size_t)count;
				}
				giveOtherTasksTime(offset);
			}
			// close() writes the last data and the directory entry: only then is the file there.
			if (close(fd) != 0)
			{
				ESP_LOGE(TAG, "Closing %s failed (errno %d: %s)", path, errno, strerror(errno));
				succeeded = false;
			}
			return succeeded;
		}

		void startVerifying()
		{
			writeElapsedUs = esp_timer_get_time() - writeStartUs;
			char elapsedText[24];
			formatDuration(writeElapsedUs, elapsedText, sizeof(elapsedText));
			if (writeError)
			{
				ESP_LOGE(TAG, "Phase 1 stopped on an error after %u files. The files that are complete are still verified.", (unsigned)filesWritten);
			}
			ESP_LOGI(TAG, "Phase 1 done: %u files, %llu MB in %s (%u kB/s on average).", (unsigned)filesWritten,
				bytesWritten / (1024ULL * 1024ULL), elapsedText, kbPerSecond(bytesWritten, writeElapsedUs));
			ESP_LOGI(TAG, "=== phase 2 of 2: reading every file back and comparing (LED yellow) ===");
			neopixelWrite(RGB_BUILTIN, 14, 10, 0);
			verifyStartUs = esp_timer_get_time();
			phase = (filesWritten > 0) ? Phase::Verifying : Phase::Finishing;
		}

		// ---------- phase 2 ----------

		void verifyNextFile()
		{
			uint32_t fileNumber = filesVerified + filesWithDifferences + filesUnreadable + 1;
			if (fileNumber > filesWritten)
			{
				verifyElapsedUs = esp_timer_get_time() - verifyStartUs;
				phase = Phase::Finishing;
				return;
			}
			char path[64];
			pathOf(fileNumber, path, sizeof(path));
			uint64_t size = sizeOf(fileNumber);

			int64_t startUs = esp_timer_get_time();
			uint64_t firstDifferenceOffset = 0;
			uint64_t differingWords = 0;
			bool readable = verifyFile(path, fileNumber, size, firstDifferenceOffset, differingWords);
			int64_t elapsedUs = esp_timer_get_time() - startUs;
			bytesVerified += size;
			verifyElapsedUs = esp_timer_get_time() - verifyStartUs;

			if (!readable)
			{
				filesUnreadable++;
				rememberBadFile(fileNumber, 0, 0);
			}
			else if (differingWords > 0)
			{
				filesWithDifferences++;
				rememberBadFile(fileNumber, firstDifferenceOffset, differingWords);
				ESP_LOGE(TAG, "DIFFERENT: file %u (%s): %llu of %llu words of 8 bytes differ, the first at byte %llu.",
					(unsigned)fileNumber, path + strlen(FOLDER) + 1, differingWords, size / 8, firstDifferenceOffset);
			}
			else
			{
				filesVerified++;
				char elapsedText[24];
				formatDuration(verifyElapsedUs, elapsedText, sizeof(elapsedText));
				ESP_LOGI(TAG, "Read back OK: file %u (%s), %llu MB at %u kB/s. Total compared: %llu MB of %llu MB (%u%%), busy %s.",
					(unsigned)fileNumber, path + strlen(FOLDER) + 1, size / (1024ULL * 1024ULL), kbPerSecond(size, elapsedUs),
					bytesVerified / (1024ULL * 1024ULL), bytesWritten / (1024ULL * 1024ULL),
					(unsigned)(bytesVerified * 100ULL / bytesWritten), elapsedText);
			}
		}

		// False when the file could not be read at its full length. Differences are counted, not
		// stopped at: how many there are, and where the first one is, says something about the cause.
		bool verifyFile(const char* path, uint32_t fileNumber, uint64_t size, uint64_t& firstDifferenceOffset, uint64_t& differingWords)
		{
			struct stat fileStat;
			if (stat(path, &fileStat) != 0)
			{
				ESP_LOGE(TAG, "UNREADABLE: file %u (%s) is not on the card any more.", (unsigned)fileNumber, path);
				return false;
			}
			if ((uint64_t)fileStat.st_size != size)
			{
				ESP_LOGE(TAG, "UNREADABLE: file %u (%s) is %llu bytes, written were %llu.", (unsigned)fileNumber, path,
					(uint64_t)fileStat.st_size, size);
				return false;
			}
			int fd = open(path, O_RDONLY);
			if (fd < 0)
			{
				ESP_LOGE(TAG, "UNREADABLE: could not open %s (errno %d: %s)", path, errno, strerror(errno));
				return false;
			}
			uint64_t state = seedOf(runNumber, fileNumber);
			const uint64_t* words = (const uint64_t*)chunkBuffer;
			bool readable = true;
			for (uint64_t offset = 0; offset < size; offset += CHUNK_SIZE)
			{
				size_t count = SdCardFiles::readFully(fd, chunkBuffer, CHUNK_SIZE);
				if (count != CHUNK_SIZE)
				{
					ESP_LOGE(TAG, "UNREADABLE: reading %s stopped at byte %llu (errno %d: %s)", path, offset + count, errno, strerror(errno));
					readable = false;
					break;
				}
				for (size_t i = 0; i < CHUNK_SIZE / sizeof(uint64_t); i++)
				{
					if (words[i] != nextWord(state))
					{
						if (differingWords == 0)
						{
							firstDifferenceOffset = offset + i * sizeof(uint64_t);
						}
						differingWords++;
					}
				}
				giveOtherTasksTime(offset);
			}
			close(fd);
			return readable;
		}

		void rememberBadFile(uint32_t fileNumber, uint64_t firstDifferenceOffset, uint64_t differingWords)
		{
			if (badFileCount < MAX_LISTED_BAD_FILES)
			{
				badFiles[badFileCount].fileNumber = fileNumber;
				badFiles[badFileCount].firstDifferenceOffset = firstDifferenceOffset;
				badFiles[badFileCount].differingWords = differingWords;
				badFileCount++;
			}
		}

		// ---------- the end ----------

		void finish()
		{
			passed = !writeError && filesWritten > 0 && filesVerified == filesWritten;

			char writeText[24];
			char verifyText[24];
			formatDuration(writeElapsedUs, writeText, sizeof(writeText));
			formatDuration(verifyElapsedUs, verifyText, sizeof(verifyText));
			ESP_LOGI(TAG, "Phase 2 done: %u files the same, %u different, %u unreadable; %llu MB in %s (%u kB/s on average).",
				(unsigned)filesVerified, (unsigned)filesWithDifferences, (unsigned)filesUnreadable,
				bytesVerified / (1024ULL * 1024ULL), verifyText, kbPerSecond(bytesVerified, verifyElapsedUs));

			if (passed)
			{
				ESP_LOGI(TAG, "Deleting the test files (LED white) ...");
				neopixelWrite(RGB_BUILTIN, 8, 8, 8);
				size_t removed = removeTestFiles();
				rmdir(FOLDER);
				ESP_LOGI(TAG, "%u test files deleted; the card is as it was, plus %s.", (unsigned)removed, RESULT_FILE);
			}
			else
			{
				ESP_LOGW(TAG, "The test files are left in %s, to look at them on a pc. They take up the card until", FOLDER);
				ESP_LOGW(TAG, "that folder is deleted (by hand, or by the next run of this test).");
			}

			writeResultFile(writeText, verifyText);
			sdCard.unmount();
			ESP_LOGI(TAG, "Unmounted.");
			phase = Phase::Done;
			lastVerdictMs = millis() - VERDICT_REPEAT_MS;   // log the verdict at once
		}

		// The outcome on the card itself, for when nobody was watching the monitor.
		void writeResultFile(const char* writeText, const char* verifyText)
		{
			FILE* file = fopen(RESULT_FILE, "w");
			if (file == nullptr)
			{
				ESP_LOGW(TAG, "Could not write %s", RESULT_FILE);
				return;
			}
			ISdCard::Properties properties = sdCard.getProperties();
			fprintf(file, "SdCardFillTest: %s\r\n", passed ? "PASSED" : "FAILED");
			fprintf(file, "Driver: %s\r\n", sdCard.getDriverName());
			fprintf(file, "Card: %.8s, %llu MB, %d kHz, %d bit\r\n", properties.name,
				properties.capacityBytes / (1024ULL * 1024ULL), properties.busFreqKhz, properties.busWidthBits);
			fprintf(file, "Filesystem: %llu MB, free at the start: %llu MB\r\n",
				totalBytes / (1024ULL * 1024ULL), freeAtStartBytes / (1024ULL * 1024ULL));
			fprintf(file, "Run number: %08X, file size: %llu MB, to write: %llu MB%s\r\n", (unsigned)runNumber,
				fileSizeBytes / (1024ULL * 1024ULL), targetBytes / (1024ULL * 1024ULL),
				(limitBytes > 0) ? " (limited run, not the whole card)" : " (the whole card)");
			fprintf(file, "Written: %u files, %llu MB in %s (%u kB/s)%s\r\n", (unsigned)filesWritten,
				bytesWritten / (1024ULL * 1024ULL), writeText, kbPerSecond(bytesWritten, writeElapsedUs),
				writeError ? ", stopped on a write error" : "");
			fprintf(file, "Read back: %u the same, %u different, %u unreadable; %llu MB in %s (%u kB/s)\r\n",
				(unsigned)filesVerified, (unsigned)filesWithDifferences, (unsigned)filesUnreadable,
				bytesVerified / (1024ULL * 1024ULL), verifyText, kbPerSecond(bytesVerified, verifyElapsedUs));
			for (size_t i = 0; i < badFileCount; i++)
			{
				fprintf(file, "Bad file %u: %llu words of 8 bytes differ, the first at byte %llu (0 and 0: unreadable)\r\n",
					(unsigned)badFiles[i].fileNumber, badFiles[i].differingWords, badFiles[i].firstDifferenceOffset);
			}
			fclose(file);
		}

		void finishWithoutCard()
		{
			passed = false;
			phase = Phase::Done;
			lastVerdictMs = millis() - VERDICT_REPEAT_MS;
		}

		// Flashes the LED (green: passed, red: failed) and repeats the verdict in the log, so that a
		// monitor that is opened after an hour and a half still shows it.
		void showVerdict()
		{
			unsigned long now = millis();
			if (now - lastLedToggleMs >= LED_FLASH_INTERVAL_MS)
			{
				lastLedToggleMs = now;
				ledOn = !ledOn;
				uint8_t brightness = ledOn ? 20 : 0;
				neopixelWrite(RGB_BUILTIN, passed ? 0 : brightness, passed ? brightness : 0, 0);
			}
			if (now - lastVerdictMs >= VERDICT_REPEAT_MS)
			{
				lastVerdictMs = now;
				if (passed)
				{
					ESP_LOGI(TAG, "=== FILL TEST PASSED: %u files, %llu MB written and read back the same (LED flashes green) ===",
						(unsigned)filesWritten, bytesWritten / (1024ULL * 1024ULL));
				}
				else
				{
					ESP_LOGE(TAG, "=== FILL TEST FAILED: %u files written (%llu MB)%s; %u the same, %u different, %u unreadable (LED flashes red) ===",
						(unsigned)filesWritten, bytesWritten / (1024ULL * 1024ULL), writeError ? ", stopped on a write error" : "",
						(unsigned)filesVerified, (unsigned)filesWithDifferences, (unsigned)filesUnreadable);
					for (size_t i = 0; i < badFileCount; i++)
					{
						ESP_LOGE(TAG, "  bad file %u: %llu words differ, the first at byte %llu", (unsigned)badFiles[i].fileNumber,
							badFiles[i].differingWords, badFiles[i].firstDifferenceOffset);
					}
				}
			}
		}

		// ---------- helpers ----------

		// Deletes the files of this test (of any run) from its folder. Returns how many.
		size_t removeTestFiles()
		{
			DIR* directory = opendir(FOLDER);
			if (directory == nullptr)
			{
				return 0;
			}
			size_t removed = 0;
			struct dirent* entry = nullptr;
			while ((entry = readdir(directory)) != nullptr)
			{
				size_t length = strlen(entry->d_name);
				if (length > 9 && strncasecmp(entry->d_name, "fill_", 5) == 0 && strcasecmp(entry->d_name + length - 4, ".bin") == 0)
				{
					char path[320];
					snprintf(path, sizeof(path), "%s/%s", FOLDER, entry->d_name);
					if (unlink(path) == 0)
					{
						removed++;
					}
				}
			}
			closedir(directory);
			return removed;
		}

		// A file takes seconds; let the idle task run now and then, so that the watchdog stays quiet.
		static void giveOtherTasksTime(uint64_t offset)
		{
			if ((offset % (8ULL * 1024 * 1024)) == 0)
			{
				vTaskDelay(1);
			}
		}

		static unsigned kbPerSecond(uint64_t bytes, int64_t elapsedUs)
		{
			if (elapsedUs <= 0)
			{
				return 0;
			}
			return (unsigned)((bytes * 1000000ULL) / ((uint64_t)elapsedUs * 1024ULL));
		}

		static void formatDuration(int64_t durationUs, char* text, size_t textLength)
		{
			uint64_t seconds = (durationUs > 0) ? (uint64_t)(durationUs / 1000000) : 0;
			snprintf(text, textLength, "%u:%02u:%02u", (unsigned)(seconds / 3600), (unsigned)((seconds / 60) % 60), (unsigned)(seconds % 60));
		}
	};
}
