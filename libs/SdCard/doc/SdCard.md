# SdCard

## Summary
A microSD card with a FAT filesystem, behind one interface, with a driver per board. An
application works with the interface `ISdCard` only; which board is connected is decided in the
one line that makes the card object.

| Library | What | Document |
|---------|------|----------|
| `libs/SdCard` | the interface `ISdCard`, what the drivers share, file helpers, and the test sequence all boards use | this one |
| `libs/SdCard_SpiLvc125a` | driver and test app for the 5V module with AMS1117 + 74LVC125A, over SPI | [SdCard_SpiLvc125a.md](../../SdCard_SpiLvc125a/doc/SdCard_SpiLvc125a.md) |
| `libs/SdCard_SdioAdafruit4682` | driver and test app for the Adafruit 4682 breakout (3V only), over SDIO with 1 or 4 data lines | [SdCard_SdioAdafruit4682.md](../../SdCard_SdioAdafruit4682/doc/SdCard_SdioAdafruit4682.md) |

Files of this library:

| File | Contents |
|------|----------|
| `src/crt_ISdCard.h` | `ISdCard`: the interface, with `MOUNT_POINT` and `Properties` |
| `src/crt_SdCardFat.h` | `SdCardFat`: what every driver does the same way (how FAT is mounted, reading the properties from the card handle) |
| `src/crt_SdCardFiles.h` | `SdCardFiles`: write, read, delete and list files on the mounted card |
| `tests/crt_SdCardTest.h` | `SdCardTest`: the short test sequence, used by the test app of every board |
| `tests/crt_SdCardFillTest.h` | `SdCardFillTest`: fills the card with files, reads them all back and compares them (see [The fill test](#the-fill-test)) |

## The two boards

| | `SdCardSpiLvc125a` | `SdCardSdioAdafruit4682` |
|---|---|---|
| Board | 5V "micro SD card adapter" module, AMS1117 + 74LVC125A | Adafruit 4682, a bare socket with pull-ups |
| Supply | **5V** (regulator on the module) | **3.3V only**; 5V destroys the card |
| Bus | SPI, 1 data line each way | SDIO (SDMMC), 1 or 4 data lines |
| Signal wires | 4: CS, MOSI, SCK, MISO | 6: CLK, CMD, D0, D1, DAT2, D3 (3 with 1 bit), plus DET if wanted |
| Pins on the server devkit | GPIO10, 11, 12, 13 | GPIO12, 11, 13, 14, 9, 10, and 8 for DET |
| Clock | 20 MHz (the tested cards refuse high-speed mode over SPI) | 40 MHz asked, 20 MHz when the card or the wires do not manage that |
| Bus capacity | 2.5 MB/s | 20 MB/s at 40 MHz, 10 MB/s at 20 MHz |
| Measured | about 660 kB/s writing, 680 kB/s reading | not yet |
| Card in the slot? | found out by talking to the card | `DET` pin, and by talking to the card |
| Status | in use in server_v7 | built, not yet run on the board |

Four of the signal wires are the same pads of the card on both boards (CS = D3, MOSI = CMD,
SCK = CLK, MISO = D0), and the pins are chosen so that those four wires can stay when the boards
are exchanged. **The supply wire cannot**: 5V for the one, 3V3 for the other.

Both boards read the same FAT32 card, so a card can move from one to the other.

## The interface

```cpp
class ISdCard
{
public:
	static constexpr const char* MOUNT_POINT = "/sdcard";
	struct Properties { char name[8]; uint64_t capacityBytes; size_t sectorSizeBytes;
	                    int busFreqKhz; int busWidthBits; bool isHighCapacity; };

	virtual const char* getDriverName() const = 0;   // which board and bus, for logs
	virtual bool mount() = 0;                        // bus, card and FAT; never formats
	virtual void unmount() = 0;
	virtual bool isMounted() const = 0;              // initialised once; says nothing about now
	virtual bool isResponding() = 0;                 // still there and ready? one short command
	virtual Properties getProperties() const = 0;
	virtual void logWiringDiagnosis() = 0;           // before mounting: what the pins show
};
```

- Once mounted, the files are reached with the ordinary C functions (`fopen`, `fread`, `stat`,
  `opendir`, ...) on paths under `ISdCard::MOUNT_POINT`. Every driver mounts there, so paths do
  not depend on the board. One card at a time.
- **Mounted is not the same as present.** A card that is taken out loses its power and its
  initialisation; put back, it is still "mounted" but does not answer. An application that lets
  the card be taken out asks `isResponding()` before it uses the card, and calls `unmount()` and
  `mount()` when the answer is no. Unmounting is needed: FAT keeps sectors of the card as it was in
  memory, and the card may have changed in a pc. `SdStore::ensureMounted()` of server_v7 shows the
  pattern.
- What is specific to a board (the pins, the number of data lines, `DET`) is in the constructor
  and in extra methods of that driver, not in the interface.

## Using it in an application

The application takes an `ISdCard&`; the board is chosen where the object is made:

```cpp
#include <crt_SdCardSpiLvc125a.h>
//#include <crt_SdCardSdioAdafruit4682.h>

crt::SdCardSpiLvc125a sdCard(GPIO_NUM_10, GPIO_NUM_11, GPIO_NUM_13, GPIO_NUM_12, SDMMC_FREQ_DEFAULT);
//crt::SdCardSdioAdafruit4682 sdCard(SD_PINS, 4, SDMMC_FREQ_HIGHSPEED);

MyStorage storage(sdCard);   // MyStorage(crt::ISdCard& card): knows the interface only
```

`main/CMakeLists.txt` lists the `src` folders of the three libraries as include directories.

**server_v7** does exactly this: `SdStore` takes an `ISdCard&`, and `crt_ServerNode.h` has the
choice at the top:

```cpp
#define SERVER_SDCARD_SPI_LVC125A            // the 5V module with AMS1117 + 74LVC125A, SPI
//#define SERVER_SDCARD_SDIO_ADAFRUIT4682    // the Adafruit 4682 breakout (3V only), SDIO 4 bit
```

Exactly one of the two; the pins of each are a little further down in that file.

## Testing a board

```
build_sdcard_test.bat spi_lvc125a flash-monitor COM5
build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM5
```

(`build_sdcard_test.sh` for bash.) Each builds the test app of that board in its own build folder
(`build_sdcard_<board>`), flashes it and shows the log. Both run the same sequence, `SdCardTest`:

1. wiring diagnosis and mount
2. card properties (name, type, capacity, clock and data lines in use)
3. a small file written, read back and compared
4. throughput on a 256 kB file
5. a 4 MB file written (timed)
6. read back (timed)
7. deleted (timed)
8. the root directory

The RGB LED flashes green when everything passed, red when anything failed.

- The test **writes on the card**: `hello.txt` in the root, which stays, and two test files that
  are deleted again. Nothing else is touched.
- After the test the devkit holds the test app. Flash the application again
  (`build_server.bat flash`).
- The test waits 4 s after a reset before it starts, so that the monitor has the port open again
  and the first lines are not lost.

### When flashing does not connect

`Failed to connect to ESP32-S3: No serial data received` on a devkit that holds other firmware:
that firmware uses the USB port itself (Windows then shows `USB Serial Device`, USB id
`303A:4001`, instead of `USB JTAG/serial debug unit`, `303A:1001`), so the flash tool cannot
reset the chip. Seen on 2026-11-30.

1. Hold `BOOT`, press and release `RESET`, release `BOOT`. The chip is now in download mode and
   Windows gives it a port again, possibly with another COM number (Device Manager, Ports).
2. Run the command with that port.
3. After flashing the monitor shows `boot:0x21 (DOWNLOAD(USB/UART0))` and `waiting for download`:
   the chip is still in download mode. Press `RESET` (without `BOOT`). The test starts, and the monitor picks the port up again (when
   the COM number changed once more: `build_sdcard_test.bat <board> monitor <port>`).

Once the test app (or the server) is on the devkit this is not needed again: those leave the USB
port to the chip, and flashing resets it by itself.

## The fill test

A second, separate test: is everything that is written to the card still the same when it is read
back, over the whole card? It writes the card full once and reads it back once, so it takes long
(a 16 GB card on the Adafruit board: 42 minutes, measured on 2026-12-02).

```
build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM12 fill
```

The fourth argument chooses the test: `hello` (the short test above, the default) or `fill`. The
fill test has its own build folder (`build_sdcard_<board>_fill`). For now there is a test app for
the Adafruit board only; the test itself (`SdCardFillTest`) works on any `ISdCard`.

What it does:

1. **Phase 1, writing (LED blue).** Files of 40 MB in the folder `filltest` on the card, named
   `fill_<run>_<number>.bin`, until the card is full; the last file takes what is left. After
   every file one line in the log: that it succeeded, its speed, how much is written in total,
   how long the test is busy and about how long writing still takes.
2. **Phase 2, reading back (LED yellow).** Every file is read and compared with what was written.
   A line per file: `Read back OK`, or `DIFFERENT` with the number of differing words of 8 bytes
   and the place of the first one, or `UNREADABLE`.
3. **The end.** When everything was the same the files are deleted again; otherwise they stay,
   to look at them on a pc. The outcome is written to `filltest_result.txt` in the root of the
   card and repeated in the log every 30 seconds; the LED flashes green (passed) or red (failed).

Things to know:

- **Each file has its own contents**: pseudo-random numbers that follow from the number of the run
  and the number of the file, so phase 2 makes them again instead of keeping them. The run number
  is new at every start and is in the file names, so data that an earlier run left on the card
  cannot pass for data of this run.
- **What it touches on the card**: its own folder `filltest` and `filltest_result.txt`. Files of
  an earlier run in that folder are deleted at the start. Nothing else is read, changed or
  deleted, but the card is full while the test runs, and stays full when the test fails.
- 2 MB is left free, for the folder itself and for the result file.
- A reset or a power cut during the test starts it again from the beginning.
- `FILL_LIMIT_BYTES` in the test app (0 = the whole card) writes no more than that many bytes:
  `100ULL * 1024 * 1024` gives three files and takes about twenty seconds. For a quick check of
  the test itself.
- The files are written and read with `open` / `write` / `read` in pieces of 64 kB.

## Adding another board

1. A new library `libs/SdCard_<Bus><Board>` with a class that implements `ISdCard`; use
   `SdCardFat` for the mount configuration and the properties.
2. A test app in its `tests` folder that makes the card object and hands it to `SdCardTest`; add
   its folder and the `src` folder to `main/CMakeLists.txt`, a line to the app selection in
   `main/main.cpp`, and the board name to `build_sdcard_test.bat` / `.sh`.
3. A document in its `doc` folder with the wiring, and a row in the tables above.
