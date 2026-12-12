# Park light and landmarks

The preceding release is `c0c78366`. Both games use the same saves and controller routes for the visual comparison.

## Hellvile Park

The plaza combines octagonal paving, lawn borders and a herringbone path. The lamps and benches share mint enamel. The fountain has a copper lip, moving streams and highlights at water level. These props are generated in the game's indexed palette and drawn by the existing billboard system. The Bone district uses masonry niches and layered ash banks. The eclipse sits above the capital gate on approach. The handheld Bone materials retain their separate baked bank.

The first-person engines distinguish which way a wall faces under a fixed northwest light. GBA computes the wall shade per visible face in its raycaster. The native overhead view draws short bands of shade on lower ground. PS2 projects those contacts onto the textured terrain of its perspective town. The PS1 and Dreamcast polygon engines darken existing floor vertices beside taller structural neighbours. The amount depends on height difference. This shading leaves luminous and marked surfaces legible. These implementations use the resources of their respective machines and can produce different pixels at the same corner.

### Overhead town camera

The PlayStation, Dreamcast and PS2 town cameras follow the player at 832 world units, down from 1,100. The north-facing tilt and walking look-ahead keep turns readable. The renderer computes which rows and columns the tilted camera can reach, accounting for lifted ground and rooftops before it skips their geometry. The player, residents and props share the closer perspective. At the shore, the camera keeps following the resident. Scripted pans can still leave the player to show their destination. The [matched camera study](benchmarks/town-overhead-camera-2026-12-11.json) includes the two routes, player visibility and geometry counts. GBA and native draw the overhead town with a tile-based view. PS2 uses perspective-correct textured polygons, clips them at the near plane and resolves sprites against a 16-bit depth buffer.

## Universe’s Hoof

The home gable, market frontage, covered bandstand and laboratory roof have distinct silhouettes when approached from the avenue. Facades, side walls and roof sections have depth. Distant ridges move at different rates as the camera travels. Changes in paving and terrain make the junction and survey basin visible while walking. The bandstand canopy and shelter opening are drawn in depth order with the occupants and delivery.

Riley and Jules pass cast-iron lamps and oak benches on the avenue. Roofs and awnings cast onto the ground beneath them, with different shades on the paving, gravel and grass. The cart and both residents cast ground-contact silhouettes. During the Night Call the road cools, the windows and shelter lamps stay warm, and the residents’ outfits pick up the evening light. The home wardrobe shows the daylight and evening versions of a fitting together. Turning a resident or changing a dye updates both previews.

The pond route has layered banks, near-shore reeds, lily pads and broken reflections. The planted borders vary in height and silhouette. Moving through the scene separates the close foliage from the distant park skyline.

GBA, PS1, Dreamcast and PS2 share the park layout. The PS2 version adds a dormer at home, organ pipes at the bandstand and a turning wheel on the west pond. Its field rasterizer writes clipped spans directly into the indexed scene. The native capture drives the shipping controller, game draw loop, resident painter and HUD. Emulator tests exercise the cartridge and disc integrations.

On a matched PS2 café route in Play!, the previous town ran at 29.98 updates per second and the polygon town at 30.03. Both completed 1,205 display flips without a missed refresh. The peak cost of updating and drawing rose from 9.73 to 14.27 ms. Peak frame preparation fell from 3.19 to 1.52 ms. Across a 297-frame Hoof walk, the new indexed presenter cut image transfers from 18,969,600 to 7,610,880 bytes. See the [PS2 measurements](benchmarks/ps2-perspective-town-2026-12-11.json) for the routes and test conditions.

## Comparing builds

For a street-level view, visit the fountain square, then enter a Bone district and turn around a masonry corner. In Hoof, walk from home to the market and bandstand, visit the survey pegs, or escort the broth cart to the shelter at dusk. The edited comparison identifies native controller footage, emulator frames and the separate Dreamcast host lighting test. The town camera comparison uses the same route at both camera distances. Captions distinguish moving controller replays, stationary disc checkpoints and the lighting-only test.

### December 12 PS2 follow-up

The EE town renderer resolves the texture row and the width of the contact shade once per horizontal span. Upright sprites reuse their source columns down the image. On the same game state, the original polygon code from `f9218216` and the optimized code produced identical full 320×240 indexed frames on all 325 fountain ticks and all 250 Hellvile ticks. Median host CPU time per draw fell from 211 to 135 microseconds and from 191 to 124 microseconds respectively. The earlier Play! numbers above describe the first polygon build.
