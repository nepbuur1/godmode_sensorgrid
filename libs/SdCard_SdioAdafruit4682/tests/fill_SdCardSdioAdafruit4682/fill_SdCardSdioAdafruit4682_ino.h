// by Marius Versteegen, 2026
// Fill test for the microSD card on the Adafruit 4682 breakout (3V only), over SDIO.
// Runs the shared fill test (libs/SdCard/tests/crt_SdCardFillTest.h): fills the card with files
// of 40 MB, each with its own name and contents, then reads them all back and compares them.
// It takes long (a 16 GB card: roughly an hour and a half); the log tells after every file
// how far it is. LED: blue = writing, yellow = reading back, then flashing green (passed) or
// red (failed). The outcome is also written to filltest_result.txt on the card.
// Build: build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM5 fill

#pragma once
#include <Arduino.h>
#include <crt_SdCardSdioAdafruit4682.h>
#include <crt_SdCardFillTest.h>

// Wiring of the board, see libs/SdCard_SdioAdafruit4682/doc/SdCard_SdioAdafruit4682.md.
// The same pins as the other test app of this board (hello_SdCardSdioAdafruit4682_ino.h).
static const crt::SdCardSdioAdafruit4682::Pins SD_PINS = {
	GPIO_NUM_12,   // clk : CLK
	GPIO_NUM_11,   // cmd : CMD
	GPIO_NUM_13,   // d0  : D0
	GPIO_NUM_14,   // d1  : D1
	GPIO_NUM_9,    // d2  : DAT2
	GPIO_NUM_10,   // d3  : D3
	GPIO_NUM_8,    // det : DET (GPIO_NUM_NC when not connected)
};
static const int SD_BUS_WIDTH_BITS = 4;
static const int SD_FREQ_KHZ = SDMMC_FREQ_HIGHSPEED;

// The size of every file but the last; the last one takes what is left on the card.
static const uint64_t FILL_FILE_SIZE_BYTES = 40ULL * 1024 * 1024;

// 0: fill the whole card (the real test). Another value writes no more than that many bytes,
// for a quick check: 100ULL * 1024 * 1024 gives three files and takes about a minute.
static const uint64_t FILL_LIMIT_BYTES = 0;

namespace crt
{
	SdCardSdioAdafruit4682 sdCard(SD_PINS, SD_BUS_WIDTH_BITS, SD_FREQ_KHZ);
	SdCardFillTest sdCardFillTest(sdCard, FILL_FILE_SIZE_BYTES, FILL_LIMIT_BYTES);
}

void setup()
{
	ESP_LOGI("main", "=== FILL TEST SdCardSdioAdafruit4682 ===");
	crt::sdCardFillTest.init();
}

void loop()
{
	crt::sdCardFillTest.update();
}
