#pragma once

#include <cmath>
#include <vector>

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "LocationComponent.h"
#include "ProjectileComponent.h"
#include "ShooterComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

/**
 * Spawns a projectile for every shooter that requested a shot this frame
 */
template <typename... Components>
class ShootSystem : public System<Components...> {
public:
    /**
     * Create the shoot system.
     * @param boltSprite The sprite used for basic bolts.
     * @param heavySprite The sprite used for heavy shots.
     */
    ShootSystem(SpriteID boltSprite, SpriteID heavySprite)
        : mBoltSprite(boltSprite), mHeavySprite(heavySprite) {}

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
     * @param scene The scene view used to access the entity manager
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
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
            SpriteID sprite = shooter.fire == tShot::kHeavy ? mHeavySprite : mBoltSprite;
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
            bulletSpawn.y -= def.size / 2;

            auto bulletId = em.CreateEntity("bullet");
            em.AddComponent(bulletId, LocationComponent{bulletSpawn});
            em.AddComponent(bulletId, MovementComponent{Point2D(direction.x * def.speed,
                                                                direction.y * def.speed)});
            em.AddComponent(bulletId, GravityComponent(Point2D(0.f, def.gravity)));
            em.AddComponent(bulletId, SpriteComponent{sprite, {{0, 0}, def.size, def.size}, true});

            CollisionComponent bulletC{};
            bulletC.projectile = 1;
            bulletC.collisionBox = {{0, 0}, def.size, def.size};
            bulletC.previousCollisionBox = bulletC.collisionBox;
            bulletC.previousCollisionBox.topLeft += bulletSpawn;
            em.AddComponent(bulletId, bulletC);
            em.AddComponent(bulletId,
                            ProjectileComponent{bulletId, def.damage, def.aoeRadius, def.lifetime});
        }

        return kContinue;
    }

private:
    SpriteID mBoltSprite;   // Sprite for basic bolts
    SpriteID mHeavySprite;  // Sprite for heavy shots
};

}  // namespace ECSEngine
