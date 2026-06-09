# SafetyAssistant

## Authors 
Marianna Pizzo, Virginia Malini

## Overview

SafetyAssistant is a wearable prototype designed for the non-invasive daily monitoring of vital signs in elderly and at-risk individuals.

The system continuously monitors heart rate, body temperature, and user activity, while also providing fall detection and emergency assistance capabilities. In case of abnormal physiological parameters, a detected fall, or a manual emergency request, the device automatically notifies caregivers and healthcare professionals via Wi-Fi.

The project was developed as part of a Bioengineering Master's degree course in academic year 2019-2020, Motor Control and Human Performance Assessment held by Prof. Vittorio Sanguineti, and was inspired by the **ALCOTRA Pro-Sol** initiative, a collaboration between the University of Genoa, Regione Liguria, and ASL1 Imperiese, aimed at improving remote healthcare assistance and quality of life for elderly people.

## Features

* Heart rate monitoring using the MAX30102 sensor
* Body temperature monitoring using the DS18B20 sensor
* Fall detection based on altitude variations measured by the BMP085 sensor
* Emergency assistance button ("panic button")
* Wi-Fi connectivity for remote notifications
* Automatic email alerts to caregivers and healthcare professionals
* Audible buzzer alarms in case of anomalies
* OLED display for real-time feedback and vital sign visualization

## Hardware Components

| Component           | Purpose                      |
| ------------------- | ---------------------------- |
| ESP8266             | Main microcontroller         |
| MAX30102            | Heart rate sensor            |
| BMP085              | Pressure and altitude sensor |
| DS18B20             | Temperature sensor           |
| OLED 128x64 Display | User interface               |
| Passive Buzzer      | Audible alerts               |
| Push Button         | Emergency assistance request |

## System Architecture

The device periodically acquires physiological and environmental data from the sensors.

The software performs:

1. Heart rate acquisition and validation
2. Temperature acquisition and fever detection
3. Altitude monitoring for fall detection
4. Emergency button monitoring
5. Alert generation
6. Email notification delivery
7. User feedback through buzzer and OLED display

When an abnormal condition is detected, the system:

* Activates an acoustic alarm
* Displays the alert reason on the OLED display
* Sends an email notification through a Wi-Fi connection

## Software Design

The firmware was developed using the Arduino framework on an ESP8266 microcontroller.

The implementation includes:

* Sensor calibration procedures
* Periodic sampling using custom timer utilities
* Threshold-based anomaly detection
* Email communication through SMTP
* OLED visualization
* Alert management and notification logic

A custom timer class was developed to manage periodic tasks and sensor acquisition intervals.

## Comparison with Existing Solutions

This project was inspired by the HealthBand project but introduces several additional features:

| Feature                      | SafetyAssistant | HealthBand |
| ---------------------------- | --------------- | ---------- |
| Heart rate monitoring        | ✓               | ✓          |
| Temperature monitoring       | ✓               | ✗          |
| Fall detection               | ✓               | ✓          |
| Emergency button             | ✓               | ✓          |
| OLED parameter visualization | ✓               | ✗          |
| User alert notifications     | ✓               | ✗          |
| Direct email notifications   | ✓               | ✗          |

## Learning Outcomes

Through this project I gained practical experience with:

* Embedded programming using C/C++
* ESP8266 development
* I2C and OneWire communication protocols
* Sensor integration and calibration
* Wi-Fi communication
* Email-based notification systems
* Real-time monitoring systems
* Hardware/software co-design

## Disclaimer

This project was developed for educational purposes and is not intended for medical use or clinical deployment.
