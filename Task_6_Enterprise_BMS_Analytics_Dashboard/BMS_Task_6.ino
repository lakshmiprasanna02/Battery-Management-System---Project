#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <string.h>

#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL3pT6hLnpp"
#define BLYNK_TEMPLATE_NAME "16 Cell BMS"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// 16-cell configuration
#define NUM_CELLS 16
#define RELAY_PIN 26

#define RELAY_ON HIGH
#define RELAY_OFF LOW

#define OVERVOLTAGE_LIMIT 4.20
#define UNDERVOLTAGE_LIMIT 3.00

#define RECOVERY_HIGH 4.15
#define RECOVERY_LOW 3.10

// CD74HC4067 multiplexer pins
const int muxSIG = 34;
const int S0 = 13;
const int S1 = 14;
const int S2 = 27;
const int S3 = 23;

// Current simulation potentiometer
const int currentPin = 36;

// I2C LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// LCD timing
const unsigned long LCD_PAGE_INTERVAL = 3000;
const unsigned long LCD_REFRESH_INTERVAL = 250;
unsigned long lastPageChange = 0;
unsigned long lastLCDRefresh = 0;
int currentPage = 0;

// Stores the last characters written to the LCD.
// This prevents unnecessary writes and avoids lcd.clear().
char previousLCD[2][17] = {
  "                ",
  "                "
};

// Protection timing
unsigned long lastRelayCheck = 0;
const unsigned long RELAY_CHECK_INTERVAL = 100;

// Battery sampling timing
unsigned long previousTime = 0;
const unsigned long sampleInterval = 500;

// Task 6: Intelligent Maintenance Recommendations
String maintenanceRecommendation = "Battery Normal";
String lastMaintenanceRecommendation = "";

// Task 6: System Uptime
unsigned long systemStartTime = 0;
unsigned long systemUptime = 0;

// Task 6: Operating State
String operatingState = "NORMAL";
String lastOperatingState = "";

// Fault states
bool relayFault = false;
bool cellOverFault[NUM_CELLS] = {false};
bool cellUnderFault[NUM_CELLS] = {false};
bool overVoltageFault = false;
bool underVoltageFault = false;
bool sensorFault = false;

// Task 4: Fault State Machine
enum FaultState {
  NORMAL,
  OVERVOLTAGE,
  UNDERVOLTAGE,
  SENSOR_FAULT,
  RECOVERY
};

FaultState currentFaultState = NORMAL;

int recoveryReadings = 0;
const int REQUIRED_RECOVERY_READINGS = 3;

// Sensor anomaly detection
float previousVoltage[NUM_CELLS] = {0};
int stableReadings = 0;
const int REQUIRED_STABLE_READINGS = 3;
const float MAX_VOLTAGE_CHANGE = 0.10;

// Battery data
struct BatteryInfo {
  float voltage[NUM_CELLS];
  float weakestVoltage;
  float strongestVoltage;
  int weakestCell;
  int strongestCell;
  float imbalance;
  float previousImbalance;
  float adaptiveThreshold;
  float averageSoC;
  float dischargeCurrent;
};

BatteryInfo battery;
bool firstReading = true;
// Task 6: Composite Battery Risk Score
int batteryRiskScore = 0;
unsigned long faultEventCount = 0;

// -----------------------------------------------------
// Multiplexer and sensor functions
// -----------------------------------------------------
void selectMuxChannel(int channel) {
  digitalWrite(S0, channel & 0x01);
  digitalWrite(S1, (channel >> 1) & 0x01);
  digitalWrite(S2, (channel >> 2) & 0x01);
  digitalWrite(S3, (channel >> 3) & 0x01);
}

float readCellVoltage(int channel) {
  selectMuxChannel(channel);
  delayMicroseconds(100);

  int adcValue = analogRead(muxSIG);

  // Simulation mapping: ADC 0-4095 represents 3.0-4.2 V
  return 3.0 + (adcValue / 4095.0) * 1.2;
}

float estimateSoC(float voltage) {
  float soc = ((voltage - 3.0) / 1.2) * 100.0;
  return constrain(soc, 0.0, 100.0);
}

float readCurrent() {
  int value = analogRead(currentPin);
  return (value / 4095.0) * 10.0;
}

// -----------------------------------------------------
// Battery analysis and sensor anomaly detection
// -----------------------------------------------------
void analyzeBattery() {
  battery.weakestVoltage = 5.0;
  battery.strongestVoltage = 0.0;

  float totalSoC = 0.0;
  bool suddenChange = false;

  for (int i = 0; i < NUM_CELLS; i++) {
    battery.voltage[i] = readCellVoltage(i);

    if (previousVoltage[i] > 0.0 &&
        fabs(battery.voltage[i] - previousVoltage[i]) > MAX_VOLTAGE_CHANGE) {
      suddenChange = true;
    }

    previousVoltage[i] = battery.voltage[i];
    totalSoC += estimateSoC(battery.voltage[i]);

    if (battery.voltage[i] < battery.weakestVoltage) {
      battery.weakestVoltage = battery.voltage[i];
      battery.weakestCell = i + 1;
    }

    if (battery.voltage[i] > battery.strongestVoltage) {
      battery.strongestVoltage = battery.voltage[i];
      battery.strongestCell = i + 1;
    }
  }

  if (suddenChange) {
    sensorFault = true;
    stableReadings = 0;
    Serial.println("SENSOR FAULT DETECTED");
  } else if (sensorFault) {
    stableReadings++;

    if (stableReadings >= REQUIRED_STABLE_READINGS) {
      sensorFault = false;
      stableReadings = 0;
      Serial.println("SENSOR RECOVERED");
    }
  }

  battery.averageSoC = totalSoC / NUM_CELLS;
  battery.imbalance = battery.strongestVoltage - battery.weakestVoltage;
  battery.dischargeCurrent = readCurrent();

  battery.adaptiveThreshold =
    0.025 +
    ((100.0 - battery.averageSoC) / 100.0) * 0.015 +
    (battery.dischargeCurrent / 10.0) * 0.020;
}

// -----------------------------------------------------
// Flicker-free LCD line update
// -----------------------------------------------------
void printLCDLine(int row, const char *message) {
  for (int col = 0; col < 16; col++) {
    // Pad shorter messages with spaces. Never read beyond
    // the message's terminating null character.
    char newChar = (message[col] == '\0') ? ' ' : message[col];

    if (previousLCD[row][col] != newChar) {
      lcd.setCursor(col, row);
      lcd.print(newChar);
      previousLCD[row][col] = newChar;
    }
  }

  previousLCD[row][16] = '\0';
}

// -----------------------------------------------------
// LCD page and critical fault display engine
// -----------------------------------------------------
void updateLCD() {
  char line1[17] = {0};
  char line2[17] = {0};

  // Critical faults always override normal pages.
  if (currentFaultState != NORMAL) {

    switch (currentFaultState) {

      case OVERVOLTAGE:
        snprintf(line1, sizeof(line1), "!! BATTERY FAULT");
        snprintf(line2, sizeof(line2), "OVERVOLTAGE");
        break;

      case UNDERVOLTAGE:
        snprintf(line1, sizeof(line1), "!! BATTERY FAULT");
        snprintf(line2, sizeof(line2), "UNDERVOLTAGE");
        break;

      case SENSOR_FAULT:
        snprintf(line1, sizeof(line1), "!! BATTERY FAULT");
        snprintf(line2, sizeof(line2), "SENSOR ABNORMAL");
        break;

      case RECOVERY:
        snprintf(line1, sizeof(line1), "FAULT CLEARED");
        snprintf(line2, sizeof(line2), "RECOVERING...");
        break;

      default:
        break;
    }
  } 
  else if (currentPage == 0) {
    snprintf(line1, sizeof(line1), "Min C%d %.2fV",
             battery.weakestCell, battery.weakestVoltage);
    snprintf(line2, sizeof(line2), "Max C%d %.2fV",
             battery.strongestCell, battery.strongestVoltage);
  } else if (currentPage == 1) {
    snprintf(line1, sizeof(line1), "SYSTEM: NORMAL");
    snprintf(line2, sizeof(line2), "RELAY: ON");
  } else {
    snprintf(line1, sizeof(line1), "Current: %.2fA",
             battery.dischargeCurrent);
    snprintf(line2, sizeof(line2), "Imbal: %.2fV",
             battery.imbalance);
  }

  printLCDLine(0, line1);
  printLCDLine(1, line2);
}

// Task 6: Composite Battery Risk Score
void calculateBatteryRiskScore() {

  float imbalanceRisk =
    constrain((battery.imbalance / 0.5) * 40.0, 0.0, 40.0);

  float socRisk =
    constrain(((100.0 - battery.averageSoC) / 100.0) * 30.0,
              0.0, 30.0);

  float faultRisk =
    constrain(faultEventCount * 10.0, 0.0, 30.0);

  batteryRiskScore = (int)round(
    imbalanceRisk + socRisk + faultRisk
  );

  batteryRiskScore = constrain(batteryRiskScore, 0, 100);
}

// Task 6: Battery Health
int batteryHealth = 100;

void calculateBatteryHealth() {

  batteryHealth = 100 - batteryRiskScore;

  batteryHealth = constrain(batteryHealth, 0, 100);
}

// Task 6: Intelligent Maintenance Recommendations
void updateMaintenanceRecommendation() {

  if (currentFaultState == OVERVOLTAGE) {
    maintenanceRecommendation =
      "Check High Voltage Cell";
  }
  else if (currentFaultState == UNDERVOLTAGE) {
    maintenanceRecommendation =
      "Charge Battery";
  }
  else if (currentFaultState == SENSOR_FAULT) {
    maintenanceRecommendation =
      "Inspect Cell Sensors";
  }
  else if (battery.imbalance > 0.5) {
    maintenanceRecommendation = "Cell Balancing Required";
  }
  else if (batteryRiskScore > 60) {
    maintenanceRecommendation = "Immediate Inspection";
  }
  else if (battery.averageSoC < 30) {
    maintenanceRecommendation =
      "Battery Charging Required";
  }
  else {
    maintenanceRecommendation =
      "Battery Normal";
  }
}

// Task 6: Operating State
void updateOperatingState() {

  if (currentFaultState == OVERVOLTAGE) {
    operatingState = "OVERVOLTAGE";
  }
  else if (currentFaultState == UNDERVOLTAGE) {
    operatingState = "UNDERVOLTAGE";
  }
  else if (currentFaultState == SENSOR_FAULT) {
    operatingState = "SENSOR FAULT";
  }
  else {
    operatingState = "NORMAL";
  }
}

// -----------------------------------------------------
// Serial Monitor output
// -----------------------------------------------------
void printResults() {
  Serial.println("\n===== 16 CELL BMS =====");

  for (int i = 0; i < NUM_CELLS; i++) {
    Serial.print("Cell ");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.print(battery.voltage[i], 3);
    Serial.println(" V");
  }

  Serial.println("-----------------------");

  Serial.print("Weakest Cell: ");
  Serial.println(battery.weakestCell);

  Serial.print("Strongest Cell: ");
  Serial.println(battery.strongestCell);

  Serial.print("Voltage Imbalance: ");
  Serial.print(battery.imbalance, 3);
  Serial.println(" V");

  Serial.print("Average SoC: ");
  Serial.print(battery.averageSoC, 1);
  Serial.println(" %");

  Serial.print("Current: ");
  Serial.print(battery.dischargeCurrent, 2);
  Serial.println(" A");

  Serial.print("Adaptive Threshold: ");
  Serial.print(battery.adaptiveThreshold, 3);
  Serial.println(" V");

  if (battery.imbalance > battery.adaptiveThreshold) {
    Serial.println("STATUS: IMBALANCE WARNING");
  } else {
    Serial.println("STATUS: NORMAL");
  }

  if (!firstReading) {
    Serial.print("Imbalance Trend: ");

    if (battery.imbalance > battery.previousImbalance + 0.002) {
      Serial.println("INCREASING");
    } else if (battery.imbalance < battery.previousImbalance - 0.002) {
      Serial.println("DECREASING");
    } else {
      Serial.println("STABLE");
    }
  }

  Serial.print("Battery Risk Score: ");
  Serial.print(batteryRiskScore);
  Serial.println(" / 100");
  Serial.println("=======================\n");
}

// Task 4: Fault State Machine
void updateFaultState() {

  if (overVoltageFault) {
    currentFaultState = OVERVOLTAGE;
    recoveryReadings = 0;
  }
  else if (underVoltageFault) {
    currentFaultState = UNDERVOLTAGE;
    recoveryReadings = 0;
  }
  else if (sensorFault) {
    currentFaultState = SENSOR_FAULT;
    recoveryReadings = 0;
  }
  else if (currentFaultState != NORMAL) {

    if (currentFaultState != RECOVERY) {
      currentFaultState = RECOVERY;
      recoveryReadings = 0;
    }
    else {
      recoveryReadings++;

      if (recoveryReadings >= REQUIRED_RECOVERY_READINGS) {
        currentFaultState = NORMAL;
        recoveryReadings = 0;
        lastPageChange = millis();
      }
    }
  }
  // Count each new fault state only once
  static FaultState previousCountedState = NORMAL;

  if ((currentFaultState == OVERVOLTAGE ||
    currentFaultState == UNDERVOLTAGE ||
    currentFaultState == SENSOR_FAULT) &&
    currentFaultState != previousCountedState) {

    faultEventCount++;

    if (Blynk.connected()) {

      if (currentFaultState == OVERVOLTAGE) {
        Blynk.logEvent("overvoltage_fault",
                   "Battery cell overvoltage detected");
      }
      else if (currentFaultState == UNDERVOLTAGE) {
        Blynk.logEvent("undervoltage_fault",
                   "Battery cell undervoltage detected");
      }
      else if (currentFaultState == SENSOR_FAULT) {
        Blynk.logEvent("sensor_fault",
                   "Abnormal cell sensor reading detected");
      }
    }
  }

  previousCountedState = currentFaultState;

  relayFault = (currentFaultState != NORMAL);

  digitalWrite(RELAY_PIN,
               relayFault ? RELAY_OFF : RELAY_ON);
}

// -----------------------------------------------------
// Relay protection with hysteresis
// -----------------------------------------------------
void checkRelayProtection() {
  unsigned long currentTime = millis();

  if (currentTime - lastRelayCheck >= RELAY_CHECK_INTERVAL) {
    lastRelayCheck = currentTime;

    for (int i = 0; i < NUM_CELLS; i++) {
      float voltage = battery.voltage[i];

      // Overvoltage protection with recovery hysteresis
      if (voltage >= (OVERVOLTAGE_LIMIT - 0.01)) {
        cellOverFault[i] = true;
      } else if (voltage <= RECOVERY_HIGH) {
        cellOverFault[i] = false;
      }

      // Undervoltage protection with recovery hysteresis
      if (voltage <= UNDERVOLTAGE_LIMIT) {
        cellUnderFault[i] = true;
      } else if (voltage >= RECOVERY_LOW) {
        cellUnderFault[i] = false;
      }
    }

    overVoltageFault = false;
    underVoltageFault = false;

    for (int i = 0; i < NUM_CELLS; i++) {
      if (cellOverFault[i]) {
        overVoltageFault = true;
      }
      if (cellUnderFault[i]) {
        underVoltageFault = true;
      }
    }

    updateFaultState();

    Serial.print("FAULT STATE: ");

    switch (currentFaultState) {
    case NORMAL:
      Serial.println("NORMAL");
    break;

    case OVERVOLTAGE:
      Serial.println("OVERVOLTAGE");
    break;

    case UNDERVOLTAGE:
      Serial.println("UNDERVOLTAGE");
    break;

    case SENSOR_FAULT:
      Serial.println("SENSOR FAULT");
    break;

    case RECOVERY:
      Serial.println("RECOVERY");
    break;
    }

  }
}

// Task 5: Non-blocking Wi-Fi reconnection
unsigned long lastWiFiAttempt = 0;
const unsigned long WIFI_RETRY_INTERVAL = 5000;

bool wifiConnected = false;
bool blynkConnected = false;

// Last transmitted telemetry values
float lastSummary[5] = {-1, -1, -1, -1, -1};

int lastRelayStatus = -1;
int lastFaultState = -1;
int lastWiFiStatus = -1;
int lastRSSI = 999;

// -----------------------------------------------------
// Setup
// -----------------------------------------------------
void setup() {
  Serial.begin(115200);
  systemStartTime = millis();
  WiFi.mode(WIFI_STA);
  Blynk.config(BLYNK_AUTH_TOKEN, "blr1.blynk.cloud", 80);
  WiFi.begin("Wokwi-GUEST", "");

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);

  pinMode(muxSIG, INPUT);
  pinMode(currentPin, INPUT);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("16 Cell BMS");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  // Force the first normal LCD update to write every character.
  previousLCD[0][0] = '\0';
  previousLCD[1][0] = '\0';

  Serial.println("16 Cell BMS Started");
}
void handleWiFiConnection() {
  unsigned long currentTime = millis();

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;

    static unsigned long lastBlynkAttempt = 0;

    if (!Blynk.connected() &&
      currentTime - lastBlynkAttempt >= 5000) {

      lastBlynkAttempt = currentTime;

      bool result = Blynk.connect(5000);

      Serial.print("[BLYNK] Connection Result: ");
      Serial.println(result ? "SUCCESS" : "FAILED");

      Serial.print("[BLYNK] Connected State: ");
      Serial.println(Blynk.connected() ? "CONNECTED" : "DISCONNECTED");
    }

    blynkConnected = Blynk.connected();
  }

}

// Task 5: Fixed-size Offline Telemetry Queue
#define QUEUE_SIZE 50

struct TelemetryEvent {
  int virtualPin;
  float value;
};

TelemetryEvent telemetryQueue[QUEUE_SIZE];

int queueFront = 0;
int queueRear = 0;
int queueCount = 0;

unsigned long eventCount = 0;

void handleBlynkConnection() {
  if (WiFi.status() == WL_CONNECTED && Blynk.connected()) {
    Blynk.run();
  }
}

void addTelemetryEvent(int pin, float value) {
  if (queueCount >= QUEUE_SIZE) {
    // Queue full: remove oldest event
    queueFront = (queueFront + 1) % QUEUE_SIZE;
    queueCount--;
  }

  telemetryQueue[queueRear].virtualPin = pin;
  telemetryQueue[queueRear].value = value;

  queueRear = (queueRear + 1) % QUEUE_SIZE;
  queueCount++;

  eventCount++;
}

void sendTelemetryEvent(int pin, float value) {
  if (Blynk.connected()) {
    Blynk.virtualWrite(pin, value);
  }
  else if (pin != 24 && pin != 26) {
    addTelemetryEvent(pin, value);
  }
}

void processTelemetryQueue() {
  static unsigned long lastSendTime = 0;

  if (!Blynk.connected() || queueCount == 0) {
    return;
  }

  if (millis() - lastSendTime >= 200) {
    lastSendTime = millis();

    TelemetryEvent event = telemetryQueue[queueFront];

    Blynk.virtualWrite(event.virtualPin, event.value);

    queueFront = (queueFront + 1) % QUEUE_SIZE;
    queueCount--;
  }
}

// -----------------------------------------------------
// Main loop - non-blocking page rotation and LCD refresh
// -----------------------------------------------------
void loop() {
    static unsigned long lastWiFiPrint = 0;

  if (millis() - lastWiFiPrint >= 2000) {
    lastWiFiPrint = millis();
    Serial.print("WiFi Status: ");
    Serial.println(WiFi.status());
  }
  static unsigned long lastBlynkPrint = 0;

  if (millis() - lastBlynkPrint >= 3000) {
    lastBlynkPrint = millis();
    Serial.print("Blynk Status: ");
    Serial.println(Blynk.connected() ? "CONNECTED" : "DISCONNECTED");
    Serial.print("Queue Depth: ");
    Serial.println(queueCount);
  }

  handleWiFiConnection();
  handleBlynkConnection();
  processTelemetryQueue();
  updateMaintenanceRecommendation();
  calculateBatteryHealth();
  updateOperatingState();

  
  unsigned long currentTime = millis();

  // Sample and analyze battery at the defined interval.
  if (currentTime - previousTime >= sampleInterval) {
    previousTime = currentTime;

    if (!firstReading) {
      battery.previousImbalance = battery.imbalance;
    }

    unsigned long startTime = micros();

    analyzeBattery();
    checkRelayProtection();
    calculateBatteryRiskScore();
    updateMaintenanceRecommendation();
    calculateBatteryHealth();
    updateOperatingState();

    // Send battery cell voltages only when changed significantly
    for (int i = 0; i < NUM_CELLS; i++) {
      static float lastCellVoltage[NUM_CELLS] = {0};

      if (fabs(battery.voltage[i] - lastCellVoltage[i]) >= 0.02) {
        sendTelemetryEvent(i, battery.voltage[i]);
        lastCellVoltage[i] = battery.voltage[i];
      }
    }

    float summaryValues[5] = {
      (float)battery.weakestCell + 1,
      (float)battery.strongestCell + 1,
      battery.imbalance,
      battery.averageSoC,
      battery.dischargeCurrent
    };

    for (int i = 0; i < 5; i++) {
      float threshold = (i == 2) ? 0.02 : 0.1;

      if (fabs(summaryValues[i] - lastSummary[i]) >= threshold) {
        sendTelemetryEvent(16 + i, summaryValues[i]);
        lastSummary[i] = summaryValues[i];
      }
    }

    int relayStatus = relayFault ? 0 : 1;
    int faultStatus = (int)currentFaultState;
    
    // Task 6: Maintenance Recommendation Telemetry
    if (maintenanceRecommendation != lastMaintenanceRecommendation) {

      if (Blynk.connected()) {
        Blynk.virtualWrite(30, maintenanceRecommendation);
      }

      lastMaintenanceRecommendation = maintenanceRecommendation;
    }

    // Task 6: Battery Risk Score Telemetry
    static int lastRiskScore = -1;

    if (batteryRiskScore != lastRiskScore) {
      sendTelemetryEvent(28, batteryRiskScore);
      lastRiskScore = batteryRiskScore;
    }

    // Task 6: Update System Uptime
    systemUptime = (millis() - systemStartTime) / 1000;

    // Task 6: Battery Health Telemetry
    static int lastBatteryHealth = -1;

    if (batteryHealth != lastBatteryHealth) {
      sendTelemetryEvent(31, batteryHealth);
      lastBatteryHealth = batteryHealth;
    }

    // Task 6: System Uptime Telemetry
    static unsigned long lastUptimeSent = 0;

    if (systemUptime != lastUptimeSent) {
      sendTelemetryEvent(32, (int)systemUptime);
      lastUptimeSent = systemUptime;
    }

    // Task 6: Total Fault Count Telemetry
    static unsigned long lastFaultCountSent = 0;

    if (faultEventCount != lastFaultCountSent) {
      sendTelemetryEvent(33, (int)faultEventCount);
      lastFaultCountSent = faultEventCount;
    }

    // Task 6: Operating State Telemetry
    if (operatingState != lastOperatingState) {

      if (Blynk.connected()) {
        Blynk.virtualWrite(34, operatingState);
      }

      lastOperatingState = operatingState;
    }
    
    // Task 6: Intelligent Maintenance Recommendations
    String maintenanceRecommendation = "Battery Normal";
    String lastMaintenanceRecommendation = "";

    // Task 6: Risk Severity Telemetry
    int riskSeverity;

    if (batteryRiskScore <= 30) {
      riskSeverity = 0;  // LOW
    }
    else if (batteryRiskScore <= 60) {
      riskSeverity = 1;  // MEDIUM
    }
    else {
      riskSeverity = 2;  // HIGH
    }

    static int lastRiskSeverity = -1;

    if (riskSeverity != lastRiskSeverity) {
      sendTelemetryEvent(29, riskSeverity);
      lastRiskSeverity = riskSeverity;
    }

    int wifiStatus = wifiConnected ? 1 : 0;
    int rssi = wifiConnected ? WiFi.RSSI() : -100;

    if (relayStatus != lastRelayStatus) {
      sendTelemetryEvent(21, relayStatus);
      lastRelayStatus = relayStatus;
    }

    if (faultStatus != lastFaultState) {
      sendTelemetryEvent(22, faultStatus);
      lastFaultState = faultStatus;
    }

    if (wifiStatus != lastWiFiStatus) {
      sendTelemetryEvent(25, wifiStatus);
      lastWiFiStatus = wifiStatus;
    }

    if (abs(rssi - lastRSSI) >= 5) {
      sendTelemetryEvent(23, rssi);
      lastRSSI = rssi;
    }
    static int lastQueueDepth = -1;
    static unsigned long lastReportedEventCount = 0;

    if (queueCount != lastQueueDepth) {
      sendTelemetryEvent(24, queueCount);
      lastQueueDepth = queueCount;
    }

    if (eventCount != lastReportedEventCount) {
      sendTelemetryEvent(26, eventCount);
      lastReportedEventCount = eventCount;
    }

    unsigned long endTime = micros();
    static int lastTelemetryStatus = -1;

    int telemetryStatus = Blynk.connected() ? 1 : (queueCount > 0 ? 2 : 0);

    if (telemetryStatus != lastTelemetryStatus) {
      sendTelemetryEvent(27, telemetryStatus);
      lastTelemetryStatus = telemetryStatus;
    }
    

    printResults();

    Serial.print("Execution Time: ");
    Serial.print(endTime - startTime);
    Serial.println(" microseconds");

    firstReading = false;
  }

  // Rotate normal pages every 3 seconds.
  // While a fault is active, keep the fault screen displayed.
  if (relayFault) {
    currentPage = 0;
  } else if (currentTime - lastPageChange >= LCD_PAGE_INTERVAL) {
    lastPageChange = currentTime;
    currentPage = (currentPage + 1) % 3;
  }

  // Refresh the LCD independently of the battery sampling interval.
  if (currentTime - lastLCDRefresh >= LCD_REFRESH_INTERVAL) {
    lastLCDRefresh = currentTime;
    updateLCD();
  }
}

