#include <Arduino.h>
#include "config.h"
#include "webconfig.h"
#include "display.h"
#include "mqtt.h"
#include "sourceManager.h"
#include "fan.h"

void setup() {
    Serial.begin(115200);
    Serial.println("Starting GPU Monitor with Source Management...");
    
    // Initialize configuration system
    initConfig();
    
    // Initialize display
    initDisplay();
    
    // Initialize fan control
    initFan();
    
    // Initialize source manager (handles button and source switching)
    initSourceManager();
    
    // Initialize web server
    initWebServer();
    
    // Initialize MQTT if server is configured
    if (strlen(globalConfig.server.mqtt_server) > 0) {
        Serial.println("MQTT server found, initializing...");
        initMQTT();
    } else {
        Serial.println("No MQTT server configured. Use web interface to configure.");
    }
    
    Serial.println("Setup complete!");
}

void loop() {
    static unsigned long lastFanUpdate = 0;
    unsigned long now = millis();
    
    // Handle web server requests
    server.handleClient();
    
    // Handle MQTT communication
    mqttLoop();
    
    // Handle boot button for source switching
    handleBootButton();
    
    // Update fan speed every 500ms to avoid excessive PWM changes
    if (now - lastFanUpdate >= 500) {
        updateFanSpeed();
        lastFanUpdate = now;
    }
    
    // Small delay to prevent watchdog issues
    delay(10);
}
