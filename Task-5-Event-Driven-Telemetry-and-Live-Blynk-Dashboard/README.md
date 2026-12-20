# Task 5: Event-Driven Telemetry and Live Blynk Dashboard

## Project Overview
This project implements an event-driven telemetry system for a 16-cell Battery Management System (BMS) using ESP32 and the Blynk IoT platform.

The system monitors individual cell voltages and battery parameters. It transmits data when meaningful events or significant parameter changes occur.

## Objectives
- Monitor all 16 battery cell voltages.
- Transmit telemetry only when significant changes occur.
- Display live battery parameters on the Blynk dashboard.
- Store telemetry events in a fixed-size offline queue during connectivity loss.
- Automatically transmit buffered events after reconnection.

## Components and Tools
- ESP32
- CD74HC4067 Multiplexer
- 16 Potentiometers for cell voltage simulation
- LCD 16x2 with I2C
- Relay module
- LEDs and buzzer
- Wokwi Simulator
- Blynk IoT Platform
- Arduino IDE

## Key Features

### 1. Event-Driven Telemetry
The system sends telemetry data when meaningful events or significant parameter changes are detected, reducing unnecessary data transmission.

### 2. Offline Telemetry Queue
A fixed-size queue with a capacity of 50 events stores telemetry data when Blynk is disconnected.

### 3. Automatic Queue Recovery
When the Blynk connection is restored, the system automatically sends the stored events to the dashboard.

### 4. Live Blynk Dashboard
The dashboard displays:
- 16 cell voltages
- Weakest cell
- Strongest cell
- Voltage imbalance
- Average State of Charge (SoC)
- Discharge current
- Relay status
- Fault status
- Wi-Fi status
- Queue depth
- Event count
- Telemetry status

## Testing and Results

| Test | Expected Result | Status |
|---|---|---|
| Live telemetry | Dashboard values update | Passed |
| Significant voltage change | Telemetry event generated | Passed |
| Blynk disconnection | Events stored in queue | Passed |
| Offline queue test | Queue depth reached 40 | Passed |
| Blynk reconnection | Stored events transmitted | Passed |
| Queue recovery | Queue depth returned to 0 | Passed |

## Screenshots

### Wokwi Simulation
![Wokwi Simulation](Wokwi_Simulation.png)

### Blynk Live Dashboard
![Blynk Dashboard](Blynk_Live_Dashboard.png)

### Offline Queue Storage
![Offline Queue 40](Offline_Queue_40.png)

### Queue Recovery
![Queue Recovery 0](Queue_Recovery_0.png)

## Source Code
File: `BMS_Task_5.ino`

## Wokwi Simulation Link
https://wokwi.com/projects/483758239266525185

## Conclusion
The 16-cell BMS telemetry system successfully monitors battery parameters and displays live data through the Blynk IoT dashboard. Event-driven transmission reduces unnecessary updates, while the offline queue stores events during network interruptions and automatically transmits them after reconnection.

This task demonstrates reliable telemetry communication, offline data buffering, and IoT-based battery monitoring using ESP32.
