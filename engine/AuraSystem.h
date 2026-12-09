#pragma once

#include <algorithm>

#include "AuraComponent.h"
#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "ShooterComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

const float kAuraTimeStep = 1.f / 60.f;  // Seconds per frame, for the shader's pulse
const int kAuraDelayFrames =
    10;  // Charge frames before the aura starts, so quick taps show nothing

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Keeps each aura centered on its owner and sets the aura shader's charge from the owner's
 * ShooterComponent. The aura is hidden (size 0) when not charging or when shaders are unavailable.
 */
template <typename... Components>
class AuraSystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("AuraSystem");
        return name;
    }

    /**
     * Move each aura onto its owner and update the aura shader's uniforms.
     * @param engine The engine view used to access the sprite manager.
     * @param scene The scene view used to access the entity and shader managers.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& auras = em.template GetComponentStorage<AuraComponent>();
        sf::Shader* shader = scene->GetShaderManager().GetShader("aura");
        mTime += kAuraTimeStep;

        for (std::size_t i = 0; i < auras.mStorage.size(); ++i) {
            if (auras.valid(i) == false) {
                continue;
            }

            auto& aura = auras[i];
            auto auraId = aura.entityId;
            auto ownerId = aura.ownerId;

            if (!em.template HasComponent<LocationComponent>(auraId) ||
                !em.template HasComponent<SpriteComponent>(auraId) ||
                !em.template HasComponent<LocationComponent>(ownerId) ||
                !em.template HasComponent<CollisionComponent>(ownerId) ||
                !em.template HasComponent<ShooterComponent>(ownerId)) {
                continue;
            }

            auto& auraLocation = em.template GetComponent<LocationComponent>(auraId);
            auto& auraSprite = em.template GetComponent<SpriteComponent>(auraId);
            auto& ownerLocation = em.template GetComponent<LocationComponent>(ownerId);
            auto& ownerCollision = em.template GetComponent<CollisionComponent>(ownerId);
            auto& shooter = em.template GetComponent<ShooterComponent>(ownerId);

            // fade in from kAuraDelayFrames to full brightness at kHeavyChargeFrames
            float charge = static_cast<float>(shooter.chargeFrames - kAuraDelayFrames) /
                           static_cast<float>(kHeavyChargeFrames - kAuraDelayFrames);
            charge = std::clamp(charge, 0.f, 1.f);

            // without the shader the aura would draw its plain texture, so hide it instead
            if (shader == nullptr || charge <= 0.f) {
                auraSprite.bounds = {{0, 0}, 0, 0};
                continue;
            }

            // center the aura on the owner's body
            const Rect& box = ownerCollision.collisionBox;
            auraLocation.loc.x =
                ownerLocation.loc.x + box.topLeft.x + box.width / 2 - aura.width / 2;
            auraLocation.loc.y =
                ownerLocation.loc.y + box.topLeft.y + box.height / 2 - aura.height / 2;
            auraSprite.bounds = {{0, 0}, aura.width, aura.height};

            // the shader needs to know where the aura's frame is in the sprite sheet
            auto& spriteManager = engine->GetSpriteManager();
            sf::IntRect frame = spriteManager.GetSprite(auraSprite.textureID).getTextureRect();
            sf::Vector2u sheetSize = spriteManager.GetTexture().getSize();
            sf::Vector2f sheet(static_cast<float>(sheetSize.x), static_cast<float>(sheetSize.y));

            shader->setUniform("charge", charge);
            shader->setUniform("time", mTime);
            shader->setUniform("rectMin",
                               sf::Vector2f(static_cast<float>(frame.position.x) / sheet.x,
                                            static_cast<float>(frame.position.y) / sheet.y));
            shader->setUniform("rectSize",
                               sf::Vector2f(static_cast<float>(frame.size.x) / sheet.x,
                                            static_cast<float>(frame.size.y) / sheet.y));
        }

        return kContinue;
    }

private:
    float mTime = 0.f;  // Seconds since the system started
};

}  // namespace ECSEngine
