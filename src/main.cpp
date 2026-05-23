/**
 * @file main.cpp
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Main entry point for the D1M‑WX3‑HA solar‑powered ESP8266
 *        solar-powered deep‑sleep weather station firmware.
 *
 * This module coordinates the complete wake‑cycle pipeline:
 *   1. Initialize, read sensors and set alarms (BME280, BH1750, SHT4x, battery voltage)
 *   2. Connect to Wi‑Fi using fast‑connect parameters if available from RTC memory
 *   3. Establish an MQTT session
 *   4. Publish sensor data and periodic MQTT Discovery metadata
 *   5. Print diagnostic output to the serial console
 *   6. Enter deep sleep for the configured interval
 *
 * All operational logic executes inside setup() to support short,
 * deterministic wake windows. The loop() function remains empty.
 *
 * Configuration:
 *   - User‑adjustable parameters: config.h
 *   - Credentials: secrets.h (not checked into version control)
 *   - RTC memory persists state across sleep cycles
 *   - MQTT Discovery enables automatic entity creation in Home Assistant
 *
 * Power‑saving design notes:
 *   This firmware incorporates Wi‑Fi power‑reduction techniques by Erik H. Bakke described in:
 *     https://www.bakke.online/index.php/2017/05/21/reducing-wifi-power-consumption-on-esp8266-part-1/
 *     https://www.bakke.online/index.php/2017/06/24/esp8266-wifi-power-reduction-avoiding-network-scan/#more-376
 *   These optimizations reduce connection overhead and improve solar‑powered
 *   endurance across long‑term sleep/wake cycles.
 *
 * @details
 * The D1‑WX3‑HA Weather Station uses a D1 Mini ESP8266 module with an 
 * SHT4x (temperature humidity) sensor, a BME280 (for pressure only) sensor and 
 * BH1750 (illuminance) sensor. Data is published to Home Assistant via MQTT, including:
 *   - Temperature (°C)
 *   - Humidity (%)
 *   - Pressure (hPa)
 *   - Light level (lux)
 *   - Battery voltage and percentage
 *   - Wi‑Fi RSSI
 *   - Wake time (s)
 *
 * RTC memory stores state between wake cycles, and the device sleeps for
 * a user-defined interval in config.h between readings to minimize power consumption.
 * MQTT Discovery messages are published at user‑defined intervals (see
 * config.h).
 *
 * @copyright 2016‑2026 Berger Engineering dba IoT Kits©
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 * https://w4krl.com
 */

// *******************************************************
// ******************** INCLUDES *************************
// *******************************************************
#include <Arduino.h>
#include "config.h"      // Weather station parameters
#include "globals.h"     // For startTime and global data structures
#include "mqttPublish.h" // MQTT publish functions
#include "rtc.h"         // Store state between sleep cycles
#include "sensors.h"     // Sensor functions and diagnostic printing
#include "wifiConnect.h" // Wi-Fi and MQTT connection functions

// *******************************************************
// ********************** SETUP **************************
// *******************************************************
void setup() {
  startTime = millis(); // Record start time for RTC state update
  Serial.begin(115200); // Start serial for debugging
  readSensors();        // Initialize and read the sensors. Checks sensor alarms.
  connectToWiFi();      // Connect to Wi-Fi and verify rtcRead validity
  connectToMqtt();      // Connect to MQTT broker
  publishToMqtt();      // Publish the data to MQTT
  writeRTC();           // Save updated state to RTC memory for the next sleep cycle
  printToSerialPort();  // Print sensor and alarm data to the serial port for debugging
  enterSleep(SLEEP_INTERVAL_SECONDS);
} // setup()

// *******************************************************
// ********************** LOOP ***************************
// *******************************************************
void loop() { // there is nothing to do here, everything is done in setup()
} // loop()

// *******************************************************
// *********************** END ***************************
// *******************************************************