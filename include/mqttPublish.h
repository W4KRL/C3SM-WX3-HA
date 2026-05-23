/**
 * @file mqttPublish.h
 * @author Karl Berger / Claude Code
 * @date 2026.05.23
 * @brief MQTT connection and publishing interface for ESP32-C3 weather station.
 *
 * Declares the public functions for establishing an MQTT session and publishing
 * sensor data to Home Assistant. Discovery publishing is handled automatically
 * based on wake‑cycle count.
 *
 * Responsibilities:
 *   - Connect to MQTT broker using device‑unique client ID
 *   - Publish Home Assistant discovery topics
 *   - Publish sensor JSON payload to the state topic
 *
 * Dependencies:
 *   - config.h      (MQTT server, topics, device metadata)
 *   - globals.h     (sensorData)
 *   - rtc.h         (wake count, timeAwake)
 *   - sensors.h     (sensor definitions)
 */

#pragma once

#include <Arduino.h>

void connectToMqtt();
void publishToMqtt();
