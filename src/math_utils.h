#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#include <Arduino.h>

// Lookup tables for fast calculations
extern const uint8_t cos_wave[256] PROGMEM;
extern const uint8_t exp_gamma[256] PROGMEM;

// Fast cosine calculation using lookup table
inline uint8_t fastCosineCalc(uint16_t preWrapVal) {
  uint8_t wrapVal = (preWrapVal % 255);
  if (wrapVal < 0) wrapVal = 255 + wrapVal;
  return (pgm_read_byte_near(cos_wave + wrapVal));
}

// Bias function for remapping random values
float bias(float x, float bias_amount);

// Gain function for enhancing contrast
float gain(float x, float gain_amount);

// Combined bias and gain for sophisticated remapping
float biasGain(float x, float bias_amount, float gain_amount);

#endif // MATH_UTILS_H