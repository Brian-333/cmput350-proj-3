#pragma once

#include "Entity.h"
#include "MathUtil.h"

namespace ECSEngine {

// Written with help of Claude Code (Claude Opus 5.5).
// Prompts: "Create flocking system using the formula 0.3(match)+0.4(target)+0.3(flee)" and
// "Change the flocknig system so it can be used for any entity".
/**
 * Makes any entity a boid in a flock. The FlockSystem steers it by setting the velocity in its
 * MovementComponent, so the entity also needs a LocationComponent and a MovementComponent (and
 * usually no GravityComponent, which would fight the steering).
 *
 * Each frame the boid's desired direction is
 *     matchWeight * match + targetWeight * target + fleeWeight * flee
 * (0.3 / 0.4 / 0.3 by default). See FlockSystem for what each term means.
 */
struct FlockComponent {
    /**
     * Create a boid that only flocks with its flock mates and has no target.
     * @param flockID Boids only match and flee boids with the same flockID.
     */
    explicit FlockComponent(int flockID) : flockID(flockID) {}

    /**
     * Create a boid that also steers towards a target entity.
     * @param flockID Boids only match and flee boids with the same flockID.
     * @param targetEntityID The entity the boid steers towards (for example the player).
     */
    FlockComponent(int flockID, EntityID targetEntityID)
        : flockID(flockID), hasTarget(true), targetEntityID(targetEntityID) {}

    int flockID;
    bool hasTarget = false;
    EntityID targetEntityID = 0;  // Ignored if hasTarget is false or it has no LocationComponent
    Point2D targetOffset{0, 0};   // Added to the target's center to get the point steered to

    float matchWeight = 0.3f;
    float targetWeight = 0.4f;
    float fleeWeight = 0.3f;

    float maxSpeed = 4.f;           // World units per frame
    float neighbourRadius = 160.f;  // Flock mates within this distance are matched
    float fleeRadius = 64.f;        // Flock mates within this distance are fled from
    float turnRate = 0.08f;         // Fraction of the way to the desired velocity per frame
};

}  // namespace ECSEngine
