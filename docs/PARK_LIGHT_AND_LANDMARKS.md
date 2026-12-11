# Park light and landmarks

The preceding release is `c0c78366`. Both games use the same saves and controller routes for the visual comparison.

## Hellvile Park

The plaza combines octagonal paving, lawn borders and a herringbone path. The lamps and benches share mint enamel. The fountain has a copper lip, moving streams and highlights at water level. These props are generated in the game's indexed palette and drawn by the existing billboard system. The Bone district uses masonry niches and layered ash banks. The eclipse sits above the capital gate on approach. The handheld Bone materials retain their separate baked bank.

The first-person engines distinguish which way a wall faces under a fixed northwest light. GBA computes the wall shade per visible face in its raycaster. The native and PS2 reference views also draw short bands of shade on lower ground in their overhead views. The PS1 and Dreamcast polygon engines darken existing floor vertices beside taller structural neighbours. The amount depends on height difference. This shading leaves luminous and marked surfaces legible. These implementations use the resources of their respective machines and can produce different pixels at the same corner.

## Universe’s Hoof

The home gable, market frontage, covered bandstand and laboratory roof have distinct silhouettes when approached from the avenue. Facades, side walls and roof sections have depth. Distant ridges move at different rates as the camera travels. Changes in paving and terrain make the junction and survey basin visible while walking. The bandstand canopy and shelter opening are drawn in depth order with the occupants and delivery.

The same park scene is used by GBA, PS1, Dreamcast and experimental PS2. The native capture drives the shipping controller, game draw loop, resident painter and HUD. Emulator tests exercise the cartridge and disc integrations.

## Comparing builds

For a street-level view, visit the fountain square, then enter a Bone district and turn around a masonry corner. In Hoof, walk from home to the market and bandstand, visit the survey pegs, or escort the broth cart to the shelter at dusk. The edited comparison identifies native controller footage, emulator frames and the separate Dreamcast host lighting test. Its paired shots use the same camera and input within each scene.
