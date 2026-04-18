# ESP8266 WiFi Controlled Car

This project contains the firmware for an ESP8266-based WiFi controlled car. It hosts a web server with an advanced UI Dashboard to control the car via a browser over a local WiFi Access Point.

## Features
- **WiFi Access Point Mode:** Creates a local WiFi network (`Bot_Network`) to connect to directly.
- **Web Interface:** A sleek, fully featured neon-styled dashboard for desktop and mobile, acting as a telemetry and control center.
- **REST API:** A JSON-based control endpoint `/api/control` for programmatically sending commands (`forward`, `backward`, `left`, `right`, `stop`).
- **L298N Motor Driver Control:** Uses PWM and digital pins to control the motors continuously.

## Hardware Requirements
- NodeMCU ESP8266 or generic ESP8266
- L298N Motor Driver
- 2x DC Motors (or 4x for 4WD)
- Chassis, Wheels
- Power Supply (e.g., 2x 18650 batteries)

## Pin Mapping
- ENA (Left Motor Speed) -> D1 (GPIO 5)
- IN1 (Left Motor FWD) -> D2 (GPIO 4)
- IN2 (Left Motor REV) -> D3 (GPIO 0)
- IN3 (Right Motor FWD) -> D4 (GPIO 2)
- IN4 (Right Motor REV) -> D5 (GPIO 14)
- ENB (Right Motor Speed) -> D6 (GPIO 12)

## Setup and Usage
1. Open the project in the Arduino IDE.
2. Select your ESP8266 board.
3. Install the `ArduinoJson` library via the Library Manager.
4. Upload the code to your ESP8266.
5. Connect your device (Phone/PC) to the WiFi network `Bot_Network` with the password `12345678`.
6. Open a web browser and navigate to the IP printed on the Serial Monitor (usually `http://192.168.4.1`).
7. Control the car using the onscreen gamepad.

## Security Note
Make sure to change the default `AP_SSID` and `AP_PASS` before compiling and deploying.
