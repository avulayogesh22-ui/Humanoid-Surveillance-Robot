#include <Servo.h>

#define TRIG_PIN 3
#define ECHO_PIN 2

#define HAND_SERVO_PIN 4     // Hand servo
#define SHOULDER_SERVO_PIN 5// Shoulder servo

Servo handServo;
Servo shoulderServo;

long duration;
int distance;
bool triggered = false;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  handServo.attach(HAND_SERVO_PIN);
  shoulderServo.attach(SHOULDER_SERVO_PIN);

  // 1️⃣ Initial positions
  handServo.write(90);        // Hand at 0°
  shoulderServo.write(85);   // Shoulder at 20°

  Serial.begin(9600);
}

void loop() {

  // Ultrasonic trigger
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 30000);
  distance = duration * 0.034 / 2;

  Serial.print("Distance: ");
  Serial.println(distance);

  // 2️⃣ Object detected (<15 cm)
  if (distance > 0 && distance < 15 && !triggered) {
    triggered = true;

    // 3️⃣ Shoulder moves first (20° → 180°)
    shoulderServo.write(0);
    delay(1500);

    // 4️⃣ Hand servo action
    handServo.write(0);
    delay(1000);

    
  }

  // 5️⃣ Reset when object moves away
  if (distance >= 20) {
    triggered = false;

    // Return to initial positions
    handServo.write(90);
    delay(500);
    shoulderServo.write(85);
  }

  delay(150);
}