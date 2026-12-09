# CMPUT 350 Project 3

A single-player 2D side-scrolling platformer built on our C++/SFML ECS engine. The player is a
wizard who shoots magic bolts at enemies that chase them, fighting through the level to reach the exit.

- **Due:** December 8, 11:59pm (confirm the year/date on Canvas; the handout says 2025)
- **Must compile without warnings and run on the lab machines**
- Implementation notes, team contributions, and AI disclosure: [ABOUT.TXT](ABOUT.TXT)
- AI transcript log: [AI_LOG.md](AI_LOG.md)

## Game

Main menu → level → reach the exit portal to win. Enemies chase the player and deal contact/melee
damage, and swarms of wraiths flock through the sky and dive at the player. The player shoots them with magic bolts. Losing all health sends you to the game over screen
(retry or return to menu). `Esc` pauses at any time.

## Building and Running

```bash
cmake --preset debug
cmake --build build
cd build/platformer
./platformer -path ../assets/
```

Assets are copied into the build directory at configure time, so re-run `cmake` after adding assets.

### Lab machine notes

- GCC 9.4 has partial C++20 support: avoid `std::format`, `std::ranges`, `std::span`, `<numbers>`.
- Write shaders as GLSL `#version 120` or `130` and test them on a lab machine early.
- Run valgrind on a lab machine before submitting.

## Controls

| Action | Input |
| --- | --- |
| Move | `A` / `D` |
| Jump | `W` / `Space` |
| Dash | `Left Shift` |
| Aim and shoot | Arrow keys (two adjacent keys for diagonals) |
| Pause | `Esc` |

## Engine Notes

### Scenes

- The engine runs the scene on top of the stack. Push/pop requests are applied between frames, never while a scene is running.
- The pause scene draws over gameplay, and gameplay stops updating underneath it. The menu and game over scenes cover the whole screen.
- Systems change scenes through `EngineView` (`MakeScene`, `AddScene`, `PopScene`).

### Gameplay system order

1. `CollisionLateSystem` (store previous positions)
2. `InputSystem` (movement, jump, dash, aim)
3. `ShootSystem` (spawn projectiles)
4. `EnemyAISystem`
5. `GravitySystem`
6. `MovementSystem`
7. `CollisionSystem`
8. `DamageSystem` (projectile hits, contact damage, death)
9. `ParticleSystem`
10. `AnimationSystem`
11. `CameraSystem`
12. `SceneTransitionSystem` (pause, game over, exit portal)
13. `SpriteSystem`
14. HUD

## Requirements Checklist

### Engine
- [x] `Scene.h`: `SceneView` / `ECSScene`, each scene with its own Entity, System, Shader, and Window managers
- [x] `ECSEngine` reduced to a scene stack (`GetScene`, `MakeScene`, `AddScene`, `PopScene`), returns when all scenes are done, calls `display()`
- [x] Systems can push/pop scenes through a clear API (`MenuSystem` / `GameStateSystem` callbacks call `AddScene` / `PopScene` on `EngineView`)
- [x] Every system uses `Run(EngineView*, SceneView*)`
- [x] `ShaderManager` (`RegisterShader`, `GetShader`)
- [x] `SpriteManager` packs all sprites into one sprite sheet; `GetTexture()`
- [x] `SpriteComponent` stores layer, shader, and animation data
- [x] `SpriteSystem` draws with an `sf::VertexArray`, supports parallax, shaders, and animation
- [ ] Particles
- [ ] Project 2 feedback fixed

### Game
- [x] 3+ scenes: main menu, gameplay, pause (plus game over and win)
- [ ] 2+ shaders applied to a subset of objects (1 of 2: `damaged.frag` flashes hurt player/enemies)
- [x] 3+ parallax layers (far background layer 32, near background layer 96, terrain layer 128)
- [ ] Animated sprites (`SpriteSystem` supports it, but no entity sets `frameCount` yet)
- [ ] 5+ minutes of gameplay with a clear start, goal, and end

### Submission
- [ ] Zero warnings; builds and runs on a lab machine (zero warnings on macOS; not yet tested on a lab machine)
- [ ] All APIs documented, including resource lifetimes (how long returned references/pointers stay valid)
- [ ] ABOUT.TXT: notes, what each member did, AI disclosure and reflection, other sources
- [ ] AI-generated code marked in comments with the prompt used
- [ ] AI_LOG.md complete
- [ ] Google Slides link emailed to the professor by midnight before the presentation (5 min)

## Rubric

| Points | Item |
| --- | --- |
| 10 | In-class presentation |
| 25 | Improved sprite system |
| 25 | Updated ECS engine and scenes |
| 10 | System manager |
| 15 | Gameplay |
| 15 | Documentation and compilation |
| 15 | Bonus: (1) above and beyond, (2) scenes as full views |

## AI Usage

A reflection covering all AI usage is in [ABOUT.TXT](ABOUT.TXT).

### Damon

**Tool:** Claude (Opus 5.5), 2026-12-05

**Prompt:**

> Can you do all these short tasks for me so that i dont have to make the component file from scratch and attach it? you can add this as ai usage in the readme under my name with a prompt.

The "short tasks" were the shooting setup Claude had described earlier in the same chat: a
`ShooterComponent` (aim, charge, diagonal grace, cooldown, fire request), an `enum class tShot`,
and a `ShotDef` struct for projectile tuning, plus arrow-key aiming with hold-to-charge in
`InputSystem`.

**Code produced:**

- `engine/ShooterComponent.h`: `tShot`, `ShotDef`, `kBoltShot` / `kHeavyShot`, `ShooterComponent`
- `engine/InputSystem.h`: shot constants; the aiming and charging block (marked with comments);
  Escape check changed to trigger on press instead of hold
- `platformer/main.cpp`: `ShooterComponent` included, added to `COMPONENTS`, and given to the player

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> incorporate this into what i currently have, no need for long comments

"This" was the projectile spawn code Claude had shown for `ShootSystem`, to be merged into the
loop Damon had started writing.

**Code produced:**

- `engine/ShootSystem.h`: body of the shooter loop (pick `ShotDef` and sprite, reset `fire`,
  normalize aim, spawn the bullet centered on the player with Location, Movement, Gravity, and
  Sprite components), `kShooterHalfSize`; fixed `!shooter.fire == tShot::kNone` and an `am` typo
- `engine/ShooterComponent.h`: `entityId` field
- `platformer/main.cpp`: player's `ShooterComponent` given its `entityId`

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> we should make the gravity a little list strict to the projectiles, also they should collide with things that have a collision box and should not pass through (unless its the player)

**Code produced:**

- `engine/ShooterComponent.h`: lower gravity for `kBoltShot` and `kHeavyShot`
- `engine/CollisionComponent.h`: `projectile` flag
- `engine/ShootSystem.h`: bullets get a `CollisionComponent` with `projectile = 1`
- `engine/CollisionSystem.h`: projectiles are removed on hitting a static tile or a non-player
  dynamic entity, and ignore the player and other projectiles

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> Can you place a temp enemy in the world for me

**Code produced:**

- `platformer/main.cpp`: temporary skeleton enemy (Location, Movement, Gravity, Collision,
  Sprite, Health, and Enemy components)

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> take a look at my player enemy collision to see if it is good, if it is good, can you mirror the logic for projectile enemy?

**Code produced:**

- `engine/CollisionSystem.h`: player/enemy collision reworked to handle either entity order, use
  `hp <= 0`, set (not add) knockback, and named constants; projectile/enemy damage and enemy
  death added to the projectile branch
- `engine/HealthSystem.h`: invulnerability countdown
- `engine/ShootSystem.h`: bullets get a `ProjectileComponent` from their `ShotDef`

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> Yes make that input system change to ensure knockback, keep the code style consistent with my current implementations

**Code produced:**

- `engine/HealthComponent.h`: `knockbackFrames`
- `engine/HealthSystem.h`: `knockbackFrames` countdown
- `engine/CollisionSystem.h`: `kPlayerKnockbackFrames`, set on the player when hit
- `engine/InputSystem.h`: speed clamp, friction, and jump cut skipped while knocked back

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> can you finish the menu implementation and systems? don't go over the top with anything it can be barebones for now. Do not deviate from the code style that i have been using

**Code produced:**

- `engine/MenuSystem.h`: runs the action of each key pressed this frame
- `engine/GameStateSystem.h`: Escape pushes the pause scene; player hp reaching 0 pushes the game
  over scene once
- `engine/CollisionSystem.h`: removed the respawn on death (the game over scene handles it)
- `engine/InputSystem.h`: removed the empty Escape check (moved to `GameStateSystem`)
- `platformer/main.cpp`: `AddText`, `MakeTextScene`, and the menu, pause, game over, and win
  scenes; `GameStateSystem` added to the game scene; the game starts on the menu

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> Lets make the win happen for when the player reaches the end rather than all enemies dead, and place a test win box after the first very tall wall the player climbs

**Code produced:**

- `engine/CollisionComponent.h`: `exit` flag
- `engine/GameStateSystem.h`: calls `onWin` once when the player's box overlaps an exit
- `platformer/main.cpp`: temporary exit entity (flag sprite) past the first tall wall

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> Ok lets do it, make sure to keep the same style of code that I have been using rather than do shortcuts that dont make sense

"It" was swapping in the wizard and skeleton sprite strips and animating them, as Claude had
outlined in the same chat.

**Code produced:**

- `engine/AnimationSetComponent.h`: `Animation` and `AnimationSetComponent`
- `engine/AnimationStateSystem.h`: picks the idle, run, or jump animation from movement and contact
- `engine/ShootSystem.h`: projectiles fire from the center of the shooter's collision box
- `platformer/main.cpp`: `RegisterStrip`; wizard player (idle/run/jump) and skeleton walk
  animations, both drawn at 160x160 with body-sized collision boxes

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> Lets improve our projectile, right now the sprite coming out matches the player sprite, we should have an actual projectile.

**Code produced:**

- `platformer/main.cpp`: `RegisterFrames` (any frame size and start position; `RegisterStrip` now
  uses it); bolt and heavy projectile animations from the wizard's `charge_2` / `charge_1` strips
- `engine/ShootSystem.h`: takes projectile animations instead of single sprites; bullets animate
  and are twice as wide as they are tall
- `engine/ShooterComponent.h`: projectile sizes for the new art

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> Ok particle time, when particles die they should explode into a bunch of particles. Lets use fma for this

(Clarified in the same chat: bursts on projectile hits, enemy deaths, and box breaks, with
`std::fma`; SIMD was discussed and dropped.)

**Code produced:**

- `engine/ParticleComponent.h`: `ParticleComponent`, `ParticleBurst`, `ParticleEmitterComponent`
- `engine/ParticleSystem.h`: spawns queued bursts and moves particles with `std::fma`, shrinking and
  removing them as they age
- `engine/CollisionSystem.h`: `BoxCenter` and `RequestBurst`; bursts when a projectile hits a wall
  or entity and when an enemy dies
- `platformer/main.cpp`: particle emitter entity, spark sprite, and `ParticleSystem`

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> particles are showing on the wrong side, also the heavy attack should show a lot more

**Code produced:**

- `engine/SpriteSystem.h`: parallax only applies to layers below 128, so layers above it draw on
  top without being offset
- `engine/CollisionSystem.h`: `RequestHitBurst`; heavy shots burst with 40 particles instead of 8

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> A glowing aura around the player for when they charge their attack (with a shader) would be nice, full brightness when it is fully charged

**Code produced:**

- `assets/shaders/aura.frag`: glowing ring whose brightness follows a `charge` uniform, pulsing
  when fully charged
- `engine/AuraComponent.h`, `engine/AuraSystem.h`: aura entity that follows its owner and sets the
  shader's uniforms from the owner's `ShooterComponent::chargeFrames`
- `platformer/main.cpp`: aura shader registered in the game scene, aura entity, `AuraSystem`

**Tool:** Claude (Opus 5.5), 2026-12-08

**Prompt:**

> also the hitboxes of our projectiles should be smaller than their actual sprites

**Code produced:**

- `engine/ShooterComponent.h`: `ShotDef::hitSize`
- `engine/ShootSystem.h`: projectile collision boxes use `hitSize`, centered in the sprite

**Tool:** Claude (Opus 5.5, using a subagent), 2026-12-08

**Prompt:**

> get a subagent to expand our world. I think more platforming sections requiring the wall jump would be cool in it. Right now it takes about 30 seconds to beat so I think tripling the playtime would be acceptable.

**Content produced:**

- `assets/maps/level_1/terrain.map`: level widened from 181 to 412 columns with four wall-jump
  shafts, two spike chimneys, two dash gaps, five enemy arenas, coins, health pickups, and
  checkpoints; goal moved to the new end (map data only, no code)

## Team

| Area | Owner |
| --- | --- |
| Engine: scenes, managers, sprite system, shaders, particles | Brian |
| Game: player, shooting, enemies, levels, menus | Damon |

## Asset Credits

| Asset | Used for | Source | License |
| --- | --- | --- | --- |
| Free Wizard Sprite Sheets Pixel Art (3 wizards: idle, walk, run, jump, 2 attacks, charge, special, hurt, dead; 128 px tall) | Player wizard | [CraftPix](https://craftpix.net/freebies/free-wizard-sprite-sheets-pixel-art/) | [CraftPix freebie license](https://craftpix.net/file-licenses/) |
| Free Skeleton Pixel Art Sprite Sheets (sword, spear, and archer skeletons: walk, run, 3 attacks, protect, hurt, dead; 128 px tall) | Melee enemies | [CraftPix](https://craftpix.net/freebies/free-skeleton-pixel-art-sprite-sheets/) | [CraftPix freebie license](https://craftpix.net/file-licenses/) |
| Free Execution Grounds 2D Platformer Tileset (ground, brick, and bridge tiles, 2 parallax background layers, props, crate, barrel, spikes, pickups) | Level tiles, backgrounds, destructibles, pickups | [CraftPix](https://craftpix.net/freebies/free-execution-grounds-2d-platformer-tileset/) | [CraftPix freebie license](https://craftpix.net/file-licenses/) |
| Free Wraith Tiny Style 2D Sprites (3 wraith variants: idle, walking, attacking, casting spells, taunt, hurt, dying; separate 520x420 PNG frames) | Flocking sky swarm | [CraftPix](https://craftpix.net/freebies/free-wraith-tiny-style-2d-sprites/) | [CraftPix freebie license](https://craftpix.net/file-licenses/) |
| `spritesheet-*-default.png`, `.ogg` sounds directly in `assets/` | Placeholder art and SFX | Kenney (kenney.nl) | CC0 |
| `assets/new_sfx/` (`grunt.ogg`, `jumpswoosh.ogg`, `shimmer_1.ogg`, `skeleton.ogg`) | Player hurt, jump, shoot, and enemy hit sounds | [Pixabay Sound Effects](https://pixabay.com/sound-effects) | [Pixabay Content License](https://pixabay.com/service/license-summary/) |
| `DejaVuSans.ttf` | Menu and HUD text | [DejaVu Fonts](https://dejavu-fonts.github.io/) | Free license (Bitstream Vera derivative) |


The CraftPix freebie license allows use in personal and commercial games, and attribution is not required
(we credit them anyway). The art files themselves must not be redistributed or resold, so keep the repo
private and commit only the PNGs the game actually loads, never the PSD/AI/EPS source files.
