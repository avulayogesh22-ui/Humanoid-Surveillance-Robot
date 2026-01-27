#include <Servo.h>

#define TRIG_PIN 12
#define ECHO_PIN 10

#define HAND_SERVO_PIN 6       // Hand servo
#define SHOULDER_SERVO_PIN 9   // Shoulder servo
#define EXTRA_SERVO_PIN 5      // 🔹 NEW third servo

Servo handServo;
Servo shoulderServo;
Servo extraServo;             // 🔹 new servo object

long duration;
int distance;
bool triggered = false;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  handServo.attach(HAND_SERVO_PIN);
  shoulderServo.attach(SHOULDER_SERVO_PIN);
  extraServo.attach(EXTRA_SERVO_PIN);   // 🔹 attach third servo

  // 1️⃣ Initial positions (UNCHANGED behavior)
  handServo.write(90);
  shoulderServo.write(60);
  extraServo.write(90);   // 🔹 initial position for third servo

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

    // 3️⃣ Shoulder moves first (UNCHANGED)
    shoulderServo.write(180);
    delay(1500);

    // 4️⃣ Hand + Extra servo action (same timing)
    handServo.write(180);
    extraServo.write(0);
    delay(1000);

    handServo.write(160);
    extraServo.write(180);
    delay(800);

    handServo.write(170);
    delay(800);

    handServo.write(180);
    extraServo.write(90);
    delay(1500);
  }

  // 5️⃣ Reset when object moves away
  if (distance >= 20) {
    triggered = false;

    // Return to initial positions (UNCHANGED)
    handServo.write(90);
    extraServo.write(90);     // 🔹 third servo reset
    delay(500);
    shoulderServo.write(60);
  }

  delay(150);
}
