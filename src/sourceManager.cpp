#include "sourceManager.h"
#include "display.h"
#include <Arduino.h>

// Variables for button handling
static unsigned long lastButtonPress = 0;
static bool lastButtonState = HIGH;
static const unsigned long debounceDelay = 200;

void initSourceManager() {
    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
    
    // Ensure current source index is valid
    if (globalConfig.currentSourceIndex >= globalConfig.sourceCount) {
        globalConfig.currentSourceIndex = 0;
    }
    
    Serial.printf("Source Manager initialized. Current source: %d\n", globalConfig.currentSourceIndex);
    updateCurrentDisplay();
}

void handleBootButton() {
    bool currentButtonState = digitalRead(BOOT_BUTTON_PIN);
    unsigned long currentTime = millis();
    
    // Check for button press (LOW because of pull-up)
    if (currentButtonState == LOW && lastButtonState == HIGH && 
        (currentTime - lastButtonPress) > debounceDelay) {
        
        lastButtonPress = currentTime;
        nextSource();
        Serial.printf("Button pressed - switched to source %d\n", globalConfig.currentSourceIndex);
    }
    
    lastButtonState = currentButtonState;
}

void nextSource() {
    if (globalConfig.sourceCount == 0) {
        return;
    }
    
    // Find next active source
    uint8_t startIndex = globalConfig.currentSourceIndex;
    do {
        globalConfig.currentSourceIndex = (globalConfig.currentSourceIndex + 1) % globalConfig.sourceCount;
    } while (!globalConfig.sources[globalConfig.currentSourceIndex].active && 
             globalConfig.currentSourceIndex != startIndex);
    
    updateCurrentDisplay();
    saveConfigToEEPROM(); // Save current source index
}

void updateCurrentDisplay() {
    clearMatrix16x8();
    
    if (globalConfig.sourceCount == 0) {
        // No sources configured - show configuration message
        showConfigurationMessage();
        mx.update();
        return;
    }
    
    Source* currentSource = getCurrentSource();
    if (currentSource == nullptr || !currentSource->active) {
        // Display "No Source" message
        Serial.println("No active source to display");
        showConfigurationMessage();
        mx.update();
        return;
    }
    
    Serial.printf("Displaying source: %s\n", currentSource->name);
    
    // Update display with current sensor values from runtime data
    uint8_t currentCol = 0;
    for (int i = 0; i < currentSource->sensorCount; i++) {
        if (currentSource->sensors[i].active) {
            SensorData& sensorData = runtimeData[globalConfig.currentSourceIndex].sensors[i];
            
            if (sensorData.hasData) {
                // Display all values for this sensor
                for (uint8_t valueIndex = 0; valueIndex < sensorData.valueCount; valueIndex++) {
                    if (currentCol < 16) {  // Valid columns are 0-15
                        showGpuUsage(currentCol + 1, sensorData.values[valueIndex]); // +1 because function expects 1-16
                        currentCol++;
                    } else {
                        break; // No more columns available
                    }
                }
            } else {
                // No data yet, skip the allocated bars
                currentCol += currentSource->sensors[i].bars;
            }
        }
    }
    
    // Update the display
    mx.update();
}

Source* getCurrentSource() {
    if (globalConfig.currentSourceIndex >= globalConfig.sourceCount) {
        return nullptr;
    }
    
    return &globalConfig.sources[globalConfig.currentSourceIndex];
}

void setCurrentSourceIndex(uint8_t index) {
    if (index < globalConfig.sourceCount) {
        globalConfig.currentSourceIndex = index;
        updateCurrentDisplay();
        saveConfigToEEPROM();
    }
}

int addSource(const char* name) {
    if (globalConfig.sourceCount >= MAX_SOURCES) {
        return -1; // No more space
    }
    
    uint8_t newIndex = globalConfig.sourceCount;
    Source& newSource = globalConfig.sources[newIndex];
    
    memset(&newSource, 0, sizeof(Source));
    strncpy(newSource.name, name, sizeof(newSource.name) - 1);
    newSource.active = true;
    newSource.sensorCount = 0;
    newSource.totalBars = 0;
    
    globalConfig.sourceCount++;
    saveConfigToEEPROM();
    
    Serial.printf("Added source '%s' at index %d\n", name, newIndex);
    return newIndex;
}

bool removeSource(uint8_t sourceIndex) {
    if (sourceIndex >= globalConfig.sourceCount) {
        return false;
    }
    
    // Shift sources down
    for (uint8_t i = sourceIndex; i < globalConfig.sourceCount - 1; i++) {
        globalConfig.sources[i] = globalConfig.sources[i + 1];
    }
    
    globalConfig.sourceCount--;
    
    // Adjust current source index if necessary
    if (globalConfig.currentSourceIndex >= globalConfig.sourceCount) {
        globalConfig.currentSourceIndex = 0;
    }
    
    saveConfigToEEPROM();
    updateCurrentDisplay();
    return true;
}

int addSensorToSource(uint8_t sourceIndex, const char* topic, uint8_t bars) {
    if (sourceIndex >= globalConfig.sourceCount || bars == 0 || bars > 16) {
        return -1;
    }
    
    Source& source = globalConfig.sources[sourceIndex];
    
    if (source.sensorCount >= MAX_SENSORS_PER_SOURCE) {
        return -2; // Too many sensors
    }
    
    if (source.totalBars + bars > 16) {
        return -3; // Too many bars
    }
    
    uint8_t newSensorIndex = source.sensorCount;
    Sensor& newSensor = source.sensors[newSensorIndex];
    
    strncpy(newSensor.topic, topic, sizeof(newSensor.topic) - 1);
    newSensor.bars = bars;
    newSensor.active = true;
    
    source.sensorCount++;
    source.totalBars += bars;
    
    saveConfigToEEPROM();
    
    Serial.printf("Added sensor '%s' (%d bars) to source %d\n", topic, bars, sourceIndex);
    return newSensorIndex;
}

bool removeSensorFromSource(uint8_t sourceIndex, uint8_t sensorIndex) {
    if (sourceIndex >= globalConfig.sourceCount) {
        return false;
    }
    
    Source& source = globalConfig.sources[sourceIndex];
    
    if (sensorIndex >= source.sensorCount) {
        return false;
    }
    
    // Update total bars
    source.totalBars -= source.sensors[sensorIndex].bars;
    
    // Shift sensors down
    for (uint8_t i = sensorIndex; i < source.sensorCount - 1; i++) {
        source.sensors[i] = source.sensors[i + 1];
    }
    
    source.sensorCount--;
    
    saveConfigToEEPROM();
    updateCurrentDisplay();
    return true;
}

bool validateSourceBars(const Source& source) {
    uint8_t totalBars = 0;
    for (int i = 0; i < source.sensorCount; i++) {
        if (source.sensors[i].active) {
            totalBars += source.sensors[i].bars;
        }
    }
    return totalBars <= 16;
}

void updateSensorDisplay(uint8_t sourceIndex, const char* topic, int value) {
    if (sourceIndex >= globalConfig.sourceCount) {
        return;
    }
    
    Source& source = globalConfig.sources[sourceIndex];
    
    // Find the sensor with matching topic
    for (int i = 0; i < source.sensorCount; i++) {
        if (source.sensors[i].active && strcmp(source.sensors[i].topic, topic) == 0) {
            // For single value updates, treat it as a single-bar sensor
            SensorData& sensorData = runtimeData[sourceIndex].sensors[i];
            sensorData.values[0] = value;
            sensorData.valueCount = 1;
            sensorData.hasData = true;
            
            // If this is the currently displayed source, update the display
            if (sourceIndex == globalConfig.currentSourceIndex) {
                updateCurrentDisplay();
            }
            break;
        }
    }
}

void showConfigurationMessage() {
    // Clear the matrix first
    clearMatrix16x8();
    
    // Show a simple pattern to indicate "Configure"
    // Create a simple "C" pattern on the left side
    for (int row = 1; row < 7; row++) {
        setPixel16x8(0, row, true);
        if (row == 1 || row == 6) {
            setPixel16x8(1, row, true);
            setPixel16x8(2, row, true);
        }
    }
    
    // Show some dots on the right side to indicate waiting
    setPixel16x8(14, 2, true);
    setPixel16x8(14, 4, true);
    setPixel16x8(14, 6, true);
    
    // Update the display
    mx.update();
    
    Serial.println("Showing configuration message - Please use web interface to add sources");
}


