# sensorgrid_v7

## Summary
A polling-based sensor grid system consisting of five ESP32-S3 devices communicating wirelessly via ESP-NOW. Unlike sensorgrid_v1 where sensors broadcast freely, in v7 the server controls all communication: it discovers sensors, registers them, and then polls each sensor in round-robin order for data. This eliminates collision risk when using many sensors or large data packets. Compared to v4, this version supports 3 physical sensors (up from 2) and uses a new device assignment: the server and client have moved to ACM3 and ACM2 respectively, and the third sensor connects via a CP210x USB-to-UART bridge on /dev/ttyUSB0.

## System Object Model

![sensorgrid_v7 object model](img/sensorgrid_v7_object_model.svg)

### App List

| App | Device(s) | Responsibility |
|-----|-----------|---------------|
| **sensor_v7** | ACM1 (ID=1), ACM0 (ID=2), USB0 (ID=3) | Reactive: responds to DISCOVER with REGISTER, responds to POLL with DATA containing 128 cached uint16_t measurements (8×16 grid). At startup, probes I2C for MCP23017: if found, reads real pressure sensor grid via 8× ADS1220 ADCs and ADG706 mux; if not, falls back to stub mode with simulated data. Uses double-buffered arrays. Each instance has a unique sensor ID. GPIO40 configured as snapshot button (button to GND; active low, internal pullup, falling edge interrupt; formerly GPIO35, which octal-PSRAM modules wire to the PSRAM): when pressed, the next DATA response includes `snapshotRequested=true`, triggering a remote snapshot on the server's grid view. |
| **server_v7** | ACM3 | Runs a WiFi access point, discovers and registers the sensors via broadcast, polls them in round-robin order via unicast, reassembles multi-packet responses (2 packets per sensor for 128 measurements), caches all measurements per sensor, and serves the web interface: login and user accounts with three roles, a Home page, the Grid View (sensor grids, loadcells, recording and playback, snapshots, calibration, saving and loading on its microSD card), a test page and JSON APIs. Flashes the LED when sensors are missing. |
| **client_v7** | ACM2 | Connects to the server's WiFi AP and runs automated HTTP tests against all web endpoints, reporting PASS/FAIL results via serial log. |

### Communication Protocol

#### Phase 1: Discovery
- **server_v7 -> all sensors**: ESP-NOW broadcast of `DiscoverPacket` every 500ms.
- **sensor_v7 -> server_v7**: ESP-NOW unicast of `RegisterPacket` (sensor ID) in response to DISCOVER.
- Server collects registrations until all expected sensors have registered, then transitions to polling.

#### Phase 2: Polling
- **server_v7 -> sensor_v7**: ESP-NOW unicast of `PollPacket` (target sensor ID) to each registered sensor in round-robin order.
- **sensor_v7 -> server_v7**: ESP-NOW unicast of `DataPacket` (sensor ID + payload) in response to POLL.
- Server waits up to 200ms for each response. On timeout, retries up to 5 times. After 5 failures, marks the sensor unregistered and broadcasts DISCOVER to recover it.

#### Web Interface
- **browser -> server_v7**: a phone or laptop on the server's WiFi AP (`SCOLIOSE`) opens http://192.168.4.1 and logs in. The Grid View polls `/api/allmeasurements` every 100 ms and uses `/api/sd/...` for Opslaan and Laden. See *The web interface*.
- **client_v7 -> server_v7**: automated HTTP tests of the pages and the JSON APIs (`/test`, `/grid`, `/api/sensors`, `/api/measurements/{1..4}`, `/api/allmeasurements`), without a login thanks to the header `X-Sensorgrid-Test`.

### Packet Types

| Packet | Direction | Fields |
|--------|-----------|--------|
| DiscoverPacket | server -> broadcast | messageType |
| RegisterPacket | sensor -> server | messageType, sensorId |
| PollPacket | server -> sensor | messageType, sensorId |
| DataPacket | sensor -> server | messageType, sensorId, packetIndex, totalPackets, payloadSize, payload[245] |

#### DataPacket wire format (ESP-NOW, binary)

With 128 measurements (256 bytes), the DataPacket is split across 2 ESP-NOW frames:

**Packet 1/2:**

| Byte(s) | Field | Example value |
|---------|-------|---------------|
| 0 | messageType | `0x04` (DATA) |
| 1 | sensorId | `1` |
| 2 | packetIndex | `0` |
| 3 | totalPackets | `2` |
| 4 | payloadSize | `245` |
| 5–249 | payload | first 245 bytes of 128 × uint16_t |

**Packet 2/2:**

| Byte(s) | Field | Example value |
|---------|-------|---------------|
| 0 | messageType | `0x04` (DATA) |
| 1 | sensorId | `1` |
| 2 | packetIndex | `1` |
| 3 | totalPackets | `2` |
| 4 | payloadSize | `17` |
| 5–21 | payload | remaining 17 bytes |

The maximum payload per packet is 245 bytes (ESP-NOW's 250-byte frame limit minus the 5-byte header).

#### JSON API responses

**`GET /api/sensors`** — Summary with only `measurements[0]` exposed as `"value"`:

```json
{
  "now": 171056,
  "sensors": [
    {"id": 1, "seen": true,  "value": 258, "age_ms": 12},
    {"id": 2, "seen": true,  "value": 480, "age_ms": 25},
    {"id": 3, "seen": false, "value": 0,   "age_ms": 4294967295},
    ...
  ]
}
```

**`GET /api/measurements/1`** — Full measurement array for sensor 1:

```json
{
  "id": 1,
  "count": 128,
  "values": [258, 259, 260, 261, ...]
}
```

**`GET /api/allmeasurements`** — All sensors' measurements in one response (used by the grid view page for faster updates):

```json
{
  "sensors": [
    {"id": 1, "ageMs": 85, "count": 128, "values": [258, 259, ...], "hasLoadcell": true, "loadcellRaw": 97654, "snapshotRequested": false},
    {"id": 2, "ageMs": 140, "count": 128, "values": [480, 481, ...], "hasLoadcell": false, "loadcellRaw": 0, "snapshotRequested": false},
    {"id": 3, "ageMs": -1, "count": 0, "values": [], "hasLoadcell": false, "loadcellRaw": 0, "snapshotRequested": false},
    {"id": 4, "ageMs": -1, "count": 0, "values": [], "hasLoadcell": false, "loadcellRaw": 0, "snapshotRequested": false}
  ]
}
```

`ageMs` is the time in ms since the last measurement of that sensor arrived, or -1 if it never sent one. The values of a sensor that stopped responding stay in the response (with a growing `ageMs`); the sensor status bar of the Grid page uses `ageMs` to tell live sensors from stale ones. `hasLoadcell` is what the sensor reported in its last measurement: whether it detected an HX711 at boot.

### Recovery Behavior

When a sensor stops responding to POLL:
1. Server retries the POLL up to 5 times (200ms timeout each).
2. After 5 failures, the sensor is marked unregistered and removed from the poll cycle.
3. Between poll cycles, the server broadcasts DISCOVER to re-discover missing sensors.
4. When the sensor reboots, it responds to DISCOVER with REGISTER, re-joining the poll cycle.
5. The onboard LED flashes red at ~1Hz whenever any expected sensor is missing.

## Setup and Usage Guide

### Prerequisites
- Five ESP32-S3 devices connected via USB
- ESP-IDF 5.4.3 with the Arduino component installed
- Four devices appear as `/dev/ttyACM0` through `/dev/ttyACM3` (native USB JTAG/serial)
- One device appears as `/dev/ttyUSB0` (CP210x USB-to-UART bridge)

### Device assignments

| Port | USB Device | Role |
|------|-----------|------|
| /dev/ttyACM3 | Espressif USB JTAG (Dev 006) | server_v7 |
| /dev/ttyACM2 | Espressif USB JTAG (Dev 005) | client_v7 |
| /dev/ttyACM1 | Espressif USB JTAG (Dev 004) | sensor_v7 (ID=1) |
| /dev/ttyACM0 | Espressif USB JTAG (Dev 003) | sensor_v7 (ID=2) |
| /dev/ttyUSB0 | CP210x UART Bridge (Dev 002) | sensor_v7 (ID=3) |

### Step 1: Build and flash the server

In `main/main.cpp`, uncomment the server include and make sure the others are commented out:
```cpp
#include <server_v7.ino>
//#include <sensor_v7.ino>
//#include <client_v7.ino>
```
Build and flash to ACM3:
```
idf.py build && idf.py -p /dev/ttyACM3 flash
```

### Step 2: Build and flash sensor 1

In `main/main.cpp`, switch to the sensor include:
```cpp
//#include <server_v7.ino>
#include <sensor_v7.ino>
//#include <client_v7.ino>
```
In `apps/sensorgrid_v7/sensor_v7/src/sensor_v7_ino.h`, set the sensor ID:
```cpp
static const uint8_t SENSOR_ID = 1;
```
Build and flash to ACM1:
```
idf.py build && idf.py -p /dev/ttyACM1 flash
```

### Step 3: Build and flash sensor 2

Change the sensor ID in `sensor_v7_ino.h`:
```cpp
static const uint8_t SENSOR_ID = 2;
```
Rebuild and flash to ACM0:
```
idf.py build && idf.py -p /dev/ttyACM0 flash
```

### Step 4: Build and flash sensor 3

Change the sensor ID in `sensor_v7_ino.h`:
```cpp
static const uint8_t SENSOR_ID = 3;
```
Rebuild and flash to USB0:
```
idf.py build && idf.py -p /dev/ttyUSB0 flash
```

### Step 5: Build and flash the test client (optional)

In `main/main.cpp`, switch to the client include:
```cpp
//#include <server_v7.ino>
//#include <sensor_v7.ino>
#include <client_v7.ino>
```
Build and flash to ACM2:
```
idf.py build && idf.py -p /dev/ttyACM2 flash
```
The client runs its tests automatically on boot and logs PASS/FAIL results to serial. View them with:
```
idf.py -p /dev/ttyACM2 monitor
```

### Step 5: View the dashboard

1. On your phone or laptop, connect to the WiFi network:
   - **SSID**: `SCOLIOSE`
   - **Password**: `scoliose`
2. Open a browser and go to: **http://192.168.4.1**

### The web interface

The server serves every page itself (WiFi `SCOLIOSE`, http://192.168.4.1). Each page, stylesheet and script is a raw string literal in a `crt_*.h` header in `server_v7/src` (see *Served files* at the end of this section).

#### Pages

| URL | Page | Access |
|---|---|---|
| `/login` | Inloggen, and the forced password change after a first login or a reset | open; a logged-in user goes on to their landing page |
| `/` | Home | login |
| `/grid` | Grid View; for a Gebruiker with `?mode=meten\|bekijken\|snapshots` | login |
| `/account` | Mijn account | login |
| `/account_aanmaken`, `/accounts_beheren` | Account aanmaken, Accounts beheren | Admin, Onderzoeker |
| `/test` | Sensormetingen (the former home page) | open, not linked anywhere |

Without a login, `/` and `/grid` redirect to `/login`. The measurement APIs (`/api/sensors`, `/api/measurements/{1..4}`, `/api/allmeasurements`) are open; the SD card API (`/api/sd/...`) and the account API (`/api/me`, `/api/accounts`, ...) need a login, apart from `/api/login` and `/api/forgot`. The test client client_v7 sends the header `X-Sensorgrid-Test` (see `sensorgrid_common/crt_SensorGridHttp.h`), which lets it fetch `/` and `/grid` without logging in; its dashboard tests fetch `/test`.

#### Roles and navigation

| | Admin | Onderzoeker | Gebruiker |
|---|---|---|---|
| After login | Grid View | Grid View | Home |
| Navigation bar | Home, Grid View | Home, Grid View | Home, Patient Meten, Meting Bekijken, Snapshots Bekijken |
| User menu (top right) | Mijn Account, Account aanmaken, Accounts beheren, Uitloggen | same as Admin | Mijn Account, Uitloggen |
| Grid View | everything, including the Admin-only calibration tools | everything except the Admin-only tools | one of three user modes (see *Grid View*) |

- The navigation bar is drawn by `navRender` in `account.js`. The link of the current page is white and does nothing when clicked, because a reload would lose unsaved data.
- Before login (on the login page) the bar shows Home and Grid View; both lead back to the login page.

#### Login and user accounts

- **Accounts**: at most 20, stored in NVS (namespace `accounts`) as salted PBKDF2-SHA256 hashes. Usernames are 5-15 characters, passwords 5-20; both only `a-z 0-9 _ ! . ?`.
- **Roles**: Admin > Onderzoeker > Gebruiker. Admin and Onderzoeker create accounts of their own or a lower role, and delete accounts or reset passwords of a lower role.
- **Root admin** `admin`: always present and cannot be deleted. It is the only account that may delete or reset other Admins. Its factory password is `geheim`; at the first login a new password must be chosen, which is stored in flash.
- **Root admin reset**: restart the device, then within 10 seconds hold the **BOOT** button for 2 seconds. The LED turns blue briefly and `geheim` applies again (with a forced change at the next login). Holding BOOT *while* the chip comes out of reset does not work: that starts the ROM download mode.
- **Sessions**: a random token in the cookie `sgsess`, valid for 3 hours, kept in RAM (at most 16). After a restart of the ESP32 everybody logs in again. A failed login blocks new attempts for 1 second.
- **Mijn account**: change your own password, or delete your own account (with your password; not for the root admin).
- **Wachtwoord vergeten** (login page) shows whom to ask for a password reset, based on the role of the entered username.

#### Home page (`/`)

- **Admin / Onderzoeker**: "U bent ingelogd als admin." (or onderzoeker) and a button **Open Grid View**.
- **Gebruiker**: "Wat wilt u doen?" with the buttons **Patient Meten**, **Meting Bekijken** and **Snapshots bekijken**. Each opens the Grid View in that user mode (`/grid?mode=meten|bekijken|snapshots`, the same as the matching navigation links).

#### Test page (`/test`)

The page titled **Sensormetingen** shows a horizontal bar per sensor for up to 8 sensors (two columns: 1-4 and 5-8), with the first measurement of each sensor (0-65535, yellow to red) and its value. It polls `/api/sensors` every 200 ms. A sensor silent for more than 5 s gets a blue border; one that never reported, or was silent for more than 60 s, shows a striped bar with `?`. **Download** saves the current values as `sensors.csv`; the status text shows the last update or an error.

#### Grid View page (`/grid`)

**Layout, top to bottom** (which parts are visible depends on the role and the user mode, see the table below):

1. **Controls**: the fieldsets **Sensor Value**, **Kleurnormalisatie** and **Display**, the Admin fields **Stats Filter** and **Value Filter**, and **Upload Meta** / **Download Meta**.
2. **Record & Play panel** (grey border), with an **Info** button on a second row. While a recording plays: a frame slider and the **recording chart** below the panel.
3. **Herkalibreer result panel** (teal), after a recalibration.
4. **Snapshot panel** (purple border).
5. **Sensor status bar** (orange; Gebruiker in Patient Meten only).
6. **Sensor widgets** 1-4 side by side: circle grid (or 3D surface), histogram, sum/max, running plot, loadcell.
7. **Selected sensor panel** (green border) and **selected circle panel** (red border), when a sensor or circle is selected.
8. Status line "Laatste update: <time>".

**What each role sees.** A Gebruiker always works in one of three user modes: **Patient Meten** (record and save), **Meting Bekijken** (load and view a recording) and **Snapshots Bekijken** (load and view a snapshot series).

| Element | Admin | Onderzoeker | Patient Meten | Meting Bekijken | Snapshots Bekijken |
|---|---|---|---|---|---|
| Live sensor data | ✓ | ✓ | ✓ | – | – |
| Sensor Value | Raw, Norm SumCap, Norm IndivCap, Norm AutoCal | Raw, Norm AutoCal | – | – (fixed: Norm AutoCal) | – (fixed: Norm AutoCal) |
| Kleurnormalisatie | ✓ | ✓ | – | – (fixed: MaxFixed) | – (fixed: MaxFixed) |
| Display (Grays / Colors) | ✓ | ✓ | – | ✓ | ✓ |
| Stats Filter, Value Filter | ✓ | – (0.9 / 0.5) | – | – | – |
| Upload Meta, Download Meta | ✓ | ✓ | ✓ | – | – |
| Record, Pause, Stop | ✓ | ✓ | ✓ | – | – |
| Play, Pause (playback) | ✓ | ✓ | – | ✓ | – |
| Recording: Download, Upload (pc) | ✓ | ✓ | – | – | – |
| Recording: Opslaan (SD card) | ✓ | ✓ | ✓ | – | – |
| Recording: Laden (SD card) | ✓ | ✓ | – | ✓ | – |
| Herkalibreer druksensoren | ✓ | ✓ | – | – | – |
| Snapshot, Clear Snapshots | ✓ | ✓ | ✓ | ✓ | – |
| Snapshots: Download, Upload (pc) | ✓ | ✓ | – | – | – |
| Snapshots: Opslaan (SD card) | ✓ | ✓ | ✓ | ✓ | – |
| Snapshots: Laden (SD card) | ✓ | ✓ | – | – | ✓ |
| Snapshot Replay, Stop Snapshot Replay | ✓ | ✓ | – | – | – (replay starts by itself after Laden) |
| Step Back / Forward, Goto First / Last | ✓ | ✓ | – | – | ✓ |
| Sensor status bar | – | – | ✓ | – | – |
| Sensor widgets | ✓ | ✓ | – | ✓ | ✓ |
| Loadcell Tare, Known weight, Calibrate, ? | ✓ | ✓ | – | – (weight only) | – (weight only) |
| Remove Offset, Enable Sensor | ✓ | ✓ | – | – | – |
| kalibratie_check | ✓ | ✓ | – | ✓ | ✓ |
| Capture Sum, SumCap fields, Reset Indiv Caps | ✓ | – | – | – | – |
| Circle panel: Capture Indiv 1-3 | ✓ | – | – | – | – |
| Circle panel: Auto-PWL line | ✓ | ✓ | – | – | – |
| Status line "Laatste update" | ✓ | ✓ | ✓ | – | – |

Implementation: Admin-only elements have the class `admin-only` (hidden unless `body.is-admin`). A Gebruiker's mode is the body class `um-<mode>` (`applyUserMode`), and elements carry `hide-meten`, `hide-bekijken`, `hide-snapshots` and `hide-gebruiker` (hidden in every mode) (`grid.css`). Remove Offset is also hidden under Norm AutoCal, which ignores the offset.

**User modes (Gebruiker):**
- The mode comes from `?mode=`, or else from the last choice (localStorage `sgUserMode`). Without any choice the Gebruiker is sent back to Home. The page title (heading and browser tab) is the mode: Patient Meten, Meting Bekijken or Snapshots Bekijken.
- **Patient Meten**: Record, Stop, then the Opslaan dialog follows at once. Snapshots are saved with their own Opslaan. The sensor widgets are hidden; the sensor status bar shows whether every sensor and loadcell delivers data.
- **Meting Bekijken**: Laden a recording from the SD card (it starts playing at once), view it, take snapshots of it and save those. The Snapshot button is grayed until a recording is loaded ("Laad eerst een recording."). A circle can still be clicked to select it for the recording chart.
- **Snapshots Bekijken**: Laden a snapshot series from the SD card. The replay starts at once, with the Step/Goto buttons and (from 4 snapshots) a slider.
- In Meting Bekijken and Snapshots Bekijken the page never fetches live data, so the sensors only show what was loaded. All sensors are enabled, Sensor Value is Norm AutoCal (without calibration data the circles show 0), Kleurnormalisatie is MaxFixed, and in Meting Bekijken single y-axis is on. This is not stored in the cookies, and it is enforced again after the meta of a loaded file is applied (`enforceUserMode`).

**Live data:** while nothing is played or replayed, the page fetches `/api/allmeasurements` every 100 ms (a `setTimeout` loop that accounts for the response time), but only once the role is known, and never in Meting Bekijken or Snapshots Bekijken. When a sensor reports `snapshotRequested` (its physical snapshot button), the page takes a snapshot as if **Snapshot** was clicked.

##### Display controls

The three fieldsets apply to all four sensors. Hovering 1.5 s over a radio button or a fieldset title shows a short explanation (`data-tip`).

**Sensor Value**, what a circle shows:
- **Raw**: the raw value (0..65535) minus the offset, if one was set with Remove Offset.
- **Norm SumCap** (Admin): grams through the per-sensor sum calibration: `calibrateSumGrams / (maxSumCaptured - avResidualNoiseSum) * (value - offset)`.
- **Norm IndivCap** (Admin): grams through the manual per-circle calibration (up to 3 capture points, piecewise linear).
- **Norm AutoCal**: grams from the auto-calibration knots of each circle (*Herkalibreer druksensoren*), applied to the absolute raw value without offset. Circles without knots show 0. As long as no circle has knots, choosing it shows a popup that a calibration or an upload is needed first, and the previous mode stays.

A SumCap or IndivCap mode from a cookie or an uploaded meta falls back to Raw for other roles than Admin. The recording chart uses the same conversion (`displayValueForCircle` in `gridcircle.js`).

**Kleurnormalisatie**, which value range spans the full scale:
- **Normalised**: each sensor's min..max of the current frame.
- **MaxFixed**: 0 up to a fixed maximum, set with the slider or the field (both grayed under Normalised). There are two maxima: in raw units (1..65535, default 65535) while Sensor Value is Raw, and in grams (1..3500, default 3500) for the gram modes.

**Display**: **Grays** (mid-gray to white) or **Colors** (gray, blue, green, yellow to red).

**Stats Filter** (default 0.9) and **Value Filter** (default 0.5) are EMA factors: Stats Filter for sum, max and the loadcell weight, Value Filter for the circle values, the snapshot values and the recording chart. Only an Admin can change them; the page uses the defaults for other roles.

##### Sensor widgets

Each widget shows one sensor (module):
- **Circle grid**: the 128 values in rows of 8, with every second row shifted half a cell (hex packing). Each circle shows its value, gray or coloured according to the controls. A sensor without data shows "No data"; a disabled sensor shows "Disabled". **3D Surface** switches to a WebGL surface of the same values.
- Circle borders: blue = selected; black = the circle has auto-calibration knots or 3 manual captures.
- **Histogram** of the displayed values: 50 bins over 0..65535.
- **sum** and **max** of the displayed values, smoothed with the Stats Filter.
- **Running plot**: the three highest values of the last 20 polls.
- **Loadcell** (only when the sensor reports one): the weight in grams, smoothed with the Stats Filter. **Tare** sets the zero point, and **Calibrate** sets the scale from the **Known weight (g)**. Both use the median of the last second, so a disturbance at the moment of the click does not end up in the calibration. **?** explains the steps: live data only, unloaded and stable, Tare, known weight on and filled in, wait, Calibrate, check at 0 g. It also says when Tare alone is enough, and that the loadcell must be calibrated before a calibration recording for Herkalibreer druksensoren.
- On the sensor side, DOUT (GPIO8) of the HX711 has a pull-up, so without an HX711 the loadcell is reported as absent instead of producing junk readings.

##### Selected sensor and circle panels

Clicking a sensor widget selects it (green border) and opens the **selected sensor panel**. Clicking the panel or the widget again deselects it.
- **Remove Offset**: takes the current values as the baseline, so the circles show the difference. It also measures the remaining noise for 1 s (`avResidualNoiseSum`).
- **Capture Sum** (Admin, Raw only): stores the sum of the displayed values as `maxSumCaptured`. Next to it are **avResidualNoiseSum** (read-only) and **Calibrate Sum Grams**, the inputs of Norm SumCap.
- **Reset Indiv Caps** (Admin): clears the manual captures of all circles of this sensor.
- **kalibratie_check**: while held, the circles of this sensor show their calibration version byte in colour: black = never calibrated, green = current, orange = missed 1 round, red = missed 2 or more.
- **Enable Sensor**: when unchecked, the sensor is treated as offline: "Disabled", no display updates and no loadcell, and recordings store empty data for it.

Clicking a circle selects it (blue border) and opens the **selected circle panel** (red border):
- **Capture Indiv 1-3** (Admin, Raw only): three rows, each with the captured value, its grams and a **Calibrate Grams Indiv** input. These are the points of Norm IndivCap.
- **Auto-PWL line**: the auto-calibration knots (raw→gram) and the version of this circle. Without knots it says so; for an Admin with the reason from the last run.

##### Sensor status bar (Patient Meten)

An orange bar directly below the snapshot panel, only for a Gebruiker in Patient Meten (`gridstatus.js`). It has the labels Sensor 1..4, each with a circle (the sensor grid) and to its right a square (its loadcell). Green (dark green border, light green fill) means it sends measurements; red (dark red border, light red fill) means it does not.
- The circle is green when the last measurement of that sensor is at most 3 s old (`ageMs` of `/api/allmeasurements`). A sensor that does not respond holds up the poll cycle at most ~1.2 s.
- The square is green when the circle is green and the sensor reports `hasLoadcell`. The sensor only checks this at boot, so a loadcell unplugged later stays green until the sensor restarts.
- When the page gets no answer from the server for more than 3 s (server gone, or busy with the SD card), everything turns red.
- A tooltip on each mark says the same in words. The round **?** button at the right explains the colours.

##### Record & Play panel

- **Record** (turns red): each live frame is added to the recording as `{id, count, values, hasLoadcell, loadcellRaw}` per sensor. A disabled sensor is stored as empty data. A new Record discards the previous recording and its Info.
- **Pause** (orange): pauses and resumes recording without losing frames.
- **Stop**: ends the recording and enables Play. Then the dialog for saving follows (see *Saving and loading*): for Admin and Onderzoeker the Download dialog ("Recording downloaden"), for a Gebruiker the Opslaan dialog ("Recording opslaan"), unless it was already downloaded or saved while paused.
- **Play** (turns green) replays the frames at the 100 ms rate and loops. Press it again to return to live data. **Pause** next to it pauses the playback. On Play, if no sensor is selected, the first enabled sensor with data is selected, and then circle 0, so the recording chart appears at once. While playing, a slider shows and sets the position.
- **Download** / **Upload** (pc) and **Opslaan** / **Laden** (SD card): see *Saving and loading*. Download and Opslaan are enabled when there are frames and recording is paused or stopped. A loaded recording starts playing at once.
- **Herkalibreer druksensoren**: see below.
- **Info label**: the state and frame count ("Recording: 47 frames", "Playing: 12/47"). After a recalibration it adds "· kalibratie-opname (<date>)".
- **Info** (second row): appears once the recording has a kind, patient-ID and note (after a download or save, or from a loaded file), and shows them.

**Recording chart** (while playing or paused, with a circle selected): a canvas below the panel.
- **Left part (overview):** the whole recording of the selected circle (blue) and the loadcell of that sensor (green, in grams, on its own right axis), both smoothed with the Value Filter like the circles. A white and a yellow dot mark the current frame.
- **Right part:** a zoom around the current frame. **Zoom** sets the factor (10x..1000x).
- **Navigation:** clicking or dragging in the overview, or clicking in the zoom part, jumps to that frame; a playing recording pauses first.
- **Values:** `sensor_val=` and `loadcell_val=` next to the buttons show the values at the current frame.
- **single y-axis** (not under Raw): puts both curves on one gram axis. Its range covers all circles and the loadcell of the sensor over the whole recording, so the axis does not jump when another circle is chosen.
- **y-clip:** with single y-axis, these fields limit the axis to a range; values outside are drawn on the edge.

Zoom, single y-axis and y-clip are kept in cookies.

**Recording capacity:** a frame of 4 × 128 values takes roughly 10-15 KB of browser memory, so at 10 frames/s a recording of 55-80+ minutes fits comfortably in a modern browser.

##### Herkalibreer druksensoren (automatic calibration)

This calibrates every pressure circle against the loadcell, from a **calibration recording**. To make one, the 3D printer presses a staircase of 11 treads on the sensor, and the loadcell must be calibrated before recording (Tare, weight on, Calibrate). The computation (`gridautocalib.js`, no DOM) mirrors the Python reference `AnalyseTools/AutoCalibReference.py`, so both give the same knots.

- **When the button is enabled:** a recording is loaded or finished and is not being recorded, and a preview analysis found at least one sensor with a valid staircase. The preview runs once after loading or Stop. Without a staircase the tooltip says "Geen kalibratie-trap (11 treden) gevonden in deze opname". During playback the button works too: it pauses the playback first.
- **Result:** every circle that passes the checks gets new knots (raw→gram, `pwl`) and the new global version number; the other circles keep theirs. If no circle passes, nothing changes.
- **After a successful run:** the calibration date is set, and the recording is tagged as a calibration recording (in its meta, so a download or save carries the new calibration). The recording then counts as new content for the "already downloaded" check.
- **Result panel** (teal): the version and date, per module the number of circles ok / overgeslagen / niet belast, a **Details** table with the reason or the knots per circle, and **Sluiten**.
- **Version bytes:** each circle has a byte 0..255 (0 = never calibrated); the global version is the highest. At 255 all bytes are reduced by 128 first. kalibratie_check shows how many rounds a circle missed.
- **Use:** the knots are what Norm AutoCal shows, and they travel with every meta, recording and snapshot file.

##### Snapshot panel

**Snapshot** stores the current values of all enabled sensors as one frame. These are the EMA-filtered raw values (`emaRawValues`, Value Filter), so a snapshot shows what was on screen. It works on live data and on a playing recording.

The loadcell is stored as `loadcellRaw`, the raw value that belongs to the filtered gram shown at that moment. On replay the gram follows from the tare and scale in the meta, so a replay shows the same gram. Older files still hold a `loadcellGram`, which is shown as it is.

- **Clear Snapshots** discards the series and leaves replay.
- **Download** / **Upload** (pc) and **Opslaan** / **Laden** (SD card): see *Saving and loading*. They are enabled when there is at least one snapshot.
- **Snapshot Replay** shows the snapshots one at a time, with **Step Back**, **Step Forward**, **Goto First**, **Goto Last**, an index display and, from 4 snapshots, a slider. **Stop Snapshot Replay** returns to live data or to the playing recording.
- **Snapshots: <n>** shows the count. **Snapshots Info** shows the patient-ID (or "Geen patient-meting") and the note, once known.

##### Saving and loading: dialogs and files

**Files.** A recording or snapshot file is a JSON array of frames followed by one `{"__meta__": {...}}` element:
- `version: 2`;
- `global`: display settings, filters, chart settings, calibration date and version;
- `sensors`: per sensor the enabled flag, offsets, SumCap / IndivCap data, auto-calibration knots, versions and log, and the loadcell tare, scale and known weight;
- `fileType`: `'recording'` or `'snapshots'`;
- `measurement`: `{type: 'patient' | 'calibration' | 'other', patientId, note}`;
- for a calibration recording, `recording: {kind: 'calibration', calibratedAt, tool, version}`.

Loading a file applies its meta to the page, including the calibration (see *Page settings*).

**File names.** `<datetime>` is the local time `YYYY-MM-DDTHH-MM-SS`.

| Content | Name |
|---|---|
| Patient recording | `recording_<patient-ID>_<datetime>[_org].json` |
| Calibration recording | `recording_kalibratie_<datetime>[_org].json` |
| Patient snapshots | `snapshots_<patient-ID>_<datetime>[_org].json` |
| Other snapshots | `snapshots_andere_<datetime>[_org].json` |
| Page meta (Download Meta) | `gridmeta_<datetime>.json` |

- `_org` (original) marks the first download of fresh content (after Record, or a fresh snapshot series). Later downloads of the same content, and downloads of loaded content, have no `_org`.
- On the SD card every file has `_org`.

**The kind question.** Download, Opslaan and the dialog after Stop first ask what it is:
- Recording: "Wat voor recording is dit?" with **Het is een patient meting**, **Het is een kalibratiemeting** (met de 3D printer) and **Afbreken**.
- Snapshots: "Is dit een patient-meting?" with **Ja**, **Nee** and **Afbreken**.

Then the dialog "Recording downloaden" / "Recording opslaan" (or "Snapshots ...") follows. For a patient it has the paste field **Naam plus patientID**; it always has an optional multi-line note. **Downloaden** / **Opslaan** stays disabled until a valid name + patient-ID has been pasted, and hovering explains why. Escape closes any dialog, like Afbreken. The kind, patient-ID and note go into the file's meta (`measurement`); Download Meta leaves them out and Upload Meta ignores them.

**Paste field "Naam plus patientID"** (`gridsd.js`). The patient-ID is never typed.
- **Pasting:** the field only reacts to pasting two adjacent Excel cells of one row at once, name left and patient-ID right (Excel copies them as `name<TAB>ID`). Typing, cutting and dropping are blocked. **Naam:** and **PatientID:** appear below the field.
- **Refused, with a red message:**
  - not exactly two non-empty cells of one row;
  - an ID other than lowercase letters and digits, optionally after the test prefix `zzz-`. Uppercase is refused, not converted. The prefix uses `-` rather than `_`, so `_` only ever separates the fields of a file name;
  - the reserved IDs `kalibratie` and `andere`.
- **Privacy:** the name is only there to check by eye. It is not stored in the meta, the file name, cookies or localStorage, it is not sent to the server, and it disappears when the dialog closes.
- **? (help):** explains the paste, that the name is not stored, that patient-IDs must not hint at the patient's name (privacy), and the tip to let Excel mark duplicate IDs (Voorwaardelijke opmaak > Dubbele waarden). The page cannot see two patients with the same ID.
- **Test check (Admin and Onderzoeker):** a valid ID without `zzz-` gives the question "Is dit een echte patient of een test?" with **het is een echte patient** and **het betreft een test**. The latter shows "In dat geval had de patient-id moeten beginnen met de prefix 'zzz-'" and clears the field; Escape on the question clears it too. A Gebruiker may paste a `zzz-` ID without any question.
- **ID already known:** when the series already has a patient-ID (from an earlier download or save, or from the loaded file), the dialog takes it over ("PatientID: <id> (overgenomen)") without a paste field. For the SD card this only happens if the ID has the current format; an older ID (e.g. `P-12`) asks for a paste, with an explanation.

**Download again.** Downloading content that was already downloaded first asks "U heeft deze recording al eens (ooit) gedownload, weet u het zeker?" (**Ja, downloaden** / **Nee, afbreken**). Ja leads to the dialog of the previous kind, prefilled.
- Uploaded content counts as already downloaded. Loaded content (Upload or Laden) keeps the file's name when downloaded, without `_org` or a browser " (1)".
- New frames (resume after Pause), a new snapshot and a successful recalibration make it new content again.

**Upload checks.** Recording and snapshot files carry `fileType`, so an Upload or Laden first checks the kind:
- **Wrong kind:** refused with "Dit is geen recording" or "Dit is geen snapshot-serie", and the message names the right button (the other Upload, or Upload Meta). Unreadable files are reported as "geen recording, snapshot-serie of meta-bestand". Nothing is loaded or removed.
- **Older files without `fileType`:** a meta with a `recording` block counts as a recording. A meta without it loads directly as snapshots; as a recording it first asks "Is dit een recording?". Files without any meta (before July 2026) are accepted by both.

**A recording and a snapshot series exclude each other.** Loading a recording removes the current snapshots, and the other way round.
- If the other one exists, Upload and Laden first ask "Weet u het zeker?". When it is not saved yet, the question adds "Die is nog niet gedownload." (for a Gebruiker: "Die is nog niet opgeslagen.").
- The other one is only removed once the load succeeds, so cancelling leaves it in place.

##### SD card (Opslaan / Laden)

The server stores recordings and snapshots on its microSD card (`crt_SdStore.h`). A Gebruiker therefore never handles files on a pc, and files cannot end up in the wrong patient folder there.

**Folder structure** (created at mount; a patient folder at its first save):

```
/sdcard
├── current_state/              reserved, not used yet
├── kalibraties/
│   └── recording_kalibratie_2026-11-09T10-15-00_org.json
├── patientmetingen/
│   ├── ab123cd/
│   │   ├── recording_ab123cd_2026-11-09T10-20-00_org.json
│   │   └── snapshots_ab123cd_2026-11-09T10-25-00_org.json
│   └── zzz-7/                  a test patient
│       └── recording_zzz-7_2026-11-09T10-40-00_org.json
└── snapshots_andere/
    └── snapshots_andere_2026-11-09T11-00-00_org.json
```

- `kalibraties/` holds calibration recordings only, and `snapshots_andere/` holds snapshot series that are no patient measurement (answered **Nee**). A recording is always a patient measurement or a calibration, so there is no folder for other recordings.
- The server accepts only these folders and names: `<recording|snapshots>_<ID|kalibratie|andere>_<datetime>_org.json`, with IDs as in the paste field.
- `<datetime>` is the time of saving. If the content came from a file whose name already has one (an upload or an SD file), that one is kept, so the same measurement keeps the same name.
- **No overwriting:** a file is written once and never replaced. Saving a name that already exists is refused ("Dit bestand staat al op de SD-kaart; opnieuw opslaan wordt niet ondersteund."). Content that was saved to or loaded from the card answers Opslaan at once with "Deze recording staat al op de SD-kaart (<name>)"; new frames or a new snapshot make it new content again.

**Opslaan**: the kind question and the dialog as above, then the file goes to the server (`POST /api/sd/save`, multipart).
- The server streams it to `<name>.tmp` and renames it when complete, so a power cut never leaves a half file under the real name.
- Success shows "opgeslagen op de SD-kaart" under the button. A failure shows "Opslaan mislukt" with the reason (no card, name exists, card full).

**Laden**:
- A Gebruiker pastes name + patient-ID, and the list of that patient's recordings (or snapshots) appears below, newest first, with date-time and size.
- Admin and Onderzoeker first choose: a patient measurement, a calibration recording (record panel) or another snapshot series (snapshot panel).
- Clicking a file loads it like an upload.

**API** (every call needs a login):

| Call | Result |
|---|---|
| `GET /api/sd/status` | `{"ok":true,"mounted":bool}` |
| `GET /api/sd/list?dir=<folder>` | `{"ok":true,"files":[{"name","size"}]}`; a patient without files gives an empty list |
| `GET /api/sd/file?path=<folder>/<name>` | the file |
| `POST /api/sd/save?path=<folder>/<name>` | multipart upload; `{"ok":true}` or `{"ok":false,"error"}` with 400/401/409/500/503 |

A Gebruiker can only list and read `patientmetingen`. Download and Upload to and from the pc never touch the server; for a Gebruiker they are only hidden.

**Hardware and configuration:**
- The SPI driver is `SdCard` from `apps/hello_simcard/src/crt_SdCard.h`, with the wiring tested there: CS GPIO10, MOSI GPIO11, SCLK GPIO12, MISO GPIO13 (SPI2 IO_MUX pins), module fed from 5V, 20 MHz (see `hello_simcard.md`). A later switch to an SDMMC breakout (e.g. Adafruit 4682) only changes how `SdCard` mounts; `SdStore` works with ordinary file paths under `/sdcard`.
- Measured with hello_simcard: about 660 kB/s writing and 680 kB/s reading, so a 5 MB recording takes about 8 s. During a save or load the server does not poll the sensors, so a long save can turn the sensor status bar red for a moment.
- A missing card is not fatal: the API answers "Geen SD-kaart gevonden." (503), and the server looks for a card again on later requests (at most every 5 s).
- `sdkconfig.server`: long file names (`CONFIG_FATFS_LFN_HEAP`, `MAX_LFN=255`), and a main task stack of 8192 bytes (`CONFIG_ESP_MAIN_TASK_STACK_SIZE`). The default 3584 overflowed while mounting the card, because `setup()`, `loop()` and the web handlers run on that task.

**Backup:** the card is the only copy of what a Gebruiker saves. An Admin or Onderzoeker should copy it regularly (Laden + Download, or the card itself in a card reader).

##### Page settings and meta

The settings and calibrations of the Grid View live **in the browser**, per pc and per browser:

| What | Where |
|---|---|
| Sensor Value, Kleurnormalisatie and both maxima, Display, Stats/Value Filter, Enable Sensor, SumCap data (`maxSumCaptured`, `avResidualNoiseSum`, Calibrate Sum Grams), loadcell tare/scale/known weight, chart zoom, single y-axis and y-clip | cookies `gv*` and `lc*` (365 days) |
| Manual circle calibration (IndivCaps) and the auto-calibration (knots, version bytes and log per sensor; calibration date and global version) | localStorage `gvIndivCaps<id>`, `gvPwl<id>`, `gvCalVer<id>`, `gvCalLog<id>`, `gvCalibDate`, `gvCalibVersion` |
| Last user mode of a Gebruiker | localStorage `sgUserMode` |
| Offsets of Remove Offset | page memory only |

- **Download Meta** saves all of this except the user mode (meta version 2, plus the offsets) as `gridmeta_<datetime>.json`. **Upload Meta** applies such a file and stores it in the cookies and localStorage.
- Every recording and snapshot file carries the same meta. Loading one therefore also replaces the calibration in this browser.
- `current_state/` on the SD card is reserved for a later central store of these settings.

**Leaving the page.**
- A link in the navigation bar (or the user menu) asks first, with **Ja** / **Nee, afbreken**, when there is data that has been neither downloaded nor saved on the SD card (saved with Opslaan, or loaded from the card):
  - For Admin, Onderzoeker and Patient Meten: "U heeft uw laatste recording / snapshots / recording en snapshots nog niet opgeslagen. Weet u zeker dat u de pagina wilt verlaten?".
  - In Meting Bekijken, only for snapshots: "U heeft nog niet-opgeslagen snapshots. ...".
- Refreshing or closing the tab then gives the browser's own question.

##### Served files

The Grid View is one HTML page with a stylesheet and separate scripts (kept apart because of the page size limit, see *Known limitations*):

| URL | Header | Contents |
|---|---|---|
| `/grid` | `crt_GridHtml.h` | HTML and the core script: state, polling, selection, display modes, meta, user modes, leave check |
| `/grid.css` | `crt_GridCss.h` | styles |
| `/gridcircle.js` | `crt_GridCircle.h` | circle grid, colours, value per Sensor Value mode |
| `/gridhistogram.js` | `crt_GridHistogram.h` | histogram, sum/max, filters |
| `/gridplot.js` | `crt_GridPlot.h` | running plot |
| `/grid3d.js` | `crt_Grid3D.h` | WebGL 3D surface |
| `/gridloadcell.js` | `crt_GridLoadcell.h` | loadcell weight, Tare, Calibrate, ? |
| `/gridrecplay.js` | `crt_GridRecPlay.h` | Record & Play |
| `/gridrecchart.js` | `crt_GridRecChart.h` | recording chart |
| `/gridsnapshot.js` | `crt_GridSnapshot.h` | snapshots |
| `/gridmeasinfo.js` | `crt_GridMeasInfo.h` | dialogs: kind, download, Info, upload checks, file names |
| `/gridsd.js` | `crt_GridSd.h` | Opslaan / Laden on the SD card, paste field |
| `/gridstatus.js` | `crt_GridStatus.h` | sensor status bar |
| `/gridautocalib.js` | `crt_GridAutoCalib.h` | auto-calibration core (no DOM) |
| `/gridautocalibui.js` | `crt_GridAutoCalibUi.h` | Herkalibreer button, result panel, kalibratie_check |
| `/account.js`, `/account.css` | `crt_AccountHtml.h` | login check, navigation bar, user menu (shared by all pages) |

On the server side: `crt_ServerNode.h` (routes, measurement APIs), `crt_AccountWeb.h` / `crt_AccountStore.h` (accounts, sessions), `crt_SdStore.h` (SD card API), `crt_HomeHtml.h` (Home), `crt_IndexHtml.h` (`/test`).

### Monitoring serial output

To view diagnostic logs from any device:
```
idf.py -p /dev/ttyACMx monitor
```
(replace `x` with 0, 1, 2, or 3)

Press `Ctrl+]` to exit the monitor.

### Known limitations

#### Grid page size limit (~67 KB)
The pages are `const char[]` raw literals served with `server.send()`. When one response grows beyond approximately 67 KB, the ESP32 WebServer silently fails: it returns HTTP 200 with `Content-Length: 0` (an empty body); this was confirmed by adding 20 KB of padding. The exact threshold depends on the free heap.

The Grid View HTML with its core script (`GRID_HTML`, `crt_GridHtml.h`) is about 62 KB, so close to the limit. That is why everything else is served as separate files (see *Served files*): the largest are `gridautocalib.js` (28 KB), `gridrecchart.js` (21 KB), `grid.css` (16 KB), `gridmeasinfo.js` (15 KB), `gridrecplay.js` (12 KB), `gridsd.js` (12 KB) and `gridautocalibui.js` (10 KB). New features go into a separate script, not into `crt_GridHtml.h`.

#### Loadcell presence is detected at boot
`hasLoadcell` (and so the loadcell square of the sensor status bar) reflects whether the sensor found an HX711 when it started. A loadcell unplugged while the sensor runs is still reported until the sensor restarts.

#### Settings per browser
Calibrations and display settings are stored in the browser (see *Page settings and meta*). Another pc or browser starts without them until a meta, recording or snapshot file is loaded there.
