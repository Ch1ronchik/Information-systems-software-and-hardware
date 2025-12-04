#include <SPI.h>
#include <Adafruit_BMP280.h>

// Призначення пінів (SPI)
#define BMP_SCK   18   // SCK
#define BMP_MISO  19   // SDO → MISO
#define BMP_MOSI  23   // SDI → MOSI
#define BMP_CS    5    // CSB → GPIO5 (можна будь-який вільний)

Adafruit_BMP280 bmp(BMP_CS, BMP_MOSI, BMP_MISO, BMP_SCK);

void setup() {
  Serial.begin(115200);
  Serial.println("BMP280 test over SPI");

  if (!bmp.begin()) {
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

  Serial.println("--------------------");
  delay(2000);
}