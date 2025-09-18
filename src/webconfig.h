#pragma once
#include <WebServer.h>
#include "config.h"

extern WebServer server;

// Web server functions
void initWebServer();

// HTTP handlers
void handleRoot();
void handleSources();
void handleAddSource();
void handleEditSource();
void handleDeleteSource();
void handleAddSensor();
void handleDeleteSensor();
void handleServerConfig();
void handleSaveServerConfig();
void handleFanConfig();
void handleSaveFanConfig();
void handleReset();
void handleDisconnect();

// Utility functions
String generateSourcesPage();
String generateEditSourcePage(uint8_t sourceIndex);
String generateServerConfigPage();
String generateFanConfigPage();
