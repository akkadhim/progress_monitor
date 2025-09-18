#include "webconfig.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include "mqtt.h"
#include "sourceManager.h"
#include "displayTask.h"
#include "fan.h"

WebServer server(80);

void handleRoot() {
    String page = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>GPU Monitor - Dashboard</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-4">
    <div class="row">
      <div class="col-12">
        <div class="card shadow-sm">
          <div class="card-body">
            <h3 class="card-title text-center mb-4">🖥️ GPU Monitor Dashboard</h3>
            
            <div class="row g-3">
              <div class="col-md-4">
                <div class="card h-100">
                  <div class="card-body text-center">
                    <h5 class="card-title">📊 Sources Management</h5>
                    <p class="card-text">Manage monitoring sources and sensors</p>
                    <a href="/sources" class="btn btn-primary">Manage Sources</a>
                  </div>
                </div>
              </div>
              
              <div class="col-md-4">
                <div class="card h-100">
                  <div class="card-body text-center">
                    <h5 class="card-title">⚙️ Server Settings</h5>
                    <p class="card-text">Configure MQTT and WiFi settings</p>
                    <a href="/server-config" class="btn btn-secondary">Server Config</a>
                  </div>
                </div>
              </div>
              
              <div class="col-md-4">
                <div class="card h-100">
                  <div class="card-body text-center">
                    <h5 class="card-title">🌪️ Fan Control</h5>
                    <p class="card-text">Configure PWM fan control settings</p>
                    <a href="/fan-config" class="btn btn-success">Fan Config</a>
                  </div>
                </div>
              </div>
            </div>
            
            <div class="mt-4 text-center">
              <div class="alert alert-info">
                <strong>Current Source:</strong> )rawliteral";
    
    Source* currentSource = getCurrentSource();
    if (currentSource && currentSource->active) {
        page += String(currentSource->name);
        page += " (" + String(currentSource->sensorCount) + " sensors)";
    } else {
        page += "No active source";
    }
    
    page += R"rawliteral(
              </div>
              <small class="text-muted">Use the boot button (GPIO 0) to cycle through sources on the display</small>
            </div>
            
            <div class="mt-3 d-flex justify-content-center gap-2">
              <a href="/reset" class="btn btn-outline-danger btn-sm" onclick="return confirm('Reset all settings?')">Reset All</a>
              <a href="/disconnect" class="btn btn-outline-warning btn-sm" onclick="return confirm('Disconnect WiFi?')">Reset WiFi</a>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</body>
</html>
)rawliteral";

    server.send(200, "text/html", page);
}

void handleSources() {
    server.send(200, "text/html", generateSourcesPage());
}

String generateSourcesPage() {
    String page = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Sources Management</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-4">
    <div class="d-flex justify-content-between align-items-center mb-4">
      <h3>📊 Sources Management</h3>
      <a href="/" class="btn btn-outline-secondary">← Dashboard</a>
    </div>
    
    <!-- Add New Source -->
    <div class="card mb-4">
      <div class="card-body">
        <h5 class="card-title">Add New Source</h5>
        <form action="/add-source" method="POST" class="row g-3">
          <div class="col-md-8">
            <input name="source_name" class="form-control" placeholder="Source name (e.g., GPU Cluster 1)" required>
          </div>
          <div class="col-md-4">
            <button type="submit" class="btn btn-success w-100">Add Source</button>
          </div>
        </form>
      </div>
    </div>
    
    <!-- Sources List -->
    <div class="row">
)rawliteral";

    // Generate sources list
    for (uint8_t i = 0; i < globalConfig.sourceCount; i++) {
        Source& source = globalConfig.sources[i];
        if (!source.active) continue;
        
        page += R"rawliteral(
      <div class="col-md-6 mb-3">
        <div class="card">
          <div class="card-header d-flex justify-content-between align-items-center">
            <h6 class="mb-0">)rawliteral";
        page += String(source.name);
        page += R"rawliteral(</h6>
            <div>
              <a href="/edit-source?index=)rawliteral";
        page += String(i);
        page += R"rawliteral(" class="btn btn-sm btn-outline-primary">Edit</a>
              <a href="/delete-source?index=)rawliteral";
        page += String(i);
        page += R"rawliteral(" class="btn btn-sm btn-outline-danger" onclick="return confirm('Delete this source?')">Delete</a>
            </div>
          </div>
          <div class="card-body">
            <div class="mb-2">
              <strong>Sensors:</strong> )rawliteral";
        page += String(source.sensorCount);
        page += R"rawliteral( | <strong>Bars Used:</strong> )rawliteral";
        page += String(source.totalBars);
        page += R"rawliteral(/16
            </div>
)rawliteral";

        if (source.sensorCount > 0) {
            page += "<div class=\"small\">";
            for (uint8_t j = 0; j < source.sensorCount; j++) {
                if (source.sensors[j].active) {
                    page += "• " + String(source.sensors[j].topic) + " (" + String(source.sensors[j].bars) + " bars)<br>";
                }
            }
            page += "</div>";
        } else {
            page += "<div class=\"text-muted small\">No sensors configured</div>";
        }
        
        page += R"rawliteral(
          </div>
        </div>
      </div>
)rawliteral";
    }
    
    if (globalConfig.sourceCount == 0) {
        page += R"rawliteral(
      <div class="col-12">
        <div class="alert alert-info text-center">
          <h5>No sources configured</h5>
          <p>Add your first source above to get started monitoring!</p>
        </div>
      </div>
)rawliteral";
    }
    
    page += R"rawliteral(
    </div>
  </div>
</body>
</html>
)rawliteral";

    return page;
}

void handleAddSource() {
    if (server.hasArg("source_name")) {
        String sourceName = server.arg("source_name");
        sourceName.trim();
        
        if (sourceName.length() > 0) {
            int result = addSource(sourceName.c_str());
            if (result >= 0) {
                server.sendHeader("Location", "/sources");
                server.send(302, "text/plain", "");
                return;
            }
        }
    }
    
    server.send(400, "text/html", "<html><body><h3>Error adding source</h3><a href='/sources'>Go back</a></body></html>");
}

void handleEditSource() {
    if (server.hasArg("index")) {
        uint8_t index = server.arg("index").toInt();
        server.send(200, "text/html", generateEditSourcePage(index));
    } else {
        server.sendHeader("Location", "/sources");
        server.send(302, "text/plain", "");
    }
}

String generateEditSourcePage(uint8_t sourceIndex) {
    if (sourceIndex >= globalConfig.sourceCount) {
        return "<html><body><h3>Source not found</h3><a href='/sources'>Go back</a></body></html>";
    }
    
    Source& source = globalConfig.sources[sourceIndex];
    
    String page = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Edit Source</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-4">
    <div class="d-flex justify-content-between align-items-center mb-4">
      <h3>✏️ Edit Source: )rawliteral";
    page += String(source.name);
    page += R"rawliteral(</h3>
      <a href="/sources" class="btn btn-outline-secondary">← Back</a>
    </div>
    
    <!-- Add Sensor -->
    <div class="card mb-4">
      <div class="card-body">
        <h5 class="card-title">Add New Sensor</h5>
        <p class="text-muted">Bars remaining: <strong>)rawliteral";
    page += String(16 - source.totalBars);
    page += R"rawliteral(</strong>/16</p>
        <form action="/add-sensor" method="POST" class="row g-3">
          <input type="hidden" name="source_index" value=")rawliteral";
    page += String(sourceIndex);
    page += R"rawliteral(">
          <div class="col-md-6">
            <label class="form-label">MQTT Topic</label>
            <input name="topic" class="form-control" placeholder="e.g., gpu/temperature" required>
          </div>
          <div class="col-md-3">
            <label class="form-label">Bars</label>
            <input name="bars" type="number" min="1" max=")rawliteral";
    page += String(16 - source.totalBars);
    page += R"rawliteral(" class="form-control" value="1" required>
          </div>
          <div class="col-md-3">
            <label class="form-label">&nbsp;</label>
            <button type="submit" class="btn btn-success w-100">Add Sensor</button>
          </div>
        </form>
      </div>
    </div>
    
    <!-- Current Sensors -->
    <div class="card">
      <div class="card-header">
        <h5 class="mb-0">Current Sensors</h5>
      </div>
      <div class="card-body">
)rawliteral";

    if (source.sensorCount > 0) {
        page += "<div class=\"table-responsive\"><table class=\"table table-sm\">";
        page += "<thead><tr><th>Topic</th><th>Bars</th><th>Current Value</th><th>Action</th></tr></thead><tbody>";
        
        for (uint8_t i = 0; i < source.sensorCount; i++) {
            if (source.sensors[i].active) {
                page += "<tr>";
                page += "<td><code>" + String(source.sensors[i].topic) + "</code></td>";
                page += "<td>" + String(source.sensors[i].bars) + "</td>";
                
                // Display current values from runtime data
                SensorData& sensorData = runtimeData[sourceIndex].sensors[i];
                if (sensorData.hasData) {
                    page += "<td>";
                    for (uint8_t v = 0; v < sensorData.valueCount; v++) {
                        if (v > 0) page += ", ";
                        page += String(sensorData.values[v]) + "%";
                    }
                    page += "</td>";
                } else {
                    page += "<td>No data</td>";
                }
                
                page += "<td><a href=\"/delete-sensor?source=" + String(sourceIndex) + "&sensor=" + String(i) + "\" class=\"btn btn-sm btn-outline-danger\" onclick=\"return confirm('Delete this sensor?')\">Delete</a></td>";
                page += "</tr>";
            }
        }
        
        page += "</tbody></table></div>";
    } else {
        page += "<div class=\"alert alert-info\">No sensors configured for this source</div>";
    }
    
    page += R"rawliteral(
      </div>
    </div>
  </div>
</body>
</html>
)rawliteral";

    return page;
}
void handleAddSensor() {
    if (server.hasArg("source_index") && server.hasArg("topic") && server.hasArg("bars")) {
        uint8_t sourceIndex = server.arg("source_index").toInt();
        String topic = server.arg("topic");
        uint8_t bars = server.arg("bars").toInt();
        
        topic.trim();
        
        if (topic.length() > 0 && bars > 0 && bars <= 16) {
            int result = addSensorToSource(sourceIndex, topic.c_str(), bars);
            if (result >= 0) {
                server.sendHeader("Location", "/edit-source?index=" + String(sourceIndex));
                server.send(302, "text/plain", "");
                return;
            }
        }
    }
    
    server.send(400, "text/html", "<html><body><h3>Error adding sensor</h3><a href='/sources'>Go back</a></body></html>");
}

void handleDeleteSource() {
    if (server.hasArg("index")) {
        uint8_t index = server.arg("index").toInt();
        if (removeSource(index)) {
            server.sendHeader("Location", "/sources");
            server.send(302, "text/plain", "");
            return;
        }
    }
    
    server.send(400, "text/html", "<html><body><h3>Error deleting source</h3><a href='/sources'>Go back</a></body></html>");
}

void handleDeleteSensor() {
    if (server.hasArg("source") && server.hasArg("sensor")) {
        uint8_t sourceIndex = server.arg("source").toInt();
        uint8_t sensorIndex = server.arg("sensor").toInt();
        
        if (removeSensorFromSource(sourceIndex, sensorIndex)) {
            server.sendHeader("Location", "/edit-source?index=" + String(sourceIndex));
            server.send(302, "text/plain", "");
            return;
        }
    }
    
    server.send(400, "text/html", "<html><body><h3>Error deleting sensor</h3><a href='/sources'>Go back</a></body></html>");
}

void handleServerConfig() {
    server.send(200, "text/html", generateServerConfigPage());
}

String generateServerConfigPage() {
    String page = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Server Configuration</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-4">
    <div class="d-flex justify-content-between align-items-center mb-4">
      <h3>⚙️ Server Configuration</h3>
      <a href="/" class="btn btn-outline-secondary">← Dashboard</a>
    </div>
    
    <div class="card">
      <div class="card-body">
        <form action="/save-server-config" method="POST">
          <div class="row g-3">
            <div class="col-md-6">
              <label class="form-label">MQTT Server</label>
              <input name="mqtt_server" class="form-control" value=")rawliteral";
    page += String(globalConfig.server.mqtt_server);
    page += R"rawliteral(" placeholder="broker.hivemq.com">
            </div>
            <div class="col-md-6">
              <label class="form-label">MQTT Port</label>
              <input name="mqtt_port" type="number" class="form-control" value=")rawliteral";
    page += String(globalConfig.server.mqtt_port);
    page += R"rawliteral(" placeholder="1883">
            </div>
            <div class="col-md-6">
              <label class="form-label">MQTT Username</label>
              <input name="mqtt_user" class="form-control" value=")rawliteral";
    page += String(globalConfig.server.mqtt_user);
    page += R"rawliteral(" placeholder="Optional">
            </div>
            <div class="col-md-6">
              <label class="form-label">MQTT Password</label>
              <input name="mqtt_pass" type="password" class="form-control" value=")rawliteral";
    page += String(globalConfig.server.mqtt_pass);
    page += R"rawliteral(" placeholder="Optional">
            </div>
          </div>
          
          <div class="mt-4 d-flex justify-content-between">
            <button type="submit" class="btn btn-primary">Save Configuration</button>
            <div>
              <a href="/reset" class="btn btn-outline-danger me-2" onclick="return confirm('Reset all settings?')">Reset All</a>
              <a href="/disconnect" class="btn btn-outline-warning" onclick="return confirm('Disconnect WiFi?')">Reset WiFi</a>
            </div>
          </div>
        </form>
      </div>
    </div>
  </div>
</body>
</html>
)rawliteral";

    return page;
}

void handleSaveServerConfig() {
    bool configChanged = false;
    
    if (server.hasArg("mqtt_server")) {
        strncpy(globalConfig.server.mqtt_server, server.arg("mqtt_server").c_str(), sizeof(globalConfig.server.mqtt_server) - 1);
        globalConfig.server.mqtt_server[sizeof(globalConfig.server.mqtt_server) - 1] = '\0';
        configChanged = true;
    }
    if (server.hasArg("mqtt_port")) {
        globalConfig.server.mqtt_port = server.arg("mqtt_port").toInt();
        configChanged = true;
    }
    if (server.hasArg("mqtt_user")) {
        strncpy(globalConfig.server.mqtt_user, server.arg("mqtt_user").c_str(), sizeof(globalConfig.server.mqtt_user) - 1);
        globalConfig.server.mqtt_user[sizeof(globalConfig.server.mqtt_user) - 1] = '\0';
        configChanged = true;
    }
    if (server.hasArg("mqtt_pass")) {
        strncpy(globalConfig.server.mqtt_pass, server.arg("mqtt_pass").c_str(), sizeof(globalConfig.server.mqtt_pass) - 1);
        globalConfig.server.mqtt_pass[sizeof(globalConfig.server.mqtt_pass) - 1] = '\0';
        configChanged = true;
    }
    
    if (configChanged) {
        saveConfigToEEPROM();
        
        // Reinitialize MQTT with new settings
        if (strlen(globalConfig.server.mqtt_server) > 0) {
            initMQTT();
        }
    }
    
    String msg = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta http-equiv="refresh" content="3;url=/">
  <title>Configuration Saved</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-5">
    <div class="alert alert-success text-center">
      <h4>✅ Configuration Saved!</h4>
      <p>MQTT connection will be restarted. Redirecting to dashboard...</p>
      <a href="/" class="btn btn-primary">Go to Dashboard</a>
    </div>
  </div>
</body>
</html>
)rawliteral";
    
    server.send(200, "text/html", msg);
}

void handleFanConfig() {
    server.send(200, "text/html", generateFanConfigPage());
}

String generateFanConfigPage() {
    String page = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Fan Configuration</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-4">
    <div class="d-flex justify-content-between align-items-center mb-4">
      <h3>🌪️ Fan Configuration</h3>
      <a href="/" class="btn btn-outline-secondary">← Back to Dashboard</a>
    </div>
    
    <div class="card shadow-sm">
      <div class="card-body">
        <form action="/save-fan-config" method="POST">
          
          <div class="mb-3">
            <div class="form-check">
              <input class="form-check-input" type="checkbox" id="enabled" name="enabled" )rawliteral";
    
    if (fanConfig.enabled) page += "checked";
    
    page += R"rawliteral(>
              <label class="form-check-label" for="enabled">
                <strong>Enable Fan Control</strong>
              </label>
            </div>
            <small class="form-text text-muted">PWM fan control using GPIO 12</small>
          </div>
          
          <div class="row">
            <div class="col-md-6">
              <div class="mb-3">
                <label for="startColumn" class="form-label">Start Column (0-15)</label>
                <input type="number" class="form-control" id="startColumn" name="startColumn" 
                       min="0" max="15" value=")rawliteral";
    page += String(fanConfig.startColumn);
    page += R"rawliteral(" required>
                <small class="form-text text-muted">First column to include in average calculation</small>
              </div>
            </div>
            
            <div class="col-md-6">
              <div class="mb-3">
                <label for="endColumn" class="form-label">End Column (0-15)</label>
                <input type="number" class="form-control" id="endColumn" name="endColumn" 
                       min="0" max="15" value=")rawliteral";
    page += String(fanConfig.endColumn);
    page += R"rawliteral(" required>
                <small class="form-text text-muted">Last column to include in average calculation</small>
              </div>
            </div>
          </div>
          
          <div class="row">
            <div class="col-md-6">
              <div class="mb-3">
                <label for="minSpeed" class="form-label">Minimum Speed (0-255)</label>
                <input type="number" class="form-control" id="minSpeed" name="minSpeed" 
                       min="0" max="255" value=")rawliteral";
    page += String(fanConfig.minSpeed);
    page += R"rawliteral(" required>
                <small class="form-text text-muted">Minimum fan speed when active (~30% recommended)</small>
              </div>
            </div>
            
            <div class="col-md-6">
              <div class="mb-3">
                <label for="maxSpeed" class="form-label">Maximum Speed (0-255)</label>
                <input type="number" class="form-control" id="maxSpeed" name="maxSpeed" 
                       min="0" max="255" value=")rawliteral";
    page += String(fanConfig.maxSpeed);
    page += R"rawliteral(" required>
                <small class="form-text text-muted">Maximum fan speed (255 = 100%)</small>
              </div>
            </div>
          </div>
          
          <div class="row">
            <div class="col-md-6">
              <div class="mb-3">
                <label for="minTrigger" class="form-label">Minimum Trigger Level (0-100%)</label>
                <input type="number" class="form-control" id="minTrigger" name="minTrigger" 
                       min="0" max="100" value=")rawliteral";
    page += String(fanConfig.minTrigger);
    page += R"rawliteral(" required>
                <small class="form-text text-muted">Average level to start fan</small>
              </div>
            </div>
            
            <div class="col-md-6">
              <div class="mb-3">
                <label for="maxTrigger" class="form-label">Maximum Trigger Level (0-100%)</label>
                <input type="number" class="form-control" id="maxTrigger" name="maxTrigger" 
                       min="0" max="100" value=")rawliteral";
    page += String(fanConfig.maxTrigger);
    page += R"rawliteral(" required>
                <small class="form-text text-muted">Average level for maximum fan speed</small>
              </div>
            </div>
          </div>
          
          <div class="alert alert-info">
            <strong>Current Status:</strong><br>
            Fan Enabled: )rawliteral";
    page += fanConfig.enabled ? "Yes" : "No";
    page += R"rawliteral(<br>
            Monitoring Columns: )rawliteral";
    page += String(fanConfig.startColumn) + " to " + String(fanConfig.endColumn);
    page += R"rawliteral(<br>
            Current Average Level: )rawliteral";
    page += String(calculateAverageLevel()) + "%";
    page += R"rawliteral(
          </div>
          
          <div class="d-flex justify-content-between">
            <a href="/" class="btn btn-secondary">Cancel</a>
            <button type="submit" class="btn btn-primary">Save Configuration</button>
          </div>
        </form>
      </div>
    </div>
  </div>
</body>
</html>
)rawliteral";
    
    return page;
}

void handleSaveFanConfig() {
    if (server.hasArg("enabled")) {
        fanConfig.enabled = server.arg("enabled") == "on";
    } else {
        fanConfig.enabled = false;
    }
    
    if (server.hasArg("startColumn")) {
        fanConfig.startColumn = constrain(server.arg("startColumn").toInt(), 0, 15);
    }
    
    if (server.hasArg("endColumn")) {
        fanConfig.endColumn = constrain(server.arg("endColumn").toInt(), 0, 15);
    }
    
    if (server.hasArg("minSpeed")) {
        fanConfig.minSpeed = constrain(server.arg("minSpeed").toInt(), 0, 255);
    }
    
    if (server.hasArg("maxSpeed")) {
        fanConfig.maxSpeed = constrain(server.arg("maxSpeed").toInt(), 0, 255);
    }
    
    if (server.hasArg("minTrigger")) {
        fanConfig.minTrigger = constrain(server.arg("minTrigger").toInt(), 0, 100);
    }
    
    if (server.hasArg("maxTrigger")) {
        fanConfig.maxTrigger = constrain(server.arg("maxTrigger").toInt(), 0, 100);
    }
    
    // Validate configuration
    if (fanConfig.startColumn > fanConfig.endColumn) {
        uint8_t temp = fanConfig.startColumn;
        fanConfig.startColumn = fanConfig.endColumn;
        fanConfig.endColumn = temp;
    }
    
    if (fanConfig.minSpeed > fanConfig.maxSpeed) {
        uint8_t temp = fanConfig.minSpeed;
        fanConfig.minSpeed = fanConfig.maxSpeed;
        fanConfig.maxSpeed = temp;
    }
    
    if (fanConfig.minTrigger > fanConfig.maxTrigger) {
        uint8_t temp = fanConfig.minTrigger;
        fanConfig.minTrigger = fanConfig.maxTrigger;
        fanConfig.maxTrigger = temp;
    }
    
    // Save configuration
    saveFanConfig();
    
    String msg = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta http-equiv="refresh" content="2;url=/fan-config">
  <title>Fan Configuration Saved</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-5">
    <div class="alert alert-success text-center">
      <h4>✅ Fan Configuration Saved!</h4>
      <p>Redirecting back to fan configuration...</p>
    </div>
  </div>
</body>
</html>
)rawliteral";
    
    server.send(200, "text/html", msg);
}

void handleReset() {
    resetConfig();
    resetFanConfig();
    
    // Disconnect MQTT if connected
    if (client.connected()) {
        client.disconnect();
        Serial.println("MQTT disconnected");
    }
    
    String msg = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta http-equiv="refresh" content="3;url=/">
  <title>Configuration Reset</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-5">
    <div class="alert alert-warning text-center">
      <h4>⚠️ Configuration Reset!</h4>
      <p>All settings have been cleared. Redirecting to dashboard...</p>
      <a href="/" class="btn btn-primary">Go to Dashboard</a>
    </div>
  </div>
</body>
</html>
)rawliteral";
    
    server.send(200, "text/html", msg);
}

void handleDisconnect() {
    String msg = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <title>WiFi Reset</title>
  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.2/dist/css/bootstrap.min.css" rel="stylesheet">
</head>
<body class="bg-light">
  <div class="container mt-5">
    <div class="alert alert-info text-center">
      <h4>📡 WiFi Disconnected!</h4>
      <p>Device is restarting. Please reconnect to the GPU_Monitor_XXXXXX network.</p>
      <p><strong>Default Password:</strong> gpu12345</p>
      <p><small>You can change the WiFi settings after reconnecting.</small></p>
    </div>
  </div>
</body>
</html>
)rawliteral";
    
    server.send(200, "text/html", msg);
    
    Serial.println("Disconnecting WiFi and restarting...");
    delay(2000);
    WiFiManager wm;
    wm.resetSettings();
    WiFi.disconnect(true);
    ESP.restart();
}

void initWebServer() {
    // Start AP + STA mode
    WiFi.mode(WIFI_AP_STA);
    
    // Generate unique AP name but use simple default password
    uint32_t chipId = ESP.getEfuseMac() >> 32; // Get unique chip ID
    String apName = "GPU_Monitor_" + String(chipId, HEX);
    const char* apPassword = "gpu12345"; // Simple, known default password
    
    // Start AP for config page
    WiFi.softAP(apName.c_str(), apPassword);
    Serial.print("AP Name: ");
    Serial.println(apName);
    Serial.print("AP Password: ");
    Serial.println(apPassword);
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
    
    // Connect to saved WiFi
    WiFiManager wm;
    wm.setAPCallback([](WiFiManager*) {
        Serial.println("Config portal started, waiting for WiFi...");
        startWiFiWaitDisplay();
    });
    wm.autoConnect();
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Connected to saved WiFi!");
        Serial.print("STA IP: ");
        Serial.println(WiFi.localIP());
        stopWiFiWaitDisplay();
    } else {
        Serial.println("No saved WiFi, AP active for configuration");
    }
    
    // Set up web server routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/sources", HTTP_GET, handleSources);
    server.on("/add-source", HTTP_POST, handleAddSource);
    server.on("/edit-source", HTTP_GET, handleEditSource);
    server.on("/delete-source", HTTP_GET, handleDeleteSource);
    server.on("/add-sensor", HTTP_POST, handleAddSensor);
    server.on("/delete-sensor", HTTP_GET, handleDeleteSensor);
    server.on("/server-config", HTTP_GET, handleServerConfig);
    server.on("/save-server-config", HTTP_POST, handleSaveServerConfig);
    server.on("/fan-config", HTTP_GET, handleFanConfig);
    server.on("/save-fan-config", HTTP_POST, handleSaveFanConfig);
    server.on("/reset", HTTP_GET, handleReset);
    server.on("/disconnect", HTTP_GET, handleDisconnect);
    
    server.begin();
    Serial.println("Web server started on port 80");
}