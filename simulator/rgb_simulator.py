#!/usr/bin/env python3
"""
RGB Branding System Simulator

Simulates the 64x16 LED display for Vaite Mini Electronic & Accessories Shop.
Provides real-time preview of all animation patterns without hardware.

Usage:
    python rgb_simulator.py

Controls:
    1-4: Switch patterns (Idle, Attention, Promo, Logo)
    Space: Next pattern
    B: Toggle brightness display
    F: Toggle FPS display
    ESC/Q: Quit

Requirements:
    pip install pygame numpy

Author: Vaite Mini Electronic & Accessories Shop
Version: 1.0
Date: February 2026
"""

import pygame
import numpy as np
import time
import math
import random
from typing import Tuple, List, Optional

# ============================================================================
# CONFIGURATION
# ============================================================================

# Display dimensions (matches firmware config.h)
PANEL_WIDTH = 64
PANEL_HEIGHT = 16
NUM_LEDS = PANEL_WIDTH * PANEL_HEIGHT  # 1024

# Simulator window settings
PIXEL_SIZE = 8  # Each LED pixel rendered as 8x8 square
WINDOW_WIDTH = PANEL_WIDTH * PIXEL_SIZE
WINDOW_HEIGHT = PANEL_HEIGHT * PIXEL_SIZE
WINDOW_TITLE = "RGB Branding Simulator - Vaite Mini Electronic"

# Color definitions (matches firmware)
BRAND_COLOR_PRIMARY = (255, 120, 0)     # Warm orange
BRAND_COLOR_SECONDARY = (0, 200, 255)   # Cool cyan
BRAND_COLOR_ACCENT = (255, 255, 255)    # Bright white
BRAND_COLOR_BACKGROUND = (5, 5, 10)     # Off/dark

# Power management (matches firmware)
BRIGHTNESS_MAX = 166  # 65% of 255

# Brightness percentages by pattern
BRIGHTNESS_IDLE_PERCENT = 30
BRIGHTNESS_ATTENTION_PERCENT = 50
BRIGHTNESS_PROMO_PERCENT = 65
BRIGHTNESS_LOGO_PERCENT = 20

# Animation timing
FRAME_INTERVAL_DEFAULT = 33   # ~30 FPS
FRAME_INTERVAL_FAST = 25      # ~40 FPS
FRAME_INTERVAL_SLOW = 66      # ~15 FPS

# Pattern-specific constants
BREATHING_BPM = 13
BREATHING_MIN = 30
BREATHING_MAX = 200
BAR_SPEED = 1
BAR_TRAIL_LENGTH = 8
SPARKLE_DENSITY = 10
SPARKLE_FADE_RATE = 10
LOGO_PULSE_BPM = 5

# ============================================================================
# COORDINATE MAPPING
# ============================================================================

def xy_to_index(x: int, y: int) -> int:
    """
    Convert XY coordinates to LED index for serpentine layout.
    Matches firmware XY() function exactly.
    """
    if x < 0 or x >= PANEL_WIDTH or y < 0 or y >= PANEL_HEIGHT:
        return NUM_LEDS - 1

    if y % 2 == 0:
        # Even rows: left to right
        return y * PANEL_WIDTH + x
    else:
        # Odd rows: right to left (serpentine)
        return y * PANEL_WIDTH + (PANEL_WIDTH - 1 - x)

# ============================================================================
# UTILITY FUNCTIONS
# ============================================================================

def percent_to_brightness(percent: int) -> int:
    """Convert percentage to brightness value (0-166)."""
    return min(int((percent * BRIGHTNESS_MAX) / 100), BRIGHTNESS_MAX)

def hsv_to_rgb(h: int, s: int, v: int) -> Tuple[int, int, int]:
    """
    Convert HSV to RGB.
    h: 0-255 (hue)
    s: 0-255 (saturation)
    v: 0-255 (value/brightness)
    Returns: (r, g, b) tuple
    """
    h = h % 256
    s = min(max(s, 0), 255)
    v = min(max(v, 0), 255)

    if s == 0:
        return (v, v, v)

    region = h // 43  # 256 / 6 = 42.67
    remainder = (h - (region * 43)) * 6

    p = (v * (255 - s)) >> 8
    q = (v * (255 - ((s * remainder) >> 8))) >> 8
    t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8

    if region == 0:
        return (v, t, p)
    elif region == 1:
        return (q, v, p)
    elif region == 2:
        return (p, v, t)
    elif region == 3:
        return (p, q, v)
    elif region == 4:
        return (t, p, v)
    else:
        return (v, p, q)

def beatsin8(bpm: int, min_val: int, max_val: int, time_offset: float = 0) -> int:
    """
    Calculate sine wave value based on BPM.
    Matches FastLED beatsin8() behavior.
    """
    # Calculate beat frequency
    beat_freq = bpm / 60.0  # Beats per second

    # Calculate current position in beat cycle
    current_time = time.time() + time_offset
    beat_position = current_time * beat_freq * 2 * math.pi

    # Calculate sine value (-1 to 1)
    sin_val = math.sin(beat_position)

    # Scale to range
    range_val = max_val - min_val
    result = min_val + int((sin_val + 1) / 2 * range_val)

    return result

def lerp8by8(a: int, b: int, t: int) -> int:
    """Linear interpolation between a and b using 8-bit t (0-255)."""
    return a + ((b - a) * t // 255)

def blend_colors(c1: Tuple[int, int, int], c2: Tuple[int, int, int], amount: int) -> Tuple[int, int, int]:
    """Blend two colors. Amount 0 = all c1, 255 = all c2."""
    return (
        lerp8by8(c1[0], c2[0], amount),
        lerp8by8(c1[1], c2[1], amount),
        lerp8by8(c1[2], c2[2], amount)
    )

# ============================================================================
# LED BUFFER CLASS
# ============================================================================

class LEDBuffer:
    """
    Manages the LED frame buffer.
    Provides methods for setting and manipulating LED colors.
    """

    def __init__(self):
        """Initialize LED buffer with all LEDs off."""
        self.leds = [(0, 0, 0)] * NUM_LEDS
        self.brightness = BRIGHTNESS_MAX

    def clear(self, color: Tuple[int, int, int] = (0, 0, 0)):
        """Clear all LEDs to specified color."""
        self.leds = [color] * NUM_LEDS

    def set_led(self, x: int, y: int, color: Tuple[int, int, int]):
        """Set LED at XY coordinates to color."""
        index = xy_to_index(x, y)
        if 0 <= index < NUM_LEDS:
            self.leds[index] = color

    def set_led_index(self, index: int, color: Tuple[int, int, int]):
        """Set LED at index to color."""
        if 0 <= index < NUM_LEDS:
            self.leds[index] = color

    def fill_solid(self, color: Tuple[int, int, int]):
        """Fill all LEDs with solid color."""
        self.leds = [color] * NUM_LEDS

    def fill_rainbow(self, start_hue: int, delta: int):
        """Fill with rainbow gradient."""
        for i in range(NUM_LEDS):
            hue = (start_hue + i * delta) % 256
            self.leds[i] = hsv_to_rgb(hue, 255, 255)

    def fade_to_black(self, rate: int):
        """Fade all LEDs toward black by rate."""
        for i in range(NUM_LEDS):
            r, g, b = self.leds[i]
            self.leds[i] = (
                max(0, r - (r * rate // 256)),
                max(0, g - (g * rate // 256)),
                max(0, b - (b * rate // 256))
            )

    def nscale8(self, scale: int):
        """Scale all LEDs by scale (0-255)."""
        for i in range(NUM_LEDS):
            r, g, b = self.leds[i]
            self.leds[i] = (
                (r * scale) // 255,
                (g * scale) // 255,
                (b * scale) // 255
            )

    def get_render_color(self, index: int) -> Tuple[int, int, int]:
        """Get LED color with brightness applied."""
        if 0 <= index < NUM_LEDS:
            r, g, b = self.leds[index]
            scale = self.brightness / 255.0
            return (
                int(r * scale),
                int(g * scale),
                int(b * scale)
            )
        return (0, 0, 0)

# ============================================================================
# PATTERN BASE CLASS
# ============================================================================

class Pattern:
    """Base class for animation patterns."""

    def __init__(self, name: str, brightness_percent: int, frame_interval: int):
        self.name = name
        self.target_brightness = percent_to_brightness(brightness_percent)
        self.frame_interval = frame_interval
        self.leds = LEDBuffer()

    def init(self):
        """Initialize pattern. Override in subclass."""
        pass

    def update(self):
        """Update pattern for one frame. Override in subclass."""
        pass

# ============================================================================
# IDLE PATTERN
# ============================================================================

class IdlePattern(Pattern):
    """Soft breathing animation with slow color cycle (30% brightness)."""

    def __init__(self):
        super().__init__("Idle", BRIGHTNESS_IDLE_PERCENT, FRAME_INTERVAL_SLOW)
        self.hue = 0
        self.hue_speed = 1

    def init(self):
        self.hue = 0
        self.leds.clear()

    def update(self):
        # Increment hue for color cycling
        self.hue = (self.hue + self.hue_speed) % 256

        # Fill with rainbow
        self.leds.fill_rainbow(self.hue, 2)

        # Apply breathing effect
        breath_value = beatsin8(BREATHING_BPM, BREATHING_MIN, BREATHING_MAX)
        self.leds.nscale8(breath_value)

# ============================================================================
# ATTENTION PATTERN
# ============================================================================

class AttentionPattern(Pattern):
    """Moving bars effect (50% brightness)."""

    def __init__(self):
        super().__init__("Attention", BRIGHTNESS_ATTENTION_PERCENT, FRAME_INTERVAL_DEFAULT)
        self.position = 0
        self.bar_hue = 0

    def init(self):
        self.position = 0
        self.bar_hue = 0
        self.leds.clear()

    def update(self):
        # Fade for trail effect
        self.leds.fade_to_black(40)

        # Calculate current X position
        x = self.position % PANEL_WIDTH

        # Draw vertical bars
        for y in range(PANEL_HEIGHT):
            # Primary bar
            color1 = hsv_to_rgb(self.bar_hue, 255, 255)
            self.leds.set_led(x, y, color1)

            # Secondary (mirrored) bar
            mirrored_x = (x + PANEL_WIDTH // 2) % PANEL_WIDTH
            color2 = hsv_to_rgb((self.bar_hue + 128) % 256, 255, 255)
            self.leds.set_led(mirrored_x, y, color2)

        # Update position and hue
        self.position += BAR_SPEED
        self.bar_hue = (self.bar_hue + 2) % 256

        # Reset when complete
        if self.position >= PANEL_WIDTH * 2:
            self.position = 0
            self.bar_hue = (self.bar_hue + 64) % 256

# ============================================================================
# PROMO PATTERN
# ============================================================================

class PromoPattern(Pattern):
    """Sparkle/confetti effect (65% brightness - maximum)."""

    def __init__(self):
        super().__init__("Promo", BRIGHTNESS_PROMO_PERCENT, FRAME_INTERVAL_FAST)
        self.step = 0
        self.base_hue = 0

    def init(self):
        self.step = 0
        self.base_hue = 0
        self.leds.clear()

    def update(self):
        # Fade existing content
        self.leds.fade_to_black(SPARKLE_FADE_RATE)

        # Generate new sparkles
        for _ in range(SPARKLE_DENSITY):
            pos = random.randint(0, NUM_LEDS - 1)
            sparkle_hue = (self.base_hue + random.randint(0, 64)) % 256
            self.leds.set_led_index(pos, hsv_to_rgb(sparkle_hue, 200, 255))

        # Add confetti bursts
        if self.step % 10 == 0:
            center_x = random.randint(0, PANEL_WIDTH - 1)
            center_y = random.randint(0, PANEL_HEIGHT - 1)

            for dx in range(-2, 3):
                for dy in range(-2, 3):
                    nx = center_x + dx
                    ny = center_y + dy

                    if 0 <= nx < PANEL_WIDTH and 0 <= ny < PANEL_HEIGHT:
                        dist = abs(dx) + abs(dy)
                        bright = max(0, 255 - dist * 50)
                        color = hsv_to_rgb((self.base_hue + random.randint(0, 32)) % 256, 255, bright)
                        self.leds.set_led(nx, ny, color)

        self.step += 1
        if self.step % 5 == 0:
            self.base_hue = (self.base_hue + 1) % 256

# ============================================================================
# LOGO PATTERN
# ============================================================================

class LogoPattern(Pattern):
    """Static logo with subtle pulse (20% brightness)."""

    def __init__(self):
        super().__init__("Logo", BRIGHTNESS_LOGO_PERCENT, 100)
        self.logo_drawn = False
        self.pulse_position = 0

    def init(self):
        self.logo_drawn = False
        self.pulse_position = 0
        self.leds.clear()

    def update(self):
        if not self.logo_drawn:
            self.draw_logo()
            self.logo_drawn = True

        # Apply subtle pulse
        self.pulse_position += 1
        pulse_value = beatsin8(LOGO_PULSE_BPM, 200, 255, self.pulse_position * 0.08)
        self.leds.nscale8(pulse_value)

    def draw_char(self, c: str, x: int, y: int, color: Tuple[int, int, int]):
        """Draw a single character at specified position."""
        # Simple 3x5 font
        font = {
            'V': [0b101, 0b101, 0b101, 0b010, 0b010],
            'A': [0b010, 0b101, 0b111, 0b101, 0b101],
            'I': [0b010, 0b010, 0b010, 0b010, 0b010],
            'T': [0b111, 0b010, 0b010, 0b010, 0b010],
            'E': [0b111, 0b100, 0b110, 0b100, 0b111],
        }

        if c not in font:
            return

        char_data = font[c]
        for row in range(5):
            row_data = char_data[row]
            for col in range(3):
                if row_data & (1 << (2 - col)):
                    px = x + col
                    py = y + row
                    if 0 <= px < PANEL_WIDTH and 0 <= py < PANEL_HEIGHT:
                        self.leds.set_led(px, py, color)

    def draw_logo(self):
        """Draw the shop logo."""
        self.leds.fill_solid(BRAND_COLOR_BACKGROUND)

        # Draw "VAITE" centered
        text = "VAITE"
        start_x = (PANEL_WIDTH - len(text) * 4) // 2
        start_y = (PANEL_HEIGHT - 5) // 2

        for i, char in enumerate(text):
            self.draw_char(char, start_x + i * 4, start_y, BRAND_COLOR_PRIMARY)

        # Add underline
        for x in range(start_x, start_x + len(text) * 4):
            self.leds.set_led(x, start_y + 6, BRAND_COLOR_SECONDARY)

# ============================================================================
# SIMULATOR CLASS
# ============================================================================

class RGBSimulator:
    """Main simulator class that handles rendering and user input."""

    def __init__(self):
        """Initialize the simulator."""
        pygame.init()

        # Create window
        self.screen = pygame.display.set_mode((WINDOW_WIDTH, WINDOW_HEIGHT))
        pygame.display.set_caption(WINDOW_TITLE)

        # Create patterns
        self.patterns = [
            IdlePattern(),
            AttentionPattern(),
            PromoPattern(),
            LogoPattern()
        ]

        self.current_pattern_index = 0
        self.current_pattern = self.patterns[0]
        self.current_pattern.init()

        # Timing
        self.last_frame_time = time.time()
        self.running = True
        self.clock = pygame.time.Clock()

        # Display options
        self.show_fps = True
        self.show_brightness = True
        self.fps = 0

        # Transition state
        self.transitioning = False
        self.transition_progress = 0.0
        self.transition_start_time = 0
        self.transition_duration = 0.5  # seconds
        self.old_buffer = LEDBuffer()
        self.next_pattern = None

        # Font for UI
        self.font = pygame.font.Font(None, 24)

    def set_pattern(self, index: int, with_transition: bool = True):
        """Set the current pattern."""
        if index < 0 or index >= len(self.patterns):
            return

        if with_transition and self.current_pattern:
            self.start_transition(self.patterns[index])
        else:
            self.current_pattern_index = index
            self.current_pattern = self.patterns[index]
            self.current_pattern.init()

    def start_transition(self, pattern: Pattern):
        """Start transition to new pattern."""
        # Copy current buffer
        self.old_buffer.leds = self.current_pattern.leds.leds.copy()
        self.old_buffer.brightness = self.current_pattern.leds.brightness

        # Set up transition
        self.next_pattern = pattern
        self.next_pattern.init()
        self.transitioning = True
        self.transition_progress = 0.0
        self.transition_start_time = time.time()

    def update_transition(self):
        """Update transition state."""
        elapsed = time.time() - self.transition_start_time
        self.transition_progress = min(elapsed / self.transition_duration, 1.0)

        if self.transition_progress >= 1.0:
            # Complete transition
            self.current_pattern = self.next_pattern
            self.current_pattern_index = self.patterns.index(self.next_pattern)
            self.transitioning = False
            self.next_pattern = None

    def next_pattern(self):
        """Cycle to next pattern."""
        next_index = (self.current_pattern_index + 1) % len(self.patterns)
        self.set_pattern(next_index)

    def handle_events(self):
        """Handle pygame events."""
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                self.running = False
            elif event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE or event.key == pygame.K_q:
                    self.running = False
                elif event.key == pygame.K_SPACE:
                    self.next_pattern()
                elif event.key == pygame.K_1:
                    self.set_pattern(0)
                elif event.key == pygame.K_2:
                    self.set_pattern(1)
                elif event.key == pygame.K_3:
                    self.set_pattern(2)
                elif event.key == pygame.K_4:
                    self.set_pattern(3)
                elif event.key == pygame.K_f:
                    self.show_fps = not self.show_fps
                elif event.key == pygame.K_b:
                    self.show_brightness = not self.show_brightness

    def update(self):
        """Update simulation state."""
        current_time = time.time()

        if self.transitioning:
            self.update_transition()
            # Update next pattern
            if self.next_pattern:
                self.next_pattern.update()
        else:
            # Check if it's time for a new frame
            elapsed = current_time - self.last_frame_time
            frame_interval = self.current_pattern.frame_interval / 1000.0

            if elapsed >= frame_interval:
                self.current_pattern.update()
                self.last_frame_time = current_time

    def render(self):
        """Render the LED display."""
        # Clear screen
        self.screen.fill((20, 20, 20))

        if self.transitioning and self.next_pattern:
            # Render blended transition
            blend_amount = int(self.transition_progress * 255)
            self.render_blended(blend_amount)
        else:
            # Render current pattern
            self.render_buffer(self.current_pattern.leds)

        # Draw UI overlay
        self.render_ui()

        # Update display
        pygame.display.flip()

    def render_buffer(self, buffer: LEDBuffer):
        """Render LED buffer to screen."""
        for index in range(NUM_LEDS):
            y = index // PANEL_WIDTH
            x = index % PANEL_WIDTH

            if y % 2 == 1:
                x = PANEL_WIDTH - 1 - x

            color = buffer.get_render_color(index)

            # Draw pixel as rectangle
            rect = pygame.Rect(
                x * PIXEL_SIZE,
                y * PIXEL_SIZE,
                PIXEL_SIZE - 1,
                PIXEL_SIZE - 1
            )
            pygame.draw.rect(self.screen, color, rect)

    def render_blended(self, blend_amount: int):
        """Render blended transition."""
        for index in range(NUM_LEDS):
            y = index // PANEL_WIDTH
            x = index % PANEL_WIDTH

            if y % 2 == 1:
                x = PANEL_WIDTH - 1 - x

            # Get colors from both buffers
            old_color = self.old_buffer.leds[index]
            new_color = self.next_pattern.leds.leds[index]

            # Blend
            blended = blend_colors(old_color, new_color, blend_amount)

            # Apply brightness
            brightness = lerp8by8(
                self.old_buffer.brightness,
                self.next_pattern.leds.brightness,
                blend_amount
            )
            scale = brightness / 255.0
            color = (
                int(blended[0] * scale),
                int(blended[1] * scale),
                int(blended[2] * scale)
            )

            rect = pygame.Rect(
                x * PIXEL_SIZE,
                y * PIXEL_SIZE,
                PIXEL_SIZE - 1,
                PIXEL_SIZE - 1
            )
            pygame.draw.rect(self.screen, color, rect)

    def render_ui(self):
        """Render UI overlay."""
        # Pattern name
        name_text = f"Pattern: {self.current_pattern.name}"
        name_surface = self.font.render(name_text, True, (255, 255, 255))
        self.screen.blit(name_surface, (5, 5))

        # Mode number
        mode_text = f"Mode: {self.current_pattern_index + 1}/{len(self.patterns)}"
        mode_surface = self.font.render(mode_text, True, (255, 255, 255))
        self.screen.blit(mode_surface, (5, 25))

        # Brightness
        if self.show_brightness:
            bright_text = f"Brightness: {self.current_pattern.target_brightness}/255"
            bright_surface = self.font.render(bright_text, True, (255, 255, 255))
            self.screen.blit(bright_surface, (5, 45))

        # FPS
        if self.show_fps:
            fps_text = f"FPS: {int(self.clock.get_fps())}"
            fps_surface = self.font.render(fps_text, True, (255, 255, 255))
            self.screen.blit(fps_surface, (5, 65))

        # Transition indicator
        if self.transitioning:
            trans_text = "Transitioning..."
            trans_surface = self.font.render(trans_text, True, (255, 255, 0))
            self.screen.blit(trans_surface, (5, 85))

        # Controls help (bottom)
        help_text = "1-4: Pattern | Space: Next | F: FPS | B: Brightness | Q: Quit"
        help_surface = self.font.render(help_text, True, (150, 150, 150))
        self.screen.blit(help_surface, (5, WINDOW_HEIGHT - 20))

    def run(self):
        """Main simulator loop."""
        print("=" * 50)
        print("RGB Branding Simulator")
        print("Vaite Mini Electronic & Accessories Shop")
        print("=" * 50)
        print()
        print("Controls:")
        print("  1-4    - Switch patterns")
        print("  Space  - Next pattern")
        print("  F      - Toggle FPS display")
        print("  B      - Toggle brightness display")
        print("  Q/ESC  - Quit")
        print()

        while self.running:
            self.handle_events()
            self.update()
            self.render()
            self.clock.tick(60)  # Cap at 60 FPS

        pygame.quit()

# ============================================================================
# MAIN ENTRY POINT
# ============================================================================

def main():
    """Main entry point."""
    simulator = RGBSimulator()
    simulator.run()

if __name__ == "__main__":
    main()
