@echo off
setlocal
rem build_sdcard_test.bat - bouwt en flasht de test-app van een microSD-boardje voor de
rem ESP32-S3 (de server-devkit, 16 MB flash). Zie libs/SdCard/doc/SdCard.md.
rem
rem gebruik:  build_sdcard_test.bat <boardje> [actie] [poort] [test]
rem   boardje: spi_lvc125a        5V-module met AMS1117 + 74LVC125A, SPI   (libs/SdCard_SpiLvc125a)
rem            sdio_adafruit4682  Adafruit 4682 breakout (alleen 3V), SDIO (libs/SdCard_SdioAdafruit4682)
rem   actie:   build (standaard) | flash | monitor | flash-monitor | size | fullclean
rem   poort:   COM-poort van de devkit, standaard COM5
rem   test:    hello (standaard)  korte test: aanmelden, eigenschappen, kleine bestanden, snelheid
rem            fill               vultest: de kaart volschrijven met bestanden van 40 MB, alles
rem                               teruglezen en vergelijken; duurt lang (16 GB: ruim een uur).
rem                               Alleen voor sdio_adafruit4682.
rem
rem voorbeelden:  build_sdcard_test.bat sdio_adafruit4682
rem               build_sdcard_test.bat spi_lvc125a flash-monitor COM5
rem               build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM12 fill
rem
rem LET OP: de test schrijft op de kaart: hello.txt in de hoofdmap (blijft staan) en twee
rem tijdelijke testbestanden (speed.bin, big4mb.bin; worden weer verwijderd).
rem De vultest schrijft de kaart VOL in zijn eigen map filltest (andere bestanden blijven staan),
rem ruimt die map op als alles klopt en zet de uitslag in filltest_result.txt.
rem Na de test staat de test-app op de devkit: flash daarna de server weer met build_server.bat flash.
rem
rem De ESP-IDF-omgeving (esp54) wordt hier zelf geladen; de app wordt gekozen via
rem -D SENSORGRID_APP=<test>_sdcard_<boardje> (zie main/CMakeLists.txt en main/main.cpp).
rem Eigen build-map build_sdcard_<boardje> (vultest: build_sdcard_<boardje>_fill); sdkconfig.server en partitions_server_16mb.csv
rem worden gedeeld met de server.

set BOARD=%~1
if "%BOARD%"=="spi_lvc125a" goto boardok
if "%BOARD%"=="sdio_adafruit4682" goto boardok
echo [build_sdcard_test] kies een boardje: spi_lvc125a of sdio_adafruit4682
exit /b 2
:boardok
set ACTION=%~2
if "%ACTION%"=="" set ACTION=build
set PORT=%~3
if "%PORT%"=="" set PORT=COM5
set TEST=%~4
if "%TEST%"=="" set TEST=hello
if "%TEST%"=="hello" goto testok
if "%TEST%"=="fill" if "%BOARD%"=="sdio_adafruit4682" goto testok
echo [build_sdcard_test] kies een test: hello, of fill (alleen voor sdio_adafruit4682)
exit /b 2
:testok

set HERE=%~dp0
set HERE=%HERE:\=/%
set BUILD_DIR=%HERE%build_sdcard_%BOARD%
if "%TEST%"=="fill" set BUILD_DIR=%HERE%build_sdcard_%BOARD%_fill
set SDKCONFIG=%HERE%sdkconfig.server
set DEFAULTS=%HERE%sdkconfig.defaults;%HERE%sdkconfig.server.defaults
set IDF_EXPORT=%USERPROFILE%\esp54\esp-idf\export.bat

cd /d "%~dp0"
if not exist "%IDF_EXPORT%" (
  echo [build_sdcard_test] ESP-IDF niet gevonden: %IDF_EXPORT%
  exit /b 1
)
call "%IDF_EXPORT%" >nul 2>&1
if errorlevel 1 (
  echo [build_sdcard_test] export.bat mislukt
  exit /b 1
)

set COMMON=-B "%BUILD_DIR%" -D SDKCONFIG="%SDKCONFIG%" -D SDKCONFIG_DEFAULTS="%DEFAULTS%" -D SENSORGRID_APP=%TEST%_sdcard_%BOARD%

if not exist "%HERE%sdkconfig.server" (
  echo [build_sdcard_test] eerste keer: set-target esp32s3 met %DEFAULTS%
  idf.py %COMMON% set-target esp32s3
  if errorlevel 1 exit /b 1
)

if "%ACTION%"=="build"         goto build
if "%ACTION%"=="flash"         goto flash
if "%ACTION%"=="monitor"       goto monitor
if "%ACTION%"=="flash-monitor" goto flashmonitor
if "%ACTION%"=="size"          goto size
if "%ACTION%"=="fullclean"     goto fullclean
echo [build_sdcard_test] onbekende actie: %ACTION%
exit /b 2

:build
idf.py %COMMON% build
exit /b %errorlevel%
:flash
idf.py %COMMON% -p %PORT% flash
exit /b %errorlevel%
:monitor
idf.py %COMMON% -p %PORT% monitor
exit /b %errorlevel%
:flashmonitor
idf.py %COMMON% -p %PORT% flash monitor
exit /b %errorlevel%
:size
idf.py %COMMON% size
exit /b %errorlevel%
:fullclean
idf.py %COMMON% fullclean
exit /b %errorlevel%
