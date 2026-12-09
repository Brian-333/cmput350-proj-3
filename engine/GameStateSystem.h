#pragma once

#include <functional>
#include <utility>

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "HealthComponent.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "LocationComponent.h"
#include "ScoreComponent.h"

namespace ECSEngine {

// Written with help of Claude Code (Claude Opus 5.5).
// Prompt: "For the end screen, show total time taken and score". Covers tRunStats, the frame
// counter, Stats(), and the tEndAction callbacks below.
/**
 * How a level went, passed to the lose and win actions.
 */
struct tRunStats {
    int frames = 0;  // Frames the level ran, not counting time spent paused
    int score = 0;   // The player's score when the level ended
};

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Watches the gameplay scene and pushes the pause, game over, and win scenes.
 */
template <typename... Components>
class GameStateSystem : public System<Components...> {
public:
    using tStateAction = std::function<void(EngineView<Components...>*)>;
    using tEndAction = std::function<void(EngineView<Components...>*, const tRunStats&)>;

    /**
     * Create the game state system.
     * @param onPause Run when the player presses Escape.
     * @param onLose Run once when the player's health reaches 0, with the level's stats.
     * @param onWin Run once when the player reaches the exit, with the level's stats.
     */
    GameStateSystem(tStateAction onPause, tEndAction onLose, tEndAction onWin)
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

        // Only runs while the scene is updating, so time spent paused is not counted
        if (!mEnded) ++mFrames;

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
                    mOnLose(engine, Stats(em, playerId));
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
                    mOnWin(engine, Stats(em, playerId));
                    break;
                }
            }
        }

        return kContinue;
    }

private:
    /**
     * Collect the stats of the level so far.
     * @param em The entity manager of the scene.
     * @param playerId The player, whose ScoreComponent (if any) holds the score.
     * @return The stats.
     */
    tRunStats Stats(EntityManager<Components...>& em, EntityID playerId) const {
        tRunStats stats;
        stats.frames = mFrames;
        if (em.template HasComponent<ScoreComponent>(playerId)) {
            stats.score = em.template GetComponent<ScoreComponent>(playerId).score;
        }
        return stats;
    }

    tStateAction mOnPause;
    tEndAction mOnLose;
    tEndAction mOnWin;
    bool mEnded = false;  // Set once the lose or win scene has been pushed
    int mFrames = 0;      // Frames this level has run (not paused)
};

}  // namespace ECSEngine
