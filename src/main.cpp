/*  LED Gates - Particle Comet Effect
  This code creates a particle comet effect using OctoWS2811 library for Teensy boards.
  It simulates multiple comets moving across LED strips with trailing effects and random twinkling.
*/

#include <OctoWS2811.h>
#include "math_utils.h"
#include "particle_system.h"

const int ledsPerStrip = 100;
const int NUM_STRIPS = 8;

// Optical Sensor Configuration
const int OPTICAL_SENSOR_PIN = 17;     // Pin 17 A3 - Voltage divider midpoint (OctoWS2811 board)
const int LIGHT_THRESHOLD = 512;        // Threshold for light/dark detection (0-1023)
const int DARK_THRESHOLD = 256;         // Hysteresis threshold to prevent flickering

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
    
    // Log state changes
    if (newState != lastState) {
      Serial.print("Light condition changed: ");
      Serial.print(newState ? "LIGHT" : "DARK");
      Serial.print(" (sensor value: ");
      Serial.print(sensorValue);
      Serial.println(")");
    }
    
    // Log sensor value every 5 seconds for monitoring
    if (currentTime - lastLogTime > 5000) {
      Serial.print("Optical sensor: ");
      Serial.print(sensorValue);
      Serial.print(" (");
      Serial.print(lastState ? "LIGHT" : "DARK");
      Serial.print(", active particles: ");
      Serial.print(particleSystem.getActiveCount());
      Serial.println(")");
      lastLogTime = currentTime;
    }
    
    lastState = newState;
    lastReadTime = currentTime;
  }
  
  return lastState;
}

//------------------------------------------------
// SETUP
//------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  leds.begin();
  leds.show();
  particleSystem.initialize();
  
  // Initialize optical sensor pin
  pinMode(OPTICAL_SENSOR_PIN, INPUT);
  
  Serial.println("LED Gates - Particle Effect with Optical Sensor");
  Serial.println("Optical sensor on pin A10 (D0)");
  delay(1000);
}

//------------------------------------------------
// LOOP
//------------------------------------------------
void loop() {
  static unsigned long lastFrameTime = 0;
  const unsigned long FRAME_INTERVAL = 16; // ~60 FPS (16ms between frames)
  
  unsigned long currentTime = millis();
  
  if (currentTime - lastFrameTime >= FRAME_INTERVAL) {
    particleSystem.update();
    particleSystem.render(leds);
    lastFrameTime = currentTime;
  }
  
  // Read optical sensor and log values (currently for monitoring only)
  isLightCondition();
  
  // Optionally yield to other processes or do other non-time-critical work here
}
