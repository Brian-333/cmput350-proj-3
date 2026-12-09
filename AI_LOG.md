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
