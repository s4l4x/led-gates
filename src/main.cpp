/*  LED Gates - Particle Comet Effect
  This code creates a particle comet effect using OctoWS2811 library for Teensy boards.
  It simulates multiple comets moving across LED strips with trailing effects and random twinkling.
*/

#include <OctoWS2811.h>
#include <Wire.h>
#include <Adafruit_seesaw.h>
#include <seesaw_neopixel.h>
#include "math_utils.h"
#include "particle_system.h"

const int ledsPerStrip = 100;
const int NUM_STRIPS = 8;

// Optical Sensor Configuration
const int OPTICAL_SENSOR_PIN = 17;     // Pin 17 A3 - Voltage divider midpoint (OctoWS2811 board)
const int LIGHT_THRESHOLD = 512;        // Threshold for light/dark detection (0-1023)
const int DARK_THRESHOLD = 256;         // Hysteresis threshold to prevent flickering

// Encoders and NeoPixels
#define SS_NEO_PIN       18
#define SEESAW_ADDR      0x49

Adafruit_seesaw encoders;
seesaw_NeoPixel pixels = seesaw_NeoPixel(4, SS_NEO_PIN, NEO_GRB + NEO_KHZ800);

// Encoder tracking
int32_t encoderPositions[4] = {0, 0, 0, 0};
int32_t lastEncoderPositions[4] = {0, 0, 0, 0};
float virtualEncoderPositions[4] = {0.0, 0.0, 0.0, 0.0}; // Internal clamped positions with precision
unsigned long lastEncoderChangeTime[4] = {0, 0, 0, 0}; // Timing for speed calculation

// Encoder parameter ranges (for mapping encoder positions to values)
const int32_t ENCODER_MIN = -10;
const int32_t ENCODER_MAX = 10;

// Animation system
bool animationMode = false;  // Toggle between manual encoder control and animation
unsigned long animationStartTime = 0;
float animationMultipliers[4] = {1.0, 1.0, 1.0, 1.0}; // Encoder multipliers for animation mode

// Create particle system instance
ParticleSystem particleSystem(NUM_STRIPS, ledsPerStrip);

DMAMEM int displayMemory[ledsPerStrip*6];
int drawingMemory[ledsPerStrip*6];
const int config = WS2811_GRB | WS2811_800kHz;
OctoWS2811 leds(ledsPerStrip, displayMemory, drawingMemory, config);

int readOpticalSensor() {
  return analogRead(OPTICAL_SENSOR_PIN);
}

bool isLightCondition() {
  static bool lastState = false;
  static unsigned long lastReadTime = 0;
  static unsigned long lastLogTime = 0;
  unsigned long currentTime = millis();
  
  // Read sensor every 100ms to avoid noise
  if (currentTime - lastReadTime > 100) {
    int sensorValue = readOpticalSensor();
    bool newState = lastState;
    
    // Use hysteresis to prevent flickering between states
    if (!lastState && sensorValue > LIGHT_THRESHOLD) {
      newState = true;  // Dark to Light
    } else if (lastState && sensorValue < DARK_THRESHOLD) {
      newState = false; // Light to Dark
    }
    
    // Log state changes and handle animation toggle
    if (newState != lastState) {
      Serial.print("Light condition changed: ");
      Serial.print(newState ? "LIGHT" : "DARK");
      Serial.print(" (sensor value: ");
      Serial.print(sensorValue);
      Serial.println(")");
      
      // Toggle animation mode when going from light to dark
      if (!newState) { // Light to dark transition
        animationMode = !animationMode;
        if (animationMode) {
          animationStartTime = millis();
          // Reset all multipliers to 1.0x (center position)
          for (int i = 0; i < 4; i++) {
            animationMultipliers[i] = 1.0;
            virtualEncoderPositions[i] = 0.0; // Reset virtual encoder positions to center
          }
          Serial.println("Animation mode ENABLED - encoders reset to 1.0x multipliers");
          Serial.println("Turn encoders to scale animation parameters in real-time!");
          
          // Update encoder LEDs immediately to show multiplier colors (all should be green for 100%)
          for (int i = 0; i < 4; i++) {
            // Set all to green (100% multiplier) for now - proper colors will update when encoders change
            pixels.setPixelColor(i, seesaw_NeoPixel::Color(0, 255, 0)); // Green = 100%
          }
          pixels.show();
          
          // Sync lastEncoderPositions to current hardware positions to start fresh
          for (int i = 0; i < 4; i++) {
            lastEncoderPositions[i] = encoders.getEncoderPosition(i);
            Serial.print("Synced encoder ");
            Serial.print(i);
            Serial.print(" to HW position: ");
            Serial.println(lastEncoderPositions[i]);
          }
        } else {
          Serial.println("Animation mode DISABLED - returning to manual encoder control");
        }
      }
    }
    
    // Log sensor value every 5 seconds for monitoring
    if (currentTime - lastLogTime > 5000) {
      Serial.print("Optical sensor: ");
      Serial.print(sensorValue);
      Serial.print(" (");
      Serial.print(lastState ? "LIGHT" : "DARK");
      Serial.print(", active particles: ");
      Serial.print(particleSystem.getActiveCount());
      
      // Add current encoder values and animation mode status
      Serial.print(", mode:");
      Serial.print(animationMode ? "ANIM" : "MANUAL");
      
      if (animationMode) {
        // In animation mode, show multiplier percentages
        Serial.print(", multipliers: [");
        Serial.print("Flow:");
        Serial.print((int)(animationMultipliers[0] * 100));
        Serial.print("% SpawnRate:");
        Serial.print((int)(animationMultipliers[1] * 100));
        Serial.print("% Chaos:");
        Serial.print((int)(animationMultipliers[2] * 100));
        Serial.print("% Brightness:");
        Serial.print((int)(animationMultipliers[3] * 100));
        Serial.println("%])");
      } else {
        // In manual mode, show actual parameter values
        Serial.print(", encoders: [");
        Serial.print("Flow:");
        Serial.print(particleSystem.getFlow(), 2);
        Serial.print(" SpawnRate:");
        Serial.print(particleSystem.getSpawnRate(), 2);
        Serial.print(" Chaos:");
        Serial.print(particleSystem.getChaos(), 2);
        Serial.print(" Brightness:");
        Serial.print(particleSystem.getBrightness(), 2);
        Serial.println("])");
      }
      lastLogTime = currentTime;
    }
    
    lastState = newState;
    lastReadTime = currentTime;
  }
  
  return lastState;
}

//------------------------------------------------
// ENCODER FUNCTIONS
//------------------------------------------------

// Color wheel function for smooth color transitions
uint32_t Wheel(byte WheelPos) {
  if (WheelPos < 85) {
    return seesaw_NeoPixel::Color(255 - WheelPos * 3, 0, WheelPos * 3);
  }
  if (WheelPos < 170) {
    WheelPos -= 85;
    return seesaw_NeoPixel::Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
  WheelPos -= 170;
  return seesaw_NeoPixel::Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}

// Red to Violet color mapping for encoder feedback
uint32_t getRedToVioletColor(float normalized) {
  float constrainedNorm = constrain(normalized, 0.0, 1.0);
  
  if (constrainedNorm <= 0.5) {
    // Red to Blue: interpolate from Red (255,0,0) to Blue (0,0,255)
    uint8_t red = (uint8_t)(255 * (1.0 - constrainedNorm * 2.0));
    uint8_t blue = (uint8_t)(255 * constrainedNorm * 2.0);
    return seesaw_NeoPixel::Color(red, 0, blue);
  } else {
    // Blue to Violet: interpolate from Blue (0,0,255) to Violet (128,0,255)
    float t = (constrainedNorm - 0.5) * 2.0;  // Map 0.5-1.0 to 0.0-1.0
    uint8_t red = (uint8_t)(128 * t);
    uint8_t blue = 255;
    return seesaw_NeoPixel::Color(red, 0, blue);
  }
}

// Map normalized parameter value (0.0-1.0) to color
// All encoders use Red (0) to Violet (1) scale
uint32_t getParameterColor(int encoderIndex, float normalized, float minVal, float maxVal) {
  return getRedToVioletColor(normalized);
}

// Update encoder parameters and colors
void updateEncoders() {
  static unsigned long lastEncoderUpdate = 0;
  unsigned long currentTime = millis();
  
  // Update encoders every 50ms to avoid overwhelming I2C
  if (currentTime - lastEncoderUpdate < 50) return;
  
  // Debug: confirm this function is being called
  static unsigned long lastFunctionCallLog = 0;
  if (currentTime - lastFunctionCallLog > 1000) {
    Serial.print("updateEncoders() called - mode: ");
    Serial.print(animationMode ? "ANIM" : "MANUAL");
    Serial.print(", time: ");
    Serial.println(currentTime);
    lastFunctionCallLog = currentTime;
  }
  
  // In animation mode, encoders control multipliers instead of direct values
  if (animationMode) {
    // Check for encoder changes to update multipliers
    bool anyMultiplierChanged = false;
    
    for (int e = 0; e < 4; e++) {
      int32_t newPosition = encoders.getEncoderPosition(e);
      
      // Debug: continuously log encoder positions for troubleshooting
      static unsigned long lastDebugTime = 0;
      if (currentTime - lastDebugTime > 500 && e == 0) { // Every 500ms for more frequent debugging
        Serial.print("Animation encoder debug - HW: [");
        for (int i = 0; i < 4; i++) {
          Serial.print(encoders.getEncoderPosition(i));
          if (i < 3) Serial.print(",");
        }
        Serial.print("], Last: [");
        for (int i = 0; i < 4; i++) {
          Serial.print(lastEncoderPositions[i]);
          if (i < 3) Serial.print(",");
        }
        Serial.print("], Virtual: [");
        for (int i = 0; i < 4; i++) {
          Serial.print(virtualEncoderPositions[i], 1);
          if (i < 3) Serial.print(",");
        }
        Serial.print("], Mult: [");
        for (int i = 0; i < 4; i++) {
          Serial.print((int)(animationMultipliers[i] * 100));
          Serial.print("%");
          if (i < 3) Serial.print(",");
        }
        Serial.println("]");
        lastDebugTime = currentTime;
      }
      
      if (newPosition != lastEncoderPositions[e]) {
        anyMultiplierChanged = true;
        Serial.print("DETECTED: Encoder ");
        Serial.print(e);
        Serial.print(" changed from ");
        Serial.print(lastEncoderPositions[e]);
        Serial.print(" to ");
        Serial.println(newPosition);
        
        // Calculate the delta
        int32_t delta = newPosition - lastEncoderPositions[e];
        lastEncoderPositions[e] = newPosition;
        
        // Apply delta to virtual position with clamping
        float newVirtualPosition = virtualEncoderPositions[e] + delta;
        newVirtualPosition = constrain(newVirtualPosition, (float)ENCODER_MIN, (float)ENCODER_MAX);
        virtualEncoderPositions[e] = newVirtualPosition;
        
        // Map encoder position to multiplier range (0.0 to 2.0, with 1.0 at center)
        float multiplier = 1.0 + (newVirtualPosition / 10.0); // -10→0.0x, 0→1.0x, +10→2.0x
        multiplier = constrain(multiplier, 0.0, 2.0);
        animationMultipliers[e] = multiplier;
        
        // Update encoder LED to show multiplier value
        float colorNorm = multiplier / 2.0; // Map 0.0-2.0 to 0.0-1.0 for color
        pixels.setPixelColor(e, getParameterColor(e, colorNorm, 0.0, 1.0));
        
        // More detailed logging for animation multipliers
        Serial.print("Animation Multiplier ");
        Serial.print(e);
        Serial.print(" (");
        switch(e) {
          case 0: Serial.print("Flow"); break;
          case 1: Serial.print("SpawnRate"); break;
          case 2: Serial.print("Chaos"); break;
          case 3: Serial.print("Brightness"); break;
        }
        Serial.print("): ");
        Serial.print(multiplier, 2);
        Serial.print("x (pos: ");
        Serial.print(newVirtualPosition, 1);
        Serial.print(", delta: ");
        Serial.print(delta);
        Serial.println(")");
      }
    }
    
    // Update all encoder LEDs if any multiplier changed
    if (anyMultiplierChanged) {
      pixels.show();
    }
    
    lastEncoderUpdate = currentTime;
    return;
  }
  
  bool anyChanged = false;
  
  for (int e = 0; e < 4; e++) {
    int32_t newPosition = encoders.getEncoderPosition(e);
    
    if (newPosition != lastEncoderPositions[e]) {
      // Calculate the delta (how much the encoder moved)
      int32_t delta = newPosition - lastEncoderPositions[e];
      lastEncoderPositions[e] = newPosition;
      
      // Calculate turn speed for precision scaling
      unsigned long deltaTime = currentTime - lastEncoderChangeTime[e];
      lastEncoderChangeTime[e] = currentTime;
      
      // Calculate speed-based precision scaling
      float precisionScale = 1.0;
      if (deltaTime > 0 && deltaTime < 1000) { // Valid time window
        float turnsPerSecond = (abs(delta) * 1000.0) / deltaTime;
        
        if (turnsPerSecond > 5.0) {
          // Fast turning: large jumps (3x normal)
          precisionScale = 3.0;
        } else if (turnsPerSecond < 1.0) {
          // Slow turning: very fine precision (0.01x normal) 
          precisionScale = 0.01;
        } else {
          // Medium turning: normal precision (1x)
          precisionScale = 1.0;
        }
      }
      
      // Apply scaled delta to virtual position
      float scaledDelta = delta * precisionScale;
      float newVirtualPosition = virtualEncoderPositions[e] + scaledDelta;
      newVirtualPosition = constrain(newVirtualPosition, (float)ENCODER_MIN, (float)ENCODER_MAX);
      
      // Store speed info for combined logging
      float turnsPerSecond = 0.0;
      if (deltaTime > 0 && deltaTime < 1000) {
        turnsPerSecond = (abs(delta) * 1000.0) / deltaTime;
      }
      
      // Only process if virtual position actually changed
      if (newVirtualPosition != virtualEncoderPositions[e]) {
        virtualEncoderPositions[e] = newVirtualPosition;
        anyChanged = true;
        
        // Use the virtual position for all calculations
        float constrainedPosition = newVirtualPosition;
        
        // Map encoder position to parameter range
        switch (e) {
        case 0: { // Flow Control (-1.0 to +1.0) - speed/direction only
          // Map encoder range (-10.0 to +10.0) to flow control (-1.0 to +1.0)
          float flowControl = constrainedPosition / 10.0;
          particleSystem.setFlow(flowControl);
          // Color based on linear position mapping (-1.0 to +1.0) -> (0.0 to 1.0)
          float colorNorm = (flowControl + 1.0) / 2.0;
          pixels.setPixelColor(e, getParameterColor(e, colorNorm, 0.0, 1.0));
          Serial.print("Encoder 0 (Flow): ");
          Serial.print(flowControl, 3);
          if (flowControl > 0.05) Serial.print(" → RIGHT");
          else if (flowControl < -0.05) Serial.print(" → LEFT"); 
          else Serial.print(" → STOPPED");
          Serial.print(" (pos: ");
          Serial.print(constrainedPosition, 2);
          Serial.print(", speed: ");
          Serial.print(turnsPerSecond, 1);
          Serial.print(" t/s, scale: ");
          Serial.print(precisionScale, 1);
          Serial.println("x)");
          break;
        }
        
        case 1: { // Spawn Rate (0.0 - 1.0)
          float normalized = (constrainedPosition - (float)ENCODER_MIN) / ((float)ENCODER_MAX - (float)ENCODER_MIN);
          particleSystem.setSpawnRate(normalized);
          pixels.setPixelColor(e, getParameterColor(e, normalized, 0.0, 1.0));
          Serial.print("Encoder 1 (Spawn Rate): ");
          Serial.print(normalized, 3);
          if (normalized < 0.1) Serial.print(" → RARE");
          else if (normalized > 0.8) Serial.print(" → FREQUENT");
          else Serial.print(" → MEDIUM");
          Serial.print(" (pos: ");
          Serial.print(constrainedPosition, 2);
          Serial.print(", speed: ");
          Serial.print(turnsPerSecond, 1);
          Serial.print(" t/s, scale: ");
          Serial.print(precisionScale, 1);
          Serial.println("x)");
          break;
        }
        
        case 2: { // Chaos Level (0.0 - 1.0)
          float normalized = (constrainedPosition - (float)ENCODER_MIN) / ((float)ENCODER_MAX - (float)ENCODER_MIN);
          particleSystem.setChaos(normalized);
          pixels.setPixelColor(e, getParameterColor(e, normalized, 0.0, 1.0));
          Serial.print("Encoder 2 (Chaos): ");
          Serial.print(normalized, 3);
          if (normalized < 0.1) Serial.print(" → ORDERED");
          else if (normalized > 0.8) Serial.print(" → CHAOTIC");
          else Serial.print(" → MIXED");
          Serial.print(" (pos: ");
          Serial.print(constrainedPosition, 2);
          Serial.print(", speed: ");
          Serial.print(turnsPerSecond, 1);
          Serial.print(" t/s, scale: ");
          Serial.print(precisionScale, 1);
          Serial.println("x)");
          break;
        }
        
        case 3: { // Brightness (0.0 - 1.0 normalized)
          float normalized = (constrainedPosition - (float)ENCODER_MIN) / ((float)ENCODER_MAX - (float)ENCODER_MIN);
          particleSystem.setBrightness(normalized);
          pixels.setPixelColor(e, getParameterColor(e, normalized, 0.0, 1.0));
          Serial.print("Encoder 3 (Brightness): ");
          Serial.print(normalized, 3);
          if (normalized < 0.2) Serial.print(" → DIM");
          else if (normalized < 0.8) Serial.print(" → MEDIUM");
          else Serial.print(" → BRIGHT");
          Serial.print(" (pos: ");
          Serial.print(constrainedPosition, 2);
          Serial.print(", speed: ");
          Serial.print(turnsPerSecond, 1);
          Serial.print(" t/s, scale: ");
          Serial.print(precisionScale, 1);
          Serial.println("x)");
          break;
        }
      }
    }
    }
  }
  
  if (anyChanged) {
    pixels.show();
  }
  
  lastEncoderUpdate = currentTime;
}

//------------------------------------------------
// ANIMATION FUNCTIONS  
//------------------------------------------------

// Calculate animated parameter values using cosine waves
void updateAnimatedParameters() {
  if (!animationMode) return;
  
  unsigned long currentTime = millis() - animationStartTime;
  
  // Different animation frequencies for each parameter:
  // Flow: 20 second cycle, Spawn Rate: 12 second cycle, 
  // Chaos: 30 second cycle, Brightness: 8 second cycle
  
  // Flow Control (-1.0 to +1.0) - 20 second cycle
  uint16_t flowTime = (currentTime * 255) / 20000;
  uint8_t flowCosine = fastCosineCalc(flowTime);
  float baseFlow = (flowCosine - 127.5f) / 127.5f; // Map 0-255 to -1.0 to +1.0
  float finalFlow = baseFlow * animationMultipliers[0]; // Apply multiplier
  finalFlow = constrain(finalFlow, -1.0f, 1.0f); // Keep within valid range
  particleSystem.setFlow(finalFlow);
  
  // Spawn Rate (0.0 to 1.0) - 12 second cycle  
  uint16_t spawnTime = (currentTime * 255) / 12000;
  uint8_t spawnCosine = fastCosineCalc(spawnTime);
  float baseSpawnRate = spawnCosine / 255.0f; // Map 0-255 to 0.0 to 1.0
  float finalSpawnRate = baseSpawnRate * animationMultipliers[1]; // Apply multiplier
  finalSpawnRate = constrain(finalSpawnRate, 0.0f, 1.0f); // Keep within valid range
  particleSystem.setSpawnRate(finalSpawnRate);
  
  // Chaos (0.0 to 1.0) - 30 second cycle (longest)
  uint16_t chaosTime = (currentTime * 255) / 30000;
  uint8_t chaosCosine = fastCosineCalc(chaosTime);
  float baseChaos = chaosCosine / 255.0f; // Map 0-255 to 0.0 to 1.0
  float finalChaos = baseChaos * animationMultipliers[2]; // Apply multiplier
  finalChaos = constrain(finalChaos, 0.0f, 1.0f); // Keep within valid range
  particleSystem.setChaos(finalChaos);
  
  // Brightness (0.0 to 1.0) - 8 second cycle (fastest)
  uint16_t brightnessTime = (currentTime * 255) / 8000;
  uint8_t brightnessCosine = fastCosineCalc(brightnessTime);
  float baseBrightness = brightnessCosine / 255.0f; // Map 0-255 to 0.0 to 1.0
  float finalBrightness = baseBrightness * animationMultipliers[3]; // Apply multiplier
  finalBrightness = constrain(finalBrightness, 0.0f, 1.0f); // Keep within valid range
  particleSystem.setBrightness(finalBrightness);
  
  // Don't update encoder LEDs here - let encoder multiplier changes handle that
  // The encoder LEDs should show multiplier values, not final parameter values
}

//------------------------------------------------
// SETUP
//------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Wire.begin();

  // Initialize LED strips
  leds.begin();
  leds.show();

  // Initialize particle system
  particleSystem.initialize();
  
  // Initialize optical sensor pin
  pinMode(OPTICAL_SENSOR_PIN, INPUT);

  // Initialize encoders and NeoPixels
  if (!encoders.begin(SEESAW_ADDR) || !pixels.begin(SEESAW_ADDR)) {  
    Serial.println("Couldn't find encoder board");
  } else {
    uint32_t version = ((encoders.getVersion() >> 16) & 0xFFFF);
    if (version != 5752) {
      Serial.print("Wrong encoder firmware loaded? ");
      Serial.println(version);
    } else {
      Serial.println("Found Product 5752 - Quad Encoder");
      
      // Get starting encoder positions and enable interrupts
      unsigned long initTime = millis();
      // Set virtual encoder positions to match ParticleSystem defaults
      virtualEncoderPositions[0] = 8.0;   // Flow: 0.8 → pos 8.0
      virtualEncoderPositions[1] = -4.0;  // SpawnRate: 0.3 → pos -4.0  
      virtualEncoderPositions[2] = -10.0; // Chaos: 0.0 → pos -10.0
      virtualEncoderPositions[3] = -7.0;  // Brightness: 0.15 → pos -7.0
      
      for (int e = 0; e < 4; e++) {
        encoderPositions[e] = encoders.getEncoderPosition(e);
        lastEncoderPositions[e] = encoderPositions[e];
        lastEncoderChangeTime[e] = initTime;
        encoders.enableEncoderInterrupt(e);
        Serial.print("Encoder ");
        Serial.print(e);
        Serial.print(" starting hardware position: ");
        Serial.print(encoderPositions[e]);
        Serial.print(", virtual position: ");
        Serial.println(virtualEncoderPositions[e]);
      }
      
      // Initialize NeoPixel colors based on ParticleSystem's current parameter values
      pixels.setBrightness(128);
      
      // Get current parameter values from particle system
      float currentFlow = particleSystem.getFlow();
      float currentSpawnRate = particleSystem.getSpawnRate();
      float currentChaos = particleSystem.getChaos();
      float currentBrightness = particleSystem.getBrightness();
      
      Serial.print("ParticleSystem defaults - Flow: ");
      Serial.print(currentFlow, 3);
      Serial.print(", SpawnRate: ");
      Serial.print(currentSpawnRate, 3);
      Serial.print(", Chaos: ");
      Serial.print(currentChaos, 3);
      Serial.print(", Brightness: ");
      Serial.println(currentBrightness, 3);
      
      for (int e = 0; e < 4; e++) {
        float colorNorm;
        
        // Calculate colors based on current ParticleSystem parameter values
        switch (e) {
          case 0: { // Flow Control (-1.0 to +1.0) -> (0.0 to 1.0) for color
            colorNorm = (currentFlow + 1.0) / 2.0;
            break;
          }
          case 1: { // Spawn Rate (0.0 to 1.0)
            colorNorm = currentSpawnRate;
            break;
          }
          case 2: { // Chaos Level (0.0 to 1.0)
            colorNorm = currentChaos;
            break;
          }
          case 3: { // Brightness (0.0 to 1.0)
            colorNorm = currentBrightness;
            break;
          }
        }
        
        uint32_t color = getParameterColor(e, colorNorm, 0.0, 1.0);
        pixels.setPixelColor(e, color);
        Serial.print("Encoder ");
        Serial.print(e);
        Serial.print(" colorNorm: ");
        Serial.print(colorNorm, 3);
        Serial.print(" color: 0x");
        Serial.println(color, HEX);
      }
      pixels.show();
    }
  }
  
  delay(1000);
  Serial.println("LED Gates - Ready with Encoder Control");
}

//------------------------------------------------
// LOOP
//------------------------------------------------
void loop() {
  static unsigned long lastFrameTime = 0;
  const unsigned long FRAME_INTERVAL = 16; // ~60 FPS (16ms between frames)
  unsigned long currentTime = millis();
  
  // Particle system update and rendering
  if (currentTime - lastFrameTime >= FRAME_INTERVAL) {
    particleSystem.update();
    particleSystem.render(leds);
    lastFrameTime = currentTime;
  }
  
  // Read optical sensor and log values (also handles animation toggle)
  isLightCondition();

  // Update parameters - either animated or manual encoder control
  if (animationMode) {
    updateAnimatedParameters();
    updateEncoders(); // Also check encoders for multiplier changes in animation mode
  } else {
    // Handle encoder input for parameter adjustments
    updateEncoders();
  }
  
  // Optionally yield to other processes or do other non-time-critical work here
}
