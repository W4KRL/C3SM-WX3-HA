/**
 * @file mqttPublish.cpp
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief Implementation of MQTT connection, discovery, and sensor publishing.
 *
 * Contains the MQTT client instance and all logic required to publish both
 * Home Assistant discovery messages and the periodic sensor state payload.
 * Discovery is published every N wake cycles as configured in config.h.
 *
 * Key behaviors:
 *   - Builds device‑unique MQTT client ID from ESP chip ID
 *   - Publishes discovery topics for each defined sensor
 *   - Serializes sensor data into a bounded JSON buffer
 *   - Publishes retained state payload to Home Assistant
 *   - Disconnects cleanly before deep sleep
 *
 * Notes:
 *   - MQTT_MAX_PACKET_SIZE is set in config to ensure buffer safety
 *   - Uses static WiFiClient + PubSubClient instances local to this module
 */

#include "mqttPublish.h" // MQTT connection and publishing implementation
#include <ArduinoJson.h> // JSON serialization for MQTT payloads
#include <WiFi.h>        // Wi-Fi functions and RSSI access
#include <Arduino.h>
extern HardwareSerial Serial;
#include <WiFiClient.h>   // Wi-Fi client for MQTT connection
#include <PubSubClient.h> // MQTT client library

#include "config.h"  // Wi-Fi, MQTT, and device configuration constants
#include "globals.h" // global variables for sensor data and alarms
#include "rtc.h"     // RTC persistence for wake counters and Wi-Fi fast-connect data
#include "secrets.h" // Wi-Fi and MQTT credentials (excluded from version control)
#include "sensors.h" // sensor data structures and acquisition routines

static WiFiClient wifiClient;
static PubSubClient mqttClient(wifiClient);

// -------------------------------
// Sensor Definition Structure
// -------------------------------
struct SensorDef {
  const char *id_suffix;
  const char *name;
  const char *unit;
  const char *device_class;
  const char *icon;
  const char *value_template;
  const char *entity_category;
  const char *state_class;
  const char *suggested_display_precision;
};

// -------------------------------
// Sensor Table
// -------------------------------
static const SensorDef SENSORS[] = {
    {"temp", "WX Temperature", "°C", "temperature", "mdi:thermometer", "{{ value_json.temp_c }}", nullptr,
     "measurement", "1"},

    {"hum", "WX Humidity", "%", "humidity", "mdi:water-percent", "{{ value_json.humidity }}", nullptr, "measurement",
     "0"},

    {"press", "WX Pressure", "hPa", "atmospheric_pressure", "mdi:gauge", "{{ value_json.seaLevelPressure }}", nullptr,
     "measurement", "1"},

    {"lux", "WX Lux", "lx", "illuminance", "mdi:weather-sunny", "{{ value_json.lux }}", nullptr, "measurement", "0"},

    {"batt", "WX Battery", "%", "battery", "mdi:battery", "{{ value_json.battery }}", "diagnostic", nullptr, nullptr},

    {"batt_v", "WX Battery Voltage", "V", "voltage", "mdi:battery", "{{ value_json.battery_voltage }}", "diagnostic",
     "measurement", "2"},

    {"rssi", "WX RSSI", "dBm", "signal_strength", "mdi:wifi", "{{ value_json.rssi }}", "diagnostic", "measurement",
     "0"},

    {"wake_time", "Wake Time", "s", nullptr, "mdi:timer", "{{ value_json.wake_time }}", "diagnostic", "measurement",
     "2"},
};

static const size_t SENSOR_COUNT = sizeof(SENSORS) / sizeof(SENSORS[0]);

// -------------------------------
// MQTT Connect
// -------------------------------
void connectToMqtt() {
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setBufferSize(MQTT_MAX_PACKET_SIZE);

  String chipId = String((uint32_t)ESP.getEfuseMac(), HEX);
  String clientId = (String)DEVICE_ID + "_" + chipId;

  Serial.println("MQTT: connecting to " + String(MQTT_SERVER) + ":" + String(MQTT_PORT));

  if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD)) {
    Serial.println("MQTT: connected");
    delay(150);
  } else {
    Serial.print("MQTT: connect failed, rc=");
    Serial.println(mqttClient.state());
  }
}

// -------------------------------
// MQTT Discovery
// -------------------------------
static void publishDiscovery() {
  String chipId = String((uint32_t)ESP.getEfuseMac(), HEX);
  String baseId = (String)DEVICE_ID + "_" + chipId;
  String stateTopic = String(STATE_TOPIC_BASE) + "/" + DEVICE_ID + "/state";

  JsonDocument j_device;
  j_device["identifiers"][0] = baseId;
  j_device["name"] = String(DEVICE_NAME_PREFIX) + " " + chipId;
  j_device["model"] = DEVICE_MODEL;
  j_device["manufacturer"] = DEVICE_MAKER;

  for (size_t i = 0; i < SENSOR_COUNT; ++i) {
    const SensorDef &s = SENSORS[i];

    String uniqueId = baseId + "_" + String(s.id_suffix);
    String topic = String(DISCOVERY_PREFIX) + "/sensor/" + uniqueId + "/config";

    JsonDocument j;
    j["name"] = s.name;
    j["unique_id"] = uniqueId;
    j["state_topic"] = stateTopic;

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
    if (s.state_class)
      j["state_class"] = s.state_class;
    if (s.suggested_display_precision)
      j["suggested_display_precision"] = atoi(s.suggested_display_precision);

    j["device"] = j_device;

    String payload;
    serializeJson(j, payload);
    mqttClient.publish(topic.c_str(), payload.c_str(), true);
    mqttClient.loop();
  }

  Serial.println("MQTT: discovery published");
}

// -------------------------------
// Publish Sensor Payload
// -------------------------------
void publishToMqtt() {
  if (!mqttClient.connected()) {
    Serial.println("MQTT: not connected, skipping publish");
    return;
  }

  if (rtcData.wakeCount % DISCOVERY_CYCLES == 0) {
    publishDiscovery();
    mqttClient.loop();
  }

  JsonDocument j;
  j["temp_c"] = sensorData.celsius;
  j["humidity"] = sensorData.humidity;
  j["seaLevelPressure"] = sensorData.seaLevelPressure;
  j["lux"] = sensorData.lux;
  j["battery"] = sensorData.battery;
  j["battery_voltage"] = sensorData.battery_voltage;
  j["rssi"] = sensorData.wifiRSSI;
  j["wake_time"] = rtcData.timeAwake / 1000.0;

  char buffer[MQTT_MAX_PACKET_SIZE];
  size_t jsonBytes = serializeJson(j, buffer, sizeof(buffer));

  Serial.printf("JSON packet size: %u bytes (buffer %u)\n", (unsigned)jsonBytes, (unsigned)sizeof(buffer));

  if (jsonBytes >= sizeof(buffer) - 1) {
    Serial.println("WARNING: JSON truncated! Increase buffer size");
  }

  mqttClient.publish(STATE_TOPIC, buffer, true);
  mqttClient.loop();
  delay(20);
  mqttClient.disconnect();
}
