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

const int ledsPerStrip = 100;
const int NUM_STRIPS = 8;

// Rainbow Comet Configuration
const float COMET_SPEED_SECONDS = -0.3;  // Time for comet to cross one strip (negative = reverse direction)
const float TAIL_LENGTH = 10.5;          // Length of trailing tail
const float TWINKLE_INTENSITY = 5.0;    // Random brightness variation (0-5)
const bool LOOP_COMET = true;           // Whether comet should loop continuously

DMAMEM int displayMemory[ledsPerStrip*6];
int drawingMemory[ledsPerStrip*6];

const int config = WS2811_GRB | WS2811_800kHz;

OctoWS2811 leds(ledsPerStrip, displayMemory, drawingMemory, config);

uint8_t const cos_wave[256] PROGMEM =  
{0,0,0,0,1,1,1,2,2,3,4,5,6,6,8,9,10,11,12,14,15,17,18,20,22,23,25,27,29,31,33,35,38,40,42,
45,47,49,52,54,57,60,62,65,68,71,73,76,79,82,85,88,91,94,97,100,103,106,109,113,116,119,
122,125,128,131,135,138,141,144,147,150,153,156,159,162,165,168,171,174,177,180,183,186,
189,191,194,197,199,202,204,207,209,212,214,216,218,221,223,225,227,229,231,232,234,236,
238,239,241,242,243,245,246,247,248,249,250,251,252,252,253,253,254,254,255,255,255,255,
255,255,255,255,254,254,253,253,252,252,251,250,249,248,247,246,245,243,242,241,239,238,
236,234,232,231,229,227,225,223,221,218,216,214,212,209,207,204,202,199,197,194,191,189,
186,183,180,177,174,171,168,165,162,159,156,153,150,147,144,141,138,135,131,128,125,122,
119,116,113,109,106,103,100,97,94,91,88,85,82,79,76,73,71,68,65,62,60,57,54,52,49,47,45,
42,40,38,35,33,31,29,27,25,23,22,20,18,17,15,14,12,11,10,9,8,6,6,5,4,3,2,2,1,1,1,0,0,0,0
};

uint8_t const exp_gamma[256] PROGMEM =
{0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,3,3,3,3,3,
4,4,4,4,4,5,5,5,5,5,6,6,6,7,7,7,7,8,8,8,9,9,9,10,10,10,11,11,12,12,12,13,13,14,14,14,15,15,
16,16,17,17,18,18,19,19,20,20,21,21,22,23,23,24,24,25,26,26,27,28,28,29,30,30,31,32,32,33,
34,35,35,36,37,38,39,39,40,41,42,43,44,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,
61,62,63,64,65,66,67,68,70,71,72,73,74,75,77,78,79,80,82,83,84,85,87,89,91,92,93,95,96,98,
99,100,101,102,105,106,108,109,111,112,114,115,117,118,120,121,123,125,126,128,130,131,133,
135,136,138,140,142,143,145,147,149,151,152,154,156,158,160,162,164,165,167,169,171,173,175,
177,179,181,183,185,187,190,192,194,196,198,200,202,204,207,209,211,213,216,218,220,222,225,
227,229,232,234,236,239,241,244,246,249,251,253,254,255
};

void colorWipe(int color, int wait)
{
  for (int i=0; i < leds.numPixels(); i++) {
    leds.setPixel(i, color);
    leds.show();
    delayMicroseconds(wait);
  }
}

inline uint8_t fastCosineCalc(uint16_t preWrapVal) {
  uint8_t wrapVal = (preWrapVal % 255);
  if (wrapVal < 0) wrapVal = 255 + wrapVal;
  return (pgm_read_byte_near(cos_wave + wrapVal));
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
  int wait = (int)(abs(COMET_SPEED_SECONDS) * 1000000 / NUM_STRIPS);
  bool reverse = COMET_SPEED_SECONDS < 0;
  
  do {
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
  } while (LOOP_COMET);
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
