#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "ENERGY METER"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define VOLTAGE_PIN 35
#define CURRENT_PIN 34

float voltageScale = 220.0 / 1500.0;
float currentScale = 0.1818 / 1000.0;

unsigned long lastSend = 0;

float readRMS(int pin) {
  const int samples = 200;

  double sum = 0, sumSq = 0;

  for (int i = 0; i < samples; i++) {
    int adc = analogRead(pin);
    sum += adc;
    sumSq += (double)adc * adc;
    delayMicroseconds(200);
  }

  float mean = sum / samples;
  float variance = (sumSq / samples) - (mean * mean);

  if (variance < 0) variance = 0;

  return sqrt(variance);
}

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Starting...");

  WiFi.begin(ssid, pass);
}

void loop() {
  float v_adc = readRMS(VOLTAGE_PIN);
  float i_adc = readRMS(CURRENT_PIN);

  float voltage = v_adc * voltageScale;
  float current = i_adc * currentScale;
  float power = voltage * current;

  lcd.setCursor(0, 0);
  lcd.print("V:");
  lcd.print(voltage, 1);
  lcd.print(" I:");
  lcd.print(current, 3);
  lcd.print("   ");

  lcd.setCursor(0, 1);
  lcd.print("P:");
  lcd.print(power, 1);
  lcd.print("W     ");

  Serial.print("V: "); Serial.print(voltage);
  Serial.print(" I: "); Serial.print(current);
  Serial.print(" P: "); Serial.println(power);

  if (WiFi.status() == WL_CONNECTED) {
    if (!Blynk.connected()) {
      Blynk.config(BLYNK_AUTH_TOKEN);
      Blynk.connect(1000);
    }

    if (Blynk.connected()) {
      Blynk.run();

      if (millis() - lastSend > 1000) {
        lastSend = millis();

        Blynk.virtualWrite(V0, voltage);
        Blynk.virtualWrite(V1, current);
        Blynk.virtualWrite(V2, power);
      }
    }
  }

  delay(500);
}
