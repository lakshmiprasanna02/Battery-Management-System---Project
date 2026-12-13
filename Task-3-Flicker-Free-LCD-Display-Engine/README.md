# Task 3 – Flicker-Free LCD Display Engine

## Project Overview
This project implements a flicker-free LCD display system for a 16-cell Battery Management System using ESP32.

## Objectives
- Avoid unnecessary `lcd.clear()` operations.
- Update only changed LCD characters.
- Display three pages automatically.
- Use non-blocking timers for page rotation.
- Give critical faults display priority.

## LCD Display Pages

**Page 1 – Battery Status**
- Weakest cell voltage
- Strongest cell voltage

**Page 2 – System State**
- Battery status
- Relay status

**Page 3 – Telemetry Information**
- Discharge current
- Voltage imbalance

## Fault Display
The LCD immediately displays critical fault messages:
- Overvoltage
- Undervoltage
- Sensor Abnormality

The normal pages resume after the fault clears.

## Testing
- Automatic page rotation
- Overvoltage detection
- Undervoltage detection
- Sensor abnormality detection
- Fault recovery
- Flicker-free LCD operation

## Conclusion
The system provides smooth LCD updates, automatic page rotation, and immediate fault notifications without unnecessary screen clearing.
