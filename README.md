# P.E.M.S. — Portable Environmental Mesh System

> **A dual-processor, off-grid environmental telemetry node combining 915 MHz LoRa mesh networking with real-time PM2.5 air quality visual monitoring.**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Firmware](https://img.shields.io/badge/Firmware-C%2B%2B%20%2F%20Arduino-blue)](https://github.com/JoshuaPorter0)
[![Platform](https://img.shields.io/badge/Platform-Meshtastic%20%7C%20nRF52840%20%7C%20SAMD21-orange)](https://meshtastic.org/)

---

## 📌 Project Overview

The **Portable Environmental Mesh System (P.E.M.S.)** is an autonomous, wearable microclimate monitoring device designed for outdoor enthusiasts, cyclists, hikers, and emergency personnel operating in remote or off-grid environments. 

The system collects ambient weather metrics (**Temperature, Relative Humidity, Barometric Pressure**) and particulate air pollution (**PM2.5**), broadcasting telemetry across off-grid **915 MHz LoRa mesh networks (Meshtastic)** while providing real-time visual safety feedback via an addressable **NeoPixel LED Ring**.

> **Course Context:** Developed at Portland State University (Maseeh College of Engineering & Computer Science) for *ECE 212: Introduction to Project Design*.

---

## 📸 System Architecture & Visuals

+------------------------------------------+
                  |         P.E.M.S. Hardware System         |
                  +------------------------------------------+
                                       |
               +-----------------------+-----------------------+
               |                                               |
               v                                               v
[ Primary Networking Subsystem ]              [ Secondary Real-Time Sensor Subsystem ]
 • MCU: Seeed Studio XIAO nRF52840             • MCU: Seeed Studio XIAO SAMD21
 • Transceiver: Wio-SX1262 LoRa (915 MHz)      • Sensor: Plantower PMSA003I (PM2.5)
 • Protocol: Meshtastic Firmware (BLE/LoRa)    • Output: 16-LED NeoPixel Ring
 • Telemetry Sensor: BME280 (I2C)              • Features: Hardware Watchdog Timer (WDT),
 • Telemetry Target: Smartphone App / Mesh                    Duty-Cycle Management, C++ Logic
               |                                               |
               +-----------------------+-----------------------+
                                       |
                                       v
                         [ Power & Enclosure ]
                          • 3.7V 3000 mAh LiPo Battery + TP4056 USB-C
                          • Mini DC-DC Boost Converter (3.7V -> 5V)
                          • PLA Enclosure with 3M Velcro to mount anywhere
                          
---

## ✨ Key Features & Technical Specifications

* **Off-Grid Wireless Mesh Networking:** Operates on the 915 MHz LoRa spectrum using Meshtastic firmware to route mesh packets and stream live BLE telemetry to smartphones without relying on cellular or Wi-Fi coverage.
* **Dual-Processor Architecture:** Dedicated primary MCU handles network routing, while an auxiliary SAMD21 coprocessor isolates air quality sampling and LED actuation to prevent bus contention and firmware bottlenecks.
* **Real-Time Air Quality Visualizer:** Drives a 16-LED NeoPixel ring that transitions from green/yellow to hazardous solid red depending on PM2.5 concentrations
* **Power-Save Duty Cycle & Watchdog Protection:** Features a 1-minute active / 3-minute standby power-save cycle to maximize battery life (18–26 hours on a 3000 mAh LiPo), backed by an 8-second hardware **Watchdog Timer (WDT)** for automatic bus-fault recovery
* **Field-Tested Resilience:** Verified across a **5-mile urban LoRa link** in SE Portland and validated in real-world conditions during the August 2026 Oregon wildfire smoke event.

---

## 👨‍💻 Primary Contributor & System Engineering Highlights

As the lead **Embedded Systems and System Architect (contributing ~70% of core development work)**, my key contributions included:

* **System Design & Block Diagrams:** Modeled and authored the complete system architecture, including Level 0, Level 1, and Level 2 detailed integration diagrams (Draw.io), KiCad schematics, and point-to-point protoboard wiring blueprints (DIY Layout Creator).
* **Hardware Architecture Pivot:** Identified I2C bus power limitations and firmware driver conflicts on the primary nRF52840 controller when interfacing the optical dust sensor. Architected the dual-MCU topology by introducing the secondary SAMD21 coprocessor.
* **Firmware Development:** Wrote the custom C++ firmware for the SAMD21 coprocessor to read the PMSA003I optical sensor, implement color-mapped NeoPixel display logic, and manage the 1-min/3-min power duty cycle.
* **Hardware Watchdog & Bus Stabilization:** Resolved persistent I2C bus lockups caused by high LED current draw by implementing Kapton-tape line dampening and configuring an automated SAMD21 Hardware Watchdog Timer (WDT) soft reset.

---

## 🧰 Hardware Bill of Materials (BOM)

| Component | Description | Function |
| :--- | :--- | :--- |
| **Seeed XIAO nRF52840** | ARM Cortex-M4 + Bluetooth 5.0 | Primary Networking Node (Meshtastic) |
| **Seeed XIAO SAMD21** | ARM Cortex-M0+ Microcontroller | Auxiliary Real-Time Sensor/LED Coprocessor |
| **Seeed Wio-SX1262** | 915 MHz LoRa Transceiver Module | Off-grid Mesh Radio Communication |
| **Plantower PMSA003I** | STEMMA QT Optical Particle Counter | PM1.0, PM2.5, PM10 Particulate Sensor|
| **Bosch BME280** | Environmental Sensor Module | Temperature, Humidity, Barometric Pressure (I2C) |
| **Adafruit NeoPixel Ring** | 16-LED Addressable RGB Array | Visual AQI Color Status Indicator |
| **Power Management** | 3000 mAh LiPo + TP4056 + DC-DC Boost | 3.7V to 5V Step-Up Power Rail |

---

## 📁 Repository Structure

```text
├──assets
│   ├── hardware_photo.jpg          # Prototype photos and physical assembly views  
├──docs
│   ├──block_diagrams/             # Level 0, Level 1, and Level 2 block diagrams
│   ├── PEMS_FinalReport.pdf       # Full ECE 212 Technical Final Project Report
│   ├── PEMS_InitialProjectProposal       #  Project Proposal
│   └── Sprint Planning & Reviews
├── firmware/
│   └── samd21_led_pmsa003i_v4/       # Custom C++ code for SAMD21 & NeoPixel AQI 
├── hardware/
│   ├── kicad/                      # Mainboard KiCad schematics and symbol
│   └── DIY Layout Creator          # For the Protoboard
└── README.md                       # Project documentation
```

## 🚀 Quick Start & Operating Precautions

> ⚠️ **CRITICAL PRECAUTION:** **NEVER power on the device without the 915 MHz LoRa antenna attached.** Operating without an antenna creates high RF energy reflection (VSWR) that can permanently burn out the SX1262 power amplifier.

1. **Powering On:** Ensure the antenna is connected, then flip the toggle switch. The SAMD21 will initialize the NeoPixel ring on bootup.
2. **Meshtastic BLE Pairing:** Open the **Meshtastic Mobile App** on iOS/Android, scan for nearby Bluetooth devices, select the 4-character node ID, and connect to view live BME280 weather telemetry.
3. **Serial Debugging:** Connect the SAMD21 USB-C port to a PC and open Serial Monitor at `115200 baud` to view raw PM1.0, PM2.5, and PM10 values in real time.

---

## 📜 License & Acknowledgments

This project is open-source under the [MIT License](LICENSE). 

* **Team Members:** Josh Porter, Christopher Bailey, Lidya Hailu, Valeria Yanez G.
* **Academic Institution:** Portland State University — Department of Electrical & Computer Engineering
