# server_v8

## Summary
Server node app for the sensorgrid. Runs a WiFi access point and actively polls sensor nodes for data using ESP-NOW. Operates a state machine: first discovers and registers all 3 expected sensors, then polls them in round-robin order. Each sensor responds with 128 uint16_t measurements plus an optional loadcell appendix (multi-packet reassembly, 2 packets per sensor). The server caches all measurements and loadcell data per sensor and serves a multi-page web interface: a dashboard showing the first measurement per sensor, a grid visualization page with hex-packed circle grids (or 3D WebGL surface), histograms, EMA-filtered statistics, running plots, loadcell weight display, per-sensor/per-circle calibration panels, and radio groups for the circle value (Raw, Norm SumCap, Norm IndivCap, Norm AutoCal), the color normalization (Normalised, or MaxFixed with separate raw and gram maxima) and the display (Grays, Colors). JSON APIs serve both summary and per-sensor measurement data including loadcell fields. Flashes the onboard LED when any sensor is missing.

## Object Model

![server_v8 object model](img/server_v8_object_model.svg)

### Object List

| Object | Stereotype | Responsibility |
|--------|-----------|---------------|
| **ServerNode** | control | Orchestrates the server: runs the DISCOVERING/POLLING/WAITING_DATA state machine, manages sensor registration, sends POLL requests, reassembles multi-packet DATA responses into measurement arrays, handles sensor recovery, controls the LED, and serves the web dashboard. |
| **WiFi** | boundary | Represents the ESP32-S3 WiFi hardware in AP+STA mode. Provides the access point that web clients connect to and the channel for ESP-NOW communication. |
| **EspNow** | boundary | Represents the ESP-NOW protocol layer. Broadcasts DISCOVER, sends unicast POLL to sensors, and receives REGISTER and DATA messages via callback. |
| **WebServer** | boundary | Represents the HTTP server. Serves the HTML dashboard on `/`, the grid visualization on `/grid`, the sensor summary JSON API on `/api/sensors`, per-sensor measurement JSON APIs on `/api/measurements/{1..4}`, and the combined measurement endpoint `/api/allmeasurements`. |

## Call Trees

### init()
- ! init()
  - ! neopixelWrite(RGB_BUILTIN, 0, 0, 0)
  - ! WiFi.mode(WIFI_AP_STA)
  - ! WiFi.softAP(ssid, pass, channel)
  - ! server.on("/", handleRoot)
  - ! server.on("/grid", handleGrid)
  - ! server.on("/api/sensors", handleApiSensors)
  - ! server.on("/api/measurements/{1..4}", handleApiMeasurements)
  - ! server.on("/api/allmeasurements", handleApiAllMeasurements)
  - ! server.onNotFound(handleNotFound)
  - ! server.begin()
  - ! esp_now_init()
  - ! esp_now_register_recv_cb(onDataRecv)
  - ! esp_now_register_send_cb(onDataSent)
  - ! esp_now_add_peer(broadcastPeer)

### update()
- ! update()
  - ! server.handleClient()
    - ? server.send(INDEX_HTML)
    - ? server.send(GRID_HTML)
    - ? handleApiSensors()
      - ! server.send(json)
    - ? handleApiMeasurements(sensorId)
      - ! server.send(json)
    - ? handleApiAllMeasurements()
      - ! server.send(json)
    - ? server.send(404, "Not found")
  - ! updateLed()
    - ? neopixelWrite(red/off)
  - ? handleDiscovering()
    - ! processRegister()
    - ? broadcastDiscover()
  - ? handlePolling()
    - ! processRegister()
    - ? broadcastDiscover()
    - ! ensureSensorPeer(id)
    - ! esp_now_send(PollPacket)
  - ? handleWaitingData()
    - ! processRegister()
    - ? memcpy(sensors[id].measurements, reassemblyBuffer) — store measurement array
    - ? retryPoll(id)
    - ? markUnregistered(id)

### onDataRecv() (ESP-NOW callback)
- ! onDataRecv(info, data, len)
  - ? set newRegisterReceived + register data
  - ? reassemble multi-packet DATA into reassemblyBuffer
  - ? set newDataReceived when all packets received

## First login and the root admin password

- **First login on a devkit that never ran the server:** user name `admin`, password `geheim`. Right after logging in a new password must be chosen.
- **The accounts are not on the SD card.** They are stored in the flash memory of the devkit (NVS, namespace `accounts`). So:
  - another or an empty SD card changes nothing about who can log in;
  - another devkit starts with only `admin` / `geheim`: accounts made on the first devkit are not on it;
  - flashing a new build keeps the accounts (only the bootloader, the app and the partition table are written).
- **Own admin password lost:** restart the device, wait until it has started, and then, within the first 10 seconds, hold `BOOT` for 2 seconds. The LED turns blue briefly and `geheim` applies again, with a forced change at the next login. Do not hold `BOOT` while the chip comes out of reset: that starts the ROM download mode instead.

More about accounts and roles: [sensorgrid_v8.md](../../docs/sensorgrid_v8/sensorgrid_v8.md), "Login and user accounts".

## Known Limitations

### Grid HTML page size limit (~67 KB)
The grid visualization page (`crt_GridHtml.h`) is served as a single `const char[]` raw literal via `server.send()`. When the HTML exceeds approximately 67 KB, the ESP32-S3 WebServer silently fails: it returns HTTP 200 with `Content-Length: 0` (empty body). This was confirmed by adding a 20 KB padding comment to the HTML and observing the failure in Chrome DevTools.

The exact threshold depends on available heap at the time of the request. The current working size is ~66.5 KB. To stay within the limit, non-essential JS comments were removed during phase 6f to make room for new features. Future additions to the grid page should account for this constraint — either by trimming existing code or by switching to chunked transfer encoding / serving the page from SPIFFS/LittleFS.
