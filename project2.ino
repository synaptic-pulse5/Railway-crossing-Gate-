#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ====== CHANGE THESE ======
const char* ssid     = "realme 9 Pro 5G";
const char* password = "123456789";
// ==========================

const int trigPin   = D1;
const int echoPin   = D2;
const int servo1Pin = D6;
const int servo2Pin = D5;
const int buzzerPin = D7;
const int ledPin    = LED_BUILTIN;   // built-in LED

const int DETECT_CM = 30;             // train detected below this distance
const unsigned long CLEAR_MS = 3000;  // wait after train leaves before opening
const int GATE_OPEN = 90;
const int GATE_CLOSED = 0;
const int STEP = 10;                   // smaller = slower gate
const int STEP_DELAY = 10;            // bigger = slower gate

Servo gate1, gate2;
ESP8266WebServer server(80);

bool gateClosed = false;
unsigned long lastSeen = 0;
unsigned long lastBeep = 0;
bool buzzerOn = false;
long distanceCm = 999;

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Railway Crossing</title>
<style>
body{font-family:Arial;text-align:center;background:#111;color:#eee;margin-top:40px}
.box{display:inline-block;padding:20px 40px;border-radius:12px;background:#222;margin:10px}
.big{font-size:42px;font-weight:bold}
#gate.closed{color:#ff4444}
#gate.open{color:#44dd66}
</style></head><body>
<h1>Railway Crossing</h1>
<div class="box"><div>Distance</div><div class="big" id="dist">--</div></div>
<div class="box"><div>Gate</div><div class="big" id="gate">--</div></div>
<script>
function update(){
  fetch('/data').then(r=>r.json()).then(j=>{
    document.getElementById('dist').innerText = j.d>=999 ? 'No object' : j.d+' cm';
    var g=document.getElementById('gate');
    g.innerText=j.gate;
    g.className='big '+(j.gate=='CLOSED'?'closed':'open');
  }).catch(()=>{});
}
setInterval(update,500); update();
</script></body></html>
)rawliteral";

long getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 999;      // nothing in range
  return duration * 0.034 / 2;
}

// waits but keeps the web server responding
void waitMs(unsigned long ms) {
  unsigned long t = millis();
  while (millis() - t < ms) {
    server.handleClient();
    yield();
  }
}

void setGates(int pos) {
  gate1.write(pos);
  gate2.write(90 - pos);              // mirrored servo
}

void moveGates(int from, int to) {
  int dir = (to > from) ? STEP : -STEP;
  for (int pos = from; pos != to; pos += dir) {
    setGates(pos);
    waitMs(STEP_DELAY);
  }
  setGates(to);
}

void beep() {                         // 250 ms on / 250 ms off
  if (millis() - lastBeep >= 250) {
    lastBeep = millis();
    buzzerOn = !buzzerOn;
    digitalWrite(buzzerPin, buzzerOn);
  }
}

void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleData() {
  String json = "{\"d\":" + String(distanceCm) +
                ",\"gate\":\"" + (gateClosed ? "CLOSED" : "OPEN") + "\"}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);          // LED stays ON (LOW = on)

  gate1.attach(servo1Pin);
  gate2.attach(servo2Pin);
  setGates(GATE_OPEN);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("\nConnecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
}

void loop() {
  server.handleClient();

  distanceCm = getDistance();
  Serial.print("Distance: ");
  Serial.print(distanceCm);
  Serial.print(" cm | Gate: ");
  Serial.println(gateClosed ? "CLOSED" : "OPEN");

  if (distanceCm <= DETECT_CM) {
    lastSeen = millis();
    if (!gateClosed) {
      digitalWrite(buzzerPin, HIGH);
      gateClosed = true;
      moveGates(GATE_OPEN, GATE_CLOSED);
    }
  }

  if (gateClosed) {
    beep();
    if (millis() - lastSeen > CLEAR_MS) {
      digitalWrite(buzzerPin, LOW);
      buzzerOn = false;
      moveGates(GATE_CLOSED, GATE_OPEN);
      gateClosed = false;
    }
  }

  waitMs(60);
}