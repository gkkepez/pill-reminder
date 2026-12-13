# Pill Reminder (Arduino Uno, Wokwi)

A small embedded system that reminds a person to take their medicine on time. It reads the current time from a real-time clock (RTC), shows the schedule on an LCD, and sounds a buzzer and blinks an LED when a dose is due. The user confirms the dose with a button, or snoozes the alarm. Every event is logged to the Serial Monitor.

- **Live simulation (Wokwi):** https://wokwi.com/projects/483336054975776769
- **Project report (GitHub Pages):** https://gkkepez.github.io/pill-reminder/
- **Author:** Göktuğ Kepez

## Features

- Several medicines, each with its own daily time
- LCD shows the clock, the date and the next scheduled medicine
- Buzzer and LED alarm when a dose is due
- **Taken** button confirms the dose
- **Snooze** button repeats the alarm later (also happens automatically after 30 s without an answer)
- After 3 snoozes the dose is logged as **MISSED**
- Event log over Serial: `time | event | medicine`
- Demo mode: the first two alarms ring 1 and 3 minutes after the start, so the system can be shown quickly

## Hardware (simulated in Wokwi)

| Part | Purpose | Arduino pin |
|------|---------|-------------|
| Arduino Uno | Microcontroller | - |
| DS1307 RTC | Keeps the time | A4 (SDA), A5 (SCL) |
| LCD 16x2 (I2C) | Displays time and messages | A4 (SDA), A5 (SCL) |
| Buzzer | Sound alarm | D8 |
| Red LED + 220 ohm resistor | Visual alarm | D9 |
| Green push button | "Taken" | D2 (INPUT_PULLUP) |
| Yellow push button | "Snooze" | D3 (INPUT_PULLUP) |

## Libraries

- `RTClib` (Adafruit)
- `LiquidCrystal I2C` (Frank de Brabander)

## How to run

1. Open the Wokwi project link above (or create a new Arduino Uno project and paste `sketch.ino`, `diagram.json` and `libraries.txt`).
2. Press the green **Play** button.
3. With `DEMO_MODE = true` the first alarm rings about one minute after the start.
4. Press the green button to confirm the dose or the yellow button to snooze. Open the Serial Monitor to see the event log.

## Configuration

Edit the top of `sketch.ino`:

| Constant | Meaning |
|----------|---------|
| `DEMO_MODE` | `true` for quick demos, `false` to use the real times in the `meds[]` table |
| `SNOOZE_MS` | Snooze duration (use `300000UL` for 5 minutes in real use) |
| `ALARM_TIMEOUT_MS` | Time before an unanswered alarm is snoozed automatically |
| `MAX_SNOOZE` | Number of snoozes before a dose is marked missed |
| `meds[]` | Medicine names and daily times |

## Repository structure

```
pill-reminder/
├── sketch.ino        Arduino code
├── diagram.json      Wokwi circuit
├── libraries.txt     Wokwi libraries
├── README.md
├── index.html        Project report (GitHub Pages)
└── *.png             Screenshots used in the report
```

## Limitations

- The DS1307 can drift a few seconds per day on real hardware
- There is no battery-backed memory for the event log (it is only printed to Serial)
- Medicine times are set in code, not through a user interface
