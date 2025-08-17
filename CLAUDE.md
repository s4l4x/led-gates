# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a PlatformIO-based Arduino project for Teensy 4.0 that creates particle comet effects on LED strips using the OctoWS2811 library. The project drives up to 8 LED strips simultaneously with plasma comet effects that spawn, move, and fade with trailing tails.

## Hardware Configuration

- **Target Board**: Teensy 4.0
- **LED Library**: OctoWS2811 (drives 8 LED strips simultaneously)
- **LED Count**: 100 LEDs per strip (configurable via `ledsPerStrip` constant in main.cpp:23)
- **Pin Configuration**: Standard OctoWS2811 pinout with 100Ω resistors between Teensy pins and LED strips

## Development Commands

### Build and Upload
```bash
# Build the main application
platformio run -e main

# Build and upload to Teensy
platformio run -e main -t upload

# Build the test environment
platformio run -e test_strip_index

# Upload test to device
platformio run -e test_strip_index -t upload
```

### Testing
```bash
# Run tests (compiles test environment)
platformio test -e test_strip_index

# Run specific test pattern matching
platformio test -f test_name_pattern
```

### Serial Monitor
```bash
# Monitor serial output (useful for test outputs)
platformio device monitor
```

## Code Architecture

### Core Files Structure
- **src/main.cpp**: Main particle comet effect implementation with plasma colors and multi-comet spawning
- **src/math_utils.h/.cpp**: Fast math utilities including lookup tables for cosine and gamma correction
- **test/test_strip_index.cpp**: Hardware test that cycles through each LED strip with rainbow colors

### Key Components

**Particle System** (main.cpp:35-41):
- `CometParticle` struct manages individual comet state (position, direction, timing)
- Supports up to `MAX_COMETS` concurrent particles with bidirectional movement
- Uses biased random spawning controlled by `SPAWN_BIAS` parameter

**Math Utilities** (math_utils.h/cpp):
- Fast cosine lookup table for smooth animation (`cos_wave[256]`)
- Gamma correction table for proper LED brightness (`exp_gamma[256]`)
- Bias/gain functions for sophisticated random value remapping

**Rendering Pipeline**:
1. Particle spawning with biased randomization
2. Position updates based on `COMET_SPEED_SECONDS`
3. Plasma color generation using time-based waves
4. Additive blending for overlapping comets
5. 60 FPS frame rate control

### Configuration Constants (main.cpp:26-33)
- `COMET_SPEED_SECONDS`: Controls movement speed across strips
- `TAIL_LENGTH`: Length of trailing effect in strips
- `TWINKLE_INTENSITY`: Random brightness variation strength
- `COMET_SPAWN_RATE`: Average spawn frequency
- `SPAWN_BIAS`: Controls spawn timing distribution
- `BIDIRECTIONAL`: Enables movement from both directions

## Environment Configuration

The project uses two PlatformIO environments:
- **main**: Primary comet effect application
- **test_strip_index**: Hardware validation test that sequentially lights each strip

Both environments use the same OctoWS2811 library dependency and target Teensy 4.0 with Arduino framework.