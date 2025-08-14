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

// Rainbow Comet Configuration
const float COMET_SPEED_SECONDS = -0.3;  // Time for comet to cross one strip (negative = reverse direction)
const float TAIL_LENGTH = 10.5;          // Length of trailing tail
const float TWINKLE_INTENSITY = 5.0;    // Random brightness variation (0-5)
const bool LOOP_COMET = true;           // Whether comet should loop continuously
const float RANDOM_DELAY_MAX = 3.0;    // Max random delay between comets in seconds (0 = no randomization)
const float RANDOM_DELAY_BIAS = 0.1;   // Bias towards shorter (0.1) or longer (0.9) delays (0.5 = no bias)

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

void rainbowComet() {
  static bool inDelay = false;
  static unsigned long delayEndTime = 0;
  static bool cometActive = false;
  
  int wait = (int)(abs(COMET_SPEED_SECONDS) * 1000000 / NUM_STRIPS);
  bool reverse = COMET_SPEED_SECONDS < 0;
  unsigned long currentTime = millis();
  
  // Handle random delay logic
  if (RANDOM_DELAY_MAX > 0.0) {
    // If we're in delay, just show black and wait
    if (inDelay) {
      if (currentTime < delayEndTime) {
        // Clear all LEDs during delay
        for (int i = 0; i < NUM_STRIPS * ledsPerStrip; i++) {
          leds.setPixel(i, 0x000000);
        }
        leds.show();
        delay(50);
        return;
      } else {
        // Delay finished, start comet
        inDelay = false;
        cometActive = true;
      }
    }
    
    // If no comet active and not in delay, start a new random delay
    if (!cometActive && !inDelay) {
      // Generate biased random delay
      float randomValue = random(0, 1000) / 1000.0; // 0.0 to 1.0
      float biasedValue = bias(randomValue, RANDOM_DELAY_BIAS);
      float randomDelay = biasedValue * RANDOM_DELAY_MAX;
      delayEndTime = currentTime + (unsigned long)(randomDelay * 1000);
      inDelay = true;
      return;
    }
  } else {
    // No randomization, always active
    cometActive = true;
  }
  
  if (cometActive) {
    int tailLengthInt = (int)(TAIL_LENGTH + 0.5); // Round to nearest int for loop bounds
    for (int step = 0; step < NUM_STRIPS + tailLengthInt; step++) {
      unsigned long currentTime = millis();
      leds.show();
      
      for (int trail = 0; trail < tailLengthInt; trail++) {
        int strip;
        if (reverse) {
          strip = (NUM_STRIPS - 1) - step + trail;
        } else {
          strip = step - trail;
        }
        
        if (strip >= 0 && strip < NUM_STRIPS) {
          float trailPos = (float)trail;
          int baseBrightness = (int)(255.0 * (1.0 - (trailPos / TAIL_LENGTH)));
          
          for (int led = 0; led < ledsPerStrip; led++) {
            int pixelIndex = strip * ledsPerStrip + led;
            
            if (trail == 0) {
              leds.setPixel(pixelIndex, 0xFFFFFF);
            } else {
              int twinkleRange = (int)(TWINKLE_INTENSITY * 30.0);
              int twinkle = random(256 - twinkleRange, 256);
              int brightness = (baseBrightness * twinkle) / 256;
              int plasmaColor = getPlasmaColor(trail + led + strip, currentTime, brightness);
              leds.setPixel(pixelIndex, plasmaColor);
            }
          }
        }
        
        int clearStrip;
        if (reverse) {
          clearStrip = (NUM_STRIPS - 1) - step + tailLengthInt;
        } else {
          clearStrip = step - tailLengthInt;
        }
        
        if (clearStrip >= 0 && clearStrip < NUM_STRIPS) {
          for (int led = 0; led < ledsPerStrip; led++) {
            int pixelIndex = clearStrip * ledsPerStrip + led;
            leds.setPixel(pixelIndex, 0x000000);
          }
        }
      }
      
      delayMicroseconds(wait);
    }
    
    // Comet finished, set up for next cycle
    if (RANDOM_DELAY_MAX > 0.0) {
      cometActive = false; // This will trigger a new random delay
    }
  }
}

void setup() {
  leds.begin();
  leds.show();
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
  rainbowComet();
}
