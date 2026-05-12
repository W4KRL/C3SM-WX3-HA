/**
 * @file wifiMQTT.cpp
 * @author Karl Berger
<<<<<<< HEAD
 * @date 2026.05.10
=======
 * @date 2026.05.11
>>>>>>> c93480a (Work in progress before rebase)
 * @brief Wiâ€‘Fi association, MQTT session management, and Home Assistant
 *        MQTT Discovery publishing for the ESP8266 weather station.
 *
 * This module handles all networkâ€‘layer responsibilities required during
 * each deepâ€‘sleep wake cycle, including:
 *
 *   - Fast Wiâ€‘Fi reconnection using RTCâ€‘stored channel and BSSID
 *   - MQTT client setup, connection, and teardown
 *   - Publishing Home Assistant MQTT Discovery configuration
 *   - Publishing the sensor JSON state payload
 *   - Entering deep sleep with RF configuration preserved
 *
 * Functional responsibilities:
 *
 *   - connectToWiFi():
 *       Performs Wiâ€‘Fi association using RTCâ€‘cached parameters when valid.
 *       Applies connection timeout logic and updates RSSI + alarm flags.
 *
 *   - enterSleep():
 *       Disconnects Wiâ€‘Fi and enters deep sleep for the specified duration.
 *
 *   - connectToMqtt():
 *       Configures the MQTT client, establishes a session, and reports
 *       connection status for debugging.
 *
 *   - publishDiscovery():
 *       Iterates through the static sensor definition table and publishes
 *       retained Home Assistant discovery messages for each sensor entity.
 *       Includes device metadata and optional precision/state_class fields.
 *
 *   - publishToMqtt():
 *       Publishes the runtime sensor JSON payload, handles discovery
 *       interval logic, checks for buffer truncation, and updates RTC state.
 *
 * Dependencies:
 *   - wifiMQTT.h: Public interface for this module.
 *   - config.h: Wiâ€‘Fi, MQTT, and device configuration constants.
 *   - sensors.h: Provides sensorData and acquisition routines.
 *   - globals.h: Global state, alarms, and shared structures.
 *   - rtc.h: RTC persistence for wake counters and Wiâ€‘Fi fastâ€‘connect data.
 *   - secrets.h: Wiâ€‘Fi and MQTT credentials (excluded from version control).
 *   - <ESP8266WiFi.h>: Wiâ€‘Fi stack and RSSI access.
 *   - <ArduinoJson.h>: JSON serialization for MQTT payloads.
 *
 * This module is optimized for deterministic behavior and minimal wakeâ€‘time
 * overhead, ensuring reliable operation in batteryâ€‘powered deepâ€‘sleep
 * deployments.
 */

#include "wifiMQTT.h"    // self header
#include <ArduinoJson.h> // JSON serialization for MQTT payload
#include <ESP8266WiFi.h> // Wi-Fi functions
#include "config.h"      // Wi-Fi and MQTT parameters
#include "globals.h"     // global variables
#include "rtc.h"         // read/write state to RTC memory between sleep cycles
#include "secrets.h"     // Wi-Fi credentials (not checked into source control)
#include "sensors.h"     // sensor data

static WiFiClient wifiClient;               // Wi-Fi client for MQTT connection
static PubSubClient mqttClient(wifiClient); // MQTT client

// -------------------------------
// Connect to Wi-Fi with fast reconnection using RTC data
// -------------------------------
void connectToWiFi() {
  bool rtcValid = readRTC();

  WiFi.persistent(false); // saves wear on flash by not saving Wi-Fi config to flash
  WiFi.mode(WIFI_STA);    // Wi-Fi starts OFF after deep sleep

  WiFi.hostname(DEVICE_MODEL); // set hostname for DHCP and mDNS (also used in MQTT discovery)

  if (rtcValid) {
    // Attempt fast reconnection using cached channel and BSSID
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, rtcData.channel, rtcData.bssid, true);
  } else {
    // No valid RTC data, do a normal connection (which may be slower)
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    if (++attempts > 100) // ~10 seconds
    {
      enterSleep(SLEEP_INTERVAL_SECONDS);
      return; // never returns, but satisfies the compiler's expectation of a void return type
    }
    delay(100);
  }

  // Only executed if Wi-Fi connected successfully
  Serial.println("\nWi-Fi connected to AP: " + WiFi.SSID());
  Serial.println("Local IP: " + WiFi.localIP().toString());
  sensorData.wifiRSSI = WiFi.RSSI();
  sensorAlarms.lowRSSI = (sensorData.wifiRSSI < MIN_RSSI);
} // connectToWiFi()

// -------------------------------
// Handle Sleep Mode
// -------------------------------
void enterSleep(unsigned long sleep) {
  WiFi.disconnect(true);
  delay(5); // optional but improves robustness on some devkits
  ESP.deepSleep(sleep * 1000000L, WAKE_RF_DEFAULT);
} // enterSleep()

// -------------------------------
// Connect to MQTT Server
// -------------------------------
void connectToMqtt() {
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setBufferSize(MQTT_MAX_PACKET_SIZE);

  String chipId = String(ESP.getChipId(), HEX);
  String clientId = MQTT_DISCOVERY_BASE + chipId;

  Serial.println("MQTT: connecting to " + String(MQTT_SERVER) + ":" + String(MQTT_PORT));
  if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD)) {
    Serial.println("MQTT: connected");
    delay(150); // allow MQTT session to fully establish
  } else {
    Serial.print("MQTT: connect failed, rc=");
    Serial.println(mqttClient.state());
  }
} // connectToMqtt()

// -------------------------------
// Sensor Definition Structure
// -------------------------------
struct SensorDef {
  const char *id_suffix;                   // "temp_c"
  const char *name;                        // "WX Temp C"
  const char *unit;                        // "C" (HA adds degree symbol) or nullptr
  const char *device_class;                // "temperature" or nullptr
  const char *icon;                        // "mdi:thermometer" or nullptr
  const char *value_template;              // "{{ value_json.temp_c }}"
  const char *entity_category;             // "diagnostic" or nullptr
  const char *state_class;                 // "measurement" or nullptr
  const char *suggested_display_precision; // "0" or "1" or "2" or nullptr
};

// -------------------------------
// Sensor Table
// -------------------------------
const SensorDef SENSORS[] = {

    // Temperature (HA auto-converts to °F)
    {"temp", "WX Temperature", "C", "temperature", "mdi:thermometer", "{{ value_json.temp_c }}", nullptr, "measurement",
     "1"},

    // Humidity (float, physical measurement)
    {"hum", "WX Humidity", "%", "humidity", "mdi:water-percent", "{{ value_json.humidity }}", nullptr, "measurement",
     "0"},

    // Pressure
    {"press", "WX Pressure", "hPa", "atmospheric_pressure", "mdi:gauge", "{{ value_json.seaLevelPressure }}", nullptr,
     "measurement", "1"},

    // Lux (float, physical measurement)
    {"lux", "WX Lux", "lx", "illuminance", "mdi:weather-sunny", "{{ value_json.lux }}", nullptr, "measurement", "0"},

    // Battery percentage (NOT allowed to have state_class)
    {"batt", "WX Battery", "%", "battery", "mdi:battery", "{{ value_json.battery }}", "diagnostic", nullptr, nullptr},

    // Battery voltage (float, physical measurement)
    {"batt_v", "WX Battery Voltage", "V", "voltage", "mdi:battery", "{{ value_json.battery_voltage }}", "diagnostic",
     "measurement", "2"},

    // RSSI (float, physical measurement)
    {"rssi", "WX RSSI", "dBm", "signal_strength", "mdi:wifi", "{{ value_json.rssi }}", "diagnostic", "measurement",
     "0"},

    // Wake Time
    {"wake_time", "Wake Time", "s", nullptr, "mdi:timer", "{{ value_json.wake_time }}", "diagnostic", "measurement",
     "2"}};

const size_t SENSOR_COUNT = sizeof(SENSORS) / sizeof(SENSORS[0]);

// -------------------------------
// publishDiscovery()
// -------------------------------
static void publishDiscovery() {
  String chipId = String(ESP.getChipId(), HEX);
  String baseId = String(MQTT_DISCOVERY_BASE) + chipId; // "wx3_1a2b3c4d"
  String topic;
  String payload;

  // ----- DEVICE OBJECT (shared by all sensors) -----
  JsonDocument j_device;
  j_device["identifiers"][0] = baseId; // consistent with MQTT base ID
  j_device["name"] = String(DEVICE_NAME_PREFIX) + "_" + chipId;
  j_device["model"] = DEVICE_MODEL;
  j_device["manufacturer"] = DEVICE_MAKER;

  // ----- LOOP THROUGH SENSOR DEFINITIONS -----
  for (size_t i = 0; i < SENSOR_COUNT; ++i) {
    const SensorDef &s = SENSORS[i];

    // Build discovery topic
    topic = "homeassistant/sensor/" + baseId + "_" + String(s.id_suffix) + "/config";

    JsonDocument j;

    j["name"] = s.name;
    j["unique_id"] = baseId + "_" + String(s.id_suffix);

    // Construct the dynamic state topic
    String dynamicStateTopic = String(BASE_TOPIC_PATH) + chipId + "/state";
    j["state_topic"] = dynamicStateTopic;

    if (s.unit)
      j["unit_of_measurement"] = s.unit;

    if (s.device_class)
      j["device_class"] = s.device_class;

    if (s.icon)
      j["icon"] = s.icon;

    if (s.value_template)
      j["value_template"] = s.value_template;

    if (s.entity_category)
      j["entity_category"] = s.entity_category;

    // NEW: state_class (only if provided)
    if (s.state_class)
      j["state_class"] = s.state_class;

    // NEW: suggested_display_precision (convert string â†’ int)
    if (s.suggested_display_precision)
      j["suggested_display_precision"] = atoi(s.suggested_display_precision);

    // Device metadata (unchanged)
    j["device"] = j_device;

    payload = "";
    serializeJson(j, payload);

    mqttClient.publish(topic.c_str(), payload.c_str(), true);
    mqttClient.loop();
  }
  Serial.println("MQTT: discovery published");
} // publishDiscovery()

// -------------------------------
// publishToMqtt()
// -------------------------------
void publishToMqtt() {
  if (!mqttClient.connected()) {
    Serial.println("MQTT: not connected, skipping discover & publish");
    return;
  }
  unsigned int discoveryCount = DISCOVERY_INTERVAL_HOURS * 3600UL / SLEEP_INTERVAL_SECONDS;
  // if (rtcData.wakeCount % discoveryCount == 0) {
  publishDiscovery();
  mqttClient.loop();
  // }

  JsonDocument j_publish;
  j_publish["temp_c"] = sensorData.celsius;
  j_publish["humidity"] = sensorData.humidity;
  j_publish["seaLevelPressure"] = sensorData.seaLevelPressure;
  j_publish["lux"] = sensorData.lux;
  j_publish["battery"] = sensorData.battery;
  j_publish["battery_voltage"] = sensorData.battery_voltage;
  j_publish["rssi"] = sensorData.wifiRSSI;
  j_publish["wake_time"] = rtcData.timeAwake / 1000.0;

  char buffer[MQTT_MAX_PACKET_SIZE];
  size_t jsonBytes = serializeJson(j_publish, buffer, sizeof(buffer));

  Serial.print("JSON packet size: ");
  Serial.print(jsonBytes);
  Serial.print(" bytes (buffer ");
  Serial.print(sizeof(buffer));
  Serial.println(" bytes available)");

  if (jsonBytes >= sizeof(buffer) - 1) {
    Serial.println("WARNING: JSON truncated! Increase buffer size");
  }

  Serial.println("Buffer contents:");
  Serial.println(buffer);

<<<<<<< HEAD
  // Get the chip ID again to build the same topic
  String chipId = String(ESP.getChipId(), HEX);
  String dynamicStateTopic = String(BASE_TOPIC_PATH) + chipId + "/state";

  mqttClient.publish(dynamicStateTopic.c_str(), buffer, true);
  mqttClient.loop();

  mqttClient.disconnect();
  delay(50);

  writeRTC();
  == == == = const char *topic = "home/weather/wx3/state";
  mqttClient.publish(topic, buffer, true);
  mqttClient.loop(); // ensure the publish is sent
  delay(20);         // small delay to improve reliability of MQTT transmission before disconnecting
  mqttClient.disconnect();
>>>>>>> c93480a (Work in progress before rebase)
} // publishToMqtt()