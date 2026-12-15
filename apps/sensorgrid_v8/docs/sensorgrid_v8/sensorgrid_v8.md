# sensorgrid_v8

## Summary
A polling-based sensor grid system consisting of five ESP32-S3 devices communicating wirelessly via ESP-NOW. Unlike sensorgrid_v1 where sensors broadcast freely, in v8 the server controls all communication: it discovers sensors, registers them, and then polls each sensor in round-robin order for data. This eliminates collision risk when using many sensors or large data packets. Compared to v4, this version supports 3 physical sensors (up from 2) and uses a new device assignment: the server and client have moved to ACM3 and ACM2 respectively, and the third sensor connects via a CP210x USB-to-UART bridge on /dev/ttyUSB0.

**Where the documentation is** (since 2026-11-14), in `apps/sensorgrid_v8/docs/`:
- `sensorgrid_v8/`: this document for developers (how the parts work together, building, maintenance), with `img/` and `mermaid/`. The apps have their own documents in `sensor_v8/doc`, `server_v8/doc` and `client_v8/doc`.
- `UserManual_onderzoeker/`: the manual for the role Onderzoeker (`UserManual_onderzoeker.md`, in Dutch, with screenshots in `img/`). Part 1 follows scenarios (calibrating with the 3D printer, measuring a patient, viewing a measurement, viewing snapshots, accounts), part 2 lists per page what is on it, and the appendices explain every part of the measuring pages. The manuals call those parts *secties*, top to bottom: Weergave, Voorbereiding, Opname, Snapshot, Stoplicht, Sensoren; the text links to them.
- `UserManual_gebruiker/`: the manual for the role Gebruiker (`UserManual_gebruiker.md`), a subset of the Onderzoeker manual with the same structure and its own screenshots (a Gebruiker sees less).
- `QuickstartGuide_onderzoeker/` and `QuickstartGuide_gebruiker/`: the Quickstart Guide per role (`QuickstartGuide_<rol>.md`, with `img/`): the usual course in a few steps (measuring a patient, viewing a measurement, and for the Onderzoeker calibrating), with under every part links into the manual of the same role. Its images are copies of images of that manual (same names, so copy them again after new screenshots), plus `stappen_patient_meten.png`: the page Patient Meten with the six steps numbered.
- The documents link to each other by file, the way that works on a pc and on the card: `../UserManual_gebruiker/UserManual_gebruiker.html#scenario-meten`. The website makes those addresses work too (see *The user manual and the quickstart guide on the website*).
- When a page changes for a role, its manual and screenshots have to follow. The screenshots show staged measurements and the files of test patient zzz-1, made with the test accounts `testgebruiker` and `testonderzoeker`; the WiFi password is not in the manuals on purpose (readers ask the developers).
- **The manuals on the website.** Next to each `.md` is a `.html`, exported from it by the user with MarkText (one file with its own style, referring to `img/<name>`). The website shows them under the links **Quickstart Guide** and **User Manual** (see *The user manual and the quickstart guide on the website*). For that the four folders are copied to the folder `Manuals` on the SD card, with the card in a pc: `Manuals/UserManual_gebruiker/`, `Manuals/UserManual_onderzoeker/`, `Manuals/QuickstartGuide_gebruiker/` and `Manuals/QuickstartGuide_onderzoeker/`, each with the `.html` and `img/`. After a change of a document: export the `.html` again and copy the folder to the card again.
- The screenshots are PNG files with a palette of 256 colours (ImageMagick: `magick in.png -dither None -colors 256 -define png:compression-level=9 -define png:exclude-chunk=all PNG8:out.png`). That made them about 2.5 times smaller (3.0 MB to 1.2 MB for both manuals) without a visible difference, which matters because the server sends them one at a time from the card. New screenshots have to be shrunk the same way.

## System Object Model

![sensorgrid_v8 object model](img/sensorgrid_v8_object_model.svg)

### App List

| App | Device(s) | Responsibility |
|-----|-----------|---------------|
| **sensor_v8** | ACM1 (ID=1), ACM0 (ID=2), USB0 (ID=3) | Reactive: responds to DISCOVER with REGISTER, responds to POLL with DATA containing 128 cached uint16_t measurements (8×16 grid). At startup, probes I2C for MCP23017: if found, reads real pressure sensor grid via 8× ADS1220 ADCs and ADG706 mux; if not, falls back to stub mode with simulated data. Uses double-buffered arrays. Each instance has a unique sensor ID. GPIO40 configured as snapshot button (button to GND; active low, internal pullup, falling edge interrupt; formerly GPIO35, which octal-PSRAM modules wire to the PSRAM): when pressed, the next DATA response includes `snapshotRequested=true`, triggering a remote snapshot on the server's grid view. |
| **server_v8** | ACM3 | Runs a WiFi access point, discovers and registers the sensors via broadcast, polls them in round-robin order via unicast, reassembles multi-packet responses (2 packets per sensor for 128 measurements), caches all measurements per sensor, and serves the web interface: login and user accounts with three roles, a Home page, the Grid View (sensor grids, loadcells, recording and playback, snapshots, calibration, saving and loading on its microSD card), a test page and JSON APIs. Flashes the LED when sensors are missing. |
| **client_v8** | ACM2 | Connects to the server's WiFi AP and runs automated HTTP tests against all web endpoints, reporting PASS/FAIL results via serial log. |

### Communication Protocol

#### Phase 1: Discovery
- **server_v8 -> all sensors**: ESP-NOW broadcast of `DiscoverPacket` every 500ms.
- **sensor_v8 -> server_v8**: ESP-NOW unicast of `RegisterPacket` (sensor ID) in response to DISCOVER.
- Server collects registrations until all expected sensors have registered, then transitions to polling.

#### Phase 2: Polling
- **server_v8 -> sensor_v8**: ESP-NOW unicast of `PollPacket` (target sensor ID) to each registered sensor in round-robin order.
- **sensor_v8 -> server_v8**: ESP-NOW unicast of `DataPacket` (sensor ID + payload) in response to POLL.
- Server waits up to 200ms for each response. On timeout, retries up to 5 times. After 5 failures, marks the sensor unregistered and broadcasts DISCOVER to recover it.

#### Web Interface
- **browser -> server_v8**: a phone or laptop on the server's WiFi AP (`SCOLIOSE`) opens http://192.168.4.1 and logs in. The Grid View polls `/api/allmeasurements` every 100 ms and uses `/api/sd/...` for Opslaan and Laden. See *The web interface*.
- **client_v8 -> server_v8**: automated HTTP tests of the pages and the JSON APIs (`/test`, `/grid`, `/api/sensors`, `/api/measurements/{1..4}`, `/api/allmeasurements`), without a login thanks to the header `X-Sensorgrid-Test`.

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
| /dev/ttyACM3 | Espressif USB JTAG (Dev 006) | server_v8 |
| /dev/ttyACM2 | Espressif USB JTAG (Dev 005) | client_v8 |
| /dev/ttyACM1 | Espressif USB JTAG (Dev 004) | sensor_v8 (ID=1) |
| /dev/ttyACM0 | Espressif USB JTAG (Dev 003) | sensor_v8 (ID=2) |
| /dev/ttyUSB0 | CP210x UART Bridge (Dev 002) | sensor_v8 (ID=3) |

### Step 1: Build and flash the server

In `main/main.cpp`, uncomment the server include and make sure the others are commented out:
```cpp
#include <server_v8.ino>
//#include <sensor_v8.ino>
//#include <client_v8.ino>
```
Build and flash to ACM3:
```
idf.py build && idf.py -p /dev/ttyACM3 flash
```

### Step 2: Build and flash sensor 1

In `main/main.cpp`, switch to the sensor include:
```cpp
//#include <server_v8.ino>
#include <sensor_v8.ino>
//#include <client_v8.ino>
```
In `apps/sensorgrid_v8/sensor_v8/src/sensor_v8_ino.h`, set the sensor ID:
```cpp
static const uint8_t SENSOR_ID = 1;
```
Build and flash to ACM1:
```
idf.py build && idf.py -p /dev/ttyACM1 flash
```

### Step 3: Build and flash sensor 2

Change the sensor ID in `sensor_v8_ino.h`:
```cpp
static const uint8_t SENSOR_ID = 2;
```
Rebuild and flash to ACM0:
```
idf.py build && idf.py -p /dev/ttyACM0 flash
```

### Step 4: Build and flash sensor 3

Change the sensor ID in `sensor_v8_ino.h`:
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
//#include <server_v8.ino>
//#include <sensor_v8.ino>
#include <client_v8.ino>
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

The server serves every page itself (WiFi `SCOLIOSE`, http://192.168.4.1). Each page, stylesheet and script is a raw string literal in a `crt_*.h` header in `server_v8/src` (see *Served files* at the end of this section).

#### Pages

| URL | Page | Access |
|---|---|---|
| `/login` | Inloggen, and the forced password change after a first login or a reset | open; a logged-in user goes on to their landing page |
| `/` | Home | login |
| `/grid` | Grid View; for a Gebruiker or Onderzoeker with `?mode=meten\|bekijken\|snapshots`, for an Onderzoeker also `kalibreren` | login |
| `/account` | Mijn account | login |
| `/account_aanmaken`, `/accounts_beheren` | Account aanmaken, Accounts beheren | Admin, Onderzoeker |
| `/algemene_instellingen` | Algemene Instellingen: the general settings of the measuring system | Admin |
| `/quickstart/` (and `/quickstart/img/<name>`) | Quickstart Guide: the short guide for the role of the login, read from the SD card; opened in a new tab by the link in the navigation bar | login |
| `/manual/` (and `/manual/img/<name>`) | User Manual: the manual for the role of the login, read from the SD card; opened in a new tab by the link in the navigation bar | login |
| `/oeps` | "Oeps, het navigeren mislukte" with a button to Home; where the page guard sends a page that did not arrive in full | open |
| `/test` | Sensormetingen (the former home page) | open, not linked anywhere |

Without a login, `/` and `/grid` redirect to `/login`. The measurement APIs (`/api/sensors`, `/api/measurements/{1..4}`, `/api/allmeasurements`) are open; the SD card API (`/api/sd/...`) and the account API (`/api/me`, `/api/accounts`, ...) need a login, apart from `/api/login` and `/api/forgot`. The test client client_v8 sends the header `X-Sensorgrid-Test` (see `sensorgrid_common/crt_SensorGridHttp.h`), which lets it fetch `/` and `/grid` without logging in; its dashboard tests fetch `/test`.

**The role comes from `/api/me`** (`account.js`, `accFetchMe`). Every page asks it when it has loaded and builds itself from the answer (`window.accPage(me)`):
- No answer or a server error: three more tries, 0.7 s apart, each with a timeout of 8 s. The device handles one request at a time, so an answer can take seconds (for example while another window loads a recording from the SD card).
- Still no answer: the page goes to `/oeps` (`accNoServer` calls the page guard, see below), also when `accPage` throws. The login page is the exception: it works without the answer.
- 401 (no login): the Grid View goes to `/login`, like the other pages.
- **The Grid View stays hidden until the role is known** (since 2026-11-13): `.page` is hidden until `accPage` has set `body.sg-ready` (`grid.css`). Before that, the page is in its default state, which is the full Grid View layout; a Gebruiker or Onderzoeker saw that for as long as `/api/me` took, and kept seeing it when the request failed.

**The page guard** (`crt_PageGuard.h`, since 2026-11-14). A page is several requests (the Grid View: a stylesheet and 18 scripts). When one of them did not arrive, the result was an empty page with only Home in the navigation bar and the tab title "Grid View" (`account.js` missing), or a page that did not fit the role. Every page except the login page now has an inline script in its `<head>` (the macro `CRT_PAGE_GUARD`, pasted into the page literal with string concatenation) that sends the browser to `/oeps` when:
- a script or stylesheet of the page fails to load (the `error` event), or
- the page is not built 25 s after it started loading (`SG_GUARD_MS`), or
- `account.js` gets no answer from `/api/me`, or the page script throws (`accNoServer`).

`account.js` sets `sgPageOk` once `accPage` has run; from then on the guard does nothing, because the page may hold a recording or snapshots that are not saved yet. `/oeps` is a page of its own on purpose: leaving the broken page ends its pending loads and timers (`window.stop()` in the page itself left Chrome with a page that was never drawn). The 25 s is longer than the 21 s after which Windows gives up on a connection, so the error event comes first and names the file; with 15 s the stuck connection attempt lived on in the browser and broke the next page as well. Every time is noted in the browser (`localStorage sgNavFail`: time, page, reason) and listed in the ? of the status bar for an Admin and an Onderzoeker ("Mislukte navigaties").

**Silent connections** (`crt_SilentDropWebServer.h`, since 2026-11-14). The Arduino WebServer handles one connection at a time and waits up to 5 s (`HTTP_MAX_DATA_WAIT`) for the request on a connection it accepted. A browser opens connections it does not use at once, for example the ones left over when the user clicks on while a page is still loading; each held the server for 5 s, and with a few in a row a file of the next page got no connection at all. `SilentDropWebServer` (the type of `ServerNode::server`) closes a connection on which no request arrived within 0.3 s. It counts them in `silentDrops`, which `/api/allmeasurements` reports and the ? of the status bar shows. Measured on the device with headless Chrome clicking through the pages, every fifth time leaving a page 0.3 s after the click: 9 pages that did not arrive in 97 navigations before, none in 100 after (one run each).

**The user manual and the quickstart guide on the website** (`crt_SdStore.h`, `crt_LazyImg.h`, since 2026-11-14). The last two links of the navigation bar on every page are **Quickstart Guide** and **User Manual** (`navRender` in `account.js`). They open `/quickstart/` and `/manual/` in a new tab, so a page with a running measurement or unsaved data stays open; the Grid View does not ask its leave question for them. In a narrow window the bar puts whole links on a second line; a link is never broken in two.
- The server reads the document from the SD card, from the folder `Manuals`: `UserManual_gebruiker/UserManual_gebruiker.html` and `QuickstartGuide_gebruiker/QuickstartGuide_gebruiker.html` for a Gebruiker, the `..._onderzoeker` ones for an Onderzoeker and, for now, for an Admin too. The role of the login decides; there is no way to ask for the other one. Without a login the page goes to `/login`. The two kinds are one piece of code with a table (`DocKind`, `docInfo`); a third document is a line in that table and a link in `navRender`.
- **Links between the documents.** They are written by file (`../UserManual_gebruiker/UserManual_gebruiker.html#anchor`), so they also work on a pc and on the card in a pc. From `/quickstart/` the browser asks that as `/UserManual_gebruiker/UserManual_gebruiker.html`; the server answers each of the four file names with a redirect to `/manual/` or `/quickstart/`, and the browser keeps the `#anchor`. A link to the document of the other role ends at the one of the own role.
- Not in the firmware on purpose: it would fit (the app is 1.4 MB in a partition of 6 MB), but then every change of a text needs a new build and flash.
- The images of the page (`img/<name>`) are asked as `/manual/img/<name>` or `/quickstart/img/<name>` and come from the `img` folder of the same document. A name may hold letters, digits, `_`, `-` and `.` and must end in `.png`, `.jpg`, `.jpeg`, `.gif`, `.webp` or `.svg`; anything else is 404.
- **One connection at a time.** A manual with all its images is about 0.9 MB (Onderzoeker) and the card gives about 380 kB/s (measured 2026-11-14; the server's own flash about 600 kB/s), so sending everything at once would keep the server busy for seconds and live measurements in another window would stand still. Two measures: the HTML is sent with `loading="lazy"` added to every `<img` (`LazyImgFilter`, a filter on the text while it is sent, so the exported file can be used as it is), and an image carries an `ETag` (size and time of the file) with `Cache-Control: no-cache`, so a browser that has it gets a 304 without the image.
- The HTML is sent in chunks (its length is not known in advance because of the filter).
- When the card or the file is missing, the page says so and names the path it looked for (404).
- `crt_LazyImg.h` has no Arduino in it: it is also compiled and tested on the pc with the two real manuals, fed in pieces of many sizes.

#### Roles and navigation

| | Admin | Onderzoeker | Gebruiker |
|---|---|---|---|
| After login | Grid View | Home | Home |
| Navigation bar | Home, Grid View | Home, Patient Meten, Meting Bekijken, Grid Kalibreren | Home, Patient Meten, Meting Bekijken |
| User menu (top right) | Mijn Account, Account aanmaken, Accounts beheren, Uitloggen | same as Admin | Mijn Account, Uitloggen |
| Grid View | everything, including the calibration tools | one of three user modes, with more display options than a Gebruiker, plus the page Grid Kalibreren (see *Grid View*) | one of three user modes (see *Grid View*) |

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

#### General settings (`/algemene_instellingen`, since 2026-11-17)

An Admin has **Algemene Instellingen** in the menu under the user name, after Accounts beheren (`umRender` in `account.js`). Another role does not have the link, and the address sends it to its landing page.

- **Storage:** NVS, namespace `settings` (`crt_SettingsStore.h`), like the accounts. So the settings belong to the measuring system and not to the SD card that is in it, and they survive a restart and a new firmware.
- **API:** `GET /api/settings` for every login gives `{"ok":true,"sameGridLoadcell":<bool>}`; `POST /api/settings` with `sameGridLoadcell=0|1` is for an Admin only (403 otherwise, 400 for another value) and answers with the new state.
- **The page** (`SETTINGS_HTML` in `crt_AccountHtml.h`) has one group of two choices for now, and a **?** that shows or hides the explanation. A choice is saved at once ("Opgeslagen."); when that fails the reason is shown and the choice jumps back.
  - "Alle sensorgrids worden gekalibreerd met dezelfde loadcell." (`sameGridLoadcell` true): one modified printer with its loadcell, one sensor grid at a time.
  - "Elke sensorgrid kan gekalibreerd zijn met een andere loadcell." (false, and the state while nothing was ever chosen): how the website worked before this setting existed.
- **Who follows it:** the page Grid Kalibreren, see *Calibration files* ("One loadcell for all sensor grids").

#### Home page (`/`)

- **Admin**: "U bent ingelogd als admin." and a button **Open Grid View**.
- **Onderzoeker / Gebruiker**: "Wat wilt u doen?" with the buttons **Patient Meten**, **Meting Bekijken** and **Snapshots bekijken**, and for an Onderzoeker also **Grid Kalibreren**. Each opens the Grid View in that user mode (`/grid?mode=meten|bekijken|snapshots`, the same as the matching navigation links).

#### Test page (`/test`)

The page titled **Sensormetingen** shows a horizontal bar per sensor for up to 8 sensors (two columns: 1-4 and 5-8), with the first measurement of each sensor (0-65535, yellow to red) and its value. It polls `/api/sensors` every 200 ms. A sensor silent for more than 5 s gets a blue border; one that never reported, or was silent for more than 60 s, shows a striped bar with `?`. **Download** saves the current values as `sensors.csv`; the status text shows the last update or an error.

#### Grid View page (`/grid`)

**Layout, top to bottom** (which parts are visible depends on the role and the user mode, see the table below):

1. **Controls**: the fieldset **Raw value Display** (Admin and Onderzoeker), the fieldsets **Sensor Value**, **Kleurnormalisatie**, **Display** and **Panels**, the Admin fields **Stats Filter** and **Value Filter**, and the Admin buttons for the calibration files and for **Upload Meta** / **Download Meta**.
2. **Record & Play panel** (grey border), with an **Info** button on a second row. While a recording plays: a frame slider, the **recording chart** and the bar of the **recording-snapshots** below the panel.
3. **Herkalibreer result panel** (teal), after a recalibration.
4. **Snapshot panel** (purple border), with the note field of a snapshot as its last row.
5. **Sensor status bar** (orange; Admin, and Patient Meten).
6. **Sensor widgets** 1-4 side by side: circle grid (or 3D surface), histogram, sum/max, running plot, loadcell.
7. **Selected sensor panel** (green border) and **selected circle panel** (red border), when a sensor or circle is selected.
8. Status line "Laatste update: <time>".

**What each role sees.** Only an Admin has the full Grid View. A Gebruiker and an Onderzoeker always work in one of the user modes: **Patient Meten** (record and save) and **Meting Bekijken** (load and view a recording). The third mode, **Snapshots Bekijken** (load and view a snapshot series), is switched off since 2026-11-14 (see *Snapshots for a Gebruiker and an Onderzoeker*); its column below describes the page as it still is in the code. An Onderzoeker sees more than a Gebruiker in Patient Meten and Meting Bekijken. An Onderzoeker also has the page **Grid Kalibreren**: Patient Meten with Herkalibreer druksensoren (column Patient Meten below, plus that button).

In the table: ✓ = visible (in a mode: for Gebruiker and Onderzoeker), **O** = for an Onderzoeker only, – = hidden.

| Element | Admin | Patient Meten | Meting Bekijken | Snapshots Bekijken (switched off) |
|---|---|---|---|---|
| Live sensor data | ✓ | ✓ | – | – |
| Raw value Display: Origineel / Met offset afgetrokken / Met offset aangepast naar kalibratie-offset | ✓ | **O** | **O** | **O** |
| Sensor Value: checkbox AutoCal: offset compenseren | ✓ | – | – | – |
| Meting Voorbereiden with its "?" | ✓ | ✓ | – | – |
| Kalibratie Details | ✓ (the calibration of the browser) | ✓ (what was loaded from the card) | – | – |
| Sensor Value | Raw, Norm SumCap, Norm IndivCap, Norm AutoCal | **O**: Raw, Norm AutoCal | **O**: Raw, Norm AutoCal (Gebruiker: fixed Norm AutoCal) | **O**: Raw, Norm AutoCal (Gebruiker: fixed Norm AutoCal) |
| Kleurnormalisatie | ✓ | **O** | **O** (Gebruiker: fixed MaxFixed) | **O** (Gebruiker: fixed MaxFixed) |
| Display (Grays / Colors) | ✓ | **O** | ✓ | ✓ |
| Panels: checkboxes Kalibratie / Meta, Recording | ✓ | – | – | – |
| Panels: checkbox Snapshots | ✓ | ✓ | – (no Panels group here) | – |
| Panels: checkbox Stoplichten | ✓ | ✓ | – | – |
| Panels: checkbox Sensor View | ✓ | **O** | – | – |
| Stats Filter, Value Filter | ✓ | – (0.9 / 0.5) | – (0.9 / 0.5) | – (0.9 / 0.5) |
| Calibration files: Upload / Download / Laden / Opslaan of Loadcelcal_voor_gridcal, Loadcelcal_voor_patientmeting and SensorgridKalibratie | ✓ | – | – | – |
| Upload Meta, Download Meta | ✓ | – | – | – |
| Record, Pause, Stop | ✓ | ✓ | – | – |
| Play, Pause (playback) | ✓ | – (**O** on the page Grid Kalibreren) | ✓ | – |
| Recording: Download (pc) | ✓ | – (Onderzoeker: Opslaan also downloads) | – | – |
| Recording: Upload (pc) | ✓ | – | – | – |
| Recording: Opslaan (SD card) | ✓ | ✓ | – | – |
| Recording: Laden (SD card) | ✓ | – | ✓ (Onderzoeker: also a calibration recording) | – |
| Herkalibreer druksensoren | ✓ | – (**O** on the page Grid Kalibreren) | – | – |
| Snapshot, Clear Snapshots | ✓ | ✓ (usable from Record to Stop only) | – | – |
| Snapshots: Download, Upload (pc) | ✓ | – | – | – |
| Snapshots: Opslaan (SD card) | ✓ | – | – | – |
| Note of a snapshot | ✓ (editable; in replay for the shown snapshot) | ✓ (last snapshot; from Record to Stop only) | – | ✓ (read-only, the shown snapshot) |
| Snapshots: Laden (SD card) | ✓ | – | – | ✓ (Onderzoeker: also a series without a patient-ID) |
| Snapshot Replay, Stop Snapshot Replay | ✓ | – | – | – (replay starts by itself after Laden) |
| Step Back / Forward, Goto First / Last | ✓ | – | – | ✓ |
| Sensor status bar | ✓ | ✓ | – | – |
| Sensor widgets | ✓ | **O** | ✓ | ✓ |
| Loadcell Tare, Known weight, Calibrate, ? | ✓ | **O** | – (weight only) | – (weight only) |
| Selected sensor panel: Remove Offset | ✓ | – | – | – |
| Selected sensor panel: Enable Sensor | ✓ | **O** | – | – |
| Selected sensor panel: kalibratie_check | ✓ | **O** | ✓ | ✓ |
| Capture Sum, SumCap fields, Reset Indiv Caps | ✓ | – | – | – |
| Circle panel (Capture Indiv 1-3, Auto-PWL line) | ✓ | – | – | – |
| Status line "Laatste update" | ✓ | ✓ | – | – |

Implementation: Admin-only elements have the class `admin-only` (hidden unless `body.is-admin`). The mode of a Gebruiker or Onderzoeker is the body class `um-<mode>` (`applyUserMode` in `gridusermode.js`), and elements carry `hide-meten`, `hide-bekijken`, `hide-snapshots` and `hide-gebruiker` (hidden in every mode) (`grid.css`). What an Onderzoeker does see in a mode carries `oz-meten`, `oz-bekijken`, `oz-snapshots` or `oz-kalibreren`: for an Onderzoeker `applyUserMode` removes the hide classes of those elements. Remove Offset is also hidden under Norm AutoCal, which ignores the offset.

**User modes (Gebruiker and Onderzoeker):**
- The mode comes from `?mode=`, or else from the last choice (localStorage `sgUserMode`). Without any choice the user is sent back to Home. The page title (heading and browser tab) is the mode: Patient Meten, Meting Bekijken or Snapshots Bekijken.
- **Patient Meten**: Record, Stop, then the Opslaan dialog for a patient measurement follows at once. Snapshots can be taken from Record to Stop only and are kept in the recording (see *Recording-snapshots*). For a Gebruiker the sensor widgets are hidden; the sensor status bar shows whether every sensor and loadcell delivers data.
  - **Onderzoeker**: also Sensor Value, Kleurnormalisatie and Display, and the sensor widgets with the incoming measurements (with the loadcell controls, and the selected sensor panel after a click on a widget). There is no Download button: **Opslaan** (recording and snapshots) also downloads the same file to the pc, see *SD card*.
- **Grid Kalibreren** (Onderzoeker only, `/grid?mode=kalibreren`; called Kalibreren until 2026-11-15): the same page as Patient Meten (`userMode` is `'meten'`, `umPage` is `'kalibreren'`; `base` in `USER_MODES`), with these differences:
  - **Herkalibreer druksensoren** is available in the record panel.
  - **Play** and its **Pause** are available (since 2026-11-14, `oz-kalibreren`), to play the recording that was just made and check the force staircase in the chart. While it plays, the page shows the recording instead of live data, and Meting Voorbereiden answers that it needs live measurements. Play again returns to live data. There is no Laden here on purpose: a loaded file brings its own loadcell and sensor calibration in its meta, and on this page Herkalibreer would write that to the SD card. An Onderzoeker loads a calibration recording on Meting Bekijken.
  - A recording is saved as a calibration recording (folder `kalibraties`, no patient-ID) instead of a patient measurement.
  - After Stop no Opslaan dialog opens, because the next step is usually Herkalibreer. Instead the page asks before the recording is lost, see *Leaving the page*.
  - A Gebruiker who opens this URL is sent to Home.
- **Meting Bekijken**: Laden a recording of a patient from the SD card (it starts playing at once), view it, and jump to the snapshots that are kept in it (the bar under the chart). The snapshot panel is hidden here. An **Onderzoeker** also has Sensor Value and Kleurnormalisatie here, and chooses them freely (stored in the cookies as usual). For an Onderzoeker Laden first asks the kind, so a calibration recording can be viewed here too (since 2026-11-14). The Snapshot button is grayed until a recording is loaded ("Laad eerst een recording."). A circle can still be clicked to select it for the recording chart.
- **Snapshots Bekijken** (switched off since 2026-11-14): Laden a snapshot series from the SD card. The replay starts at once, with the Step/Goto buttons and (from 4 snapshots) a slider. For an **Onderzoeker** the display controls work as on Meting Bekijken (Raw value Display, Sensor Value, Kleurnormalisatie, Display; since 2026-11-14). The group Panels stays hidden for everyone: this page without its snapshot panel makes no sense.
- In Meting Bekijken and Snapshots Bekijken the page never fetches live data, so the sensors only show what was loaded. All sensors are enabled, and in Meting Bekijken single y-axis is on. Sensor Value is fixed to Norm AutoCal (without calibration data the circles show 0) and Kleurnormalisatie to MaxFixed, except for an Onderzoeker (on both pages). This is enforced again after the meta of a loaded file is applied (`enforceUserMode`). While the two are fixed they are not written to the cookies (`umForced`), so a choice made elsewhere in this browser survives.

**Live data:** while nothing is played or replayed, the page fetches `/api/allmeasurements` every 100 ms (a `setTimeout` loop that accounts for the response time), but only once the role is known and, on Patient Meten and Grid Kalibreren, the calibration files have been loaded from the SD card, and never in Meting Bekijken or Snapshots Bekijken. When a sensor reports `snapshotRequested` (its physical snapshot button), the page takes a snapshot as if **Snapshot** was clicked.

##### Display controls

The three fieldsets apply to all four sensors. Hovering 1.5 s over a radio button or a fieldset title shows a short explanation (`data-tip`).

**Sensor Value**, what a circle shows:
- **Raw**: the raw value (0..65535), shown as chosen under **Raw value Display** (Admin and Onderzoeker; a Gebruiker always sees the raw value itself):
  - **Origineel**: the raw value itself. This is the choice when the page opens; the choice is not stored.
  - **Met offset afgetrokken**: minus the offset, so 0 without load. Measuring offsets (Remove Offset, Meting Voorbereiden) switches Origineel to this.
  - **Met offset aangepast naar kalibratie-offset**: raw − offset + the zero of the circle's calibration. This is the value Norm AutoCal works with. A circle without calibration or without offset shows the raw value itself.
  - The radio buttons are grayed unless Sensor Value is Raw. While they are grayed, hovering the group or one of its choices shows the reason after 0.3 s instead of the normal explanation (`syncRawView` swaps the `data-tip` of the legend and the labels; the own text is kept in `data-tip-own`). An Onderzoeker has the fieldset on all four pages.
- **Norm SumCap** (Admin): grams through the per-sensor sum calibration: `calibrateSumGrams / (maxSumCaptured - avResidualNoiseSum) * (value - offset)`.
- **Norm IndivCap** (Admin): grams through the manual per-circle calibration (up to 3 capture points, piecewise linear).
- **Norm AutoCal**: grams from the auto-calibration knots of each circle (*Herkalibreer druksensoren*). When offsets have been measured, the raw value is first shifted so that its zero is the zero of the calibration, see *Offset compensation in Norm AutoCal*. Circles without knots show 0. As long as no circle has knots, choosing it shows a popup that a calibration or an upload is needed first, and the previous mode stays.

A SumCap or IndivCap mode from a cookie or an uploaded meta falls back to Raw for other roles than Admin. The recording chart uses the same conversion (`displayValueForCircle` in `gridcircle.js`).

**Kleurnormalisatie**, which value range spans the full scale:
- **Normalised**: each sensor's min..max of the current frame.
- **MaxFixed**: 0 up to a fixed maximum, set with the slider or the field (both grayed under Normalised). There are two maxima: in raw units (1..65535, default 65535) while Sensor Value is Raw, and in grams (1..3500, default 3500) for the gram modes.

**Display**: **Grays** (mid-gray to white) or **Colors** (gray, blue, green, yellow to red).

**Panels**: checkboxes that show or hide parts of the page (`pnInit` / `pnChange` in `gridusermode.js`). All are checked by default; the choice is remembered per browser (localStorage `gvPanelpnCal`, `gvPanelpnRec`, `gvPanelpnSnap`, `gvPanelpnSs`, `gvPanelpnSv`).

| Checkbox | Hides | Who has it |
|---|---|---|
| **Kalibratie / Meta** | the buttons for the calibration files (Upload / Download / Laden / Opslaan of the two loadcell calibrations and of SensorgridKalibratie) and Upload Meta / Download Meta | Admin |
| **Recording** | the Record & Play panel (grey) | Admin |
| **Snapshots** | the snapshot panel (purple) | Admin; Patient Meten, Grid Kalibreren and Meting Bekijken (Gebruiker, Onderzoeker) |
| **Stoplichten** | the sensor status bar (orange) | Admin; Patient Meten and Grid Kalibreren (Gebruiker, Onderzoeker) |
| **Sensor View** | the four sensor widgets with the selected sensor and circle panels | Admin; Onderzoeker in Patient Meten and Grid Kalibreren |

- A checkbox that a role or page does not have never hides anything there, whatever was remembered: a Gebruiker always sees the sensor widgets in Meting Bekijken.
- Hiding only hides: a hidden snapshot panel still takes a snapshot on the button of a sensor, and the leave check still counts it.
- For an Admin the calibration file buttons and Upload Meta / Download Meta form their own row below the other controls (five groups of two buttons), because the controls no longer fit on one line.

**Stats Filter** (default 0.9) and **Value Filter** (default 0.5) are EMA factors: Stats Filter for sum, max and the loadcell weight, Value Filter for the circle values, the snapshot values and the recording chart. Only an Admin can change them; the page uses the defaults for other roles.

##### Sensor widgets

Each widget shows one sensor (module):
- **Circle grid**: the 128 values in rows of 8, with every second row shifted half a cell (hex packing). Each circle shows its value, gray or coloured according to the controls. A sensor without data shows "No data"; a disabled sensor shows "Disabled". **3D Surface** switches to a WebGL surface of the same values.
- Circle borders: blue = selected; black = the circle has auto-calibration knots or 3 manual captures.
- **Histogram** of the displayed values: 50 bins over 0..65535.
- **sum** and **max** of the displayed values, smoothed with the Stats Filter.
- **Running plot**: the three highest values of the last 20 polls.
- **Loadcell** (only when the sensor reports one): the weight in grams, smoothed with the Stats Filter. **Tare** sets the zero point, and **Calibrate** sets the scale from the **Known weight (g)**. Both use the median of the last second, so a disturbance at the moment of the click does not end up in the calibration. **?** explains the steps: live data only, unloaded and stable, Tare, known weight on and filled in, wait, Calibrate, check at 0 g. It also says when Tare alone is enough, and that the loadcell must be calibrated before a calibration recording for Herkalibreer druksensoren. Every Tare and Calibrate stores its time for that loadcell (`lcCalibratedAt`).
- On the sensor side, DOUT (GPIO8) of the HX711 has a pull-up, so without an HX711 the loadcell is reported as absent instead of producing junk readings.

##### Selected sensor and circle panels

Clicking a sensor widget selects it (green border) and opens the **selected sensor panel**. Clicking the panel or the widget again deselects it.
- **Remove Offset** (Admin only, since 2026-11-13): measures the offsets of that sensor array: per circle the raw value without load, as the mean over 1 s (`offCapture` in `gridprepare.js`), in whole raw units. While a recording or snapshots are played there are no live frames, and the frame that is shown is taken. Then the remaining noise is measured for 1 s (`avResidualNoiseSum`; `residual` in `grid.html`). Several sensors can be measured at the same time. Who uses the offsets:
  - **Raw**: an Admin or Onderzoeker, as chosen under **Raw value Display** (see *Sensor Value*).
  - **Norm AutoCal**: every role, see *Offset compensation in Norm AutoCal*. Herkalibreer druksensoren itself does not use the offsets: the zero level is part of the calibration staircase. The button is hidden under Norm AutoCal.
- **Meting Voorbereiden (Remove grid offsets en meet Loadcell Tarras)** (since 2026-11-13; `gridprepare.js`): a button in a row directly below the controls, on the Grid View of the Admin and on Patient Meten and Grid Kalibreren for every role. It does for every active sensor what Remove Offset and the loadcell **Tare** do for one sensor:
  - **Active** means: the sensor is enabled (Enable Sensor) and sends measurements (the green circle of the status bar, `ssState` in `gridstatus.js`). The tare is taken only when the sensor also sends loadcell measurements (the green square).
  - The measurement takes 1 s (the mean, see Remove Offset); the button shows "Bezig met meten..." meanwhile. Then a dialog **Meting voorbereid** lists per sensor what was measured, and which sensors were skipped. Without an active sensor, or while a recording or snapshots are played (the values on the page are then not live), nothing is measured and the dialog says so (**Meting niet voorbereid**).
  - **Warning for an implausible offset** (not on the page Grid Kalibreren): when a calibrated circle would show more than 150 g without load if it were not compensated (`PREP_WARN_GRAM`, `prepOffsetCheck`), the dialog adds in red "Let op: bij sensor 3 wijkt de offset van 4 van de 6 gekalibreerde cirkels sterk af van die tijdens de kalibratie (tot ongeveer 240 g). Is het sensorgrid echt onbelast? ...". The preparation still counts. The 150 g is a first guess; there are no drift measurements yet.
  - **On the page Grid Kalibreren** it then checks that every active sensor also sends loadcell measurements (the green square). If not, the dialog is **Voorbereiding mislukt**: "De loadcell van sensor 3 ontbreekt: hij stuurt geen metingen." and "Daardoor is de voorbereiding van de kalibratiemeting mislukt.", followed by what was measured all the same. A sensor that should not take part must be switched off first (Enable Sensor).
  - **Record only after a successful preparation** (`prepOk`, `prepSync`):
    - Until the last press has succeeded, the button has a green border and **Record** is grayed. Hovering over the grayed Record button shows after 0.3 s "De meting is nog niet voorbereid. Druk eerst op de knop Meting Voorbereiden." (a `span` around the button carries the text, as for Herkalibreer).
    - After a successful press the border is grey and Record can be pressed.
    - **Stop** of a recording makes Record grayed and the border green again: every recording needs its own preparation. Pause does not.
    - A press that fails (nothing measured, or on Grid Kalibreren a missing loadcell) also takes a successful preparation back. A recording that is running keeps its Record button until Stop.
    - This holds on every page with the button (Grid View of the Admin, Patient Meten, Grid Kalibreren). Playing, loading and saving a recording do not depend on it.
  - Like Remove Offset it switches **Raw value Display** from Origineel to Met offset afgetrokken.
  - The tare is not written to the SD card by this button. It is in the meta of what is saved afterwards; an Onderzoeker's next Herkalibreer saves it to the card.
  - The **?** next to it opens the dialog "Meting voorbereiden": unload the loadcells and the sensor grid, then press the button; that measures the offsets so they can be compensated for.
  - The Admin's manual calibration (Norm SumCap, Norm IndivCap, Capture Sum, Capture Indiv) always works with the value minus the offset, whatever Raw value Display says, so a capture and its later use stay consistent.
  - **A recording keeps the offsets of its own preparation** (`recOffsets` in `gridrecplay.js`): they are taken at Record, go into the meta of the saved file, and hold while it is played. A later Remove Offset or Meting Voorbereiden does not change them. After loading a file they are the offsets of that file.
  - **Each snapshot keeps the offsets of its moment** (`frame.offsets`, per sensor-id; left out when there are none): live the last measured ones, from a playing recording those of the recording. A snapshot from an older file has none and uses the offsets of the meta.
  - Recorded frames and snapshots always hold the raw values, so the compensation can be switched off or recomputed afterwards.
  - The offsets live in page memory: a reload clears them (the residual noise is kept in a cookie).
- **Capture Sum** (Admin, Raw only): stores the sum of the displayed values as `maxSumCaptured`. Next to it are **avResidualNoiseSum** (read-only) and **Calibrate Sum Grams**, the inputs of Norm SumCap.
- **Reset Indiv Caps** (Admin): clears the manual captures of all circles of this sensor.
- **kalibratie_check**: while held, the circles of this sensor show their calibration version byte in colour: black = never calibrated, green = current, orange = missed 1 round, red = missed 2 or more.
##### Offset compensation in Norm AutoCal
Since 2026-11-13. A calibration fixes the shape of each circle's curve; the zero of a sensor can move afterwards (temperature, time, how the grid is mounted). The offsets of Meting Voorbereiden give the zero at the time of the measurement, as Tare does for the loadcell.

- **Formula** (`calShift`, `displayValueForCircle` in `gridcircle.js`): Norm AutoCal looks up `raw + (calOffset − offset)` on the curve. `offset` is the measured offset of the circle, `calOffset` the raw value of the zero tread of its calibration, which is the first knot of its curve (`calOffsetOf`). Without load a circle then shows 0 g. No recalibration is needed: existing calibrations already hold the zero tread.
- **When:** for every role, as soon as the sensor has offsets. Without offsets (also: a recording from before 2026-11-13) the raw value itself is used, as before. An Admin can switch the compensation off with **AutoCal: offset compenseren** (Sensor Value; on when the page opens, not stored), to compare.
- **Which offsets** (`effOffsets`): while a recording plays those of the recording, while snapshots are replayed those of the snapshot shown, otherwise the last measured ones.
- **Info** (recording and snapshots): the dialog has a line "Offsetcompensatie in Norm AutoCal: ja, voor sensor 3, met de offsets die bij deze opname horen." or "... nee, bij deze opname zijn geen offsets gemeten." (`offInfoText`).
- **Limits:** it corrects a shifted zero only, not a changed sensitivity. It is only as good as "without load" was at the preparation: preparing with the grid loaded makes every gram value too low (hence the warning of Meting Voorbereiden).
- The central calibration files (`current_state/`) hold no offsets.

- **Enable Sensor**: when unchecked, the sensor is treated as offline: "Disabled", no display updates and no loadcell, and recordings store empty data for it.

Clicking a circle selects it (blue border) and opens the **selected circle panel** (red border):
- **Capture Indiv 1-3** (Admin, Raw only): three rows, each with the captured value, its grams and a **Calibrate Grams Indiv** input. These are the points of Norm IndivCap.
- **Auto-PWL line**: the auto-calibration knots (raw→gram) and the version of this circle. Without knots it says so; for an Admin with the reason from the last run.

##### Sensor status bar

An orange bar directly below the snapshot panel, for an Admin and in Patient Meten (`gridstatus.js`); hidden in Meting Bekijken and Snapshots Bekijken (classes `hide-bekijken hide-snapshots`). It has the labels Sensor 1..4, each with a circle (the sensor grid) and to its right a square (its loadcell). Green (dark green border, light green fill) means it sends measurements; red (dark red border, light red fill) means it does not.
- The circle is green when the last measurement of that sensor is at most 3 s old (`ageMs` of `/api/allmeasurements`). A sensor that does not respond holds up the poll cycle at most ~1.2 s.
- The square is green when the circle is green and the sensor reports `hasLoadcell`. The sensor only checks this at boot, so a loadcell unplugged later stays green until the sensor restarts.
- The bar takes its status from the live data. While a recording or snapshot series is played back, no live data is fetched; the bar then fetches `/api/allmeasurements` itself once per second, only for the status (the values are not shown).
- **Stall log** (diagnosis, since 2026-11-13; `ssNote` in `gridstatus.js`): every time the live measurements stayed away for more than 2 s, the page records when, how long and, as far as it can see, why. The log is kept in the browser (localStorage `gvStallLog`, the last 40) and an Admin or Onderzoeker sees the last 10 in the **?** dialog of the bar, with **Log wissen**. The causes it can tell apart:
  - "geen antwoord van de server", with the number of failed requests and the last reason ("geen antwoord binnen 2,0 s", "Failed to fetch"), and what the browser knows of the slowest request that did succeed: how long it waited in the browser, how long connecting took and how long the answer took;
  - "de server is opnieuw gestart": `upMs` (time since the server started, in `/api/allmeasurements`) is smaller than in the previous answer;
  - "sensor 3 stuurde geen metingen, de server antwoordde wel", with "(de sensor is opnieuw aangemeld)" when the server had dropped the sensor (`drops` per sensor in `/api/allmeasurements`).
  - The time a tab was not visible does not count (the browser slows the timers of a hidden tab down, to once per second and after 5 minutes partly to once per minute). After the tab becomes visible again the time counts from that moment, and the entry says "(direct nadat het tabblad weer zichtbaar werd)".
- **Memory of the server** (since 2026-11-14): `/api/allmeasurements` carries `heap` (free), `heapBlock` (largest free block) and `heapMin` (lowest free level since start-up), read at most once per second. The **?** dialog shows for an Admin or Onderzoeker "Geheugen van de server: nu 186 kB vrij, grootste blok 124 kB; om 10:37:38 185 kB vrij, grootste blok 116 kB; laagste stand sinds de start 164 kB. De server draait 3 min." (the middle part is the first answer since the page opened or the server restarted), and every stall entry carries the figures of its moment. A largest block that keeps shrinking while the free memory stays the same would mean a fragmenting heap.
- **The answer with the measurements is built in a fixed buffer** (since 2026-11-14; `handleApiAllMeasurements` in `crt_ServerNode.h`, `allMeasBuf`, about 3.9 kB for 4 sensors of 128 values): no dynamic memory per request. Before, it was put together with `String`, hundreds of small heap allocations per request, ten times per second for every open page. What still allocates per request is the Arduino WebServer itself (the request line and the headers), and the little-used `/api/sensors` and `/api/measurements/<id>` of the test page.
- **Time limit on the request for measurements** (since 2026-11-13; `ssFetchMeasurements` in `gridstatus.js`, used by the live loop and by the bar): a request that has no answer within 2 s is given up, and the next round tries again over a new connection. Without the limit the page waited for that one request until the connection itself gave up: after a short disturbance that is 10 to 20 s, because TCP repeats with growing pauses. The request also skips the browser cache (`cache: 'no-store'`), which makes a second request to the same address wait for the first.
- **Known ways the live data can stop** (measured 2026-11-13, see `docs/Log.md`): a connection to the server that sends no request kept the web server busy for 5 s (`HTTP_MAX_DATA_WAIT` of the Arduino WebServer, which serves one client at a time), several in a row added up (since 2026-11-14 such a connection is dropped after 0.3 s, see *Silent connections*); a new connection from a client port that was used shortly before waits 1, 3 or 7 s (the server still holds the closed connection); and flashing or restarting the server takes tens of seconds (start-up plus the discovery window of 10 s).
- When the page gets no answer from the server for more than 3 s (server gone, or busy with the SD card), everything turns red.
- A tooltip on each mark says the same in words. The round **?** button at the right explains the colours.

##### Record & Play panel

- **Record** (turns red; grayed until Meting Voorbereiden has succeeded, see *Meting Voorbereiden*): each live frame is added to the recording as `{id, count, values, hasLoadcell, loadcellRaw}` per sensor. A disabled sensor is stored as empty data. A new Record discards the previous recording and its Info.
- **Pause** (orange): pauses and resumes recording without losing frames.
- **Stop**: ends the recording and enables Play; Record is grayed again until the next Meting Voorbereiden. Then the dialog for saving follows (see *Saving and loading*): for an Admin the Download dialog ("Recording downloaden"), in Patient Meten (Gebruiker, Onderzoeker) the Opslaan dialog ("Recording opslaan"), on the page Grid Kalibreren no dialog, unless it was already downloaded or saved while paused.
- **Play** (turns green) replays the frames at the 100 ms rate and loops. Press it again to return to live data. **Pause** next to it pauses the playback. On Play, if no sensor is selected, the first enabled sensor with data is selected, and then circle 0, so the recording chart appears at once. While playing, a slider shows and sets the position.
- **Arrow keys** (since 2026-11-14, `recKeyDown` in `gridrecchart.js`): while a recording plays or is paused, arrow left / right goes one frame back or on, with Shift ten frames (1 s). A playing recording is paused first, as with a click in the chart. Not while a dialog is open or the focus is in an input field or on a radio button; a click in the chart takes the focus away from those. The slider itself takes part.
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

- **Height of the staircase:** about 1500 g, in steps of about 300 g (since 2026-12-15; before that about 2500 g in steps of 500 g). Two fixed numbers depend on it: `AC_PWL_STEP_THRESHOLD`, the force difference that starts a new tread (120 g, 40% of a step; it was 200 g), and the allowed height of 1200 to 1800 g (`AC_STAIR_MIN_HEIGHT`, `AC_STAIR_MAX_HEIGHT`, check H7). H7 also catches a loadcell that was calibrated with a wrong weight. Recordings from before that date are rejected on H7. The checks H4, H5 and H6 use 20% of the measured mean step.
- **When the button is enabled:** a recording is loaded or finished and is not being recorded, and a preview analysis found at least one sensor with a valid staircase. The preview runs once after loading or Stop.
- **Why it is grayed:** hovering over the grayed button shows the reason after 0.3 s (`acRecalibWhyNot`), one of: no recording yet; the recording is still running (click Stop first); no sensor in the recording has a loadcell; the staircases are too high or too low (H7, with the heights found); or no calibration staircase (11 treads) was found, so it is not a calibration recording. A grayed button gets no mouse events itself, so a `span` around it shows the text with the page's own tooltip (`data-tip`, `acRecalibTip`).
- **Result:** every circle that passes the checks gets new knots (raw→gram, `pwl`) and the new global version number; the other circles keep theirs. If no circle passes, nothing changes.
- **Timestamp per sensor array:** every module in which at least one circle was updated gets the time of the run (`calibratedAt`). A module without an updated circle, or one that is not in the recording, keeps its old time.
- **After a successful run:** the calibration date is set, and the recording is tagged as a calibration recording (in its meta, so a download or save carries the new calibration). The recording then counts as new content for the "already downloaded" check.
- **Result panel** (teal): the version and date, per module the number of circles ok / overgeslagen / niet belast, a **Details** table with the reason or the knots per circle, and **Sluiten**.
- **Round numbers (version bytes):** each circle has a byte 0..255: the number of the round in which it was last calibrated (0 = never); the global round number is the highest. At 255 all bytes are reduced by 128 first. kalibratie_check shows how many rounds a circle missed. **The SD card decides the numbers** (since 2026-11-13): they are assigned when the sensor grid calibration is saved on the card, see *Calibration files*. What the browser shows right after a Herkalibreer is provisional until then.
- **After a run that changed the calibration** (`calAfterRecalib`):
  - **Onderzoeker** (page Grid Kalibreren): the loadcell calibration for the grid calibration and the sensor grid calibration go to the SD card at once, without a question. Only the sensors in which this run updated a circle are taken from the browser; the other sensors stay on the card as they are. A dialog "Kalibratie opgeslagen" lists what was saved, with the round ("ronde 3: 3 cirkels bijgewerkt"); "Kalibratie niet opgeslagen" gives the reason per file, and says that the new calibration then only applies in this browser.
  - **Admin**: nothing is saved automatically. A dialog "Herinnering" says so ("Voor de admin-rol wordt na herkalibratie niet automatisch Opslaan SensorgridKalibratie en Opslaan Loadcelcal_voor_gridcal uitgevoerd."); a click on it closes it.
- **Use:** the knots are what Norm AutoCal shows, and they travel with every meta, recording and snapshot file.

##### Snapshot panel

**Snapshot** stores the current values of all enabled sensors as one frame. These are the EMA-filtered raw values (`emaRawValues`, Value Filter), so a snapshot shows what was on screen. It works on live data and on a playing recording.

The loadcell is stored as `loadcellRaw`, the raw value that belongs to the filtered gram shown at that moment. On replay the gram follows from the tare and scale in the meta, so a replay shows the same gram. Older files still hold a `loadcellGram`, which is shown as it is.

- **Clear Snapshots** discards the series and leaves replay.
- **Download** / **Upload** (pc) and **Opslaan** / **Laden** (SD card): see *Saving and loading*. They are enabled when there is at least one snapshot.
- **Snapshot Replay** shows the snapshots one at a time, with **Step Back**, **Step Forward**, **Goto First**, **Goto Last**, an index display and, from 4 snapshots, a slider. **Stop Snapshot Replay** returns to live data or to the playing recording.
- **Snapshots: <n>** shows the count. **Snapshots Info** shows the patient-ID (or "Geen patient-meting") and the note, once known.

**Note per snapshot** (since 2026-11-13). The last row of the panel is a text field (at most 200 characters) for an optional note that belongs to one snapshot:
- Without snapshots the field is grayed ("Maak eerst een snapshot").
- While snapshots are taken (Patient Meten, Grid Kalibreren, Meting Bekijken, Grid View) it belongs to the **last** snapshot ("Notitie bij laatste snapshot:"). A new snapshot empties the field; the earlier note stays with its snapshot.
- During a Snapshot Replay (Admin) it belongs to the **shown** snapshot ("Notitie bij deze snapshot:") and can be edited there.
- In Snapshots Bekijken it shows the note of the shown snapshot, read-only.
- The note is the field `note` of the frame in the file (absent when empty), so Opslaan and Download carry it and Laden and Upload bring it back. Older files simply have none.
- Changing a note makes the series unsaved again, like a new snapshot. A series that was loaded from the SD card cannot be saved there again after a change (no overwriting); Download still works.

**Recording-snapshots** (`gridrecplay.js`, since 2026-11-14). A snapshot taken while a recording runs (state `recording` or `paused`) is also kept in the recording. Only the index of the measurement and the note are kept, because the values are in the recording already.
- **In the page:** `recSnaps`, a list of `{index, snap}` in the order of the recording: `index` is the index in `recFrames`, `snap` the snapshot frame in `snapFrames` (its `note` can still change). After loading a file the entries are `{index, note}`.
- **Which index:** for the button Snapshot the last recorded frame; for the button on a sensor the frame that carries the request, which is added to the recording right after (`snapTake(true)` from `applyFrame`).
- **In the file:** `recordingSnapshots: [{index, note}]` in the meta, so at the end of the JSON; `note` is left out when empty, the list when there are none. Loading (`recSnapsFromMeta`) drops entries that cannot belong to the recording and sorts by index. Files from before this simply have none.
- **Record** and loading a recording start a new list. **Clear Snapshots** removes the ones taken during this recording, not those of a loaded file.
- **The bar** (`#recSnapRow`, purple, under the chart): there whenever a recording is played (Meting Bekijken, Play on Grid Kalibreren, Grid View), also without snapshots ("Deze recording heeft geen snapshots."). It is not hidden by the Panels checkbox Snapshots. **Step Back**, **Step Forward**, **Goto First** and **Goto Last** (`recSnapGoto`) pause the recording and jump to the measurement of that snapshot (`playIdx = index + 1`); Step Back and Step Forward count from the shown measurement. While the shown measurement is that of a snapshot, the bar shows "Snapshot 2 van 3" and its note.
- **The chart:** a red tick on the x axis for each of them, in the overview and in the zoomed part; the one of the shown measurement is longer (`recChartLayout.snapTicks`).
- **Also:** the text next to the buttons counts them while recording ("Recording: 120 frames · 2 snapshots"), the save and download dialog of a recording says they are kept in it, and Info shows the count.
- **The series of snapshots itself is as before, for an Admin:** it is saved and loaded on its own, and a snapshot taken while a recording is played belongs to that series only.
- **Unsaved or not** (`snapUnsaved`, `snapsInSavedRec`): when every snapshot on the page is a recording-snapshot of the current recording, and that recording was saved or downloaded with exactly these snapshots and notes (`MI_REC.snapSig`), the page does not ask about unsaved snapshots. A note changed after saving makes them unsaved again. This matters for an Admin only; see below for the other roles.

**Snapshots for a Gebruiker and an Onderzoeker** (since 2026-11-14). The user decided that saving and viewing snapshots on their own is not interesting for these two roles for now: their snapshots exist only as part of a recording.
- **No page Snapshots Bekijken.** Its entry in `USER_MODES` (`account.js`) has `off: true`, so `accModes` leaves it out: not in the navigation bar, not on Home, and the address `?mode=snapshots` or a remembered last choice ends on Home. The code of the page is still there; taking `off` away brings it back.
- **No Opslaan in the snapshot panel** (classes `hide-meten hide-bekijken hide-snapshots`).
- **Patient Meten and Grid Kalibreren: usable from Record to Stop only** (`snapLocked`, `gridsnapshot.js`: `userMode === 'meten'` and the state is not `recording` or `paused`). Outside that Snapshot, Clear Snapshots and the note field are grayed, `snapTake` does nothing (also for the button on a sensor) and a note cannot be changed. That includes playing the recording just made on Grid Kalibreren.
- **The reason on a hover.** A grayed control gets no mouse events itself, so each of the three is inside a span `.snap-wrap`, which carries the reason as `data-tip` with a wait of 0.3 s (`snapLockSync`), the way Record does it: "Snapshots maakt u tijdens een opname: van Record tot Stop. Ze worden met de opname bewaard."
- **Record starts without the snapshots of the recording before** (`snapNewRecording`). After Stop the count stays on the page until the next Record.
- **Meting Bekijken:** the snapshot panel and the Panels group are hidden; the bar of the recording-snapshots is where these roles see their snapshots.
- **Leaving the page:** `snapUnsaved()` is false for them, so only the recording counts.
- **An Admin keeps everything** in the Grid View: snapshots outside a recording, Opslaan and Laden, Download and Upload, Snapshot Replay.

##### Saving and loading: dialogs and files

**Files.** A recording or snapshot file is a JSON array of frames followed by one `{"__meta__": {...}}` element:
- `version: 2`;
- `global`: display settings, filters, chart settings, calibration date and version;
- `sensors`: per sensor the enabled flag, offsets, SumCap / IndivCap data, auto-calibration knots, versions and log with `calibratedAt`, and the loadcell tare, scale and known weight with `lcCalibratedAt`;
- `fileType`: `'recording'` or `'snapshots'`;
- `measurement`: `{type: 'patient' | 'calibration' | 'other', patientId, note}`;
- for a calibration recording, `recording: {kind: 'calibration', calibratedAt, tool, version}`;
- for a recording with snapshots taken while it was recorded, `recordingSnapshots: [{index, note}]` (see *Recording-snapshots*).

A snapshot frame can also carry `note`, the note of that snapshot (see *Snapshot panel*).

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
- Recording, for an Admin only: "Wat voor recording is dit?" with **Het is een patient meting**, **Het is een kalibratiemeting** (met de 3D printer) and **Afbreken**. For a Gebruiker or Onderzoeker a recording is always a patient measurement, so this question is skipped and the dialog for a patient measurement opens at once (since 2026-11-12). On the page Grid Kalibreren (Onderzoeker) it is always a calibration recording, and that dialog opens at once.
- Snapshots: "Is dit een patient-meting?" with **Ja**, **Nee** and **Afbreken**, for an Admin and an Onderzoeker. For a Gebruiker the question is skipped and the dialog for a patient measurement opens at once (since 2026-11-14): what a Gebruiker saves always belongs to a patient, and snapshots without a patient-ID (`snapshots_andere`) could not be loaded by a Gebruiker anyway. To try something out, a Gebruiker uses a test patient (`zzz-`).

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
- If the other one exists, Upload and Laden first ask "Weet u het zeker?". When it is not saved yet, the question adds "Die is nog niet gedownload." (in a user mode: "Die is nog niet opgeslagen.").
- The other one is only removed once the load succeeds, so cancelling leaves it in place.

##### SD card (Opslaan / Laden)

The server stores recordings and snapshots on its microSD card (`crt_SdStore.h`). A Gebruiker therefore never handles files on a pc, and files cannot end up in the wrong patient folder there.

**Taking the card out and putting it back (since 2026-11-17).** The card can be taken out while the server runs, for example to copy new manuals onto it with a pc, and put back without a restart.

- Before every use of the card (`ensureMounted` in `crt_SdStore.h`: a list, a file, a save, a manual page or one of its images) the server asks the card whether it still answers (`ISdCard::isResponding`, one short command, CMD13). On the 74LVC125A module (SPI) a card that is ready answers with 0.
- A card that was out has lost its power and with that its initialisation: it does not answer until it is initialised again. Then the server unmounts and mounts again at once, and goes on with the request. That takes about 1.5 s once.
- Unmounting is needed, a new initialisation under the old mount would not do: FAT keeps sectors of the card as it was in memory, and the card may have changed in the pc.
- With no card in the slot the mount fails and the request gets "Geen SD-kaart gevonden."; after that the server looks for a card at most every 5 s, on a request that needs it.
- Before this, the server only knew "mounted once": after a swap every file action failed (a manual page said "Het bestand staat niet op de SD-kaart.") until the server was restarted.
- The SPI driver does not use `sdmmc_get_status()` of ESP-IDF for this: over SPI it does not look at the first answer byte, so a card that answers "idle" counts as fine. The SDIO driver of the Adafruit board does use it (there a card that lost its power does not answer at all), and looks at the `DET` pin first.
- A card taken out *during* a save makes that save fail with its own message; the file on the pc of an Onderzoeker is there anyway.

**Folder structure** (created at mount; a patient folder at its first save):

```
/sdcard
├── current_state/              the current calibration (written by an Admin or Onderzoeker)
│   ├── loadcellen_voor_gridKalibratie.json      the loadcells used to calibrate the sensor grids
│   ├── loadcellen_voor_gridKalibratie.json.bak  the previous version
│   ├── loadcellen_voor_patientMeting.json       the loadcells of a patient measurement
│   ├── loadCellKalibratie.json                  the single loadcell file from before 2026-11-15 (still read, never written)
│   ├── sensorgridKalibratie.json
│   └── sensorgridKalibratie.json.bak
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
- `current_state/` holds the two calibration files of *Calibration files* below. Only these are replaced on saving.
- **No overwriting:** a recording or snapshot file is written once and never replaced. Saving a name that already exists is refused ("Dit bestand staat al op de SD-kaart; opnieuw opslaan wordt niet ondersteund."). Content that was saved to or loaded from the card answers Opslaan at once with "Deze recording staat al op de SD-kaart (<name>)"; new frames or a new snapshot make it new content again.

**Opslaan**: the kind question and the dialog as above, then the file goes to the server (`POST /api/sd/save`, multipart).
- The server streams it to `<name>.tmp` and renames it when complete, so a power cut never leaves a half file under the real name.
- Success shows "opgeslagen op de SD-kaart" under the button. A failure shows "Opslaan mislukt" with the reason (no card, name exists, card full).
- **Onderzoeker: Opslaan also downloads.** An Onderzoeker has no Download button; Opslaan of a recording or of snapshots also hands the same file, under the same name, to the browser as a download. This happens at the click, before the answer of the server, because a browser may block a download that comes later. So when saving on the card fails, the pc copy is there anyway; the message then adds "Het bestand is wel naar uw pc gedownload (<name>)." and the content counts as downloaded for the leave check.

**Laden**:
- A Gebruiker or Onderzoeker pastes name + patient-ID, and the list of that patient's recordings (or snapshots) appears below, newest first, with date-time and size.
- Exception: for a recording on Meting Bekijken an Onderzoeker first chooses between **Een patient meting** and **Een kalibratiemeting** (`sdLoadDialog`); the second lists the folder `kalibraties`. For snapshots on Snapshots Bekijken an Onderzoeker chooses between **Een patient meting** and **Een andere meting** (folder `snapshots_andere`), as an Admin does (since 2026-11-14).
- An Admin first chooses: a patient measurement, a calibration recording (record panel) or another snapshot series (snapshot panel).
- Clicking a file loads it like an upload.

**API** (every call needs a login):

| Call | Result |
|---|---|
| `GET /api/sd/status` | `{"ok":true,"mounted":bool}` |
| `GET /api/sd/list?dir=<folder>` | `{"ok":true,"files":[{"name","size"}]}`; a patient without files gives an empty list |
| `GET /api/sd/file?path=<folder>/<name>` | the file |
| `POST /api/sd/save?path=<folder>/<name>` | multipart upload; `{"ok":true}` or `{"ok":false,"error"}` with 400/401/409/500/503 |

A Gebruiker can only list and read `patientmetingen`. `current_state` can be read by every role (Patient Meten and Grid Kalibreren load it when they open) and written by an Admin or an Onderzoeker (Herkalibreer saves the calibration); a save there replaces the file and keeps the previous version as `<name>.bak`, which is also what a read falls back to if the file itself is missing. An Onderzoeker is allowed more by the server (as before), but the page only offers patient measurements. Download and Upload to and from the pc never touch the server; in a user mode they are only hidden.

**Hardware and configuration:**
- **Two boards, one interface (since 2026-11-30).** `SdStore` works with a `crt::ISdCard&` (`libs/SdCard`) and with ordinary file paths under `/sdcard`. Which microSD board is connected is chosen at the top of `crt_ServerNode.h`, with exactly one of two defines; the pins of each are in that file. See `libs/SdCard/doc/SdCard.md`.
  - `SERVER_SDCARD_SPI_LVC125A`: the 5V module with AMS1117 + 74LVC125A, driver `SdCardSpiLvc125a` (`libs/SdCard_SpiLvc125a`; until 2026-11-30 `SdCard` in `apps/hello_simcard`). CS GPIO10, MOSI GPIO11, SCLK GPIO12, MISO GPIO13 (SPI2 IO_MUX pins), fed from 5V, 20 MHz.
  - `SERVER_SDCARD_SDIO_ADAFRUIT4682`: the Adafruit 4682 breakout, driver `SdCardSdioAdafruit4682` (`libs/SdCard_SdioAdafruit4682`), SDIO with 4 data lines. CLK GPIO12, CMD GPIO11, D0 GPIO13, D1 GPIO14, DAT2 GPIO9, D3 GPIO10, DET GPIO8, **fed from 3V3, never 5V**; 40 MHz, or 20 MHz when the card does not manage that. **This one is chosen in the source since 2026-11-30**, because the server then ran on the second devkit, which has this board. The first devkit, with the 74LVC125A module, needs the other define before it is flashed.
  - The Adafruit board also works with the SPI define: its `CLK`, `CMD` (`SI`), `D0` (`SO`) and `D3` (`CS`) are on the four SPI pins. That is how the server ran on it for a while on 2026-11-30, without anyone noticing: the card then goes over SPI at 20 MHz, not over four data lines.
- **TCP buffers (since 2026-11-30).** `sdkconfig.server` (and `sdkconfig.server.defaults`, for a new configuration): `CONFIG_LWIP_TCP_SND_BUF_DEFAULT=32768`, `CONFIG_LWIP_TCP_WND_DEFAULT=32768`, `CONFIG_LWIP_TCP_RECVMBOX_SIZE=32` (were 5760, 5760 and 6, the defaults of ESP-IDF). With the defaults at most four packets are on their way at a time, and loading a 4 MB recording through the hotspot took 8.2 s ("Content Download" in the browser, about 500 kB/s). With the larger buffers and the card over SDIO (both changed in the same build): **4.1 MB in 4.11 s, about 1 MB/s** (measured by the user, 2026-11-30). Which of the two changes gave how much has not been separated. The card itself reads at about 4.7 MB/s in the test app, so the transfer is still what limits loading. `sdkconfig.server` is not in git; the defaults file is.
- **Compiler and WiFi settings for throughput (since 2026-11-30, the step after the TCP buffers).** In `sdkconfig.server` and `sdkconfig.server.defaults`: `CONFIG_COMPILER_OPTIMIZATION_PERF=y` (`-O2`; it was the default, `-Og`), `CONFIG_ESP_WIFI_TX_BA_WIN=12` and `CONFIG_ESP_WIFI_RX_BA_WIN=12` (were 6; ESP-IDF names 9 to 12 for throughput tests), `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM=16` (was 10; ESP-IDF: at least the RX window) and `CONFIG_LWIP_IRAM_OPTIMIZATION=y`. The dynamic WiFi buffers (32) are unchanged.
  - **CPU clock 240 MHz** instead of 160 (`CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y`, asked for by the user after the step above): more throughput, more current. The start-up log shows `cpu freq: 240000000 Hz`.
  - Loading a recording of about 4 MB through the hotspot ("Content Download" in the browser, measured by the user on the devkit with the Adafruit board):

    | build | time | about |
    |---|---|---|
    | SPI driver, default TCP buffers | 8.16 s (4 MB) | 0.5 MB/s |
    | SDIO driver, TCP buffers 32768 | 4.11 s (4.1 MB) | 1.0 MB/s |
    | + `-O2`, WiFi windows, lwIP in IRAM | 3.31 s (4.2 MB) | 1.3 MB/s |
    | + 240 MHz | 2.9 s (4.2 MB) | 1.4 MB/s |

  - **The sensor nodes are built for 240 MHz too (since 2026-11-30)**: `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y` in `sdkconfig.sensor` and `sdkconfig.sensor.defaults`; nothing else of the sensor configuration changed (it keeps `-Og` and the default buffers). The waits of the measurement do not depend on the CPU clock: `RealMeasurement::measure` waits on `micros()` (settling 700 us, the conversion time, and the padding of each column to a fixed cycle), the I2C (400 kHz) and SPI (1 MHz) clocks come from the peripheral clock, and the HX711 is clocked with `delayMicroseconds(1)`, whose pulses stay within what the HX711 allows. What does change: the code between the waits is done sooner, so there is more margin before a wait is overrun. This was read in the code and the sensor build succeeds; **it has not run on a sensor node**, so that the measured values and the loadcell values are the same as at 160 MHz has not been seen.

  - With `-O2` the file `TFT_eSPI.cpp` (a library from outside, compiled into every build) stops the build on `array-bounds` warnings; `main/CMakeLists.txt` switches that warning off for that one file.
  - The test apps of the SD card boards share `sdkconfig.server`, so they are built with `-O2` from now on too; the speeds in their documents were measured with `-Og`.
  - Seen on the device after flashing: it starts, serves pages, free heap 194 kB (197.5 kB before), the same at 240 MHz.
- **After a change of board choice: take the power off once.** A card that was used over SPI stays in SPI mode until it loses its power; a reset of the ESP32 or flashing does not do that. Seen on 2026-11-30: the first build with the SDIO driver, flashed over a build with the SPI driver, said "Geen SD-kaart gevonden" until the card was taken out and put back. That it was this and not something else is reasoning from how SD cards work; it was not tried a second time. After an ordinary reset with the SDIO build the card mounts without being taken out (tried by the user).
  - The same FAT32 card works in both boards.
- **Files are read with `open` / `read`, not `fopen` / `fread` (since 2026-11-30).** `fread` fetches a file through the buffer of the C library, 128 bytes at a time with this configuration, and that held reading back to about 680 kB/s whatever the board. With `read` (`SdCardFiles::readFully`, 4 kB per call) the test app of the Adafruit board went from 674 to 4771 kB/s. The three places that read a file use it: loading a file (`/api/sd/file`), a manual page and an image of a manual. Saving still uses `fwrite`, which passes large pieces on directly. Built; not yet run on the server, and what it gains there (with WiFi in between, and on the 74LVC125A module) has not been measured.
- Measured with the test app of the 74LVC125A module, while it still read with `fread`: about 660 kB/s writing and 680 kB/s reading, so a 5 MB recording takes about 8 s. During a save or load the server does not poll the sensors, so a long save can turn the sensor status bar red for a moment.
- A missing card is not fatal: the API answers "Geen SD-kaart gevonden." (503), and the server looks for a card again on later requests (at most every 5 s).
- `sdkconfig.server`: long file names (`CONFIG_FATFS_LFN_HEAP`, `MAX_LFN=255`), and a main task stack of 8192 bytes (`CONFIG_ESP_MAIN_TASK_STACK_SIZE`). The default 3584 overflowed while mounting the card, because `setup()`, `loop()` and the web handlers run on that task.

**Backup:** the card is the only copy of what a Gebruiker saves. An Admin should copy it regularly (Laden + Download, or the card itself in a card reader). What an Onderzoeker saves is also on the pc of that Onderzoeker (Opslaan downloads it too).

##### Page settings and meta

The settings and calibrations of the Grid View live **in the browser**, per pc and per browser:

| What | Where |
|---|---|
| Sensor Value, Kleurnormalisatie and both maxima, Display, Stats/Value Filter, Enable Sensor, SumCap data (`maxSumCaptured`, `avResidualNoiseSum`, Calibrate Sum Grams), loadcell tare/scale/known weight, chart zoom, single y-axis and y-clip | cookies `gv*` and `lc*` (365 days) |
| Manual circle calibration (IndivCaps) and the auto-calibration (knots, version bytes and log per sensor; calibration date and global version) | localStorage `gvIndivCaps<id>`, `gvPwl<id>`, `gvCalVer<id>`, `gvCalLog<id>`, `gvCalibDate`, `gvCalibVersion` |
| Calibration timestamps: last Calibrate per loadcell, last recalibration per sensor array | cookie `lcCalAt<id>`, localStorage `gvCalAt<id>` |
| Last user mode (Gebruiker, Onderzoeker) | localStorage `sgUserMode` |
| Panels checkboxes | localStorage `gvPanelpnCal`, `gvPanelpnRec`, `gvPanelpnSnap`, `gvPanelpnSs`, `gvPanelpnSv` |
| Offsets of Remove Offset / Meting Voorbereiden | page memory only (and in the meta of saved recordings and in saved snapshots) |

- **Download Meta** saves all of this except the user mode (meta version 2, plus the offsets) as `gridmeta_<datetime>.json`. **Upload Meta** applies such a file and stores it in the cookies and localStorage.
- Every recording and snapshot file carries the same meta. Loading one therefore also replaces the calibration in this browser.
- The calibration can also be kept centrally on the SD card, as separate files: see *Calibration files* below.
- **Timestamps:** a meta, recording or snapshot file carries `lcCalibratedAt` and `calibratedAt` per sensor. Loading a file takes them over together with the calibration values; a file from before 2026-11-12 has none, and the time then becomes unknown.

**Calibration files (Admin).** Left of Upload Meta / Download Meta an Admin has twelve buttons (`gridcalfiles.js`), in six groups of two: per kind first the pc, then the SD card. The two loadcell calibrations are on the first row, the sensor grid calibration below them.

| | pc | SD card (`current_state/`) |
|---|---|---|
| Loadcell calibration for the grid calibration | **Upload Loadcelcal_voor_gridcal**, **Download Loadcelcal_voor_gridcal** (`loadcellen_voor_gridKalibratie_<datetime>.json`) | **Laden Loadcelcal_voor_gridcal**, **Opslaan Loadcelcal_voor_gridcal** (`loadcellen_voor_gridKalibratie.json`) |
| Loadcell calibration for the patient measurement | **Upload Loadcelcal_voor_patientmeting**, **Download Loadcelcal_voor_patientmeting** (`loadcellen_voor_patientMeting_<datetime>.json`) | **Laden Loadcelcal_voor_patientmeting**, **Opslaan Loadcelcal_voor_patientmeting** (`loadcellen_voor_patientMeting.json`) |
| Sensor grid calibration | **Upload SensorgridKalibratie**, **Download SensorgridKalibratie** (`sensorgridKalibratie_<datetime>.json`) | **Laden SensorgridKalibratie**, **Opslaan SensorgridKalibratie** (`sensorgridKalibratie.json`) |

- **Two loadcell calibrations (since 2026-11-15).** A sensor grid can have two different loadcells: the one of the 3D printer that calibrates the grid, and the one that is used when a patient is measured. So there are two files, `fileType: 'loadcellKalibratieGrid'` and `'loadcellKalibratiePatient'`, with the same contents: per sensor `lcTareOffset`, `lcScale`, `lcKnown` (the known weight) and `lcCalibratedAt`, the time of the last **Calibrate** of that loadcell (Tare does not set it: Meting Voorbereiden measures the tare for every recording, the scale is what ages).
  - The page holds one loadcell calibration at a time (`sensors[id].lc...`): the one of its page. Grid Kalibreren uses the grid one, Patient Meten the patient one (`calPageLcKind`). An Admin loads and saves either of them with the buttons.
  - **The file from before the split**, `loadCellKalibratie.json` (`fileType: 'loadcellKalibratie'`): while one of the two new files is not on the card yet, that old file is read in its place (`calFetchText`), and it is accepted by both kinds on an upload. It is never written again: the first save of a kind creates the new file, with the other sensors taken over from the old one.
  - A file of the other loadcell kind is refused, with the buttons to use.
- **Sensor grid file** (`fileType: 'sensorgridKalibratie'`): `global.calibDate` and `global.calibVersion`, and per sensor array `calibratedAt` (the last recalibration that updated a circle of that array), the auto-calibration (`pwl`, `calVer`, `calLog`) and the manual calibration (`indivCaps`, `calGrams`, `maxSumCaptured`, `avResidualNoiseSum`).
- Both also carry `version: 1` and `savedAt`. Times are ISO (UTC); `null` means unknown. The field names are those of the meta, and a file is applied with `applyMetaState`, restricted to the fields of its own kind: a loadcell file cannot change the sensor grid calibration or any setting, and the other way round.
- **Upload / Laden** apply the file to this browser at once, and then show a dialog with per sensor what now applies and its timestamp. A file of the wrong kind is refused, with a hint (the other buttons, or Upload Meta). Laden without a file on the card says so.
- **Opslaan** first shows what will be written (per sensor, with the timestamps) and asks **Ja, opslaan** / **Afbreken**, because it replaces the file on the card. The previous version stays there as `<name>.bak`.

**Automatic loading (since 2026-11-13).** When the page **Patient Meten** or **Grid Kalibreren** opens, for every role, it first loads two files from the SD card (`calAutoLoad` in `gridcalfiles.js`): the sensor grid calibration, then the loadcell calibration of that page. This is what the two Laden buttons of the Admin do, but without a dialog when it works.
- The page starts from the cookies and localStorage of the browser as before; the files from the card then replace the calibration (and store it in this browser). Live measurements are only fetched once this is done (`pageReady`), so nothing is shown or recorded with the old calibration.
- **Kalibratie Details:** at the right of the row with Meting Voorbereiden, directly below the controls, is a small button **Kalibratie Details** (`calAutoInfo`). On the Grid View of the Admin, where nothing is loaded automatically, its dialog "Kalibratie in deze browser" shows the calibration that applies in the browser at that moment. On Patient Meten and Grid Kalibreren its dialog shows what was loaded when the page opened: per file when it was put on the card, and per sensor what came from it (the number of calibrated circles with the time of the last recalibration; the tare and scale with the time of the last Calibrate, or "loadcell niet gekalibreerd"). A file that could not be loaded is listed there with the reason; a loadcell file that is not on the card yet is named as such.
- What cannot be loaded is reported in a dialog "Kalibratie niet geladen", per file with the reason (no file on the card, no card, wrong kind of file, no connection; a request without an answer is given up after 15 s). For the sensor grid calibration the calibration of this browser then stays in use.
- **For the loadcells the card decides** (since 2026-11-15): before the file is applied every loadcell is set to not calibrated (`calLcReset`), so a sensor that is not in the file, a file that is not there, and a file that cannot be read all leave the loadcell not calibrated. What the browser still held may belong to the other page. A loadcell file that is not on the card (and no old file either) is no error: nothing has been calibrated yet.
- The Grid View of the Admin, Meting Bekijken and Snapshots Bekijken do not load them: an Admin uses the buttons, and the viewing pages take the calibration from the file that is viewed.
- **Consequence:** on these two pages the card is the source of the calibration. Herkalibreer druksensoren by an Onderzoeker writes the sensor grid file and the loadcell file for the grid calibration to the card (see *Herkalibreer*). **Calibrate** of a loadcell by an Onderzoeker writes the loadcell file of the page at once (`calAfterLcCalibrate`): only that sensor is taken from the browser, the others stay as they are on the card; a short message under the button says it is saved, a dialog says so when it failed. A Tare alone stays in the browser. An Admin saves with the buttons.
- **One loadcell for all sensor grids** (general setting `sameGridLoadcell`, since 2026-11-17; `gridcalfiles.js`). The page Grid Kalibreren asks the server for the setting when it opens (`calLoadSettings`) and again at every Calibrate, because an Admin can change it meanwhile. Kalibratie Details shows it.
  - **True:** a Calibrate of the loadcell of one sensor is taken over for the other three sensors (`calCopyLc`: tare, scale, known weight and time), and the whole loadcell file for the grid calibration is written ("opgeslagen op de SD-kaart, voor alle sensoren"). And the page warns when more than one sensor sends measurements (`calMultiCheck`, after every round of live data): a dialog "Meerdere sensorgrids aangesloten" with the text the user gave. It comes once; it is armed again after 5 s with at most one sensor, and it never opens over another dialog.
  - **False:** per sensor, as before.
  - **Unknown** (the server did not answer): a Calibrate is saved for that sensor only, and a dialog "Instelling niet opgehaald" says so. No warning.
  - Patient Meten and the Grid View of the Admin do not look at the setting.
- **Meting Voorbereiden checks the loadcells** (`prepRun`, since 2026-11-15), on every page with the button, for each active sensor that sends loadcell measurements:
  - **Not calibrated** (`lcIsCalibrated`: no time of a Calibrate and still the initial scale 1): the preparation fails with "De loadcell is nog niet gekalibreerd. Klik op het vraagteken naast de Kalibreer knop van de loadcell voor informatie hoe je dat kunt doen." and the sensors it is about. A Gebruiker, who has no loadcell panel, reads "... Vraag een Onderzoeker om de loadcell te kalibreren." instead of the second sentence. Nothing is measured and Record stays gray.
  - **Calibrated more than a day ago** (`lcCalOld`; also a calibration without a time, from an older file): first a dialog "Loadcell kalibratie": "De laatste loadcell kalibratie is van <date-time>." (a list per sensor when the times differ), "Is dat acceptabel?", **Ja, ga verder** (the preparation goes on) and **Nee, ik wil eerst een nieuwe kalibratie maken** (nothing is measured).
  - The **?** of the loadcell panel is next to Calibrate (it was next to Tare).

**Round numbers are assigned on the card (since 2026-11-13).** Every save of the sensor grid calibration (Opslaan SensorgridKalibratie, or the automatic save of an Onderzoeker) first reads the file that is on the card and compares per circle (`calNumberRounds` in `gridcalfiles.js`):
- a circle whose knots differ from those on the card gets the next round number (highest number on the card + 1);
- a circle with the same knots keeps the number it has on the card, whatever the browser said;
- a circle without knots is 0; a circle that has knots on the card but no number yet counts as changed;
- if nothing differs, the round number does not move; at 255 everything moves back by 128;
- without a file on the card there is nothing to compare with: the first save keeps the numbers of the browser.
- After the save the page takes over exactly what is on the card, so the browser and the card agree. If the card cannot be read, nothing is written.
- The Opslaan button reports the outcome under the button, for example "opgeslagen op de SD-kaart (ronde 4: 2 cirkels bijgewerkt)".

**Leaving the page.**
- A link in the navigation bar (or the user menu) asks first, with **Ja** / **Nee, afbreken**, when there is data that has been neither downloaded nor saved on the SD card (saved with Opslaan, or loaded from the card):
  - For an Admin and in Patient Meten: "U heeft uw laatste recording / snapshots / recording en snapshots nog niet opgeslagen. Weet u zeker dat u de pagina wilt verlaten?".
  - In Meting Bekijken, only for snapshots: "U heeft nog niet-opgeslagen snapshots. ...".
  - On the page Grid Kalibreren the dialog is "Pagina verlaten" with one line for each thing that is not done yet, then "Weet u het zeker?" and **Ja** / **Nee, blijf op deze pagina**. The lines: "Met deze recording is nog niet geherkalibreerd.", "Deze recording is nog niet opgeslagen." and "De snapshots zijn nog niet opgeslagen.".
- Snapshots that are all kept in a saved recording do not count as unsaved (see *Recording-snapshots*).
- Refreshing or closing the tab then gives the browser's own question.
- **A new recording on the page Grid Kalibreren.** Record while something is not done yet with the current recording first asks "Nieuwe recording": "Een nieuwe recording vervangt de huidige.", the same two recording lines, "Weet u het zeker?", **Ja** / **Nee, afbreken**. On the other pages Record starts at once, as before.
- "Nog niet geherkalibreerd" only counts when it is possible: a calibration staircase was found in the recording (Herkalibreer is enabled) and Herkalibreer has not been run on it. A recalibration changes what a saved file would contain, so after it the recording counts as not saved again.
- The code is in `gridusermode.js`: `kalRecLines`, `leaveLines`, `leaveAsk`, `recordAsk`.

##### Served files

The Grid View is one HTML page with a stylesheet and separate scripts (kept apart because of the page size limit, see *Known limitations*):

| URL | Header | Contents |
|---|---|---|
| `/grid` | `crt_GridHtml.h` | HTML and the core script: state, polling, selection, display modes, meta, leave check |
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
| `/gridcalfiles.js` | `crt_GridCalFiles.h` | calibration files (Admin): Upload / Download / Laden / Opslaan |
| `/gridusermode.js` | `crt_GridUserMode.h` | user modes of Gebruiker and Onderzoeker (`applyUserMode`, `enforceUserMode`), unsaved-data check and the questions before leaving or re-recording, Panels checkboxes |
| `/gridprepare.js` | `crt_GridPrepare.h` | the row below the controls: Meting Voorbereiden with its "?" (`prepInit`, `prepRun`), and Record only after a successful preparation (`prepOk`, `prepSync`) |
| `/gridautocalib.js` | `crt_GridAutoCalib.h` | auto-calibration core (no DOM) |
| `/gridautocalibui.js` | `crt_GridAutoCalibUi.h` | Herkalibreer button, result panel, kalibratie_check |
| `/account.js`, `/account.css` | `crt_AccountHtml.h` | login check, navigation bar, user menu (shared by all pages) |
| `/oeps`, and the guard inside every page | `crt_PageGuard.h` | the page "Oeps, het navigeren mislukte" (`OOPS_HTML`) and the inline page guard (`CRT_PAGE_GUARD`), see *The page guard* |

On the server side: `crt_ServerNode.h` (routes, measurement APIs), `crt_AccountWeb.h` / `crt_AccountStore.h` (accounts, sessions), `crt_SdStore.h` (SD card API; the card driver itself is in `libs/SdCard*`), `crt_HomeHtml.h` (Home), `crt_IndexHtml.h` (`/test`).

### Monitoring serial output

To view diagnostic logs from any device:
```
idf.py -p /dev/ttyACMx monitor
```
(replace `x` with 0, 1, 2, or 3)

Press `Ctrl+]` to exit the monitor.

### Known limitations

#### Page size: the former limit of ~67 KB (solved 2026-11-13)
The pages and scripts are `const char[]` raw literals. They are sent with `server.send_P()`, which writes the literal straight to the client.

Until 2026-11-13 they were sent with `server.send(code, type, const char*)`. That overload first copies the whole text into a `String` on the heap. When no free block of that size is left, the copy is empty and the server answers HTTP 200 with `Content-Length: 0` (the library logs "String cast failed. Use send_P for long arrays"). That was the "limit of about 67 KB" of the Grid page, and it depended on the free heap at that moment, so in principle any page or script could arrive empty.

Verified on the device: with `send_P` a Grid page padded to 89,037 bytes arrives complete. The Grid View HTML with its core script (`GRID_HTML`, `crt_GridHtml.h`) is 64,022 bytes as served; it no longer has to stay below a limit. New features still go into a separate script, to keep `crt_GridHtml.h` readable.

#### Loadcell presence is detected at boot
`hasLoadcell` (and so the loadcell square of the sensor status bar) reflects whether the sensor found an HX711 when it started. A loadcell unplugged while the sensor runs is still reported until the sensor restarts.

#### Settings per browser
Calibrations and display settings are stored in the browser (see *Page settings and meta*). Another pc or browser starts without them until a meta, recording or snapshot file is loaded there.
