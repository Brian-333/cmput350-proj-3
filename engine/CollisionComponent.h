#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Collision data for an entity. The collision box is relative to the entity's LocationComponent.
 */
struct CollisionComponent {
    uint8_t staticEntity : 1;  // Never moves (e.g. tiles)
    uint8_t doesDamage : 1;    // Respawns entities that touch it (e.g. spikes)
    uint8_t onGround : 1;
    uint8_t onCeiling : 1;
    uint8_t onLeftWall : 1;
    uint8_t onRightWall : 1;
    uint8_t collectable : 1;    // Can be collected by an entity with a ScoreComponent
    uint8_t exit : 1;           // Reaching it wins the level (not solid)
    uint8_t projectile : 1;     // Removed on hitting anything solid; passes through the player
    uint8_t heals : 1;          // Collectable restores 1 hp instead of adding score
    uint8_t breakable : 1;      // Static tile that a projectile breaks (e.g. crates)
    uint8_t broken : 1;         // Hit by a projectile this frame; BreakableSystem removes it
    uint8_t ignoresTiles : 1;   // Passes through static tiles; still collides with dynamic ones
    uint8_t checkpoint : 1;     // Touching it sets the player's respawn point (not solid)
    Rect collisionBox;          // The bounding box for collision detection
    Rect previousCollisionBox;  // The previous bounding box for collision detection
};

}  // namespace ECSEngine
