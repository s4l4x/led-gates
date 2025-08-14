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

const int ledsPerStrip = 120;
const int NUM_STRIPS = 8;

// Rainbow Comet Configuration
const float COMET_SPEED_SECONDS = -0.3;  // Time for comet to cross one strip (negative = reverse direction)
const int TAIL_LENGTH = 10;              // Length of trailing tail
const int TWINKLE_INTENSITY = 3;        // Random brightness variation (0-5)
const bool LOOP_COMET = true;           // Whether comet should loop continuously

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


int getRainbowColor(int position, int brightness) {
  int colors[] = {0xFF0000, 0xFF4000, 0xFF8000, 0xFFFF00, 0x00FF00, 0x0080FF, 0x0000FF, 0x8000FF};
  int colorIndex = position % 8;
  int color = colors[colorIndex];
  
  int r = ((color >> 16) & 0xFF) * brightness / 255;
  int g = ((color >> 8) & 0xFF) * brightness / 255;
  int b = (color & 0xFF) * brightness / 255;
  
  return (r << 16) | (g << 8) | b;
}

void rainbowComet() {
  int wait = (int)(abs(COMET_SPEED_SECONDS) * 1000000 / NUM_STRIPS);
  bool reverse = COMET_SPEED_SECONDS < 0;
  
  do {
    for (int step = 0; step < NUM_STRIPS + TAIL_LENGTH; step++) {
      leds.show();
      
      for (int trail = 0; trail < TAIL_LENGTH; trail++) {
        int strip;
        if (reverse) {
          strip = (NUM_STRIPS - 1) - step + trail;
        } else {
          strip = step - trail;
        }
        
        if (strip >= 0 && strip < NUM_STRIPS) {
          int baseBrightness = 255 - (trail * 255 / TAIL_LENGTH);
          
          for (int led = 0; led < ledsPerStrip; led++) {
            int pixelIndex = strip * ledsPerStrip + led;
            
            if (trail == 0) {
              leds.setPixel(pixelIndex, 0xFFFFFF);
            } else {
              int twinkle = random(256 - TWINKLE_INTENSITY * 30, 256);
              int brightness = (baseBrightness * twinkle) / 256;
              int rainbowColor = getRainbowColor(trail + led, brightness);
              leds.setPixel(pixelIndex, rainbowColor);
            }
          }
        }
        
        int clearStrip;
        if (reverse) {
          clearStrip = (NUM_STRIPS - 1) - step + TAIL_LENGTH;
        } else {
          clearStrip = step - TAIL_LENGTH;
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
