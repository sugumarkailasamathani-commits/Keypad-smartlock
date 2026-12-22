#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Servo.h>

// ---------- HARDWARE ----------
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo lockServo;

const int servoPin = 10;
const int buzzerPin = 11;

// ---------- KEYPAD ----------
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};

Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);

// ---------- SECURITY ----------
const String correctPIN = "1234";
String enteredPIN = "";

const int maxAttempts = 3;
int wrongAttempts = 0;

// ---------- TIMERS ----------
unsigned long unlockStartTime = 0;
unsigned long lockoutStartTime = 0;
unsigned long lastBuzzerTime = 0;

const unsigned long unlockDuration = 10000;
const unsigned long lockoutDuration = 15000;
const unsigned long buzzerInterval = 700;

// ---------- STATES ----------
enum LockState {
  LOCKED,
  ENTERING,
  UNLOCKED,
  LOCKOUT
};

LockState currentState = LOCKED;

// ---------- LCD FUNCTIONS ----------
void showLocked() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Door Locked");
  lcd.setCursor(0, 1);
  lcd.print("Enter PIN:");
}

void showEntering() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter PIN:");

  lcd.setCursor(0, 1);

  for (int i = 0; i < enteredPIN.length(); i++) {
    lcd.print('*');
  }
}

void showUnlocked() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Access Granted");
  lcd.setCursor(0, 1);
  lcd.print("Auto lock 10s");
}

void showLockout() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Too Many Attempts");
  lcd.setCursor(0, 1);
  lcd.print("Wait 15 seconds");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();

  lockServo.attach(servoPin);
  lockServo.write(0);

  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  currentState = LOCKED;
  showLocked();

  Serial.println("Smart Lock Started");
  Serial.println("State: LOCKED");
}

// ---------- LOOP ----------
void loop() {

  char key = keypad.getKey();

  switch (currentState) {

    // ---------- LOCKED ----------
    case LOCKED:

      if (key) {
        enteredPIN = "";
        currentState = ENTERING;

        Serial.println("State: ENTERING");

        if (key >= '0' && key <= '9') {
          enteredPIN += key;
        }

        showEntering();
      }

      break;

    // ---------- ENTERING ----------
    case ENTERING:

      if (key) {

        // Enter PIN digits
        if (key >= '0' && key <= '9') {

          if (enteredPIN.length() < 4) {
            enteredPIN += key;
            showEntering();
          }
        }

        // Clear PIN
        else if (key == '*') {

          enteredPIN = "";
          showEntering();

          Serial.println("PIN Cleared");
        }

        // Submit PIN
        else if (key == '#') {

          if (enteredPIN == correctPIN) {

            wrongAttempts = 0;

            currentState = UNLOCKED;
            unlockStartTime = millis();

            lockServo.write(90);

            // Success beep
            tone(buzzerPin, 1200, 200);

            showUnlocked();

            Serial.println("Correct PIN");
            Serial.println("State: UNLOCKED");
          }

          else {

            wrongAttempts++;

            Serial.println("Incorrect PIN");
            Serial.print("Wrong Attempts: ");
            Serial.println(wrongAttempts);

            enteredPIN = "";

            if (wrongAttempts >= maxAttempts) {

              currentState = LOCKOUT;

              lockoutStartTime = millis();
              lastBuzzerTime = lockoutStartTime;

              showLockout();

              Serial.println("State: LOCKOUT");
            }

            else {

              currentState = LOCKED;

              lcd.clear();
              lcd.setCursor(0, 0);
              lcd.print("Wrong PIN!");
              lcd.setCursor(0, 1);
              lcd.print("Try Again");

              Serial.println("State: LOCKED");
            }
          }
        }
      }

      break;

    // ---------- UNLOCKED ----------
    case UNLOCKED:

      if (millis() - unlockStartTime >= unlockDuration) {

        lockServo.write(0);

        noTone(buzzerPin);

        currentState = LOCKED;
        enteredPIN = "";

        showLocked();

        Serial.println("Auto Locked");
        Serial.println("State: LOCKED");
      }

      break;

    // ---------- LOCKOUT ----------
    case LOCKOUT:

      // Repeated buzzer alert
      if (millis() - lastBuzzerTime >= buzzerInterval) {

        tone(buzzerPin, 900, 200);

        lastBuzzerTime = millis();
      }

      // End lockout after 15 seconds
      if (millis() - lockoutStartTime >= lockoutDuration) {

        noTone(buzzerPin);

        wrongAttempts = 0;
        enteredPIN = "";

        currentState = LOCKED;

        showLocked();

        Serial.println("Lockout Finished");
        Serial.println("State: LOCKED");
      }

      break;
  }
}

