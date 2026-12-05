# CMPUT 350 Project 3

A single-player, side-scrolling wizard platformer built on our own C++/SFML ECS engine.
The wizard fights through three themed levels with magic, breaks through destructible
terrain, outsmarts enemies that pathfind across platforms, and survives swarms of flocking
bats before facing a final boss.

- **Due:** December 8 (11:59pm), on the TA-provided repository
- **Must compile and run on the lab machines** (Ubuntu 20.04, GCC 9.4, bundled SFML 3.1)
- See [ABOUT.TXT](ABOUT.TXT) for implementation notes, team contributions, and AI disclosure, and [AI_LOG.md](AI_LOG.md) for the full AI transcript.

---

## Table of Contents

1. [Controls](#controls)
2. [Building and Running](#building-and-running)
3. [Requirements Checklist](#requirements-checklist)
4. [Game Design](#game-design)
5. [Architecture](#architecture)
6. [Roadmap](#roadmap)
7. [Developer Guide](#developer-guide)
8. [Resource Ownership and Lifetimes](#resource-ownership-and-lifetimes)
9. [Still Needed / Risks](#still-needed--risks)
10. [Asset Credits](#asset-credits)
11. [Team Responsibilities](#team-responsibilities)

---

## Controls

| Action | Input |
| --- | --- |
| Move | `A` / `D` |
| Jump | `W` or `Space` |
| Dash | `Left Shift` |
| Aim and cast (8 directions) | Hold arrow keys: one key for a straight shot, any two adjacent keys for a diagonal (for example `Up` + `Right`) |
| Switch spell | `1`-`4` or `Q` / `E` |
| Pause / resume | `Esc` |
| Menu navigate / select | Arrow keys / `Enter` |

**Aiming:** the held arrow keys form a direction vector (`Left` = -x, `Right` = +x, `Up` = -y,
`Down` = +y), so the combinations give 8 directions. Holding the keys casts the equipped spell repeatedly at its
cooldown rate, as in twin-stick shooters. Opposite keys cancel each other (`Left` + `Right` gives only the
vertical part, or no shot if nothing else is held). Diagonal shots are normalized so they travel at the same
speed as straight shots. Aiming is independent of movement, so the wizard can run one way and shoot
another. The wizard sprite faces the shot direction while casting.

## Building and Running

```bash
cmake --preset debug
cmake --build build
cd build/platformer        # or build/wizard if the target is renamed
./platformer -path ../assets/
```

- On the lab machines (Linux x86-64, GCC 9.4) CMake uses the bundled SFML in `extern/`.
  Everywhere else it fetches SFML 3.1.0 from GitHub.
- `-path <dir>` overrides the asset directory (default `../assets/`).
- Assets are copied to the build directory at configure time, so re-run `cmake` after adding new assets.

---

## Requirements Checklist

Each item maps to the rubric in the Project 3 handout. Tick these off as they are completed **and verified on a lab machine**.

### Current state of the ported Project 2 engine

Reviewed after commit `3120948` ("added project 2 engine"). It configures and builds on macOS. The only
warnings are 3 unused parameters in the empty `LoadMap` stub in `platformer/main.cpp`. It has not been
built on a lab machine yet.

Working and reusable as-is (after the `System::Run` signature change):

- [x] `EntityManager` (create/remove entities with ID reuse, add/remove/has/get components, entity iteration) and `ComponentStorage` with a free list
- [x] `SoundManager` (sounds and music by name, volumes, fallback sound)
- [x] `WindowManager` camera math (world/window conversions, world rect and scale, debug draw)
- [x] `SystemManager` runs `unique_ptr` systems in the order they were added
- [x] Systems: `InputSystem` (run, jump, wall jump, dash), `GravitySystem` (fast fall, wall slide), `MovementSystem`, `CollisionSystem` / `CollisionLateSystem`, `CameraSystem` (dead zone, shake), `SpawnSystem`, `ScoreSystem`
- [x] Components: Location, Movement, Gravity, Respawn, Collision, Input, Camera, CameraFollower, CameraShake, Spawn, Score, Sprite
- [x] Doxygen-style comments on most public APIs

Still Project 2 behaviour, so it needs Project 3 work:

- `ECSEngine` owns a single `EntityManager` and `SystemManager` and has no scenes; `Run()` clears, runs systems, and displays
- `System::Run(EngineView*)` still takes one parameter
- `SpriteManager` keeps a separate `sf::Texture` for each file (no packed sheet, no `GetTexture()`)
- `SpriteSystem` calls `window->draw(sprite)` once per entity (no vertex array, layers, parallax, or shaders)
- `SpriteComponent` only has `textureID`, `bounds`, and `worldSpace`
- `WindowManager` converts coordinates by hand and has no `sf::View` of its own (needed for bonus 2)
- `InputSystem` uses the arrow keys to move, `Z` to jump, and `C` to dash. These must be remapped to WASD/`Space` and `Left Shift`, which frees the arrow keys for 8-direction aiming
- `ProcessEvents` forwards keyboard events only, which is all we need; `` ` `` toggles debug drawing
- `platformer/main.cpp` is still the starter stub (Project 2's map loading and game setup were not copied)
- `EntityManager.h` still has the starter `// TODO: Implement iterators` and `// Re-write code` comments

### Engine API (from the spec)

- [ ] `Scene.h`: `SceneView` / `ECSScene` with their own `EntityManager`, `SystemManager`, `ShaderManager`, `WindowManager` (not started)
- [ ] `tSceneReturn { kSceneContinue, kSceneDone }`; `DoOneFrame(engine)` runs the scene's systems (not started)
- [ ] `ECSEngine.h` reduced to: window setup, scene stack, `GetScene`, `MakeScene`, `AddScene`, `PopScene`, final `display()` (currently Project 2 single-scene loop)
- [ ] Engine returns from `Run()` when all scenes are done (currently returns when the window closes or a system exits)
- [ ] `System::Run(EngineView*, SceneView*)`: every system ported to the new signature (9 systems still use the old signature)
- [ ] `ShaderManager`: `RegisterShader(path, name)`, `GetShader(name)` (not started)
- [ ] `SpriteManager::RegisterTexture` packs every sprite into **one** internal sprite sheet (`mRowMinY`, `mRowMaxY`, `mColMinX` row packing); `GetTexture()` returns that sheet (currently one texture per file)
- [ ] `SpriteComponent` stores **layer**, **shader**, and **animation** data (none yet)
- [ ] `SpriteSystem` draws with an `sf::VertexArray` (one draw call per layer/shader batch), supports parallax and shaders, and no longer calls `display()` (already does not call `display()`; the rest is not started)
- [ ] Particles (dedicated `ParticleSystem` or reuse of the movement systems) (not started)

### Minimal game behaviour

- [ ] At least 3 scenes: **Main Menu**, **Gameplay**, **Pause** (we also have Win / Game Over)
- [ ] At least **2 shaders** applied to a subset of objects
- [ ] At least **3 parallax layers** moving at different speeds
- [ ] Sprites animate as you move through the world
- [ ] **5+ minutes** of unique gameplay with a clear beginning, goals, and end

### Rubric

| Points | Item | Status |
| --- | --- | --- |
| 10 | In-class presentation (5 min, Google Slides link emailed to the professor by midnight the day before) | [ ] |
| 25 | Improved Sprite System: parallax, animation, shaders, vertex array, no leaks, documented resources, Project 2 feedback fixed | [ ] |
| 25 | Updated ECS Engine and Scenes: scenes added dynamically, clear push/pop API for systems, Project 2 feedback fixed | [ ] |
| 10 | System Manager: user systems added in order, correct interface overrides, no leaks | [ ] |
| 15 | Gameplay: 5 min, all minimal behaviour, visually appealing, clear goals, shaders that improve gameplay | [ ] |
| 15 | Documentation and Compilation: documented APIs and resource lifetimes, consistent style, **zero warnings**, runs on lab machines, ABOUT.TXT, full AI log | [ ] |
| 15 | Bonus: (1) above and beyond, (2) scenes as full views | [ ] |

### Bonus targets

- [ ] **Bonus 1, above and beyond:**
  - [ ] A* over a platform navigation graph for melee enemies
  - [ ] Flocking sky swarm (boids) with a spatial hash grid for neighbour lookup
  - [ ] Dynamic 2D lighting shader (Frozen Caverns)
  - [ ] Particle object pool
- [ ] **Bonus 2, full views:** each scene owns its own `WindowManager` with its own `sf::View`, coordinate system, and transforms (gameplay uses world space; menu, pause, and HUD use screen space)

### Course rules (failing these can zero the project)

- [ ] All AI-generated code is marked with comments that include the prompt used. The ported Project 2 code already has some markers (`ECSEngine::Run`, `DebugDraw`, `SpriteSystem`, `CameraSystem`, `EngineTest.cpp`, the dash in `InputSystem`, the wall slide in `GravitySystem`, and parts of `CollisionSystem`), but most do not include the prompt
- [ ] Project 2's AI disclosures and transcript copied into ABOUT.TXT and AI_LOG.md. `InputSystem.h` points to a README "AI Usage" section that no longer exists
- [ ] Reflection on the quality of the AI code is in ABOUT.TXT
- [ ] Complete transcript of all AI queries is in [AI_LOG.md](AI_LOG.md)
- [ ] Other external code (Stack Overflow, tutorials) is cited
- [ ] Both team members can explain **every** line (code review / interview)
- [ ] The majority of the code is written by the team

---

## Game Design

### Goal and flow

The main menu leads into Level 1, then Level 2, then Level 3, which ends in the boss room, and finally the Victory screen.
Reach the **exit portal** at the end of each level, then defeat the **boss**. Losing all health
opens the **Game Over** scene (retry the level or return to the menu).

### Levels (different settings)

| # | Setting | Look and feel | Enemy mix | Special |
| --- | --- | --- | --- | --- |
| 1 | Enchanted Forest | Bright; parallax sky, far trees, near foliage | Goblin melee walkers, first bat swarm in the canopy | Tutorial prompts; breakable crates |
| 2 | Frozen Caverns | Dark; lit only by spells and torches (lighting shader) | Ice golems (melee), skeletons | Breakable ice walls block the path |
| 3 | Volcanic Keep + boss | Red sky, heat-haze layer, lava | Fire imps, large bat swarms | Boss summons flocks; cracked stone |

Each level has its own tileset, at least 3 parallax background layers, enemy mix, and music. The target is 1.5 to 2 minutes per level, for more than 5 minutes in total.

### Wizard

- States: idle, run, jump, fall, cast, hurt, dead (each one animated)
- Health and mana bars (HUD); mana regenerates over time
- Basic attack: **Magic Bolt**, a projectile aimed in 8 directions with the arrow keys, on a short cooldown, costing no mana

### Spells (data-driven, easy to extend)

| Spell | Behaviour | Purpose |
| --- | --- | --- |
| Magic Bolt | Fast straight projectile | Basic attack |
| Fireball (planned) | Arcing (gravity) projectile, explodes in an area | Breaks cracked stone; hits groups |
| Chain Spark (planned) | Jumps between nearby enemies | Counter to bat swarms |
| Frost Shard (planned) | Pierces, slows targets | Ice level and crowd control |

New spells are added as a table entry; see [Adding a new spell](#adding-a-new-spell).

### Destructible objects

Crates, ice walls, and cracked stone have health. They flash when hit (hit-flash shader), dissolve
when destroyed (dissolve shader), burst into debris particles, and can drop health or mana pickups.
Some of them block the route forward, which makes destroying them part of the level goal.

### Enemies

- **Melee walkers**: find a path to the wizard using **A\*** over a *platform navigation graph*
  (nodes are standable tiles; edges are walk, jump, and drop links built from the tilemap). They follow the path,
  then do a melee attack (wind-up, then hit box) once in range.
- **Sky swarm (flocking)**: flocks of 15 to 40 bats or wisps that move as **boids**:
  separation, alignment, and cohesion with nearby flock members, plus seek (toward the wizard) and
  terrain-avoid forces. Individual members peel off to **dive** at the wizard for a contact hit,
  then rejoin the flock. Area spells such as Chain Spark and Fireball are the natural counter.
- **Boss**: melee and charge patterns, and it summons flocks.

---

## Architecture

```mermaid
flowchart TD
    Engine[ECSEngine] -->|"runs top of stack"| SceneStack
    SceneStack --> MenuScene
    SceneStack --> GameplayScene
    SceneStack --> PauseScene
    SceneStack --> EndScene
    GameplayScene --> Managers["EntityManager, SystemManager, ShaderManager, WindowManager with own view"]
    Engine --> Shared["SpriteManager sheet, SoundManager"]
    GameplayScene --> Systems["Input, Spell, Projectile, AI Pathfind, Melee, Flocking, Gravity, Movement, Collision, Damage, Particle, Animation, Camera, Sprite"]
```

### Engine and scenes

- `ECSEngine` owns the window, the shared `SpriteManager` (one sprite sheet for the whole game),
  the `SoundManager`, and a **scene stack**. Each frame it runs the top scene(s), applies
  pending `AddScene` / `PopScene` requests **between frames** (never while a scene is
  running), and calls `display()` once.
- Each `ECSScene` owns its own `EntityManager`, `SystemManager`, `ShaderManager`, and
  `WindowManager` (with its own `sf::View` for bonus 2).
- Per-scene flags decide the stacking behaviour:
  - `pausesBelow`: whether the scenes underneath stop updating (Pause = true)
  - `drawsBelow`: whether the scenes underneath are still drawn (Pause = true, Main Menu = false)
- Systems change scenes through `EngineView`: `MakeScene()`, `AddScene(scene)`, and `PopScene()`.
  For example, `PauseSystem` pushes the Pause scene when `Esc` is pressed, and `LevelExitSystem` pops the current
  level and pushes the next one.
- Levels are loaded from text tilemaps in `assets/levels/` by a `LevelLoader`, which builds entities
  and the platform navigation graph for that scene.

### System order (Gameplay scene)

1. `InputSystem`: WASD movement, jump, and dash; turns the held arrow keys into an 8-direction `aimDir` stored in `SpellCasterComponent`
2. `SpellSystem`: while `aimDir` is non-zero and the cooldown is ready, casts the equipped spell along the normalized `aimDir`; also handles mana and spawns projectiles from `SpellDef`s
3. `PathfindingSystem`: A* over the nav graph (re-planned only when the target moves to a new tile or on a timer)
4. `MeleeAISystem`: follow the path, attack when in range
5. `FlockingSystem`: boids steering and dive state machine
6. `GravitySystem`, then `MovementSystem`
7. `CollisionSystem`, then `CollisionLateSystem`
8. `DamageSystem`: projectiles, melee hits, contact damage, destructibles, death
9. `ParticleSystem`: emit, update, and recycle particles
10. `AnimationSystem`: advance frames and pick the animation from the entity's state
11. `CameraSystem`: follow, shake, and clamp the camera to the level
12. `LevelExitSystem` / `PauseSystem`: scene transitions
13. `SpriteSystem`: batched draw
14. `HUDSystem`: health and mana bars in screen space

### Key components (new or changed)

| Component | Data |
| --- | --- |
| `SpriteComponent` | sprite ID, bounds, layer, shader name, current animation, frame, frame timer, flip |
| `AnimationSetComponent` | map from state to frame list (`SpriteID`s) and frame duration |
| `HealthComponent` | hp, max hp, invulnerability timer, last-hit timer (drives the hit-flash shader) |
| `DestructibleComponent` | drop table, debris particle preset |
| `SpellCasterComponent` | equipped spell IDs, current spell, cooldown timers, mana, `aimDir` (each component -1, 0, or 1, from the arrow keys) |
| `ProjectileComponent` | spell ID, owner, remaining lifetime, pierce count |
| `PathAgentComponent` | current path, re-plan timer, target |
| `MeleeComponent` | range, wind-up, damage, cooldown |
| `FlockComponent` | flock ID, separation/alignment/cohesion/seek/avoid weights, perception radius, max speed and force, state (Flocking or Diving) |
| `ParticleComponent` | lifetime, start/end colour and size |

### Sprite system

- `SpriteManager::RegisterTexture(path, rect)` copies the sub-image into one large internal
  `sf::Image` using row packing, then refreshes the internal `sf::Texture`. Registering the same
  path and rect twice returns the existing `SpriteID`.
- `SpriteSystem` groups sprites by **(layer, shader)**, builds one `sf::VertexArray` (triangles,
  texture coordinates taken from the sheet) per group, and issues one draw call per group, back to front.
- **Parallax:** each layer has a scroll factor (for example sky 0.1, far 0.3, mid 0.6, gameplay 1.0,
  foreground 1.2). The layer's view is offset by `cameraCenter * factor`.
- **Animation:** `AnimationSystem` swaps `SpriteComponent::spriteID` between frames.

### Shaders

| Shader | Applied to | Gameplay purpose |
| --- | --- | --- |
| `hitflash.frag` | Damaged enemies, wizard, destructibles | Clear hit feedback |
| `glow.frag` | Spells, pickups, exit portal | Highlights important objects |
| `dissolve.frag` | Destroyed objects and enemies | Death and break feedback |
| `lighting.frag` (bonus) | Frozen Caverns layer | Darkness; spells and torches are moving lights |
| `heathaze.frag` (stretch) | Volcanic foreground layer | Atmosphere |

### Flocking

- `FlockingSystem` runs before `MovementSystem` and writes the steering result into `MovementComponent` velocity.
- Neighbour lookup uses a **uniform spatial hash grid** that is rebuilt every frame (cell size equals the perception
  radius, so only the 3x3 surrounding cells are searched). This keeps the cost near O(n) instead of O(n^2).
- Flock members skip gravity, and their sprite flips to face their velocity.
- Dive behaviour: a member enters `Diving` on a random timer when the wizard is within range, then seeks
  the wizard strongly, and returns to `Flocking` after a hit or a timeout.

### Pathfinding

- The nav graph is built once per level from the tilemap. Nodes are empty tiles with solid ground below.
  Edges are **walk** (to an adjacent standable tile), **drop** (off a ledge), and **jump** (to tiles within a fixed jump
  arc, checked against the tile grid).
- A* uses Manhattan distance as the heuristic and a `std::priority_queue`, with different costs for each edge type.
- Paths are re-planned only when the wizard's standing node changes or a timer expires.

---

## Roadmap

The deadline is close, so the phases are ordered by rubric value. Phases 0 to 5 are the minimum
complete game; Phase 6 is polish and bonus work.

### Phase 0: Port and baseline
- [x] Copy the working Project 2 engine (EntityManager, components, systems, WindowManager, SoundManager) into `engine/` (commit `3120948`)
- [ ] Copy or rewrite Project 2's map loading and game setup (`platformer/main.cpp` is still the starter stub)
- [ ] Fix any feedback received on Project 2
- [ ] Change `System::Run` to `Run(EngineView*, SceneView*)` and update every system
- [x] Builds on macOS (3 unused-parameter warnings in the `LoadMap` stub)
- [ ] Clean build with zero warnings on a **lab machine**

### Phase 1: Scenes and managers
- [ ] `Scene.h`: `SceneView`, `ECSScene`, `tSceneReturn`
- [ ] Slim `ECSEngine`: scene stack, `MakeScene` / `AddScene` / `PopScene`, deferred stack changes, final `display()`
- [ ] `pausesBelow` / `drawsBelow` scene flags
- [ ] `ShaderManager` (`.h` / `.cpp`)
- [ ] `SpriteManager` packs everything into a single sheet
- [ ] Per-scene `sf::View` in `WindowManager` (bonus 2)

### Phase 2: Sprite system
- [ ] `SpriteComponent` gets layer, shader, and animation fields
- [ ] Batched `sf::VertexArray` drawing per (layer, shader)
- [ ] Parallax layers (at least 3)
- [ ] `AnimationSystem`
- [ ] First two shaders: hit-flash and glow

### Phase 3: Wizard and magic
- [ ] Wizard movement, jump, and animations
- [ ] `SpellDef` / `SpellRegistry`, `SpellCasterComponent`, `ProjectileComponent`, `SpellSystem`
- [ ] Remap `InputSystem` from arrows/`Z`/`C` to WASD/`Space`/`Left Shift`
- [ ] 8-direction arrow-key aiming (combine any two keys for a diagonal, opposite keys cancel, normalize diagonals)
- [ ] Magic Bolt cast along the aim direction, repeating while the keys are held
- [ ] Health, damage, and destructibles (crates)
- [ ] `ParticleSystem`: spell trails, impact bursts, debris

### Phase 4: Enemies
- [ ] Platform nav graph built from the tilemap
- [ ] A* `PathfindingSystem`
- [ ] `MeleeAISystem` (wind-up, hit, cooldown)
- [ ] Enemy death: dissolve shader and drops

### Phase 4b: Sky swarm
- [ ] `FlockComponent`, `FlockingSystem` (separation, alignment, cohesion, seek, avoid)
- [ ] Spatial hash grid for neighbours
- [ ] Dive attack state machine and contact damage
- [ ] Tune the weights; flock spawners in levels

### Phase 5: Game structure and content
- [ ] Main Menu scene (Start, Quit)
- [ ] Pause scene (Resume, Restart, Quit to Menu) drawn over the gameplay
- [ ] Win and Game Over scenes
- [ ] HUD (health, mana, current spell)
- [ ] Level 1 Enchanted Forest, Level 2 Frozen Caverns, Level 3 Volcanic Keep plus the boss
- [ ] Exit portal and level transitions
- [ ] Play-test that it takes at least 5 minutes

### Phase 6: Polish and bonus
- [ ] Extra spells (Fireball, Chain Spark, Frost Shard)
- [ ] Lighting shader in the Frozen Caverns, dissolve shader
- [ ] Particle object pool
- [ ] Sound effects and music for each level
- [ ] Zero warnings; valgrind on a lab machine shows no leaks
- [ ] Doxygen-style comments on every public API, especially the resource lifetimes

### Phase 7: Submission
- [ ] Google Slides presentation (5 min); link emailed to the professor by midnight the day before
- [ ] [ABOUT.TXT](ABOUT.TXT) completed (notes, contributions, AI disclosure, reflection)
- [ ] [AI_LOG.md](AI_LOG.md) complete
- [ ] Asset credits complete
- [ ] Final clean clone, build, and run on a lab machine

---

## Developer Guide

### Adding a new spell

1. Add sprite frames to the asset list and register them in `LoadAssets()`.
2. Add an entry to the `SpellRegistry`:

   ```cpp
   registry.Add("frost_shard", SpellDef{
       .animation   = frostShardFrames,
       .speed       = 600.f,
       .damage      = 8,
       .cooldown    = 0.4f,
       .manaCost    = 10,
       .gravity     = 0.f,
       .pierce      = 2,
       .particles   = ParticlePreset::kIceSparkle,
       .shader      = "glow",
       .onHit       = OnHitEffect::kSlow,
   });
   ```
3. If the spell needs a brand new behaviour, add a value to `OnHitEffect` and handle it in `DamageSystem`.
   All other behaviour comes from the data.
4. Give the spell to the wizard: `caster.equipped.push_back(registry.Find("frost_shard"));`

### Adding a new level

1. Create `assets/levels/levelN.txt` (a tile grid plus a legend of entity symbols, for example `P` player,
   `G` goblin, `B` bat flock spawner, `C` crate, `E` exit).
2. Create a `LevelTheme` entry: tileset sprites, parallax layer sprites and factors, music, and any
   level-wide shader.
3. Add the level to the level order list used by `LevelExitSystem`.

### Adding a new flock type

1. Create a `FlockComponent` preset (weights, perception radius, speeds, dive chance) and an animation set.
2. Add a spawner symbol to the level legend and map it to the preset in `LevelLoader`.

---

## Resource Ownership and Lifetimes

Each manager's header comments must also document these rules (the rubric marks them).

| API | Returns | Valid until | Notes |
| --- | --- | --- | --- |
| `ECSEngine::GetScene()` | `shared_ptr<SceneView>` | As long as the caller holds it | The engine shares ownership; do not store raw pointers to scenes |
| `EngineView::AddScene` / `PopScene` | n/a | Applied at the end of the current frame | A scene is never destroyed while its systems are running |
| `SpriteManager::RegisterTexture` | `SpriteID` (index) | Lifetime of the engine | IDs are stable; store IDs, not references |
| `SpriteManager::GetSprite(id)` | `sf::Sprite&` | **Until the next `RegisterTexture` call** | Backed by a `std::vector`, so adding sprites can reallocate it. Register every sprite at load time |
| `SpriteManager::GetTexture()` | `sf::Texture&` | Lifetime of the engine | Its contents are rebuilt when new sprites are registered |
| `ShaderManager::GetShader(name)` | `sf::Shader*` (non-owning, may be `nullptr`) | Lifetime of the owning scene | `unordered_map` element addresses are stable on rehash; never `delete` it |
| `SoundManager` sounds | Handles or IDs | Lifetime of the engine | Shared by all scenes |
| `EntityManager::GetComponent<T>(e)` | `T&` | **Until the next add or remove of a `T`** | Component storage can reallocate; do not keep references across frames |
| `WindowManager::GetWindow()` | `shared_ptr<sf::RenderWindow>` | As long as the caller holds it | The window is shared by every scene; each scene owns its own `sf::View` |

All engine-owned objects use RAII (`std::unique_ptr` for systems, `std::shared_ptr` for scenes
and the window). There are no raw `new` calls without an owner.

---

## Still Needed / Risks

- **Deadline:** the handout says *December 8* (the year printed is 2025 in a Fall 2026 header, so
  confirm with the TAs). Do Phases 0 to 5 first.
- **Assets that are not in the repo yet:**
  - Wizard sprite sheet (idle, run, jump, fall, cast, hurt, death)
  - Spell projectiles and impact effects
  - Three tilesets and parallax backgrounds (forest, ice cave, volcano)
  - Enemy sprites: melee walkers, an animated bat or wisp for the swarm, the boss
  - A `.ttf` **font** for menus and the HUD (`sf::Text` needs one)
  - Music and SFX for each level
  - Use CC0 or properly licensed packs (Kenney, OpenGameArt, itch.io) and credit them below.
- **Lab compiler:** GCC 9.4 has only partial C++20 support. Avoid `std::format`, `std::ranges`, `<numbers>`,
  and `std::span` if it does not compile there. Designated initializers do work in GCC 9.
- **Shaders:** write GLSL at `#version 120` or `130` for the lab drivers and test them there early.
- **Valgrind:** run it on a lab machine before submitting; SFML/GL driver noise can be suppressed.
- **Optional:** rename the `platformer/` target to `wizard/` in [CMakeLists.txt](CMakeLists.txt).

---

## Asset Credits

| Asset | Author / Source | License |
| --- | --- | --- |
| `spritesheet-*-default.png`, sounds in `assets/` | Kenney (kenney.nl) | CC0 |
| _wizard sprites_ | _TBD_ | _TBD_ |
| _tilesets / backgrounds_ | _TBD_ | _TBD_ |
| _font_ | _TBD_ | _TBD_ |
| _music_ | _TBD_ | _TBD_ |

---

## Team Responsibilities

| Area | Owner |
| --- | --- |
| Scenes, ECSEngine, SystemManager, scene views (bonus 2) | _TBD_ |
| SpriteManager packing, SpriteSystem, parallax, animation | _TBD_ |
| Shaders, particles, lighting | _TBD_ |
| Wizard, spells, destructibles | _TBD_ |
| Pathfinding AI, flocking | _TBD_ |
| Levels, menus, HUD, presentation | _TBD_ |

The final contribution summary for each member goes in [ABOUT.TXT](ABOUT.TXT).
