# godmode_sensorgrid
sensorgrid

## Bouwen en flashen (sensorgrid_v8)

Er zijn twee soorten borden, elk met een eigen build-map, eigen `sdkconfig` en eigen
partitietabel, zodat de ene of de andere build met één commando te starten is:

| Bord | Script | Build-map | sdkconfig | Partitietabel | Flash |
|---|---|---|---|---|---|
| server (ESP32-S3 N16R8) | `build_server.bat` / `build_server.sh` | `build_server/` | `sdkconfig.server` | `partitions_server_16mb.csv` (factory-app 6 MB) | 16 MB |
| sensormodule (ESP32-S3, 8 MB) | `build_sensor.bat` / `build_sensor.sh` | `build_sensor/` | `sdkconfig.sensor` | `partitions_sensor_8mb.csv` (factory-app 3 MB) | 8 MB |

```
build_server.bat [actie] [poort]              (Windows; laadt zelf %USERPROFILE%\esp54\esp-idf\export.bat)
./build_server.sh [actie] [poort]             (bash/WSL; laadt $IDF_EXPORT of ~/esp54/esp-idf/export.sh)
build_sensor.bat [actie] [poort] [sensor-id] [rows] [cols]
./build_sensor.sh [actie] [poort] [sensor-id] [rows] [cols]

actie: build (standaard) | flash | monitor | flash-monitor | size | menuconfig | fullclean
poort: standaard COM5 (server) / COM6 (sensor) op Windows, /dev/ttyACM0 / /dev/ttyACM1 in bash
rows cols: gebruikte rijen (TIA/ADC, max 8) en kolommen (mux, max 16) van de sensormat
```

Voorbeelden: `build_server.bat flash-monitor COM5`, `build_sensor.bat flash COM7 1` (sensor-id 1),
`build_sensor.bat flash COM7 1 7 6` (sensor-id 1 met mat v14: 7 rijen, 6 kolommen).

Hoe het werkt:

- De eerste keer (geen `sdkconfig.server` resp. `sdkconfig.sensor`) doet het script
  `idf.py set-target esp32s3` met `sdkconfig.defaults` (gemeenschappelijk: Arduino als component,
  FreeRTOS 1000 Hz, console op USB-JTAG, eigen partitietabel) plus `sdkconfig.server.defaults`
  of `sdkconfig.sensor.defaults` (flash-grootte en partitietabel). Daarna is de gegenereerde
  `sdkconfig.<type>` leidend (`menuconfig` bewerkt die); de defaults-bestanden staan in git, de
  gegenereerde sdkconfigs en build-mappen niet.
- De app wordt gekozen met de CMake-variabele `SENSORGRID_APP` (`server_v8` / `sensor_v8` /
  `client_v8`), die `main/CMakeLists.txt` omzet in `#define SENSORGRID_APP_<NAAM>`; `main/main.cpp`
  kiest daarmee het juiste `.ino`. Zonder die variabele geldt de handmatige selectie in `main.cpp`
  zoals vroeger.
- Het sensor-id komt via `SENSORGRID_SENSOR_ID` (derde argument) in `sensor_v8_ino.h`; zonder
  argument geldt de waarde in dat bestand.
- De gebruikte rijen en kolommen van de mat komen via `SENSORGRID_MAT_ROWS` / `SENSORGRID_MAT_COLS`
  (vierde en vijfde argument) in `sensor_v8_ino.h`. Rijen en kolommen zijn die van de mat en de
  elektronica (R1.. = TIA/ADC, C1.. = mux-kanaal); gebruikt zijn altijd de eerste. De sensor meet dan
  alleen die kolommen, zet de rest op 0 en stuurt rows/cols mee (`MatrixAppendix`,
  `crt_SensorGridPacket.h`). De website toont zo'n sensor zoals de mat, bekeken vanaf de sensorkant
  met de connector onder (R1 boven, C1 rechts, oneven kolommen een halve steek lager), en zet
  `rows`/`cols` in de frames van opnames en snapshots. Zonder deze argumenten, bij oudere sensoren
  en bij eerder opgeslagen bestanden zonder `rows`/`cols` blijft alles als voorheen: alle 8 x 16
  en de oude weergave (8 per rij). De waarden blijven altijd 128 lang in dezelfde volgorde, dus
  kalibraties en opnames houden per index hun betekenis.
- De componenten (o.a. `espressif/arduino-esp32`) worden bij de eerste build door de
  component-manager gedownload naar `managed_components/` (vergt internet).

De webinhoud van server_v8 (`crt_Grid*.h`) wordt ontwikkeld en getest in
`../TmpWindowsWebsiteTest/` (zie de README daar) en met `sync_headers.py inject` in de headers gezet.
