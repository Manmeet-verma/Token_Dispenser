#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int buttonPin = 4;
const int buzzerPin = 5;

int token = 0;
int totalTokens = 0;

bool lastState = HIGH;

bool breakMode = false;
bool offMode = false;

unsigned long breakStartTime = 0;
unsigned long offStartTime = 0;
unsigned long lastUpdate = 0;

const unsigned long breakDuration = 120000;   // 2 min
const unsigned long offDuration = 7200000;    // 2 hours

int animPos = 0;

// 🔔 buzzer control
unsigned long buzzerStartTime = 0;
unsigned long lastBeepTime = 0;
bool buzzerState = false;
bool buzzerActive = false;

void setup() {
  Serial.begin(115200);

  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);

  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();

  lcd.print("Token System");
  delay(2000);
  lcd.clear();
}

void loop() {
  unsigned long currentTime = millis();

  // 🔴 OFF MODE
  if (offMode) {

    // 🔔 BUZZER ONLY FOR 10 SECONDS
    if (buzzerActive) {
      if (currentTime - buzzerStartTime <= 10000) {  // 10 sec

        // FAST BEEP (200 ms)
        if (currentTime - lastBeepTime >= 200) {
          lastBeepTime = currentTime;
          buzzerState = !buzzerState;
          digitalWrite(buzzerPin, buzzerState);
        }

      } else {
        // Stop buzzer after 10 sec
        buzzerActive = false;
        digitalWrite(buzzerPin, LOW);
      }
    }

    unsigned long elapsed = currentTime - offStartTime;

    if (currentTime - lastUpdate >= 1000) {
      lastUpdate = currentTime;

      long remaining = (offDuration - elapsed) / 1000;

      lcd.setCursor(0, 0);
      lcd.print("SYSTEM OFF     ");

      lcd.setCursor(0, 1);
      lcd.print("Wait: ");
      lcd.print(remaining);
      lcd.print("s ");
    }

    // End OFF mode
    if (elapsed >= offDuration) {
      offMode = false;

      token = 0;
      totalTokens = 0;

      lcd.clear();
      lcd.print("System ON");
      delay(2000);
      lcd.clear();
    }

    return;
  }

  // 🔴 BREAK MODE
  if (breakMode) {
    unsigned long elapsed = currentTime - breakStartTime;

    if (currentTime - lastUpdate >= 1000) {
      lastUpdate = currentTime;

      int remaining = (breakDuration - elapsed) / 1000;

      lcd.setCursor(0, 0);
      lcd.print("Break Time     ");

      lcd.setCursor(0, 1);

      char bar[9] = "[      ]";
      if (animPos < 6) bar[1 + animPos] = '>';

      lcd.print(bar);
      lcd.print(" ");
      lcd.print(remaining);
      lcd.print("s ");

      animPos++;
      if (animPos > 5) animPos = 0;
    }

    if (elapsed >= breakDuration) {
      breakMode = false;
      token = 0;

      lcd.clear();
      lcd.print("Resume...");
      delay(1000);
      lcd.clear();
    }

    return;
  }

  // 🟢 NORMAL MODE
  bool currentState = digitalRead(buttonPin);

  if (lastState == HIGH && currentState == LOW) {
    token++;
    totalTokens++;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Token:");
    lcd.setCursor(0, 1);
    lcd.print(token);

    Serial.println(token);

    delay(300);

    // 🔥 AFTER 10 TOKENS → OFF MODE + BUZZER
    if (totalTokens >= 10) {
      offMode = true;
      offStartTime = millis();

      // 🔔 start buzzer
      buzzerStartTime = millis();
      lastBeepTime = 0;
      buzzerActive = true;

      lcd.clear();
      return;
    }

    // 🔥 AFTER 5 TOKENS → BREAK
    if (token >= 5) {
      breakMode = true;
      breakStartTime = millis();
      lastUpdate = 0;
      animPos = 0;

      lcd.clear();
    }
  }

  lastState = currentState;
}