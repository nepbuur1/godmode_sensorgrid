# SdCard_SdioAdafruit4682

## Summary
Driver and test app for a microSD card on the **Adafruit "Micro SD SPI or SDIO Card Breakout
Board - 3V ONLY!"** (product 4682, <https://learn.adafruit.com/adafruit-microsd-spi-sdio/>), used
over **SDIO**: the SD bus with a clock, a command line and 1 or 4 data lines, driven by the SDMMC
peripheral of the ESP32-S3. ESP-IDF calls this bus "SDMMC"; Adafruit calls it "SDIO". It is the
same thing here.

| Part | Where |
|------|-------|
| Driver `SdCardSdioAdafruit4682` | `src/crt_SdCardSdioAdafruit4682.h` |
| Test app `hello_SdCardSdioAdafruit4682` | `tests/hello_SdCardSdioAdafruit4682/` |

The driver implements the common interface `ISdCard` (`libs/SdCard`), so an application can
exchange this board for the 74LVC125A module by changing the line that makes the card object. See
[SdCard.md](../../SdCard/doc/SdCard.md).

**Status (2026-11-30): the test app passed on the board**, on a second ESP32-S3 devkit with an
8 GB card: mounted with 4 data lines at 40 MHz, files written, read back and deleted. See
[Measured results](#measured-results). In server_v7 it has not run yet; see
[Not verified yet](#not-verified-yet).

## Hardware

### The board
From the Adafruit guide:

- **3.3V only.** There is no regulator and no level shifter on the board: it is a card socket with
  pull-up resistors. "Hooking 5V or VBAT to this pin will damage your microSD card."
- Pull-ups are on all logic lines (the guide does not give their value).
- `DET` tells whether a card is in the slot: it is tied to GND while the slot is empty, and pulled
  to 3V through 4.7k when a card is inserted. So **high = card present**.
- The same socket pads carry the SPI names and the SDIO names. From the SD standard: `CLK` is the
  clock in both, `CMD` is `SI` (MOSI), `D0` is `SO` (MISO) and `D3` is `CS`. `D1` and `DAT2` have no
  SPI function.

### Wiring to the ESP32-S3 devkit

> **Feed the board from the `3V3` pin of the devkit, never from `5V`.**
> The 74LVC125A module that was connected before is fed from 5V. Do not move that supply wire to
> this board: 5V on its `3V` pin destroys the card.

| Board | ESP32-S3 | Remark |
|-------|----------|--------|
| `3V`   | `3V3`    | not 5V |
| `GND`  | `GND`    | |
| `CLK`  | `GPIO12` | where `SCK` of the 74LVC125A module was |
| `CMD`  | `GPIO11` | where `MOSI` was |
| `D0`   | `GPIO13` | where `MISO` was |
| `D3`   | `GPIO10` | where `CS` was |
| `D1`   | `GPIO14` | new wire |
| `DAT2` | `GPIO9`  | new wire |
| `DET`  | `GPIO8`  | new wire; optional (see below) |

Go by the names printed on the board, not by the position of the pins: the order of the pins on
the board is not in the text of the guide.

Why these pins:

- **The four signal wires of the other module can stay.** On an SD card `CS`, `MOSI`, `SCK` and
  `MISO` are the pads of `D3`, `CMD`, `CLK` and `D0`. Only the supply wire moves (5V to 3V3) and
  three wires are added.
- **GPIO9 to GPIO14 are six neighbouring pins** on the left header of the ESP32-S3-DevKitC-1
  (`... 3, 46, 9, 10, 11, 12, 13, 14, 5V, G`), so the six bus wires can be equally short. `GPIO8`
  is three pins further up. Check the names on your own devkit: clones can differ.
- They avoid the pins that are taken on the server devkit: 0, 3, 45, 46 (strapping), 19 and 20
  (USB), 35 to 37 (octal PSRAM), 48 or 38 (RGB LED), 41 (logger button).
- The ESP32-S3 routes the SDMMC signals through its GPIO matrix, so any free GPIO works; other
  pins only need other numbers in `Pins`.

Practical:

- **Short wires of equal length** for CLK, CMD and D0 to D3. At 40 MHz long or unequal dupont
  wires give errors; the driver then falls back to 20 MHz (see below).
- The 10k pull-up on GPIO10 from the earlier wiring may stay: `D3` has to be high anyway.
- A capacitor of about 10 uF between `3V` and `GND` close to the board is advisable: a card draws
  current peaks, and here there is no regulator between the card and the 3V3 of the devkit. Not
  tested. If the devkit resets when a card is pushed in, put the card in before switching on.
- `DET` may be left unconnected. The driver sees a `DET` wire that is not there (the pin follows
  its own pull-up and pull-down) and goes on without it; `GPIO_NUM_NC` says the same in the code
  and frees GPIO8. It then finds out by talking to the card, which works too but takes longer
  when the slot is empty.

### With three signal wires (1 bit)
With `busWidthBits` 1 only `CLK`, `CMD` and `D0` are used; pass `GPIO_NUM_NC` for `d1`, `d2` and
`d3`. One data line instead of four, so slower, but still the SDMMC peripheral with DMA. `D3` must
stay high, which the pull-up on the board takes care of.

## How to use

```cpp
#include <crt_SdCardSdioAdafruit4682.h>

static const crt::SdCardSdioAdafruit4682::Pins SD_PINS = {
	GPIO_NUM_12,   // clk : CLK
	GPIO_NUM_11,   // cmd : CMD
	GPIO_NUM_13,   // d0  : D0
	GPIO_NUM_14,   // d1  : D1
	GPIO_NUM_9,    // d2  : DAT2
	GPIO_NUM_10,   // d3  : D3
	GPIO_NUM_8,    // det : DET (GPIO_NUM_NC when not connected)
};

// pins, data lines (4 or 1), requested clock in kHz
crt::SdCardSdioAdafruit4682 sdCard(SD_PINS, 4, SDMMC_FREQ_HIGHSPEED);

if (sdCard.mount())
{
	FILE* file = fopen("/sdcard/hello.txt", "rb");   // ordinary C file functions under ISdCard::MOUNT_POINT
	...
}
```

What the driver does on top of the interface:

- **Clock.** `SDMMC_FREQ_HIGHSPEED` (40 MHz) asks for high-speed mode. When the card does not get
  through the initialisation at more than 20 MHz, `mount()` tries once more at
  `SDMMC_FREQ_DEFAULT` (20 MHz) and logs that. `getProperties().busFreqKhz` tells which clock is
  in use. A card without a FAT filesystem is not retried: that is not a matter of speed.
- **Card detect.** With `DET` connected, an empty slot is seen without a command: `mount()` returns
  at once, and `isResponding()` says false as soon as the card is out. The host of ESP-IDF is not
  given the pin, because it expects the opposite polarity (low = present).
- **Card taken out and put back.** `isResponding()` asks the card for its status. A card that was
  out has lost its address with its power and does not answer; the application then calls
  `unmount()` and `mount()` (server_v8 does that by itself, see `sensorgrid_v8.md`).
- The internal pull-ups of the ESP32-S3 are switched on as well, next to those of the board.

`sdkconfig`: as for the other board, a main task stack of 8192 bytes when the card is mounted from
`setup()`, and `CONFIG_FATFS_LFN_HEAP` for long file names.

## The test app

```
build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM5
```

builds and flashes the test app and shows its log. It runs the same sequence as the test app of
the other board (`SdCardTest`, `libs/SdCard/tests/crt_SdCardTest.h`), so the speeds can be
compared: wiring diagnosis, mount, card properties, a small file written and verified, throughput
on a 256 kB file, a 4 MB file written, read and deleted (each timed), the root directory, unmount.
The RGB LED flashes green when everything passed and red when anything failed.

- The test **writes on the card**: `hello.txt` in the root (it stays) and two test files that are
  deleted again (`speed.bin`, `big4mb.bin`). Nothing else is touched. Use a card without
  measurements on it for the first run, to be sure.
- The pins, the number of data lines and the clock are at the top of
  `tests/hello_SdCardSdioAdafruit4682/hello_SdCardSdioAdafruit4682_ino.h`.
- After the test the devkit holds the test app: flash the server again with
  `build_server.bat flash`.

What to look for in the log:

| Line | Meaning |
|------|---------|
| `DET is high -> a card is in the slot.` | the DET wire works, and the board has power |
| `DET (GPIOn) is held low: no card in the slot, or the board has no 3V.` | push the card in until it clicks; otherwise 3V / GND. The test stops here |
| `DET (GPIOn) floats: its wire is not connected. Going on without it.` | no problem; the test goes on |
| `n of CMD and the data lines follow our own pull. Normal for this board` | nothing: seen on the working board (see Measured results) |
| `<name> (GPIOn) is held low.` | that wire: a short to GND or the wrong pin; or 3V / GND of the board |
| `Mount at 40000 kHz failed (...): trying 20000 kHz.` | the card or the wires do not manage 40 MHz |
| `Bus speed : 40000 kHz (in use)`, `Bus width : 4 bit` | what is really used |
| `Write: ... kB/s`, `Read : ... kB/s` | the result; see Measured results for what the two boards gave |

### The fill test

```
build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM12 fill
```

A second test app, `tests/fill_SdCardSdioAdafruit4682`: it fills the card with files of 40 MB,
each with its own name and contents, reads them all back and compares them. How it works and what
it leaves on the card: [SdCard.md, The fill test](../../SdCard/doc/SdCard.md#the-fill-test). The
pins, the file size and the limit (`FILL_LIMIT_BYTES`, 0 = the whole card) are at the top of
`fill_SdCardSdioAdafruit4682_ino.h`. Results: see Measured results.

## Using it in server_v8

In `apps/sensorgrid_v8/server_v8/src/crt_ServerNode.h`, put the comment marks the other way round:

```cpp
//#define SERVER_SDCARD_SPI_LVC125A
#define SERVER_SDCARD_SDIO_ADAFRUIT4682
```

and flash the server (`build_server.bat flash COM5`). The pins there are the ones of the table
above. The start-up log then shows `SD card ... mounted, ... MB (SDIO 4 bit, Adafruit 4682 (3V),
40000 kHz)`.

The cards themselves need nothing: both boards read the same FAT32 card, so the card with the
measurements and the manuals can move from one board to the other.

## Object Model

![SdCard_SdioAdafruit4682 object model](img/SdCard_SdioAdafruit4682_object_model.svg)

### Object List

| Object | Stereotype | Responsibility |
|--------|-----------|---------------|
| **SdCardTest** | control | Orchestrates the use case "prove that the microSD card works": runs the test sequence once at startup, judges each step, and reports the verdict. Knows the card as an `ISdCard` only. |
| **SdCardSdioAdafruit4682** | boundary | Represents the microSD card on the Adafruit 4682 breakout, reachable over SDIO with 1 or 4 data lines. Owns the SDMMC slot, the card handle and the FAT mount; offers the card's properties, and tells whether a card is in the slot and whether it still answers. Implements `ISdCard`. |
| **SdCardFiles** | boundary | Represents the files on the mounted card: writes, reads, deletes and lists them with the ordinary C file functions. Does not depend on the board. |
| **StatusLed** | boundary | Represents the RGB LED on the devkit. Shows a colour without knowing what it stands for. |

## Call Trees

### init()
- ! init()
  - ! flashLed(off)
  - ! malloc(chunkBuffer)
  - ? finish(failed)          // only when the allocation fails
  - ! runAllTests()
    - ! getDriverName()
    - ! logWiringDiagnosis()
      - ? isCardPresent()     // only when DET is connected
      - ! isPulledHigh(pin, name)   // CMD and D0; with 4 bits also D1, DAT2 and D3
    - ! mount()
      - ! isCardPresent()
      - ? mountAt(requestedFreqKhz)     // only when a card is in the slot
        - ! esp_vfs_fat_sdmmc_mount()
      - ? mountAt(SDMMC_FREQ_DEFAULT)   // only when that failed at more than 20 MHz
        - ! esp_vfs_fat_sdmmc_mount()
    - ? finish(failed)        // only when the mount fails; the steps below are then skipped
    - ! reportProperties()
      - ! getProperties()
    - ! testSmallFileRoundTrip()
      - ! writeFile(path, contents)
      - ! readFile(path)
    - ! testThroughput()
      - ! writeFile(path, chunk, repeatCount)
      - ! readEntireFile(path)
      - ! logThroughput(label, bytes, elapsed)
      - ? removeFile(path)    // only when the read-back matched
    - ! testWriteBigFile()
      - ! removeFile(path)    // a leftover from an aborted run
      - ! writeFile(path, chunk, repeatCount)
      - ? removeFile(path)    // only when the write failed
      - ? logThroughput(label, bytes, elapsed)
    - ! testReadBigFile(bigWritten)
      - ? readEntireFile(path)    // only when the 4 MB file was written
      - ? logThroughput(label, bytes, elapsed)
    - ! testRemoveBigFile(bigWritten)
      - ? removeFile(path)    // only when the 4 MB file was written
      - ? fileExists(path)
    - ! listRootDirectory()
      - ! readRootDirectory()
    - ! unmount()
      - ! esp_vfs_fat_sdcard_unmount()
    - ! finish(passed)

### update()
- ! update()
  - ? flashGreen()            // only on the toggle tick, and only when all tests passed
  - ? flashRed()              // only on the toggle tick, and only when something failed

## Measured results

Runs of 2026-11-30, by the user: a second ESP32-S3 devkit (ESP32-S3 with 8 MB PSRAM, 16 MB
flash), the pins of the table above, `DET` not seen by the driver (see below), a card that calls
itself `SD16G`, SDHC, 7684 MB. Mounted at the first try with **4 data lines at 40 MHz**, every run.

| | this board (SDIO, 4 bit, 40 MHz) | the 74LVC125A module (SPI, 20 MHz) |
|---|---|---|
| write, 256 kB file | 1830 kB/s | about 660 kB/s |
| write, 4 MB file | 1962 kB/s (2.1 s) | about 660 kB/s |
| read, 256 kB file | 5739 kB/s | about 680 kB/s (read with `fread`) |
| read, 4 MB file | 4771 kB/s (0.86 s) | about 680 kB/s (read with `fread`) |
| delete, 4 MB file | 14 ms | |

(The other column is from another card and another devkit, and from before the test read with
`read`; see [SdCard_SpiLvc125a.md](../../SdCard_SpiLvc125a/doc/SdCard_SpiLvc125a.md). What that
module reads with `read` has not been measured.)

Second card, 2026-12-02 (run by Claude at the request of the user, same devkit and wiring): a card that
calls itself `CBADS`, SDHC, 15115 MB ("16 GB"). Mounted at the first try with 4 data lines at 40 MHz.
By then the test app was built with `-O2` and the CPU at 240 MHz (it shares `sdkconfig.server`), so
these numbers differ from the table above in the card **and** in the build; which of the two gives
the difference has not been separated.

| | `CBADS` 16 GB, `-O2`, 240 MHz | `SD16G` 8 GB, `-Og`, 160 MHz (above) |
|---|---|---|
| write, 256 kB file | 4492 kB/s | 1830 kB/s |
| write, 4 MB file | 4827 kB/s (0.85 s) | 1962 kB/s |
| read, 256 kB file | 10351 kB/s | 5739 kB/s |
| read, 4 MB file | 10856 kB/s (0.38 s) | 4771 kB/s |
| delete, 4 MB file | 6 ms | 14 ms |

**The fill test, 2026-12-02** (run by Claude, the same devkit, wiring and `CBADS` card, `-O2`, 240 MHz):
the whole card written and read back, **passed**.

| | |
|---|---|
| files | 378: 377 of 40 MB and one of 25 MB, 15105 MB together (the filesystem has 15107 MB) |
| phase 1, writing | 21 min 36 s; 11.9 MB/s on average, per file between 11.7 and 12.0 MB/s |
| phase 2, reading back | 20 min 18 s; 12.7 MB/s on average, per file between 11.9 and 12.9 MB/s |
| compared | 378 files the same, 0 different, 0 unreadable |
| deleting the 378 files | 11 s |
| the whole test | 42 minutes |

- The speed stayed the same from the first file to the last: no slow part of the card.
- The speeds are higher than those of the short test above (4.8 and 10.9 MB/s) because this test
  writes with `write` and reads in pieces of 64 kB; the short test writes with `fwrite` and uses
  pieces of 4 kB.
- Before the full run the test was tried with a limit of 100 MB and one byte of a file changed on
  the card on purpose: it reported that one difference, at the right place.

**Third card, 2026-12-13** (run by Claude at the request of the user; the same devkit and wiring, now
the server of sensorgrid_v8): a card that calls itself `SDABC`, SDHC/SDXC, 29820 MB ("32 GB", with
"100 MB/s" printed on it). Mounted at the first try with 4 data lines at 40 MHz; all eight steps passed.
The card held the folders of the server (`current_state`, `kalibraties`, `patientmetingen`,
`snapshots_andere`); the test wrote `hello.txt` next to them and touched nothing else.

| | `SDABC` 32 GB | `CBADS` 16 GB (above) |
|---|---|---|
| write, 256 kB file | 3975 kB/s | 4492 kB/s |
| write, 4 MB file | 3453 kB/s (1.19 s) | 4827 kB/s |
| read, 256 kB file | 10538 kB/s | 10351 kB/s |
| read, 4 MB file | 10976 kB/s (0.37 s) | 10856 kB/s |
| delete, 4 MB file | 6 ms | 6 ms |

- Reading is the same as with the 16 GB card; writing is about a quarter slower. One run of each, so how
  much of that is the card and how much is chance is not known.
- The 100 MB/s on the card is not reached and cannot be: at 40 MHz with 4 data lines the bus carries
  20 MB/s at most. The short test stays below that as well, because it writes and reads in pieces of 4 kB
  (see the fill test above: about 12 MB/s both ways with pieces of 64 kB). The fill test was not run on
  this card.

- **Writing is about three times as fast, reading about seven times** (first card, against the other module).
- **How a file is read matters more than the board.** `fread` fetches the file through the buffer
  of the C library, and the size of that buffer decides the speed. Three runs on this board, same
  card, 4 kB asked per call:

  | how the test read | read, 4 MB file |
  |---|---|
  | `fread`, the default buffer of 128 bytes (`CONFIG_FATFS_VFS_FSTAT_BLKSIZE=0`) | 674 kB/s |
  | `fread` after `setvbuf(file, nullptr, _IONBF, 0)` (one byte per call to FAT) | 30 kB/s (135 s) |
  | `open` / `read`, the whole request handed to FAT (`SdCardFiles::readFully`, as it is now) | 4771 kB/s |

  `fwrite` passes large pieces on directly, which is why writing followed the bus from the start.
- server_v7 read its files with `fread` and the default buffer too (`crt_SdStore.h`, three
  places: loading a file, a manual page, an image of a manual). Since 2026-11-30 it reads them
  with `SdCardFiles::readFully` as well. Built; not yet run on the server.
- **In server_v7 (2026-11-30, the same devkit and card):** the card mounts over SDIO and loading a
  4.1 MB recording through the hotspot takes 4.11 s ("Content Download" in the browser). With the
  board on the SPI driver and the default TCP buffers that was 8.16 s. Both were changed in one
  build, so which gave how much is not known.
- **A card that was used over SPI has to lose its power before it works over SDIO.** The first
  server build with this driver was flashed over one that used the same board with the SPI driver
  (the four SPI pins are `CLK`, `CMD`, `D0` and `D3` of this board, so that works too). The server
  then said "Geen SD-kaart gevonden" until the card was taken out and put back. A card stays in
  SPI mode until its power goes off, and a reset of the ESP32 does not take the power off the
  board. Reasoned from how SD cards work, seen once, not tried again.
- **The pull-ups of the board are weak.** In the wiring diagnosis `CMD`, `D0`, `D1` and `DAT2`
  followed the pull-down of the ESP32-S3 (they read low), and its pull-up as well; only `D3` was
  held high. The card worked all the same, with the internal pull-ups of the ESP32-S3 switched on
  next to those of the board. So a line that "floats" tells nothing here, and the diagnosis no
  longer warns about it.
- **`DET` floated** in every run (it followed both pulls), so the driver went on without it. The
  user had it wired to GPIO8 on a breadboard. With a card in the slot a connected `DET` should be
  held high (4.7k to 3V, says the guide), so either that wire makes no contact or the board does
  something else than the guide says. Not sorted out: the level on the `DET` pin of the board has
  not been measured.
- The first attempt of that day stopped before the card was tried: the driver then took a low
  `DET` for an empty slot. Nothing was wrong with the wiring.

## Not verified yet

- `DET` held high with a card in the slot and held low without; taking the card out and putting
  it back; 1 bit; the fall-back to 20 MHz (it was not needed: this card took 40 MHz).
- Power off and on of the server with the card left in the slot. (After a reset it mounts without
  taking the card out: tried by the user, 2026-11-30.)
- What the wiring diagnosis shows for a board without 3V. "Held low" for that is reasoning.
- Without `DET` (as in these runs): what `mount()` and `isResponding()` do, and how long they take,
  when the slot is empty or the card is taken out. Reasoned in the code, not tried.
- The capacitor advice and what happens when a card is pushed in while the power is on.
