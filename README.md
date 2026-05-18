# Dyno Test Bench Application

## Introduction
- This project is a desktop application that allows users to monitor and control a BLDC motor through the UART protocol.

- The system can send control commands to the BLDC motor and store test data in text files, users can review previous test results.

- It also displays real-time motor information (speed, torque, voltage, and current). In addition, the application supports loading and replaying recorded data without operating the physical dyno model.

- **Goal**: Understand the **data flow** from an embedded system to a desktop application, practice OOP in C++, build a Qt UI, implement UART data transmission logic, learn how software communicates with STM32-based hardware, draw sequence/class diagram.
## Features

- Connect to the dyno model through the UART protocol
- Control BLDC motor parameters (throttle, load, and load level)
- Display real-time motor data (speed, torque, voltage, and current)
- Show real-time data using charts, gauges, and labels
- Store test data in `.txt` files
- Load and replay recorded test data
- Configủe sensor parameters (current/torque sensor sensitivity)
- Display connection status and safety status
- Support user interaction history logging

## Technologies

- C++
- OOP
- Qt Framework
- UART Protocol

## Architechture/Flow
### 1. Data Flow
```text
[BLDC Motor / Dyno Model]
          ↓
       [STM32]
          ↓ UART
[Qt Desktop Application]
          ↓
[UI Dashboard + Data Storage]
```
### 2. Feature Tabs Overview
![Cac tab chuc nang](Chuc_nang_phan_mem_dieu_khien.png)
## Project Structure
![Structure](Cau_truc_phan_mem_dieu_khien.png)
- MainWindow: connects and exchanges data with other modules (DataStructure, EMA_Filter, QSerialPort, data storage files, and timers).
- DataStructure: handles data packing, parsing, and communication frames between the Qt application and STM32.
- EMA_Filter: filters speed/torque data to reduce noise.
- UI: dashboard for users to monitor and control the dyno system.
- Resources and libraries: include icons, images, Qt Serial Port, QCustomPlot, and QcGaugeWidget.
### 1. Transmission data frame

### 2. Data storage format
The project stores data in `DATA_STORING.txt`.

## What I learn?

## Future Improvement

## Author
- **Full Name**: Nguyen Kim Huy
- **Major**: Automotive Engineering Technology
- **Github**: ***https://github.com/n-k-huy***
