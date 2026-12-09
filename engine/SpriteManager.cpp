#include "SpriteManager.h"

#include <algorithm>
#include <stdexcept>

namespace ECSEngine {

namespace {
// Width of the sprite sheet, unless a single sprite is wider.
constexpr int kSheetWidth = 2048;
// Empty pixels between sprites, so neighbouring sprites do not bleed in when a sprite is drawn
// at a fractional position or scale.
constexpr int kPadding = 1;
}  // namespace

// Written with help of Cursor.
// Prompt: update the sprite manager according to the Project 3 spec (pack every registered sprite
// into a single internal sprite sheet texture).

/**
 * Create an empty sprite manager with an empty sprite sheet.
 */
SpriteManager::SpriteManager() : mRowMinY(0), mRowMaxY(0), mColMinX(0) {}

/**
 * Register a sprite cut from an image file by copying it into the sprite sheet. Sprites are
 * packed left to right in rows, starting a new row when the current one is full. Registering the
 * same path and rectangle again returns the existing SpriteID.
 * @param texturePath The path to the image file. Each file is only loaded once.
 * @param sourceRect The area of the image to use for the sprite, in pixels. It is clipped to the
 * image bounds; a rectangle fully outside the image gives an empty sprite.
 * @return The ID of the sprite, valid for the lifetime of the sprite manager.
 * @throws sf::Exception if the image file cannot be loaded.
 * @throws std::length_error if the sprite sheet would exceed the maximum texture size.
 */
SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    sf::IntRect rect(
        {static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)},
        {static_cast<int>(sourceRect.width), static_cast<int>(sourceRect.height)});
    std::string key = texturePath + ':' + std::to_string(rect.position.x) + ',' +
                      std::to_string(rect.position.y) + ',' + std::to_string(rect.size.x) + ',' +
                      std::to_string(rect.size.y);
    if (auto it = mSpriteMap.find(key); it != mSpriteMap.end()) {
        return it->second;
    }

    const sf::Image& source = LoadSourceImage(texturePath);
    sf::IntRect imageBounds({0, 0}, sf::Vector2i(source.getSize()));
    rect = rect.findIntersection(imageBounds).value_or(sf::IntRect{});

    sf::Vector2i dest{0, 0};
    if (rect.size.x > 0 && rect.size.y > 0) {
        int sheetWidth =
            std::max({static_cast<int>(mSheet.getSize().x), kSheetWidth, rect.size.x});
        if (mColMinX + rect.size.x > sheetWidth) {
            mRowMinY = mRowMaxY;
            mColMinX = 0;
        }
        dest = {mColMinX, mRowMinY};
        mColMinX += rect.size.x + kPadding;
        mRowMaxY = std::max(mRowMaxY, mRowMinY + rect.size.y + kPadding);
        GrowSheet(sf::Vector2u(sf::Vector2i(sheetWidth, mRowMaxY)));

        sf::Image sprite(sf::Vector2u(rect.size));
        if (!sprite.copy(source, {0, 0}, rect) || !mSheet.copy(sprite, sf::Vector2u(dest))) {
            throw std::runtime_error("Failed to copy " + texturePath + " into the sprite sheet");
        }
        mTexture.update(sprite, sf::Vector2u(dest));
    }

    mSprites.emplace_back(mTexture);
    mSprites.back().setTextureRect({dest, rect.size});
    SpriteID id = mSprites.size() - 1;
    mSpriteMap.emplace(std::move(key), id);
    return id;
}

/**
 * Register a whole image file as one sprite, packing it into the sprite sheet.
 * Registering the same file again returns the existing SpriteID.
 * @param texturePath The path to the image file. Each file is only loaded once.
 * @return The ID of the sprite, valid for the lifetime of the sprite manager. Its texture rect
 * size is the image size.
 * @throws sf::Exception if the image file cannot be loaded.
 * @throws std::length_error if the sprite sheet would exceed the maximum texture size.
 */
SpriteID SpriteManager::RegisterTexture(const std::string& texturePath) {
    sf::Vector2u size = LoadSourceImage(texturePath).getSize();
    return RegisterTexture(texturePath,
                           Rect{{0, 0}, static_cast<float>(size.x), static_cast<float>(size.y)});
}

/**
 * Get the size of an image file without adding it to the sprite sheet, for example to work out a
 * sub-rectangle to register.
 * @param texturePath The path to the image file. Each file is only loaded once.
 * @return The image size in pixels.
 * @throws sf::Exception if the image file cannot be loaded.
 */
sf::Vector2u SpriteManager::GetImageSize(const std::string& texturePath) {
    return LoadSourceImage(texturePath).getSize();
}

/**
 * Get a decoded source image, loading it on first use.
 * @param texturePath The path to the image file.
 * @return The image, valid for the lifetime of the sprite manager.
 * @throws sf::Exception if the image file cannot be loaded.
 */
const sf::Image& SpriteManager::LoadSourceImage(const std::string& texturePath) {
    auto imageIt = mSourceImages.find(texturePath);
    if (imageIt == mSourceImages.end()) {
        imageIt = mSourceImages.emplace(texturePath, sf::Image(texturePath)).first;
    }
    return imageIt->second;
}

/**
 * Get a sprite from the sprite manager. Its texture is the sprite sheet from GetTexture().
 * @param id The ID of the sprite.
 * @return The sprite, or an empty fallback sprite if the ID is not registered. The reference is
 * only valid until the next RegisterTexture() call.
 */
sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    if (id >= mSprites.size()) {
        return mFallbackSprite;
    }
    return mSprites[id];
}

/**
 * Grow the sprite sheet to at least the given size, keeping the sprites already in it. The height
 * at least doubles each time so that registering many sprites does not copy the sheet every time.
 * @param minSize The minimum size of the sprite sheet, in pixels.
 * @throws std::length_error if minSize exceeds the maximum texture size.
 */
void SpriteManager::GrowSheet(sf::Vector2u minSize) {
    sf::Vector2u oldSize = mSheet.getSize();
    if (oldSize.x >= minSize.x && oldSize.y >= minSize.y) {
        return;
    }

    unsigned maxSize = sf::Texture::getMaximumSize();
    if (minSize.x > maxSize || minSize.y > maxSize) {
        throw std::length_error("Sprite sheet exceeds the maximum texture size");
    }
    sf::Vector2u size{std::max(oldSize.x, minSize.x), oldSize.y};
    if (size.y < minSize.y) {
        size.y = std::min(std::max(minSize.y, size.y * 2), maxSize);
    }

    sf::Image grown(size, sf::Color::Transparent);
    if (oldSize.x > 0 && oldSize.y > 0 && !grown.copy(mSheet, {0, 0})) {
        throw std::runtime_error("Failed to grow the sprite sheet");
    }
    if (!mTexture.resize(size)) {
        throw std::runtime_error("Failed to resize the sprite sheet texture");
    }
    mTexture.update(grown);
    mSheet = std::move(grown);
}

}  // namespace ECSEngine
