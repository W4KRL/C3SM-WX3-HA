/**
 * @file config.h
 * @author Karl Berger
 * @date 2026.05.02
 * @brief Configuration constants for station behavior, device identity,
 *        MQTT topics, and Wi‑Fi/MQTT credential templates.
 *
 * This header centralizes all compile‑time configuration parameters used
 * throughout the ESP8266 deep‑sleep weather station firmware, including:
 *
 *   - Station elevation and environmental calculation factors
 *   - Deep‑sleep interval timing and MQTT discovery interval
 *   - Wi‑Fi RSSI alarm thresholds
 *   - Device identity strings used in MQTT Discovery
 *   - MQTT topic roots and client identifiers
 *   - A documented template for the required secrets.h file
 */

#pragma once

// *******************************************************
// **************** STATION FACTORS **********************
// *******************************************************

// Enter your station altitude in meters
// https://www.freemaptools.com/elevation-finder.htm
const float STATION_ELEV = 90.0;

// calibrate your station's cell voltage reading by adjusting the fudge factor
// FUDGE_FACTOR is the ratio of the actual voltage to the measured voltage
const float FUDGE_FACTOR = 4.2 / 4.27;

// maximum sleep is 4,294 seconds (71.5 hours) due to ESP.deepSleep()
// accepting a maximum of 2^32-1 microseconds (about 71.5 hours)
const unsigned int SLEEP_INTERVAL_SECONDS = 600;
const unsigned int DISCOVERY_INTERVAL_HOURS = 12;

// You may change MIN_RSSI if you are consistently
// getting low RSSI warnings.
// MIN_RSSI should be in the range of -90 to -70
const long MIN_RSSI = -85;

// *******************************************************
// **************** DEVICE IDENTITY **********************
// *******************************************************
#define DEVICE_ID "wx3"                            // must be a macro for compile‑time concatenation
constexpr const char *DEVICE_MODEL = "D1M-WX3-HA"; // used in MQTT discovery and WiFi hostname
constexpr const char *DEVICE_MAKER = "IoT Kits";
constexpr const char *DEVICE_NAME_PREFIX = "WX3 Weather Station ";

// --- MQTT / HOME ASSISTANT TOPICS ---
#define DISCOVERY_PREFIX "homeassistant"
#define STATE_TOPIC_BASE "home/weather/"
#define STATE_TOPIC STATE_TOPIC_BASE DEVICE_ID "/state"

constexpr const char *MQTT_DISCOVERY_BASE = "wx3_";

// *******************************************************
// **************** SECRETS.H TEMPLATE *******************
// *******************************************************

/* secrets.h template

Create a secrets.h file in the include directory with the following content,
replacing the placeholders with your actual Wi-Fi and MQTT credentials.
This file is not checked into source control to keep your credentials secure.

!Copy from #pragma once to the end of the file, and fill in the values as
!indicated. Change {make this a comment} to  double slash marks.

#pragma once

{make this a comment} ===== WiFi secrets =========================================================
#define WIFI_SSID ""     // replace with your Wi‑Fi SSID
#define WIFI_PASSWORD "" // replace with your Wi‑Fi password

{make this a comment} ===== MQTT & Home Assistant secrets =========================================
#define MQTT_SERVER ""   // replace with your MQTT server IP address or hostname 
#define MQTT_PORT 1883   // replace with your MQTT server port if not 1883 
#define MQTT_USER ""     // replace with your MQTT username 
#define MQTT_PASSWORD "" // replace with your MQTT password
#define MQTT_CLIENTID "ESP8266_sleep_mode"	// replace with your MQTT client ID (must be unique on your MQTT server)

*/
