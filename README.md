# CMPUT 350 Project 3

A single-player 2D side-scrolling platformer built on our C++/SFML ECS engine. The player is a
wizard who shoots magic bolts at enemies that chase them, fighting through the level to reach the goal flag.

- **Due:** December 8, 11:59pm
- **Must compile without warnings and run on the lab machines**
- Implementation notes, team contributions, and AI disclosure: [ABOUT.TXT](ABOUT.TXT)
- AI transcript log: [AI_LOG.md](AI_LOG.md)

## Game

Main menu → level → reach the goal flag to win. Skeletons chase the player and deal contact damage;
the player shoots them with magic bolts (tap the arrow keys) or a charged heavy shot (hold them).
Spikes send the player back to the last checkpoint, health pickups restore a heart, and breakable
boxes drop coins that flock toward the player. Losing all health sends you to the game over screen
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
2. `InputSystem` (movement, jump, dash, aim and charge)
3. `ShootSystem` (spawn projectiles)
4. `ProjectileSystem` (projectile lifetimes)
5. `EnemyAISystem` (skeletons chase the player)
6. `FlockSystem` (coins flock toward the player)
7. `GravitySystem`
8. `MovementSystem`
9. `CollisionSystem` (tiles, spikes, checkpoints, pickups, damage, particle bursts)
10. `BreakableSystem` (breakable boxes drop coins)
11. `ParticleSystem`
12. `AuraSystem` (charge aura shader)
13. `AnimationStateSystem` (idle/run/jump)
14. `HealthSystem` (invulnerability, damaged shader, hearts)
15. `GameStateSystem` (pause, game over, win)
16. `ScoreSystem`
17. `CameraSystem`
18. `SpriteSystem`
19. `SpawnSystem`

## Requirements Checklist

Checked against the Project 3 handout (`Project 3.pdf`).

### Engine
- [x] `Scene.h`: `SceneView` / `ECSScene`, each scene with its own Entity, System, Shader, and Window managers, created with the shared window
- [x] `ECSEngine` reduced to a scene stack (`GetScene`, `MakeScene`, `AddScene`, `PopScene`), returns when all scenes are done, calls `display()`
- [x] Systems can push/pop scenes through a clear API (`MenuSystem` / `GameStateSystem` callbacks call `AddScene` / `PopScene` on `EngineView`)
- [x] Every system uses `Run(EngineView*, SceneView*)`; systems are added to each scene in the order they run
- [x] `ShaderManager` (`RegisterShader`, `GetShader`)
- [x] `SpriteManager` packs all sprites into one sprite sheet; `GetTexture()`
- [x] `SpriteComponent` stores layer, shader, and animation data
- [x] `SpriteSystem` draws with an `sf::VertexArray`, supports parallax, shaders, and animation, and does not call `display()`
- [x] Particles (`ParticleSystem`: bursts on projectile hits, enemy deaths, and broken boxes)
- [x] Project 2 feedback fixed (N/a)

### Game
- [x] 3+ scenes: main menu, gameplay, pause (plus game over and win)
- [x] 2+ shaders applied to a subset of objects (`damaged.frag` on hurt player/enemies, `aura.frag` on the charge aura)
- [x] 3+ parallax layers (far background layer 32, near background layer 96, terrain layer 128)
- [x] Animated sprites (player idle/run/jump, skeleton walk, projectiles, coins)
- [x] Clear start (main menu), goal (reach the flag), and end (win / game over screens)
- [X] 5+ minutes of unique gameplay: only one level (`maps/level_1`, 498 tiles wide, about 76 s at full run speed with no stops). Needs a timed playtest, and probably more level content or a second level

### Bonus
- [x] Bonus 1, above and beyond: flocking (`FlockSystem`, weighted match/target/flee with a spatial hash grid) for the coin drops. A* pathfinding and a lighting shader were planned but not implemented
- [ ] Bonus 2, full views: not implemented. Scenes share the window, and `WindowManager` converts coordinates by hand with no `sf::View` of its own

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

Every AI query (prompt, summary of the response, and the files it went into) is logged in
[AI_LOG.md](AI_LOG.md). The reflection on AI-generated code is in [ABOUT.TXT](ABOUT.TXT).

## Team

See [ABOUT.TXT](ABOUT.TXT) section 2 for the full list of contributions.

| Area | Owner |
| --- | --- |
| Project 2 engine port and repository setup | Brian |
| Scenes: `ECSEngine` scene stack, overlay modes, `Scene`, `System` API change, `ShaderManager` | Brian |
| Sprites: `SpriteManager` sheet packing, `SpriteSystem` batching, parallax, animation, flipping | Brian |
| Map format and `LoadMap` (terrain and parallax layers, spawns, goal, pickups, spikes, bounding boxes) | Brian |
| Damage flash shader, heal pickups, breakable boxes (`BreakableSystem`), flocking coins (`FlockSystem`) | Brian |
| Menu characters and controls text, end-screen time and score | Brian |
| Controls remap, 8-direction aiming, hold-to-charge, shooting and projectiles | Damon |
| Enemy chase AI, contact damage, knockback, health and hearts HUD | Damon |
| Menu, pause, game over, and win scenes (`MenuSystem`, `GameStateSystem`, text) | Damon |
| Player and skeleton animations, particles, charge aura shader | Damon |
| Checkpoints, goal check, level expansion, sound effects, asset selection, camera tuning | Damon |

## Asset Credits

| Asset | Used for | Source | License |
| --- | --- | --- | --- |
| Free Wizard Sprite Sheets Pixel Art (3 wizards: idle, walk, run, jump, 2 attacks, charge, special, hurt, dead; 128 px tall) | Player wizard | [CraftPix](https://craftpix.net/freebies/free-wizard-sprite-sheets-pixel-art/) | [CraftPix freebie license](https://craftpix.net/file-licenses/) |
| Free Skeleton Pixel Art Sprite Sheets (sword, spear, and archer skeletons: walk, run, 3 attacks, protect, hurt, dead; 128 px tall) | Skeleton enemies | [CraftPix](https://craftpix.net/freebies/free-skeleton-pixel-art-sprite-sheets/) | [CraftPix freebie license](https://craftpix.net/file-licenses/) |
| Free Execution Grounds 2D Platformer Tileset (ground, brick, and bridge tiles, 2 parallax background layers, props, crate, barrel, spikes, pickups) | Level tiles, backgrounds, destructibles, pickups | [CraftPix](https://craftpix.net/freebies/free-execution-grounds-2d-platformer-tileset/) | [CraftPix freebie license](https://craftpix.net/file-licenses/) |
| `spritesheet-*-default.png`, `.ogg` sounds directly in `assets/` | Placeholder art and SFX | Kenney (kenney.nl) | CC0 |
| `assets/new_sfx/` (`grunt.ogg`, `jumpswoosh.ogg`, `shimmer_1.ogg`, `skeleton.ogg`) | Player hurt, jump, shoot, and enemy hit sounds | [Pixabay Sound Effects](https://pixabay.com/sound-effects) | [Pixabay Content License](https://pixabay.com/service/license-summary/) |
| `DejaVuSans.ttf` | Menu and HUD text | [DejaVu Fonts](https://dejavu-fonts.github.io/) | Free license (Bitstream Vera derivative) |


The CraftPix freebie license allows use in personal and commercial games, and attribution is not required
(we credit them anyway). The art files themselves must not be redistributed or resold, so keep the repo
private and commit only the PNGs the game actually loads, never the PSD/AI/EPS source files.
