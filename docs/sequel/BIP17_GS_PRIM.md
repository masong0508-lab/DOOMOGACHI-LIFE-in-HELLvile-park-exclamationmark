# Native PS2 GS primitive-state repair

The BIP16 and BIP17 progressive Play! screenshots both showed colored
rectangular blocks instead of geometry. The indexed field was not affected.
The earlier smoke rule only checked a sufficient change between screenshots,
so BIP16 could pass despite the incorrect picture.

The GIF tag PRE field does not select PRIM for a REGLIST packet. The field
writer set only PRE/PRIM on REGLIST data, and the software test model
incorrectly applied it. Play! then continued to interpret triangle vertices
as the previous UI sprite primitive. This explains broad blocks changing
with movement while HUD, controller input, and the card record still work.

The renderer now issues PRIM explicitly through the packed A+D register
path, keeps the compact REGLIST vertex stream, and splits long lists only
between complete primitives. The host decoder now follows Play! in ignoring
REGLIST PRE. Starting the focused test in sprite mode makes the original
field stream fail and the repaired stream draw a triangle with no stray
rectangle. The full preview also requires actual triangle coverage.

This repair is isolated to the PS2 GIF frontend. It does not change the
Dreamcast PVR frontend, shared model, PS1 or GBA images. Use the new Play!
artifacts to verify the native field visibly draws the district and avatars
before describing its console-mode performance.
