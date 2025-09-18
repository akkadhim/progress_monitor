#pragma once

#include <Arduino.h>

// Pin configuration
#define FAN_PWM_PIN 12        // GPIO12 for PWM output to MOSFET module
#define FAN_PWM_CHANNEL 0     // PWM channel (ESP32 has 16 channels)
#define FAN_PWM_FREQUENCY 25000  // 25kHz frequency (good for fans)
#define FAN_PWM_RESOLUTION 8  // 8-bit resolution (0-255)

// Configuration structure for fan control
struct FanConfig {
    bool enabled;             // Whether fan control is enabled
    uint8_t startColumn;      // Starting column for average calculation (0-15)
    uint8_t endColumn;        // Ending column for average calculation (0-15)
    uint8_t minSpeed;         // Minimum fan speed (0-255)
    uint8_t maxSpeed;         // Maximum fan speed (0-255)
    uint8_t minTrigger;       // Minimum average level to start fan (0-100)
    uint8_t maxTrigger;       // Maximum average level for full speed (0-100)
};

// Global fan configuration
extern FanConfig fanConfig;

// Function declarations
void initFan();
void updateFanSpeed();
void setFanSpeed(uint8_t speed);
uint8_t calculateAverageLevel();
void loadFanConfig();
void saveFanConfig();
void resetFanConfig();
