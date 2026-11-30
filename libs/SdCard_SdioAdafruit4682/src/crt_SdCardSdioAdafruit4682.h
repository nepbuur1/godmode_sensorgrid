// by Marius Versteegen, 2026

#pragma once
#include <Arduino.h>
#include "driver/sdmmc_host.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "sd_protocol_defs.h"
#include <crt_ISdCard.h>
#include <crt_SdCardFat.h>

namespace crt
{
	// The microSD card on the Adafruit "Micro SD SPI or SDIO Card Breakout Board - 3V ONLY!"
	// (product 4682), used over SDIO: the SD bus with a command line and 1 or 4 data lines, driven
	// by the SDMMC peripheral of the ESP32-S3. (ESP-IDF calls this bus "SDMMC"; Adafruit "SDIO".)
	// The board is a bare card socket with pull-ups: no regulator and no level shifter. It is fed
	// from 3.3V. 5V on its 3V pin destroys the card.
	// Owns the SDMMC slot, the card handle and the FAT filesystem mount.
	// Wiring: libs/SdCard_SdioAdafruit4682/doc/SdCard_SdioAdafruit4682.md.
	class SdCardSdioAdafruit4682 : public ISdCard
	{
	public:
		// The ESP32-S3 routes the SDMMC signals through its GPIO matrix, so any free GPIO will do.
		// The names are those printed on the board.
		struct Pins
		{
			gpio_num_t clk;   // CLK
			gpio_num_t cmd;   // CMD  (the same pad as SI in SPI mode)
			gpio_num_t d0;    // D0   (the same pad as SO in SPI mode)
			gpio_num_t d1;    // D1   - used with 4 bits only; GPIO_NUM_NC when not connected
			gpio_num_t d2;    // DAT2 - used with 4 bits only; GPIO_NUM_NC when not connected
			gpio_num_t d3;    // D3   (the same pad as CS in SPI mode) - 4 bits only; else GPIO_NUM_NC
			gpio_num_t det;   // DET: high while a card is in the slot; GPIO_NUM_NC when not connected
		};

	private:
		static const int STATUS_ATTEMPTS = 2;

		const Pins pins;
		const int busWidthBits;
		const int requestedFreqKhz;

		sdmmc_card_t* card;

	public:
		// busWidthBits: 4, or 1 when only CLK, CMD and D0 are connected.
		// requestedFreqKhz: SDMMC_FREQ_HIGHSPEED (40000) or SDMMC_FREQ_DEFAULT (20000). When the
		// mount at more than 20000 fails, it is tried once more at 20000 (see mount()).
		SdCardSdioAdafruit4682(const Pins& pins, int busWidthBits, int requestedFreqKhz) :
			pins(pins), busWidthBits(busWidthBits == 1 ? 1 : 4), requestedFreqKhz(requestedFreqKhz), card(nullptr)
		{
		}

		const char* getDriverName() const override
		{
			return (busWidthBits == 4) ? "SDIO 4 bit, Adafruit 4682 (3V)" : "SDIO 1 bit, Adafruit 4682 (3V)";
		}

		bool isMounted() const override
		{
			return card != nullptr;
		}

		bool hasDetectPin() const
		{
			return pins.det != GPIO_NUM_NC;
		}

		// What a line does on its own: read once against our weak pull-down and once against our
		// weak pull-up.
		enum class LineLevel
		{
			HeldHigh,   // high both times: something pulls or drives it high
			HeldLow,    // low both times: something pulls or drives it low
			Floating    // follows our own pull: nothing is connected to it
		};

		// Is a card in the slot, according to DET? True when DET has no GPIO or its wire is not
		// connected: then only talking to the card can tell.
		// The board ties DET to GND while the slot is empty; with a card in it, a 4.7k resistor
		// pulls it to 3V. A board without 3V looks like an empty slot.
		bool isCardPresent()
		{
			if (!hasDetectPin())
			{
				return true;
			}
			return readLineLevel(pins.det) != LineLevel::HeldLow;
		}

		// DET first (when connected): an empty slot needs no command. Then the card is asked for
		// its status (CMD13, addressed to the card as it was initialised). A card that was out has
		// lost that address with its power and does not answer.
		bool isResponding() override
		{
			if (!isMounted() || !isCardPresent())
			{
				return false;
			}
			for (int attempt = 0; attempt < STATUS_ATTEMPTS; attempt++)   // one glitch is no removal
			{
				if (sdmmc_get_status(card) == ESP_OK)
				{
					return true;
				}
			}
			return false;
		}

		// DET tells the most: held high = a card is in the slot, and the board has power.
		// CMD and the data lines tell little. Measured on a working board (2026-11-30): CMD, D0, D1
		// and DAT2 follow our own pull-down, so the pull-ups of the board are weaker than the pulls
		// of the ESP32-S3, and a line that floats is normal. Only a line that is held low is wrong.
		void logWiringDiagnosis() override
		{
			if (hasDetectPin())
			{
				switch (readLineLevel(pins.det))
				{
				case LineLevel::HeldHigh:
					ESP_LOGI("SdCardSdioAdafruit4682", "DET is high -> a card is in the slot.");
					break;
				case LineLevel::HeldLow:
					ESP_LOGW("SdCardSdioAdafruit4682", "DET (GPIO%d) is held low: no card in the slot, or the board has no 3V.", (int)pins.det);
					break;
				default:
					ESP_LOGW("SdCardSdioAdafruit4682", "DET (GPIO%d) floats: its wire is not connected. Going on without it.", (int)pins.det);
					break;
				}
			}
			else
			{
				ESP_LOGI("SdCardSdioAdafruit4682", "DET has no GPIO: whether a card is in the slot is not known yet.");
			}
			int heldLowCount = 0;
			int floatingCount = 0;
			countLine(pins.cmd, "CMD", heldLowCount, floatingCount);
			countLine(pins.d0, "D0", heldLowCount, floatingCount);
			if (busWidthBits == 4)
			{
				countLine(pins.d1, "D1", heldLowCount, floatingCount);
				countLine(pins.d2, "DAT2", heldLowCount, floatingCount);
				countLine(pins.d3, "D3", heldLowCount, floatingCount);
			}
			if (heldLowCount > 0)
			{
				ESP_LOGW("SdCardSdioAdafruit4682", "A line that is held low: check its wire (a short to GND, or the wrong pin), and 3V and GND of the board.");
			}
			else if (floatingCount > 0)
			{
				ESP_LOGI("SdCardSdioAdafruit4682", "%d of CMD and the data lines follow our own pull. Normal for this board: it tells nothing about the wires.", floatingCount);
			}
			else
			{
				ESP_LOGI("SdCardSdioAdafruit4682", "CMD and the data lines are held high -> the board has power and they are connected.");
			}
		}

		// Initialises the SDMMC slot and the card and mounts the FAT filesystem.
		// A card that does not get through the initialisation at more than 20 MHz (it is switched
		// to high-speed mode then, and at 40 MHz the wires matter) gets a second try at 20 MHz, so
		// that a slower card or longer wires cost speed and not the card.
		bool mount() override
		{
			if (isMounted())
			{
				return true;
			}
			if (!isCardPresent())
			{
				ESP_LOGW("SdCardSdioAdafruit4682", "No card in the slot, or the board has no 3V (DET, GPIO%d, is held low).", (int)pins.det);
				return false;
			}

			esp_err_t result = mountAt(requestedFreqKhz);
			if (result != ESP_OK && result != ESP_FAIL && requestedFreqKhz > SDMMC_FREQ_DEFAULT)
			{
				ESP_LOGW("SdCardSdioAdafruit4682", "Mount at %d kHz failed (%s): trying %d kHz.",
					requestedFreqKhz, esp_err_to_name(result), SDMMC_FREQ_DEFAULT);
				result = mountAt(SDMMC_FREQ_DEFAULT);
			}
			if (result == ESP_OK)
			{
				return true;
			}

			card = nullptr;
			if (result == ESP_FAIL)
			{
				ESP_LOGE("SdCardSdioAdafruit4682", "Mount failed: card responds, but no FAT filesystem was found.");
				ESP_LOGE("SdCardSdioAdafruit4682", "Is the card formatted as FAT32?");
			}
			else
			{
				ESP_LOGE("SdCardSdioAdafruit4682", "Mount failed: %s", esp_err_to_name(result));
				ESP_LOGE("SdCardSdioAdafruit4682", "The card did not respond. Check 3V and GND (3.3V, never 5V), the wiring");
				ESP_LOGE("SdCardSdioAdafruit4682", "of CLK, CMD and D0%s, and whether a card is in the slot.", (busWidthBits == 4) ? ", D1, DAT2, D3" : "");
			}
			return false;
		}

		void unmount() override
		{
			if (isMounted())
			{
				esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);   // also releases the SDMMC slot
				card = nullptr;
			}
		}

		Properties getProperties() const override
		{
			return SdCardFat::propertiesOf(card, busWidthBits);
		}

	private:
		esp_err_t mountAt(int freqKhz)
		{
			sdmmc_host_t hostConfig = SDMMC_HOST_DEFAULT();
			hostConfig.max_freq_khz = freqKhz;

			sdmmc_slot_config_t slotConfig = SDMMC_SLOT_CONFIG_DEFAULT();
			slotConfig.clk = pins.clk;
			slotConfig.cmd = pins.cmd;
			slotConfig.d0 = pins.d0;
			slotConfig.d1 = pins.d1;
			slotConfig.d2 = pins.d2;
			slotConfig.d3 = pins.d3;
			slotConfig.width = busWidthBits;
			// DET is not given to the host: the host expects "low = card present", this board gives
			// "high = card present". isCardPresent() reads it instead.
			slotConfig.cd = SDMMC_SLOT_NO_CD;
			slotConfig.wp = SDMMC_SLOT_NO_WP;
			// Next to the pull-ups of the board, which turned out weaker than these (see
			// logWiringDiagnosis). With both, the card mounts at 40 MHz (measured 2026-11-30).
			slotConfig.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

			esp_vfs_fat_sdmmc_mount_config_t mountConfig = SdCardFat::mountConfig();

			esp_err_t result = esp_vfs_fat_sdmmc_mount(MOUNT_POINT, &hostConfig, &slotConfig, &mountConfig, &card);
			if (result != ESP_OK)
			{
				card = nullptr;
			}
			return result;
		}

		void countLine(gpio_num_t pin, const char* name, int& heldLowCount, int& floatingCount)
		{
			if (pin == GPIO_NUM_NC)
			{
				ESP_LOGW("SdCardSdioAdafruit4682", "%s has no GPIO, but is needed for %d bit.", name, busWidthBits);
				heldLowCount++;
				return;
			}
			LineLevel level = readLineLevel(pin);
			pinMode(pin, INPUT);
			if (level == LineLevel::Floating)
			{
				floatingCount++;
			}
			else if (level == LineLevel::HeldLow)
			{
				heldLowCount++;
				ESP_LOGW("SdCardSdioAdafruit4682", "%s (GPIO%d) is held low.", name, (int)pin);
			}
		}

		// Leaves the pin as an input with the pull-down on.
		LineLevel readLineLevel(gpio_num_t pin)
		{
			pinMode(pin, INPUT_PULLUP);
			delay(2);
			bool highWithPullUp = (digitalRead(pin) == HIGH);
			pinMode(pin, INPUT_PULLDOWN);
			delay(2);
			bool highWithPullDown = (digitalRead(pin) == HIGH);
			if (highWithPullDown)
			{
				return LineLevel::HeldHigh;
			}
			return highWithPullUp ? LineLevel::Floating : LineLevel::HeldLow;
		}
	};
}
