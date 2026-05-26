#include <Arduino.h>
#include <ESP32Servo.h>

// Pick a free GPIO for direct test (avoid 21/22 when PCA is connected to I2C).
static constexpr int SERVO_PIN = 13;

Servo testServo;

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nESP32Servo diagnostic start");

  testServo.setPeriodHertz(50);
  testServo.attach(SERVO_PIN, 500, 2400);
  Serial.print("Servo attached on GPIO ");
  Serial.println(SERVO_PIN);
}

void loop() {
  static uint32_t lastMs = 0;
  static int angle = 0;
  static int step = 5;

  if (millis() - lastMs < 120) return;
  lastMs = millis();

  testServo.write(angle);
  Serial.print("Angle=");
  Serial.println(angle);

  angle += step;
  if (angle >= 180) {
    angle = 180;
    step = -step;
  } else if (angle <= 0) {
    angle = 0;
    step = -step;
  }
}
