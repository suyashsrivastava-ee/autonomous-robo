# Changelog

Format: firmware version, hardware revision it needs, what changed.

## fw v0.1.0 · Hardware Rev A
First tracked version.
- Five-state auto controller: DRIVE_FORWARD, SCAN_OBSTACLES, TURN_LEFT, TURN_RIGHT, BACKUP_RECOVERY.
- Median-of-three ultrasonic distance.
- Wi-Fi access point and phone dashboard with Auto/Manual mode.
- Hold-to-drive manual control with dead-man timeout and a 12 cm forward safety stop.
- Digital motor control only (ENA/ENB jumpers installed, no PWM).
- Wi-Fi name and password moved to `config.h`.
