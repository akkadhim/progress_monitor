#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiManager.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "display.h"
#include "mqtt.h"
#include "sourceManager.h"
#include "displayTask.h"

WiFiClientSecure espClient;
PubSubClient client(espClient);

void mqttCallback(char *topic, byte *payload, unsigned int length) {
    Serial.print("[MQTT] Received: ");
    Serial.write(payload, length);
    Serial.println();
    
    // Convert payload to string
    String payloadStr = "";
    for (unsigned int i = 0; i < length; i++) {
        payloadStr += (char)payload[i];
    }
    
    // Try to parse as JSON first
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, payload, length);
    
    if (!error) {
        // Check if it has a "values" array (new format)
        if (doc.containsKey("values") && doc["values"].is<JsonArray>()) {
            handleSensorValues(topic, doc["values"]);
        } else {
            Serial.println("[MQTT] JSON format not supported. Expected: {\"values\": [1,2,3,...]}");
        }
    } else {
        // Handle simple numeric payload
        int value = payloadStr.toInt();
        
        // If conversion failed, try to extract percentage
        if (value == 0 && payloadStr != "0") {
            int percentIndex = payloadStr.indexOf('%');
            if (percentIndex > 0) {
                value = payloadStr.substring(0, percentIndex).toInt();
            } else {
                float floatValue = payloadStr.toFloat();
                value = (int)floatValue;
            }
        }
        
        // Update all sources that have this topic with single value
        for (uint8_t i = 0; i < globalConfig.sourceCount; i++) {
            updateSensorDisplay(i, topic, value);
        }
    }
}

void handleSensorValues(const char* topic, JsonArray values) {
    // Find matching sensor(s) in all sources
    for (uint8_t sourceIndex = 0; sourceIndex < globalConfig.sourceCount; sourceIndex++) {
        Source& source = globalConfig.sources[sourceIndex];
        
        for (uint8_t sensorIndex = 0; sensorIndex < source.sensorCount; sensorIndex++) {
            if (source.sensors[sensorIndex].active && 
                strcmp(source.sensors[sensorIndex].topic, topic) == 0) {
                
                // Check if array size matches sensor's bar count
                if (values.size() == source.sensors[sensorIndex].bars) {
                    // Store values in runtime data
                    SensorData& sensorData = runtimeData[sourceIndex].sensors[sensorIndex];
                    sensorData.valueCount = values.size();
                    sensorData.hasData = true;
                    
                    for (uint8_t i = 0; i < values.size() && i < 16; i++) {
                        sensorData.values[i] = values[i].as<int>();
                    }
                    
                    // Update display if this is the current source
                    if (sourceIndex == globalConfig.currentSourceIndex) {
                        updateCurrentDisplay();
                    }
                } else {
                    Serial.printf("[MQTT] Error: Array size (%d) doesn't match sensor bars (%d) for %s\n", 
                                values.size(), source.sensors[sensorIndex].bars, topic);
                }
            }
        }
    }
}


void reconnect() {
    static unsigned long lastAttempt = 0;
    unsigned long now = millis();
    
    if (strlen(globalConfig.server.mqtt_server) == 0) {
        return;
    }
    
    if (client.connected()) {
        return;
    }
    
    if (now - lastAttempt < 5000) {
        return; // Try every 5 seconds
    }
    
    lastAttempt = now;
    Serial.println("[MQTT] Attempting to connect...");
    
    String clientId = "ESP32Client_" + String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str(), globalConfig.server.mqtt_user, globalConfig.server.mqtt_pass)) {
        Serial.println("[MQTT] Connected!");
        subscribeToAllTopics();
    } else {
        Serial.print("[MQTT] Failed, rc=");
        Serial.println(client.state());
    }
}

void subscribeToAllTopics() {
    Serial.println("[MQTT] Subscribing to all topics...");
    
    for (uint8_t i = 0; i < globalConfig.sourceCount; i++) {
        Source& source = globalConfig.sources[i];
        if (!source.active) continue;
        
        for (uint8_t j = 0; j < source.sensorCount; j++) {
            Sensor& sensor = source.sensors[j];
            if (sensor.active && strlen(sensor.topic) > 0) {
                client.subscribe(sensor.topic);
                Serial.printf("[MQTT] Subscribed to: %s\n", sensor.topic);
            }
        }
    }
}

void initMQTT() {
    if (strlen(globalConfig.server.mqtt_server) == 0) {
        Serial.println("[MQTT] No server configured");
        return;
    }
    
    espClient.setInsecure();
    client.setServer(globalConfig.server.mqtt_server, globalConfig.server.mqtt_port);
    client.setCallback(mqttCallback);
    
    Serial.printf("[MQTT] Initialized with server: %s:%d\n", 
                  globalConfig.server.mqtt_server, globalConfig.server.mqtt_port);
}

void mqttLoop() {
    if (strlen(globalConfig.server.mqtt_server) == 0) {
        showIpOnMatrix();
        return;
    }
    
    if (!client.connected()) {
        reconnect();
    } else {
        client.loop();
    }
}


