# Task 4 – Fault State Machine Implementation for 16-Cell Battery Management System

## Project Overview

This task focuses on implementing a Fault State Machine in an ESP32-based 16-cell Battery Management System (BMS).

The system identifies battery faults, manages different operating states, and controls the protection mechanism based on battery conditions.

## Objectives

- Implement a fault state machine.
- Detect overvoltage and undervoltage conditions.
- Identify abnormal sensor readings.
- Manage fault priority.
- Implement a recovery state.
- Maintain safe and reliable BMS operation.

## Operating States

1. NORMAL
2. OVERVOLTAGE
3. UNDERVOLTAGE
4. SENSOR_FAULT
5. RECOVERY

## Hardware and Software

- ESP32
- CD74HC4067 Multiplexer
- 16 Potentiometers
- I2C LCD
- Relay, buzzer and LEDs
- Wokwi Simulator
- Arduino IDE
