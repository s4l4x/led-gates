#include "particle_system.h"

ParticleSystem::ParticleSystem(int numStrips, int ledsPerStrip) 
  : numStrips(numStrips), ledsPerStrip(ledsPerStrip) {
  
  // Set default normalized parameter values (from latest user settings)
  flowControl = 0.8;        // Right flow (from encoder pos 8.00)
  spawnRateParam = 0.3;     // Medium spawn rate (from encoder pos -4.00) 
  chaosLevel = 0.0;         // Ordered (from encoder pos -10.00)
  brightness = 0.15;        // Dim (from encoder pos -7.00)
  twinkleIntensity = 0.5;   // Medium twinkle
  maxParticles = 6;         // Maximum concurrent particles
  
  lastSpawnCheck = 0;
  
  // Calculate derived parameters from defaults
  updateDerivedParameters();
  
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
  if (chaosLevel < 0.1) {
    // Low chaos: deterministic spawning at exact intervals
    unsigned long spawnInterval = (unsigned long)((1.0 / spawnRate) * 1000.0); // Convert spawn rate to milliseconds
    if (currentTime - lastSpawnCheck >= spawnInterval) {
      // Check if there's an available slot before trying to spawn
      bool hasAvailableSlot = false;
      for (int i = 0; i < maxParticles; i++) {
        if (!particles[i].active) {
          hasAvailableSlot = true;
          break;
        }
      }
      
      if (hasAvailableSlot) {
        spawnParticle();
        lastSpawnCheck = currentTime;
      }
    }
  } else {
    // Higher chaos: probability-based spawning with randomness
    if (currentTime - lastSpawnCheck > 100) { // Check every 100ms
      float timeSinceSpawn = (currentTime - lastSpawnCheck) / 1000.0;
      float spawnProbability = spawnRate * timeSinceSpawn;
      
      // Apply bias to spawn probability for chaos effect
      float randomValue = random(0, 1000) / 1000.0;
      float biasedValue = bias(randomValue, spawnBias);
      
      if (biasedValue < spawnProbability) {
        spawnParticle();
        lastSpawnCheck = currentTime;
      }
    }
  }
  
  // Update all active particles using their individual properties
  for (int i = 0; i < maxParticles; i++) {
    if (particles[i].active) {
      // Use particle's individual velocity for timing
      unsigned long stepTime = (unsigned long)(abs(particles[i].velocity) * 1000.0 / numStrips);
      
      // Check if it's time for next step
      if (currentTime - particles[i].lastStepTime >= stepTime) {
        particles[i].step++;
        particles[i].lastStepTime = currentTime;
        
        // Check if particle has reached its individual lifespan
        if (particles[i].step >= particles[i].lifespan) {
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
  
  // Render all active particles
  for (int p = 0; p < maxParticles; p++) {
    if (!particles[p].active) continue;
    
    Particle &particle = particles[p];
    
    // Calculate tail length for this individual particle
    int particleTailLength = particle.lifespan - numStrips; // Tail length this particle was born with
    
    // Render particle using individual tail length
    for (int trail = 0; trail < particleTailLength; trail++) {
      int strip;
      if (particle.reverse) {
        strip = (numStrips - 1) - particle.step + trail;
      } else {
        strip = particle.step - trail;
      }
      
      if (strip >= 0 && strip < numStrips) {
        float trailPos = (float)trail;
        // Use individual particle's tail length for brightness calculation
        int baseBrightness = (int)(255.0 * (1.0 - (trailPos / (float)particleTailLength)));
        
        for (int led = 0; led < ledsPerStrip; led++) {
          int pixelIndex = strip * ledsPerStrip + led;
          
          uint32_t color;
          if (trail == 0) {
            // Comet head: white with brightness scaling
            uint8_t brightnessValue = (uint8_t)(255 * brightness);
            color = (brightnessValue << 16) | (brightnessValue << 8) | brightnessValue; // White with brightness
          } else {
            // Map normalized twinkle (0.0-1.0) to range (0-300)
            int twinkleRange = (int)(twinkleIntensity * 300.0);
            int twinkle = random(256 - twinkleRange, 256);
            int trailBrightness = (baseBrightness * twinkle) / 256;
            color = getPlasmaColor(trail + led + strip, currentTime, trailBrightness);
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
      particles[i].step = 0;
      
      // Set individual particle velocity based on current speed setting
      particles[i].velocity = speed;
      
      // Set individual particle lifespan based on base tail length (not affected by brightness)
      particles[i].lifespan = calculateBaseTailLength();
      
      // Determine direction based on flow control and chaos
      bool goingLeft;
      
      if (abs(flowControl) < 0.05) {
        // No significant flow - random direction if bidirectional allowed
        goingLeft = bidirectional && random(2);
      } else {
        // Flow control determines primary direction
        bool primaryLeft = (flowControl < 0);
        
        if (bidirectional && chaosLevel > 0.2) {
          // Chaos can override primary direction
          float chaosProbability = chaosLevel * 0.4; // Up to 40% chance of opposite direction
          if (random(100) < (chaosProbability * 100)) {
            goingLeft = !primaryLeft; // Chaos: go opposite direction
          } else {
            goingLeft = primaryLeft;  // Normal: follow flow
          }
        } else {
          goingLeft = primaryLeft;    // No chaos: strictly follow flow
        }
      }
      
      particles[i].reverse = goingLeft;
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


int ParticleSystem::calculateBaseTailLength() {
  // Base tail length based on speed only (for particle lifespan)
  float speedMagnitude = abs(speed);
  
  if (speedMagnitude > 1.5) {
    // Very slow: short tail
    return numStrips + 2;
  } else if (speedMagnitude > 0.5) {
    // Medium speed: medium tail
    int extraLength = (int)((1.5 - speedMagnitude) * 8); // 0-8 extra strips
    return numStrips + 5 + extraLength;
  } else {
    // Fast speed: long tail
    int extraLength = (int)((0.5 - speedMagnitude) * 20); // 0-10 extra strips
    return numStrips + 15 + extraLength;
  }
}

int ParticleSystem::calculateTailLength() {
  // Get base tail length
  int baseTailLength = calculateBaseTailLength();
  
  // Apply brightness as a multiplier (0.5x to 1.5x range)
  // Reduced minimum to 0.5x to keep reasonable visibility at low brightness
  float brightnessMult = 0.5 + brightness * 1.0;
  int finalTailLength = (int)(baseTailLength * brightnessMult);
  
  // Ensure minimum tail length of at least numStrips
  return max(finalTailLength, numStrips);
}

//----------------------------------
// Parameter Update Functions
void ParticleSystem::updateSpeedFromFlow() {
  // Calculate speed from flow control only
  float flowMagnitude = abs(flowControl);
  
  if (flowMagnitude < 0.05) {
    // Near zero flow - minimal movement
    speed = 2.0;           // Slow movement
  } else {
    // Map flow magnitude to speed (0.05-1.0 → 0.8-0.05 seconds)
    speed = 0.8 - (flowMagnitude - 0.05) * (0.75 / 0.95);
  }
}

void ParticleSystem::updateSpawnRateFromParam() {
  // Calculate base spawn rate from spawn rate parameter
  // Apply bias to push more values toward higher spawn rates
  float biasedParam = bias(spawnRateParam, 0.7); // Bias toward higher values
  // Map biased parameter (0.0-1.0 → 0.001-1.0 spawns/sec)
  float baseSpawnRate = 0.001 + biasedParam * 0.999;
  
  // Apply speed-based multiplier: faster particles can spawn more frequently
  // Speed ranges from ~0.05 (fast) to 2.0 (slow)
  float speedMultiplier;
  if (speed > 1.0) {
    // Slow particles: reduce spawn rate (0.3x to 1.0x)
    speedMultiplier = 1.3 - (speed / 2.0); // speed 1.0→1.0x, speed 2.0→0.3x
  } else {
    // Fast particles: increase spawn rate (1.0x to 3.0x)
    speedMultiplier = 1.0 + (2.0 * (1.0 - speed)); // speed 1.0→1.0x, speed 0.05→3.9x
  }
  
  spawnRate = baseSpawnRate * speedMultiplier;
}

void ParticleSystem::updateDerivedParameters() {
  // Update both speed and spawn rate (for initialization)
  updateSpeedFromFlow();
  updateSpawnRateFromParam();
  
  // Calculate spawn bias and bidirectional from chaos level
  if (chaosLevel < 0.1) {
    // Very ordered - no randomness
    spawnBias = 0.5;       // Regular timing
    bidirectional = false; // Single direction only
  } else {
    // Add chaos to timing (0.1-1.0 → 0.3-0.9 bias range)
    spawnBias = 0.3 + chaosLevel * 0.6;
    // Add bidirectional probability (chaos > 0.2 enables bidirectional)
    bidirectional = (chaosLevel > 0.2);
  }
}

//----------------------------------
// Setters (Normalized 0.0-1.0)
void ParticleSystem::setFlow(float flow) {
  flowControl = constrain(flow, -1.0, 1.0);
  updateSpeedFromFlow();
  updateSpawnRateFromParam(); // Recalculate spawn rate since it depends on speed
}

void ParticleSystem::setSpawnRate(float rate) {
  spawnRateParam = constrain(rate, 0.0, 1.0);
  updateSpawnRateFromParam();
}

void ParticleSystem::setChaos(float chaos) {
  chaosLevel = constrain(chaos, 0.0, 1.0);
  updateDerivedParameters();
}

void ParticleSystem::setBrightness(float normalizedBrightness) {
  brightness = constrain(normalizedBrightness, 0.0, 1.0);
}

void ParticleSystem::setTwinkleIntensity(float normalizedIntensity) {
  twinkleIntensity = constrain(normalizedIntensity, 0.0, 1.0);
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