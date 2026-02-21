#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ================= WiFi =================
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

WebServer server(80);

// ================= Servo Objects =================
Servo shoulderServo;
Servo elbowServo;
Servo wristServo;
Servo gripperServo;

// Servo Pins
#define SHOULDER_PIN 18
#define ELBOW_PIN 19
#define WRIST_PIN 21
#define GRIPPER_PIN 22

// ================= Stepper (Base - NEMA 17) =================
#define STEP_PIN 14
#define DIR_PIN 12
#define ENABLE_PIN 13

int currentBaseAngle = 90;  // Assume start position

// ================= Stepper Function =================
void moveBaseToAngle(int targetAngle)
{
  int stepsPerRevolution = 200; // Standard NEMA17 (1.8° per step)
  int stepsPerDegree = stepsPerRevolution / 360.0;

  int stepDifference = (targetAngle - currentBaseAngle) * stepsPerDegree;

  digitalWrite(DIR_PIN, stepDifference > 0 ? HIGH : LOW);

  stepDifference = abs(stepDifference);

  for(int i = 0; i < stepDifference; i++)
  {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(800);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(800);
  }

  currentBaseAngle = targetAngle;
}

// ================= Web Page =================
void handleRoot()
{
  String page = R"rawliteral(
  <html>
  <body>
  <h2>ESP32 Robotic Arm</h2>

  Base: <input type="range" min="0" max="180" value="90"
  oninput="send('b',this.value)"><br>

  Shoulder: <input type="range" min="0" max="180" value="90"
  oninput="send('s',this.value)"><br>

  Elbow: <input type="range" min="0" max="180" value="90"
  oninput="send('e',this.value)"><br>

  Wrist: <input type="range" min="0" max="180" value="90"
  oninput="send('w',this.value)"><br>

  Gripper: <input type="range" min="0" max="180" value="30"
  oninput="send('g',this.value)"><br>

  <script>
  function send(joint,value){
    var xhr = new XMLHttpRequest();
    xhr.open("GET","/set?joint="+joint+"&value="+value,true);
    xhr.send();
  }
  </script>

  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", page);
}

// ================= Handle Movement =================
void handleServo()
{
  String joint = server.arg("joint");
  int value = server.arg("value").toInt();

  if(joint == "b") moveBaseToAngle(value);
  if(joint == "s") shoulderServo.write(value);
  if(joint == "e") elbowServo.write(value);
  if(joint == "w") wristServo.write(value);
  if(joint == "g") gripperServo.write(value);

  server.send(200, "text/plain", "OK");
}

// ================= Setup =================
void setup()
{
  Serial.begin(115200);

  // Attach servos
  shoulderServo.attach(SHOULDER_PIN);
  elbowServo.attach(ELBOW_PIN);
  wristServo.attach(WRIST_PIN);
  gripperServo.attach(GRIPPER_PIN);

  shoulderServo.write(90);
  elbowServo.write(90);
  wristServo.write(90);
  gripperServo.write(30);

  // Stepper pins
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ENABLE_PIN, OUTPUT);

  digitalWrite(ENABLE_PIN, LOW); // Enable driver

  // WiFi
  WiFi.begin(ssid, password);
  while(WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/set", handleServo);
  server.begin();
}

// ================= Loop =================
void loop()
{
  server.handleClient();
}