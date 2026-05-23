/**
 * @file rtc.cpp
 * @brief RTC handling for ESP32-C3 using RTC slow memory (RTC_DATA_ATTR).
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 *
 * Manages validation and update logic for RTCData persisted via RTC_DATA_ATTR.
 * Variables marked RTC_DATA_ATTR survive deep sleep automatically; this module
 * validates the CRC on boot and rewrites fields before each sleep.
 */
#include <WiFi.h>
#include "rtc.h"
#include "globals.h"

// Forward declarations for internal helper functions
static uint32_t calculateCRC32(const uint8_t *data, size_t length);
static uint8_t checkAlarms();

bool readRTC() {
  // On ESP32-C3 rtcData is stored in RTC slow memory via RTC_DATA_ATTR.
  // Validate the integrity of the existing `rtcData` contents using the CRC.
  uint32_t crc = calculateCRC32(((uint8_t *)&rtcData) + 4, sizeof(rtcData) - 4);
  if (crc != rtcData.crc32) {
    // Invalid or uninitialized RTC data -- treat as cold start
    memset(&rtcData, 0, sizeof(rtcData));
    return false;
  }
  return true;
} // readRTC()

void writeRTC() {
  // Update fields in the RTC-backed structure. No explicit write is needed;
  // variables marked with RTC_DATA_ATTR persist across deep sleep cycles.
  rtcData.channel = WiFi.channel();                // store current WiFi channel for fast reconnection
  memcpy(rtcData.bssid, WiFi.BSSID(), 6);          // store current WiFi parameters for fast reconnection
  rtcData.wakeCount++;                             // increment wake counter (rolls over at 255)
  rtcData.failFlags = checkAlarms();               // pack current alarm states into bit flags
  rtcData.timeAwake = millis() - startTime;        // calculate awake time for this cycle
  memset(rtcData.spare, 0, sizeof(rtcData.spare)); // spare for rtc alignment
  rtcData.crc32 = calculateCRC32(((uint8_t *)&rtcData) + 4, sizeof(rtcData) - 4);
} // writeRTC()

uint8_t checkAlarms() {
  // Pack current sensor states
  uint8_t flags = 0;
  if (sensorAlarms.bme280Fail)
    flags |= FAIL_BME280;
  if (sensorAlarms.bh1750Fail)
    flags |= FAIL_BH1750;
  if (sensorAlarms.lowCell)
    flags |= FAIL_LOWCELL;
  if (sensorAlarms.lowRSSI)
    flags |= FAIL_LOWRSSI;
  if (sensorAlarms.sht4xFail)
    flags |= FAIL_SHT4X;

  return flags;
} // checkAlarms()

uint32_t calculateCRC32(const uint8_t *data, size_t length) {
  uint32_t crc = 0xffffffff;
  while (length--) {
    uint8_t c = *data++;
    for (uint32_t i = 0x80; i > 0; i >>= 1) {
      bool bit = crc & 0x80000000;
      if (c & i) {
        bit = !bit;
      }
      crc <<= 1;
      if (bit) {
        crc ^= 0x04c11db7;
      }
    }
  }
  return crc;
} // calculateCRC32()
