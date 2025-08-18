# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a PlatformIO-based Arduino project for Teensy 4.0 that creates particle comet effects on LED strips using the OctoWS2811 library. The project drives up to 8 LED strips simultaneously with plasma comet effects that spawn, move, and fade with trailing tails. Includes optical sensor integration for ambient light detection.

## Hardware Configuration

- **Target Board**: Teensy 4.0
- **LED Library**: OctoWS2811 (drives 8 LED strips simultaneously)
- **LED Count**: 100 LEDs per strip (configurable via `ledsPerStrip` constant in main.cpp:23)
- **Pin Configuration**: Standard OctoWS2811 pinout with 100Ω resistors between Teensy pins and LED strips
- **OctoWS2811 Board**: Hardware adapter board for LED strips (limits available pins to 0,1,17,18,19,22,23)
- **Optical Sensor**: Photoresistor (LDR) on D17/A3 with 10kΩ voltage divider for ambient light detection  
- **Quad Encoder**: Adafruit seesaw quad rotary encoder (Product #5752) with 4 NeoPixel LEDs
- **I2C Devices**: Encoder board at address 0x49 on pins D18/SDA, D19/SCL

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
- **src/main.cpp**: Main application setup, loop, and optical sensor handling
- **src/particle_system.h/.cpp**: Particle effect system with adjustable parameters for encoder control
- **src/math_utils.h/.cpp**: Fast math utilities including lookup tables for cosine and gamma correction
- **test/test_strip_index.cpp**: Hardware test that cycles through each LED strip with rainbow colors

### Key Components

**Particle System** (particle_system.h/cpp):
- `ParticleSystem` class with adjustable parameters for encoder control
- `Particle` struct manages individual particle state (position, direction, timing)
- Runtime adjustable: speed, tail length, spawn rate, twinkle intensity, etc.
- Supports concurrent particles with bidirectional movement and biased random spawning

**Math Utilities** (math_utils.h/cpp):
- Fast cosine lookup table for smooth animation (`cos_wave[256]`)
- Gamma correction table for proper LED brightness (`exp_gamma[256]`)
- Bias/gain functions for sophisticated random value remapping

**Optical Sensor System** (main.cpp:40-88):
- `readOpticalSensor()`: Returns raw ADC reading (0-1023)  
- `isLightCondition()`: Debounced light/dark detection with hysteresis
- Voltage divider circuit provides 0V (dark) to 3.3V (bright) range

**Encoder Control System** (main.cpp:94-198):
- `Wheel()`: Color wheel function for smooth RGB transitions
- `getParameterColor()`: Maps parameter values to colors for visual feedback
- `updateEncoders()`: Reads encoder positions and updates particle parameters
- Real-time parameter adjustment with NeoPixel color feedback

**Rendering Pipeline**:
1. Particle spawning with biased randomization
2. Position updates based on adjustable speed parameter
3. Plasma color generation using time-based waves
4. Additive blending for overlapping particles
5. 60 FPS frame rate control in main loop

### Configuration Constants 

**Main Application** (main.cpp):
- `ledsPerStrip`: Number of LEDs per strip (100)
- `NUM_STRIPS`: Number of LED strips (8)
- `OPTICAL_SENSOR_PIN`: A3 (Pin 17) for photoresistor input
- `LIGHT_THRESHOLD`: ADC value for dark-to-light transition (512)
- `DARK_THRESHOLD`: ADC value for light-to-dark transition (256)
- `SEESAW_ADDR`: I2C address for quad encoder board (0x49)

**Particle System Parameters** (adjustable via setters):
- `speed`: Time for particle to cross one strip (0.01-5.0 seconds)
- `tailLength`: Length of trailing effect in strips (1.0-20.0)
- `twinkleIntensity`: Random brightness variation strength (0.0-10.0)
- `spawnRate`: Average particles per second (0.01-1.0)
- `spawnBias`: Controls spawn timing distribution (0.1-0.9)
- `bidirectional`: Enables movement from both directions (true/false)
- `maxParticles`: Maximum concurrent particles (1-10)

### Encoder Control Mapping

**Encoder 0 - Flow Control**:
- Parameter: Particle flow direction and intensity (-1.0 to +1.0)
- Behavior: Left turn = leftward flow, Right turn = rightward flow, Center = no flow
- Color: Red (no flow) → Rainbow → Violet (maximum flow)
- Flow combines speed, spawn rate, and primary direction into single intuitive control

**Encoder 1 - Chaos Factor**:
- Parameter: System randomness and disorder (0.0 to 1.0)  
- Behavior: Left = ordered flow, Right = chaotic with random directions and timing
- Color: Red (perfectly ordered) → Rainbow → Violet (maximum chaos)
- At high chaos, particles spawn irregularly and some flow opposite to main direction

**Encoder 2 - Tail Length**:
- Parameter: Particle trail length (1-20 strips, normalized 0.0-1.0)
- Behavior: Left = short trails, Right = long trails
- Color: Red (1 strip) → Rainbow → Violet (20 strips)
- Visual length of particle streaks across LED strips

**Encoder 3 - Twinkle Intensity**:
- Parameter: Sparkle/shimmer effect (0.0-1.0 normalized)
- Behavior: Left = solid colors, Right = maximum sparkle variation
- Color: Red (no twinkle) → Rainbow → Violet (maximum twinkle)
- Random brightness variation in particle trails

**Color Scale**: All encoders progress through full rainbow from Red (minimum) → Orange → Yellow → Green → Cyan → Blue → Violet (maximum). Encoders stop at bounds - no wraparound.

**Flow + Chaos Interaction**: 
- **Low chaos**: Particles flow steadily in flow direction
- **High chaos**: Some particles flow opposite direction, irregular timing
- **No flow + High chaos**: Random directions and sporadic spawning

## Environment Configuration

The project uses two PlatformIO environments:
- **main**: Primary comet effect application
- **test_strip_index**: Hardware validation test that sequentially lights each strip

Both environments use the same OctoWS2811 library dependency and target Teensy 4.0 with Arduino framework.

# TODO
[ ] Encoder rgb colors should fade out to black over 2 seconds after 5 seconds of not being used
