#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>

Adafruit_BMP280 bmp;

// --- Піни ---
const int LED1 = 25;   // LED після читання BMP280
const int LED2 = 26;   // LED, що горить після відпускання кнопки
const int BUTTON = 27; // кнопка

// --- Таймер ---
hw_timer_t* timer1 = nullptr;
volatile bool readSensorFlag = false;

// --- Для кнопки ---
volatile bool btnPressed = false;
volatile unsigned long pressStart = 0;
volatile unsigned long pressDuration = 0;
const unsigned long DEBOUNCE_MS = 50;

// --- Обробник таймера ---
void IRAM_ATTR onTimer() {
  readSensorFlag = true;
}

// --- Обробник кнопки ---
void IRAM_ATTR onButtonChange() {
  static unsigned long lastChange = 0;
  unsigned long now = millis();
  if (now - lastChange < DEBOUNCE_MS) return; // антидребезг
  lastChange = now;

  int state = digitalRead(BUTTON);
  if (state == LOW) {
    btnPressed = true;
    pressStart = millis();
  } else {
    if (btnPressed) {
      btnPressed = false;
      pressDuration = millis() - pressStart;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  
  // --- LED-и ---
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);

  // --- Кнопка ---
  pinMode(BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON), onButtonChange, CHANGE);

  // --- Барометр ---
  if (!bmp.begin(0x76)) {
    Serial.println("BMP280 not found!");
    while (1);
  }

  // --- Таймер (1 раз на 2 секунди) ---
  timer1 = timerBegin(1000000);      // 1 MHz база
  timerAttachInterrupt(timer1, &onTimer);
  timerAlarm(timer1, 2000000, true, 0); // кожні 2 000 000 мкс = 2 секунди
  timerStart(timer1);

  Serial.println("System ready: Timer + Button interrupt active.");
}

void loop() {
  // --- Таймер: читання BMP280 ---
  if (readSensorFlag) {
    readSensorFlag = false;

    float temp = bmp.readTemperature();
    float press = bmp.readPressure() / 100.0F;

    Serial.print("[Timer] Temperature: ");
    Serial.print(temp);
    Serial.print(" *C | Pressure: ");
    Serial.print(press);
    Serial.println(" hPa");

    // мигнути LED1
    digitalWrite(LED1, HIGH);
    delay(100);
    digitalWrite(LED1, LOW);
  }

  // --- Кнопка: після відпускання ---
  if (pressDuration > 0) {
    Serial.print("[Button] Held for: ");
    Serial.print(pressDuration);
    Serial.println(" ms");

    // світити LED2 стільки ж мілісекунд
    digitalWrite(LED2, HIGH);
    delay(pressDuration);
    digitalWrite(LED2, LOW);

    pressDuration = 0; // скинути після виконання
  }

  delay(10);
}
