#pragma once

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "EnemyComponent.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include <cmath>

namespace ECSEngine {

const float kEnemyAcceleration = 0.5f;
const float kEnemyVerticalRange = 500.f;
const float kEnemyDeadZone = 10.f;

/**
 * Moves enemies toward the player when the player is in range.
 */
template <typename... Components>
class EnemyAISystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("EnemyAISystem");
        return name;
    }

    /**
     * Update each enemy's velocity based on where the player is.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& enemies = em.template GetComponentStorage<EnemyComponent>();

        // find the player
        auto& inputs = em.template GetComponentStorage<InputComponent>();
        EntityID playerId = 0;
        bool foundPlayer = false;
        for (std::size_t i = 0; i < inputs.mStorage.size(); ++i) {
            if (inputs.valid(i)) {
                playerId = inputs[i].entity;
                foundPlayer = true;
                break;
            }
        }

        if (!foundPlayer || !em.template HasComponent<LocationComponent>(playerId)) {
            return kContinue;
        }

        auto playerLocation = em.template GetComponent<LocationComponent>(playerId);
        Point2D playerLoc(playerLocation.loc);


        for (std::size_t i = 0; i < enemies.mStorage.size(); ++i) {
            if (enemies.valid(i) == false) {
                continue;
            }

            auto& enemy = enemies[i];
            auto enemyId = enemy.entityId;
            
            if (!em.template HasComponent<MovementComponent>(enemyId) ||
                !em.template HasComponent<LocationComponent>(enemyId)) {
                continue;
            }

            auto& location = em.template GetComponent<LocationComponent>(enemyId);
            auto& movement = em.template GetComponent<MovementComponent>(enemyId);

            Point2D dist = location.loc - playerLoc;
            bool inRange = std::abs(dist.x) < enemy.detectRange && std::abs(dist.y) < kEnemyVerticalRange;

            if (inRange && std::abs(dist.x) > kEnemyDeadZone) {
                if (dist.x > 0) {
                    movement.velocity.x -= kEnemyAcceleration;
                } else {
                    movement.velocity.x += kEnemyAcceleration;
                }

                if (movement.velocity.x > enemy.speed) {
                    movement.velocity.x = enemy.speed;
                }
                if (movement.velocity.x < -enemy.speed) {
                    movement.velocity.x = -enemy.speed;
                }
            } else {
                movement.velocity.x *= 0.8f;
            }


        }

        return kContinue;
    }
};

}  // namespace ECSEngine
