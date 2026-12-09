# AI Query Log

The course requires a complete transcript of every AI query used for this project.
Add a new entry for **every** AI interaction, in order. Paste the full prompt and the full
response (or the exported chat transcript), and note which files the output went into.

Entry template:

```
## Entry N - <date> - <tool/model> - <who asked>
### Prompt
<exact prompt text>
### Response
<full response, or a link/path to the exported transcript>
### Used in
<files / functions, and whether we modified the output>
```

---

## Entry 1 - 2026-12-05 - Cursor agent - <team member>

### Prompt

> I want to statisfy all requirements mentioned in @Project 3.pdf
> Lay out the road map and requirements into readme I need for the game
> Point out anything else I would need
> I also want to fullfill all extra credits
> - Single player
> - The main charactor is a wizard that does magic
> - Basic fighting should be a basic magic shooting
> - Some objects should be destroyable
> - Enemy should be pathfind to do melee attack
> - I should be able to add different types of magics later on
> - Different levels, like different settings of places

Follow-up answers given to the agent's clarifying questions:
- Camera view: **side-scrolling platformer**
- Project 2 code: **we will port our working Project 2 code**

### Response

The agent read the handout and repository and produced a plan: a side-scrolling wizard platformer
with 3 themed levels, data-driven spells, destructibles, and A* platform-pathfinding melee enemies,
plus a scene architecture, a phased roadmap, and a list of missing assets and risks.
_(Paste the full exported transcript here.)_

### Used in

Planning only (no code).

---

## Entry 2 - 2026-12-05 - Cursor agent - <team member>

### Prompt

> I also want a sworm of enemy in the sky or something that does flocking

### Response

The agent added a flocking "sky swarm" enemy (boids with separation, alignment, cohesion, seek,
and avoid forces, a dive attack, and a spatial hash grid for neighbour lookup) to the plan.
_(Paste the full exported transcript here.)_

### Used in

Planning only (no code).

---

## Entry 3 - 2026-12-05 - Cursor agent - <team member>

### Prompt

> Implement the plan as specified [...]

### Response

The agent wrote `README.md` (requirements checklist, design, architecture, roadmap, developer guide,
resource lifetimes, risks), the `ABOUT.TXT` skeleton, and this `AI_LOG.md`.
_(Paste the full exported transcript here.)_

### Used in

`README.md`, `ABOUT.TXT`, `AI_LOG.md` (documentation only; no game code).

---

## Entry 4 - 2026-12-07 - Cursor agent - <team member>

### Prompt

> @platformer/main.cpp Rewrite it for the new game

### Response

The agent rewrote `platformer/main.cpp` for Hexbound (main menu, pause, game over and victory scenes;
level loading from text files) and added `platformer/GameComponents.h`, `GameSystems.h`,
`Prefabs.h`, `GameAssets.h`, `PixelFont.h` and `assets/levels/level_1-3.txt`. It remapped movement
to A/D, jump to W/Space, dash to Left Shift and fast fall to S in `engine/InputSystem.h` and
`engine/GravitySystem.h`. It then playtested the levels with a scripted bot and fixed levels that
could not be completed.
_(Paste the full exported transcript here.)_

### Used in

`platformer/*`, `assets/levels/*`, `engine/InputSystem.h`, `engine/GravitySystem.h`.

---

## Entry 5 - 2026-12-08 - Claude Code (Claude Opus 5.5) - Brian Lin

### Prompt

> Change the map loader to read the new sprites and also change it to that it uses the new system for sprite packing

Follow-ups in the same session:

> Update the map loader and maps to use bounding box

> Non collision objects should also be using boundbox reading so they may be able to remove the extra spaces for displaying

### Response

Rewrote `LoadMap` in `platformer/main.cpp` for the new `assets/maps/level_1/*.map` format (a legend
of `SYMBOL IMAGE COLLISION DAMAGE BREAKABLE COLLECTABLE DESCRIPTION`, then the grid). Added
`MapLayout` (origin, tile size, source pixels per tile, layer), `MapInfo` (player and enemy spawn
points, map size) and `MapTile`. Images are packed into the engine's sprite sheet through
`SpriteManager::RegisterTexture` (a whole-image overload and `GetImageSize` were added). Solid and
damaging tiles become static colliders, collectables become pick-ups, `GOAL` becomes the exit, and
`S` / `E` are returned as spawn points. The game scene was switched to load the two parallax
background maps and the terrain map, and to place the player and skeletons on the spawn points.

The follow-ups added optional `BOX_X BOX_Y BOX_W BOX_H` columns (source image pixels). The box is
the part of the image that is packed and drawn (trimming transparent margins) and the collision box;
the cropped art keeps its horizontal place in the image and rests on the bottom of its cell. The
boxes in `terrain.map` were measured from each image's opaque pixels.

### Used in

`platformer/main.cpp` (`MapLayout`, `MapInfo`, `MapTile`, `LoadMap`, map loading in
`MakeGameScene`), `engine/SpriteManager.h/.cpp` (`RegisterTexture(path)`, `GetImageSize`),
`assets/maps/level_1/*.map`. Box values were later edited by the team.

---

## Entry 6 - 2026-12-08 - Claude Code (Claude Opus 5.5) - Brian Lin

### Prompt

> Create flocking system using the formula 0.3(match)+0.4(target)+0.3(flee)

### Response

Wrote `FlockComponent` and `FlockSystem`. Each frame a boid's desired direction is
`0.3 * match + 0.4 * target + 0.3 * flee`, where match is the average velocity of flock mates within
`neighbourRadius` (alignment), target points at the target entity, and flee points away from flock
mates within `fleeRadius`, weighted by inverse square distance (separation). Each term is a unit
vector; the velocity turns towards the result at `maxSpeed` by `turnRate`. All boids are steered from
last frame's state so the order does not matter. Neighbours are found with a uniform spatial hash
grid rebuilt every frame (cell size = largest `neighbourRadius`, only the 3x3 cells around a boid are
searched). The system was registered before the `MovementSystem`.

### Used in

`engine/FlockComponent.h`, `engine/FlockSystem.h`, `platformer/main.cpp` (component list, system
order).

---

## Entry 7 - 2026-12-08 - Claude Code (Claude Opus 5.5) - Brian Lin

### Prompt

> Change the flocknig system so it can be used for any entity and remove the current flocking dots.
> Change it so that the boxes are breakable and create coins the slowly flock towards the player

### Response

Generalized the flocking system: boids and targets are measured from their centers (collision box,
else sprite bounds, else location), the target is optional (`FlockComponent{flockID}` vs
`FlockComponent{flockID, target}`), and the three weights moved into the component (default
0.3 / 0.4 / 0.3). Removed the earlier decorative trail (`FlockTrailComponent`, `FlockTrailSystem`,
`dark.frag`).

Made crates breakable: the map loader passes the `BREAKABLE` column into new `breakable` / `broken`
bits on `CollisionComponent`, the `CollisionSystem` marks a breakable tile as broken when a
projectile hits it, and a new `BreakableSystem` (run right after the `CollisionSystem`) removes
broken tiles, queues a particle burst, and drops animated coins (`coin_01`-`coin_06`) that pop out
and slowly flock towards the player, who collects them for score.

### Used in

`engine/FlockComponent.h`, `engine/FlockSystem.h`, `engine/BreakableSystem.h` (new),
`engine/CollisionComponent.h`, `engine/CollisionSystem.h`, `platformer/main.cpp`. Coin speed and
tile collision were tuned in later small follow-ups (coins now pass through tiles via
`CollisionComponent::ignoresTiles`).

---

## Entry 8 - 2026-12-08 - Claude Code (Claude Opus 5.5) - Brian Lin

### Prompt

> For the end screen, show total time taken and score

### Response

`GameStateSystem` now counts the frames the level runs (it does not run while paused, so pause time
is excluded) and reads the player's `ScoreComponent` when the level ends. The lose and win callbacks
changed from `void(EngineView*)` to `void(EngineView*, const tRunStats&)` (a breaking change for
callers), with `tRunStats { frames, score }`. `MakeWinScene` takes the stats and shows the time
(frames at 60 fps, formatted by `FormatTime` as `m:ss.t`) and the score.

### Used in

`engine/GameStateSystem.h` (`tRunStats`, `tEndAction`, frame counter, `Stats`),
`platformer/main.cpp` (`FormatTime`, `MakeWinScene`, the `GameStateSystem` callbacks).

---

## Entry 9 - 2026-12-05 - Claude (Opus 5.5) - Damon Grant

### Prompt

> Can you do all these short tasks for me so that i dont have to make the component file from scratch and attach it? you can add this as ai usage in the readme under my name with a prompt.

### Response

The "short tasks" were the shooting setup Claude had described earlier in the same chat: a
`ShooterComponent` (aim, charge, diagonal grace, cooldown, fire request), an `enum class tShot`,
and a `ShotDef` struct for projectile tuning, plus arrow-key aiming with hold-to-charge in
`InputSystem`.

### Used in

- `engine/ShooterComponent.h`: `tShot`, `ShotDef`, `kBoltShot` / `kHeavyShot`, `ShooterComponent`
- `engine/InputSystem.h`: shot constants; the aiming and charging block (marked with comments);
  Escape check changed to trigger on press instead of hold
- `platformer/main.cpp`: `ShooterComponent` included, added to `COMPONENTS`, and given to the player

---

## Entry 10 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> incorporate this into what i currently have, no need for long comments

### Response

"This" was the projectile spawn code Claude had shown for `ShootSystem`, to be merged into the
loop Damon had started writing.

### Used in

- `engine/ShootSystem.h`: body of the shooter loop (pick `ShotDef` and sprite, reset `fire`,
  normalize aim, spawn the bullet centered on the player with Location, Movement, Gravity, and
  Sprite components), `kShooterHalfSize`; fixed `!shooter.fire == tShot::kNone` and an `am` typo
- `engine/ShooterComponent.h`: `entityId` field
- `platformer/main.cpp`: player's `ShooterComponent` given its `entityId`

---

## Entry 11 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> we should make the gravity a little list strict to the projectiles, also they should collide with things that have a collision box and should not pass through (unless its the player)

### Response

Claude made the changes listed below.

### Used in

- `engine/ShooterComponent.h`: lower gravity for `kBoltShot` and `kHeavyShot`
- `engine/CollisionComponent.h`: `projectile` flag
- `engine/ShootSystem.h`: bullets get a `CollisionComponent` with `projectile = 1`
- `engine/CollisionSystem.h`: projectiles are removed on hitting a static tile or a non-player
  dynamic entity, and ignore the player and other projectiles

---

## Entry 12 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> Can you place a temp enemy in the world for me

### Response

Claude made the changes listed below.

### Used in

- `platformer/main.cpp`: temporary skeleton enemy (Location, Movement, Gravity, Collision,
  Sprite, Health, and Enemy components)

---

## Entry 13 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> take a look at my player enemy collision to see if it is good, if it is good, can you mirror the logic for projectile enemy?

### Response

Claude made the changes listed below.

### Used in

- `engine/CollisionSystem.h`: player/enemy collision reworked to handle either entity order, use
  `hp <= 0`, set (not add) knockback, and named constants; projectile/enemy damage and enemy
  death added to the projectile branch
- `engine/HealthSystem.h`: invulnerability countdown
- `engine/ShootSystem.h`: bullets get a `ProjectileComponent` from their `ShotDef`

---

## Entry 14 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> Yes make that input system change to ensure knockback, keep the code style consistent with my current implementations

### Response

Claude made the changes listed below.

### Used in

- `engine/HealthComponent.h`: `knockbackFrames`
- `engine/HealthSystem.h`: `knockbackFrames` countdown
- `engine/CollisionSystem.h`: `kPlayerKnockbackFrames`, set on the player when hit
- `engine/InputSystem.h`: speed clamp, friction, and jump cut skipped while knocked back

---

## Entry 15 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> can you finish the menu implementation and systems? don't go over the top with anything it can be barebones for now. Do not deviate from the code style that i have been using

### Response

Claude made the changes listed below.

### Used in

- `engine/MenuSystem.h`: runs the action of each key pressed this frame
- `engine/GameStateSystem.h`: Escape pushes the pause scene; player hp reaching 0 pushes the game
  over scene once
- `engine/CollisionSystem.h`: removed the respawn on death (the game over scene handles it)
- `engine/InputSystem.h`: removed the empty Escape check (moved to `GameStateSystem`)
- `platformer/main.cpp`: `AddText`, `MakeTextScene`, and the menu, pause, game over, and win
  scenes; `GameStateSystem` added to the game scene; the game starts on the menu

---

## Entry 16 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> Lets make the win happen for when the player reaches the end rather than all enemies dead, and place a test win box after the first very tall wall the player climbs

### Response

Claude made the changes listed below.

### Used in

- `engine/CollisionComponent.h`: `exit` flag
- `engine/GameStateSystem.h`: calls `onWin` once when the player's box overlaps an exit
- `platformer/main.cpp`: temporary exit entity (flag sprite) past the first tall wall

---

## Entry 17 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> Ok lets do it, make sure to keep the same style of code that I have been using rather than do shortcuts that dont make sense

### Response

"It" was swapping in the wizard and skeleton sprite strips and animating them, as Claude had
outlined in the same chat.

### Used in

- `engine/AnimationSetComponent.h`: `Animation` and `AnimationSetComponent`
- `engine/AnimationStateSystem.h`: picks the idle, run, or jump animation from movement and contact
- `engine/ShootSystem.h`: projectiles fire from the center of the shooter's collision box
- `platformer/main.cpp`: `RegisterStrip`; wizard player (idle/run/jump) and skeleton walk
  animations, both drawn at 160x160 with body-sized collision boxes

---

## Entry 18 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> Lets improve our projectile, right now the sprite coming out matches the player sprite, we should have an actual projectile.

### Response

Claude made the changes listed below.

### Used in

- `platformer/main.cpp`: `RegisterFrames` (any frame size and start position; `RegisterStrip` now
  uses it); bolt and heavy projectile animations from the wizard's `charge_2` / `charge_1` strips
- `engine/ShootSystem.h`: takes projectile animations instead of single sprites; bullets animate
  and are twice as wide as they are tall
- `engine/ShooterComponent.h`: projectile sizes for the new art

---

## Entry 19 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> Ok particle time, when particles die they should explode into a bunch of particles. Lets use fma for this

### Response

(Clarified in the same chat: bursts on projectile hits, enemy deaths, and box breaks, with
`std::fma`; SIMD was discussed and dropped.)

### Used in

- `engine/ParticleComponent.h`: `ParticleComponent`, `ParticleBurst`, `ParticleEmitterComponent`
- `engine/ParticleSystem.h`: spawns queued bursts and moves particles with `std::fma`, shrinking and
  removing them as they age
- `engine/CollisionSystem.h`: `BoxCenter` and `RequestBurst`; bursts when a projectile hits a wall
  or entity and when an enemy dies
- `platformer/main.cpp`: particle emitter entity, spark sprite, and `ParticleSystem`

---

## Entry 20 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> particles are showing on the wrong side, also the heavy attack should show a lot more

### Response

Claude made the changes listed below.

### Used in

- `engine/SpriteSystem.h`: parallax only applies to layers below 128, so layers above it draw on
  top without being offset
- `engine/CollisionSystem.h`: `RequestHitBurst`; heavy shots burst with 40 particles instead of 8

---

## Entry 21 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> A glowing aura around the player for when they charge their attack (with a shader) would be nice, full brightness when it is fully charged

### Response

Claude made the changes listed below.

### Used in

- `assets/shaders/aura.frag`: glowing ring whose brightness follows a `charge` uniform, pulsing
  when fully charged
- `engine/AuraComponent.h`, `engine/AuraSystem.h`: aura entity that follows its owner and sets the
  shader's uniforms from the owner's `ShooterComponent::chargeFrames`
- `platformer/main.cpp`: aura shader registered in the game scene, aura entity, `AuraSystem`

---

## Entry 22 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> also the hitboxes of our projectiles should be smaller than their actual sprites

### Response

Claude made the changes listed below.

### Used in

- `engine/ShooterComponent.h`: `ShotDef::hitSize`
- `engine/ShootSystem.h`: projectile collision boxes use `hitSize`, centered in the sprite

---

## Entry 23 - 2026-12-08 - Claude (Opus 5.5, using a subagent) - Damon Grant

### Prompt

> get a subagent to expand our world. I think more platforming sections requiring the wall jump would be cool in it. Right now it takes about 30 seconds to beat so I think tripling the playtime would be acceptable.

### Response

Claude made the changes listed below.

### Used in

- `assets/maps/level_1/terrain.map`: level widened from 181 to 412 columns with four wall-jump
  shafts, two spike chimneys, two dash gaps, five enemy arenas, coins, health pickups, and
  checkpoints; goal moved to the new end (map data only, no code)

---

## Entry 24 - 2026-12-05 - Claude (Opus 5.5) - Damon Grant

### Prompt

> give me a barebones ShootSystem that mirrors the template of the others, no need to add this to ai usage

### Response

Claude wrote a `ShootSystem` with a constructor taking the bolt and heavy sprites, `GetName`, and a `Run` that spawned projectiles from shot requests.

### Used in

`engine/ShootSystem.h` (replaced by the next entry), `engine/CMakeLists.txt`, `platformer/main.cpp` (system added to the game scene).

---

## Entry 25 - 2026-12-05 - Claude (Opus 5.5) - Damon Grant

### Prompt

> it can be a lot more barebones, i will try to write most of it i just want all the inclusions correct and the structure of the tSystemReturn etc...

### Response

Claude cut `ShootSystem` down to a skeleton: includes, class template, constructor storing the two sprites, `GetName`, and an empty `Run` returning `kContinue`. Damon wrote the loop body.

### Used in

`engine/ShootSystem.h` (skeleton only).

---

## Entry 26 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> make the skeleton systems and components, this prompt should not go in ai usage and keep comments minimal

### Response

Claude created component structs and empty system skeletons (each `Run` loops over its component storage with an empty body) and wired them into the build and game scene.

### Used in

`engine/HealthComponent.h`, `engine/EnemyComponent.h`, `engine/ProjectileComponent.h` (structs); `engine/EnemyAISystem.h`, `engine/HealthSystem.h` (skeletons); `engine/CMakeLists.txt`; `platformer/main.cpp` (`COMPONENTS`, includes, systems added).

---

## Entry 27 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> make a skeleton ProjectileSystem for me, dont add this to ai usage

### Response

Claude created an empty `ProjectileSystem` skeleton looping over `ProjectileComponent` storage, added `entityId` to `ProjectileComponent`, and passed the bullet ID when `ShootSystem` adds it. Damon wrote the lifetime logic.

### Used in

`engine/ProjectileSystem.h` (skeleton), `engine/ProjectileComponent.h`, `engine/ShootSystem.h`, `engine/CMakeLists.txt`, `platformer/main.cpp`.

---

## Entry 28 - 2026-12-08 - Claude (Opus 5.5) - Damon Grant

### Prompt

> yes make those skeletons

### Response

"Those" were the `MenuSystem`, `GameStateSystem`, `TextComponent`, and `TextSystem` skeletons Claude had described in the same chat. Claude created them with empty `Run` bodies (`TextSystem` also loads its font in the constructor; `MenuSystem` and `GameStateSystem` store their action callbacks) and copied the DejaVu font into `assets/`.

### Used in

`engine/TextComponent.h`, `engine/TextSystem.h`, `engine/MenuSystem.h`, `engine/GameStateSystem.h` (skeletons), `engine/CMakeLists.txt`, `platformer/main.cpp` (includes, `COMPONENTS`), `assets/DejaVuSans.ttf`, `assets/CREDITS.txt`.
