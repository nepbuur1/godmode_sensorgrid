// by Marius Versteegen, 2025

#pragma once
#include <cstdint>

namespace crt
{
	enum class MessageType : uint8_t
	{
		DISCOVER = 0x01,
		REGISTER = 0x02,
		POLL     = 0x03,
		DATA     = 0x04
	};

	// Server -> broadcast. Tells sensors to register.
	struct DiscoverPacket
	{
		MessageType messageType;
	} __attribute__((packed));

	// Sensor -> server. Reply to DISCOVER.
	struct RegisterPacket
	{
		MessageType messageType;
		uint8_t sensorId;
	} __attribute__((packed));

	// Server -> sensor (unicast). Requests sensor data.
	struct PollPacket
	{
		MessageType messageType;
		uint8_t sensorId;
	} __attribute__((packed));

	// Number of uint16_t measurements per sensor sample cycle.
	static const uint8_t MEASUREMENT_COUNT = 128;

	// Sensor -> server. Response to POLL.
	// Supports multi-packet payloads via packetIndex/totalPackets.
	// 245 = ESP-NOW max frame (250) minus DataPacket header (5 bytes).
	static const uint8_t DATA_PAYLOAD_MAX_SIZE = 245;

	struct DataPacket
	{
		MessageType messageType;
		uint8_t sensorId;
		uint8_t packetIndex;
		uint8_t totalPackets;
		uint8_t payloadSize;
		uint8_t payload[DATA_PAYLOAD_MAX_SIZE];
	} __attribute__((packed));

	// Appended after measurement data in the DATA payload when a loadcell is present.
	struct LoadcellAppendix
	{
		uint8_t hasLoadcell;   // 0 = not present, 1 = present
		int32_t rawValue;      // raw HX711 reading (signed 24-bit extended to 32-bit)
	} __attribute__((packed));

	// Appended after LoadcellAppendix in the DATA payload.
	struct SnapshotAppendix
	{
		uint8_t snapshotRequested;  // 0 = no, 1 = snapshot requested via button press
	} __attribute__((packed));

	// The electronics: MATRIX_MAX_ROWS rows (TIA + ADS1220 each) by MATRIX_MAX_COLS columns (ADG706
	// mux channels). MEASUREMENT_COUNT = rows * cols. These are the rows and columns of the
	// electronics and of the sensor mat; the website shows them transposed in its old layout.
	static const uint8_t MATRIX_MAX_ROWS = 8;
	static const uint8_t MATRIX_MAX_COLS = 16;

	// Appended after SnapshotAppendix in the DATA payload: how many rows and columns of the mat are
	// connected (build parameters SENSORGRID_MAT_ROWS / SENSORGRID_MAT_COLS of sensor_v8). The used
	// ones are always the first: rows 0..rows-1 (ADC 0..) and columns 0..cols-1 (mux S1..).
	// 0/0 = not given: the website shows the old full 16 x 8 layout. A sensor that sends no
	// MatrixAppendix at all (older firmware) counts as not given too.
	// The measurement values stay MEASUREMENT_COUNT long, in the same order as before (see
	// RealMeasurement::measure), so calibration files and recordings keep their meaning per index.
	struct MatrixAppendix
	{
		uint8_t rows;   // 1..MATRIX_MAX_ROWS, or 0 = not given
		uint8_t cols;   // 1..MATRIX_MAX_COLS, or 0 = not given
	} __attribute__((packed));

	// Index in the measurement values of electronics row r (ADC r, mat row r+1 from the top) and
	// column c (mux channel c, mat column C(c+1)), following the transpose + mirror in
	// RealMeasurement::measure.
	inline constexpr uint8_t matrixIndex(uint8_t r, uint8_t c)
	{
		return (uint8_t)((MATRIX_MAX_COLS - 1 - c) * MATRIX_MAX_ROWS + (MATRIX_MAX_ROWS - 1 - r));
	}
	static_assert(MATRIX_MAX_ROWS * MATRIX_MAX_COLS == MEASUREMENT_COUNT, "matrix size != MEASUREMENT_COUNT");

} // end namespace crt
