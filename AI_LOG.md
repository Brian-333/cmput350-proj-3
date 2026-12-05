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
