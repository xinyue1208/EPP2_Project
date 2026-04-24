#include <Servo.h>
#include <SoftwareSerial.h>

SoftwareSerial mBotSerial(2, 3);  // RX=2, TX=3

Servo myservo;

const int SERVO_PIN     = 9;
const int IR_SENSOR_PIN = 5;

int previousIrState = 0;

void setup() {
  Serial.begin(9600);
  mBotSerial.begin(4800);
  myservo.attach(SERVO_PIN);
  pinMode(IR_SENSOR_PIN, INPUT);
  myservo.write(10);
  Serial.println("System Ready!");
}

void loop() {
  // Check IR sensor → send on/off to mBot
  int currentIrState = digitalRead(IR_SENSOR_PIN);
  if (currentIrState != previousIrState) {
    if (currentIrState == 1) {
      mBotSerial.println("on");
      Serial.println("Sensor is 1 -> Sent: 'on'");
    } else {
      mBotSerial.println("off");
      Serial.println("Sensor is 0 -> Sent: 'off'");
    }
NEW SKETCH

    previousIrState = currentIrState;
    delay(50);
  }

  //Listen for open/close FROM mBot
  if (mBotSerial.available() > 0) {
    String command = mBotSerial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();

    Serial.print("mBot says: [");
    Serial.print(command);
    Serial.println("]");

    if (command == "open") {
      myservo.write(180);
      Serial.println("Opened");
    } else if (command == "close") {
      myservo.write(0);
      Serial.println("Closed");
    } else {
      Serial.print("Unknown: ");
      Serial.println(command);
    }
  }
}