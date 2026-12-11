
/*
 * Project: Smart Home Cybersecurity Model
 * File: Arduino.ino
 * Description: Reads a PIR motion sensor (HC-SR501), triggers local visual/audio
 *              alerts (LED + Buzzer), and outputs structured status events over
 *              Serial for monitoring/logging.
 */

// --- Pin Definitions ---
const int PIR_PIN    = 2;   // Digital input pin connected to PIR sensor OUT
const int LED_PIN    = 13;  // Alert LED pin (or external indicator LED)
const int BUZZER_PIN = 8;   // Active/passive buzzer pin (via current-limiting resistor/driver as needed)

// --- Timing & Behavior Constants ---
const unsigned long ALERT_HOLD_MS     = 4000; // How long LED/buzzer stays active per trigger (ms)
const unsigned long COOLDOWN_MS       = 1500; // Minimum gap between repeated alert bursts (ms)
const unsigned long BEEP_INTERVAL_MS  = 500;  // Toggle interval for pulsing alert

// --- State Variables ---
bool isAlertActive          = false;
bool ledState               = false;
unsigned long alertStartMs  = 0;
unsigned long lastToggleMs  = 0;
unsigned long lastTriggerMs = 0;
unsigned long motionCount   = 0;

void setAlertOutputs(bool active) {
  if (active) {
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    digitalWrite(BUZZER_PIN, ledState ? HIGH : LOW);
  } else {
    ledState = false;
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }
}

void triggerAlert(unsigned long nowMs) {
  isAlertActive = true;
  ledState = true;
  alertStartMs = nowMs;
  lastToggleMs = nowMs;
  lastTriggerMs = nowMs;
  motionCount++;

  setAlertOutputs(true);

  Serial.print("ALERT | MOTION_DETECTED | Count=");
  Serial.print(motionCount);
  Serial.print(" | Uptime_ms=");
  Serial.println(nowMs);
}

void setup() {
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  setAlertOutputs(false);

  Serial.begin(115200);
  while (!Serial && millis() < 2000) {
    // Wait briefly for USB Serial on boards that require it
  }

  Serial.println("STATUS | SYSTEM_BOOT | Smart Home Cybersecurity Model initialized");
  Serial.println("STATUS | PIR_WARMUP | Allow ~30-60s for HC-SR501 stabilization if needed");
}

void loop() {
  unsigned long nowMs = millis();
  int pirState = digitalRead(PIR_PIN);

  // Detect rising edge (motion triggered) outside cooldown window
  if (pirState == HIGH && !isAlertActive && (nowMs - lastTriggerMs >= COOLDOWN_MS)) {
    triggerAlert(nowMs);
  }

  // Manage active alert pulse and duration
  if (isAlertActive) {
    if (nowMs - lastToggleMs >= BEEP_INTERVAL_MS) {
      lastToggleMs = nowMs;
      ledState = !ledState;
      setAlertOutputs(true);
    }

    if (nowMs - alertStartMs >= ALERT_HOLD_MS) {
      isAlertActive = false;
      setAlertOutputs(false);
      Serial.println("STATUS | ALERT_CLEARED | Monitoring resumed");
    }
  }
}

