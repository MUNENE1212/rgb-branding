# RGB Branding System - Setup Guide

**Project:** Vaite Mini Electronic & Accessories Shop
**Version:** 1.0
**Date:** February 2026

---

## Table of Contents

1. [Prerequisites](#prerequisites)
2. [Arduino CLI Installation](#arduino-cli-installation)
3. [Library Installation](#library-installation)
4. [Compilation](#compilation)
5. [Upload to ESP32](#upload-to-esp32)
6. [Running the Simulator](#running-the-simulator)
7. [Troubleshooting](#troubleshooting)

---

## Prerequisites

### Hardware Required

| Component | Specification | Quantity |
|-----------|---------------|----------|
| ESP32 DevKit V1 | 30-pin, 4MB Flash | 1 |
| WS2812B Panel | 8x32 Flexible | 4 |
| Power Supply | 5V 10A | 1 |
| USB Cable | Micro USB | 1 |
| Jumper Wires | Female-to-Female | 5 |
| 74AHCT125 | Level Shifter (optional) | 1 |
| 470 Ohm Resistor | 1/4W | 1 |
| 1000uF Capacitor | 10V Electrolytic | 1 |

### Software Required

- Arduino CLI 1.0+ or Arduino IDE 2.0+
- Python 3.8+ (for simulator)
- Git (optional, for version control)

---

## Arduino CLI Installation

### Linux (Ubuntu/Debian)

```bash
# Download and install Arduino CLI
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh

# Add to PATH (add to ~/.bashrc for persistence)
export PATH="$HOME/bin:$PATH"

# Verify installation
arduino-cli version
```

### macOS

```bash
# Using Homebrew
brew install arduino-cli

# Verify installation
arduino-cli version
```

### Windows

```powershell
# Using PowerShell
Invoke-WebRequest -Uri https://raw.githubusercontent.com/arduino/arduino-cli/master/install.ps1 -OutFile install.ps1
.\install.ps1

# Add to PATH manually if needed
$env:PATH += ";$env:USERPROFILE\bin"

# Verify installation
arduino-cli version
```

### Initialize Arduino CLI

```bash
# Create configuration file
arduino-cli config init

# Add ESP32 board URL
arduino-cli config add board_manager.additional_urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

# Update board index
arduino-cli core update-index
```

---

## Library Installation

### Install ESP32 Core

```bash
# Install ESP32 board support
arduino-cli core install esp32:esp32

# Verify installation
arduino-cli board listall | grep esp32
```

### Install FastLED Library

```bash
# Install FastLED
arduino-cli lib install FastLED

# Verify installation
arduino-cli lib list | grep FastLED
```

### Required Libraries

| Library | Version | Purpose |
|---------|---------|---------|
| FastLED | 3.6.0+ | LED control and animation |

---

## Compilation

### Navigate to Firmware Directory

```bash
cd /media/munen/muneneENT/ADVERTISEMENT/rgb-branding/firmware
```

### Find Your ESP32 Board

```bash
# Connect ESP32 via USB and check available ports
arduino-cli board list

# Note the FQBN (Fully Qualified Board Name)
# For ESP32 DevKit V1: esp32:esp32:esp32
```

### Compile the Firmware

```bash
# Compile for ESP32 DevKit V1
arduino-cli compile \
  --fqbn esp32:esp32:esp32 \
  --build-property "build.partitions=huge_app.csv" \
  --build-property "upload.maximum_size=3145728" \
  .

# If successful, you'll see:
# "Used library FastLED..."
# "Used platform esp32:esp32..."
# "Compilation complete."
```

### Compile with Debug Output

```bash
# Compile with debug serial output enabled
arduino-cli compile \
  --fqbn esp32:esp32:esp32 \
  --build-property "compiler.cpp.extra_flags=-DDEBUG_SERIAL" \
  .
```

---

## Upload to ESP32

### Connect ESP32

1. Connect ESP32 to computer via USB
2. Note the port (e.g., `/dev/ttyUSB0` or `COM3`)

### Upload Firmware

```bash
# Replace /dev/ttyUSB0 with your actual port
arduino-cli upload \
  --fqbn esp32:esp32:esp32 \
  --port /dev/ttyUSB0 \
  .

# If successful, you'll see:
# "Hard resetting via RTS pin..."
```

### Monitor Serial Output

```bash
# Open serial monitor at 115200 baud
arduino-cli monitor \
  --port /dev/ttyUSB0 \
  --config baudrate=115200

# You should see startup messages:
# "========================================"
# "RGB Branding System v1.0"
# "Vaite Mini Electronic & Accessories Shop"
# "========================================"
```

### Alternative: Using Screen (Linux/macOS)

```bash
# Connect with screen
screen /dev/ttyUSB0 115200

# Press Ctrl+A then K to exit
```

---

## Running the Simulator

### Prerequisites

```bash
# Install Python dependencies
pip install pygame numpy
```

### Run Simulator

```bash
# Navigate to simulator directory
cd /media/munen/muneneENT/ADVERTISEMENT/rgb-branding/simulator

# Run the simulator
python rgb_simulator.py
```

### Simulator Controls

| Key | Action |
|-----|--------|
| 1 | Switch to Idle pattern |
| 2 | Switch to Attention pattern |
| 3 | Switch to Promo pattern |
| 4 | Switch to Logo pattern |
| Space | Cycle to next pattern |
| F | Toggle FPS display |
| B | Toggle brightness display |
| Q / ESC | Quit simulator |

---

## Wiring Diagram

### ESP32 to LED Panels

```
ESP32 DevKit V1          WS2812B Panel Chain
┌─────────────┐         ┌──────────────────┐
│             │         │                  │
│  GPIO 18 ───┼────470Ω─┼─► DIN (Panel 0) │
│             │         │                  │
│  VIN    ────┼─────────┼─► +5V            │
│             │         │                  │
│  GND    ────┼─────────┼─► GND            │
│             │         │                  │
└─────────────┘         └──────────────────┘
```

### Power Injection Points

```
5V 10A PSU
    │
    ├──[10A FUSE]──┬──► Panel 0 (+5V, GND)
    │              └──► Panel 1 (+5V, GND)
    │
    ├──[10A FUSE]──┬──► Panel 2 (+5V, GND)
    │              └──► Panel 3 (+5V, GND)
    │
    └──[2A FUSE]───────► ESP32 (VIN, GND)

Note: Add 1000uF capacitor across PSU output
```

---

## Troubleshooting

### Compilation Errors

**Error: `FastLED.h: No such file or directory`**
```bash
# Solution: Install FastLED library
arduino-cli lib install FastLED
```

**Error: `esp32:esp32:esp32: Board not found`**
```bash
# Solution: Install ESP32 core
arduino-cli core install esp32:esp32
```

**Error: `NUM_LEDS exceeds maximum`**
```bash
# Solution: The firmware is designed for 1024 LEDs.
# If you have fewer, update NUM_LEDS in config.h
```

### Upload Errors

**Error: `Failed to connect to ESP32: Timed out`**
```bash
# Solution 1: Hold BOOT button while uploading
# Solution 2: Try slower upload speed
arduino-cli upload \
  --fqbn esp32:esp32:esp32 \
  --port /dev/ttyUSB0 \
  --upload-field upload.speed=115200 \
  .
```

**Error: `Permission denied: /dev/ttyUSB0`**
```bash
# Solution: Add user to dialout group (Linux)
sudo usermod -a -G dialout $USER
# Log out and back in for changes to take effect
```

### Runtime Issues

**Problem: LEDs flicker or show random colors**
```
Solutions:
1. Add 470Ω resistor in series with data line
2. Add 74AHCT125 level shifter (3.3V to 5V)
3. Add 1000uF capacitor at power supply
4. Shorten data wire length
5. Check ground connections
```

**Problem: Only first few LEDs light up**
```
Solutions:
1. Verify power connections to all panels
2. Check panel chain order (DOUT to DIN)
3. Verify NUM_LEDS matches your setup
```

**Problem: LEDs turn off after running for a while**
```
Solutions:
1. Check power supply is adequate (10A minimum)
2. Reduce brightness in config.h
3. Improve ventilation
4. Check for short circuits
```

**Problem: Button doesn't respond**
```
Solutions:
1. Check button connected to GPIO 21
2. Button should connect to GND when pressed
3. Internal pull-up is enabled in firmware
```

### Simulator Issues

**Error: `ModuleNotFoundError: No module named 'pygame'`**
```bash
# Solution: Install pygame
pip install pygame
```

**Error: `pygame.error: No available video device`**
```bash
# Solution: Ensure you have a display connected
# For headless systems, use xvfb:
sudo apt-get install xvfb
xvfb-run python rgb_simulator.py
```

---

## Hardware Testing

### Test Individual Panels

```cpp
// Simple test code to verify each panel
#include <FastLED.h>
#define NUM_LEDS 256
#define DATA_PIN 18
CRGB leds[NUM_LEDS];

void setup() {
    FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
}

void loop() {
    // Test red
    fill_solid(leds, NUM_LEDS, CRGB::Red);
    FastLED.show();
    delay(1000);

    // Test green
    fill_solid(leds, NUM_LEDS, CRGB::Green);
    FastLED.show();
    delay(1000);

    // Test blue
    fill_solid(leds, NUM_LEDS, CRGB::Blue);
    FastLED.show();
    delay(1000);
}
```

### Power Consumption Test

1. Connect multimeter in series with power supply
2. Run each pattern and measure current:
   - Idle (30%): Expected ~3A
   - Attention (50%): Expected ~5A
   - Promo (65%): Expected ~6.5A
   - Logo (20%): Expected ~2A

---

## Maintenance

### Regular Checks

- [ ] Monthly: Clean LED panels with soft brush
- [ ] Monthly: Check all electrical connections
- [ ] Quarterly: Verify power supply voltage (5.0V +/- 0.2V)
- [ ] Quarterly: Check fuse continuity
- [ ] Annually: Inspect for heat damage or discoloration

### Firmware Updates

```bash
# Check current version (via serial monitor)
# Look for "RGB Branding System v1.0" at startup

# To update:
# 1. Download latest firmware
# 2. Compile and upload as described above
# 3. Verify version in serial monitor
```

---

## Support

For issues not covered in this guide:

1. Check the [ARCHITECTURE.md](ARCHITECTURE.md) for system design details
2. Review serial debug output for error messages
3. Test with simulator to isolate hardware vs software issues
4. Verify all wiring matches the diagrams

---

*Document Version: 1.0*
*Created: February 19, 2026*
*Project: RGB Branding Display - Vaite Mini Electronic & Accessories Shop*
