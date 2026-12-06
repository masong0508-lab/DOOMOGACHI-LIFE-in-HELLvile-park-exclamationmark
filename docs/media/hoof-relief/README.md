# United Park shelter scenes

Captured from the GBA cartridge in mGBA on December 6, 2026. These are unscaled
240×160 frames from actual controller play and flash-save reloads.

The four relief stops now have two-page scenes with resident-specific replies.
Reading and leaving do not perform a task; the final A press confirms its named
action. Delivered sheets remain under the bandstand canopy in both views.
After filing, R opens a follow-up with the actual saved courier and filer, while
A still opens the music stage.

| Read the order | Pack the donation |
| --- | --- |
| ![Riley reads the shelter order](order.png) | ![Jules prepares the linen bundle](packing.png) |

| Supplies in the perspective view | Supplies on the overhead map |
| --- | --- |
| ![Folded sheets on the bandstand table](supplies-3d.png) | ![Donated linens beside the map bandstand](supplies-map.png) |

| File the receipt | Read the completed household credits |
| --- | --- |
| ![The lab explains the household payment](receipt.png) | ![Jules is credited as courier and Riley as receipt filer](credits.png) |

The complete regression suite passed 50 separate emulator processes and 37
named FPS/logic windows (30.0–30.2). After clarifying one payment sentence, the
exact final cartridge passed all seven relief processes again, including seven
walking windows at 30.0 FPS. The rest of the runtime source was unchanged.

The original game's native core also passed all 1,928 unit tests and its story
compilation/pack checks, including the previously added timing-minigame regression.

[Validation and build measurements](../../benchmarks/hoof-relief-validation-2026-12-06.json)
· [Full journey report](../../benchmarks/hoof-relief-story-gba-2026-12-06.json)
· [Final-cartridge relief report](../../benchmarks/hoof-relief-release-gba-2026-12-06.json)
· [Play guide](../../../sequel/slice/README.md)

Final cartridge SHA-256:

```text
154ea0c6d6f197b2d2621e61038503c7c6775607c968c887d90a5f394fd3dde7
```
