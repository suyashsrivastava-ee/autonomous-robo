# Autonomous Robo

A two-wheel obstacle-avoiding robot built on an ESP32. A servo-mounted ultrasonic sensor scans left and right, a five-state controller picks a direction, and a phone can take over through a built-in Wi-Fi dashboard.

![Front view](docs/images/front-view.jpg)

| | |
|---|---|
| **Status** | Working prototype, tested indoors |
| **Firmware** | v0.1.0 (`firmware/robo_wifi`) |
| **Hardware revision** | Rev A (see `hardware/wiring.md`) |
| **Demo video** | [`docs/media/prototype-demo.mp4`](docs/media/prototype-demo.mp4) |

## What it does

- **Auto mode:** drives forward, stops at 30 cm or closer, looks left (150°) and right (30°), and turns toward the clearer side. If both sides are blocked it reverses and turns around.
- **Manual mode:** hold-to-drive controls on a phone. The robot stops when you release, or if the phone goes quiet for 0.5 s. Forward motion also stops at 12 cm.
- **Distance filter:** median of three spaced ultrasonic readings.
- **Motors run at fixed full speed.** The L298N ENA/ENB jumpers are installed, so there is no speed control yet (see `ROADMAP.md`).

## Hardware

ESP32 DevKit, L298N motor driver, HC-SR04 ultrasonic sensor, SG90 servo, LM2596 buck converter, 2 × 18650 cells, 2WD wooden chassis with BO motors. Full list in [`hardware/BOM.md`](hardware/BOM.md), connections in [`hardware/wiring.md`](hardware/wiring.md).

## Quick start

1. Install the Arduino IDE, the **ESP32 board package**, and the **ESP32Servo** library (Library Manager).
2. In `firmware/robo_wifi/`, copy `config.h.example` to `config.h` and set your own Wi-Fi password.
3. Open `robo_wifi.ino`, choose **ESP32 Dev Module** and your port, then upload.
4. Open Serial Monitor at 115200 baud. It prints the firmware version and the address `http://192.168.4.1`.
5. Power the robot from the battery. Lift the wheels for the first test.
6. On your phone, turn Wi-Fi on and join the network named in `config.h`. Ignore the "no internet" warning and turn mobile data off.
7. Open `http://192.168.4.1` (type `http://`, not `https://`).

## Repository layout

```
firmware/    robo_wifi sketch (current firmware)
hardware/    wiring, pin map, bill of materials
docs/        photos, demo video, troubleshooting, lessons learned
CHANGELOG.md  what changed in each version
ROADMAP.md    what to improve next
```

## Tracking work

- `main` always matches the robot as it is built today.
- Improvements are GitHub Issues, grouped into milestones that match `ROADMAP.md`.
- Each firmware release is tagged (`fw-v0.1.0`) and each hardware change is named a revision (Rev A, Rev B) in `hardware/wiring.md`.
- Update `CHANGELOG.md` and `FW_VERSION` in the sketch together.
