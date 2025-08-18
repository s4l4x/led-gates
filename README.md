# LED Gates - Particle Comet Effect

A PlatformIO-based Arduino project for Teensy 4.0 that creates particle comet effects on LED strips using the OctoWS2811 library, with optical sensor integration for environmental responsiveness.

## Hardware Requirements

- **Teensy 4.0** microcontroller
- **OctoWS2811 Adapter Board** (for driving 8 LED strips simultaneously)  
- **LED Strips** (WS2811/WS2812 compatible, up to 100 LEDs per strip)
- **Photoresistor/LDR** (Light Dependent Resistor, 10kΩ typical)
- **10kΩ Fixed Resistor** (for voltage divider)
- **100Ω Resistors** (built into OctoWS2811 board)

## Circuit Diagram

```
                    TEENSY 4.0 + OCTOWS2811 ADAPTER BOARD
                         ┌─────────────────┐
                         │                 │
                         │                 │
                         │                 ├──┐
                         │                 │  │
                         │                 │  │  OctoWS2811 Board
                         │             D1  ├──┤  (All LED strips handled
                         │                 │  │   internally via 74HCT245
                         │             D17 ├──┤   buffer & resistor networks)
                         │         SDA/D18 ├──┤  
                         │         SCL/D19 ├──┤  Available pins:
                         │             D22 ├──┤  • D0, D1, D17 (general use)
                         │             D23 ├──┘  • D18, D19 (I2C reserved)
                         └─────────────────┘     • D22, D23 (general use)

                    All other Teensy pins (D2-D16, D20-D21, etc.)
                    are used internally by OctoWS2811 board for LED control.

Optical Sensor Voltage Divider Circuit:
```
    Teensy 4.0             Voltage Divider Network
    ┌─────────┐                   
    │    3.3v ├───────────────────────┐
    │         │                  ┌────┴────┐
    │         │                  │   LDR   │ ← Light Dependent Resistor
    │         │                  │100Ω-20kΩ│ (varies with light)
    │         │                  └────┬────┘
    │  17(A3) ├───────────────────────┤    
    │         │                  ┌────┴───┐
    │         │                  │  10kΩ  │
    │         │                  │Resistor│
    │         │                  └────┬───┘ 
    │     GND ├───────────────────────┘
    └─────────┘                       
                                          
                                          

Light Level Response:
┌─────────────────┬──────────────┬─────────────┬──────────────┐
│ Light Condition │ LDR Value    │ Vout (approx)│ ADC Reading │
├─────────────────┼──────────────┼─────────────┼──────────────┤
│ Bright Sunlight │ ~100Ω        │ ~3.0V       │ ~930         │
│ Room Light      │ ~1kΩ         │ ~2.7V       │ ~830         │
│ Dim Light       │ ~10kΩ        │ ~1.65V      │ ~512         │
│ Dark            │ ~20kΩ+       │ ~1.1V       │ ~340         │
│ Complete Dark   │ >100kΩ       │ ~0.3V       │ ~93          │
└─────────────────┴──────────────┴─────────────┴──────────────┘
```

**Voltage Divider Formula:** Vout = 3.3V × (R_pulldown / (R_LDR + R_pulldown))
- Where R_pulldown = 10kΩ (fixed resistor)
- R_LDR varies from ~100Ω (bright) to >100kΩ (dark)
```

## Pin Assignments

### Available Pins (OctoWS2811 Board)
| Teensy Pin | Analog | Function | Usage |
|------------|--------|----------|-------|
| D0 | A10 | Optical Sensor | Voltage divider input (analog) |
| D1 | A11 | Available | General purpose (analog capable) |
| D17 | A3 | Available | General purpose (analog capable) |
| D18 | A4 (SDA) | I2C Data | Reserved for future expansion |
| D19 | A5 (SCL) | I2C Clock | Reserved for future expansion |
| D22 | A8 | Available | General purpose (analog capable) |
| D23 | A9 | Available | General purpose (analog capable) |

### OctoWS2811 LED Strip Connections
| Teensy Pin | LED Strip | Notes |
|------------|-----------|-------|
| D2 | LED Strip #1 | Requires 100Ω resistor |
| D14 | LED Strip #2 | Requires 100Ω resistor |
| D7 | LED Strip #3 | Requires 100Ω resistor |
| D8 | LED Strip #4 | Requires 100Ω resistor |
| D6 | LED Strip #5 | Requires 100Ω resistor |
| D20 | LED Strip #6 | Requires 100Ω resistor |
| D21 | LED Strip #7 | Requires 100Ω resistor |
| D5 | LED Strip #8 | Requires 100Ω resistor |

**Important Pin Restrictions:**
- **D15 & D16**: Connect together, but do not use for other purposes
- **D4**: Do not use (reserved by OctoWS2811)
- **D3**: Do not use as PWM (normal digital use is acceptable)

### OctoWS2811 Board Architecture
The OctoWS2811 adapter board uses:
- **74HCT245 buffer chip** to drive LED strips at proper voltage levels
- **Built-in 100Ω resistors** for signal conditioning  
- **All other Teensy pins (D2-D16, D20-D21)** are used internally for LED control
- **8 LED output connectors** with integrated level shifting and current limiting

### Sensor Connections
| Teensy Pin | Component | Connection |
|------------|-----------|------------|
| D0 (A10) | Optical Sensor | Voltage divider midpoint (analog input) |
| 3.3V | LDR (Photoresistor) | High side of voltage divider |
| GND | 10kΩ Fixed Resistor | Low side of voltage divider |

## Optical Sensor Circuit

The photoresistor (LDR) is configured in a voltage divider arrangement:

- **Bright conditions**: LDR resistance drops (~100Ω), output voltage approaches 3.3V
- **Dark conditions**: LDR resistance increases (~20kΩ+), output voltage approaches 0V
- **Reading range**: 0-1023 (10-bit ADC on Teensy 4.0)

The 10kΩ fixed resistor provides optimal sensitivity across typical lighting conditions. The sensor reading can be used to trigger effects, adjust brightness, or modify particle behavior based on ambient light.

## Assembly Notes

1. **LED Strip Resistors**: Use 100Ω resistors between each Teensy pin and LED strip data line to minimize noise
2. **Power Supply**: Ensure adequate power for LED strips (separate 5V supply may be required for high LED counts)
3. **Voltage Levels**: Teensy 4.0 operates at 3.3V - ensure all components are compatible
4. **I2C Expansion**: Pins 18 (SDA) and 19 (SCL) are reserved for future I2C devices

## Software Configuration

The optical sensor reading is integrated into the particle system and can be accessed via:
- `OPTICAL_SENSOR_PIN` constant (A10)
- `readOpticalSensor()` function for current light level
- Configurable thresholds for light/dark detection

## Encoder Controls

The system includes an **Adafruit Quad Encoder Board (Product #5752)** connected via I2C that provides intuitive control over particle effects:

### Encoder Functions
| Encoder | Parameter | Range | Description | Color Feedback |
|---------|-----------|-------|-------------|----------------|
| **Encoder 0** | **Flow Control** | Left ↔ Right | Controls particle speed and direction only. Turn left for leftward flow, right for rightward flow. Center = stopped. | Red (full left) → Green (center) → Violet (full right) |
| **Encoder 1** | **Spawn Rate** | 0.0 → 1.0 | Controls how frequently new particles are created. Low = rare spawns, high = frequent spawns. | Red (rare) → Violet (frequent) |
| **Encoder 2** | **Chaos Factor** | 0.0 → 1.0 | Adds randomness to particle spawning and direction. Low chaos = perfectly regular timing, high chaos = random intervals and mixed directions. | Red (ordered) → Violet (chaotic) |
| **Encoder 3** | **Brightness** | 0.0 → 1.0 | Controls comet head brightness. Dim to bright white comet heads. | Red (dim) → Violet (bright) |

**Note**: Tail length is now automatically calculated based on particle speed - faster particles have longer trailing effects!

### Color Feedback System
Each encoder has a built-in NeoPixel that shows the current parameter value:
- **Red**: Minimum value
- **Orange/Yellow**: Low values  
- **Green/Cyan**: Middle values
- **Blue**: Higher values
- **Violet**: Maximum value

The colors update in real-time as you turn the encoders, providing immediate visual feedback of parameter changes.

### Control Philosophy
The encoders provide intuitive control over different aspects of the particle system:
- **Flow Control** handles speed and direction - how fast particles move and which way they go
- **Spawn Rate** controls frequency - how often new particles are created independently of speed  
- **Chaos** adds disorder and randomness to create organic, unpredictable effects
- **Tail Length** provides visual fine-tuning for dramatic comet effects

This separation allows for independent control of timing (spawn rate) versus motion (flow), enabling expressive combinations like slow-moving particles that spawn frequently, or fast particles that spawn rarely.

See `platformio.ini` for build environments and `CLAUDE.md` for development details.