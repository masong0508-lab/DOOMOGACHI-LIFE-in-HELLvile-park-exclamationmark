# BOREagotchi TIME! at the EDGE of the UNIVERSE'S HOOF...

**Preliminary sequel design • 2026-11-28 • Draft 0.1**

Status: preproduction proposal, not approved canon or an implemented game. The title above is the owner's exact wording. All proposed mechanics, story beats, characters, quantities and milestones below are adjustable. The first game remains **BOREagotchi TIME! in HELLVILE PARK...**; do not replace its name with the sequel's.

## 1. Creative direction

**One-sentence pitch:** The happiest park on Earth has finally learned to live together when a mysterious hoof-shaped indentation appears at the edge of the observable universe. A resident and their Boreagotchi set off to investigate, building a living community aboard a traveling neighborhood as the ordinary demands of breakfast, friendships, chores, pets and awkward conversations collide with cosmic horror and absurd bureaucracy.

Keep the first game's contrast between pastel social life and disturbing supernatural events. Scale the setting, not just the enemy count. The sequel should feel like a more capable life simulation that happens to travel through space, rather than a shooter that happens to have a pet menu.

The Hoof is a mysterious cosmic boundary with its own geography and rules. Its possible origin as the imprint of an impossibly large creature is a proposed central mystery, not a fact revealed in the opening. The comedy comes from residents responding to extraordinary events as though they were ordinary neighborhood problems.

### Pillars

- A living community whose residents can initiate conversations, develop relationships, form households, pursue interests and make decisions without being constantly directed.
- Raise a Boreagotchi throughout the voyage; evolution, learned behavior, preferences and remembered experiences have practical and emotional meaning.
- Explore substantial connected locations, establish homes and shops, and return to familiar residents. Avoid disconnected menus masquerading as an explorable universe.
- Investigation, reconciliation, exploration and combat are alternate tools. Not every disturbance requires shooting or exorcism.
- A stable 30 FPS target on the original console family, readable graphics and consistent simulation time across hardware. Performance must be measured, not claimed.

## 2. Proposed world

The traveling community is the **Parkship**, a modular neighborhood with streets, homes, a town hall, a greenhouse, a workshop, a clinic, a music venue and a small observatory. It is a place the player walks through, not solely a level-select screen. Parkship districts expand as people settle in and the player reaches new regions.

| Region | Distinctive location | Main activity and conflict |
|---|---|---|
| United Park | The reunited Hillvile and Hellvile | A short return-home chapter, meet returning citizens, choose a traveling household and prepare the expedition. |
| The Lost-and-Found Moon | A dusty lunar town where missing objects accumulate | Salvage and errands reveal clues; a settlement of forgetful residents needs help reconnecting with its possessions. |
| The Ringing Gardens | A world of drifting gardens, resonant crystals and orbital farms | Cultivation, social gatherings and music puzzles; strange signals appear in the plants. |
| Bureaucratic Black Hole | A ridiculous interstellar customs district built around a gravitational anomaly | Travel permits, rival shopkeepers and warped interior passages; resolve disputes or fight hostile manifestations. |
| The Echo Archipelago | Islands on the boundary of distorted space, inhabited by strangers with oddly familiar memories | Investigate contradictory accounts, reunite lost travelers and solve navigation mysteries. |
| The Universe's Hoof | A vast curved frontier of fossil-like formations and settlements | Long, vertical exploration, traversal hazards and the final confrontation with the mystery of the boundary. |

Each destination needs an everyday home or social space, distinctive inhabitants, at least one substantial explorable route and a reason to revisit after its story. The final region should feel enormous through horizons, route continuity, elevation and landmarks, not by making every platform simulate an entire galaxy simultaneously.

## 3. Proposed campaign

1. **A Perfectly Normal Tuesday:** Begin after a selectable continuation of the first game's United Park ending. The discovery interrupts ordinary life. Introduce travel, food, sleep, resident communication and the expedition's preparations.
2. **Somebody Lost the Moon:** Meet the first off-world community, recover a clue and repair the Parkship's navigation. Introduce diplomacy, salvage, EVA and companion support.
3. **Songs from Nowhere:** Establish the gardens, build farms and repair the communications network. A pleasant festival receives a signal that cannot have originated from any known point in space.
4. **Please Take a Number:** Enter the customs district; discover that unrelated anomalies are being classified as one phenomenon. Let players solve major objectives through social, puzzle or action routes.
5. **Everyone Remembers Differently:** Encounters with echoes challenge the residents' accounts of events. Preserve agency: contradictory memories are leads, not automatic changes to canon or the player's save.
6. **At the Edge:** Reach the Hoof, uncover the actual source of the disturbance and decide how to respond. An ending should reflect meaningful investigation, protection of residents, repair efforts and relationships rather than a single hidden score. Follow it with an ongoing, connected postgame community.

The first game's conclusion must not be invalidated. Treat returning characters and relationships with continuity. A new player can understand the sequel without playing the first; a returning player receives extra context, not an unbeatable starting advantage.

Suggested endings: a cooperative resolution, a protective retreat that leaves a mystery open, and an imperfect agreement requiring repairs in free play. No final narrative, villain or ending is locked yet.

## 4. Gameplay and systems

### Life simulation
Retain needs, moods, inventory, jobs, family, news, shops, relationships and options. Separate simulation ticks from rendering and audio. Days should be comfortably adjustable; travel, sleeping and fast-forward are explicit choices. Household automation and resident initiative must prevent routine chores from monopolizing play, with clear player overrides.

Use a deterministic simulation with bounded per-tick updates. Near residents receive the highest detail; distant residents receive lower-frequency updates with event queues and reproducible catch-up. The same elapsed in-game time and inputs should produce equivalent important outcomes across ports.

### Boreagotchi companion
Build on the first game's care and evolution loop with environmental preferences, learnable tricks, travel equipment, bond memories, comfort behaviors and exploration assistance. Care should be meaningful without forcing frequent interruptions or punishing players for reasonable offline time. Evolution may unlock new ways of helping in exploration, but must not be required to finish the main campaign.

### Talk and character continuity
Build on the existing topic, relationship, mood, problem, response and memory systems. Add travel and planet topics, genuine observations of the current environment, shared outings, remembered promises and conversations among multiple residents. A resident should not claim a repair happened before it happens or invent a destination that the player has not visited. Explicit goodbyes close conversations; unfinished threads can be resumed.

Use authored and procedural variations under context and memory constraints, not unbounded generation presented as intelligence. Preserve all existing safety gates and appropriate age-related relationship restrictions.

### Exploration and action
The Parkship and destinations contain walkable streets, rooms, caves, tunnels, stairs, cliffs, elevators and connected exterior approaches. Offer isometric or over-the-shoulder exploration where supported, first/third-person combat where the original architecture allows it, and consistent collision. Introduce low-gravity movement gradually and make it predictable. Combat pacing must not change with frame rate.

Investigate anomalies through navigation puzzles, environmental restoration, social interventions and combat encounters. Preserve the original's presentation options and age-related safety boundaries. Keep the cute/brutal settings coherent without escalating harmful imagery around child characters.

### Creation, construction and music
Expand the citizen creator, household layouts and modular Parkship landscaping. Players can choose and decorate settlement plots, grow gardens and develop recreational facilities. Keep the Music Studio and jukebox; regional instruments and community performances can unlock new themes. Treat existing music and character assets as reusable only where provenance and rights permit.

## 5. Cross-port strategy

Reuse first-game shared C99 systems and validated portability patterns as a starting point. Develop a distinct sequel project and content/save namespace when implementation is approved. Avoid copying unfinished platform-specific experiments indiscriminately.

| Platform | Proposed presentation and scope |
|---|---|
| GBA | Native 240×160; carefully composed 2D/isometric exploration with optimized 3D where it serves play. Fixed-point math, compact textures and animation, visibility cells, bounded resident work and scene-local memory reuse. Cartridge and RAM budgets must be measured before setting content limits. |
| PS1 | More visible geometry and interior detail using the existing console architecture; mitigate polygon wobble, clipping and pop-in. Measure executable/overlay memory and stack safety; retain stable streaming and memory-card saves. |
| Dreamcast | Larger texture and geometry budgets, smoother presentation, richer audio and controller support. Preserve coherent world simulation and robust VMU saving. |
| PS2 | Genuine native PS2 build if the first game's experimental port becomes sufficiently stable. Expand rendering and scene streaming within measured EE/GS/IOP budgets. Validate real audio, memory-card saving, controller semantics and disc boot. |

These are development targets, not a claim that any sequel ROM exists. Platform capabilities must be exposed through explicit feature flags. Every supported edition must deliver the same core campaign outcomes, travel and companion systems; visual detail and optional interface enhancements can differ. No platform should silently lose required content just to hit its frame-rate target.

Proposed optional first-game import: a versioned, bounded summary of avatar, pet, select relationships and ending flags, with a clearly described fallback for fresh games. Prototype portability before promising import between different physical consoles. Never overwrite a first-game save or make a sequel save readable by an incompatible original build.

## 6. Vertical slice and milestones

**M0 — preproduction and decision gate.** Review this proposal with the owner, establish the sequel's canon, inventory reusable assets and source rights, and record measured first-game memory/performance baselines. First-game CI and release work remain independent.

**M1 — Parkship prototype.** One small living district, a configurable day, a pet with care and learned behavior, six provisional residents, a house interior, one shop and a dialogue memory test. Test camera, traversal, needs and deterministic simulation on the native host before port work.

**M2 — Moon expedition.** An explorable off-world area with a return route to the Parkship, a short quest, an environmental puzzle, a combat alternative, an incident with persistent consequences, and reliable save/reload. Demonstrate that this is gameplay rather than a series of menu screens.

**M3 — hardware proof.** Produce experimental GBA and PS1 builds first, then evaluate Dreamcast and PS2 feasibility with their validated toolchains. Record per-scene FPS/TPS, frame-time distributions, peak memory, content footprint and load times. Check actual visuals and controls, including camera occlusion and clipping. Do not declare a 30 FPS milestone on the basis of host tests.

**M4 — campaign expansion.** Build the remaining regions one by one. Design resident roles, local activities, maps, interiors, enemy encounters, music and chapter progression before generating content. Evaluate each region's quality and technical budget instead of counting megabytes as a quality metric.

**M5 — complete campaign and free play.** Finish the Hoof, ending routes, postgame, accessibility/options and any supported first-game import. Run cross-port save, simulation and scripted full-campaign regression tests. Capture actual game footage before publishing promotional art or releasing a package.

### Initial acceptance gates

- Deterministic new game generation and meaningful state equivalence after identical scripted inputs.
- No lost, duplicated or corrupted save records after travel, restart or failed writes.
- A complete path between the Parkship and the first destination, with usable entrances and return navigation.
- A conversation whose response correctly reflects a real world-state change; one promise survives save/reload.
- Pet and resident animation remains recognizable, with no persistent flicker, major geometry clipping or unexplained speed changes.
- A sustainable 30 FPS target measured in representative scenes, with worst-case scenes disclosed rather than hidden.
- Platform builds, automated tests and reproducible release packages validated at exact commit revisions.
- Correct title on new game screens, credits, packaging, manuals, trailers and any future promotional materials.

## 7. Decisions still open

The owner may revise the Parkship concept, the literal nature of the Hoof, campaign tone, which original residents return, the extent of procedural world generation, visual style and hardware scope. These are proposals, not approved commitments. In particular, do not begin production art, write the full script, create sequel ROMs or lock the story ending on the strength of this document alone.

## 8. Continuity and source references

Use the first game's current design and existing implementation as the factual starting point: [Game design](../GAME_DESIGN.md), [story progression](../STORY.md), [shared architecture](../../ARCHITECTURE.md), [family free will](../../FAMILY_FREEWILL_ROADMAP.md), [Talk](../TALK.md), [GBA rendering](../GBA.md), [PS1](../PS1.md), [Dreamcast](../DREAMCAST.md), and [PS2](../../ps2/README.md).

Keep this sequel draft separate from current game bugfix and rename pull requests. Record actual tests and changed files when development begins.
