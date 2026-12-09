#pragma once

#include <cmath>
#include <vector>

#include "AnimationSetComponent.h"
#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "LocationComponent.h"
#include "ProjectileComponent.h"
#include "ShooterComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

const int kProjectileFrameDuration = 4;  // engine frames per projectile animation frame

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Spawns a projectile for every shooter that requested a shot this frame
 */
template <typename... Components>
class ShootSystem : public System<Components...> {
public:
    /**
     * Create the shoot system.
     * @param boltAnimation The looping animation used for basic bolts.
     * @param heavyAnimation The looping animation used for heavy shots.
     */
    ShootSystem(Animation boltAnimation, Animation heavyAnimation)
        : mBoltAnimation(boltAnimation), mHeavyAnimation(heavyAnimation) {}

    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("ShootSystem");
        return name;
    }

    /**
     * Spawn the projectiles requested through ShooterComponent::fire
     * @param engine The engine view used to access the sound manager.
     * @param scene The scene view used to access the entity manager
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // only player has the shooter component
        auto& shooters = em.template GetComponentStorage<ShooterComponent>();

        for (size_t i = 0; i < shooters.mStorage.size(); ++i) {
            if (shooters.valid(i) == false) {
                continue;
            }

            auto& shooter = shooters[i];
            auto shooterId = shooter.entityId;

            if (shooter.fire == tShot::kNone) {
                continue;
            }

            const ShotDef& def = shooter.fire == tShot::kHeavy ? kHeavyShot : kBoltShot;
            Animation animation = shooter.fire == tShot::kHeavy ? mHeavyAnimation : mBoltAnimation;
            shooter.fire = tShot::kNone;

            if (!em.template HasComponent<LocationComponent>(shooterId)) {
                continue;
            }

            float length = std::sqrt(shooter.aim.x * shooter.aim.x + shooter.aim.y * shooter.aim.y);
            if (length == 0) {
                continue;
            }
            Point2D direction(shooter.aim.x / length, shooter.aim.y / length);

            // copy, since adding a LocationComponent below can move the storage
            Point2D bulletSpawn = em.template GetComponent<LocationComponent>(shooterId).loc;
            if (em.template HasComponent<CollisionComponent>(shooterId)) {
                // fire from the center of the shooter's body
                Rect box = em.template GetComponent<CollisionComponent>(shooterId).collisionBox;
                bulletSpawn.x += box.topLeft.x + box.width / 2;
                bulletSpawn.y += box.topLeft.y + box.height / 2;
            }
            bulletSpawn.x -= def.size / 2;
            bulletSpawn.y -= def.size / 4;

            engine->GetSoundManager().GetSound("playerShoot").play();

            auto bulletId = em.CreateEntity("bullet");
            em.AddComponent(bulletId, LocationComponent{bulletSpawn});
            em.AddComponent(bulletId, MovementComponent{Point2D(direction.x * def.speed,
                                                                direction.y * def.speed - 1.f)});
            em.AddComponent(bulletId, GravityComponent(Point2D(0.f, def.gravity)));
            SpriteComponent bulletSprite{animation.first, {{0, 0}, def.size, def.size / 2}, true};
            bulletSprite.firstFrame = animation.first;
            bulletSprite.frameCount = animation.count;
            bulletSprite.frameDuration = kProjectileFrameDuration;
            em.AddComponent(bulletId, bulletSprite);

            CollisionComponent bulletC{};
            bulletC.projectile = 1;
            float hitOffset = (def.size - def.hitSize) / 2;
            bulletC.collisionBox = {{hitOffset, hitOffset / 2}, def.hitSize, def.hitSize / 2};
            bulletC.previousCollisionBox = bulletC.collisionBox;
            bulletC.previousCollisionBox.topLeft += bulletSpawn;
            em.AddComponent(bulletId, bulletC);
            em.AddComponent(bulletId,
                            ProjectileComponent{bulletId, def.damage, def.aoeRadius, def.lifetime});
        }

        return kContinue;
    }

private:
    Animation mBoltAnimation;   // Animation for basic bolts
    Animation mHeavyAnimation;  // Animation for heavy shots
};

}  // namespace ECSEngine
