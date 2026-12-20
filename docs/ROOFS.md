# Town roofs (all ports)

The owner asked for the roofs to be fixed on every port, the handhelds and
the first game most of all: flat blocks stood for roofs, and side blocks
stood for things that were not there. This page lists what was wrong, the
one rule every port now shares, and how each renderer draws it.

## What was wrong

| Defect | Ports | Cause | Fix |
|---|---|---|---|
| Every building in HaHaland, Hellvile, the invaded town and the United Park was a flat slab of roof texture | GBA, PS1, Dreamcast, PS2 indexed town | Each renderer drew a solid cell as a box with a flat top | `doomo/ow_roof.h` gives each building a gable roof; each renderer draws it |
| Hellvile's shacks and the invaded town stayed flat in the PS2 GS town | PS2 GS town | Its own rule only pitched "cute" walls | `t3_town.c` asks `doomo_roof_at` |
| Picket-fence slabs glued to both sides of the wooden house on Hillvile Lane | all ports, both HaHaland maps | Map data: fence cells filled the one-cell gaps beside the house | The cells are grass (`hahaland.txt`, `hahaland_invaded.txt`) |
| A patch of another roof over door cells (pink tiles over the fair tents' doors; tiles, clouds and stripes over every door of the invaded town) | all ports | Map data: the door cells carried another building's roof texture or height | Door cells carry their building's roof; `test_ow_roof.c` checks it |
| A dark blotch in the middle of every PS1 roof | PS1 | Roofs were lit by the corner light inside the block | Roofs are lit by open daylight |

Hoof (the sequel) draws its home, lab, market and bandstand as authored
models with gables, a hip, a dormer and a porch gable on every port; no
roof defect was found there (captures: GBA journey, PS2 GS preview,
Dreamcast tour, PS1 journey).

## The shared rule (`core/include/doomo/ow_roof.h`)

- A building is a run of solid cells with the same roof texture
  (`floor_tex`) and heights. Trees, hedges, fences, chains and the vape fog
  are never buildings.
- It gets a gable roof when it is 2 to 12 cells each way, at least 6
  height steps tall, and its roof is not industrial (metal, grates, tech
  panels, chains, blood brick: the forge, the factory, the arena, the
  Wall). The ridge runs along the longer side; a deep narrow building with
  an even width turns its gable to the street.
- The rise is 0.75 of the half span, at most 96 units. The eaves overhang
  the outer walls by 6 units.
- `doomo_roof_at` scans the cell's row and column, so no table is kept.
  `doomo_roof_exact` says whether every cell of the span agrees, so a port
  may cache the rectangle.

## How each port draws it

- **GBA (top-down)**: the north slope (east for a north-south ridge) is 3
  light levels darker, with a ridge crease, verge trim on the roof's outer
  columns and the eaves' shadow on the front face's first row. The tile
  mode keys its composites by these bits; Mode 4 draws the same pixels
  (`test-ow-ground` pattern 9 goldens refreshed for it).
- **PS1, Dreamcast**: each cell's slopes split at the ridge, the eaves past
  the walls, and the gable wall above the eave on an exposed end.
- **PS2 indexed town**: a SLOPE surface intersects each roof sample's ray
  with the roof plane; gable walls use the existing side and front faces.
- **PS2 GS town**: its own gable models, now on the shared rule.

## Before and after

- GBA, Town Hall Hill: ![](media/roofs/gba_townhall.png)
- PS1, the cottage and the Hillvile Lane house: ![](media/roofs/ps1_cottage.png) ![](media/roofs/ps1_house_fence.png)
- Dreamcast, the fair tents and Hellvile's shacks: ![](media/roofs/dc_fair.png) ![](media/roofs/dc_hellvile_shacks.png)
- PS2 indexed town: ![](media/roofs/ps2_indexed.png)
- PS2 GS town (left indexed, right GS): ![](media/roofs/ps2_gs.png)

Test runners: the native runner, the Dreamcast host runner and the PS1
harness take `warp CX CY` to stand the player on a cell for such shots.
