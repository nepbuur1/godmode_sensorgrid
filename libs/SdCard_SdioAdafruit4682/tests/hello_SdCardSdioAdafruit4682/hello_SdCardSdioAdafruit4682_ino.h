// by Marius Versteegen, 2026
// Test app for the microSD card on the Adafruit 4682 breakout (3V only), over SDIO.
// Runs the shared test sequence (libs/SdCard/tests/crt_SdCardTest.h) once and reports the
// verdict on the serial monitor and the RGB LED (green flashes: passed, red: failed).
// Build: build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM5

#pragma once
#include <Arduino.h>
#include <crt_SdCardSdioAdafruit4682.h>
#include <crt_SdCardTest.h>

// Wiring of the board, see libs/SdCard_SdioAdafruit4682/doc/SdCard_SdioAdafruit4682.md.
// The board is fed from the 3V3 pin of the devkit. NEVER from 5V: that destroys the card.
// Six neighbouring pins of the left header of the ESP32-S3-DevKitC-1 (GPIO9..14) plus GPIO8.
// CLK, CMD, D0 and D3 are where SCK, MOSI, MISO and CS of the 74LVC125A module were, so
// those four signal wires can stay when the boards are swapped.
static const crt::SdCardSdioAdafruit4682::Pins SD_PINS = {
	GPIO_NUM_12,   // clk : CLK
	GPIO_NUM_11,   // cmd : CMD
	GPIO_NUM_13,   // d0  : D0
	GPIO_NUM_14,   // d1  : D1
	GPIO_NUM_9,    // d2  : DAT2
	GPIO_NUM_10,   // d3  : D3
	GPIO_NUM_8,    // det : DET (GPIO_NUM_NC when not connected)
};

// 4 data lines. Use 1 when only CLK, CMD and D0 are connected (then d1, d2, d3 = GPIO_NUM_NC).
static const int SD_BUS_WIDTH_BITS = 4;

// 40 MHz (high-speed mode). When the card does not get through the initialisation at that
// speed, the driver mounts at 20 MHz instead and says so in the log.
static const int SD_FREQ_KHZ = SDMMC_FREQ_HIGHSPEED;

namespace crt
{
	SdCardSdioAdafruit4682 sdCard(SD_PINS, SD_BUS_WIDTH_BITS, SD_FREQ_KHZ);
	SdCardTest sdCardTest(sdCard);
}

void setup()
{
	ESP_LOGI("main", "=== HELLO SdCardSdioAdafruit4682 ===");
	crt::sdCardTest.init();
}

void loop()
{
	crt::sdCardTest.update();
}
