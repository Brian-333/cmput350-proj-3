#pragma once

namespace ECSEngine {

/**
 * Damage data for a projectile.
 */
struct ProjectileComponent {
    int damage;
    float aoeRadius;  // 0 = single target
    int lifetime;     // Frames left before the projectile is removed
};

}  // namespace ECSEngine
