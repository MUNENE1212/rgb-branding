/**
 * @file config.h
 * @brief Hardware configuration and constants for RGB Branding System
 *
 * Project: Vaite Mini Electronic & Accessories Shop
 * Target: ESP32 DevKit V1 with 4x WS2812B 8x32 Panels (1024 LEDs)
 *
 * @note All timing values use millis() - NO delay() calls
 * @note Brightness capped at 65% for power management (10A PSU limit)
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <FastLED.h>

// ============================================================================
// HARDWARE CONFIGURATION
// ============================================================================

/**
 * Total number of LEDs in the display
 * 4 panels x 256 LEDs per panel = 1024 LEDs
 */
#define NUM_LEDS 1024

/**
 * GPIO pin for LED data output
 * Using GPIO 18 for primary data line
 * Level shifter (74AHCT125) recommended for 3.3V to 5V conversion
 */
#define DATA_PIN 18

/**
 * Maximum brightness level (0-255)
 * Capped at 166 (65% of 255) to stay within 10A power supply limit
 * Calculation: 1024 LEDs x 60mA x 0.65 = ~40A equivalent, derated to ~8A
 */
#define BRIGHTNESS_MAX 166

/**
 * Display dimensions in LEDs
 * Effective resolution after 2x2 panel arrangement
 */
#define PANEL_WIDTH 64
#define PANEL_HEIGHT 16

/**
 * Single panel dimensions
 * Each WS2812B 8x32 flexible panel
 */
#define SINGLE_PANEL_WIDTH 32
#define SINGLE_PANEL_HEIGHT 8

// ============================================================================
// POWER MANAGEMENT
// ============================================================================

/**
 * Maximum allowed current in Amperes
 * 80% of 10A supply = 8A safe operating limit
 */
#define MAX_CURRENT_AMPS 8.0

/**
 * Milliamps per LED at full white (100% brightness)
 * WS2812B specification: 60mA per LED at full white
 */
#define MA_PER_LED_FULL 60

// ============================================================================
// ANIMATION TIMING
// ============================================================================

/**
 * Default frame interval in milliseconds
 * ~30 FPS for smooth animation (1000ms / 30 = 33.33ms)
 */
#define FRAME_INTERVAL_DEFAULT 33

/**
 * Frame interval for fast animations (attention, promo)
 * ~40 FPS for snappy response
 */
#define FRAME_INTERVAL_FAST 25

/**
 * Frame interval for slow animations (idle, logo)
 * ~15 FPS for subtle effects
 */
#define FRAME_INTERVAL_SLOW 66

/**
 * Transition duration in milliseconds
 * Time for smooth crossfade between patterns
 */
#define TRANSITION_DURATION_MS 500

/**
 * Number of steps in pattern transition
 * More steps = smoother transition
 */
#define TRANSITION_STEPS 30

// ============================================================================
// PIN DEFINITIONS
// ============================================================================

/**
 * Mode button input pin
 * Active LOW with internal pull-up resistor
 * Press to cycle through animation modes
 */
#define MODE_BUTTON_PIN 21

/**
 * Status LED output pin
 * Onboard or external LED for system status indication
 * Blinks on mode change, solid during normal operation
 */
#define STATUS_LED_PIN 22

/**
 * Debug output pin (optional)
 * Serial debug output for troubleshooting
 */
#define DEBUG_PIN 23

// ============================================================================
// BRIGHTNESS LEVELS BY PATTERN
// ============================================================================

/**
 * Brightness percentages for each pattern type
 * Values are percentage of BRIGHTNESS_MAX, not raw 0-255
 * Power budget management based on architecture spec
 */

// Idle pattern: 30% brightness, ~30W power draw
#define BRIGHTNESS_IDLE_PERCENT 30

// Attention pattern: 50% brightness, ~50W power draw
#define BRIGHTNESS_ATTENTION_PERCENT 50

// Promo pattern: 65% brightness (maximum allowed), ~65W power draw
#define BRIGHTNESS_PROMO_PERCENT 65

// Logo pattern: 20% brightness, minimal power for static display
#define BRIGHTNESS_LOGO_PERCENT 20

// ============================================================================
// ANIMATION SPECIFIC CONSTANTS
// ============================================================================

// Idle pattern: Breathing effect
#define BREATHING_BPM 13           // Beats per minute for breathing
#define BREATHING_MIN 30           // Minimum brightness in breath cycle
#define BREATHING_MAX 200          // Maximum brightness in breath cycle

// Attention pattern: Moving bars
#define BAR_SPEED 1                // Pixels per frame
#define BAR_TRAIL_LENGTH 8         // Trail length behind moving bar

// Promo pattern: Confetti/sparkle
#define SPARKLE_DENSITY 10         // New sparkles per frame
#define SPARKLE_FADE_RATE 10       // Fade to black rate (0-255)

// Logo pattern: Subtle pulse
#define LOGO_PULSE_BPM 5           // Very slow pulse for logo

// ============================================================================
// COLOR PALETTE
// ============================================================================

/**
 * Brand colors for Vaite Mini Electronic & Accessories Shop
 * Colors chosen for visibility and energy efficiency
 */

// Primary brand color: Warm orange (energy efficient on WS2812B)
#define BRAND_COLOR_PRIMARY CRGB(255, 120, 0)

// Secondary brand color: Cool cyan
#define BRAND_COLOR_SECONDARY CRGB(0, 200, 255)

// Accent color: Bright white (use sparingly - high power)
#define BRAND_COLOR_ACCENT CRGB(255, 255, 255)

// Background color: Off/dark for contrast
#define BRAND_COLOR_BACKGROUND CRGB(5, 5, 10)

// ============================================================================
// DEBUG CONFIGURATION
// ============================================================================

/**
 * Enable serial debug output
 * Comment out to disable debug output in production
 */
#define DEBUG_SERIAL

/**
 * Serial baud rate for debug output
 */
#define SERIAL_BAUD_RATE 115200

/**
 * Enable FPS counter in serial output
 * Useful for performance tuning
 */
// #define DEBUG_FPS

// ============================================================================
// FUNCTION PROTOTYPES
// ============================================================================

/**
 * Convert XY coordinates to LED index for serpentine layout
 * Required for proper pixel mapping on 64x16 display
 *
 * @param x X coordinate (0 to PANEL_WIDTH-1)
 * @param y Y coordinate (0 to PANEL_HEIGHT-1)
 * @return LED index (0 to NUM_LEDS-1)
 */
uint16_t XY(uint8_t x, uint8_t y);

/**
 * Panel-aware coordinate mapping
 * Alternative approach considering physical panel boundaries
 *
 * @param x X coordinate (0 to PANEL_WIDTH-1)
 * @param y Y coordinate (0 to PANEL_HEIGHT-1)
 * @return LED index (0 to NUM_LEDS-1)
 */
uint16_t XY_Panel(uint8_t x, uint8_t y);

// ============================================================================
// GLOBAL LED ARRAY
// ============================================================================

/**
 * Global LED data array
 * Defined as extern here, instantiated in main .ino file
 */
extern CRGB leds[NUM_LEDS];

#endif // CONFIG_H
