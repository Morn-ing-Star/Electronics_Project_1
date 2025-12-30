#include <TM1637Display.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define CLK 2
#define DIO 3
TM1637Display display(CLK, DIO);

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define BUZZER 4
#define BTN_START 6
#define BTN_RESET 7

// LED Pins
#define LED_RED 8
#define LED_GREEN 9

bool running = false;
bool paused = false;
bool focusMode = true; 
unsigned long lastUpdate = 0;
unsigned long lastMotivate = 0;
unsigned long motivateStart = 0;
bool showingMotivation = false;

int roundCount = 0;

// FOCUS & REST TIMES (in seconds)
int focusTime = 25 * 60;    // 25 minutes
int restTime  = 5 * 60;     // 5 minutes
int lastRest  = 30 * 60;    // last rest 30 minutes
int timerSeconds = focusTime;

String focusMotives[4] = {"Keep going!      ", "You got this!   ", "Don't be lazy!  ", "Stay sharp!     "};
String restMotives[4]  = {"Drink water     ", "Hungry?         ", "Good job!       ", "Stay calm!      "};

void beepShort() {
  tone(BUZZER, 2000, 150);
  delay(180);
}

void beepLong() {
  tone(BUZZER, 1500, 600);
  delay(650);
}

bool buttonPressed(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(40);
    if (digitalRead(pin) == LOW) return true;
  }
  return false;
}

void autoResetSystem() {
  beepShort();
  running = false;
  paused = false;
  focusMode = true;
  roundCount = 0;
  timerSeconds = focusTime;

  display.showNumberDecEx(0, 0, true, 4);
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Press to Start..");
  lcd.setCursor(0,1);
  lcd.print("    Nailah ^_^  ");

  // LEDs off in reset
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, LOW);
}

int getRestTime(int r) {
  if (r < 3) return restTime;
  else return lastRest;
}

void setup() {
  pinMode(BUZZER, OUTPUT);
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_RESET, INPUT_PULLUP);

  // LED setup
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);

  display.setBrightness(7);
  display.showNumberDec(0, true, 4, 0);

  lcd.init();
  lcd.backlight();

  autoResetSystem(); // initial message
}

void loop() {

  // RESET BUTTON
  if (buttonPressed(BTN_RESET)) {
    beepShort();
    autoResetSystem();
    delay(400);
  }

  // START / PAUSE BUTTON
  if (buttonPressed(BTN_START)) {
    delay(200);

    if (!running) {
      lcd.clear();
      lcd.print("Starting...");
      beepShort(); beepShort(); beepShort();

      running = true;
      paused = false;

      // Focus mode starts now message
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Focus mode starts");
      lcd.setCursor(0,1);
      lcd.print("now! Nailah!    "); // padded, fits 16x2
      delay(3000);

      // Then show "Focus Nailah!" for focus period
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Focus Nailah!   "); // padded
      lastMotivate = millis(); // reset motivation timer
      showingMotivation = false;

      // LED for focus mode
      digitalWrite(LED_RED, HIGH);
      digitalWrite(LED_GREEN, LOW);

    } else {
      paused = !paused;

      lcd.clear();
      if (paused) lcd.print("Paused -_-     "); // padded
      else {
        if (focusMode) lcd.print("Focus Nailah!   "); // padded
        else lcd.print("Rest Nailah     "); // padded
      }

      // LED behavior on pause
      if (paused) {
        digitalWrite(LED_RED, HIGH);
        digitalWrite(LED_GREEN, HIGH);
      } else {
        if (focusMode) {
          digitalWrite(LED_RED, HIGH);
          digitalWrite(LED_GREEN, LOW);
        } else {
          digitalWrite(LED_RED, LOW);
          digitalWrite(LED_GREEN, HIGH);
        }
      }
    }
  }

  if (running) {

    // Timer countdown (works even if paused, only decrease when not paused)
    if (!paused && millis() - lastUpdate >= 1000) {
      lastUpdate = millis();
      timerSeconds--;

      // Show MM:SS format on 4-digit display with colon
      int minutes = timerSeconds / 60;
      int seconds = timerSeconds % 60;
      int displayTime = minutes * 100 + seconds;
      display.showNumberDecEx(displayTime, 0b01000000, true, 4); // colon added

      if (timerSeconds <= 3 && timerSeconds > 0) beepShort();

      // TIME FINISHED
      if (timerSeconds == 0) {
        beepLong();

        // FOCUS DONE → GO REST
        if (focusMode) {
          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print("Time Up!       ");
          delay(1200);

          roundCount++;

          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print("Rest Nailah    "); // padded
          focusMode = false;

          timerSeconds = getRestTime(roundCount);
          lastMotivate = millis();
          showingMotivation = false;

          // LED update for Rest
          digitalWrite(LED_RED, LOW);
          digitalWrite(LED_GREEN, HIGH);
        }

        // REST DONE → CHECK ROUND END
        else {
          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print("Rest Over!     ");
          delay(1200);

          if (roundCount >= 3) {
            lcd.clear();
            lcd.setCursor(0,0);
            lcd.print("All Rounds Done!");
            lcd.setCursor(0,1);
            lcd.print("Nailah!         ");
            delay(2000);
            autoResetSystem();
          } else {
            // NEXT FOCUS
            lcd.clear();
            lcd.setCursor(0,0);
            lcd.print("Focus mode starts");
            lcd.setCursor(0,1);
            lcd.print("now! Nailah!    ");
            delay(3000);

            lcd.clear();
            lcd.setCursor(0,0);
            lcd.print("Focus Nailah!   "); // padded
            focusMode = true;
            timerSeconds = focusTime;
            lastMotivate = millis();
            showingMotivation = false;

            // LED update for Focus
            digitalWrite(LED_RED, HIGH);
            digitalWrite(LED_GREEN, LOW);
          }
        }
      }
    }

    // Motivational messages handling (non-blocking & pause-aware)
    if (!paused) { 
      if (focusMode) {
        if (!showingMotivation && millis() - lastMotivate >= 15000) {
          int idx = random(0,4);
          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print(focusMotives[idx]);
          motivateStart = millis();
          showingMotivation = true;
        }
        if (showingMotivation && millis() - motivateStart >= 4000) {
          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print("Focus Nailah!   ");
          lastMotivate = millis();
          showingMotivation = false;
        }
      } else { // Rest Mode
        if (!showingMotivation && millis() - lastMotivate >= 10000) {
          int idx = random(0,4);
          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print(restMotives[idx]);
          motivateStart = millis();
          showingMotivation = true;
        }
        if (showingMotivation && millis() - motivateStart >= 4000) {
          lcd.clear();
          lcd.setCursor(0,0);
          lcd.print("Rest Nailah     ");
          lastMotivate = millis();
          showingMotivation = false;
        }
      }
    }

  } else {
    if (!running) display.showNumberDecEx(0, 0, true, 4);
  }
}
