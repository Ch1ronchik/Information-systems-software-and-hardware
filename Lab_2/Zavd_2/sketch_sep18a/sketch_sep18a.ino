#include <Wire.h>
#include <Adafruit_BMP280.h>

Adafruit_BMP280 bmp; // створюємо об’єкт сенсора

void setup() {
  Serial.begin(115200);
  if (!bmp.begin(0x76)) {  // або 0x77, залежно від підключення SDO
    Serial.println("Could not find a valid BMP280 sensor, check wiring!");
    while (1);
  }
}

void loop() {
  Serial.print("Temperature = ");
  Serial.print(bmp.readTemperature());
  Serial.println(" *C");

  Serial.print("Pressure = ");
  Serial.print(bmp.readPressure() / 100.0F); // hPa
  Serial.println(" hPa");

  Serial.println("----------------");
  delay(2000);
}