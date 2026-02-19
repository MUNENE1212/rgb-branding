/**
 * @file animation_engine.cpp
 * @brief Animation engine implementation for RGB Branding System
 *
 * Implements the core animation management system including:
 * - Pattern lifecycle management
 * - Smooth transitions between patterns
 * - Frame timing using millis()
 * - Mode cycling functionality
 */

#include "animation_engine.h"
#include "power_manager.h"

// ============================================================================
// GLOBAL ENGINE INSTANCE
// ============================================================================

AnimationEngine* engine = nullptr;

// ============================================================================
// ANIMATION ENGINE IMPLEMENTATION
// ============================================================================

AnimationEngine::AnimationEngine()
    : currentPattern(nullptr)
    , nextPattern(nullptr)
    , lastFrameTime(0)
    , transitioning(false)
    , transitionProgress(0)
    , transitionStartTime(0)
    , currentModeIndex(0) {
    // Initialize modes array to nullptr
    for (uint8_t i = 0; i < MODE_COUNT; i++) {
        modes[i] = nullptr;
    }
}

AnimationEngine::~AnimationEngine() {
    // Clean up pattern memory
    for (uint8_t i = 0; i < MODE_COUNT; i++) {
        if (modes[i] != nullptr) {
            delete modes[i];
            modes[i] = nullptr;
        }
    }
}

void AnimationEngine::init() {
    // Reset timing
    lastFrameTime = millis();
    transitioning = false;
    transitionProgress = 0;

    // Create and register pattern instances
    // These are created once and reused for mode cycling
    registerMode(0, new IdlePattern());
    registerMode(1, new AttentionPattern());
    registerMode(2, new PromoPattern());
    registerMode(3, new LogoPattern());

    // Set initial pattern without transition
    if (modes[0] != nullptr) {
        setPattern(modes[0], false);
    }

#ifdef DEBUG_SERIAL
    Serial.println(F("AnimationEngine: Initialized"));
    Serial.print(F("  Modes available: "));
    Serial.println(MODE_COUNT);
#endif
}

void AnimationEngine::registerMode(uint8_t index, Pattern* pattern) {
    if (index < MODE_COUNT && pattern != nullptr) {
        modes[index] = pattern;
    }
}

void AnimationEngine::update() {
    unsigned long now = millis();

    // Handle transition if in progress
    if (transitioning) {
        updateTransition();
        return;
    }

    // Normal pattern update - check if it's time for a new frame
    if (currentPattern != nullptr && shouldRenderFrame()) {
        // Update the pattern
        currentPattern->update();

        // Apply power limiting before showing
        PowerManager::applyPowerLimiting();

        // Render the frame
        FastLED.show();

        // Update timing
        lastFrameTime = now;
    }
}

bool AnimationEngine::shouldRenderFrame() const {
    if (currentPattern == nullptr) {
        return false;
    }

    unsigned long now = millis();
    return (now - lastFrameTime) >= currentPattern->frameInterval;
}

void AnimationEngine::setPattern(Pattern* pattern, bool withTransition) {
    if (pattern == nullptr) {
#ifdef DEBUG_SERIAL
        Serial.println(F("AnimationEngine: Cannot set null pattern"));
#endif
        return;
    }

    if (withTransition && currentPattern != nullptr) {
        // Start transition to new pattern
        startTransition(pattern);
    } else {
        // Immediate switch (no transition)
        currentPattern = pattern;
        currentPattern->init();

        // Set brightness for this pattern
        FastLED.setBrightness(currentPattern->targetBrightness);

#ifdef DEBUG_SERIAL
        Serial.print(F("AnimationEngine: Switched to pattern: "));
        Serial.println(currentPattern->name);
#endif
    }
}

void AnimationEngine::nextPattern(bool withTransition) {
    // Cycle to next mode
    currentModeIndex = (currentModeIndex + 1) % MODE_COUNT;

    if (modes[currentModeIndex] != nullptr) {
        setPattern(modes[currentModeIndex], withTransition);
    }

#ifdef DEBUG_SERIAL
    Serial.print(F("AnimationEngine: Mode index: "));
    Serial.println(currentModeIndex);
#endif
}

const char* AnimationEngine::getCurrentPatternName() const {
    if (currentPattern != nullptr) {
        return currentPattern->name;
    }
    return "None";
}

bool AnimationEngine::isTransitioning() const {
    return transitioning;
}

uint8_t AnimationEngine::getCurrentModeIndex() const {
    return currentModeIndex;
}

uint8_t AnimationEngine::getModeCount() const {
    return MODE_COUNT;
}

void AnimationEngine::startTransition(Pattern* pattern) {
    if (pattern == nullptr) {
        return;
    }

    // Store reference to next pattern
    nextPattern = pattern;

    // Copy current LED state to transition buffer
    // This captures the "fade out" starting point
    memcpy(transitionBuffer, leds, NUM_LEDS * sizeof(CRGB));

    // Initialize transition state
    transitioning = true;
    transitionProgress = 0;
    transitionStartTime = millis();

    // Initialize the next pattern (but don't set as current yet)
    nextPattern->init();

#ifdef DEBUG_SERIAL
    Serial.print(F("AnimationEngine: Starting transition to: "));
    Serial.println(nextPattern->name);
#endif
}

void AnimationEngine::updateTransition() {
    unsigned long now = millis();
    unsigned long elapsed = now - transitionStartTime;

    // Calculate transition progress (0.0 to 1.0)
    float progress = (float)elapsed / (float)TRANSITION_DURATION_MS;

    if (progress >= 1.0f) {
        // Transition complete
        completeTransition();
        return;
    }

    // Blend between old and new frames
    blendFrames(progress);

    // Apply power limiting
    PowerManager::applyPowerLimiting();

    // Show blended frame
    FastLED.show();
}

void AnimationEngine::blendFrames(float progress) {
    if (nextPattern == nullptr) {
        return;
    }

    // Render next pattern frame
    nextPattern->update();

    // Calculate blend amount (0 = all old, 255 = all new)
    uint8_t blendAmount = (uint8_t)(progress * 255);

    // Blend each LED from transition buffer to current state
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
        // Store next pattern frame temporarily
        CRGB nextColor = leds[i];

        // Blend from buffer (old) to next (new)
        leds[i] = blend(transitionBuffer[i], nextColor, blendAmount);
    }

    // Calculate and set brightness during transition
    // Linearly interpolate between pattern brightnesses
    if (currentPattern != nullptr) {
        uint8_t oldBright = currentPattern->targetBrightness;
        uint8_t newBright = nextPattern->targetBrightness;
        uint8_t blendedBright = lerp8by8(oldBright, newBright, blendAmount);
        FastLED.setBrightness(blendedBright);
    }
}

void AnimationEngine::completeTransition() {
#ifdef DEBUG_SERIAL
    Serial.print(F("AnimationEngine: Transition complete to: "));
    Serial.println(nextPattern->name);
#endif

    // Set next pattern as current
    currentPattern = nextPattern;
    nextPattern = nullptr;

    // Ensure final brightness is set
    FastLED.setBrightness(currentPattern->targetBrightness);

    // Reset transition state
    transitioning = false;
    transitionProgress = 0;

    // Update timing
    lastFrameTime = millis();
}
