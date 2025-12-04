#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_BMP280.h>

// ---------- Піни ----------
#define ONE_WIRE_BUS 4      // DS18B20 data на GPIO4
#define LDR_PIN      34     // LDR дільник на ADC GPIO34
// BMP280 I2C: SDA=21, SCL=22 (апаратні за замовчуванням ESP32)

// ---------- 1-Wire / DS18B20 ----------
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature ds18b20(&oneWire);

// ---------- BMP280 ----------
Adafruit_BMP280 bmp;  // I2C
// Якщо твій модуль на адресі 0x77, заміни 0x76 на 0x77 у setup()

void setup()
{
  Serial.begin(115200);
  delay(200);

  // --- DS18B20 ---
  ds18b20.begin();

  // --- BMP280 (I2C) ---
  Wire.begin(21, 22);
  bool ok = bmp.begin(0x76); // або 0x77, якщо SDO=VCC
  if (!ok)
  {
    Serial.println("BMP280 not found (check wiring/address). Trying 0x77...");
    if (!bmp.begin(0x77))
    {
      Serial.println("BMP280 not found on 0x76/0x77. Check wiring!");
      while (1) delay(10);
    }
  }

  // (Не обов'язково) налаштування фільтрів/оверсемплінгу BMP280
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,   // Temp oversampling
                  Adafruit_BMP280::SAMPLING_X16,  // Pressure oversampling
                  Adafruit_BMP280::FILTER_X16,    // IIR
                  Adafruit_BMP280::STANDBY_MS_125);

  // ADC налаштовувати не потрібно; GPIO34 — лише вхід (ок)
  Serial.println("Init OK: DS18B20 + BMP280 + LDR");
}

void loop()
{
  // ----- DS18B20 -----
  ds18b20.requestTemperatures();
  float t_ds = ds18b20.getTempCByIndex(0); // перший сенсор на шині

  // ----- BMP280 -----
  float t_bmp = bmp.readTemperature();         // °C
  float p_bmp = bmp.readPressure() / 100.0f;   // hPa

  // ----- LDR (ADC) -----
  // ESP32 ADC ~ 0..4095 на 0..3.3V (похибка нелінійності можлива)
  int adc = analogRead(LDR_PIN);

  // Вивід
  Serial.println("=== Readings ===");
  Serial.print("DS18B20 Temp: "); Serial.print(t_ds);  Serial.println(" °C");
  Serial.print("BMP280 Temp:  "); Serial.print(t_bmp);  Serial.println(" °C");
  Serial.print("BMP280 Press: "); Serial.print(p_bmp);  Serial.println(" hPa");
  Serial.print("LDR ADC:      "); Serial.println(adc);
  Serial.println("----------------");
  delay(1500);
}