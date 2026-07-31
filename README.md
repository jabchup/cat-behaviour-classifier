# Final Demo — Cat Behaviour Classification

## Description
ESP32-based cat behaviour classifier using Edge Impulse ML and LoRaWAN (TTN) for remote monitoring. Classifies cat states (Happy, Distress, Sick) via MPU6050 accelerometer data and transmits results over LoRa.

## Screenshot

### Cat Behaviour Classification Poster - Ecosystem
This is the poster which illustrates closed-loop-feedback from Edge Layer (ESP32 Grove) -> Network Backend Layer (The Things Network) -> Middleware Layer (Node-RED)

<img src="docs/images/cat_classifier_project_poster.png" width="500" alt="Ecosystem">

### Node-RED Middleware — Workflow Overview

<img src="docs/images/node_red.png" width="500" alt="Node-RED Workflow">

The Node-RED flow acts as the middleware layer between TTN and the end-user:

1. **MQTT Uplink** — Subscribes to the TTN MQTT topic (`v3/irp5-muas@ttn/devices/grove-e5-muas/up`) to receive encoded sensor data from the ESP32.
2. **Payload Parsing** — `GetTempHumi` extracts classifier values from the uplink payload.
3. **Dashboard Visualisation** — Parsed values are routed to dashboard nodes for real-time monitoring.
4. **Debug Output** — `msg.payload` node logs the raw decoded payload for troubleshooting.
5. **LED Control (Downlink)** — `LEDLogic` determines the appropriate LED command based on the classified behaviour, `convertToBase64` encodes it, and publishes a downlink to TTN (`v3/irp5-muas@ttn/devices/grove-e5-muas/down/replace`) to trigger the ESP32's LEDs remotely.
6. **Email Alert** — A `block` node rate-limits alerts, `trigger` gates repeated notifications, and `PERSONAL EMAIL` sends an email when a distress or sick state is detected.
7. **Buffer** — A buffer node handles message queuing to prevent downstream overload.

## Hardware
- ESP32
- MPU6050 (Accelerometer)
- LoRa-E5 Module
- DHT11 (Temperature & Humidity Sensor)
- Buzzer
- LEDs (Red, Green, White)

## Dependencies
- [Grove Temperature And Humidity Sensor (DHT11)](https://github.com/Seeed-Studio/Grove_Temperature_And_Humidity_Sensor) — Download the ZIP and add via Arduino IDE: Sketch > Include Library > Add .ZIP Library
- [Edge Impulse Arduino Library](https://docs.edgeimpulse.com/) — `IRP5_project_inferencing.h`
- Adafruit MPU6050
- Adafruit SSD1306

## References
- [Edge Impulse Walkthrough (INF2009)](https://github.com/drfuzzi/INF2009_EdgeImpulse) by drfuzzi
- [LoRaWAN / TTN Walkthrough (CSC2106)](https://github.com/drfuzzi/CSC2106_LoRaWAN) by drfuzzi

## Project Structure
```
final_Demo/
├── final_Demo.ino      # Entry point (setup + loop)
├── config.h            # Pin definitions and constants
├── secrets.h           # AppKey (gitignored)
├── lora.h / lora.cpp   # LoRaWAN / TTN communication
├── inference.h / .cpp  # IMU sampling + Edge Impulse classifier
├── buzzer.h            # Buzzer melody functions
└── .gitignore
```

## Setup
1. Clone this repository
2. Create a `secrets.h` file with your TTN AppKey:
   ```cpp
   #ifndef SECRETS_H
   #define SECRETS_H
   #define APPKEY "YOUR_APPKEY_HERE"
   #endif
   ```
3. Install the required libraries in Arduino IDE
4. Select your ESP32 board and upload

## Contact & Support

For questions or issues, please open an issue on GitHub or contact the repository maintainer.

## License

MIT License - See LICENSE file for details

