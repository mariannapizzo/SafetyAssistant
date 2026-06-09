# SafetyAssistant

![SafetyAssistant Prototype](images/deviceworn.jpg)

## Authors

Marianna Pizzo, Virginia Malini

## Overview

SafetyAssistant is a wearable prototype designed for the non-invasive daily monitoring of vital signs in elderly and at-risk individuals.

The system continuously monitors heart rate, body temperature, and user activity while also providing fall detection and emergency assistance capabilities. In case of abnormal physiological parameters, a detected fall, or a manual emergency request, the device automatically notifies caregivers and healthcare professionals through a Wi-Fi connection.

The project was developed as part of the Master's Degree course **Motor Control and Human Performance Assessment** (Academic Year 2019–2020) held by Prof. Vittorio Sanguineti at the University of Genoa.

The project was inspired by a remote healthcare assistance initiative carried out in the Liguria region (Italy), aimed at improving the quality of life and safety of elderly individuals through wearable monitoring technologies.

---
## Features

* Heart rate monitoring using the MAX30102 optical sensor
* Body temperature monitoring using the DS18B20 sensor
* Fall detection based on altitude variations estimated through the BMP085 barometric sensor
* Emergency assistance button ("panic button")
* Wi-Fi connectivity for remote notifications
* Automatic email alerts to caregivers and healthcare professionals 
* Audible buzzer alarms in case of anomalies
* OLED display for real-time feedback and vital sign visualization

---

## Prototype

The final prototype was designed as a wearable device.

The ESP8266 microcontroller, OLED display and sensors are mounted on a wrist band, while a portable USB power bank is attached to the upper arm to provide several hours of autonomous operation.

The wearable configuration allows continuous monitoring while maintaining user mobility and comfort.

### Prototype Images

#### Electronics Assembly

![Electronics Assembly](images/sensors.jpg)
---

## Hardware Components

| Component | Purpose | Documentation |
|-----------|----------|----------|
| ESP8266 NodeMCU | Main microcontroller | https://www.espressif.com/en/products/socs/esp8266 |
| MAX30102 | Heart rate sensor | https://www.analog.com/en/products/max30102.html |
| BMP085 | Pressure and altitude sensor | https://www.bosch-sensortec.com/products/environmental-sensors/pressure-sensors-bmp180/ |
| DS18B20 | Body temperature sensor | https://www.analog.com/en/products/ds18b20.html |
| SSD1306 OLED 128×64 | User interface | https://www.adafruit.com/product/326 |
| Passive Buzzer | Audible alerts | Generic component |
| Push Button | Emergency assistance request | Generic component |
| USB Power Bank | Portable power supply | Generic component |

---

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

---

## Fall Detection Strategy

Unlike many wearable systems that rely on accelerometers or IMUs, SafetyAssistant performs fall detection using altitude variations estimated through the BMP085 barometric pressure sensor.

The firmware continuously estimates the user's altitude and compares it with a dynamically calibrated baseline. A significant decrease in altitude is interpreted as a potential fall event.

When a fall is detected:

1. An acoustic alarm is activated.
2. An alert message is displayed on the OLED.
3. An email notification is sent automatically.
4. The system continues monitoring altitude to determine whether the user has stood up again.

This approach was chosen to provide a low-cost proof-of-concept implementation suitable for the project budget constraints.

---


## Hardware Wiring

![Wiring Diagram](images/wiring_diagram.png)

> **Disclaimer**
>
> The original hardware schematic is no longer available. The wiring diagram provided in this repository was reconstructed from the project source code and photographs of the original prototype. As a result, minor inaccuracies may be present. The diagram was generated with the assistance of AI tools for documentation purposes.

## ESP8266 Pin Mapping

| ESP8266 Pin | Connected Device           |
| ----------- | -------------------------- |
| D1 (GPIO5)  | I²C SCL                    |
| D2 (GPIO4)  | I²C SDA                    |
| D3 (GPIO0)  | DS18B20 Temperature Sensor |
| D5 (GPIO14) | Emergency Push Button      |
| D6 (GPIO12) | Passive Buzzer             |

The I²C bus is shared by:

* MAX30102
* BMP085
* SSD1306 OLED Display

---

## Software Design

The firmware was developed using the Arduino framework on an ESP8266 microcontroller.

The implementation includes:

* Sensor calibration procedures
* Periodic sampling using a custom timer utility
* Threshold-based anomaly detection
* Email communication through SMTP
* OLED visualization
* Alert management and notification logic

A custom timer class was developed to manage periodic tasks and sensor acquisition intervals.

---

## Required Libraries

The project was developed using the Arduino framework and requires the following libraries:

| Library | Purpose |
|----------|----------|
| ESP8266WiFi | Wi-Fi connectivity |
| Wire | I²C communication |
| OneWire | DS18B20 communication |
| DallasTemperature | Temperature acquisition |
| Adafruit_BMP085 | Pressure and altitude sensor |
| Adafruit_GFX | OLED graphics |
| Adafruit_SSD1306 | OLED display driver |
| MAX30105 | MAX30102 sensor support |
| heartRate | Heart-rate calculation |

Most libraries can be installed directly through the Arduino IDE Library Manager.

### Tested Environment

- Arduino IDE 1.8.x
- ESP8266 Board Package 2.x
- NodeMCU 1.0 (ESP-12E Module)

## Configuration

Before compiling the firmware, replace the placeholder values with your own credentials:

```cpp
const char* _ssid = "YOUR_WIFI_SSID";
const char* _password = "YOUR_WIFI_PASSWORD";

const char* _mailUser = "YOUR_EMAIL";
const char* _mailPassword = "YOUR_APP_PASSWORD";
```

For security reasons, Wi-Fi and email credentials should never be committed to a public repository.

---

## Comparison with Existing Solutions

This project was inspired by the HealthBand project but introduces several additional features.

| Feature                      | SafetyAssistant | HealthBand |
| ---------------------------- | --------------- | ---------- |
| Heart rate monitoring        | ✓               | ✓          |
| Temperature monitoring       | ✓               | ✗          |
| Fall detection               | ✓               | ✓          |
| Emergency button             | ✓               | ✓          |
| OLED parameter visualization | ✓               | ✗          |
| User alert notifications     | ✓               | ✗          |
| Direct email notifications   | ✓               | ✗          |

---

## Learning Outcomes

Through this project we gained practical experience with:

* Embedded programming using C/C++
* ESP8266 development
* I²C and OneWire communication protocols
* Sensor integration and calibration
* Wi-Fi communication
* Email-based notification systems
* Real-time monitoring systems
* Hardware/software co-design
* Wearable healthcare prototyping

---

## Disclaimer

This project was developed for educational and research purposes only.

It is not a certified medical device and must not be used for clinical diagnosis, treatment, or emergency medical decision-making.

## Repository Status

This repository contains the original academic project developed during the 2019–2020 academic year.

The code and documentation are preserved for educational and historical purposes and are no longer under active development.
