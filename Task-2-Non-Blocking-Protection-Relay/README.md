# 16-Cell Battery Management System

## Task 2 – Non-Blocking Protection Relay and Safety System

### Project Overview
This project implements a 16-cell Battery Management System using an ESP32 microcontroller and a CD74HC4067 16-channel multiplexer.

The system monitors simulated battery cell voltages and detects overvoltage, undervoltage, and sensor abnormality conditions. A relay is controlled automatically to protect the system during fault conditions.

### Hardware Components
- ESP32 Development Board
- CD74HC4067 Multiplexer
- 16 Cell Simulation Potentiometers
- Current Simulation Potentiometer
- I2C LCD Display
- Relay Module
- Buzzer
- Three LEDs

### Protection Features
1. Overvoltage Protection – 4.20 V
2. Undervoltage Protection – 3.00 V
3. Sensor Fault Detection – 0.10 V change threshold
4. Automatic Fault Recovery
5. Non-Blocking Relay Control
6. Voltage Imbalance Monitoring

### Simulation Platform
Wokwi – ESP32 Simulation

### Project Files
- `sketch.ino` – ESP32 source code
- `diagram.json` – Circuit configuration
- `BMS_Task_2_Documentation.pdf` – Project report
- `simulation/` – Simulation screenshots

### Result
The protection functions were tested successfully in the Wokwi simulation environment.
