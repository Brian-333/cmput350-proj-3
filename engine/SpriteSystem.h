#pragma once

#include <cmath>

#include "ECSEngine.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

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
     * Note: ECSEngine::Run owns clear() and display(), so DebugDraw can draw after this system.
     * TODO: batch into an sf::VertexArray per layer and shader using SpriteManager::GetTexture(),
     * apply parallax per layer, and advance animations.
     * @param engine The engine view used to access the sprite manager.
     * @param scene The scene view used to access the entity, window, and shader managers.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entityManager = scene->GetEntityManager();
        auto& spriteManager = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        for (const Entity& entity : entityManager) {
            auto id = entity.GetID();
            if (!entityManager.IsValid(id)) continue;
            if (!entityManager.template HasComponent<SpriteComponent>(id)) continue;
            if (!entityManager.template HasComponent<LocationComponent>(id)) continue;

            const auto& spriteC = entityManager.template GetComponent<SpriteComponent>(id);
            const auto& location = entityManager.template GetComponent<LocationComponent>(id);

            sf::Sprite& sprite = spriteManager.GetSprite(spriteC.textureID);
            auto texSize = sprite.getTextureRect().size;
            if (texSize.x == 0 || texSize.y == 0) continue;

            Rect dst = spriteC.bounds;
            dst.topLeft += location.loc;
            if (spriteC.worldSpace) dst = windowManager.WorldToWindow(dst);

            sprite.setScale({dst.width / static_cast<float>(texSize.x),
                             dst.height / static_cast<float>(texSize.y)});
            // Fractional positions sample texels outside the source rect, pulling in
            // edges of neighbouring tiles in the sprite sheet.
            sprite.setPosition({std::round(dst.topLeft.x), std::round(dst.topLeft.y)});
            window->draw(sprite);
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
