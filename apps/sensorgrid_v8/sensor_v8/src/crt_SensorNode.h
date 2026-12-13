// by Marius Versteegen, 2025

#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <crt_SensorGridPacket.h>
#include "crt_IMeasurementProvider.h"
#include "crt_StubMeasurement.h"
#include "crt_MCP23017.h"
#include "crt_RealMeasurement.h"
#include "crt_HX711Measurement.h"

namespace crt
{
	// Global volatile flags for snapshot ISR (must be outside class for IRAM_ATTR linkage)
	static volatile bool g_snapshotButtonPressed = false;
	static volatile bool g_snapshotInterruptArmed = true;

	static void IRAM_ATTR snapshotISR()
	{
		if (g_snapshotInterruptArmed)
		{
			g_snapshotButtonPressed = true;
			g_snapshotInterruptArmed = false;  // ignore further edges until next frame
		}
	}

	class SensorNode
	{
	private:
		uint8_t sensorId;
		int channel;
		uint8_t matRows;   // used rows of the mat (build parameter), 0 = not given
		uint8_t matCols;   // used columns of the mat (build parameter), 0 = not given
		unsigned long sampleIntervalMs;
		unsigned long lastSampleMs;

		// Double-buffered measurements: update() writes to one buffer,
		// handlePoll() reads from the other. No race condition.
		uint16_t measurements[2][MEASUREMENT_COUNT];
		volatile uint8_t readyIndex;

		// Measurement provider (stub or real)
		IMeasurementProvider* measurementProvider;
		StubMeasurement stubProvider;
		RealMeasurement realProvider;

		// Optional HX711 loadcell
		HX711Measurement hx711;

		// Snapshot button on GPIO40 (active low with internal pullup).
		// Not GPIO35: on modules with octal PSRAM (N16R8) that pin is wired to the PSRAM.
		static const int SNAPSHOT_PIN = 40;

		static SensorNode* instance;
		static bool serverPeerAdded;
		static uint8_t serverMac[6];

		static void onDataRecv(const esp_now_recv_info_t* info,
							   const uint8_t* incomingData, int len)
		{
			if (len < 1 || instance == nullptr) return;
			MessageType msgType = static_cast<MessageType>(incomingData[0]);

			switch (msgType)
			{
				case MessageType::DISCOVER:
					instance->handleDiscover(info->src_addr);
					break;
				case MessageType::POLL:
					if (len >= (int)sizeof(PollPacket))
					{
						PollPacket pkt;
						memcpy(&pkt, incomingData, sizeof(pkt));
						if (pkt.sensorId == instance->sensorId)
						{
							instance->handlePoll(info->src_addr);
						}
					}
					break;
				default:
					break;
			}
		}

		static void onDataSent(const uint8_t* mac_addr, esp_now_send_status_t status)
		{
			if (status != ESP_NOW_SEND_SUCCESS)
			{
				ESP_LOGW("SensorNode", "Send failed");
			}
		}

		void ensureServerPeer(const uint8_t* mac)
		{
			if (!serverPeerAdded)
			{
				esp_now_peer_info_t peer = {};
				memcpy(peer.peer_addr, mac, 6);
				peer.channel = channel;
				peer.encrypt = false;
				if (esp_now_add_peer(&peer) == ESP_OK)
				{
					memcpy(serverMac, mac, 6);
					serverPeerAdded = true;
					ESP_LOGI("SensorNode", "Added server peer %02X:%02X:%02X:%02X:%02X:%02X",
						mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
				}
			}
		}

		void handleDiscover(const uint8_t* mac)
		{
			ESP_LOGI("SensorNode", "Received DISCOVER, sending REGISTER id=%u", sensorId);
			ensureServerPeer(mac);

			RegisterPacket reg;
			reg.messageType = MessageType::REGISTER;
			reg.sensorId = sensorId;
			esp_now_send(mac, (uint8_t*)&reg, sizeof(reg));
		}

		void handlePoll(const uint8_t* mac)
		{
			ensureServerPeer(mac);

			// Build combined payload: measurements + loadcell appendix + snapshot appendix +
			// matrix appendix
			const uint16_t measBytes = MEASUREMENT_COUNT * sizeof(uint16_t);
			LoadcellAppendix lcAppendix = {};
			lcAppendix.hasLoadcell = hx711.isDetected() ? 1 : 0;
			lcAppendix.rawValue = hx711.getRawValue();

			SnapshotAppendix snapAppendix = {};
			snapAppendix.snapshotRequested = g_snapshotButtonPressed ? 1 : 0;
			g_snapshotButtonPressed = false;

			MatrixAppendix matAppendix = {};
			matAppendix.rows = matRows;
			matAppendix.cols = matCols;

			const uint16_t totalBytes = measBytes + sizeof(LoadcellAppendix) + sizeof(SnapshotAppendix)
				+ sizeof(MatrixAppendix);

			// Copy measurement data + appendices into a contiguous send buffer
			uint8_t sendBuffer[measBytes + sizeof(LoadcellAppendix) + sizeof(SnapshotAppendix) + sizeof(MatrixAppendix)];
			uint16_t pos = 0;
			memcpy(sendBuffer + pos, measurements[readyIndex], measBytes);       pos += measBytes;
			memcpy(sendBuffer + pos, &lcAppendix, sizeof(LoadcellAppendix));     pos += sizeof(LoadcellAppendix);
			memcpy(sendBuffer + pos, &snapAppendix, sizeof(SnapshotAppendix));   pos += sizeof(SnapshotAppendix);
			memcpy(sendBuffer + pos, &matAppendix, sizeof(MatrixAppendix));

			const uint8_t maxPerPacket = DATA_PAYLOAD_MAX_SIZE;
			const uint8_t totalPackets = (totalBytes + maxPerPacket - 1) / maxPerPacket;

			uint16_t offset = 0;
			for (uint8_t i = 0; i < totalPackets; i++)
			{
				uint16_t remaining = totalBytes - offset;
				uint8_t chunk = (remaining > maxPerPacket) ? maxPerPacket : (uint8_t)remaining;

				DataPacket data = {};
				data.messageType = MessageType::DATA;
				data.sensorId = sensorId;
				data.packetIndex = i;
				data.totalPackets = totalPackets;
				data.payloadSize = chunk;
				memcpy(data.payload, sendBuffer + offset, chunk);

				size_t sendSize = sizeof(DataPacket) - DATA_PAYLOAD_MAX_SIZE + chunk;
				esp_now_send(mac, (uint8_t*)&data, sendSize);
				offset += chunk;
			}

			ESP_LOGI("SensorNode", "Received POLL, sent %u pkt(s) id=%u val=%u lc=%u (%u measurements)",
					 totalPackets, sensorId, measurements[readyIndex][0],
					 lcAppendix.hasLoadcell, MEASUREMENT_COUNT);
		}

		void clearUnusedCells(uint16_t* buffer)
		{
			for (uint8_t r = 0; r < MATRIX_MAX_ROWS; r++)
				for (uint8_t c = 0; c < MATRIX_MAX_COLS; c++)
					if (r >= matRows || c >= matCols) buffer[matrixIndex(r, c)] = 0;
		}

	public:
		// matRows/matCols: used rows and columns of the mat (SENSORGRID_MAT_ROWS/COLS), 0/0 = not
		// given (all 8 x 16 measured, old website layout).
		SensorNode(uint8_t sensorId, int channel, unsigned long sampleIntervalMs,
				   uint8_t matRows = 0, uint8_t matCols = 0)
			: sensorId(sensorId), channel(channel),
			  matRows((matRows > 0 && matCols > 0) ? matRows : 0),
			  matCols((matRows > 0 && matCols > 0) ? matCols : 0),
			  sampleIntervalMs(sampleIntervalMs),
			  lastSampleMs(0), readyIndex(0),
			  measurementProvider(nullptr),
			  stubProvider(sensorId),
			  realProvider()
		{
			memset(measurements, 0, sizeof(measurements));
			instance = this;
		}

		void init()
		{
			ESP_LOGI("SensorNode", "Sensor node v8 starting, id=%u, channel=%d",
					 sensorId, channel);
			if (matRows > 0)
				ESP_LOGI("SensorNode", "Mat: %u rows (ADC) x %u cols (mux)", matRows, matCols);
			else
				ESP_LOGI("SensorNode", "Mat: rows/cols not given, full %u x %u", MATRIX_MAX_ROWS, MATRIX_MAX_COLS);

			rgbLedWrite(RGB_BUILTIN, 0, 0, 0);

			// Reset MCP23017 via hardware reset pin before probing I2C
			::pinMode(14, OUTPUT);
			::digitalWrite(14, LOW);
			delay(10);
			::digitalWrite(14, HIGH);
			delay(10);

			// Detect MCP23017 on I2C to choose measurement mode
			if (MCP23017::detect(0x24, &Wire, 4, 5))
			{
				ESP_LOGI("SensorNode", "MCP23017 detected, using real measurement");
				measurementProvider = &realProvider;
			}
			else
			{
				ESP_LOGI("SensorNode", "MCP23017 not detected, using stub measurement");
				measurementProvider = &stubProvider;
			}
			measurementProvider->init();
			if (matCols > 0) measurementProvider->setUsedCols(matCols);

			// Detect and initialize optional HX711 loadcell
			hx711.init();

			// Configure snapshot button on GPIO40 (active low, internal pullup)
			::pinMode(SNAPSHOT_PIN, INPUT_PULLUP);
			attachInterrupt(digitalPinToInterrupt(SNAPSHOT_PIN), crt::snapshotISR, FALLING);
			ESP_LOGI("SensorNode", "Snapshot button configured on GPIO%d", SNAPSHOT_PIN);

			// WiFi + ESP-NOW init
			WiFi.mode(WIFI_STA);

			esp_wifi_set_promiscuous(true);
			esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
			esp_wifi_set_promiscuous(false);

			if (esp_now_init() != ESP_OK)
			{
				ESP_LOGE("SensorNode", "ESP-NOW init failed!");
				return;
			}
			esp_now_register_recv_cb(onDataRecv);
			esp_now_register_send_cb(onDataSent);

			ESP_LOGI("SensorNode", "ESP-NOW ready, STA MAC: %s",
					 WiFi.macAddress().c_str());
		}

		void update()
		{
			unsigned long now = millis();
			if (now - lastSampleMs >= sampleIntervalMs)
			{
				lastSampleMs = now;

				// Re-arm snapshot button for this frame
				g_snapshotInterruptArmed = true;

				// Write to the non-ready buffer (safe from handlePoll reads)
				uint8_t writeIdx = 1 - readyIndex;

				// Delegate to the active measurement provider
				measurementProvider->measure(measurements[writeIdx]);

				// Rows and columns that are not connected to the mat: 0, so they add nothing to
				// sums (Sum, Capture Sum) and the auto-calibration sees them as not loaded.
				if (matRows > 0) clearUnusedCells(measurements[writeIdx]);

				// Read HX711 if present (non-blocking)
				hx711.update();

				// Atomic swap: single byte write = atomic on ESP32-S3
				readyIndex = writeIdx;
			}
		}
	}; // end class SensorNode

	SensorNode* SensorNode::instance = nullptr;
	bool SensorNode::serverPeerAdded = false;
	uint8_t SensorNode::serverMac[6] = {};

} // end namespace crt
