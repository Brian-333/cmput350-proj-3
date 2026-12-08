#pragma once

#include "ECSEngine.h"
#include "ProjectileComponent.h"
#include <vector>

namespace ECSEngine {

/**
 * Counts down projectile lifetimes and removes expired projectiles.
 */
template <typename... Components>
class ProjectileSystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("ProjectileSystem");
        return name;
    }

    /**
     * Tick each projectile's lifetime and remove the ones that have expired.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& projectiles = em.template GetComponentStorage<ProjectileComponent>();

        std::vector<EntityID> removeProjectiles;

        for (std::size_t i = 0; i < projectiles.mStorage.size(); ++i) {
            if (projectiles.valid(i) == false) {
                continue;
            }

            auto& projectile = projectiles[i];
            auto projectileId = projectile.entityId;
            
            if (projectile.lifetime > 0) {
                projectile.lifetime--;
            } else {
                removeProjectiles.push_back(projectileId);
            }
        }

        for (size_t i = 0; i < removeProjectiles.size(); ++i) {
            em.RemoveEntity(removeProjectiles[i]);
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
