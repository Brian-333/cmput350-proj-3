#pragma once

#include "Entity.h"

namespace ECSEngine {

// Written with help of Claude; prompts in README "AI Usage".
/**
 * A glowing aura drawn around another entity while it charges a heavy shot.
 */
struct AuraComponent {
    EntityID entityId;  // The aura entity
    EntityID ownerId;   // The entity the aura surrounds (needs a ShooterComponent)
    float width;
    float height;
};

}  // namespace ECSEngine
