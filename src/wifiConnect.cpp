/**
 * @file wifiConnect.cpp
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Implementation of Wi‑Fi connection and deep‑sleep control.
 *
 * Handles all Wi‑Fi association logic for the ESP32-C3 weather station,
 * including fast reconnection using RTC‑cached channel/BSSID data. Also
 * provides the deep‑sleep entry function used after MQTT publishing.
 *
 * Key behaviors:
 *   - Avoids flash wear by disabling WiFi.persistent()
 *   - Attempts fast reconnect when RTC data is valid
 *   - Falls back to normal Wi‑Fi association when needed
 *   - Updates RSSI and low‑signal alarm state
 *   - Cleanly disconnects before deep sleep to improve RF stability
 */

#include "wifiConnect.h" // Wi-Fi and MQTT connection functions
#include <WiFi.h>        // Wi-Fi functions and RSSI access
#include <esp_sleep.h>
#include "config.h" // Wi-Fi configuration constants
#include <Arduino.h>
extern HardwareSerial Serial;
#include "globals.h" // global variables for sensor data and alarms
#include "rtc.h"     // RTC persistence for wake counters and Wi-Fi fast-connect data
#include "secrets.h" // Wi-Fi credentials (excluded from version control)

void connectToWiFi() {
  bool rtcValid = readRTC();

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(DEVICE_MODEL);

  if (rtcValid) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, rtcData.channel, rtcData.bssid);
  } else {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    if (++attempts > 100) {
      enterSleep(SLEEP_INTERVAL_SECONDS);
      return;
    }
    delay(100);
  }

  Serial.println("\nWi-Fi connected to AP: " + WiFi.SSID());
  Serial.println("Local IP: " + WiFi.localIP().toString());

  sensorData.wifiRSSI = WiFi.RSSI();
  sensorAlarms.lowRSSI = (sensorData.wifiRSSI < MIN_RSSI);
} // connectToWiFi()

void enterSleep(unsigned long sleep) {
  WiFi.disconnect(true);
  delay(5);
  esp_deep_sleep(sleep * 1000000ULL);
} // enterSleep()
