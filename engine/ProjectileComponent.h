#pragma once

#include "Entity.h"

namespace ECSEngine {

/**
 * Damage data for a projectile.
 */
struct ProjectileComponent {
    EntityID entityId = 0;
    int damage;
    float aoeRadius;  // 0 = single target
    int lifetime;     // Frames left before the projectile is removed
};

}  // namespace ECSEngine
