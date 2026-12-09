#pragma once

#include <functional>
#include <utility>
#include <vector>

#include "ECSEngine.h"
#include "InputComponent.h"

namespace ECSEngine {

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Runs an action when one of its keys is pressed. Used by the menu, pause, game over, and win
 * scenes.
 */
template <typename... Components>
class MenuSystem : public System<Components...> {
public:
    using tMenuAction = std::function<void(EngineView<Components...>*)>;
    using tMenuActions = std::vector<std::pair<unsigned int, tMenuAction>>;

    /**
     * Create the menu system.
     * @param actions Pairs of a key (from Keyboard.h) and the action to run when it is pressed.
     */
    explicit MenuSystem(tMenuActions actions) : mActions(std::move(actions)) {}

    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("MenuSystem");
        return name;
    }

    /**
     * Run the action of each key pressed this frame.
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

            for (auto& [key, action] : mActions) {
                if (input.keydown[key] && !input.lastKeydown[key]) {
                    action(engine);
                }
            }
        }

        return kContinue;
    }

private:
    tMenuActions mActions;
};

}  // namespace ECSEngine
