#pragma once

#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;

/**
 * Loads sprites into a single sprite sheet texture and owns the sprites cut from it, looked up by
 * SpriteID. Sprites and the texture stay valid until the sprite manager is destroyed.
 */
class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    sf::Sprite& GetSprite(SpriteID id);
    sf::Texture& GetTexture() { return mTexture; }

private:
    // Next free spot in the sprite sheet: the current row spans [mRowMinY, mRowMaxY) and is
    // filled up to mColMinX.
    int mRowMinY, mRowMaxY, mColMinX;
    sf::Texture mTexture;
    std::unordered_map<std::string, SpriteID> mSpriteMap;
    // TODO: remove once sprites are copied into mTexture.
    std::unordered_map<std::string, sf::Texture> mTextures;
    std::vector<sf::Sprite> mSprites;
    // Owned here, not as function statics, so they are destroyed with the engine
    // while SFML's graphics context still exists.
    sf::Texture mFallbackTexture;
    sf::Sprite mFallbackSprite{mFallbackTexture};
};

}  // namespace ECSEngine
