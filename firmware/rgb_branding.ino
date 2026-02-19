/**
 * @file rgb_branding.ino
 * @brief Main Arduino file for RGB Branding System
 *
 * Project: Vaite Mini Electronic & Accessories Shop
 * Hardware: ESP32 DevKit V1 + 4x WS2812B 8x32 Panels (1024 LEDs)
 *
 * Features:
 * - 4 animation modes: Idle, Attention, Promo, Logo
 * - Non-blocking animation using millis()
 * - Smooth transitions between patterns
 * - Power limiting for 10A supply
 * - Mode button for manual pattern selection
 *
 * @author Vaite Mini Electronic & Accessories Shop
 * @version 1.0
 * @date February 2026
 */

// ============================================================================
// INCLUDES
// ============================================================================

#include <FastLED.h>
#include "config.h"
#include "patterns.h"
#include "animation_engine.h"
#include "power_manager.h"

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

/**
 * Global LED array
 * Frame buffer for all 1024 LEDs
 */
CRGB leds[NUM_LEDS];

/**
 * Animation engine instance
 * Manages patterns and transitions
 */
AnimationEngine animEngine;

/**
 * Button debouncing variables
 */
unsigned long lastButtonPress = 0;
const unsigned long DEBOUNCE_DELAY = 200;  // 200ms debounce

/**
 * Status LED blink timer
 */
unsigned long statusLedLastToggle = 0;
bool statusLedState = false;

// ============================================================================
// SETUP
// ============================================================================

void setup() {
    // Initialize serial debug output
#ifdef DEBUG_SERIAL
    Serial.begin(SERIAL_BAUD_RATE);
    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("RGB Branding System v1.0"));
    Serial.println(F("Vaite Mini Electronic & Accessories Shop"));
    Serial.println(F("========================================"));
    Serial.println();
#endif

    // Initialize status LED
    pinMode(STATUS_LED_PIN, OUTPUT);
    digitalWrite(STATUS_LED_PIN, HIGH);  // On during setup
    statusLedState = true;

    // Initialize mode button with internal pull-up
    pinMode(MODE_BUTTON_PIN, INPUT_PULLUP);

    // Initialize FastLED
#ifdef DEBUG_SERIAL
    Serial.println(F("Initializing FastLED..."));
    Serial.print(F("  LED Count: "));
    Serial.println(NUM_LEDS);
    Serial.print(F("  Data Pin: "));
    Serial.println(DATA_PIN);
    Serial.print(F("  Max Brightness: "));
    Serial.println(BRIGHTNESS_MAX);
#endif

    // Add LEDs to FastLED manager
    // Using ESP32 default RMT driver for WS2812B
    FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);

    // Set initial brightness (will be overridden by pattern)
    FastLED.setBrightness(BRIGHTNESS_MAX);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, 8000);  // 5V, 8A max

    // Clear all LEDs to off state
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();

#ifdef DEBUG_SERIAL
    Serial.println(F("FastLED initialized successfully"));
#endif

    // Initialize animation engine
#ifdef DEBUG_SERIAL
    Serial.println(F("Initializing Animation Engine..."));
#endif

    animEngine.init();

#ifdef DEBUG_SERIAL
    Serial.print(F("Initial pattern: "));
    Serial.println(animEngine.getCurrentPatternName());
    Serial.println();
    Serial.println(F("System ready!"));
    Serial.println(F("Press mode button to cycle patterns"));
    Serial.println();
#endif

    // Turn off status LED after successful setup
    digitalWrite(STATUS_LED_PIN, LOW);
    statusLedState = false;
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
    // Handle button input for mode cycling
    handleButton();

    // Update animation engine
    // This handles timing, transitions, and rendering
    animEngine.update();

    // Update status LED
    updateStatusLed();

#ifdef DEBUG_FPS
    // Print FPS every second
    static unsigned long lastFpsPrint = 0;
    static uint16_t frameCount = 0;
    frameCount++;

    if (millis() - lastFpsPrint >= 1000) {
        Serial.print(F("FPS: "));
        Serial.println(frameCount);
        frameCount = 0;
        lastFpsPrint = millis();
    }
#endif
}

// ============================================================================
// BUTTON HANDLING
// ============================================================================

/**
 * Handle mode button input with debouncing
 * Cycles to next pattern on button press
 */
void handleButton() {
    // Read button state (active LOW with pull-up)
    int buttonState = digitalRead(MODE_BUTTON_PIN);

    // Check for button press (LOW = pressed)
    if (buttonState == LOW) {
        unsigned long now = millis();

        // Debounce check
        if (now - lastButtonPress >= DEBOUNCE_DELAY) {
            // Valid button press
            lastButtonPress = now;

#ifdef DEBUG_SERIAL
            Serial.println(F("Button pressed - cycling to next pattern"));
#endif

            // Cycle to next pattern with transition
            animEngine.nextPattern(true);

            // Flash status LED to indicate mode change
            flashStatusLed();
        }
    }
}

// ============================================================================
// STATUS LED FUNCTIONS
// ============================================================================

/**
 * Update status LED state
 * Blinks during transitions, solid otherwise
 */
void updateStatusLed() {
    unsigned long now = millis();

    if (animEngine.isTransitioning()) {
        // Fast blink during transition (100ms interval)
        if (now - statusLedLastToggle >= 100) {
            statusLedState = !statusLedState;
            digitalWrite(STATUS_LED_PIN, statusLedState ? HIGH : LOW);
            statusLedLastToggle = now;
        }
    } else {
        // Slow pulse during normal operation
        // Using sine wave for smooth pulse
        uint8_t pulseValue = beatsin8(30, 0, 50);  // 30 BPM, 0-50 brightness
        analogWrite(STATUS_LED_PIN, pulseValue);
    }
}

/**
 * Flash status LED to indicate mode change
 */
void flashStatusLed() {
    // Quick double flash
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(50);  // Short delay is acceptable here (not in animation loop)
    digitalWrite(STATUS_LED_PIN, LOW);
    delay(50);
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(50);
    digitalWrite(STATUS_LED_PIN, LOW);
}

// ============================================================================
// DIAGNOSTIC FUNCTIONS
// ============================================================================

/**
 * Print current system status to serial
 * Useful for debugging and monitoring
 */
void printSystemStatus() {
#ifdef DEBUG_SERIAL
    Serial.println();
    Serial.println(F("--- System Status ---"));
    Serial.print(F("Pattern: "));
    Serial.println(animEngine.getCurrentPatternName());
    Serial.print(F("Mode Index: "));
    Serial.println(animEngine.getCurrentModeIndex());
    Serial.print(F("Transitioning: "));
    Serial.println(animEngine.isTransitioning() ? F("Yes") : F("No"));

    // Power statistics
    char powerStats[64];
    PowerManager::getPowerStats(powerStats, sizeof(powerStats));
    Serial.println(powerStats);

    // Memory info
    Serial.print(F("Free Heap: "));
    Serial.print(ESP.getFreeHeap());
    Serial.println(F(" bytes"));

    Serial.println(F("---------------------"));
    Serial.println();
#endif
}

/**
 * Run LED test sequence
 * Can be called from serial command or on startup
 */
void runLedTest() {
#ifdef DEBUG_SERIAL
    Serial.println(F("Running LED test sequence..."));
#endif

    // Test 1: All red
    fill_solid(leds, NUM_LEDS, CRGB::Red);
    FastLED.show();
    delay(500);

    // Test 2: All green
    fill_solid(leds, NUM_LEDS, CRGB::Green);
    FastLED.show();
    delay(500);

    // Test 3: All blue
    fill_solid(leds, NUM_LEDS, CRGB::Blue);
    FastLED.show();
    delay(500);

    // Test 4: All white (check power)
    fill_solid(leds, NUM_LEDS, CRGB::White);
    FastLED.setBrightness(BRIGHTNESS_MAX);
    FastLED.show();
    delay(500);

    // Test 5: Rainbow
    fill_rainbow(leds, NUM_LEDS, 0, 1);
    FastLED.show();
    delay(1000);

    // Clear and return
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();

#ifdef DEBUG_SERIAL
    Serial.println(F("LED test complete"));
#endif
}
