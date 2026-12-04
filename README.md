# MeghPatra

*MeghPatra* (MAY-gh pa-tra) is Hindi and Sanskrit for "a letter from the clouds"; *patra* also
means a leaf or sheet of paper.


**A weather station on e-paper.** An ESP8266 and a Waveshare 4.3" e-paper display show the current
conditions, the next 8 hours and the next 7 days, refreshed every 30 minutes. The forecast comes
from [Open-Meteo](https://open-meteo.com), so you need no API key and no account. Setup is done from your phone: scan the QR code on the
screen and fill in a web form.

![MeghPatra screen](docs/screen.png)

<sub>Rendered with the desktop preview (`tools/preview`). On the device, text uses the display's built-in font.</sub>

## Features

- **Now:** temperature, feels-like, humidity, UV index, wind speed and direction, sunrise and sunset
- **Next 8 hours:** icon, temperature, chance of rain, wind
- **Next 7 days:** icon, high and low, chance of rain, max wind
- **Icons for every WMO weather code** ([sheet below](#weather-icons)), with night versions (moon) after sunset
- **Pure black on white** with thick strokes for maximum contrast on e-paper
- **Setup without code changes:** on first boot it opens a WiFi hotspot and shows QR codes for joining it and opening the settings page
- **Settings over your LAN:** browse to the IP shown in the header (password protected) to change WiFi, location or °C / °F
- **Robust:** retries WiFi, falls back to setup mode, backs off exponentially when the API is unreachable

## Hardware

| Part | Notes |
|------|-------|
| NodeMCU v3 (ESP8266, ESP-12E) | any ESP8266 board with a free hardware TX pin should work |
| Waveshare 4.3inch e-Paper UART Module (800x600) | the serial-command version with built-in fonts |
| microSD card (optional) | the sketch selects the module's microSD storage with `setMemory(MICROSD)` |

### Wiring

| NodeMCU | Display |
|---------|---------|
| TX (GPIO1) | DIN |
| D6 (GPIO12) | WAKE_UP |
| D5 (GPIO14) | RST |
| 3.3V | VCC |
| GND | GND |

The display runs on the hardware UART, because WiFi interrupts break `SoftwareSerial` on the ESP8266.
So:

- the **Serial Monitor is not available** (anything printed would go to the display)
- **disconnect DIN from TX before uploading firmware**, then reconnect it

## Build and flash (Arduino IDE)

Compiles with esp8266 core 3.1.2, ArduinoJson 7.x (tested with 7.4.3), and QRCode 0.0.1.
Prefer not to install the Arduino IDE? See [Build with Docker](#build-with-docker).

### 1. Apple Silicon Macs only: install Rosetta 2

The ESP8266 compiler tools are built for Intel Macs only. Without Rosetta, Verify fails with
`bad CPU type in executable`. In Terminal:

```sh
softwareupdate --install-rosetta --agree-to-license
```

Then restart the Arduino IDE.

### 2. Install the ESP8266 board package

1. Open **Arduino IDE → Settings** (on Windows/Linux: **File → Preferences**).
2. In **Additional boards manager URLs**, add:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Open **Tools → Board → Boards Manager**, search for **esp8266** and install
   **esp8266 by ESP8266 Community**.
4. Select **Tools → Board → esp8266 → NodeMCU 1.0 (ESP-12E Module)**. This is also the right choice
   for the Lolin / NodeMCU v3 boards.

### 3. Install the libraries

Open **Tools → Manage Libraries** and install these two. Several libraries have similar names, so
check the author:

| Search for | Install | Provides |
|------------|---------|----------|
| `ArduinoJson` | **ArduinoJson** by **Benoit Blanchon** (version 7 or newer) | `ArduinoJson.h` |
| `QRCode` | **QRCode** by **Richard Moore** (0.0.1) | `qrcode.h` |

Do not install "ESP8266 QRcode" or "QRcode_eSPI" instead: they use a different API and the
sketch will not compile with them.

Everything else (`ESP8266WiFi`, `ESP8266WebServer`, `ESP8266HTTPClient`, `DNSServer`, `EEPROM`)
comes with the board package.

### 4. Open, compile and upload

1. Open `MeghPatra/MeghPatra.ino`. The folder name must match the `.ino` name; the `src/` folder is
   compiled automatically.
2. Click **Verify** to compile.
3. Connect the board over USB and select its port in **Tools → Port**.
4. **Unplug the display's DIN wire from TX**, click **Upload**, then plug DIN back in and press
   the board's RST button.

### Command line (arduino-cli)

```sh
arduino-cli config add board_manager.additional_urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
arduino-cli core install esp8266:esp8266
arduino-cli lib install "ArduinoJson" "QRCode"
arduino-cli compile -b esp8266:esp8266:nodemcuv2 MeghPatra
arduino-cli upload  -b esp8266:esp8266:nodemcuv2 -p /dev/cu.usbserial-XXXX MeghPatra
```

### Troubleshooting

| Error | Fix |
|-------|-----|
| `fork/exec .../python3: bad CPU type in executable` (or the same for `xtensa-lx106-elf-g++`) | Apple Silicon Mac without Rosetta: see [step 1](#1-apple-silicon-macs-only-install-rosetta-2) |
| `ArduinoJson.h: No such file or directory` | Install ArduinoJson by Benoit Blanchon ([step 3](#3-install-the-libraries)) |
| `qrcode.h: No such file or directory` | Install QRCode by Richard Moore ([step 3](#3-install-the-libraries)) |
| Errors about `QRCode`, `qrcode_initText` or `qrcode_getModule` | A different QR library is installed: remove it and install QRCode by Richard Moore |
| No port in **Tools → Port** | Use a data USB cable (not charge-only). Lolin boards use a CH340 USB chip; recent macOS includes its driver, older systems need the CH340 driver from WCH |
| Upload fails with `Failed to connect to ESP8266` | The display is still on TX: unplug DIN during upload |
| Screen stays blank after upload | Plug DIN back in and press RST; check WAKE_UP (D6) and RST (D5) wiring |

## Build with Docker

The Docker build needs no Arduino IDE, no board package and no Rosetta: the image brings arduino-cli,
the esp8266 core 3.1.2 and the exact library versions. It runs on Intel and Apple Silicon (Docker
Desktop or [Colima](https://github.com/abiosoft/colima)).

### 1. Compile

```sh
tools/docker/build.sh              # first run builds the image (a few minutes), then compiles
tools/docker/build.sh --rebuild    # rebuild the image, e.g. after editing the Dockerfile
```

The firmware lands in `build/MeghPatra.ino.bin` (ignored by git).

### 2. Flash from your computer

Docker on macOS cannot reach USB serial ports, so flash from the host with
[esptool](https://github.com/espressif/esptool):

```sh
ls /dev/cu.usbserial-* /dev/cu.wchusbserial* 2>/dev/null   # find the board's port (Linux: /dev/ttyUSB0)
uvx esptool --port /dev/cu.usbserial-XXXX --baud 460800 write-flash 0x0 build/MeghPatra.ino.bin
```

No `uvx`? Run `pip install esptool`, then the same command with `esptool` (older versions spell it
`esptool.py ... write_flash`). As with the IDE, **unplug DIN from TX while flashing**, then plug it
back in and press RST.

## First-time setup

1. With no WiFi stored, the display shows **MeghPatra setup**, with a hotspot name (`MeghPatra-XXXX`),
   a random password and two QR codes.

   ![MeghPatra setup screen](docs/setup-screen.png)

2. Scan **Join WiFi** with your phone, then **Open Portal** (or browse to `http://192.168.4.1/`).
3. Enter your WiFi, an admin user and password, your latitude and longitude, and the temperature unit.
   Then press **Save & Reboot**.

<p>
  <img src="docs/portal-settings.png" width="360" alt="Settings page">
  &nbsp;
  <img src="docs/portal-saved.png" width="360" alt="Saved page">
</p>

After that, the device's IP address is shown in the top-right corner. Open it in a browser and log in
with the admin account to see the same page and change settings. Password fields left blank keep the
current password. **The default admin login is `admin` / `admin`; change it during setup.**

## Weather icons

Every [WMO weather code](https://open-meteo.com/en/docs) that Open-Meteo returns has its own icon,
shown here at two sizes:

![Weather icons](docs/icons.png)

| Code | Condition | Icon |
|------|-----------|------|
| 0 | Clear | sun, or moon at night |
| 1 | Mainly clear | sun with a small cloud |
| 2 | Partly cloudy | sun behind a cloud |
| 3 | Overcast | two clouds, one dark |
| 45, 48 | Fog, rime fog | horizontal bars (the WMO fog symbol) |
| 51–55 | Drizzle | cloud with dots |
| 56, 57, 66, 67 | Freezing drizzle, freezing rain | cloud with drops and a flake |
| 61, 63 / 65 | Rain / heavy rain | cloud with 3 / 4 drops |
| 71–77 | Snow, snow grains | cloud with snowflakes |
| 80, 81 / 82 | Rain showers / violent showers | sun behind a cloud with rain |
| 85, 86 | Snow showers | sun behind a cloud with snow |
| 95 | Thunderstorm | dark cloud with lightning |
| 96, 99 | Thunderstorm with hail | dark cloud with lightning and hailstones |

Icons are drawn from circles, rectangles, triangles and lines, so they scale to any size. See
[`src/icons.h`](src/icons.h).

## Preview without hardware

`tools/preview` runs the real drawing code on your computer. It records the commands that would go to
the display and renders them to `docs/screen.png` and `docs/icons.png`:

```sh
pip install pillow
tools/preview/build.sh
```

Edit the sample weather in `tools/preview/preview.cpp` to try different conditions.

## Options

| Where | What |
|-------|------|
| `src/config.h` → `MEGHPATRA_BOLD_TEXT` | draws text twice, 1 px apart, for heavier strokes (default on) |
| `MeghPatra.ino` → `UPDATE_INTERVAL` | refresh period (default 30 min) |
| `src/config.h` → `cfgLoad()` | factory defaults: location, admin login, unit |

## Project layout

```
MeghPatra/
├── MeghPatra.ino          setup / loop, WiFi, refresh schedule
├── src/
│   ├── config.h          settings stored in EEPROM, build options
│   ├── weather_data.h    weather values and date helpers
│   ├── weather_fetch.h   Open-Meteo HTTPS requests and JSON parsing
│   ├── weather_draw.h    screen layout
│   ├── icons.h           weather icons and wind arrow
│   ├── portal.h          settings web page (LAN mode, basic auth)
│   ├── portal_ap.h       setup hotspot, captive portal, setup screen
│   ├── qr_render.h       QR codes on the display
│   └── wepdl/            display driver (GPL-3.0, modified, see its README)
├── tools/
│   ├── docker/           Dockerfile + build.sh (compile without the Arduino IDE)
│   └── preview/          desktop preview: mock Arduino + PNG renderer
└── docs/                 images used in this README
```

## Security notes

This is a hobby device for a home network:

- HTTPS to Open-Meteo does not verify the certificate (`setInsecure()`); the ESP8266 has no CA store.
- The settings page uses HTTP basic auth over plain HTTP.
- In setup mode the screen shows the hotspot password and the admin login, so anyone near the device can see them.

## Credits and license

- Weather data by [Open-Meteo.com](https://open-meteo.com), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- Display driver: [wepdl](https://github.com/8tm/wepdl) by Tadeusz Miszczyk, GPL-3.0.
- QR codes: [QRCode](https://github.com/ricmoo/QRCode) by Richard Moore.

MeghPatra is released under the [MIT License](LICENSE), **except `src/wepdl/`**, which stays under the
[GPL-3.0](src/wepdl/LICENSE). Firmware built from this repository includes the GPL-3.0 driver, so if
you distribute the compiled firmware, the GPL-3.0 terms apply to it.
