#pragma once

#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace ECSEngine {

enum tSystemReturn { kContinue, kExit };

template <typename... Components>
class EngineView;

template <typename... Components>
class SceneView;

/**
 * The base class for all systems. A system runs once per frame in the scene it was added to.
 */
template <typename... Components>
class System {
public:
    virtual ~System() = default;

    /**
     * Run the system for one frame.
     * @param engine The engine view, used for shared managers (sprites, sounds) and to push or
     * pop scenes. Only valid for the duration of this call.
     * @param scene The scene this system belongs to, used for its entity, window, shader, and
     * system managers. Only valid for the duration of this call.
     * @return kExit to end the scene, kContinue otherwise.
     */
    virtual tSystemReturn Run(EngineView<Components...>* engine,
                              SceneView<Components...>* scene) = 0;

    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    virtual const std::string& GetName() const = 0;

    /**
     * Whether this system only draws. Draw systems still run while their scene is paused by an
     * overlay, so they must not change any game state.
     * @return True for draw systems, false otherwise.
     */
    virtual bool IsDrawSystem() const { return false; }
};

/**
 * Owns the systems of a scene and runs them in the order they were added.
 */
template <typename... Components>
class SystemManager {
public:
    /**
     * Run every system once, stopping early if a system requests exit.
     * @param engine The engine view passed to each system.
     * @param scene The scene passed to each system.
     * @return kExit if a system requested exit, kContinue otherwise.
     */
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        for (auto& system : mSystems) {
            if (system->Run(engine, scene) == kExit) {
                std::cout << system->GetName() << " requested exit from system manager\n";
                return kExit;
            }
        }
        return kContinue;
    }

    /**
     * Run only the draw systems once, in the order they were added.
     * @param engine The engine view passed to each system.
     * @param scene The scene passed to each system.
     */
    void Draw(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        for (auto& system : mSystems) {
            if (system->IsDrawSystem()) system->Run(engine, scene);
        }
    }

    /**
     * Add a system to run after the existing systems. The manager takes ownership.
     * @param system The system to add.
     */
    void AddSystem(std::unique_ptr<System<Components...>>&& system) {
        mSystems.push_back(std::move(system));
    }

    /**
     * Remove all systems.
     */
    void ClearSystems() { mSystems.clear(); }

private:
    std::vector<std::unique_ptr<System<Components...>>> mSystems;
};

}  // namespace ECSEngine
