
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// 16-cell configuration
#define NUM_CELLS 16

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
  return 3.0 + (adcValue / 4095.0) * 1.2;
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

  for (int i = 0; i < NUM_CELLS; i++) {
    battery.voltage[i] = readCellVoltage(i);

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

  battery.averageSoC = totalSoC / NUM_CELLS;

  battery.imbalance =
    battery.strongestVoltage - battery.weakestVoltage;

  battery.dischargeCurrent = readCurrent();

  // Adaptive imbalance threshold
  battery.adaptiveThreshold =
    0.025 +
    ((100.0 - battery.averageSoC) / 100.0) * 0.015 +
    (battery.dischargeCurrent / 10.0) * 0.020;
}

// Print LCD line without clearing the display
void printLCDLine(int row, const char *message) {
  lcd.setCursor(0, row);
  lcd.print(message);
  int length = strlen(message);

  while (length < 16) {
    lcd.print(' ');
    length++;
  }
}

// Display battery information
void updateLCD() {
  char line1[17];
  char line2[17];

  snprintf(line1, sizeof(line1),
           "Min C%d %.2fV",
           battery.weakestCell,
           battery.weakestVoltage);

  snprintf(line2, sizeof(line2),
           "Max C%d %.2fV",
           battery.strongestCell,
           battery.strongestVoltage);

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

void loop() {
  unsigned long currentTime = millis();

  if (currentTime - previousTime >= sampleInterval) {
    previousTime = currentTime;

    if (!firstReading) {
      battery.previousImbalance = battery.imbalance;
    }
    
    unsigned long startTime = micros();  // Before

    analyzeBattery();

    unsigned long endTime = micros();    // After

    printResults();
    updateLCD();


    Serial.print("Execution Time: ");
    Serial.print(endTime - startTime);
    Serial.println(" microseconds");

    firstReading = false;
  }
}
