#pragma once

#include <functional>
#include <utility>

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "HealthComponent.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "LocationComponent.h"

namespace ECSEngine {

/**
 * Watches the gameplay scene and pushes the pause, game over, and win scenes.
 */
template <typename... Components>
class GameStateSystem : public System<Components...> {
public:
    using tStateAction = std::function<void(EngineView<Components...>*)>;

    /**
     * Create the game state system.
     * @param onPause Run when the player presses Escape.
     * @param onLose Run once when the player's health reaches 0.
     * @param onWin Run once when the player reaches the exit.
     */
    GameStateSystem(tStateAction onPause, tStateAction onLose, tStateAction onWin)
        : mOnPause(std::move(onPause)), mOnLose(std::move(onLose)), mOnWin(std::move(onWin)) {}

    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("GameStateSystem");
        return name;
    }

    /**
     * Check for pause, death, and reaching the exit.
     * @param engine The engine view passed to the actions.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& inputs = em.template GetComponentStorage<InputComponent>();

        for (std::size_t i = 0; i < inputs.mStorage.size(); ++i) {
            if (inputs.valid(i) == false) {
                continue;
            }

            auto& input = inputs[i];
            auto playerId = input.entity;

            if (mEnded) {
                continue;
            }

            if (input.keydown[Key::Escape] && !input.lastKeydown[Key::Escape]) {
                mOnPause(engine);
            }

            if (em.template HasComponent<HealthComponent>(playerId)) {
                auto& health = em.template GetComponent<HealthComponent>(playerId);
                if (health.hp <= 0) {
                    mEnded = true;
                    mOnLose(engine);
                }
            }

            if (mEnded || !em.template HasComponent<CollisionComponent>(playerId) ||
                !em.template HasComponent<LocationComponent>(playerId)) {
                continue;
            }

            Rect playerBox = em.template GetComponent<CollisionComponent>(playerId).collisionBox;
            playerBox.topLeft += em.template GetComponent<LocationComponent>(playerId).loc;

            // exits are not static and have no movement, so CollisionSystem ignores them;
            // previousCollisionBox holds their world box (set by CollisionLateSystem)
            auto& collisions = em.template GetComponentStorage<CollisionComponent>();
            for (std::size_t j = 0; j < collisions.mStorage.size(); ++j) {
                if (collisions.valid(j) == false) {
                    continue;
                }

                auto& exitC = collisions[j];
                if (exitC.exit == 1 && playerBox.Intersect(exitC.previousCollisionBox)) {
                    mEnded = true;
                    mOnWin(engine);
                    break;
                }
            }
        }

        return kContinue;
    }

private:
    tStateAction mOnPause;
    tStateAction mOnLose;
    tStateAction mOnWin;
    bool mEnded = false;  // Set once the lose or win scene has been pushed
};

}  // namespace ECSEngine
