// by Marius Versteegen, 2025

#pragma once
#include <Arduino.h>
#include "crt_SensorNode.h"

// Sensor id per module: sensor_1 = 1, sensor_2 = 2, etc. Wordt gezet door build_sensor.bat
// <actie> <poort> <id> (idf.py -D SENSORGRID_SENSOR_ID=<id>); zonder die variabele geldt de
// waarde hieronder.
#ifndef SENSORGRID_SENSOR_ID
#define SENSORGRID_SENSOR_ID 2
#endif
static const uint8_t SENSOR_ID = SENSORGRID_SENSOR_ID;

// Hoeveel rijen en kolommen van de matrix op de aangesloten sensormat gebruikt zijn: rijen = de
// TIA's/ADC's (max 8), kolommen = de kanalen van de ADG706-mux (max 16), zoals op de mat (R1..,
// C1..). Gebruikt zijn altijd de eerste: rij 1..rows en kolom 1..cols. Wordt gezet door
// build_sensor.bat <actie> <poort> <id> <rows> <cols> (idf.py -D SENSORGRID_MAT_ROWS=<rows>
// -D SENSORGRID_MAT_COLS=<cols>). 0 = niet opgegeven: alle 8 x 16 worden gemeten en de website
// toont de oude volledige weergave (zoals voor deze parameters). Mat v14: 7 rijen, 6 kolommen.
#ifndef SENSORGRID_MAT_ROWS
#define SENSORGRID_MAT_ROWS 0
#endif
#ifndef SENSORGRID_MAT_COLS
#define SENSORGRID_MAT_COLS 0
#endif
static_assert((SENSORGRID_MAT_ROWS == 0) == (SENSORGRID_MAT_COLS == 0),
	"geef SENSORGRID_MAT_ROWS en SENSORGRID_MAT_COLS allebei op, of geen van beide");
static_assert(SENSORGRID_MAT_ROWS >= 0 && SENSORGRID_MAT_ROWS <= crt::MATRIX_MAX_ROWS,
	"SENSORGRID_MAT_ROWS: 1..8 (of 0 = niet opgegeven)");
static_assert(SENSORGRID_MAT_COLS >= 0 && SENSORGRID_MAT_COLS <= crt::MATRIX_MAX_COLS,
	"SENSORGRID_MAT_COLS: 1..16 (of 0 = niet opgegeven)");
static const uint8_t MAT_ROWS = SENSORGRID_MAT_ROWS;
static const uint8_t MAT_COLS = SENSORGRID_MAT_COLS;

static const int FIXED_CHANNEL = 1;
static const unsigned long SAMPLE_INTERVAL_MS = 100;

namespace crt
{
	SensorNode sensorNode(SENSOR_ID, FIXED_CHANNEL, SAMPLE_INTERVAL_MS, MAT_ROWS, MAT_COLS);
}

void setup()
{
	ESP_LOGI("main", "=== SENSOR NODE v8 ===");
	crt::sensorNode.init();
}

void loop()
{
	crt::sensorNode.update();
}
