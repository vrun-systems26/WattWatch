/*
  WattWatch — non-invasive appliance safety monitor
  Embedded Systems project

  Detects when a device is drawing current but the room has been
  unoccupied too long, then alarms locally (buzzer + LED) and pushes
  a notification over WiFi.

  Board: ESP32-WROOM-32 (DevKit or bare module + programmer)
  See schematic/connections.md for the full pin map and analog front end.

  Wokwi simulation note: CT1's conditioned analog output (GPIO34) can be
  stood in for with a potentiometer in simulation, since Wokwi has no
  SCT-013 clamp part. The firmware logic and thresholds are unaffected —
  only the physical source of the analog signal differs between sim and PCB.
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ---------- Pin map (see schematic/connections.md) ----------
#define PIN_CT_SENSE   34   // ADC1_CH6, analog in from current-sense front end
#define PIN_PIR        27
#define PIN_BUZZER     25
#define PIN_LED_RED    32
#define PIN_LED_GREEN  33
#define PIN_LED_BLUE   26
#define PIN_BUTTON      4

// ---------- Current sensing calibration ----------
// SCT-013-000 is 100A : 50mA. Burden resistor R1 = 62 ohm (see BOM).
// ADC_REF is the ESP32 ADC's effective full-scale voltage after attenuation.
const float ADC_REF_V   = 3.3;
const int   ADC_MAX     = 4095;      // 12-bit ADC
const float CT_RATIO    = 100.0 / 0.05; // 100A : 50mA -> turns ratio 2000
const float BURDEN_OHMS = 62.0;

// ---------- Thresholds (tune during testing) ----------
const float CURRENT_ON_THRESHOLD_A = 0.3;   // above this, appliance considered "on"
const unsigned long OCCUPANCY_GRACE_MS = 2UL * 60UL * 1000UL;  // 2 min after last motion
const unsigned long ALARM_DELAY_MS     = 5UL * 60UL * 1000UL;  // alarm after 5 min unoccupied+on
const unsigned long SNOOZE_MS          = 10UL * 60UL * 1000UL; // mute button snooze length

// ---------- WiFi / push notification ----------
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* NTFY_TOPIC_URL = "https://ntfy.sh/wattwatch-YOURTOPIC"; // pick a unique topic

Adafruit_SSD1306 display(128, 64, &Wire, -1);

enum State { IDLE, ACTIVE_OCCUPIED, ACTIVE_UNOCCUPIED, ALARM };
State state = IDLE;

unsigned long lastMotionMs = 0;
unsigned long unoccupiedSinceMs = 0;
unsigned long snoozeUntilMs = 0;
bool alarmNotified = false;

float readCurrentRMS() {
  const int SAMPLES = 300;
  long sumSq = 0;
  long sum = 0;
  int samples[SAMPLES];

  for (int i = 0; i < SAMPLES; i++) {
    samples[i] = analogRead(PIN_CT_SENSE);
    sum += samples[i];
    delayMicroseconds(150); // ~ a few kHz sample rate, enough for 60Hz mains
  }
  float mean = (float)sum / SAMPLES;

  for (int i = 0; i < SAMPLES; i++) {
    float d = samples[i] - mean;
    sumSq += (long)(d * d);
  }
  float rmsCounts = sqrt((float)sumSq / SAMPLES);
  float rmsVoltage = rmsCounts * (ADC_REF_V / ADC_MAX);

  // Voltage across burden resistor -> CT secondary current -> primary current
  float secondaryCurrentRMS = rmsVoltage / BURDEN_OHMS;
  float primaryCurrentRMS = secondaryCurrentRMS * CT_RATIO;
  return primaryCurrentRMS;
}

void setLED(bool r, bool g, bool b) {
  digitalWrite(PIN_LED_RED, r);
  digitalWrite(PIN_LED_GREEN, g);
  digitalWrite(PIN_LED_BLUE, b);
}

void sendPushNotification(const String& message) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin(NTFY_TOPIC_URL);
  http.addHeader("Title", "WattWatch Alert");
  http.POST(message);
  http.end();
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);
  pinMode(PIN_BUTTON, INPUT); // external pull-down (R7) per schematic
  analogReadResolution(12);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("WattWatch booting...");
  display.display();

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 8000) {
    delay(200);
  }

  lastMotionMs = millis();
}

void loop() {
  float currentA = readCurrentRMS();
  bool motion = digitalRead(PIN_PIR) == HIGH;
  bool applianceOn = currentA >= CURRENT_ON_THRESHOLD_A;
  bool muted = millis() < snoozeUntilMs;

  if (motion) {
    lastMotionMs = millis();
  }
  bool occupied = (millis() - lastMotionMs) < OCCUPANCY_GRACE_MS;

  // ---- state machine ----
  if (!applianceOn) {
    state = IDLE;
    alarmNotified = false;
  } else if (occupied) {
    state = ACTIVE_OCCUPIED;
    alarmNotified = false;
  } else {
    if (state != ACTIVE_UNOCCUPIED && state != ALARM) {
      unoccupiedSinceMs = millis();
    }
    unsigned long unoccupiedFor = millis() - unoccupiedSinceMs;
    if (unoccupiedFor >= ALARM_DELAY_MS) {
      state = ALARM;
    } else {
      state = ACTIVE_UNOCCUPIED;
    }
  }

  // ---- outputs ----
  switch (state) {
    case IDLE:
      setLED(false, true, false);
      digitalWrite(PIN_BUZZER, LOW);
      break;
    case ACTIVE_OCCUPIED:
      setLED(false, true, false);
      digitalWrite(PIN_BUZZER, LOW);
      break;
    case ACTIVE_UNOCCUPIED:
      setLED(true, true, false); // amber-ish (red+green)
      digitalWrite(PIN_BUZZER, LOW);
      break;
    case ALARM:
      setLED(true, false, false);
      digitalWrite(PIN_BUZZER, muted ? LOW : ((millis() / 300) % 2)); // pulsing tone
      if (!alarmNotified && !muted) {
        sendPushNotification("Appliance still drawing " + String(currentA, 2) +
                              "A and room has been empty for over 5 minutes.");
        alarmNotified = true;
      }
      break;
  }

  if (digitalRead(PIN_BUTTON) == HIGH) {
    snoozeUntilMs = millis() + SNOOZE_MS;
  }

  // ---- OLED status ----
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("Current: ");
  display.print(currentA, 2);
  display.println(" A");
  display.print("Occupied: ");
  display.println(occupied ? "yes" : "no");
  display.print("State: ");
  switch (state) {
    case IDLE: display.println("idle"); break;
    case ACTIVE_OCCUPIED: display.println("active/ok"); break;
    case ACTIVE_UNOCCUPIED: display.println("active/away"); break;
    case ALARM: display.println(muted ? "ALARM (muted)" : "ALARM"); break;
  }
  display.display();

  delay(200);
}
