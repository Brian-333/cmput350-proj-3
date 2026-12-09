#pragma once

#include "ECSEngine.h"
#include "HealthComponent.h"
#include "ScoreComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

const float kHeartSize = 48.f;
// Name of the damage flash shader in the scene's ShaderManager
const std::string kDamagedShader = "damaged";
// Frames the sprite spends on (and then off) the damage shader while flashing
const int kFlashPeriod = 3;

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Counts down invulnerability frames on every entity with health, flashes hurt sprites with the
 * damage shader, and updates the player's hearts.
 */
template <typename... Components>
class HealthSystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("HealthSystem");
        return name;
    }

    /**
     * Tick down invulnerability on each entity with health.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& healths = em.template GetComponentStorage<HealthComponent>();
        auto& hearts = em.template GetComponentStorage<HeartComponent>();

        for (std::size_t i = 0; i < healths.mStorage.size(); ++i) {
            if (healths.valid(i) == false) {
                continue;
            }

            auto& health = healths[i];
            auto healthId = health.entityId;

            if (health.invulnFrames > 0) {
                health.invulnFrames--;
            }
            if (health.knockbackFrames > 0) {
                health.knockbackFrames--;
            }
            if (health.hurtFrames > 0) {
                health.hurtFrames--;
            }

            // Damage flash: toggle the damage shader every kFlashPeriod frames while hurt. Only
            // touch sprites that have no shader or the damage shader, so other shaders are kept.
            if (em.template HasComponent<SpriteComponent>(healthId)) {
                auto& sprite = em.template GetComponent<SpriteComponent>(healthId);
                if (sprite.shader.empty() || sprite.shader == kDamagedShader) {
                    bool flashOn =
                        health.hurtFrames > 0 && (health.hurtFrames / kFlashPeriod) % 2 == 0;
                    sprite.shader = flashOn ? kDamagedShader : "";
                }
            }

            if (!em.template HasComponent<InputComponent>(healthId)) {
                continue;
            }

            // Setting heart displays

            for (size_t j = 0; j < static_cast<size_t>(health.maxHp); ++j) {
                if (hearts.valid(j) == false) {
                    continue;
                }

                auto& heart = hearts[j];
                auto heartId = heart.entityId;

                if (!em.template HasComponent<SpriteComponent>(heartId)) {
                    continue;
                }

                auto& heartSprite = em.template GetComponent<SpriteComponent>(heartId);
                if (heart.index < health.hp) {
                    heartSprite.bounds.width = kHeartSize;
                    heartSprite.bounds.height = kHeartSize;
                } else {
                    heartSprite.bounds.width = 0.f;
                    heartSprite.bounds.height = 0.f;
                }
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
