/**
 * @file animation_engine.h
 * @brief Animation engine class declaration for RGB Branding System
 *
 * Manages pattern lifecycle, transitions between patterns, and timing.
 * Uses millis()-based timing with NO delay() calls for non-blocking operation.
 */

#ifndef ANIMATION_ENGINE_H
#define ANIMATION_ENGINE_H

#include <FastLED.h>
#include "config.h"
#include "patterns.h"

// ============================================================================
// ANIMATION ENGINE CLASS
// ============================================================================

/**
 * @class AnimationEngine
 * @brief Core animation management system
 *
 * Responsibilities:
 * - Pattern lifecycle management (init, update)
 * - Smooth transitions between patterns
 * - Frame timing using millis()
 * - Power management integration
 *
 * Usage:
 * @code
 * AnimationEngine engine;
 * engine.init();
 * engine.setPattern(new IdlePattern());
 *
 * void loop() {
 *     engine.update();
 * }
 * @endcode
 */
class AnimationEngine {
private:
    /**
     * Currently active pattern
     */
    Pattern* currentPattern;

    /**
     * Next pattern during transition
     */
    Pattern* nextPattern;

    /**
     * Timestamp of last frame update
     */
    unsigned long lastFrameTime;

    /**
     * Flag indicating transition in progress
     */
    bool transitioning;

    /**
     * Current step in transition (0 to TRANSITION_STEPS)
     */
    uint8_t transitionProgress;

    /**
     * Timestamp when transition started
     */
    unsigned long transitionStartTime;

    /**
     * Temporary buffer for crossfade transition
     * Stores the "fade out" frame from current pattern
     */
    CRGB transitionBuffer[NUM_LEDS];

    /**
     * Current mode index for cycling through patterns
     */
    uint8_t currentModeIndex;

    /**
     * Total number of available patterns
     */
    static const uint8_t MODE_COUNT = 4;

    /**
     * Array of pattern pointers for mode cycling
     */
    Pattern* modes[MODE_COUNT];

public:
    /**
     * Constructor
     */
    AnimationEngine();

    /**
     * Destructor - cleans up pattern memory
     */
    ~AnimationEngine();

    /**
     * Initialize the animation engine
     * Must be called before update()
     */
    void init();

    /**
     * Update animation state
     * Should be called every loop iteration
     * Handles frame timing and transitions internally
     */
    void update();

    /**
     * Set the active pattern
     * @param pattern Pointer to pattern instance
     * @param withTransition Enable smooth transition (default: true)
     */
    void setPattern(Pattern* pattern, bool withTransition = true);

    /**
     * Cycle to the next pattern in the mode list
     * @param withTransition Enable smooth transition (default: true)
     */
    void nextPattern(bool withTransition = true);

    /**
     * Get the current pattern name
     * @return Pattern name string
     */
    const char* getCurrentPatternName() const;

    /**
     * Check if engine is currently transitioning between patterns
     * @return true if transition in progress
     */
    bool isTransitioning() const;

    /**
     * Get the current mode index
     * @return Mode index (0-3)
     */
    uint8_t getCurrentModeIndex() const;

    /**
     * Get total number of available modes
     * @return Mode count
     */
    uint8_t getModeCount() const;

private:
    /**
     * Handle pattern transition logic
     * Called during update() when transitioning is true
     */
    void updateTransition();

    /**
     * Start a new transition
     * @param pattern Target pattern
     */
    void startTransition(Pattern* pattern);

    /**
     * Complete the current transition
     * Switches to nextPattern and cleans up
     */
    void completeTransition();

    /**
     * Blend between two frames for transition
     * @param progress Transition progress (0.0 to 1.0)
     */
    void blendFrames(float progress);

    /**
     * Register a pattern in the modes array
     * @param index Mode index
     * @param pattern Pattern pointer
     */
    void registerMode(uint8_t index, Pattern* pattern);

    /**
     * Check if it is time to render a new frame
     * @return true if frameInterval has elapsed
     */
    bool shouldRenderFrame() const;
};

// ============================================================================
// GLOBAL ENGINE INSTANCE
// ============================================================================

/**
 * Global animation engine instance
 * Defined as extern here, instantiated in main .ino file
 */
extern AnimationEngine* engine;

#endif // ANIMATION_ENGINE_H
