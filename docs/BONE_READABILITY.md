# Bone level legibility

## Cross-port geometry pass

The Cathedral entrance has two lower stone shoulders and a raised mosaic
crown, with flagstones framing the approach. Capital puts taller carved
piers along the avenue and raises the existing Ossuary Gate's ceiling.
The authored floor elevations, solid cells, triggers and encounters match
the previous maps. Both use the existing materials and open roof spans.

The GBA's full 24-window census passed. The two Cathedral windows held
15.9 drawn FPS. Capital held 17.4 in first person and rose from 17.8 to
18.2 in third person. See the [GBA performance table](GBA.md#current-gba-performance-status).

## PS2 graphics pass

Carved slab mortar and brighter bone friezes give the ossuary walls a
more legible structure. Stained glass uses framed, faceted panes with
warm highlights and cool insets. Cathedral frames the arch with
crimson masonry and adds a light pool at the entrance. Capital extends
its paved route toward the player start, adds flagstone edges and uses
stained glass to mark the approach. Both previews face the route and
pan through a small arc. The combat HUD uses dark crimson and ivory
from the start of both levels.

The authored changes cover materials and lighting. Cell solidity,
heights, flags, tags, and thing placement match the previous maps.
The rebuilt art uses the same texture count and sizes.

## Current GBA validation

The native Cathedral reference calls for a red approach, skull masonry,
stained glass framing a dark central entrance, and readable goal, health
and ammo text. The Cathedral facade now places its existing stained glass
one tile closer to each side of the arch and lights the red approach
separately from the outer stone. The matched GBA approach captures show
the windows framing the arch later into the walk. The same map tiles
keep their original solidity and height. Capital's navigation cues are
its lit market roads, gates and contrasting stone.

Both GBA maps use larger skull reliefs, wider outlines around the glass,
and less speckled red paving. A quieter skyline separates Capital's
facades from the horizon. The baked assets occupy ROM and use the
existing raycaster and texture cache.

Two wall texture samples now fit inside each ray. At 96×64 the enlarged
columns hold a two-pixel sample and a three-pixel sample, so the skull
reliefs and glass have visible detail inside the previous five-pixel
bands. The geometric edges and vertical rows still use the coarse ray
grid.

Distant bone masonry uses the two original wall texture samples. This
preserves mortar joints and skull relief at a distance. At fixed
120×80, the Capital courtyard masonry matches the restored wall art.
Cathedral's arch can show the revised vault from the approach.

Opaque living enemies and pickups can shade two horizontal samples per
ray through 2× magnification. The sprite can advance by half a ray even
when Smooth turns off its ground shadow. Signed horizontal texture
offsets keep clipped and near sprites visible. A fixed-camera Cathedral
checkpoint shows a red key that was lost at the same position on the
older renderer. Close transient effects retain their projected centres
at a capped size, which keeps impact bursts from covering the view
during a fight.

GBA floors and ceilings in both maps have dedicated materials. Broad
stone joints show where the steps end, red flagstone marks the walkway,
and recessed slate panels with wider pale ribs separate the vault from
the wall. The rays still use the authored heights, light and collision.
The horizontal materials also apply when a plane is visible through an
opening. At fixed 120×80 in the east chapel, the changed pixels are all
in the visible ceiling. Four matched portal views with a lit torch
beyond the opening are pixel-identical to the previous ROM.

Inside Cathedral's enclosed rooms, the renderer can skip the work of
building and drawing billboards fully hidden by opaque walls. Open
arches and windows still show the scene beyond them, which was checked
with a lit torch placed behind the opening. The third-person eye can
stay outside as the player crosses a threshold. The room budget starts
when the eye actually goes under the ceiling. The east chapel spent
more of its third-person draws at the sharper 120×80 tier in mGBA.

The mGBA movement census drew 17.00 and 16.93 FPS in Cathedral and
17.69 and 19.14 FPS in Capital, first and third person respectively.
Every frame in those four windows used 96×64 or 120×80 for the world.
The HUD was drawn at 240×160. The engine checks every 96×64 scaler
output pixel and the VRAM guard after the final row. It also checks that
both palette banks change inside VBlank, including during a damage tint.
The 24 and 30 drawn FPS targets remain open across both levels. The
floor and ceiling art build reached 25.50 FPS at the third-person
Capital gateway checkpoint. See the
[measured camera results](GBA.md#current-gba-performance-status).

## Earlier passes

These notes record successive iterations and the test status at the time.

## Visual guidance

* **Bone Cathedral**: The central carpet aisle brightens (11 to 14) while pews
  darken slightly (10 to 9). Nave stone (10 to 11), doorway (12 to 14),
  narthex (11 to 13), apse steps (12 to 13), and the organ arena
  (11-13 to 12-14) now have distinct brightness zones. Choir-wave trigger
  cells R/Q/V inherit the changed carpet light, preserving their tags.
  Existing stained-glass windows and skull mosaics add ten visual wall
  landmarks along the nave. Their collision, height and floor remain intact.
* **Bone Capital**: Rock paving drops from light 11 to 10, roads/market gore
  paving rises 11 to 14 and gateways rise 12 to 14. Ambient rises 9 to 11.
  Existing skull mosaics and stained glass distinguish twelve wall locations
  near approach roads, market turns and the upper citadel. The GBA's far
  distance fade is capped at 6 instead of 9 on Capital via the existing
  128-entry setup lookup table, with no added pixel or ray work.
* All original map dimensions, placed things, enemy AI, keys, triggers,
  secrets, sky, long view-distance settings and HUD layout are preserved.
  The following conservative GBA pass extends the low-resolution Bone-tier
  textured-floor cutoff from 640 to 768 world units, then still uses the
  texture's average to prevent horizon shimmer. This samples existing
  texture further into the view and **may increase frame time**: a measured
  emulator comparison is required. Actor billboards on Bone maps get a
  minimum light of 8/15 (unless already brighter) to distinguish players,
  enemies and pickups from dark stone without any added draw loops.

## Verification (do not conflate correctness with an FPS claim)

1. `python3 tools/mapc.py --check core/data/maps/bone_cathedral.txt core/data/maps/bone_capital.txt`
2. `make -C core check-gen levelcheck`
3. `make -C gba test-3d-census`, covering first and third person and checking
   >=29 logic TPS independently of drawn FPS.
4. Examine actual ROM screenshots for doorway, aisle/pews, crossing, galleries,
   organ boss, Ossuary Gates, Skull Market, forge, lift and skybridge.
   Inspect damage/low-health frames and both 80x54 Balanced fallback views.
5. Compare drawn FPS, p95/p99 frame time, spikes, navigation/doors/keys/exits.
   Previously documented Bone results were around 16-19 drawn FPS;
   **24 drawn FPS is a target, not a verified result of this pass**.

The checked-in generated map C files must match the authored maps; run
`make -C core check-gen` after subsequent edits.

## GBA fidelity follow-up (current pending validation)

* `gba/src/r3d.c`: keep a little more original floor/aisle/road texture in
  the Balanced 120x80 and 80x54 tiers (far averaging at 768 rather than
  640 world units). This is still substantially less clear than the native
  full-resolution view; do not represent it as native-equivalent.
* Floor and sprite visibility are adjusted without changing geometry,
  collision, map tags, asset count, HUD resolution, view-distance cutoff,
  or the existing FPS safety governor.
* Non-fullbright sprites in the Bone maps retain at least level 8 (of 15)
  lighting to keep active actors visible. Other maps retain their old
  sprite lighting.
* Re-run all four GBA Bone census windows, screenshot walkthroughs, and
  compare the **drawn FPS** and any floor aliasing against the earlier
  640-unit baseline. Revert the 768-unit cutoff if significant FPS or
  shimmering regressions appear; keeping actor visibility is independent.

## Cathedral material correction: avoid a pastel-pink aisle

The original `CARPET` material is reused from the cute-world interiors.
In GBA census screenshots it makes the Cathedral nave a wide, bright-pink
patch when lighted for visibility, overwhelming the old red Gothic stone.
The authored Cathedral now uses its **existing** `GORE_FLOOR` material
on the principal aisle (`c` and choir triggers R/Q/V), the apse stairs
(`a`), the blue-door approach (`U`) and the secret reliquary floor (`r`).
The aisle light is slightly reduced, 14 -> 13; its surrounding
nave tiles and pews remain 11 and 9, respectively, so the route is
still distinguishable without fluorescent color. All heights, stairs,
doors, secret/trigger flags, things and object positions stay unchanged.
Generated map C is updated in the same commit. Because the material is
already in the level and texture cache, this introduces **no new asset**,
render pass, framebuffer or per-frame geometry. This is a *source-code
fidelity adjustment*, not a verified screenshot/FPS success: inspect the
next real GBA ROM capture from the Cathedral start, aisle and apse and
measure its FPS versus the prior screenshots.

## GBA adaptive 96x64 fidelity tier (new, pending CI screenshots)

The older Balanced governor jumped from **120x80** to **80x54**, enlarging
40 distinct ray columns into the 240x160 screen at 3x and causing the
conspicuous blocky skyline/wall texture in GBA emulator screenshots.
The updated Bone-only governor now tries an intermediate **96x64** view
(48 ray columns) before its existing 80x54 emergency fallback. The
96x64 image is enlarged uniformly **2.5x in both axes**, with no warped
aspect ratio or new textures; a direct ARMv4 Mode 4 VRAM routine maps
four input rays to twenty screen pixels in place. No framebuffer,
scratch RAM or IWRAM 3D overlay bytes are added. Existing Smooth,
Max, other Breach levels and the full-resolution HUD are unaffected.

The new middle tier is retained while the render remains within
four GBA vblanks; three consecutive slower frames return to the old
80x54 emergency mode. A cooldown and measured CPU costs prevent rapid
quality toggling; the original 120x80 tier can be restored when time
allows. No claim of 24 FPS or native visual parity is made without
an mGBA run. Verify with `make -C gba test-3d-census`, profile
`r3d_up5x2` cost, check for VRAM overlap and side effects, and compare
equal-tick screenshots using `gba/tools/visual_clarity.py`. The key
regression criteria are clear landmarks, stable movement, correct HUD,
safe VRAM upscaling, and no catastrophic FPS loss.

## Screenshot ray-resolution audit (report-only)

The GBA census now classifies likely 3D scaling modes from **real PNG
pixels**, using aligned horizontal colour-change boundaries in the center
of the game view. The signatures are 4 pixels per source ray for 120x80,
5 for the new 96x64 middle tier, 6 for 80x54 emergency, and 8 for
60x40 quarter detail. A 240x160 full-resolution ray has a 2-pixel
signature. This does not rely on a claim about how the governor *should*
behave. The reporter also retains the uniform 4x4 block statistic.

Comparing equal-tick archived captures from `3a27b6be` and `528be3d5`
shows nearly all their Bone images have the **six-pixel boundary
signature**, meaning the older actual views were overwhelmingly the
80x54 fallback. In the `528be3d5` screenshots the percentage of
edge transitions on six-pixel boundaries is 88.2% (Cathedral first),
86.6% (Cathedral third), 99.4% (Capital first) and 99.5% (Capital
third) when sampled in the same central viewport region. These
numbers characterize captured pixel spacing, **not** final quality.

Once a new 96x64 build produces screenshots, its Bone census should
report a five-pixel ray signature where the middle tier was reached.
If six-pixel signature still dominates, inspect frame work, cooldown
and the governor; do not claim the new tier fixed blur without
evidence. Keep FPS, ROM integrity and exact-tick scenery inspection
as independent acceptance checks.

## GBA-only compact Bone edition: playable geometry budget

The original Cathedral (48×56) and Capital (64×64) **remain full-size** on
PS1, PC, Dreamcast and other ports. For the GBA only, `map_load_def()`
clips decorative *solid* buttresses, mast, tower/spire roofs above 40 height
steps (320 world units). This lowers **28 Cathedral and 24 Capital solid
cells**: existing heights 46/56/80/112 now stop at 40. Open cells,
reachable floors, stairs, the blue-key path, keys, pickups, boss triggers,
doors, lifts, exits, map widths/heights and actors are unchanged. The
maximum walkable platform is below 40 steps; the change cannot make a
new climbable roof within the 24-world-unit step-up limit. No extra
texture, frame buffer, RAM, or ongoing CPU cost is introduced.

The GBA renderer also limits ray/view horizon in these two maps:
* **Cathedral**: Balanced and Smooth up to 18 cells; 80×54 emergency
  fallback up to 16; Max detail up to 26.
* **Capital**: Balanced and Smooth up to 20 cells; 80×54 emergency
  fallback up to 16; Max detail up to 26.

This is a **deliberate GBA-specific visual simplification**. It can reduce
distant panorama, and clipping distant sprites is consistent with the
ray horizon. Nearby landmark geometry and all navigation remain intact.
It does not change simulation or the maps used by other ports.

### Acceptance test

Build `make -C gba rom`; run `make -C gba test-3d-census` and compare
the same camera/movement windows against the earlier 15–16 Cathedral
and 18–19 Capital drawn FPS baseline. Keep ≈30 logic TPS and test the
blue-key lift, secret rooms, choir waves, organ boss and exits.
Inspect first-/third-person GBA screenshots **from this commit**, including
the Cathedral entrance and interior aisle and Capital gate, market,
lift and skybridge. If the shortened horizon hides important threats or
landmarks, raise that area's limit; do not silently remove encounters.
No FPS or ROM success claim until GBA CI and emulator runs complete.

## Critical GBA assembler correction

The first CI build after adding the 96x64 ARM Mode-4 scaler failed to
assemble `stmdbne r5!, {r8-r12}` in `gba/src/video_loops.s` (GNU as,
ARM7TDMI; `bad instruction`). This is a **build blocker**, not a
measured FPS result. The optional third source-row copy now uses a
normal conditional branch around unconditional `stmdb`, avoiding this
assembler-incompatible mnemonic while preserving 2/3 vertical row
repetition. The replacement was separately accepted by an ARMv4T
assembler before pushing. GBA CI still must build and run the ROM;
validate that the compiled scaler produces correct pixels, no memory
corruption, and retains the 96x64 readability benefit.

## GBA Cathedral sightline pass: favor crisp mid resolution

After the `c15733bc` mGBA census, the Cathedral remained in the
**80×54 emergency** presentation at **15.5 FPS first person and
16.3 FPS third person**, while the Capital reached 96×64 at 17.3/17.4
FPS. The reference image demands recognizable nearby skull stonework,
Gothic windows, towers and a clear central opening rather than a noisy
long-range pattern. In GBA **Balanced and Smooth only**, the Cathedral
ray horizon now caps at **14 cells** (formerly 18); in its emergency
80×54 state, it caps at **12 cells** (formerly 16). Capital retains its
20/16 limits and manual Max retains its existing 26-cell panorama.
The actual authored map and collision/AI ranges are unchanged.

**Test gate:** compare first/third Cathedral drawn FPS, average render
work and actual screenshot ray tier with the `c15733bc` baseline;
look especially for transitions between outside facade, narthex, nave,
windows, crossing and organ gate. Improved numbers are *not* assumed:
if a formerly visible threat, exit or prominent landmark is hidden,
restore that sightline or add a more selective occlusion rule. This
changes GBA view rendering only; PC, PS1 and Dreamcast retain full
artist-authored geometry, textures and distance.

## December Cathedral floor/ceiling hot-loop follow-up

The completed `3e4e825` mGBA census measured first-/third-person
Cathedral at 22.5/22.8 drawn FPS, 29.9 logic TPS, and 37.4/37.5 ms
average work (both at the mandated 120x80 minimum). The separate
breach Cathedral start/middle/late windows drew 10.9/12.9/26.2 FPS.
The profile attributed 7.2/7.9% to `r3d_flat_loop` and 3.3/3.7% to
`ba_flat`, so optimizing horizontal surfaces remains worthwhile.

The constant-colour distance groups (1..16 rows) now dispatch into
a sixteen-store ARM sequence instead of decrementing a count and
branching for every two rows. No lighting cutoff, texture sample,
depth, viewport or map data is changed; the existing interpolation
and textured groups are untouched. The expanded real-ROM mGBA
fixture covers all lengths 1..32 in both directions and 32 mixed
near/far transition cases (3,616 total). Its independent oracle checks
the whole framebuffer, stack guards, and callee registers, with an
optional cycle gate for long distant groups:
`make -C gba test-r3d-flat R3D_FLAT_BASE=/path/to/baseline.gba R3D_FLAT_BASE_NM=/path/to/baseline.nm R3D_FLAT_TEST_FLAGS=--require-faster-far`.

The dispatch was separately assembled for ARM7TDMI and its 32 encoded
entry/length combinations checked. The native ROM build, exact-pixel
fixtures and actual Cathedral FPS must still be checked in CI; do not
count this as a measured frame-rate gain yet.

## Opening encounter: simulation and autopilot work

In the `3e4e825` completed Breach benchmark the Cathedral start room
was 10.9 drawn FPS / 29.5 logic TPS, 60.2 ms mean and 115.8 ms maximum
work. This replay uses debug autopilot, not a player-input benchmark.
Keep its original seed, encounter, timing, and route; no enemy, damage,
quality setting or map changes.

The route search now skips the second lava-permitted BFS only when
the first search never encounters a non-wall lava neighbour. In
that case the two queues and results are identical, including the
visited set used by the GBA reach cache. An encountered lava tile
still forces the original retry when needed. Actor candidate scans
stop at the live slot bound. Manual aim selection reuses its already
computed exact distance in LOS; autopilot's strict-nearest LOS
filters range before the square root and resolves the winning
distance only once. Collision queries skip unoccupied trailing
bitset words. Native LOS fixtures cover moving geometry and strict
distance ties on four heavy maps. The real opening replay and
manual-player combat still require the native CI build and mGBA
measurements; no FPS increase is claimed from source changes alone.

## Opening encounter: crowded movement and diagnostic profile

Keep the 10.9 drawn FPS opening replay as the unchanged baseline.
The collision overlap escape test now uses exact squared distances
and a single floored root only in the ambiguous tie band; a move
still cannot approach a blocker or remain at the same rounded
distance. Once a retry has found a map-blocked footprint, subsequent
probes consult the same walk-local map-fit cache before the body
scan, without retaining it across a successful move or tick.
The native hit-check fixture covers close and distant movement,
fractional distance ties, and the strict overlap radius.

`make -C gba profile-cathedral-opening` separately replays the
opening from the canonical generated script's prefix and samples
the active CPU, including slow-frame attribution. The normal
three-window FPS replay is untouched. CI includes the profile;
the profile sample is not a substitute for the canonical drawn
FPS, and no speedup is claimed before the real build and emulator
results are available.

## Opening encounter: short sight rays and static grid edges

This follow-up preserves the same opening replay and combat state.
For GBA and native hit-check, a sight ray no longer needs the three
normalization divides and grid march when its length is at most two
cells and the existing padded camera-clearance box proves the whole
path is open and static. Doors, lifts, walls, map edges, uncertain
floor/ceiling contacts and longer rays retain the original exact
trace. Grid-aligned ray starts also skip unnecessary wide products
when their first crossing is exactly zero or one full cell away.

The demo planner uses linear neighbour offsets and an inline static
edge check for ordinary floors; mover-dependent edges still go
through the live door/lift path. Visit order, priorities and queue
behavior are unchanged. Native fixtures compare 32,768 short rays
across four heavy maps against the reference DDA, and check 100,000
static edge contracts, including dynamic fallback and lava.

These are source and test changes, not a measured FPS result.
The existing opening benchmark must still be run on the resulting
GBA ROM. Neither the 120x80 floor nor the encounter is reduced.

## Opening encounter: horizontal rays and exact colour expansion

The bounded GBA collision trace specializes zero-slope rays: the
initial floor/ceiling test and each entered cell use exact integer
height bounds, including one-LSB fractional contacts. Duplicate
per-cell wide comparisons are removed, with the original mover,
Y-on-tie, wall, maximum-distance and hit-coordinate semantics.
The native reference test adds 32,768 horizontal rays with live
geometry, exact contacts, zero/diagonal directions and edge origins.

The 120x80 renderer's 2x presentation scaler already recognizes
eight identical source pairs. Its four word comparisons now admit
four independently coloured solid words, then duplicate each word
in order, rather than entering the slower general path as soon as
a shade changes. Split-pixel words still use the existing general
loop. The existing 1,420-case whole-VRAM/ABI fixture covers both
pages and the independent solid and broken-word patterns; optional
`R3D_UPSCALE_TEST_FLAGS=--require-faster-solid` enables isolated
cycle comparison with a separate baseline ROM.

Neither change reduces draw resolution, material variation,
geometry or actor detail. Actual opening FPS and scaler cycle
improvement remain pending the real emulator build.

## Sloped combat ray traversal: defer plane divides

The 49b6cea main build's opening stress replay reached 11.4 drawn
FPS, versus 10.9 originally; PR #38 retained 11.4 and restored
first-person traversal from 22.3 to 22.5 FPS. Smaller arithmetic
changes are not enough to reach the requested 30 FPS.

The bounded trace now calculates a floor/ceiling intersection
division only if the monotonic ray passes that plane before the
next grid boundary. The endpoint height is reused on cell entry.
Exact fractional ceiling contacts retain the product remainder;
the wide reference trace is unchanged. This applies to real
combat shots and actor LOS, not just the demo planner. A compiled
UBSan single-segment model ran 2,000,000 comparisons without
a mismatch; its independent segment distribution performed
1,714,494 old divisions versus 12,894 new ones. This is a synthetic
operation count, not a measured reduction for the original cached
full trace or a game FPS result. The real-map regression suite
adds 32,768 sloped cases including live movers, steep and shallow
slopes, fractional contacts and grid ties. GBA ROM performance
still requires the unchanged replay and actual player measurements.

## Integrated performance pass and packed pathfinding

The independent native/GBA CI runs for PRs #37, #38 and #39 passed.
The #37 real-player opening fixture measured 26.9 FPS first person
and 27.2 FPS third person, while #38's automated opening measured
12.1 FPS at 28.1 logic TPS. These are separate workloads/builds.
The #37 opening CPU profile showed 13.4% in BFS and 3.3% in
passability, making demo navigation a measured bottleneck.

Reuse the unused high bit of each priority nibble as a visited bit
and unroll the four neighbour checks in the ARM search loop. Keep
the existing 4 KiB arena and exact E,S,W,N ordering, queue limit,
lava retry and dynamic mover rules. The legacy reach bitmap is
materialized only when saving a complete enclosed flood. Native
hit-check compares the old and new algorithms on 2,048 live-map
searches, including exact visited prefixes, chosen directions,
priority, keys and moving geometry. Full emulator timing is still
required. This change accelerates the demo planner only; real
player rendering and enemy simulation are covered by the merged
earlier changes and are measured separately.

## Sprite rasterization: reuse exact magnified texel rows

PR #40 passes native and GBA tests: automated opening 13.3 FPS
(up from 12.1 on the integrated baseline), middle 13.6, late 27.0.
Manual opening remains 26.9/27.6 FPS. The initial opaque-path PR #41
passed its 1,920 pixel fixtures but showed no meaningful gameplay
gain, so do not merge that implementation. Retain the old general
kernel and specialize spans of at least eight rows with <= 0.75
texel/row: load and shade both source pixels once until the exact
fractional carry advances a source row. Fully transparent rows
skip VRAM; partially transparent rows retain their own background
byte even when the source texel repeats.

A compiled UBSan standalone model compared 4,183,756 destination
rows across 50,000 synthetic magnification cases with no mismatch;
source byte loads went from 8,367,512 to 3,206,662 in that synthetic
workload. The isolated ARM fragment assembled for ARM7TDMI.
The ROM test now includes 3,200 cases, per-row/page background,
fractional and integer start rows, threshold neighbours, lane flips,
and a separate optional magnified-opaque baseline timing gate.
Actual sprite cycle and gameplay FPS gains are not established yet.

### Fast-memory budget correction

The first magnified-pair revision failed the GBA linker's 6 KiB
main-stack assertion. The passing main ROM uses a 11,224-byte 3D
overlay and has just 60 bytes of headroom. Retain the stack
assertion. Share the duplicated distant-floor/ceiling store
kernel, with its signed row-table stride and existing computed
entry for 1..16 writes. Compact the magnified-pair path into a
single cached shade and background-mask loop. Fully transparent
pairs still make no VRAM access; each partially transparent
destination row reads its own background. The general sprite
path is unchanged. Full ROM linking, memory report, frame
parity and timings are required before release.

## Byte-state navigation and native billboard collection

The 73412bc sprite experiment now links and passes its 3,200 pixel
fixtures, but the player traversal/third-person measurements were
not an improvement over 893853f main. The integration keeps the expanded coverage and checks the fast-memory budget before selecting a kernel.
The main GBA build measured 13.3 / 13.6 / 27.0 FPS for the demo
opening/middle/late, 26.9 / 27.6 for manual opening, and 22.5 /
22.8 for traversal (first / third camera).

The next pass uses 5,632 of the existing 6,720 clip-checkpoint bytes
during the demo pathfinder's update. One byte per cell holds both
priority and visited flag, removing nibble shifts from the hot
search. The 768-entry ring, route order, tie rules, live mover
checks and legacy reach bitmap remain unchanged. The native/PS1
reference workspace remains 4 KiB; native hit-check expands its
test priorities for comparison with the new byte search. No new
persistent GBA allocation.

For real player frames the core billboard depth and distance-key
sort now uses ARM-mode cartridge code with native signed long
multiplication. Preserve the core's separately rounded FIXMUL
projection, exact radial cull, floored-distance ties and existing
sprite order. No extra IWRAM allocation or visual compromise.
Both changes require full ROM and emulator performance verification.

Safe and lava searches now use separate visitation bits, so the retry needs no map-wide clear. The reach bitmap is extracted from the last policy's bit; the native parity helper explicitly exercises consecutive safe and lava searches in the same workspace.

Independent JavaScript route model: 4,000 searches on 2,000 generated directed grids, including 2,000 consecutive policy retries and 596 queue-full cases; 2,613,686 bitmap/priority checks, no mismatches. This model is not a linked game or a measured speedup. The isolated core distance/projection expressions compile to native ARM7TDMI SMULL/SMLAL with clang. Full GCC, native reference fixtures, GBA linking and emulator performance remain the gates.

### December 12 integration

The combined ROM uses the general sprite-pair loop after the magnified
variant lost ground in the traversal measurements above. It retains the
shared distant-plane writer, the indoor lighting shortcut, the byte-state
planner and the ARM billboard projection. The local mGBA run verified
4,000 complete plane cases, 512 indoor boundaries, 3,200 two-page sprite
cases and 512 additional transparency cases. The 3D overlay uses 11,184
bytes and the main stack has 6,244 bytes available. The lifecycle test
now exercises the slot placement index used by the cartridge. It keeps
one initial rebuild across a teleport and a relocated slot's reuse.
