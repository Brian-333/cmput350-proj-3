#pragma once

#include "ECSEngine.h"
#include "HealthComponent.h"
#include "ScoreComponent.h"

namespace ECSEngine {

const float kHeartSize = 48.f;

/**
 * Counts down invulnerability frames on every entity with health.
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
