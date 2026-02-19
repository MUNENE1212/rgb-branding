/**
 * @file patterns.cpp
 * @brief Pattern implementations for RGB Branding System
 *
 * Implements four animation patterns:
 * 1. IdlePattern - Breathing rainbow, 30% brightness
 * 2. AttentionPattern - Moving bars, 50% brightness
 * 3. PromoPattern - Sparkle/confetti, 65% brightness
 * 4. LogoPattern - Static logo with pulse, 20% brightness
 *
 * All patterns use millis()-based timing - NO delay() calls.
 */

#include "patterns.h"
#include "power_manager.h"

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * Calculate brightness value from percentage
 * Maps 0-100% to 0-BRIGHTNESS_MAX (166)
 */
uint8_t percentToBrightness(uint8_t percent) {
    return PowerManager::percentToBrightness(percent);
}

// ============================================================================
// BASE PATTERN CLASS IMPLEMENTATION
// ============================================================================

Pattern::Pattern(const char* n, uint8_t bright, uint16_t interval)
    : name(n), frameInterval(interval), initialized(false) {
    // Cap brightness at maximum allowed value for power management
    targetBrightness = PowerManager::calculateSafeBrightness(bright);
}

Pattern::~Pattern() {
    // Base destructor - nothing to clean up
}

// ============================================================================
// IDLE PATTERN IMPLEMENTATION
// ============================================================================

IdlePattern::IdlePattern()
    : Pattern("Idle", percentToBrightness(BRIGHTNESS_IDLE_PERCENT), FRAME_INTERVAL_SLOW) {
    // Initialize member variables
    hue = 0;
    breathPosition = 0;
    hueSpeed = 1;  // Slow color cycling
}

void IdlePattern::init() {
    hue = 0;
    breathPosition = 0;
    initialized = true;

    // Clear display on initialization
    fill_solid(leds, NUM_LEDS, CRGB::Black);
}

void IdlePattern::update() {
    // Increment hue for slow color cycling
    hue += hueSpeed;

    // Update breath position for sine wave calculation
    // beatsin8 handles this internally, but we track for potential future use
    breathPosition += 1;

    // Fill entire display with rainbow gradient
    // Delta of 2 creates smooth color transitions across 1024 LEDs
    fill_rainbow(leds, NUM_LEDS, hue, 2);

    // Calculate breathing brightness using sine wave
    // 13 BPM = about 4.6 second breathing cycle
    // Range: 30-200 ensures visibility even at minimum
    uint8_t breathValue = beatsin8(BREATHING_BPM, BREATHING_MIN, BREATHING_MAX);

    // Apply breathing effect by scaling all LEDs
    // nscale8 reduces brightness proportionally
    nscale8(leds, NUM_LEDS, breathValue);

    // Note: FastLED.show() is called by AnimationEngine, not here
}

// ============================================================================
// ATTENTION PATTERN IMPLEMENTATION
// ============================================================================

AttentionPattern::AttentionPattern()
    : Pattern("Attention", percentToBrightness(BRIGHTNESS_ATTENTION_PERCENT), FRAME_INTERVAL_DEFAULT) {
    position = 0;
    direction = 1;
    barHue = 0;
}

void AttentionPattern::init() {
    position = 0;
    direction = 1;
    barHue = 0;
    initialized = true;

    // Clear display on initialization
    fill_solid(leds, NUM_LEDS, CRGB::Black);
}

void AttentionPattern::update() {
    // Fade existing content for trailing effect
    // Higher value = shorter trail
    fadeToBlackBy(leds, NUM_LEDS, 40);

    // Calculate current X position for moving bars
    // Creates two bars moving in tandem
    uint8_t x = position % PANEL_WIDTH;

    // Draw vertical bars at current position and mirrored position
    for (int y = 0; y < PANEL_HEIGHT; y++) {
        // Primary bar (left side of display)
        uint16_t idx1 = XY(x, y);
        if (idx1 < NUM_LEDS) {
            leds[idx1] = CHSV(barHue, 255, 255);
        }

        // Secondary bar (mirrored, creates wave effect)
        uint8_t mirroredX = (x + PANEL_WIDTH / 2) % PANEL_WIDTH;
        uint16_t idx2 = XY(mirroredX, y);
        if (idx2 < NUM_LEDS) {
            // Offset hue for secondary bar
            leds[idx2] = CHSV(barHue + 128, 255, 255);
        }
    }

    // Update position for next frame
    position += BAR_SPEED;

    // Slowly cycle through colors
    barHue += 2;

    // Reverse direction at edges (bouncing effect)
    // This creates a more dynamic attention-grabbing effect
    if (position >= PANEL_WIDTH * 2) {
        position = 0;
        barHue += 64;  // Shift colors when resetting
    }
}

// ============================================================================
// PROMO PATTERN IMPLEMENTATION
// ============================================================================

PromoPattern::PromoPattern()
    : Pattern("Promo", percentToBrightness(BRIGHTNESS_PROMO_PERCENT), FRAME_INTERVAL_FAST) {
    step = 0;
    baseHue = 0;
    sparkleCount = 0;
}

void PromoPattern::init() {
    step = 0;
    baseHue = 0;
    sparkleCount = 0;
    initialized = true;

    // Start with black background
    fill_solid(leds, NUM_LEDS, CRGB::Black);
}

void PromoPattern::update() {
    // Fade existing content for sparkle trail effect
    fadeToBlackBy(leds, NUM_LEDS, SPARKLE_FADE_RATE);

    // Generate new sparkles each frame
    // Number of sparkles creates density effect
    for (int i = 0; i < SPARKLE_DENSITY; i++) {
        // Random position for sparkle
        int pos = random16(NUM_LEDS);

        // Random color with full saturation
        // Use baseHue to create coordinated color themes
        uint8_t sparkleHue = baseHue + random8(64);  // 64 hue variance

        // Set sparkle LED
        // High value (255) for bright sparkles
        leds[pos] = CHSV(sparkleHue, 200, 255);
    }

    // Add occasional larger "confetti" bursts
    if (step % 10 == 0) {
        // Pick random center position
        uint16_t centerX = random8(PANEL_WIDTH);
        uint16_t centerY = random8(PANEL_HEIGHT);
        uint16_t centerIdx = XY(centerX, centerY);

        // Create small burst pattern
        for (int dx = -2; dx <= 2; dx++) {
            for (int dy = -2; dy <= 2; dy++) {
                int nx = centerX + dx;
                int ny = centerY + dy;

                // Bounds check
                if (nx >= 0 && nx < PANEL_WIDTH && ny >= 0 && ny < PANEL_HEIGHT) {
                    uint16_t idx = XY(nx, ny);
                    if (idx < NUM_LEDS) {
                        // Distance from center affects brightness
                        uint8_t dist = abs(dx) + abs(dy);
                        uint8_t bright = 255 - (dist * 50);
                        leds[idx] = CHSV(baseHue + random8(32), 255, bright);
                    }
                }
            }
        }
    }

    // Increment step counter
    step++;

    // Slowly shift base hue for color evolution
    if (step % 5 == 0) {
        baseHue++;
    }
}

// ============================================================================
// LOGO PATTERN IMPLEMENTATION
// ============================================================================

LogoPattern::LogoPattern()
    : Pattern("Logo", percentToBrightness(BRIGHTNESS_LOGO_PERCENT), 100) {  // 100ms interval for subtle effects
    logoDrawn = false;
    pulsePosition = 0;
    baseBrightness = percentToBrightness(BRIGHTNESS_LOGO_PERCENT);
}

void LogoPattern::init() {
    logoDrawn = false;
    pulsePosition = 0;
    initialized = true;

    // Clear display
    fill_solid(leds, NUM_LEDS, CRGB::Black);
}

void LogoPattern::update() {
    // Draw logo only once on first update
    if (!logoDrawn) {
        drawLogo();
        logoDrawn = true;
    }

    // Apply subtle pulse effect to entire logo
    // Very slow pulse (5 BPM) for subtle animation
    pulsePosition++;

    // Calculate pulse brightness
    // beatsin8 returns value based on internal beat tracking
    uint8_t pulseValue = beatsin8(LOGO_PULSE_BPM, 200, 255, pulsePosition * 8);

    // Apply subtle brightness modulation
    // Using nscale8_video preserves black pixels
    nscale8_video(leds, NUM_LEDS, pulseValue);
}

void LogoPattern::drawLogo() {
    // Clear to background color first
    fill_solid(leds, NUM_LEDS, BRAND_COLOR_BACKGROUND);

    // Draw "VAITE" text as placeholder logo
    // This is a simple implementation - can be customized with actual logo artwork

    // Starting position for centered text
    // "VAITE" is 5 characters, each approximately 4 pixels wide
    uint8_t startX = (PANEL_WIDTH - 20) / 2;  // Center horizontally
    uint8_t startY = (PANEL_HEIGHT - 5) / 2;   // Center vertically

    // Brand color for logo
    CRGB logoColor = BRAND_COLOR_PRIMARY;

    // Draw each character of "VAITE"
    drawChar('V', startX, startY, logoColor);
    drawChar('A', startX + 4, startY, logoColor);
    drawChar('I', startX + 8, startY, logoColor);
    drawChar('T', startX + 12, startY, logoColor);
    drawChar('E', startX + 16, startY, logoColor);

    // Add a subtle underline or decorative element
    for (uint8_t x = startX; x < startX + 20; x++) {
        uint16_t idx = XY(x, startY + 6);
        if (idx < NUM_LEDS) {
            leds[idx] = BRAND_COLOR_SECONDARY;
        }
    }
}

void LogoPattern::drawChar(char c, uint8_t x, uint8_t y, CRGB color) {
    // Simple 3x5 font definition for basic characters
    // Each character is defined as 5 rows of 3 bits

    // Font data: 5 bytes per character, each byte represents a row
    // Bits 0-2 represent the 3 columns of the character
    static const uint8_t font[][5] = {
        // 'V' - inverted triangle
        {0b101, 0b101, 0b101, 0b010, 0b010},
        // 'A' - triangle with bar
        {0b010, 0b101, 0b111, 0b101, 0b101},
        // 'I' - vertical line
        {0b010, 0b010, 0b010, 0b010, 0b010},
        // 'T' - top bar with stem
        {0b111, 0b010, 0b010, 0b010, 0b010},
        // 'E' - left side with horizontal bars
        {0b111, 0b100, 0b110, 0b100, 0b111},
        // Space
        {0b000, 0b000, 0b000, 0b000, 0b000}
    };

    // Map character to font index
    uint8_t charIndex = 5;  // Default to space
    switch (c) {
        case 'V': charIndex = 0; break;
        case 'A': charIndex = 1; break;
        case 'I': charIndex = 2; break;
        case 'T': charIndex = 3; break;
        case 'E': charIndex = 4; break;
        default:  charIndex = 5; break;
    }

    // Draw the character pixel by pixel
    for (uint8_t row = 0; row < 5; row++) {
        uint8_t rowData = font[charIndex][row];
        for (uint8_t col = 0; col < 3; col++) {
            if (rowData & (1 << (2 - col))) {  // Check if bit is set
                uint8_t px = x + col;
                uint8_t py = y + row;

                // Bounds check
                if (px < PANEL_WIDTH && py < PANEL_HEIGHT) {
                    uint16_t idx = XY(px, py);
                    if (idx < NUM_LEDS) {
                        leds[idx] = color;
                    }
                }
            }
        }
    }
}

// ============================================================================
// COORDINATE MAPPING FUNCTIONS
// ============================================================================

/**
 * Convert XY coordinates to LED index for serpentine layout
 * Handles the back-and-forth wiring pattern of LED panels
 */
uint16_t XY(uint8_t x, uint8_t y) {
    // Bounds check
    if (x >= PANEL_WIDTH || y >= PANEL_HEIGHT) {
        return NUM_LEDS - 1;  // Return last LED as safe default
    }

    uint16_t index;

    if (y % 2 == 0) {
        // Even rows: left to right
        index = (y * PANEL_WIDTH) + x;
    } else {
        // Odd rows: right to left (serpentine)
        index = (y * PANEL_WIDTH) + (PANEL_WIDTH - 1 - x);
    }

    return index;
}

/**
 * Panel-aware coordinate mapping
 * Considers physical panel boundaries for more complex layouts
 */
uint16_t XY_Panel(uint8_t x, uint8_t y) {
    // Bounds check
    if (x >= PANEL_WIDTH || y >= PANEL_HEIGHT) {
        return NUM_LEDS - 1;
    }

    // Determine which panel (0-3)
    uint8_t panelX = x / SINGLE_PANEL_WIDTH;  // 0 or 1
    uint8_t panelY = y / SINGLE_PANEL_HEIGHT; // 0 or 1
    uint8_t panel = panelY * 2 + panelX;

    // Local coordinates within panel
    uint8_t localX = x % SINGLE_PANEL_WIDTH;
    uint8_t localY = y % SINGLE_PANEL_HEIGHT;

    // Serpentine within panel
    uint16_t localIndex;
    if (localY % 2 == 0) {
        // Even rows: left to right
        localIndex = localY * SINGLE_PANEL_WIDTH + localX;
    } else {
        // Odd rows: right to left
        localIndex = localY * SINGLE_PANEL_WIDTH + (SINGLE_PANEL_WIDTH - 1 - localX);
    }

    // Combine panel offset with local index
    return (panel * 256) + localIndex;
}
