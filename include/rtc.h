/**
 * @file rtc.h
 * @author Karl Berger
 * @date 2026.04.15
 * @brief Public interface for RTC memory handling on the ESP8266.
 *
 * This header declares the functions used to persist lightweight state
 * across deep‑sleep cycles using the ESP8266’s RTC user memory region.
 * The implementation (rtc.cpp) provides CRC‑protected read/write logic
 * and exposes a minimal API for:
 *
 *   - Reading RTC memory and validating its CRC
 *   - Writing updated state (Wi‑Fi fast‑connect data, wake counters, alarms)
 *   - Checking alarm transitions between wake cycles
 *   - Computing CRC32 for data integrity
 *
 * These functions are intentionally small and deterministic to support
 * short wake windows in battery‑powered deployments.
 */

#pragma once

#include <Arduino.h>

bool readRTC();
void writeRTC();

