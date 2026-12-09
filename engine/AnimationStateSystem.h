#pragma once

#include <cmath>

#include "AnimationSetComponent.h"
#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

const float kRunAnimationSpeed = 1.f;  // horizontal speed above which the run animation plays

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Picks the idle, run, or jump animation for each entity with an AnimationSetComponent.
 */
template <typename... Components>
class AnimationStateSystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("AnimationStateSystem");
        return name;
    }

    /**
     * Switch each entity's sprite animation when its movement state changes.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& animationSets = em.template GetComponentStorage<AnimationSetComponent>();

        for (std::size_t i = 0; i < animationSets.mStorage.size(); ++i) {
            if (animationSets.valid(i) == false) {
                continue;
            }

            auto& animationSet = animationSets[i];
            auto animatedId = animationSet.entityId;

            if (!em.template HasComponent<SpriteComponent>(animatedId) ||
                !em.template HasComponent<MovementComponent>(animatedId) ||
                !em.template HasComponent<CollisionComponent>(animatedId)) {
                continue;
            }

            auto& sprite = em.template GetComponent<SpriteComponent>(animatedId);
            auto& movement = em.template GetComponent<MovementComponent>(animatedId);
            auto& collision = em.template GetComponent<CollisionComponent>(animatedId);

            Animation next = animationSet.idle;
            if (collision.onGround == 0) {
                next = animationSet.jump;
            } else if (std::abs(movement.velocity.x) > kRunAnimationSpeed) {
                next = animationSet.run;
            }

            // only restart the animation when it changes, and start it from its first frame
            if (sprite.firstFrame != next.first) {
                sprite.firstFrame = next.first;
                sprite.frameCount = next.count;
                sprite.textureID = next.first;
                sprite.frameTimer = 0;
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
