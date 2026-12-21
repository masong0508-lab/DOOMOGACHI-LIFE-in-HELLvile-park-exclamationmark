# Hoof field study on PlayStation

This standalone NTSC disc plays the two-resident field study in the shared sequel model. Walk from the house to the footprint, collect a specimen, deliver it to the lab and file the report as either resident. The 240×160 field and notebook are drawn 1:1 in the centre of a 320×240 display, on a matte RGB 12,9,20 border. That is already a whole-number scale. A 2x picture in 640×480 interlaced mode was tried and covers exactly the same screen area, so the disc keeps 320×240.

| Controller | In the field |
| --- | --- |
| D-pad or left analog stick | Walk |
| Cross (A) | Interact or confirm |
| Circle (B) | Open or close the notebook |
| Select | Cycle the field view: raised, lower, then the map overview |
| Right stick, L2 / R2 | GTE field only: orbit and tilt the camera |
| Square (hold) + D-pad / L1 / R1 | GTE field only: orbit and tilt / zoom; tap Square or R3 to reset behind the walker |
| L1 | Switch residents at home |
| R1 | Rest at home |
| Start | Save |

The default (soft) disc has the raised and lower views. The GTE field
(`-DHOOF_PS1_FIELD=gte3d`) has the orbit camera of the
[controls table](../../slice/README.md): one GTE rotation per frame, the
same cull rules turned with it, and tilt from 14 to 55 degrees (the GPU field
drops faces that cross the near plane, so the lens stays higher than on the PS2).
On PCSX-Redux the GTE disc measured 29.35 frames a second at home with the chase
camera (29.51 before) and 21–23 with the camera turned or lowered: it stays opt-in.

After filing the shelter relief receipt, **Cross at home** opens Home Together.
Choose supper, the usual routine, or Maybe tomorrow with Up/Down and Cross.
Circle cancels. Supper uses two food and advances one household day; the result
shows both residents' needs and any saved daily kitchen return. R1 still runs
the usual routine directly. START saves from either the choices or result.

The disc uses slot 1. Two alternating files, `BASLUS-HOOFA` and `BASLUS-HOOFB`, use one 8 KiB block each. Each file contains a BIOS title and icon, an ownership marker and a checksummed 512-byte field record. A save completes after the game reads it back. If the newest record fails its checksum, the next boot can use the older generation. An unreadable card offers Cross to retry or Circle to play in memory. Saves stay disabled for the whole guest session. Both corrupt records or a foreign file at either Hoof filename keep the title in recovery. The study uses its own slots and does not import a first-game household.

## Build and check

Use the PSn00bSDK install and MIPS cross compiler described in the [PS1 build instructions](../../../ps1/README.md). From the repository root run

```sh
cmake -S sequel/ports/ps1 -B sequel/ports/ps1/build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PSN00BSDK_LIBS/cmake/sdk.cmake" \
  -DPSN00BSDK_TARGET=mipsel-linux-gnu -DCMAKE_BUILD_TYPE=Release
cmake --build sequel/ports/ps1/build --target hoof_disc
python3 sequel/ports/ps1/check_disc.py sequel/ports/ps1/build
```

Open `hoof.cue` with its sibling `hoof.bin` in a PS1 emulator. The `hoof-field-study-ps1` CI artifact also includes the matching `hoof.exe`, symbol map and checksums. The linker checks static memory headroom and the instruction scanner checks the R3000 instruction set.

With PCSX-Redux, OpenBIOS and Xvfb installed, the following command boots the disc with scripted controller input. It uses an empty output directory for its test-only card images and screenshots.

```sh
python3 sequel/ports/ps1/test_card.py \
  --build sequel/ports/ps1/build --out /tmp/hoof-ps1-journey \
  --emu /opt/ps1emu/pcsx-redux --bios /opt/ps1emu/openbios.bin
```

The journey follows the founder through collection and delivery, switches at home, files the report as the second resident, and compares live state across boots. It checks both card blocks, a damaged newest record, two interrupted bank-allocation boundaries, foreign file ownership, an unreadable directory with guest play, and preservation of a synthetic first-game slot.

It then confirms the second witness, completes the relief delivery with separate
courier and filer credit, and checks the one-time payment. Four further boots
visit Home Together, cancel with both Circle and Maybe tomorrow, share supper,
use the original R1 routine, and reload the saved needs. Held confirmation and
read-only visits must not repeat the meal or reward. The checker independently
reads household day, food, funds, needs and reciprocal SOCIAL activity from the
physical card records, while preserving music and relief credits. Each boot
keeps its card snapshot, controller script, log and screenshots; `summary.json`
and `home-day-state.json` collect the observed state. A physical console,
physical card removal during a write and PAL timing remain unverified.

PCSX-Redux build 516 with its bundled OpenBIOS measured 30.00 presented frames per second at home, in the lower view, on the overview, walking east along the avenue, and in the notebook (December 21, 2026). Each 90-frame window (96 on the avenue) displayed one game frame every two NTSC refreshes. These measurements cover active play and exclude synchronous card access and disc boot. Each run records its FPS samples and longest display interval in `tty.log`.

From December 19 to 21 the default disc ran at about 15 fps at home and on the avenue: a merged `plat_checker` drew one `plat_rect` per pixel, and the graded lawn and band blends call it on most field rows. `main.c` now fills the lawn rows and blends in one pass of word stores (`hoof_ps1_pair_rect`), clears only the HUD bands, and keeps the sky strip tiles as RGB555. The pictures are unchanged.


## 3D park field (opt-in)

`-DHOOF_PS1_FIELD=gte3d` draws the park as a 3D scene with the GTE and the
GPU, after the PS2 GS field: textured and Gouraud-lit polygons from the game
palette, ordering-table layers instead of a z-buffer, fog by CLUT steps, a sky
with hills and clouds, subtractive shadows, additive dusk lamps, a
semi-transparent pond over mirrored trees, and residents as Scale2x
billboards. It fills the 320x240 screen; the HUD bars stay 1:1. See
[field3d/README.md](field3d/README.md) for the design and VRAM plan.

It stays opt-in because it does not yet hold 30 frames per second while
walking. PCSX-Redux (build 516, OpenBIOS) measured 29.4 at home, 27.1 walking
east along the avenue and 30.0 on the overview and in the notebook in the
`test_card.py` journey. The view tour measured 27 to 30 in the park and 24 in
the slalom. The EXE uses 1.76 MB of the 2 MB RAM (static world 14,465
vertices, 6,014 polygons, 1,228 objects; two 76 KiB primitive buffers).

Check the world builder on the host from the repository root:

```sh
cc -std=c99 -O2 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
  -Wl,--gc-sections -DDOOMO_HOOF_SLICE=1 -Icore/include -Icore/gen -Isequel/slice \
  sequel/ports/ps1/field3d/test_world.c sequel/ports/ps1/field3d/p3_world.c \
  sequel/slice/park_view.c sequel/slice/slice.c core/src/font.c core/src/palette.c \
  core/gen/art_data.c core/src/game.c $(for m in aging campaign control household life_ledger \
  research resident successors traits vice world world_actions; do echo sequel/prototype/$m.c; done) \
  -o /tmp/hoof-field3d-world
/tmp/hoof-field3d-world
```

## Experimental PS1 field renderer

Configure a separate build directory with the same toolchain flags plus
`-DHOOF_PS1_FIELD=gpu`. The default `soft` keeps the indexed field draws.
The new renderer keeps the authored projection and painter order. Eligible
stone, timber, lawn, roof and siding faces use native PS1 Gouraud-textured
triangles. Nearby avenue tiles split at world boundaries to limit texture
stretch. The field station has a dormer, porch details and window boxes. The
laboratory has a projecting canopy. Scissor bounds protect the two HUD strips. Skyline
and non-field screens stay on the original path, and intricate surfaces or
near-plane crossings retain the original span edges. An oversized command
list triggers a complete software redraw of the same game state before
presentation. The renderer does not change controls, saves or simulation.

Run the same `test_card.py` route twice with distinct output directories;
`python3 sequel/ports/ps1/check_field_capture.py SOFT_JOURNEY GPU_JOURNEY`
then checks that the home field changed, its HUD and matte did not, and the
overview and notebook still match. Keep both pacing logs; the host command
checks below do not measure PS1 emulator, physical hardware or display FPS.

Host command checks from the repository root (the second uses the same pinned
PSn00bSDK headers as the disc build):

```sh
cc -std=c99 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
  sequel/ports/ps1/test_field_gpu.c sequel/ports/ps1/field_gpu.c -o /tmp/hoof-ps1-packets
/tmp/hoof-ps1-packets
cc -std=c99 -O2 -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
  -DHOOF_PS1_FIELD_NATIVE=1 -Icore/include \
  -idirafter "$PSN00BSDK_LIBS/../../include/libpsn00b" \
  -fsanitize=undefined -fno-sanitize-recover=all \
  sequel/ports/ps1/test_field_route.c sequel/ports/ps1/field_gpu.c \
  sequel/slice/park_view.c sequel/slice/slice.c core/src/font.c core/src/palette.c \
  -Wl,--gc-sections -o /tmp/hoof-ps1-field-route
/tmp/hoof-ps1-field-route
```
