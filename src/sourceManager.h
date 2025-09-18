#pragma once

#include "config.h"

// Source navigation functions
void initSourceManager();
void handleBootButton();
void nextSource();
void updateCurrentDisplay();
Source* getCurrentSource();
void setCurrentSourceIndex(uint8_t index);

// Source management functions
int addSource(const char* name);
bool removeSource(uint8_t sourceIndex);
int addSensorToSource(uint8_t sourceIndex, const char* topic, uint8_t bars);
bool removeSensorFromSource(uint8_t sourceIndex, uint8_t sensorIndex);
bool validateSourceBars(const Source& source);

// Display update functions
void updateSensorDisplay(uint8_t sourceIndex, const char* topic, int value);
void showConfigurationMessage();
