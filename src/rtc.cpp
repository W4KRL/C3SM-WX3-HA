/**
 * @file rtc.cpp
 * @brief RTC memory handling for ESP8266 deep‑sleep wake cycles.
 * @author Karl Berger
 * @date 2026-04-15
 *
 * This module provides all logic for persisting lightweight state across
 * ESP8266 deep‑sleep cycles using the chip’s 512 bytes of RTC user memory.
 * It implements a compact, CRC‑protected structure (`rtcData`) that stores:
 *   - WiFi channel and BSSID for faster reconnection
 *   - Wake‑cycle counter to periodically publish MQTT Discovery messages
 *   - Previous‑cycle sensor alarm flags to detect state transitions
 *   - Awake-time measured (ms): Actual uptime in current wake cycle
 *
 * The RTC block is treated as a raw binary region beginning at offset 0.
 * CRC verification: Validates data integrity (IEEE 802.3, 0x04C11DB7);
 * Corrupted data is ignored and treated as a cold start, with all fields reset to zero.
 * Functional responsibilities:
 *   - readRTCmemory():
 *       Reads the persisted structure from RTC memory, validates it using
 *       the stored CRC.
 *
 *   - writeRTCmemory():
 *       Updates the RTC structure with current WiFi parameters, alarm flags,
 *       wake counters, and timing information, then writes it back with a
 *       freshly computed CRC.
 *
 *   - checkAlarms():
 *       Compares current sensor alarm states with the previous cycle’s
 *       stored values. This function currently performs state‑transition
 *       checks but does not emit messages or modify global state.
 *
 *   - calculateCRC32():
 *       Computes a 32‑bit CRC over an arbitrary byte buffer. Used to protect
 *       the RTC data block against corruption across sleep cycles.
 *
 * Dependencies:
 *   - rtc.h: Declares RTCData structure and public function prototypes.
 *   - globals.h: Provides access to sensor alarm flags, timing values,
 *                and global state variables such as `rtcData`.
 *   - <ESP8266WiFi.h>: Required for WiFi channel and BSSID retrieval.
 */

#include <ESP8266WiFi.h> // Required for WiFi channel and BSSID retrieval
#include "rtc.h"         // RTCData structure and function prototypes
#include "globals.h"     // For sensor alarm flags, timing values, and global state variables

// Forward declarations for internal helper functions
static uint32_t calculateCRC32(const uint8_t *data, size_t length);
static uint8_t checkAlarms();

bool readRTC() {
  bool rtcSuccess = true; // Assume success until proven otherwise

  // Attempt to read the RTC data block into the global `rtcData` structure
  if (!ESP.rtcUserMemoryRead(0, (uint32_t *)&rtcData, sizeof(rtcData))) {
    rtcSuccess = false;
  }

  // Validate the integrity of the read data. The CRC is stored in the first 4 bytes of `rtcData`.
  uint32_t crc = calculateCRC32(((uint8_t *)&rtcData) + 4, sizeof(rtcData) - 4);
  if (crc != rtcData.crc32) {
    rtcSuccess = false;
  }

  // If the RTC data is invalid, reset the structure to zero to indicate a cold start.
  if (!rtcSuccess) {
    memset(&rtcData, 0, sizeof(rtcData));
  }
  return rtcSuccess;
} // readRTC()

void writeRTC() {
  rtcData.channel = WiFi.channel();                // store current WiFi channel for fast reconnection
  memcpy(rtcData.bssid, WiFi.BSSID(), 6);          // store current WiFi parameters for fast reconnection
  rtcData.wakeCount++;                             // increment wake counter (rolls over at 255)
  rtcData.failFlags = checkAlarms();               // pack current alarm states into bit flags
  rtcData.timeAwake = millis() - startTime;        // calculate awake time for this cycle
  memset(rtcData.spare, 0, sizeof(rtcData.spare)); // spare for rtc alignment
  rtcData.crc32 = calculateCRC32(((uint8_t *)&rtcData) + 4, sizeof(rtcData) - 4);

  if (!ESP.rtcUserMemoryWrite(0, (uint32_t *)&rtcData, sizeof(rtcData))) {
    Serial.println("Error: Failed to write to RTC memory.");
  }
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