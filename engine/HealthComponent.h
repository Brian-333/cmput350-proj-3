#pragma once

#include "Entity.h"

namespace ECSEngine {

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Hit points for an entity that can take damage.
 */
struct HealthComponent {
    EntityID entityId;
    int hp;
    int maxHp;
    int invulnFrames = 0;     // Frames left where the entity can't be damaged
    int knockbackFrames = 0;  // Frames left where knockback overrides movement limits
    int hurtFrames = 0;       // Frames left of the damage flash
};

}  // namespace ECSEngine
