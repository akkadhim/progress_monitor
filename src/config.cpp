#include "config.h"
#include <EEPROM.h>

Config globalConfig;
SourceData runtimeData[MAX_SOURCES];

void initConfig() {
    EEPROM.begin(EEPROM_SIZE);
    
    // Debug: Print structure sizes
    Serial.printf("Config structure size: %d bytes (EEPROM size: %d bytes)\n", 
                 sizeof(Config), EEPROM_SIZE);
    Serial.printf("Source structure size: %d bytes\n", sizeof(Source));
    Serial.printf("Sensor structure size: %d bytes\n", sizeof(Sensor));
    
    // Initialize runtime data
    memset(runtimeData, 0, sizeof(runtimeData));
    
    loadConfigFromEEPROM();
    
    // If config is invalid, reset to defaults
    if (!isConfigValid()) {
        Serial.println("Invalid config detected, resetting to defaults");
        resetConfig();
    }
}

void loadConfigFromEEPROM() {
    EEPROM.get(0, globalConfig);
    Serial.println("Configuration loaded from EEPROM");
    
    // Debug output
    Serial.printf("Sources loaded: %d\n", globalConfig.sourceCount);
    for (int i = 0; i < globalConfig.sourceCount; i++) {
        if (globalConfig.sources[i].active) {
            Serial.printf("Source %d: %s (%d sensors)\n", 
                i, globalConfig.sources[i].name, globalConfig.sources[i].sensorCount);
        }
    }
}

void saveConfigToEEPROM() {
    globalConfig.checksum = calculateChecksum(globalConfig);
    EEPROM.put(0, globalConfig);
    EEPROM.commit();
    Serial.println("Configuration saved to EEPROM");
}

void resetConfig() {
    memset(&globalConfig, 0, sizeof(Config));
    
    // Set default server config
    strcpy(globalConfig.server.mqtt_server, "");
    globalConfig.server.mqtt_port = 8883;
    strcpy(globalConfig.server.mqtt_user, "");
    strcpy(globalConfig.server.mqtt_pass, "");
    strcpy(globalConfig.server.wifi_ssid, "");
    strcpy(globalConfig.server.wifi_pass, "");
    
    // Start with no sources - user will add them via web interface
    globalConfig.sourceCount = 0;
    globalConfig.currentSourceIndex = 0;
    
    saveConfigToEEPROM();
}

uint32_t calculateChecksum(const Config& config) {
    uint32_t checksum = 0;
    const uint8_t* data = (const uint8_t*)&config;
    
    // Calculate checksum excluding the checksum field itself
    size_t size = sizeof(Config) - sizeof(uint32_t);
    
    for (size_t i = 0; i < size; i++) {
        checksum += data[i];
    }
    
    return checksum;
}

bool isConfigValid() {
    // Check if sourceCount is reasonable
    if (globalConfig.sourceCount > MAX_SOURCES) {
        Serial.printf("Config invalid: sourceCount (%d) > MAX_SOURCES (%d)\n", 
                     globalConfig.sourceCount, MAX_SOURCES);
        return false;
    }
    
    // Allow zero sources (will be configured via web interface)
    if (globalConfig.sourceCount > 0) {
        // Check if currentSourceIndex is valid only when we have sources
        if (globalConfig.currentSourceIndex >= globalConfig.sourceCount) {
            Serial.printf("Config invalid: currentSourceIndex (%d) >= sourceCount (%d)\n", 
                         globalConfig.currentSourceIndex, globalConfig.sourceCount);
            return false;
        }
    }
    
    // Verify checksum only if it's not zero (first boot will have zero checksum)
    if (globalConfig.checksum != 0) {
        uint32_t calculatedChecksum = calculateChecksum(globalConfig);
        if (globalConfig.checksum != calculatedChecksum) {
            Serial.printf("Config invalid: checksum mismatch. Stored: %u, Calculated: %u\n", 
                         globalConfig.checksum, calculatedChecksum);
            return false;
        }
    }
    
    Serial.println("Config validation passed");
    return true;
}
