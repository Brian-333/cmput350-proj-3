#pragma once

#include "CollisionComponent.h"
#include "ECSEngine.h"
#include "HealthComponent.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "LocationComponent.h"
#include "ShooterComponent.h"

namespace ECSEngine {

const float kMaxRunVelocity = 7;
const float kDashVelocity = 18;
const float kJumpVelocity = 13;
const float kWallJumpVelocity = 7;
const float kGroundRunAcceleration = 1;
const float kAirRunAcceleration = 0.7f;
const int kDashInterval = 60;  // frames between dashes (1 second at 60 fps)
const int kDashFrames = 10;    // frames a dash lasts (gravity off, no speed clamp)
const int kHeavyChargeFrames = 25;   // frames the aim keys must be held for a heavy shot
const int kDiagonalGraceFrames = 6;  // frames a diagonal aim is kept after one key is released
const int kBoltCooldown = 12;        // frames between bolts
const int kHeavyCooldown = 45;       // frames after a heavy shot before the next shot

/**
 * Turns player key input into running, jumping, wall jumping, and dashing.
 */
template <typename... Components>
class InputSystem : public System<Components...> {
public:
    /**
     * Get the name of the system.
     * @return The name of the system.
     */
    const std::string& GetName() const override {
        static std::string name("InputSystem");
        return name;
    }

    /**
     * Update each player's velocity from its held keys and play the jump sound.
     * @param engine The engine view used to access the sound manager.
     * @param scene The scene view used to access the entity manager.
     * @return kContinue to keep the engine running.
     */
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // only the player has an input component so we don't need to iterate all tiles
        auto& inputs = em.template GetComponentStorage<InputComponent>();

        for (std::size_t i = 0; i < inputs.mStorage.size(); ++i) {
            if (inputs.valid(i) == false) {
                continue;
            }

            auto& input = inputs[i];
            auto playerId = input.entity;

            if (!em.template HasComponent<MovementComponent>(playerId) ||
                !em.template HasComponent<CollisionComponent>(playerId)) {
                continue;
            }

            auto& movement = em.template GetComponent<MovementComponent>(playerId);
            auto& collision = em.template GetComponent<CollisionComponent>(playerId);

            bool jumpHeld = input.keydown[Key::Space] || input.keydown[Key::W];
            bool jumpWasHeld = input.lastKeydown[Key::Space] || input.lastKeydown[Key::W];
            bool jumpPressed = jumpHeld && !jumpWasHeld;

            float acceleration =
                collision.onGround == 1 ? kGroundRunAcceleration : kAirRunAcceleration;

            // Pause game (pressed this frame, not held)
            if (input.keydown[Key::Escape] && !input.lastKeydown[Key::Escape]) {
                // TODO: push the pause scene once the scene API exists
            }

            // --- Aiming and shot charging (AI-assisted by Claude, see README "AI Usage") ---
            // Arrow keys aim. Holding builds charge; releasing fires a bolt (tap) or a heavy
            // shot (held). ShootSystem spawns the projectile from shooter.fire.
            if (em.template HasComponent<ShooterComponent>(playerId)) {
                auto& shooter = em.template GetComponent<ShooterComponent>(playerId);

                Point2D held{0.f, 0.f};
                if (input.keydown[Key::Left]) held.x -= 1;
                if (input.keydown[Key::Right]) held.x += 1;
                if (input.keydown[Key::Up]) held.y -= 1;
                if (input.keydown[Key::Down]) held.y += 1;
                bool aiming = held.x != 0 || held.y != 0;

                if (shooter.shotCooldown > 0) shooter.shotCooldown--;
                if (shooter.diagonalGrace > 0) shooter.diagonalGrace--;

                if (aiming) {
                    bool diagonal = held.x != 0 && held.y != 0;
                    if (diagonal) {
                        shooter.aim = held;
                        shooter.diagonalGrace = kDiagonalGraceFrames;
                    } else if (shooter.diagonalGrace == 0) {
                        // keys are rarely released on the same frame, so only drop a
                        // diagonal once the grace period is over
                        shooter.aim = held;
                    }
                    shooter.chargeFrames++;
                } else if (shooter.chargeFrames > 0) {
                    // aim keys were just released: fire
                    if (shooter.shotCooldown == 0) {
                        bool heavy = shooter.chargeFrames >= kHeavyChargeFrames;
                        shooter.fire = heavy ? tShot::kHeavy : tShot::kBolt;
                        shooter.shotCooldown = heavy ? kHeavyCooldown : kBoltCooldown;
                    }
                    shooter.chargeFrames = 0;
                }
            }
            // --- end AI-assisted aiming ---

            if (input.keydown[Key::A]) {
                movement.velocity.x += -acceleration;
            }
            if (input.keydown[Key::D]) {
                movement.velocity.x += acceleration;
            }
            if (jumpPressed && collision.onGround == 1) {
                movement.velocity.y = -kJumpVelocity;
                engine->GetSoundManager().GetSound("playerJump").play();
            } else if (jumpPressed &&
                       collision.onLeftWall == 1) {
                movement.velocity.y = -kJumpVelocity;
                movement.velocity.x = kWallJumpVelocity;
                engine->GetSoundManager().GetSound("playerJump").play();
            } else if (jumpPressed &&
                       collision.onRightWall == 1) {
                movement.velocity.y = -kJumpVelocity;
                movement.velocity.x = -kWallJumpVelocity;
                engine->GetSoundManager().GetSound("playerJump").play();
            }
            // --- Dash (AI-generated by Claude, see README "AI Usage") ---
            // lastDash counts frames since the last dash, capped so it can't overflow
            if (input.lastDash < kDashInterval) {
                input.lastDash++;
            }
            if (input.keydown[Key::LShift] && !input.lastKeydown[Key::LShift] &&
                input.lastDash >= kDashInterval) {
                float direction = 0;
                if (collision.onLeftWall == 1 && collision.onGround == 0) {
                    direction = 1;  // on a wall in the air: dash outward, away from it
                } else if (collision.onRightWall == 1 && collision.onGround == 0) {
                    direction = -1;
                } else if (input.keydown[Key::A]) {
                    direction =
                        -1;  // otherwise dash where the player is pressing (even into a wall)
                } else if (input.keydown[Key::D]) {
                    direction = 1;
                } else if (movement.velocity.x < 0) {
                    direction = -1;  // no key held: dash the way the player is already moving
                } else {
                    direction = 1;
                }

                movement.velocity.x = direction * kDashVelocity;
                movement.velocity.y = 0;  // dashes are left/right only
                input.lastDash = 0;

                // turn gravity off for the dash so it travels in a straight line
                if (em.template HasComponent<GravityComponent>(playerId)) {
                    em.template GetComponent<GravityComponent>(playerId).disabledTimer =
                        kDashFrames;
                }
            }
            // while dashing, skip the run speed clamp and friction below so the dash isn't
            // cancelled
            bool dashing = input.lastDash < kDashFrames;
            // --- end AI-generated dash ---

            // while knocked back, skip the speed clamp, friction, and jump cut so the hit is felt
            bool knockedBack = false;
            if (em.template HasComponent<HealthComponent>(playerId)) {
                knockedBack = em.template GetComponent<HealthComponent>(playerId).knockbackFrames > 0;
            }

            if (!dashing && !knockedBack && movement.velocity.x < -kMaxRunVelocity) {
                movement.velocity.x = -kMaxRunVelocity;
            }
            if (!dashing && !knockedBack && movement.velocity.x > kMaxRunVelocity) {
                movement.velocity.x = kMaxRunVelocity;
            }
            if (!dashing && !knockedBack && !input.keydown[Key::A] && !input.keydown[Key::D]) {
                movement.velocity.x *= 0.8f;
            }
            if (!knockedBack && !jumpHeld && movement.velocity.y < 0) {
                movement.velocity.y *= 0.5f;
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
