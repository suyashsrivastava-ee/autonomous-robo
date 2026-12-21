// Autonomous robo: ESP32 + L298N + HC-SR04 + SG90
// Matches the real wiring: ENA/ENB jumpers installed (full speed), IN1-IN4 on GPIO 26/27/32/33.
// Autonomous five-state controller + Wi-Fi dashboard (hold-to-drive manual control).
//
// Phone: join the Wi-Fi network named in config.h, open http://192.168.4.1
// Setup: copy config.h.example to config.h and set your own password (config.h is not committed).
// Needs ESP32 Arduino core + the ESP32Servo library. No PWM is used anywhere.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ---------------- Pins ----------------
const int L_IN1 = 26;
const int L_IN2 = 27;
const int R_IN1 = 32;   // L298N IN3
const int R_IN2 = 33;   // L298N IN4
const int SERVO_PIN = 18;
const int TRIG_PIN  = 5;
const int ECHO_PIN  = 19;

// ---------------- Version ----------------
#define FW_VERSION "0.1.0"

// ---------------- Wi-Fi (from config.h) ----------------
#include "config.h"
const char* AP_SSID = WIFI_SSID;
const char* AP_PASS = WIFI_PASS;

// ---------------- Settings ----------------
const int SAFE_DISTANCE        = 30;   // cm, auto mode reacts at or below this
const int MANUAL_STOP_DISTANCE = 12;   // cm, manual FORWARD stops at or below this
const unsigned long MANUAL_TIMEOUT_MS = 500;  // stop if the phone goes quiet (dead-man)
const unsigned long PING_GAP_MS = 30;          // spacing between pings
bool LEFT_INVERT  = true;    // flip if a motor spins the wrong way
bool RIGHT_INVERT = true;

// ---------------- State ----------------
enum RobotState { DRIVE_FORWARD, SCAN_OBSTACLES, TURN_LEFT, TURN_RIGHT, BACKUP_RECOVERY };
enum Mode { MODE_AUTO, MODE_MANUAL };

RobotState state = DRIVE_FORWARD;
Mode mode = MODE_AUTO;
long lastDistance = 0;
String manualCmd = "STOP";
unsigned long lastCmdMs = 0;
unsigned long lastManualPing = 0;
int blockCount = 0;

Servo scanServo;
WebServer server(80);

// ---------------- Helpers ----------------
void serviceWait(unsigned long ms) {            // wait, but keep the web server alive
  unsigned long t = millis();
  while (millis() - t < ms) { server.handleClient(); delay(1); }
}

bool waitAuto(unsigned long ms) {               // false if the user left auto mode
  unsigned long t = millis();
  while (millis() - t < ms) {
    server.handleClient();
    if (mode != MODE_AUTO) return false;
    delay(1);
  }
  return mode == MODE_AUTO;
}

const char* stateName(RobotState s) {
  switch (s) {
    case DRIVE_FORWARD:   return "DRIVE_FORWARD";
    case SCAN_OBSTACLES:  return "SCAN_OBSTACLES";
    case TURN_LEFT:       return "TURN_LEFT";
    case TURN_RIGHT:      return "TURN_RIGHT";
    default:              return "BACKUP_RECOVERY";
  }
}

// ---------------- Ultrasonic ----------------
long pingOnce() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long d = pulseIn(ECHO_PIN, HIGH, 20000);
  if (d == 0) return 999;                       // no echo: treated as clear
  return d / 58;
}

long distanceCM() {                             // median of three spaced pings
  long a[3];
  for (int i = 0; i < 3; i++) {
    a[i] = pingOnce();
    if (i < 2) serviceWait(PING_GAP_MS);
  }
  if (a[0] > a[1]) { long t = a[0]; a[0] = a[1]; a[1] = t; }
  if (a[1] > a[2]) { long t = a[1]; a[1] = a[2]; a[2] = t; }
  if (a[0] > a[1]) { long t = a[0]; a[0] = a[1]; a[1] = t; }
  return a[1];
}

// ---------------- Motors (direction only) ----------------
void driveMotor(int in1, int in2, bool invert, int dir) {
  bool fwd = dir > 0;
  if (invert) fwd = !fwd;
  if (dir == 0)      { digitalWrite(in1, LOW);  digitalWrite(in2, LOW); }
  else if (fwd)      { digitalWrite(in1, HIGH); digitalWrite(in2, LOW); }
  else               { digitalWrite(in1, LOW);  digitalWrite(in2, HIGH); }
}
void leftMotor(int d)  { driveMotor(L_IN1, L_IN2, LEFT_INVERT, d); }
void rightMotor(int d) { driveMotor(R_IN1, R_IN2, RIGHT_INVERT, d); }
void stopRobot()    { leftMotor(0);  rightMotor(0); }
void forward()      { leftMotor(1);  rightMotor(1); }
void reverseRobot() { leftMotor(-1); rightMotor(-1); }
void turnLeft()     { leftMotor(-1); rightMotor(1); }
void turnRight()    { leftMotor(1);  rightMotor(-1); }

// ---------------- Servo ----------------
long look(int angle) {
  scanServo.write(angle);
  serviceWait(400);
  return distanceCM();
}
void centerServo() { scanServo.write(90); serviceWait(250); }

// ---------------- Dashboard page ----------------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html><head>
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>Robo</title>
<style>
body{font-family:Arial,sans-serif;background:#121212;color:#fff;text-align:center;margin:0;padding:10px;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
.card{background:#1e1e1e;border-radius:12px;padding:15px;margin:10px auto;max-width:400px;box-shadow:0 4px 10px rgba(0,0,0,.5)}
h2{margin:0 0 8px;color:#00e676}
.btn{background:#333;color:#fff;border:0;padding:16px 0;margin:5px;font-size:20px;border-radius:8px;touch-action:none}
.btn.on,.btn:active{background:#00e676;color:#000}
.mode{background:#29b6f6;width:44%;font-size:15px;padding:12px 0;touch-action:manipulation}
.mode.sel{outline:2px solid #fff}
.stop{background:#ff5252;font-weight:bold;font-size:16px}
.grid{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px;max-width:260px;margin:10px auto}
.grid .btn{margin:0}
.stat{font-size:24px;font-weight:bold;color:#ffeb3b}
small{color:#9aa0a6}
</style></head><body>
<div class="card">
  <h2>Robo Dashboard</h2>
  <p>Distance: <span id="dist" class="stat">--</span> cm</p>
  <p>Mode: <b id="mode" style="color:#29b6f6">--</b> &middot; State: <b id="st">--</b></p>
  <button class="btn mode" id="mA" onclick="setMode('AUTO')">Auto Mode</button>
  <button class="btn mode" id="mM" onclick="setMode('MANUAL')">Manual Mode</button>
</div>
<div class="card">
  <h2 style="font-size:18px;color:#fff">Manual Controls</h2>
  <div class="grid">
    <span></span><button class="btn" data-c="FORWARD">&#9650;</button><span></span>
    <button class="btn" data-c="LEFT">&#9664;</button>
    <button class="btn stop" data-c="STOP">STOP</button>
    <button class="btn" data-c="RIGHT">&#9654;</button>
    <span></span><button class="btn" data-c="BACKWARD">&#9660;</button><span></span>
  </div>
  <small>Hold a button to drive. Release to stop. Manual mode only.</small>
</div>
<script>
var timer=null;
function send(c){fetch('/control?dir='+c).catch(function(){});}
function setMode(m){fetch('/mode?val='+m).then(poll).catch(function(){});}
document.querySelectorAll('[data-c]').forEach(function(b){
  var c=b.getAttribute('data-c');
  b.addEventListener('contextmenu',function(e){e.preventDefault();});
  b.addEventListener('pointerdown',function(e){
    e.preventDefault(); b.classList.add('on'); send(c);
    if(c==='STOP')return;
    clearInterval(timer); timer=setInterval(function(){send(c);},200);
  });
  ['pointerup','pointerleave','pointercancel'].forEach(function(ev){
    b.addEventListener(ev,function(){
      if(!b.classList.contains('on'))return;
      b.classList.remove('on'); clearInterval(timer); timer=null; send('STOP');
    });
  });
});
function poll(){
  fetch('/status').then(function(r){return r.json();}).then(function(d){
    document.getElementById('dist').textContent=d.dist;
    document.getElementById('mode').textContent=d.mode;
    document.getElementById('st').textContent=d.state;
    document.getElementById('mA').classList.toggle('sel',d.mode==='AUTO');
    document.getElementById('mM').classList.toggle('sel',d.mode==='MANUAL');
  }).catch(function(){document.getElementById('dist').textContent='offline';});
}
setInterval(poll,500); poll();
</script></body></html>
)rawliteral";

// ---------------- Web handlers ----------------
void handleRoot() { server.send(200, "text/html", INDEX_HTML); }

void handleStatus() {
  String j = String("{\"dist\":") + String(lastDistance) +
             ",\"mode\":\"" + String(mode == MODE_AUTO ? "AUTO" : "MANUAL") +
             "\",\"state\":\"" + String(mode == MODE_AUTO ? stateName(state) : "MANUAL") + "\"}";
  server.send(200, "application/json", j);
}

void handleControl() {
  if (mode == MODE_MANUAL && server.hasArg("dir")) {
    String d = server.arg("dir");
    if (d == "FORWARD" || d == "BACKWARD" || d == "LEFT" || d == "RIGHT" || d == "STOP") {
      manualCmd = d;
      lastCmdMs = millis();
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleMode() {
  if (server.hasArg("val")) {
    if (server.arg("val") == "MANUAL") {
      mode = MODE_MANUAL;
      manualCmd = "STOP";
      blockCount = 0;
      stopRobot();
      scanServo.write(90);   // sensor must face forward for the safety stop
    } else {
      mode = MODE_AUTO;
      state = DRIVE_FORWARD;
      stopRobot();
      scanServo.write(90);
    }
  }
  server.send(200, "text/plain", "OK");
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);
  Serial.print("Autonomous robo firmware v"); Serial.println(FW_VERSION);

  pinMode(L_IN1, OUTPUT); pinMode(L_IN2, OUTPUT);
  pinMode(R_IN1, OUTPUT); pinMode(R_IN2, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT); pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  stopRobot();

  ESP32PWM::allocateTimer(0);
  scanServo.setPeriodHertz(50);
  scanServo.attach(SERVO_PIN, 500, 2400);
  scanServo.write(90);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("Wi-Fi: ");  Serial.println(AP_SSID);
  Serial.print("Open: http://"); Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.on("/control", handleControl);
  server.on("/mode", handleMode);
  server.begin();

  Serial.println("Robo ready.");
}

// ---------------- Auto mode (five-state controller) ----------------
void runAuto() {
  switch (state) {

    case DRIVE_FORWARD: {
      lastDistance = distanceCM();
      Serial.print("Front: "); Serial.println(lastDistance);
      if (mode != MODE_AUTO) return;
      if (lastDistance > SAFE_DISTANCE) { forward(); }
      else { stopRobot(); state = SCAN_OBSTACLES; }
      break;
    }

    case SCAN_OBSTACLES: {
      stopRobot();
      if (!waitAuto(150)) return;
      long leftD = look(150);
      if (mode != MODE_AUTO) return;
      long rightD = look(30);
      centerServo();
      if (mode != MODE_AUTO) return;
      Serial.print("Left: "); Serial.print(leftD);
      Serial.print("  Right: "); Serial.println(rightD);
      if (leftD <= SAFE_DISTANCE && rightD <= SAFE_DISTANCE) state = BACKUP_RECOVERY;
      else if (leftD > rightD) state = TURN_LEFT;
      else state = TURN_RIGHT;
      break;
    }

    case TURN_LEFT: {
      turnLeft();
      if (!waitAuto(450)) { stopRobot(); return; }
      stopRobot();
      if (!waitAuto(100)) return;
      state = DRIVE_FORWARD;
      break;
    }

    case TURN_RIGHT: {
      turnRight();
      if (!waitAuto(450)) { stopRobot(); return; }
      stopRobot();
      if (!waitAuto(100)) return;
      state = DRIVE_FORWARD;
      break;
    }

    case BACKUP_RECOVERY: {
      reverseRobot();
      if (!waitAuto(500)) { stopRobot(); return; }
      turnRight();
      if (!waitAuto(800)) { stopRobot(); return; }
      stopRobot();
      if (!waitAuto(100)) return;
      state = DRIVE_FORWARD;
      break;
    }
  }
}

// ---------------- Manual mode ----------------
void runManual() {
  unsigned long now = millis();

  // Dead-man: no command from the phone for a while means stop.
  if (manualCmd != "STOP" && now - lastCmdMs > MANUAL_TIMEOUT_MS) manualCmd = "STOP";

  // Quick single ping for the live readout and the forward safety stop.
  if (now - lastManualPing >= 100) {
    lastManualPing = now;
    lastDistance = pingOnce();
    if (lastDistance <= MANUAL_STOP_DISTANCE) blockCount++; else blockCount = 0;
  }

  if (manualCmd == "FORWARD")       { if (blockCount >= 2) stopRobot(); else forward(); }
  else if (manualCmd == "BACKWARD") { reverseRobot(); }
  else if (manualCmd == "LEFT")     { turnLeft(); }
  else if (manualCmd == "RIGHT")    { turnRight(); }
  else                              { stopRobot(); }
}

// ---------------- Loop ----------------
void loop() {
  server.handleClient();
  if (mode == MODE_MANUAL) runManual();
  else runAuto();
}
