#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "ECSEngine.h"
#include "CollisionComponent.h"
#include "FlockComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

// Written with help of Claude Code (Claude Opus 5.5).
// Prompts: "Create flocking system using the formula 0.3(match)+0.4(target)+0.3(flee)" and
// "Change the flocknig system so it can be used for any entity".
/**
 * Steers every entity with a FlockComponent, whatever else it is (enemy, pick-up, decoration).
 * Each frame a boid's desired direction is
 *
 *     matchWeight * match + targetWeight * target + fleeWeight * flee   (0.3 / 0.4 / 0.3 default)
 *
 * where each term is a unit vector (or zero if it does not apply):
 * - match: the average velocity of flock mates within neighbourRadius (alignment)
 * - target: towards the target entity's center plus targetOffset, if the boid has a target
 * - flee: away from flock mates within fleeRadius, closer ones pushing harder (separation)
 *
 * Distances use each entity's center: the center of its collision box if it has one, else of its
 * sprite bounds, else its location. So boids and targets of any size line up.
 *
 * The boid's velocity then turns towards that direction at maxSpeed by turnRate. All boids are
 * steered from last frame's positions and velocities, so the update order does not matter.
 *
 * Neighbours are found with a uniform spatial hash grid rebuilt every frame. The cell size is the
 * largest neighbourRadius, so only the 3x3 cells around a boid need to be searched, which keeps
 * the cost close to linear in the number of boids. Add this system before the MovementSystem.
 */
template <typename... Components>
class FlockSystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("FlockSystem");
        return name;
    }

    /**
     * Steer every boid and write the result into its MovementComponent velocity.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // Gather the boids
        mBoids.clear();
        float cellSize = 1.f;
        for (const Entity& entity : em) {
            EntityID id = entity.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<FlockComponent>(id) ||
                !em.template HasComponent<LocationComponent>(id) ||
                !em.template HasComponent<MovementComponent>(id)) {
                continue;
            }
            const auto& flock = em.template GetComponent<FlockComponent>(id);
            mBoids.push_back({id, Center(em, id),
                              em.template GetComponent<MovementComponent>(id).velocity, &flock});
            cellSize = std::max(cellSize, flock.neighbourRadius);
        }
        if (mBoids.empty()) return kContinue;

        // Bucket them into the grid
        mGrid.clear();
        for (std::size_t i = 0; i < mBoids.size(); ++i) {
            mGrid[CellKey(CellOf(mBoids[i].pos.x, cellSize), CellOf(mBoids[i].pos.y, cellSize))]
                .push_back(i);
        }

        // Steer each boid using last frame's state
        mNewVelocities.resize(mBoids.size());
        for (std::size_t i = 0; i < mBoids.size(); ++i) {
            const Boid& boid = mBoids[i];
            const FlockComponent& flock = *boid.flock;

            Point2D matchSum{0, 0};
            Point2D fleeSum{0, 0};
            int matchCount = 0;
            int cx = CellOf(boid.pos.x, cellSize);
            int cy = CellOf(boid.pos.y, cellSize);
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    auto cell = mGrid.find(CellKey(cx + dx, cy + dy));
                    if (cell == mGrid.end()) continue;
                    for (std::size_t j : cell->second) {
                        if (j == i || mBoids[j].flock->flockID != flock.flockID) continue;
                        Point2D away = boid.pos - mBoids[j].pos;
                        float dist = Length(away);
                        if (dist < flock.neighbourRadius) {
                            matchSum += mBoids[j].vel;
                            ++matchCount;
                        }
                        if (dist < flock.fleeRadius) {
                            // Closer flock mates push harder; boids on top of each other get a
                            // fixed sideways push so they still separate
                            fleeSum += dist > 0.001f ? (1.f / (dist * dist)) * away
                                                     : Point2D{i < j ? -1.f : 1.f, 0.f};
                        }
                    }
                }
            }

            Point2D match = matchCount > 0 ? Normalized(matchSum) : Point2D{0, 0};
            Point2D flee = Normalized(fleeSum);
            Point2D target{0, 0};
            if (flock.hasTarget && em.IsValid(flock.targetEntityID) &&
                em.template HasComponent<LocationComponent>(flock.targetEntityID)) {
                target = Normalized(Center(em, flock.targetEntityID) + flock.targetOffset -
                                    boid.pos);
            }

            Point2D desired = flock.matchWeight * match + flock.targetWeight * target +
                              flock.fleeWeight * flee;
            Point2D desiredVel = flock.maxSpeed * Normalized(desired);
            Point2D vel = boid.vel + flock.turnRate * (desiredVel - boid.vel);
            float speed = Length(vel);
            if (speed > flock.maxSpeed) vel = (flock.maxSpeed / speed) * vel;
            mNewVelocities[i] = vel;
        }

        for (std::size_t i = 0; i < mBoids.size(); ++i) {
            em.template GetComponent<MovementComponent>(mBoids[i].id).velocity = mNewVelocities[i];
        }
        return kContinue;
    }

private:
    struct Boid {
        EntityID id;
        Point2D pos;
        Point2D vel;
        const FlockComponent* flock;
    };

    /**
     * The center of an entity in world coordinates: of its collision box, else of its sprite
     * bounds, else its location.
     * @param em The entity manager holding the entity.
     * @param id The entity, which must have a LocationComponent.
     * @return The center.
     */
    static Point2D Center(EntityManager<Components...>& em, EntityID id) {
        Point2D loc = em.template GetComponent<LocationComponent>(id).loc;
        const Rect* box = nullptr;
        if (em.template HasComponent<CollisionComponent>(id)) {
            box = &em.template GetComponent<CollisionComponent>(id).collisionBox;
        } else if (em.template HasComponent<SpriteComponent>(id)) {
            box = &em.template GetComponent<SpriteComponent>(id).bounds;
        }
        if (box == nullptr) return loc;
        return {loc.x + box->topLeft.x + box->width / 2, loc.y + box->topLeft.y + box->height / 2};
    }

    static float Length(const Point2D& v) { return std::sqrt(v.x * v.x + v.y * v.y); }

    // Unit vector in the direction of v, or zero if v is (nearly) zero
    static Point2D Normalized(const Point2D& v) {
        float len = Length(v);
        return len > 0.0001f ? (1.f / len) * v : Point2D{0, 0};
    }

    static int CellOf(float coord, float cellSize) {
        return static_cast<int>(std::floor(coord / cellSize));
    }

    static std::int64_t CellKey(int x, int y) {
        return (static_cast<std::int64_t>(x) << 32) ^
               static_cast<std::int64_t>(static_cast<std::uint32_t>(y));
    }

    // Kept between frames so their memory is reused
    std::vector<Boid> mBoids;
    std::vector<Point2D> mNewVelocities;
    std::unordered_map<std::int64_t, std::vector<std::size_t>> mGrid;
};

}  // namespace ECSEngine
