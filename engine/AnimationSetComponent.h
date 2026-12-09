#pragma once

#include "Entity.h"
#include "SpriteManager.h"

namespace ECSEngine {

// Written with help of Claude; prompts in README "AI Usage".
/**
 * A run of consecutive SpriteIDs that make up one animation.
 */
struct Animation {
    SpriteID first;  // First frame
    int count;       // Number of frames
};

/**
 * The animations an entity switches between based on how it is moving.
 */
struct AnimationSetComponent {
    EntityID entityId;
    Animation idle;
    Animation run;
    Animation jump;
};

}  // namespace ECSEngine
