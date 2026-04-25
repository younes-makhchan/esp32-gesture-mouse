# Gesture Mouse for Phone Control

This PlatformIO-based project turns an ESP32 and an MPU6050 into a gesture-controlled BLE HID mouse. Once paired over Bluetooth Low Energy, the device can control a phone like an air mouse by translating hand movement into cursor movement and using a button as a mouse click.

The idea is simple: move your hand, and the ESP32 reads motion data from the MPU6050, estimates orientation, and sends mouse movement to the connected phone through the BLE HID protocol. A nice extension of this project is mounting the MPU6050 on a glove, which creates a wearable gesture glove that moves the cursor as your hand moves.

## Demo

The demo below shows the glove-based controller being used to scroll through reels with hand gestures.

![Gesture glove demo scrolling on reels](images/demo.gif)

## Features

- BLE HID mouse based on ESP32
- Motion tracking with the MPU6050
- Orientation filtering using Adafruit AHRS
- Left-click input with a physical button
- Can be attached to a glove for wearable gesture control
- Based on PlatformIO with the Arduino framework

## Hardware

- ESP32 DevKit V1
- MPU6050 accelerometer and gyroscope
- Push button
- Jumper wires
- Optional glove for wearable control

## Wiring

The current code uses these pins:

- `SDA` -> GPIO `21`
- `SCL` -> GPIO `22`
- Button -> GPIO `23`

The button is configured with `INPUT_PULLUP`, so one side of the button should go to GPIO `23` and the other side to `GND`.

## How It Works

The ESP32 reads accelerometer and gyroscope data from the MPU6050 over I2C. A Madgwick filter combines that data to estimate motion and orientation. The calculated movement is then converted into BLE mouse movement and sent to the paired phone or other BLE-compatible device.

When the button is pressed, the ESP32 sends a left mouse click. During startup, the device also calibrates the gyroscope bias, so it should be kept still for a moment after power-up.

## Glove Concept

One of the most interesting ways to use this project is to fix the MPU6050 onto a glove. With the sensor mounted on the back of the hand, the glove becomes a wearable gesture controller:

- moving your hand moves the cursor
- pressing the button triggers clicks
- the whole setup feels like a simple smart glove for touchless phone interaction

This makes the project useful for experimentation, accessibility ideas, demos, and human-computer interaction prototypes.

## Software Stack

- PlatformIO
- Arduino framework
- `ESP32 BLE Mouse`
- `Adafruit MPU6050`
- `Adafruit AHRS`
- `Adafruit Unified Sensor`

## Build and Upload

1. Open the project in PlatformIO.
2. Connect the ESP32 board.
3. Build the firmware:

```bash
pio run
```

4. Upload it to the board:

```bash
pio run -t upload
```

5. Open the serial monitor if needed:

```bash
pio device monitor
```

## Pairing and Usage

1. Power on the ESP32.
2. Keep it still during calibration.
3. Pair your phone with the BLE device named `ESP32 Air Mouse`.
4. Move the board or glove to control the cursor.
5. Press the button for left click.

## Notes

- BLE HID mouse support depends on the target phone and operating system.
- If the MPU6050 is not detected, check wiring and I2C address.
- Motion sensitivity and axis behavior can be adjusted in [`src/main.cpp`](/home/younes/Documents/PlatformIO/Projects/mouse-control/src/main.cpp).
