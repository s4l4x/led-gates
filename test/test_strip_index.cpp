#include <OctoWS2811.h>

const int ledsPerStrip = 100;

DMAMEM int displayMemory[ledsPerStrip*6];
int drawingMemory[ledsPerStrip*6];
const int config = WS2811_GRB | WS2811_800kHz;

OctoWS2811 leds(ledsPerStrip, displayMemory, drawingMemory, config);

// Helper function for HSL to RGB conversion
unsigned int h2rgb(unsigned int v1, unsigned int v2, unsigned int hue)
{
	if (hue < 60) return v1 * 60 + (v2 - v1) * hue;
	if (hue < 180) return v2 * 60;
	if (hue < 240) return v1 * 60 + (v2 - v1) * (240 - hue);
	return v1 * 60;
}

// Convert HSL (Hue, Saturation, Lightness) to RGB (Red, Green, Blue)
//
//   hue:        0 to 359 - position on the color wheel, 0=red, 60=orange,
//                            120=yellow, 180=green, 240=blue, 300=violet
//
//   saturation: 0 to 100 - how bright or dull the color, 100=full, 0=gray
//
//   lightness:  0 to 100 - how light the color is, 100=white, 50=color, 0=black
//
int makeColor(unsigned int hue, unsigned int saturation, unsigned int lightness)
{
	unsigned int red, green, blue;
	unsigned int var1, var2;

	if (hue > 359) hue = hue % 360;
	if (saturation > 100) saturation = 100;
	if (lightness > 100) lightness = 100;

	// algorithm from: http://www.easyrgb.com/index.php?X=MATH&H=19#text19
	if (saturation == 0) {
		red = green = blue = lightness * 255 / 100;
	} else {
		if (lightness < 50) {
			var2 = lightness * (100 + saturation);
		} else {
			var2 = ((lightness + saturation) * 100) - (saturation * lightness);
		}
		var1 = lightness * 200 - var2;
		red = h2rgb(var1, var2, (hue < 240) ? hue + 120 : hue - 240) * 255 / 600000;
		green = h2rgb(var1, var2, hue) * 255 / 600000;
		blue = h2rgb(var1, var2, (hue >= 120) ? hue - 120 : hue + 240) * 255 / 600000;
	}
	return (red << 16) | (green << 8) | blue;
}

void setup() {
  Serial.begin(115200);
  leds.begin();
  leds.show();
  
  Serial.println("LED Strand Test - Each strand will light up in rainbow colors");
  delay(2000);
}

void loop() {
  // Rainbow hues: Red(0) -> Orange(30) -> Yellow(60) -> Green(120) -> Cyan(180) -> Blue(240) -> Violet(300) -> back to Red
  int rainbowHues[8] = {0, 30, 60, 120, 180, 240, 300, 330};
  
  // Step through each of the 8 strands
  for (int strip = 0; strip < 8; strip++) {
    Serial.print("Testing strand ");
    Serial.print(strip + 1);
    Serial.print(" - ");
    
    // Get the rainbow color for this strand
    int color = makeColor(rainbowHues[strip], 100, 50); // Full saturation, medium lightness
    
    // Print color name
    switch(rainbowHues[strip]) {
      case 0: Serial.println("Red"); break;
      case 30: Serial.println("Orange"); break;
      case 60: Serial.println("Yellow"); break;
      case 120: Serial.println("Green"); break;
      case 180: Serial.println("Cyan"); break;
      case 240: Serial.println("Blue"); break;
      case 300: Serial.println("Violet"); break;
      case 330: Serial.println("Pink"); break;
    }
    
    // Light up all LEDs in this strand with the rainbow color
    for (int led = 0; led < ledsPerStrip; led++) {
      leds.setPixel(strip * ledsPerStrip + led, color);
    }
    leds.show();
    
    delay(2000); // Keep lit for 2 seconds
    
    // Turn off this strand
    for (int led = 0; led < ledsPerStrip; led++) {
      leds.setPixel(strip * ledsPerStrip + led, 0);
    }
    leds.show();
    
    delay(500); // Brief pause between strands
  }
  
  Serial.println("All strands tested. Repeating rainbow cycle...\n");
  delay(1000);
}
