/**
 * @file wifiMQTT.h
 * @author Karl Berger
 * @date 2026.04.15
 * @brief Public interface for Wi‑Fi association, MQTT session management,
 *        and Home Assistant MQTT Discovery publishing.
 *
 * This header declares the network‑layer API used by the ESP8266
 * deep‑sleep weather station. The implementation (wifiMQTT.cpp) provides:
 *
 *   - Fast Wi‑Fi reconnection using RTC‑cached channel and BSSID
 *   - MQTT client setup, connection, publishing, and teardown
 *   - Home Assistant MQTT Discovery configuration publishing
 *   - JSON state publishing for all sensor values
 *   - Controlled entry into deep sleep with RF configuration preserved
 *
 * These routines are optimized for deterministic behavior and minimal
 * wake‑time overhead in battery‑powered deployments.
 */

#pragma once

#define MQTT_MAX_PACKET_SIZE 512  // Go to 512 for safety

#include <Arduino.h>
#include <WiFiClient.h>
#include <PubSubClient.h>

void connectToWiFi();
void connectToMqtt();
void publishToMqtt();
void enterSleep(unsigned long sleep);