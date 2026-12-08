#pragma once

#include "Entity.h"

namespace ECSEngine {

/**
 * An enemy that chases the player and damages them on contact.
 */
struct EnemyComponent {
    EntityID entityId = 0;
    float detectRange;  // Distance at which the enemy starts chasing
    float speed;        // Max run speed
    int contactDamage;
};

}  // namespace ECSEngine
