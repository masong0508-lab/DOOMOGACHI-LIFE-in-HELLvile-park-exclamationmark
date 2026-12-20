# Universe’s Hoof: slope contact and indexed lake work

The native GS/PVR renderer conforms contact shadows and dusk light pools
to the terrain sampled at each of their four corners. A foot, wheel, reed
or lamp near a grade no longer uses a horizontal shadow centered in a
single sample of the ground. The two triangles share their diagonal and
texture corner UVs. Existing physical walkability, terrain topology,
simulation and saves are unchanged.

For each world-object bounding box, the renderer evaluates the minimum
support corner of each clip plane, not every corner against every plane.
The five minima yield the same acceptance result as the 40-way test
(including the existing one-unit margin). A box that fails still follows
the old conservative per-triangle clip path. No depth or draw-distance
change is made. Rounded shore interpolation skips a pond only beyond a
conservative 12-unit box, outside the existing 10-unit shore influence.

The indexed GBA and PS1 field renderer prepares a first/end shoreline
section range for each map row. It visits the same shore triangles in
the same order without scanning edge controls for other rows. The prior
full loop is retained in the host comparator, not the shipping path.
The BIP 16 hillside foothold and PS1 GPU registration fix remain in
place.

Host verification:

- 361,620 accepted/rejected bounding boxes per GS/PVR mode plus
  141,570 exact pond/ground heights per mode; flat UV and slope checks.
- 1,330 indexed PS2 frame comparisons against the old section scan.
- 192 flat-route frames over all 64 wheel phases, exact GS command hash
  and peak packet size; host time was inconsistent, so no FPS or overall
  speed claim.
- Same native card, presentation, field preview and PVR allocation
  fallback tests. Verify the exact GBA and console CI before describing
  a new image as emulated successfully.
