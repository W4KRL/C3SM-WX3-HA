/**
 * @file wifiConnect.h
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Wi‑Fi connection and deep‑sleep interface for ESP32-C3 weather station.
 *
 * Provides the public API for establishing a Wi‑Fi connection using fast
 * reconnection data stored in RTC memory, and for entering deep sleep after
 * publishing sensor data. This header exposes only the high‑level functions
 * used by main.cpp.
 *
 * Responsibilities:
 *   - Initiate Wi‑Fi STA mode with optional fast reconnect (channel + BSSID)
 *   - Update RSSI and alarm flags in global sensor structures
 *   - Enter deep sleep with RF calibration mode preserved
 *
 * Dependencies:
 *   - config.h      (Wi‑Fi parameters, device model)
 *   - globals.h     (sensorData, sensorAlarms)
 *   - rtc.h         (read/write RTC fast‑connect data)
 *   - secrets.h     (Wi‑Fi credentials)
 */

#pragma once

#include <Arduino.h>

void connectToWiFi();
void enterSleep(unsigned long sleep);
