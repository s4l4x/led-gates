#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include <Arduino.h>
#include <OctoWS2811.h>
#include "math_utils.h"

class ParticleSystem {
public:
  struct Particle {
    int step;                   // Current step position
    bool reverse;               // Direction of movement
    unsigned long lastStepTime; // When last step occurred
    unsigned long birthTime;    // When particle was created
    bool active;                // Whether particle is alive
  };

  // Constructor with default parameters
  ParticleSystem(int numStrips = 8, int ledsPerStrip = 100);
  
  // Initialize the particle system
  void initialize();
  
  // Update particle positions and spawn new particles
  void update();
  
  // Render all active particles to LED strips
  void render(OctoWS2811& leds);
  
  // Parameter setters (for encoder control)
  void setSpeed(float speed);                    // Time for particle to cross one strip
  void setTailLength(float length);              // Length of trailing tail in strips
  void setTwinkleIntensity(float intensity);     // Random brightness variation (0-10)
  void setSpawnRate(float rate);                 // Average particles per second
  void setSpawnBias(float bias);                 // Bias towards more/less frequent spawning (0.1-0.9)
  void setBidirectional(bool enabled);           // Allow particles from both ends
  void setMaxParticles(int maxCount);            // Maximum concurrent particles
  
  // Parameter getters (for encoder display/feedback)
  float getSpeed() const { return speed; }
  float getTailLength() const { return tailLength; }
  float getTwinkleIntensity() const { return twinkleIntensity; }
  float getSpawnRate() const { return spawnRate; }
  float getSpawnBias() const { return spawnBias; }
  bool getBidirectional() const { return bidirectional; }
  int getMaxParticles() const { return maxParticles; }
  int getActiveCount() const;                    // Number of currently active particles

private:
  // Configuration parameters (adjustable)
  float speed;                // Time for particle to cross one strip (seconds)
  float tailLength;           // Length of trailing tail in strips
  float twinkleIntensity;     // Random brightness variation (0-10)
  float spawnRate;            // Average particles per second
  float spawnBias;            // Bias towards more/less frequent spawning
  bool bidirectional;         // Allow particles from both ends
  int maxParticles;           // Maximum concurrent particles
  
  // System configuration (fixed)
  const int numStrips;
  const int ledsPerStrip;
  
  // Particle array
  Particle* particles;
  
  // Timing variables
  unsigned long lastSpawnCheck;
  
  // Internal methods
  void spawnParticle();
  uint32_t getPlasmaColor(int position, int time, int brightness);
  void validateParameters();
};

#endif // PARTICLE_SYSTEM_H