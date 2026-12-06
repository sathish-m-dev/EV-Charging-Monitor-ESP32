# EV Charging Monitor using ESP32
An ESP32-based EV battery monitoring prototype designed to monitor important battery parameters and provide real-time information through an OLED display and Blynk IoT platform.

## Features
- Battery voltage monitoring
- Charging current monitoring
- Temperature monitoring
- Battery percentage estimation
- OLED-based real-time display
- Blynk IoT monitoring
- Fault indication and alerts

## Hardware
- ESP32
- ADS1115 ADC module
- ACS712 current sensor
- DS18B20 temperature sensor
- OLED display
- Buzzer

## Repository Structure
```text

EV-Charging-Monitor-ESP32/
│
├── firmware/
│   ├── hardwarecode.version1.8.ino
│   ├── secrets.example.h
│   └── README.md
│
├── simulation/
│   ├── battery_monitor_test.ino
│   └── README.md
│
├── docs/
│   └── README.md
│
├── .gitignore
└── README.md

```

## Development Tools
- Arduino IDE
- ESP32 Arduino Core
- Blynk IoT

## Project Status
Prototype development and firmware testing.

- [x] Firmware development
- [x] Initial firmware compilation
- [x] OLED and sensor testing
- [x] Battery monitoring simulation code
- [ ] Further testing and calibration
- [ ] Final hardware validation

## Security
Credentials and Wi-Fi passwords are excluded from the public repository.

## Author
Sathish M.
Electronics Engineering – VLSI Design and Technology
