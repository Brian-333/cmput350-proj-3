#pragma once

#include <vector>

#include "AnimationSetComponent.h"
#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "FlockComponent.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "ParticleComponent.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// Written with help of Claude Code (Claude Opus 5.5).
// Prompt: "Change it so that the boxes are breakable and create coins the slowly flock towards
// the player" (the CollisionSystem marks hit tiles as broken; this system removes them).
/**
 * Removes breakable tiles that a projectile hit this frame (CollisionComponent::broken, set by the
 * CollisionSystem) and drops coins in their place. The coins pop up out of the tile, then slowly
 * flock towards the player, and the player collects them for score like any other coin.
 * Add this system right after the CollisionSystem.
 */
template <typename... Components>
class BreakableSystem : public System<Components...> {
public:
    /**
     * Create the system.
     * @param coinAnimation The spinning coin animation (consecutive SpriteIDs).
     * @param coinsPerBreak How many coins each broken tile drops.
     */
    explicit BreakableSystem(Animation coinAnimation, int coinsPerBreak = 3)
        : mCoinAnimation(coinAnimation), mCoinsPerBreak(coinsPerBreak) {}

    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("BreakableSystem");
        return name;
    }

    /**
     * Remove every broken tile and drop coins where it was.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // Collect first, so entities are never created or removed during the iteration
        std::vector<EntityID> broken;
        for (const Entity& entity : em) {
            EntityID id = entity.GetID();
            if (em.IsValid(id) && em.template HasComponent<CollisionComponent>(id) &&
                em.template GetComponent<CollisionComponent>(id).broken == 1) {
                broken.push_back(id);
            }
        }
        if (broken.empty()) return kContinue;

        EntityID playerId = 0;
        bool foundPlayer = FindPlayer(em, playerId);

        for (EntityID id : broken) {
            // the collision box of a static tile is already in world coordinates
            Rect box = em.template GetComponent<CollisionComponent>(id).previousCollisionBox;
            Point2D center{box.topLeft.x + box.width / 2, box.topLeft.y + box.height / 2};
            em.RemoveEntity(id);

            RequestBurst(em, center, 12, 3.f);
            for (int i = 0; i < mCoinsPerBreak; ++i) {
                SpawnCoin(em, center, i, foundPlayer, playerId);
            }
        }
        return kContinue;
    }

private:
    static constexpr float kCoinSize = 40.f;
    static constexpr int kCoinFlock = 2;  // Flock ID shared by all dropped coins

    /**
     * Create one coin that pops out of a broken tile and flocks towards the player.
     * @param em The entity manager of the scene.
     * @param center Center of the broken tile in world coordinates.
     * @param index Which of the tile's coins this is, used to spread them out.
     * @param hasPlayer Whether a player was found to flock towards.
     * @param playerId The player, if hasPlayer.
     */
    void SpawnCoin(EntityManager<Components...>& em, Point2D center, int index, bool hasPlayer,
                   EntityID playerId) {
        Point2D loc{center.x - kCoinSize / 2, center.y - kCoinSize / 2};
        // fan the coins out sideways and upwards; the flock then slowly turns them to the player
        float spread = static_cast<float>(index) - static_cast<float>(mCoinsPerBreak - 1) / 2.f;

        EntityID coin = em.CreateEntity("coin");
        em.AddComponent(coin, LocationComponent{loc});
        em.AddComponent(coin, MovementComponent{{spread * 2.f, -4.f}});

        SpriteComponent sprite{mCoinAnimation.first, {{0, 0}, kCoinSize, kCoinSize}, true};
        sprite.firstFrame = mCoinAnimation.first;
        sprite.frameCount = mCoinAnimation.count;
        sprite.frameDuration = 6;
        em.AddComponent(coin, sprite);

        // dynamic and collectable, so the player picks it up; it flies through tiles so it can
        // always reach the player
        CollisionComponent c{};
        c.collectable = 1;
        c.ignoresTiles = 1;
        c.collisionBox = {{4, 4}, kCoinSize - 8, kCoinSize - 8};
        c.previousCollisionBox = c.collisionBox;
        c.previousCollisionBox.topLeft += loc;
        em.AddComponent(coin, c);

        FlockComponent flock = hasPlayer ? FlockComponent{kCoinFlock, playerId}
                                         : FlockComponent{kCoinFlock};
        flock.maxSpeed = 3.f;  // gentle drift towards the player
        flock.turnRate = 0.04f;
        flock.neighbourRadius = 80.f;
        flock.fleeRadius = 36.f;
        em.AddComponent(coin, flock);
    }

    /**
     * Find the player (the entity with an InputComponent).
     * @param em The entity manager of the scene.
     * @param playerId Set to the player if one is found.
     * @return Whether a player was found.
     */
    static bool FindPlayer(EntityManager<Components...>& em, EntityID& playerId) {
        auto& inputs = em.template GetComponentStorage<InputComponent>();
        for (std::size_t i = 0; i < inputs.mStorage.size(); ++i) {
            if (inputs.valid(i)) {
                playerId = inputs[i].entity;
                return true;
            }
        }
        return false;
    }

    /**
     * Queue a particle burst on the scene's particle emitter, if it has one.
     * @param em The entity manager holding the emitter.
     * @param position Center of the burst in world coordinates.
     * @param count Number of particles.
     * @param speed Max starting speed in pixels per frame.
     */
    static void RequestBurst(EntityManager<Components...>& em, Point2D position, int count,
                             float speed) {
        auto& emitters = em.template GetComponentStorage<ParticleEmitterComponent>();
        for (std::size_t i = 0; i < emitters.mStorage.size(); ++i) {
            if (emitters.valid(i)) {
                emitters[i].bursts.push_back({position, count, speed});
                return;
            }
        }
    }

    Animation mCoinAnimation;
    int mCoinsPerBreak;
};

}  // namespace ECSEngine
