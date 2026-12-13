// by Marius Versteegen, 2023

// Demonstration of how to switch between building a program from 
// ESP_IDF and Arduino_IDE

// This main.cpp file wraps an Arduino IDE .ino file, such that it can be
// built by the ESP_IDF.

// Important: Update the CMakeLists file in the same folder as this main.cpp file
// (the folder "main", that is) to make sure that every dependency can be built. 
// For convenience, I have stored the CMakeLists file in the extra folder, such that
// it can be copied (from).

#include <Arduino.h> // Only needed if Arduino compatible libraries are used.
#include <crt_CleanRTOS.h>
#include <crt_Logger.h>

namespace crt
{
	// Create a "global" logger object within namespace crt.
	// Pressing (and releasing) a button between this pin and GND dumps the latest logs to serial monitor.
	// GPIO41: a free, ordinary GPIO on the ESP32-S3 (GPIO22 does not exist on the S3).
	const unsigned int pinButtonDump = 41;
	Logger<100> theLogger("Logger", 2 /*priority*/, ARDUINO_RUNNING_CORE, pinButtonDump);
	ILogger& logger = theLogger; // Global logger instance used by CleanGUI components.

	// Critical section mutex required by TaskCriticalSection (used by HX711 lib).
	portMUX_TYPE criticalSectionMutex = portMUX_INITIALIZER_UNLOCKED;
}

// Voorbeeld van een kopie van een voorbeeld uit de ESP-IDF
//#define CONFIG_EXAMPLE_SCAN_LIST_SIZE 20  // Dit blijkt nodig voor kopie_van_scan_example
//#include <kopie_van_scan_example.h>

//#include <esp_http_client_example.h>

// Selecteer onderstaand de .ino van je applicatie
// **** CleanRTOS Core Tests ****
//#include <HelloWorld.ino>    					// For initial test.
//#include <TwoTasks.ino>
//#include <TenTasks.ino>						// Tip: Vergelijk dit voorbeeld met het Handler.ino voorbeeld!
//#include <Flag.ino>
//#include <Queue.ino>
//#include <Timer.ino>							// 5.1 test ok op c6/zigbee
//#include <MutexSection.ino>
//#include <Pool.ino>
//#include <HasFired.ino>
//#include <AllWaitables.ino>					// 5.1 test ok op c6/zigbee

// **** CleanRTOS Tools Tests ****
//#include <Logger.ino>
//#include <Handler.ino>
//#include <ClockPin.ino>						// 5.1 test ok op c6/zigbee

// **** .CleanGUI related Tests ****
//#include <Vec2.ino>
//#include <Panel.ino>
//#include <Button_demo.ino>
//#include <AsyncDisplay.ino>
//#include <Free_Font_Demo.ino>
//#include "TestButton.ino"
//#include <TouchscreenButton.ino>
//#include <TouchscreenButtonGroup.ino>
//#include <TouchscreenKeyboard.ino>
//#include <Inputfield.ino>
//#include <Pong2.ino>

// **** Test of thirdparty libs CleanGUI depends on ****
//#include <LITTLEFS_test.ino>
//void touch_calibrate();
//#include <Touch_Controller_Demo.ino>

// **** Arduino IDE Examples ****
//#include <AnalogRead.ino>
// kopieer voor gebruik van wifi examples van de ArduinoIDE 
// de inhoud van main_for_wifi_scan_ard_ide_with_nvs.cpp naar main.cpp

// **** Arduino IDE third party lib examples ****
// ssd1306 oled related
//#include <oled_example.ino> // van jan
//#include <ssd1306_128x64_i2c.ino>
//#include <crt_TestWeightScale_hx711.h>

// Examples gekopieerd uit esp-idf examples:

#include "nvs_flash.h" // nodig voor WIFI functionaliteit via Arduino IDE

// **** Sensor Grid apps (sensorgrid_v1) ****
//#include <server_v1.ino>
//#include <sensor_v1.ino>
//#include <client_v1.ino>

// **** Sensor Grid apps (sensorgrid_v2) ****
//#include <server_v2.ino>
//#include <sensor_v2.ino>
//#include <client_v2.ino>

// **** Sensor Grid apps (sensorgrid_v3) ****
//#include <server_v3.ino>
//#include <sensor_v3.ino>
//#include <client_v3.ino>

// **** Sensor Grid apps (sensorgrid_v5) ****
//#include <server_v5.ino>
//#include <sensor_v5.ino>
//#include <client_v5.ino>

// **** Test apps van de microSD-kaart, een per boardje (libs/SdCard/doc/SdCard.md) ****
// Ook te kiezen met build_sdcard_test.bat (idf.py -D SENSORGRID_APP=hello_sdcard_..., zie het blok hieronder).
//#include <hello_SdCardSpiLvc125a.ino>
//#include <hello_SdCardSdioAdafruit4682.ino>

// **** Sensor Grid apps (sensorgrid_v8) ****
// Selectie via build_server.bat / build_sensor.bat (idf.py -D SENSORGRID_APP=server_v8|sensor_v8|
// client_v8|hello_sdcard_spi_lvc125a|hello_sdcard_sdio_adafruit4682, zie main/CMakeLists.txt). Zonder die
// variabele geldt de handmatige keuze hieronder.
#if defined(SENSORGRID_APP_SERVER_V8)
#include <server_v8.ino>
#elif defined(SENSORGRID_APP_SENSOR_V8)
#include <sensor_v8.ino>
#elif defined(SENSORGRID_APP_CLIENT_V8)
#include <client_v8.ino>
#elif defined(SENSORGRID_APP_HELLO_SDCARD_SPI_LVC125A)
#include <hello_SdCardSpiLvc125a.ino>
#elif defined(SENSORGRID_APP_HELLO_SDCARD_SDIO_ADAFRUIT4682)
#include <hello_SdCardSdioAdafruit4682.ino>
#elif defined(SENSORGRID_APP_FILL_SDCARD_SDIO_ADAFRUIT4682)
#include <fill_SdCardSdioAdafruit4682.ino>
#else
#include <server_v8.ino>
//#include <sensor_v8.ino>
//#include <client_v8.ino>
#endif

// **** Sensor Grid apps (sensorgrid_v7) ****
//#include <server_v7.ino>
//#include <sensor_v7.ino>
//#include <client_v7.ino>

// **** Sensor Grid apps (sensorgrid_v6) ****
//#include <server_v6.ino>
//#include <sensor_v6.ino>
//#include <client_v6.ino>

// **** Sensor Grid apps (sensorgrid_v4) ****
//#include <server_v4.ino>
//#include <sensor_v4.ino>
//#include <client_v4.ino>

//------------------------------------
// Above, you can copy or include the contents of .ino examples from the arduino IDE.
// The only thing is: you may have to forward declare functions or change the order
// of functions, such that they're known before being called.
// (apparrently the esp IDF compiler is a bit less smart in that respect than the
// compiler used in the Arduino IDE)

extern "C" {
	void app_main();
}

void app_main(void)
{
	// Initialisatie van NVS, nodig voor WIFI functionaliteit
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

	#ifdef CONFIG_EXAMPLE_HTTP_ENDPOINT
		http_client_setup();
	#else
		setup();
	#endif

	for(;;)
	{
		#ifdef CONFIG_EXAMPLE_HTTP_ENDPOINT
			http_client_loop();
		#else
			loop();
		#endif
		//yield();
		vTaskDelay(1);  // prevent the watchdog timer to kick in for this thread.
	}
}

//# google:
//#how to add littlefs component to esp32 build ?