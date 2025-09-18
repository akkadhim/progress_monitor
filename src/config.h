#pragma once

#include <Arduino.h>

// Constants
#define MAX_SOURCES 8           // Increased for more flexibility
#define MAX_SENSORS_PER_SOURCE 4 // Reduced since each sensor can have many bars
#define EEPROM_SIZE 4096
#define BOOT_BUTTON_PIN 0

// Runtime sensor data (not stored in EEPROM)
struct SensorData {
    int values[16];      // Current values for each bar (0-100)
    uint8_t valueCount;  // Number of valid values
    bool hasData;        // Whether this sensor has received data
};

// Runtime source data (not stored in EEPROM)
struct SourceData {
    SensorData sensors[MAX_SENSORS_PER_SOURCE];
};

// Global runtime data
extern SourceData runtimeData[MAX_SOURCES];

// Sensor structure - represents a single topic/sensor with bar allocation
struct Sensor {
    char topic[48];      // MQTT topic name
    uint8_t bars;        // Number of bars this sensor uses (1-16)
    bool active;         // Whether this sensor is active
    // Note: current values are stored in RAM only, not in EEPROM
};

// Source structure - represents a collection of sensors (max 16 bars total)
struct Source {
    char name[24];       // Source name for display (reduced from 32)
    Sensor sensors[MAX_SENSORS_PER_SOURCE];
    uint8_t sensorCount; // Number of active sensors
    uint8_t totalBars;   // Total bars used by all sensors
    bool active;         // Whether this source is active
};

// Server configuration structure
struct ServerConfig {
    char mqtt_server[64]; // Increased back to 64 for long hostnames
    int mqtt_port;
    char mqtt_user[24];   // Keep reduced
    char mqtt_pass[24];   // Keep reduced
    char wifi_ssid[24];   // Keep reduced
    char wifi_pass[24];   // Keep reduced
};

// Main configuration structure
struct Config {
    ServerConfig server;
    Source sources[MAX_SOURCES];
    uint8_t sourceCount;
    uint8_t currentSourceIndex;  // Currently displayed source
    uint32_t checksum;           // For EEPROM validation
};

extern Config globalConfig;

// Function declarations
void initConfig();
void loadConfigFromEEPROM();
void saveConfigToEEPROM();
void resetConfig();
uint32_t calculateChecksum(const Config& config);
bool isConfigValid();
