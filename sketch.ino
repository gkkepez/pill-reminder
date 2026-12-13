#include <Wire.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>

RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---- Pins ----
const uint8_t PIN_BUZZER = 8;
const uint8_t PIN_LED    = 9;
const uint8_t PIN_TAKEN  = 2;   // "Taken" button (green)
const uint8_t PIN_SNOOZE = 3;   // "Snooze" button (yellow)

// ---- Settings ----
const bool DEMO_MODE = true;                     // true: first 2 meds ring 1 and 3 min after start
const unsigned long SNOOZE_MS        = 20000UL;  // snooze time (real use: 300000 = 5 min)
const unsigned long ALARM_TIMEOUT_MS = 30000UL;  // auto-snooze if no button is pressed
const uint8_t MAX_SNOOZE = 3;                    // after this many snoozes the dose is marked MISSED

struct Med {
  const char* name;
  uint8_t hour;
  uint8_t minute;
  int8_t lastDay;   // prevents ringing twice on the same day
};

Med meds[] = {
  {"Aspirin",     8,  0, -1},
  {"Vitamin D",  14, 30, -1},
  {"Antibiotic", 21,  0, -1}
};
const uint8_t MED_COUNT = sizeof(meds) / sizeof(meds[0]);

enum State { IDLE, ALARM, SNOOZED };
State state = IDLE;

int8_t activeMed = -1;
uint8_t snoozeCount = 0;
unsigned long alarmStart = 0, snoozeUntil = 0, lastBeep = 0;
bool beepOn = false;
int lastSecond = -1;
uint16_t takenTotal = 0, missedTotal = 0;

// ---------- Helper functions ----------
void printRow(uint8_t row, const char* text) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", text);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

void logEvent(const char* ev, const char* medName) {
  DateTime n = rtc.now();
  char t[12];
  snprintf(t, sizeof(t), "%02d:%02d:%02d", n.hour(), n.minute(), n.second());
  Serial.print(t);
  Serial.print(" | ");
  Serial.print(ev);
  Serial.print(" | ");
  Serial.println(medName);
}

bool pressed(uint8_t pin) {
  if (digitalRead(pin) == LOW) {
    delay(30);
    if (digitalRead(pin) == LOW) {
      while (digitalRead(pin) == LOW) { }   // wait for release
      return true;
    }
  }
  return false;
}

void stopAlarmOutputs() {
  noTone(PIN_BUZZER);
  digitalWrite(PIN_LED, LOW);
  beepOn = false;
}

void showAlarmScreen() {
  printRow(0, "MEDICINE TIME!");
  printRow(1, meds[activeMed].name);
}

void startAlarm(int8_t i) {
  activeMed = i;
  state = ALARM;
  alarmStart = millis();
  showAlarmScreen();
}

void showIdle(DateTime now) {
  char l1[17];
  snprintf(l1, sizeof(l1), "%02d:%02d:%02d  %02d/%02d",
           now.hour(), now.minute(), now.second(), now.day(), now.month());
  printRow(0, l1);

  // find the next upcoming medicine
  int cur = now.hour() * 60 + now.minute();
  int best = 0, bestDiff = 9999;
  for (uint8_t i = 0; i < MED_COUNT; i++) {
    int diff = meds[i].hour * 60 + meds[i].minute - cur;
    if (diff <= 0) diff += 1440;
    if (diff < bestDiff) { bestDiff = diff; best = i; }
  }

  char l2[17];
  if (now.second() % 10 < 5) {
    snprintf(l2, sizeof(l2), "Next: %02d:%02d", meds[best].hour, meds[best].minute);
  } else {
    snprintf(l2, sizeof(l2), "%s", meds[best].name);
  }
  printRow(1, l2);
}

void checkSchedule(DateTime now) {
  for (uint8_t i = 0; i < MED_COUNT; i++) {
    if (now.hour() == meds[i].hour &&
        now.minute() == meds[i].minute &&
        meds[i].lastDay != (int8_t)now.day()) {
      meds[i].lastDay = now.day();
      snoozeCount = 0;
      logEvent("ALARM", meds[i].name);
      startAlarm(i);
      return;
    }
  }
}

void doSnooze() {
  stopAlarmOutputs();
  snoozeCount++;
  if (snoozeCount > MAX_SNOOZE) {
    missedTotal++;
    logEvent("MISSED", meds[activeMed].name);
    printRow(0, "DOSE MISSED!");
    printRow(1, meds[activeMed].name);
    delay(2500);
    state = IDLE;
    lastSecond = -1;
    return;
  }
  logEvent("SNOOZED", meds[activeMed].name);
  char l2[17];
  snprintf(l2, sizeof(l2), "Retry: %d/%d", snoozeCount, MAX_SNOOZE);
  printRow(0, "Snoozed...");
  printRow(1, l2);
  snoozeUntil = millis() + SNOOZE_MS;
  state = SNOOZED;
}

void handleAlarm() {
  unsigned long ms = millis();

  // buzzer + LED blinking
  if (ms - lastBeep >= 400) {
    lastBeep = ms;
    beepOn = !beepOn;
    if (beepOn) tone(PIN_BUZZER, 1000); else noTone(PIN_BUZZER);
    digitalWrite(PIN_LED, beepOn ? HIGH : LOW);
  }

  if (pressed(PIN_TAKEN)) {
    stopAlarmOutputs();
    takenTotal++;
    logEvent("TAKEN", meds[activeMed].name);
    printRow(0, "Dose taken!");
    printRow(1, "Stay healthy :)");
    delay(2500);
    state = IDLE;
    lastSecond = -1;
    return;
  }

  if (pressed(PIN_SNOOZE) || (ms - alarmStart >= ALARM_TIMEOUT_MS)) {
    doSnooze();
  }
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(9600);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_TAKEN, INPUT_PULLUP);
  pinMode(PIN_SNOOZE, INPUT_PULLUP);

  lcd.init();
  lcd.backlight();

  if (!rtc.begin()) {
    printRow(0, "RTC not found!");
    while (true) { }
  }
  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  if (DEMO_MODE) {
    DateTime t = rtc.now();
    DateTime a = t + TimeSpan(0, 0, 1, 0);   // 1 minute from now
    DateTime b = t + TimeSpan(0, 0, 3, 0);   // 3 minutes from now
    meds[0].hour = a.hour(); meds[0].minute = a.minute();
    meds[1].hour = b.hour(); meds[1].minute = b.minute();
  }

  printRow(0, "Pill Reminder");
  printRow(1, "Starting...");
  Serial.println("Time | Event | Medicine");
  delay(1500);
  lcd.clear();
}

void loop() {
  DateTime now = rtc.now();

  switch (state) {
    case IDLE:
      checkSchedule(now);
      if (state == IDLE && now.second() != lastSecond) {
        lastSecond = now.second();
        showIdle(now);
      }
      break;

    case ALARM:
      handleAlarm();
      break;

    case SNOOZED:
      if (millis() >= snoozeUntil) {
        state = ALARM;
        alarmStart = millis();
        showAlarmScreen();
      }
      break;
  }
}
