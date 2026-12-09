#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;

// Written with help of Cursor.
// Prompt: update the sprite manager according to the Project 3 spec (pack every registered sprite
// into a single internal sprite sheet texture).
/**
 * Packs every registered sprite into a single sprite sheet texture so all sprites can be drawn
 * from one texture (for example with one sf::VertexArray), and owns the sprites cut from it.
 *
 * Resource terms:
 * - SpriteIDs are stable for the lifetime of the sprite manager.
 * - The texture returned by GetTexture() is the same object for the lifetime of the sprite
 *   manager, so pointers to it (including the ones held by the sprites) stay valid. Its size and
 *   contents change when sprites are registered, so register sprites at load time.
 * - References returned by GetSprite() are only valid until the next RegisterTexture() call.
 * - Each source image file is decoded once and kept in memory until the sprite manager is
 *   destroyed, so registering many frames from one file only reads it once.
 */
class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath);
    sf::Vector2u GetImageSize(const std::string& texturePath);
    sf::Sprite& GetSprite(SpriteID id);
    /**
     * Get the sprite sheet holding every registered sprite.
     * @return The sprite sheet texture, valid for the lifetime of the sprite manager.
     */
    sf::Texture& GetTexture() { return mTexture; }

private:
    void GrowSheet(sf::Vector2u minSize);
    const sf::Image& LoadSourceImage(const std::string& texturePath);

    // Next free spot in the sprite sheet: the current row spans [mRowMinY, mRowMaxY) and is
    // filled up to mColMinX.
    int mRowMinY, mRowMaxY, mColMinX;
    sf::Texture mTexture;
    // CPU copy of mTexture, needed to keep the existing sprites when the sheet grows.
    sf::Image mSheet;
    // Keyed by texture path and source rectangle.
    std::unordered_map<std::string, SpriteID> mSpriteMap;
    std::unordered_map<std::string, sf::Image> mSourceImages;
    std::vector<sf::Sprite> mSprites;
    // Owned here, not as function statics, so they are destroyed with the engine
    // while SFML's graphics context still exists.
    sf::Texture mFallbackTexture;
    sf::Sprite mFallbackSprite{mFallbackTexture};
};

}  // namespace ECSEngine
