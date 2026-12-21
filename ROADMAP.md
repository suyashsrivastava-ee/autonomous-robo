# Roadmap

Copy each item into a GitHub Issue and assign it to the milestone shown.

## v0.2 · Clean and reliable (hardware Rev B)
- [ ] Replace the mini breadboard and long jumpers with a soldered perfboard (screw terminals or JST connectors for motors, servo, sensor, battery).
- [ ] Power the ESP32 from one source only. Today both the buck converter and the power bank feed it.
- [ ] Add a fuse and a low-voltage warning (voltage divider on an ADC pin).
- [ ] Use protected 18650 cells or a 2S protection board.
- [ ] Confirm the buck converter output is exactly 5.0 V and add a 470 µF capacitor on its output.
- [ ] Tidy cable routing and add strain relief.

## v0.3 · Speed control and motion accuracy
- [ ] Swap the L298N for a TB6612FNG (lower voltage drop, smaller). Wire its PWM pins for speed control.
- [ ] Add wheel encoders or an IMU (e.g. MPU6050) for closed-loop turns and straight driving.
- [ ] Replace `delay()`-based timing with non-blocking `millis()` timers.

## v0.4 · Competition ready
- [ ] Decide the target race format and read its size/weight rules.
- [ ] Lower and centre the battery, upgrade wheels and chassis.
- [ ] Faster distance sensing (e.g. VL53L0X time-of-flight) instead of a servo-swept ultrasonic.
- [ ] Low-latency control (ESP-NOW or a Bluetooth gamepad) for RC-style races.
- [ ] Custom PCB designed in KiCad.
