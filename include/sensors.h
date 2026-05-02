/**
 * @file sensors.h
 * @author Karl Berger
 * @date 2026.04.15
 * @brief Public interface for environmental and electrical sensor handling.
 *
 * This header declares the sensor‑related functions used by the ESP8266
 * weather station firmware. The implementation (sensors.cpp) provides
 * initialization, acquisition, and formatted serial output for:
 *
 *   - BME280 environmental measurements (temperature, humidity, pressure)
 *   - BH1750 ambient light level
 *   - ADC‑based battery voltage and percentage
 *
 * These functions update the global sensorData structure and set alarm
 * flags in sensorAlarms as needed. All routines are optimized for short
 * wake windows in deep‑sleep operation.
 */

#pragma once

#include <Arduino.h> 

void initSensors();
void readSensors();
void printToSerialPort();

