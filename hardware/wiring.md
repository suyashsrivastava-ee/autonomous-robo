[wiring.md](https://github.com/user-attachments/files/36638580/wiring.md)
# Wiring (Rev A)

How the robot is wired today. Items marked **verify** were not stated explicitly and should be checked against the robot.

## Power path

```mermaid
flowchart LR
  BAT["Battery holder<br/>2 x 18650 (about 7.4 V)"]
  SW["Slide switch"]
  L298["L298N<br/>+12V terminal"]
  BUCK["LM2596 buck<br/>VIN+ to VOUT+ (5 V)"]
  ESP["ESP32 VIN"]
  SERVO["SG90 servo VCC"]
  US["HC-SR04 VCC (verify)"]
  BAT -- "red (+)" --> SW
  SW --> L298
  SW --> BUCK
  BUCK --> ESP
  BUCK --> SERVO
  BUCK -.-> US
  PB["USB power bank"] -. "USB cable" .-> ESP
```

## Connections

### Battery, switch and motor driver
| From | To |
|---|---|
| Battery holder red (+) | One terminal of the switch |
| Other terminal of the switch | L298N **+12V** terminal, and buck converter **VIN+** (joined on the breadboard) |
| Battery holder black (-) | L298N **GND** |
| L298N GND | Common ground rail on the breadboard |
| L298N **5V** terminal | Not connected (wire parked on a free breadboard pin) |
| L298N OUT1, OUT2 | Left motor |
| L298N OUT3, OUT4 | Right motor |
| L298N ENA, ENB | Jumpers installed (outputs always enabled, full speed) |

### Buck converter (LM2596)
| From | To |
|---|---|
| VIN- | Common ground |
| VOUT- | Common ground |
| VOUT+ | ESP32 **VIN**, servo VCC (red), and a third wire to the 5 V breadboard rail |

### Ultrasonic sensor (HC-SR04)
| Pin | To |
|---|---|
| TRIG | ESP32 D5 (GPIO 5) |
| ECHO | ESP32 D19 (GPIO 19) |
| GND | Common ground |
| VCC | 5 V from buck VOUT+ (**verify**, not stated) |

### Servo (SG90)
| Wire | To |
|---|---|
| Brown (GND) | Common ground |
| Red (VCC) | Buck VOUT+ |
| Yellow (signal) | ESP32 D18 (GPIO 18) |

### L298N control inputs (from the firmware, **verify** against the robot)
| L298N input | ESP32 pin |
|---|---|
| IN1 | GPIO 26 |
| IN2 | GPIO 27 |
| IN3 | GPIO 32 |
| IN4 | GPIO 33 |

### Other
- ESP32 GND must be on the common ground rail (**verify**, not stated).
- Direction flags `LEFT_INVERT` and `RIGHT_INVERT` in the firmware are both `true`. If a wheel spins the wrong way, flip its flag.

## Pin map

| GPIO | Function |
|---|---|
| 5 | HC-SR04 TRIG |
| 18 | Servo signal |
| 19 | HC-SR04 ECHO |
| 26 | L298N IN1 (left motor) |
| 27 | L298N IN2 (left motor) |
| 32 | L298N IN3 (right motor) |
| 33 | L298N IN4 (right motor) |

## Known wiring concerns
- **Two power sources feed the ESP32** (buck converter on VIN and the power bank over USB). Many DevKits do not isolate the two properly. Pick one source (roadmap v0.2).
- The L298N drops about 2 V, so the motors see roughly 5 V from a 7.4 V pack.
- The Li-ion cells have no protection board in a plain holder. Do not short them.
- Wiring is on a breadboard with long jumpers, which loosen with vibration.
