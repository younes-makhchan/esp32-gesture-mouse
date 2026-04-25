#include <Arduino.h>
#include <Wire.h>
#include <cmath>

#include <Adafruit_AHRS.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BleMouse.h>

namespace {

constexpr uint8_t PIN_SDA = 21;
constexpr uint8_t PIN_SCL = 22;
constexpr uint8_t BUTTON_PIN = 23;

constexpr float MOUSE_SPEED = 20.0f;
constexpr float MOVE_DEADZONE_DEG = 0.20f;
constexpr uint16_t SAMPLE_RATE_HZ = 100;
constexpr uint16_t CALIBRATION_SAMPLES = 300;
constexpr uint32_t LOOP_DELAY_MS = 10;
constexpr bool SWAP_MOTION_AXES = true;

Adafruit_MPU6050 mpu;
Adafruit_Madgwick filter;
BleMouse bleMouse("ESP32 Air Mouse", "OpenAI", 100);

float gyroBiasX = 0.0f;
float gyroBiasY = 0.0f;
float gyroBiasZ = 0.0f;

float lastYaw = 0.0f;
float lastPitch = 0.0f;
float lastRoll = 0.0f;
bool orientationReady = false;
bool leftButtonPressed = false;

float wrapAngleDegrees(float angle) {
  while (angle > 180.0f) {
    angle -= 360.0f;
  }
  while (angle < -180.0f) {
    angle += 360.0f;
  }
  return angle;
}

float angleDeltaDegrees(float current, float previous) {
  return wrapAngleDegrees(current - previous);
}

int8_t clampMouseStep(float value) {
  if (value > 127.0f) {
    return 127;
  }
  if (value < -127.0f) {
    return -127;
  }
  return static_cast<int8_t>(lroundf(value));
}

void calibrateGyroBias() {
  Serial.println("Calibrating gyro bias. Keep the device still...");

  float sumX = 0.0f;
  float sumY = 0.0f;
  float sumZ = 0.0f;
  sensors_event_t accel;
  sensors_event_t gyro;
  sensors_event_t temp;

  for (uint16_t i = 0; i < CALIBRATION_SAMPLES; ++i) {
    mpu.getEvent(&accel, &gyro, &temp);
    sumX += gyro.gyro.x;
    sumY += gyro.gyro.y;
    sumZ += gyro.gyro.z;
    delay(5);
  }

  gyroBiasX = sumX / CALIBRATION_SAMPLES;
  gyroBiasY = sumY / CALIBRATION_SAMPLES;
  gyroBiasZ = sumZ / CALIBRATION_SAMPLES;

  Serial.printf(
      "Gyro bias rad/s: x=%.5f y=%.5f z=%.5f\n",
      gyroBiasX, gyroBiasY, gyroBiasZ);
}

void updateButtonState() {
  if (!bleMouse.isConnected()) {
    return;
  }

  const bool buttonDown = digitalRead(BUTTON_PIN) == LOW;
  if (buttonDown && !leftButtonPressed) {
    bleMouse.press(MOUSE_LEFT);
    leftButtonPressed = true;
    Serial.println("Left button pressed");
  } else if (!buttonDown && leftButtonPressed) {
    bleMouse.release(MOUSE_LEFT);
    leftButtonPressed = false;
    Serial.println("Left button released");
  }
}

void updateMotion() {
  sensors_event_t accel;
  sensors_event_t gyro;
  sensors_event_t temp;

  mpu.getEvent(&accel, &gyro, &temp);

  const float gx = (gyro.gyro.x - gyroBiasX) * SENSORS_RADS_TO_DPS;
  const float gy = (gyro.gyro.y - gyroBiasY) * SENSORS_RADS_TO_DPS;
  const float gz = (gyro.gyro.z - gyroBiasZ) * SENSORS_RADS_TO_DPS;

  filter.updateIMU(
      gx,
      gy,
      gz,
      accel.acceleration.x,
      accel.acceleration.y,
      accel.acceleration.z);

  const float yaw = wrapAngleDegrees(filter.getYaw());
  const float pitch = wrapAngleDegrees(filter.getPitch());
  const float roll = wrapAngleDegrees(filter.getRoll());

  if (!orientationReady) {
    lastYaw = yaw;
    lastPitch = pitch;
    lastRoll = roll;
    orientationReady = true;
    return;
  }

  const float verticalDelta = angleDeltaDegrees(yaw, lastYaw);
  const float horizontalDelta = angleDeltaDegrees(roll, lastRoll);
  lastYaw = yaw;
  lastPitch = pitch;
  lastRoll = roll;

  if (!bleMouse.isConnected()) {
    return;
  }

  const float primaryMoveX = fabsf(horizontalDelta) >= MOVE_DEADZONE_DEG
                                 ? horizontalDelta * MOUSE_SPEED
                                 : 0.0f;
  const float primaryMoveY = fabsf(verticalDelta) >= MOVE_DEADZONE_DEG
                                 ? verticalDelta * MOUSE_SPEED
                                 : 0.0f;

  const float moveX = SWAP_MOTION_AXES ? primaryMoveY : primaryMoveX;
  const float moveY = SWAP_MOTION_AXES ? primaryMoveX : primaryMoveY;

  if (moveX != 0.0f || moveY != 0.0f) {
    bleMouse.move(-clampMouseStep(moveX), -clampMouseStep(moveY), 0);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(250);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  if (!mpu.begin(0x68, &Wire)) {
    Serial.println("MPU6050 not found. Check wiring and address.");
    while (true) {
      delay(1000);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  filter.begin(SAMPLE_RATE_HZ);
  calibrateGyroBias();

  bleMouse.begin();
  Serial.println("Air mouse ready.");
}

void loop() {
  updateButtonState();
  updateMotion();
  delay(LOOP_DELAY_MS);
}
