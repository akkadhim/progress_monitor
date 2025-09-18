#include "fan.h"
#include "config.h"
#include <EEPROM.h>

// Global fan configuration instance
FanConfig fanConfig;

// EEPROM address for fan config (after main config)
#define FAN_CONFIG_ADDRESS (EEPROM_SIZE - sizeof(FanConfig) - sizeof(uint32_t))
#define FAN_CONFIG_CHECKSUM_ADDRESS (EEPROM_SIZE - sizeof(uint32_t))

void initFan() {
    // Configure PWM pin
    pinMode(FAN_PWM_PIN, OUTPUT);
    
    // Setup PWM channel
    ledcSetup(FAN_PWM_CHANNEL, FAN_PWM_FREQUENCY, FAN_PWM_RESOLUTION);
    ledcAttachPin(FAN_PWM_PIN, FAN_PWM_CHANNEL);
    
    // Load fan configuration from EEPROM
    loadFanConfig();
    
    // Set initial fan speed to minimum
    setFanSpeed(fanConfig.minSpeed);
    
    Serial.println("Fan control initialized");
    Serial.printf("Fan columns: %d to %d\n", fanConfig.startColumn, fanConfig.endColumn);
    Serial.printf("Fan speed range: %d to %d\n", fanConfig.minSpeed, fanConfig.maxSpeed);
}

void updateFanSpeed() {
    if (!fanConfig.enabled) {
        setFanSpeed(0);
        return;
    }
    
    // Calculate average level from specified columns
    uint8_t averageLevel = calculateAverageLevel();
    
    // Map the average level to fan speed
    uint8_t fanSpeed = 0;
    
    if (averageLevel >= fanConfig.minTrigger) {
        if (averageLevel >= fanConfig.maxTrigger) {
            fanSpeed = fanConfig.maxSpeed;
        } else {
            // Linear interpolation between min and max speed
            uint8_t levelRange = fanConfig.maxTrigger - fanConfig.minTrigger;
            uint8_t speedRange = fanConfig.maxSpeed - fanConfig.minSpeed;
            uint8_t relativeLevel = averageLevel - fanConfig.minTrigger;
            
            fanSpeed = fanConfig.minSpeed + (relativeLevel * speedRange) / levelRange;
        }
    } else {
        fanSpeed = 0; // Below minimum trigger, turn off fan
    }
    
    setFanSpeed(fanSpeed);
}

void setFanSpeed(uint8_t speed) {
    // Ensure speed is within valid range
    speed = constrain(speed, 0, 255);
    
    // Write PWM value to the pin
    ledcWrite(FAN_PWM_CHANNEL, speed);
    
    static uint8_t lastSpeed = 255; // Initialize to invalid value
    if (speed != lastSpeed) {
        Serial.printf("Fan speed set to: %d (%.1f%%)\n", speed, (speed / 255.0) * 100.0);
        lastSpeed = speed;
    }
}

uint8_t calculateAverageLevel() {
    if (!fanConfig.enabled || fanConfig.startColumn > fanConfig.endColumn || 
        fanConfig.endColumn >= 16) {
        return 0;
    }
    
    uint32_t totalLevel = 0;
    uint8_t columnCount = 0;
    
    // Get the current source
    if (globalConfig.currentSourceIndex >= globalConfig.sourceCount) {
        return 0;
    }
    
    SourceData& currentSource = runtimeData[globalConfig.currentSourceIndex];
    
    // Calculate average across specified columns
    for (uint8_t col = fanConfig.startColumn; col <= fanConfig.endColumn; col++) {
        // Find which sensor and bar this column belongs to
        uint8_t currentBar = 0;
        bool found = false;
        
        for (uint8_t s = 0; s < MAX_SENSORS_PER_SOURCE && !found; s++) {
            if (!currentSource.sensors[s].hasData) continue;
            
            for (uint8_t b = 0; b < currentSource.sensors[s].valueCount; b++) {
                if (currentBar == col) {
                    totalLevel += currentSource.sensors[s].values[b];
                    columnCount++;
                    found = true;
                    break;
                }
                currentBar++;
            }
        }
    }
    
    if (columnCount == 0) {
        return 0;
    }
    
    return totalLevel / columnCount;
}

void loadFanConfig() {
    // Read fan config from EEPROM
    EEPROM.get(FAN_CONFIG_ADDRESS, fanConfig);
    
    // Read checksum
    uint32_t storedChecksum;
    EEPROM.get(FAN_CONFIG_CHECKSUM_ADDRESS, storedChecksum);
    
    // Calculate current checksum
    uint32_t calculatedChecksum = 0;
    uint8_t* configBytes = (uint8_t*)&fanConfig;
    for (size_t i = 0; i < sizeof(FanConfig); i++) {
        calculatedChecksum += configBytes[i];
    }
    
    // If checksum doesn't match or config seems invalid, reset to defaults
    if (storedChecksum != calculatedChecksum || 
        fanConfig.startColumn > 15 || fanConfig.endColumn > 15 ||
        fanConfig.startColumn > fanConfig.endColumn) {
        Serial.println("Invalid fan config in EEPROM, using defaults");
        resetFanConfig();
    } else {
        Serial.println("Fan config loaded from EEPROM");
    }
}

void saveFanConfig() {
    // Calculate checksum
    uint32_t checksum = 0;
    uint8_t* configBytes = (uint8_t*)&fanConfig;
    for (size_t i = 0; i < sizeof(FanConfig); i++) {
        checksum += configBytes[i];
    }
    
    // Write config and checksum to EEPROM
    EEPROM.put(FAN_CONFIG_ADDRESS, fanConfig);
    EEPROM.put(FAN_CONFIG_CHECKSUM_ADDRESS, checksum);
    EEPROM.commit();
    
    Serial.println("Fan config saved to EEPROM");
}

void resetFanConfig() {
    // Set default values
    fanConfig.enabled = true;
    fanConfig.startColumn = 0;     // Default to first 8 columns (col 0-7)
    fanConfig.endColumn = 7;
    fanConfig.minSpeed = 80;       // Minimum 30% speed to ensure fan starts
    fanConfig.maxSpeed = 255;      // Maximum 100% speed
    fanConfig.minTrigger = 20;     // Start fan at 20% average level
    fanConfig.maxTrigger = 80;     // Full speed at 80% average level
    
    saveFanConfig();
    Serial.println("Fan config reset to defaults");
}
