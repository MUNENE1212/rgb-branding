# System Architecture: RGB Branding Display

**Project:** Vaite Mini Electronic & Accessories Shop
**Version:** 1.0
**Date:** February 19, 2026

---

## 1. Executive Summary

This document defines the system architecture for a commercial RGB LED branding display using WS2812B addressable LEDs controlled by an ESP32 microcontroller. The system is designed for 10-12 hour daily operation in a retail environment with four distinct animation modes.

**Key Specifications:**
- 1024 WS2812B LEDs in 2x2 panel configuration
- ESP32 DevKit controller with WiFi capability
- 5V 10A power supply with fuse protection
- Non-blocking animation engine
- <$60 total hardware cost

---

## 2. Controller Selection

### 2.1 Requirements Analysis

| Requirement | Value | Source |
|-------------|-------|--------|
| LED Count | 1024 | Design spec |
| Frame Buffer Size | 3072 bytes | 1024 LEDs x 3 bytes (RGB) |
| Target Frame Rate | 30 FPS | Sufficient for branding |
| WiFi Required | Yes | Phase 2 feature |
| Development Ease | High | Commercial replication |

### 2.2 RAM Calculation

```
ESP32 DevKit V1 Specifications:
- SRAM: 520 KB (532,480 bytes)
- Flash: 4 MB

Memory Allocation:
┌─────────────────────────────────────────────┐
│ Frame Buffer (FastLED)     : 3,072 bytes   │
│ Double Buffer (optional)   : 3,072 bytes   │
│ WiFi Stack                 : ~40,000 bytes │
│ FreeRTOS Tasks             : ~10,000 bytes │
│ Animation Variables        : ~2,000 bytes  │
│ Heap Available             : ~474,336 bytes│
├─────────────────────────────────────────────┤
│ TOTAL USED                 : ~58,144 bytes │
│ UTILIZATION                : 10.9%         │
│ HEADROOM                   : 89.1%         │
└─────────────────────────────────────────────┘

VERDICT: PASS - Well under 50% threshold
```

### 2.3 Refresh Rate Analysis

```
WS2812B Timing:
- Bits per LED: 24 (8 bits x 3 colors)
- Bit time: 1.25 μs
- LED time: 30 μs (24 x 1.25 μs)
- Reset time: 50 μs

Total Frame Time (1024 LEDs):
= (1024 x 30 μs) + 50 μs
= 30,720 μs + 50 μs
= 30.77 ms

Maximum Frame Rate:
= 1000 ms / 30.77 ms
= 32.5 FPS

VERDICT: PASS - Exceeds 30 FPS target
```

### 2.4 Controller Decision

| Criteria | ESP32 | Arduino Uno | Winner |
|----------|-------|-------------|--------|
| RAM | 520 KB | 2 KB | ESP32 |
| Clock Speed | 240 MHz | 16 MHz | ESP32 |
| WiFi | Built-in | Shield needed | ESP32 |
| Dual Core | Yes | No | ESP32 |
| Cost | $6 | $8 | ESP32 |
| FastLED Support | Excellent | Limited | ESP32 |

**SELECTED: ESP32 DevKit V1** ($6)

---

## 3. Power Architecture

### 3.1 Power Budget Calculation

```
WS2812B Power Specifications:
- Per-LED current (white, 100%): 60 mA
- Per-LED current (typical mixed): 20 mA
- Per-LED current (idle patterns): 10 mA

SCENARIO ANALYSIS:

1. MAXIMUM (All White, 100% brightness):
   1024 LEDs x 60 mA = 61.44 A
   Power = 61.44 A x 5V = 307.2 W
   STATUS: EXCEEDS 10A SUPPLY

2. TYPICAL (Mixed colors, 50% brightness):
   1024 LEDs x 20 mA x 0.5 = 10.24 A
   Power = 10.24 A x 5V = 51.2 W
   STATUS: AT SUPPLY LIMIT

3. RECOMMENDED (Software limited to 150 mA/LED equivalent):
   1024 LEDs x 15 mA = 15.36 A
   BUT: Brightness capped at 65% in software
   Effective: 1024 x 10 mA = 10.0 A
   Power = 50 W
   STATUS: WITHIN LIMITS

4. IDLE MODE (30% brightness):
   1024 LEDs x 60 mA x 0.3 = 18.4 A
   Effective with 65% cap: ~6 A
   Power = 30 W
   STATUS: COMFORTABLE MARGIN
```

### 3.2 Power Supply Selection

```
SELECTED: 5V 10A Switching Power Supply

Specifications:
- Input: 100-240V AC, 50/60Hz
- Output: 5V DC, 10A (50W)
- Ripple: <100mV
- Protection: Over-voltage, over-current, short-circuit

Safety Margin:
- Supply Capacity: 10A
- Maximum Design Load: 8A (software limited)
- Margin: 20%

COST: ~$10
```

### 3.3 Power Injection Strategy

```
4-PANEL LAYOUT WITH POWER INJECTION:

     PSU (5V 10A)
         │
         ├──────────────────────┬──────────────────────┐
         │                      │                      │
    ┌────┴────┐            ┌────┴────┐            ┌────┴────┐
    │ FUSE    │            │ FUSE    │            │ FUSE    │
    │ 5A      │            │ 5A      │            │ 2A      │
    └────┬────┘            └────┬────┘            └────┬────┘
         │                      │                      │
    ┌────┴────────────┐    ┌────┴────────────┐         │
    │ Panel 0 + 1     │    │ Panel 2 + 3     │         │
    │ (512 LEDs)      │    │ (512 LEDs)      │     ┌───┴───┐
    │ Max: 5A each    │    │ Max: 5A each    │     │ ESP32 │
    └─────────────────┘    └─────────────────┘     └───────┘

INJECTION POINTS:
- Panel 0: Inject at start and end (pins on both sides)
- Panel 1: Inject at start (connected to Panel 0)
- Panel 2: Inject at start (separate fused line)
- Panel 3: Inject at start (connected to Panel 2)

WIRE GAUGE:
- Main PSU lines: 16 AWG (up to 10A)
- Panel connections: 18 AWG (up to 5A)
- ESP32 power: 22 AWG (sufficient for 500mA)
```

### 3.4 Fusing Plan

```
FUSE PLACEMENT:

┌─────────────────────────────────────────────────────────┐
│  MAIN FUSE (10A)                                        │
│  Location: Between PSU positive and distribution point  │
│  Type: Automotive blade fuse                            │
│  Purpose: Protect entire system                          │
└─────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────┐
│  SECTION FUSES (5A each)                                │
│  Location: On each panel group power line               │
│  Type: Automotive blade fuse                            │
│  Purpose: Isolate panel failures                        │
└─────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────┐
│  CONTROLLER FUSE (2A)                                   │
│  Location: ESP32 power line                             │
│  Type: Automotive blade fuse                            │
│  Purpose: Protect microcontroller                       │
└─────────────────────────────────────────────────────────┘
```

---

## 4. Pixel Mapping Strategy

### 4.1 Physical Layout

```
PHYSICAL PANEL ARRANGEMENT (2x2 Grid):

     32 columns              32 columns
   ┌─────────────────────┐ ┌─────────────────────┐
   │                     │ │                     │
   │      PANEL 0        │ │      PANEL 1        │
   │      8x32           │ │      8x32           │
   │    256 LEDs         │ │    256 LEDs         │
   │    Index: 0-255     │ │    Index: 256-511   │
 8 │                     │ │                     │
 r │                     │ │                     │
 o │─────────────────────│ │─────────────────────│
 w │    DATA IN          │ │    FROM PANEL 0     │
 s │    (GPIO 18)       ─┼─►                    │
   │                     │ │                     │
   ├─────────────────────┤ ├─────────────────────┤
   │                     │ │                     │
   │      PANEL 2        │ │      PANEL 3        │
   │      8x32           │ │      8x32           │
   │    256 LEDs         │ │    256 LEDs         │
   │    Index: 512-767   │ │    Index: 768-1023  │
 8 │                     │ │                     │
 r │                     │ │                     │
 o │─────────────────────│ │─────────────────────│
 w │    FROM PANEL 1     │ │    FROM PANEL 2     │
 s └──►                 ─┼─►                    │
                         │                     │
                         └─────────────────────┘

TOTAL DIMENSIONS:
- Width: 64 LEDs (~88 cm with 10mm LED pitch equivalent)
- Height: 16 LEDs (~22 cm)
- Total: 1024 LEDs
```

### 4.2 Serpentine Mapping

```
SERPENTINE PATTERN (Optimized for wiring):

Row 0:  Panel 0 Left→Right (0-31)    Panel 1 Left→Right (32-63)
Row 1:  Panel 0 Right→Left (63-32)   Panel 1 Right→Left (31-0)
Row 2:  Panel 0 Left→Right           Panel 1 Left→Right
...

Advantages:
✓ Minimizes wire length between rows
✓ Natural data flow without jumping
✓ Easier physical assembly

Trade-off:
✗ Requires XY-to-index calculation
```

### 4.3 Coordinate Mapping Code

```cpp
// XY to pixel index for 64x16 serpentine layout
uint16_t XY(uint8_t x, uint8_t y) {
    uint16_t index;

    if (y % 2 == 0) {
        // Even rows: left to right
        index = (y * 64) + x;
    } else {
        // Odd rows: right to left
        index = (y * 64) + (63 - x);
    }

    return index;
}

// Panel-aware mapping (alternative approach)
uint16_t XY_Panel(uint8_t x, uint8_t y) {
    // Determine which panel (0-3)
    uint8_t panelX = x / 32;  // 0 or 1
    uint8_t panelY = y / 8;   // 0 or 1
    uint8_t panel = panelY * 2 + panelX;

    // Local coordinates within panel
    uint8_t localX = x % 32;
    uint8_t localY = y % 8;

    // Serpentine within panel
    uint16_t localIndex;
    if (localY % 2 == 0) {
        localIndex = localY * 32 + localX;
    } else {
        localIndex = localY * 32 + (31 - localX);
    }

    return (panel * 256) + localIndex;
}
```

---

## 5. Animation Engine Architecture

### 5.1 System Overview

```
┌─────────────────────────────────────────────────────────┐
│                    ANIMATION ENGINE                      │
├─────────────────────────────────────────────────────────┤
│                                                          │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐ │
│  │   Pattern   │    │   Pattern   │    │   Pattern   │ │
│  │   Manager   │───►│  Transition │───►│   Renderer  │ │
│  └─────────────┘    └─────────────┘    └─────────────┘ │
│         │                  │                  │         │
│         ▼                  ▼                  ▼         │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐ │
│  │ IdlePattern │    │   Crossfade │    │   FastLED   │ │
│  │ AttnPattern │    │   Effect    │    │   Output    │ │
│  │ PromoPattern│    │             │    │             │ │
│  │ LogoPattern │    │             │    │             │ │
│  └─────────────┘    └─────────────┘    └─────────────┘ │
│                                                          │
│  Timing: millis() based, NO delay()                      │
│  Power Limiting: Brightness capped at 65%                │
└─────────────────────────────────────────────────────────┘
```

### 5.2 Core Classes

```cpp
// Pattern Base Class
class Pattern {
public:
    const char* name;
    uint8_t targetBrightness;  // Power management
    uint16_t frameInterval;    // ms between frames

    Pattern(const char* n, uint8_t bright, uint16_t interval)
        : name(n), targetBrightness(bright), frameInterval(interval) {}

    virtual void init() = 0;
    virtual void update() = 0;
    virtual ~Pattern() {}
};

// Animation Engine
class AnimationEngine {
private:
    Pattern* currentPattern;
    Pattern* nextPattern;
    unsigned long lastFrameTime;
    bool transitioning;
    uint8_t transitionProgress;
    static const uint8_t TRANSITION_STEPS = 30;

public:
    void init() {
        lastFrameTime = 0;
        transitioning = false;
        currentPattern = nullptr;
        nextPattern = nullptr;
    }

    void update() {
        unsigned long now = millis();

        // Handle transition
        if (transitioning && nextPattern) {
            updateTransition();
            return;
        }

        // Normal pattern update
        if (currentPattern &&
            (now - lastFrameTime >= currentPattern->frameInterval)) {
            currentPattern->update();
            lastFrameTime = now;
            FastLED.show();
        }
    }

    void setPattern(Pattern* pattern, bool withTransition = true) {
        if (withTransition && currentPattern) {
            nextPattern = pattern;
            transitioning = true;
            transitionProgress = 0;
        } else {
            currentPattern = pattern;
            currentPattern->init();
            FastLED.setBrightness(currentPattern->targetBrightness);
        }
    }

    void updateTransition() {
        // Crossfade implementation
        transitionProgress++;
        if (transitionProgress >= TRANSITION_STEPS) {
            // Transition complete
            currentPattern = nextPattern;
            currentPattern->init();
            FastLED.setBrightness(currentPattern->targetBrightness);
            nextPattern = nullptr;
            transitioning = false;
        }
        // Blend frames during transition
        // ... blend logic ...
    }
};
```

### 5.3 Pattern Implementations

```cpp
// IDLE PATTERN - Soft breathing, slow color cycle
// Target: <30W, 30% brightness
class IdlePattern : public Pattern {
private:
    uint8_t hue;
    uint8_t breathValue;

public:
    IdlePattern() : Pattern("Idle", 77, 50) {} // 30% of 255

    void init() override {
        hue = 0;
        breathValue = 0;
    }

    void update() override {
        // Slow color cycle
        hue++;

        // Breathing effect (sine wave)
        breathValue = beatsin8(13, 30, 200); // 13 BPM

        // Fill with gradient
        fill_rainbow(leds, NUM_LEDS, hue, 2);

        // Apply breathing
        nscale8(leds, NUM_LEDS, breathValue);
    }
};

// ATTENTION PATTERN - Faster animations, brighter
// Target: <50W, 50% brightness
class AttentionPattern : public Pattern {
private:
    uint16_t position;

public:
    AttentionPattern() : Pattern("Attention", 128, 30) {} // 50% of 255

    void init() override {
        position = 0;
    }

    void update() override {
        // Moving bar effect
        fadeToBlackBy(leds, NUM_LEDS, 20);

        uint8_t x = position % 64;
        for (int y = 0; y < 16; y++) {
            leds[XY(x, y)] = CHSV(position % 256, 255, 255);
            leds[XY((x + 32) % 64, y)] = CHSV((position + 128) % 256, 255, 255);
        }

        position++;
    }
};

// PROMOTIONAL PATTERN - Eye-catching effects
// Target: <80W, 65% brightness (software limited)
class PromoPattern : public Pattern {
private:
    uint16_t step;

public:
    PromoPattern() : Pattern("Promo", 166, 25) {} // 65% of 255

    void init() override {
        step = 0;
    }

    void update() override {
        // Confetti/sparkle effect
        fadeToBlackBy(leds, NUM_LEDS, 10);

        int pos = random16(NUM_LEDS);
        leds[pos] = CHSV(random8(), 200, 255);

        // Add moving text or specific promo content here
        step++;
    }
};

// LOGO PATTERN - Static or minimal animation
// Target: <20W, 20% brightness
class LogoPattern : public Pattern {
private:
    bool initialized;

public:
    LogoPattern() : Pattern("Logo", 51, 1000) {} // 20% of 255, slow update

    void init() override {
        initialized = false;
    }

    void update() override {
        if (!initialized) {
            // Draw static logo (placeholder)
            fill_solid(leds, NUM_LEDS, CRGB::Black);

            // Draw "VAITE" or shop logo
            // ... custom logo rendering ...

            initialized = true;
        }
        // Subtle pulse on logo
        // ... minimal animation ...
    }
};
```

### 5.4 Power Management

```cpp
// Power limiting to stay within 10A supply
class PowerManager {
private:
    static const uint8_t MAX_BRIGHTNESS = 166; // 65% of 255
    static const float MAX_CURRENT_AMPS = 8.0; // 80% of 10A

public:
    static uint8_t calculateSafeBrightness(uint8_t requested) {
        return min(requested, MAX_BRIGHTNESS);
    }

    static void limitPower() {
        // Estimate current draw based on LED values
        float estimatedCurrent = 0;
        for (int i = 0; i < NUM_LEDS; i++) {
            estimatedCurrent += (leds[i].r + leds[i].g + leds[i].b) / 3.0;
        }
        estimatedCurrent = (estimatedCurrent / NUM_LEDS) * 0.06 * NUM_LEDS;

        // If over limit, scale down
        if (estimatedCurrent > MAX_CURRENT_AMPS * 1000) {
            float scale = (MAX_CURRENT_AMPS * 1000) / estimatedCurrent;
            FastLED.setBrightness(FastLED.getBrightness() * scale);
        }
    }
};
```

---

## 6. System Diagrams

### 6.1 Power Flow Diagram

```
                    ┌──────────────────┐
    220V AC ───────►│   5V 10A PSU     │
    (Kenya)         │                  │
                    │  Input: 100-240V │
                    │  Output: 5V 10A  │
                    └────────┬─────────┘
                             │
                    ┌────────┴─────────┐
                    │   Distribution   │
                    │     Point        │
                    └────────┬─────────┘
                             │
         ┌───────────────────┼───────────────────┐
         │                   │                   │
    ┌────┴────┐         ┌────┴────┐         ┌────┴────┐
    │ 10A     │         │ 10A     │         │         │
    │ MAIN    │         │ (split  │         │         │
    │ FUSE    │         │  to 5A) │         │         │
    └────┬────┘         └────┬────┘         └────┬────┘
         │                   │                   │
    ┌────┴────────┐     ┌────┴────────┐     ┌────┴────┐
    │ LED GROUP 1 │     │ LED GROUP 2 │     │  ESP32  │
    │ Panel 0 + 1 │     │ Panel 2 + 3 │     │ 3.3V    │
    │ ~5A max     │     │ ~5A max     │     │ 240mA   │
    └─────────────┘     └─────────────┘     └─────────┘
```

### 6.2 Data Flow Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                         ESP32                                │
│                                                              │
│  GPIO 18 ────┬─── 74AHCT125 Level Shifter ──── DATA IN      │
│              │                            (3.3V → 5V)        │
│  GPIO 19 ────┴─── (Optional 2nd data line)                  │
│                                                              │
│  GPIO 21 ─────── Button input (mode select)                  │
│                                                              │
│  GPIO 22 ─────── Status LED                                  │
│                                                              │
│  USB-C ───────── Programming / Power backup                  │
│                                                              │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼ DATA (5V logic)
┌─────────────────────────────────────────────────────────────┐
│                       LED MATRIX                              │
│                                                              │
│   Panel 0          Panel 1          Panel 2          Panel 3 │
│  ┌────────┐       ┌────────┐       ┌────────┐       ┌────────┐
│  │ DIN    │──────►│ DIN    │──────►│ DIN    │──────►│ DIN    │
│  │ 8x32   │       │ 8x32   │       │ 8x32   │       │ 8x32   │
│  │ DOUT───┼──────►│ DOUT───┼──────►│ DOUT───┼──────►│ DOUT   │
│  └────────┘       └────────┘       └────────┘       └────────┘
│                                                              │
│  Total: 1024 LEDs in chain                                   │
│  Data rate: 800 kHz                                          │
│  Frame time: ~31 ms                                          │
└─────────────────────────────────────────────────────────────┘
```

### 6.3 Physical Layout Diagram

```
                    FRONT VIEW

    ┌──────────────────────────────────────────────────────┐
    │                  MOUNTING FRAME                       │
    │    Dimensions: 90cm x 24cm x 3cm (LxWxD)             │
    │                                                       │
    │   ┌─────────────────────┐ ┌─────────────────────┐    │
    │   │                     │ │                     │    │
    │   │    [PANEL 0]        │ │    [PANEL 1]        │    │
    │   │    8 x 32 LEDs      │ │    8 x 32 LEDs      │    │
    │   │    ~11cm x 44cm     │ │    ~11cm x 44cm     │    │
    │   │                     │ │                     │    │
    │   └─────────────────────┘ └─────────────────────┘    │
    │                                                       │
    │   ┌─────────────────────┐ ┌─────────────────────┐    │
    │   │                     │ │                     │    │
    │   │    [PANEL 2]        │ │    [PANEL 3]        │    │
    │   │    8 x 32 LEDs      │ │    8 x 32 LEDs      │    │
    │   │    ~11cm x 44cm     │ │    ~11cm x 44cm     │    │
    │   │                     │ │                     │    │
    │   └─────────────────────┘ └─────────────────────┘    │
    │                                                       │
    │   ┌─────────┐  ┌─────────┐  ┌──────────────────┐     │
    │   │  ESP32  │  │  PSU    │  │   FUSE BLOCK     │     │
    │   │  (side) │  │  (back) │  │   (back)         │     │
    │   └─────────┘  └─────────┘  └──────────────────┘     │
    │                                                       │
    └──────────────────────────────────────────────────────┘

                    SIDE VIEW

    ┌────────────────────────────────────┐
    │         Acrylic Cover (optional)   │
    │              2mm                   │
    ├────────────────────────────────────┤
    │         LED Panels                 │
    │              3mm                   │
    ├────────────────────────────────────┤
    │         Mounting Frame             │
    │              20mm                  │
    │    [PSU] [ESP32] [Fuses]           │
    │    (mounted inside)                │
    ├────────────────────────────────────┤
    │         Back Panel (ventilated)    │
    │              3mm                   │
    └────────────────────────────────────┘
```

### 6.4 Wiring Diagram

```
                    WIRING CONNECTIONS

    PSU (5V 10A)
    ┌──────────┐
    │ V+  V-   │
    └──┬───┬───┘
       │   │
       │   └─────────────────────────────────────┐
       │                                         │
       ▼                                         ▼
    DISTRIBUTION BLOCK                        GROUND BUS
    ┌──────────────┐                        ┌───────────┐
    │  +5V OUT     │                        │  GND      │
    │  ┌──┬──┬──┐  │                        │  ┬  ┬  ┬  │
    │  │1 │2 │3 │  │                        │  │  │  │  │
    │  └┬─┴┬─┴┬─┘  │                        │  │  │  │  │
    └───┼──┼──┼────┘                        └──┴──┴──┴──┘
        │  │  │                                  │  │  │
        │  │  │                                  │  │  │
    FUSE│  │  │                              FUSE│  │  │
    ┌───┴┐ │  │                              ┌───┴┐ │  │
    │10A │ │  │                              │10A │ │  │
    └──┬─┘ │  │                              └──┬─┘ │  │
       │   │  │                                 │   │  │
       │   │  │    ┌────────────────────────────┘   │  │
       │   │  │    │                                │  │
       │   │  │    │                                │  │
    ┌──┴───┴──┴────┴───┐      ┌────────────────────┴──┴───┐
    │    PANEL 0+1      │      │       ESP32               │
    │    +5V   GND      │      │  VIN    GND   GPIO18      │
    │    ├─┬─┬─┬─┤      │      │   │      │       │        │
    └─────┘ │ │ └──────┼──────┼───┘      │       │        │
            │ │        │      │          │       │        │
            │ │        │      │          │       │        │
            │ │        │      │      ┌───┴───┐   │        │
            │ │        │      │      │LEVEL  │   │        │
            │ │        │      │      │SHIFT  │   │        │
            │ │        │      │      │3.3→5V │   │        │
            │ │        │      │      └───┬───┘   │        │
            │ │        │      │          │       │        │
            │ │        │      │          ▼       │        │
            │ │        │      │      DATA IN     │        │
            │ │        │      │    ┌─────────┐   │        │
            │ │        └──────┼────┤ PANEL 0 ├───┘        │
            │ │               │    │ DIN     │            │
            │ │               │    │ DOUT────┼───►PANEL1  │
            └─┼───────────────┘    └─────────┘            │
              │                                           │
              └───────────────────────────────────────────┘
```

---

## 7. Bill of Materials

### 7.1 Component List

| # | Component | Specification | Qty | Unit $ | Total $ | Source |
|---|-----------|---------------|-----|--------|---------|--------|
| 1 | WS2812B 8x32 Panel | Flexible, 256 LEDs | 4 | $5.00 | $20.00 | AliExpress |
| 2 | ESP32 DevKit V1 | 30-pin, 4MB Flash | 1 | $6.00 | $6.00 | AliExpress |
| 3 | 5V 10A PSU | Switching, 100-240V AC | 1 | $10.00 | $10.00 | AliExpress |
| 4 | 74AHCT125 | Level Shifter 3.3V→5V | 1 | $1.00 | $1.00 | Digi-Key |
| 5 | Capacitor | 1000µF 10V Electrolytic | 1 | $0.50 | $0.50 | Local |
| 6 | Resistor | 470Ω 1/4W | 1 | $0.10 | $0.10 | Local |
| 7 | Fuse Holder | Automotive blade type | 3 | $0.50 | $1.50 | Local |
| 8 | Fuses | 10A blade + 5A blade | 3 | $0.30 | $0.90 | Local |
| 9 | Wire 18AWG | Red + Black, stranded | 3m | $1.50 | $4.50 | Local |
| 10 | Wire 22AWG | For data/signals | 2m | $0.50 | $1.00 | Local |
| 11 | JST Connectors | 2-pin, 3-pin sets | 1 set | $2.00 | $2.00 | AliExpress |
| 12 | Mounting Frame | Aluminum or wood | 1 | $12.00 | $12.00 | Local |
| 13 | Acrylic Sheet | 2mm clear (optional) | 1 | $5.00 | $5.00 | Local |
| 14 | Screws/Mounting | Assorted | 1 set | $2.00 | $2.00 | Local |
| **TOTAL** | | | | | **$66.00** | |

### 7.2 Optional Upgrades

| Component | Purpose | Cost |
|-----------|---------|------|
| Mean Well PSU | Higher reliability | +$8.00 |
| ESP32 DevKit V4 | USB-C, better layout | +$2.00 |
| Professional Enclosure | Weatherproof option | +$15.00 |
| WiFi Antenna | Extended range | +$3.00 |

### 7.3 Budget Summary

```
┌─────────────────────────────────────────┐
│ BUDGET ANALYSIS                         │
├─────────────────────────────────────────┤
│ Total Budget:              $200.00      │
│ Hardware Cost:             $66.00       │
│ Remaining for expansion:   $134.00      │
│ Utilization:               33%          │
├─────────────────────────────────────────┤
│ STATUS: UNDER BUDGET ✓                  │
└─────────────────────────────────────────┘
```

---

## 8. Installation Guidelines

### 8.1 Pre-Installation Checklist

- [ ] Verify 220V AC power availability at installation site
- [ ] Measure available wall/ceiling space (minimum 90cm x 24cm)
- [ ] Check ambient temperature (should not exceed 40°C)
- [ ] Confirm WiFi coverage at installation location
- [ ] Gather all tools: soldering iron, wire strippers, multimeter

### 8.2 Assembly Steps

```
STEP 1: Prepare Panels
───────────────────────
1. Test each panel individually before assembly
2. Verify all 256 LEDs light up on each panel
3. Note the DIN and DOUT markings on each panel

STEP 2: Create Frame
───────────────────────
1. Cut frame material to 90cm x 24cm
2. Add 2cm depth for component mounting
3. Create ventilation slots (top and bottom)
4. Paint/finish frame as desired

STEP 3: Mount Panels
───────────────────────
1. Position panels in 2x2 grid on frame
2. Ensure tight alignment between panels
3. Secure with mounting tape or screws
4. Route data wires between panels

STEP 4: Power Wiring
───────────────────────
1. Install fuse block in frame
2. Run 18AWG power wires from PSU location
3. Connect power injection points
4. Install 1000µF capacitor at PSU output
5. Verify polarity before connecting!

STEP 5: ESP32 Installation
───────────────────────
1. Mount ESP32 in accessible location
2. Connect level shifter between GPIO18 and data line
3. Connect 470Ω resistor in series with data
4. Connect power and ground

STEP 6: Testing
───────────────────────
1. Upload test firmware
2. Verify all LEDs respond
3. Check for flickering or dead LEDs
4. Measure current draw (should be <10A at full white)
5. Run for 1 hour, check for overheating
```

### 8.3 Safety Notes

```
⚠️ ELECTRICAL SAFETY

1. Disconnect 220V AC before any work
2. Use insulated tools
3. Verify no exposed 220V connections
4. Ground metal enclosures
5. Install in dry location only

⚠️ FIRE PREVENTION

1. Use proper wire gauge (18AWG minimum for power)
2. Install fuses as specified
3. Do not exceed 80% of PSU capacity
4. Ensure adequate ventilation
5. Monitor temperature during first 24 hours

⚠️ LED HANDLING

1. Avoid static discharge (ground yourself)
2. Do not bend panels sharply
3. Observe data direction (DIN→DOUT)
4. Never power LEDs without proper current limiting
```

---

## 9. Scalability Notes

### 9.1 Current System Limits

| Parameter | Current | Maximum | Expansion Path |
|-----------|---------|---------|----------------|
| LEDs | 1,024 | ~3,000 | Add more panels |
| Power | 50W | 50W | Add PSU |
| Controller | ESP32 | ESP32 | Firmware update |

### 9.2 Expansion Options

```
PHASE 2 EXPANSION (WiFi Control):
- Add web dashboard for mode selection
- Implement OTA firmware updates
- Add brightness scheduling
- Cost: $0 (software only)

PHASE 3 EXPANSION (Multi-Location):
- Deploy identical systems
- MQTT for centralized control
- Cloud-based content management
- Cost: ~$5/month hosting

PHASE 4 EXPANSION (Larger Display):
- Add second ESP32 (split data lines)
- Upgrade to 20A PSU
- Double panel count to 8
- Cost: +$40 hardware
```

### 9.3 Alternative Technologies

If requirements change:

| Need | Alternative | Migration Effort |
|------|-------------|------------------|
| Higher brightness | HUB75 P3 panels | Moderate (new controller) |
| Outdoor use | IP67 WS2812B strips | Low (same firmware) |
| Larger display | Add ESP32 parallel output | Low (firmware change) |
| DMX integration | Add RS485 shield | Moderate |

---

## 10. Appendix

### A. Pin Reference

```
ESP32 DevKit V1 Pinout (relevant pins):

GPIO 18 ───── Data output (with level shifter)
GPIO 19 ───── Optional second data line
GPIO 21 ───── Mode button (with pull-up)
GPIO 22 ───── Status LED
GPIO 23 ───── Debug output (optional)

VIN ───────── 5V power input
GND ───────── Ground
3.3V ──────── Not used (insufficient for LEDs)
```

### B. Firmware Structure

```
rgb_branding/
├── rgb_branding.ino      // Main file
├── config.h              // Pin definitions, constants
├── patterns.h            // Pattern base class
├── patterns.cpp          // Pattern implementations
├── animation_engine.h    // Engine class
├── animation_engine.cpp  // Engine implementation
└── power_manager.h       // Power limiting
```

### C. Troubleshooting

| Symptom | Likely Cause | Solution |
|---------|--------------|----------|
| No LEDs light up | Power issue | Check PSU, fuses, connections |
| Random flickering | Data signal issue | Add level shifter, reduce wire length |
| First LED only | Data timing | Check resistor, try different GPIO |
| LEDs turn off after time | Overheating | Improve ventilation, reduce brightness |
| WiFi not connecting | Credentials | Check SSID/password in firmware |

---

*Document Version: 1.0*
*Created: February 19, 2026*
*Architecture: Commercial RGB Branding Display*
