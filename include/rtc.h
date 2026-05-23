/**
 * @file rtc.h
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Public interface for RTC state handling on ESP32-C3.
 *
 * This header declares a minimal API that supports validation and
 * update of the compact `RTCData` structure which is persisted in RTC
 * slow memory on ESP32-C3 via `RTC_DATA_ATTR`. The implementation in
 * `rtc.cpp` provides:
 *
 *   - `readRTC()`: Validate CRC of the in‑memory `rtcData` block and
 *     treat invalid data as a cold start.
 *   - `writeRTC()`: Update fields and recompute CRC. No explicit
 *     memory write is required; persistence is handled by the attribute.
 *   - `checkAlarms()` and `calculateCRC32()` helpers.
 *
 * These functions are intentionally small and deterministic to support
 * short wake windows in battery‑powered deployments.
 */

#pragma once

#include <Arduino.h>

bool readRTC();
void writeRTC();
