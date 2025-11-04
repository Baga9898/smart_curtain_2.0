#include <Servo.h>
#include <iarduino_IR_RX.h>

const int MAIN_SPINDEL_PIN    = 5;
const int PHOTORESIST_PIN     = A1;
const int IR_PIN              = 3;
const int MANUAL_MODE_LED_PIN = 8;

const int SPEED_MAX_CW  = 544;
const int SPEED_MAX_CCW = 2400;
const int SPEED_STOP   = (SPEED_MAX_CW + SPEED_MAX_CCW) / 2;

const int HIGHER_BUTTON_CODE      = 16754775;
const int LOWER_BUTTON_CODE       = 16769055;
const int SWITCH_MODE_BUTTON_CODE = 16761405;

const int LUXES_TO_LOWER_VALUE = 600;

int currentCounterValue     = 0;
const int MIN_COUNTER_VALUE = 0;
const int MAX_COUNTER_VALUE = 5000;

enum Mode { AUTO_MODE, MANUAL_MODE };
Mode currentMode = AUTO_MODE;

boolean moveToTop    = false;
boolean moveToBottom = false;

unsigned long previousBlinkTime = 0;
int blinkCount                  = 0;
boolean ledState                = false;

void handleAutoMode(int photoValue);
void handleManualMode();
void setServoValue(int angleValue);
void updateBlinking();
void lightBlinking(int times);
void getIrAction(int IR_VALUE);
void onMove(int buttonCode);
void switchMode();

Servo mainSpindel;
iarduino_IR_RX irPult(IR_PIN);

void setup() {
  pinMode(MANUAL_MODE_LED_PIN, OUTPUT);

  mainSpindel.attach(MAIN_SPINDEL_PIN);
  irPult.begin();
}

void loop() {
  int photoresistValue = analogRead(PHOTORESIST_PIN);

  if (irPult.check()) {
    getIrAction(irPult.data);
  }

  if (currentMode == AUTO_MODE) {
    handleAutoMode(photoresistValue);
  } else {
    handleManualMode();
  }

  updateBlinking();

  delay(1);
}

void handleAutoMode(int photoValue) {
  if (photoValue < LUXES_TO_LOWER_VALUE && currentCounterValue < MAX_COUNTER_VALUE) {
    setServoValue(SPEED_MAX_CW);
    currentCounterValue++;
  } else if (photoValue > LUXES_TO_LOWER_VALUE && currentCounterValue > MIN_COUNTER_VALUE) {
    setServoValue(SPEED_MAX_CCW);
    currentCounterValue--;
  } else {
    setServoValue(SPEED_STOP);
  }
}

void handleManualMode() {
  if (moveToBottom && currentCounterValue > MIN_COUNTER_VALUE) {
    setServoValue(SPEED_MAX_CCW);
    currentCounterValue--;
  } else if (moveToTop && currentCounterValue < MAX_COUNTER_VALUE) {
    setServoValue(SPEED_MAX_CW);
    currentCounterValue++;
  } else {
    setServoValue(SPEED_STOP);
    if (currentCounterValue == MIN_COUNTER_VALUE || currentCounterValue == MAX_COUNTER_VALUE) {
      moveToBottom = false;
      moveToTop = false;
    }
  }
}

void setServoValue(int angleValue) {
  mainSpindel.write(angleValue);
}

void updateBlinking() {
  if (blinkCount > 0) {
    unsigned long currentTime = millis();
    if (currentTime - previousBlinkTime >= 100) {
      ledState = !ledState;
      digitalWrite(MANUAL_MODE_LED_PIN, ledState);
      previousBlinkTime = currentTime;
      
      if (!ledState) {
        blinkCount--;
      }
    }
  }

  if (blinkCount == 0 && currentMode == MANUAL_MODE) {
    digitalWrite(MANUAL_MODE_LED_PIN, HIGH);
  }
}

void lightBlinking(int times) {
  blinkCount = times * 2;
  ledState = false;
  digitalWrite(MANUAL_MODE_LED_PIN, LOW);
}

void getIrAction(int IR_VALUE) {
  switch (IR_VALUE) {
    case HIGHER_BUTTON_CODE:
    case LOWER_BUTTON_CODE:
      if (currentMode == AUTO_MODE) {
        lightBlinking(3);
      } else {
        onMove(IR_VALUE);
      }
      break;
    case SWITCH_MODE_BUTTON_CODE:
      switchMode();
      break;
    default:
      lightBlinking(5);
      break;
  }
}

void onMove(int buttonCode) {
  if (buttonCode == HIGHER_BUTTON_CODE) {
    if (currentCounterValue == MAX_COUNTER_VALUE) {
      lightBlinking(2);
    } else {
      moveToBottom = false;
      moveToTop = true;
    }
  } else if (buttonCode == LOWER_BUTTON_CODE) {
    if (currentCounterValue == MIN_COUNTER_VALUE) {
      lightBlinking(2);
    } else {
      moveToTop = false;
      moveToBottom = true;
    }
  }
}

void switchMode() {
  if (currentMode == MANUAL_MODE) {
    digitalWrite(MANUAL_MODE_LED_PIN, LOW);
    currentMode = AUTO_MODE;
  } else if (currentMode == AUTO_MODE) {
    digitalWrite(MANUAL_MODE_LED_PIN, HIGH);
    currentMode = MANUAL_MODE;
  }
}
