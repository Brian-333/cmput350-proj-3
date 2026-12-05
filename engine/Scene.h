#pragma once

#include "EntityManager.h"
#include "ShaderManager.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

enum tSceneReturn { kSceneContinue, kSceneDone };

template <typename... Components>
class EngineView;

template <typename... Components>
class ECSEngine;

// Written with help of Cursor.
// Prompt: Create the template files from the project spec for the changes
/**
 * The view of a scene that systems use to access the scene's own managers.
 * References returned here stay valid for as long as the scene is alive, which is at least until
 * the scene is popped from the engine and every shared_ptr to it is released.
 */
template <typename... Components>
class SceneView {
public:
    virtual ~SceneView() = default;

    /**
     * Get the entity manager of this scene.
     * @return The entity manager.
     */
    virtual EntityManager<Components...>& GetEntityManager() = 0;

    /**
     * Get the window manager of this scene. It shares the engine's window but has its own camera.
     * @return The window manager.
     */
    virtual WindowManager& GetWindowManager() = 0;

    /**
     * Get the system manager of this scene.
     * @return The system manager.
     */
    virtual SystemManager<Components...>& GetSystemManager() = 0;

    /**
     * Get the shader manager of this scene.
     * @return The shader manager.
     */
    virtual ShaderManager& GetShaderManager() = 0;

    /**
     * Run every system in this scene once.
     * @param engine The engine running this scene.
     * @return kSceneDone if a system requested exit, kSceneContinue otherwise.
     */
    virtual tSceneReturn DoOneFrame(EngineView<Components...>* engine) = 0;
};

/**
 * A scene with its own entity, system, shader, and window managers.
 * Scenes are created by the engine through EngineView::MakeScene.
 */
template <typename... Components>
class ECSScene : public SceneView<Components...> {
public:
    EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }
    SystemManager<Components...>& GetSystemManager() override { return mSystemManager; }
    ShaderManager& GetShaderManager() override { return mShaderManager; }

    [[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...>* engine) override {
        if (mSystemManager.Run(engine, this) == kExit) return kSceneDone;
        return kSceneContinue;
    }

private:
    template <typename... T>
    friend class ECSEngine;

    /**
     * Create a scene that draws to the same window as the given window manager.
     * @param windowManager The engine's window manager.
     */
    explicit ECSScene(WindowManager& windowManager) : mWindowManager(windowManager.GetWindow()) {}

    EntityManager<Components...> mEntityManager;
    SystemManager<Components...> mSystemManager;
    ShaderManager mShaderManager;
    WindowManager mWindowManager;
};

}  // namespace ECSEngine
