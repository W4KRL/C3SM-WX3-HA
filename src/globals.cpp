/**
 * @file globals.cpp
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Definitions for global state variables and shared data structures.
 *
 * This module provides the concrete storage for the global variables declared
 * in globals.h, including:
 *
 *   - startTime:
 *       Timestamp (millis) marking the beginning of the wake cycle, used for
 *       awake‑time accounting in RTCData.
 *
 *   - sensorData:
 *       Holds all environmental and electrical measurements collected during
 *       the current wake cycle.
 *
 *   - sensorAlarms:
 *       Boolean alarm flags indicating sensor failures or operational warnings.
 *
 *   - rtcData:
 *       Compact, CRC‑protected structure persisted across deep‑sleep cycles.
 *
 * This file contains no logic; it simply instantiates the global objects so
 * they can be shared across all modules in the firmware.
 *
 * This module provides the concrete storage for the global variables declared
 * in `globals.h`, including:
 *
 *   - `startTime`:
 *       Timestamp (millis) marking the beginning of the wake cycle, used for
 *       awake‑time accounting recorded into `rtcData.timeAwake`.
 *
 *   - `sensorData`:
 *       Holds all environmental and electrical measurements collected during
 *       the current wake cycle.
 *
 *   - `sensorAlarms`:
 *       Boolean alarm flags indicating sensor failures or operational warnings.
 *
 *   - `rtcData`:
 *       Instance of `RTCData` that is placed in RTC slow memory on ESP32-C3
 *       via the `RTC_DATA_ATTR` attribute. This variable persists across
 *       deep sleep cycles without explicit runtime writes; modules update
 *       its fields and recompute the CRC to maintain integrity.
 *
 * This file contains no logic; it simply instantiates the global objects so
 * they can be shared across all modules in the firmware.
 */

#include "globals.h"

unsigned long startTime = 0;

SensorData sensorData{0};
SensorAlarms sensorAlarms{false};
RTC_DATA_ATTR RTCData rtcData;