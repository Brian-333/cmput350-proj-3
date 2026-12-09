#pragma once

#include <vector>

#include "Entity.h"
#include "MathUtil.h"

namespace ECSEngine {

// Written with help of Claude; prompts in README "AI Usage".
/**
 * A short-lived particle. ParticleSystem moves it, shrinks it, and removes it when it runs out.
 */
struct ParticleComponent {
    EntityID entityId;
    Point2D velocity;  // Pixels per frame
    int lifetime;      // Frames left
    int maxLifetime;   // Frames it started with, used to shrink it over time
    float startSize;   // Width and height when spawned
};

/**
 * A request for a burst of particles at a world position.
 */
struct ParticleBurst {
    Point2D position;  // Center of the burst in world coordinates
    int count;         // Number of particles
    float speed;       // Max starting speed in pixels per frame
};

/**
 * Collects burst requests from any system. ParticleSystem spawns them and clears the list.
 * Requests are queued instead of spawned directly so systems that loop over every entity
 * (such as CollisionSystem) never create entities mid-loop.
 */
struct ParticleEmitterComponent {
    std::vector<ParticleBurst> bursts;
};

}  // namespace ECSEngine
