#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "FS.h"
#include "SPIFFS.h"
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

// ===== ПІНИ =====
#define ONE_WIRE_BUS 4     // DS18B20 DQ
#define LDR_PIN 34         // LDR дільник напруги
#define SDA_PIN 21         // I2C SDA для BMP280
#define SCL_PIN 22         // I2C SCL для BMP280

// ===== СЕНСОРИ =====
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature ds18b20(&oneWire);
Adafruit_BMP280 bmp;

// ===== ЗМІННІ ДЛЯ ДАНИХ =====
float tempDS   = 0.0;
float tempBMP  = 0.0;
float pressure = 0.0;
int   lightVal = 0;

// ===== ТАЙМЕР =====
unsigned long lastTime = 0;
const unsigned long interval = 5000; // 5 сек

// ===== SPIFFS =====
void initSPIFFS() {
  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS mount failed!");
    while (1);
  }
  Serial.println("SPIFFS mounted successfully.");
}

void writeToFile(const String &line) {
  File f = SPIFFS.open("/bledata.txt", FILE_APPEND);
  if (!f) {
    Serial.println("Failed to open file for writing");
    return;
  }
  f.println(line);
  f.close();
}

// ===== BLE =====
BLEServer        *pServer;
BLEService       *pService;
BLECharacteristic *tempDSChar;
BLECharacteristic *tempBMPChar;
BLECharacteristic *pressChar;
BLECharacteristic *lightChar;

// UUID сервісу та характеристик
#define SERVICE_UUID      "12345678-0000-1000-8000-00805f9b34fb"
#define TEMP_DS_UUID      "12345678-0001-1000-8000-00805f9b34fb"
#define TEMP_BMP_UUID     "12345678-0002-1000-8000-00805f9b34fb"
#define PRESS_UUID        "12345678-0003-1000-8000-00805f9b34fb"
#define LIGHT_UUID        "12345678-0004-1000-8000-00805f9b34fb"

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\nESP32 BLE + Sensors");

  // Сенсори
  ds18b20.begin();
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found!");
    while (1);
  }

  initSPIFFS();

  // Створюємо/очищуємо файл
  File f = SPIFFS.open("/bledata.txt", FILE_WRITE);
  f.println("=== BLE SENSOR LOG START ===");
  f.close();

  // ===== ІНІЦІАЛІЗАЦІЯ BLE =====
  BLEDevice::init("ESP32_BLE_Client");
  pServer  = BLEDevice::createServer();
  pService = pServer->createService(SERVICE_UUID);

  tempDSChar  = pService->createCharacteristic(
                  TEMP_DS_UUID,
                  BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  tempBMPChar = pService->createCharacteristic(
                  TEMP_BMP_UUID,
                  BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  pressChar   = pService->createCharacteristic(
                  PRESS_UUID,
                  BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  lightChar   = pService->createCharacteristic(
                  LIGHT_UUID,
                  BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);

  pService->start();

  BLEAdvertising *pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(SERVICE_UUID);
  BLEDevice::startAdvertising();

  Serial.println("BLE ready. Open nRF Connect and find ESP32_BLE_Client.");
}

// ===== LOOP =====
void loop() {
  unsigned long now = millis();

  if (now - lastTime >= interval) {
    lastTime = now;

    // --- 1. Зчитуємо сенсори ---
    ds18b20.requestTemperatures();
    tempDS   = ds18b20.getTempCByIndex(0);
    tempBMP  = bmp.readTemperature();
    pressure = bmp.readPressure() / 100.0F;
    lightVal = analogRead(LDR_PIN);

    // --- 2. Формуємо рядок для логування у файл (SPIFFS) ---
    String logLine = "t=" + String(now) +
                     "ms; DS=" + String(tempDS, 2) +
                     "C; BMP=" + String(tempBMP, 2) +
                     "C; P=" + String(pressure, 2) +
                     "hPa; L=" + String(lightVal);

    Serial.println(logLine);
    writeToFile(logLine);

    // --- 3. Формуємо текст для BLE характеристик (щоб було читабельно в nRF Connect) ---
    String tempDS_str  = "TEMP_DS: "  + String(tempDS, 2)  + " C";
    String tempBMP_str = "TEMP_BMP: " + String(tempBMP, 2) + " C";
    String press_str   = "PRESS: "    + String(pressure, 2) + " hPa";
    String light_str   = "LIGHT: "    + String(lightVal);

    tempDSChar->setValue(tempDS_str.c_str());
    tempDSChar->notify();

    tempBMPChar->setValue(tempBMP_str.c_str());
    tempBMPChar->notify();

    pressChar->setValue(press_str.c_str());
    pressChar->notify();

    lightChar->setValue(light_str.c_str());
    lightChar->notify();
  }
}