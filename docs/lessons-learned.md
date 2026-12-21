# Lessons learned

Short notes from building the robot. Useful for design reviews and for avoiding repeat mistakes.

1. **Shared PWM hardware.** Earlier firmware drove the L298N inputs with `analogWrite()` while a servo library also used the ESP32's LEDC timers. Shared timers are an easy place for silent conflicts. The current firmware avoids it by not using PWM: ENA/ENB are jumpered and the motors are switched digitally.
2. **Power matters more than code.** The robot ran on USB but failed on battery when sharing one supply between motors and the ESP32. A buck converter for the logic side, a common ground, and a stable 5 V rail fixed the class of problem. Code can only reduce current spikes, not create voltage.
3. **Ultrasonic timing.** Pinging back to back gives noisy readings. The firmware spaces pings 30 ms apart and takes the median of three.
4. **Timed turns drift.** Turns are fixed delays (450 ms, 800 ms for the U-turn). They change as the battery drains. Encoders or an IMU would fix this (roadmap v0.3).
5. **Manual control needs a dead-man.** Latched commands keep the robot driving if the phone drops. Hold-to-drive plus a 0.5 s timeout is safer.
