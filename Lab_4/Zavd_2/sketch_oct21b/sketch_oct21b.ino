#include <OneWire.h>
#include <DallasTemperature.h>

// === Конфігурація ===
#define ONE_WIRE_BUS 4     // GPIO4 – пін даних (DQ) DS18B20
const int N = 100;         // кількість вимірювань
const int K = 7;           // розмір вікна медіанного фільтра (непарне число)
const unsigned long INTERVAL = 1000; // інтервал 1 сек

// === Ініціалізація бібліотек ===
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// === Масиви для зберігання даних ===
float rawVals[N];
float filteredVals[N];

// --------------------------------------------------
// Сортування методом вставки (для маленьких масивів)
void insertionSort(float arr[], int len) {
  for (int i = 1; i < len; i++) {
    float key = arr[i];
    int j = i - 1;
    while (j >= 0 && arr[j] > key) {
      arr[j + 1] = arr[j];
      j--;
    }
    arr[j + 1] = key;
  }
}

// Обчислення медіани
float medianOf(float window[], int len) {
  insertionSort(window, len);
  if (len % 2 == 1) return window[len / 2];
  else return (window[len / 2 - 1] + window[len / 2]) / 2.0;
}

// Медіанний фільтр (ковзне вікно)
void medianFilter(float src[], int n, int k, float dst[]) {
  if (k % 2 == 0) k--; // гарантуємо непарність
  int half = k / 2;

  for (int i = 0; i < n; i++) {
    int left = i - half;
    int right = i + half;
    if (left < 0) left = 0;
    if (right >= n) right = n - 1;

    int len = right - left + 1;
    float temp[25];
    for (int j = 0; j < len; j++) temp[j] = src[left + j];

    dst[i] = medianOf(temp, len);
  }
}

// --------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println(F("=== ESP32: Median Filter with DS18B20 ==="));

  sensors.begin();
}

void loop() {
  // 1️⃣ Збір 100 значень температури
  Serial.println("Збір даних із сенсора...");
  for (int i = 0; i < N; i++) {
    sensors.requestTemperatures();
    float tempC = sensors.getTempCByIndex(0);
    rawVals[i] = tempC;
    Serial.printf("Raw[%d] = %.3f °C\n", i, tempC);
    delay(INTERVAL);
  }

  Serial.println("\n=== Обробка медіанним фільтром... ===");

  // 2️⃣ Застосування медіанного фільтра
  medianFilter(rawVals, N, K, filteredVals);

  // 3️⃣ Виведення результатів
  Serial.println("Idx\tRaw(C)\tFiltered(C)");
  for (int i = 0; i < N; i++) {
    Serial.printf("%d\t%.3f\t%.3f\n", i, rawVals[i], filteredVals[i]);
  }

  Serial.println("\n✅ Обробку завершено! Дані стабілізовано.");
  
  while (true) delay(1000); // зупиняємо виконання після збору
}