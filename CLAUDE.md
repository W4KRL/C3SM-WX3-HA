# D1M-WX3-HA Weather Station — ESP8266 → ESP32-C3 Super Mini Port

## Project Overview

Solar-powered deep-sleep weather station. Wakes every 600 seconds, reads
sensors, publishes to Home Assistant via MQTT, saves state to RTC memory,
returns to deep sleep. Wake time is typically under 3 seconds.

## Hardware

- Original MCU: ESP8266 D1 Mini
- Target MCU: ESP32-C3 Super Mini (generic)
- Adapter PCB maps D1 Mini socket pins to ESP32-C3 GPIOs

## Pin Mapping (adapter-defined, do not change)

| Function    | ESP8266    | ESP32-C3 GPIO |
| ----------- | ---------- | ------------- |
| ADC battery | A0         | GPIO4         |
| I2C SCL     | D1 (GPIO5) | GPIO6         |
| I2C SDA     | D2 (GPIO4) | GPIO7         |
| GND         | GND        | GND           |
| 3V3         | 3V3        | 3V3           |
| 5V          | 5V         | 5V            |

## Sensors (all on I2C)

- BME280 — pressure only (temperature/humidity from SHT4x)
- BH1750 — ambient light (lux), address: BH1750_TO_GROUND
- SHT4x — temperature and humidity, address: SHT40_I2C_ADDR_44

## Battery ADC

- ESP8266: analogRead(A0) \* (5.0 / 1023.0) [10-bit, onboard+external divider]
- ESP32-C3: analogRead(4) _ (3.3 / 4095.0) _ (168.0 / 100.0)
  [12-bit, external 68K/100K divider, ratio=168/100]
- FUDGE_FACTOR calibration applied after scaling (defined in config.h)

---

## Required Changes

### 1. platformio.ini

Replace entire file contents with:

[env:esp32-c3-super-mini]
platform = espressif32
board = esp32-c3-devkitm-1
framework = arduino
monitor_speed = 115200
upload_speed = 921600
build_flags = -DARDUINO_USB_CDC_ON_BOOT=1
lib_deps =
starmbi/hp_BH1750@^1.0.2
knolleary/PubSubClient@^2.8
bblanchon/ArduinoJson@^7.2.2
finitespace/BME280@^3.0.0
sensirion/Sensirion I2C SHT4x@^1.1.2

### 2. config.h

Add GPIO pin definitions after the STATION FACTORS section:

#define SDA_PIN 7
#define SCL_PIN 6
#define BAT_ADC_PIN 4

### 3. sensors.cpp

Change 1 — I2C pin initialization:
FROM: const int SDA_PIN = 4;
const int SCL_PIN = 5;
Wire.begin(SDA_PIN, SCL_PIN);
TO: Wire.begin(SDA_PIN, SCL_PIN); // values now from config.h

Change 2 — ADC reading:
FROM: float v = analogRead(A0) _ (5.0f / 1023.0f);
TO: float v = analogRead(BAT_ADC_PIN) _ (3.3f / 4095.0f) \* (168.0f / 100.0f);

### 4. globals.h

No struct changes needed.

### 5. globals.cpp

Change — RTC_DATA_ATTR replaces manual RTC memory:
FROM: RTCData rtcData{0};
TO: RTC_DATA_ATTR RTCData rtcData;

Remove zero-initializer — RTC_DATA_ATTR variables are
zero-initialized automatically on first power-on.

### 6. rtc.cpp

Complete rewrite. The ESP8266 RTC API
(ESP.rtcUserMemoryRead / ESP.rtcUserMemoryWrite) does not exist on ESP32-C3.
RTC_DATA_ATTR in globals.cpp replaces it entirely.

New rtc.cpp responsibilities:

- readRTC(): validate CRC of rtcData; if invalid, memset to zero,
  return false. No memory read needed — data is already in rtcData.
- writeRTC(): update rtcData fields (channel, bssid, wakeCount,
  failFlags, timeAwake), recompute and store CRC32. No memory
  write needed — RTC_DATA_ATTR persists automatically.
- Keep calculateCRC32() and checkAlarms() unchanged.
- Remove #include <ESP8266WiFi.h>, add #include <WiFi.h>

### 7. wifiConnect.cpp

Change 1 — include:
FROM: #include <ESP8266WiFi.h>
TO: #include <WiFi.h>

Change 2 — hostname:
FROM: WiFi.hostname(DEVICE_MODEL);
TO: WiFi.setHostname(DEVICE_MODEL);

Change 3 — deep sleep:
FROM: ESP.deepSleep(sleep _ 1000000L, WAKE_RF_DEFAULT);
TO: esp_deep_sleep(sleep _ 1000000ULL);
Also add at top of file: #include <esp_sleep.h>
Remove WAKE_RF_DEFAULT — it does not exist on ESP32.

### 8. mqttPublish.cpp

Change 1 — include:
FROM: #include <ESP8266WiFi.h>
TO: #include <WiFi.h>

Change 2 — chip ID:
FROM: String chipId = String(ESP.getChipId(), HEX);
TO: String chipId = String((uint32_t)ESP.getEfuseMac(), HEX);

---

## Do Not Change

- RTCData struct layout in globals.h (CRC logic depends on exact byte layout)
- calculateCRC32() implementation
- checkAlarms() implementation
- All MQTT discovery and publish logic
- All sensor driver calls (libraries are ESP32-compatible)
- secrets.h (credentials unchanged)
- config.h constants except the GPIO additions above
- main.cpp (no ESP8266-specific calls)

---

## Build Verification Steps

After making all changes:

1. pio run — confirm clean compile, zero errors
2. pio run --target upload — flash to ESP32-C3 Super Mini
3. pio device monitor — confirm serial output shows:
   - Sensor readings (temp, humidity, pressure, lux)
   - Battery voltage in expected range (3.5–4.2V)
   - WiFi connected
   - MQTT connected and published
   - "Entering deep sleep..."
4. Confirm device wakes after 600 seconds and repeats
5. Confirm Home Assistant receives MQTT data
