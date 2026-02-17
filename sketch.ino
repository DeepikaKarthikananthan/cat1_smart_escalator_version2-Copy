/*
=====================================================
SMART ESCALATOR SYSTEM v8.0 - TWO INDEPENDENT SYSTEMS
+ UP ESCALATOR: Own LCD, Keypad, Pot, Encoder, Matrix, Motor
+ DOWN ESCALATOR: Own LCD, Keypad, Pot, Encoder, Matrix, Motor
+ ZERO INTERACTION between systems
+ Each operates 100% independently

MODIFICATIONS:
1. Rotary Encoder Controls Direction:
   - UP Escalator: Anti-clockwise rotation queues DOWN direction
   - DOWN Escalator: Clockwise rotation queues UP direction
2. Key 'C' = EMERGENCY STOP (immediate halt)
3. Overload = new passenger DENIED, escalator keeps running
=====================================================
*/

#include <LedControl.h>
#include <Keypad.h>
#include <Stepper.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/////////////////////////////////////////////////////
// UP ESCALATOR - LCD
/////////////////////////////////////////////////////

LiquidCrystal_I2C lcdUp(0x27, 16, 2);

void displayLCDUp(String line1, String line2) {
  lcdUp.clear();
  lcdUp.setCursor(0, 0);
  lcdUp.print(line1);
  lcdUp.setCursor(0, 1);
  lcdUp.print(line2);
  delay(100);
}

/////////////////////////////////////////////////////
// DOWN ESCALATOR - LCD
/////////////////////////////////////////////////////

LiquidCrystal_I2C lcdDown(0x26, 16, 2);

void displayLCDDown(String line1, String line2) {
  lcdDown.clear();
  lcdDown.setCursor(0, 0);
  lcdDown.print(line1);
  lcdDown.setCursor(0, 1);
  lcdDown.print(line2);
  delay(100);
}

/////////////////////////////////////////////////////
// UP ESCALATOR - LED MATRIX
/////////////////////////////////////////////////////

#define DIN_UP 11
#define CLK_UP 13
#define CS_UP 10

LedControl lcUp = LedControl(DIN_UP, CLK_UP, CS_UP, 1);

/////////////////////////////////////////////////////
// DOWN ESCALATOR - LED MATRIX
/////////////////////////////////////////////////////

#define DIN_DOWN 38
#define CLK_DOWN 40
#define CS_DOWN 42

LedControl lcDown = LedControl(DIN_DOWN, CLK_DOWN, CS_DOWN, 1);

/////////////////////////////////////////////////////
// LED MATRIX ICONS
/////////////////////////////////////////////////////

byte UP_ARROW[8] = {
  B00011000,
  B00111100,
  B01111110,
  B00011000,
  B00011000,
  B00011000,
  B00011000,
  B00000000
};

byte DOWN_ARROW[8] = {
  B00011000,
  B00011000,
  B00011000,
  B00011000,
  B01111110,
  B00111100,
  B00011000,
  B00000000
};

byte STOP_ICON[8] = {
  B00000000,
  B01111110,
  B01111110,
  B01111110,
  B01111110,
  B01111110,
  B01111110,
  B00000000
};

byte OVERLOAD_ICON[8] = {
  B00011000,
  B00111100,
  B01111110,
  B01111110,
  B01111110,
  B00111100,
  B00011000,
  B00000000
};

void showIconUp(byte img[8]) {
  for (int i = 0; i < 8; i++) {
    lcUp.setRow(0, i, img[i]);
  }
}

void showIconDown(byte img[8]) {
  for (int i = 0; i < 8; i++) {
    lcDown.setRow(0, i, img[i]);
  }
}

/////////////////////////////////////////////////////
// UP ESCALATOR - KEYPAD
/////////////////////////////////////////////////////

const byte ROWS_UP = 4;
const byte COLS_UP = 4;

char keysUp[ROWS_UP][COLS_UP] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPinsUp[ROWS_UP] = {22, 23, 24, 25};
byte colPinsUp[COLS_UP] = {26, 27, 28, 29};

Keypad keypadUp = Keypad(makeKeymap(keysUp), rowPinsUp, colPinsUp, ROWS_UP, COLS_UP);

/////////////////////////////////////////////////////
// DOWN ESCALATOR - KEYPAD
/////////////////////////////////////////////////////

const byte ROWS_DOWN = 4;
const byte COLS_DOWN = 4;

char keysDown[ROWS_DOWN][COLS_DOWN] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPinsDown[ROWS_DOWN] = {30, 31, 32, 33};
byte colPinsDown[COLS_DOWN] = {34, 35, 36, 37};

Keypad keypadDown = Keypad(makeKeymap(keysDown), rowPinsDown, colPinsDown, ROWS_DOWN, COLS_DOWN);

/////////////////////////////////////////////////////
// UP ESCALATOR - STEPPER MOTOR
/////////////////////////////////////////////////////

#define STEPS_PER_REV 500
Stepper motorUp(STEPS_PER_REV, 2, 3, 4, 5);
int motorUpSpeed = 60;

/////////////////////////////////////////////////////
// DOWN ESCALATOR - STEPPER MOTOR
/////////////////////////////////////////////////////

Stepper motorDown(STEPS_PER_REV, 6, 7, 8, 9);
int motorDownSpeed = 60;

/////////////////////////////////////////////////////
// UP ESCALATOR - POTENTIOMETER
/////////////////////////////////////////////////////

#define POT_UP_PIN A0
int minSpeed = 30;
int maxSpeed = 120;
int lastUpPotSpeed = 60;

unsigned long lastUpPotRead = 0;
unsigned long potReadInterval = 200;
unsigned long lastUpLockMsg = 0;

/////////////////////////////////////////////////////
// DOWN ESCALATOR - POTENTIOMETER
/////////////////////////////////////////////////////

#define POT_DOWN_PIN A1
int lastDownPotSpeed = 60;

unsigned long lastDownPotRead = 0;
unsigned long lastDownLockMsg = 0;

/////////////////////////////////////////////////////
// UP ESCALATOR - ROTARY ENCODER
/////////////////////////////////////////////////////

#define ENCODER_UP_CLK 44
#define ENCODER_UP_DT 46
#define ENCODER_UP_SW 48

int lastStateCLKUp;

/////////////////////////////////////////////////////
// DOWN ESCALATOR - ROTARY ENCODER
/////////////////////////////////////////////////////

#define ENCODER_DOWN_CLK 45
#define ENCODER_DOWN_DT 47
#define ENCODER_DOWN_SW 49

int lastStateCLKDown;

/////////////////////////////////////////////////////
// UP ESCALATOR - DATA
/////////////////////////////////////////////////////

#define MAX_PASSENGERS 15
#define STEPS_PER_PASSENGER 200
#define MAX_CAPACITY 500.0
#define OVERLOAD_THRESHOLD 450.0

struct Passenger {
  int weight;
  int stepsTraveled;
  bool active;
  int passengerId;
};

Passenger upPassengers[MAX_PASSENGERS];
int upTotalPassengers = 0;
float upTotalWeight = 0;
int upNextPassengerId = 1;
int upTrafficCount = 0;
int upExitedCount = 0;
int upPeakCount = 0;
bool upRunning = false;
bool upOverloaded = false;
bool upEmergencyStop = false;

// Motor position and direction
long upMotorPosition = 0;
int upCurrentDirection = 1;  // 1 = UP, -1 = DOWN
int upRequestedDirection = 1;
bool upDirectionChangeRequested = false;

/////////////////////////////////////////////////////
// DOWN ESCALATOR - DATA
/////////////////////////////////////////////////////

Passenger downPassengers[MAX_PASSENGERS];
int downTotalPassengers = 0;
float downTotalWeight = 0;
int downNextPassengerId = 1;
int downTrafficCount = 0;
int downExitedCount = 0;
int downPeakCount = 0;
bool downRunning = false;
bool downOverloaded = false;
bool downEmergencyStop = false;

// Motor position and direction
long downMotorPosition = 0;
int downCurrentDirection = -1;  // 1 = UP, -1 = DOWN
int downRequestedDirection = -1;
bool downDirectionChangeRequested = false;

/////////////////////////////////////////////////////
// UP ESCALATOR - POTENTIOMETER
/////////////////////////////////////////////////////

void readPotUp() {
  unsigned long currentTime = millis();
  
  if (upTotalPassengers > 0) {
    int potValue = analogRead(POT_UP_PIN);
    int newSpeed = map(potValue, 0, 1023, minSpeed, maxSpeed);
    if (abs(newSpeed - lastUpPotSpeed) > 5) {
      if (currentTime - lastUpLockMsg > 3000) {
        lastUpLockMsg = currentTime;
        Serial.println(F("[UP] SPEED LOCKED!"));
        displayLCDUp("SPEED LOCKED!", "Passengers on");
        delay(1500);
      }
      lastUpPotSpeed = newSpeed;
    }
    return;
  }
  
  if (currentTime - lastUpPotRead < potReadInterval) return;
  lastUpPotRead = currentTime;
  
  int potValue = analogRead(POT_UP_PIN);
  int newSpeed = map(potValue, 0, 1023, minSpeed, maxSpeed);
  
  if (abs(newSpeed - lastUpPotSpeed) > 3) {
    lastUpPotSpeed = newSpeed;
    motorUpSpeed = newSpeed;
    motorUp.setSpeed(motorUpSpeed);
    
    Serial.print(F("[UP] Speed: "));
    Serial.print(motorUpSpeed);
    Serial.println(F(" RPM"));
    
    displayLCDUp("UP Speed:", String(motorUpSpeed) + " RPM");
    delay(800);
    displayLCDUp("UP Ready", "Add passengers");
  }
}

/////////////////////////////////////////////////////
// DOWN ESCALATOR - POTENTIOMETER
/////////////////////////////////////////////////////

void readPotDown() {
  unsigned long currentTime = millis();
  
  if (downTotalPassengers > 0) {
    int potValue = analogRead(POT_DOWN_PIN);
    int newSpeed = map(potValue, 0, 1023, minSpeed, maxSpeed);
    if (abs(newSpeed - lastDownPotSpeed) > 5) {
      if (currentTime - lastDownLockMsg > 3000) {
        lastDownLockMsg = currentTime;
        Serial.println(F("[DOWN] SPEED LOCKED!"));
        displayLCDDown("SPEED LOCKED!", "Passengers on");
        delay(1500);
      }
      lastDownPotSpeed = newSpeed;
    }
    return;
  }
  
  if (currentTime - lastDownPotRead < potReadInterval) return;
  lastDownPotRead = currentTime;
  
  int potValue = analogRead(POT_DOWN_PIN);
  int newSpeed = map(potValue, 0, 1023, minSpeed, maxSpeed);
  
  if (abs(newSpeed - lastDownPotSpeed) > 3) {
    lastDownPotSpeed = newSpeed;
    motorDownSpeed = newSpeed;
    motorDown.setSpeed(motorDownSpeed);
    
    Serial.print(F("[DOWN] Speed: "));
    Serial.print(motorDownSpeed);
    Serial.println(F(" RPM"));
    
    displayLCDDown("DOWN Speed:", String(motorDownSpeed) + " RPM");
    delay(800);
    displayLCDDown("DOWN Ready", "Add passengers");
  }
}

/////////////////////////////////////////////////////
// UP ESCALATOR - ENCODER (Direction Control)
/////////////////////////////////////////////////////

void readEncoderUp() {
  int currentCLK = digitalRead(ENCODER_UP_CLK);
  
  if (currentCLK != lastStateCLKUp && currentCLK == LOW) {
    int dtValue = digitalRead(ENCODER_UP_DT);
    
    // Anti-clockwise rotation (DT is LOW when CLK goes LOW)
    if (dtValue == LOW) {
      Serial.println(F("[UP] Encoder: Anti-clockwise -> Queue DOWN"));
      handleUpDirectionChange(-1);
    }
    // Clockwise rotation (DT is HIGH when CLK goes LOW)
    else {
      Serial.println(F("[UP] Encoder: Clockwise -> Queue UP"));
      handleUpDirectionChange(1);
    }
  }
  
  lastStateCLKUp = currentCLK;
}

/////////////////////////////////////////////////////
// DOWN ESCALATOR - ENCODER (Direction Control)
/////////////////////////////////////////////////////

void readEncoderDown() {
  int currentCLK = digitalRead(ENCODER_DOWN_CLK);
  
  if (currentCLK != lastStateCLKDown && currentCLK == LOW) {
    int dtValue = digitalRead(ENCODER_DOWN_DT);
    
    // Clockwise rotation (DT is HIGH when CLK goes LOW)
    if (dtValue == HIGH) {
      Serial.println(F("[DOWN] Encoder: Clockwise -> Queue UP"));
      handleDownDirectionChange(1);
    }
    // Anti-clockwise rotation (DT is LOW when CLK goes LOW)
    else {
      Serial.println(F("[DOWN] Encoder: Anti-clockwise -> Queue DOWN"));
      handleDownDirectionChange(-1);
    }
  }
  
  lastStateCLKDown = currentCLK;
}

/////////////////////////////////////////////////////
// UP ESCALATOR - FUNCTIONS
/////////////////////////////////////////////////////

void initUpPassengers() {
  for (int i = 0; i < MAX_PASSENGERS; i++) {
    upPassengers[i].weight = 0;
    upPassengers[i].stepsTraveled = 0;
    upPassengers[i].active = false;
    upPassengers[i].passengerId = 0;
  }
  upTotalPassengers = 0;
  upTotalWeight = 0;
}

bool addUpPassenger(int weight) {
  if (upEmergencyStop) {
    Serial.println(F("[UP] EMERGENCY STOP ACTIVE - Cannot add passengers"));
    displayLCDUp("EMERGENCY STOP", "Press * to resume");
    delay(1500);
    return false;
  }

  // ── OVERLOAD: deny the new passenger, escalator keeps running ──
  if (upTotalWeight + weight > MAX_CAPACITY) {
    Serial.println(F("[UP] OVERLOAD! New passenger DENIED. Escalator continues."));
    displayLCDUp("UP DENIED!", String(weight) + "kg over limit");
    delay(2000);
    // Restore running status display — DO NOT stop the motor
    if (upRunning) {
      displayLCDUp("UP Running", String(upTotalPassengers) + "p/" + String((int)upTotalWeight) + "kg");
    } else {
      displayLCDUp("UP Ready", "Add passengers");
    }
    return false;   // <-- upOverloaded flag NOT set; motor keeps going
  }

  if (upTotalWeight + weight > OVERLOAD_THRESHOLD) {
    displayLCDUp("UP WARNING!", "Near weight limit");
    delay(1000);
  }

  for (int i = 0; i < MAX_PASSENGERS; i++) {
    if (!upPassengers[i].active) {
      upPassengers[i].weight = weight;
      upPassengers[i].stepsTraveled = 0;
      upPassengers[i].active = true;
      upPassengers[i].passengerId = upNextPassengerId++;
      upTotalPassengers++;
      upTotalWeight += weight;
      upTrafficCount++;
      if (upTotalPassengers > upPeakCount) upPeakCount = upTotalPassengers;
      
      displayLCDUp("UP P" + String(upPassengers[i].passengerId) + " Board",
                   String(weight) + "kg T:" + String((int)upTotalWeight));
      delay(1500);
      
      Serial.print(F("[UP] P"));
      Serial.print(upPassengers[i].passengerId);
      Serial.println(F(" BOARDED"));
      
      return true;
    }
  }
  return false;
}

void updateUpPassengers() {
  for (int i = 0; i < MAX_PASSENGERS; i++) {
    if (upPassengers[i].active) {
      upPassengers[i].stepsTraveled++;
      
      if (upPassengers[i].stepsTraveled >= STEPS_PER_PASSENGER) {
        Serial.print(F("[UP] P"));
        Serial.print(upPassengers[i].passengerId);
        Serial.print(F(" REACHED "));
        Serial.println(upCurrentDirection == 1 ? "TOP" : "BOTTOM");
        
        displayLCDUp("UP P" + String(upPassengers[i].passengerId) + " REACHED!",
                     String(upPassengers[i].weight) + "kg Exit");
        delay(1000);
        
        upTotalWeight -= upPassengers[i].weight;
        upPassengers[i].active = false;
        upPassengers[i].weight = 0;
        upPassengers[i].stepsTraveled = 0;
        upPassengers[i].passengerId = 0;
        upTotalPassengers--;
        upExitedCount++;
      }
    }
  }
}

void handleUpDirectionChange(int newDirection) {
  if (newDirection == upCurrentDirection) {
    Serial.println(F("[UP] Already in this direction"));
    displayLCDUp("UP: Already", newDirection == 1 ? "going UP" : "going DOWN");
    delay(1500);
    return;
  }
  
  if (upTotalPassengers > 0) {
    upDirectionChangeRequested = true;
    upRequestedDirection = newDirection;
    
    Serial.print(F("[UP] Direction change queued: "));
    Serial.println(newDirection == 1 ? "UP" : "DOWN");
    Serial.print(F("[UP] Waiting for "));
    Serial.print(upTotalPassengers);
    Serial.println(F(" passengers to exit"));
    
    displayLCDUp("UP: Wait for", String(upTotalPassengers) + " to exit");
    delay(2000);
    displayLCDUp("Queued: " + String(newDirection == 1 ? "UP" : "DOWN"),
                 String(upTotalPassengers) + " passengers");
    delay(2000);
  } else {
    upCurrentDirection = newDirection;
    Serial.print(F("[UP] Direction changed: "));
    Serial.println(newDirection == 1 ? "UP" : "DOWN");
    
    displayLCDUp("UP Direction:", newDirection == 1 ? "UP" : "DOWN");
    delay(1500);
    displayLCDUp("UP Ready", "Add passengers");
  }
}

/////////////////////////////////////////////////////
// DOWN ESCALATOR - FUNCTIONS
/////////////////////////////////////////////////////

void initDownPassengers() {
  for (int i = 0; i < MAX_PASSENGERS; i++) {
    downPassengers[i].weight = 0;
    downPassengers[i].stepsTraveled = 0;
    downPassengers[i].active = false;
    downPassengers[i].passengerId = 0;
  }
  downTotalPassengers = 0;
  downTotalWeight = 0;
}

bool addDownPassenger(int weight) {
  if (downEmergencyStop) {
    Serial.println(F("[DOWN] EMERGENCY STOP ACTIVE - Cannot add passengers"));
    displayLCDDown("EMERGENCY STOP", "Press * to resume");
    delay(1500);
    return false;
  }

  // ── OVERLOAD: deny the new passenger, escalator keeps running ──
  if (downTotalWeight + weight > MAX_CAPACITY) {
    Serial.println(F("[DOWN] OVERLOAD! New passenger DENIED. Escalator continues."));
    displayLCDDown("DN DENIED!", String(weight) + "kg over limit");
    delay(2000);
    // Restore running status display — DO NOT stop the motor
    if (downRunning) {
      displayLCDDown("DN Running", String(downTotalPassengers) + "p/" + String((int)downTotalWeight) + "kg");
    } else {
      displayLCDDown("DOWN Ready", "Add passengers");
    }
    return false;   // <-- downOverloaded flag NOT set; motor keeps going
  }

  if (downTotalWeight + weight > OVERLOAD_THRESHOLD) {
    displayLCDDown("DOWN WARNING!", "Near weight limit");
    delay(1000);
  }

  for (int i = 0; i < MAX_PASSENGERS; i++) {
    if (!downPassengers[i].active) {
      downPassengers[i].weight = weight;
      downPassengers[i].stepsTraveled = 0;
      downPassengers[i].active = true;
      downPassengers[i].passengerId = downNextPassengerId++;
      downTotalPassengers++;
      downTotalWeight += weight;
      downTrafficCount++;
      if (downTotalPassengers > downPeakCount) downPeakCount = downTotalPassengers;
      
      displayLCDDown("DN P" + String(downPassengers[i].passengerId) + " Board",
                     String(weight) + "kg T:" + String((int)downTotalWeight));
      delay(1500);
      
      Serial.print(F("[DOWN] P"));
      Serial.print(downPassengers[i].passengerId);
      Serial.println(F(" BOARDED"));
      
      return true;
    }
  }
  return false;
}

void updateDownPassengers() {
  for (int i = 0; i < MAX_PASSENGERS; i++) {
    if (downPassengers[i].active) {
      downPassengers[i].stepsTraveled++;
      
      if (downPassengers[i].stepsTraveled >= STEPS_PER_PASSENGER) {
        Serial.print(F("[DOWN] P"));
        Serial.print(downPassengers[i].passengerId);
        Serial.print(F(" REACHED "));
        Serial.println(downCurrentDirection == 1 ? "TOP" : "BOTTOM");
        
        displayLCDDown("DN P" + String(downPassengers[i].passengerId) + " REACHED!",
                       String(downPassengers[i].weight) + "kg Exit");
        delay(1000);
        
        downTotalWeight -= downPassengers[i].weight;
        downPassengers[i].active = false;
        downPassengers[i].weight = 0;
        downPassengers[i].stepsTraveled = 0;
        downPassengers[i].passengerId = 0;
        downTotalPassengers--;
        downExitedCount++;
      }
    }
  }
}

void handleDownDirectionChange(int newDirection) {
  if (newDirection == downCurrentDirection) {
    Serial.println(F("[DOWN] Already in this direction"));
    displayLCDDown("DOWN: Already", newDirection == 1 ? "going UP" : "going DOWN");
    delay(1500);
    return;
  }
  
  if (downTotalPassengers > 0) {
    downDirectionChangeRequested = true;
    downRequestedDirection = newDirection;
    
    Serial.print(F("[DOWN] Direction change queued: "));
    Serial.println(newDirection == 1 ? "UP" : "DOWN");
    Serial.print(F("[DOWN] Waiting for "));
    Serial.print(downTotalPassengers);
    Serial.println(F(" passengers to exit"));
    
    displayLCDDown("DOWN: Wait for", String(downTotalPassengers) + " to exit");
    delay(2000);
    displayLCDDown("Queued: " + String(newDirection == 1 ? "UP" : "DOWN"),
                   String(downTotalPassengers) + " passengers");
    delay(2000);
  } else {
    downCurrentDirection = newDirection;
    Serial.print(F("[DOWN] Direction changed: "));
    Serial.println(newDirection == 1 ? "UP" : "DOWN");
    
    displayLCDDown("DOWN Direction:", newDirection == 1 ? "UP" : "DOWN");
    delay(1500);
    displayLCDDown("DOWN Ready", "Add passengers");
  }
}

/////////////////////////////////////////////////////
// UP ESCALATOR - KEYPAD
/////////////////////////////////////////////////////

void handleKeypadUp() {
  char key = keypadUp.getKey();
  if (key == NO_KEY) return;

  Serial.print(F("[UP] Key: "));
  Serial.println(key);

  if (key >= '0' && key <= '9') {
    int weight = (key - '0') * 10;
    if (addUpPassenger(weight)) {
      if (!upRunning && upTotalPassengers > 0 && !upEmergencyStop) {
        upRunning = true;
        Serial.println(F("[UP] STARTED"));
        displayLCDUp("UP Starting", String(upTotalPassengers) + " pass");
        delay(1000);
      }
    }
  }
  else if (key == 'A') {
    handleUpDirectionChange(1);
  }
  else if (key == 'B') {
    handleUpDirectionChange(-1);
  }
  else if (key == 'C') {
    // EMERGENCY STOP
    upRunning = false;
    upEmergencyStop = true;
    Serial.println(F("[UP] !!! EMERGENCY STOP !!!"));
    Serial.print(F("[UP] Passengers on board: "));
    Serial.println(upTotalPassengers);
    displayLCDUp("!EMERGENCY STOP!", String(upTotalPassengers) + " on board");
    delay(3000);
    displayLCDUp("STOPPED", "Press * to resume");
  }
  else if (key == '*') {
    if (upEmergencyStop) {
      upEmergencyStop = false;
      Serial.println(F("[UP] Emergency stop cleared"));
      displayLCDUp("UP: E-Stop clear", "Resuming...");
      delay(1500);
      if (upTotalPassengers > 0) {
        upRunning = true;
        displayLCDUp("UP Running", String(upTotalPassengers) + "p/" + String((int)upTotalWeight) + "kg");
      } else {
        displayLCDUp("UP Ready", "Add passengers");
      }
    }
  }
  else if (key == '#') {
    initUpPassengers();
    upRunning = false;
    upOverloaded = false;
    upEmergencyStop = false;
    upTrafficCount = 0;
    upExitedCount = 0;
    upPeakCount = 0;
    upNextPassengerId = 1;
    upMotorPosition = 0;
    upCurrentDirection = 1;
    upDirectionChangeRequested = false;
    Serial.println(F("[UP] RESET - Motor position reset to 0"));
    displayLCDUp("UP RESET", "Motor @ 0");
    delay(1500);
    displayLCDUp("UP Ready", "Add passengers");
  }
  else if (key == 'D') {
    Serial.println(F("[UP] === STATS ==="));
    Serial.print(F("Total: "));   Serial.print(upTrafficCount);
    Serial.print(F(" On: "));     Serial.print(upTotalPassengers);
    Serial.print(F(" Exit: "));   Serial.print(upExitedCount);
    Serial.print(F(" Peak: "));   Serial.println(upPeakCount);
    Serial.print(F("Motor Pos: ")); Serial.print(upMotorPosition);
    Serial.print(F(" Dir: "));    Serial.println(upCurrentDirection == 1 ? "UP" : "DOWN");
    
    displayLCDUp("UP T:" + String(upTrafficCount) + " On:" + String(upTotalPassengers),
                 "Pos:" + String(upMotorPosition) + " " + String(upCurrentDirection == 1 ? "UP" : "DN"));
    delay(3000);
    displayLCDUp("UP: " + String(upTotalPassengers) + "p/" + String((int)upTotalWeight) + "kg",
                 "Speed:" + String(motorUpSpeed));
  }
}

/////////////////////////////////////////////////////
// DOWN ESCALATOR - KEYPAD
/////////////////////////////////////////////////////

void handleKeypadDown() {
  char key = keypadDown.getKey();
  if (key == NO_KEY) return;

  Serial.print(F("[DOWN] Key: "));
  Serial.println(key);

  if (key >= '0' && key <= '9') {
    int weight = (key - '0') * 10;
    if (addDownPassenger(weight)) {
      if (!downRunning && downTotalPassengers > 0 && !downEmergencyStop) {
        downRunning = true;
        Serial.println(F("[DOWN] STARTED"));
        displayLCDDown("DOWN Starting", String(downTotalPassengers) + " pass");
        delay(1000);
      }
    }
  }
  else if (key == 'A') {
    handleDownDirectionChange(1);
  }
  else if (key == 'B') {
    handleDownDirectionChange(-1);
  }
  else if (key == 'C') {
    // EMERGENCY STOP
    downRunning = false;
    downEmergencyStop = true;
    Serial.println(F("[DOWN] !!! EMERGENCY STOP !!!"));
    Serial.print(F("[DOWN] Passengers on board: "));
    Serial.println(downTotalPassengers);
    displayLCDDown("!EMERGENCY STOP!", String(downTotalPassengers) + " on board");
    delay(3000);
    displayLCDDown("STOPPED", "Press * to resume");
  }
  else if (key == '*') {
    if (downEmergencyStop) {
      downEmergencyStop = false;
      Serial.println(F("[DOWN] Emergency stop cleared"));
      displayLCDDown("DN: E-Stop clear", "Resuming...");
      delay(1500);
      if (downTotalPassengers > 0) {
        downRunning = true;
        displayLCDDown("DN Running", String(downTotalPassengers) + "p/" + String((int)downTotalWeight) + "kg");
      } else {
        displayLCDDown("DOWN Ready", "Add passengers");
      }
    }
  }
  else if (key == '#') {
    initDownPassengers();
    downRunning = false;
    downOverloaded = false;
    downEmergencyStop = false;
    downTrafficCount = 0;
    downExitedCount = 0;
    downPeakCount = 0;
    downNextPassengerId = 1;
    downMotorPosition = 0;
    downCurrentDirection = -1;
    downDirectionChangeRequested = false;
    Serial.println(F("[DOWN] RESET - Motor position reset to 0"));
    displayLCDDown("DOWN RESET", "Motor @ 0");
    delay(1500);
    displayLCDDown("DOWN Ready", "Add passengers");
  }
  else if (key == 'D') {
    Serial.println(F("[DOWN] === STATS ==="));
    Serial.print(F("Total: "));   Serial.print(downTrafficCount);
    Serial.print(F(" On: "));     Serial.print(downTotalPassengers);
    Serial.print(F(" Exit: "));   Serial.print(downExitedCount);
    Serial.print(F(" Peak: "));   Serial.println(downPeakCount);
    Serial.print(F("Motor Pos: ")); Serial.print(downMotorPosition);
    Serial.print(F(" Dir: "));    Serial.println(downCurrentDirection == 1 ? "UP" : "DOWN");
    
    displayLCDDown("DN T:" + String(downTrafficCount) + " On:" + String(downTotalPassengers),
                   "Pos:" + String(downMotorPosition) + " " + String(downCurrentDirection == 1 ? "UP" : "DN"));
    delay(3000);
    displayLCDDown("DN: " + String(downTotalPassengers) + "p/" + String((int)downTotalWeight) + "kg",
                   "Speed:" + String(motorDownSpeed));
  }
}

/////////////////////////////////////////////////////
// MOTOR CONTROL
/////////////////////////////////////////////////////

unsigned long lastUpStep = 0;
unsigned long lastDownStep = 0;
unsigned long motorStepInterval = 50;

void updateMotors() {
  unsigned long currentTime = millis();
  
  // UP escalator — runs as long as there are passengers, not in e-stop
  // Note: upOverloaded flag is never set now, so it is never a blocker
  if (upRunning && upTotalPassengers > 0 && !upEmergencyStop) {
    if (currentTime - lastUpStep >= motorStepInterval) {
      lastUpStep = currentTime;
      motorUp.step(upCurrentDirection);
      upMotorPosition += upCurrentDirection;
      updateUpPassengers();
      
      if (upTotalPassengers == 0) {
        upRunning = false;
        Serial.println(F("[UP] ALL REACHED"));
        upMotorPosition = 0;
        Serial.println(F("[UP] Motor position RESET to 0"));
        
        displayLCDUp("UP: All reached", "Motor reset");
        delay(1500);
        
        if (upDirectionChangeRequested) {
          upCurrentDirection = upRequestedDirection;
          upDirectionChangeRequested = false;
          Serial.print(F("[UP] Direction changed to: "));
          Serial.println(upCurrentDirection == 1 ? "UP" : "DOWN");
          displayLCDUp("UP Direction:", upCurrentDirection == 1 ? "UP" : "DOWN");
          delay(1500);
        }
        
        displayLCDUp("UP Ready", "Add passengers");
      }
    }
  }
  
  // DOWN escalator — same logic
  if (downRunning && downTotalPassengers > 0 && !downEmergencyStop) {
    if (currentTime - lastDownStep >= motorStepInterval) {
      lastDownStep = currentTime;
      motorDown.step(downCurrentDirection);
      downMotorPosition += downCurrentDirection;
      updateDownPassengers();
      
      if (downTotalPassengers == 0) {
        downRunning = false;
        Serial.println(F("[DOWN] ALL REACHED"));
        downMotorPosition = 0;
        Serial.println(F("[DOWN] Motor position RESET to 0"));
        
        displayLCDDown("DOWN: All reached", "Motor reset");
        delay(1500);
        
        if (downDirectionChangeRequested) {
          downCurrentDirection = downRequestedDirection;
          downDirectionChangeRequested = false;
          Serial.print(F("[DOWN] Direction changed to: "));
          Serial.println(downCurrentDirection == 1 ? "UP" : "DOWN");
          displayLCDDown("DOWN Direction:", downCurrentDirection == 1 ? "UP" : "DOWN");
          delay(1500);
        }
        
        displayLCDDown("DOWN Ready", "Add passengers");
      }
    }
  }
}

/////////////////////////////////////////////////////
// DISPLAY UPDATE
/////////////////////////////////////////////////////

unsigned long lastUpDisplay = 0;
unsigned long lastDownDisplay = 0;
unsigned long displayUpdateInterval = 100;

void updateDisplays() {
  unsigned long currentTime = millis();
  
  if (currentTime - lastUpDisplay >= displayUpdateInterval) {
    lastUpDisplay = currentTime;
    if (upEmergencyStop) {
      showIconUp(STOP_ICON);
    } else if (upRunning) {
      showIconUp(upCurrentDirection == 1 ? UP_ARROW : DOWN_ARROW);
    } else {
      showIconUp(STOP_ICON);
    }
  }
  
  if (currentTime - lastDownDisplay >= displayUpdateInterval) {
    lastDownDisplay = currentTime;
    if (downEmergencyStop) {
      showIconDown(STOP_ICON);
    } else if (downRunning) {
      showIconDown(downCurrentDirection == 1 ? UP_ARROW : DOWN_ARROW);
    } else {
      showIconDown(STOP_ICON);
    }
  }
}

/////////////////////////////////////////////////////
// SETUP
/////////////////////////////////////////////////////

void setup() {
  Serial.begin(115200);

  lcdUp.init();
  lcdUp.backlight();
  lcdUp.clear();
  displayLCDUp("UP ESCALATOR", "v8.0 Modified");

  lcdDown.init();
  lcdDown.backlight();
  lcdDown.clear();
  displayLCDDown("DOWN ESCALATOR", "v8.0 Modified");

  delay(2000);

  motorUp.setSpeed(motorUpSpeed);
  motorDown.setSpeed(motorDownSpeed);

  lcUp.shutdown(0, false);
  lcUp.setIntensity(0, 8);
  lcUp.clearDisplay(0);
  showIconUp(STOP_ICON);

  lcDown.shutdown(0, false);
  lcDown.setIntensity(0, 8);
  lcDown.clearDisplay(0);
  showIconDown(STOP_ICON);

  pinMode(ENCODER_UP_CLK, INPUT_PULLUP);
  pinMode(ENCODER_UP_DT, INPUT_PULLUP);
  pinMode(ENCODER_UP_SW, INPUT_PULLUP);
  lastStateCLKUp = digitalRead(ENCODER_UP_CLK);

  pinMode(ENCODER_DOWN_CLK, INPUT_PULLUP);
  pinMode(ENCODER_DOWN_DT, INPUT_PULLUP);
  pinMode(ENCODER_DOWN_SW, INPUT_PULLUP);
  lastStateCLKDown = digitalRead(ENCODER_DOWN_CLK);

  pinMode(POT_UP_PIN, INPUT);
  pinMode(POT_DOWN_PIN, INPUT);

  initUpPassengers();
  initDownPassengers();

  Serial.println(F("=========================================="));
  Serial.println(F("DUAL INDEPENDENT ESCALATOR SYSTEM v8.0"));
  Serial.println(F("- Overload: new passenger denied, motor runs"));
  Serial.println(F("- Key C: EMERGENCY STOP | Key *: Resume"));
  Serial.println(F("- Encoder UP anti-CW=DOWN | DN CW=UP"));
  Serial.println(F("=========================================="));

  displayLCDUp("UP Ready", "Add passengers");
  displayLCDDown("DOWN Ready", "Add passengers");
}

/////////////////////////////////////////////////////
// MAIN LOOP
/////////////////////////////////////////////////////

void loop() {
  readPotUp();
  readEncoderUp();
  handleKeypadUp();

  readPotDown();
  readEncoderDown();
  handleKeypadDown();

  updateMotors();
  updateDisplays();

  delay(5);
}