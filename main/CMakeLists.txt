# Edit following two lines to set component requirements (see docs)
set(COMPONENT_REQUIRES )

set(COMPONENT_PRIV_REQUIRES )

set(COMPONENT_SRCS 
"main.cpp" 
"../libs/hx711/src/HX711.cpp"
"../libs/CleanCore/src/crt_FromArduinoIDE.cpp"
"../libs/CleanRTOS/src/crt_MainInits.cpp" 

"../libs/esp_http_client/main/esp_http_client_example.c"

## TFT_.. some incompatible stuff, it seems, for esp32-c6
## perhaps easily fixed (some constant names?)
"../libs/TFT_eSPI/TFT_eSPI.cpp"
"../libs/TFT_eWidget/src/TFT_eWidget.cpp"
"../libs/TFT_eWidget/src/widgets/button/ButtonWidget.cpp"

# "../libs/esp_littlefs/src/esp_littlefs.c"
# "../libs/esp_littlefs/src/lfs_config.c"
# "../libs/esp_littlefs/src/littlefs_api.c"

## esp_littlefs lijkt niet helemaal compatible met esp32-c6 en/of zigbee..
## aan de andere kant lijkt er een joltwallet/littlefs standaard bij te zitten.
"../libs/LITTLEFS/src/esp_littlefs.c"
"../libs/LITTLEFS/src/lfs_util.c"
"../libs/LITTLEFS/src/littlefs_api.c"
"../libs/LITTLEFS/src/lfs.c"
"../libs/LITTLEFS/src/LITTLEFS.cpp"

#"../libs/hwlib/hwlib.cpp"
#"../libs/hwlib/peripherals/hwlib-glcd-oled.cpp"
#"../libs/hwlib/char-io/hwlib-ostream.cpp"

# Adafruit libs for driving SSD1306 OLED:
# "../libs/Adafruit_SSD1306/Adafruit_SSD1306.cpp"
# "../libs/Adafruit-GFX-Library/Adafruit_GFX.cpp"
# "../libs/Adafruit_BusIO/Adafruit_BusIO_Register.cpp"
# "../libs/Adafruit_BusIO/Adafruit_I2CDevice.cpp"
)

set(COMPONENT_ADD_INCLUDEDIRS 
"."
"../libs/CleanRTOS/src" 
"../libs/CleanRTOS/src/internals" 
"../libs/CleanRTOS/examples/AllWaitables"
"../libs/CleanRTOS/examples/Flag"
"../libs/CleanRTOS/examples/Queue"
"../libs/CleanRTOS/examples/Timer"
"../libs/CleanRTOS/examples/HelloWorld"
"../libs/CleanRTOS/examples/TwoTasks"
"../libs/CleanRTOS/examples/MutexSection"
"../libs/CleanRTOS/examples/Pool"
"../libs/CleanRTOS/examples/Handler"
"../libs/CleanRTOS/examples/Logger"
"../libs/CleanRTOS/examples/TenTasks"
"../libs/CleanRTOS_extraTests/examples/HasFired"
"../libs/CleanRTOS_extraTests/examples/Mutex"
"../libs/CleanRTOS_extraTests/examples/Queue2"
"../libs/CleanCore/src"
"../libs/CleanCore/examples/StdQueue"
"../libs/CleanCore/examples/Button"
"../libs/LaserGameUtils/src"
"../libs/LaserGameUtils/examples/ClockPin"
"../libs/hx711/src"
"../libs/hx711/tests"

# TFT_.. some incompatible stuff, it seems, for esp32-c6
"../libs/TFT_eSPI"
"../libs/TFT_eSPI/TFT_Drivers"
"../libs/TFT_eSPI/Fonts"
"../libs/TFT_eSPI/Extensions"
"../libs/TFT_eSPI/examples/480x320/Free_Font_Demo"
"../libs/TFT_eWidget/src"
"../libs/TFT_eWidget/src/widgets/button"
"../libs/TFT_eWidget/examples/Buttons/Button_demo"
"../libs/TFT_eSPI/examples/480x320/Touch_Controller_Demo"

#"../libs/esp_littlefs/src"

## esp_littlefs lijkt niet helemaal compatible met esp32-c6 en/of zigbee..
"../libs/LITTLEFS/src"
"../libs/LITTLEFS/examples/LITTLEFS_test"

"../libs/CleanGUI/src"
"../libs/CleanGUI/src/internals"
"../libs/CleanGUI_async/src"
"../libs/CleanGUI_async/src/internals"
"../libs/CleanGUI_extraTests/examples/Vec2"

"../libs/CleanGUI_for_TFT_eSPI/examples/Panel"
"../libs/CleanGUI_for_TFT_eSPI/examples/AsyncDisplay"
"../libs/CleanGUI_for_TFT_eSPI/examples/TouchscreenButton"
"../libs/CleanGUI_for_TFT_eSPI/examples/TouchscreenButtonGroup"
"../libs/CleanGUI_for_TFT_eSPI/examples/TouchscreenKeyboard"
"../libs/CleanGUI_for_TFT_eSPI/examples/Inputfield"
"../libs/CleanGUI_for_TFT_eSPI"

"../libs"
#"../libs/hwlib"
#"../libs/hwlib/core"
#"../libs/hwlib/graphics"
#"../libs/hwlib/pins"
#"../libs/hwlib/targets"
#"../libs/hwlib/peripherals"
#"../libs/hwlib/char-io"

# Belangrijk voor Arduino IDE code: de output van Serial Monitor
# wordt naar een van de USB-ports van je devkit gestuurd. 
# Als je toevallig programmeert via de andere, dan zie je niets.
#"../components/arduino-esp32/libraries/ESP32/examples/Analogread"
#"../components/arduino-esp32/libraries/WiFi/examples/WifiAccessPoint"
#"../components/arduino-esp32/libraries/WiFi/examples/WifiScan"
#"../components/arduino-esp32/libraries/LittleFS/examples/LITTLEFS_test"

"../apps/kopie_van_wifi_scan_example_van_esp_idf"
"../libs/esp_http_client/main"

"../apps/pong/pong"

# microSD card: the common interface, the driver per board, and their test apps
# (libs/SdCard/doc/SdCard.md)
"../libs/SdCard/src"
"../libs/SdCard/tests"
"../libs/SdCard_SpiLvc125a/src"
"../libs/SdCard_SpiLvc125a/tests/hello_SdCardSpiLvc125a"
"../libs/SdCard_SdioAdafruit4682/src"
"../libs/SdCard_SdioAdafruit4682/tests/hello_SdCardSdioAdafruit4682"
"../libs/SdCard_SdioAdafruit4682/tests/fill_SdCardSdioAdafruit4682"

# Sensor Grid apps (sensorgrid_v8) - listed first: latest crt_SensorGridPacket.h
"../apps/sensorgrid_v8/sensorgrid_common"
"../apps/sensorgrid_v8/server_v8/src"
"../apps/sensorgrid_v8/sensor_v8/src"
"../apps/sensorgrid_v8/client_v8/src"

# Sensor Grid apps (sensorgrid_v7)
"../apps/sensorgrid_v7/sensorgrid_common"
"../apps/sensorgrid_v7/server_v7/src"
"../apps/sensorgrid_v7/sensor_v7/src"
"../apps/sensorgrid_v7/client_v7/src"

# Sensor Grid apps (sensorgrid_v6)
"../apps/sensorgrid_v6/sensorgrid_common"
"../apps/sensorgrid_v6/server_v6/src"
"../apps/sensorgrid_v6/sensor_v6/src"
"../apps/sensorgrid_v6/client_v6/src"

# Sensor Grid apps (sensorgrid_v5)
"../apps/sensorgrid_v5/sensorgrid_common"
"../apps/sensorgrid_v5/server_v5/src"
"../apps/sensorgrid_v5/sensor_v5/src"
"../apps/sensorgrid_v5/client_v5/src"

# Sensor Grid apps (sensorgrid_v4)
"../apps/sensorgrid_v4/sensorgrid_common"
"../apps/sensorgrid_v4/server_v4/src"
"../apps/sensorgrid_v4/sensor_v4/src"
"../apps/sensorgrid_v4/client_v4/src"

# Sensor Grid apps (sensorgrid_v3)
"../apps/sensorgrid_v3/sensorgrid_common"
"../apps/sensorgrid_v3/server_v3/src"
"../apps/sensorgrid_v3/sensor_v3/src"
"../apps/sensorgrid_v3/client_v3/src"

# Sensor Grid apps (sensorgrid_v2)
"../apps/sensorgrid_v2/sensorgrid_common"
"../apps/sensorgrid_v2/server_v2/src"
"../apps/sensorgrid_v2/sensor_v2/src"
"../apps/sensorgrid_v2/client_v2/src"

# Sensor Grid apps (sensorgrid_v1)
"../apps/sensorgrid_v1/sensorgrid_common"
"../apps/sensorgrid_v1/server_v1/src"
"../apps/sensorgrid_v1/sensor_v1/src"
"../apps/sensorgrid_v1/client_v1/src"

#"../apps/TestHwLibGlcOled"
# Adafruit libs for driving SSD1306 OLED:
# "../libs/Adafruit_SSD1306"
# "../libs/Adafruit-GFX-Library"
# "../libs/Adafruit_BusIO"
# "../libs/Adafruit_SSD1306/examples/van_jan"
# "../libs/Adafruit_SSD1306/examples/ssd1306_128x32_i2c"
# "../libs/Adafruit_SSD1306/examples/ssd1306_128x64_i2c"
)

register_component()

# TFT_eSPI (a library from outside this project) writes to hardware registers through fixed
# addresses. With the compiler optimising for speed (-O2, sdkconfig.server since 2026-11-30)
# GCC reports those as "array subscript 0 is outside array bounds", and warnings are errors here.
# Switched off for that one file only.
set_source_files_properties("../libs/TFT_eSPI/TFT_eSPI.cpp" PROPERTIES COMPILE_OPTIONS "-Wno-array-bounds")

# App-selectie en sensor-id via CMake-cachevariabelen, gezet door build_server.bat /
# build_sensor.bat (en de .sh-varianten):
#   idf.py -D SENSORGRID_APP=server_v8|sensor_v8|client_v8|hello_sdcard_spi_lvc125a|hello_sdcard_sdio_adafruit4682
#                            |fill_sdcard_sdio_adafruit4682  ->  #define SENSORGRID_APP_<NAAM> 1
#   idf.py -D SENSORGRID_SENSOR_ID=<n>                       ->  #define SENSORGRID_SENSOR_ID <n>
#   idf.py -D SENSORGRID_MAT_ROWS=<r> -D SENSORGRID_MAT_COLS=<c>
#                                                            ->  #define SENSORGRID_MAT_ROWS/COLS (sensor_v8)
# Zonder deze variabelen geldt de handmatige selectie in main.cpp (en SENSOR_ID in sensor_v8_ino.h).
if(DEFINED SENSORGRID_APP AND NOT "${SENSORGRID_APP}" STREQUAL "")
    string(TOUPPER "${SENSORGRID_APP}" SENSORGRID_APP_UPPER)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE "SENSORGRID_APP_${SENSORGRID_APP_UPPER}=1")
    message(STATUS "sensorgrid app: ${SENSORGRID_APP}")
endif()
if(DEFINED SENSORGRID_SENSOR_ID AND NOT "${SENSORGRID_SENSOR_ID}" STREQUAL "")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE "SENSORGRID_SENSOR_ID=${SENSORGRID_SENSOR_ID}")
    message(STATUS "sensorgrid sensor id: ${SENSORGRID_SENSOR_ID}")
endif()
# Een lege waarde (-D SENSORGRID_MAT_ROWS=) betekent niet opgegeven; zo ruimen de buildscripts een
# waarde van een vorige build uit de CMake-cache op.
if(DEFINED SENSORGRID_MAT_ROWS AND NOT "${SENSORGRID_MAT_ROWS}" STREQUAL "")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE "SENSORGRID_MAT_ROWS=${SENSORGRID_MAT_ROWS}")
endif()
if(DEFINED SENSORGRID_MAT_COLS AND NOT "${SENSORGRID_MAT_COLS}" STREQUAL "")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE "SENSORGRID_MAT_COLS=${SENSORGRID_MAT_COLS}")
endif()
if(DEFINED SENSORGRID_MAT_ROWS AND NOT "${SENSORGRID_MAT_ROWS}" STREQUAL "" OR DEFINED SENSORGRID_MAT_COLS AND NOT "${SENSORGRID_MAT_COLS}" STREQUAL "")
    message(STATUS "sensorgrid mat: ${SENSORGRID_MAT_ROWS} rows (ADC) x ${SENSORGRID_MAT_COLS} cols (mux)")
endif()
