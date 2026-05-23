/**
 * @file sensors.cpp
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Environmental and electrical sensor acquisition for the ESP32-C3
 *        deep‑sleep weather station.
 *
 * This module encapsulates all sensor‑level interactions for the device,
 * providing deterministic, low‑latency acquisition of:
 *   - BME280 environmental data (temperature, humidity, station pressure)
 *   - BH1750 ambient light level (lux)
 *   - Battery voltage via ADC (0–5 V range on D1M‑WX1)
 *
 * The module updates the global `sensorData` structure and sets alarm flags
 * in `sensorAlarms` when hardware faults or low‑battery conditions occur.
 * All logic is optimized for short wake windows in deep‑sleep operation.
 *
 * Functional responsibilities:
 *   - initSensors():
 *       Initializes the I2C bus and attempts to bring up the BME280,
 *       SHT4x and BH1750 sensors. Sets alarm flags on initialization failure.
 *
 *   - readSensors():
 *       Reads all available sensor values, computes derived quantities
 *       (sea‑level pressure, battery percentage), and updates alarm flags.
 *       Sensor reads are skipped if the corresponding failure flag is set.
 *
 *   - printToSerialPort():
 *       Emits a formatted, human‑readable summary of the current sensor
 *       values for debugging and calibration.
 *
 *   - calculateSeaLevelPressure():
 *       Computes sea‑level‑equivalent pressure from station pressure,
 *       temperature, and elevation using the barometric formula.
 *
 * Dependencies:
 *   - sensors.h: Public interface and shared data structures.
 *   - config.h: Station elevation and configuration constants.
 *   - globals.h: Global sensorData and sensorAlarms structures.
 *   - <Wire.h>: I2C bus support.
 *   - <BME280I2C.h>: Environmental sensor driver.
 *   - <hp_BH1750.h>: Light sensor driver.
 *   - <SHT4x.h>: Temperature and humidity sensor driver.
 *
 * This module is intentionally minimal, predictable, and suitable for
 * battery‑powered deployments where wake‑time budget is tightly constrained.
 */

#include "sensors.h" // self header
#include "config.h"  // configuration constants
#include "globals.h" // global variables

#include <Arduino.h>
extern HardwareSerial Serial;

#include <Wire.h>              // I2C bus
#include <BME280I2C.h>         // BME280 environmental sensor class
#include <hp_BH1750.h>         // BH1750 light sensor class
#include <SensirionI2cSht4x.h> // SHT4x temperature and humidity sensor class

static SensirionI2cSht4x mySHT4x; // instantiate SHT4x class temperature and humidity sensor
static BME280I2C myBME280;        // instantiate BME280 class presssure, temperature and humidity sensor
static hp_BH1750 myBH1750;        // instantiate BH1750 class ambient light sensor

/**
 * LiPo single-cell OCV (float volts) → State of Charge 0–100%
 * Piecewise linear interpolation.  Input is calibrated cell voltage.
 */
static const float socTable[][2] = {
    // { volts,  soc% }
    {4.20f, 100.0f}, {4.10f, 90.0f}, {4.00f, 80.0f}, {3.92f, 70.0f}, {3.87f, 60.0f}, {3.82f, 50.0f},
    {3.79f, 40.0f},  {3.77f, 30.0f}, {3.74f, 20.0f}, {3.70f, 10.0f}, {3.50f, 0.0f},
};
static const int socTableSize = sizeof(socTable) / sizeof(socTable[0]);

uint8_t lipoSOC(float volts) {
  // Estimate LiPo state of charge from voltage using piecewise linear interpolation.
  if (volts >= 4.20f)
    return 100;
  if (volts <= 3.50f)
    return 0;

  for (int i = 1; i < socTableSize; i++) {
    if (volts >= socTable[i][0]) {
      float span = socTable[i - 1][0] - socTable[i][0];
      float frac = (volts - socTable[i][0]) / span;
      float soc = socTable[i][1] + frac * (socTable[i - 1][1] - socTable[i][1]);
      return (uint8_t)(soc + 0.5f); // round
    }
  }
  return 0;
} // lipoSOC()

static const float HPA_TO_INHG = 0.0295299830714f; // conversion factor from hPa to inHg

float calcSeaLevelPressure(float celsius, float stationPressure, float elevation) {
  // Barometric formula: https://en.wikipedia.org/wiki/Barometric_formula
  // pressures are in mBar (hPa), elevation in meters, temperature in Celsius
  float slp = stationPressure / pow(2.718281828, -(elevation / ((273.15 + celsius) * 29.263)));
  return slp;
} // calculateSeaLevelPressure()

void readSensors() {
  // Initialize I2C on pins from config.h (ESP32-C3 adapter mapping)
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000); // Set clock to 100kHz for added stability
  delay(50);             // small delay for I2C bus stabilization

  // --- SHT4x: temperature and humidity (authoritative) ---
  int16_t sht4xError;
  mySHT4x.begin(Wire, SHT40_I2C_ADDR_44); // default I2C address for SHT4x
  sht4xError = mySHT4x.measureHighPrecision(sensorData.celsius, sensorData.humidity);
  if (sht4xError != 0) {
    sensorAlarms.sht4xFail = true;
  }

  // --- BME280: station pressure only ---
  if (!myBME280.begin()) {
    sensorAlarms.bme280Fail = true;
  } else {
    float pres_hPa = myBME280.pres();

    if (isnan(pres_hPa)) {
      sensorAlarms.bme280Fail = true;
    } else {
      sensorData.seaLevelPressure = calcSeaLevelPressure(sensorData.celsius, pres_hPa, STATION_ELEV);
    }
  }

  // --- BH1750: light ---
  if (!myBH1750.begin(BH1750_TO_GROUND)) {
    sensorAlarms.bh1750Fail = true;
  } else {
    myBH1750.start(BH1750_QUALITY_HIGH, 31);
    delay(200); // delay for measurement to complete (max 180ms for high quality with mtreg=31)

    float lux = myBH1750.getLux();

    if (lux < 0) {
      sensorAlarms.bh1750Fail = true;
    } else {
      sensorData.lux = lux;
    }
  }

  // --- Battery voltage ---
  float v = analogRead(BAT_ADC_PIN) * (3.3f / 4095.0f) * (168.0f / 100.0f);
  sensorData.battery_voltage = v * FUDGE_FACTOR;
  sensorData.battery = lipoSOC(sensorData.battery_voltage);

  // Low battery alarm at <20%
  sensorAlarms.lowCell = (sensorData.battery < 20);
} // readSensors()

void printToSerialPort() {
  char buffer[80]; // buffer to store formatted print strings

  // Alarm line
  snprintf(buffer, sizeof(buffer), "Alarms: BME280 %s  BH1750 %s  SHT4x %s  Cell %s  RSSI %s",
           sensorAlarms.bme280Fail ? "FAIL" : "OK", sensorAlarms.bh1750Fail ? "FAIL" : "OK",
           sensorAlarms.sht4xFail ? "FAIL" : "OK", sensorAlarms.lowCell ? "LOW" : "OK",
           sensorAlarms.lowRSSI ? "LOW" : "OK");
  Serial.println(buffer);

  // Header line
  Serial.println("\n  °C   (°F)   RH%  SLP mb    (in)     Lux   Cell");

  // Data line
  snprintf(buffer, sizeof(buffer), "%3.1f (%3.1f)  %3.1f  %5.1f (%3.2f)  %6.0f   %3d%%", sensorData.celsius,
           sensorData.celsius * 1.8f + 32.0f, // calculate fahrenheit on the fly for display
           sensorData.humidity, sensorData.seaLevelPressure, sensorData.seaLevelPressure * HPA_TO_INHG, sensorData.lux,
           sensorData.battery);
  Serial.println(buffer);
  Serial.println("Entering deep sleep...");
} // printToSerialPort()
