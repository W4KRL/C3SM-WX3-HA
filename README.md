
# D1M‑WX3‑HA Weather Station

## Solar‑Powered ESP8266 Deep‑Sleep Environmental Monitor

**Author:** Karl Berger  
**Version:** 2026.04.15  

---

## Overview

The **D1M‑WX3‑HA** is a solar‑powered ESP8266‑based weather station designed for ultra‑low‑power operation using deep sleep. It collects environmental and electrical measurements, publishes them to **Home Assistant** via **MQTT**, and uses **RTC memory** to persist state across sleep cycles.

The station wakes briefly, performs all work deterministically, publishes data, and returns to sleep — enabling long‑term operation on small solar panels and battery packs.

---

## Features

- **Environmental sensing**
  - Temperature (°C)
  - Humidity (%)
  - Station pressure (hPa)
  - Sea‑level pressure (calculated)
  - Ambient light (lux)

- **Electrical sensing**
  - Battery voltage (V)
  - Battery percentage (%)
  - Wi‑Fi RSSI (dBm)

- **Home Assistant integration**
  - MQTT Discovery (auto‑creates entities)
  - Retained discovery messages
  - Clean JSON state payload

- **Power‑optimized design**
  - ESP8266 deep sleep between readings
  - RTC memory used for:
    - Wi‑Fi fast‑connect (channel + BSSID)
    - Wake counter
    - Previous alarm states
    - Awake‑time accumulation
  - Minimal wake‑time logic

---

## Hardware

- **ESP8266 D1 Mini** (D1M‑WX1 variant recommended)
- **BME280** temperature/humidity/pressure sensor (I²C)
- **BH1750** light sensor (I²C)
- **Li‑ion battery** + solar charging module
- Optional: external pull‑ups (D1M‑WX1 includes them)

---

## Firmware Architecture

The firmware is organized into clean, modular components:

### **main.cpp**

Coordinates the entire wake cycle:

1. Initialize sensors  
2. Read sensor data  
3. Print diagnostics  
4. Read RTC memory  
5. Check alarms  
6. Connect to Wi‑Fi  
7. Connect to MQTT  
8. Publish data  
9. Enter deep sleep  

The loop() remains empty by design.

---

### **sensors.cpp / sensors.h**

Handles all environmental and electrical measurements:

- BME280 (temp, humidity, pressure)
- BH1750 (lux)
- ADC battery voltage + percentage
- Low‑battery alarm logic

---

### **wifiMQTT.cpp / wifiMQTT.h**

Manages all network operations:

- Wi‑Fi association (fast‑connect when RTC data valid)
- MQTT session setup
- MQTT Discovery publishing
- JSON state publishing
- Deep sleep entry

---

### **rtc.cpp / rtc.h**

Manages RTC user memory:

- CRC‑protected persistence of:
  - Wi‑Fi channel + BSSID
  - Wake counter
  - Previous alarm states
  - Awake‑time budget
- CRC32 calculation
- Validation of stored data

---

### **globals.cpp / globals.h**

Defines the shared data model:

- `SensorData`
- `SensorAlarms`
- `RTCData`
- Global state variables (`startTime`, etc.)

---

### **config.h**

Compile‑time configuration:

- Station elevation
- Sleep interval
- Discovery interval
- RSSI thresholds
- Device identity strings
- MQTT topic roots

---

### **secrets.h**

Private credentials (excluded from version control):

- Wi‑Fi SSID/password
- MQTT server, port, username, password

---

## MQTT Topics

### **State topic**

```text
home/weather/wx3/state
```

### **Discovery prefix**

```text
homeassistant/
```

Each sensor publishes a retained discovery message under:

```text
homeassistant/sensor/<device>_<sensor>/config
```

---

## JSON Payload Example

```json
{
  "temp_c": 22.4,
  "humidity": 48.1,
  "seaLevelPressure": 1013.2,
  "lux": 512,
  "battery": 87,
  "battery_voltage": 3.98,
  "rssi": -72
}
```

---

## Deep Sleep Behavior

- Wake interval configured in `config.h`
- Maximum sleep: ~71.5 hours (ESP8266 limit)
- RTC memory persists:
  - Wi‑Fi fast‑connect parameters
  - Wake counter
  - Alarm states
  - Awake‑time accumulation

This enables extremely fast Wi‑Fi association and minimal power usage.

---

## Building & Flashing

1. Install **Arduino IDE** or **PlatformIO**
2. Select **ESP8266 D1 Mini**
3. Install required libraries:
   - `ESP8266WiFi`
   - `ArduinoJson`
   - `BME280I2C`
   - `hp_BH1750`
   - `PubSubClient`
4. Create `secrets.h` (not included in repo)
5. Compile and upload

---

## License

MIT License  
© 2016–2026 Berger Engineering dba IoT Kits  
See full license text in `main.cpp`.

---

## Future Enhancements

- OTA updates  
- Additional sensors  
- Adaptive sleep intervals  
- Battery health modeling
