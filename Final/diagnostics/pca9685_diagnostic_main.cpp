#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

static constexpr uint8_t I2C_SDA = 21;
static constexpr uint8_t I2C_SCL = 22;
static constexpr uint8_t PCA_ADDR = 0x40;
static constexpr uint8_t SERVO_CH = 0;

static Adafruit_PWMServoDriver pwm(PCA_ADDR);

static uint16_t angleToTicks(int angleDeg) {
  angleDeg = constrain(angleDeg, 0, 180);
  const uint16_t minUs = 500;
  const uint16_t maxUs = 2400;
  const uint16_t us = map(angleDeg, 0, 180, minUs, maxUs);
  return (uint16_t)((uint32_t)us * 4096UL / 20000UL); // 50 Hz period = 20 ms
}

static void writeServo(uint8_t ch, int angleDeg) {
  uint16_t ticks = angleToTicks(angleDeg);
  pwm.setPWM(ch, 0, ticks);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nPCA9685 diagnostic start");

  Wire.begin(I2C_SDA, I2C_SCL);
  Serial.println("I2C scan:");
  bool foundAny = false;
  for (uint8_t addr = 1; addr < 127; ++addr) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      foundAny = true;
      Serial.print("  Found 0x");
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
    }
  }
  if (!foundAny) {
    Serial.println("  No I2C devices found");
  }

  if (!pwm.begin()) {
    Serial.println("PCA9685 begin FAIL");
    return;
  }
  pwm.setPWMFreq(50);
  delay(10);
  Serial.println("PCA9685 begin OK");
}

void loop() {
  static uint32_t lastMs = 0;
  static int angle = 0;
  static int step = 5;

  if (millis() - lastMs < 120) return;
  lastMs = millis();

  writeServo(SERVO_CH, angle);
  Serial.print("CH");
  Serial.print(SERVO_CH);
  Serial.print(" angle=");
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
