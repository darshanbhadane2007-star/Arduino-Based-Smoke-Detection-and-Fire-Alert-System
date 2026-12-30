/*
  Arduino-Based Smoke Detection and Fire Alert System

  Reconstructed baseline (not the original historical sketch).
  Assumed hardware:
    - Arduino UNO
    - MQ-2 smoke/gas sensor module (AO pin)
    - Active buzzer
    - Red LED + 220 ohm resistor
    - Green LED + 220 ohm resistor

  Connections:
    MQ-2 AO  -> A0
    MQ-2 VCC -> 5V
    MQ-2 GND -> GND
    Buzzer + -> D8
    Buzzer - -> GND
    Red LED anode   -> D9 through 220 ohm resistor; cathode -> GND
    Green LED anode -> D10 through 220 ohm resistor; cathode -> GND

  IMPORTANT:
    SMOKE_TRIGGER_LEVEL is an initial example threshold. Calibrate it using
    the Serial Monitor in clean air and with a controlled smoke test.
    This prototype is not a certified life-safety fire alarm.
*/

const byte MQ2_PIN       = A0;
const byte BUZZER_PIN    = 8;
const byte RED_LED_PIN   = 9;
const byte GREEN_LED_PIN = 10;

// Adjust these after observing your sensor's readings in the Serial Monitor.
const int SMOKE_TRIGGER_LEVEL = 350;
const int SMOKE_CLEAR_LEVEL   = 310;  // Lower than trigger level to prevent rapid switching.

const unsigned long SENSOR_STARTUP_MS = 60000UL;  // Initial stabilization period.
const unsigned long BLINK_INTERVAL_MS = 250UL;
const unsigned long SERIAL_INTERVAL_MS = 1000UL;

bool alarmActive = false;
unsigned long startupTime = 0;
unsigned long lastBlinkTime = 0;
unsigned long lastSerialTime = 0;
bool redLedState = false;

int readSmokeLevel() {
  const byte sampleCount = 10;
  long total = 0;

  for (byte i = 0; i < sampleCount; i++) {
    total += analogRead(MQ2_PIN);
    delay(5);
  }

  return (int)(total / sampleCount);
}

void setNormalIndicators() {
  alarmActive = false;
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
  redLedState = false;
}

void setAlarmIndicators() {
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, HIGH);  // For an active buzzer.

  unsigned long now = millis();
  if (now - lastBlinkTime >= BLINK_INTERVAL_MS) {
    lastBlinkTime = now;
    redLedState = !redLedState;
    digitalWrite(RED_LED_PIN, redLedState ? HIGH : LOW);
  }
}

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);

  Serial.begin(9600);
  startupTime = millis();

  Serial.println(F("Smoke Detection and Fire Alert System"));
  Serial.println(F("MQ-2 sensor starting. Allow the sensor to stabilize..."));
  Serial.println(F("Use Serial Monitor at 9600 baud."));
}

void loop() {
  unsigned long now = millis();

  // Do not trigger an alarm during the initial stabilization period.
  if (now - startupTime < SENSOR_STARTUP_MS) {
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);

    if (now - lastSerialTime >= SERIAL_INTERVAL_MS) {
      lastSerialTime = now;
      unsigned long remaining = (SENSOR_STARTUP_MS - (now - startupTime)) / 1000UL;
      Serial.print(F("Sensor stabilizing... "));
      Serial.print(remaining);
      Serial.println(F(" seconds remaining"));
    }
    return;
  }

  int smokeLevel = readSmokeLevel();

  // Hysteresis: trigger at the upper threshold and clear at the lower threshold.
  if (!alarmActive && smokeLevel >= SMOKE_TRIGGER_LEVEL) {
    alarmActive = true;
    lastBlinkTime = now;
    redLedState = false;
    Serial.println(F("WARNING: Smoke level exceeded threshold!"));
  } else if (alarmActive && smokeLevel <= SMOKE_CLEAR_LEVEL) {
    alarmActive = false;
    Serial.println(F("Smoke level returned below clear threshold."));
  }

  if (alarmActive) {
    setAlarmIndicators();
  } else {
    setNormalIndicators();
  }

  if (now - lastSerialTime >= SERIAL_INTERVAL_MS) {
    lastSerialTime = now;
    Serial.print(F("MQ-2 analog reading: "));
    Serial.print(smokeLevel);
    Serial.print(F(" | Status: "));
    Serial.println(alarmActive ? F("SMOKE ALERT") : F("NORMAL"));
  }
}
