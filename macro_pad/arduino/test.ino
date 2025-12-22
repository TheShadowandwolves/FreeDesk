#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// -------------------- I2C MULTIPLEXER + OLED --------------------
#define TCA_ADDR      0x70      // TCA9548A default address
#define OLED_ADDR     0x3C      // common SSD1306 I2C address (sometimes 0x3D)
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void tcaSelect(uint8_t ch) {
  if (ch > 7) return;
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
}

// -------------------- BUTTON MATRIX (2 rows x 4 cols = 8 buttons) --------------------
const uint8_t ROWS = 2;
const uint8_t COLS = 4;

const uint8_t rowPins[ROWS] = {2, 3};          // D2, D3
const uint8_t colPins[COLS] = {4, 5, 6, 7};    // D4..D7

// Debounce for matrix keys
bool keyStable[ROWS * COLS] = {0};
bool keyLastRead[ROWS * COLS] = {0};
unsigned long keyLastChangeMs[ROWS * COLS] = {0};
const unsigned long DEBOUNCE_MS = 25;

int lastMatrixKeyPressed = -1; // 0..7, or -1

// -------------------- ROTARY ENCODER --------------------
const uint8_t ENC_CLK = 8;
const uint8_t ENC_DT  = 9;
const uint8_t ENC_SW  = 10;

long encoderPos = 0;
int lastEncState = 0;

// Debounce encoder button
bool encBtnStable = false;
bool encBtnLastRead = false;
unsigned long encBtnLastChangeMs = 0;

// -------------------- POT + JOYSTICK --------------------
const uint8_t POT_PIN = A0;

const uint8_t JOY_X = A1;
const uint8_t JOY_Y = A2;
// nt8Key has a decoder - no need
const uint8_t JOY_SW = 11;

// Debounce joystick button
bool joyBtnStable = false;
bool joyBtnLastRead = false;
unsigned long joyBtnLastChangeMs = 0;

// -------------------- TIMING --------------------
unsigned long lastUiUpdate = 0;
const unsigned long UI_UPDATE_MS = 200;

// -------------------- HELPERS --------------------
int readMatrixDebounced() {
  lastMatrixKeyPressed = -1;

  // Set all rows HIGH (inactive)
  for (uint8_t r = 0; r < ROWS; r++) {
    digitalWrite(rowPins[r], HIGH);
  }

  for (uint8_t r = 0; r < ROWS; r++) {
    // Activate this row: LOW
    digitalWrite(rowPins[r], LOW);
    delayMicroseconds(5);

    for (uint8_t c = 0; c < COLS; c++) {
      uint8_t idx = r * COLS + c;
      bool pressedNow = (digitalRead(colPins[c]) == LOW); // due to pullups

      if (pressedNow != keyLastRead[idx]) {
        keyLastRead[idx] = pressedNow;
        keyLastChangeMs[idx] = millis();
      }

      if (millis() - keyLastChangeMs[idx] >= DEBOUNCE_MS) {
        if (keyStable[idx] != pressedNow) {
          keyStable[idx] = pressedNow;
          if (pressedNow) {
            lastMatrixKeyPressed = idx;
          }
        }
      }
    }

    // Deactivate row
    digitalWrite(rowPins[r], HIGH);
  }

  return lastMatrixKeyPressed; // -1 if none newly pressed
}

bool debounceButton(bool rawRead, bool &stable, bool &lastRead, unsigned long &lastChangeMs) {
  if (rawRead != lastRead) {
    lastRead = rawRead;
    lastChangeMs = millis();
  }
  if (millis() - lastChangeMs >= DEBOUNCE_MS) {
    if (stable != rawRead) {
      stable = rawRead;
      return true; // changed
    }
  }
  return false;
}

void updateEncoder() {
  // Simple polling decoder
  int clk = digitalRead(ENC_CLK);
  int dt  = digitalRead(ENC_DT);
  int state = (clk << 1) | dt;

  // Transition table (Gray code)
  // 00 -> 01 -> 11 -> 10 -> 00 is one direction
  // 00 -> 10 -> 11 -> 01 -> 00 is the other
  if (state != lastEncState) {
    if ((lastEncState == 0b00 && state == 0b01) ||
        (lastEncState == 0b01 && state == 0b11) ||
        (lastEncState == 0b11 && state == 0b10) ||
        (lastEncState == 0b10 && state == 0b00)) {
      encoderPos++;
    } else if ((lastEncState == 0b00 && state == 0b10) ||
               (lastEncState == 0b10 && state == 0b11) ||
               (lastEncState == 0b11 && state == 0b01) ||
               (lastEncState == 0b01 && state == 0b00)) {
      encoderPos--;
    }
    lastEncState = state;
  }
}

void drawOnOledChannel(uint8_t ch,
                       int pot, int joyX, int joyY,
                       bool joyBtn, bool encBtn,
                       long encPos, int lastKey) {
  tcaSelect(ch);

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);

  oled.setCursor(0, 0);
  oled.print("OLED CH ");
  oled.println(ch);

  oled.setCursor(0, 12);
  oled.print("POT A0: ");
  oled.println(pot);

  oled.setCursor(0, 22);
  oled.print("JOY X/Y: ");
  oled.print(joyX);
  oled.print("/");
  oled.println(joyY);

  oled.setCursor(0, 32);
  oled.print("JOY SW: ");
  oled.println(joyBtn ? "PRESSED" : "released");

  oled.setCursor(0, 42);
  oled.print("ENC: ");
  oled.print(encPos);
  oled.print("  SW:");
  oled.println(encBtn ? "P" : "-");

  oled.setCursor(0, 52);
  oled.print("MATRIX key: ");
  if (lastKey < 0) oled.println("-");
  else oled.println(lastKey);

  oled.display();
}

void setup() {
  Serial.begin(115200);
  delay(200);

  Wire.begin();

  // Matrix wiring:
  // rows as OUTPUT (drive LOW one at a time), cols as INPUT_PULLUP
  for (uint8_t r = 0; r < ROWS; r++) {
    pinMode(rowPins[r], OUTPUT);
    digitalWrite(rowPins[r], HIGH); // inactive
  }
  for (uint8_t c = 0; c < COLS; c++) {
    pinMode(colPins[c], INPUT_PULLUP);
  }

  // Encoder pins
  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT,  INPUT_PULLUP);
  pinMode(ENC_SW,  INPUT_PULLUP);

  // Joystick button
  pinMode(JOY_SW, INPUT_PULLUP);

  // Init encoder state
  lastEncState = ((digitalRead(ENC_CLK) << 1) | digitalRead(ENC_DT));

  // Init all 8 OLEDs through the TCA
  Serial.println("Initializing OLEDs via TCA9548A...");
  for (uint8_t ch = 0; ch < 8; ch++) {
    tcaSelect(ch);
    if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
      Serial.print("OLED init FAILED on channel ");
      Serial.println(ch);
    } else {
      oled.clearDisplay();
      oled.setTextSize(2);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(0, 0);
      oled.print("CH ");
      oled.print(ch);
      oled.setTextSize(1);
      oled.setCursor(0, 28);
      oled.print("OLED OK");
      oled.display();
      delay(150);
    }
  }
  Serial.println("Setup done. Open Serial Monitor @115200.");
}

void loop() {
  // Read analogs
  int pot  = analogRead(POT_PIN);
  int joyX = analogRead(JOY_X);
  int joyY = analogRead(JOY_Y);

  // Read buttons raw (pressed = LOW because pullups)
  bool rawJoyBtn = (digitalRead(JOY_SW) == LOW);
  bool rawEncBtn = (digitalRead(ENC_SW) == LOW);

  // Update encoder
  updateEncoder();

  // Debounce joystick + encoder buttons
  bool joyChanged = debounceButton(rawJoyBtn, joyBtnStable, joyBtnLastRead, joyBtnLastChangeMs);
  bool encChanged = debounceButton(rawEncBtn, encBtnStable, encBtnLastRead, encBtnLastChangeMs);

  // Scan matrix (debounced per key)
  int newlyPressedKey = readMatrixDebounced();
  if (newlyPressedKey >= 0) {
    Serial.print("Matrix key pressed: ");
    Serial.println(newlyPressedKey);
  }

  if (joyChanged) {
    Serial.print("Joystick SW: ");
    Serial.println(joyBtnStable ? "PRESSED" : "released");
  }
  if (encChanged) {
    Serial.print("Encoder SW: ");
    Serial.println(encBtnStable ? "PRESSED" : "released");
  }

  // Periodic UI update (Serial + OLEDs)
  unsigned long now = millis();
  if (now - lastUiUpdate >= UI_UPDATE_MS) {
    lastUiUpdate = now;

    Serial.print("POT=");
    Serial.print(pot);
    Serial.print("  JOY=");
    Serial.print(joyX);
    Serial.print(",");
    Serial.print(joyY);
    Serial.print("  JOY_SW=");
    Serial.print(joyBtnStable);
    Serial.print("  ENC_POS=");
    Serial.print(encoderPos);
    Serial.print("  ENC_SW=");
    Serial.print(encBtnStable);
    Serial.print("  LAST_KEY=");
    Serial.println(lastMatrixKeyPressed);

    for (uint8_t ch = 0; ch < 8; ch++) {
      drawOnOledChannel(ch, pot, joyX, joyY, joyBtnStable, encBtnStable, encoderPos, lastMatrixKeyPressed);
      delay(5); // tiny pause so I2C isn't slammed
    }
  }
}
