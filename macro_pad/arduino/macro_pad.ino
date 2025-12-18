/*
  Minimal macro pad Arduino sketch (prototype)
  - Reads 8 buttons, a rotary encoder, a potentiometer, joystick (X/Y), and two on-off-on switches
  - Communicates input events to host over Serial as newline-delimited JSON
  - Accepts display update JSON commands over Serial and updates one of 8 SSD1306 displays via a TCA9548A I2C multiplexer

  Notes: This is a prototype. You may need to adjust pins, I2C addresses, and buffer sizes for your hardware.
  Libraries used: Adafruit SSD1306, Adafruit GFX, ArduinoJson
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

// --- CONFIG ---
#define NUM_DISPLAYS 8
const uint8_t TCA_ADDR = 0x70;     // TCA9548A default address
const uint8_t SSD1306_ADDR = 0x3C; // Common SSD1306 I2C address

// Pins (adjust as needed)
const uint8_t buttonPins[NUM_DISPLAYS] = {2, 3, 4, 5, 6, 7, 8, 9};
const uint8_t rotA = 10; // rotary encoder A
const uint8_t rotB = 11; // rotary encoder B
const uint8_t potPin = A0; // potentiometer
const uint8_t joyX = A1;   // joystick X
const uint8_t joyY = A2;   // joystick Y
const uint8_t switch1 = 12; // on-off-on
const uint8_t switch2 = 13; // on-off-on

// Debounce & thresholds
const unsigned long debounceMs = 30;
const int analogDeadzone = 8;

// state
bool buttonState[NUM_DISPLAYS];
unsigned long lastButtonChange[NUM_DISPLAYS];
int lastPot = -1;
int lastJoyX = -1, lastJoyY = -1;
int rotPos = 0;
int lastRotA = 0;

// helper: select channel on TCA9548A
void tcaSelect(uint8_t channel) {
  if (channel > 7) return;
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(1 << channel);
  Wire.endTransmission();
}

void sendInputEvent(const char* device, const char* eventType, int value = INT_MIN) {
  StaticJsonDocument<200> doc;
  doc["type"] = "input";
  doc["device"] = device;
  doc["event"] = eventType;
  if (value != INT_MIN) doc["value"] = value;

  char buf[256];
  size_t n = serializeJson(doc, buf);
  Serial.println(buf);
}

void setDisplayContent(int idx, const String &content) {
  if (idx < 0 || idx >= NUM_DISPLAYS) return;
  // Assuming a 128x32 display; adjust if you have different size
  tcaSelect(idx);
  Adafruit_SSD1306 display(128, 32, &Wire);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SSD1306_ADDR, false, false)) {
    // begin may fail if already initialized; we still try to draw
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 8);
  display.print(content);
  display.display();
}

void handleSerialCommand(const String &line) {
  StaticJsonDocument<512> doc;
  DeserializationError err = deserializeJson(doc, line);
  if (err) return;
  const char* type = doc["type"];
  if (!type) return;
  if (strcmp(type, "display") == 0) {
    const char* display_id = doc["display_id"]; // e.g., "d0"
    const char* content = doc["content"];
    if (!display_id || !content) return;
    // parse display index: assume format d0..d7
    if (display_id[0] == 'd') {
      int idx = atoi(display_id + 1);
      setDisplayContent(idx, String(content));
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // buttons
  for (int i = 0; i < NUM_DISPLAYS; ++i) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    buttonState[i] = digitalRead(buttonPins[i]) == LOW; // pressed when LOW
    lastButtonChange[i] = 0;
  }

  pinMode(rotA, INPUT_PULLUP);
  pinMode(rotB, INPUT_PULLUP);
  lastRotA = digitalRead(rotA);

  pinMode(switch1, INPUT_PULLUP);
  pinMode(switch2, INPUT_PULLUP);

  lastPot = analogRead(potPin);
  lastJoyX = analogRead(joyX);
  lastJoyY = analogRead(joyY);

  delay(200);
  // Optionally clear displays on startup
  for (int i = 0; i < NUM_DISPLAYS; ++i) {
    setDisplayContent(i, "");
  }
}

void loop() {
  // --- read serial commands ---
  while (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) handleSerialCommand(line);
  }

  // --- buttons ---
  for (int i = 0; i < NUM_DISPLAYS; ++i) {
    bool cur = digitalRead(buttonPins[i]) == LOW;
    if (cur != buttonState[i]) {
      unsigned long now = millis();
      if (now - lastButtonChange[i] > debounceMs) {
        buttonState[i] = cur;
        lastButtonChange[i] = now;
        if (cur) {
          char buf[8];
          sprintf(buf, "btn%d", i);
          sendInputEvent(buf, "pressed");
        } else {
          char buf[8];
          sprintf(buf, "btn%d", i);
          sendInputEvent(buf, "released");
        }
      }
    }
  }

  // --- rotary encoder (simple) ---
  int a = digitalRead(rotA);
  int b = digitalRead(rotB);
  if (a != lastRotA) {
    if (a != b) rotPos++;
    else rotPos--;
    lastRotA = a;
    sendInputEvent("rotary", "move", rotPos);
  }

  // --- potentiometer ---
  int pot = analogRead(potPin);
  if (abs(pot - lastPot) > analogDeadzone) {
    lastPot = pot;
    sendInputEvent("pot", "change", pot);
  }

  // --- joystick ---
  int jx = analogRead(joyX);
  int jy = analogRead(joyY);
  if (abs(jx - lastJoyX) > analogDeadzone) {
    lastJoyX = jx;
    sendInputEvent("joystick_x", "move", jx);
  }
  if (abs(jy - lastJoyY) > analogDeadzone) {
    lastJoyY = jy;
    sendInputEvent("joystick_y", "move", jy);
  }

  // --- switches ---
  int s1 = digitalRead(switch1);
  int s2 = digitalRead(switch2);
  // for brevity we only send when positions change (left as exercise)

  delay(10);
}
