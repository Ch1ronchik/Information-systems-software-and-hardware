#include <Arduino.h>

const int LDR_PIN = 34;   // вузол дільника LDR → GPIO34 (ADC)

// Два таймери
hw_timer_t* timer1 = nullptr;
hw_timer_t* timer2 = nullptr;

// Прапорці від таймерів (volatile, бо змінюються в ISR)
volatile bool tick1 = false;
volatile bool tick2 = false;

// Легка ISR: тільки виставляємо прапорець
void IRAM_ATTR onTimer1() { tick1 = true; }
void IRAM_ATTR onTimer2() { tick2 = true; }

void setup() {
  Serial.begin(115200);
  pinMode(LDR_PIN, INPUT);

  // ===== Таймер 1: 1 Гц (виберемо базову частоту 1 МГц, тобто 1 tick = 1 мкс)
  // 1 МГц = 1 000 000 Гц
  timer1 = timerBegin(1000000);                 // новий API: тільки частота
  timerAttachInterrupt(timer1, &onTimer1);      // без третього аргументу
  // Спрацювання кожні 1 000 000 тікiв = 1 секунда, автоперезапуск = true
  timerAlarm(timer1, 1000000, true, 0);
  timerStart(timer1);

  // ===== Таймер 2: 1 МГц база, але інтервал 5 секунд → 5 000 000 тікiв
  timer2 = timerBegin(1000000);
  timerAttachInterrupt(timer2, &onTimer2);
  timerAlarm(timer2, 5000000, true, 0);
  timerStart(timer2);

  Serial.println("Timers started (1s and 3s). Reading LDR in loop() when ticks arrive.");
}

void loop() {
  // Читаємо значення тільки коли прийшов “тік” від відповідного таймера
  if (tick1) {
    tick1 = false;
    int v1 = analogRead(LDR_PIN);   // 0..4095
    Serial.print("T1 (1s)  LDR = ");
    Serial.println(v1);
  }

  if (tick2) {
    tick2 = false;
    int v2 = analogRead(LDR_PIN);
    Serial.print("T2 (5s)  LDR = ");
    Serial.println(v2);
  }

  // Невелика пауза, щоб не “забивати” порт зайвим друком
  delay(5);
}