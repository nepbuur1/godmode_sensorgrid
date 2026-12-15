# Log
## Intro
This log should be maintained during development.
For each Phase, a separate chapter should be added, which is to contain compact summaries of what was done to complete the phase.

## Phase 1

### Summary
Converted the reference ESP32 sensor grid project to ESP32-S3 using ESP-IDF 5.4.3 with the Arduino component.

### Created files
- **`apps/sensorgrid_common/crt_SensorPacket.h`** - shared data structure for ESP-NOW packets
- **`apps/collector_phase1/src/`** - collector app (WiFi AP + ESP-NOW receiver + WebServer)
  - `crt_CollectorNode.h` - main class: WiFi AP "SCOLIOSE", ESP-NOW receive callback, WebServer with /api/sensors JSON endpoint
  - `crt_IndexHtml.h` - embedded HTML dashboard (adapted from original, MAX_VALUE changed to 1023)
  - `collector_phase1_ino.h` / `collector_phase1.ino` - Arduino wrapper
- **`apps/sensor_v1/src/`** - sensor app (WiFi STA + ESP-NOW sender)
  - `crt_SensorNode.h` - main class: WiFi STA, ESP-NOW broadcast, sends incrementing simulated values (counter += 10*sensorId, mod 1024)
  - `sensor_v1_ino.h` / `sensor_v1.ino` - Arduino wrapper with configurable SENSOR_ID

### Modified files
- **`main/main.cpp`** - added NVS init (uncommented), added includes for collector_phase1.ino and sensor_v1.ino
- **`main/CMakeLists.txt`** - added include directories for sensorgrid_common, collector_phase1/src, sensor_v1/src

### Key design decisions
- HTML embedded as C++ raw string literal (avoids LittleFS image creation)
- ESP-NOW uses broadcast address (FF:FF:FF:FF:FF:FF) instead of hardcoded collector MAC
- No deep sleep - sensors send continuously every 100ms
- ESP_LOGI used for immediate serial monitor output

### Flash status
- Server flashed to /dev/ttyACM0
- Sensor 1 (SENSOR_ID=1) flashed to /dev/ttyACM1
- Sensor 2 (SENSOR_ID=2) flashed to /dev/ttyACM2
- All three devices verified working: server receives data from both sensors

### Refactoring: folder restructuring and collector-to-server rename

- Created parent app folder `apps/sensorgrid_v1/` per updated guidelines
- Moved `sensor_v1`, `sensorgrid_common`, and `collector_phase1` (renamed to `server_v1`) into it
- Renamed class `CollectorNode` to `ServerNode`, updated all file names and references
- Updated `main/CMakeLists.txt` include paths and `main/main.cpp` include references
- Added `doc/` folders with `img/`, `mermaid/` subfolders and `.md` documentation for both apps
- Created mermaid object models for sensor_v1 and server_v1

### Phase 1c: Test client and mermaid SVG generation

#### client_v1 app
- Created `apps/sensorgrid_v1/client_v1/` - automated test client for the server's web endpoints
- `crt_ClientNode.h` - connects to WiFi AP "SCOLIOSE" as STA, runs 5 HTTP tests against server_v1:
  1. GET / (dashboard) - validates HTML structure (title, heading, script, api reference)
  2. GET /api/sensors (structure) - validates JSON fields (now, sensors[], id, seen, value)
  3. Sensor data present - checks at least one sensor has seen:true
  4. Sensor values updating - polls twice with 500ms gap, verifies data changes
  5. GET /nonexistent (404) - verifies 404 response
- All 5 tests passed on first run (after fixing initial WiFiClient crash by making it a class member)
- Flashed to /dev/ttyACM3
- Added `doc/` with `client_v1.md`, `test.md` (with actual results), and mermaid object model

#### Download button test and SVG fixes
- Added test 6: "Download button (CSV export)" - validates button element, text/csv MIME type, CSV headers, and filename in served HTML
- Fixed mermaid syntax: changed `<<control>>\n` to `&lt;&lt;control&gt;&gt;<br/>` (HTML entities + br tag) for correct stereotype rendering
- Fixed SVG edge label backgrounds: post-process replaces gray `rgba(232,232,232, 0.8)` with white `rgba(255,255,255, 0.8)`
- Added call trees to all 3 app docs (sensor_v1.md, server_v1.md, client_v1.md)
- Added `neopixelWrite(RGB_BUILTIN, 0, 0, 0)` to all 3 apps to turn off onboard RGB LED at startup

#### Mermaid to SVG generation
- Created `tools/mermaid_to_svg.py` - converts .mmd files to .svg via the Kroki.io online service
- Uses HTTP POST to `https://kroki.io/mermaid/svg` (requires User-Agent header to avoid 403)
- Supports `--all` flag to convert all .mmd files found in sensorgrid_v1 app doc folders
- Generated SVG files for all 3 apps: sensor_v1, server_v1, client_v1
- No local tools needed to be installed (uses only Python stdlib `urllib`)

### Phase 1d: System-level documentation

- Created `apps/sensorgrid_v1/doc/` with `img/`, `mermaid/` subfolders
- Created `sensorgrid_v1.md` - system-level summary describing the role of each app and their interactions
- Created mermaid object model showing inter-app communication (ESP-NOW, WiFi, HTTP)
- Generated system-level SVG via `mermaid_to_svg.py`

## Phase 2

### Summary
Implemented sensorgrid_v2 with a polling-based ESP-NOW protocol. Unlike v1 where sensors broadcast freely, in v2 the server controls all communication: it discovers and registers sensors, then polls each one in round-robin order for data. This eliminates collision risk when using many sensors or large data packets.

### Phase 2a: Protocol design
- Designed DISCOVER/REGISTER/POLL/DATA protocol
- DISCOVER: server broadcasts to find sensors
- REGISTER: sensor responds with its ID
- POLL: server unicasts to a specific sensor requesting data
- DATA: sensor responds with current value (supports multi-packet via packetIndex/totalPackets)
- Recovery: 5 retries on POLL timeout, then mark unregistered and broadcast DISCOVER
- LED indicator: flashes red ~1Hz when any sensor is missing

### Phase 2b: Implementation

#### Created files
- **`apps/sensorgrid_v2/sensorgrid_common/crt_SensorGridPacket.h`** - packet definitions (MessageType enum, DiscoverPacket, RegisterPacket, PollPacket, DataPacket with 200-byte payload)
- **`apps/sensorgrid_v2/sensor_v2/src/`** - reactive sensor node
  - `crt_SensorNode.h` - responds to DISCOVER with REGISTER, to POLL with DATA. Auto-adds server MAC as peer from receive callback. Static instance pointer for ESP-NOW callbacks.
  - `sensor_v2_ino.h` / `sensor_v2.ino` - Arduino wrapper
- **`apps/sensorgrid_v2/server_v2/src/`** - polling server node
  - `crt_ServerNode.h` - state machine (DISCOVERING/POLLING/WAITING_DATA). Volatile flags for callback-to-update communication. LED flashing. Sensor recovery without blocking healthy sensors.
  - `crt_IndexHtml.h` - embedded HTML dashboard (identical to v1)
  - `server_v2_ino.h` / `server_v2.ino` - Arduino wrapper with EXPECTED_SENSOR_COUNT=2
- **`apps/sensorgrid_v2/client_v2/src/`** - automated test client
  - `crt_ClientNode.h` - identical tests to v1, updated log strings to "v2"
  - `client_v2_ino.h` / `client_v2.ino` - Arduino wrapper
- **Documentation** - docs, mermaid diagrams, and SVGs for all 3 apps + system level

#### Modified files
- **`main/main.cpp`** - added v2 includes (commented out)
- **`main/CMakeLists.txt`** - added v2 include paths
- **`tools/mermaid_to_svg.py`** - updated `--all` to scan all `sensorgrid_*` folders and system-level doc folders

#### Test results
- Server flashed to /dev/ttyACM0 - DISCOVER/REGISTER/POLL/DATA cycle working
- Sensor 1 (ID=1) flashed to /dev/ttyACM1 - responds to POLL with incrementing values
- Sensor 2 (ID=2) flashed to /dev/ttyACM2 - responds to POLL with incrementing values
- Client flashed to /dev/ttyACM3 - all 6/6 HTTP tests passed
- Dashboard verified working at http://192.168.4.1

## Phase 3

### Summary
Created sensorgrid_v3 by fully copying sensorgrid_v2 and renaming all sub-apps from v2 to v3. This provides a clean starting point for further v3 functionality.

### What was done
- Copied `apps/sensorgrid_v2/` to `apps/sensorgrid_v3/`
- Renamed directories: `sensor_v2/` → `sensor_v3/`, `server_v2/` → `server_v3/`, `client_v2/` → `client_v3/`
- Renamed all source files (`*_v2*` → `*_v3*`)
- Updated all includes, log strings, and doc references from "v2" to "v3"
- Renamed and updated all documentation and mermaid diagram files
- Regenerated SVGs: 12/12 successful (4 v1 + 4 v2 + 4 v3)
- Added v3 include paths to `main/CMakeLists.txt`
- Added v3 includes to `main/main.cpp` (commented out)

### Test results
- Server_v3 flashed to /dev/ttyACM0 - working
- Sensor_v3 (ID=1) flashed to /dev/ttyACM1 - responding to POLL
- Sensor_v3 (ID=2) flashed to /dev/ttyACM2 - responding to POLL
- Client_v3 flashed to /dev/ttyACM3 - all 6/6 HTTP tests passed (with both sensors active)

### Phase 3b: Multi-measurement sensor data

#### Summary
Changed sensors from sending a single value to sending 50 cached uint16_t measurements per POLL response. Added double buffering to handle POLL arriving during measurement (future I2C scenario). Added multi-packet send/reassembly to support payloads exceeding ESP-NOW's 250-byte frame limit.

#### Changes
- **`crt_SensorGridPacket.h`**: Added `MEASUREMENT_COUNT = 50`, increased `DATA_PAYLOAD_MAX_SIZE` from 200 to 245 (ESP-NOW max minus 5-byte header)
- **`crt_SensorNode.h`**: Double-buffered `measurements[2][50]` array. `update()` simulates 20ms I2C delay, fills write buffer, atomically swaps. `handlePoll()` sends from ready buffer with multi-packet chunking.
- **`crt_ServerNode.h`**: Multi-packet reassembly in `onDataRecv()` callback using `reassemblyBuffer[500]`. `SensorState` stores `measurements[50]` + `measurementCount`. JSON API uses `measurements[0]` for dashboard value.
- **`main/CMakeLists.txt`**: Reordered include paths (v3 first) to resolve v2/v3 `crt_SensorGridPacket.h` name clash
- Updated docs, mermaid diagrams, and regenerated SVGs (12/12)

#### Test results
- Server logs: `Sensor 1 -> 50 measurements, first=258`, `pkt 1/1 (100 bytes)` — correct single-packet delivery of 50 × uint16_t
- Both sensors active and values incrementing
- Client_v3: all 6/6 HTTP tests passed

## Phase 4

### Summary
Created sensorgrid_v4 by copying sensorgrid_v3 and renaming all sub-apps from v3 to v4. Then upgraded the web interface with a navigation bar and a new grid visualization page.

### Phase 4: Copy v3 → v4
- Copied `apps/sensorgrid_v3/` to `apps/sensorgrid_v4/`
- Renamed directories, source files, includes, log strings, and documentation from v3 to v4
- Added v4 include paths to `main/CMakeLists.txt` (listed first before v3)
- Added v4 includes to `main/main.cpp` (commented out)

### Phase 4a: Web interface upgrade

#### Changes
- **`crt_IndexHtml.h`**: Added navigation bar with links to Home (`/`) and Grid View (`/grid`)
- **`crt_GridHtml.h`** (new): Grid visualization page showing sensor 1's measurements as gray-scale rectangles (5 columns). Gray intensity proportional to value (0=white, 1023=black). Polls `/api/measurements/1` every 500ms.
- **`crt_ServerNode.h`**: Added `/grid` route serving GRID_HTML, added `/api/measurements/1` endpoint returning `{id, count, values[]}` JSON, added `#include "crt_GridHtml.h"`
- **`crt_ClientNode.h`**: Added `testGridPage()` and `testApiMeasurements()` tests, updated `testDashboardPage()` to check for nav bar. Now 8 tests total.
- Updated docs, mermaid diagrams, and regenerated SVGs (16/16: 4×v1 + 4×v2 + 4×v3 + 4×v4)

#### Test results
- Server_v4 flashed to /dev/ttyACM0 - working with nav bar and grid page
- Sensor_v4 (ID=1) flashed to /dev/ttyACM1 - responding to POLL
- Sensor_v4 (ID=2) flashed to /dev/ttyACM2 - responding to POLL
- Client_v4 flashed to /dev/ttyACM3 - all 8/8 HTTP tests passed

### Phase 4b: Grid view diamond layout

#### Changes
- **`crt_GridHtml.h`**: Changed rectangles to circles (`border-radius: 50%`). Changed rectangular grid layout to diamond pattern using flexbox rows. Row sizes computed as: ascending 1, 2, ..., W (where W = ceil(sqrt(N))), then descending W-1, W-2, ..., with the last row potentially partial. For 50 measurements: 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 1.
- Updated sensorgrid_v4.md grid view description

#### Test results
- All 4 devices re-flashed and tested
- Client_v4: all 8/8 HTTP tests passed

### Phase 4c: Histogram

#### Changes
- **`crt_GridHtml.h`**: Added a histogram below the diamond showing the distribution of measurement values across 50 bins (0-1023). Bars are proportional to max bin count, with axis labels below.
- **`crt_ClientNode.h`**: Added `hasHistogram` check to `testGridPage()` (checks for "histogram" in HTML)
- Updated sensorgrid_v4.md and test.md

#### Test results
- All 4 devices re-flashed and tested
- Client_v4: all 8/8 HTTP tests passed

### Phase 4d: Statistics table

#### Changes
- **`crt_GridHtml.h`**: Added a statistics table below the histogram with columns "max", "average", "sqrt(var)". Computed in JS on each poll: maximum value, arithmetic mean, and population standard deviation.
- **`crt_ClientNode.h`**: Added `hasStatsTable` check to `testGridPage()`
- Updated sensorgrid_v4.md and test.md

#### Test results
- Server and client re-flashed and tested
- Client_v4: all 8/8 HTTP tests passed

### Phase 4e: Normalize and Colorize buttons

#### Changes
- **`crt_GridHtml.h`**: Added two toggle buttons above the diamond:
  - **Normalize**: maps gray/color range to current min-max instead of 0-1023
  - **Colorize**: switches from gray-scale to color gradient (black → blue → green → yellow → red)
  - Both can be active simultaneously (full color range mapped to current data range)
  - Buttons toggle visually (dark background when active)
  - `recolor()` function allows instant re-rendering on toggle without waiting for next poll
- **`crt_ClientNode.h`**: Added `hasNormalize` and `hasColorize` checks to `testGridPage()`
- Updated sensorgrid_v4.md and test.md

#### Test results
- Server and client re-flashed and tested
- Client_v4: all 8/8 HTTP tests passed

### Phase 4f: Multi-sensor grid view (2×2 layout)

#### Changes
- **`crt_GridHtml.h`**: Complete rewrite for 2×2 sensor layout:
  - Four sensor widgets (Sensor 1-4), each with its own diamond grid, histogram, and statistics table
  - `.sensor-layout` CSS grid with `grid-template-columns: 1fr 1fr`
  - Reduced circle size from 48px to 30px, histogram height from 120px to 60px to fit side-by-side
  - JS refactored: per-sensor state objects, `SENSOR_IDS = [1, 2, 3, 4]`, `fetchAll()` fetches all 4 sensors in parallel via `Promise.all()`
  - Normalize and Colorize buttons apply to all four sensors simultaneously
- **`crt_ServerNode.h`**: Added `/api/measurements/2`, `/api/measurements/3`, `/api/measurements/4` routes
- **`crt_ClientNode.h`**: Updated `testGridPage()` to check for `Sensor 1`/`Sensor 4` headings and `sensor-layout` class instead of literal API URLs
- Updated sensorgrid_v4.md, server_v4.md, test.md, mermaid diagrams, regenerated 16/16 SVGs

#### Test results
- Server and client re-flashed and tested
- Client_v4: all 8/8 HTTP tests passed

### Phase 4g: Single-row layout and 64 measurements

#### Changes
- **`crt_SensorGridPacket.h`**: Changed `MEASUREMENT_COUNT` from 50 to 64 (128 bytes, still fits in single ESP-NOW frame)
- **`crt_GridHtml.h`**: Changed layout from 2×2 to single-row (4 columns) for landscape viewing:
  - `grid-template-columns: 1fr 1fr 1fr 1fr`, page max-width increased to 1200px
  - Circle size reduced from 30px to 22px, gap from 3px to 2px
  - Histogram height reduced from 60px to 40px
  - Widget padding and font sizes reduced to fit 4 side-by-side
- Updated sensorgrid_v4.md, server_v4.md, sensor_v4.md (50→64 measurements, 2×2→single-row)
- Updated mermaid diagrams (DataPacket label now shows 64×uint16_t), regenerated 16/16 SVGs

#### Test results
- All four devices re-flashed (server, sensor 1, sensor 2, client)
- Client_v4: all 8/8 HTTP tests passed

### Phase 4h: Hex-packed circle grid

#### Changes
- **`crt_GridHtml.h`**: Adjusted vertical spacing for hex packing — circle centers are equidistant in all 6 directions:
  - Removed vertical gap from `.grid-container` (set to 0)
  - Added `margin-top: -1px` on rows (first row excluded) to achieve the `sqrt(3)/2` ratio
  - With 22px circles and 2px horizontal gap: horizontal center-to-center = 24px, vertical center-to-center ≈ 21px (close to ideal 20.8px)
  - The diamond's centered rows with differing counts naturally provide the half-cell horizontal offset for hex packing
- Updated sensorgrid_v4.md (noted hex packing in grid view description)

#### Test results
- Server and client re-flashed and tested
- Client_v4: all 8/8 HTTP tests passed

### Phase 4i: Single-endpoint measurement fetch

#### Changes
- **`crt_ServerNode.h`**: Added `handleApiAllMeasurements()` method and `/api/allmeasurements` route — returns all 4 sensors' measurement arrays in a single JSON response
- **`crt_GridHtml.h`**: Replaced 4 parallel `fetch("/api/measurements/" + id)` calls with a single `fetch("/api/allmeasurements")`. JS now parses the combined response and updates all 4 sensor widgets from it. This reduces the web server load from 4 sequential HTTP request/response cycles to 1 per update interval.
- **`crt_ClientNode.h`**: Added `testApiAllMeasurements()` test (checks for sensors[], id:1, id:2, count, values[]). Updated `testGridPage()` to verify `allmeasurements` reference in HTML. Test count increased from 8 to 9.
- Updated sensorgrid_v4.md (added `/api/allmeasurements` endpoint docs and JSON example), server_v4.md, test.md, mermaid diagrams, regenerated 16/16 SVGs
- Added Phase 4i to Instructions document

#### Test results
- Server and client re-flashed and tested
- Client_v4: all 9/9 HTTP tests passed

### Phase 4j: Faster polling (100ms cycle, setTimeout-based loop)

#### Changes
- **FreeRTOS tick rate**: Already at 1000Hz (`CONFIG_FREERTOS_HZ=1000` in sdkconfig), so `vTaskDelay(1)` = 1ms. No change needed.
- **`crt_GridHtml.h`**: Lowered `POLL_MS` from 200 to 100. Replaced `setInterval(fetchAll, POLL_MS)` with a `setTimeout`-based `pollLoop()` that measures `fetchAll()` duration and waits only the remaining time to reach 100ms total cycle. This prevents request pileup if a response occasionally takes longer than 100ms.
- Updated sensorgrid_v4.md (grid view polling interval updated to 100ms)
- Added Phase 4j to Instructions document

#### Test results
- Server and client re-flashed and tested
- Client_v4: all 9/9 HTTP tests passed

## Phase 5

### Summary
Created sensorgrid_v5 by copying sensorgrid_v4 and renaming all sub-apps from v4 to v5. The system now uses 5 devices (up from 4) with 3 physical sensors (up from 2). Device assignments changed: server moved to ACM3, client to ACM2, and a third sensor connects via a CP210x USB-to-UART bridge on /dev/ttyUSB0.

### What was done
- Copied `apps/sensorgrid_v4/` to `apps/sensorgrid_v5/`
- Renamed directories: `sensor_v4/` → `sensor_v5/`, `server_v4/` → `server_v5/`, `client_v4/` → `client_v5/`
- Renamed all source files (`*_v4*` → `*_v5*`)
- Updated all includes, log strings, and doc references from "v4" to "v5"
- Changed `EXPECTED_SENSOR_COUNT` from 2 to 3 in `server_v5_ino.h`
- Added v5 include paths to `main/CMakeLists.txt` (listed first before v4)
- Added v5 includes to `main/main.cpp` (commented out)
- Updated documentation with new device assignments (5 devices, 3 sensors)
- Updated system-level mermaid diagram (sensor count x2 → x3)
- Regenerated SVGs: 20/20 successful (4×v1 + 4×v2 + 4×v3 + 4×v4 + 4×v5)

### Device assignments
| Port | USB Device | Role |
|------|-----------|------|
| /dev/ttyACM3 | Espressif USB JTAG (Bus Dev 006) | server_v5 |
| /dev/ttyACM2 | Espressif USB JTAG (Bus Dev 005) | client_v5 |
| /dev/ttyACM1 | Espressif USB JTAG (Bus Dev 004) | sensor_v5 (ID=1) |
| /dev/ttyACM0 | Espressif USB JTAG (Bus Dev 003) | sensor_v5 (ID=2) |
| /dev/ttyUSB0 | CP210x UART Bridge (Bus Dev 002) | sensor_v5 (ID=3) |

### Test results
- Server_v5 flashed to /dev/ttyACM3 — all 3 sensors discovered, registered, and polled successfully
- Sensor_v5 (ID=1) flashed to /dev/ttyACM1 — responding to POLL with 64 measurements
- Sensor_v5 (ID=2) flashed to /dev/ttyACM0 — responding to POLL with 64 measurements
- Sensor_v5 (ID=3) flashed to /dev/ttyUSB0 — responding to POLL with 64 measurements
- Client_v5 flashed to /dev/ttyACM2 — all 9/9 HTTP tests passed

### Phase 5a: Rectangular hex-packed circle grid

#### Changes
- **`crt_GridHtml.h`**: Changed circle grid layout from diamond pattern to rectangular hex-packed grid:
  - `computeRowSizes()` now returns rows of 8 circles (configurable via `COLS` constant) instead of the diamond 1, 2, ..., W, ..., 2, 1 pattern
  - Odd rows are offset by 12px (`marginLeft`) to create hex packing — circle centers remain equidistant in all 6 directions
  - `.grid-container` changed from `align-items: center` to `align-items: flex-start` with `width: fit-content` for proper left-aligned layout
  - `.row` removed `justify-content: center` since all rows have equal width
  - For 64 measurements: 8 rows of 8 circles each
- Updated sensorgrid_v5.md (grid view description updated from diamond to rectangular hex-packed)

#### Test results
- Server_v5 re-flashed to /dev/ttyACM3
- Client_v5 re-flashed to /dev/ttyACM2 — all 9/9 HTTP tests passed

### Phase 5b: Real MCP23017 sensor measurements

#### Summary
Added real hardware measurement support using MCP23017 GPIO expander, ADG706 column multiplexer, and 8x ADS1220 24-bit ADCs. When an MCP23017 is detected on I2C at startup, the sensor reads a physical 8×16 pressure sensor grid. If not detected, stub mode continues as before with simulated data. Measurement count increased from 64 to 128 (8×16 grid), requiring 2 ESP-NOW packets per sensor. MAX_VALUE updated from 1023 to 65535 for full 16-bit ADC range.

#### Created files (in `apps/sensorgrid_v5/sensor_v5/src/`)
- **`crt_IMeasurementProvider.h`** — abstract interface with `init()` and `measure(uint16_t* buffer)` methods
- **`crt_StubMeasurement.h`** — stub provider: generates 128 simulated values with 20ms delay, extracted from previous inline SensorNode code
- **`crt_MCP23017.h`** — header-only MCP23017 I2C GPIO expander driver with `McpPin` enum, register constants, and static `detect()` method for probing
- **`crt_ADG706.h`** — header-only ADG706 16-channel analog mux driver, controlled via MCP23017 pins
- **`crt_ADS1220.h`** — header-only ADS1220 24-bit ADC driver with turbo mode options table and `rawToUint16()` conversion
- **`crt_RealMeasurement.h`** — real measurement provider: full 16-column scan loop with batch ADC operations, EMA filter (factor 0.5), and row/column transposition for server display

#### Modified files
- **`crt_SensorGridPacket.h`** — `MEASUREMENT_COUNT`: 64 → 128 (256 bytes, 2 ESP-NOW packets)
- **`crt_SensorNode.h`** — refactored with `IMeasurementProvider` pattern: probes MCP23017 at init, selects real or stub provider, delegates `measure()` calls. Fixed deprecated `neopixelWrite` → `rgbLedWrite`.
- **`crt_GridHtml.h`** — `MAX_VALUE`: 1023 → 65535, histogram axis labels: 0/32768/65535
- **`crt_IndexHtml.h`** — `MAX_VALUE`: 1023 → 65535

#### Key design decisions
- Both `StubMeasurement` and `RealMeasurement` are always constructed as members (~200 bytes extra RAM), avoiding heap allocation. Only the active provider's `init()` is called.
- Data transposition in `measure()`: `buffer[col*8 + row] = sensorValues[row][col]` — server grid row = physical column, resulting in 16 rows × 8 columns display.
- Hardware pin assignments from ScoliosePCB2: I2C SDA=4, SCL=5; SPI SCLK=12, MISO=13, MOSI=11, CS=10; MCP reset=14, addr=0x24

#### Test results
- Server_v5 re-flashed to /dev/ttyACM3 — all 3 sensors discovered and polled
- Sensor_v5 (ID=1) flashed to /dev/ttyACM1 — stub mode, 128 measurements in 2 packets
- Sensor_v5 (ID=2) flashed to /dev/ttyACM0 — stub mode, 128 measurements in 2 packets
- Sensor_v5 (ID=3) flashed to /dev/ttyUSB0 — stub mode, 128 measurements in 2 packets
- Client_v5 flashed to /dev/ttyACM2 — all 9/9 HTTP tests passed
- Server serial confirmed: `pkt 1/2 (245 bytes)`, `pkt 2/2 (11 bytes)`, `128 measurements` per sensor

### Phase 5c: Remove-offset button + inverted sensor sequence

#### Summary
Added a "Remove offset" button to each sensor panel in the grid view. When pressed, current measurement values are captured as baseline offsets; subsequent readings display the difference (value minus offset), clamped to zero. Also inverted the sensor value output order in both RealMeasurement and StubMeasurement to mirror the grid display in both X and Y, matching the physical pressure-sensor geometry.

#### Modified files
- **`crt_GridHtml.h`** — added per-sensor `offsets` state, "Remove offset" button in each sensor widget, `removeOffset()` JS handler, offset subtraction in `updateSensor()` and `colorCells()`
- **`crt_RealMeasurement.h`** — reversed transpose loop order (col high→low, row high→low) to invert value sequence
- **`crt_StubMeasurement.h`** — reversed buffer fill order for consistency with real mode

#### Test results
- All 5 devices re-flashed, client_v5 9/9 HTTP tests passed

### Phase 5d: Max 2500 normalization button + stub value range

#### Summary
Added a "Max 2500" toggle button to the grid view, next to Normalize and Colorize. When active, the color scale normalizes to a max value of 2500 (matching the sensor output range). Max 2500 and Normalize are mutually exclusive — toggling one turns the other off. Stub measurement values now range 0–2500 instead of 0–65535.

#### Modified files
- **`crt_GridHtml.h`** — added "Max 2500" button, `max2500` state, `toggleMax2500()` with mutual exclusion against Normalize, updated `colorForValue()` to use 2500 as hi when `max2500` is active
- **`crt_StubMeasurement.h`** — counter wraps at 2501, per-index values computed as `(counter + i*19) % 2501` keeping all values in 0–2500 range

#### Test results
- All 5 devices re-flashed, client_v5 9/9 HTTP tests passed

### Phase 5e: Capture, calibration, and value normalization modes

#### Summary
Major overhaul of the grid view control panel. Renamed buttons ("Normalize" → "Norm Display", "Max 2500" → "MaxFixed Display", "Colorize" → "Color Display"). Made the fixed max value configurable via a "Fixed Max Display" input field (default 2500). Added a "Capture" button that identifies the sensor grid with the highest individual measurement, storing its max value (`maxCaptured`) and sum of all values (`maxSumCaptured`). Added "Calibrate Grams" input field (default 1000). Added two new value normalization modes: "Norm MaxCap" transforms displayed values to `calibrateGrams * (value - offset) / maxCaptured`, and "Norm SumCap" transforms to `calibrateGrams / maxSumCaptured * (value - offset) / maxCaptured`. These value normalization modes are separate from the display normalization (Norm Display, MaxFixed Display, Color Display) which controls color/gray mapping.

#### Modified files
- **`crt_GridHtml.h`** — renamed buttons, restructured controls into buttons + fields layout, added Capture/NormMaxCap/NormSumCap buttons, added maxCaptured/maxSumCaptured/calibrateGrams/fixedMax input fields, added `getDisplayValues()` function for value normalization pipeline, updated `colorForValue()` to use configurable fixedMax
- **`crt_ClientNode.h`** — updated test assertions from "Normalize"/"Colorize" to "Norm Display"/"Color Display"

#### Test results
- All 5 devices re-flashed, client_v5 9/9 HTTP tests passed

### Phase 5i: HX711 loadcell support

#### Summary
Added optional HX711 loadcell support to each sensor device. On startup, each sensor probes for an HX711 on IO6 (power), IO9 (ground), IO7 (SCK), IO8 (DOUT). If detected, raw loadcell readings are appended to the measurement data sent to the server via a 5-byte `LoadcellAppendix` (1 byte flag + 4 bytes int32_t raw value). The server parses this appendix, stores it per sensor, and exposes `hasLoadcell` and `loadcellRaw` in the `/api/allmeasurements` JSON endpoint.

The Grid View web page shows a per-sensor "Loadcell" section (hidden unless HX711 is detected) with:
- Current weight in grams
- Tare button (stores current raw value as zero offset)
- Known weight input field + Calibrate button (computes scale factor from known weight)
- Calibration parameters (tare offset, scale factor) stored in browser cookies for persistence

Calibration is done entirely in JavaScript using raw values from the sensor. Formula: `weight = (raw - tareOffset) / scaleFactor`.

#### New files
- **`sensor_v5/src/crt_HX711Measurement.h`** — HX711 wrapper class: powers HX711 via GPIO, detects presence via `wait_ready_timeout()`, non-blocking reads via `is_ready()` + `read()`

#### Modified files
- **`sensorgrid_common/crt_SensorGridPacket.h`** — added `LoadcellAppendix` packed struct
- **`sensor_v5/src/crt_SensorNode.h`** — integrated HX711Measurement: init/detect in `init()`, read in `update()`, append loadcell data in `handlePoll()`
- **`server_v5/src/crt_ServerNode.h`** — added `hasLoadcell`/`loadcellRaw` to `SensorState`, parse `LoadcellAppendix` from reassembly buffer, include in `/api/allmeasurements` JSON
- **`server_v5/src/crt_GridHtml.h`** — added loadcell CSS, HTML section per sensor panel (weight display, tare, calibrate), JavaScript for calibration/cookie storage
- **`client_v5/src/crt_ClientNode.h`** — added test assertions for `hasLoadcell`/`loadcellRaw` in API and loadcell UI elements in grid page
- **`main/main.cpp`** — added `crt::criticalSectionMutex` (required by HX711 lib's `TaskCriticalSection`)
- **`server_v5/src/server_v5_ino.h`** — temporarily changed `EXPECTED_SENSOR_COUNT` to 2 (only 2 ESP32-S3 sensors available this session)

#### Test results
- Server (ACM0), sensor id=1 (ACM2), sensor id=2 (ACM3), client (ACM1) flashed and running
- Server logs confirm: `lc=1 raw=0` parsed correctly for both sensors (stub sensors, no physical HX711 attached)
- Client_v5 9/9 HTTP tests passed, including new loadcell field verification

### Phase 5f: Sum statistic and filtered stats (EMA)

#### Summary
Added "sum" column to the statistics table (sum of all circle values). All stats (sum, max, average, sqrt(var)) are now updated using an Exponential Moving Average (EMA) filter: `displayed = displayed * filterFactor + (1 - filterFactor) * new`. Default filter factor is 0.9. Added editable "Stats Filter" text field below the other control fields.

#### Modified files
- **`crt_GridHtml.h`** — added `filteredSum/filteredMax/filteredAvg/filteredStd` per-sensor state, `getStatsFilter()` function, EMA update in `updateStats()`, "Stats Filter" input field

### Phase 5g: Running plot

#### Summary
Added a per-sensor running plot below the stats table. Plots the 3 largest circle values over the 20 most recent time slots (red = largest, green = 2nd, blue = 3rd). Vertical axis corresponds to the current display range (e.g. Fixed Max Display value when MaxFixed is active).

#### Modified files
- **`crt_GridHtml.h`** — added `<canvas>` running-plot elements, `plotHistory[]` per-sensor state, `updatePlot()` function, `getPlotMax()` helper

### Phase 5h: 3D surface view (WebGL)

#### Summary
Added a per-panel "3D Surface" toggle button that switches between the 2D circle grid and a 3D height-mapped mesh using custom WebGL (no external libraries). Vertex heights correspond to circle values, vertex colors use the same color/gray mapping as 2D view. Lighting with diffuse + specular shading. Histogram, stats, and running plot remain visible in both modes.

#### Modified files
- **`crt_GridHtml.h`** — added WebGL shaders (GL_VS, GL_FS), matrix math functions (m4Mul, m4Pers, m4LookAt), `initGL()`, `renderSurface()`, `toggle3D()`, per-sensor GL state, surface canvas elements

### Phase 5j: avResidualNoiseSum and negative circle values

#### Summary
Added "avResidualNoiseSum" calculation — captures average grid-sum noise over 1 second after removing offset. Updated Norm SumCap formula to use avResidualNoiseSum: `calibrateGrams / (maxSumCaptured - avResidualNoiseSum) * (value - offset)`. Circle values now support negative numbers (after offset subtraction).

#### Modified files
- **`crt_GridHtml.h`** — added residual noise collection state, 1-second sampling after `removeOffset()`, avResidualNoiseSum field, updated `getDisplayValues()` formula

### Phase 5k: Cookie persistence for grid view settings

#### Summary
Added browser cookie persistence for all grid view settings. On page load, all toggle button states, field values, and calibration parameters are restored from cookies.

#### Modified files
- **`crt_GridHtml.h`** — added `setCookie()`/`getCookie()` functions, `restoreSettings()` on page load, `onchange` handlers saving to cookies for all input fields, `saveToggleStates()` for button states

### Phase 5l: Per-circle value filter

#### Summary
Added per-circle EMA filtering with a separate filter constant. Added "Value Filter" text field (default 0.5) below "Stats Filter". Each circle value is smoothed independently: `filteredValues[i] = filteredValues[i] * vf + displayValues[i] * (1 - vf)`. Setting persisted in cookies.

#### Modified files
- **`crt_GridHtml.h`** — added `filteredValues` per-sensor state, `getValueFilter()` function, per-circle EMA in `updateSensor()`, "Value Filter" input field with cookie persistence

### Phase 5m: Removed Norm MaxCap, renamed Capture to Capture Sum

#### Summary
Removed the "Norm MaxCap" button and "maxCaptured" field from the grid view (no longer needed). Renamed "Capture" button to "Capture Sum". Cleaned up all related JS state and cookie handling.

#### Modified files
- **`crt_GridHtml.h`** — removed `normMaxCap` state, `toggleNormMaxCap()`, `maxCaptured` variable, associated cookie logic, simplified `doCapture()` to only track sum

### Phase 5n: Selected sensor info panel

#### Summary
Restructured the grid view: maxSumCaptured, avResidualNoiseSum, and Calibrate Grams fields moved from the main control panel into a "selected sensor info panel" (green border, hidden until a sensor panel is clicked). Clicking a sensor widget selects it (green border). These values are now per-sensor with per-sensor cookie persistence. Capture Sum operates on the selected sensor only.

#### Modified files
- **`crt_GridHtml.h`** — added `.selected-info-panel` CSS, `selectedSensorId` state, `selectSensor()`, `onCalGramsChange()`, per-sensor `maxSumCaptured`/`avResidualNoiseSum`/`calGrams`, updated `doCapture()` and `getDisplayValues()` for per-sensor state

### Phase 5o: avResidualNoise only on Remove Offset

#### Summary
Changed avResidualNoiseSum to only be updated when "Remove offset" is pressed, not when "Capture Sum" is pressed.

#### Modified files
- **`crt_GridHtml.h`** — removed residual noise collection from `doCapture()`

### Phase 5p: Norm IndivCap and per-circle capture tuples

#### Summary
Added "Norm IndivCap" toggle button (mutually exclusive with "Norm SumCap"). Renamed "Calibrate Grams" to "Calibrate Sum Grams". Each circle can store 3 capture tuples (captureValue, calibratedIndivGrams). Clicking a circle selects it (blue border), revealing a red-bordered "selected circle info panel" with 3 rows for capturing individual calibration points. Circles with all 3 tuples captured get a black border. Added "Reset Indiv Caps" button to reset all tuples for the selected sensor.

#### Modified files
- **`crt_GridHtml.h`** — added `.cell-selected`/`.cell-captured` CSS, `.circle-info-panel` UI, `indivCaps[]` per-sensor state, `selectCircle()`, `captureIndiv()`, `resetIndivCaps()`, `ensureIndivCaps()`, `updateCircleBorders()`, circle click handlers in `createGrid()`

### Phase 5q: localStorage persistence for indivCaps

#### Summary
Switched indivCaps storage from cookies to localStorage. With 128 circles × 3 tuples, the JSON data (~12KB) exceeded the 4KB cookie size limit. localStorage supports 5MB+.

#### Modified files
- **`crt_GridHtml.h`** — changed `setCookie`/`getCookie` calls for indivCaps to `localStorage.setItem`/`getItem`, fixed `ensureIndivCaps()` to preserve existing data when resizing and skip count=0

### Phase 5r: Remove Offset moved to info panel

#### Summary
Removed per-sensor "Remove offset" buttons from each sensor widget. Added a single "Remove Offset" button in the selected sensor info panel that operates on the currently selected sensor.

#### Modified files
- **`crt_GridHtml.h`** — removed 4 per-sensor offset buttons, added `doRemoveOffset()` function and "Remove Offset" button in selected info panel

### Phase 5s: Piecewise linear interpolation for Norm IndivCap

#### Summary
Implemented the Norm IndivCap display mode. Each circle's 3 capture tuples define a piecewise linear lookup curve from (0,0) through the captured points. Raw offset-compensated values are mapped through this curve to produce calibrated display values. Linear extrapolation is used beyond the last captured point.

#### Modified files
- **`crt_GridHtml.h`** — added `indivLookup()` function (piecewise linear interpolation/extrapolation), updated `getDisplayValues()` to use it when `normIndivCap` is active

### Phase 5t: Zero value for uncaptured circles in Norm IndivCap

#### Summary
In Norm IndivCap mode, circles with all tuples at zero now display 0 instead of the raw input value.

#### Modified files
- **`crt_GridHtml.h`** — changed `indivLookup()` to return 0 when no tuples are set

## Phase 6

### Summary
Created sensorgrid_v6 by fully copying sensorgrid_v5 and renaming all sub-apps from v5 to v6 (server_v6, sensor_v6, client_v6). No code changes, providing a clean baseline for v6 features.

### What was done
- Copied `apps/sensorgrid_v5/` to `apps/sensorgrid_v6/`
- Renamed directories, source files, includes, log strings, and documentation from v5 to v6
- Added v6 include paths to `main/CMakeLists.txt`
- Added v6 includes to `main/main.cpp`

### Phase 6a: Dynamic sensor discovery (time-based)

#### Summary
Changed the server from waiting for a fixed number of sensors to using a 10-second discovery window. After the window, the server transitions to operational mode if at least one sensor has registered. Green LED flashes during discovery window; red after window expires with no sensors. Old fixed-count behavior preserved via `USE_TIMED_DISCOVERY` define.

#### Modified files
- **`server_v6_ino.h`** — added `USE_TIMED_DISCOVERY` define, `DISCOVER_WINDOW_MS` constant
- **`crt_ServerNode.h`** — added `initMs` member, time-based discovery logic, conditional green/red LED flashing

### Phase 6b: Snapshot upload

#### Summary
Added an Upload button to the Snapshots panel, allowing previously downloaded snapshot files to be uploaded and replayed.

#### Modified files
- **`crt_GridHtml.h`** — added `btnSnapUpload` button and `snapFileInput` file input element
- **`crt_GridSnapshot.h`** (later split) — added `snapUpload(event)` function to parse and load JSON snapshot files

### Phase 6c: Record upload

#### Summary
Added an Upload button to the Record panel, allowing previously downloaded recording files to be uploaded and played back.

#### Modified files
- **`crt_GridHtml.h`** — added `btnRecUpload` button and `recFileInput` file input element
- **`crt_GridRecPlay.h`** (later split) — added `recUpload(event)` function to parse and load JSON recording files

### Phase 6d: Snapshot slider

#### Summary
Added a horizontal slider to the Snapshots panel for quick navigation between snapshots. The slider is only visible when more than 3 snapshots are present.

#### Modified files
- **`crt_GridHtml.h`** — added `snapSliderRow` element (initially hidden)
- **`crt_GridSnapshot.h`** (later split) — added `snapSliderChange(val)` function, slider sync with snapshot index

### Phase 6e: Play pause button and button group spacing

#### Summary
Added a Pause button for playback in the Record panel (separate from the recording pause). Added spacing between button groups to clarify grouping: Record/Pause/Stop | Play/Pause | Download/Upload.

#### Modified files
- **`crt_GridHtml.h`** — added `btnPlayPause` button, margin-left spacing between button groups
- **`crt_GridRecPlay.h`** (later split) — added `recPlayPause()` function, "playpaused" state handling
- **`crt_GridCss.h`** (later split) — added `.pause-active` CSS class (orange background)

### Phase 6f: Record slider

#### Summary
Added a horizontal slider to the Record panel, visible during playback. The slider syncs bidirectionally: dragging it sets the playback position, and during playback the slider automatically updates to reflect the current frame.

#### Modified files
- **`crt_GridHtml.h`** — added `recSliderRow` element (initially hidden)
- **`crt_GridRecPlay.h`** (later split) — added `recSliderChange(val)` function, slider range/position sync

### Phase 6g: CSS separation

#### Summary
Moved all CSS from inline `<style>` in the grid HTML to a separate `crt_GridCss.h` file, served via `/grid.css`.

#### Created files
- **`crt_GridCss.h`** — all CSS rules for the grid page

#### Modified files
- **`crt_GridHtml.h`** — removed inline CSS, added `<link>` to `/grid.css`
- **`crt_ServerNode.h`** — added `/grid.css` HTTP route

### Phase 6h: 3D surface separation

#### Summary
Moved the WebGL 3D surface rendering code to a separate `crt_Grid3D.h` file, served via `/grid3d.js`.

#### Created files
- **`crt_Grid3D.h`** — WebGL shaders, matrix math, surface rendering, 3D toggle function

#### Modified files
- **`crt_GridHtml.h`** — removed inline 3D code, added `<script src="/grid3d.js">`
- **`crt_ServerNode.h`** — added `/grid3d.js` HTTP route

### Phase 6i: JavaScript module separation

#### Summary
Split the remaining JavaScript from the monolithic grid HTML into six separate files, each served as a standalone `.js` resource. This significantly reduces the main HTML payload and improves maintainability.

#### Created files
- **`crt_GridCircle.h`** — grid/circle rendering (`createGrid`, `colorForValue`, `getDisplayValues`, `indivLookup`, etc.), served via `/gridcircle.js`
- **`crt_GridRecPlay.h`** — record/play functions (`recRecord`, `recPause`, `recStop`, `recPlay`, `recPlayPause`, `recDownload`, `recUpload`, `recSliderChange`), served via `/gridrecplay.js`
- **`crt_GridSnapshot.h`** — snapshot functions (`snapTake`, `snapClear`, `snapDownload`, `snapUpload`, `snapReplayStart`, `snapStepBack/Forward`, `snapSliderChange`), served via `/gridsnapshot.js`
- **`crt_GridLoadcell.h`** — loadcell support (`lcTare`, `lcCalibrate`, `updateLoadcell`), served via `/gridloadcell.js`
- **`crt_GridHistogram.h`** — histogram drawing and statistics (`createHistogram`, `updateHistogram`, `updateStats`), served via `/gridhistogram.js`
- **`crt_GridPlot.h`** — running plot of top 3 values (`updatePlot`, `getPlotMax`), served via `/gridplot.js`

#### Modified files
- **`crt_GridHtml.h`** — removed all extracted JS, added `<script>` tags for each new file
- **`crt_ServerNode.h`** — added 6 new HTTP routes

### Phase 6j: Capture error messages when normalization active

#### Summary
When Capture Sum or Capture Indiv buttons are pressed while Norm SumCap or Norm IndivCap is active, the capture is blocked and an error message is shown: "Please first disable NormSumCap mode and wait a few seconds." The error disappears once the normalization mode is disabled.

#### Modified files
- **`crt_GridHtml.h`** — added `captureError` and `captureIndivError` span elements, error styling (red, bold), `clearCaptureErrors()` function, guard logic in `doCapture()` and `captureIndiv()`

### Phase 6k: Button spacing

#### Summary
Added additional spacing between button groups for clearer visual grouping: between Color Display and Norm SumCap, between Stop and Play, between Pause and Download.

#### Modified files
- **`crt_GridHtml.h`** — added `margin-left: 1rem` to Norm SumCap, Play, and Download buttons

### Phase 6l: Remove average and sqrt(var) from statistics

#### Summary
Removed the "average" and "sqrt(var)" columns from the statistics tables, along with all related calculations. Only "sum" and "max" remain.

#### Modified files
- **`crt_GridHtml.h`** — removed `avg` and `std` table headers and cells from all 4 sensor stats tables
- **`crt_GridHistogram.h`** — simplified `updateStats()` to only compute sum and max (removed mean, variance, and standard deviation calculations)

### Flash status
- Server_v6 flashed to /dev/ttyACM0

## Phase 7

### Summary
Created sensorgrid_v7 by fully copying sensorgrid_v6 and renaming all sub-apps from v6 to v7 (server_v7, sensor_v7, client_v7). No code changes, providing a clean baseline for v7 features. As the code is functionally identical, no reprogramming of the devices was needed.

### What was done
- Copied `apps/sensorgrid_v6/` to `apps/sensorgrid_v7/`
- Renamed directories, source files, includes, log strings, and documentation from v6 to v7 (including the `doc/mermaid/*.mmd` and `doc/img/*.svg` object model files)
- Added v7 include paths to `main/CMakeLists.txt`, listed above v6 so the latest `crt_SensorGridPacket.h` is picked up
- Added v7 includes to `main/main.cpp`, with `server_v7.ino` active (the v6 includes were commented out but retained)

### Verification
- Built successfully with each of `server_v7.ino`, `sensor_v7.ino` and `client_v7.ino` active in turn; `server_v7.ino` left as the active app
- No devices were connected, so no on-target test was run. Not needed for this phase: v7 is byte-for-byte equivalent in behaviour to the already verified v6.

### Note
- The app binary is 0xF9A40 bytes against an app partition of 0x100000 — only 2% free. This is not a v7 regression (v6 was the same size), but adding v7 functionality will require attention to the partition layout.

### Phase 7a: microSD interconnection plan

#### Summary
Design-only phase, no code changes. Produced a wiring scheme for connecting a microSD card module (labelled "simcard" in the assignment; the module is in fact a microSD adapter — a SIM holder has no SPI) to the server's ESP32-S3 devkit. The goal it serves: move the static files served by server_v7 off the flash to relieve the 2% free app partition noted above.

#### Hardware
- Module: microSD adapter with a 74LVC125A quad buffer **and** an AMS1117 regulator -> **VCC = 5V**. (Without the regulator it would have been 3.3V; feeding 5V to a regulator-less board destroys the card, so the variant had to be established first.)
- Card: 8GB microSD = SDHC, to be formatted FAT32.
- The server devkit had no pins connected to anything yet, so the whole pin space was available.

#### Wiring scheme
| SD module | ESP32-S3 | IO_MUX function |
|-----------|----------|-----------------|
| `GND`  | `GND`     | |
| `VCC`  | `5V`      | AMS1117 regulates to 3.3V |
| `CS`   | `GPIO10`  | FSPICS0 |
| `MOSI` | `GPIO11`  | FSPID |
| `SCK`  | `GPIO12`  | FSPICLK |
| `MISO` | `GPIO13`  | FSPIQ |

Plus: 10k pull-up from `GPIO10` (CS) to 3.3V (the pin floats during reset), and a 10-47uF capacitor at the module's VCC (SD cards draw 100mA+ current spikes).

#### Key design decisions
- **SPI2 (FSPI) IO_MUX pins instead of the right-side header.** IO_MUX allows up to 80MHz where the GPIO matrix caps at 40MHz — and SD-SPI runs up to 40MHz, exactly at that limit. Costs nothing here since the devkit was empty. Note that this is the same pin set `crt_RealMeasurement.h` uses for the ADS1220 on the *sensor* devices; different physical devices, so no conflict, and it keeps the project convention consistent.
- **IO_MUX does not reduce CPU load** — that is a common misconception. It affects maximum clock and signal delay only. CPU relief comes from **DMA**, which works equally on both routings. For Phase 7b this means: use the ESP-IDF `sdspi` driver (`SDSPI_HOST_DEFAULT()` + `SPI_DMA_CH_AUTO`), not the Arduino `SD.h` library, which does byte-wise SPI without DMA.
- **SDMMC (the dedicated, genuinely CPU-cheaper peripheral) is not possible with this module.** Wiring-wise it would fit — on the card `CS`=DAT3, `MOSI`=CMD, `SCK`=CLK, `MISO`=DAT0, so 1-bit SDMMC is the same four wires. But SDMMC needs CMD and DAT0 to be bidirectional, and the 74LVC125A buffers in the path are unidirectional. SPI mode it is. A different, unbuffered adapter would be needed to change this.

#### Pins deliberately avoided
| Pin | Reason |
|-----|--------|
| `GPIO0`, `GPIO45` | strapping pins (BOOT / VDD_SPI select); a pull-up on the module can break booting |
| `GPIO48` | in use as the RGB status LED (`crt_ServerNode.h` -> `neopixelWrite(RGB_BUILTIN, ...)`) |
| `GPIO38` | is the RGB LED instead of 48 on some DevKitC-1 revisions |
| `GPIO19`, `GPIO20` | native USB D-/D+, used to flash and monitor the server |
| `GPIO35/36/37` | physically committed on modules with octal PSRAM. PSRAM is not enabled in `sdkconfig` and `crt_SensorNode.h` already uses 35 as `SNAPSHOT_PIN`, so they are probably free — but there was no need to take the risk |

Note: `GPIO12` is a strapping pin (MTDI) on the classic ESP32, but **not** on the ESP32-S3, where the strapping pins are only 0, 3, 45 and 46.

#### Status
- Wiring scheme delivered; nothing connected or built yet. Phase 7b (the `hello_simcard` test app) follows.

### Phase 7b: hello_simcard test app

#### Summary
Built and verified the standalone `hello_simcard` app on the real hardware. The microSD module works:
both cards tested mount, the read-back matches what was written, and the throughput is roughly 0.5-0.7 MB/s.
The card is proven. Along the way, the assumption that 40 MHz depends on wiring quality was measured and
disproven — the 20 MHz ceiling turns out to be a protocol matter, not an electrical one.

#### Hardware as finally connected
- Module fed from an **external** 5V supply, GND common with the devkit, **47uF** buffer capacitor.
  A larger capacitor was tried first and crashed the PC twice: its inrush charging current browned out
  the host USB 5V. 47uF is the working compromise.
- Wiring as per phase 7a: CS=GPIO10, MOSI=GPIO11, SCK=GPIO12, MISO=GPIO13, 10k pull-up on CS.
- Short custom-cut breadboard leads, not dupont wires.

#### Created files
- **`apps/hello_simcard/src/`**
  - `crt_SdCard.h` - owns the SPI bus, the card handle and the FAT mount; offers file/directory access and card properties
  - `crt_SdCardTest.h` - control object: runs the five-step sequence once at boot, reports the verdict on the RGB LED
  - `hello_simcard.ino` / `hello_simcard_ino.h` - Arduino wrapper holding the pin and frequency configuration
- **`apps/hello_simcard/doc/`** - `hello_simcard.md` (summary, object model, object list, call trees, full speed analysis), `test.md` (measured results), plus `mermaid/` and `img/`
- **`apps/hello_simcard/tests/`** - empty, matching the other apps (the app itself is the test)

#### Modified files
- **`main/main.cpp`** - added the `hello_simcard.ino` include (active; the v7 includes are commented out)
- **`main/CMakeLists.txt`** - added the `apps/hello_simcard/src` include path

#### Measured results (20 MHz, both cards pass 5/5)
| Card (CID name) | Type | Capacity | Write | Read |
|-----------------|------|----------|-------|------|
| `SD16G` | SDHC | 7684 MB | 664-672 kB/s | 478-483 kB/s |
| `CBADS` | SDHC | 15115 MB | 630 kB/s | 675 kB/s |

Despite similar packaging these are demonstrably different cards: different CID name, different capacity,
and an opposite read/write balance.

#### Key finding: what limits the speed to 20 MHz
Anything above 20 MHz fails identically on **both** cards, always with
`sdmmc_enable_hs_mode_and_check: send_csd returned 0x108`.

- `sdmmc_enable_hs_mode_and_check()` (IDF `components/sdmmc/sdmmc_sd.c`) switches the card into SDR25
  high-speed mode via CMD6 as soon as `host.max_freq_khz > SDMMC_FREQ_DEFAULT` (20000), then re-reads
  the CSD. That re-read fails.
- That check is init step 140 in `sdmmc_init.c`; the host clock is only raised at step **160**. The
  failure therefore happens while the bus is still at its 400 kHz probing speed.
- **Decisive experiment:** requesting 20001 kHz also fails, while the SPI divider makes its actual bus
  clock identical to the passing 20000 kHz case (80/4 = 20 MHz; the next step up, 80/3 = 26.7 MHz,
  exceeds the request). Same clock, opposite outcome — so the mode switch is the variable, not the speed.

This rules out the clock rate, signal integrity, the wiring and the 74LVC125A buffer. That buffer is
stateless and combinational, transparent at 400 kHz, and demonstrably works at 400 kHz during every
successful mount. Two candidates remain and could not be separated with the cards at hand: either both
cards share a controller with a broken CMD6 in SPI mode, or the high-speed switch over SPI does not work
on this IDF/host combination at all. A third card from a genuinely different manufacturer would decide it.

Whether the module and wiring could carry 40 MHz *electrically* remains untested — the card refuses
before the clock is ever raised.

#### Is 40 MHz worth chasing?
Probably not. At 20 MHz a single SPI data line offers 2.5 MB/s; we measure 0.48-0.68 MB/s, i.e. 19-27%
of that. The clock is not the bottleneck — FAT bookkeeping, per-block CRC and the card's internal timing
are. The real lever for throughput would be SD 4-bit mode (four data lines at the same clock), which needs
a module without the unidirectional 74LVC125A buffer: either a plain bufferless microSD socket breakout
(the ESP32-S3 is a 3.3V host, so no level shifting is needed at all) or a purpose-built bidirectional SD
transceiver such as the **TI TXS0206A** (auto-direction sensing, up to 60 MHz / 60 Mbps per channel) or
the **TI TXS02612** (SDIO port expander with level translation). Note that 4-bit mode does not depend on
the CMD6 switch our cards reject.

#### Defects found and fixed
- **Stack overflow at test 5/5**: `DirEntry entries[32]` (~2.3 kB) sat on the 3584 byte main task stack.
  Moved to the heap.
- **Misleading mount diagnostic**: it blamed power and wiring unconditionally, which at >20 MHz points
  exactly the wrong way. Now a separate message when a high-speed rate was requested, recommending the
  20 MHz fallback.

#### Known open issue
The MISO probe assumes a powered card holds MISO high at idle. `SD16G` does, `CBADS` does not — so the
probe warns about missing power or a missing MISO connection while everything works. Card-dependent and
unreliable; it should be softened to a neutral observation.

#### Relevance to the original goal
Phase 7a introduced the card to relieve the app partition, which was 98% full. That premise has since
weakened: the devkit has 16 MB of flash while the image header and partition table only use 2 MB
(`W spi_flash: Detected size(16384k) larger than the size in the binary image header(2048k)`). Re-partitioning
is likely the cheaper route for server_v7's static files, which makes `hello_simcard` primarily a piece of
proven hardware rather than a stepping stone. That decision is for a following phase.

#### Status
- Card proven, 5/5 on both cards at 20 MHz, LED green. The device is left with the working 20 MHz build.

### Phase 7c: unlocking the flash beyond the 1MB app partition

#### Summary
The app partition went from **2% free to 76% free** without a single line of application code changing —
it was purely configuration. The phase was asked as "use the full 16MB of the N16R8", but ended at an
**8MB** layout on purpose, because at that time the project built every app from one shared `sdkconfig`
and one partition table, and the sensor boards only have 8MB. That constraint has since been removed: the
project now has per-board builds (see "Superseded by per-board builds" at the end of this chapter), so the
server does run a 16MB layout today. The measurements and the two root causes below are what still matter.

#### Why the flash was unused
Two independent causes, both configuration:
- `CONFIG_ESPTOOLPY_FLASHSIZE_2MB=y` — the binary image header claimed 2MB, which is what produced the
  boot warning `Detected size(16384k) larger than the size in the binary image header(2048k)`. The chip
  itself was correctly detected all along.
- `CONFIG_PARTITION_TABLE_SINGLE_APP=y` — the build used the **built-in** `partitions_singleapp.csv`
  (nvs + phy_init + a 1MB factory app), not the `partitions.csv` in the project root. That file was
  configured as `CONFIG_PARTITION_TABLE_CUSTOM_FILENAME` but never *selected*, so it had no effect at all.
  It describes a 4MB OTA layout (app0/app1/spiffs) that does not match this project's factory-only setup.

The second cause is the nastier one: a custom filename that is set but not selected looks configured and
does nothing. Both `sdkconfig.server.defaults` and `sdkconfig.sensor.defaults` therefore set
`CONFIG_PARTITION_TABLE_CUSTOM_FILENAME` *and* rely on `CONFIG_PARTITION_TABLE_CUSTOM=y` from the shared
`sdkconfig.defaults`.

#### Key finding: the boards do not have the same flash
Measured with `esptool.py flash_id` (read-only, flashes nothing):

| Board | Port | Module | Flash | PSRAM |
|-------|------|--------|-------|-------|
| server devkit | ACM0 | ESP32-S3-N16R8 | 16MB external | 8MB embedded |
| sensor 3 | USB0 | ESP32-S3-MINI-1-N8 | **8MB embedded (XMC)** | none |

This is a durable hardware fact and it is why a single flash-size setting cannot be right for both. The
old 2MB/1MB setup was accidentally safe: a 2MB header with a 1MB app fits any board of 2MB or more. A
16MB table on a shared config would *not* have been safe, and it would have failed **silently** — the
sensor's app is only ~1MB and sits at 0x10000, so it boots happily while the table claims flash above
0x800000 that does not physically exist. That only surfaces once something actually touches the data
partition.

Hence the choice at the time: one 8MB table, the common denominator. `factory` became 4MB, which was what
the phase was really after, and the server's upper 8MB was simply left unused.

#### Verification (phase 7c, on the then-current 8MB layout)
- Build: `app-template.bin 0xf9a40 bytes. Smallest app partition is 0x400000 bytes. 0x3065c0 bytes (76%) free.`
  (was 0x100000 and 2% free)
- Boot log reported `SPI Flash Size : 8MB` with `factory 00010000 00400000` and `spiffs 00410000 003f0000`
- `W spi_flash: Detected size(16384k) larger than the size in the binary image header(8192k)` reappeared on
  the server — now correct rather than a symptom: the chip is 16MB and we deliberately used 8. On the
  sensor board the 8MB header matched the chip exactly, so no warning there.
- server_v7 ran: AP `SCOLIOSE` on 192.168.4.1, WebServer on port 80
- End-to-end over ESP-NOW with a sensor_v6 board (identical to sensor_v7 at that point):
  `REGISTER from sensor 3`, `DATA from sensor 3, pkt 1/2 (245 bytes)` + `pkt 2/2 (17 bytes)`,
  `Sensor 3 -> 128 measurements`. The repeated `Broadcast DISCOVER (1/3 registered)` is designed
  behaviour: `EXPECTED_SENSOR_COUNT` is 3 and only one sensor was powered.
- Also verified on the real 8MB sensor board (USB0): `Sensor node v7 starting, id=3`,
  `MCP23017 detected, using real measurement`, `ESP-NOW ready`,
  `Received POLL, sent 2 pkt(s) id=3 val=6 lc=1 (128 measurements)`

#### `nvs` and `phy_init` must keep their offsets
Both tables written in this phase kept `nvs` at 0x9000 (24K) and `phy_init` at 0xf000 (4K) — the exact
offsets and sizes of the built-in table they replace — so existing NVS contents survive a repartition.
Confirmed on target: WiFi came up with `config NVS flash: enabled` and the phy calibration loaded
normally. The current `partitions_server_16mb.csv` and `partitions_sensor_8mb.csv` keep the same two
entries, so that property still holds.

#### Two settings were silently living on one machine only
`sdkconfig` is in `.gitignore` (line 13), so every setting in it existed only locally. A partition table
in git does not help if nothing selects it: a fresh clone would silently revert to a 2MB header and the
built-in 1MB app partition, undoing this phase without a trace. That is why this phase introduced an
`sdkconfig.defaults` — and generating a config from scratch in an isolated build directory to test it
turned up two settings that were being lost beyond the two the phase was about:

| Setting | Why it matters |
|---------|----------------|
| `CONFIG_IDF_TARGET="esp32s3"` | Without it a fresh checkout builds for the **plain ESP32** — the IDF default — and every `SOC_*` setting comes out wrong. |
| `CONFIG_FREERTOS_HZ=1000` | CleanRTOS requires 1 tick == 1ms; the IDF default is 100Hz, i.e. 10ms per tick. `libs/CleanRTOS/src/crt_Handler.h` names this exact setting in a comment: *"This Handler class assumes that 1 tick equals 1ms ... update in sdkconfig: CONFIG_FREERTOS_HZ=1000"*. Losing it does not fail the build — it silently makes every delay and timer ten times coarser. |

Both now live in the shared `sdkconfig.defaults`, so this finding survived the rework. Note that
`sdkconfig.defaults` is a *seed*, not a mirror: settings changed later via `menuconfig` do not flow back
into it, and an existing `sdkconfig` takes precedence over it. Only deliberate choices belong there.

#### Consequence for phases 7a/7b
The premise of 7a — a 98% full app partition — is gone: the same binary leaves 76% free, with a multi-MB
data partition on top of that. Moving server_v7's static files to the microSD card is therefore no longer
necessary to relieve memory. The `hello_simcard` app remains valid as proven hardware, and the card stays
an option for data that should outlive a reflash or be swapped between machines, but it is no longer on
the critical path.

#### PSRAM deliberately left disabled
The server's N16R8 carries 8MB of embedded PSRAM (`flash_id` reports `Features: WiFi, BLE, Embedded PSRAM
8MB`), which is separate from the flash this phase is about, and nothing asks for it. The sensor's
MINI-1-N8 has none. Beyond that, octal PSRAM commits GPIO35/36/37, and `crt_SensorNode.h:53` uses GPIO35
as `SNAPSHOT_PIN`, which the sensor boards really do use (`Snapshot button configured on GPIO35`). So
enabling PSRAM is a server-only setting with a pin clash on the sensors — now cheap to do per board, but
still unmotivated.

#### Superseded by per-board builds
This chapter's one-config-for-every-board premise no longer holds, and the "revisit with per-board configs
if server storage ever exceeds ~4MB" note it ended on is exactly what happened: the autocalibration work
grew server_v7's web content. The project now builds per board type:

| | server | sensor |
|---|---|---|
| script | `build_server.sh` / `.bat` | `build_sensor.sh` / `.bat` |
| build dir | `build_server` | `build_sensor` |
| config | `sdkconfig.server` | `sdkconfig.sensor` |
| seeds | `sdkconfig.defaults` + `sdkconfig.server.defaults` | `sdkconfig.defaults` + `sdkconfig.sensor.defaults` |
| flash size | 16MB | 8MB |
| table | `partitions_server_16mb.csv` (app 6M) | `partitions_sensor_8mb.csv` (app 3M) |

App selection and sensor id moved out of the sources too: `idf.py -D SENSORGRID_APP=server_v7|sensor_v7|client_v7`
and `-D SENSORGRID_SENSOR_ID=<n>` become `#define`s via `main/CMakeLists.txt`, with the manual `#include`
in `main.cpp` and the `SENSOR_ID` in `sensor_v7_ino.h` as fallback. So the server now gets its 16MB after
all — the literal request of this phase — and the silent-failure risk that forced 8MB is gone, because the
sensors no longer share the server's table.

The files this phase created (`partitions_8MB.csv`, and its single-table `sdkconfig.defaults`) were dropped
in favour of that setup and no longer exist.

#### Status
- Done and verified at the time on both board types, from one shared 8MB layout. Since replaced by the
  per-board builds above; this chapter is kept for the two root causes, the `flash_id` measurements, and
  the two settings that were being lost.

### Per-board builds: server 16MB, sensor 8MB (post-7c rework)

*This chapter is reconstructed from the committed files (commits `715e5ef`..`df3515d`), not from a
working session — the rework was done on another machine. The decisions below are read out of the code
and the comments in it; the verification at the end is the one thing measured here.*

#### Why
Phase 7c ended on an explicit escape hatch: *"If server-side storage ever genuinely exceeds ~4MB,
revisit with per-board configs then."* The autocalibration work (`crt_GridAutoCalib.h`,
`crt_GridAutoCalibUi.h`) and the recording views grew server_v7's embedded web content, and the account
system (`crt_AccountHtml.h` alone is ~500 lines of embedded HTML/CSS) added more. The shared-config
premise — one `sdkconfig`, one partition table, sized for the smallest board — was what kept the server
at a 4MB app partition on a 16MB chip. So the hatch was taken.

#### What replaced it
Two parallel builds that share nothing but the sources and the common seed. `README.md` documents the
usage; this is the shape and the reasoning:

| | server | sensor |
|---|---|---|
| script | `build_server.sh` / `build_server.bat` | `build_sensor.sh` / `build_sensor.bat` |
| build dir | `build_server/` | `build_sensor/` |
| generated config | `sdkconfig.server` | `sdkconfig.sensor` |
| seeds | `sdkconfig.defaults` + `sdkconfig.server.defaults` | `sdkconfig.defaults` + `sdkconfig.sensor.defaults` |
| flash size | 16MB | 8MB |
| table | `partitions_server_16mb.csv` | `partitions_sensor_8mb.csv` |
| factory app | 6M at 0x10000 | 3M at 0x10000 |
| spiffs | 0x610000, 0x9F0000 (~9.9M) | 0x310000, 0x4F0000 (~5M) |
| default port | `/dev/ttyACM0` (COM5) | `/dev/ttyACM1` (COM6) |

Both tables total their chip exactly: 0x610000 + 0x9F0000 = 0x1000000 (16MB), and
0x310000 + 0x4F0000 = 0x800000 (8MB). Separate build directories and separate `sdkconfig`s mean the two
never overwrite each other's configuration, which is what made the shared setup fragile — switching board
type previously meant a reconfigure plus a full rebuild.

The server's app partition goes 1M (pre-7c) -> 4M (7c, shared) -> **6M**. The sensor goes 1M -> 4M -> 3M;
that is a reduction on paper but irrelevant in practice, since sensor_v7's binary is around 1MB and the
space it gives back goes to its spiffs partition.

#### What carried over from 7c
- **`nvs` at 0x9000 (24K) and `phy_init` at 0xf000 (4K)** in both tables — the offsets of the built-in
  table they replace, so existing NVS contents (WiFi calibration among others) survive a repartition.
- **`CONFIG_IDF_TARGET="esp32s3"` and `CONFIG_FREERTOS_HZ=1000`** are in the shared `sdkconfig.defaults`.
  These are the two settings 7c found were living on one machine only; both are silent failures when
  lost (wrong target, or every delay ten times coarser).
- **`CONFIG_PARTITION_TABLE_CUSTOM=y`** sits in the shared seed, and each per-board seed sets
  `CONFIG_PARTITION_TABLE_CUSTOM_FILENAME` *and* `CONFIG_PARTITION_TABLE_FILENAME`. That belt-and-braces
  is the direct lesson of 7c, where a custom filename was set while `PARTITION_TABLE_SINGLE_APP` was
  still selected — so the setting looked configured and did nothing.

The shared seed also carries what the Arduino-as-component setup needs: `CONFIG_AUTOSTART_ARDUINO` off
(`setup()`/`loop()` are called from `app_main`), the five mbedTLS PSK options, `CONFIG_COMPILER_CXX_EXCEPTIONS=y`,
and `CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y` so `idf.py monitor` shows `ESP_LOG` output over the built-in
USB port the devkits hang on.

#### App selection moved out of the sources
Previously the active app was chosen by commenting an `#include` in `main.cpp`, and the sensor id by
editing `SENSOR_ID` in `sensor_v7_ino.h` — both source edits, both easy to forget before a flash, and
`main.cpp` is shared with every older app generation.

Now `main/CMakeLists.txt` turns two CMake cache variables into defines:
- `idf.py -D SENSORGRID_APP=server_v7|sensor_v7|client_v7` -> `#define SENSORGRID_APP_<UPPER> 1`
- `idf.py -D SENSORGRID_SENSOR_ID=<n>` -> `#define SENSORGRID_SENSOR_ID <n>`

`main.cpp` selects on `SENSORGRID_APP_SERVER_V7` / `_SENSOR_V7` / `_CLIENT_V7`, and `sensor_v7_ino.h`
guards its id with `#ifndef SENSORGRID_SENSOR_ID`. Both keep the old manual choice in the `#else` /
`#ifndef` branch, so editing `main.cpp` by hand still works and nothing in the older app generations
changed behaviour. The build scripts set `SENSORGRID_APP` always and `SENSORGRID_SENSOR_ID` only when the
third argument is given.

#### Also gitignored
`sdkconfig.server`, `sdkconfig.sensor` and their `.old` siblings, plus `build_*.log` and `flash_*.log`.
The two build directories were already covered by the existing `build_*/` pattern. So the committed
truth is the five defaults files and the two tables; everything generated stays out.

#### Finding: the .sh scripts were not executable
Both `build_server.sh` and `build_sensor.sh` were committed with mode `100644`, while `README.md`
prescribes `./build_server.sh [actie] [poort]`. On a fresh clone (and in WSL) that fails with
`/bin/bash: ./build_server.sh: Permission denied`, exit 126 — the `.bat` variants are unaffected since
Windows does not use a mode bit. Fixed by setting the bit (mode `100755`); `bash build_server.sh ...`
was the workaround.

#### Verification of the server build (WSL, 2026-10-12)
`./build_server.sh build` from a clean state — no `build_server/`, no `sdkconfig.server` — so the script
took its first-run path (`idf.py set-target esp32s3` seeded from `sdkconfig.defaults` +
`sdkconfig.server.defaults`) and then built all 1839 targets. Exit 0.

- `app-template.bin binary size 0x11f460 bytes. Smallest app partition is 0x600000 bytes.
  0x4e0ba0 bytes (81%) free.`
- The generated partition table matches the csv exactly: `nvs` 24K at 0x9000, `phy_init` 4K at 0xf000,
  `factory` 6M at 0x10000, `spiffs` 10176K at 0x610000.
- `sdkconfig.server` came out with everything the two seeds prescribe:
  `CONFIG_IDF_TARGET="esp32s3"`, `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` / `="16MB"`,
  `CONFIG_PARTITION_TABLE_CUSTOM=y` with both filename settings on `partitions_server_16mb.csv`,
  `CONFIG_FREERTOS_HZ=1000`, `CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`,
  `CONFIG_COMPILER_CXX_EXCEPTIONS=y`, and `# CONFIG_AUTOSTART_ARDUINO is not set`.
- The flash command the build prints carries `--flash_size 16MB`, i.e. the image header now matches the
  chip — the mismatch warning 7c lived with is gone on the server.
- `git status` stays clean apart from intended edits: `build_server/` and `sdkconfig.server` are both
  ignored as designed.

Only pre-existing warnings, all from `libs/TFT_eSPI` and unrelated to sensorgrid: the
`DMA is not supported on the ESP32 S3` `#warning`, and `-Wmissing-field-initializers` on a few
`spi_bus_config_t` / `spi_device_interface_config_t` initialisers.

Not flashed — this was a build check only.

**Size in perspective.** server_v7 is now 0x11f460, up from 0xf9a40 measured in 7c: about 154KB (+15%)
of autocalibration, recording views and account pages. That still fits 7c's 4M partition at 71% free, so
the 6M is headroom rather than a binary that had outgrown the previous layout. The partition that was
genuinely too small is the original built-in 1M one, which this binary exceeds outright.


#### Flashed and verified on target (ACM0, 2026-10-12)
`./build_server.sh flash /dev/ttyACM0` — exit 0, all three images written with `Hash of data verified`
(bootloader at 0x0, partition table 3072 bytes at 0x8000, app 1176672 bytes at 0x10000, 9.8s at
~957 kbit/s), then `Hard resetting via RTS pin`.

The boot log confirms the repartition took effect:
```
I (28) boot.esp32s3: SPI Flash Size : 16MB
I (28) boot: Partition Table:
I (28) boot: ## Label            Usage          Type ST Offset   Length
I (29) boot:  0 nvs              WiFi data        01 02 00009000 00006000
I (29) boot:  1 phy_init         RF data          01 01 0000f000 00001000
I (29) boot:  2 factory          factory app      00 00 00010000 00600000
I (30) boot:  3 spiffs           Unknown data     01 82 00610000 009f0000
I (254) boot: Loaded app from partition at offset 0x10000
```
- **No `Detected size(16384k) larger than the size in the binary image header` warning.** 7c had to live
  with it (8MB header on a 16MB chip); the server's header now matches its flash exactly.
- **NVS survived the repartition**, as the kept offsets intended: `wifi:config NVS flash: enabled` and
  `phy_init: phy_version 701` both load normally.
- server_v7 runs: `AP SSID: SCOLIOSE`, `AP IP: 192.168.4.1`, `WebServer started on port 80`,
  `ESP-NOW init OK`, STA MAC `10:20:BA:4B:DF:94` / AP MAC `10:20:BA:4B:DF:95`, `Expecting 3 sensors`.
- `Broadcast DISCOVER (0/3 registered)` repeating is the designed behaviour with no sensors powered —
  none were attached to WSL for this check.

So the server half of the per-board setup is proven end to end: seeds -> config -> table -> flash -> boot.
The sensor half is still only proven by inspection of its files.

#### Status
- **Server: proven end to end.** Built from scratch, flashed to ACM0, boots on the 16MB header with the
  6M factory partition, NVS intact, server_v7 serving on 192.168.4.1.
- **Sensor: not exercised.** `./build_sensor.sh` needs a sensor module on a port, and only
  `/dev/ttyACM0` (the server devkit) was attached to WSL. The sensor half rests on file inspection only.
- The `.sh` executable-bit fix is in the working tree, not yet committed.

### Grid View: display controls as radio groups
The toggle buttons above the grid became three framed radio groups:
- **Sensor Value**: Raw / Norm SumCap / Norm IndivCap / Norm AutoCal, now stacked vertically.
- **Kleurnormalisatie**: Normalised / MaxFixed. These replace Norm Display and MaxFixed Display. Under
  MaxFixed there is a slider with the Fixed Max field beneath it; both are grayed out under Normalised.
- **Display**: Grays / Colors, replacing Color Display.

The fixed maximum now exists twice: `fixedMaxRaw` (1..65535, used while Sensor Value is Raw) and
`fixedMaxGrams` (1..3500, used in the three gram modes). Slider and field show the one belonging to the
active mode, and `getFixedMax()` returns it, so circles, 3D surface and plot follow without other changes.
Out-of-range input is clamped; unparseable input restores the previous value.

The radio buttons have no "neither" state, while the old buttons did (range 0..65535). Old cookies and old
meta files map onto the new model: "neither" becomes MaxFixed with raw 65535 (identical view), and old
MaxFixed with value X becomes raw X and grams min(X, 3500). New cookies: `gvColorNorm`, `gvFixedMaxRaw`,
`gvFixedMaxGrams`; meta gains `fixedMaxRaw`/`fixedMaxGrams`.

Hovering 1.5 s over a radio button or a group title shows a short explanation. This uses a custom tooltip
(`data-tip`, `#tipBox`), because the delay of the browser's own `title` tooltip cannot be set. After a
recording or snapshot download, a "download completed" popup shows under the button for 1 s. It appears
when the download is handed to the browser; a page cannot observe when the file has actually been written.

client_v7's grid-page check now looks for "Kleurnormalisatie" and the `colorized` radio group instead of
the old button labels.

Verification: the page was run in headless Chrome with an injected test script (25 checks covering
ranges, clamping, raw/gram switching, graying out, cookies, old and new meta, tooltip timing, popup
lifetime), and screenshots confirmed the layout. server_v7 was built and flashed to ACM0. client_v7 was
not rebuilt.

Follow-up in the recording player:
- `sensor_val` and `loadcell_val` sit stacked in a small framed box. `sensor_val` carries `(raw)` under
  Raw and `g` otherwise. `loadcell_val` is always `g`, because the loadcell curve is grams in every mode
  (`recLcGramOfFrame`).
- The single y-axis checkbox, and the y-clip fields that come with it, are hidden under Raw. Comparing
  raw counts with grams on one axis means nothing, so `singleY` is also ignored there while the checkbox
  keeps its state for the gram modes.

Verified headless with a synthetic recording (10 checks, plus screenshots in Raw and SumCap), then built
and flashed to ACM0.

### Grid View: calibration controls only for Admin
For roles other than Admin (Gebruiker, Onderzoeker), the grid page hides:
- Stats Filter and Value Filter. Their getters return the defaults 0.9 and 0.5 regardless of the field,
  and the fields are reset to those values. Cookies are left alone, since they hold what an Admin set in
  this browser.
- In the green sensor panel: Capture Sum, maxSumCaptured, avResidualNoiseSum and Calibrate Sum Grams.
- In the red circle panel: the three Capture Indiv rows (button, cap, grams, Calibrate Grams Indiv).
- Both capture-error spans; they only report capture errors.

The Auto-PWL line stays visible, now capitalised. Without knots, a non-admin sees "Nog geen Auto-PWL
knopen beschikbaar. (Her-)calibratie is nodig!"; an Admin keeps "Auto-PWL: geen (<reason>)".

Mechanism: the grid page defines `window.accPage`, which account.js already calls with the `/api/me`
result. It sets `isAdmin` and the body class `is-admin`; CSS hides `.admin-only` without it. Until the
role is known the page behaves as non-admin, so nothing flashes into view. This is presentation only: the
server does not enforce it. Calibration lives in the browser (cookies/localStorage) and can still arrive
through Upload Meta.

Verified headless against a mock `/api/me` returning role 2 and role 0 (9 checks each, including a
pre-set filter cookie of 0.7 that an Admin sees and a non-admin does not). Built and flashed to ACM0.

### Grid View: Sensor Value options per role, AutoCal only with calibration data
- **Remove Offset** is hidden while Sensor Value is Norm AutoCal. That mode maps the absolute raw value
  through the knots and ignores the offset. Mechanism: `syncDisplayControls()` toggles the body class
  `cal-autocal`, and CSS hides `.hide-in-autocal`.
- **Reset Indiv Caps** is `admin-only` now, like the rest of the manual calibration controls.
- **Norm SumCap and Norm IndivCap** are `admin-only`. For other roles only Raw and Norm AutoCal remain.
  `calModeAllowed()` guards `setCalMode()` and `applyMetaState()`, so a cookie or an uploaded meta or
  recording cannot select them either. A mode restored from the cookie before the role is known falls
  back to Raw in `accPage` once the role turns out not to be Admin. The cookie itself is left alone.
- **Norm AutoCal without knots**: as long as no circle of any sensor has at least 2 Auto-PWL knots,
  clicking AutoCal keeps the previous mode and shows a popup (`notePopup`, under the radio button). It
  says a (re-)calibration of the pressure sensors is needed first, or calibration data from an earlier
  recording or a meta upload. The popup closes at the next mouse click, or after 8 s. A meta or
  recording upload may still set AutoCal without knots: the check is only for the click.

Verified in headless Edge (playwright-core) against a mock `/api/me` for roles 0, 1 and 2 and mock
measurements: 46 checks (visibility per role, refusal plus popup without knots, selection with knots,
Remove Offset hidden and back, role downgrade, meta with a forbidden mode), no page errors. Built and
flashed to COM5 (ESP32-S3, USB-Serial/JTAG 303A:1001).

### Snapshots: loadcell as raw only, like recordings
A snapshot frame no longer stores `loadcellGram`, only `loadcellRaw`. The gram follows on replay from the
loadcell parameters (`lcTareOffset`, `lcScale`) that already travel in the meta of a snapshot download.

- `loadcellRaw` is the raw value belonging to the filtered gram shown at the moment of the snapshot:
  `round(filteredWeight * lcScale + lcTareOffset)`. The circle values in a snapshot are the filtered
  `emaRawValues` too, so circles and loadcell stay consistent and a replay shows the same gram (within
  rounding, ~0.005 g). Without a filtered weight yet, the last raw sample is stored.
- Replay goes through `snapApplyFrame()`, which passes `lcGramFromRaw(s, loadcellRaw)` to
  `updateLoadcell` like `recApplyFrame` does for recordings. Older snapshot files still carry
  `loadcellGram`; that value is shown as is, so they look as before.

Verified in headless Edge (9 checks: no loadcellGram stored, raw/gram round trip, label, round trip
through download + upload with other loadcell parameters on the page, old file, fallback, disabled
sensor), plus the earlier Sensor Value checks again without failures. Built and flashed to COM5.


### Grid View: download dialogs with patient-id/note, auto-select on Play, zoom on the right
- **Zoom slider** moved to the far right of the record row, right of the single y-axis checkbox and y-clip.
- **Play** (and resume from Pause): with no sensor selected, the first enabled sensor with data in the
  recording is selected; with no circle selected, circle 0 of the selected sensor (`recAutoSelect`, same
  effect as a mouse click). If the grid has no cells yet, it is built from the recording's count first.
- **Download dialogs** in a new `crt_GridMeasInfo.h` (`/gridmeasinfo.js`), so the 67 KB limit of the grid
  HTML literal is not touched. After Stop and on Download: "Wat voor recording is dit?" with patient
  meting, kalibratiemeting (met de 3D printer) and Afbreken. The patient dialog has a required patient-id
  (`[A-Za-z0-9_-]+`) and an optional note. File names: `recording_<id>_<datetime>.json` and
  `recording_kalibratie_<datetime>.json`. Snapshots ask "Is dit een patient-meting?" (Ja/Nee/Afbreken);
  their names are `snapshots_<id>_<datetime>.json` or `snapshots_<datetime>.json`.
- Kind, patient-id and note go into the meta of the file as `measurement` (third argument of
  `metaAppendForExport`), not into Download Meta. An upload restores them. **Info** (record panel, second
  row under Record) and **Snapshots Info** show them.
- **Download again** of content already downloaded this session first asks for confirmation, then repeats
  the previous handling, prefilled. New frames, a new snapshot and a successful recalibration reset that.
  An uploaded file counts as not downloaded.
- The record panel now has two rows (`.rec-play-row`), left-aligned so that Info sits under Record. The
  first row used to be centred.

Verified in headless Edge: 58 checks (layout order, auto-select incl. disabled sensor and existing
selection, all dialog paths, file names, meta contents, prefill, re-download warning, pause/resume, upload
restore, Info contents, Escape), plus the earlier role (46) and snapshot (9) checks without failures.
Built and flashed to COM5 (ESP32-S3, USB-Serial/JTAG 303A:1001).

### Uploaded recordings and snapshots count as downloaded, versioned file names
- An upload now sets `downloaded` and remembers the file name (`source`). The first Download of uploaded
  content therefore asks "U heeft deze recording/snapshots al eens (ooit) gedownload, weet u het zeker?".
  The question now has "(ooit)" in all cases. After Ja, the previous handling follows (prefilled patient
  dialog, or a calibration download at once). An older file without `measurement` gets the kind question.
- Content from an upload is downloaded under the upload's name plus `_vN` (`miNextVersion`): `x.json` gives
  `x_v1.json`, `x_v1.json` gives `x_v2.json`, and each next download in the session counts up. A browser
  suffix " (1)" is dropped first. The browser cannot check the download folder itself. Record and Clear
  Snapshots end this and give normal names again; new frames or snapshots keep the versioned name.

Verified in headless Edge: 72 checks (the 58 earlier ones adapted, plus upload naming `_v1`/`_v2`/`_v3`,
" (1)" handling, old upload without measurement, normal names after Record/Clear), plus 46 role checks and
9 snapshot checks. Built and flashed to COM5 (ESP32-S3).

### Upload names: no version suffix after all
The `_vN` suffix is dropped again (`miNextVersion` replaced by `miUploadName`). Content from an upload is
downloaded under the same name as the upload; the browser itself numbers a name that already exists in the
download folder ("x (1).json"). A " (1)" in the uploaded name is dropped, so the browser numbers from the
original name. Tests adapted (72 checks pass, plus 46 role and 9 snapshot checks). Built and flashed to COM5.

### First download of fresh content gets _org
Only the first download of a fresh recording (after Record) or snapshot series (after Clear Snapshots or
page load) gets `_org` (original) before `.json`, via the `orgDone` flag in `MI_REC` / `MI_SNAP`. Later
downloads of the same content and downloads of uploaded content do not. An uploaded `x_org.json` (also with
a browser suffix like " (2)") is downloaded again as `x.json`; the browser numbers it if the name exists.
Verified in headless Edge (73 checks, plus 46 role and 9 snapshot checks). Built and flashed to COM5.

### Loadcell: "?" help and button style
- The loadcell section of each sensor gets a **?** button on the Tare row, right-aligned above the right edge
  of Calibrate. The two rows sit in a shrink-to-fit `.lc-ctrl` block, so its width is that of the
  Calibrate row. The "?" opens a dialog (`lcHelp`, using the dialog helpers of `gridmeasinfo.js`) with the
  calibration steps, when Tare alone suffices, the link with "Herkalibreer druksensoren", and where tare and
  scale are kept.
- Tare/Calibrate/? now have the same style as the other small buttons (like "3D Surface"): 2px grey border,
  rounded, white, bold grey text.

Grid HTML literal now 59.2 KB. Verified by screenshot (alignment: right edges of "?" and Calibrate equal)
and the 73 + 46 + 9 headless checks. Built and flashed to COM5.

### Upload of a recording removes the snapshots, and vice versa (after a warning)
- Both Upload buttons go through `miUploadClick`. If the other series exists (snapshots for a recording
  upload, a recording for a snapshots upload), a dialog "Weet u het zeker?" explains that it will be removed,
  adds "Die is nog niet gedownload." if that applies, and offers Ja / Afbreken. Ja opens the file dialog.
- The removal happens in `recUpload` / `snapUpload` after a successful parse: `snapClear()`, or the new
  `recClear()`, which brings the record panel back to Ready (live data, buttons and Info reset, Herkalibreer
  disabled). Cancelling the file dialog therefore removes nothing.

Verified in headless Edge (87 checks, plus 46 role and 9 snapshot checks). Built and flashed to COM5.

### Upload checks the file type (recording / snapshots / meta / other)
- Recording and snapshot downloads now carry `meta.fileType` ('recording' / 'snapshots'), as a fourth
  argument of `metaAppendForExport`.
- After the file choice, `recUpload` / `snapUpload` first call `miCheckUpload`. It determines the type with
  `miFileKind`:
  - `fileType` when present;
  - otherwise a `recording` block in the meta means recording (since 2026-09-17);
  - meta without that block probably means snapshots (not certain);
  - no meta means unknown;
  - a meta object (global + sensors) means meta;
  - anything else is other.
- A certain mismatch gives a dialog "Dit is geen recording" / "Dit is geen snapshot-serie", naming what the
  file is and which upload to use. Nothing is loaded and the other series is not removed. Uncertain (meta
  without recording block, as a recording) asks "Is dit een recording?" (Ja / Afbreken). Unknown is accepted.
- JSON parse errors now also end in the "other" message instead of an alert.

Verified in headless Edge (104 checks incl. 17 new ones for all type combinations, old files and files
without meta, plus 46 role and 9 snapshot checks). Built and flashed to COM5.

### Login: focus on the user name field
The user name field of /login has `autofocus`, so you can type at once. When the forced password change
appears (first login of the root admin), the focus moves to the new-password field. Verified in headless
Edge (focus on load, typing lands in the name field, focus after showForce). Built and flashed to COM5.

### Home page per role, user modes for Gebruiker, test page at /test, Clear Snapshots grayed
- **`/`** is now a Home page (`crt_HomeHtml.h`) that requires a login. The former home page "Sensormetingen"
  moved to **`/test`** (open, not linked from any navigation bar). client_v7 now fetches `/test` for its
  dashboard tests; the client has to be rebuilt for that.
- **After login** (`accLandingPage` in account.js, `landingPage` in AccountWeb; `/api/login` now returns the
  role): Admin and Onderzoeker go to `/grid`, a Gebruiker goes to `/`. `/login` redirects a logged-in user
  the same way, and so does a page that needs a higher role.
- **Home**: Admin and Onderzoeker see "U bent ingelogd als admin." (or onderzoeker) and an "Open Grid View"
  button. A Gebruiker sees "Wat wilt u doen?" with Patientmeting maken / Patientmeting bekijken / Snapshots
  bekijken, which open `/grid?mode=meten|bekijken|snapshots`.
- **Navigation per role** (`navRender`, `<span id="navLinks">` on Home, Grid View and the account pages):
  Home + Grid View, or for a Gebruiker Home + Patient Meten / Meting Bekijken / Snapshots Bekijken. The
  current page is marked via `<body data-page>`.
- **User modes** in the Grid View for a Gebruiker: body class `um-<mode>`, elements marked `hide-meten`,
  `hide-bekijken` or `hide-snapshots`. The mode comes from `?mode=` or the last choice
  (localStorage `sgUserMode`); without one the page goes back to `/`. Admin and Onderzoeker ignore the mode.
- **Clear Snapshots** is disabled while there are no snapshots.

Verified in headless Edge: 126 checks (visibility of all listed elements per mode and for Onderzoeker/Admin,
navigation incl. active link, remembered choice, redirect without choice, Home page per role, Clear
Snapshots state), plus 104 + 46 + 9 earlier checks. Built and flashed to COM5.

### User modes refined: Meting Bekijken, leave warnings, Snapshots bekijken
- Home buttons renamed: **Patient Meten** and **Meting Bekijken** (Snapshots bekijken unchanged).
- **Meting Bekijken**:
  - No live data: `pollLoop` only calls `fetchAll` when `pageReady` (role known, set in `accPage`) and the
    mode is not `bekijken`.
  - `enforceUserMode`: all sensors enabled and single y-axis on, without touching the cookies. It is also
    called at the end of `applyMetaState`.
  - Hidden (class `hide-bekijken`): Remove Offset, Enable Sensor, the red circle panel, the loadcell
    controls (`.lc-ctrl`) and the single y-axis checkbox.
- **Leave warning** (Patient Meten, Meting Bekijken): a capturing click handler on `<nav>` checks
  `unsavedText()` (not downloaded: recording in Patient Meten, snapshots in both modes). It asks "... Weet u
  zeker dat u de pagina wilt verlaten?" with Ja / Nee, afbreken; Ja clicks the same link again. A
  `beforeunload` guard covers refresh and closing.
- **Active nav link** does nothing (`navRender` sets a click handler that cancels it), on every page.
- **Snapshots bekijken**: Snapshot Replay and Stop Snapshot Replay are hidden; a snapshots upload starts
  the replay.

Verified in headless Edge: 36 new checks (no live data in Meting Bekijken, enforced settings also after a
recording with `enabled:false` / `recSingleY:false`, hidden controls, unsaved texts for all combinations,
active link, warning + Nee/Ja, user menu guarded, no question when saved, auto replay, admin unaffected),
plus 126 + 104 + 46 + 9 earlier checks (expectations adapted to the new Snapshots bekijken rule). Built and
flashed to COM5.

### Leave warning also for Admin and Onderzoeker
`unsavedText()` now also applies when the role (`userRole`, set in `accPage`) is Onderzoeker or Admin, with
the same texts as Patient Meten (recording and/or snapshots not downloaded). Without a login (test client)
there is no warning. Verified in headless Edge (48 checks incl. Onderzoeker and Admin runs: texts, warning on
Home, Nee keeps the page, active Grid View link does nothing), plus 126 + 104 + 46 + 9. Built and flashed to
COM5.

### Auto-play after upload, mode titles, fewer controls in the viewing modes
- **Recording upload** starts playback at once (all roles): `recUpload` calls `recPlay()` after loading.
- **Meting Bekijken**: the Snapshot button is grayed until a recording is loaded
  (`snapUpdateSnapshotButton`, called from `recUpdateInfo` and `applyUserMode`; tooltip "Upload eerst een
  recording.").
- **Meting Bekijken and Snapshots Bekijken**: Upload Meta, Download Meta (`.ctrl-meta`) and the
  "Laatste update" status line (`#status`) are hidden.
- **Page title** in a user mode: the heading (`#pageTitle`) and the browser tab show the choice (Patient
  Meten, Meting Bekijken, Snapshots Bekijken) instead of "Grid View".

Verified in headless Edge: 64 mode checks (titles per mode, hidden or visible meta buttons and status,
Snapshot grayed and enabled after an upload, auto-play; Admin/Onderzoeker unchanged), 105 dialog checks
(incl. auto-play after upload), plus 126 + 46 + 9. Built and flashed to COM5.

### Meting Bekijken and Snapshots Bekijken: fixed display, Snapshots Bekijken without live data
- **Both modes**: Sensor Value is forced to Norm AutoCal and Kleurnormalisatie to MaxFixed
  (`enforceUserMode`, not stored in the cookies, again after a file's meta is applied); both fieldsets
  are hidden (`hide-bekijken hide-snapshots`).
- **Snapshots Bekijken** now gets the Meting Bekijken rules: no live data (`pollLoop` skips `fetchAll`),
  all sensors enabled, and hidden Remove Offset, Enable Sensor, the red circle panel and the loadcell
  controls (Known weight, Tare, Calibrate, ?).

Verified in headless Edge: 83 mode checks (forced AutoCal/MaxFixed also after a meta with Raw/Normalised,
hidden fieldsets, no live data and all sensors enabled in Snapshots Bekijken, Patient Meten and
Admin/Onderzoeker unchanged), 126 + 105 dialog checks + 46 role checks (now run in mode meten, since
Snapshots Bekijken forces AutoCal) + 9. Built and flashed to COM5.

### Download dialogs: title on the kind question, note dialog for a calibration recording
- The kind question after Stop (or Download) now has the title "Recording downloaden", with "Wat voor
  recording is dit?" as its question; the snapshots question likewise has the title "Snapshots downloaden".
- **Kalibratiemeting** no longer downloads at once: it opens the "Recording downloaden" dialog with only the
  optional note (no patient-id). Downloading it again (after "Ja, downloaden") shows that dialog prefilled.
  `miDownloadDialog(m, type)` now takes the kind ('patient' | 'calibration' | 'other').

Verified in headless Edge: 108 dialog checks per role (calibration note dialog, nothing downloaded before
Downloaden, note in meta.measurement, prefilled on re-download), plus 83 + 126 + 46 + 9. Built and flashed
to COM5.

### hello_simcard: 4 MB write, read and delete times; app selectable via SENSORGRID_APP
- Three new steps (5-7 of now 8): write a 4 MB file, read it back, delete it, each timed
  (`testWriteBigFile`, `testReadBigFile`, `testRemoveBigFile`; `SdCard::fileExists` for the delete check).
- Card `CBADS` at 20 MHz, three runs: write 6200-6223 ms (658-660 kB/s), read 6019-6024 ms (679-680 kB/s),
  delete 9.3 ms. Results in Appendix A of `apps/hello_simcard/doc/hello_simcard.md`.
- `main.cpp`: `#elif defined(SENSORGRID_APP_HELLO_SIMCARD)`, so `idf.py -D SENSORGRID_APP=hello_simcard`
  selects the app (built in its own `build_simcard` with `sdkconfig.server`).

### sensor_v7: no false HX711 detection without a loadcell
- Without an HX711, the floating DOUT pin (GPIO8, library sets plain INPUT) often read low, so the sensor
  reported `lc=1` and sent junk raw values (0 and 0x7FFFFF), visible as a jumping loadcell weight.
- `HX711Measurement::init()` now enables the pull-up on DOUT before detection. Verified on the bare devkit
  (COM17, id 2): "HX711 not detected", stub measurement still active.

### Button pins: snapshot GPIO35 -> GPIO40, logger dump GPIO22 -> GPIO41
- Every app logged `gpio_set_direction(308): GPIO number error` (and the same for `gpio_set_pull_mode`) just
  before `app_main`: the logger in `main.cpp` used GPIO22 as dump button, which does not exist on the ESP32-S3.
  Now GPIO41 (button to GND, internal pull-up; the logger dumps on release, no dump at boot).
- Snapshot button (sensor_v7) moved from GPIO35 to GPIO40. The devkits are N16R8 (esptool: "Embedded PSRAM 8MB
  (AP_3v3)"), whose octal PSRAM is wired to GPIO35-37; fine while PSRAM is off, but not reserved for us.
- Not chosen: GPIO19/20 (native USB D-/D+, carries the console, COM port and JTAG). GPIO40/41 are only JTAG pins
  after burning an eFuse; by default they are ordinary GPIOs and no app uses them.
- Verified on the bare sensor devkit (COM17, id 2): no GPIO errors, "Snapshot button configured on GPIO40".
  The buttons themselves were not pressed (no hardware attached).

### Herkalibreer druksensoren usable during playback
- The button was disabled while a recording played (enabled only when stopped or paused), and an upload
  starts playing at once. Now it is also enabled during playback; pressing it first pauses the playback
  (`recPlayPause()`, the Pause button turns active) and then recalibrates as before. Still disabled while
  recording, or when the recording has no calibration staircase.
- Verified in headless Edge (11 checks per role, roles 0 and 1) plus the regression tests (324 + 83 + test.js).

### Opslaan / Laden on the SD card, and the paste field "Naam plus patientID"
- The patient-ID is no longer typed: in the download and save dialogs, the paste field "Naam plus patientID" only
  accepts two adjacent Excel cells (name<TAB>ID). The name is shown for checking only and stored nowhere. The ID is
  lowercase letters and digits, optionally after the test prefix `zzz_`. Admin and Onderzoeker get the question
  "Is dit een echte patient of een test?" for an ID without `zzz_`.
- New buttons **Opslaan** and **Laden** in the record and snapshot panels (SD card of the server). A Gebruiker has
  only these; Download and Upload (pc) remain for Admin and Onderzoeker. After Stop, a Gebruiker gets the Opslaan
  dialog.
- Server: `crt_SdStore.h` (folders kalibraties / patientmetingen/<id> / andere / current_state, API
  /api/sd/status|list|file|save, streamed save via .tmp + rename, no overwriting, role checks), using `SdCard`
  from hello_simcard (SPI, GPIO10-13, 20 MHz). Page side: `crt_GridSd.h` (/gridsd.js); `gridmeasinfo.js` dialogs
  got a target 'pc' | 'sd'; recording and snapshot loading split into recLoadText / snapLoadText.
- Snapshots that are not a patient measurement are now named `snapshots_andere_<datetime>...` (also on download).
- `sdkconfig.server`: FATFS long file names on, and main task stack 3584 -> 8192 bytes (the first flash
  overflowed the stack while mounting the card: boot loop).
- Verified: headless Edge with an in-memory SD API, 137 checks (roles 0/1/2), plus the adapted dialog test
  (108 per role, roles 1/2), user modes (146 + 83), test.js (46), snapshots (27), recalibrate (22). On the
  device: boots, "SD card CBADS mounted, 15115 MB". Not yet verified on the device: saving and loading through
  the browser (this pc was not on the SCOLIOSE network).
- Changed the same day: test prefix `zzz-` instead of `zzz_` (so `_` only ever separates the fields of a file
  name; `zzz_...` is now refused), and the folder `andere/` became `snapshots_andere/` (it only holds
  snapshots_andere_ files; the server refuses recordings there). An empty `andere/` folder made by the first
  flash may still be on the card. Tests again: 140 SD checks per run (roles 0/1/2, incl. "zzz_ refused"), the
  other suites unchanged; on the device it boots and mounts the card.
- The ? explanation of the paste field got the paragraph "Belangrijk: zorg ervoor dat patient-ids niet hinten naar
  de naam van de patient, ivm privacy waarborging." above the Excel tip.

### Sensor status bar in Patient Meten (2026-11-01)
- Gebruiker, Patient Meten: an orange bar below the snapshot bar with Sensor 1..4, each with a circle (sensor grid
  sends measurements) and a square (its loadcell sends measurements), green or red, plus a round ? button that
  explains the colours. New `crt_GridStatus.h` (/gridstatus.js); fetchAll() passes each live answer to ssUpdate().
- `/api/allmeasurements` got `ageMs` per sensor (ms since its last measurement, -1 = never): the server keeps the
  last values of a sensor that stopped, so without it the page could not see that a sensor went away. Green = at
  most 3 s old; no answer from the server for more than 3 s makes everything red.
- The square follows `hasLoadcell`, which the sensor determines once at boot (HX711 detected). A loadcell that is
  unplugged while the sensor runs therefore stays green until the sensor restarts.
- Verified in headless Edge: 114 checks (roles 0/1/2 in all three modes: visible only for Gebruiker in Patient
  Meten, colours per sensor, stale data, server gone and back, the ? dialog), plus a screenshot; the regression
  suites all pass (140, 216, 146, 83, 46, 27, 33). Server flashed, boots and mounts the SD card. Not yet seen on
  the device with real sensors.

### sensorgrid_v7.md: web interface section rewritten (2026-11-09)
- The section "The web interface" was out of date in places (stats table with average/sqrt(var), recordings with
  loadcellGram, Capture Sum starting the noise measurement, no recording chart, no Herkalibreer, no meta storage,
  a size table from when the Grid page was one file). It now follows the code: pages and access, roles and
  navigation, the Grid View layout, one table of what each role and user mode sees, and per part (display controls,
  sensor widgets, selected sensor/circle panels, sensor status bar, Record & Play with the recording chart,
  Herkalibreer druksensoren, snapshots, dialogs and file names, SD card with a folder tree, page settings and meta,
  served files).
- The app list row of server_v7 and the "Web Interface" protocol bullets were updated; the setup steps (Linux ports,
  idf.py) were left as they were.
- New known limitations: the leave-page check only counts downloads, so content saved with Opslaan on the SD card
  still triggers "nog niet opgeslagen"; loadcell presence is detected at boot; settings live per browser.

### Leave-page check counts the SD card (2026-11-09)
- `unsavedText()` (crt_GridHtml.h) only looked at `downloaded`, so after a successful Opslaan on the SD card the
  question "... nog niet opgeslagen" still came when leaving the Grid View (a Gebruiker cannot download at all). It
  now also accepts `sdName` (saved with Opslaan, or loaded from the card), like the check before Upload / Laden
  already did. New frames or a new snapshot clear `sdName`, so the question returns for new content.
- Verified in headless Edge: 25 checks (Patient Meten and Admin/Onderzoeker: recording and snapshots before and after
  Opslaan, new content, a download still counts; Meting Bekijken: snapshots). Against the old code the same test
  fails in 4 checks. Server flashed on COM5; it boots, but the SD card did not mount this time
  ("send_if_cond returned 0x108", card did not respond) with unchanged SD code and config, so probably the card or
  its 5V/wiring.

### Sensor status bar also for Admin and Onderzoeker (2026-11-12)
- The bar is now visible for Admin and Onderzoeker too (and still for a Gebruiker in Patient Meten). It is shown by
  default and hidden with `hide-bekijken hide-snapshots`; the `body.um-meten` rule is gone.
- Admin and Onderzoeker often play recordings back, and then the page fetches no live data, so the bar would turn
  red after 3 s. `ssStatusPoll()` therefore fetches `/api/allmeasurements` once per second whenever the live loop
  has not delivered for half a second, only to update the bar. (A first version compared with the full second and
  so fetched only every 2 s, because the time of the last answer lies just after the previous timer tick.)
- Verified in headless Edge: 148 checks (roles 0/1/2 in all three modes, twice): visibility per role and mode,
  colours, ~1 call per second during playback, a sensor stopping and the server going away during playback, back
  to live; no polling while the bar is hidden. The leave-page test still passes (25). Server flashed on COM5; it
  boots and the SD card mounts again ("SD card CBADS mounted, 15115 MB").

### Calibration files and calibration timestamps (2026-11-12)
- Decision of the user: no current_state.json, but separate files in current_state/ on the SD card:
  loadCellKalibratie.json, sensorgridKalibratie.json and perhaps later weergaveInstellingen.json.
- Timestamps: every Tare and Calibrate stores its time per loadcell (`lcCalAt`, cookie `lcCalAt<id>`); a
  recalibration stores its time per sensor array (`calAt`, localStorage `gvCalAt<id>`), only for the modules in
  which at least one circle was updated. Both travel in the meta (`lcCalibratedAt`, `calibratedAt`), so recordings,
  snapshots and Download Meta carry them; loading an older file without them makes the time unknown (null).
- Admin: eight buttons left of Upload Meta / Download Meta (new `crt_GridCalFiles.h`, /gridcalfiles.js): Upload /
  Download (pc) and Laden / Opslaan (SD card) for LoadcellKalibratie and for SensorgridKalibratie. A file has the
  field names of the meta and is applied with applyMetaState, limited to the fields of its own kind. The sensor
  grid file also holds the manual calibration (SumCap, IndivCap), so it is the complete calibration of the arrays.
  Opslaan asks first and shows what is written; Upload / Laden show afterwards what now applies, with timestamps.
- Layout: the four groups did not fit next to each other within the 1200 px page, so they are a 2 x 2 grid (left
  pc, right SD card; loadcell above, sensor grid below). `.controls` now wraps instead of squeezing its fieldsets.
- Server (`crt_SdStore.h`): folder current_state with exactly these two names, Admin only for reading and
  writing. A save replaces the file via .tmp; the old version becomes <name>.bak (FAT cannot rename onto an
  existing file), and a read falls back to .bak when the file itself is missing.
- GRID_HTML grew to 64,957 bytes (limit ~67 KB).
- Verified in headless Edge: 37 checks (buttons Admin only; Tare / Calibrate / recalibration timestamps, also that
  a module without an updated circle keeps its time; file contents; download names; Opslaan with confirmation;
  Laden restores values and timestamps; wrong files refused; a loadcell file cannot touch other settings; no file
  on the card; older meta), plus the leave-page (25) and status bar (52) tests. On the device: /grid is served
  completely (64,957 bytes), /gridcalfiles.js equals the source, and /api/sd/file and /api/sd/save on
  current_state answer 401 without a login. Not verified on the device: Opslaan and Laden while logged in as
  Admin (no password here), so also not the .bak handling on the real card.

### Onderzoeker works in the three user modes (2026-11-12)
- Request of the user, to prevent mistakes: an Onderzoeker no longer has the Grid View, but the same three pages
  as a Gebruiker (Patient Meten, Meting Bekijken, Snapshots Bekijken). Only an Admin keeps the full Grid View.
- Navigation: after login an Onderzoeker lands on Home (server `landingPage` and `accLandingPage`), Home shows the
  three choices, the navigation bar the three modes.
- Snapshots Bekijken: identical to a Gebruiker. Meting Bekijken: also Sensor Value and Kleurnormalisatie, freely
  chosen (not forced to Norm AutoCal / MaxFixed). Patient Meten: Sensor Value, Kleurnormalisatie and Display, the
  sensor widgets with live data, and Download next to Opslaan in the record panel.
- Mechanism: elements that an Onderzoeker sees in a mode carry `oz-meten` / `oz-bekijken`; `applyUserMode`
  removes their hide classes for role 1.
- Recording dialogs for Gebruiker and Onderzoeker: the question "Wat voor recording is dit?" is gone; Opslaan,
  Download and the dialog after Stop open the patient dialog at once. After Stop an Onderzoeker gets the Opslaan
  dialog (was Download). Laden offers only patient measurements, as for a Gebruiker.
- My own choices where the request left room: (1) in Onderzoeker Patient Meten the selected sensor panel (Remove
  Offset, kalibratie_check, Enable Sensor) and the loadcell Tare / Calibrate are available, the circle panel is
  not; (2) the snapshot question "Is dit een patient-meting?" is unchanged; (3) snapshot Download stays hidden in
  the modes; (4) while Sensor Value / Kleurnormalisatie are forced they are no longer written to the cookies
  (`umForced`), so the Onderzoeker's own choice survives a visit to Snapshots Bekijken.
- Consequences: an Onderzoeker no longer has Upload (pc), Herkalibreer druksensoren, calibration recordings,
  Snapshot Replay, or Laden + Download of an existing file.
- `applyUserMode`, `enforceUserMode` and `unsavedText` moved to the new `crt_GridUserMode.h` (/gridusermode.js);
  GRID_HTML went from 64,957 to 62,794 bytes.
- Verified in headless Edge: new test (170 checks: roles 0/1/2 in every mode; visibility, forced or free display
  settings, dialogs, saving as patient measurement; the visibility of every element in Snapshots Bekijken is the
  same for Gebruiker and Onderzoeker), plus the leave-page, status bar and calibration file tests. On the
  device (COM5): /grid complete (62,794 bytes), /gridusermode.js, /gridmeasinfo.js, /gridsd.js, /grid.css and
  /account.js equal the source, Home has the new script. Not verified on the device: the pages while logged in
  as Onderzoeker (no password here).

### Snapshot notes, Panels, page Kalibreren, Onderzoeker downloads on Opslaan (2026-11-13)
- Note per snapshot: a text field as the last row of the snapshot panel (`snapNoteSync` / `snapNoteInput`,
  gridsnapshot.js). Grayed without snapshots; bound to the last snapshot while taking them, to the shown snapshot
  during a replay (Admin, editable) and read-only in Snapshots Bekijken. Stored as `note` in the frame, so it is
  in every saved or downloaded file. A changed note makes the series unsaved again. Also in Meting Bekijken (not
  named in the request, but snapshots are taken and saved there too).
- Onderzoeker: Download in the record panel hidden again; Upload Meta / Download Meta hidden (`hide-oz`, body
  class `is-oz`). Opslaan of a recording or of snapshots also downloads the same file under the same name
  (`sdSave`, `miDownloadText`). The download starts at the click, so also when the SD card then fails; the
  message says so. A Gebruiker still has Upload Meta / Download Meta in Patient Meten.
- New page Kalibreren for an Onderzoeker (`USER_MODES` entry with `base: 'meten'` and `minRole: 1`): Patient
  Meten plus Herkalibreer druksensoren. My own choice: a recording is saved there as a calibration recording
  (folder kalibraties, no patient-ID), because asking for a patient there makes no sense. `accUserMode(role)`
  now checks the mode against the role, so a Gebruiker cannot open it.
- Panels checkboxes next to Display (`pnInit`, `pnChange`, body classes no-rec / no-snap / no-ss / no-sv):
  Admin Recording, Snapshots, Stoplichten, Sensor View; Onderzoeker in Patient Meten and Kalibreren the last
  three; Gebruiker in Patient Meten Snapshots and Stoplichten; Meting Bekijken (both) Snapshots only. Default
  checked; my own choice: remembered per browser in localStorage, and only applied to checkboxes the page has.
- Admin layout: the controls no longer fit on one line, so Upload Meta / Download Meta moved below the
  calibration file buttons (right-aligned row).
- GRID_HTML is 63,716 bytes.
- Verified in headless Edge: new test (187 checks over roles 0/1/2 and the pages meten, bekijken, snapshots,
  kalibreren: checkboxes per role and page, hiding and remembering, notes in every mode and in the saved file,
  Kalibreren, automatic download with identical content, failing SD card), and the earlier tests (170, 27, 38,
  37). A Gebruiker with ?mode=kalibreren is sent to Home. On the device (COM5): /grid complete (63,716 bytes);
  gridusermode.js, gridsnapshot.js, gridmeasinfo.js, gridsd.js, grid.css and account.js equal the source. Not
  verified on the device: the pages while logged in, a real download next to a real SD save, and Herkalibreer
  on the page Kalibreren with a real calibration recording.

### Kalibreren: no dialog after Stop, warnings instead; Meta buttons Admin only (2026-11-13)
- Page Kalibreren: Stop no longer opens the Opslaan dialog (`miAfterStop`). Instead: Record while the current
  recording is not recalibrated or not saved asks first ("Nieuwe recording", `recordAsk`, called from
  `recRecord`), and leaving the page shows "Pagina verlaten" with the lines that apply, "Weet u het zeker?" and
  Ja / Nee, blijf op deze pagina (`leaveAsk`). Lines: not recalibrated with this recording (only when a
  staircase was found and Herkalibreer was not run on it), recording not saved, snapshots not saved (my
  addition, so the existing protection of snapshots stays). The other pages keep their dialogs.
- The leave dialog moved from grid.html to gridusermode.js; GRID_HTML is 63,420 bytes.
- Upload Meta / Download Meta are now for an Admin only (`admin-only`); `hide-oz` / `is-oz` are gone again.
- Verified in headless Edge: new test (38 checks; the staircase and the recalibration are simulated by setting
  acPreview / acLastRun, a real staircase needs a real recording), plus the earlier tests (170, 27, 38, 37, 188).
  On the device (COM5): /grid complete (63,420 bytes); gridusermode.js, gridmeasinfo.js, gridrecplay.js and
  grid.css equal the source. Not verified on the device: the dialogs while logged in as Onderzoeker.

### Panels checkbox "Kalibratie / Meta" for the Admin (2026-11-13)
- Extra Admin checkbox in Panels (`pnCal`, body class `no-cal`): shows or hides the eight calibration file
  buttons and Upload Meta / Download Meta. Default checked, remembered like the other Panels checkboxes.
- GRID_HTML is 63,584 bytes. Verified in headless Edge (Panels test, 192 checks) and on the device (COM5):
  /grid complete, grid.css and gridusermode.js equal the source.

### Tooltip on the grayed Herkalibreer button (2026-11-13)
- Hovering over the grayed button "Herkalibreer druksensoren" shows why it is grayed (`acRecalibWhyNot`,
  gridautocalibui.js): no recording, still recording, no loadcell in the recording, or no staircase found.
  A disabled button gets no mouse events, so the button sits in a span that takes the hover
  (`#btnRecalib:disabled {pointer-events: none}`, `acRecalibTip`) and uses the data-tip tooltip, with its own
  delay of 0.3 s (`data-tip-ms`). The hide classes of the button moved to that span.
- Question of the user about Remove Offset, answered from the code: it only affects the Raw display and the
  manual SumCap / IndivCap calibration; Norm AutoCal and Herkalibreer use the absolute raw value; frames and
  snapshots are stored raw; only the meta carries the offsets. Documented under the selected sensor panel.
- Verified in headless Edge with a real mouse hover (tip.js: Admin and Kalibreren, 5 states each), plus the
  earlier tests (170, 192, 36). On the device (COM5): /grid complete (63,591 bytes), gridautocalibui.js and
  grid.css equal the source.

### Remove Offset for the Admin only; checkbox "Show Raw with remove offset used" (2026-11-13)
- Request of the user. The Remove Offset button is `admin-only`. The offset is never used for the other roles:
  `displayValueForCircle` (gridcircle.js) returns the absolute raw value under Raw unless `rawOffsetShown()`
  (Admin and the checkbox), also when a loaded file brings offsets in its meta.
- New Admin fieldset "Specials", left of Sensor Value, with the checkbox "Show Raw with remove offset used"
  (`setRawOffset`). Unchecked when the page opens, not stored (the offsets are not stored either). Remove Offset
  checks it.
- My own choice: the manual calibration of the Admin (Norm SumCap, Norm IndivCap, Capture Sum, Capture Indiv)
  keeps working with the value minus the offset whatever the checkbox says (`offsettedValues`, `offsetOf`), so
  a capture and its later use cannot get out of step. The checkbox governs the Raw display only.
- Admin layout: with Specials the first row is full, so the calibration file buttons are now four groups in one
  row (was 2 x 2) and stand with Upload Meta / Download Meta on a row of their own below the other controls.
- GRID_HTML is 64,056 bytes.
- Verified in headless Edge: new test (46 checks: button and group per role, offsets from memory or from a
  loaded meta never used for roles 0 and 1, checkbox on/off, Remove Offset checks it, captures and Norm SumCap
  with the offset, Norm AutoCal without), plus the earlier tests (170, 192, 36, 27, 30, 37). On the device
  (COM5): /grid complete (64,056 bytes), gridcircle.js and grid.css equal the source.

### Patient Meten and Kalibreren load the calibration files when they open (2026-11-13)
- Request of the user: when Patient Meten or Kalibreren opens (every role), first do "Laden
  SensorgridKalibratie" and "Laden LoadcellKalibratie". `calAutoLoad` (gridcalfiles.js), called from accPage;
  `pageReady` is only set when it is done, so live data starts after the calibration is in place.
- No dialog when it works (my choice: a dialog at every page open would be in the way). A dialog "Kalibratie
  niet geladen" names per file what failed; the calibration of the browser then stays in use for that kind.
  A request without an answer is given up after 15 s (AbortController).
- Server: `current_state` can now be read by every role; writing is still for an Admin only
  (`SdStore::roleAllowed`).
- Open point, reported to the user: a Tare, Calibrate or Herkalibreer by an Onderzoeker is not written to
  current_state, so the next page open replaces it with what is on the card.
- The user also confirmed: offsets are to be saved with a recording or snapshot and applied when it is loaded
  (already so, via the meta), and need not survive a new browser session. Their use for Norm AutoCal comes later.
- GRID_HTML is 64,148 bytes.
- Verified in headless Edge: new test (71 checks: files applied, order, no dialog, missing files, no card,
  wrong kind, slow card delays live data, not on the other pages or for the Admin), plus the earlier tests
  (46, 170, 192, 36, 27, 30, 37). On the device (COM5): /grid complete (64,148 bytes), gridcalfiles.js equals
  the source, current_state without a login answers 401. Not verified on the device: the loading itself while
  logged in as Gebruiker or Onderzoeker (no password here), so also not the new read permission.

### Info line for the automatically loaded calibration (2026-11-13)
- The user reported that the automatic loading did not seem to work: on Kalibreren as Onderzoeker,
  kalibratie_check showed version 0 for every circle of sensor 2, although calibrations had been saved as Admin.
  Not reproduced here (no login); the code path passes its tests, and the device serves the new files.
  Possible causes that cannot be told apart from here: the file on the card holds no calibration for that
  sensor (for example saved before the recalibration), the read was refused, or an old page was shown.
- Because a successful load was invisible, it could not be checked what came from the card. Added: an info
  line below the controls (`calAutoInfo`, gridcalfiles.js) with what was loaded and when it was put on the
  card, and a Details dialog with the summary per sensor as it was right after loading.
- Verified in headless Edge: auto-load test now 83 checks, plus the earlier tests (40, 170, 192, 36, 27, 37).
  On the device (COM5): /grid complete (64,148 bytes), gridcalfiles.js and grid.css equal the source.

### Round numbers decided on the SD card; Onderzoeker saves after Herkalibreer (2026-11-13)
- Decisions of the user: keep the meaning of the round number (global round, per circle the round of its last
  update), keep it inside sensorgridKalibratie.json (no separate tracking file), and let the card decide it.
- `calNumberRounds` (gridcalfiles.js): at every save of the sensor grid calibration the file on the card is read
  first; a circle whose knots differ gets the next round, the others keep the card's number, no knots = 0. Reuses
  `acFinishRun` (so the reset at 255 is the same). After the save the page takes over the saved file. First save
  on an empty card keeps the browser's numbers. `calSaveToCard(k, moduleIds)` does the reading, merging,
  numbering and writing for both kinds.
- Herkalibreer (`acRunRecalibrate` -> `calAfterRecalib`), when the run changed the calibration: an Onderzoeker
  saves the loadcell and the sensor grid calibration at once; an Admin gets the dialog "Herinnering" (text as
  given by the user), closed by a click on it.
- My own choice for the automatic save: only the sensors updated in this run are taken from the browser, the
  others stay on the card as they are. So a browser that is behind the card cannot overwrite the calibration of
  other sensors.
- Server: an Onderzoeker may now write current_state (`SdStore::roleAllowed`); a Gebruiker still cannot.
- Verified in headless Edge: new test (26 checks: reminder, numbering against the card in several situations,
  idempotent second save, empty card, 255, unreadable card, automatic save with merge per sensor, failures),
  plus the earlier tests (38, 32, 53, 170, 192, 36, 27). The recalibration itself is simulated in these tests.
  On the device (COM5): /grid complete (64,148 bytes), gridcalfiles.js and gridautocalibui.js equal the source.
  Not verified on the device: saving while logged in as Onderzoeker (new write permission), and a real
  Herkalibreer followed by the save.

### Info line replaced by the button "Kalibratie Details" (2026-11-13)
- Request of the user: the line "Kalibratie geladen van de SD-kaart: ..." is gone; only its button remains,
  renamed to "Kalibratie Details". The dialog now also lists what could not be loaded (that was in the line),
  and the button is there after every automatic load, also when nothing could be loaded.
- Verified in headless Edge (auto-load test) and on the device (COM5): gridcalfiles.js and grid.css equal the
  source.

### Meting Voorbereiden, Specials for the Onderzoeker, page hidden until the role is known (2026-11-13)
- Requests of the user: Kalibratie Details also on the Grid View (Admin); a call-to-action button "Meting
  Voorbereiden (Remove grid offsets en meet Loadcell Tarras)" with a "?" on the Grid View, Patient Meten and
  Kalibreren; the fieldset Specials on the four pages of the Onderzoeker; and a report: after clicking
  Snapshots Bekijken while a recording played, the page came up as "the Grid View", and only back / forward
  gave the right page; "something like it happens more often".
- New script gridprepare.js (crt_GridPrepare.h): the row below the controls. Meting Voorbereiden = removeOffset
  + lcTare for every sensor that is enabled and sends measurements. The noise measurement after Remove Offset
  (`residual` in grid.html) now handles several sensors at once. Own choices: a result dialog that names the
  sensors, nothing is measured during playback, the tare is not written to the card.
- Specials for the Onderzoeker: `rawOffsetShown` is true for Admin and Onderzoeker; a Gebruiker never uses the
  offset.
- Kalibratie Details moved into that row (right). On the Admin's Grid View it shows the calibration of the
  browser at the moment of the click, because nothing is loaded automatically there.
- The navigation report. Not reproduced: 32 page changes in a real browser on the device (also with a second
  tab polling), 380 fetches of all files, and fetches during and after loading a 4 MB recording all went well.
  What was found:
  - The Grid page is in its default state (title "Grid View", everything except the Admin parts visible) until
    /api/me has answered; normally that is about 50 ms. When that one request is slow the default state stays
    visible, and when it failed the page stayed like that, with only "Home" in the navigation bar. That matches
    the report. Fixed: the page stays hidden until the role is known, /api/me is retried (4 tries, 8 s timeout),
    and after that a message with "Opnieuw proberen" is shown. Without a login the Grid page goes to /login.
  - `server.send()` copies every page and script to the heap first and sends an empty body when that fails
    (this was the "67 KB limit"). All pages and scripts are now sent with `send_P` (no copy). A script that
    arrived empty would also have given a broken page.
  - gridstatus.js started its timers before the rest of the page had loaded: one "SENSOR_IDS is not defined"
    error per page load on the device (page loading takes about 1.1 s). The timers now start at DOMContentLoaded.
  It is not proven that one of these was the cause of what the user saw.
- Verified in headless Edge: new test (75 / 37 / 37 / 24 checks for the four pages), plus all earlier tests.
- Verified on the device (COM5), in a real browser logged in with the test accounts (Onderzoeker and Gebruiker):
  all 21 served files equal the source; a page padded to 89 KB arrives complete; the automatic loading of both
  calibration files works for both roles (this was open since it was built); Meting Voorbereiden measured the
  offsets of the one sensor that was sending (sensor 3, no loadcell data) and skipped the others; Specials on
  the four pages of the Onderzoeker and not for the Gebruiker; with /api/me delayed by 4 s the page stays hidden
  and then shows the right page; with /api/me failing the message appears and "Opnieuw proberen" reloads.
  No page errors any more.
- Not verified on the device: the Admin's Grid View (no Admin test account), a tare with a real loadcell, and
  saving to current_state as Onderzoeker (Herkalibreer).
- The card at that moment: sensorgridKalibratie.json (saved 2026-11-13 13:54:06) holds 6 calibrated circles for
  sensor 3 and none for sensors 1, 2 and 4.

### Record only after a successful Meting Voorbereiden (2026-11-13)
- Request of the user: the button has its green border as long as it has not been pressed since the page
  opened; on the page Kalibreren the press then checks that the sensor grids that are present also have their
  loadcell, and reports which loadcell is missing and that the preparation of the calibration measurement
  failed; after a successful preparation the border turns grey and Record becomes selectable; after Stop of a
  recording Record is grayed and the border green again; hovering over the grayed Record button says that the
  measurement has not been prepared.
- gridprepare.js: `prepOk`, `prepSet`, `prepSync`. The Record button is wrapped in a span (`recWrap`) that
  carries the tooltip, because a disabled button gets no mouse events (as for Herkalibreer). `recStop` calls
  `prepSet(false)`.
- Own choices:
  - It holds on all three pages with the button (also the Admin's Grid View and Patient Meten for a Gebruiker);
    the loadcell check only on Kalibreren.
  - "Present sensor grid" = active sensor (enabled and sending); "loadcell present" = it sends loadcell
    measurements (the green square of the status bar).
  - On Kalibreren the offsets (and the tares of the loadcells that are there) are measured before the check, as
    asked ("doet het zijn ding"); the dialog says what was measured.
  - A failed press takes an earlier successful preparation back (the state is that of the last press). A
    running recording keeps its Record button until Stop.
- Verified in headless Edge: new test (21 checks per role for Patient Meten / Grid View, 28 for Kalibreren),
  plus all earlier tests.
- Verified on the device (COM5), in a real browser with the test accounts; only sensor 3 was sending, without
  loadcell:
  - Patient Meten as Gebruiker and as Onderzoeker: page opens with a green border and Record grayed, with the
    tooltip; after the press grey border and Record selectable; Record, Stop: grayed and green again.
  - Kalibreren as Onderzoeker: "Voorbereiding mislukt", "De loadcell van sensor 3 ontbreekt", Record stays
    grayed.
  - All 21 served files equal the source, no page errors.
- Not verified on the device: a successful preparation on Kalibreren (needs a sensor with a working loadcell),
  and the Admin's Grid View.

### Offset compensation in Norm AutoCal; Raw value Display (2026-11-13)
- Idea of the user: at a patient measurement the calibration still assumes the zero of the sensor at the time
  of the calibration, while that zero may have moved. Compensate with the offsets of the preparation: add
  (offset at calibration - offset now) to the raw value that goes into Norm AutoCal. And turn the checkbox
  group Specials into a radio group "Raw value Display": Origineel / Met offset afgetrokken / Met offset
  aangepast naar kalibratie-offset.
- Agreed additions (proposed by Claude, accepted by the user): average the offset over about 1 s; freeze the
  offsets at Record; warn for an implausible offset; keep the Raw display and the compensation apart; make
  visible whether a recording is compensated. The compensation is on by default for the Gebruiker too.
- The offset at calibration needs no new measurement: Herkalibreer already stores the zero tread of each
  circle as the first knot of its curve (`calOffsetOf`). So it works with the existing calibrations.
- Built:
  - gridprepare.js: `offCapture` / `offFrame` / `offTick` / `offStore` (mean over 1 s, whole raw units), the
    busy state of the button, the warning (`prepOffsetCheck`, 150 g, a first guess), `offInfoText`.
  - gridcircle.js: `rawView` and the radio group, `acCompOn` (Admin checkbox "AutoCal: offset compenseren"),
    `effOffsets`, `calShift`. `rawOffsetOn` / `rawOffsetShown` are gone.
  - gridrecplay.js: `recOffsets` (taken at Record and after loading, used while playing, written to the file).
  - gridsnapshot.js: `frame.offsets` per snapshot.
  - Own choices: the radio buttons are grayed unless Sensor Value is Raw; measuring offsets switches Origineel
    to Met offset afgetrokken (as the checkbox was checked before); during playback Remove Offset takes the
    frame that is shown; no warning on the page Kalibreren.
- Drift measurement (how large is the effect?): not done. Sensor 3, the only sensor that was sending, sends a
  moving test pattern, and its calibration on the card comes from that pattern. The folder kalibraties holds
  three calibration recordings (2026-08-25, 2026-11-12, 2026-11-13); they were not analysed.
- Verified in headless Edge: new test (23 checks per role for Patient Meten / Grid View, 6 for Meting
  Bekijken, 23 for Kalibreren), the rewritten offset test, plus all earlier tests.
- Verified on the device (COM5), in a real browser with the test accounts:
  - Gebruiker, Patient Meten: the button shows "Bezig met meten...", the dialog follows after 1.4 s; 128 whole
    offsets for sensor 3; Norm AutoCal of the six calibrated circles goes from 15..25 g to what the moving test
    pattern adds since the measurement; the recording and the snapshot carry the offsets.
  - Onderzoeker, Patient Meten: the three choices show raw, raw - offset, and raw - offset + zero of the
    calibration (circle without calibration: raw); grayed under Norm AutoCal.
  - Gebruiker, Meting Bekijken: an existing recording of zzz-1 from the card (no offsets): not compensated, and
    Info says so.
  - All 21 served files equal the source, no page errors.
- Not verified on the device: a real unloaded sensor (zero really at 0 g after the preparation), the warning
  (needs a calibrated sensor far from its calibration zero), the Admin's switch and Grid View.

### Live data stops now and then: investigation and a stall log (2026-11-13)
- Report of the user: about every 10 minutes (an estimate) the sensor values in the browser stop changing for
  some tens of seconds; Meting Voorbereiden then says that no sensor is active; after that it continues.
- Not reproduced as such. Measured for 30 minutes (server uptime 19..49 min): a script asking
  /api/allmeasurements 4 times per second (6799 requests) and a real browser (headless Edge) on Patient Meten
  (14472 requests). The browser saw no stall at all; the script saw six connects that took 1, 3 or 7 s.
- Ruled out:
  - the sensor link: the data of sensor 3 was never older than 1 s in those 30 minutes; a forced restart of
    the sensor is over in 1.5 s;
  - a restart of the server other than by flashing: the uptime ran on, and Windows logged WiFi disconnects only
    at the two flashes (20:19 and 21:34);
  - the WiFi of the pc dropping out (same log);
  - Claude's own test scripts on the device: at most 2.4 s for another client.
- Three ways it can happen, each reproduced:
  1. A connection that sends no request. The Arduino WebServer serves one client at a time and waits up to 5 s
     (HTTP_MAX_DATA_WAIT) for the request. Reproduced with a bare TCP connection: the values freeze, the status
     turns red after 3 s, 5.0 s later it continues. Two such connections: 10.0 s. The sensors are polled as
     usual meanwhile. Who would open such connections at the user's is not known (a browser does that when it
     connects ahead, for example for a link or an address it expects to be used).
  2. A new connection from a client port that was used shortly before: the server (lwIP) still holds the closed
     connection (TIME_WAIT, TCP_MSL 60 s, 16 connection blocks that are reused oldest first) and does not
     accept the new one; Windows retries after 1, 3 and 7 s. Reproduced with a fixed client port: 7.0 s, and no
     delay when 20 other connections came in between. Chrome and Edge start a second connection after 250 ms,
     which hides this; the headless Edge indeed saw nothing.
  3. Flashing the server: tens of seconds without data, after which an open page continues by itself (the
     measurements need no login). The flash of 21:34 was 18 minutes before the report.
- Not established which of these the user saw. Therefore a stall log in the page (gridstatus.js, `ssNote`): when,
  how long and why, see the documentation. The server adds `upMs` and per sensor `drops` to
  /api/allmeasurements. Failed requests of the live loop are counted (`ssFail`).
- Verified in headless Edge (new test, 29 checks, plus all earlier tests) and on the device (COM5, flashed
  22:43): two silent connections gave "10,1 s: geen antwoord van de server: het antwoord liet 10,0 s op zich
  wachten" in the ? dialog of the status bar; all 21 served files equal the source.
- Not done: a fix. Candidates: a time limit on the request for measurements in the page (helps for 2, not for
  1); a shorter wait for a silent connection (the 5 s is a constant of the library).

### Live data stops: the user's log, more tests, a time limit on the request (2026-11-13, late evening)
- More from the user: Chrome on this pc, one tab (Kalibreren, Onderzoeker); Edge had the focus for 10 to 20
  minutes (YouTube), Chrome was not minimised; right after Chrome got the focus again the data stopped for about
  20 s.
- The stall log in the user's Chrome: "23:18:20 - 19,9 s: geen antwoord van de server: 1 mislukte verzoeken
  (Failed to fetch)" and "23:02:20 - 3,1 s: ... verbinding maken duurde 3,0 s". So one request hung for about
  20 s and then failed; the page waited for it all that time (the live loop does one request at a time, and
  Chrome lets a second request to the same address wait for the first).
- Not reproduced. A real Chrome (own temporary profile, plain DevTools protocol; the test tool Playwright keeps a
  page "visible" and switches Chrome's background throttling off) with the window minimised and brought back:
  75 s, 400 s (Patient Meten, with the monitor script asking 4 times per second next to it) and 960 s
  (Kalibreren, Chrome as the only client): no stall at the return. Seen in the 400 s run: while hidden, Chrome
  asks about once per second, and once the server stood still for 4.9 s for every client (a connection without
  request, way 1 of the earlier entry, now without provoking it).
- What the 20 s is, is not established. It is not Windows giving up a connection attempt (this pc: 4 repeats of
  the SYN, that is 31 s). It fits Windows giving up an established connection whose request is not acknowledged
  (5 repeats with doubling pauses, about 19 s), which is what a short loss of the radio link would give; this
  was not measured (no packet capture without administrator rights).
- Built, because it holds whatever the cause is: a time limit of 2 s on the request for measurements
  (`ssFetchMeasurements`), without the browser cache. A hanging request no longer holds the page for 20 s; the
  stall lasts as long as the disturbance plus at most 2 s. The stall log now counts the time from the moment the
  tab is visible again, names the last reason of the failed requests, and gives the three phases of the slowest
  request.
- Verified in headless Edge: stall-log test (41 checks, with a request that hangs: given up after 2 s and tried
  again), plus all earlier tests.
- Verified on the device (COM5, flashed 23:23 and 23:53): two silent connections (the server stands still for
  10 s) give "11,0 s: geen antwoord van de server: 8 mislukte verzoeken (laatste: geen antwoord binnen 2,0 s)",
  1 s longer than without the limit; a second client saw 9.8 s. All 21 served files equal the source.
- Open: whether the user's stall returns, and how long it then lasts (that is now the length of the disturbance
  itself). If it does: Chrome's own network log (chrome://net-export) of the user's Chrome.

### The answer with the measurements from a fixed buffer; heap figures (2026-11-14)
- Question of the user: could the stall have been the garbage collector, and should everything in the path of
  the sensor updates (10 times per second) not be preallocated?
- The garbage collector: no. The log shows a request that failed after 19.9 s (a pause of the script cannot make
  a request fail), the page reacted during the stall (Meting Voorbereiden answered at once), and the server and
  the sensor have no garbage collector.
- Dynamic memory in the measuring path: the sensor and the reception on the server use fixed buffers. The
  exception was the answer of /api/allmeasurements, put together with `String` (hundreds of small allocations
  per request). Now built in a fixed buffer (`allMeasBuf`, `jsonText` / `jsonUInt` / `jsonInt`) and sent with
  `send_P`. Not changed: the allocations of the Arduino WebServer itself per request.
- New in the answer: `heap`, `heapBlock`, `heapMin`. The ? dialog of the status bar shows them, with the figures
  of the first answer since the page opened, and every stall entry carries them.
- Whether the heap fragmented before this change was not measured (there was no way to read it).
- Verified in headless Edge: the stall-log test (41 checks, now with the memory line), plus the status test.
- Verified on the device (COM5, flashed 10:34): 1358 answers in 150 s at 10 per second, all valid (the fields,
  128 whole values for the sending sensor, Content-Length right), mean 25 ms; free heap 186 kB and largest block
  124 kB at the start and at the end; the memory line in the ? dialog; all 21 served files equal the source.

### Documentation moved; user manual for the role Gebruiker (2026-11-14)
- Request of the user: the folder `apps/sensorgrid_v7/doc` becomes `apps/sensorgrid_v7/docs/sensorgrid_v7`
  (the developer document with its img and mermaid folders), and next to it comes
  `apps/sensorgrid_v7/docs/UsersManual_gebruiker`: how a Gebruiker uses the website as a whole and each page,
  with scenarios as the thread.
- Moved with a plain move (nothing staged). No file referred to the old path; the image link inside the document
  is relative and still holds. The apps keep their own `doc` folders (sensor_v7, server_v7, client_v7).
- The manual (`UsersManual_gebruiker.md`, Dutch): what is needed, the website in short, four scenarios for the
  whole (measure and save, view a measurement, view snapshots, first login), then every page with its parts and
  small scenarios, the paste field for name and patient-ID, and a table of what to do when something goes wrong.
- 19 screenshots in its `img` folder, made on the device (COM5) logged in as the test Gebruiker, in headless
  Edge. For Patient Meten the status of the four sensors was staged in the page (the device had one stub sensor);
  everything else is the real page. Meting Bekijken and Snapshots Bekijken show files of test patient zzz-1 from
  the card. Nothing was saved on the card.
- Every statement in the manual was taken from the pages as a Gebruiker sees them (the texts of the dialogs were
  read from the device) or from the code. One thing found on the way: a Gebruiker who answers "Nee" to "Is dit
  een patient-meting?" saves the snapshots in snapshots_andere, which a Gebruiker cannot load again (the server
  lets a Gebruiker read patientmetingen only). The manual says so; the behaviour was not changed.

### Oeps page, silent connections, snapshots of a Gebruiker, arrow keys, manual for the Onderzoeker (2026-11-14)
Requests of the user after reading the Gebruiker manual, and what came out of them.
- Snapshots of a Gebruiker: "als de gebruiker-rol iets opslaat, zijn dat altijd patient-metingen". For role 0
  `miAskSnapKind` opens the patient dialog at once; an Onderzoeker and an Admin keep the question (on Kalibreren
  snapshots do not belong to a patient).
- WiFi password: not in the manuals; they say it can be asked from the developers.
- "Af en toe kom ik bij het navigeren op de grid view uit." Reproduced with headless Chrome clicking through
  the pages on the device: now and then `/account.js` (the last script of the page) got no connection
  (`ERR_CONNECTION_TIMED_OUT` after 21 s). The page then stays empty, with only Home in the navigation bar and
  the tab title "ESP32-S3 Grid View". It happened right after the rounds in which the test left a page 0.3 s
  after the click, so while the page was still loading.
- The page guard (`crt_PageGuard.h`): an inline script in the head of every page except the login page sends
  the browser to the new page `/oeps` ("Oeps, het navigeren mislukte. Klik op Home om te herstellen.") when a
  script or stylesheet fails, when the page is not built after 25 s, or when `/api/me` gives no answer. Not
  once the page is built (it may hold unsaved data). `accNoServer` now uses it (the message with "Opnieuw
  proberen" is gone). Each time is noted in the browser and shown in the ? of the status bar.
  - First attempt: draw the message in the broken page after `window.stop()`. In headless Chrome that page was
    never drawn (no animation frame, a screenshot timed out). Hence a page of its own.
  - First limit 15 s. The guard then came before the browser gave up on the connection (21 s); the attempt lived
    on in the browser and failed a file of the next page 2 s after the click. Hence 25 s.
- The cause (`crt_SilentDropWebServer.h`): the Arduino WebServer waits up to 5 s for a request on a connection
  it accepted and serves nothing else meanwhile. Connections the browser leaves unused (clicking on while a page
  loads) each held it for 5 s. The server now drops a connection without a request after 0.3 s and counts them
  (`silentDrops` in `/api/allmeasurements`, shown in the ? of the status bar). That this is the same mechanism
  as the 20 s stall of the live data the user saw on 2026-11-13 is likely but was not measured.
- Measured on the device, same test (100 navigations, every fifth leaving after 0.3 s), one run each: before,
  9 pages that did not arrive in 97 navigations; after, none. In both runs one page failed with
  `ERR_NO_BUFFER_SPACE` on a script 0.3 s after the click, an error of the pc itself; the guard caught it and
  Home recovered.
- Arrow keys in a played recording: the user remembered them ("na klikken in de grafiek ... met SHIFT voor
  versnelling"); they did not exist in this code. Added (`recKeyDown`): left / right one frame, with Shift ten.
- Verified in headless Edge: 1364 checks in 38 runs, all passed (new: test_p16 for the keys, the snapshot
  dialog per role, the guard and its log). On the device: the guard in 36 checks for both test accounts (a file
  refused, a file that never arrives, no answer on `/api/me`, Home recovers, the log); the arrow keys with real
  key presses in Meting Bekijken for both roles; snapshots Opslaan of a Gebruiker opens the patient dialog at
  once; all 25 served files equal the source.
- The manuals. New: `apps/sensorgrid_v7/docs/UsersManual_onderzoeker` (54 screenshots), written from the
  practice the user described: calibrating with the modified 3D printer, measuring a patient, viewing a
  measurement, viewing snapshots, accounts; then per page what is on it; appendices for every section and
  panel, the paste field and test patients, where files go, recalibration in detail, and what to do when
  something goes wrong. The text links to the appendices. `UsersManual_gebruiker` was rewritten as its subset
  (34 screenshots).
  - The names of the sections (Weergave, Voorbereiding, Opname, Snapshot, Stoplicht, Sensoren) are used in the
    manuals only; the pages themselves do not show them.
  - Screenshots: headless Edge on the device with the two test accounts. Live measurements are staged in the
    browser (four sensors with loadcells; for Patient Meten also a calibration for every circle). The
    calibration recording is a real one from the card (kalibraties, 2026-08-25); Meting Bekijken and Snapshots
    Bekijken show files of test patient zzz-1. The list of accounts shows made-up names. Every save was
    answered in the browser: nothing was written to the card.
- Found while writing, not changed:
  - On Kalibreren an Onderzoeker cannot play the recording (no Play button there), so the chart with the force
    staircase is never visible to an Onderzoeker; a calibration recording and snapshots without a patient-ID
    cannot be loaded by an Onderzoeker either (Laden offers patient measurements only).
  - The result panel of Herkalibreer shows the round number of the browser ("kalibratie-versie 12") while the
    card numbered the round 14 in the same run; the message "Kalibratie opgeslagen" has the right one.
  - On Snapshots Bekijken an Onderzoeker sees the group Raw value Display, which is always grayed there.
  - The user wrote "pylotte"; the manuals use "pelotte".

### Play on Kalibreren, calibration recordings on Meting Bekijken, display controls on Snapshots Bekijken (2026-11-14)
Answer of the user to the findings above: yes to Play on Kalibreren and loading calibration recordings for the
Onderzoeker; and "voor de Onderzoeker mag de weergave sectie op de Snapshots bekijken pagina hetzelfde werken
als op de Meting bekijken pagina", with the group Panels staying hidden there ("een Snapshots bekijken pagina
zonder snapshots sectie is ondenkbaar").
- Kalibreren: Play and its Pause for an Onderzoeker (`oz-kalibreren`). The recording that was just made can
  be played, with the slider, the chart and the arrow keys; Herkalibreer works while it plays; Meting
  Voorbereiden answers that it needs live measurements; Play again returns to live data.
- Loading a calibration recording: built on Meting Bekijken, not on Kalibreren. For an Onderzoeker Laden there
  first asks the kind (patient measurement or calibration recording). Reason for the other page: loading
  applies the meta of the file, which holds its own loadcell parameters and sensor calibration. On Kalibreren
  those would replace what the Onderzoeker just set with Tare / Calibrate, and the next Herkalibreer would
  write them to the SD card. On Meting Bekijken nothing is written. This differs from what was offered to the
  user ("op Kalibreren ... laden"); reported to the user.
- Snapshots Bekijken: Sensor Value and Kleurnormalisatie also carry `oz-snapshots`; `enforceUserMode` forces
  nothing for an Onderzoeker any more (`umForced` is false on both viewing pages). A loaded series brings its
  own display settings, as a loaded recording does. Panels was already hidden on this page.
- The earlier finding "the result panel shows round 12 while the card numbered 14" came from loading an old
  file into the page Kalibreren by script, which an Onderzoeker cannot do. In a run recorded on the page the
  two agree (seen on the device: "kalibratie-versie 14" and "ronde 14").
- Verified in headless Edge: 1408 checks in 42 runs, all passed (new: test_p17). On the device, 18 checks:
  as Onderzoeker a staged staircase recorded in real time on Kalibreren (839 frames), Play, a click in the
  chart and the arrow keys, Meting Voorbereiden refused while playing, Herkalibreer on the played recording
  (1 circle ok, the save to the card answered in the browser), Play again back to live data; on Meting
  Bekijken the kind question, the real calibration recording of 2026-08-25 loaded and played, Info, no
  Herkalibreer; on Snapshots Bekijken the four display groups, Norm AutoCal 1518 g against Raw 32396 for the
  same circle. As Gebruiker and as Onderzoeker on Patient Meten: no Play, no Laden; a Gebruiker on Meting
  Bekijken gets the paste field at once and on Snapshots Bekijken only Display.
- The Onderzoeker manual follows: a step "Kijk de krachttrap na" in the calibration scenario, the kind
  question and viewing a calibration recording on Meting Bekijken, the display controls on Snapshots
  Bekijken, and the overview of the sections now shows Kalibreren while the recording plays. The Gebruiker
  manual needed no change.
- Still open: snapshots without a patient-ID cannot be loaded by an Onderzoeker.

### Snapshots without a patient-ID for the Onderzoeker, reason for a grayed Raw value Display, new test accounts (2026-11-14)
Requests of the user.
- "Het laden van snapshots zonder patient id moet de onderzoeker ook kunnen, op vergelijkbare manier waarop de
  admin dat kan." On Snapshots Bekijken Laden now asks an Onderzoeker the kind: "Een patient meting" or "Een
  andere meting" (folder snapshots_andere), the dialog an Admin gets (`sdLoadDialog`, `ozKind`).
- "Als in Raw value Display radio group grayed is, dan bij muis hoveren in pop-up tekst de reden tonen."
  `syncRawView` gives the legend and the three labels the reason as tooltip while the group is grayed, with a
  wait of 0.3 s, and puts the normal explanation back when Sensor Value is Raw again.
- The user removed the test accounts user_claude and research_claude and made testgebruiker (Gebruiker) and
  testonderzoeker (Onderzoeker; the message said "rol gebruiker", the device answers role 1). All screenshots
  of both manuals were made again with these accounts, because the account name shows in the navigation bar.
- Verified in headless Edge: 1443 checks in 42 runs, all passed. On the device (21 checks): the kind question
  on Snapshots Bekijken; "Een andere meting" lists the folder (it is empty on this card: "Geen snapshots
  gevonden op de SD-kaart."), so loading such a file was only tested in the test page; the reason tooltip
  appears on the grayed radio button itself and on its text; the earlier checks of Play on Kalibreren and of
  the calibration recording on Meting Bekijken again. All 25 served files equal the source.
- The Onderzoeker manual follows (Laden on Snapshots Bekijken, the tooltip, where snapshots without a
  patient-ID can be loaded). The text of the Gebruiker manual did not change.

### The user manuals on the website, read from the SD card (2026-11-14)
The user exported the manuals to HTML with MarkText and wondered whether the website could show them, per role,
and whether that fits on the server or should come from the SD card. Figures given to the user: flash 16 MB, the
app 1.4 MB in a partition of 6 MB, both manuals 3.1 MB with their images, so it fits; the card sends about
380 kB/s and the flash about 600 kB/s (measured). Advice: the card, because a manual changes more often than the
firmware. Decisions of the user: an Admin sees the Onderzoeker version for now; the files get on the card with
the card in a pc, in a folder `Manuals` with copies of the two manual folders; the images may be shrunk, in the
docs folder itself; and the folders and files are to be called UserManual_..., not UsersManual_....
- Renamed: `apps/sensorgrid_v7/docs/UserManual_gebruiker` and `UserManual_onderzoeker` (folders, `.md`,
  `.html`), with a plain move. Earlier entries of this log still use the old name.
- Images: all 96 to a palette of 256 colours with ImageMagick, without dithering (with dithering the files got
  larger). 1.98 MB to 0.80 MB (Onderzoeker) and 0.97 MB to 0.41 MB (Gebruiker). Names and format unchanged, so
  the exported HTML still fits. Looked at a coloured one next to its original: no visible difference.
- The website: the link **User Manual** at the end of the navigation bar opens `/manual/` in a new tab. The
  server (`crt_SdStore.h`) reads `Manuals/UserManual_<rol>/UserManual_<rol>.html` from the card according to
  the role of the login, and its images through `/manual/img/<name>`.
- Because the server handles one connection at a time: `loading="lazy"` is added to every image while the HTML
  is sent (`crt_LazyImg.h`), and images carry an ETag so a browser asks them once.
- Verified:
  - `crt_LazyImg.h` on the pc (g++): the two real manuals (67 and 35 images) and edge cases, fed in pieces of
    1 byte up to the whole file and 200 random divisions each: 450 runs, all equal to a plain replace.
  - Headless Edge: 1463 checks in 42 runs, all passed (new: the link, a new tab, no leave question for it).
  - On the device, with a temporary build that sent two existing card files through the new code (the manuals
    are not on the card yet): the chunked page is byte for byte the file (96129 bytes); the image has its ETag,
    the same ETag gives 304 without a body, another one gives the image; names that are not an image give 404
    (another extension, a folder, `..`); without a login the page goes to `/login` and an image gives 401.
  - On the device with the real build (12 checks): the link is the last one on Home, Patient Meten and Mijn
    account for both test accounts; clicking it opens a new tab and leaves the measuring page open; the page
    says the manual is not on the card and names `Manuals/UserManual_gebruiker/...` for the Gebruiker and
    `Manuals/UserManual_onderzoeker/...` for the Onderzoeker. All 25 served files equal the source.
  - Not verified: the real manuals shown from the card (they are not on it yet), and the Admin.
- All screenshots made again (the navigation bar has a link more) and shrunk again.

### A Quickstart Guide per role (2026-11-14)
The user asked for a "Quickstart Guide" for the Gebruiker and for the Onderzoeker: compact, the standard
scenario, in the navigation bar left of User Manual, and with links to the User Manual for details.
- New: `apps/sensorgrid_v7/docs/QuickstartGuide_gebruiker` and `QuickstartGuide_onderzoeker` (`.md` and `img/`).
  Contents: before you start; measuring a patient in six steps, numbered in one picture of the page
  (`stappen_patient_meten.png`); viewing a measurement; for the Onderzoeker also calibrating in seven steps and
  a line about accounts; a short table "Als iets niet gaat". Under every part "Meer in de User Manual" with
  links to the sections of the manual of the same role (12 and 17 different targets). My choice: for the
  Onderzoeker measuring a patient comes first and calibrating after it, other than in the manual.
- The links between the documents are written by file (`../UserManual_<rol>/UserManual_<rol>.html#anchor`), so
  they work on a pc and on the card in a pc. The server answers those four file names with a redirect to
  `/manual/` or `/quickstart/`; the browser keeps the anchor. Both manuals got a sentence that points to the
  Quickstart Guide, and name the new link in the navigation bar.
- The server (`crt_SdStore.h`): the manual code now serves two kinds of document from one table (`DocKind`,
  `docInfo`): `/quickstart/` reads `Manuals/QuickstartGuide_<rol>/QuickstartGuide_<rol>.html` and
  `/quickstart/img/<name>`, the same way as `/manual/`. `navRender` adds the link **Quickstart Guide** before
  **User Manual**, in a new tab too.
- Found on the device: with a link more, the bar of an Onderzoeker did not fit a window of 1000 px and every
  link broke into two lines. Now a link never breaks; whole links go to a second line when the bar does not fit.
  At 1280 px it is one line for both roles.
- Verified:
  - Headless Edge: 1475 checks in 42 runs, all passed (new: the link, its place, no leave question for it).
  - On the device (38 checks, both test accounts): the two links are the last ones on Home, Patient Meten and
    Mijn account and open a new tab while the measuring page stays open; `/quickstart/` and `/manual/` say the
    document is not on the card and name the folder of the role; the four file-name addresses arrive at
    `/quickstart/#appendix-a` and `/manual/#appendix-a` (the anchor is kept); an image that is not there or a
    name that is not an image gives 404; without a login the pages go to `/login` and an image gives 401.
    All 25 served files equal the source.
  - In the `.md` files: every image exists, every link into a manual has its anchor there.
  - Not verified: a document really shown from the card (none is on it yet; the sending code is the one
    verified with the temporary build of the previous entry, now with the kind as a parameter), the exported
    HTML of the Quickstart Guides (the user exports them), and the Admin.
- All screenshots made again (the navigation bar has a link more; 123 shots, no errors) and shrunk: 62 and 34
  images for the manuals, 7 and 4 for the Quickstart Guides (copies of manual images plus the numbered one).

### Recording-snapshots: the snapshots of a recording are kept in the recording (2026-11-14)
The user asked: snapshots made during a recording are also saved in the recording itself, as
"recording-snapshots": only the index of the measurement at the moment of the snapshot and its note, at the
end of the recording JSON; from then on there is always a snapshots bar under a recording; a loaded recording
shows them as vertical red ticks on the x axis of the chart; the snapshot navigation (next, previous, etc.)
pauses the recording and jumps to the place of the snapshot; saving and loading snapshots separately stays
as it was.
- Built (`gridrecplay.js`, `gridsnapshot.js`, `gridrecchart.js`, `gridmeasinfo.js`, `gridusermode.js`,
  `grid.html`, `grid.css`): `recSnaps` (index plus the snapshot, or index plus note after loading);
  `recordingSnapshots: [{index, note}]` in the meta, the last element of the file; a purple bar under the chart
  of a played recording with Step Back, Step Forward, Goto First, Goto Last, "Snapshot 2 van 3" and the note;
  red ticks in the overview and in the zoomed part of the chart. See *Recording-snapshots* in the developer
  document.
- Choices of mine, reported to the user:
  - The bar is a bar of its own, directly under the chart, and the snapshot panel stays what it was. A
    snapshot taken while a recording is played is not added to that recording (the file on the card is not
    written again); it belongs to the separate series only.
  - The bar is there whenever a recording is played, also when it has no snapshots (it says so), and it does
    not follow the Panels checkbox Snapshots.
  - A snapshot taken in a pause of the recording counts too, with the last measurement before the pause.
  - Clear Snapshots also removes them from a recording that is not saved yet.
  - When all snapshots on the page are in a saved recording, with the notes as saved, the page no longer asks
    about unsaved snapshots when leaving. Without this a Gebruiker would be asked every time, although
    nothing can be lost.
  - The save dialog of a recording says that the snapshots are kept in it, the text next to the buttons
    counts them while recording, and Info shows the count.
- Verified:
  - Headless Edge: 1670 checks in 45 runs, all passed. New `test_p18` (195 checks): taking them with the
    button, with the button on a sensor and in a pause; the file; saved or not; a note changed after saving;
    Clear Snapshots; a new recording; loading (invalid entries dropped, sorted, two on one measurement, one on
    the first and one on the last measurement); every button of the bar; the ticks, checked by their colour
    in the canvas; a recording without snapshots.
  - On the device (23 checks; live data staged in the browser, the save answered in the browser and its body
    kept, so nothing was written to the card): a Gebruiker records with three snapshots on Patient Meten; the
    file that would go to the card is the measurements plus the meta with the three entries; leaving asks
    nothing; the same file read on Meting Bekijken shows three red ticks and the bar, and the buttons pause and
    jump; a recording that is on the card (made before this change) says it has no snapshots; on Kalibreren
    Play shows the snapshots of the recording just made, and the calibration recording holds them too.
  - Not verified: a recording with snapshots really written to the card and loaded from it with Laden (nothing
    is written to the card in my checks), and the button on a real sensor.
- Both manuals and both Quickstart Guides follow: the snapshot step, saving the separate series as an option,
  jumping to the snapshots while viewing, and a new part *Snapshots van de meting / opname* in the appendix.
  All screenshots made again (125 shots, no errors; 63 and 35 for the manuals, 7 and 4 for the Quickstart Guides images after shrinking); in the screenshots of
  Meting Bekijken three recording-snapshots are staged in the browser, because the file on the card has none.

### No snapshots of their own for a Gebruiker and an Onderzoeker (2026-11-14)
The user, on second thought: saving and viewing snapshots separately is not interesting for the roles Gebruiker
and Onderzoeker for now. So: leave out the page Snapshots Bekijken for them; hide Opslaan in the snapshot bar
for them; on Patient Meten and Kalibreren the snapshot bar is only active from the start of a recording until
it is stopped, so these roles can only make snapshots during a recording; and hovering a grayed snapshot
control shows a popup text with the reason.
- Built: `off: true` on the mode `snapshots` in `USER_MODES` (`account.js`), so the page is out of the navigation
  bar and off Home, and its address ends on Home; Opslaan of the snapshot panel hidden in the user modes;
  `snapLocked` / `snapLockSync` in `gridsnapshot.js` (Snapshot, Clear Snapshots and the note field grayed
  outside a running or paused recording, `snapTake` and a note change refused, the reason on the span around
  each control); `snapNewRecording` (Record starts without the snapshots of the recording before);
  `snapUnsaved` false in the user modes. The code of Snapshots Bekijken is kept ("for now"). An Admin keeps
  everything. See *Snapshots for a Gebruiker and an Onderzoeker* in the developer document.
- Choices of mine, reported to the user:
  - On Meting Bekijken the snapshot panel (Snapshot, Clear Snapshots, the note) is hidden for these roles, and
    with it the Panels group there. The user named Patient Meten and Kalibreren only, but a snapshot made
    while viewing could no longer be saved or looked at anywhere, and leaving the page would still ask about
    it. The bar of the recording-snapshots under the chart stays.
  - The button on a sensor does nothing outside a recording either, for these roles.
  - A note can be typed until Stop; after Stop the field is gray like the buttons.
  - A new Record starts without the snapshots of the recording before; after Stop their count stays visible.
  - Leaving the page no longer asks about snapshots for these roles, only about the recording.
- Verified:
  - Headless Edge: 1496 checks in 43 runs, all passed. New `test_p19` (104 checks); the older tests that
    checked snapshots of their own for these roles now check them for an Admin only, and the runs for the mode
    snapshots are gone (in the test page that address now leaves the page, as on the device).
  - On the device (52 checks, both test accounts, live data staged, nothing written to the card): Home and the
    navigation bar without Snapshots Bekijken; `/grid?mode=snapshots` ends on Home, also when that page was
    the remembered last choice; no Opslaan in the snapshot panel; on Patient Meten and on Kalibreren the three
    controls are gray on opening, a real mouse over each of them shows the reason, a click makes nothing;
    after Meting Voorbereiden still gray; after Record usable, also in Pause; after Stop gray again with the
    count kept; leaving asks about the recording only; a new Record starts with 0 snapshots; on Meting Bekijken
    no snapshot panel and no Panels group.
  - Not verified: the Admin (no test account on the device; covered in the test page only), and the button on
    a real sensor.
- Both manuals and both Quickstart Guides follow: no scenario and no page Snapshots Bekijken, no separate
  saving, the snapshot section rewritten (usable from Record to Stop, the reason on a hover), five numbered
  steps in the picture of the Quickstart Guide. All screenshots made again (107 shots, no errors; 57 and 31 images for the manuals, 7 and 4 for the Quickstart Guides).

### Two loadcell calibrations, and the page Grid Kalibreren (2026-11-15)
The user: per sensor grid there are really two loadcell calibrations to keep: one for the loadcell that
belongs to the calibration of the sensor grid, and one for the loadcell (if any) of the patient measurement.
Until now there was one file in current_state. Asked for: two files, loadcellen_voor_gridKalibratie and
loadcellen_voor_patientMeting; for the Admin the loadcell buttons doubled (Upload Loadcelcal_voor_gridcal,
Upload Loadcelcal_voor_patientmeting, and the same for Download, Laden and Opslaan); for the Onderzoeker the
page Kalibreren renamed to "Grid Kalibreren", which uses the grid file, while Patient Meten uses the patient
file; Meting Voorbereiden fails for a loadcell in use that is not calibrated ("De loadcell is nog niet
gekalibreerd. Klik op het vraagteken naast de Kalibreer knop van de loadcell voor informatie hoe je dat kunt
doen."); and when the calibration is older than a day a dialog first: "De laatste loadcell kalibratie is van
<date-time>", "Is dat acceptabel?", "Ja, ga verder" / "Nee, ik wil eerst een nieuwe kalibratie maken" (the
last one breaks the preparation off).
- Built: `crt_SdStore.h` knows the two new names in current_state (and still the old one, for reading);
  `gridcalfiles.js` has three kinds (`lcGrid`, `lcPatient`, `grid`), `calPageLcKind`, the fallback to the old
  file, `calLcReset` and `calAfterLcCalibrate`; `gridloadcell.js` has `lcIsCalibrated` and `lcCalOld`;
  `gridprepare.js` checks the loadcells before it measures; `account.js` names the page Grid Kalibreren (the
  address stays `?mode=kalibreren`); the "?" of the loadcell panel moved next to Calibrate. See *Calibration
  files* in the developer document.
- Choices of mine, reported to the user:
  - **The file from before the split is still read.** While one of the new files is not on the card,
    `loadCellKalibratie.json` is read in its place, on both pages, so the calibration that is on the card now
    keeps working. It is never written again; the first save of a kind makes the new file.
  - **Calibrate by an Onderzoeker goes to the card at once**, to the file of the page (only that loadcell;
    the other sensors stay as on the card). Until now a loadcell calibration reached the card only with
    Herkalibreer, and Patient Meten had no moment to save one at all. An Admin keeps using the buttons.
  - **The time of a loadcell calibration is that of the last Calibrate.** It was "last Tare or Calibrate",
    but Meting Voorbereiden tares before every recording, so that time said nothing about the age.
  - **Not calibrated** means: never a Calibrate (no time and still the initial scale 1).
  - **On opening a page the card decides for the loadcells**: what is not in the file of the page is not
    calibrated, also when the file cannot be read. What the browser still held may be of the other page.
    A loadcell file that is not there yet is no error.
  - **A Gebruiker** has no loadcell panel, so no "?" to click: for that role the second sentence of the
    message is "Vraag een Onderzoeker om de loadcell te kalibreren."
  - The two checks hold on every page with Meting Voorbereiden, the Grid View of the Admin too. With several
    loadcells the message names the sensors; different times are listed per sensor; a calibration without a
    known time (the old file has such) counts as older than a day.
- Verified:
  - Headless Edge: 1632 checks in 45 runs, all passed. New `test_p20` (147 checks); `test_calfiles`,
    `test_p8`, `test_p10` and the tests of Meting Voorbereiden adapted (their staged loadcells count as
    calibrated today).
  - On the device (47 checks, both test accounts, loadcells staged in the browser, a save answered in the
    browser and its body kept, so nothing written to the card): the names in the navigation bar and on Home;
    the server answers 404 for the two new names (not on the card yet) and 400 for another name; each page asks
    for its own file and then, because that is missing, for the old one; Kalibratie Details names it; a
    loadcell that is not calibrated makes Meting Voorbereiden fail with the message (the Gebruiker variant for
    a Gebruiker); a calibration of 30 hours ago gives the question, Nee measures nothing, Ja prepares; 2 hours
    ago gives no question; the tare of the preparation leaves the time alone; Calibrate by the Onderzoeker
    sends the file of the page, with the right kind, this loadcell from the page and the others as on the card.
  - Seen on the real card: the old file has loadcells 2 and 3 calibrated without a time, and 1 and 4 never.
    With the loadcells that are connected now, Meting Voorbereiden will therefore ask once, or refuse, until
    they are calibrated again.
  - Not verified: the Admin on the device (no test account; the twelve buttons were checked in the test page
    only), and real loadcells.
- **A mistake of mine: one file was written to the card.** In a repeat of the device check my script took its
  own handler for saves away while a save was still on its way (the save follows two reads of the card and
  took more than the 1.5 s the script waited). That save reached the server: at 2026-11-15 19:51:43 UTC
  `current_state/loadcellen_voor_patientMeting.json` was written, with the staged calibration of my check for
  the loadcell of sensor 1 (tare 85300, scale -300, calibrated "now") and the real values of the old file
  for sensors 2 to 4. Left as it was, Patient Meten would have used a wrong calibration for loadcell 1 for a
  day without asking. Found the same hour (the file showed up in the list of the card). The website cannot
  delete a file, so I replaced it by a file with exactly the loadcell values of `loadCellKalibratie.json`
  (sensor 1 not calibrated again): the effect is the same as when the file was not there. Read back and
  compared: equal. What remains on the card: that file (so Patient Meten no longer reads the old file), and
  next to it `loadcellen_voor_patientMeting.json.bak` with the wrong version, which is only read when the
  file itself is missing; it can be removed with the card in a pc. The script now puts its handler on once and
  never takes it away; a run after that left the file unchanged. Nothing else was written: the other folders
  hold no file of mine (the recording and snapshots of zzz-1 of 2026-11-14 21:57 are the user's own test).
  What this did show: the server accepts the new name and replaces the file.
- Seen in passing: the save after Calibrate reaches the server 0.2 to 3.3 s after the click, depending on how
  busy the server is; and one load of the 4 MB recording did not finish within 90 s during the screenshots
  (11 s on the next try).
- Both manuals and both Quickstart Guides follow (the page name, the two calibrations, Calibrate saves, the
  two new messages); all screenshots made again (112 shots; one script was run again after a fix, one after a load that did not finish; 60 and 33 images for the manuals, 7 and 4 for the Quickstart Guides).

### Algemene Instellingen: one loadcell for all sensor grids, or not (2026-11-17)
The user: next to "Accounts Beheren" in the dropdown of the administrator an option "Algemene Instellingen". Its
page shows one group of radio buttons for now: "Alle sensorgrids worden gekalibreerd met dezelfde loadcell" and
"Elke sensorgrid kan gekalibreerd zijn met een andere loadcell.", with a ? that explains: "Als alle sensorgrids
worden gekalibreerd met dezelfde loadcell, dan wordt de laatste loadcellkalibratie van een sensor tijdens
sensorgridkalibratie automatisch overgenomen naar de loadcellkalibratiewaarden voor de overige sensoren tbv
sensorgridkalibratie." Enforcing: in the second case everything stays as it is; in the first case a loadcell
calibration of one sensor on the page Grid Kalibreren is saved for the other sensors too, and that page shows
a popup warning when several sensors are connected at the same time (text given by the user).
- Built: `crt_SettingsStore.h` (new; NVS namespace `settings`, key `sameGridLc`); in `crt_AccountWeb.h` the
  page `/algemene_instellingen` (Admin) and `GET` / `POST /api/settings`; in `crt_AccountHtml.h` the page
  itself and the link in the user menu; in `gridcalfiles.js` `calLoadSettings`, `calCopyLc`, `calMultiCheck`
  and the changed `calAfterLcCalibrate`. See *General settings* and *Calibration files* in the developer
  document.
- Choices of mine, reported to the user:
  - **Kept in NVS, not on the SD card**, like the accounts: the setting says something about the measuring
    system (how many modified printers), not about a card.
  - **The state while nothing was chosen is the second choice** (each sensor grid its own loadcell), because
    the user wrote that in that case the behaviour stays as it is. Nothing changes until an Admin chooses.
  - **A choice is saved at once**, without a button Opslaan; the page says "Opgeslagen." or why not.
  - **The ? shows the explanation in the page** (and hides it again), not in a popup: the account pages have
    no popups.
  - **Taken over at a Calibrate**: tare, scale, known weight and time, for the other three sensors, in the
    loadcell file for the grid calibration. An existing file in which the sensors differ is not changed when
    the page opens, only at the next Calibrate.
  - **The warning** comes when at least two sensors send measurements; once, and again after 5 s with at most
    one sensor (so a sensor that drops out for a moment does not bring it back); never over another dialog.
    It only warns; it does not stop a recording or a calibration.
  - The page asks for the setting when it opens and again at every Calibrate, so a change by the Admin works
    without reopening the page. When the server does not answer, the Calibrate is saved for that sensor only
    and a dialog says so.
  - Patient Meten and the Grid View of the Admin do not look at the setting. Kalibratie Details on Grid
    Kalibreren shows it, and the "?" of the loadcell mentions it.
- Verified:
  - Headless Edge: 1681 checks in 47 runs, all passed. New `test_p21` (39 checks) and a test of the page itself against a mocked server
    (`test_settings`, 15 checks: the menu, the two choices, the ?, saving, a refusing server, no connection).
  - On the device, with a temporary build in which an Onderzoeker could change the setting (there is no
    Admin test account): the first read gives false (nothing stored yet); POST 1 gives true; an invalid
    value gives 400; a Gebruiker gets 403; after a restart of the device (reset through the serial port)
    the setting is still true. With the setting really true (13 checks, live data staged, saves answered in
    the browser): Grid Kalibreren warns with four sensors and not with one, warns again when a second sensor
    comes in after a while, a Calibrate of sensor 2 sends a file with the same values for all four sensors
    and says "voor alle sensoren"; Patient Meten does not warn and saves one sensor.
  - Then the setting was put back to false and the real build flashed (no TEMPORARY line left): an
    Onderzoeker gets 403 and the setting stays false; without a login 401; the menu of an Onderzoeker has no
    Algemene Instellingen and its address ends on Home; the pages behave as before (11 checks). All 25 served
    files equal the source. The card was not written (the times of the files are those of 2026-11-16, when
    the user calibrated himself).
  - Not verified: the page Algemene Instellingen opened on the device as an Admin, and its link in the menu
    there (only in the test page), and real sensors.
- The Onderzoeker manual and its Quickstart Guide follow (one printer or several, the warning, where the
  choice is shown); two new screenshots, made with the setting staged in the browser.

### SD card taken out and put back: no restart needed any more (2026-11-17)
The user noticed: after taking the card out, updating the manuals on it and putting it back, the website said
for a manual that the card was not there; after a reboot of the microcontroller (and connecting and logging in
again) it worked. He asked how that could be, and after my explanation asked to build the fix.
- Cause (read from the code, then reproduced as far as possible, see below): `SdCard::isMounted()` only says
  that the card was initialised once (`card != nullptr`), and nothing ever unmounted. A card that was out has
  lost its power and its initialisation; the server went on sending read commands, which all failed. The
  retry every 5 s only ran when no card was mounted, so it never came into play.
- Built: `SdCard::isResponding()` in `apps/hello_simcard/src/crt_SdCard.h` (CMD13 through the host of the
  card, at most two attempts, the first answer byte has to be 0) and in `SdStore::ensureMounted()` of the
  server: mounted but not answering means unmount and mount again at once. See *SD card* in the developer
  document.
- Choices of mine, reported to the user:
  - **The card is asked before every use, not after a failure** (which is what I had proposed first). A
    failure is not always visible: a folder that cannot be opened is an empty list for the website, and FAT
    can answer from sectors it still has in memory. One status command per request costs nothing noticeable.
  - **Unmount and mount, not a new initialisation under the old mount**: the card may have changed in the pc,
    and FAT must not go on with what it remembered.
  - **Not `sdmmc_get_status()`**: over SPI it does not judge the first answer byte, so it calls a card that
    answers "idle" fine (seen on the device: after CMD0 it said OK).
  - The user manuals are not changed: they do not describe taking the card out.
- Verified on the device with a temporary build (`/api/sd/test`, removed again), 17 checks, all passed
  (`devcardswap.js`), reads only:
  - A silent card was imitated by making the CS pin an input (the card is not selected any more and answers
    nothing, which is what a card that was out and back in does on the wire). With the new check switched
    off, the manual page gave "Het bestand staat niet op de SD-kaart." and the calibration file 404: the
    behaviour the user saw. With the check on, the next request (a manual page, an image, a list, the status)
    mounted the card again and gave the same bytes as before; the manual page took 1.5 s that one time.
  - A card sent back to idle with CMD0 still served reads on this card, but is seen as not ready and mounted
    again as well.
  - Five remounts in a row worked; ten more requests caused no remount.
- Then the real build was flashed (no TEMPORARY line left; `/api/sd/test` gives 404).
- Not verified: a card really taken out and put back (the user has to do that), a different card put in,
  and no card at all after one was mounted (expected: "Geen SD-kaart gevonden.", through the path that
  already existed for a start without a card).

### Document: how raw sensor values become grams (2026-11-24)
The user asked for an extra document, in Dutch, that explains every processing step of the calibration, with
figures, and that makes it easy to answer a colleague's questions for the ethics committee (which function is
fitted, and which of offset / gain / non-linearity / static drift / hysteresis / repeatability are compensated).
- New: `apps/sensorgrid_v7/docs/Kalibratie_druksensoren/Kalibratie_druksensoren.md` with its `img` folder.
  No source code was changed.
- The answers for the committee come first (piecewise linear interpolation through 6 knots per sensor, no
  polynomial and no fit; a table per error type with what is compensated and what remains; a list of what is
  missing from the colleague's list). Then the chain step by step: loadcell (two points), the staircase
  recording, the eight steps of Herkalibreer druksensoren, and the conversion at the patient measurement.
- Figures 2 to 12 are drawn from the real calibration recordings of June 2026
  (`Scoliose_Kalibraties/Metingen`, six connected sensors), with `figuren_maken/maak_figuren.py`. Its
  computation (`figuren_maken/autocalib_port.py`) is a Python translation of `gridautocalib.js`, written for the
  figures only. It was not compared bit for bit with the JavaScript (no Node.js on this machine); the Hamming
  weights are computed, not taken from the embedded table. Four screenshots are copies from the Onderzoeker
  manual.
- Things the data showed that the document states, because they matter for the accuracy claim:
  - The zero treads consist of the 50 copied lead frames: in 67 of the 68 accepted staircases of the June
    recordings both zero treads hold copies only, so the zero of a staircase is one sample before and one
    sample after it, not a mean over a rest period.
  - The loadcell sometimes gives a reading near 0 for two frames. Inside a tread this is usually harmless (the
    frames around it are not among the 40% flattest); in one recording it left a tread with two frames and the
    sensor was rejected on H3/H4.
  - An indication, not a validation (6 recordings of one day, 33 of 36 staircases accepted): curves of the
    same sensor differ by a median of 19 g (90% within 59 g); the hysteresis width has a median of 50 g on a
    range of about 2700 g.
- Not done: an HTML or PDF version, and no link to the new document from the developer document or the
  manuals.

### microSD: one interface, a library per board; driver for the Adafruit 4682 (2026-11-30)
The user: the SD card board in use is a specific one, for a specific chip; make the names of its files and
folders more specific. He bought another, faster board (https://learn.adafruit.com/adafruit-microsd-spi-sdio/)
and wants to use that too: each board its own library, both behind a common interface so that an application
can exchange them easily; for the second board a driver, a test, and docs that explain how to use it (which
pins of the ESP32-S3 devkit).
- Built:
  - `libs/SdCard`: `ISdCard` (the interface: `mount`, `unmount`, `isMounted`, `isResponding`,
    `getProperties`, `getDriverName`, `logWiringDiagnosis`, `MOUNT_POINT`), `SdCardFat` (what the drivers
    share), `SdCardFiles` (the file helpers, which never depended on the board), and in `tests` the test
    sequence `SdCardTest`, now against `ISdCard`, used by the test app of every board.
  - `libs/SdCard_SpiLvc125a`: the existing driver, renamed `SdCardSpiLvc125a` (was `SdCard` in
    `apps/hello_simcard/src/crt_SdCard.h`), its test app `hello_SdCardSpiLvc125a` and its docs (moved from
    `apps/hello_simcard/doc`; the measurements are unchanged). `apps/hello_simcard` no longer exists.
  - `libs/SdCard_SdioAdafruit4682`: new driver `SdCardSdioAdafruit4682` (SDMMC host of ESP-IDF, 1 or 4
    data lines), test app `hello_SdCardSdioAdafruit4682`, docs with the wiring.
  - `build_sdcard_test.bat` / `.sh <board> [action] [port]`; `main/CMakeLists.txt` and `main/main.cpp`
    (`SENSORGRID_APP=hello_sdcard_spi_lvc125a` / `hello_sdcard_sdio_adafruit4682`).
  - server_v7: `SdStore` takes an `ISdCard&`; the board is chosen at the top of `crt_ServerNode.h`
    (`SERVER_SDCARD_SPI_LVC125A`, the default, or `SERVER_SDCARD_SDIO_ADAFRUIT4682`), with the pins of each.
- Choices of mine, reported to the user:
  - **Names after bus and board**: `SpiLvc125a` (the 74LVC125A buffer is what makes that module SPI-only)
    and `SdioAdafruit4682` (4682 is the Adafruit product number). "Sdio" because Adafruit calls it that;
    ESP-IDF calls the same bus SDMMC.
  - **SDIO with 4 data lines for the new board**, not SPI: speed is why it was bought. 1 bit is possible
    with three signal wires.
  - **Pins GPIO12 (CLK), 11 (CMD), 13 (D0), 10 (D3), 14 (D1), 9 (DAT2), 8 (DET)**: the four wires of the
    other module can stay (on a card CS = D3, MOSI = CMD, SCK = CLK, MISO = D0), and GPIO9..14 are six
    neighbours on the left header of the DevKitC-1. Supply from 3V3, never 5V.
  - **40 MHz asked, a second try at 20 MHz** when the card does not get through the initialisation.
  - **`DET` is read by the driver, not given to the host of ESP-IDF**: that expects low = card present, the
    board gives high = card present.
  - **The file helpers and the test sequence are shared**, so both boards get the same test and the speeds
    can be compared.
  - The board choice of server_v7 is a define in the source, not a build argument: it then stays what it
    is at the next flash and is in git.
  - The diagrams (`.svg`) are rendered on this pc (headless Edge and the mermaid package already installed
    here) instead of through `tools/mermaid_to_svg.py`, which sends the diagram to kroki.io. One arrow per
    object with the messages below each other; with one arrow per message the labels overlapped.
- Sources for the new board: the Adafruit guide (3V only, no regulator or level shifter, pull-ups on all
  lines, `DET` tied to GND without a card and pulled to 3V through 4.7k with one), and the ESP-IDF 5.4
  sources of the SDMMC host (`sdmmc_host.c`: any GPIO on the ESP32-S3, card detect low = present).
- Verified (2026-11-30):
  - The three builds succeed: `build_sdcard_test.bat sdio_adafruit4682 build`,
    `build_sdcard_test.bat spi_lvc125a build`, `build_server.bat build`. server_v7 also builds with
    `SERVER_SDCARD_SDIO_ADAFRUIT4682` chosen (compiled only; the choice was put back).
- Not verified:
  - **Nothing ran on a device.** The server devkit was not connected (no COM5, no hotspot), so the new
    server build is **not flashed**: the device still runs the build of 2026-11-17. The renamed SPI
    driver is the same code behind the interface (and `busFreqKhz` now comes from `real_freq_khz`), but
    that it mounts and serves files as before has not been seen yet.
  - The Adafruit board was not connected: the driver, the pins, the speeds, `DET`, the fall-back to 20 MHz
    and 1 bit are all untested. The first run of its test app is the test.
  - The test apps were not run on the card of the user either: they write `hello.txt` and two temporary
    files on the card.
  - The order of the pins on the Adafruit board is not in the text of the guide; the docs go by the names
    printed on the board.
- Left as it is: the build folder `build_simcard` of the old test app (ignored by git), and
  `docs/Software_dev_guidelines.md`, which lists the libraries that matter and does not name the three new
  ones yet.
- First try of the user (2026-11-30): `build_sdcard_test.bat sdio_adafruit4682 flash-monitor COM6` gave
  `Failed to connect to ESP32-S3: No serial data received`.
  - Seen on the pc: COM6 is `USB Serial Device`, USB id `303A:4001`, serial number `123456`. That is not
    the USB port of the chip itself (`USB JTAG/serial debug unit`, `303A:1001`, which is what the server
    and the test apps give), so the firmware on that devkit uses the USB port itself and the flash tool
    cannot reset the chip. Which firmware that is, is not known.
  - Way out: download mode by hand (hold `BOOT`, press `RESET`), then flash on the port that appears.
    Written down in `libs/SdCard/doc/SdCard.md`, "When flashing does not connect".
  - `SdCardTest::init` now waits 4 s before the test starts, so that the monitor has the port open again
    after a reset and the first lines are not lost. Both test apps build; not run yet.
- Second try (2026-11-30): flashed after download mode by hand (COM12; the chip stayed in download mode
  until `RESET` was pressed). The user uses **another ESP32-S3 devkit** for the Adafruit board, with an
  8 GB card, and asked whether the card has to be formatted first.
  - The log: `DET`, `CMD`, `D0`, `D1` and `DAT2` low against our pull-down, `D3` high, and the test
    stopped at "No card in the slot (DET is low)". So the test never talked to the card: formatting is
    not the matter yet. With power on the board and a card in it all those lines are high (pull-ups on
    all SDIO lines and 4.7k on `DET`, Adafruit guide read again), so the board has no power or the wires
    make no contact. Why `D3` alone was high is not explained.
  - A fault of mine that this showed: I told the user `DET` may be left out, but with GPIO8 in the pin
    set an unconnected `DET` made `mount()` refuse. Now the driver reads every line against pull-up and
    pull-down (`readLineLevel`: held high / held low / floats): a floating `DET` counts as "not
    connected" and the driver goes on; only a `DET` that is held low stops it. The diagnosis says per
    line "floats" (wire makes no contact) or "held low" (board without 3V).
  - The Adafruit test app builds with this; not run yet. That a board without 3V shows as "held low"
    is reasoning, not measured.
- Third try (2026-11-30): **the test passed on the Adafruit board.** Card `SD16G`, SDHC, 7684 MB; 4 data
  lines at 40 MHz at the first try. Write 1702 kB/s (256 kB) and 1834 kB/s (4 MB); read 865 kB/s (256 kB)
  and 674 kB/s (4 MB); delete 13 ms. Against about 660 (write) and 680 (read) on the 74LVC125A module.
  - **My wiring diagnosis gave a false alarm, twice.** `CMD`, `D0`, `D1` and `DAT2` follow the pulls of
    the ESP32-S3 on a board that works: its pull-ups are weaker than I assumed. So the advice I gave the
    user after the second try (check 3V, GND, the soldering of the header) was wrong: the only thing that
    stopped that run was the `DET` wire that was not connected, which my driver took for an empty slot.
    The diagnosis now warns only for a line that is held low; "follows our own pull" is an info line.
  - **Reading is not faster than on the SPI module, writing is.** Cause, from the configuration and the
    numbers, not yet confirmed by a measurement: `fread` goes through the 128 byte buffer of the C
    library (`CONFIG_FATFS_VFS_FSTAT_BLKSIZE=0`), so FAT reads a sector at a time; `fwrite` passes large
    pieces on directly. `SdCardFiles::readFile` and `readEntireFile` now call
    `setvbuf(file, nullptr, _IONBF, 0)` (`readStraightIntoCallersBuffer`).
  - Both test apps build with this. I could not flash and measure it myself: COM12 was held by the
    monitor of the user. **Not measured yet.**
  - `crt_SdStore.h` reads the same way in three places (loading a file, a manual page, an image of a manual) and
    is **not changed**: that is the server, the devkit of the server is not connected, and the cause
    is not confirmed yet. Proposed to the user.
- Fourth try (2026-11-30), by the user, with my `setvbuf(_IONBF)` change: **reading got 22 times slower**,
  30 kB/s (4 MB in 135 s; 256 kB in 8.3 s). Writing 1756 and 1962 kB/s. The test passed.
  - I was wrong about what `_IONBF` does here. I took it that `fread` on an unbuffered stream reads
    straight into the buffer of the caller; in this C library it reads **one byte per call** to FAT.
    I had not measured it (COM12 was taken) and should not have described it as the fix.
  - What the two numbers do show: the buffer of the C library decides the read speed (128 bytes:
    674 kB/s; 1 byte: 30 kB/s). So the cause I gave was right, the cure was not.
  - Now `SdCardFiles::readFile` and `readEntireFile` use `open` / `read` / `close` (`readFully`):
    `read` hands the whole request to FAT, no buffer of the C library in between. Both test apps build.
    **Not measured yet** (COM12 was still taken by the monitor of the user).
  - `DET`: the user has it wired to GPIO8 (breadboard), yet it floats in both runs. Asked the user to
    measure the `DET` pin of the board against GND, with and without a card.
- Fifth try (2026-11-30), by the user, with `open` / `read`: **read 4771 kB/s (4 MB in 0.86 s) and
  5739 kB/s (256 kB)**, write 1962 and 1830 kB/s, delete 14 ms; 40 MHz, 4 bit; test passed.
  - So on this board: writing about 3 times and reading about 7 times the speed of the 74LVC125A module
    as measured before. That module has not been measured with `read`; its document says so now.
  - `crt_SdStore.h` (server) still reads with `fread` and the 128 byte buffer, in three places. Not
    changed: proposed to the user twice, no answer yet.
  - The user asked what it means to leave `DET` as it is (it floats in every run, wired to GPIO8 on a
    breadboard). Answered from the code: the driver goes on without it; an empty slot or a card taken out
    is then found by talking to the card, which was not tried on this board.
- The user: "ja, bouw dat ook in de server in" (2026-11-30). Done: the server reads with `open` / `read`.
  - `crt_SdStore.h`: `handleFile` (`/api/sd/file`), `handleManualPage` and `handleManualImage` open the
    file with `::open(path, O_RDONLY)` and read it with `SdCardFiles::readFully` (4 kB per call, as
    before) instead of `fopen` / `fread`. Saving (`fwrite` with its own 4 kB buffer) is unchanged.
  - Verified: `build_server.bat build` succeeds (board choice: the 74LVC125A module, as before).
  - **Not verified: nothing on the server.** The devkit of the server is not connected (only the test
    devkit on COM12, no hotspot). To check after flashing: Laden of a recording gives the same file,
    a manual page and its images show, and how long loading takes now. What it gains is not known: on
    the 74LVC125A module reading with `read` was never measured, and WiFi is in between.
  - The server build that is waiting to be flashed now holds two things that have not run on the
    server: the card behind `ISdCard` (renamed driver), and this way of reading.
- The user asked for the factory password of the admin "with an empty SD card" and to put the answer in
  `server_v7.md` (2026-11-30). Added there: section "First login and the root admin password" (`admin` /
  `geheim`, forced change; the accounts are in NVS on the devkit and not on the SD card; reset with
  `BOOT`). Taken from `crt_AccountStore.h` and `crt_ServerNode.h`; the same facts were already in
  `sensorgrid_v7.md`, which it links to.
- The user runs the server on the second devkit (COM12, the Adafruit board) and reports: loading 4 MB
  takes about 8 s (about 500 kB/s); is the WiFi of the hotspot the limit now? (2026-11-30)
  - So the server has now run with the card behind `ISdCard`, the Adafruit driver and reading with
    `read`, and Laden works there. Reported by the user; I saw none of it myself (no test accounts on
    that devkit: the login of `testonderzoeker` is refused there).
  - What I could measure without a login, from the pc on the hotspot (802.11n, link rate 150 Mbps,
    signal 93%): script files that the device serves from its own flash, no SD card involved.
    20 to 25 kB each, the body arrives at about 0.7 to 1.3 MB/s. Small files, so an indication only.
  - Read from `sdkconfig.server`: `CONFIG_LWIP_TCP_SND_BUF_DEFAULT=5760` (4 packets),
    `CONFIG_LWIP_TCP_WND_DEFAULT=5760`, `CONFIG_COMPILER_OPTIMIZATION_DEBUG=y`.
  - Conclusion given to the user: the card (4771 kB/s in the test app) cannot be what holds 4 MB at 8 s;
    the way from the web server through TCP and WiFi to the browser, and the work of the page itself,
    are what is left. Which of those two has not been separated: the timing of `/api/sd/file` in the
    browser (Network tab) would tell. Nothing changed in the code for this.
- The user: "Content Download" of the 4 MB file is 8.16 s, so it is the transfer; "verhoog de buffers maar"
  (2026-11-30).
  - **A wrong assumption of mine in the entry above.** The server build on the COM12 devkit was built
    with `SERVER_SDCARD_SPI_LVC125A` (checked: the driver name in `build_server/app-template.bin`, built
    21:36, and `crt_ServerNode.h` untouched since 17:47). The Adafruit board answers to that too, because
    its `CLK`, `CMD`, `D0` and `D3` are on the four SPI pins. So the server read the card over SPI at
    20 MHz, not over SDIO, and my "the card cannot be what holds it at 8 s (4771 kB/s)" compared with a
    measurement that did not apply. How fast the card reads over SPI with `read` is not known.
  - Done:
    - `sdkconfig.server` and `sdkconfig.server.defaults`: `CONFIG_LWIP_TCP_SND_BUF_DEFAULT` and
      `CONFIG_LWIP_TCP_WND_DEFAULT` 5760 -> 32768, `CONFIG_LWIP_TCP_RECVMBOX_SIZE` 6 -> 32 (ESP-IDF
      advises WND / MSS + 2). Not 65535 as in the iperf example of ESP-IDF: 32 kB is 22 packets on their
      way, more than the radio will carry, and the server has no PSRAM. The WiFi buffer settings and the
      compiler optimisation (`CONFIG_COMPILER_OPTIMIZATION_DEBUG=y`) are unchanged: one thing at a time.
    - `crt_ServerNode.h`: `SERVER_SDCARD_SDIO_ADAFRUIT4682` chosen instead of `SERVER_SDCARD_SPI_LVC125A`.
      **Not asked for by the user**; done because the server runs on the devkit with the Adafruit board
      and the fast bus is why that board was bought. The other devkit needs the other define.
    - While editing, `sed -i` turned the line ends of `sdkconfig.server` from CRLF into LF. The file is
      generated and not in git; the build read it without trouble.
  - Verified: the build succeeds (a full rebuild, 1865 steps) and is flashed to COM12; the device came
    back on the hotspot and serves the login page and its scripts.
  - **Not verified:**
    - The loading time of the 4 MB file: needs a login, and there are no test accounts on this devkit.
    - That the card mounts over SDIO in the server (the first SD request after a login does that).
    - Script files from flash (20 to 25 kB, no login needed) arrive at about 1.0 to 1.7 MB/s now,
      against 0.7 to 1.3 MB/s before: too small and too variable to call it a difference.
- The user, after the flash (2026-11-30): first "geen sd-kaart gevonden"; card taken out and put back,
  then it worked: "4.1MB in 4.11s" (was 8.16 s).
  - So loading is about twice as fast, about 1 MB/s. Two things changed in that build (SDIO instead of
    SPI, and the TCP buffers); which gave how much is not separated.
  - "Geen SD-kaart gevonden" at first: my explanation, not verified, is that the card was still in SPI
    mode from the build before (flashing resets the ESP32 but leaves the power on the board), and a card
    only leaves SPI mode when its power goes off. Taking it out did that. If this is right it happens
    once, after a change from the SPI driver to the SDIO driver, and not at an ordinary restart. Asked
    the user to check that with a reset. Written in `sensorgrid_v7.md` and in the document of the board.
  - Still open, proposed to the user and not built: the WiFi buffers and the compiler optimisation, and
    saving and sending recordings compressed.
- The user: "Ja, na reset werkt het nog. doe stap 1 maar." (2026-11-30)
  - So after an ordinary reset the card mounts over SDIO without being taken out, which fits the
    explanation of the SPI mode. Reported by the user.
  - Step 1 done, in `sdkconfig.server` and `sdkconfig.server.defaults`:
    `CONFIG_COMPILER_OPTIMIZATION_PERF=y` (was `-Og`), `CONFIG_ESP_WIFI_TX_BA_WIN` and `RX_BA_WIN` 6 -> 12,
    `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM` 10 -> 16, `CONFIG_LWIP_IRAM_OPTIMIZATION=y`.
    - The values 12 and 16 follow the help texts of ESP-IDF (9 to 12 for throughput tests; static RX
      buffers at least the RX window), not its iperf example (32 / 64 / 64): the server has no PSRAM.
    - Left alone, and said to the user: the CPU clock (160 MHz; the iperf example uses 240) and the
      dynamic WiFi buffers.
  - `-O2` broke the build: `libs/TFT_eSPI/TFT_eSPI.cpp` (from outside this project, compiled into every
    build) gives `array subscript 0 is outside array bounds` on its register writes, and warnings are
    errors. `main/CMakeLists.txt`: `-Wno-array-bounds` for that one file. No other file complained.
  - Verified: the build succeeds and is flashed to COM12; the device came back on the hotspot;
    `/api/allmeasurements` reports heap 193996 free (197520 with the build before, both shortly after
    start); the login page and scripts are served.
  - Script files from flash (20 to 25 kB): the body now arrives at about 1.7 to 2.4 MB/s; with the build
    before 1.0 to 1.7, and before the TCP buffers 0.7 to 1.3. Small files, four samples each: a trend,
    not a measurement.
  - **Not verified:** the loading time of the 4 MB recording (no test account on this devkit: the login
    of `testonderzoeker` is still refused), saving, the sensors (none are connected to this devkit as
    far as the answer of the device shows), and whether anything in the pages behaves differently with
    `-O2`.
- The user: "het is nu 4.2MB in 3.31s. Yes, van 160 naar 240Mhz graag" (2026-11-30)
  - So step 1 (`-O2`, WiFi windows, lwIP in IRAM) brought loading from 4.11 s to 3.31 s, about 1.3 MB/s.
  - Done: `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y` in `sdkconfig.server` and `sdkconfig.server.defaults`.
  - Verified: built and flashed to COM12; the start-up log says `cpu freq: 240000000 Hz`; the device is
    back on the hotspot, heap 193964 free. Script files from flash (20 to 25 kB) arrive at about 2.6 to
    3.4 MB/s now (1.7 to 2.4 with the build before); small files, a trend.
  - Not verified: the loading time of the recording at 240 MHz (the user measures it), saving, sensors,
    and how warm the chip gets or what the current is. The sensor nodes are a separate build
    (`sdkconfig.sensor`) and are unchanged.
- The user: "het is nu 4.2MB in 2.9s, inderdaad. Verhoog de sensor klokfrequenties ook maar naar 240MHz
  (dat verandert de timings verder niet toch?). Vergroot de kans dat deadlines worden gehaald, denk ik."
  (2026-11-30)
  - Server at 240 MHz: 4.2 MB in 2.9 s (was 3.31 s), about 1.4 MB/s. From 8.16 s at the start of the day.
  - His question, answered from the code of sensor_v7, not from a run:
    - `RealMeasurement::measure`: every wait is on `micros()` (700 us settling, `tConvUs`, and the padding
      of each column to `T_LEAD_US + tMeasTimeUs`), so the cycle keeps its length.
    - I2C 400 kHz and SPI 1 MHz are set as bus clocks; on the ESP32-S3 the peripheral clock is 80 MHz at
      160 and at 240 MHz.
    - HX711 (`libs/hx711`): bit-banged with `delayMicroseconds(1)` around each clock edge; a faster CPU
      shortens only the overhead around it, and the HX711 asks for 0.2 to 50 us.
    - No code that counts loop rounds or reads the CPU clock (searched for it).
    - So: the timings stay, and the code between the waits gets more margin, as he expects. More current.
  - Done: `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y` in `sdkconfig.sensor` and `sdkconfig.sensor.defaults`.
    Only the clock: the sensor build keeps `-Og` and the default network buffers (not asked).
  - Verified: `build_sensor.bat build` succeeds (the build folder still had sensor id 3 from before).
  - **Not verified, and not flashed:** nothing ran on a sensor node. Each node has to be flashed with its
    own id (`build_sensor.bat flash <port> <id>`); a port COM17 appeared on the pc during this work, but
    I do not know which node that is and left it alone. To check after flashing: the start-up log says
    240 MHz, the grid values and the loadcell values look as before, and no sensor drops out.

### microSD test on the Adafruit board with a 16 GB card (2026-12-02)
The user: the server is on COM12 now, with a 16 GB card in it; run the SD card test (Adafruit) once more.
- Before that he asked where the define of a "10 MB limit" on saving is. There is none: not in
  `crt_SdStore.h` (the upload is streamed to the card without a size check), not in the page (`gridsd.js`,
  the recording loop), and not in the card libraries (`max_files = 5` is open files, the 4 MB of the test
  is a test size). FAT32 allows 4 GB per file. Saving a file well over 10 MB has not been tried.
- Run: `build_sdcard_test.bat sdio_adafruit4682 flash COM12`, the log read with a script. **All tests
  passed.** Card `CBADS`, SDHC, 15115 MB; 4 data lines at 40 MHz at the first try; `DET` floats as before.
  - Write 4492 kB/s (256 kB) and 4827 kB/s (4 MB in 0.85 s); read 10351 kB/s (256 kB) and 10856 kB/s
    (4 MB in 0.38 s); delete 6 ms.
  - More than twice the numbers of the 8 GB card (`SD16G`: 1962 and 4771 kB/s). But the test app is now
    built with `-O2` at 240 MHz, because it shares `sdkconfig.server`: card and build both changed, and
    which gives how much is not separated.
  - The root of the card held only `System Volume Information`; the test left `hello.txt` there. So this
    card has no `manuals` folder and no measurements on it.
- Afterwards the server was flashed back to COM12 (`build_server.bat flash COM12`, board choice SDIO) and
  is back on the hotspot (login page 200, heap 193 kB). Not checked with a login.
- Seen during both builds: git reports "detected dubious ownership" for `C:/Users/mariu/esp54/esp-idf`
  (the folder belongs to the Administrators group). The builds succeed; only the ESP-IDF version text is
  affected. Not changed: the cure is a global git setting of the user.

### microSD fill test: write the card full, read everything back and compare (2026-12-02)
The user: a second, separate test for the SD card (Adafruit board): write files with unique names and contents
of 40 MB each; after every successful write a log line that it succeeded and how much is written in total; when
the card is full (he reckons about an hour and a half) a new phase: read every file back and check that it is
still the same.
- Built:
  - `libs/SdCard/tests/crt_SdCardFillTest.h`: `SdCardFillTest`, on any `ISdCard`. One file per `update()`.
  - `libs/SdCard_SdioAdafruit4682/tests/fill_SdCardSdioAdafruit4682` (the test app), `main/main.cpp` and
    `main/CMakeLists.txt` (`SENSORGRID_APP=fill_sdcard_sdio_adafruit4682`).
  - `build_sdcard_test.bat` / `.sh`: a fourth argument `[test]`, `hello` (default) or `fill`; the fill test has
    its own build folder `build_sdcard_<board>_fill`.
  - Described in `libs/SdCard/doc/SdCard.md` ("The fill test") and in the document of the board.
- Choices of mine:
  - **Contents**: pseudo-random 64 bit numbers (xorshift64), the start value from a run number and the file
    number. Phase 2 makes them again, so nothing has to be kept. The run number is random at every start and is
    in the file names (`fill_<run>_<number>.bin`): data left by an earlier run cannot pass for data of this run.
  - **Its own folder `filltest`**; files of an earlier run in it are deleted at the start. Nothing else on the
    card is touched. 2 MB is left free (the folder grows, and the result file).
  - **The last file takes what is left**, so that the whole card is written, not only a multiple of 40 MB.
  - **After a run without differences the files are deleted again**; after a failed run they stay (to look at
    them on a pc). The user did not say what should happen with the files; a card left full seemed worse.
  - **The outcome also goes to `filltest_result.txt`** on the card and is repeated in the log every 30 s: the
    test takes long, and nobody may be watching the monitor when it ends.
  - A differing file does not stop the test: the differing words of 8 bytes are counted and the place of the
    first one is logged.
  - `FILL_LIMIT_BYTES` (0 = the whole card): to try the test itself in twenty seconds.
  - A test app for the Adafruit board only (asked for that board); on the 74LVC125A module a 16 GB card would
    take hours.
- Verified on the device (COM12, the Adafruit board, card `CBADS` 15115 MB), with the limit at 100 MB:
  - With one byte of file 2 changed on the card on purpose (temporary code, removed again): phase 2 reported
    file 2 `DIFFERENT: 1 of 5242880 words differ, the first at byte 12345672` (the changed byte was 12345678),
    the other two files `Read back OK`, the files stayed, verdict FAILED.
  - Without that change: the three files of the run before were deleted at the start, 3 files written (40, 40
    and 20 MB), all read back the same, files deleted, verdict PASSED.
  - Speeds in these runs: about 12.0 MB/s writing and 13.0 MB/s reading (pieces of 64 kB, `-O2`, 240 MHz).
    More than the short test shows (4.8 and 10.9 MB/s), which writes with `fwrite` and reads in pieces of 4 kB.
- **The run over the whole card: passed** (10:42 to 11:24, 42 minutes; the log was read from the port by a
  script on the pc).
  - 378 files (377 of 40 MB, the last of 25 MB), 15105 MB of the 15107 MB of the filesystem.
  - Phase 1: 21 min 36 s, 11.9 MB/s on average (per file 11.7 to 12.0). Phase 2: 20 min 18 s, 12.7 MB/s on
    average (per file 11.9 to 12.9). 378 files the same, 0 different, 0 unreadable. No error lines, no
    watchdog messages, the port never dropped out.
  - The 378 files were deleted again (11 s); `filltest_result.txt` is in the root of the card.
  - Half the time the user reckoned with (an hour and a half), because of the pieces of 64 kB.
- Afterwards the server was flashed back to COM12.
- Not verified: what the test does when writing really fails, when a file has disappeared, or when the card
  already holds other files (the card was empty); a failed run on a full card (the files then stay); the
  `.sh` variant of the build script (only its syntax was checked).

### sensorgrid_v8: a copy of sensorgrid_v7 as the new working version (2026-12-13)
- Request of the user: a new folder `sensorgrid_v8` that is a copy of `sensorgrid_v7` with the `_v7` names
  upgraded (file names and inside the files), and the build scripts building v8 from now on. The same way
  v7 was made from v6 (Phase 7).
- What was done:
  - `apps/sensorgrid_v7/` copied to `apps/sensorgrid_v8/` (196 files). 18 files and 5 folders renamed
    (`server_v8`, `sensor_v8`, `client_v8`, `docs/sensorgrid_v8`, the `.ino`, `_ino.h`, `.md`, `.mmd` and
    `.svg` files with the version in their name). `v7` replaced by `v8` in 27 text files: includes, log lines
    (`=== SERVER NODE v8 ===`), comments, the documents and their links. Done byte for byte, so the line
    endings are as they were. No other change in the code.
  - `apps/sensorgrid_v7/` is not changed.
  - `main/CMakeLists.txt`: the v8 include folders added, above v7, so that the v8 headers are the ones found
    (the versions have headers with the same names). `main/main.cpp`: the selection block is now v8
    (`SENSORGRID_APP_SERVER_V8` and so on); v7 is a commented-out list, as v6 is.
  - `build_server.bat` / `.sh` and `build_sensor.bat` / `.sh`: `-D SENSORGRID_APP=server_v8` / `sensor_v8`.
    `build_sdcard_test.bat` / `.sh` name no version and are unchanged.
  - `README.md`, the comment in `partitions_server_16mb.csv`, and the present-tense references in the three
    SD card documents (`libs/SdCard*/doc`) point to v8. Dated statements about what was measured in server_v7
    are left as they are, as are the older entries in this Log.
  - Outside this repository: `../TmpWindowsWebsiteTest/sync_headers.py` now reads and writes the headers in
    `apps/sensorgrid_v8/server_v8/src` (and the first line of the README there names server_v8). Otherwise
    `inject` would have gone on writing into v7.
  - The object model picture of the whole system (`docs/sensorgrid_v8/img/sensorgrid_v8_object_model.svg`)
    still carried the names of v5 (in v7 as well: the `.svg` was never made again from the `.mmd`). In the v8
    copy the names in the file were replaced by text; the picture was not regenerated. The other three `.svg`
    files carry no version.
- Verified (builds only):
  - `build_server.bat build`: `sensorgrid app: server_v8`, 0x15d1c0 bytes, the binary holds `SERVER NODE v8`.
  - `build_sensor.bat build`: `sensorgrid app: sensor_v8`, the binary holds `SENSOR NODE v8`.
  - client_v8 compiled once with the settings of the server (`-D SENSORGRID_APP=client_v8`); the server build
    was put back afterwards.
  - `ninja -t deps` on `main.cpp` in both build folders: only headers of `apps/sensorgrid_v8`, none of v7.
  - `sync_headers.py diff` reports the same for v8 as it did for v7.
- Not verified: nothing was flashed, no devkit was connected. The code is the same as v7 apart from the
  version in names and log lines, so the devices need no new firmware for this step.
- Not changed, to know about:
  - The `.pdf` and `.html` exports in `apps/sensorgrid_v8/docs` are copies of the v7 exports;
    `Kalibratie_druksensoren.pdf` still says sensorgrid_v7 until it is exported again.
  - `build_sensor.bat` without a sensor id keeps the id of the build before (it stays in the CMake cache of
    `build_sensor`; this build said `sensorgrid sensor id: 3`), not the value in `sensor_v8_ino.h` as the
    script says. Seen here, not new, not changed.
  - `sync_headers.py diff` lists most files of `site/` as "alleen in site/ (nog geen header)", for v7 and v8
    alike: the web test folder was already out of step with the headers.

### microSD test on the Adafruit board with a 32 GB card (2026-12-13)
- Request of the user: a new card (32 GB, "100 MB/s" printed on it) is in the server (sensorgrid_v8, the
  Adafruit board, COM12); run the short test to see whether it still works and how fast it reads and writes.
- Run: `build_sdcard_test.bat sdio_adafruit4682 flash COM12`, the log read from the port by a script on the pc.
- Result: **all tests passed**. Card `SDABC`, SDHC/SDXC, 29820 MB, mounted at the first try with 4 data
  lines at 40 MHz. `DET` floats, as before.
  - Write: 3975 kB/s (256 kB), 3453 kB/s (4 MB in 1.19 s). Read: 10538 kB/s (256 kB), 10976 kB/s (4 MB in
    0.37 s). Delete 4 MB: 6 ms.
  - Against the 16 GB card of 2026-12-02 (4827 and 10856 kB/s for 4 MB): reading the same, writing about a
    quarter slower. One run of each.
  - The root of the card: `current_state`, `kalibraties`, `patientmetingen`, `snapshots_andere` and the
    `hello.txt` of the test. No `manuals` folder on this card.
- Afterwards the server (server_v8) was flashed back to COM12; its login page answers on the hotspot.
- Not done: the fill test on this card; any check of the server pages with this card.
- The numbers are in `SdCard_SdioAdafruit4682.md`, Measured results.

### Calibration staircases of about 1.5 kg instead of 2.5 kg (2026-12-15)
- Request of the user: the staircase is now about 1500 g high, in steps of about 300 g (it was 2500 g in steps
  of 500 g). Fixed values, not derived from the recording.
- Change: `AC_PWL_STEP_THRESHOLD` in `crt_GridAutoCalib.h` (server_v8) from 200 to 120 g, so again 40% of a step.
  It is the only fixed number that depends on the height: the force difference that starts a new tread (and up to
  which the last zero tread counts). H4, H5 and H6 use 20% of the measured mean step, so 60 g in force for steps
  of 300 g. The 500 raw units of H1 and H6 and the margins of 50 g are unchanged. v7 is not changed.
- The height itself was not checked in this step; that came right after it (next entry).
- The Python side has the same value (`PWL_STEP_THRESHOLD` in `MeasurementViewer.py`, used by
  `AutoCalibReference.py`). The synthetic recordings (`CalibSynth.py`), the self-tests and the disturbances in
  `TmpWindowsWebsiteTest/tests` now use staircases of 1500 g.
- Verified:
  - `run_all.py`: 26 of 26; every disturbance is rejected on the intended rule.
  - Staircases of 1500 g imitated from the 103 accepted real ones (force scaled down, loadcell noise kept):
    101 accepted, against 96 with 200 g. Any threshold from 90 to 160 g gives the same 101.
  - The 162 real staircases of June and August 2026 (about 2.6 kg): 100 accepted instead of 103, with the same
    knots. The three that are lost now give 12 treads (H2): 2026-06-22T13-14-45 sensor 127,
    2026-06-22T13-28-31 sensor 118 and 2026-08-25T12-48-32 sensor 119.
- **Not verified: a real recording with staircases of 1.5 kg.** There is none yet.
- To know: above the top of the staircase the last line is extended. With the knots up to about 1.5 kg only, the
  force at about 2.6 kg came out between -6% and +5% for 80% of the staircases, at worst -23% and +13%.
- Documents: `Kalibratie_druksensoren.md` (its figures stay on the example of June 2026 and the threshold of
  200 g, set in `maak_figuren.py`), `UserManual_onderzoeker.md` appendix D, `sensorgrid_v8.md`. The `.html` and
  `.pdf` exports and the screenshots are not renewed.

### Calibration: staircases outside 1.2 to 1.8 kg are rejected (2026-12-15)
- Request of the user, after the previous entry: a fixed check on the height, so that a loadcell calibrated with a
  wrong weight is noticed. The other checks are relative and cannot see that.
- New check **H7** in `crt_GridAutoCalib.h` (server_v8): the force on the top tread, relative to the zero treads, must
  be 1200 to 1800 g (`AC_STAIR_MIN_HEIGHT`, `AC_STAIR_MAX_HEIGHT`; 1500 g with 20%, limits included). Order of the
  reasons: H3, H7, H5, H4, H6. `AC_TOOL_VERSION` is 3.
- `crt_GridAutoCalibUi.h`: when no staircase is accepted the button is gray and the result panel cannot be opened, so
  the explanation of the gray button now gives the heights found, the limits and what to check.
- Consequence, known to the user: recordings from before this date (about 2.6 kg) can no longer be used to
  recalibrate. Calibrations already made with them keep working.
- The Python side has the same rule (`AutoCalibReference.py`, version 3). `CalibSynth.py` got `--height`.
- Verified:
  - `run_all.py`: 42 of 42. New: synthetic staircases of 1000, 1250, 1750 and 2650 g, the limits themselves, and the
    real recordings both as they are (nothing accepted) and with the forces converted to about 1500 g (accepted).
  - The 103 real staircases that were accepted earlier: none accepted as they are, 102 when converted to 1500 g.
    With a weight entered 10% too high 102 are still accepted (an error that small is not noticed), 25% too high
    26, 30% too low 1, twice too high none, half none.
  - The text of the gray button, in Node.js, for too high, too low, good and no staircase.
- **Not verified:** a real recording with staircases of 1.5 kg, and the page itself was not clicked through.
- Documents: `Kalibratie_druksensoren.md`, `UserManual_onderzoeker.md` appendix D, `sensorgrid_v8.md`.
