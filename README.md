# Esp32 Matrix

Esp32 Matrix is an ESP32-based relay control system with a modern web interface running directly from the ESP32 access point without requiring internet access or additional applications. This project is designed to control up to 4 relays with animation features, a sequence editor, preset patterns, and a captive portal.

The web interface is lightweight and responsive, making it comfortable to use on both smartphones and desktop devices.

## Features

* Realtime 4-channel relay control
* Standalone ESP32 Access Point
* Modern dark-mode web interface
* Sequence editor for custom relay patterns
* Relay animation system with loop mode
* Built-in animation presets
* Automatic captive portal
* Animation speed control
* Playback progress bar
* Mobile-friendly interface
* No additional app required

## Hardware

Required components:

* ESP32
* 4 Channel Relay Module
* Suitable power supply
* Jumper wires

## Pin Configuration

| Relay   | GPIO    |
| ------- | ------- |
| Relay 1 | GPIO 13 |
| Relay 2 | GPIO 12 |
| Relay 3 | GPIO 14 |
| Relay 4 | GPIO 27 |

## How It Works

The ESP32 creates its own WiFi network with the following credentials:

```txt
SSID     : MatrixRelay
Password : 12345678
````

After connecting to the network, users can simply open a browser and will be automatically redirected to the relay control dashboard.

## Installation

1. Install Arduino IDE
2. Add ESP32 board support
3. Install the following libraries:

```txt
WiFi.h
WebServer.h
DNSServer.h
```

4. Upload `matrix.ino` to the ESP32
5. Power on the device
6. Connect to the ESP32 WiFi network
7. Open a browser to access the dashboard

## Interface

The interface is designed with a minimal cyber-dark style focused on fast control and realtime monitoring.

Available dashboard features:

* Individual relay toggle
* Temporary sequence storage
* Delay configuration for each step
* Preset animations
* Playback status monitoring
* Animation progress display
* Loop mode control

## Sequence Structure

Each sequence step uses a combination of relay states and duration.

Example:

```txt
R1 ON  | 500ms
R2 ON  | 500ms
R3 OFF | 300ms
R4 ON  | 1000ms
```

## Use Cases

This project can be used for:

* Lighting control
* Relay running effects
* Simple automation systems
* Industrial relay simulation
* Smart switch prototypes
* Relay animation effects
* Local IoT systems without cloud services

## Notes

This project was created for experimentation, automation, and embedded system development using ESP32.

## License

Free to use and modify.
