# Wi-Fi Progress Monitor with LED Matrix Display and Intelligent Fan Control

A comprehensive real-time monitoring system for progress visualization from any MQTT source. Perfect for monitoring server processes, code execution progress, data processing tasks, GPU performance, or any system metrics. Features multiple data sources, configurable LED matrix display, intelligent PWM fan control, and web-based configuration interface.

![Progress Monitor](images/3d.jpg)

## Project Gallery

<div align="center">
<img src="images/final.png" height="100" alt="Final Build 1">
<img src="images/final2.png" height="100" alt="Final Build 2">
<img src="images/final3.png" height="100" alt="Final Build 3">
<img src="images/prototype.png" height="100" alt="Prototype 1">
<img src="images/prototype2.png" height="100" alt="Prototype 2">
<img src="images/pcb.png" height="100" alt="PCB Layout">
<img src="images/pcb2.png" height="100" alt="PCB Layout 2">
<img src="images/web1.png" height="100" alt="Website 1">
<img src="images/web2.png" height="100" alt="Website 2">
<img src="images/web3.png" height="100" alt="Website 3">
</div>

## Features

- **Multi-Source Monitoring**: Support for up to 8 different monitoring sources (servers, workstations, build systems, data processing pipelines, or any MQTT-enabled application)
- **Flexible Sensor Configuration**: Each source can monitor up to 4 different progress metrics with configurable bar allocation
- **High-Resolution Display**: 16×8 LED matrix providing clear visual representation of progress metrics
- **Intelligent Fan Control**: PWM-controlled cooling fan with configurable response curves
- **Wireless Connectivity**: Wi-Fi enabled with MQTT protocol for reliable data transmission from any server or application
- **Web-Based Configuration**: Intuitive web interface for system setup and real-time configuration
- **Source Switching**: Physical button for cycling through different monitoring sources
- **Persistent Configuration**: EEPROM storage ensures settings survive power cycles

## Use Cases

- **Server Process Monitoring**: Track long-running jobs, backups, data migrations
- **Code Execution Progress**: Monitor build processes, test suites, deployment pipelines  
- **Data Processing**: Visualize ETL jobs, machine learning training progress, batch processing
- **System Metrics**: GPU usage, CPU load, memory consumption, network throughput
- **IoT Applications**: Any device or service that can send MQTT progress updates

## Hardware Requirements

- ESP32 Development Board
- 2× MAX7219 LED Matrix Driver Modules
- 2× 8×8 LED Matrix Modules
- DC 5V Dual High-Power MOSFET PWM Module
- 5V Computer Case Fan (80mm or 120mm)
- 5V 2A Power Supply
- Jumper wires and breadboard/PCB

## 3D-Printable Enclosure

You can download the STL design for the enclosure on Thingiverse:

- Thingiverse: https://www.thingiverse.com/thing:7148914

## Quick Start

1. **Hardware Assembly**: Connect components according to the wiring diagram in the documentation
2. **Firmware Upload**: Use PlatformIO to compile and upload the firmware
3. **Initial Setup**: Connect to the device's WiFi access point (Progress_Monitor_XXXXXX, password: gpu12345)
4. **Configuration**: Access the web interface at 192.168.4.1 to configure WiFi, MQTT, and monitoring sources

## Wiring

### LED Matrix (SPI)
- ESP32 GPIO14 → MAX72XX CS
- ESP32 GPIO27 → MAX72XX CLK
- ESP32 GPIO26 → MAX72XX DIN

### Fan Control
- ESP32 GPIO12 → MOSFET Module PWM Input
- ESP32 GPIO0 → Boot Button (source switching)

## Configuration

The system supports multiple configuration options through the web interface:

- **Sources**: Define monitoring targets (servers, applications, build systems, data pipelines)
- **Sensors**: Configure MQTT topics and bar allocation for different progress metrics
- **Fan Control**: Set PWM curves and temperature thresholds
- **Network**: WiFi and MQTT broker settings

## Data Format

Send progress data from any application using MQTT:

### Simple Progress Value
```
Topic: build/project1/progress
Payload: 75
```

### Multiple Progress Bars
```
Topic: server/batch-job/metrics  
Payload: {"values": [45, 67, 23, 89, 12, 78, 34, 91]}
```

## Server-Side Integration

Integrate with your applications using the included Python helper:

```python
from hivemq_example import send_iot
send_iot("myapp/progress", 42)  # Simple progress
send_iot("build/metrics", [25, 50, 75, 100])  # Multiple bars
```

## Security Features

- Unique WiFi AP credentials per device
- Input validation and sanitization
- Configurable MQTT authentication
- Local configuration storage with checksum validation

## Libraries Used

- [PubSubClient](https://github.com/knolleary/pubsubclient) - MQTT communication
- [ArduinoJson](https://arduinojson.org/) - JSON parsing
- [WiFiManager](https://github.com/tzapu/WiFiManager) - WiFi configuration
- [MD_MAX72XX](https://github.com/MajicDesigns/MD_MAX72XX) - LED matrix control

### Building

```bash
# Clone the repository
git clone https://github.com/akkadhim/progress_monitor.git

# Open in PlatformIO
cd progress_monitor
pio run

# Upload to device
pio run --target upload
```

## Contributing

Contributions are welcome! Please read the security checklist before submitting pull requests.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- University of Agder (UIA) Makerspace
- ESP32 and Arduino community
- Open-source library contributors

---

**Educational Project** - Developed at University of Agder, Department of Engineering, 2025
