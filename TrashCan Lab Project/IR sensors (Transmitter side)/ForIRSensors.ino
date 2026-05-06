#include <Arduino.h>

// ===== PIN CONFIG =====
static const uint8_t IR_LEFT   = 8;
static const uint8_t IR_CENTER = 9;
static const uint8_t IR_RIGHT  = 10;

// ===== TIMING =====
static const uint32_t WINDOW_MS = 100;   // measurement window
static const uint32_t PRINT_MS  = 200;   // serial update rate

uint32_t lastPrint = 0;

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(IR_LEFT,   INPUT);
  pinMode(IR_CENTER, INPUT);
  pinMode(IR_RIGHT,  INPUT);

  Serial.println("IR RECEIVER CONFIDENCE MODE");
  Serial.println("Format: L  C  R  (0–100)");
}

void loop() {
  static uint32_t windowStart = millis();
  static uint32_t lowL = 0;
  static uint32_t lowC = 0;
  static uint32_t lowR = 0;+=

  // Sample pins (1 ms resolution)
  if (digitalRead(IR_LEFT)   == LOW) lowL++;
  if (digitalRead(IR_CENTER) == LOW) lowC++;
  if (digitalRead(IR_RIGHT)  == LOW) lowR++;

  // End of measurement window
  if (millis() - windowStart >= WINDOW_MS) {

    uint32_t confL = lowL;
    uint32_t confC = lowC;
    uint32_t confR = lowR;

    // Reset window
    lowL = 0;
    lowC = 0;
    lowR = 0;
    windowStart = millis();

    // Print periodically
    if (millis() - lastPrint >= PRINT_MS) {
      lastPrint = millis();

      Serial.print("L=");
      Serial.print(confL);
      Serial.print("  C=");
      Serial.print(confC);
      Serial.print("  R=");
      Serial.println(confR);
    }
  }

  delay(1);  // 1 ms sampling step
}
