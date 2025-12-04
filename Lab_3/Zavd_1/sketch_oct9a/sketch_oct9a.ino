// === Піни ===
const int BTN1 = 26;     // кнопка зчитування освітленості
const int BTN2 = 27;     // кнопка лічильника
const int LED  = 25;     // LED (через 220–330 Ом до GND)
const int LDR  = 34;     // аналоговий вхід (LDR через дільник)

// === Змінні для переривань ===
volatile bool btn1Pressed = false;
volatile bool btn2Pressed = false;
volatile unsigned long lastBtn1Ms = 0;
volatile unsigned long lastBtn2Ms = 0;
volatile uint32_t pressCount = 0;

const unsigned long DEBOUNCE_MS = 50;

void IRAM_ATTR isrBtn1() {
  unsigned long now = millis();
  if (now - lastBtn1Ms > DEBOUNCE_MS) {
    btn1Pressed = true;
    lastBtn1Ms = now;
  }
}

void IRAM_ATTR isrBtn2() {
  unsigned long now = millis();
  if (now - lastBtn2Ms > DEBOUNCE_MS) {
    btn2Pressed = true;
    pressCount++;
    lastBtn2Ms = now;
  }
}

void setup() {
  Serial.begin(115200);

  // кнопки
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);

  // LED
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW); // вимкнено на старті

  // переривання
  attachInterrupt(digitalPinToInterrupt(BTN1), isrBtn1, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN2), isrBtn2, FALLING);

  Serial.println("System ready. Press BTN1 or BTN2.");
}

void loop() {
  // --- BTN1: зчитування LDR ---
  if (btn1Pressed) {
    btn1Pressed = false;

    int lightValue = analogRead(LDR); // 0..4095
    Serial.print("LDR value: ");
    Serial.println(lightValue);

    // Перетворення LDR -> яскравість (0..255)
    int ledBrightness = map(lightValue, 0, 4095, 0, 255);

    // Засвітити LED відповідно до освітленості
    analogWrite(LED, ledBrightness);

    Serial.print("LED brightness: ");
    Serial.println(ledBrightness);
  }

  // --- BTN2: будь-яке натискання ---
  if (btn2Pressed) {
    btn2Pressed = false;

    Serial.print("Press count: ");
    Serial.println(pressCount);

    // Кожне натискання — коротке спалахування
    digitalWrite(LED, HIGH);
    delay(150);
    digitalWrite(LED, LOW);
  }

  delay(10);
}