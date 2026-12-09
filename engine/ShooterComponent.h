#pragma once

#include "Entity.h"
#include "MathUtil.h"

namespace ECSEngine {

// AI-assisted (Claude): ShooterComponent, tShot, and ShotDef. See README "AI Usage".

/**
 * The kind of shot an entity has asked to fire this frame.
 */
enum class tShot { kNone, kBolt, kHeavy };

/**
 * Tuning values for one kind of projectile
 */
struct ShotDef {
    float speed;      // Starting speed in pixels per frame
    float gravity;    // Downward acceleration added each frame
    int damage;       // Damage dealt to each enemy hit
    float aoeRadius;  // Explosion radius in pixels (0 = single target)
    int lifetime;     // Frames before the projectile disappears
    float size;       // Width of the sprite (height is half the width)
    float hitSize;    // Width of the collision box, centered in the sprite (height is half)
};

const ShotDef kBoltShot{14.f, 0.08f, 1, 0.f, 90, 80.f, 36.f};
const ShotDef kHeavyShot{9.f, 0.04f, 3, 150.f, 150, 128.f, 56.f};

/**
 * Shooting state for an entity that can fire projectiles.
 * A controller (InputSystem for the player) writes aim and fire
 * ShootSystem reads fire, spawns the projectile, and resets fire to kNone
 */
struct ShooterComponent {
    EntityID entityId = 0;      // The entity this shooter belongs to
    Point2D aim{0.f, 0.f};      // Latched aim direction, each axis -1, 0, or 1 (not normalized)
    int chargeFrames = 0;       // Frames the aim keys have been held
    int diagonalGrace = 0;      // Frames left to keep a diagonal after one key is released
    int shotCooldown = 0;       // Frames until the next shot is allowed
    tShot fire = tShot::kNone;  // Shot requested this frame
};

}  // namespace ECSEngine
