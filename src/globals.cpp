/**
 * @file globals.cpp
 * @author Karl Berger
 * @date 2026.04.15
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
 */

#include "globals.h"

unsigned long startTime = 0;

SensorData sensorData{0};
SensorAlarms sensorAlarms{false};
RTCData rtcData{0};