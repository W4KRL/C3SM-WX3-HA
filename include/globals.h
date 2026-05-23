/**
 * @file globals.h
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Global data structures and shared state for the ESP32-C3
 *        deep‑sleep weather station firmware.
 *
 * This header defines the core data models used across all modules:
 *
 *   - SensorData:
 *       Holds all environmental and electrical measurements collected
 *       during the current wake cycle, including pressure, temperature,
 *       humidity, light level, battery voltage/percentage, time awake, and Wi‑Fi RSSI.
 *
 *   - SensorAlarms:
 *       Boolean alarm flags indicating hardware failures (BME280, BH1750, SHT4x)
 *       or operational warnings (low battery, low RSSI).
 *
 *   - RTCData:
 *       Compact, CRC‑protected structure stored in RTC slow memory
 *       on ESP32-C3 using `RTC_DATA_ATTR`. Fields persist across
 *       deep‑sleep cycles without explicit read/write calls. Stores
 *       Wi‑Fi fast‑connect parameters, wake counter, previous‑cycle
 *       alarm states, and accumulated awake‑time budget.
 *
 * Additionally, this header declares global instances of these structures
 * and shared state variables such as `startTime`. These
 * globals are intentionally centralized to maintain deterministic behavior
 * and simplify cross‑module coordination.
 */

#pragma once
#include <Arduino.h>

extern unsigned long startTime;

// ALL STRUCTS here
struct SensorData {
  float seaLevelPressure;
  float celsius;
  float humidity;
  float lux;
  float battery_voltage;
  uint8_t battery;  // percentage 0–100
  int32_t wifiRSSI; // negative dBm value
};

struct SensorAlarms {
  bool bme280Fail;
  bool bh1750Fail;
  bool sht4xFail;
  bool lowCell;
  bool lowRSSI;
};

// ---- Fail-flag bit masks ----
#define FAIL_BME280 (1 << 0)
#define FAIL_BH1750 (1 << 1)
#define FAIL_LOWCELL (1 << 2)
#define FAIL_LOWRSSI (1 << 3)
#define FAIL_SHT4X (1 << 4)

struct RTCData {
  uint32_t crc32;     // 4  CRC32 checksum to validate persisted contents
  uint8_t channel;    // 1  WiFi channel (0–13)
  uint8_t bssid[6];   // 6  WiFi BSSID (AP's MAC address)
  uint8_t wakeCount;  // 1  Wake-cycle counter (rolls over at 255)
  uint8_t failFlags;  // 1  bit0=bme280, bit1=bh1750, bit2=lowCell, bit3=lowRSSI, bit4=sht4
  uint32_t timeAwake; // 4  Awake time (ms) from previous cycle; updated before sleep
  uint8_t spare[3];   // 3  Explicit padding to maintain 4‑byte alignment
}; // total bytes       20  (divisible by 4)

// Global extern declarations
extern SensorData sensorData;
extern SensorAlarms sensorAlarms;
extern RTCData rtcData;