#pragma once
#include "config.h"
#include <PubSubClient.h>
#include <ArduinoJson.h>

extern PubSubClient client;

void initMQTT();
void mqttLoop();
void subscribeToAllTopics();
void mqttCallback(char *topic, byte *payload, unsigned int length);
void handleSensorValues(const char* topic, JsonArray values);
