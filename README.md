# ESP32 Smart Environmental Monitor

[![ESP32](https://img.shields.io/badge/ESP32-Dev_Module-E7352C?logo=espressif&logoColor=white)](https://www.espressif.com/en/products/socs/esp32)
[![Arduino](https://img.shields.io/badge/Arduino-IDE-00878F?logo=arduino&logoColor=white)](https://www.arduino.cc/en/software)
[![Build](https://github.com/IKH-116/esp32-smart-environmental-monitor/actions/workflows/compile.yml/badge.svg)](https://github.com/IKH-116/esp32-smart-environmental-monitor/actions/workflows/compile.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-22C55E.svg)](LICENSE)

A local-first environmental monitoring system built around an ESP32, DHT11 sensor, SSD1306 OLED, active buzzer, REST API, and responsive browser dashboard. It samples the environment every two seconds, presents readings locally, and activates the alarm when the temperature reaches **30.0 °C**.

![Completed ESP32 environmental monitor](media/hardware-overview.jpg)

## Highlights

- Live temperature and humidity readings on a 128×64 OLED
- Automatic 30.0 °C buzzer alarm with browser enable/disable control
- Responsive dark dashboard served directly by the ESP32
- AJAX data updates without full-page refreshes
- REST-style JSON endpoint for integrations
- Browser-side temperature chart retaining the latest 20 readings
- Manual sensor refresh without reloading the dashboard
- Non-blocking Wi-Fi reconnection and `millis()`-based sensor timing
- Flash-resident dashboard HTML to reduce runtime memory pressure
- Local operation without cloud services, accounts, or external data storage

## Demonstration

| Complete hardware test | Mobile dashboard |
| --- | --- |
| [Watch the hardware demonstration](media/hardware-demo.mp4) | [Watch the phone dashboard demonstration](media/mobile-dashboard-demo.mp4) |

<p align="center">
  <img src="media/hardware-layout.jpg" alt="ESP32, DHT11, OLED, and active buzzer assembled on a breadboard" width="78%">
</p>

## Hardware

| Component | Connection |
| --- | --- |
| ESP32 | ESP32 Dev Module |
| DHT11 data | GPIO4 |
| Active buzzer signal | GPIO18 |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |
| OLED I²C address | `0x3C` |
| Sensor interval | 2 seconds |
| Alarm threshold | 30.0 °C |

Power the DHT11 and SSD1306 from the ESP32's 3.3 V and GND pins. Connect the active buzzer according to its rated voltage and current requirements; use a suitable driver stage if the buzzer exceeds the GPIO's safe drive capability.

## Software requirements

- [Arduino IDE](https://www.arduino.cc/en/software)
- ESP32 board package by Espressif Systems
- `DHT sensor library` by Adafruit
- `Adafruit Unified Sensor`
- `Adafruit GFX Library`
- `Adafruit SSD1306`

## Implement the project

1. Clone this repository or download it as a ZIP.
2. Install the ESP32 board package in Arduino IDE and select **ESP32 Dev Module**.
3. Install the required libraries from Arduino IDE's Library Manager.
4. Open [`firmware/Project03_ESP32_WiFi_Dashboard/Project03_ESP32_WiFi_Dashboard.ino`](firmware/Project03_ESP32_WiFi_Dashboard/Project03_ESP32_WiFi_Dashboard.ino).
5. Replace the two Wi-Fi placeholders locally:

   ```cpp
   const char* WIFI_NAME = "YOUR_WIFI_NAME";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
   ```

6. Connect the ESP32, choose its serial port, and upload the sketch.
7. Open Serial Monitor at **115200 baud** and wait for the ESP32's local IP address.
8. Open that address from a device connected to the same network.

Keep real Wi-Fi credentials in your local working copy only. Do not commit or share them.

## Use the dashboard

The dashboard loads once and requests fresh JSON data every two seconds. Use its controls to:

- **Enable Alarm** — restore automatic threshold-based buzzer control.
- **Disable Alarm** — stop the buzzer immediately while monitoring continues.
- **Refresh Sensor** — request a new DHT11 measurement without reloading the page.

The chart stores a maximum of 20 readings in browser memory. It is cleared when the page closes or reloads and is never stored on the ESP32. Chart.js is optional: live cards, REST data, and controls continue to operate if the CDN is unavailable.

## REST interface

| Method | Endpoint | Purpose |
| --- | --- | --- |
| `GET` | `/` | Serve the dashboard |
| `GET` | `/api/data` | Return the latest system state as JSON |
| `POST` | `/api/alarm/enable` | Enable automatic alarm behavior |
| `POST` | `/api/alarm/disable` | Disable the alarm and stop the buzzer |
| `POST` | `/api/sensor/refresh` | Force a new sensor measurement |

Example requests from another device on the same network:

```bash
curl http://ESP32_IP_ADDRESS/api/data
curl -X POST http://ESP32_IP_ADDRESS/api/alarm/disable
curl -X POST http://ESP32_IP_ADDRESS/api/alarm/enable
curl -X POST http://ESP32_IP_ADDRESS/api/sensor/refresh
```

The data response includes sensor health, temperature, humidity, environmental status, alarm state, threshold, uptime, Wi-Fi RSSI, and the ESP32's local IP address.

## Repository layout

```text
.
├── .github/workflows/compile.yml
├── firmware/
│   └── Project03_ESP32_WiFi_Dashboard/
│       └── Project03_ESP32_WiFi_Dashboard.ino
├── media/
│   ├── hardware-demo.mp4
│   ├── hardware-layout.jpg
│   ├── hardware-overview.jpg
│   └── mobile-dashboard-demo.mp4
├── LICENSE
└── README.md
```

## Validation

Every push and pull request runs an Arduino compile check for the ESP32 Dev Module. The workflow installs the ESP32 platform and required Adafruit libraries in a clean environment before compiling the sketch.

## License

Released under the [MIT License](LICENSE).
