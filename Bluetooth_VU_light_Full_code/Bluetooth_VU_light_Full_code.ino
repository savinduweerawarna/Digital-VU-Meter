#include "BluetoothSerial.h"
#include <FastLED.h>

BluetoothSerial SerialBT;

// =======================
// 🔧 Hardware Configuration
// =======================

// LED Configuration
#define LED_PIN 5
#define NUM_LEDS 60
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB
#define DEFAULT_BRIGHTNESS 200

// Button Configuration
#define BUTTON_PIN 4         
bool lastButtonState = HIGH;
bool buttonPressed = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Potentiometer Configuration
#define POT_PIN 34             
int potValue = 0;
float sensitivity = 1.0;      

// 🆕 PWM Debug Output Configuration
#define PWM_DEBUG_PIN 18       // 🔍 Oscilloscope monitoring pin
#define PWM_FREQ 5000          // 5 kHz PWM frequency
#define PWM_RESOLUTION 8       // 8-bit resolution (0-255)

CRGB leds[NUM_LEDS];

// VU Meter variables
int currentLevel = 0;
int targetLevel = 0;
int displayLevel = 0;
int peakLevel = 0;
unsigned long peakHoldTime = 0;
unsigned long lastUpdate = 0;

// 🆕 Raw audio level for PWM output
int rawAudioLevel = 0;

// Pattern selection
int currentPattern = 0;
const int NUM_PATTERNS = 8;

// Smoothing and timing
const int PEAK_HOLD_MS = 800;
const int FALL_SPEED = 3;
const int RISE_SPEED = 8;

// =======================
// 🧠 SETUP
// =======================
void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32_VU_METER");
  Serial.println("ESP32 VU Meter ready!");
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(POT_PIN, INPUT);

  // Allow full 0–3.3V analog range
  analogSetPinAttenuation(POT_PIN, ADC_11db);

  // 🆕 Setup PWM for oscilloscope debugging (ESP32 Core 3.x)
  ledcAttach(PWM_DEBUG_PIN, PWM_FREQ, PWM_RESOLUTION);
  ledcWrite(PWM_DEBUG_PIN, 0);  // Start at 0
  Serial.println("PWM debug output initialized on pin 18");

  // LED setup
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(DEFAULT_BRIGHTNESS);
  FastLED.clear();
  FastLED.show();

  startupAnimation();
}

// =======================
// 🔁 LOOP
// =======================
void loop() {
  checkButton();

  // 🆕 Read potentiometer and adjust VU meter sensitivity
  potValue = analogRead(POT_PIN);                 // 0–4095
  sensitivity = map(potValue, 0, 4095, 30, 200);  // 🔧 30–200% gain range
  sensitivity /= 100.0;

  // Read Bluetooth audio level
  if (SerialBT.available()) {
    rawAudioLevel = SerialBT.read();  // 🆕 Store raw value

    // 🆕 Output raw audio level to PWM pin for oscilloscope monitoring
    ledcWrite(PWM_DEBUG_PIN, rawAudioLevel);

    // Apply sensitivity (gain control)
    int adjustedLevel = (int)(rawAudioLevel * sensitivity);
    adjustedLevel = constrain(adjustedLevel, 0, 255);

    targetLevel = map(adjustedLevel, 0, 255, 0, NUM_LEDS);
    targetLevel = constrain(targetLevel, 0, NUM_LEDS);
  }

  // Update LED visualization
  if (millis() - lastUpdate >= 20) {
    updateLevels();
    renderCurrentPattern();
    FastLED.show();
    lastUpdate = millis();
  }
}

// =======================
// 🕹️ BUTTON HANDLING
// =======================
void checkButton() {
  bool reading = digitalRead(BUTTON_PIN);
  
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonPressed) {
      buttonPressed = reading;
      
      if (buttonPressed == LOW) {
        currentPattern = (currentPattern + 1) % NUM_PATTERNS;
        Serial.println("Button pressed! Pattern changed to: " + String(currentPattern));
        flashPatternIndicator();
      }
    }
  }

  lastButtonState = reading;
}

// =======================
// 📈 LEVEL PROCESSING
// =======================
void updateLevels() {
  if (targetLevel > displayLevel) {
    displayLevel = min(displayLevel + RISE_SPEED, targetLevel);
  } else if (targetLevel < displayLevel) {
    displayLevel = max(displayLevel - FALL_SPEED, targetLevel);
  }

  if (displayLevel > peakLevel) {
    peakLevel = displayLevel;
    peakHoldTime = millis();
  } else if (millis() - peakHoldTime > PEAK_HOLD_MS) {
    if (peakLevel > 0) peakLevel--;
  }
}

// =======================
// 🎨 PATTERN RENDERER
// =======================
void renderCurrentPattern() {
  FastLED.clear();
  
  switch (currentPattern) {
    case 0: classicVU(); break;
    case 1: rainbowVU(); break;
    case 2: centerOutVU(); break;
    case 3: dualVU(); break;
    case 4: pulseVU(); break;
    case 5: fireVU(); break;
    case 6: waveVU(); break;
    case 7: spectrumVU(); break;
  }
}

// =======================
// 🎶 PATTERNS
// =======================

// Pattern 0: Classic Green-Yellow-Red VU
void classicVU() {
  for (int i = 0; i < displayLevel; i++) {
    if (i < NUM_LEDS * 0.6) leds[i] = CRGB::Green;
    else if (i < NUM_LEDS * 0.85) leds[i] = CRGB::Yellow;
    else leds[i] = CRGB::Red;
  }
  if (peakLevel > 0 && peakLevel < NUM_LEDS) leds[peakLevel] = CRGB::White;
}

// Pattern 1: Rainbow VU
void rainbowVU() {
  for (int i = 0; i < displayLevel; i++) {
    int hue = map(i, 0, NUM_LEDS, 0, 255);
    leds[i] = CHSV(hue, 255, 255);
  }
  if (peakLevel > 0 && peakLevel < NUM_LEDS) leds[peakLevel] = CRGB::White;
}

// Pattern 2: Center-Out VU
void centerOutVU() {
  int center = NUM_LEDS / 2;
  int halfLevel = displayLevel / 2;

  for (int i = 0; i < halfLevel; i++) {
    int pos1 = center - i;
    int pos2 = center + i;

    CRGB color;
    if (i < halfLevel * 0.6) color = CRGB::Blue;
    else if (i < halfLevel * 0.8) color = CRGB::Purple;
    else color = CRGB::Red;

    if (pos1 >= 0) leds[pos1] = color;
    if (pos2 < NUM_LEDS) leds[pos2] = color;
  }

  int halfPeak = peakLevel / 2;
  if (halfPeak > 0) {
    int peakPos1 = center - halfPeak;
    int peakPos2 = center + halfPeak;
    if (peakPos1 >= 0) leds[peakPos1] = CRGB::White;
    if (peakPos2 < NUM_LEDS) leds[peakPos2] = CRGB::White;
  }
}

// Pattern 3: Dual VU
void dualVU() {
  int halfStrip = NUM_LEDS / 2;
  int level1 = map(displayLevel, 0, NUM_LEDS, 0, halfStrip);
  int level2 = level1;

  for (int i = 0; i < level1; i++) leds[halfStrip - 1 - i] = CHSV(160, 255, 255);
  for (int i = 0; i < level2; i++) leds[halfStrip + i] = CHSV(0, 255, 255);
}

// Pattern 4: Pulse VU
void pulseVU() {
  int intensity = map(displayLevel, 0, NUM_LEDS, 0, 255);
  int pulseWidth = map(displayLevel, 0, NUM_LEDS, 5, NUM_LEDS);
  int centerPos = (millis() / 100) % NUM_LEDS;

  for (int i = 0; i < NUM_LEDS; i++) {
    int distance = abs(i - centerPos);
    if (distance < pulseWidth / 2) {
      int brightness = map(distance, 0, pulseWidth / 2, intensity, 0);
      leds[i] = CHSV(map(displayLevel, 0, NUM_LEDS, 180, 0), 255, brightness);
    }
  }
}

// Pattern 5: Fire VU
void fireVU() {
  static byte heat[NUM_LEDS];
  int heatInput = map(displayLevel, 0, NUM_LEDS, 0, 255);

  for (int i = 0; i < NUM_LEDS; i++) {
    int coolingValue = heat[i] - random(0, ((50 * 10) / NUM_LEDS) + 2);
    heat[i] = (coolingValue < 0) ? 0 : coolingValue;
  }

  for (int k = NUM_LEDS - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }

  if (random(255) < heatInput) heat[0] = random(160, 255);

  for (int j = 0; j < NUM_LEDS; j++) {
    byte temperature = heat[j];
    byte t192 = scale8_video(temperature, 192);
    byte heatramp = (t192 & 0x3F) << 2;

    if (t192 & 0x80) leds[j] = CRGB(255, 255, heatramp);
    else if (t192 & 0x40) leds[j] = CRGB(255, heatramp, 0);
    else leds[j] = CRGB(heatramp, 0, 0);
  }
}

// Pattern 6: Wave VU
void waveVU() {
  float waveSpeed = map(displayLevel, 0, NUM_LEDS, 0.1, 2.0);
  float amplitude = map(displayLevel, 0, NUM_LEDS, 0, 30);

  for (int i = 0; i < NUM_LEDS; i++) {
    float wave1 = sin((i + millis() * waveSpeed / 100.0) * 0.3) * amplitude;
    float wave2 = cos((i + millis() * waveSpeed / 150.0) * 0.2) * amplitude;
    int brightness = constrain(128 + wave1 + wave2, 0, 255);
    int hue = map(i, 0, NUM_LEDS, 180, 0);
    leds[i] = CHSV(hue, 255, brightness);
  }
}

// Pattern 7: Spectrum VU
void spectrumVU() {
  for (int i = 0; i < displayLevel; i++) {
    int segment = map(i, 0, NUM_LEDS, 0, 6);
    CRGB color;
    switch (segment) {
      case 0: color = CRGB::Red; break;
      case 1: color = CRGB::Orange; break;
      case 2: color = CRGB::Yellow; break;
      case 3: color = CRGB::Green; break;
      case 4: color = CRGB::Blue; break;
      case 5: color = CRGB::Indigo; break;
      case 6: color = CRGB::Purple; break;
    }
    if (random(100) < 20) color += CRGB(50, 50, 50);
    leds[i] = color;
  }
  if (peakLevel > 0 && peakLevel < NUM_LEDS) leds[peakLevel] = CRGB::White;
}

void startupAnimation() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = CHSV(map(i, 0, NUM_LEDS, 0, 255), 255, 255);
    FastLED.show();
    delay(30);
  }
  delay(500);

  for (int brightness = 255; brightness >= 0; brightness -= 5) {
    FastLED.setBrightness(brightness);
    FastLED.show();
    delay(20);
  }
  FastLED.setBrightness(DEFAULT_BRIGHTNESS);
  FastLED.clear();
  FastLED.show();
}

void flashPatternIndicator() {
  FastLED.clear();
  CRGB patternColor;
  switch (currentPattern) {
    case 0: patternColor = CRGB::Green; break;
    case 1: patternColor = CRGB::Red; break;
    case 2: patternColor = CRGB::Blue; break;
    case 3: patternColor = CRGB::Purple; break;
    case 4: patternColor = CRGB::Cyan; break;
    case 5: patternColor = CRGB::Orange; break;
    case 6: patternColor = CRGB::Yellow; break;
    case 7: patternColor = CRGB::Magenta; break;
  }

  for (int i = 0; i <= currentPattern && i < NUM_LEDS; i++) leds[i] = patternColor;
  FastLED.show();
  delay(500);
  FastLED.clear();
  FastLED.show();
  delay(200);
  for (int i = 0; i <= currentPattern && i < NUM_LEDS; i++) leds[i] = patternColor;
  FastLED.show();
  delay(500);
  FastLED.clear();
  FastLED.show();
}