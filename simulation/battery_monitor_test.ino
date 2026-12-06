In the this section we have battery monitoring, temperature, if goes more than 70 automatically it will turn off in charging mode…..

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>
int voltageADC = analogRead(34);
int currentADC = analogRead(32);

float currentAmp = (currentADC * 50.0) / 4095.0;
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define ONE_WIRE_BUS 4
#define VOLTAGE_PIN 35
#define RELAY_PIN 25
#define BUZZER_PIN 26

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

void setup() {

  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(21, 22);

  sensors.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (true);
  }

  display.clearDisplay();
  display.display();
}

void loop() {

  // Temperature
  sensors.requestTemperatures();
  float temp = sensors.getTempCByIndex(0);

  // Voltage
  int adcValue = analogRead(VOLTAGE_PIN);

  float voltage = (adcValue * 3.3) / 4095.0;

  int batteryPercent = map(adcValue, 0, 4095, 0, 100);

  // Buzzer ON at 90%
  if (batteryPercent >= 90) {
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }
 

  // Relay OFF at 95%
  String status;

if(temp > 70)
{
    status = "OVER TEMP";
    digitalWrite(RELAY_PIN, LOW);
    digitalWrite(BUZZER_PIN, HIGH);
}
else
{
    if (batteryPercent >= 95)
    {
        status = "FULL";
        digitalWrite(RELAY_PIN, LOW);
        digitalWrite(BUZZER_PIN, HIGH);
    }
    else if (batteryPercent >= 90)
    {
        status = "ALERT";
        digitalWrite(RELAY_PIN, HIGH);
        digitalWrite(BUZZER_PIN, HIGH);
    }
    else if (batteryPercent >= 20)
    {
        status = "CHARGING";
        digitalWrite(RELAY_PIN, HIGH);
        digitalWrite(BUZZER_PIN, LOW);
    }
    else
    {
        status = "LOW";
        digitalWrite(RELAY_PIN, HIGH);
        digitalWrite(BUZZER_PIN, LOW);
    }
}
  // Serial Monitor
  Serial.print("Voltage: ");
  Serial.print(voltage, 2);
  Serial.print(" V  ");

  Serial.print("Battery: ");
  Serial.print(batteryPercent);
  Serial.print("%  ");

  Serial.print("Temp: ");
  Serial.print(temp);
  Serial.print(" C  ");

  Serial.print("Status: ");
  Serial.println(status);

  // OLED
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("Battery Monitor");

  display.setCursor(0, 12);
  display.print("Voltage: ");
  display.print(voltage, 2);
  display.println(" V");

  display.setCursor(0, 24);
  display.print("Battery: ");
  display.print(batteryPercent);
  display.println("%");

  display.setCursor(0, 36);
  display.print("Temp: ");
  display.print(temp, 1);
  display.println(" C");

  display.setCursor(0, 48);
  display.print("Status: ");
  display.println(status);

  display.display();

  delay(1000);
}
