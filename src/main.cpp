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
const int OPTICAL_SENSOR_PIN = A10;     // Pin 0 - Voltage divider midpoint (OctoWS2811 board)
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
  unsigned long currentTime = millis();
  
  // Read sensor every 100ms to avoid noise
  if (currentTime - lastReadTime > 100) {
    int sensorValue = readOpticalSensor();
    
    // Use hysteresis to prevent flickering between states
    if (!lastState && sensorValue > LIGHT_THRESHOLD) {
      lastState = true;  // Dark to Light
    } else if (lastState && sensorValue < DARK_THRESHOLD) {
      lastState = false; // Light to Dark
    }
    
    lastReadTime = currentTime;
  }
  
  return lastState;
}


void setup() {
  leds.begin();
  leds.show();
  particleSystem.initialize();
  
  // Initialize optical sensor pin
  pinMode(OPTICAL_SENSOR_PIN, INPUT);
}

void loop() {
  static unsigned long lastFrameTime = 0;
  const unsigned long FRAME_INTERVAL = 16; // ~60 FPS (16ms between frames)
  
  unsigned long currentTime = millis();
  
  if (currentTime - lastFrameTime >= FRAME_INTERVAL) {
    particleSystem.update();
    particleSystem.render(leds);
    lastFrameTime = currentTime;
  }
  
  // Optionally yield to other processes or do other non-time-critical work here
}
