#pragma once

#include <string>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

// Written with help of Cursor.
// Prompt: Create the template files from the project spec for the changes
/**
 * A sprite drawn for an entity. The bounds are relative to the entity location,
 * so the sprite is only drawn if the entity also has a LocationComponent.
 *
 * Animations are a run of consecutive SpriteIDs starting at firstFrame. The sprite system advances
 * textureID through them every frameDuration frames.
 */
class SpriteComponent {
public:
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;  // If false, this sprite is drawn in screen space instead of world space

    // Draw order and parallax: higher layers draw on top. Layer 128 moves with the world; lower
    // layers scroll slower (backgrounds).
    int layer = 128;
    // Name of the shader in the scene's ShaderManager. Empty to draw without a shader.
    std::string shader = "";

    SpriteID firstFrame = 0;
    int frameCount = 1;     // 1 for a still sprite
    int frameDuration = 1;  // In engine frames
    int frameTimer = 0;     // Engine frames since the last frame change
    bool loop = true;       // If false, stops on the last frame

    // Mirror the sprite horizontally. The sprite system sets it from the entity's
    // MovementComponent (moving left flips, moving right unflips, standing still keeps the last
    // facing), so art should face right.
    bool flipX = false;
};

}  // namespace ECSEngine
