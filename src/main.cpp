#include <Arduino.h>
#include <OctoWS2811.h>

#define LEDS_PER_STRAND 50
#define NUM_STRANDS 8

DMAMEM int displayMemory[LEDS_PER_STRAND * NUM_STRANDS * 3 / 4];
int drawingMemory[LEDS_PER_STRAND * NUM_STRANDS * 3 / 4];

const int config = WS2811_GRB | WS2811_800kHz;
OctoWS2811 leds(LEDS_PER_STRAND, displayMemory, drawingMemory, config);

int pixelPosition[NUM_STRANDS] = {0};
const int colors[NUM_STRANDS] = {
  0xFF0000,  // Red
  0x00FF00,  // Green
  0x0000FF,  // Blue
  0xFF00FF,  // Magenta
  0xFFFF00,  // Yellow
  0x00FFFF,  // Cyan
  0xFFFFFF,  // White
  0xFF8000   // Orange
};

void setup() {
  leds.begin();
  leds.show();
  
  for (int i = 0; i < NUM_STRANDS; i++) {
    pixelPosition[i] = i * (LEDS_PER_STRAND / NUM_STRANDS);
  }
}

void loop() {
  for (int strand = 0; strand < NUM_STRANDS; strand++) {
    for (int pixel = 0; pixel < LEDS_PER_STRAND; pixel++) {
      leds.setPixel(strand * LEDS_PER_STRAND + pixel, 0);
    }
    
    leds.setPixel(strand * LEDS_PER_STRAND + pixelPosition[strand], colors[strand]);
    
    pixelPosition[strand]++;
    if (pixelPosition[strand] >= LEDS_PER_STRAND) {
      pixelPosition[strand] = 0;
    }
  }
  
  leds.show();
  delay(50);
}