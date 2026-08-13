#include <Wire.h>
#include <Adafruit_NeoPixel.h>
#include "Adafruit_PM25AQI.h"

/*
SAMD21 Air Quality Station
- 1-Minute Active Sampling / 3-Minute Low-Power Sleep Cycle
- Breathing Deep Blue Pixel 0 during Sleep Phase
- Native SAMD21 Hardware Watchdog Timer Protection
*/

// ==========================================
// 1. HARDWARE CONFIGURATION
// ==========================================
#define NEOPIXEL_PIN     D0    
#define NUM_PIXELS       16    
#define GLOBAL_BRIGHTNESS 60

Adafruit_NeoPixel strip(NUM_PIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_PM25AQI pmsa;

// Color Definitions
const uint32_t COLOR_GREEN  = Adafruit_NeoPixel::Color(0, 255, 0);
const uint32_t COLOR_YELLOW = Adafruit_NeoPixel::Color(255, 200, 0);
const uint32_t COLOR_ORANGE = Adafruit_NeoPixel::Color(255, 75, 0);
const uint32_t COLOR_RED    = Adafruit_NeoPixel::Color(255, 0, 0);

uint16_t currentPM25 = 0;
uint16_t currentPM10 = 0;
uint16_t currentPM100 = 0;


// Non-blocking Timers
unsigned long lastSensorRead = 0;
const unsigned long SENSOR_READ_INTERVAL = 1000; 

unsigned long lastDebugPrint = 0;
const unsigned long DEBUG_INTERVAL = 3000; 

// Heartbeat / Blinking Tip Timer
unsigned long lastBlinkToggle = 0;
const unsigned long BLINK_INTERVAL = 400; 
bool blinkState = true;

// Sleep Cycle Configuration
const unsigned long ACTIVE_DURATION = 60000;  // 1 Minute Active (60,000 ms)
const unsigned long SLEEP_DURATION  = 180000; // 3 Minutes Sleep (180,000 ms)

unsigned long stateTimer = 0;
bool isAsleep = false;

// ==========================================
// 2. NATIVE SAMD21 WATCHDOG FUNCTIONS
// ==========================================
void initSAMD21Watchdog() {
  GCLK->CLKCTRL.reg = GCLK_CLKCTRL_ID_WDT | GCLK_CLKCTRL_GEN_GCLK2 | GCLK_CLKCTRL_CLKEN;
  while (GCLK->STATUS.bit.SYNCBUSY);

  WDT->CTRL.reg &= ~WDT_CTRL_ENABLE; 
  while (WDT->STATUS.bit.SYNCBUSY);

  WDT->CONFIG.reg = WDT_CONFIG_PER(0x8); // ~8 second timeout
  
  WDT->CTRL.reg |= WDT_CTRL_ENABLE;  
  while (WDT->STATUS.bit.SYNCBUSY);
}

inline void clearSAMD21Watchdog() {
  WDT->CLEAR.reg = WDT_CLEAR_CLEAR_KEY; 
  while (WDT->STATUS.bit.SYNCBUSY);
}

// Low-power standby command for PMSA003I over I2C
void setSensorSleep(bool sleep) {
  Wire.beginTransmission(0x12); // Default PMSA003I I2C address
  if (sleep) {
    Wire.write(0xE1); 
    Wire.write(0x00); // Standby / Sleep mode command
  } else {
    Wire.write(0xE1);
    Wire.write(0x01); // Normal operating mode command
  }
  Wire.endTransmission();
}

// ==========================================
// 3. LED ANIMATION ENGINES
// ==========================================
void displayRainbowTrail() {
  static unsigned long lastRainbowUpdate = 0;
  if (millis() - lastRainbowUpdate < 30) return;
  lastRainbowUpdate = millis();

  static uint16_t hue = 0;
  hue += 256; 
  
  for (int i = 0; i < strip.numPixels(); i++) {
    uint32_t pixelHue = hue + (i * 65536UL / strip.numPixels());
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV((uint16_t)pixelHue)));
  }
  strip.show();
}

void displayTransition(uint8_t secondaryCount, uint32_t primaryColor, uint32_t secondaryColor) {
  for (int i = 0; i < NUM_PIXELS; i++) {
    uint32_t targetColor = (i < secondaryCount) ? secondaryColor : primaryColor;
    
    if (secondaryCount > 0 && i == (secondaryCount - 1) && !blinkState) {
      strip.setPixelColor(i, 0); 
    } else {
      strip.setPixelColor(i, targetColor);
    }
  }
  strip.show();
}

// Breathing Deep Frozen Blue animation for Pixel 0 during sleep mode
void displayBreathingBlue() {
  static unsigned long lastBreathUpdate = 0;
  if (millis() - lastBreathUpdate < 20) return;
  lastBreathUpdate = millis();

  float val = (exp(sin(millis() / 1000.0 * PI)) - 0.36787944) * 108.0;
  uint8_t brightness = map((int)val, 0, 255, 10, 200); 

  strip.clear();
  strip.setPixelColor(0, strip.Color(0, 15, brightness)); // Deep Frozen Blue
  strip.show();
}

// ==========================================
// 4. SETUP
// ==========================================
void setup() {
  Serial.begin(115200);   

  strip.begin();
  strip.setBrightness(GLOBAL_BRIGHTNESS);
  strip.show();

  delay(3000); 

  Wire.begin();
  Wire.setClock(100000); 

  if (Serial && Serial.availableForWrite() > 32) {
    Serial.println("Attempting to connect to PMSA003I via I2C...");
  }
  
  uint8_t retries = 0;
  while (!pmsa.begin_I2C()) {
    if (Serial && Serial.availableForWrite() > 32) {
      Serial.println("PMSA003I not found! Resetting I2C bus...");
    }
    
    strip.setPixelColor(0, strip.Color(255, 0, 0));
    strip.show();
    delay(300);
    strip.setPixelColor(0, 0);
    strip.show();
    delay(300);

    Wire.end();
    delay(100);
    Wire.begin();
    Wire.setClock(100000);

    retries++;
    if (retries > 10) break; 
  }

  strip.setPixelColor(0, 0);
  strip.show();

  if (Serial && Serial.availableForWrite() > 32) {
    Serial.println("PMSA003I Sensor initialized successfully!");
  }

  stateTimer = millis(); // Initialize duty cycle timer
  initSAMD21Watchdog();
}

// ==========================================
// 5. MAIN LOOP
// ==========================================
void loop() {
  
  clearSAMD21Watchdog();

  // --- STATE MACHINE SWITCHER ---
  if (!isAsleep) {
    // Check if 1-minute active window expired
    if (millis() - stateTimer >= ACTIVE_DURATION) {
      isAsleep = true;
      stateTimer = millis(); // Reset timer for sleep phase
      setSensorSleep(true);  // Put laser/fan into standby
      if (Serial && Serial.availableForWrite() > 32) {
        Serial.println("1 Minute Active Window Expired -> Entering 3-Minute Sleep Mode...");
      }
    }
  } else {
    // Check if 3-minute sleep window expired
    if (millis() - stateTimer >= SLEEP_DURATION) {
      isAsleep = false;
      stateTimer = millis(); // Reset timer for active phase
      setSensorSleep(false); // Wake up PMSA003I sensor
      strip.clear();
      strip.show();
      if (Serial && Serial.availableForWrite() > 32) {
        Serial.println("3 Minute Sleep Window Expired -> Waking Up Sensor for 1 Minute...");
      }
    }
  }

  // --- SLEEP ROUTINE ---
  if (isAsleep) {
    displayBreathingBlue();
    delay(20);
    return; // Bypass normal LED animations and sensor reads while sleeping
  }

  // --- ACTIVE ROUTINE ---
  if (millis() - lastBlinkToggle >= BLINK_INTERVAL) {
    lastBlinkToggle = millis();
    blinkState = !blinkState; 
  }

  if (millis() - lastSensorRead >= SENSOR_READ_INTERVAL) {
    lastSensorRead = millis();
    
    PM25_AQI_Data data;
    if (pmsa.read(&data)) {
      currentPM25 = data.pm25_standard;
      currentPM10 = data.pm10_standard;
      currentPM100 = data.pm100_standard;
      
      if (millis() - lastDebugPrint >= DEBUG_INTERVAL) {
        lastDebugPrint = millis();
        if (Serial && Serial.availableForWrite() > 32) {
          Serial.println(); // Blank line BEFORE each set

          Serial.print("Live Reading PM2.5: ");
          Serial.print(currentPM25);
          Serial.println(" ug/m3");

          Serial.print("Live Reading PM10: ");
          Serial.print(currentPM10);
          Serial.println(" ug/m3");

          Serial.print("Live Reading PM100: ");
          Serial.print(currentPM100);
          Serial.println(" ug/m3");
        }
      }
    } else {
      if (Serial && Serial.availableForWrite() > 32) {
        Serial.println("Warning: Frame dropped. Resetting I2C bus...");
      }
      Wire.end();
      delay(10);
      Wire.begin();
      Wire.setClock(100000);
    }
  }

  // Active LED Animation Engine
  if (currentPM25 == 0) {
    displayRainbowTrail();
  } 
  else if (currentPM25 <= 16) {
    uint8_t yellowLEDs = map(currentPM25, 1, 16, 1, 16);
    displayTransition(yellowLEDs, COLOR_GREEN, COLOR_YELLOW);
  } 
  else if (currentPM25 <= 35) {
    uint8_t orangeLEDs = map(currentPM25, 17, 35, 1, 16);
    displayTransition(orangeLEDs, COLOR_YELLOW, COLOR_ORANGE);
  } 
  else if (currentPM25 <= 75) {
    uint8_t redLEDs = map(currentPM25, 36, 75, 1, 16);
    displayTransition(redLEDs, COLOR_ORANGE, COLOR_RED);
  } 
  else {
    displayTransition(16, COLOR_RED, COLOR_RED);
  }

  delay(20); 
}