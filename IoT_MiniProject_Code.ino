/***************************************************
 Smart Energy Meter — FINAL + BLYNK VERSION
****************************************************/

#define BLYNK_TEMPLATE_ID "TMPL33hQthL9e"
#define BLYNK_TEMPLATE_NAME "Smart Energy Meter"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EmonLib.h>

/* ===== BLYNK CREDENTIALS ===== */
char auth[] = "KdPuO_l4UdsFxkiwA0KlNkngvJZKnLKq";
char ssid[] = "phone123";
char pass[] = "12345678";

/* ===== LCD & SENSOR ===== */
LiquidCrystal_I2C lcd(0x27, 16, 2);
EnergyMonitor emon;

/* ===== CALIBRATION ===== */
#define vCalibration 130.0
#define currCalibration 2.5

#define FIXED_VOLTAGE 230.0
#define UNIT_RATE 8.0

float voltage = 0;
float current = 0;
float realPower = 0;
float energy_kWh = 0;

unsigned long lastMillis = 0;
unsigned long lastLCDSwitch = 0;

int screen = 0;

void setup()
{
  Serial.begin(115200);

  /* ===== WIFI + BLYNK ===== */
  Blynk.begin(auth, ssid, pass);

  /* ===== I2C ===== */
  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Smart Meter");
  delay(2000);
  lcd.clear();

  /* ===== SENSOR ===== */
  emon.voltage(35, vCalibration, 1.7);
  emon.current(34, currCalibration);

  lastMillis = millis();
}

void loop()
{
  Blynk.run();

  /* ===== READ SENSOR ===== */
  emon.calcVI(20, 2000);

  voltage = emon.Vrms;
  current = emon.Irms;

  if (current < 0.02)
    current = 0;

  /* ===== POWER ===== */
  realPower = FIXED_VOLTAGE * current;

  /* ===== ENERGY ===== */
  unsigned long now = millis();

  if (realPower > 1)
  {
    float delta = realPower * (now - lastMillis) / 3600000000.0;
    energy_kWh += delta;
  }

  lastMillis = now;

  /* ===== SEND TO BLYNK ===== */
  Blynk.virtualWrite(V0, voltage);
  Blynk.virtualWrite(V1, current);
  Blynk.virtualWrite(V2, realPower);
  Blynk.virtualWrite(V3, energy_kWh);

  /* ===== SERIAL ===== */
  Serial.print("V: ");
  Serial.print(voltage);
  Serial.print(" | I: ");
  Serial.print(current);
  Serial.print(" | P: ");
  Serial.print(realPower);
  Serial.print(" | E: ");
  Serial.println(energy_kWh);

  /* ===== LCD SWITCH ===== */
  if (millis() - lastLCDSwitch > 3000)
  {
    screen = (screen + 1) % 2;
    lastLCDSwitch = millis();
    lcd.clear();
  }

  /* ===== LCD DISPLAY ===== */
  if (screen == 0)
  {
    lcd.setCursor(0, 0);
    lcd.print("V:");
    lcd.print(voltage, 0);

    lcd.setCursor(9, 0);
    lcd.print("I:");
    lcd.print(current, 2);

    lcd.setCursor(0, 1);
    lcd.print("P:");
    lcd.print(realPower, 0);
    lcd.print("W");
  }
  else
  {
    lcd.setCursor(0, 0);
    lcd.print("E:");
    lcd.print(energy_kWh, 3);
    lcd.print("kWh");

    lcd.setCursor(0, 1);
    lcd.print("Rs:");
    lcd.print(energy_kWh * UNIT_RATE, 2);
  }

  delay(1000);
}