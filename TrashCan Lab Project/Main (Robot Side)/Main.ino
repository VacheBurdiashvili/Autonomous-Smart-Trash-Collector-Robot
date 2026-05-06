#include <Servo.h>
#include <Arduino.h>

#define ECHO_PIN A0
#define TRIG_PIN A1

#define speed 100

#define LBpin 2
#define LFpin 3
#define RBpin 11
#define RFpin 12

#define RX_LEFT   7
#define RX_CENTER 8
#define RX_RIGHT  9

Servo myServo;

static const uint16_t WINDOW_MS = 60;       
static const uint16_t PRINT_MS  = 120;     
static const uint16_t MIN_TOTAL = 20; 
static const float    DOM_RATIO = 1.0;    

static const float SMOOTH = 0.6;

float sL = 0, sC = 0, sR = 0;

long duration;
float distance;

void stopCar() {

  digitalWrite(LFpin, LOW);
  digitalWrite(LBpin, LOW);
  digitalWrite(RFpin, LOW); 
  digitalWrite(RBpin, LOW);

}

void moveForward() {
  digitalWrite(LFpin, HIGH);
  digitalWrite(RFpin, HIGH);
  digitalWrite(LBpin, LOW);
  digitalWrite(RBpin, LOW);

}

void moveLeft() {
  digitalWrite(LFpin, LOW);
  digitalWrite(RFpin, HIGH);
  digitalWrite(LBpin, HIGH);
  digitalWrite(RBpin, LOW);

}

void moveBackward() {
  digitalWrite(LFpin, LOW);
  digitalWrite(RFpin, LOW);
  digitalWrite(LBpin, HIGH);
  digitalWrite(RBpin, HIGH);
}

void moveRight() {
  digitalWrite(LFpin, HIGH);
  digitalWrite(RFpin, LOW);
  digitalWrite(LBpin, LOW);
  digitalWrite(RBpin, HIGH);
}

float readAvgDistance(int samples) {
  float sum = 0;
  int valid = 0;

  for (int i = 0; i < samples; i++) {
    checkDistance();
    if (distance > 0) {
      sum += distance;
      valid++;
    }
    delay(30);
  }

  if (valid == 0) return -1;
  return sum / valid;
}


void checkDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 25000); 
  if (duration == 0) {
    distance = 400.0;
    Serial.println("Distance N/A");
    return;
  } 

  distance = duration * 0.034 / 2;

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
}

static inline void sampleConfidence(uint16_t &cL, uint16_t &cC, uint16_t &cR) {
  cL = cC = cR = 0;
  uint32_t t0 = millis();
  while ((uint32_t)(millis() - t0) < WINDOW_MS) {
    if (digitalRead(RX_LEFT)   == LOW) cL++;
    if (digitalRead(RX_CENTER) == LOW) cC++;
    if (digitalRead(RX_RIGHT)  == LOW) cR++;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  myServo.attach(10);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LFpin, OUTPUT);
  pinMode(LBpin, OUTPUT);
  pinMode(RFpin, OUTPUT);
  pinMode(RBpin, OUTPUT);

  pinMode(RX_LEFT, INPUT_PULLUP);
  pinMode(RX_CENTER, INPUT_PULLUP);
  pinMode(RX_RIGHT, INPUT_PULLUP);

  stopCar();
  Serial.println("UNO IR L/C/R confidence + direction (LOW-activity metric)");
  Serial.println("Output: L C R total DIR");

  myServo.write(128);
}

void loop() {

  checkDistance();

  if (distance < 15 && distance > 4)
  {
    stopCar();
    myServo.write(160);
    delay(500);
    float distanceL = readAvgDistance(5);
    delay(500);

    myServo.write(86);
    delay(500);
    float distanceR = readAvgDistance(5);
    delay(500);

    myServo.write(128);
    delay(500);

    // if(abs(distanceL - distanceR) < 5.0)
    // {
    //   Serial.println("Probably noise");
    // }
    if(distanceL > distanceR)
    {
      moveBackward();
      delay(500);
      stopCar();
      delay(500);
      moveLeft();
      delay(300);
      stopCar();
      delay(500);
      moveForward();
      delay(1000);
      stopCar();
      Serial.println("Go Right");
      delay(500);

    }
    else if(distanceL < distanceR)
    {
      moveBackward();
      delay(500);
      stopCar();
      delay(500);
      moveRight();
      delay(300);
      stopCar();
      delay(500);
      moveForward();
      delay(1000);
      stopCar();
      Serial.println("Go Right");
      delay(500);
    }

    Serial.print("Left distance: "); Serial.println(distanceL);
    Serial.print("Right distance: "); Serial.println(distanceR);

    return;
    
  }
  
  static uint32_t lastPrint = 0;
  uint32_t now = millis();

  uint16_t cL, cC, cR;
  sampleConfidence(cL, cC, cR);

  sL = SMOOTH * sL + (1.0f - SMOOTH) * cL;
  sC = SMOOTH * sC + (1.0f - SMOOTH) * cC;
  sR = SMOOTH * sR + (1.0f - SMOOTH) * cR;

  uint16_t total = (uint16_t)(sL + sC + sR);

  int dir = 99; 

  if (total < MIN_TOTAL) {
    dir = 99; 
  } else {

    if (sC > sL * DOM_RATIO && sC > sR * DOM_RATIO) dir = 0;
    else if (sL > sR * DOM_RATIO) dir = -1;
    else if (sR > sL * DOM_RATIO) dir = 1;
    else dir = 0; 
  }

  if (dir == 0) moveForward();
  else if (dir == -1) moveLeft();
  else if (dir == 1) moveRight();
  else stopCar();

  if (now - lastPrint >= PRINT_MS) {
    lastPrint = now;

    Serial.print("L="); Serial.print((uint16_t)sL);
    Serial.print(" C="); Serial.print((uint16_t)sC);
    Serial.print(" R="); Serial.print((uint16_t)sR);
    Serial.print(" total="); Serial.print(total);
    Serial.print(" DIR=");
    Serial.println(dir == 0 ? "CENTER" : dir == -1 ? "LEFT" : dir == 1 ? "RIGHT" : "STOP");
  }
}