//MBOT CODE
#include "MeMCore.h"
#include "MeIR.h"
#include <SoftwareSerial.h>

SoftwareSerial arduinoSerial(11, 10);

MeRGBLed led(7); 

MeLineFollower lineFinder(PORT_3);
MeUltrasonicSensor ultraSensor(PORT_4);
MeIR ir;
MeDCMotor motorL(M1);
MeDCMotor motorR(M2);

int position = 0;
int destination = 0;
uint8_t motorSpeed = 170;
float distance;
int count = 0;
int lastturn = 0;
int sensorState = 0;
bool turning = false;
bool waitForLine = false;

void forward(int spd) {
  motorL.run(-spd);
  motorR.run(spd);
}
void leftturn(int spd) {
  motorL.run(0);
  motorR.run(spd);
}
void leftcentre(int spd) {
  motorL.run(spd);
  motorR.run(spd);
}
void rightturn(int spd) {
  motorL.run(-spd);
  motorR.run(0);
}
void rightcentre(int spd) {
  motorL.run(-spd);
  motorR.run(-spd);
}
void stopMotors() {
  motorL.stop();
  motorR.stop();
}

void sendOpen() {
  arduinoSerial.println("open");
  Serial.println("Sent: open");
}

void sendClose() {
  arduinoSerial.println("close");
  Serial.println("Sent: close");
}

void doRightturn() {
  turning = true;
  rightturn(motorSpeed);
  do { sensorState = lineFinder.readSensors(); } while (sensorState == S1_IN_S2_IN);
  do { sensorState = lineFinder.readSensors(); } while (sensorState != S1_IN_S2_IN);
  rightturn(600);
  stopMotors();
  turning = false;
  waitForLine = false;
}

void doLeftturn() {
  turning = true;
  leftcentre(motorSpeed);
  do { sensorState = lineFinder.readSensors(); } while (sensorState == S1_IN_S2_IN);
  do { sensorState = lineFinder.readSensors(); } while (sensorState != S1_IN_S2_IN);
  leftturn(500);
  stopMotors();
  turning = false;
  waitForLine = false;
}

void doUturn() {
  turning = true;
  stopMotors();
  delay(200);
  leftcentre(motorSpeed);
  do { sensorState = lineFinder.readSensors(); } while (sensorState == S1_IN_S2_IN);
  do { sensorState = lineFinder.readSensors(); } while (sensorState != S1_IN_S2_IN);
  stopMotors();
  turning = false;
  waitForLine = false;
}

void setup() {
  Serial.begin(9600);
  arduinoSerial.begin(4800);
  ir.begin();
  sendClose();
  Serial.println("Ready");
}

void lineTrace() {
  switch (sensorState) {
    case S1_IN_S2_IN:
      waitForLine = false;
      forward(motorSpeed);
      break;
    case S1_IN_S2_OUT:
      leftcentre(motorSpeed);
      lastturn = 1;
      break;
    case S1_OUT_S2_IN:
      rightcentre(motorSpeed);
      lastturn = 0;
      break;
    case S1_OUT_S2_OUT:
      if (lastturn == 0) rightcentre(motorSpeed);
      else leftcentre(motorSpeed);
      break;
    default:
      break;
  }
}

void loop() {
  sensorState = lineFinder.readSensors();
  distance = ultraSensor.distanceCm();

  // ── incoming from Arduino ──────────────────────────────────────
  if (arduinoSerial.available() > 0) {
    String msg = arduinoSerial.readStringUntil('\n');
    msg.trim();
    Serial.print("Arduino says: [");
    Serial.print(msg);
    Serial.println("]");

    if (msg == "on") {
      led.setColorAt(0, 0, 255, 0);  // green
      led.setColorAt(1, 0, 255, 0);
      led.show();
    } else if (msg == "off") {
      led.setColorAt(0, 255, 0, 0);  // red
      led.setColorAt(1, 255, 0, 0);
      led.show();
    }
  }

  // ── IR remote ─────────────────────────────────────────────────────
  if (ir.decode()) {
    uint32_t value = ir.value;
    Serial.print("IR: ");
    Serial.println(value);

    switch (value) {

      case 3910598400:  // Button 0 — Return Home
        if (distance <= 15) {
          stopMotors();
          Serial.println("Blockage");
        } else if (position == 11) {
          sendClose();
          count = 0;
          destination = -1;
          Serial.println("Heading Home from A");
        } else if (position == 12) {
          sendClose();
          count = 0;
          destination = -2;
          Serial.println("Heading Home from B");
        }
        break;

      case 4077715200:  // Button 1 — Go to A
        if (distance <= 15) {
          stopMotors();
          Serial.println("Blockage");
        } else if (position == 0) {
          count = 0;
          destination = 11;
          Serial.println("Heading to A from Home");
        } else if (position == 12) {
          sendClose();
          count = 0;
          destination = 14;
          Serial.println("Heading to A from B");
        }
        break;

      case 3877175040:  // Button 2 — Go to B
        if (distance <= 15) {
          stopMotors();
          Serial.println("Blockage");
        } else if (position == 0) {
          count = 0;
          destination = 12;
          Serial.println("Heading to B from Home");
        } else if (position == 11) {
          sendClose();
          count = 0;
          destination = 13;
          Serial.println("Heading to B from A");
        }
        break;
    }
  }

  // ── Blockage guard ─────────────────────────────────────────────────
  if (destination != 0 && distance <= 15) {
    stopMotors();
    Serial.println("Blockage - waiting");
    return;
  }

  // ── Home → A ───────────────────────────────────────────────────────
  if (destination == 11) {
    if (!turning && !waitForLine && sensorState == S1_OUT_S2_OUT) {
      if (count == 0) {
        doRightturn();
        delay(200);
        count = 1;
      } else if (count == 1) {
        stopMotors();
        position = 11;
        destination = 0;
        count = 0;
        sendOpen();
        Serial.println("Arrived at A");
      }
    } else if (!turning) {
      lineTrace();
    }
  }

  // ── Home → B ───────────────────────────────────────────────────────
  else if (destination == 12) {
    if (!turning && !waitForLine && sensorState == S1_OUT_S2_OUT) {
      if (count == 0) {
        turning = true;
        forward(motorSpeed);
        delay(800);
        turning = false;
        waitForLine = true;
        count = 1;
      } else if (count == 1) {
        doRightturn();
        count = 2;
      } else if (count == 2) {
        stopMotors();
        position = 12;
        destination = 0;
        count = 0;
        sendOpen();
        Serial.println("Arrived at B");
      }
    } else if (!turning) {
      lineTrace();
    }
  }

  // ── A → B ──────────────────────────────────────────────────────────
  else if (destination == 13) {
    if (!turning && !waitForLine && sensorState == S1_OUT_S2_OUT) {
      if (count == 0) {
        doUturn();
        count = 1;
      } else if (count == 1) {
        forward(motorSpeed);
        delay(200);
        doRightturn();
        count = 2;
      } else if (count == 2) {
        forward(motorSpeed);
        delay(100);
        doRightturn();
        count = 3;
      } else if (count == 3) {
        stopMotors();
        position = 12;
        destination = 0;
        count = 0;
        sendOpen();
        Serial.println("Arrived at B from A");
      }
    } else if (!turning) {
      lineTrace();
    }
  }

  // ── B → A ──────────────────────────────────────────────────────────
  else if (destination == 14) {
    if (!turning && !waitForLine && sensorState == S1_OUT_S2_OUT) {
      if (count == 0) {
        doLeftturn();
        count = 1;
      } else if (count == 1) {
        forward(motorSpeed);
        delay(400);
        doLeftturn();
        count = 2;
      } else if (count == 2) {
        forward(motorSpeed);
        delay(300);
        doLeftturn();
        count = 3;
      } else if (count == 3) {
        forward(motorSpeed);
        delay(100);
        doLeftturn();
        count = 4;
      } else if (count == 4) {
        doLeftturn();
        count = 5;
      } else if (count == 5) {
        stopMotors();
        position = 11;
        destination = 0;
        count = 0;
        sendOpen();
        Serial.println("Arrived at A from B");
      }
    } else if (!turning) {
      lineTrace();
    }
    Serial.println(count);
  }

  // ── A → Home ───────────────────────────────────────────────────────
  else if (destination == -1) {
    if (!turning && !waitForLine && sensorState == S1_OUT_S2_OUT) {
      if (count == 0) {
        doUturn();
        count = 1;
      } else if (count == 1) {
        forward(motorSpeed);
        delay(200);
        doLeftturn();
        count = 2;
      } else if (count == 2) {
        doUturn();
        stopMotors();
        position = 0;
        destination = 0;
        count = 0;
        sendClose();
        Serial.println("Arrived Home from A");
      }
    } else if (!turning) {
      lineTrace();
    }
  }

  // ── B → Home ───────────────────────────────────────────────────────
  else if (destination == -2) {
    if (!turning && !waitForLine && sensorState == S1_OUT_S2_OUT) {
      Serial.print("B→Home count: ");
      Serial.println(count);
      if (count == 0) {
        doUturn();
        count = 1;
      } else if (count == 1) {
        forward(motorSpeed);
        delay(400);
        doLeftturn();
        count = 2;
      } else if (count == 2) {
        turning = true;
        forward(motorSpeed);
        delay(200);
        turning = false;
        waitForLine = true;
        count = 3;
      } else if (count == 3) {
        forward(motorSpeed);
        delay(500);
        turning = false;
        waitForLine = true;
        count = 4;
      } else if (count == 4) {
        doUturn();
        stopMotors();
        position = 0;
        destination = 0;
        count = 0;
        sendClose();
        Serial.println("Arrived Home from B");
      }
    } else if (!turning) {
      lineTrace();
    }
  }
}