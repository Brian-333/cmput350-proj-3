#pragma once

#include "ECSEngine.h"
#include "HealthComponent.h"

namespace ECSEngine {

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

        for (std::size_t i = 0; i < healths.mStorage.size(); ++i) {
            if (healths.valid(i) == false) {
                continue;
            }

            auto& health = healths[i];
            if (health.invulnFrames > 0) {
                health.invulnFrames--;
            }
            if (health.knockbackFrames > 0) {
                health.knockbackFrames--;
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
