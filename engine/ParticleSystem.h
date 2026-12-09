#pragma once

#include <cmath>
#include <random>
#include <vector>

#include "ECSEngine.h"
#include "LocationComponent.h"
#include "ParticleComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

const float kParticleTimeStep = 1.f;   // Frames per update
const float kParticleGravity = 0.25f;  // Downward acceleration per frame
const float kParticleSize = 12.f;
const int kParticleMinLifetime = 20;
const int kParticleMaxLifetime = 40;
const int kParticleLayer = 150;  // Drawn above the gameplay layer

// Written with help of Claude; prompts in README "AI Usage".
/**
 * Spawns requested particle bursts, then moves, shrinks, and removes particles.
 */
template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    /**
     * Create the particle system.
     * @param particleSprite The sprite drawn for every particle.
     */
    explicit ParticleSystem(SpriteID particleSprite) : mParticleSprite(particleSprite) {}

    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    /**
     * Spawn the queued bursts and update every particle.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // spawn queued bursts
        auto& emitters = em.template GetComponentStorage<ParticleEmitterComponent>();
        for (std::size_t i = 0; i < emitters.mStorage.size(); ++i) {
            if (emitters.valid(i) == false) {
                continue;
            }

            auto& emitter = emitters[i];
            for (const ParticleBurst& burst : emitter.bursts) {
                SpawnBurst(em, burst);
            }
            emitter.bursts.clear();
        }

        // move, shrink, and expire particles
        auto& particles = em.template GetComponentStorage<ParticleComponent>();
        std::vector<EntityID> removeParticles;

        for (std::size_t i = 0; i < particles.mStorage.size(); ++i) {
            if (particles.valid(i) == false) {
                continue;
            }

            auto& particle = particles[i];
            auto particleId = particle.entityId;

            if (!em.template HasComponent<LocationComponent>(particleId) ||
                !em.template HasComponent<SpriteComponent>(particleId)) {
                continue;
            }

            auto& location = em.template GetComponent<LocationComponent>(particleId);
            auto& sprite = em.template GetComponent<SpriteComponent>(particleId);

            // v += g * dt, then p += v * dt, each as one fused multiply-add
            particle.velocity.y =
                std::fma(kParticleGravity, kParticleTimeStep, particle.velocity.y);
            location.loc.x = std::fma(particle.velocity.x, kParticleTimeStep, location.loc.x);
            location.loc.y = std::fma(particle.velocity.y, kParticleTimeStep, location.loc.y);

            particle.lifetime--;
            if (particle.lifetime <= 0) {
                removeParticles.push_back(particleId);
                continue;
            }

            // shrink toward the particle's center as it ages
            float life =
                static_cast<float>(particle.lifetime) / static_cast<float>(particle.maxLifetime);
            float size = particle.startSize * life;
            float offset = (particle.startSize - size) / 2;
            sprite.bounds = {{offset, offset}, size, size};
        }

        for (std::size_t i = 0; i < removeParticles.size(); ++i) {
            em.RemoveEntity(removeParticles[i]);
        }

        return kContinue;
    }

private:
    /**
     * Create the particles of one burst, flying out in random directions.
     * @param em The entity manager to create the particles in.
     * @param burst Where, how many, and how fast.
     */
    void SpawnBurst(EntityManager<Components...>& em, const ParticleBurst& burst) {
        const float kTwoPi = 6.2831853f;
        std::uniform_real_distribution<float> angleDist(0.f, kTwoPi);
        std::uniform_real_distribution<float> speedDist(0.3f * burst.speed, burst.speed);
        std::uniform_int_distribution<int> lifetimeDist(kParticleMinLifetime, kParticleMaxLifetime);

        for (int n = 0; n < burst.count; ++n) {
            float angle = angleDist(mRng);
            float speed = speedDist(mRng);
            int lifetime = lifetimeDist(mRng);

            Point2D spawn(burst.position.x - kParticleSize / 2,
                          burst.position.y - kParticleSize / 2);
            auto particleId = em.CreateEntity("particle");
            em.AddComponent(particleId, LocationComponent{spawn});

            SpriteComponent sprite{mParticleSprite, {{0, 0}, kParticleSize, kParticleSize}, true};
            sprite.layer = kParticleLayer;
            em.AddComponent(particleId, sprite);

            em.AddComponent(particleId, ParticleComponent{particleId,
                                                          Point2D(std::cos(angle) * speed,
                                                                  std::sin(angle) * speed),
                                                          lifetime, lifetime, kParticleSize});
        }
    }

    SpriteID mParticleSprite;
    std::mt19937 mRng{std::random_device{}()};  // seeded once, from <random>
};

}  // namespace ECSEngine
