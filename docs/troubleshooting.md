# Troubleshooting

| Symptom | Likely cause | What to do |
|---|---|---|
| Wi-Fi network not visible | Board not booted, or power sag | Check Serial Monitor for the "Open:" line. Check the supply. |
| Phone joins but the page won't open | Using `https://`, VPN, or mobile data taking over | Type `http://192.168.4.1`, turn off VPN and mobile data. |
| "No internet" warning | Normal, the robot is not a router | Stay connected. |
| Works on USB, resets on battery | Power dip when motors start (brownout) | Confirm buck output is 5.0 V, check common ground, use one power source. |
| A wheel spins backward | Motor wires reversed | Flip `LEFT_INVERT` or `RIGHT_INVERT`. |
| Left and right turns swapped | Motor pairs swapped | Swap the left and right motor wires. |
| Distance reads 999 | No echo, sensor not wired, or no power | Check TRIG/ECHO pins and 5 V on the sensor. 999 is treated as a clear path. |
| Robot sometimes dies randomly | Loose jumper on the breadboard | Reseat wires; move to a soldered board (roadmap v0.2). |

## Manual mode notes
- Manual commands only work after tapping **Manual Mode**.
- Forward stops at 12 cm. Reverse and turns are not guarded.
