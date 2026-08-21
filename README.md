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
- Configure sensor parameters (current/torque sensor sensitivity)
- Display connection status and safety status
- Support user interaction history logging

## Technologies

- C/C++
- OOP
- Qt Framework
- UART Protocol
---
## Architecture/Flow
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
- Resources and libraries: include icons, images, Qt Serial Port.

### 1. Transmission data frame

|Structure|Start|Length|Data|CRC|End|
|:-------------:|:-------------:|:-------------:|:-------------:|:-------------:|:-------------:|
|**Quantity**|1 byte|1 byte|Length bytes = 1 byte ID + Data|2 bytes|1 byte|

**Example**: This is a data frame send parameter of BLDC motor (Stored as hexadecimal code) below: 

02 19 06 00 02 a9 9d 00 00 0b b8 00 00 c7 b3 00 00 00 8a 00 00 0a 12 00 00 02 4a 91 d3 03

General frame format:

| Field | Size | Example | Description | Value / 1000 |
|:---:|:---:|:---|:---|:---:|
| Start | 1 byte | `02` | Start byte |
| Length | 1 byte | `19` | Length of data payload, `0x19 = 25 bytes` |
| ID | 1 byte | `06` | Packet ID |
| RPM | 4 bytes | `00 02 a9 9d` | Speed| 174 rpm |
| Torque | 4 bytes | `00 00 0b b8` | Torque | 3.0 Nm |
| Motor Voltage | 4 bytes | `00 00 c7 b3` | Motor voltage | 51.827 V |
| Generator Voltage | 4 bytes | `00 00 00 8a` | Generator voltage| 0.138 V |
| Motor Current | 4 bytes | `00 00 0a 12` | Motor current | 2.562 A |
| Generator Current | 4 bytes | `00 00 02 4a` | Generator current | 0.586 A | 
| CRC | 2 bytes | `91 d3` | CRC16 checksum |
| Stop | 1 byte | `03` | Stop byte |

### 2. Data storage format
The project stores data in `DATA_STORING.txt` with the format below:

|Speed|Torque|Motor Voltage|Generator Voltage|Motor Current|Generator Current|Sample Time|Load Level|Load ON/OFF|
|:-------------:|:-------------:|:-------------:|:-------------:|:-------------:|:-------------:|:-------------:|:-------------:|:-------------:|

Example:

```text
209.344/5/51.061/0.076/2.989/0.439/14.331/1/0
```

The line is stored with the following information:

| Field | Value |
|:---:|:---:|
| Speed | `209.344` |
| Torque | `5` |
| Motor Voltage | `51.061` |
| Generator Voltage | `0.076` |
| Motor Current | `2.989` |
| Generator Current | `0.439` |
| Sample Time | `14.331` |
| Load Level | `1` |
| Load ON/OFF | `0` |

## What I learn?

1. Build a desktop application using C++ and the Qt Framework.
2. Communicate between a Qt application and an STM32-based embedded system through the UART protocol.
3. Design data frame with Start, Length, Packet ID, Payload, CRC, and Stop fields.
4. Parse hexadecimal data from STM32 and convert it into real motor values such as speed, torque, voltage, and current.
5. Use CRC16 to check whether the received data frame is valid.
6. Use Qt Signal and Slot, QTimer, and QSerialPort to handle real-time data.
7. Store test data in a text file and reload it for later review.
8. How software, embedded hardware, and motor control can work together in a dyno test bench system.
   
## Future Improvement

1. Separate the UI logic, UART communication logic, backend logic more clearly to make the code easier to maintain.
2. Store test data in CSV format with column headers instead of plain `.txt` format.
3. Add unit tests for data frame parsing, CRC checking, and data storage.
4. Improve the user interface layout and make the dashboard easier to read.
5. Support saving long-term test history in a database such as SQLite.

## Author
- **Full Name**: Nguyen Kim Huy
- **Major**: Automotive Engineering Technology
- **Github**: ***https://github.com/n-k-huy***
