// by Marius Versteegen, 2025

#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <crt_SensorGridPacket.h>
#include "crt_SilentDropWebServer.h"
#include "crt_IndexHtml.h"
#include "crt_HomeHtml.h"
#include "crt_GridHtml.h"
#include "crt_GridCss.h"
#include "crt_Grid3D.h"
#include "crt_GridRecPlay.h"
#include "crt_GridRecChart.h"
#include "crt_GridSnapshot.h"
#include "crt_GridMeasInfo.h"
#include "crt_GridHistogram.h"
#include "crt_GridPlot.h"
#include "crt_GridCircle.h"
#include "crt_GridLoadcell.h"
#include "crt_GridAutoCalib.h"
#include "crt_GridAutoCalibUi.h"
#include "crt_AccountWeb.h"

// Which microSD board is connected to the server: exactly one of the two lines below.
// Both drivers offer the same interface (crt::ISdCard, libs/SdCard/doc/SdCard.md), so this
// choice and the pins further down are all that differs.
//#define SERVER_SDCARD_SPI_LVC125A          // the 5V module with AMS1117 + 74LVC125A, SPI
#define SERVER_SDCARD_SDIO_ADAFRUIT4682      // the Adafruit 4682 breakout (3V only), SDIO 4 bit

#if defined(SERVER_SDCARD_SPI_LVC125A) == defined(SERVER_SDCARD_SDIO_ADAFRUIT4682)
#error "Choose exactly one microSD board: SERVER_SDCARD_SPI_LVC125A or SERVER_SDCARD_SDIO_ADAFRUIT4682"
#endif
#if defined(SERVER_SDCARD_SDIO_ADAFRUIT4682)
#include <crt_SdCardSdioAdafruit4682.h>
#else
#include <crt_SdCardSpiLvc125a.h>
#endif
#include "crt_SdStore.h"
#include "crt_GridSd.h"
#include "crt_GridStatus.h"
#include "crt_GridCalFiles.h"
#include "crt_GridUserMode.h"
#include "crt_GridPrepare.h"

// Define USE_TIMED_DISCOVERY to use time-based discovery (10s window).
// Undefine to revert to the v5 behaviour of waiting for a fixed sensor count.
#define USE_TIMED_DISCOVERY

namespace crt
{
	class ServerNode
	{
	private:
		static const uint8_t MAX_SENSORS = 8;
		static const uint8_t MAX_POLL_RETRIES = 5;
		static const unsigned long DISCOVER_INTERVAL_MS = 500;
		static const unsigned long DATA_TIMEOUT_MS = 200;
		static const unsigned long LED_FLASH_INTERVAL_MS = 500;
		static const unsigned long DISCOVER_WINDOW_MS = 10000;

		// Root admin password reset: hold BOOT for ROOT_RESET_HOLD_MS within the first
		// ROOT_RESET_WINDOW_MS after start-up. (Holding BOOT while the chip comes out of reset
		// would start the ROM download mode instead, since GPIO0 is a strapping pin.)
		static const uint8_t BOOT_PIN = 0;
		static const unsigned long ROOT_RESET_WINDOW_MS = 10000;
		static const unsigned long ROOT_RESET_HOLD_MS = 2000;
		static const unsigned long ROOT_RESET_LED_MS = 1500;

#if defined(SERVER_SDCARD_SDIO_ADAFRUIT4682)
		// Adafruit 4682 breakout over SDIO with 4 data lines, as in its test app
		// (libs/SdCard_SdioAdafruit4682); fed from 3V3, never from 5V. CLK, CMD, D0 and D3 are on
		// the pins of SCK, MOSI, MISO and CS of the other board. 40 MHz; the driver falls back to
		// 20 MHz when the card does not get through the initialisation at that speed.
		static constexpr SdCardSdioAdafruit4682::Pins SD_PINS = {
			GPIO_NUM_12,   // clk : CLK
			GPIO_NUM_11,   // cmd : CMD
			GPIO_NUM_13,   // d0  : D0
			GPIO_NUM_14,   // d1  : D1
			GPIO_NUM_9,    // d2  : DAT2
			GPIO_NUM_10,   // d3  : D3
			GPIO_NUM_8,    // det : DET
		};
		static const int SD_BUS_WIDTH_BITS = 4;
		static const int SD_FREQ_KHZ = SDMMC_FREQ_HIGHSPEED;
#else
		// 74LVC125A module on the SPI2 (FSPI) IO_MUX pins, as in its test app
		// (libs/SdCard_SpiLvc125a); fed from 5V. 20 MHz: higher makes the driver switch the card
		// to high-speed mode, which the tested cards refuse (see SdCard_SpiLvc125a.md).
		static const gpio_num_t SD_PIN_CS   = GPIO_NUM_10;
		static const gpio_num_t SD_PIN_MOSI = GPIO_NUM_11;
		static const gpio_num_t SD_PIN_SCLK = GPIO_NUM_12;
		static const gpio_num_t SD_PIN_MISO = GPIO_NUM_13;
		static const int SD_FREQ_KHZ = SDMMC_FREQ_DEFAULT;
#endif

		enum class State : uint8_t
		{
			DISCOVERING,
			POLLING,
			WAITING_DATA,
		};

		struct SensorState
		{
			bool registered;
			bool seen;
			uint8_t id;
			uint8_t mac[6];
			bool peerAdded;
			uint16_t measurements[MEASUREMENT_COUNT];
			uint8_t measurementCount;
			unsigned long lastSeenMs;
			bool hasLoadcell;
			int32_t loadcellRaw;
			bool snapshotRequested;
			uint8_t matRows;   // used rows/columns of the mat (MatrixAppendix); 0 = not given
			uint8_t matCols;
			uint16_t drops;   // how often the sensor was marked unregistered (no answer to POLL)
		};

		const char* apSsid;
		const char* apPass;
		int apChannel;
		uint8_t expectedSensorCount;
		SilentDropWebServer server;   // lets go of a connection without a request after 0.3 s
		AccountWeb accounts;
#if defined(SERVER_SDCARD_SDIO_ADAFRUIT4682)
		SdCardSdioAdafruit4682 sdCard;
#else
		SdCardSpiLvc125a sdCard;
#endif
		SdStore sdStore;   // after sdCard: it keeps a reference to it

		unsigned long bootPressedMs;     // 0 = BOOT not pressed
		bool rootResetDone;
		unsigned long rootResetLedUntilMs;

		State currentState;
		uint8_t currentPollIndex;
		uint8_t pollRetryCount;
		unsigned long stateEnteredMs;
		unsigned long lastDiscoverMs;
		unsigned long lastLedToggleMs;
		bool ledOn;
		unsigned long initMs;

		uint8_t registeredIds[MAX_SENSORS];
		uint8_t registeredCount;

		SensorState sensors[MAX_SENSORS + 1]; // indexed 1..MAX_SENSORS

		// Static callback data (set by ESP-NOW callbacks, read by update())
		static volatile bool newRegisterReceived;
		static volatile uint8_t receivedRegisterSensorId;
		static volatile uint8_t receivedRegisterMac[6];

		static volatile bool newDataReceived;

		// Multi-packet reassembly state
		static const uint16_t MAX_REASSEMBLY_SIZE = 500;
		static uint8_t reassemblyBuffer[MAX_REASSEMBLY_SIZE];
		static volatile uint8_t dataPacketsReceived;
		static volatile uint8_t dataPacketsExpected;
		static volatile uint16_t reassemblyBytesReceived;
		static volatile uint8_t reassemblySensorId;

		static constexpr uint8_t BROADCAST_ADDRESS[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

		// --- ESP-NOW callbacks ---

		static void onDataRecv(const esp_now_recv_info_t* info,
							   const uint8_t* incomingData, int len)
		{
			if (len < 1) return;
			MessageType msgType = static_cast<MessageType>(incomingData[0]);

			switch (msgType)
			{
				case MessageType::REGISTER:
				{
					if (len >= (int)sizeof(RegisterPacket))
					{
						RegisterPacket pkt;
						memcpy(&pkt, incomingData, sizeof(pkt));
						receivedRegisterSensorId = pkt.sensorId;
						memcpy((void*)receivedRegisterMac, info->src_addr, 6);
						newRegisterReceived = true;
						ESP_LOGI("ServerNode", "[ESP-NOW] REGISTER from sensor %u", pkt.sensorId);
					}
					break;
				}
				case MessageType::DATA:
				{
					if (len >= 5)
					{
						DataPacket pkt;
						size_t copyLen = len < (int)sizeof(DataPacket) ? len : sizeof(DataPacket);
						memcpy(&pkt, incomingData, copyLen);

						if (pkt.packetIndex == 0)
						{
							// Start new reassembly
							reassemblySensorId = pkt.sensorId;
							dataPacketsExpected = pkt.totalPackets;
							dataPacketsReceived = 0;
							reassemblyBytesReceived = 0;
						}

						if (pkt.sensorId == reassemblySensorId &&
							pkt.packetIndex == dataPacketsReceived)
						{
							uint16_t offset = reassemblyBytesReceived;
							if (offset + pkt.payloadSize <= MAX_REASSEMBLY_SIZE)
							{
								memcpy(reassemblyBuffer + offset, pkt.payload, pkt.payloadSize);
								reassemblyBytesReceived += pkt.payloadSize;
							}
							dataPacketsReceived++;

							ESP_LOGI("ServerNode", "[ESP-NOW] DATA from sensor %u, pkt %u/%u (%u bytes)",
									 pkt.sensorId, pkt.packetIndex + 1, pkt.totalPackets, pkt.payloadSize);

							if (dataPacketsReceived >= dataPacketsExpected)
							{
								newDataReceived = true;
							}
						}
					}
					break;
				}
				default:
					break;
			}
		}

		static void onDataSent(const uint8_t* mac_addr, esp_now_send_status_t status)
		{
			if (status != ESP_NOW_SEND_SUCCESS)
			{
				ESP_LOGW("ServerNode", "Send failed");
			}
		}

		// --- Helper methods ---

		void ensureSensorPeer(uint8_t sensorId)
		{
			SensorState& s = sensors[sensorId];
			if (!s.peerAdded && s.registered)
			{
				esp_now_peer_info_t peer = {};
				memcpy(peer.peer_addr, s.mac, 6);
				peer.channel = apChannel;
				peer.encrypt = false;
				esp_now_add_peer(&peer);
				s.peerAdded = true;
			}
		}

		void broadcastDiscover()
		{
			DiscoverPacket disc;
			disc.messageType = MessageType::DISCOVER;
			esp_now_send(BROADCAST_ADDRESS, (uint8_t*)&disc, sizeof(disc));
			ESP_LOGI("ServerNode", "Broadcast DISCOVER (%u/%u registered)",
					 registeredCount, expectedSensorCount);
		}

		void processRegister()
		{
			if (!newRegisterReceived) return;
			newRegisterReceived = false;

			uint8_t id = receivedRegisterSensorId;
			if (id < 1 || id > MAX_SENSORS) return;

			if (!sensors[id].registered)
			{
				sensors[id].registered = true;
				sensors[id].id = id;
				memcpy(sensors[id].mac, (const void*)receivedRegisterMac, 6);
				sensors[id].peerAdded = false;

				registeredIds[registeredCount] = id;
				registeredCount++;

				ESP_LOGI("ServerNode", "Registered sensor %u (%u/%u) MAC=%02X:%02X:%02X:%02X:%02X:%02X",
						 id, registeredCount, expectedSensorCount,
						 sensors[id].mac[0], sensors[id].mac[1], sensors[id].mac[2],
						 sensors[id].mac[3], sensors[id].mac[4], sensors[id].mac[5]);
			}
		}

		bool anySensorMissing()
		{
			if (registeredCount < expectedSensorCount) return true;
			for (uint8_t i = 0; i < registeredCount; i++)
			{
				if (!sensors[registeredIds[i]].registered) return true;
			}
			return false;
		}

		void checkRootReset()
		{
			unsigned long now = millis();
			if (rootResetDone || now - initMs >= ROOT_RESET_WINDOW_MS) return;
			if (digitalRead(BOOT_PIN) == HIGH)
			{
				bootPressedMs = 0;
				return;
			}
			if (bootPressedMs == 0)
			{
				bootPressedMs = now;
			}
			else if (now - bootPressedMs >= ROOT_RESET_HOLD_MS)
			{
				rootResetDone = true;
				accounts.resetRootPassword();
				rootResetLedUntilMs = now + ROOT_RESET_LED_MS;
			}
		}

		void updateLed()
		{
			if (rootResetLedUntilMs != 0)
			{
				// Blue: root admin password was reset
				if ((long)(millis() - rootResetLedUntilMs) < 0)
				{
					neopixelWrite(RGB_BUILTIN, 0, 0, 40);
					ledOn = true;
					return;
				}
				rootResetLedUntilMs = 0;
			}
			if (currentState == State::DISCOVERING)
			{
				unsigned long now = millis();
				if (now - lastLedToggleMs >= LED_FLASH_INTERVAL_MS)
				{
					lastLedToggleMs = now;
					ledOn = !ledOn;
#ifdef USE_TIMED_DISCOVERY
					bool withinWindow = (now - initMs < DISCOVER_WINDOW_MS);
					if (withinWindow)
					{
						// Green flash during discovery window
						neopixelWrite(RGB_BUILTIN, 0, ledOn ? 20 : 0, 0);
					}
					else
					{
						// Red flash after window expired with no sensors
						neopixelWrite(RGB_BUILTIN, ledOn ? 20 : 0, 0, 0);
					}
#else
					// Original v5 behaviour: red flash while waiting for sensors
					neopixelWrite(RGB_BUILTIN, ledOn ? 20 : 0, 0, 0);
#endif
				}
			}
			else
			{
				if (ledOn)
				{
					neopixelWrite(RGB_BUILTIN, 0, 0, 0);
					ledOn = false;
				}
			}
		}

		// --- State handlers ---

		void handleDiscovering()
		{
			processRegister();

			unsigned long now = millis();
			if (now - lastDiscoverMs >= DISCOVER_INTERVAL_MS)
			{
				lastDiscoverMs = now;
				broadcastDiscover();
			}

#ifdef USE_TIMED_DISCOVERY
			bool windowExpired = (now - initMs >= DISCOVER_WINDOW_MS);
			if (windowExpired && registeredCount >= 1)
			{
				ESP_LOGI("ServerNode",
						 "Discovery window elapsed, %u sensor(s) registered, starting POLL cycle",
						 registeredCount);
				currentPollIndex = 0;
				currentState = State::POLLING;
			}
			// If all expected sensors arrived early, no need to wait
			if (registeredCount >= expectedSensorCount)
			{
				ESP_LOGI("ServerNode",
						 "All %u sensors registered early, starting POLL cycle",
						 expectedSensorCount);
				currentPollIndex = 0;
				currentState = State::POLLING;
			}
#else
			if (registeredCount >= expectedSensorCount)
			{
				ESP_LOGI("ServerNode", "All %u sensors registered, starting POLL cycle",
						 expectedSensorCount);
				currentPollIndex = 0;
				currentState = State::POLLING;
			}
#endif
		}

		void handlePolling()
		{
			processRegister();

			// Cycle complete?
			if (currentPollIndex >= registeredCount)
			{
				if (anySensorMissing())
				{
					broadcastDiscover();
				}
				currentPollIndex = 0;
			}

			// Skip unregistered sensors
			while (currentPollIndex < registeredCount &&
				   !sensors[registeredIds[currentPollIndex]].registered)
			{
				currentPollIndex++;
			}

			if (currentPollIndex >= registeredCount)
			{
				// All unregistered, broadcast and reset
				broadcastDiscover();
				currentPollIndex = 0;
				return;
			}

			uint8_t sensorId = registeredIds[currentPollIndex];
			ensureSensorPeer(sensorId);

			PollPacket poll;
			poll.messageType = MessageType::POLL;
			poll.sensorId = sensorId;

			newDataReceived = false;
			esp_now_send(sensors[sensorId].mac, (uint8_t*)&poll, sizeof(poll));

			pollRetryCount = 0;
			stateEnteredMs = millis();
			currentState = State::WAITING_DATA;
		}

		void handleWaitingData()
		{
			processRegister();

			if (newDataReceived)
			{
				newDataReceived = false;
				uint8_t expectedId = registeredIds[currentPollIndex];

				if (reassemblySensorId == expectedId)
				{
					const uint16_t measBytes = MEASUREMENT_COUNT * sizeof(uint16_t);
					const uint16_t expectedTotal = measBytes + sizeof(LoadcellAppendix);

					uint8_t count = MEASUREMENT_COUNT;
					if (reassemblyBytesReceived < measBytes)
					{
						count = reassemblyBytesReceived / sizeof(uint16_t);
					}
					if (count > MEASUREMENT_COUNT) count = MEASUREMENT_COUNT;

					memcpy(sensors[expectedId].measurements, reassemblyBuffer,
						   count * sizeof(uint16_t));
					sensors[expectedId].measurementCount = count;
					sensors[expectedId].lastSeenMs = millis();
					sensors[expectedId].seen = true;

					// Extract loadcell appendix if present
					if (reassemblyBytesReceived >= expectedTotal)
					{
						LoadcellAppendix lc;
						memcpy(&lc, reassemblyBuffer + measBytes, sizeof(LoadcellAppendix));
						sensors[expectedId].hasLoadcell = (lc.hasLoadcell != 0);
						sensors[expectedId].loadcellRaw = lc.rawValue;
					}
					else
					{
						sensors[expectedId].hasLoadcell = false;
						sensors[expectedId].loadcellRaw = 0;
					}

					// Extract snapshot appendix if present
					const uint16_t expectedWithSnapshot = expectedTotal + sizeof(SnapshotAppendix);
					if (reassemblyBytesReceived >= expectedWithSnapshot)
					{
						SnapshotAppendix snap;
						memcpy(&snap, reassemblyBuffer + expectedTotal, sizeof(SnapshotAppendix));
						sensors[expectedId].snapshotRequested = (snap.snapshotRequested != 0);
					}
					else
					{
						sensors[expectedId].snapshotRequested = false;
					}

					// Extract matrix appendix if present (older sensor firmware sends none: then
					// rows/cols count as not given and the website shows the old full layout)
					const uint16_t expectedWithMatrix = expectedWithSnapshot + sizeof(MatrixAppendix);
					sensors[expectedId].matRows = 0;
					sensors[expectedId].matCols = 0;
					if (reassemblyBytesReceived >= expectedWithMatrix)
					{
						MatrixAppendix mat;
						memcpy(&mat, reassemblyBuffer + expectedWithSnapshot, sizeof(MatrixAppendix));
						if (mat.rows >= 1 && mat.rows <= MATRIX_MAX_ROWS &&
							mat.cols >= 1 && mat.cols <= MATRIX_MAX_COLS)
						{
							sensors[expectedId].matRows = mat.rows;
							sensors[expectedId].matCols = mat.cols;
						}
					}

					ESP_LOGI("ServerNode", "Sensor %u -> %u measurements, first=%u lc=%d raw=%ld snap=%d",
							 expectedId, count, sensors[expectedId].measurements[0],
							 sensors[expectedId].hasLoadcell, (long)sensors[expectedId].loadcellRaw,
							 sensors[expectedId].snapshotRequested);

					currentPollIndex++;
					currentState = State::POLLING;
				}
			}
			else if (millis() - stateEnteredMs >= DATA_TIMEOUT_MS)
			{
				pollRetryCount++;
				uint8_t expectedId = registeredIds[currentPollIndex];

				if (pollRetryCount > MAX_POLL_RETRIES)
				{
					ESP_LOGW("ServerNode",
							 "Sensor %u unresponsive after %u retries, marking unregistered",
							 expectedId, MAX_POLL_RETRIES);
					sensors[expectedId].registered = false;
					sensors[expectedId].peerAdded = false;
					sensors[expectedId].drops++;

					// Remove peer so it can be re-added after re-registration
					esp_now_del_peer(sensors[expectedId].mac);

					// Remove from registeredIds by shifting
					for (uint8_t i = currentPollIndex; i < registeredCount - 1; i++)
					{
						registeredIds[i] = registeredIds[i + 1];
					}
					registeredCount--;

					currentState = State::POLLING;
				}
				else
				{
					ESP_LOGW("ServerNode", "Sensor %u timeout, retry %u/%u",
							 expectedId, pollRetryCount, MAX_POLL_RETRIES);

					PollPacket poll;
					poll.messageType = MessageType::POLL;
					poll.sensorId = expectedId;
					esp_now_send(sensors[expectedId].mac, (uint8_t*)&poll, sizeof(poll));
					stateEnteredMs = millis();
				}
			}
		}

		// --- Web server ---

		void handleApiSensors()
		{
			unsigned long nowMs = millis();

			String json = "{";
			json += "\"now\":" + String(nowMs) + ",";
			json += "\"sensors\":[";
			for (int i = 1; i <= MAX_SENSORS; i++)
			{
				if (i > 1) json += ",";
				SensorState& s = sensors[i];
				unsigned long age = s.seen ? (nowMs - s.lastSeenMs) : (unsigned long)0xFFFFFFFF;

				json += "{";
				json += "\"id\":" + String(i) + ",";
				json += "\"seen\":" + String(s.seen ? "true" : "false") + ",";
				json += "\"value\":" + String(s.seen ? (int)s.measurements[0] : 0) + ",";
				json += "\"age_ms\":" + String(s.seen ? age : (unsigned long)0xFFFFFFFF);
				json += "}";
			}
			json += "]}";

			server.send(200, "application/json", json);
		}

		void handleApiMeasurements(uint8_t sensorId)
		{
			if (sensorId < 1 || sensorId > MAX_SENSORS || !sensors[sensorId].seen)
			{
				server.send(404, "application/json", "{\"error\":\"sensor not found\"}");
				return;
			}

			SensorState& s = sensors[sensorId];
			String json = "{";
			json += "\"id\":" + String(sensorId) + ",";
			json += "\"count\":" + String(s.measurementCount) + ",";
			if (s.matRows > 0)
			{
				json += "\"rows\":" + String(s.matRows) + ",\"cols\":" + String(s.matCols) + ",";
			}
			json += "\"values\":[";
			for (uint8_t i = 0; i < s.measurementCount; i++)
			{
				if (i > 0) json += ",";
				json += String(s.measurements[i]);
			}
			json += "]}";

			server.send(200, "application/json", json);
		}

		// --- /api/allmeasurements: built in a fixed buffer, without dynamic memory ---
		// Every open page asks for it ten times per second. Built with String it took hundreds of
		// small heap allocations per request, which can fragment the heap over hours of use.
		// Worst case per sensor: MEASUREMENT_COUNT values of 5 digits and a comma, plus about 180
		// characters of names and numbers (incl. rows/cols); plus the fields before the sensors.
		static const size_t ALLMEAS_BUF_SIZE = 4 * ((size_t)MEASUREMENT_COUNT * 6 + 180) + 192;
		char allMeasBuf[ALLMEAS_BUF_SIZE];
		size_t allMeasLen = 0;
		bool allMeasOverflow = false;

		// Heap of the server, read at most once per second: free, largest free block and the lowest
		// free level since start-up. In the answer for the stall log of the page (gridstatus.js).
		unsigned long heapReadMs = 0;
		bool heapRead = false;
		uint32_t heapFree = 0;
		uint32_t heapBlock = 0;
		uint32_t heapMin = 0;

		void jsonText(const char* text)
		{
			size_t n = strlen(text);
			if (allMeasLen + n > ALLMEAS_BUF_SIZE) { allMeasOverflow = true; return; }
			memcpy(allMeasBuf + allMeasLen, text, n);
			allMeasLen += n;
		}

		void jsonUInt(uint32_t value)
		{
			char digits[10];
			uint8_t n = 0;
			do
			{
				digits[n++] = (char)('0' + (value % 10));
				value /= 10;
			} while (value != 0);
			if (allMeasLen + n > ALLMEAS_BUF_SIZE) { allMeasOverflow = true; return; }
			while (n > 0) allMeasBuf[allMeasLen++] = digits[--n];
		}

		void jsonInt(int32_t value)
		{
			if (value < 0)
			{
				jsonText("-");
				jsonUInt((uint32_t)(-(int64_t)value));
			}
			else
			{
				jsonUInt((uint32_t)value);
			}
		}

		void handleApiAllMeasurements()
		{
			unsigned long nowMs = millis();
			if (!heapRead || nowMs - heapReadMs >= 1000)
			{
				heapRead = true;
				heapReadMs = nowMs;
				heapFree = ESP.getFreeHeap();
				heapBlock = ESP.getMaxAllocHeap();
				heapMin = ESP.getMinFreeHeap();
			}

			allMeasLen = 0;
			allMeasOverflow = false;
			// upMs (time since the server started) and drops let the page tell a restarted server and
			// a sensor that dropped out from a server that did not answer (stall log, gridstatus.js)
			jsonText("{\"upMs\":");
			jsonUInt(nowMs);
			jsonText(",\"heap\":");
			jsonUInt(heapFree);
			jsonText(",\"heapBlock\":");
			jsonUInt(heapBlock);
			jsonText(",\"heapMin\":");
			jsonUInt(heapMin);
			jsonText(",\"silentDrops\":");
			jsonUInt(server.silentDrops);
			jsonText(",\"sensors\":[");
			for (int id = 1; id <= 4; id++)
			{
				SensorState& s = sensors[id];
				jsonText(id > 1 ? ",{\"id\":" : "{\"id\":");
				jsonUInt(id);
				// ms since the last measurement of this sensor arrived, -1 if never (sensor status bar)
				jsonText(",\"ageMs\":");
				jsonInt(s.seen ? (int32_t)(nowMs - s.lastSeenMs) : -1);
				jsonText(",\"count\":");
				jsonUInt(s.seen ? s.measurementCount : 0);
				// rows/cols of the mat, only when the sensor gives them (MatrixAppendix); without
				// them the website shows the old full layout
				if (s.seen && s.matRows > 0)
				{
					jsonText(",\"rows\":");
					jsonUInt(s.matRows);
					jsonText(",\"cols\":");
					jsonUInt(s.matCols);
				}
				jsonText(",\"drops\":");
				jsonUInt(s.drops);
				jsonText(s.hasLoadcell ? ",\"hasLoadcell\":true" : ",\"hasLoadcell\":false");
				jsonText(",\"loadcellRaw\":");
				jsonInt(s.loadcellRaw);
				jsonText(s.snapshotRequested ? ",\"snapshotRequested\":true" : ",\"snapshotRequested\":false");
				jsonText(",\"values\":[");
				if (s.seen)
				{
					for (uint8_t i = 0; i < s.measurementCount; i++)
					{
						if (i > 0) jsonText(",");
						jsonUInt(s.measurements[i]);
					}
				}
				jsonText("]}");
			}
			jsonText("]}");

			if (allMeasOverflow)
			{
				// cannot happen with the buffer size above; never send half an answer
				server.send_P(500, "application/json", "{\"error\":\"answer too large\"}");
				return;
			}
			server.send_P(200, "application/json", allMeasBuf, allMeasLen);
			// Clear snapshot flags after serving (one-shot)
			for (int id = 1; id <= 4; id++)
				sensors[id].snapshotRequested = false;
		}

	public:
		ServerNode(const char* ssid, const char* pass, int channel,
				   uint8_t expectedSensors)
			: apSsid(ssid), apPass(pass), apChannel(channel),
			  expectedSensorCount(expectedSensors), server(80), accounts(server),
#if defined(SERVER_SDCARD_SDIO_ADAFRUIT4682)
			  sdCard(SD_PINS, SD_BUS_WIDTH_BITS, SD_FREQ_KHZ),
#else
			  sdCard(SD_PIN_CS, SD_PIN_MOSI, SD_PIN_MISO, SD_PIN_SCLK, SD_FREQ_KHZ),
#endif
			  sdStore(server, accounts, sdCard),
			  bootPressedMs(0), rootResetDone(false), rootResetLedUntilMs(0),
			  currentState(State::DISCOVERING), currentPollIndex(0),
			  pollRetryCount(0), stateEnteredMs(0), lastDiscoverMs(0),
			  lastLedToggleMs(0), ledOn(false), initMs(0), registeredCount(0)
		{
		}

		void init()
		{
			ESP_LOGI("ServerNode", "Server node v8 starting...");

			initMs = millis();
			neopixelWrite(RGB_BUILTIN, 0, 0, 0);
			pinMode(BOOT_PIN, INPUT_PULLUP);

			for (int i = 1; i <= MAX_SENSORS; i++)
			{
				sensors[i] = {};
			}

			WiFi.mode(WIFI_AP_STA);
			WiFi.softAP(apSsid, apPass, apChannel);
			ESP_LOGI("ServerNode", "AP SSID: %s", apSsid);
			ESP_LOGI("ServerNode", "AP IP: %s", WiFi.softAPIP().toString().c_str());

			accounts.begin();
			sdStore.begin();
			// The pages and scripts are sent with send_P: straight from the literal. send() would
			// first copy the whole text to the heap; when no free block of that size is left, it
			// answers 200 with an empty body (that was the "67 KB limit" of the Grid page).
			server.on("/", HTTP_GET, [this]() {
				if (!accounts.allowPage()) return;   // not logged in: redirected to /login
				server.send_P(200, "text/html", HOME_HTML);
			});
			// where the page guard sends a page that did not arrive in full (crt_PageGuard.h)
			server.on("/oeps", HTTP_GET, [this]() {
				server.send_P(200, "text/html", OOPS_HTML);
			});
			// the former home page "Sensormetingen"; not in a navigation bar
			server.on("/test", HTTP_GET, [this]() {
				server.send_P(200, "text/html", INDEX_HTML);
			});
			server.on("/grid", HTTP_GET, [this]() {
				if (!accounts.allowPage()) return;   // not logged in: redirected to /login
				server.send_P(200, "text/html", GRID_HTML);
			});
			server.on("/grid.css", HTTP_GET, [this]() {
				server.send_P(200, "text/css", GRID_CSS);
			});
			server.on("/grid3d.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_3D_JS);
			});
			server.on("/gridrecplay.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_RECPLAY_JS);
			});
			server.on("/gridrecchart.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_RECCHART_JS);
			});
			server.on("/gridsnapshot.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_SNAPSHOT_JS);
			});
			server.on("/gridmeasinfo.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_MEASINFO_JS);
			});
			server.on("/gridhistogram.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_HISTOGRAM_JS);
			});
			server.on("/gridplot.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_PLOT_JS);
			});
			server.on("/gridcircle.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_CIRCLE_JS);
			});
			server.on("/gridloadcell.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_LOADCELL_JS);
			});
			server.on("/gridautocalib.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_AUTOCALIB_JS);
			});
			server.on("/gridautocalibui.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_AUTOCALIBUI_JS);
			});
			server.on("/gridsd.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_SD_JS);
			});
			server.on("/gridstatus.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_STATUS_JS);
			});
			server.on("/gridcalfiles.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_CALFILES_JS);
			});
			server.on("/gridusermode.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_USERMODE_JS);
			});
			server.on("/gridprepare.js", HTTP_GET, [this]() {
				server.send_P(200, "application/javascript", GRID_PREPARE_JS);
			});
			server.on("/api/sensors", HTTP_GET, [this]() {
				handleApiSensors();
			});
			server.on("/api/measurements/1", HTTP_GET, [this]() {
				handleApiMeasurements(1);
			});
			server.on("/api/measurements/2", HTTP_GET, [this]() {
				handleApiMeasurements(2);
			});
			server.on("/api/measurements/3", HTTP_GET, [this]() {
				handleApiMeasurements(3);
			});
			server.on("/api/measurements/4", HTTP_GET, [this]() {
				handleApiMeasurements(4);
			});
			server.on("/api/allmeasurements", HTTP_GET, [this]() {
				handleApiAllMeasurements();
			});
			server.onNotFound([this]() {
				server.send(404, "text/plain", "Not found");
			});
			server.begin();
			ESP_LOGI("ServerNode", "WebServer started on port 80");

			if (esp_now_init() != ESP_OK)
			{
				ESP_LOGE("ServerNode", "ESP-NOW init failed!");
			}
			else
			{
				ESP_LOGI("ServerNode", "ESP-NOW init OK");
				esp_now_register_recv_cb(onDataRecv);
				esp_now_register_send_cb(onDataSent);

				// Add broadcast peer for DISCOVER
				esp_now_peer_info_t peer = {};
				memcpy(peer.peer_addr, BROADCAST_ADDRESS, 6);
				peer.channel = apChannel;
				peer.encrypt = false;
				esp_now_add_peer(&peer);
			}

			ESP_LOGI("ServerNode", "STA MAC: %s", WiFi.macAddress().c_str());
			ESP_LOGI("ServerNode", "AP MAC: %s", WiFi.softAPmacAddress().c_str());
			ESP_LOGI("ServerNode", "Expecting %u sensors", expectedSensorCount);
		}

		void update()
		{
			server.handleClient();
			checkRootReset();
			updateLed();

			switch (currentState)
			{
				case State::DISCOVERING:
					handleDiscovering();
					break;
				case State::POLLING:
					handlePolling();
					break;
				case State::WAITING_DATA:
					handleWaitingData();
					break;
			}
		}
	}; // end class ServerNode

	volatile bool ServerNode::newRegisterReceived = false;
	volatile uint8_t ServerNode::receivedRegisterSensorId = 0;
	volatile uint8_t ServerNode::receivedRegisterMac[6] = {};
	volatile bool ServerNode::newDataReceived = false;
	uint8_t ServerNode::reassemblyBuffer[ServerNode::MAX_REASSEMBLY_SIZE] = {};
	volatile uint8_t ServerNode::dataPacketsReceived = 0;
	volatile uint8_t ServerNode::dataPacketsExpected = 0;
	volatile uint16_t ServerNode::reassemblyBytesReceived = 0;
	volatile uint8_t ServerNode::reassemblySensorId = 0;
	constexpr uint8_t ServerNode::BROADCAST_ADDRESS[6];

} // end namespace crt
