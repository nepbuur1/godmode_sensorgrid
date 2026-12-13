#!/usr/bin/env bash
# build_sdcard_test.sh - bouwt en flasht de test-app van een microSD-boardje voor de ESP32-S3
# (bash/WSL-variant van build_sdcard_test.bat). Zie libs/SdCard/doc/SdCard.md.
#
# gebruik:  ./build_sdcard_test.sh <boardje> [actie] [poort] [test]
#   boardje: spi_lvc125a        5V-module met AMS1117 + 74LVC125A, SPI   (libs/SdCard_SpiLvc125a)
#            sdio_adafruit4682  Adafruit 4682 breakout (alleen 3V), SDIO (libs/SdCard_SdioAdafruit4682)
#   actie:   build (standaard) | flash | monitor | flash-monitor | size | fullclean
#   poort:   seriele poort van de devkit, standaard /dev/ttyACM0
#            (in WSL eerst het USB-apparaat koppelen: usbipd attach --wsl --busid <BUSID>)
#   test:    hello (standaard)  korte test: aanmelden, eigenschappen, kleine bestanden, snelheid
#            fill               vultest: de kaart volschrijven met bestanden van 40 MB, alles
#                               teruglezen en vergelijken; duurt lang (16 GB: ruim een uur).
#                               Alleen voor sdio_adafruit4682.
#
# LET OP: de test schrijft op de kaart: hello.txt in de hoofdmap (blijft staan) en twee
# tijdelijke testbestanden (speed.bin, big4mb.bin; worden weer verwijderd).
# De vultest schrijft de kaart VOL in zijn eigen map filltest (andere bestanden blijven staan),
# ruimt die map op als alles klopt en zet de uitslag in filltest_result.txt.
# Na de test staat de test-app op de devkit: flash daarna de server weer met ./build_server.sh flash.
#
# De ESP-IDF-omgeving wordt geladen uit $IDF_EXPORT (standaard ~/esp54/esp-idf/export.sh).
set -euo pipefail

BOARD="${1:-}"
ACTION="${2:-build}"
PORT="${3:-/dev/ttyACM0}"
TEST="${4:-hello}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
IDF_EXPORT="${IDF_EXPORT:-$HOME/esp54/esp-idf/export.sh}"

case "$BOARD" in
  spi_lvc125a|sdio_adafruit4682) ;;
  *) echo "[build_sdcard_test] kies een boardje: spi_lvc125a of sdio_adafruit4682" >&2; exit 2 ;;
esac
BUILD_NAME="build_sdcard_$BOARD"
case "$TEST" in
  hello) ;;
  fill)
    if [ "$BOARD" != "sdio_adafruit4682" ]; then
      echo "[build_sdcard_test] de vultest (fill) is er alleen voor sdio_adafruit4682" >&2; exit 2
    fi
    BUILD_NAME="build_sdcard_${BOARD}_fill" ;;
  *) echo "[build_sdcard_test] kies een test: hello of fill" >&2; exit 2 ;;
esac

if [ ! -f "$IDF_EXPORT" ]; then
  echo "[build_sdcard_test] ESP-IDF niet gevonden: $IDF_EXPORT" >&2
  exit 1
fi
# shellcheck disable=SC1090
. "$IDF_EXPORT" >/dev/null

cd "$HERE"
COMMON=(-B "$HERE/$BUILD_NAME" -D "SDKCONFIG=$HERE/sdkconfig.server"
        -D "SDKCONFIG_DEFAULTS=$HERE/sdkconfig.defaults;$HERE/sdkconfig.server.defaults"
        -D "SENSORGRID_APP=${TEST}_sdcard_$BOARD")

if [ ! -f "$HERE/sdkconfig.server" ]; then
  echo "[build_sdcard_test] eerste keer: set-target esp32s3 met sdkconfig.defaults + sdkconfig.server.defaults"
  idf.py "${COMMON[@]}" set-target esp32s3
fi

case "$ACTION" in
  build)         idf.py "${COMMON[@]}" build ;;
  flash)         idf.py "${COMMON[@]}" -p "$PORT" flash ;;
  monitor)       idf.py "${COMMON[@]}" -p "$PORT" monitor ;;
  flash-monitor) idf.py "${COMMON[@]}" -p "$PORT" flash monitor ;;
  size)          idf.py "${COMMON[@]}" size ;;
  fullclean)     idf.py "${COMMON[@]}" fullclean ;;
  *) echo "[build_sdcard_test] onbekende actie: $ACTION" >&2; exit 2 ;;
esac
