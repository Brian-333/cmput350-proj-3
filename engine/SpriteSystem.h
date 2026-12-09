#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "ECSEngine.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace ECSEngine {

// Horizontal speed (world units per frame) needed to change a sprite's facing, so tiny drifts
// do not flip it back and forth
constexpr float kFlipThreshold = 0.1f;

// Written with help of Cursor.
// Scales each texture rect into its destination box, as in the lab 8 sprite transform.
// Prompt: implement SpriteSystem from the lab 8 sprite exercise and the Project 2 spec.
/**
 * Draws every entity's sprite scaled into its bounds.
 */
template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    /**
     * The sprite system only draws, so it keeps drawing while its scene is paused.
     * @return True.
     */
    bool IsDrawSystem() const override { return true; }

    /**
     * Draw each sprite at its entity's location, converting world-space sprites to the window.
     * Sprites are batched into one sf::VertexArray per (layer, shader) from the shared sprite
     * sheet, with parallax per layer and animation advanced here. ECSEngine::Run owns clear() and
     * display(), so DebugDraw can draw after this system.
     * @param engine The engine view used to access the sprite manager.
     * @param scene The scene view used to access the entity, window, and shader managers.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entityManager = scene->GetEntityManager();
        auto& spriteManager = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        sf::Texture& atlas = spriteManager.GetTexture();
        // While an overlay pauses this scene, draw the current frames without advancing them
        const bool paused = scene->IsPaused();
        // Parallax is measured from the camera's left edge, so every layer lines up with its map
        // origin when the camera is at world x = 0 (the start of the level).
        const float cameraLeft = windowManager.WindowToWorld(Point2D{0.f, 0.f}).x;
        std::vector<Drawable> drawables;

        for (const Entity& entity : entityManager) {
            auto id = entity.GetID();
            if (!entityManager.IsValid(id)) continue;
            if (!entityManager.template HasComponent<SpriteComponent>(id)) continue;
            if (!entityManager.template HasComponent<LocationComponent>(id)) continue;

            auto& spriteC = entityManager.template GetComponent<SpriteComponent>(id);
            const auto& location = entityManager.template GetComponent<LocationComponent>(id);

            // Advance animation
            if (!paused && spriteC.frameCount > 1 && spriteC.frameDuration > 0) {
                spriteC.frameTimer++;
                if (spriteC.frameTimer >= spriteC.frameDuration) {
                    spriteC.frameTimer = 0;

                    const SpriteID last =
                        spriteC.firstFrame + static_cast<SpriteID>(spriteC.frameCount - 1);
                    if (spriteC.textureID < last) {
                        spriteC.textureID++;
                    } else if (spriteC.loop) {
                        spriteC.textureID = spriteC.firstFrame;
                    } else {
                        spriteC.textureID = last;  // hold last frame
                    }
                }
            }

            sf::Sprite& sprite = spriteManager.GetSprite(spriteC.textureID);
            auto texSize = sprite.getTextureRect().size;
            if (texSize.x == 0 || texSize.y == 0) continue;

            Point2D parallaxLoc = location.loc;
            if (spriteC.worldSpace) {
                parallaxLoc.x += CalculateParallax(spriteC.layer, cameraLeft);
            }
            Rect dst = spriteC.bounds;
            dst.topLeft += parallaxLoc;
            if (spriteC.worldSpace) dst = windowManager.WorldToWindow(dst);

            float left = std::round(dst.topLeft.x);
            float top = std::round(dst.topLeft.y);
            float right = left + dst.width;
            float bottom = top + dst.height;

            sf::IntRect src = sprite.getTextureRect();

            float u0 = static_cast<float>(src.position.x);
            float v0 = static_cast<float>(src.position.y);
            float u1 = u0 + static_cast<float>(src.size.x);
            float v1 = v0 + static_cast<float>(src.size.y);

            // Face the direction of horizontal movement by swapping the left and right texture
            // edges
            if (entityManager.template HasComponent<MovementComponent>(id)) {
                float vx = entityManager.template GetComponent<MovementComponent>(id).velocity.x;
                if (vx < -kFlipThreshold) spriteC.flipX = true;
                if (vx > kFlipThreshold) spriteC.flipX = false;
            }
            if (spriteC.flipX) std::swap(u0, u1);

            drawables.push_back(
                {spriteC.layer, spriteC.shader, left, top, right, bottom, u0, v0, u1, v1});
        }
        if (drawables.empty()) return kContinue;

        // Sort drawables by layer and shader to optimize drawing.
        std::stable_sort(drawables.begin(), drawables.end(),
                         [](const Drawable& a, const Drawable& b) {
                             if (a.layer != b.layer) return a.layer < b.layer;  // low first
                             return a.shader < b.shader;  // keep same-shader items contiguous
                         });

        auto flush = [&](sf::VertexArray& batch, const std::string& shaderName) {
            if (batch.getVertexCount() == 0) return;
            sf::RenderStates states;
            states.texture = &atlas;
            if (!shaderName.empty()) {
                if (sf::Shader* sh = scene->GetShaderManager().GetShader(shaderName)) {
                    states.shader = sh;
                }
            }
            window->draw(batch, states);
            batch.clear();
        };

        sf::VertexArray batch(sf::PrimitiveType::Triangles);
        int curLayer = drawables.front().layer;
        std::string curShader = drawables.front().shader;

        for (const Drawable& d : drawables) {
            if (d.layer != curLayer || d.shader != curShader) {
                flush(batch, curShader);
                curLayer = d.layer;
                curShader = d.shader;
            }
            AppendQuad(batch, d.left, d.top, d.right, d.bottom, d.u0, d.v0, d.u1, d.v1);
        }
        flush(batch, curShader);

        return kContinue;
    }

private:
    static void AppendQuad(sf::VertexArray& verts, float left, float top, float right, float bottom,
                           float u0, float v0, float u1, float v1) {
        sf::Vertex tl{{left, top}, sf::Color::White, {u0, v0}};
        sf::Vertex tr{{right, top}, sf::Color::White, {u1, v0}};
        sf::Vertex br{{right, bottom}, sf::Color::White, {u1, v1}};
        sf::Vertex bl{{left, bottom}, sf::Color::White, {u0, v1}};

        verts.append(tl);
        verts.append(tr);
        verts.append(br);
        verts.append(tl);
        verts.append(br);
        verts.append(bl);
    }

    /**
     * Horizontal parallax offset for a world-space sprite. Layer 128 moves with the world; each
     * layer below scrolls 5% slower than the one above it, and layers above 128 scroll faster
     * (foreground). newX = x + (1 - f) * cameraLeft, so on screen the layer moves at f times the
     * camera speed, and the offset is 0 when the camera's left edge is at world x = 0.
     * @param layer The sprite's layer.
     * @param cameraLeft The world x of the camera's left edge.
     * @return The offset to add to the sprite's world x.
     */
    static float CalculateParallax(int layer, float cameraLeft) {
        // (Claude) only background layers (below 128) scroll slower; higher layers move with the
        // world and just draw on top (particles, effects)
        if (layer >= 128) return 0.f;
        float f = std::pow(0.95f, static_cast<float>(128 - layer));
        return (1.f - f) * cameraLeft;
    }
    struct Drawable {
        int layer;
        std::string shader;
        float left, top, right, bottom;
        float u0, v0, u1, v1;
    };
};

}  // namespace ECSEngine
