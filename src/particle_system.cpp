#include "particle_system.h"

ParticleSystem::ParticleSystem(int numStrips, int ledsPerStrip) 
  : numStrips(numStrips), ledsPerStrip(ledsPerStrip) {
  
  // Set default parameter values
  speed = 0.3;              // Time for particle to cross one strip
  tailLength = 10.5;        // Length of trailing tail in strips
  twinkleIntensity = 5.0;   // Random brightness variation (0-10)
  spawnRate = 0.05;         // Average particles per second
  spawnBias = 0.8;          // Bias towards more frequent (0.1) or less frequent (0.9) spawning
  bidirectional = true;     // Allow particles from both ends
  maxParticles = 3;         // Maximum concurrent particles
  
  lastSpawnCheck = 0;
  
  // Allocate particle array
  particles = new Particle[maxParticles];
}

void ParticleSystem::initialize() {
  for (int i = 0; i < maxParticles; i++) {
    particles[i].active = false;
  }
  lastSpawnCheck = millis();
}

void ParticleSystem::update() {
  unsigned long currentTime = millis();
  
  // Check if we should spawn a new particle
  if (currentTime - lastSpawnCheck > 100) { // Check every 100ms
    float timeSinceSpawn = (currentTime - lastSpawnCheck) / 1000.0;
    float spawnProbability = spawnRate * timeSinceSpawn;
    
    // Apply bias to spawn probability
    float randomValue = random(0, 1000) / 1000.0;
    float biasedValue = bias(randomValue, spawnBias);
    
    if (biasedValue < spawnProbability) {
      spawnParticle();
      lastSpawnCheck = currentTime;
    }
  }
  
  // Update all active particles
  unsigned long stepTime = (unsigned long)(abs(speed) * 1000.0 / numStrips);
  
  for (int i = 0; i < maxParticles; i++) {
    if (particles[i].active) {
      // Check if it's time for next step
      if (currentTime - particles[i].lastStepTime >= stepTime) {
        particles[i].step++;
        particles[i].lastStepTime = currentTime;
        
        // Check if particle is finished
        int tailLengthInt = (int)(tailLength + 0.5);
        if (particles[i].step >= numStrips + tailLengthInt) {
          particles[i].active = false;
        }
      }
    }
  }
}

void ParticleSystem::render(OctoWS2811& leds) {
  // Clear all LEDs
  for (int i = 0; i < numStrips * ledsPerStrip; i++) {
    leds.setPixel(i, 0x000000);
  }
  
  unsigned long currentTime = millis();
  int tailLengthInt = (int)(tailLength + 0.5);
  
  // Render all active particles
  for (int p = 0; p < maxParticles; p++) {
    if (!particles[p].active) continue;
    
    Particle &particle = particles[p];
    
    // Render particle using the original logic
    for (int trail = 0; trail < tailLengthInt; trail++) {
      int strip;
      if (particle.reverse) {
        strip = (numStrips - 1) - particle.step + trail;
      } else {
        strip = particle.step - trail;
      }
      
      if (strip >= 0 && strip < numStrips) {
        float trailPos = (float)trail;
        int baseBrightness = (int)(255.0 * (1.0 - (trailPos / tailLength)));
        
        for (int led = 0; led < ledsPerStrip; led++) {
          int pixelIndex = strip * ledsPerStrip + led;
          
          uint32_t color;
          if (trail == 0) {
            color = 0xFFFFFF; // Bright white head
          } else {
            int twinkleRange = (int)(twinkleIntensity * 30.0);
            int twinkle = random(256 - twinkleRange, 256);
            int brightness = (baseBrightness * twinkle) / 256;
            color = getPlasmaColor(trail + led + strip, currentTime, brightness);
          }
          
          // Additive blending for overlapping particles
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

void ParticleSystem::spawnParticle() {
  // Find an inactive particle slot
  for (int i = 0; i < maxParticles; i++) {
    if (!particles[i].active) {
      particles[i].active = true;
      particles[i].birthTime = millis();
      particles[i].lastStepTime = millis();
      
      // Spawn position and direction
      if (bidirectional && random(2)) {
        // Spawn from right, move left
        particles[i].step = 0;
        particles[i].reverse = true;
      } else {
        // Spawn from left, move right  
        particles[i].step = 0;
        particles[i].reverse = false;
      }
      break;
    }
  }
}

uint32_t ParticleSystem::getPlasmaColor(int position, int time, int brightness) {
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

//----------------------------------
// Setters
void ParticleSystem::setSpeed(float newSpeed) {
  speed = constrain(newSpeed, 0.01, 5.0);  // 10ms to 5 seconds per strip
}

void ParticleSystem::setTailLength(float length) {
  tailLength = constrain(length, 1.0, 20.0);  // 1 to 20 strips
}

void ParticleSystem::setTwinkleIntensity(float intensity) {
  twinkleIntensity = constrain(intensity, 0.0, 10.0);  // 0 to 10
}

void ParticleSystem::setSpawnRate(float rate) {
  spawnRate = constrain(rate, 0.01, 1.0);  // 0.01 to 1 particles per second
}

void ParticleSystem::setSpawnBias(float bias) {
  spawnBias = constrain(bias, 0.1, 0.9);  // 0.1 to 0.9
}

void ParticleSystem::setBidirectional(bool enabled) {
  bidirectional = enabled;
}

void ParticleSystem::setMaxParticles(int maxCount) {
  if (maxCount != maxParticles && maxCount > 0 && maxCount <= 10) {
    // Reallocate particle array if needed
    delete[] particles;
    maxParticles = maxCount;
    particles = new Particle[maxParticles];
    initialize();
  }
}

// Getters
int ParticleSystem::getActiveCount() const {
  int count = 0;
  for (int i = 0; i < maxParticles; i++) {
    if (particles[i].active) count++;
  }
  return count;
}