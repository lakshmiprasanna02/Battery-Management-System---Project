# Task 4 – Fault State Machine Implementation

## Project Overview
This project implements a fault state machine for a 16-cell Battery Management System using ESP32.

## Objectives
- Detect battery overvoltage and undervoltage.
- Identify sensor abnormalities.
- Implement fault state transitions.
- Maintain relay protection during faults.
- Perform safe recovery after fault clearance.

## Fault States
1. NORMAL
2. OVERVOLTAGE
3. UNDERVOLTAGE
4. SENSOR_FAULT
5. RECOVERY

## Hardware Requirements
- ESP32
- CD74HC4067 Multiplexer
- 16 Potentiometers
- I2C LCD
- Relay
- LEDs and Buzzer

## Software Requirements
- Arduino IDE
- Wokwi Simulator
- Embedded C++

## Testing Results
- Overvoltage detection – Passed
- Undervoltage detection – Passed
- Sensor fault detection – Passed
- Recovery state – Passed
- Normal state – Passed

## Project File
fault_state_machine.ino

## Conclusion
The fault state machine successfully manages battery fault conditions and provides controlled recovery for the 16-cell BMS.
