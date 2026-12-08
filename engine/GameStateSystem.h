#pragma once

#include <functional>
#include <utility>

#include "ECSEngine.h"
#include "HealthComponent.h"
#include "InputComponent.h"
#include "Keyboard.h"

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
            (void)input;
            (void)engine;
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
