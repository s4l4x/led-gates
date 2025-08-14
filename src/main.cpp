/*  OctoWS2811 BasicTest.ino - Basic RGB LED Test
    http://www.pjrc.com/teensy/td_libs_OctoWS2811.html
    Copyright (c) 2013 Paul Stoffregen, PJRC.COM, LLC

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
    THE SOFTWARE.

  Required Connections
  --------------------
    pin 2:  LED Strip #1    OctoWS2811 drives 8 LED Strips.
    pin 14: LED strip #2    All 8 are the same length.
    pin 7:  LED strip #3
    pin 8:  LED strip #4    A 100 ohm resistor should used
    pin 6:  LED strip #5    between each Teensy pin and the
    pin 20: LED strip #6    wire to the LED strip, to minimize
    pin 21: LED strip #7    high frequency ringining & noise.
    pin 5:  LED strip #8
    pin 15 & 16 - Connect together, but do not use
    pin 4 - Do not use
    pin 3 - Do not use as PWM.  Normal use is ok.

  This test is useful for checking if your LED strips work, and which
  color config (WS2811_RGB, WS2811_GRB, etc) they require.
*/

#include <OctoWS2811.h>
#include "math_utils.h"

const int ledsPerStrip = 100;
const int NUM_STRIPS = 8;

// Particle Comet Configuration  
const int MAX_COMETS = 3;               // Maximum concurrent comets
const float COMET_SPEED_SECONDS = 0.3;  // Time for comet to cross one strip
const float TAIL_LENGTH = 10.5;         // Length of trailing tail in strips
const float TWINKLE_INTENSITY = 5.0;    // Random brightness variation (0-5)
const float COMET_SPAWN_RATE = 0.05;     // Average comets per second
const float SPAWN_BIAS = 0.8;           // Bias towards more frequent (0.1) or less frequent (0.9) spawning
const bool BIDIRECTIONAL = true;        // Allow comets from both ends

struct CometParticle {
  int step;                 // Current step position (like the original step)
  bool reverse;             // Direction of movement
  unsigned long lastStepTime; // When last step occurred
  unsigned long birthTime;  // When particle was created
  bool active;              // Whether particle is alive
};

CometParticle comets[MAX_COMETS];

DMAMEM int displayMemory[ledsPerStrip*6];
int drawingMemory[ledsPerStrip*6];

const int config = WS2811_GRB | WS2811_800kHz;

OctoWS2811 leds(ledsPerStrip, displayMemory, drawingMemory, config);

void colorWipe(int color, int wait)
{
  for (int i=0; i < leds.numPixels(); i++) {
    leds.setPixel(i, color);
    leds.show();
    delayMicroseconds(wait);
  }
}

int getPlasmaColor(int position, int time, int brightness) {
  // Create plasma effect using multiple time-based cosine waves
  uint16_t t = fastCosineCalc((21 * time) / 100);
  uint16_t t2 = fastCosineCalc((17 * time) / 100);
  uint16_t t3 = fastCosineCalc((19 * time) / 100);
  
  // Calculate plasma RGB values based on position and time
  uint8_t r = fastCosineCalc(((position << 2) + (t >> 1) + fastCosineCalc((t2 + (position << 2)))));
  uint8_t g = fastCosineCalc(((position << 2) + t + fastCosineCalc(((t3 >> 2) + (position << 2)))));
  uint8_t b = fastCosineCalc(((position << 2) + t2 + fastCosineCalc((t + position + (g >> 2)))));
  
  // Apply brightness scaling
  r = (r * brightness) >> 8;
  g = (g * brightness) >> 8;
  b = (b * brightness) >> 8;
  
  // Apply gamma correction
  r = pgm_read_byte_near(exp_gamma + r);
  g = pgm_read_byte_near(exp_gamma + g);
  b = pgm_read_byte_near(exp_gamma + b);
  
  return (r << 16) | (g << 8) | b;
}

void initializeParticles() {
  for (int i = 0; i < MAX_COMETS; i++) {
    comets[i].active = false;
  }
}

void spawnComet() {
  // Find an inactive comet slot
  for (int i = 0; i < MAX_COMETS; i++) {
    if (!comets[i].active) {
      comets[i].active = true;
      comets[i].birthTime = millis();
      comets[i].lastStepTime = millis();
      
      // Spawn position and direction
      if (BIDIRECTIONAL && random(2)) {
        // Spawn from right, move left
        comets[i].step = 0;
        comets[i].reverse = true;
      } else {
        // Spawn from left, move right  
        comets[i].step = 0;
        comets[i].reverse = false;
      }
      break;
    }
  }
}

void updateParticles() {
  static unsigned long lastSpawnCheck = 0;
  unsigned long currentTime = millis();
  
  // Check if we should spawn a new comet
  if (currentTime - lastSpawnCheck > 100) { // Check every 100ms
    float timeSinceSpawn = (currentTime - lastSpawnCheck) / 1000.0;
    float spawnProbability = COMET_SPAWN_RATE * timeSinceSpawn;
    
    // Apply bias to spawn probability
    float randomValue = random(0, 1000) / 1000.0;
    float biasedValue = bias(randomValue, SPAWN_BIAS);
    
    if (biasedValue < spawnProbability) {
      spawnComet();
      lastSpawnCheck = currentTime;
    }
  }
  
  // Update all active comets
  int stepTime = (int)(abs(COMET_SPEED_SECONDS) * 1000000 / NUM_STRIPS);
  
  for (int i = 0; i < MAX_COMETS; i++) {
    if (comets[i].active) {
      // Check if it's time for next step
      if (currentTime - comets[i].lastStepTime >= stepTime / 1000) {
        comets[i].step++;
        comets[i].lastStepTime = currentTime;
        
        // Check if comet is finished
        int tailLengthInt = (int)(TAIL_LENGTH + 0.5);
        if (comets[i].step >= NUM_STRIPS + tailLengthInt) {
          comets[i].active = false;
        }
      }
    }
  }
}

void renderParticles() {
  // Clear all LEDs
  for (int i = 0; i < NUM_STRIPS * ledsPerStrip; i++) {
    leds.setPixel(i, 0x000000);
  }
  
  unsigned long currentTime = millis();
  int tailLengthInt = (int)(TAIL_LENGTH + 0.5);
  
  // Render all active comets
  for (int c = 0; c < MAX_COMETS; c++) {
    if (!comets[c].active) continue;
    
    CometParticle &comet = comets[c];
    
    // Render comet using the original logic
    for (int trail = 0; trail < tailLengthInt; trail++) {
      int strip;
      if (comet.reverse) {
        strip = (NUM_STRIPS - 1) - comet.step + trail;
      } else {
        strip = comet.step - trail;
      }
      
      if (strip >= 0 && strip < NUM_STRIPS) {
        float trailPos = (float)trail;
        int baseBrightness = (int)(255.0 * (1.0 - (trailPos / TAIL_LENGTH)));
        
        for (int led = 0; led < ledsPerStrip; led++) {
          int pixelIndex = strip * ledsPerStrip + led;
          
          uint32_t color;
          if (trail == 0) {
            color = 0xFFFFFF; // Bright white head
          } else {
            int twinkleRange = (int)(TWINKLE_INTENSITY * 30.0);
            int twinkle = random(256 - twinkleRange, 256);
            int brightness = (baseBrightness * twinkle) / 256;
            color = getPlasmaColor(trail + led + strip, currentTime, brightness);
          }
          
          // Additive blending for overlapping comets
          uint32_t existingColor = leds.getPixel(pixelIndex);
          if (existingColor != 0) {
            uint8_t r1 = (existingColor >> 16) & 0xFF;
            uint8_t g1 = (existingColor >> 8) & 0xFF;
            uint8_t b1 = existingColor & 0xFF;
            
            uint8_t r2 = (color >> 16) & 0xFF;
            uint8_t g2 = (color >> 8) & 0xFF;
            uint8_t b2 = color & 0xFF;
            
            r1 = min(255, r1 + r2);
            g1 = min(255, g1 + g2);
            b1 = min(255, b1 + b2);
            
            color = (r1 << 16) | (g1 << 8) | b1;
          }
          
          leds.setPixel(pixelIndex, color);
        }
      }
    }
  }
  
  leds.show();
}

void setup() {
  leds.begin();
  leds.show();
  initializeParticles();
}

#define RED    0xFF0000
#define GREEN  0x00FF00
#define BLUE   0x0000FF
#define YELLOW 0xFFFF00
#define PINK   0xFF1088
#define ORANGE 0xE05800
#define WHITE  0xFFFFFF

// Less intense...
/*
#define RED    0x160000
#define GREEN  0x001600
#define BLUE   0x000016
#define YELLOW 0x101400
#define PINK   0x120009
#define ORANGE 0x100400
#define WHITE  0x101010
*/

void loop() {
  updateParticles();
  renderParticles();
  
  delay(16); // ~60 FPS for smooth rendering
}
