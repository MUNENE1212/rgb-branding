/**
 * @file patterns.h
 * @brief Pattern class declarations for RGB Branding System
 *
 * Defines the base Pattern class and four derived pattern classes:
 * - IdlePattern: Breathing colors, 30% brightness
 * - AttentionPattern: Moving bars, 50% brightness
 * - PromoPattern: Sparkle/confetti, 65% brightness
 * - LogoPattern: Static logo with subtle pulse, 20% brightness
 *
 * All patterns use millis()-based timing with NO delay() calls.
 */

#ifndef PATTERNS_H
#define PATTERNS_H

#include <FastLED.h>
#include "config.h"

// ============================================================================
// BASE PATTERN CLASS
// ============================================================================

/**
 * @class Pattern
 * @brief Abstract base class for all animation patterns
 *
 * Provides common interface and properties for pattern implementations.
 * Each pattern defines its own brightness level and frame timing.
 */
class Pattern {
public:
    /**
     * Pattern name for debugging and display
     */
    const char* name;

    /**
     * Target brightness for this pattern (0-255)
     * Capped at BRIGHTNESS_MAX (166) for power management
     */
    uint8_t targetBrightness;

    /**
     * Time between frames in milliseconds
     * Controls animation speed
     */
    uint16_t frameInterval;

    /**
     * Constructor
     * @param n Pattern name
     * @param bright Target brightness (will be capped at BRIGHTNESS_MAX)
     * @param interval Frame interval in ms
     */
    Pattern(const char* n, uint8_t bright, uint16_t interval);

    /**
     * Virtual destructor for proper cleanup
     */
    virtual ~Pattern();

    /**
     * Initialize pattern state
     * Called when pattern becomes active
     */
    virtual void init() = 0;

    /**
     * Update pattern for one frame
     * Called at intervals defined by frameInterval
     */
    virtual void update() = 0;

protected:
    /**
     * Track if pattern has been initialized
     */
    bool initialized;
};

// ============================================================================
// IDLE PATTERN
// ============================================================================

/**
 * @class IdlePattern
 * @brief Soft breathing animation with slow color cycle
 *
 * Power Target: <30W, 30% brightness
 * Animation: Rainbow gradient with sine-wave brightness modulation
 * Use Case: Default display when shop is open but no promotion active
 */
class IdlePattern : public Pattern {
private:
    /**
     * Current hue value for rainbow effect
     */
    uint8_t hue;

    /**
     * Current position in breathing cycle
     */
    uint16_t breathPosition;

    /**
     * Speed of color cycling
     */
    uint8_t hueSpeed;

public:
    /**
     * Constructor - sets 30% brightness, 50ms frame interval
     */
    IdlePattern();

    /**
     * Initialize pattern state
     */
    void init() override;

    /**
     * Update animation for one frame
     * Fills display with rainbow gradient and applies breathing effect
     */
    void update() override;
};

// ============================================================================
// ATTENTION PATTERN
// ============================================================================

/**
 * @class AttentionPattern
 * @brief Moving bars effect to draw attention
 *
 * Power Target: <50W, 50% brightness
 * Animation: Vertical or horizontal bars moving across display
 * Use Case: Sale announcements, new product highlights
 */
class AttentionPattern : public Pattern {
private:
    /**
     * Current position of the moving bar
     */
    uint16_t position;

    /**
     * Direction of movement (1 = forward, -1 = backward)
     */
    int8_t direction;

    /**
     * Current hue for the bar color
     */
    uint8_t barHue;

public:
    /**
     * Constructor - sets 50% brightness, 30ms frame interval
     */
    AttentionPattern();

    /**
     * Initialize pattern state
     */
    void init() override;

    /**
     * Update animation for one frame
     * Creates moving bars with trailing effect
     */
    void update() override;
};

// ============================================================================
// PROMO PATTERN
// ============================================================================

/**
 * @class PromoPattern
 * @brief Eye-catching sparkle/confetti effect for promotions
 *
 * Power Target: <80W, 65% brightness (maximum allowed)
 * Animation: Random sparkles with fade, colorful confetti
 * Use Case: Special promotions, festive displays, grand opening
 */
class PromoPattern : public Pattern {
private:
    /**
     * Frame counter for timing effects
     */
    uint16_t step;

    /**
     * Base hue for color cycling
     */
    uint8_t baseHue;

    /**
     * Counter for sparkle generation
     */
    uint16_t sparkleCount;

public:
    /**
     * Constructor - sets 65% brightness (max), 25ms frame interval
     */
    PromoPattern();

    /**
     * Initialize pattern state
     */
    void init() override;

    /**
     * Update animation for one frame
     * Creates random sparkles and confetti effects
     */
    void update() override;
};

// ============================================================================
// LOGO PATTERN
// ============================================================================

/**
 * @class LogoPattern
 * @brief Static logo display with subtle pulse animation
 *
 * Power Target: <20W, 20% brightness
 * Animation: Static logo with very slow brightness pulse
 * Use Case: Brand display, shop closed indicator, minimal mode
 */
class LogoPattern : public Pattern {
private:
    /**
     * Flag to track if logo has been drawn
     */
    bool logoDrawn;

    /**
     * Position in pulse cycle
     */
    uint16_t pulsePosition;

    /**
     * Stored base brightness for pulsing
     */
    uint8_t baseBrightness;

public:
    /**
     * Constructor - sets 20% brightness, 1000ms frame interval (slow)
     */
    LogoPattern();

    /**
     * Initialize pattern state
     */
    void init() override;

    /**
     * Update animation for one frame
     * Draws logo on first call, then applies subtle pulse
     */
    void update() override;

private:
    /**
     * Draw the shop logo on the display
     * Currently a placeholder - customize for actual logo
     */
    void drawLogo();

    /**
     * Draw a single character at specified position
     * @param c Character to draw
     * @param x Starting X position
     * @param y Starting Y position
     * @param color Character color
     */
    void drawChar(char c, uint8_t x, uint8_t y, CRGB color);
};

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * Calculate brightness value from percentage
 * @param percent Brightness percentage (0-100)
 * @return Brightness value (0-255), capped at BRIGHTNESS_MAX
 */
uint8_t percentToBrightness(uint8_t percent);

#endif // PATTERNS_H
