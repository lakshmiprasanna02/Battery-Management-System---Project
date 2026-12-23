# Task 6 – Enterprise BMS Analytics and Decision Dashboard

## Project Overview
This task focuses on developing an enterprise-level Battery Management System (BMS) analytics and decision dashboard using ESP32, Wokwi Simulator, and Blynk IoT Platform.

The dashboard provides historical battery monitoring, risk analysis, fault tracking, intelligent maintenance recommendations, and an executive summary.

## Objectives
- Monitor historical battery parameters.
- Calculate a composite Battery Risk Score.
- Maintain structured fault history.
- Generate intelligent maintenance recommendations.
- Visualize battery risk severity.
- Display executive battery status information.
- Synchronize backend state transitions with the Blynk dashboard.

## Technologies Used
- ESP32
- Wokwi Simulator
- Blynk IoT Platform
- Arduino IDE
- Embedded C/C++

## Implemented Features

### 1. Historical Battery Trends
- Historical Battery SoC (V19)
- Historical Battery Current (V20)
- SuperChart visualization
- 1-minute average data aggregation

### 2. Composite Battery Risk Score
Calculates battery risk using:
- Cell imbalance
- Battery SoC
- Fault frequency

### 3. Structured Fault History
Records:
- Overvoltage Fault
- Undervoltage Fault
- Sensor Fault
- Relay Fault event configuration

### 4. Intelligent Maintenance Recommendations
Provides recommendations based on battery conditions:
- Battery Normal
- Check High Voltage Cell
- Charge Battery
- Inspect Cell Sensors
- Cell Balancing Required
- Immediate Inspection

### 5. Risk Severity Visualization
- LOW – Green
- MEDIUM – Yellow
- HIGH – Red

### 6. Executive Summary Dashboard
Displays:
- Battery Health
- System Uptime
- Total Fault Count
- Battery Operating State

### 7. Backend State Transition Monitoring
Synchronizes NORMAL, OVERVOLTAGE, UNDERVOLTAGE, and SENSOR FAULT states with the Blynk dashboard.

## Testing and Verification
All seven task requirements were tested using the Wokwi simulation and Blynk dashboard.

The historical graphs, risk score, fault history, maintenance recommendations, severity indicators, executive summary, and backend state transitions were verified.

## Project Outcome
Successfully developed and verified an enterprise-level BMS analytics and decision dashboard with real-time monitoring, historical trends, fault tracking, and maintenance recommendations.

## Screenshots

### 1. Blynk Dashboard
![Blynk Dashboard](Blynk%20Dashboard.png)

### 2. Historical Battery Trends
### 2. Historical Battery Current & Battery SoC
![Historical Battery Current & Battery SoC](Historical%20Battery%20current%20%26%20Battery%20soc.png)

### 3. Risk Analytics
![Risk Analytics](Risk%20Analytics.png)

### 4. Fault History
![Fault History](Fault%20History.png)

### 5. Executive Summary
![Executive summary](Executive%20summary.png)

## Author
**Lakshmi Prasanna Pogabandi**  
Department of Electronics and Communication Engineering
