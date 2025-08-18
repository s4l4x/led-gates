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
    float velocity;             // Particle's individual speed (seconds per strip)
    int lifespan;               // How many strips this particle will travel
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
  void setFlow(float flowControl);               // Flow control: -1.0 (left) to +1.0 (right), 0 = no flow (speed/direction only)
  void setSpawnRate(float normalizedRate);       // Spawn rate: 0.0 (rare) to 1.0 (frequent)
  void setChaos(float chaosLevel);               // Chaos factor: 0.0 (ordered) to 1.0 (chaotic)
  void setBrightness(float normalizedBrightness); // Brightness: 0.0 (dim) to 1.0 (bright)
  void setTwinkleIntensity(float normalizedIntensity); // Twinkle: 0.0 (none) to 1.0 (max)
  void setMaxParticles(int maxCount);            // Maximum concurrent particles
  
  // Parameter getters (for encoder display/feedback)
  float getFlow() const { return flowControl; }
  float getSpawnRate() const { return spawnRateParam; }
  float getChaos() const { return chaosLevel; }
  float getBrightness() const { return brightness; }
  float getTwinkleIntensity() const { return twinkleIntensity; }
  int getMaxParticles() const { return maxParticles; }
  int getActiveCount() const;                    // Number of currently active particles

private:
  // Configuration parameters (adjustable)
  float flowControl;          // Flow control: -1.0 (left) to +1.0 (right)
  float spawnRateParam;       // Spawn rate parameter: 0.0 (rare) to 1.0 (frequent)
  float chaosLevel;           // Chaos factor: 0.0 (ordered) to 1.0 (chaotic)  
  float brightness;           // Brightness: 0.0 (dim) to 1.0 (bright)
  float twinkleIntensity;     // Normalized twinkle intensity: 0.0-1.0
  int maxParticles;           // Maximum concurrent particles
  
  // Derived parameters (calculated from main parameters)
  float speed;                // Time for particle to cross one strip (calculated from flow)
  float spawnRate;            // Average particles per second (calculated from spawnRateParam)
  float spawnBias;            // Bias towards more/less frequent spawning (calculated from chaos)
  bool bidirectional;         // Allow particles from both ends (calculated from chaos)
  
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
  int calculateBaseTailLength();   // Calculate base tail length based on speed only
  int calculateTailLength();       // Calculate tail length based on speed and brightness
  void updateSpeedFromFlow();      // Update speed only from flow control
  void updateSpawnRateFromParam(); // Update spawn rate only from spawn rate param
  void updateDerivedParameters();  // Recalculate all derived params (for initialization)
};

#endif // PARTICLE_SYSTEM_H