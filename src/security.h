#pragma once

// Security Configuration
// ======================

// Default access point settings
#define DEFAULT_AP_PREFIX "GPU_Monitor_"
#define DEFAULT_AP_PASSWORD "gpu12345"  // Known default for easy initial setup

// Web server security settings
#define WEB_SERVER_PORT 80
#define MAX_CLIENTS 4

// MQTT security settings
#define MQTT_KEEPALIVE 60
#define MQTT_SOCKET_TIMEOUT 15

// Configuration limits for security
#define MAX_SSID_LENGTH 32
#define MAX_PASSWORD_LENGTH 32
#define MAX_MQTT_SERVER_LENGTH 64
#define MAX_MQTT_USER_LENGTH 32
#define MAX_MQTT_PASS_LENGTH 32
#define MAX_TOPIC_LENGTH 48
#define MAX_SOURCE_NAME_LENGTH 24

// Timeouts and limits
#define WIFI_CONNECT_TIMEOUT 30000  // 30 seconds
#define MQTT_RECONNECT_INTERVAL 5000  // 5 seconds
#define BUTTON_DEBOUNCE_TIME 200  // 200ms

// Enable/disable debug output for production
#ifndef DEBUG_ENABLED
#define DEBUG_ENABLED 0  // Set to 1 for debugging, 0 for production
#endif

// Debug macros
#if DEBUG_ENABLED
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
  #define DEBUG_PRINTF(format, ...) Serial.printf(format, __VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(format, ...)
#endif
