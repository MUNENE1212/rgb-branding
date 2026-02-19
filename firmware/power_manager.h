/**
 * @file power_manager.h
 * @brief Power management utilities for RGB Branding System
 *
 * Provides power limiting functions to ensure the system stays within
 * the 10A power supply limit. Implements software-based current limiting
 * and brightness capping.
 *
 * Power Budget:
 * - Power Supply: 5V 10A (50W)
 * - Safe Operating Limit: 8A (80% of capacity)
 * - Maximum Brightness: 166 (65% of 255)
 */

#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <FastLED.h>
#include "config.h"

// ============================================================================
// POWER MANAGER CLASS
// ============================================================================

/**
 * @class PowerManager
 * @brief Static utility class for power management
 *
 * All methods are static - no instantiation required.
 * Use to calculate safe brightness levels and estimate power draw.
 */
class PowerManager {
public:
    /**
     * Maximum allowed brightness (65% of 255)
     * This is the absolute cap regardless of requested brightness
     */
    static const uint8_t MAX_BRIGHTNESS = BRIGHTNESS_MAX;  // 166

    /**
     * Maximum safe current in Amps (80% of 10A supply)
     */
    static constexpr float MAX_CURRENT_AMPS = 8.0f;

    /**
     * Calculate safe brightness value from requested brightness
     * Ensures brightness never exceeds MAX_BRIGHTNESS
     *
     * @param requested Requested brightness (0-255)
     * @return Safe brightness value, capped at MAX_BRIGHTNESS
     *
     * @example
     * uint8_t safe = PowerManager::calculateSafeBrightness(255);
     * // Returns 166 (MAX_BRIGHTNESS)
     */
    static uint8_t calculateSafeBrightness(uint8_t requested);

    /**
     * Calculate brightness from percentage
     * Percentage is of MAX_BRIGHTNESS, not full 255
     *
     * @param percent Brightness percentage (0-100)
     * @return Brightness value (0 to MAX_BRIGHTNESS)
     *
     * @example
     * uint8_t bright = PowerManager::percentToBrightness(50);
     * // Returns 83 (50% of 166)
     */
    static uint8_t percentToBrightness(uint8_t percent);

    /**
     * Estimate current draw for the current LED state
     * Calculates based on actual LED values, not just brightness
     *
     * @return Estimated current draw in milliamps
     *
     * @note This is an approximation. Actual draw may vary.
     */
    static uint32_t estimateCurrentDraw();

    /**
     * Check if current draw is within safe limits
     *
     * @return true if estimated current is below MAX_CURRENT_AMPS
     */
    static bool isWithinLimits();

    /**
     * Apply dynamic power limiting
     * Scales down brightness if estimated current exceeds limits
     *
     * @note Call after setting LEDs but before FastLED.show()
     */
    static void applyPowerLimiting();

    /**
     * Get power statistics as formatted string
     * Useful for debugging and monitoring
     *
     * @param buffer Buffer to write statistics string
     * @param bufferSize Size of buffer
     */
    static void getPowerStats(char* buffer, size_t bufferSize);

    /**
     * Calculate power in watts for given current
     *
     * @param currentMA Current in milliamps
     * @return Power in watts
     */
    static float calculateWatts(uint32_t currentMA);

private:
    /**
     * Prevent instantiation
     */
    PowerManager() = delete;

    /**
     * Per-LED current at full white (60mA per WS2812B spec)
     */
    static constexpr float MA_PER_LED_FULL = 60.0f;
};

// ============================================================================
// INLINE IMPLEMENTATIONS
// ============================================================================

inline uint8_t PowerManager::calculateSafeBrightness(uint8_t requested) {
    return (requested > MAX_BRIGHTNESS) ? MAX_BRIGHTNESS : requested;
}

inline uint8_t PowerManager::percentToBrightness(uint8_t percent) {
    // Constrain percent to 0-100
    if (percent > 100) percent = 100;

    // Calculate as percentage of MAX_BRIGHTNESS (166)
    return (uint8_t)((percent * MAX_BRIGHTNESS) / 100);
}

inline uint32_t PowerManager::estimateCurrentDraw() {
    uint32_t totalCurrent = 0;

    // Sum up current draw estimate for each LED
    // Each LED draws current proportional to its RGB values
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
        // Average of RGB channels gives approximate current
        // At full white (255,255,255), this should equal 60mA
        uint8_t avgBrightness = (leds[i].r + leds[i].g + leds[i].b) / 3;
        float ledCurrent = (avgBrightness / 255.0f) * MA_PER_LED_FULL;
        totalCurrent += (uint32_t)ledCurrent;
    }

    // Add base current for controller and other components (~200mA)
    totalCurrent += 200;

    return totalCurrent;
}

inline bool PowerManager::isWithinLimits() {
    return estimateCurrentDraw() < (MAX_CURRENT_AMPS * 1000);
}

inline void PowerManager::applyPowerLimiting() {
    uint32_t estimated = estimateCurrentDraw();
    uint32_t maxCurrentMA = (uint32_t)(MAX_CURRENT_AMPS * 1000);

    if (estimated > maxCurrentMA) {
        // Calculate scale factor to bring current within limits
        float scale = (float)maxCurrentMA / (float)estimated;

        // Apply scale to all LEDs
        for (uint16_t i = 0; i < NUM_LEDS; i++) {
            leds[i].r = (uint8_t)(leds[i].r * scale);
            leds[i].g = (uint8_t)(leds[i].g * scale);
            leds[i].b = (uint8_t)(leds[i].b * scale);
        }
    }
}

inline float PowerManager::calculateWatts(uint32_t currentMA) {
    return (currentMA / 1000.0f) * 5.0f;  // 5V system
}

inline void PowerManager::getPowerStats(char* buffer, size_t bufferSize) {
    uint32_t current = estimateCurrentDraw();
    float watts = calculateWatts(current);
    float utilization = (current / (MAX_CURRENT_AMPS * 1000.0f)) * 100.0f;

    snprintf(buffer, bufferSize,
             "Power: %.1fW | Current: %lumA | Utilization: %.1f%%",
             watts, current, utilization);
}

#endif // POWER_MANAGER_H
