// by Marius Versteegen, 2026

#pragma once
#include <stdint.h>
#include <stddef.h>

namespace crt
{
	// A microSD card with a FAT filesystem, whatever board it sits on and whatever bus it uses.
	//
	// An application works with this interface only; which board is connected is decided in one
	// place, where the object is made:
	//   SdCardSpiLvc125a        libs/SdCard_SpiLvc125a         5V module with AMS1117 + 74LVC125A, SPI
	//   SdCardSdioAdafruit4682  libs/SdCard_SdioAdafruit4682   Adafruit 4682 breakout (3V only), SDIO 1 or 4 bit
	// See libs/SdCard/doc/SdCard.md.
	//
	// Once mounted, the files are reached with the ordinary C functions (fopen, fread, stat,
	// opendir, ...) under MOUNT_POINT; crt_SdCardFiles.h has some ready-made ones.
	class ISdCard
	{
	public:
		// Every driver mounts here, so file paths do not depend on the board. One card at a time.
		static constexpr const char* MOUNT_POINT = "/sdcard";

		struct Properties
		{
			char name[8];             // manufacturer's card name, from the CID register
			uint64_t capacityBytes;
			size_t sectorSizeBytes;
			int busFreqKhz;           // the clock the host really uses
			int busWidthBits;         // data lines in use: 1 (SPI, SDIO 1 bit) or 4 (SDIO 4 bit)
			bool isHighCapacity;      // SDHC/SDXC rather than plain SD
		};

		virtual ~ISdCard() {}

		// Which board and bus, for logs: "SPI, 74LVC125A module" for instance.
		virtual const char* getDriverName() const = 0;

		// Initialises the bus and the card and mounts the FAT filesystem on MOUNT_POINT.
		// True when mounted (also when it already was). Never formats the card.
		virtual bool mount() = 0;

		// Unmounts and releases the bus. No file may be open.
		virtual void unmount() = 0;

		// Was the card initialised and mounted? Says nothing about whether it is still there:
		virtual bool isMounted() const = 0;

		// Is the mounted card still there and ready? Costs one short command, touches no data.
		// A card that was taken out and put back has lost its power and its initialisation: it is
		// "mounted" but does not answer. The way out is unmount() followed by mount(), so that
		// FAT also drops what it remembered of the card as it was.
		virtual bool isResponding() = 0;

		// All zero while not mounted.
		virtual Properties getProperties() const = 0;

		// Diagnostic, to be used before mounting: logs what can be seen of the wiring without
		// talking to the card. Hints only; a driver that cannot see anything says so.
		virtual void logWiringDiagnosis() = 0;
	};
}
