// by Marius Versteegen, 2026

#pragma once
#include <Arduino.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "crt_ISdCard.h"

namespace crt
{
	// File access on a mounted ISdCard. Nothing here depends on the board or the bus: these are
	// the ordinary C file functions on paths under ISdCard::MOUNT_POINT.
	class SdCardFiles
	{
	public:
		struct DirEntry
		{
			char name[64];
			size_t sizeBytes;
			bool isDirectory;
		};

		// Writes a file consisting of 'repeatCount' consecutive copies of the given chunk.
		// Chunking keeps the RAM footprint independent of the resulting file size.
		static bool writeFile(const char* path, const uint8_t* chunk, size_t chunkLength, size_t repeatCount = 1)
		{
			FILE* file = fopen(path, "wb");
			if (file == nullptr)
			{
				ESP_LOGE("SdCardFiles", "Could not open %s for writing", path);
				return false;
			}
			bool succeeded = true;
			for (size_t i = 0; i < repeatCount; i++)
			{
				if (fwrite(chunk, 1, chunkLength, file) != chunkLength)
				{
					ESP_LOGE("SdCardFiles", "Write to %s failed at chunk %u", path, (unsigned)i);
					succeeded = false;
					break;
				}
			}
			// fclose flushes; a write only really succeeded once it has done so.
			if (fclose(file) != 0)
			{
				ESP_LOGE("SdCardFiles", "Could not close %s after writing", path);
				succeeded = false;
			}
			return succeeded;
		}

		// Reads at most bufferLength bytes into the buffer. Returns the number of bytes read.
		static size_t readFile(const char* path, uint8_t* buffer, size_t bufferLength)
		{
			int fd = open(path, O_RDONLY);
			if (fd < 0)
			{
				ESP_LOGE("SdCardFiles", "Could not open %s for reading", path);
				return 0;
			}
			size_t bytesRead = readFully(fd, buffer, bufferLength);
			close(fd);
			return bytesRead;
		}

		// Streams the whole file through the given scratch buffer, discarding the contents.
		// Returns the total number of bytes read.
		static size_t readEntireFile(const char* path, uint8_t* scratchBuffer, size_t scratchLength)
		{
			int fd = open(path, O_RDONLY);
			if (fd < 0)
			{
				ESP_LOGE("SdCardFiles", "Could not open %s for reading", path);
				return 0;
			}
			size_t totalBytesRead = 0;
			size_t bytesRead = 0;
			while ((bytesRead = readFully(fd, scratchBuffer, scratchLength)) > 0)
			{
				totalBytesRead += bytesRead;
			}
			close(fd);
			return totalBytesRead;
		}

		// Reads up to 'length' bytes; less only at the end of the file or on an error.
		// Reading goes with open() and read(), not with fopen() and fread(): read() hands the
		// whole request to FAT, which then reads the card in one go. fread() fetches the file
		// through the buffer of the C library, and the size of that buffer decides the speed.
		// Measured on the Adafruit board at 40 MHz, 4 kB per call (2026-11-30): 674 kB/s with its
		// default of 128 bytes, 30 kB/s with the buffer switched off (setvbuf _IONBF: one byte per
		// call to FAT). fwrite() does pass large pieces on directly, so writing is fine as it is.
		static size_t readFully(int fd, uint8_t* buffer, size_t length)
		{
			size_t total = 0;
			while (total < length)
			{
				ssize_t count = read(fd, buffer + total, length - total);
				if (count <= 0)
				{
					break;
				}
				total += (size_t)count;
			}
			return total;
		}

		static bool removeFile(const char* path)
		{
			return (unlink(path) == 0);
		}

		static bool fileExists(const char* path)
		{
			struct stat fileStat;
			return (stat(path, &fileStat) == 0);
		}

		// Fills the given array with the entries of the root directory of the card.
		// Returns the number of entries that were written.
		static size_t readRootDirectory(DirEntry* entries, size_t maxEntries)
		{
			DIR* directory = opendir(ISdCard::MOUNT_POINT);
			if (directory == nullptr)
			{
				ESP_LOGE("SdCardFiles", "Could not open %s", ISdCard::MOUNT_POINT);
				return 0;
			}
			size_t count = 0;
			struct dirent* entry = nullptr;
			while ((count < maxEntries) && ((entry = readdir(directory)) != nullptr))
			{
				// The precision keeps the (much longer) d_name within our own buffers.
				snprintf(entries[count].name, sizeof(entries[count].name), "%.*s",
					(int)(sizeof(entries[count].name) - 1), entry->d_name);
				entries[count].isDirectory = (entry->d_type == DT_DIR);

				// Build the path from the already-truncated name, so it always fits.
				char fullPath[128];
				snprintf(fullPath, sizeof(fullPath), "%s/%s", ISdCard::MOUNT_POINT, entries[count].name);
				struct stat entryStat;
				entries[count].sizeBytes = (stat(fullPath, &entryStat) == 0) ? (size_t)entryStat.st_size : 0;
				count++;
			}
			closedir(directory);
			return count;
		}
	};
}
