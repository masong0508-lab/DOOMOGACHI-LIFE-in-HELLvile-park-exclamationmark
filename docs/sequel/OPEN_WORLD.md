# Hoof: the open town around United Park

Owner's ask (December 20, 2026): "start expanding the town and world of the sequel to be more
open worldly and expansive (with better geometry on everything and coherency)".

Today the whole world is United Park: one 24x18-cell map (64 units a cell). This page is the
plan for a connected town around it, and the record of what phase 1 built.

## 1. The town plan

United Park stays the home base. The town grows around it the way a real market town grows
around its park: the high street runs on from the park avenue, the houses sit behind the
shops, the water lies below the park, and the fields and woods open out toward the survey
lands.

The world is a grid of **chunks**. A chunk is the size of the park (24x18 cells, 1536x1152
units). The park is chunk (0,0), so every park coordinate, anchor and save position stays
exactly as it is. The full plan is a 3x3 grid (72x54 cells, 4608x3456 units). Positions stay
16-bit.

```
 north: the Ridge (skyline only)
 +----------------+----------------+----------------+
 | (0,0)          | (1,0)          | (2,0)          |
 | UNITED PARK    | MARKET ROW     | EAST FIELDS    |
 | home, lab,     | high street,   | farm lanes,    |
 | market, band-  | clock square,  | hedgerows, the |
 | stand, basin   | town hall      | survey stakes  |
 +-------gate-----+----------------+----------------+
 | (0,1)          | (1,1)          | (2,1)          |
 | THE MERE       | FERRY LANE     | SURVEY WOOD    |
 | lake, foot-    | houses, St.    | forest toward  |
 | bridge, boat-  | Cuddles chapel,| the long ridge |
 | house, landing | allotments     | of the print   |
 +----------------+----------------+----------------+
 | (0,2)          | (1,2)          | (2,2)          |
 | THE RIVER      | MILL BRIDGE    | FAR BANK       |
 | laundry slip,  | the bridge,    | the disused    |
 | ferry crossing | the mill race  | landing        |
 +----------------+----------------+----------------+
```

How the districts connect:

- **The avenue becomes the high street.** The park avenue (row 13) leaves by the east gate and
  runs on as Market Row's road, with a pavement each side.
- **A lane goes north from the high street** to Clock Square. The clock tower is the town's
  landmark. It stands six storeys high, so it shows over the roofs from the street and the park.
- **A path goes south from the park** through the south gate, crosses the Mere on a wooden
  footbridge and reaches the lakeside promenade. From the promenade you look back across the
  water at the boathouse and the park's trees.
- Later phases open the promenade east into Ferry Lane, the high street east into the fields,
  and the river crossings in the south row.

### Each district has a job in play

| District | Places | What you do there |
|---|---|---|
| United Park | home, Park Lab, market, bandstand, survey basin, ponds, mill | Everything the game has today: the household day, the survey, the three park games, the Night Call, the relief order |
| Market Row | bakery, Two-Door Clinic, Parks Office, grocer, town hall, clock tower | Errands (bulk shop moves here in phase 2), the clinic for care days, the Parks Office for filing the Parks order |
| The Mere | footbridge, boathouse, ferry landing, laundry slip, promenade | Walks and outings, the ferry crew, firefly nights by the water |
| Ferry Lane | terraces, St. Cuddles chapel, allotments | Residents' homes, suppers at the chapel, Night Call escorts |
| East Fields, Survey Wood | farm lanes, survey stakes, the ridge | Survey jobs beyond the basin; the long print's other toes |
| The River row | laundry slip, mill bridge, far bank, disused landing | The ferry and the crossings the series cares about |

### Story places stay where the story put them

- The survey basin, the pegs, Park Lab, home and the bandstand do not move. Every quest keeps
  its anchors and its bearings. Bearings now work from anywhere in the town, because positions
  are town positions.
- The Parks order is still filed at the lab in the game. The Parks Office on Market Row is
  where the order is kept; phase 2 can move the filing beat there with the same save fields.
- Nana's pie-sticker tin turns up at the bakery in the pilot. Market Row's bakery is that
  bakery. "Number Nine" is the first game's quest; Hoof shows the bakery, not the quest.
- The Two-Door Clinic, the ferry, the laundry slip and the disused landing come from the series
  notes ([TV continuity](TV_CONTINUITY.md)). Here they are places, not events.

## 2. Coherency rules for geometry

- **Scale.** A cell is 64 units. A storey is 60 units. A door is 44 high and 28 wide. A window
  is 26 wide and 22 high, its sill 23 above the floor. A resident stands about 40 high. Street
  trees are 60 to 80 high. The park's home (two storeys of 66 under a 98 ridge) already fits.
- **The building kit.** Every new building is a kit entry: a footprint in whole cells, inset 5
  units from the cell edges, a storey count, a wall material, a roof and a door. Each renderer
  draws the kit the same way: walls, a wall foot, windows on each storey, a door on the street
  side, eaves 5 units past the walls and a sign over shops.
- **Roofs** follow [the shared roof rule](../ROOFS.md): a gable on the longer side, a rise of
  0.75 of the half span, at most 96 units, gable walls on the exposed ends. Towers get a pyramid
  cap. No flat slabs stand in for roofs.
- **Streets.** A road cell is the carriageway. A road always has a pavement or a gate beside it,
  and a kerb (a low stone step) where the road meets anything else.
- **Ground transitions.** Grass, pavement, cobbles, sand and water each have their own paint.
  Sand lies between grass or pavement and water. Water sits below the ground with a bank.
- **Nothing floats.** Lamps, benches, trees and buildings take their base height from the
  ground under them. A footbridge sits on posts that reach into the water.
- **Gates.** The park keeps its hedge. A gate is a gap in the hedge with a stone post each side.

## 3. Technical plan

### Shared data (`sequel/slice/town.h`, `town.inc`)

- Each chunk is a constant 24x18 character map in ROM (432 bytes). A chunk not built yet reads
  as void. `hoof_slice_tile` reads the town, so walking, bearings and saves use one map.
- New tiles: `r` road, `B` kit building footprint, `w` boardwalk or footbridge deck, `T` a
  street tree, and space for void. The park's tiles keep their meaning.
- The kit is a constant table of buildings in town cells. Props (lamps, benches, gateposts) are
  a second table. No allocations.
- `hoof_town_place` names the district or kit place under a position, for the HUD.

### Per port

| Port | Renderer | How it streams | Budget |
|---|---|---|---|
| GBA | `park_view.c` | A sliding window of 24x18 cells over the town (the same arrays as today). Inside the park the window is the park, so park frames do not change. Outside, the window re-centres in steps of four cells. | No new EWRAM for the window; town data is ROM. 30 fps on walks. |
| PS1 (`soft`, the fallback) and Dreamcast (default) | `park_view.c` | As GBA | As GBA |
| PS2 (GS, default) | `field3d` | The park and its first ring are built once into the static pool. Kit buildings and flat town ground are lean (runs of flat cells share one quad). | 32,000 static triangles, 12,000 a view |
| Dreamcast PVR (opt-in) | `field3d` | As PS2 | 24,000 static triangles |
| PS1 GTE field (default since Dec 24) | `p3_world.c` | The park at boot, then two district slots rebuilt in small steps. | See `sequel/ports/ps1/field3d/README.md` |

Later phases: field3d keeps one slot of static geometry per loaded chunk and rebuilds the slot
that falls out of range (a chunk at a time, spread over frames); the PS1 GTE field does the
same with its smaller tables; GBA keeps the window and adds far-chunk skyline cards.

### Saves

Positions are town positions in the existing x, y fields. Old saves are all in the park, so
they load unchanged. The 512-byte record has no spare byte left in its extension. Discovered
places are not saved in phase 1; phase 2 adds them with a new extension tag and keeps every
older tag loading.

## 4. Phase 1 (this session)

Build: the shared town data and kit; gates in the park hedge; Market Row and the Mere; the GBA
window; field3d town building; the PS1 GTE fallback; HUD place names; tests for walking
between districts and for old saves. Verify on GBA (both views), PS2 host GS, Dreamcast
Flycast and PCSX-Redux.

Results are recorded in section 5.

## 5. Phase 1 results (December 21, 2026)

Built:

- `sequel/slice/town.h`, `town.inc` (included by `slice.c`): the 3x3 chunk grid, Market Row
  and the Mere as ROM maps, 13 kit buildings, 25 props, lake depth, place names. Gates in the
  park hedge: east at the avenue (row 13), south at column 13 with a new path.
- Software field (`park_view.c`, `town_view.inc`): a sliding 24x18 window (no new arrays; it
  is the park while the park is in view, so park frames are unchanged), the kit, lamps,
  benches, gateposts, deck rails, lake water, road kerbs and centre line, kit roof shadows.
- 3D field (`field3d/f3_town.inc`): the town built once with the park on the PS2 and the
  Dreamcast; the sign atlas gains the town's words; figures stand on decks.
- PS1 GTE field (opt-in): outside the park it hands over to the software field.
- The HUD names the place (HIGH STREET, CLOCK SQUARE, BAKERY, FOOTBRIDGE, PROMENADE...).
  The map view shows the district you stand in.

Budgets and measurements (emulators):

| Port | Walk | Memory |
|---|---|---|
| GBA (mGBA harness) | Park legs 30.0 drawn fps, as before (avenue work 31.8 ms, 1.1 ms over the old build). High street, square and promenade 29.3-30.0. The gate approach (x 1344-1600, park and street both in view) draws 22.6 fps: the open item for phase 2. Window shifts cost up to about 20 ms once. | EWRAM `.bss` 212,996 B (+2.7 KB: 128 cast patches). IWRAM unchanged. |
| PS1 soft (PCSX-Redux) | With the merged PS1 speed fix: park, gate, high street and the Mere walks 30.00 fps (back leg 29.96); `test_card.py` home, lower, overview, avenue and notebook 30.00. | 875 KB below the stack top. |
| PS2 GS (host GS) | 35 previews, all within 12,000 triangles a view; town views 1,036-8,298. | 31,628 static triangles (cap 36,000), 272 KiB textures. |
| Dreamcast PVR (Flycast) | Town walk: 301 ticks every 600 frames, worst work 29.8 ms, 0 ticks over 33.3 ms. | 24,730 static triangles (cap 24,880); mesh BSS under the 3.5 MiB gate. |

Saves: positions are town positions; old saves load (GBA journey with old ROM flash, PS2 and
host fixtures, `test_slice` town save round trip).

## 6. Phase 2 results (December 21, 2026)

Built:

- **GBA east gate back to 30 fps.** A HUD cache (the field records its HUD with a hash; a page
  that already shows it keeps its bands: about 3 ms a frame everywhere), the park's hedges
  toward the town keep a tree every other cell (the high street and the Mere show through),
  buildings wholly behind the walker are left out, and a window shift is staged three rows a
  frame into a second copy (one 15 ms fill became about 2.5 ms on six frames).
- **3D field slots.** The static pool holds the park and the ground round the town; each town
  district is built into a slot of its own (pool, back-face planes, runs, object range) when it
  is among the districts nearest the walker, two build steps a frame, the district underfoot at
  once. Three slots on the Dreamcast (two shown, one building), four on the PS2. The Dreamcast
  keeps byte normals for back faces (4 bytes, not 16, a triangle) and moves each plane with its
  triangle in the in-place sort.
- **Ferry Lane and East Fields** with the same kit and rules (gates with posts, kerbs, hedges
  with gaps, signs). The promenade runs on into Ferry Lane; a lane drops from Market Row past
  the allotments; St. Cuddles stands on its green; the high street leaves as the farm lane past
  the farm, the barn, a pond and the survey line.
- **Places seen** (districts walked into) saved under a new `HFXT` extension tag. Records with
  no district seen keep their old tag byte for byte; older builds see an unknown tag and keep
  the bank safe. The map view counts districts seen.
- **Desks with jobs.** The Stores sell the market's provisions (basket and bulk shop), the
  Two-Door Clinic hosts a personal care day, and the Parks Office takes the filed relief
  receipt as Park Lab does. Each needs the relief order filed, as the market does.

Not done in phase 2: the PS1 GTE field still draws the park only and hands the town to the
software field (it is opt-in; its tables need the same slots).

| Port | Phase 2 measurements |
|---|---|
| GBA | Phase 1 walk, ten legs: every leg 29.8-30.1 drawn fps (gate approach 22.6 -> 30.0; avenue work 31.8 -> 29.2 ms); worst frame 35.8 ms (was 53). Ferry Lane and East Fields legs 29.8-30.0. EWRAM `.bss` 219,732 B. |
| PS2 GS | Park 20,422 triangles (cap 22,000); largest district 5,613 (slot cap 8,000), 140 objects (range 260); 42 previews within budget. |
| Dreamcast PVR | Park 16,202 triangles (cap 16,400); largest district 4,678 (slot cap 5,200), 123 objects (range 180); mesh BSS 3,641,936 of 3,670,016 B. Flycast walks through all five districts: 301 ticks every 600 frames, no tick over 33.3 ms (worst 33.2 ms). |
| PS1 soft | Ferry Lane and East Fields walk 30.00 fps on every leg; `test_card.py` 38 boots, 30.00 fps on its five screens. |

## 7. Next phases

- The PS1 GTE field in chunk slots (as field3d now does).
- Survey Wood and the river row (the laundry slip, the mill bridge, the far bank and the
  disused landing); residents walking the streets; far-chunk skyline cards on the GBA.
- More desk jobs as the story grows: done December 25, section 10 (every outer district has a desk).
- The relief text names the Parks Office as well as Park Lab: done.

### 7.1 Elevation that differs in every save (owner, December 21)

Each new household gets its own landform. A seed made when the save is created shapes the hills,
dips and banks of the town, so no two games share the same ground. The plan:

- **One seed per save.** A 32-bit terrain seed is written once, at "New story", in the save's
  extension block. Old saves get a fixed seed that reproduces today's flat-ish town exactly, so
  nothing moves under an existing player.
- **Height from the seed, never stored.** Each chunk's corner heights come from the seed and the
  chunk's grid position (value noise with two or three octaves on the existing 64-unit cell grid,
  fixed point). Any port can rebuild any chunk from the seed alone, so streaming stays cheap and
  the save stays small.
- **Rules that keep the town coherent.** The generator works around the plan, not over it:
  - Story places keep their ground: the survey basin, the pegs, home, the lab, the bandstand and
    each district's gate and street stay at authored heights.
  - Streets and paths follow the land within a gentle slope. Where a slope is steeper, the
    generator cuts steps or a ramp with kerbs.
  - Buildings sit on level pads. A pad that meets a slope gets a plinth or a retaining wall, so
    no building floats or sinks.
  - Water lies flat. The Mere and the river keep their level; banks slope down to them.
  - Hills rise most in the outer districts (East Fields, Survey Wood, the far bank) and least
    in the town centre.
- **What the player sees.** Raised lookouts over the Mere, a hill road out of East Fields, a
  sunken lane, terraces of houses, and views from high ground across the town to the clock tower.
- **Per port.** The heights already feed every renderer (`height[][]` in the software field,
  field3d's terrain, the PS1 GTE field). The GBA and PS1 budgets must still hold 30 fps: steeper
  land shows more ground rows, so measure the worst seed, not an average one.
- **Tests.** The same seed always gives the same town on every port (hash the generated heights
  on each). A sweep of seeds must pass the rules above: no step in a street beyond the slope limit,
  every building pad level, every story place at its authored height, every district reachable.

#### 7.1 built (December 21, phase 3)

- **Seed.** `HoofSlice.terrain_seed`, drawn (from the frame count) when a household that has
  never walked into the town enters the field, and kept in the save from its first walk into the
  town, under a new `HFXU` tag (HFXT with the four IDs packed one byte each and the seed after
  them). A park-only record keeps its older tag byte for byte, so older cartridges and every
  park-only save test read it as before; the park itself never changes. Households that walked
  the town before landforms existed (HFXT, phase 2) keep seed 0, the authored ground. The
  late-game fixture re-encodes to its original bytes.
- **Generator** (`town.inc`, integer only). A corner cache (4 KB) rebuilt from the seed: a
  chamfer distance to held ground (streets, paving, pads, water, void, the whole park), two
  octaves of value noise on an 8- and 4-corner lattice, an amplitude blended between district
  centres (Market Row 32, Ferry Lane 56, the Mere 88, East Fields 120 units), eased in over six
  corners, whole steps of four units. `hoof_slice_ground` adds it, so walking, props and every
  renderer follow the same hills. A new landform is built a row at a time (free cells, distance
  seeds, two chamfer passes, the noise; flat until done) while the household is still in the
  park: on the GBA in the wait before each flip that has more than 48 scanlines spare, elsewhere
  two rows a tick. Loading a save builds it at once (about 0.2 s on the GBA, in the load).
- **Rules, checked over 400 seeds** (`test_slice`): park, story anchors, streets, paving, pads
  and water at authored height; worst step 28 units between neighbouring corners (about 24
  degrees); highest hill 92 (Survey Wood's open ridge); every seed hilly; the same seed always
  gives the same hash. Reference hashes since Survey Wood's bend (December 23): seed 1 e89ca25c, c0ffee ebf9d861,
  12345678 663c4b47; seed 0 (flat) 5b410b87.
- **Cross-port hash.** Each port logs `Hoof: terrain seed=... hash=...`. Host, GBA, PS1, PS2
  previews and the Dreamcast host test agree for every seed tried (d1308195, f6ed96f6, 565e0810,
  4cf932c6, 99b27a1e, 4b90d777, c0ffee, 64c4b906).
- **Renderers.** Software field: hill grass as one face per two-by-two block (a cell at a time
  where a block mixes ground), far off only the shaded slopes; hedges split where heights
  change; town hedgerows keep a tree every other cell; props and street trees stand on the hill.
  field3d: hill cells shaped (PS2 two by two a cell; Dreamcast blocks of two cells), props and
  trees on the hill, districts rebuilt when the landform changes; previews and the Dreamcast
  host test run two seeds and fail if a pool fills.
- **Worst seed** (4b90d777, the hilliest of 2,000): GBA every walking leg 29.8-30.0 drawn fps
  except the east-gate approach at 28.9; PS1 30.00 on every leg; Dreamcast over 200 seeds the
  largest district is 5,040 triangles (cap 5,200) and 194 objects (cap 240); PS2 largest 7,501
  (cap 10,000). With Survey Wood on the worst seed: GBA East Fields approach 28.8, the walk
  through the wood 28.1-30.0 (the first leg down from the gate 28.1), the hut and the street
  into Ferry Lane 30.0; PS2 largest district 7,432; Dreamcast (200 seeds) largest 5,040
  triangles and 193 objects.
- **Survey Wood (2,1).** Woods south of East Fields (a gate in its south hedge) and east of
  Ferry Lane (its street runs on through a gate): a gravel wood path from each, the SURVEY HUT
  in a clearing, open ground on the ridge. HUD: WOOD PATH. The walk test enters it from the
  fields and leaves into Ferry Lane.

#### Phase 4 (December 22): speed, the river row

- **The landform's shape once.** Where ground may rise and how far each corner is from held
  ground do not depend on the seed: `hoof_town_prepare` builds them once at boot (GBA about
  0.1 s). A seed costs only its noise, from lattice values cached per seed, the same heights and
  hashes as before (GBA 29 ms in all, was about 0.2 s). The GBA builds a new landform in the
  wait before each flip that has room, and a row a tick only after four seconds (the household
  needs about six to leave the park); the Dreamcast and the PS2 build it at once on entering the
  field, before any district; the PS1 eight rows a tick. The height hash is folded in row by row.
- **GBA frames with the crowd on.** Hill faces by distance (sunlit slopes to 250 units, faces of
  four cells by two past 400, none past 640, where the lawn's far haze stands for them); the
  town windows draw land and things to 660 units, skyline cards beyond; window shifts are staged
  two rows a frame, only after a frame under 29 ms of work unless the walker nears the full-fill
  edge; window corner heights read the relief cache directly; kits and props are drawn from a
  cursor over their sorted rows; town hedgerows keep a tree every fourth cell.
- **The river row** (rows 36-53). The river runs the whole row. The River (0,2): the riverside
  road from a gate in the Mere's south hedge, the WASH HOUSE and its river steps, the ferry
  crossing (a jetty each bank). Mill Bridge (1,2): the plank bridge from a gate in Ferry Lane's
  south hedge, the MILL and its race under the road. Far Bank (2,2): the BOAT SHED and the
  disused landing's broken planks, a path from a gate in Survey Wood's south hedge, open ground
  on the south bank where the landform rises. The bank path joins the three on the south side.
  HUD: RIVERSIDE, RIVER STEPS, FERRY CROSSING, MILL BRIDGE, MILL RACE, OLD LANDING, BANK PATH.
  The laundry slip stays at the Mere, where phase 2 put it. The mill bridge is two cells wide.
  Reference hashes since the bending wood path (Dec 23): seed 1 7f47ea08, c0ffee 9549ef1d,
  12345678 01c8e06b, 565e0810 7e97d3b3, 4b90d777 86e167c2; the 400-seed rules hold (worst step
  28, highest 92).
- **field3d.** Level plateau cells on the hills join flat runs; hedge runs on the hills go on
  within one four-unit step and stand on the lowest ground. The Dreamcast's Market Row on seed
  565e0810 had overflowed its 5,200-triangle slot since the kit went to eighths (the host test
  failed). With the wall-side boxes of the other stream (ef1f54b0) the largest district is
  4,836 triangles over 200 seeds plus 565e0810, 4b90d777 and 64c4b906.
- **Measured after merging the other stream's GBA speed work (d75e3d6f, 5781866a)**, crowd
  on, mGBA harness, drawn fps per walking leg, seed 565e0810 / the hilliest 4b90d777: Market
  Row 30.0 / 29.9, high street, farm lane, fields, wood approach, wood path, wood street, Ferry
  Lane, the Mere, the Mere bridge 30.0 / 30.0; park to the south gate 30.0, footbridge 30.0,
  Mere gate 29.9 / 29.9, riverside 30.0, riverside east, mill road, mill bridge, bank path, south
  bank 30.0, far bank 29.8 / 30.0; lane to Ferry Lane 30.0. PS1 software field (seed 99b27a1e):
  30.00 on every river-row leg but the Mere gate (29.72) and the riverside road below it
  (28.08), where the Mere's three south houses fill the near view.
- **The PS1 GTE field draws the whole town (Dec 23, opt-in `gte3d` disc).** See
  `sequel/ports/ps1/field3d/README.md`: 8-byte vertices with a table of colour pairs, the
  town's far ground and distant blocks at boot, two district slots built a step a frame, the
  software field no longer linked into that build. The gte3d EXE ends 91,772 B below the stack
  top (it did not link before: 55,432 B). Frame rates are in the README; the default software
  disc is unchanged.
- **PS1 GTE field speed round (Dec 24).** Every measured walk now runs at 29.5 to 30.0 fps in
  PCSX-Redux (was 17 to 30). The EXE ends 79,260 B below the stack top. The figures and the
  causes are in `sequel/ports/ps1/field3d/README.md`, "Speed round (Dec 24)".
- **The PS1 GTE field is the default (Dec 24, owner's decision).** `-DHOOF_PS1_FIELD=soft` still
  builds the software field, and CI plays both. The 3D town gained baked light, building shadows,
  the hours, lit windows and lamps, rain and mist, and new textures; walks run at 29.7 to 30 fps.
- **The same light, textures and hours on PS2 and Dreamcast (Dec 25).** In the shared field3d
  world: see `FIELD_3D_OVERHAUL.md`, "Light, textures and hours (Dec 25)".

### 7.2 Livelier and less like a tile editor (owner, December 21)

The owner's note: the world should look less like a tile-based RPG Maker game. What gives that
look away today, and what replaces it:

- **The grid shows.** Ground materials change on cell edges in straight lines. Replace with
  blended edges: worn grass at path sides, irregular verges, soil patches, puddles, curved paths
  that follow the land, corners rounded where streets meet.
- **Everything is repeated.** Same tree, same bench, same house. Use variation from the kit:
  several tree shapes and sizes, seasonal and per-seed tint shifts, houses with different doors,
  window boxes, chimneys, paint and roof colours, gardens and fences that differ per plot.
- **Nothing moves.** Add ambient life (as the PS2 town did): residents walking errands on the
  streets with their own routines, pets, birds, laundry and flags in the wind, chimney smoke,
  rippling water, boats at the ferry, swaying crops, lit windows that switch on at dusk.
- **Flat lighting.** Time of day should carry the scene: long shadows morning and evening, warm
  dusk, night with lamp pools and lit interiors, weather (rain with puddles, fog by the Mere,
  wind days).
- **Hard world edges.** Distant layers instead of walls of trees: hills, the far bank, the town
  skyline from far chunks (skyline cards on the GBA), so the world reads as larger than its map.
- **Sound follows the place** (handled with the audio work): birds in the park, market bustle,
  water at the Mere.

Each item is measured like the field overhaul: before/after captures on every port, frame work
on the GBA walking legs, and memory per port. The GPU fields (PS2, Dreamcast, PS1) take the
richer versions; the GBA gets the cheapest form that still reads.

## 8. Livelier town: results (December 22, 2026)

What section 7.2 asked for, as built. Everything is a pure function of the life clock, the day
counter and a position (`sequel/slice/town.h`, `town_life.inc`); nothing allocates.

**Clock, light and weather.** The life clock counts field ticks from the first step (a fresh
still view redraws identically). The outdoor day starts at 08:00; a game minute is one second,
so dusk falls after about ten minutes of walking. Light: day, low sun (before 09:00 and after
16:30), dusk, night (20:00-05:00). The home day picks the weather: the first two days are fine,
then about one day in eight is wet, one misty, one windy. Dusk and night use the field's evening
paint; the Night Call keeps its own evening.

**Residents on the streets (the owner's priority).** 62 walkers on 30 errand routes and standing
spots in all five districts: bakery to the town hall, clinic to the stores, terraces to the tea
room, round Clock Square, down the lane to St. Cuddles, laundry to the ferry office, out along
the slip and the ferry landing, the allotments, farm to barn, and people who stop a while (a word
at the bakery door, under the clock, the cafe tables, the chapel steps, waiting for the ferry).
Each keeps its own hours: Market Row is busiest at midday, a dog walker is out before breakfast,
the ferry crew late; at 02:00 at most four are out, at noon over thirty. Rain and mist keep a
third indoors. Walkers keep to one side of the path, so people going opposite ways pass.

- Who: the game's own citizens. The game picks roster citizens once (grown-ups for grown-up
  slots, children for kid slots, never the story cast) and draws their own chibi bodies (the
  original's `bodyspr` art). The GBA links the original cartridge's premade pose blob (every
  roster citizen's 16 poses, painted by the same renderer at build time) and decodes a pose in a
  few hundred bytes of copying; the other ports paint one pose a frame (two on the PS2) into a
  small cache.
- Kids (the cute filter): a child walker goes out only between 09:00 and 17:00, never in rain,
  and only beside its grown-up (the walker before it, same route, a step behind). Tested.
- Anti-flicker: `crowd_pick.h` (the flicker stream's caps: GBA 6, PS1 10, PS2 16; the Dreamcast
  8, its field's atlas cells), nearest the lens first with hysteresis and id tie-breaks, back to
  front; a walker is drawn only once a pose of its own is ready; the GBA's cap also follows the
  frame time (one step at a time, at most one change in half a second). GBA flicker suite,
  standing: avenue, high street and promenade 0 blinks, 0 toggles.
- 3D fields: an atlas texture of 16x32 cells (16 on the PS2, 8 on the Dreamcast); a walker keeps
  its cell while drawn; the atlas is sent only when a pose changes.

**Ground without the grid.** Worn verges where town grass meets paving (ragged earth and pale
grass across the cell edge; decals on the GPU fields); puddles on the paving on wet days; the
Mere's ripples move with the clock. Not done: rounded street corners and curved paths (they need
the map's tiles to change, and the terrain stream owns the ground builder).

**Variety from the kit.** Each plot paints its own door (eight paints), homes carry window boxes
with their own flowers and a chimney at the end the plot picks; the town's street trees vary by
place. Same choices on every port (the town's position hash).

**Ambient life.** Chimney smoke from homes in the cool of the morning and evening (leaning in the
wind); boats bob at the ferry landing and the slip; the Clock Square flag and the washing by the
slip move in the wind (the washing is taken in when it rains); two flocks of birds cross by day;
lit windows and lamp pools at dusk and night.

**Light and weather.** The sun crosses east to west, low and warm morning and evening; moon and
stars at night (a navy sky on the GPU fields); grey overcast and rain streaks on wet days; mist
over the far ridge (the PS2 draws its fog in to 90-620 units).

**Distance.** The software field (GBA, PS1, Dreamcast fallback) stands every kit building beyond
the drawn land on the horizon as a card in its own far colours: the clock tower and the next
district's roofs show over the trees from the Mere and Ferry Lane. The GPU fields keep their hill
ranges and the districts they stream.

| Port | Frame time | Memory |
|---|---|---|
| GBA (mGBA harness, ten town legs and ten Ferry Lane / East Fields legs, after the terrain merge) | 29.5-30.1 drawn fps on most legs; 28.4 on the Market Row leg where the household's first landform finishes building (the terrain stream's build alone: 29.5 there) and 28.9 on the lane into Ferry Lane (alone: 30.0). On the GBA the crowd updates at 15 Hz (drawn every frame) and the verges and the residents' shadows are left out. Flicker suite: avenue, high street and promenade standing 0 blinks, 0 toggles. | EWRAM `.bss` +1,672 B (the crowd's poses, places and shrink scratch use the core's scene scratch, 3.6 KB, while the field runs); ROM 10.3 MB (+4.4 MB: the premade pose blob) of 32 MB |
| PS1 (PCSX-Redux, default disc) | Town walks 30.00 on every leg; pinned 13:00: one leg 29.95; pinned rain: 30.00 (before the terrain merge). After it: town walks 30.00 on every leg; `test_card.py` 38 boots passed | 737 KB left below the stack top (roster and gene tables linked) |
| PS2 GS (host GS previews) | every view within 12,000 triangles (largest 10,033 on a hilly seed) | atlas 128x64 |

**Into main (December 22, 2026).** With the hills, the livelier town and the console extras
together, the GBA pocket-loupe spot (the walk east of the avenue) drew 26.7 fps, so three
GBA speed-ups came with the merge, each drawing the same picture: the lawn's rows are filled by
four-word store-multiples from fast memory (not one DMA a row), grass tufts are picked without a
library division a cell, and each town row visits only its own buildings and props (and only
scans for deck rails and hill blocks on rows that have them). The landform's hash for the log
is folded a few rows at a time in the wait before a flip (it was one 8 ms frame when the hills
finished building mid-walk), and on the GBA a window shift stages two rows a frame (one when
only the landform changed). The spot now draws 29.7 fps (main alone: 29.0), Riley's lab path
30.0; all 100 GBA Hoof journeys pass.
| Dreamcast PVR (Flycast) | walk-speed gate passes; town walks at 08:00, noon, dusk, night, rain and mist held 0 ticks over 33.3 ms before the terrain merge; after it one tick over in each walk (34.5 ms at the first landform build; the terrain stream's build alone: 37.1 ms there) | mesh BSS 3,663,590 of 3,670,016 B; largest district 5,122 triangles on a hilly seed (cap 5,200); the kit builds in eight steps, props and woods on their own |

Open: the GBA legs under 30.0 (worst where the first landform finishes); the Dreamcast's tick at the first landform build;
rounded corners and curved paths; skyline cards on the GPU fields; the PS1 GTE field (opt-in)
has no crowd. Captures: `/tmp/claude-0/s/714817622532/scratchpad/lively/` (sheet-gba-before-after.png,
sheet-dc-before-after.png, ps2/sheet-weather.png, ps1/sheet-t1.png).

## 9. Section 7.2 leftovers (December 23, 2026)

- **Rounded corners and a bending path.** `hoof_town_corners` (town.h) marks the town cells where
  paving, gravel or soil turns or meets grass at a corner; the renderers lay a quarter-round
  fillet there (grass over a path's outer corner, the path into grass at an inner one). Looks
  only: walking still goes by tiles. The 3D fields draw them live near the walker from a table
  built once, with the ground's own material and light (no static triangles: the Dreamcast's
  district caps are full); the software field from a per-window cache, to 520 units (380 on the
  PS1). The Survey Wood path now bends round two trees (its tiles and the forager's route
  follow; terrain reference hashes: seed 1 e89ca25c, c0ffee ebf9d861, 12345678 663c4b47).
  **Not on the GBA:** even cached, fillets within 300 units cost most town legs 0.5-2 fps.
- **The distant town on the 3D fields.** Kit buildings of districts no slot holds stand as plain
  blocks with their wall colour and roof, from 400 units to the far plane, fogged with the rest.
- **Survey Wood has errands:** a woodsman along the wood path, a forager down from the East
  Fields gate, the surveyors between their hut and the path, a word outside the hut (6 walkers,
  68 in all).
- **Mist on the Dreamcast:** the PVR fog table is rebuilt when the weather's fog distances
  change (`f3_fog_range`), so mist draws the fog in to 90-620 units there as on the PS2.
- The PS1 GTE field still has no district slots (the other stream's), so no crowd there.

After merging the river row and the other stream's GBA and terrain speed work (9dc47af8 is
"before"): the corners, verges and distant blocks cover the river row too (7, 4 and 1 corner
cells in The River, Mill Bridge and Far Bank). Survey Wood's bend changes the seed hashes the
ports print (4b90d777: 86e167c2).

| Port | Before (9dc47af8) | After |
|---|---|---|
| GBA, seeds 565e0810 and 4b90d777 (crowd on): ten legs through the town, ten through the river row, five down the lane, the 19 town-route legs and five Survey Wood legs | every leg 29.8-30.1 (Mere gate 29.9, far bank 29.8 on 565e0810) | the same on every leg; the Mere bridge reads 29.9 (one video frame more in its window; work 16.5 ms either way) |
| GBA, 20 park legs | min 29.9 (riley home to stage) | min 29.8 (jules return to stage; work 30.3 ms as before) |
| GBA memory | | EWRAM `.bss` +80 B (231,876 B), ROM +116 B; corners stay off on the GBA |
| PS1 | | town walks 30.00 on every leg, the wood path down 29.81; 731 KB below the stack top |
| PS2 GS previews | | largest view 9,072 triangles (12,000) |
| Dreamcast (Flycast) | town walks, Survey Wood and the river row: 0 ticks over 33.3 ms | the same, worst 31.8 ms; walk-speed gate passes; largest district 4,836 triangles (5,200); mesh BSS 3,667,482 of 3,670,016 B |

## 10. Work in every district (December 25, 2026)

Every district past Market Row now has one desk with its own short list. Walk up to the door and
press A. A desk opens once the relief order is filed, like the grocer and the clinic. Each choice is
one household day. The desks reuse the household's existing plans, so costs, needs and saves do not
change.

| District | Desk | What you can do there |
|---|---|---|
| Ferry Lane | St Cuddles | One bowl (5 funds), two bowls (9 funds), serve supper (earn 2 food) |
| The Mere | Ferry | Crew the ferry (paid), ride across together |
| East Fields | Farm | Pick rows (earn 2 food), buy 6 food (30 funds) |
| Survey Wood | Survey hut | Map trails (skill 40), lead a census (skill 80) |
| The River | Wash house | Fold linens (paid), rest and eat (1 food) |
| Mill Bridge | Mill | Carry sacks (paid), buy 2 food (12 funds) |
| Far Bank | Boat shed | Paint hulls (paid), practice work (6 funds) |

- **Help wanted.** Each day one of the seven desks needs hands. A day's work there pays 6 funds more.
  Meals, shopping, trips and practice do not. The Parks Office board names the desk and its bearing.
  After the Quiet Beat ends, the field line shows it too (HELP, the job, the direction). The card
  comes from the day and the residents (`hoof_slice_help`), so nothing new is saved.
- **Where it lives.** `town.h` / `town.inc`: `HOOF_DESK_*`, `hoof_town_desk_spot`. `slice.c`:
  `hoof_desk_action` (each desk's list), `hoof_slice_help`. `home_day.h`: the `HOOF_HOME_TOWN` page.
  `game.c`: `desk_texts` and `draw_desk_choices`. To add a desk, add a line to each table.
- **A bug this fixed.** In the normal 3D view, A jumped in front of the grocer and the clinic instead
  of opening them. Their menus opened only from the map view. A now opens every desk; R still dashes.
- **PS1 memory.** The disc builds its menu pages, household rules, studio and save code for size.
  It ends 81,184 B below the stack top (76,556 B before; the floor is 73,728 B). Field speed is the same
  as the last commit on all ten town legs.

Checks: the host tests walk from home to every desk, play each choice for both residents over twelve
days, and open every page through the pad. The GBA journey walks to St Cuddles for a bowl and on to
the ferry for a shift. The older `test_quiet_gba.py` journey failed its
speed limit here (28.2 fps on the GBA market-to-lab walk, limit 29); section 11 fixes it.

## 11. GBA walking speed (December 25, 2026)

The park avenue was the slow place: 32 to 34 ms of work a frame, and two screen refreshes are 33.3 ms.
The outer districts already held 30. The picture is the same: 3,266 frames of five walks, raised lens,
were hashed on the old and the new cartridge and none differ. The low lens (3,266), a second landform
(3,266) and a long wait into the evening clock (1,638) match too.

- **Filling rows.** `fill_band` (`park_view.c`) puts a band's edges in order and drops a band off the
  page once, not once a row. A frame fills about 900 rows of three words, so the set-up was the cost.
- **Only what the lens sees.** Ground cells are taken from the lens's real width. The old test was
  about two cells too wide on each side at 400 units.
- **Ground in fast memory.** `terrain` runs from IWRAM. Its rare parts (water, tufts, kerbs, the avenue's
  borders) stay in ROM (`PARK_COLD`). One row shares one projection (`ground_piece`). Path marks thinner
  than a screen row are skipped.
- **Shadows by roof.** A roof's box is tested before its patches (`cast_roofs`, every port).
- **The survey rim** reads its ground heights once.

| GBA walk, drawn fps (work ms) | before | after |
| --- | --- | --- |
| market to lab | 27.6 (32.5) | 29.9 (29.0) |
| lab to market | 27.8 (32.0) | 30.0 (28.9) |
| home to bandstand | 27.3 (33.7) | 30.0 (30.3) |
| bandstand to lab | 28.1 (31.7) | 30.0 (28.5) |
| home to the high street | 28.3 (31.6) | 30.0 (28.5) |
| slowest leg of all, rain | 26.8 (34.0) | 30.0 (30.6) |

Measured on libmgba: 25 legs in clear, rain, fog and wind, five more landforms, and the low lens. No leg
is under 29.9. `test_quiet_gba.py` passes at its own limit of 29 (the walk reads 30.0).

**Memory.** The IWRAM overlay slot grew from 10,292 to 12,216 bytes. The main stack has 6,320 bytes
(the limit is 6,144; Hoof uses about 2,000), so the next hot function must replace one. EWRAM has
29,444 bytes free. The PS1 disc still ends 81,184 bytes below the stack top.
