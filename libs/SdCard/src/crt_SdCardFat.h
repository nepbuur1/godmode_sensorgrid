// by Marius Versteegen, 2026

#pragma once
#include <string.h>
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "sd_protocol_defs.h"   // for SD_OCR_SDHC_CAP
#include "crt_ISdCard.h"

namespace crt
{
	// What every driver of an ISdCard does the same way, whatever the bus: how FAT is mounted and
	// how the properties are read from the card handle of ESP-IDF.
	class SdCardFat
	{
	public:
		static esp_vfs_fat_sdmmc_mount_config_t mountConfig()
		{
			esp_vfs_fat_sdmmc_mount_config_t config = {};
			config.format_if_mount_failed = false;   // never silently wipe the user's card
			config.max_files = 5;
			config.allocation_unit_size = 16 * 1024;
			return config;
		}

		static ISdCard::Properties propertiesOf(const sdmmc_card_t* card, int busWidthBits)
		{
			ISdCard::Properties properties = {};
			if (card == nullptr)
			{
				return properties;
			}
			memcpy(properties.name, card->cid.name, sizeof(properties.name));
			properties.sectorSizeBytes = card->csd.sector_size;
			properties.capacityBytes = ((uint64_t)card->csd.capacity) * card->csd.sector_size;
			properties.busFreqKhz = card->real_freq_khz;
			properties.busWidthBits = busWidthBits;
			properties.isHighCapacity = ((card->ocr & SD_OCR_SDHC_CAP) != 0);
			return properties;
		}
	};
}
