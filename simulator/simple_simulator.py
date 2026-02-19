#!/usr/bin/env python3
"""
Simple RGB Branding Simulator
Easy to understand patterns for Vaite Mini Electronic & Accessories Shop
"""

import pygame
import math
import sys

# Initialize Pygame
pygame.init()

# Display settings
PANEL_WIDTH = 64
PANEL_HEIGHT = 16
LED_SIZE = 12
GAP = 2

WINDOW_WIDTH = PANEL_WIDTH * (LED_SIZE + GAP) + 200
WINDOW_HEIGHT = PANEL_HEIGHT * (LED_SIZE + GAP) + 100

# Colors
BLACK = (0, 0, 0)
WHITE = (255, 255, 255)
DARK_GRAY = (30, 30, 30)
LIGHT_GRAY = (100, 100, 100)

# Pattern names
PATTERNS = ["1: LOGO", "2: IDLE", "3: ATTENTION", "4: PROMO"]

def main():
    global current_pattern
    current_pattern = 0

    screen = pygame.display.set_mode((WINDOW_WIDTH, WINDOW_HEIGHT))
    pygame.display.set_caption("RGB Branding - Simple Simulator")
    clock = pygame.time.Clock()
    font = pygame.font.Font(None, 24)

    frame = 0
    running = True

    print("\n" + "="*50)
    print("SIMPLE RGB SIMULATOR")
    print("="*50)
    print("\nControls:")
    print("  1 - Show LOGO (static text)")
    print("  2 - Show IDLE (slow breathing)")
    print("  3 - Show ATTENTION (scrolling bar)")
    print("  4 - Show PROMO (color flash)")
    print("  Q - Quit")
    print("="*50 + "\n")

    while running:
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False
            elif event.type == pygame.KEYDOWN:
                if event.key == pygame.K_1:
                    current_pattern = 0
                    print("Switched to: LOGO")
                elif event.key == pygame.K_2:
                    current_pattern = 1
                    print("Switched to: IDLE")
                elif event.key == pygame.K_3:
                    current_pattern = 2
                    print("Switched to: ATTENTION")
                elif event.key == pygame.K_4:
                    current_pattern = 3
                    print("Switched to: PROMO")
                elif event.key == pygame.K_q or event.key == pygame.K_ESCAPE:
                    running = False

        screen.fill(DARK_GRAY)

        # Create LED matrix
        leds = [[BLACK for _ in range(PANEL_WIDTH)] for _ in range(PANEL_HEIGHT)]

        # Render current pattern
        if current_pattern == 0:
            render_logo(leds, frame)
        elif current_pattern == 1:
            render_idle(leds, frame)
        elif current_pattern == 2:
            render_attention(leds, frame)
        elif current_pattern == 3:
            render_promo(leds, frame)

        # Draw LEDs
        for y in range(PANEL_HEIGHT):
            for x in range(PANEL_WIDTH):
                rect = pygame.Rect(
                    10 + x * (LED_SIZE + GAP),
                    40 + y * (LED_SIZE + GAP),
                    LED_SIZE,
                    LED_SIZE
                )
                pygame.draw.rect(screen, leds[y][x], rect)

        # Draw border around matrix
        border_rect = pygame.Rect(
            8, 38,
            PANEL_WIDTH * (LED_SIZE + GAP) + 4,
            PANEL_HEIGHT * (LED_SIZE + GAP) + 4
        )
        pygame.draw.rect(screen, WHITE, border_rect, 2)

        # Draw info panel
        info_x = PANEL_WIDTH * (LED_SIZE + GAP) + 30

        # Title
        title = font.render("VAITE SHOP RGB", True, WHITE)
        screen.blit(title, (info_x, 40))

        # Current pattern
        pattern_text = font.render(f"Pattern: {PATTERNS[current_pattern]}", True, (0, 255, 0))
        screen.blit(pattern_text, (info_x, 80))

        # Frame counter
        frame_text = font.render(f"Frame: {frame}", True, LIGHT_GRAY)
        screen.blit(frame_text, (info_x, 110))

        # Instructions
        inst1 = font.render("Press 1-4 to", True, LIGHT_GRAY)
        inst2 = font.render("change pattern", True, LIGHT_GRAY)
        screen.blit(inst1, (info_x, 160))
        screen.blit(inst2, (info_x, 180))

        # Pattern description
        descriptions = [
            "Static logo display",
            "Slow breathing colors",
            "Scrolling light bar",
            "Flashing colors"
        ]
        desc = font.render(descriptions[current_pattern], True, (255, 255, 0))
        screen.blit(desc, (info_x, 220))

        pygame.display.flip()
        clock.tick(30)
        frame += 1

    pygame.quit()
    sys.exit()


def render_logo(leds, frame):
    """Pattern 1: Static logo with subtle pulse"""
    # Dark blue background
    for y in range(PANEL_HEIGHT):
        for x in range(PANEL_WIDTH):
            leds[y][x] = (0, 0, 40)

    # Draw "VAITE" text (simplified)
    # Each letter is a simple pattern
    letters = {
        'V': [(0,0), (4,0), (1,2), (3,2), (2,4)],
        'A': [(1,0), (3,0), (0,2), (2,2), (4,2), (0,4), (4,4)],
        'I': [(1,0), (1,2), (1,4)],
        'T': [(0,0), (1,0), (2,0), (1,2), (1,4)],
        'E': [(2,0), (1,0), (0,0), (0,2), (0,4), (1,4), (2,4), (0,2), (1,2)]
    }

    # Pulse brightness
    pulse = int(180 + 75 * math.sin(frame * 0.05))

    # Draw V
    for dx, dy in [(0,0), (4,0), (1,2), (3,2), (2,4)]:
        leds[6+dy][14+dx] = (pulse, pulse//4, 0)  # Orange

    # Draw A
    for dx, dy in [(1,0), (3,0), (0,2), (2,2), (4,2), (0,4), (4,4)]:
        leds[6+dy][22+dx] = (pulse, pulse//4, 0)

    # Draw I
    for dx, dy in [(1,0), (1,2), (1,4)]:
        leds[6+dy][32+dx] = (pulse, pulse//4, 0)

    # Draw T
    for dx, dy in [(0,0), (1,0), (2,0), (1,2), (1,4)]:
        leds[6+dy][38+dx] = (pulse, pulse//4, 0)

    # Draw E
    for dx, dy in [(0,0), (1,0), (2,0), (0,2), (1,2), (0,4), (1,4), (2,4)]:
        leds[6+dy][46+dx] = (pulse, pulse//4, 0)

    # Underline
    for x in range(14, 54):
        leds[14][x] = (0, 0, pulse)  # Blue underline


def render_idle(leds, frame):
    """Pattern 2: Slow breathing single color"""
    # Breathing effect - slow sine wave
    brightness = int(128 + 127 * math.sin(frame * 0.03))

    # Fill with single color (warm white/orange)
    for y in range(PANEL_HEIGHT):
        for x in range(PANEL_WIDTH):
            leds[y][x] = (brightness, brightness//2, brightness//8)


def render_attention(leds, frame):
    """Pattern 3: Single scrolling bar"""
    # Clear to black
    for y in range(PANEL_HEIGHT):
        for x in range(PANEL_WIDTH):
            leds[y][x] = (0, 0, 0)

    # Calculate bar position
    bar_x = (frame // 2) % (PANEL_WIDTH + 10) - 5

    # Draw a vertical bar (3 pixels wide)
    for y in range(PANEL_HEIGHT):
        for dx in range(-1, 2):
            x = bar_x + dx
            if 0 <= x < PANEL_WIDTH:
                # Center is brightest
                if dx == 0:
                    leds[y][x] = (255, 255, 255)  # White center
                else:
                    leds[y][x] = (0, 100, 255)  # Blue edges


def render_promo(leds, frame):
    """Pattern 4: Whole display color flash"""
    # Cycle through colors every 30 frames
    color_phase = (frame // 30) % 4

    if color_phase == 0:
        color = (255, 50, 50)    # Red
    elif color_phase == 1:
        color = (50, 255, 50)    # Green
    elif color_phase == 2:
        color = (50, 50, 255)    # Blue
    else:
        color = (255, 255, 50)   # Yellow

    # Flash on/off
    if (frame // 15) % 2 == 0:
        for y in range(PANEL_HEIGHT):
            for x in range(PANEL_WIDTH):
                leds[y][x] = color
    else:
        # Dim version
        for y in range(PANEL_HEIGHT):
            for x in range(PANEL_WIDTH):
                leds[y][x] = (color[0]//4, color[1]//4, color[2]//4)


if __name__ == "__main__":
    main()
