# CMPUT 350 Project 3

A single-player 2D side-scrolling platformer built on our C++/SFML ECS engine. The player is a
wizard who shoots magic bolts at enemies that chase them, fighting through the level to reach the exit.

- **Due:** December 8, 11:59pm (confirm the year/date on Canvas; the handout says 2025)
- **Must compile without warnings and run on the lab machines**
- Implementation notes, team contributions, and AI disclosure: [ABOUT.TXT](ABOUT.TXT)
- AI transcript log: [AI_LOG.md](AI_LOG.md)

## Game

Main menu → level → reach the exit portal to win. Enemies chase the player and deal contact/melee
damage; the player shoots them with magic bolts. Losing all health sends you to the game over screen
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
- [ ] `Scene.h`: `SceneView` / `ECSScene`, each scene with its own Entity, System, Shader, and Window managers
- [ ] `ECSEngine` reduced to a scene stack (`GetScene`, `MakeScene`, `AddScene`, `PopScene`), returns when all scenes are done, calls `display()`
- [ ] Systems can push/pop scenes through a clear API
- [ ] Every system uses `Run(EngineView*, SceneView*)`
- [ ] `ShaderManager` (`RegisterShader`, `GetShader`)
- [ ] `SpriteManager` packs all sprites into one sprite sheet; `GetTexture()`
- [ ] `SpriteComponent` stores layer, shader, and animation data
- [ ] `SpriteSystem` draws with an `sf::VertexArray`, supports parallax, shaders, and animation
- [ ] Particles
- [ ] Project 2 feedback fixed

### Game
- [ ] 3+ scenes: main menu, gameplay, pause
- [ ] 2+ shaders applied to a subset of objects
- [ ] 3+ parallax layers
- [ ] Animated sprites
- [ ] 5+ minutes of gameplay with a clear start, goal, and end

### Submission
- [ ] Zero warnings; builds and runs on a lab machine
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

## Team

| Area | Owner |
| --- | --- |
| Engine: scenes, managers, sprite system, shaders, particles | Brian |
| Game: player, shooting, enemies, levels, menus | Damon |

## Asset Credits

| Asset | Source | License |
| --- | --- | --- |
| `spritesheet-*-default.png`, sounds in `assets/` | Kenney (kenney.nl) | CC0 |
