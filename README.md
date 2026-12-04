# Railway-crossing-Gate-
This is my second project in this im using ESP12E 8266 NodeMcu with two servo motors and one ultrasonic sensor and a buzzer 
<br>
Author- Pratyush Pratap
<br>
# Ultrasonic Railway Crossing (ESP8266)

An automatic railway level-crossing model built on an **ESP8266 (ESP-12E / NodeMCU)**. An ultrasonic sensor detects an approaching train, two servo-driven gates close, and a buzzer beeps until the train has cleared. The board also hosts a small web dashboard that shows the live distance reading and gate status over WiFi.

## Features

- Train detection with an HC-SR04 ultrasonic sensor (threshold: 30 cm)
- Two servo motors acting as mirrored crossing gates
- Smooth, stepped gate movement (speed is adjustable)
- Buzzer beeps (250 ms on / 250 ms off) while the gates are closed
- Gates reopen automatically 3 seconds after the train leaves
- Live web dashboard (distance + gate state), refreshed every 500 ms
- Built-in LED stays on while the board is powered
- Serial monitor logging at 115200 baud

## Hardware

| Component | Qty |
|---|---|
| ESP8266 ESP-12E / NodeMCU board | 1 |
| HC-SR04 ultrasonic sensor | 1 |
| Servo motor (SG90 or similar) | 2 |
| Active buzzer | 1 |
| Power source (USB, or Li-ion cell + boost converter) | 1 |
| Jumper wires | – |

## Pin Connections

| Component | Pin on module | ESP8266 pin |
|---|---|---|
| Ultrasonic | TRIG | D1 |
| Ultrasonic | ECHO | D2 |
| Servo 1 (gate 1) | Signal | D6 |
| Servo 2 (gate 2) | Signal | D5 |
| Buzzer | + | D7 |
| Onboard LED | – | `LED_BUILTIN` |

Power notes:

- Connect all grounds together (ESP, sensor, servos, buzzer).
- The HC-SR04 and servos need **5 V** (use the `VIN` pin on USB power, or a regulated 5 V supply). The ESP8266 itself runs on 3.3 V.
- The HC-SR04 ECHO pin outputs 5 V. Use a voltage divider (e.g. 1 kΩ + 2 kΩ) to protect the ESP8266's 3.3 V input.
- Servos can draw significant current when moving. If the board resets, power them from a separate or stronger 5 V supply.

## Software Setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Add ESP8266 board support: in **File → Preferences**, add this URL to *Additional Boards Manager URLs*:
   `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Open **Tools → Board → Boards Manager**, search for **esp8266**, and install it.
4. Select your board (e.g. *NodeMCU 1.0 (ESP-12E Module)*) and the correct COM port.

All libraries used (`ESP8266WiFi`, `ESP8266WebServer`, `Servo`) are included with the ESP8266 core, so nothing else needs to be installed.

## Configuration

Edit the WiFi credentials at the top of the sketch:

```cpp
const char* ssid     = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
```

Tunable settings:

| Constant | Default | Description |
|---|---|---|
| `DETECT_CM` | 30 | Train is detected at or below this distance (cm) |
| `CLEAR_MS` | 3000 | Delay after the train leaves before the gates open (ms) |
| `GATE_OPEN` | 90 | Servo angle for open gates |
| `GATE_CLOSED` | 0 | Servo angle for closed gates |
| `STEP` | 10 | Degrees moved per step (smaller = slower gate) |
| `STEP_DELAY` | 10 | Delay between steps in ms (bigger = slower gate) |

## How to Use

1. Wire the circuit as shown above.
2. Enter your WiFi name and password, then upload the sketch.
3. Open the Serial Monitor at **115200 baud** and wait for the line `IP address: x.x.x.x`.
4. On a phone or laptop connected to the same WiFi, open that IP address in a browser.
5. Move an object (the "train") within 30 cm of the sensor. The gates close and the buzzer beeps. Remove it, and after 3 seconds the gates reopen.

## How It Works

1. `loop()` measures distance with the ultrasonic sensor on every cycle.
2. If the distance is at or below `DETECT_CM`, the time is recorded as `lastSeen`. If the gates were open, the buzzer turns on and `moveGates()` sweeps them from open to closed.
3. While closed, `beep()` toggles the buzzer every 250 ms.
4. Once `CLEAR_MS` has passed since the last detection, the buzzer stops and the gates sweep back open.
5. During all delays, `waitMs()` keeps calling `server.handleClient()`, so the dashboard stays responsive while the gates move.

The second servo is mirrored (`90 - pos`) so both gates swing toward each other, since the servos face opposite directions.

## Web Endpoints

| Route | Description |
|---|---|
| `/` | Dashboard page (HTML) |
| `/data` | JSON status, e.g. `{"d":18,"gate":"CLOSED"}` |

`d` is the distance in cm (`999` means nothing in range).

## Troubleshooting

- **Stuck on "Connecting to WiFi"**: check the SSID and password. The ESP8266 supports 2.4 GHz networks only (not 5 GHz).
- **Gates move in the wrong direction or don't align**: swap `GATE_OPEN` / `GATE_CLOSED`, or adjust the mirrored angle in `setGates()`.
- **Board resets when the servos move**: the power supply can't deliver enough current. Use a stronger 5 V source and add a capacitor (e.g. 470 µF) across the servo supply.
- **Distance always shows "No object"**: check TRIG/ECHO wiring and the 5 V supply to the sensor.
- **Random or jumpy readings**: make sure grounds are common and the sensor faces the track with no obstructions nearby.

## Project Structure

```
railway-crossing/
├── railway_crossing.ino   # Main sketch
└── README.md
```
