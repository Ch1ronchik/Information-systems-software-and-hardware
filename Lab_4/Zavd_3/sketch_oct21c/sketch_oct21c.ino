#include <OneWire.h>
#include <DallasTemperature.h>

// ==== Конфігурація ====
#define ONE_WIRE_BUS 4     // DQ сенсора підключено до GPIO4
const int N = 100;         // Кількість вимірювань
const unsigned long INTERVAL = 1000; // 1 секунда

// ==== Ініціалізація сенсора ====
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// ==== Структура фільтра Кальмана ====
struct KalmanFilter {
  float Q;  // дисперсія процесу (наскільки швидко змінюється сигнал)
  float R;  // дисперсія вимірювання (наскільки шумний сенсор)
  float X;  // поточне оцінене значення
  float P;  // помилка оцінки
  float K;  // коефіцієнт Кальмана

  KalmanFilter(float q, float r, float initial) {
    Q = q;
    R = r;
    X = initial;
    P = 1;
    K = 0;
  }

  float update(float measurement) {
    // 1️⃣ Передбачення
    P = P + Q;
    // 2️⃣ Оновлення
    K = P / (P + R);
    X = X + K * (measurement - X);
    P = (1 - K) * P;
    return X;
  }
};

// ==== Об'єкти для даних ====
float rawVals[N];
float filteredVals[N];
KalmanFilter kf(0.125, 32, 25.0); // Q, R, початкове значення (можна підібрати)

// ==== Налаштування ====
void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println(F("=== ESP32 + DS18B20 + Kalman Filter ==="));
  Serial.println(F("DQ → GPIO4, 4.7kΩ між DQ і 3.3V"));

  sensors.begin();
}

// ==== Основна логіка ====
void loop() {
  Serial.println("\n--- Збір даних із сенсора ---");

  for (int i = 0; i < N; i++) {
    sensors.requestTemperatures();
    float t = sensors.getTempCByIndex(0);
    rawVals[i] = t;

    float filtered = kf.update(t);
    filteredVals[i] = filtered;

    Serial.printf("№%03d | Raw: %.2f °C | Kalman: %.2f °C\n", i + 1, t, filtered);
    delay(INTERVAL);
  }

  Serial.println("\n✅ Збір завершено!");
  Serial.println("Порівняй 'Raw' і 'Kalman' у моніторі — другий буде плавніший.");
  while (true) delay(1000); // кінець
}