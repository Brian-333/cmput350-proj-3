#pragma once

#include <memory>
#include <vector>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

// Written with help of Cursor.
// Prompt: Create the template files from the project spec for the changes
/**
 * The view of the engine that systems use to access shared managers and change scenes.
 * References returned here stay valid until the engine is destroyed.
 */
template <typename... Components>
class EngineView {
public:
    virtual ~EngineView() = default;

    /**
     * Get the sound manager shared by all scenes.
     * @return The sound manager.
     */
    virtual SoundManager& GetSoundManager() = 0;

    /**
     * Get the sprite manager shared by all scenes.
     * @return The sprite manager.
     */
    virtual SpriteManager& GetSpriteManager() = 0;

    /**
     * Get the scene currently running (the top of the scene stack).
     * @return The top scene, or nullptr if there are no scenes.
     */
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;

    /**
     * Create a new empty scene that draws to the engine's window. It does not run until it is
     * passed to AddScene.
     * @return The new scene.
     */
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;

    /**
     * Push a scene onto the stack. The scene starts running next frame.
     * @param scene The scene to push.
     */
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;

    /**
     * Pop the top scene. The scene stops running next frame, so it is safe to call from a system
     * running in that scene.
     */
    virtual void PopScene() = 0;
};

/**
 * The engine. Owns the window, the shared managers, and a stack of scenes, and runs the top scene
 * once per frame.
 */
template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine() = default;

    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }
    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    std::shared_ptr<SceneView<Components...>> GetScene() override {
        if (mScenes.empty()) return nullptr;
        return mScenes.back();
    }

    std::shared_ptr<SceneView<Components...>> MakeScene() override {
        auto ptr = new ECSScene<Components...>(mWindowManager);
        return std::shared_ptr<ECSScene<Components...>>(ptr);
    }

    void AddScene(std::shared_ptr<SceneView<Components...>> scene) override {
        mNewScenes.push_back(scene);
    }

    void PopScene() override { ++mPendingPops; }

private:
    void ApplySceneChanges();
    bool ProcessEvents(SceneView<Components...>& scene);
    void DebugDraw(SceneView<Components...>& scene);

    // Destroyed after the scenes, since scenes hold sprites and sounds that reference these.
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;

    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;
    std::size_t mPendingPops = 0;

    int debug = 0;
};

/**
 * Create the engine and its window, capped at 60 frames per second.
 * @param width The width of the window in pixels.
 * @param height The height of the window in pixels.
 * @param name The title of the window.
 */
template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {
    mWindowManager.GetWindow()->setFramerateLimit(60);
}

/**
 * Run the top scene once per frame until the window closes or every scene is done.
 * Scene pushes and pops requested during a frame are applied before the next frame.
 */
template <typename... Components>
void ECSEngine<Components...>::Run() {
    std::shared_ptr<sf::RenderWindow> window = mWindowManager.GetWindow();
    while (window->isOpen()) {
        ApplySceneChanges();
        if (mScenes.empty()) break;

        std::shared_ptr<SceneView<Components...>> scene = mScenes.back();
        if (!ProcessEvents(*scene)) break;

        // TODO: decide whether scenes below the top keep drawing (e.g. gameplay under pause).
        window->clear();
        if (scene->DoOneFrame(this) == kSceneDone) PopScene();
        if (debug) DebugDraw(*scene);
        window->display();
    }
}

// Written with help of Cursor.
// Prompt: make the step 0 engine changes (input edge detection and stuck keys on scene switch)
/**
 * Apply the pops, then the pushes, requested since the last frame.
 * If a different scene ends up on top, its key states are cleared, since it missed the key
 * presses and releases that went to other scenes while it was not on top.
 */
template <typename... Components>
void ECSEngine<Components...>::ApplySceneChanges() {
    if (mPendingPops == 0 && mNewScenes.empty()) return;
    std::shared_ptr<SceneView<Components...>> oldTop = GetScene();

    for (; mPendingPops > 0 && !mScenes.empty(); --mPendingPops) mScenes.pop_back();
    mPendingPops = 0;
    for (auto& scene : mNewScenes) mScenes.push_back(std::move(scene));
    mNewScenes.clear();

    std::shared_ptr<SceneView<Components...>> newTop = GetScene();
    if (!newTop || newTop == oldTop) return;
    auto& inputs = newTop->GetEntityManager().template GetComponentStorage<InputComponent>();
    for (std::size_t i = 0; i < inputs.mStorage.size(); ++i) {
        if (!inputs.valid(i)) continue;
        inputs[i].keydown.reset();
        inputs[i].lastKeydown.reset();
    }
}

/**
 * Handle window events and copy key presses and releases into every InputComponent of a scene.
 * Each InputComponent's lastKeydown is set to the previous frame's keydown first, so any system
 * in any scene can detect a key press with keydown && !lastKeydown.
 * The grave key (`) toggles debug drawing.
 * @param scene The scene receiving the input.
 * @return False if the window was closed, true otherwise.
 */
template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents(SceneView<Components...>& scene) {
    std::shared_ptr<sf::RenderWindow> window = mWindowManager.GetWindow();
    auto& inputs = scene.GetEntityManager().template GetComponentStorage<InputComponent>();
    for (std::size_t i = 0; i < inputs.mStorage.size(); ++i) {
        if (inputs.valid(i)) inputs[i].lastKeydown = inputs[i].keydown;
    }

    auto setKey = [&](sf::Keyboard::Scancode scancode, bool down) {
        const auto idx = static_cast<std::size_t>(scancode);
        for (std::size_t i = 0; i < inputs.mStorage.size(); ++i) {
            if (!inputs.valid(i)) continue;
            inputs[i].keydown[idx] = down;
        }
    };
    while (const std::optional event = window->pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window->close();
            return false;
        }
        if (const auto* pressed = event->getIf<sf::Event::KeyPressed>()) {
            setKey(pressed->scancode, true);
            if (pressed->scancode == sf::Keyboard::Scan::Grave) {
                debug = 1 - debug;
            }
        }
        if (const auto* released = event->getIf<sf::Event::KeyReleased>()) {
            setKey(released->scancode, false);
        }
    }

    return true;
}

// Written with help of Cursor
/**
 * Draw an outline around the collision box of every entity in a scene.
 * @param scene The scene to draw collision boxes for.
 */
template <typename... Components>
void ECSEngine<Components...>::DebugDraw(SceneView<Components...>& scene) {
    auto& entityManager = scene.GetEntityManager();
    auto& windowManager = scene.GetWindowManager();
    for (const Entity& entity : entityManager) {
        auto id = entity.GetID();
        if (!entityManager.IsValid(id)) continue;
        if (!entityManager.template HasComponent<CollisionComponent>(id)) continue;
        if (!entityManager.template HasComponent<LocationComponent>(id)) continue;
        const auto& collision = entityManager.template GetComponent<CollisionComponent>(id);
        const auto& location = entityManager.template GetComponent<LocationComponent>(id);
        Rect box = collision.collisionBox;
        box.topLeft += location.loc;
        box = windowManager.WorldToWindow(box);
        windowManager.DebugFrameRect(box, 255, 255, 255, 200);
    }
}

}  // namespace ECSEngine
