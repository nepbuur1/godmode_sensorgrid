// by Marius Versteegen, 2026

#pragma once
#include <Arduino.h>
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "sd_protocol_defs.h"
#include <crt_ISdCard.h>
#include <crt_SdCardFat.h>

namespace crt
{
	// The microSD card on the common 5V "micro SD card adapter" module: an AMS1117 regulator
	// (5V in, 3.3V for the card) and a 74LVC125A buffer between the host and the card.
	// That buffer passes signals one way only, so this module can do SPI and nothing else.
	// Owns the SPI bus, the card handle and the FAT filesystem mount.
	// Wiring and measurements: libs/SdCard_SpiLvc125a/doc/SdCard_SpiLvc125a.md.
	class SdCardSpiLvc125a : public ISdCard
	{
	private:
		static const int STATUS_ATTEMPTS = 2;
		static const int STATUS_TIMEOUT_MS = 1000;

		const gpio_num_t pinCs;
		const gpio_num_t pinMosi;
		const gpio_num_t pinMiso;
		const gpio_num_t pinSclk;
		const int requestedFreqKhz;

		sdmmc_card_t* card;
		bool busInitialized;

	public:
		// requestedFreqKhz: SDMMC_FREQ_DEFAULT (20000) unless the card is known to accept the
		// switch to high-speed mode, which anything above 20000 makes the driver try.
		SdCardSpiLvc125a(gpio_num_t pinCs, gpio_num_t pinMosi, gpio_num_t pinMiso, gpio_num_t pinSclk, int requestedFreqKhz) :
			pinCs(pinCs), pinMosi(pinMosi), pinMiso(pinMiso), pinSclk(pinSclk),
			requestedFreqKhz(requestedFreqKhz), card(nullptr), busInitialized(false)
		{
		}

		const char* getDriverName() const override
		{
			return "SPI, 74LVC125A module (5V)";
		}

		bool isMounted() const override
		{
			return card != nullptr;
		}

		// Asks the card for its status (CMD13).
		// sdmmc_get_status() is not used: over SPI it reports a card that answers "idle" or
		// "illegal command" as fine. Here the first answer byte (R1) has to be 0: ready, no error.
		bool isResponding() override
		{
			if (!isMounted())
			{
				return false;
			}
			for (int attempt = 0; attempt < STATUS_ATTEMPTS; attempt++)   // one glitch is no removal
			{
				sdmmc_command_t command = {};
				command.opcode = MMC_SEND_STATUS;
				command.arg = MMC_ARG_RCA(card->rca);
				command.flags = SCF_CMD_AC | SCF_RSP_R1;
				command.timeout_ms = STATUS_TIMEOUT_MS;
				esp_err_t result = card->host.do_transaction(card->host.slot, &command);
				if (result == ESP_OK && (command.response[0] & 0xff) == 0)   // the low byte is R1
				{
					return true;
				}
			}
			return false;
		}

		gpio_num_t getMisoPin() const
		{
			return pinMiso;
		}

		// A powered, connected module holds MISO high (the card's DAT0 idles high behind the
		// module's pull-up), which wins from our much weaker internal pull-down.
		// Reading low therefore points at missing power or a missing MISO connection,
		// rather than at anything the card is or isn't saying.
		// Not every card does this: see "Known limitations" in the documentation.
		bool probeMisoPulledHigh()
		{
			pinMode(pinMiso, INPUT_PULLDOWN);
			delay(2);
			bool isHigh = (digitalRead(pinMiso) == HIGH);
			pinMode(pinMiso, INPUT);
			return isHigh;
		}

		void logWiringDiagnosis() override
		{
			if (probeMisoPulledHigh())
			{
				ESP_LOGI("SdCardSpiLvc125a", "MISO is held high -> the module has power and MISO is connected.");
			}
			else
			{
				ESP_LOGW("SdCardSpiLvc125a", "MISO reads low with our pull-down active.");
				ESP_LOGW("SdCardSpiLvc125a", "That suggests the module has no power (VCC must be 5V, it has an AMS1117),");
				ESP_LOGW("SdCardSpiLvc125a", "or that MISO is not connected to GPIO%d. Some cards read low while all is well.", (int)pinMiso);
			}
		}

		// Initialises the SPI bus (with DMA) and mounts the FAT filesystem.
		bool mount() override
		{
			if (isMounted())
			{
				return true;
			}

			spi_bus_config_t busConfig = {};
			busConfig.mosi_io_num = pinMosi;
			busConfig.miso_io_num = pinMiso;
			busConfig.sclk_io_num = pinSclk;
			busConfig.quadwp_io_num = -1;
			busConfig.quadhd_io_num = -1;
			busConfig.max_transfer_sz = 4096;

			esp_err_t result = spi_bus_initialize(SPI2_HOST, &busConfig, SPI_DMA_CH_AUTO);
			if (result != ESP_OK)
			{
				ESP_LOGE("SdCardSpiLvc125a", "SPI bus init failed: %s", esp_err_to_name(result));
				return false;
			}
			busInitialized = true;

			sdmmc_host_t hostConfig = SDSPI_HOST_DEFAULT();
			hostConfig.slot = SPI2_HOST;
			hostConfig.max_freq_khz = requestedFreqKhz;

			sdspi_device_config_t deviceConfig = SDSPI_DEVICE_CONFIG_DEFAULT();
			deviceConfig.gpio_cs = pinCs;
			deviceConfig.host_id = SPI2_HOST;

			esp_vfs_fat_sdmmc_mount_config_t mountConfig = SdCardFat::mountConfig();

			result = esp_vfs_fat_sdspi_mount(MOUNT_POINT, &hostConfig, &deviceConfig, &mountConfig, &card);
			if (result != ESP_OK)
			{
				card = nullptr;
				if (result == ESP_FAIL)
				{
					ESP_LOGE("SdCardSpiLvc125a", "Mount failed: card responds, but no FAT filesystem was found.");
					ESP_LOGE("SdCardSpiLvc125a", "Is the card formatted as FAT32?");
				}
				else if (requestedFreqKhz > SDMMC_FREQ_DEFAULT)
				{
					// Above 20MHz the driver first switches the card into SDR25 high-speed mode.
					// Cards that do not survive that switch fail here while the bus is still at
					// its 400kHz probing speed - so this is not about signal integrity, and
					// suspecting the wiring would send you the wrong way.
					ESP_LOGE("SdCardSpiLvc125a", "Mount failed: %s", esp_err_to_name(result));
					ESP_LOGE("SdCardSpiLvc125a", "%d kHz was requested, which triggers the high-speed mode switch.", requestedFreqKhz);
					ESP_LOGE("SdCardSpiLvc125a", "Try SDMMC_FREQ_DEFAULT (20MHz) first: not every card accepts that switch.");
				}
				else
				{
					ESP_LOGE("SdCardSpiLvc125a", "Mount failed: %s", esp_err_to_name(result));
					ESP_LOGE("SdCardSpiLvc125a", "The card did not respond. Check the power (5V) and the wiring.");
				}
				releaseBus();
				return false;
			}
			return true;
		}

		void unmount() override
		{
			if (isMounted())
			{
				esp_vfs_fat_sdcard_unmount(MOUNT_POINT, card);
				card = nullptr;
			}
			releaseBus();
		}

		Properties getProperties() const override
		{
			return SdCardFat::propertiesOf(card, 1);
		}

	private:
		void releaseBus()
		{
			if (busInitialized)
			{
				spi_bus_free(SPI2_HOST);
				busInitialized = false;
			}
		}
	};
}
