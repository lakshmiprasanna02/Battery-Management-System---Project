
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

// 16-cell configuration
#define NUM_CELLS 16
#define RELAY_PIN 26

#define RELAY_ON HIGH
#define RELAY_OFF LOW

#define OVERVOLTAGE_LIMIT 4.20
#define UNDERVOLTAGE_LIMIT 3.00

#define RECOVERY_HIGH 4.15
#define RECOVERY_LOW 3.10

bool relayFault = false;

bool cellOverFault[NUM_CELLS] = {false};
bool cellUnderFault[NUM_CELLS] = {false};

bool overVoltageFault = false;
bool underVoltageFault = false;

unsigned long lastRelayCheck = 0;
const unsigned long RELAY_CHECK_INTERVAL = 100;

// CD74HC4067 multiplexer pins
const int muxSIG = 34;
const int S0 = 13;
const int S1 = 14;
const int S2 = 27;
const int S3 = 23;

// Current simulation potentiometer
const int currentPin = 36;

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Task 3 - LCD Display Engine
const unsigned long LCD_PAGE_INTERVAL = 3000;
const unsigned long LCD_REFRESH_INTERVAL = 250;

unsigned long lastPageChange = 0;
unsigned long lastLCDRefresh = 0;

int currentPage = 0;

char previousLCD[2][17] = {
  "                ",
  "                "
};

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

float previousVoltage[NUM_CELLS] = {0};
bool sensorFault = false;
int stableReadings = 0;
const int REQUIRED_STABLE_READINGS = 3;
const float MAX_VOLTAGE_CHANGE = 0.10;

unsigned long previousTime = 0;
const unsigned long sampleInterval = 500;

bool firstReading = true;

// Select multiplexer channel
void selectMuxChannel(int channel) {
  digitalWrite(S0, channel & 0x01);
  digitalWrite(S1, (channel >> 1) & 0x01);
  digitalWrite(S2, (channel >> 2) & 0x01);
  digitalWrite(S3, (channel >> 3) & 0x01);
}

// Read one cell through multiplexer
float readCellVoltage(int channel) {
  selectMuxChannel(channel);
  delayMicroseconds(100);

  int adcValue = analogRead(muxSIG);

  // Simulation mapping: 0-4095 represents 3.0-4.2V
  return 3.0+ (adcValue / 4095.0) * 1.2;
}

// Estimate approximate state of charge
float estimateSoC(float voltage) {
  float soc = ((voltage - 3.0) / 1.2) * 100.0;
  return constrain(soc, 0, 100);
}

// Read simulated current
float readCurrent() {
  int value = analogRead(currentPin);
  return (value / 4095.0) * 10.0;
}

// Battery analysis

void analyzeBattery() {
  battery.weakestVoltage = 5.0;
  battery.strongestVoltage = 0.0;

  float totalSoC = 0;
  bool suddenChange = false;

  for (int i = 0; i < NUM_CELLS; i++) {
    battery.voltage[i] = readCellVoltage(i);

    
    if (previousVoltage[i] > 0 &&
        fabs(battery.voltage[i] - previousVoltage[i]) >
        MAX_VOLTAGE_CHANGE) {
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
  }
  else if (sensorFault) {
    stableReadings++;

    if (stableReadings >= REQUIRED_STABLE_READINGS) {
      sensorFault = false;
      stableReadings = 0;
      Serial.println("SENSOR RECOVERED");
    }
  }

  battery.averageSoC = totalSoC / NUM_CELLS;

  battery.imbalance =
    battery.strongestVoltage - battery.weakestVoltage;

  battery.dischargeCurrent = readCurrent();

  battery.adaptiveThreshold =
    0.025 +
    ((100.0 - battery.averageSoC) / 100.0) * 0.015 +
    (battery.dischargeCurrent / 10.0) * 0.020;
}

// Print LCD line without clearing the display

// Task 3 - Flicker-Free LCD Line Update
void printLCDLine(int row, const char *message) {
  for (int col = 0; col < 16; col++) {
    char newChar = message[col];

    if (newChar == '\0') {
      newChar = ' ';
    }

    if (previousLCD[row][col] != newChar) {
      lcd.setCursor(col, row);
      lcd.print(newChar);
      previousLCD[row][col] = newChar;
    }
  }
}


// Display battery information


void updateLCD() {
  char line1[17];
  char line2[17];

  // Critical fault screen has highest priority
  if (relayFault) {
    snprintf(line1, sizeof(line1), "!! BATTERY FAULT");

    if (overVoltageFault) {
      snprintf(line2, sizeof(line2), "OVERVOLTAGE");
    }
    else if (underVoltageFault) {
      snprintf(line2, sizeof(line2), "UNDERVOLTAGE");
    }
    else if (sensorFault) {
      snprintf(line2, sizeof(line2), "SENSOR ABNORMAL");
    }
  }
  else if (currentPage == 0) {
    snprintf(line1, sizeof(line1), "Min C%d %.2fV",
             battery.weakestCell, battery.weakestVoltage);

    snprintf(line2, sizeof(line2), "Max C%d %.2fV",
             battery.strongestCell, battery.strongestVoltage);
  }
  else if (currentPage == 1) {
    snprintf(line1, sizeof(line1), "SYSTEM: NORMAL");
    snprintf(line2, sizeof(line2), "RELAY: ON");
  }
  else {
    snprintf(line1, sizeof(line1), "Current: %.2fA",
             battery.dischargeCurrent);

    snprintf(line2, sizeof(line2), "Imbalance: %.2fV",
             battery.imbalance);
  }

  printLCDLine(0, line1);
  printLCDLine(1, line2);
}

// Print results to Serial Monitor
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

  Serial.println("=======================\n");
}

void setup() {
  Serial.begin(115200);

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

  delay(1000);

  Serial.println("16 Cell BMS Started");
}


void checkRelayProtection() {
  unsigned long currentTime = millis();

  if (currentTime - lastRelayCheck >= RELAY_CHECK_INTERVAL) {
    lastRelayCheck = currentTime;

    for (int i = 0; i < NUM_CELLS; i++) {
      float voltage = battery.voltage[i];
      Serial.println(voltage);

     
      // Overvoltage protection
      if (voltage >= (OVERVOLTAGE_LIMIT - 0.01)) {
        cellOverFault[i] = true;
      }
      else if (voltage <= RECOVERY_HIGH) {
        cellOverFault[i] = false;
      }

      // Undervoltage protection
      if (voltage <= UNDERVOLTAGE_LIMIT) {
        cellUnderFault[i] = true;
      }
      else if (voltage >= RECOVERY_LOW) {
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

    relayFault = overVoltageFault ||underVoltageFault ||sensorFault;

    digitalWrite(RELAY_PIN,
                 relayFault ? RELAY_OFF : RELAY_ON);

    if (overVoltageFault) {
      Serial.println("FAULT: OVERVOLTAGE");
    }
    else if (underVoltageFault) {
      Serial.println("FAULT: UNDERVOLTAGE");
    }
    else if (sensorFault) {
      Serial.println("FAULT: SENSOR ABNORMAL");
    }
    else {
      Serial.println("BATTERY STATUS: NORMAL");
    }
  }
}
void loop() {
  unsigned long currentTime = millis();

  // Automatic LCD page rotation
  if (!relayFault &&
      currentTime - lastPageChange >= LCD_PAGE_INTERVAL) {

    lastPageChange = currentTime;
    currentPage = (currentPage + 1) % 3;
  }


  if (currentTime - previousTime >= sampleInterval) {
    previousTime = currentTime;

    if (!firstReading) {
      battery.previousImbalance = battery.imbalance;
    }

    unsigned long startTime = micros();

    analyzeBattery();
    checkRelayProtection();

    unsigned long endTime = micros();

    printResults();
    if (currentTime - lastLCDRefresh >= LCD_REFRESH_INTERVAL) {
      lastLCDRefresh = currentTime;
      updateLCD();
    }

    Serial.print("Execution Time: ");
    Serial.print(endTime - startTime);
    Serial.println(" microseconds");

    firstReading = false;
  }
}
