#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Servo.h>

// --- GLOBAL DECLARATIONS ---
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo lockServo;
const int servoPin = 10;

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
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  lockServo.attach(servoPin);
  lcd.print("System Ready");
}

void loop() {
  char key = keypad.getKey();
  
  if (key) {
    Serial.print("Pressed: ");
    Serial.println(key);
    
    lcd.setCursor(0, 1);
    lcd.print("Key: ");
    lcd.print(key);
    
    if (key == '#') {
      lcd.setCursor(8, 1);
      lcd.print("Unlocked");
      lockServo.write(90);
      delay(1000);
      lockServo.write(0);
      lcd.setCursor(8, 1);
      lcd.print("Locked  ");
    }
  }
}

