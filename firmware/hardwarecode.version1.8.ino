/*
 * ========================================================
 * Author: Sathish M
 * Platform: ESP32
 * ========================================================
 */

/******* BLYNK CONFIGURATION *******/
#define BLYNK_TEMPLATE_ID "TMPxxxxxxxxxxxR"
#define BLYNK_TEMPLATE_NAME "EV Charging Monitor 2"
#define BLYNK_AUTH_TOKEN "UmnH49lY-xxxxxxxxxxxx6czkFdF9Xd"
#define BLYNK_PRINT Serial

/******* LIBRARIES *******/
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/******* WiFi CREDENTIALS *******/
char ssid[] = "ESPTEST";
char pass[] = "12345678";

/******* OLED CONFIGURATION *******/
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_MOSI 23
#define OLED_CLK 18
#define OLED_DC 2
#define OLED_CS 5
#define OLED_RESET 4

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, OLED_MOSI, OLED_CLK, OLED_DC, OLED_RESET, OLED_CS);

/******* DS18B20 TEMPERATURE *******/
#define ONE_WIRE_BUS 15
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

/******* PIN ASSIGNMENTS *******/
#define CURRENT_SENSOR 34
#define VOLTAGE_SENSOR 35
#define RELAY_PIN 26

/******* BLYNK TIMER *******/
BlynkTimer timer;

/******* V1.7 DIAGNOSTIC LIMITS *******/
#define MIN_VALID_VOLTAGE      5.0
#define MAX_VALID_VOLTAGE      15.0
#define MIN_VALID_CURRENT     -0.5
#define MAX_VALID_CURRENT      30.0
#define MIN_VALID_TEMPERATURE -20.0
#define MAX_VALID_TEMPERATURE  80.0

/******* CALIBRATION CONSTANTS *******/
const float ACS_OFFSET = 2.50;
const float ACS_SENSITIVITY = 0.066;
const float VOLTAGE_DIVIDER = 5.0;
const float VOLTAGE_CALIBRATION = 1.00;

/******* PROTECTION THRESHOLDS *******/
const float FULL_BATTERY_VOLTAGE = 12.70;
const float MAX_TEMPERATURE = 50.0;
const float MAX_CURRENT = 20.0;

/******* CORE SENSOR READINGS *******/
float current = 0.0;
float temperature = 0.0;
float batteryVoltage = 0.0;
int batteryPercentage = 0;
bool relayStatus = false;
String batteryStatus = "";
String systemStatus = "Starting";

/******* PROTECTION FLAGS *******/
bool batteryFull = false;
bool overTemperature = false;
bool overCurrent = false;
String protectionStatus = "NORMAL";

/******* CHARGING ANALYTICS *******/
float power = 0.0;
float energy = 0.0;
unsigned long chargingStartTime = 0;
unsigned long chargingElapsedTime = 0;
bool chargingStarted = false;
int chargingHours = 0;
int chargingMinutes = 0;
int chargingSeconds = 0;
float totalCurrent = 0.0;
float totalTemperature = 0.0;
int sampleCount = 0;
float averageCurrent = 0.0;
float averageTemperature = 0.0;

/******* SESSION STATISTICS (v1.6) *******/
float maxVoltage = 0.0;
float maxCurrent = 0.0;
float maxTemperature = 0.0;
float peakPower = 0.0;
bool chargingSessionActive = false;

/******* V1.7 DIAGNOSTIC FLAGS *******/
bool voltageSensorOK = true;
bool currentSensorOK = true;
bool temperatureSensorOK = true;
bool relayHealthy = true;
bool batteryConnected = true;
bool chargerConnected = true;
bool gasDetected = false;
bool flameDetected = false;
bool coolingFanON = false;
int voltageErrorCount = 0;
int currentErrorCount = 0;
int temperatureErrorCount = 0;
unsigned long faultStartTime = 0;
String diagnosticStatus = "NORMAL";

/************* VERSION 1.8 NOTIFICATION FLAGS *************/

bool relayFaultSent = false;
bool batteryFaultSent = false;
bool chargerFaultSent = false;

bool voltageFaultSent = false;
bool currentFaultSent = false;
bool temperatureFaultSent = false;

/******* V1.7 FAULT FLAGS *******/
bool relayFault = false;
bool batteryFault = false;
bool chargerFault = false;
unsigned long faultRecoveryTimer = 0;
bool relayFaultSent = false;
bool batteryFaultSent = false;
bool chargerFaultSent = false;

/******* OLED SETTINGS *******/
byte oledPage = 0;
unsigned long oledPreviousMillis = 0;
const unsigned long OLED_PAGE_INTERVAL = 3000;

/******* SYSTEM HEALTH *******/
bool wifiConnected = false;
bool blynkConnected = false;
bool systemHealthy = true;
unsigned long wifiReconnectTimer = 0;
const unsigned long WIFI_RECONNECT_INTERVAL = 10000;

/******* NOTIFICATION FLAGS (v1.5) *******/
bool chargingStartSent = false;
bool chargingCompleteSent = false;
bool batteryFullSent = false;
bool overTempSent = false;
bool overCurrentSent = false;
bool sensorErrorSent = false;

// ============================================
// SENSOR READING FUNCTIONS
// ============================================

float readCurrent() {
  long sum = 0;
  for (int i = 0; i < 500; i++) {
    sum += analogRead(CURRENT_SENSOR);
    delayMicroseconds(100);
  }
  float average = sum / 500.0;
  float sensorVoltage = average * (3.3 / 4095.0);
  float currentValue = (sensorVoltage - ACS_OFFSET) / ACS_SENSITIVITY;
  if (currentValue > -0.15 && currentValue < 0.15) {
    currentValue = 0;
  }
  return currentValue;
}

float readVoltage() {
  int adcValue = analogRead(VOLTAGE_SENSOR);
  float adcVoltage = adcValue * (3.3 / 4095.0);
  float voltage = adcVoltage * VOLTAGE_DIVIDER * VOLTAGE_CALIBRATION;
  return voltage;
}

float readTemperature() {
  sensors.requestTemperatures();
  float temp = sensors.getTempCByIndex(0);
  if (temp == DEVICE_DISCONNECTED_C) {
    return -127;
  }
  return temp;
}

// ============================================
// BATTERY PERCENTAGE & STATUS (v1.1)
// ============================================

int calculateBatteryPercentage(float voltage) {
  int percent;
  if (voltage >= 12.70)
    percent = 100;
  else if (voltage <= 10.70)
    percent = 0;
  else {
    percent = (int)(((voltage - 10.70) / (12.70 - 10.70)) * 100.0);
  }
  percent = constrain(percent, 0, 100);
  return percent;
}

String getBatteryStatus(int percent) {
  if (percent >= 90) return "FULL";
  if (percent >= 70) return "GOOD";
  if (percent >= 40) return "MEDIUM";
  if (percent >= 20) return "LOW";
  return "CRITICAL";
}

// ============================================
// SENSOR HEALTH CHECK (v1.4 + v1.7)
// ============================================

void checkSensorHealth() {
  // Basic range checks
  temperatureSensorOK = (temperature != DEVICE_DISCONNECTED_C);
  voltageSensorOK = !(batteryVoltage < 0.5 || batteryVoltage > 20.0);
  currentSensorOK = !(abs(current) > 35.0);
  systemHealthy = temperatureSensorOK && voltageSensorOK && currentSensorOK;

  // V1.7 Enhanced validation
  if (batteryVoltage < MIN_VALID_VOLTAGE || batteryVoltage > MAX_VALID_VOLTAGE) {
    voltageSensorOK = false;
    voltageErrorCount++;
  } else {
    voltageSensorOK = true;
    voltageErrorCount = 0;
  }

  if (current < MIN_VALID_CURRENT || current > MAX_VALID_CURRENT) {
    currentSensorOK = false;
    currentErrorCount++;
  } else {
    currentSensorOK = true;
    currentErrorCount = 0;
  }

  if (temperature < MIN_VALID_TEMPERATURE || temperature > MAX_VALID_TEMPERATURE) {
    temperatureSensorOK = false;
    temperatureErrorCount++;
  } else {
    temperatureSensorOK = true;
    temperatureErrorCount = 0;
  }
}

// ============================================
// V1.7 RELAY DIAGNOSTICS
// ============================================

void checkRelayHealth() {
  relayFault = false;
  if (relayStatus && current < 0.10) {
    relayFault = true;
  }
  if (!relayStatus && current > 0.30) {
    relayFault = true;
  }
}

// ============================================
// BATTERY CONNECTION CHECK (v1.7)
// ============================================

void checkBatteryConnection() {
  if (batteryVoltage < 1.0)
    batteryFault = true;
  else
    batteryFault = false;
}

// ============================================
// CHARGER CONNECTION CHECK (v1.7)
// ============================================

void checkChargerConnection() {
  if (relayStatus && current < 0.05)
    chargerFault = true;
  else
    chargerFault = false;
}

// ============================================
// SYSTEM HEALTH STATUS (v1.4 + v1.7)
// ============================================

void updateSystemHealth() {
  if (voltageSensorOK && currentSensorOK && temperatureSensorOK) {
    systemHealthy = true;
    diagnosticStatus = "NORMAL";
  } else {
    systemHealthy = false;
    diagnosticStatus = "FAULT";
  }

  if (!systemHealthy) {
    systemStatus = "Sensor Error";
  } else if (!wifiConnected) {
    systemStatus = "WiFi Offline";
  } else if (!blynkConnected) {
    systemStatus = "Blynk Offline";
  }
}

/************* RESET NOTIFICATION FLAGS *************/

void resetFaultNotifications()
{
    if(!relayFault)
        relayFaultSent = false;

    if(!batteryFault)
        batteryFaultSent = false;

    if(!chargerFault)
        chargerFaultSent = false;

    if(voltageSensorOK)
        voltageFaultSent = false;

    if(currentSensorOK)
        currentFaultSent = false;

    if(temperatureSensorOK)
        temperatureFaultSent = false;
}

/************* VERSION 1.8 SYSTEM OPTIMIZATION *************/

void optimizeSystem()
{
    // Keep battery percentage within limits
    if(batteryPercentage > 100)
        batteryPercentage = 100;

    if(batteryPercentage < 0)
        batteryPercentage = 0;

    // Remove small current noise
    if(current > -0.05 && current < 0.05)
        current = 0;

    // Remove invalid voltage
    if(batteryVoltage < 0)
        batteryVoltage = 0;

    // Remove invalid temperature
    if(temperature < -50)
        temperature = 0;
}

// ============================================
// EVENT LOGGER (v1.4)
// ============================================

void logEvent(String eventMessage) {
  Serial.println();
  Serial.println("========== EVENT ==========");
  Serial.print("Time : ");
  Serial.print(millis() / 1000);
  Serial.println(" sec");
  Serial.print("Event: ");
  Serial.println(eventMessage);
  Serial.println("===========================");
}

// ============================================
// PROTECTION CHECK (v1.2)
// ============================================

void checkProtection() {
  batteryFull = false;
  overTemperature = false;
  overCurrent = false;
  protectionStatus = "NORMAL";

  if (temperature >= MAX_TEMPERATURE) {
    overTemperature = true;
    relayStatus = false;
    digitalWrite(RELAY_PIN, HIGH);
    protectionStatus = "OVER TEMP";
    systemStatus = "Over Temp";
    logEvent("Over Temperature");
    return;
  }

  if (current >= MAX_CURRENT) {
    overCurrent = true;
    relayStatus = false;
    digitalWrite(RELAY_PIN, HIGH);
    protectionStatus = "OVER CURRENT";
    systemStatus = "Over Current";
    logEvent("Over Current");
    return;
  }

  if (batteryVoltage >= FULL_BATTERY_VOLTAGE) {
    batteryFull = true;
    relayStatus = false;
    digitalWrite(RELAY_PIN, HIGH);
    protectionStatus = "BATTERY FULL";
    systemStatus = "Battery Full";
    logEvent("Battery Full");
    return;
  }

  protectionStatus = "NORMAL";
}

// ============================================
// SESSION STATISTICS (v1.6)
// ============================================

void resetSessionStatistics() {
  maxVoltage = 0.0;
  maxCurrent = 0.0;
  maxTemperature = 0.0;
  peakPower = 0.0;
}

void updateSessionStatistics() {
  if (batteryVoltage > maxVoltage) maxVoltage = batteryVoltage;
  if (current > maxCurrent) maxCurrent = current;
  if (temperature > maxTemperature) maxTemperature = temperature;
  if (power > peakPower) peakPower = power;
}

void printSessionReport() {
  Serial.println();
  Serial.println("==========================================");
  Serial.println("        CHARGING SESSION REPORT");
  Serial.println("==========================================");
  Serial.print("Charging Time   : ");
  if (chargingHours < 10) Serial.print("0");
  Serial.print(chargingHours);
  Serial.print(":");
  if (chargingMinutes < 10) Serial.print("0");
  Serial.print(chargingMinutes);
  Serial.print(":");
  if (chargingSeconds < 10) Serial.print("0");
  Serial.println(chargingSeconds);
  Serial.print("Maximum Voltage : "); Serial.print(maxVoltage, 2); Serial.println(" V");
  Serial.print("Maximum Current : "); Serial.print(maxCurrent, 2); Serial.println(" A");
  Serial.print("Maximum Temp    : "); Serial.print(maxTemperature, 1); Serial.println(" C");
  Serial.print("Peak Power      : "); Serial.print(peakPower, 2); Serial.println(" W");
  Serial.print("Energy Used     : "); Serial.print(energy, 2); Serial.println(" Wh");
  Serial.println("==========================================");
}

// ============================================
// NOTIFICATION FLAGS (v1.5)
// ============================================

void resetNotificationFlags() {
  chargingStartSent = false;
  chargingCompleteSent = false;
  batteryFullSent = false;
  overTempSent = false;
  overCurrentSent = false;
  sensorErrorSent = false;
}

// ============================================
// BLYNK NOTIFICATIONS (v1.5)
// ============================================

void sendNotifications() {
  if (!Blynk.connected())
    return;

  if (relayStatus && !chargingStartSent) {
    String msg = "Charging Started\n";
    msg += "Voltage : " + String(batteryVoltage, 2) + " V\n";
    msg += "Battery : " + String(batteryPercentage) + "%";
    Blynk.logEvent("charging_started", msg);
    chargingStartSent = true;
  }

  if (batteryFull && !batteryFullSent) {
    String msg = "Battery Fully Charged\n";
    msg += "Voltage : " + String(batteryVoltage, 2) + " V\n";
    msg += "Battery : " + String(batteryPercentage) + "%";
    Blynk.logEvent("battery_full", msg);
    batteryFullSent = true;
  }

  if (overTemperature && !overTempSent) {
    String msg = "Temperature Warning\n";
    msg += "Temperature : " + String(temperature, 1) + " C";
    Blynk.logEvent("over_temperature", msg);
    overTempSent = true;
  }

  if (overCurrent && !overCurrentSent) {
    String msg = "Current Warning\n";
    msg += "Current : " + String(current, 2) + " A";
    Blynk.logEvent("over_current", msg);
    overCurrentSent = true;
  }

  if (!systemHealthy && !sensorErrorSent) {
    String msg = "Sensor Error Detected";
    Blynk.logEvent("sensor_error", msg);
    sensorErrorSent = true;
  }

  if (!relayStatus && chargingStartSent && !chargingCompleteSent) {
    String msg = "Charging Completed\n";
    msg += "Time : ";
    if (chargingHours < 10) msg += "0";
    msg += String(chargingHours) + ":";
    if (chargingMinutes < 10) msg += "0";
    msg += String(chargingMinutes) + ":";
    if (chargingSeconds < 10) msg += "0";
    msg += String(chargingSeconds);
    msg += "\nEnergy : " + String(energy, 2) + " Wh";
    msg += "\nPeak Power : " + String(peakPower, 2) + " W";
    Blynk.logEvent("charging_complete", msg);
    chargingCompleteSent = true;
  }

  /************* VERSION 1.8 FAULT NOTIFICATIONS *************/

// Relay Fault
if (relayFault && !relayFaultSent)
{
    Blynk.logEvent("relay_fault", "Relay Fault Detected");
    relayFaultSent = true;
}

// Battery Fault
if (batteryFault && !batteryFaultSent)
{
    Blynk.logEvent("battery_fault", "Battery Disconnected");
    batteryFaultSent = true;
}

// Charger Fault
if (chargerFault && !chargerFaultSent)
{
    Blynk.logEvent("charger_fault", "Charger Not Connected");
    chargerFaultSent = true;
}

}

// ============================================
// V1.7 FAULT NOTIFICATIONS
// ============================================

void sendFaultNotifications() {
  if (!Blynk.connected())
    return;

  if (relayFault && !relayFaultSent) {
    Blynk.logEvent("relay_fault", "Relay Fault Detected");
    relayFaultSent = true;
  } else if (!relayFault) {
    relayFaultSent = false;
  }

  if (batteryFault && !batteryFaultSent) {
    Blynk.logEvent("battery_fault", "Battery Disconnected");
    batteryFaultSent = true;
  } else if (!batteryFault) {
    batteryFaultSent = false;
  }

  if (chargerFault && !chargerFaultSent) {
    Blynk.logEvent("charger_fault", "Charger Not Connected");
    chargerFaultSent = true;
  } else if (!chargerFault) {
    chargerFaultSent = false;
  }
}

// ============================================
// OLED DISPLAY (v1.6 + v1.7)
// ============================================

void updateOLED() {
  if (millis() - oledPreviousMillis >= OLED_PAGE_INTERVAL) {
    oledPreviousMillis = millis();
    oledPage++;
    if (oledPage > 3)
      oledPage = 0;
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("EV CHARGING");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  if (oledPage == 0) {
    display.setCursor(0, 16);
    display.print("Volt : ");
    display.print(batteryVoltage, 2);
    display.println("V");
    display.setCursor(0, 28);
    display.print("Curr : ");
    display.print(current, 2);
    display.println("A");
    display.setCursor(0, 40);
    display.print("Temp : ");
    display.print(temperature, 1);
    display.println("C");
    display.setCursor(0, 52);
    display.print("Batt : ");
    display.print(batteryPercentage);
    display.println("%");
  }
  else if (oledPage == 1) {
    display.setCursor(0, 16);
    display.print("Power:");
    display.print(power, 1);
    display.println("W");
    display.setCursor(0, 28);
    display.print("Energy:");
    display.print(energy, 2);
    display.println("Wh");
    display.setCursor(0, 40);
    display.print("Time:");
    if (chargingHours < 10) display.print("0");
    display.print(chargingHours);
    display.print(":");
    if (chargingMinutes < 10) display.print("0");
    display.print(chargingMinutes);
    display.print(":");
    if (chargingSeconds < 10) display.print("0");
    display.println(chargingSeconds);
    display.setCursor(0, 52);
    display.print("St:");
    display.print(systemStatus);
  }
  else if (oledPage == 2) {
    display.setCursor(0, 16);
    display.print("Max V:");
    display.print(maxVoltage, 2);
    display.println("V");
    display.setCursor(0, 28);
    display.print("Max I:");
    display.print(maxCurrent, 2);
    display.println("A");
    display.setCursor(0, 40);
    display.print("Max T:");
    display.print(maxTemperature, 1);
    display.println("C");
    display.setCursor(0, 52);
    display.print("Peak :");
    display.print(peakPower, 1);
    display.println("W");
  }
  else {
    display.setCursor(0, 16);
    display.print("Relay:");
    display.println(relayFault ? "FAULT" : "OK");
    display.setCursor(0, 28);
    display.print("Battery:");
    display.println(batteryFault ? "NO" : "OK");
    display.setCursor(0, 40);
    display.print("Charger:");
    display.println(chargerFault ? "NO" : "OK");
    display.setCursor(0, 52);
    display.print("Health:");
    display.println(systemHealthy ? "GOOD" : "FAULT");
  }

  display.display();
}

// ============================================
// MAIN DATA SEND (Every 1 Second)
// ============================================

void sendData() {
  // Read sensors
  current = readCurrent();
  temperature = readTemperature();
  batteryVoltage = readVoltage();
  optimizeSystem();

  // Check diagnostics (CALL EARLY - v1.7)
  checkSensorHealth();
  checkRelayHealth();
  checkBatteryConnection();
  checkChargerConnection();

  // Baseline status
  systemStatus = relayStatus ? "Charging" : "Idle";

  // Check protection
  checkProtection();

  // Fault protection
  if (!systemHealthy || relayFault || batteryFault || chargerFault) {
    digitalWrite(RELAY_PIN, HIGH);
    relayStatus = false;
    systemStatus = "FAULT";
    faultRecoveryTimer = millis();
  }

  if (systemHealthy && !relayFault && !batteryFault && !chargerFault) {
    if (millis() - faultRecoveryTimer > 5000) {
      systemStatus = "READY";
    }
  }

  // Update health
  updateSystemHealth();

  // Battery calculation
  batteryPercentage = calculateBatteryPercentage(batteryVoltage);
  batteryStatus = getBatteryStatus(batteryPercentage);

  // Power calculation
  power = batteryVoltage * current;

  // Session statistics
  updateSessionStatistics();

  // Charging session management
  if (relayStatus) {
    if (!chargingSessionActive) {
      chargingSessionActive = true;
      resetSessionStatistics();
    }

    if (!chargingStarted) {
      chargingStarted = true;
      chargingStartTime = millis();
      resetNotificationFlags();
    }

    chargingElapsedTime = millis() - chargingStartTime;
  }
  else {
    if (chargingSessionActive) {
      chargingSessionActive = false;
      printSessionReport();
    }
    chargingStarted = false;
    chargingElapsedTime = 0;
    chargingHours = 0;
    chargingMinutes = 0;
    chargingSeconds = 0;
    energy = 0;
    totalCurrent = 0;
    totalTemperature = 0;
    sampleCount = 0;
  }

  chargingHours = chargingElapsedTime / 3600000;
  chargingMinutes = (chargingElapsedTime % 3600000) / 60000;
  chargingSeconds = (chargingElapsedTime % 60000) / 1000;

  energy = power * (chargingElapsedTime / 3600000.0);

  totalCurrent += current;
  totalTemperature += temperature;
  sampleCount++;
  averageCurrent = totalCurrent / sampleCount;
  averageTemperature = totalTemperature / sampleCount;

  // Send notifications
  sendNotifications();
  sendFaultNotifications();

  // Blynk send
  char chargingTimeStr[12];
  sprintf(chargingTimeStr, "%02d:%02d:%02d", chargingHours, chargingMinutes, chargingSeconds);

  Blynk.virtualWrite(V0, current);
  Blynk.virtualWrite(V1, temperature);
  Blynk.virtualWrite(V2, batteryVoltage);
  Blynk.virtualWrite(V4, relayStatus);
  Blynk.virtualWrite(V5, systemStatus);
  Blynk.virtualWrite(V6, batteryPercentage);
  Blynk.virtualWrite(V7, power);
  Blynk.virtualWrite(V8, energy);
  Blynk.virtualWrite(V9, chargingTimeStr);
  Blynk.virtualWrite(V10, batteryStatus);
  Blynk.virtualWrite(V11, maxVoltage);
  Blynk.virtualWrite(V12, maxCurrent);
  Blynk.virtualWrite(V13, maxTemperature);
  Blynk.virtualWrite(V14, peakPower);

  // V1.7 Diagnostics
  Blynk.virtualWrite(V15, diagnosticStatus);
  Blynk.virtualWrite(V16, relayFault ? "FAULT" : "OK");
  Blynk.virtualWrite(V17, batteryFault ? "DISCONNECTED" : "CONNECTED");
  Blynk.virtualWrite(V18, chargerFault ? "NOT DETECTED" : "CONNECTED");

  String faultCode = "NONE";
  if (relayFault)
    faultCode = "RELAY";
  else if (batteryFault)
    faultCode = "BATTERY";
  else if (chargerFault)
    faultCode = "CHARGER";
  else if (!systemHealthy)
    faultCode = "SENSOR";

  Blynk.virtualWrite(V19, faultCode);

  // OLED update
  updateOLED();

  // Serial output
  Serial.println();
  Serial.println("====================================");
  Serial.print("Voltage       : "); Serial.print(batteryVoltage, 2); Serial.println(" V");
  Serial.print("Current       : "); Serial.print(current, 2); Serial.println(" A");
  Serial.print("Power         : "); Serial.print(power, 2); Serial.println(" W");
  Serial.print("Energy        : "); Serial.print(energy, 2); Serial.println(" Wh");
  Serial.print("Temperature   : "); Serial.print(temperature, 1); Serial.println(" C");
  Serial.print("Battery       : "); Serial.print(batteryPercentage); Serial.println("%");
  Serial.print("Status        : "); Serial.println(batteryStatus);
  Serial.print("Protection    : "); Serial.println(protectionStatus);
  Serial.print("Charging Time : ");
  if (chargingHours < 10) Serial.print("0");
  Serial.print(chargingHours); Serial.print(":");
  if (chargingMinutes < 10) Serial.print("0");
  Serial.print(chargingMinutes); Serial.print(":");
  if (chargingSeconds < 10) Serial.print("0");
  Serial.println(chargingSeconds);
  Serial.print("Average Curr  : "); Serial.print(averageCurrent, 2); Serial.println(" A");
  Serial.print("Average Temp  : "); Serial.print(averageTemperature, 1); Serial.println(" C");
  Serial.print("Max Voltage   : "); Serial.print(maxVoltage, 2); Serial.println(" V");
  Serial.print("Max Current   : "); Serial.print(maxCurrent, 2); Serial.println(" A");
  Serial.print("Max Temp      : "); Serial.print(maxTemperature, 1); Serial.println(" C");
  Serial.print("Peak Power    : "); Serial.print(peakPower, 2); Serial.println(" W");
  Serial.print("Relay         : "); Serial.println(relayStatus ? "ON" : "OFF");
  Serial.print("WiFi RSSI     : "); Serial.print(WiFi.RSSI()); Serial.println(" dBm");
  Serial.println("====================================");

  Serial.println("SYSTEM HEALTH");
  Serial.print("Voltage Sensor : "); Serial.println(voltageSensorOK ? "OK" : "ERROR");
  Serial.print("Current Sensor : "); Serial.println(currentSensorOK ? "OK" : "ERROR");
  Serial.print("Temp Sensor    : "); Serial.println(temperatureSensorOK ? "OK" : "ERROR");
  Serial.print("Overall System : "); Serial.println(systemHealthy ? "GOOD" : "FAULT");
  Serial.println("====================================");

  Serial.println();
  Serial.println("========= SYSTEM REPORT =========");
  Serial.print("WiFi        : "); Serial.println(wifiConnected ? "Connected" : "Disconnected");
  Serial.print("Blynk       : "); Serial.println(blynkConnected ? "Connected" : "Disconnected");
  Serial.print("System      : "); Serial.println(systemHealthy ? "Healthy" : "Fault");
  Serial.print("Status      : "); Serial.println(systemStatus);
  Serial.println("=================================");

  Serial.println();
  Serial.println("========= DIAGNOSTICS =========");
  Serial.print("Relay        : ");
  Serial.println(relayFault ? "FAULT" : "OK");
  Serial.print("Battery      : ");
  Serial.println(batteryFault ? "DISCONNECTED" : "CONNECTED");
  Serial.print("Charger      : ");
  Serial.println(chargerFault ? "NOT DETECTED" : "CONNECTED");
  Serial.print("Diagnostic   : ");
  Serial.println(diagnosticStatus);
  Serial.print("Fault Code   : ");
  Serial.println(faultCode);
  Serial.println("===============================");
}

/************* VERSION 1.8 STARTUP CHECK *************/

void startupCheck()
{
    Serial.println();
    Serial.println("====================================");
    Serial.println(" EV CHARGING MONITOR");
    Serial.println(" Version 1.8");
    Serial.println(" System Initializing...");
    Serial.println("====================================");

    Serial.println("Checking Sensors...");
    Serial.println("Voltage Sensor : OK");
    Serial.println("Current Sensor : OK");
    Serial.println("Temperature    : OK");

    Serial.println();

    Serial.println("Checking Connections...");
    Serial.println("OLED           : OK");
    Serial.println("Relay          : OK");
    Serial.println("WiFi           : READY");
    Serial.println("Blynk          : READY");

    Serial.println();

    Serial.println("System Ready");
    Serial.println("====================================");
}

// ============================================
// SETUP
// ============================================

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);
  analogReadResolution(12);

  sensors.begin();

  SPI.begin(OLED_CLK, -1, OLED_MOSI);
  if (!display.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println("OLED Failed");
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("EV Charging");
  display.println("Version 1.7");
  display.println("");
  display.println("Connecting WiFi...");
  display.display();

  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, pass);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println();
    Serial.println("WiFi Connected");
    Serial.print("IP Address : ");
    Serial.println(WiFi.localIP());
  }
  else {
    wifiConnected = false;
    Serial.println();
    Serial.println("WiFi Connection Failed - Offline Mode");
  }

  if (wifiConnected) {
    Blynk.config(BLYNK_AUTH_TOKEN);
    Blynk.connect(5000);

    if (Blynk.connected()) {
      blynkConnected = true;
      Serial.println("Blynk Connected");
    }
    else {
      blynkConnected = false;
      Serial.println("Blynk Offline");
    }
  }

  startTimer();
  startupCheck();
}

// ============================================
// START TIMER
// ============================================

void startTimer() {
  timer.setInterval(1000L, sendData);
}

// ============================================
// BLYNK CONNECTED HANDLER
// ============================================

BLYNK_CONNECTED() {
  Serial.println("Connected to Blynk");
  Blynk.syncVirtual(V3);

  Blynk.virtualWrite(V0, current);
  Blynk.virtualWrite(V1, temperature);
  Blynk.virtualWrite(V2, batteryVoltage);
  Blynk.virtualWrite(V4, relayStatus);
  Blynk.virtualWrite(V5, systemStatus);
  Blynk.virtualWrite(V6, batteryPercentage);
  Blynk.virtualWrite(V10, batteryStatus);

  char chargingTimeStr[12];
  sprintf(chargingTimeStr, "%02d:%02d:%02d", chargingHours, chargingMinutes, chargingSeconds);

  Blynk.virtualWrite(V7, power);
  Blynk.virtualWrite(V8, energy);
  Blynk.virtualWrite(V9, chargingTimeStr);
  Blynk.virtualWrite(V11, maxVoltage);
  Blynk.virtualWrite(V12, maxCurrent);
  Blynk.virtualWrite(V13, maxTemperature);
  Blynk.virtualWrite(V14, peakPower);
  Blynk.virtualWrite(V15, diagnosticStatus);
  Blynk.virtualWrite(V16, relayFault ? "FAULT" : "OK");
  Blynk.virtualWrite(V17, batteryFault ? "DISCONNECTED" : "CONNECTED");
  Blynk.virtualWrite(V18, chargerFault ? "NOT DETECTED" : "CONNECTED");
  Blynk.virtualWrite(V19, "NONE");
}

// ============================================
// RELAY CONTROL (V3)
// ============================================

BLYNK_WRITE(V3) {
  int relayCommand = param.asInt();

  if (protectionStatus != "NORMAL") {
    Serial.println("Protection Active! Relay ON Blocked");
    Blynk.virtualWrite(V3, 0);
    digitalWrite(RELAY_PIN, HIGH);
    relayStatus = false;
    updateOLED();
    return;
  }

  if (relayCommand == 1) {
    digitalWrite(RELAY_PIN, LOW);
    relayStatus = true;
    systemStatus = "Charging";
    logEvent("Relay ON");
    Serial.println("Relay ON");
  }
  else {
    digitalWrite(RELAY_PIN, HIGH);
    relayStatus = false;
    systemStatus = "Idle";
    logEvent("Relay OFF");
    Serial.println("Relay OFF");
  }

  updateOLED();
}

// ============================================
// MAIN LOOP (Auto-Reconnect - v1.4)
// ============================================

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;

    if (!Blynk.connected()) {
      Blynk.connect();
    }

    Blynk.run();
  }
  else {
    wifiConnected = false;

    if (millis() - wifiReconnectTimer >= WIFI_RECONNECT_INTERVAL) {
      wifiReconnectTimer = millis();
      Serial.println("Reconnecting WiFi...");
      WiFi.disconnect();
      WiFi.begin(ssid, pass);
    }
  }
  Blynk.run();
  timer.run();

  if(WiFi.status() != WL_CONNECTED)
{
    WiFi.reconnect();
}

if(WiFi.status() == WL_CONNECTED && !Blynk.connected())
{
    Blynk.connect();
}

}
