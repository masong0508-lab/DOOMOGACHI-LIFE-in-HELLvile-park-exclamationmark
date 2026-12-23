# Sega Saturn port of the first game (plan)

Status (2026-12-22): **S0 done**: Jo Engine builds here and its discs boot in a BIOS-free emulator; `saturn/hello`
shows the game's palette and font ([picture](img/saturn/s0_hello.png)). **S1 done**: the whole game compiles and links
for the Saturn (`make -C saturn measure`), and the sizes are measured: 4.5 MB against 991 KB of room for the boot
image. The big-endian test found the little-endian data (section 11). **S3a done**: with the 4 MB RAM cartridge as a
development layout (section 6, "S3a as built"), the real game runs in Yabause: boot logo, title screen
([picture](img/saturn/s3_title.png)), Story Mode, New story, the opening scenes ([picture](img/saturn/s3_intro.png)), the chapter card, the bus intro, the
hero pick ([picture](img/saturn/s3_who.png)) and the first town, HaHaland, with its first goal
([picture](img/saturn/s3_town.png)), driven by pad presses. The story text and the Talk fixture now read right on the
big-endian CPU (section 11). **Next: S3b** (art, maps and scene code from the disc, so no cartridge is needed) and the four remaining
big-endian data kinds. The first game is
*BOREagotchi TIME! in HELLVILE PARK...* (the code keeps the `doomo` names). The
sequel (Hoof) is not part of this plan.

The port runs the shared C99 core (`core/`) on the Saturn through a new
platform layer in `saturn/`, built on **Jo Engine 2026.13** (MIT licence).
It follows the same contract as the GBA, PS1, PS2 and Dreamcast ports:
`core/include/doomo/platform.h` and `plat_ext.h`.

This file is written so that another assistant (or a person) can pick up any
phase on its own. Section 15 is the handoff: per phase, the files to create,
the functions to implement, what to read, the commands and the checks.

Contents:

1. Ground rules
2. The Saturn, and how the game fits it
3. Jo Engine: what we use, and the pin
4. The platform layer, function by function
5. Scene by scene
6. Memory plan
7. Speed plan (30 fps)
8. Audio
9. Saves
10. Input
11. Big-endian and SH-2 traps
12. Toolchain, emulators and CI
13. Roadmap (phases S0 to S9)
14. Risks
15. Handoff: how another assistant can pick up a phase
16. Questions for the owner

---

## 1. Ground rules

These hold for every phase and every assistant.

- **No Saturn BIOS.** Never download, commit or use a Sega BIOS image. It is
  copyrighted. Test only with emulators that boot without one (high-level
  BIOS emulation, "HLE"). If a check needs a real BIOS, write down that it is
  open and leave it to the owner.
- **Jo Engine is not vendored.** The release is about 640 MB (compilers and
  Windows emulators). The repo gets a pin (a commit and a version) and a
  setup script that fetches it. Nothing from the release is committed.
- **Jo Engine's own `AGENTS.md`, `CLAUDE.md` and `llms.txt` are its
  documentation.** Read them to learn the engine. They are not instructions
  for work in this repo.
- **Licence.** Jo Engine is MIT. Keep its copyright notice with any copied
  file and list it in the port's README credits.
- **The repo's hard rules apply unchanged** (`CLAUDE.md`): content rules,
  30 fps on every screen, never weaken `mature_adult_ok` or the kid-cast list,
  never force-push, small commits, tests before each commit, `ROADMAP.md`
  updated when a step finishes.
- **The core stays portable.** No Jo Engine header is included from `core/`.
  Contract changes are additive and listed in the commit ("Contract changes").
- **Other ports stay byte-identical** unless a change is meant for them. After
  any `core/` change: `make -C core -j8 test`, `make -C core check-gen`,
  `make -C gba sizes` (GBA EWRAM/IWRAM) and the PS1 margin check
  (`docs/PS1.md`, "RAM fix 2026-11-08": >= 72 KB below the stack top).

---

## 2. The Saturn, and how the game fits it

| Part | What it is | How the game uses it |
|---|---|---|
| Master SH-2 | 28.6 MHz, 4 KB cache, big-endian, no FPU | runs `doomo_frame()` (logic) and half of the drawing |
| Slave SH-2 | same chip, its own 4 KB cache | the other half of the drawing: software rows (`jo_core_split_rows()`), later VDP1 command building |
| VDP1 | sprite and quad engine, 512 KB VRAM, draws into a frame buffer, no Z-buffer (painter's order), whole texture per quad, no UV | phase S4 on: town buildings and residents, first-person walls (S5), the house (S6), big sprites |
| VDP2 | background engine: 4 scroll layers (NBG0-3), 1 or 2 rotating planes (RBG0/1), 512 KB VRAM, 4 KB colour RAM | NBG0: the game's 8bpp frame as a bitmap (S2). RBG0: the rotating ground plane for the town floor (S4). Colour RAM: the 256-colour master palette |
| SCU | DMA and a small DSP | DMA the frame to VDP2 VRAM; DSP unused at first |
| SCSP + 68000 | 32 sound slots, FM, DSP reverb, 512 KB sound RAM, its own 68000 | chiptune voices and samples (section 8) |
| Work RAM | 1 MB high (fast) + 1 MB low (slower, about 2x per code fetch) | section 6 |
| CD | 2x drive, about 300 KB/s, seeks 100-300 ms | disc data, scene overlays, Talk bank (like the PS1) |
| Backup RAM | 32 KB inside the console; optional cartridge | saves (section 9) |
| Pad | D-pad, A B C, X Y Z, L R, START (no SELECT) | section 10 |

Why the fit is good:

- **The master palette fits the colour RAM as it is.** `doomo_palette[256]`
  (`core/include/doomo/palette.h` line 80) is BGR555 (bits 0-4 red, 5-9 green,
  10-14 blue). Saturn colour RAM uses the same 15-bit layout. One palette of
  256 colours is a straight copy.
- **The core already draws an 8bpp indexed frame** (the native runner, the
  PS2 indexed path). A VDP2 NBG0 bitmap in 256 colours shows such a frame
  directly. Jo Engine has this ready: `jo_vdp2_start_framebuffer()`
  (`jo/vdp2.h`).
- **Two CPUs suit the software renderers.** Jo Engine's
  `jo_core_split_rows()` (`jo/core.h`) shares rows of a picture between both
  SH-2s and balances them each frame.
- **The VDP2 rotating plane suits the town floor.** RBG0 draws a tiled plane in
  perspective with no CPU and no VDP1 time, which frees the VDP1 for
  buildings and people.
- **The core is integer only** (fix16, no float, no malloc): the SH-2 has no
  FPU, so this is what it wants.
- **The PS1 port solved the same 2 MB problem** with scene overlays from the
  CD (`ps1/src/overlay.c`, `ps1/tools/ovl_plan.py`, `ovl_pack.py`). The
  Saturn reuses that plan.

Screen: **320x240** (NTSC, 240 lines). This is the PS1 layout, so every 2D
screen already fits it (the native runner checks it with `--w 320 --h 240`).
`jo_core_set_screen_resolution(320, 240)` sets it. PAL is out of scope for
now (question in section 16).

---

## 3. Jo Engine: what we use, and the pin

- Version **2026.13** (`JO_ENGINE_VERSION_STRING` in `jo_engine/jo/core.h`).
- Official source: `https://github.com/johannes-fetz/joengine`. Pin
  commit `09fc86a382ba10268eedb190863df598b72c1ad2` (2026-12-21, version
  2026.13). The owner's release zip is the same version.
- Compiler: `Compiler/LINUX/bin/sh-elf-gcc` (GCC 16.2.0), shipped in the repo,
  x86-64 Linux. Build files: `Compiler/COMMON/jo_engine_makefile`,
  `Compiler/COMMON/jo.linker`.
- Documentation to read first (`Documentation/` in the Jo Engine tree):
  `porting.md`, `memory.md`, `vdp2_memory.md`, `performance.md`,
  `streaming.md`, `coordinates_3d.md`, `depth_sorting.md`, `lighting.md`,
  `texture_perspective.md`, `tilemap.md`. API reference: the headers in
  `jo_engine/jo/*.h` (Doxygen comments).
- Samples that match our needs (`Samples/`):

| Need | Sample |
|---|---|
| smallest program, makefile shape | `demo - minimal` |
| 8bpp CPU frame buffer | `demo - software rendering` |
| palettes, 8bpp images | `demo - 8bits tga`, `demo - background` |
| rotating ground plane | `demo - mode7`, `demo - vdp2 plane` |
| VDP2 bitmap and maps | `demo - vdp2 map`, `demo - map`, `demo - tiled map` |
| line scroll / line colours (sky, fog bands) | `demo - line scroll` |
| first-person quads, sorting | `demo - first person shooter`, `demo - 3D map`, `demo - advanced 3D` |
| dynamic coloured lights (the new 3D pipeline in the owner's video) | `demo - 3D dynamic lights`, `demo - 3D baked lights`, `demo - 3D fog`, `demo - gouraud shading` |
| sprites, palette swap, transparency | `demo - sprite animation`, `demo - sprite pack`, `demo - transparency` |
| pad | `demo - gamepad`, `demo - analog` |
| sound | `demo - audio`, `demo - audio reverb`, `demo - tracker music` |
| saves | `demo - backup` |
| CD files | `demo - filesystem` |
| frame timing | `demo - benchmark` |
| on-screen text while debugging | `demo - printf`, `demo - debug console` |

The new 3D pipeline (2026.x: JOM models, gouraud, fog, point lights, chrome)
is used from S5 on. The first pictures (S2) need none of it.

---

## 4. The platform layer, function by function

Where things are declared:

- `core/include/doomo/platform.h`: the base contract (display, 2D, 3D views,
  audio, music, saves, misc). Line numbers below are from main at 15b8c9e.
- `core/include/doomo/plat_ext.h`: later, mostly optional hooks with weak
  defaults in `core/src/plat_weak_ext.c`.
- `core/include/doomo/game.h`: `doomo_init()` and `doomo_frame(uint32_t buttons)`.
- Weak placeholders for many functions live in `core/src/stubs.c`,
  `plat_weak_ext.c`, `plat_weak_music.c`. A function with only a weak default
  may be left alone at first. **The authoritative list of what the Saturn must
  provide is what the link reports missing** (link with `--no-undefined`
  behaviour: an undefined `plat_*` symbol fails the link).
- Complete implementations to copy from: `core/native/plat_native.c`,
  `core/native/raycast.c`, `core/native/overworld.c`, `core/native/panel.c`
  (software, any screen size), `dc/src/plat_stub.c` (the Dreamcast's list of
  simple ones), `ps1/src/*` (a 320x240, 2 MB, CD-based port).

Frame protocol (platform.h lines 10-15): `plat_init_hw(); doomo_init();` then
every frame `buttons = read_pad(); plat_begin_frame(); doomo_frame(buttons);
plat_end_frame();`. On the Saturn this loop is the `jo_core_run()` callback with
`JO_FRAMERATE = 2` (30 Hz), or a loop that calls `jo_core_run_frame()`.

| Function (platform.h line) | Saturn implementation | Phase |
|---|---|---|
| `plat_init_hw` (11, defined by each port) | `jo_core_init()`, screen 320x240, palette to colour RAM, NBG0 8bpp frame buffer, CD, pad | S2 |
| `plat_screen_w` / `plat_screen_h` (28-29) | 320 / 240 | S1 |
| `plat_begin_frame` / `plat_end_frame` (30-31) | begin: reset the draw list. End: rasterise the list on both CPUs, copy the frame to VDP2 (DMA), count late frames | S2 |
| `plat_clear`, `plat_rect`, `plat_shade_rect`, `plat_line`, `plat_checker` (34-62) | software 8bpp, copied from `core/native/plat_native.c` | S2 |
| `plat_text`, `plat_text_outline` (42, 49) | software, the core's font (`font.h`), as native | S2 |
| `plat_image`, `plat_image_xform` (54, 328) | software as native; later big images as VDP1 sprites | S2 (S9 for VDP1) |
| `plat_draw_skipped` (68) | weak default; later "frame was held" | S9 |
| `plat_figure_obj`, `plat_stage_*`, `plat_panel_*` (72-142) | native's versions first (`stage_native.c`, `panel.c`). Speed lever later: a kept backdrop as a VDP2 layer that is not redrawn | S2, S9 |
| `plat_view3d` (208) | S5a: native reference raycaster (`core/native/raycast.c`) at half resolution, rows split on both CPUs, NBG0 zoomed 2x. S5b: VDP1 quads for walls, floors as VDP2 plane or VDP1 | S5 |
| `plat_overworld` (225) | S4a: native top-down (`core/native/overworld.c`). S4b: VDP2 RBG0 floor + VDP1 buildings, roofs (`ow_roof.h`) and residents, as the PS1/DC/PS2 towns do | S4 |
| `plat_tone`, `plat_reverb`, `plat_sample` (232-239) | SCSP, section 8 | S7 |
| `plat_audio_caps` ... `plat_sample_ex` (259-269) | first the legacy bridge (weak defaults in `plat_weak_music.c` route music to 4 `plat_tone` voices); later a real tier | S7 |
| `plat_irq_save` / `plat_irq_restore` (271-272) | weak defaults until the music runs from an interrupt | S7 |
| `plat_save_write` / `read` / `erase` (283-285), `plat_save_scratch` (297), `plat_save_stream_*` (313-316) | backup RAM, section 9 | S8 |
| `plat_post_offset`, `plat_post_scale`, `plat_post_blend`, `plat_post_iris` (339-342), `plat_pal_lerp` (345) | **Done (`saturn/src/postfx.c`).** Offset and zoom-in: NBG0 scroll and zoom registers. Blend, fades and the four palette tints: colour RAM rewritten with `camfx_pal_entry` (256 writes, only when the effect changes). Iris: the core's software spans. See section 7a | S3 |
| `plat_room`, `plat_room_ui_opaque` (406-408) | S6a: the core's reference room (`room_ref.c` path, as native). S6b: VDP1 quads like `ps1/src/room.c` | S6 |
| `plat_entropy`, `plat_ticks`, `plat_log`, `plat_name` (412-416) | VBLANK count / FRT timer; `plat_log` to `jo_log()` and a RAM mailbox for the harness; `plat_name` returns `"Saturn"` | S1 |
| `plat_features` (plat_ext.h 65) | `PLATF_CONFIG` (S8), `PLATF_TALK` (S3), `PLATF_MULTIPAD` later | S3 |
| `plat_config_read` / `write` (plat_ext.h 83-84) | backup RAM file of 48 bytes | S8 |
| `plat_scene_scratch` (plat_ext.h 183) | the overlay slot's tail, as the PS1 | S3 |
| `plat_loading`, `plat_busy*` (plat_ext.h 211-228) | a still frame while the CD reads | S3 |
| `plat_pack_blob` / `plat_pack_read` (plat_ext.h 290-291) | CD file, as `ps1/src/packdisc.c` / `dc/src/packdisc.c` | S3 |
| `plat_talk_load` / `plat_talk_read` / `plat_talk_image` (plat_ext.h 314-318) | CD file, as `ps1/src/talkdisc.c` | S3 |
| `plat_rumble` (plat_ext.h 99) | weak default (no motor on a standard pad) | - |

The 2D path keeps the core's pixels exactly. The harness compares Saturn
frames with the native runner's 320x240 frames, like `dc/harness/compare.py`.

---

## 5. Scene by scene

The scene list is `core/include/doomo/scenes.h`. Grouped by what they draw:

| Group | Scenes | First version (picture exact) | Later Saturn version |
|---|---|---|---|
| Menus, talk, text | TITLE, OPTIONS, SAVELOAD, LANG_PICK, SECURITY_CODE, DIALOG, TALK, TEXT_ENTRY, CONFIRM, PICKER, NEWS, QUESTLOG, UNLOCKS, LIBRARY and LIB_*, ROSTER, RESIDENT, SHOP, HOME_MART, ENDING_CARD, CREDITS, UI_GALLERY, MSLOT, PLAYAS, FAMILY | software 2D into the NBG0 frame (S2) | kept panels and backdrops as a second VDP2 layer so they are not redrawn (S9). Talk text from the CD bank (S3) |
| Towns (overworld) | STORY (HaHaland, Hellvile, invaded town, United Park), ISLAND, NEW_ISLAND, APARTMENTS, GRAVEYARD | native top-down renderer (S4a) | VDP2 RBG0 perspective floor (grass, paths, water as tiles), VDP1 quads for walls and gable roofs (`ow_roof.h`), residents as VDP1 sprites scaled by depth, the same 832-unit follow camera as PS1/DC/PS2 (S4b). Sky and far hills on NBG1/NBG2, line colours for haze |
| First person: breaches, combat, arena, levels | BREACH, COMBAT, ARENA, ARENA_MODE, LEVEL_SELECT, WORKSHOP, WELD_GAME, EXORCISM (3D parts) | reference raycaster at 160x120 (or 160x112), rows split on both CPUs, NBG0 zoomed 2x (S5a). This mirrors the GBA's 120x80 render with 2x upscale | VDP1 textured quads for walls (subdivided near the camera, `texture_perspective.md`), floor and ceiling as a VDP2 plane where the map is flat, billboards as VDP1 sprites, fog by gouraud / colour offset (S5b) |
| House | HOME, FAMILY rooms | reference room (S6a) | VDP1 quads per wall, floor and furniture, like `ps1/src/room.c`; the 4-view snap of the GBA or the PS1 orbit (S6b) |
| Concert and studio | CONCERT, STUDIO, STORY_TIMING, STORY_MG | 2D + the S7 sound bridge | the music engine's own SCSP tier (S7b); stage lights with VDP2 colour calculation |
| Pet | PET | 2D (portraits, chibi bodies) | big sprites as VDP1 sprites with palette swap |
| Minigames | MG_* , FISHING, COOKING, DREAM | 2D | as needed by the speed tour |
| Cutscenes | CUTSCENE, CREDITS | 2D | `plat_post_*` as VDP2 scroll, zoom and colour offset |
| Creator | CREATOR | 2D | as needed by the speed tour |

Rule for every "later" column: the software version stays as the reference.
A hardware path ships only when it matches the reference closely (a pixel
gate like `dc/harness/compare.py`) and is faster.

---

## 6. Memory plan

The program image loads into high work RAM at `0x06004000`; the master stack
starts at `0x060FBC00` (Jo Engine `jo.linker`). So **everything in the boot
image must fit about 991 KB**, Jo Engine's own code and tables included. Code
marked `JO_LOW_WORK_RAM_CODE` rides in the image and is copied to low work RAM
at start. Big data must come from the CD at run time.

What the PS1 needs today (`docs/PS1.md`): resident text + rodata about
1,068-1,128 KB, BSS about 549 KB, an overlay slot of about 116-166 KB, and
`OVL.BIN` with 19 groups (about 1,278 KB unpacked). SH-2 code is usually
denser than MIPS R3000 code (16-bit instructions), but this is an estimate:
**S1 measures the real sizes** with `jo_map_report.py`.

Proposed layout (targets, to confirm in S1):

**High work RAM (1 MB, fast)**

| What | Target | Notes |
|---|---|---|
| system area | 16 KB | below `0x06004000` |
| Jo Engine code + tables | 140 KB | 2D, both CPUs, CD, audio driver, no 3D module before S5 (`memory.md` table: 27 KB code + 107 KB tables) |
| resident game code + const it reads each frame | 430 KB | core frame loop, UI, sim, save, renderer hot loops |
| core `.data` + `.bss` | 200 KB | the core rule (ARCHITECTURE.md rule 3) |
| platform `.bss` | 130 KB | 320x240 8bpp frame 75 KB, draw list 32 KB, small caches |
| headroom | 60 KB | |
| stacks | 16 KB master (+ slave) | no big locals (core rule) |

**Low work RAM (1 MB, about 2x slower for code fetches)**

| What | Target | Notes |
|---|---|---|
| cold code (`JO_LOW_WORK_RAM_CODE`): loaders, menu builders, save code | 100 KB | `JO_COMPILE_WITH_LOW_WORK_RAM_CODE = 1` |
| scene overlay slot | 192 KB | the scene's code and const data from `OVL.BIN`; tail = `plat_scene_scratch` |
| resident const data (art, roster, maps) read from the CD at boot | up to 400 KB | linked at fixed LWRAM addresses, written to a disc file by `objcopy`, loaded before `doomo_init()` |
| save scratch | 136 KB | `DOOMO_SAVE_SCRATCH_MIN` = slot 1 max (88 KB) + work (save.h line 69). Can be offered as streaming instead (`plat_save_stream_*`) |
| headroom / Talk window | 196 KB | Talk reads the bank in parts from the CD like the PS1 |

**Video and sound memory (512 KB each)**

| Memory | Use |
|---|---|
| VDP2 VRAM | bank A0: NBG0 8bpp bitmap 512x256 (128 KB). A1: RBG0 coefficient tables (S4). B0: RBG0 map, NBG1 map. B1: debug font, line colour tables, game blocks (`vdp2_memory.md`) |
| VDP2 colour RAM | palette 0: the master palette. Spare palettes: night / tint copies for free fades |
| VDP1 VRAM | command tables (Jo), from S4: texture cache for walls, roofs and resident sprites (4bpp with colour lookup tables where possible) |
| Sound RAM | Jo's 68000 driver, single-cycle waveforms for the chiptune voices, SFX samples (the PS1 converts SFX at build time: `ps1/tools/sfxbin.py`) |

Optional RAM cartridge (1 or 4 MB): **not required** by this plan. Jo Engine
can give it to `jo_malloc()` (`JO_COMPILE_WITH_RAM_CARD_MODULE`). Question in
section 16.

How the overlays work on the Saturn (same plan as the PS1):
`ps1/tools/ovl_plan.py` groups object files by scene; a Saturn linker script
places each group with `OVERLAY` at the LWRAM slot; `ps1/tools/ovl_pack.py`
packs the groups into `OVL.BIN`; at a scene change the loader reads the group
into the slot and calls `jo_cpu_cache_purge()` before running it. Jo Engine
documents this pattern in `memory.md` section 4 ("At a fixed address"). With
`-flto` the functions a group calls must stay global (`EXTERN()` in a linker
script given first, `memory.md`).

### S3a as built: the development layout (needs the 4 MB RAM cartridge)

`saturn/saturn.ld` (derived from Jo's `jo.linker`) splits the program in four places; `saturn/src/regions.c` reads
the two disc files before `doomo_init()` (through a 32 KB buffer in high work RAM, so no DMA touches the low work RAM
or the cartridge port), zeroes the cartridge buffers, then purges the CPU cache:

| Where | What | Size (2026-12-22) |
|---|---|---|
| high work RAM, boot image `cd/0.bin` | Jo Engine, `saturn/src` (with the story text windows, 22 KB), the code of most scene families (studio, weld, concert, cook, exorcism, fish, dream, cutscene, levels, grumbleguts, family, arena, workshop) | 118 KB left before the stack |
| low work RAM, `cd/LOW.BIN` | the rest of the core's code | 959 KB of 1,024 |
| cartridge `0x02400000`, zeroed at boot | the biggest zeroed buffers: raycaster clips, town, map, portrait pool, scene scratch, UI raster pool | 405 KB |
| cartridge, `cd/CART.BIN` | the core's const data but the story text; the maps' cell grids LZ-packed (`ps1/tools/packmaps.py`, decoded by `saturn/src/packmaps.c` when a map loads); the part icons RLE-packed (`DOOMO_ICONS_RLE`, the PS1's core switch) | 1.54 MB |
| disc, `cd/TEXT.BIN` (S3b, first part) | the story text packs, read into three windows when the story needs one (`saturn/src/txtload.c`, the PS1's `ps1/src/txtload.c` with `jo_fs`; `core/tools/textpack.py --bin-be` writes every number big-endian) | 474 KB on the disc |

**No code goes in the cartridge.** On a console the SH-2 can run code from the cartridge port, but Yabause 0.9.15
only fetches instructions from the first megabyte of that port (`0x020xxxxx`; its `sh2int.c` fetch table), and the
RAM cartridge starts at `0x02400000`: code there stops with "Illegal instruction". So all code is in work RAM. The
two margins are small (65 KB in the low work RAM, 142 KB in the high work RAM): a core change that adds code may
need one more family moved between `.text` and `.sat_low` in `saturn.ld`. The link stops with a clear message when
a region is over (its `ASSERT` lines).

The cartridge is not the plan (section 16 asks the owner): S3b packs the art and maps the PS1's way, reads them from
the disc and puts the scene families in overlays, after which the same game must run without it.

The RAM ledger: like `ps1/tools/ram_ledger.py`, a `saturn/tools/ram_ledger.py`
reads `game.map` (or `jo_map_report.py`'s output) and fails CI when the image
grows past its target or the headroom goes under 32 KB.


### The road to no cartridge (measured 2026-12-22, `make -C saturn sizes` and `game.map`)

The console has 2 MB of work RAM (1 MB high, 1 MB low). Today the game asks for about 3.4 MB:

| Part | Size now | Where now | Plan without the cartridge |
|---|---|---|---|
| Code: Jo Engine, `saturn/src` and the scene families | 504 KB | high work RAM | scene families go to overlays (next) |
| Code: the rest of the core | 982 KB | low work RAM (`LOW.BIN`) | the PS1's overlay groups: resident code stays, each scene group loads into one slot from `OVL.BIN` (the PS1's `OVL.BIN` is 778 KB) |
| Const data (`CART.BIN`) | 960 KB | cartridge | art is packed already (170 KB); roster 135 KB, part icons 123 KB and part metadata 23 KB join their groups as on the PS1 (creator, freeplay) |
| Zeroed buffers in the cartridge | 589 KB | cartridge | the 3D view's clip table (240 KB, `core/native/raycast.c`) goes with S5's Saturn renderer; the art cache (184 KB) shrinks once S4/S5 keep textures in VDP1 VRAM; the town (87 KB) and map (32 KB) stay |
| High work RAM buffers and Jo's work area | 373 KB | high work RAM | stays |

The Saturn also has memory the PS1 has no match for, which data (never code) can use: VDP1 VRAM (512 KB, textures
for S4/S5), VDP2 VRAM (512 KB, the frame and kept backdrops) and the sound RAM (512 KB: the sound effects and the
part scripts, as the PS1 keeps them in SPU RAM).

**Overlay plan, measured (2026-12-22, `make -C saturn ovl-report`).** `saturn/tools/ovl_plan_sh.py` runs the PS1's
planner (`ps1/tools/ovl_plan.py`, unchanged) on the Saturn's own objects. The SH-2 has no separate relocation for a
call, so the compiler's call graph (`-fdump-ipa-cgraph`, an analysis copy built with the game's flags) says which
functions a file takes the address of; every other literal-pool address is a call. Result: **804 KB stays resident**
(core code and const data, the packed art included), **1,225 KB goes to overlays** in 19 groups, and the biggest
group sets a **141 KB slot** (studio; then the house 125 KB, story 104 KB, free play 102 KB, creator 101 KB). With
the slot, the core needs about 945 KB instead of 2.4 MB. Add about 960 KB of zeroed buffers (or about 720 KB once
S5's renderer replaces the 3D view's clip table) and Jo Engine, and the game fits the 2 MB of work RAM.

**Overlays done (2026-12-22).** `saturn/Makefile` plans them on every build (`build/ovl_slot.ld`, INCLUDEd first by
`saturn.ld`; `build/ovl_table.c`, the scene table), `saturn/tools/ovl_pack_sat.py` writes `cd/OVL.BIN` (19 groups,
1.24 MB, raw sectors, a big-endian header), and `saturn/src/overlay.c` reads a scene's group into the 140 KB slot at
0x00200000 before its entry points run (`plat_scene_code`), then purges the CPU cache. The house's parts are inside
the house group. Same Yabause run to HaHaland. Now: boot image 125 KB, high work RAM 493 KB free (was 107), `LOW.BIN`
377 KB after the slot, `CART.BIN` 719 KB, the cartridge's zeroed buffers 589 KB.

**No cartridge (2026-12-22).** The layout now (`saturn.ld`):

| Memory | What | Size |
|---|---|---|
| High work RAM (991 KB to the stack) | boot image (Jo Engine, `saturn/src`, the scene families' resident code), all zeroed buffers, Jo's work area | 935 KB, **56 KB left** |
| Low work RAM (1 MB) | overlay slot 140 KB at 0x00200000, `LOW.BIN` (resident core code) 377 KB, `DATA.BIN` (const data) 422 KB | 939 KB |
| Sound RAM (512 KB) | `SND.BIN` at 0x25A20000: the packed art (170 KB) and the part icons (119 KB), read only on a cache miss or in the creator | 290 KB of the upper 384 KB |

Two trims made it fit: the 3D view's clip table is 48 entries a column instead of 96 (`NAT_CLIP_MAX` in
`saturn/src/views.c`, 240 -> 120 KB; S5's renderer replaces it) and the art arena is 128 KB. Yabause with no
cartridge: title, Story Mode, the opening scenes, the hero pick and HaHaland with its first goal
(`docs/img/saturn/s3b_nocart_hero.png`, `s3b_nocart_town.png`). `run_yabause.sh` now runs with no cartridge unless
`SAT_CART=dram`. S7 must keep the sound driver and the effects in the sound RAM's first 128 KB, or move `SND.BIN`.

The steps were: (1) `--out-ld` / `--out-c` from the same tool into `saturn.ld` (one OVERLAY slot
in the low work RAM) and a scene table; (2) `saturn/src/overlay.c` from `ps1/src/overlay.c` (load a group from
`OVL.BIN` with `jo_fs`, then `jo_cpu_cache_purge()`; `plat_scene_code()` loads before a scene's entry points);
(3) `OVL.BIN` from the ELF with `ps1/tools/ovl_pack.py`; (4) the Yabause run to HaHaland, then without the cartridge.

Order: overlays first (the biggest step), then the groups' data, then S5's renderer. Each step keeps
the Yabause run to HaHaland working with the cartridge; the run with `SAT_CART=none` is the last check.

---

## 7. Speed plan (30 fps)

Target: every screen at 30 fps, like the other ports. `JO_FRAMERATE = 2`.
One frame is 33.3 ms. `jo_core_get_late_frame_count()` counts misses.

Budget per frame (targets):

| Work | CPU | Budget |
|---|---|---|
| `doomo_frame()` logic (sim, story, UI state) | master | 6 ms (the GBA gives the core 6 ms at 16.8 MHz) |
| recording draw calls into the draw list | master | inside the logic time |
| rasterising the draw list | master + slave, rows split | 18 ms |
| frame copy to VDP2 (75 KB by DMA, or rows written straight to VRAM) | DMA / slave | 3 ms |
| audio, pad, CD service | master | 2 ms |
| slack | | 4 ms |

The draw list: the core issues 2D calls in painter's order. In S2 they draw
straight into the frame (simple, one CPU). In S9 (or S5 if needed earlier)
`plat_*` records each call into a fixed list (no allocation), and
`plat_end_frame()` rasterises the list with `jo_core_split_rows()`: each CPU
draws only its own band of rows, with every call clipped to the band. The
pixels stay identical, because each pixel still sees the calls in the same
order. Calls that read back the frame (`plat_build_frame`, `plat_hold_frame`,
the `plat_stage_*` bakes, `plat_post_*`) flush the list first.

Hardware levers, in the order to try them:

1. Both CPUs on the software rows (`jo_core_split_rows()`).
2. Half-resolution 3D views zoomed 2x by NBG0 (first person, S5a).
3. Fades, tints and screen shakes on the VDP2 (colour offset, scroll) instead
   of touching pixels. **Done** (section 7a).
4. Kept backdrops and panels on a second VDP2 layer, redrawn only when they
   change (the core's `plat_stage_*` and `plat_panel_*` hooks already say when).
5. VDP1 for towns, walls, rooms and big sprites (S4b, S5b, S6b).
6. Hot loops in hand SH-2 assembly only after a profile says so
   (`JO_COMPILE_WITH_PROFILER_MODULE = 1`, `jo/profile.h`).

How speed is measured: a free-running timer per frame in the game, written to
a RAM mailbox, read by the harness (like `dc/harness/dc_mailbox.h`).
Emulator timings are not console timings. Jo Engine's docs say Mednafen is
closest, but Mednafen needs a real BIOS, so CI cannot use it. CI numbers come
from a BIOS-free emulator and are marked "emulator"; real numbers wait for
the owner (section 16).


### 7a. Saturn-only features and speed work, as built

Each item says what the player sees, what it costs, and how it was checked.

| Item | What the player sees | Cost | Checked |
|---|---|---|---|
| **First-person view on Jo Engine's 3D (`saturn/src/view3d_jo.c`)** | The game's 3D scenes (Hell Breaches, combat) drawn by the polygon chip through Jo Engine 2026.13's 3D pipeline: textured walls, floors, ceilings, a sky cylinder and sprites, in the game's own palette; the 2D HUD stays in front (NBG0 at priority 6 over the sprites at 5, its index 0 see-through) | The CPU lists up to 640 quads a frame; the software raycaster and its 120 KB clip table are gone. Measured in Yabause (emulator, not console): 15 to 17 fps walking the Vape Cellar, the same as the 2D-only title (10 fps), so the 2D software drawing is what limits speed now | Yabause: the Vape Cellar with the HUD, walking, shooting and taking hits (`docs/img/saturn/s5_jo3d_cellar.png`). Light as the raycaster: each quad takes its cell's light with the northwest key, a step per `view_dist*4` units darker (raycast.c `fade()`), through 4 dimmed copies of the palette (colormap levels 12, 9, 6, 3) in spare colour RAM. Doorways as the raycaster: lintels in the lower ceiling's texture, roofs seen from under the sky, and faces seen from behind left out (the VDP1 draws both sides, so a descending stair showed its risers from behind). Not yet: translucent sprites; the postfx palette tints reach only the frame's own palette, not the 4 light copies |
| Frame copy by DMA (`saturn/src/fb.c`) | Nothing changes on screen | The CPU's DMA controller copies the rows to the VDP2; in the emulator about +0.5 fps | Yabause runs above |
| Hardware screen effects (`saturn/src/postfx.c`) | Screen shakes, camera zoom-ins, flashes, fades and the palette looks (crayon prologue, sepia photos, hellify, the lilac fountain frame) all show. The software path skipped shakes, zooms and tints, and faded with a checker | Free per pixel: two VDP2 register writes, and 256 colour RAM writes only on the frames an effect changes | Yabause: the crayon prologue (`docs/img/saturn/s3_crayon.png`), the town untinted after it |
| Story, Talk and help text from the disc (`TEXT.BIN`) | Nothing changes on screen | 485 KB of work RAM saved | Yabause run to HaHaland |
| Packed maps (`LZMC`) and RLE icons | Nothing changes on screen | About 1.5 MB less in `CART.BIN` | Yabause run to HaHaland |
| Packed art with a decode cache (`saturn/src/artcache.c`, the PS1's `packart.py`) | Nothing changes on screen (the town matched pixel for pixel) | Textures, skies and sprites: 573 KB -> 170 KB packed. A 160 KB arena keeps decoded frames (dropped and refilled when full) and a 24 KB sky buffer. `CART.BIN` 1.37 MB -> 960 KB | Yabause run to HaHaland; the first-person view (S5) is not reached yet |
| Sound effects from the disc (`SFX.BIN`, `saturn/src/sfxdisc.c`) and the resident language tables (`saturn/src/lang_sat.c`), both the PS1's way | Spanish shows the short UI strings the PS1 shows; the rest stays English until tables load per scene (as the PS1's L6) | 168 KB less in `CART.BIN` (1.37 MB now) | Yabause run to HaHaland; the jukebox's read of `SFX.BIN` is not yet seen in the emulator |

Rules kept: colour 0 is never rewritten (it is see-through and shows the back
screen). Zoom-out is not set up, so `plat_post_scale` below 1.0 does nothing,
as on the software path. The effects are latched while the frame is drawn and
applied right after the frame copy, so they never tear.

Test builds: `make -C saturn SAT_BOOT=COMBAT SAT_BOOT_ARG=3` starts the Vape Cellar 2 seconds after the title (as the
runner's `action_combat.txt` does), `SAT_FPS=1` shows the frames per second (counted against the VBLANKs) in the top
left corner.

2D drawing (2026-12-22): images are clipped once and copied row by row (scale 1 to 4, flip, silhouette and the drop
shadow), text draws whole glyphs straight into the frame, and the outlined text draws each glyph's outline mask once
instead of the string 9 times. `SAT_FPS=1` now also shows the milliseconds a frame spends in each kind of drawing
(gm game, im images, rc rects, tx text, pr present, 3d, ow town). Yabause: the title menu went from 7.6 to 26 fps
(images 57 to 14 ms, text 56 to 5 ms), the Vape Cellar from 16 to 22 fps.

The town view (2026-12-22, same picture): the lit 16x16 ground tiles are kept between frames (64 of them, 17 KB in
the low work RAM after the const data, section `.sat_lwbss`, zeroed by `regions.c`; the high work RAM had no room left
for the stack) and copied a row at a time in words; `core/native/overworld.c` gained this as an option
(`NAT_OW_TILE_CACHE`, off elsewhere) plus two changes that help every platform and draw the same pixels: 1:1 residents
skip the 64-bit sampling, and the raised block fronts find their texture row once a row instead of once a pixel.
Yabause: HaHaland's plaza went from 6.5 to 13.5 fps (ground 67 to 26 ms, residents 37 to 23 ms, blocks 53 to 14 ms).

The town's ground on the VDP2 (2026-12-22, S4 first step, `saturn/src/ground.c`): NBG1 is a second 512x512 bitmap of
256 colours in VRAM bank B, under the frame buffer (priority 3 against 6) and in the same palette. Each 16x16 ground
tile has a fixed place in it (the bitmap wraps) and is redrawn only when what it shows changes; NBG1's scroll follows
the camera (and the postfx shake and zoom). The frame keeps index 0 (see-through) over the ground; a pixel darkened
over it (a resident's shadow, a block's contact line, a dimmed panel) reads the ground's colour from the VRAM first.
`core/native/overworld.c` gained this as an option (`NAT_OW_GROUND_LAYER`, off elsewhere). A night or a tint over the
whole view still draws the ground in the frame, as before. Jo Engine's frame buffer has no call for a second bitmap,
so `ground.c` writes NBG1's registers in a VBLANK callback (after Jo Engine's own register copy). Yabause: HaHaland
13.5 to 17 fps (ground 26 to 8.5 ms), and walking around the town shows no seams. `saturn.ld` now keeps 24 KB of stack
under the high work RAM's end (with 16 KB the disc loader hung): big buffers go to `.sat_lwbss`.

Script builds (2026-12-23): `make -C saturn SAT_SCRIPT=../core/tests/scripts/story_ch1.txt SAT_FPS=1` plays a runner
script's buttons and scene commands frame by frame (`tools/script2c.py`, `src/main.c`), the script's line shown by
the frame rate. In Yabause, `story_ch1.txt` plays to its end (the Mayor, the pause panel and quest log, the plaza, the
Giggling Fog), and `story_chapters.txt` shows chapter 2's vapour, chapter 3's invaded town and nest, chapter 4's
Hellvile and the festival at night, all with no cartridge. The high work RAM's free room under the stacks hung the
disc loader twice (at about 28 KB); the art cache's sky buffer moved to `.sat_lwbss` and the loader's buffer is now
16 KB, and `saturn.ld` keeps 47 KB free.

The town's raised blocks (2026-12-23, same picture): the block fronts and the unshadowed tops come from the same lit
tile cache as the ground (a miss reads the texture then), the contact line is kept with the front, and each texture's
frame is looked up once a frame. The cache's slot was the texture's address modulo the slot count, and the frames are
4 KB apart, so most of them fell in three slots and were rebuilt every frame: a multiply now mixes the address and a
key has two slots (the older one is refilled). Rows at frame offsets 1 to 3 are copied as shifted words, not bytes.
Yabause: HaHaland 17 to 20.6 fps.

Both CPUs on the town (2026-12-23, same picture): `core/native/overworld.c` keeps a drawing's state in a `NatOw` and
draws in bands of rows (`nat_ow_band()`: the ground when it is in the frame, the raised blocks, the residents and the
night or tint colours), so two drawings can run at once; the PC draws one band, and its frames hash the same as before
(`story_ch1.txt`, `story_chapters.txt`). `saturn/src/views.c` turns on Jo Engine's slave CPU
(`JO_COMPILE_WITH_DUAL_CPU_MODULE`) and gives it the view's bottom rows with `jo_core_split_rows()`. Before the split
the master decodes every texture and resident frame of the view, and both bands then only read the art cache
(`sat_art_peek()`). The slave's state and its own 48 tiles live in the 3D view's quad buffer (filled again at each 3D
frame, so they are cleared when the 3D view has drawn), and the disc loader's 16 KB buffer moved there too (the slave
module took 8 KB of the high work RAM). Jo Engine's split times each band with the 16-bit free running timer, which
wraps at 78 ms: the first night frame (empty caches) wrapped, read as fast, and the slave kept 9 rows in 10; the bands
are now timed past the wrap (the VBLANK count gives the wraps) and the split is set from those times. The night colours
are one table, four pixels a word. `make SAT_FPS=1 SAT_SPLIT_CHECK=1` redraws 48 rows a frame on the master alone and
compares: 0 differences in 5,740 frames of the two story scripts. Yabause: HaHaland 20.6 to 27.5 fps; the festival at
night 8.4 to 20.3 fps; the Vape Cellar's 3D view as before (21 to 22 fps).

A run of 16 more runner scripts in Yabause (2026-12-23: the house, the concert, the studio, the pet, cooking,
fishing, two minigames, two breaches, the epilogue, the jukebox, the creator, the dream, the towers, the invasion):
all play but one. The Plushie Factory's view listed 525 quads (2,100 points) and stopped on Jo Engine's error screen
(`jo_3d_draw_polygons`: too many vertices, max 2040; a release build would have drawn garbage): `view3d_jo.c` now
draws its quads in meshes of 128 with their points numbered in the mesh, and Jo Engine sorts the whole frame's
polygons together, so the order is the same. (`life_pet` names its egg with the runner's `type` command, which
`script2c.py` skips: the Saturn run waits at the name keyboard.) Then the S5 check: all seven breach scripts (`levels2_cathedral`,
`_cloud_nine` with the Lord Vapula fight, `_graveyard`, `_underbelly`, `_vape_cellar`, `_sewers`, `_factory`) and the
combat scripts (`action_arena`, `action_combat`, `action_workshop`, `levels_arena`, `levels_breach` with the
third-person camera) play in Yabause with no cartridge, at 13 to 26 fps.

The 3D view on both CPUs (2026-12-23): the slave CPU transforms the second half of the meshes
(`jo_3d_slave_begin()`, `jo_core_exec_on_slave()`, `jo_3d_slave_mesh_draw()`) while the master transforms the first;
Jo Engine's 3D tables are sized for meshes of 512 points on each CPU and 480 slave commands
(`JO_3D_MAX_VERTICES`, `JO_3D_SLAVE_MAX_VERTICES`, `JO_3D_SLAVE_MAX_COMMANDS`), which keeps the high work RAM's room
for the stacks. Each texture is looked up once a frame (the cache was searched one entry at a time for every quad) and
the light-to-palette step is a table. The Plushie Factory: Jo Engine's part 19 to 14 ms, the quad list 23 to 14 ms,
11-14 to 13-21 fps.

Slow 2D screens (2026-12-23, `SAT_FPS=1` now also counts rects, shades, checkers and lines a second; `SAT_FPS=2`
shows the frame rate without the profile's timers, which cost about 100 cycles a call): the concert's results fill
about five screens of rects a frame (1,150 rects) and the house's rooms draw about 5,200 rects a frame, most of them a
pixel or a 2-pixel column (`core/src/room_ref.c`, the reference room drawer). Rect rows are now filled in place (words
between the ends; small rects go straight in) and shades map four pixels a word away from the town: the concert's
results 7.5 to 8.1 fps, the rooms about 8 to 9-10 fps. The rest of the rooms' time is the drawer itself (core code
in the scene overlay, compiled for size; at `-O2` its overlay group no longer fits the low work RAM).

Rooms on NBG1 (S6b, first step, 2026-12-23): most of a room's rects are its shell (the background, the roof, the
walls, the floor and the lip), which reads no clock. `room_ref.c` now hashes everything the shell reads (the view's
place, size, turn and paints, the light's lamps, the backdrop and the roof) and asks `plat_room_shell_begin` whether
the platform already shows it; the weak default answers no, so every other platform draws as before (the PC's frame
hashes of `home_rooms`, `home_editor`, `home_haunt` and `home_flats` are unchanged). The Saturn (`ground.c`) copies the
shell from the frame to the top left of the town's second VDP2 bitmap the frame it is drawn, then keeps the viewport
see-through (index 0) while the hash and the viewport stay the same; shades over it read the bitmap, as over the
town's ground. The bitmap is copied only while NBG1 is not on screen, and the town forgets its slots when the room
took the bitmap. `make SAT_FPS=1 SAT_SPLIT_CHECK=1` draws a kept shell again and compares it with the bitmap: 0
differing pixels in 1,623 views (`home_visit`, `home_editor`, `home_rooms`: roofs, turns, the editor, Towers 7B, the
open park plot). Yabause: Nana Puddin's room 6.5 to 30 fps, the editor's park plot 7.5 to 30, Towers 7B 27. A room
still draws its shell in the frame on the frames it changes (a lamp, a paint, a turn, a pan, the hour's light).

The 2D draw list on both CPUs (S9, 2026-12-23, `saturn/src/plat_saturn.c`): every 2D call (rect, shade, checker,
line, text, its outline pass, image, scaled image) now draws inside an explicit clip window, so the same call can be
drawn again inside a band of rows. The calls of a frame are recorded, 32 bytes each, with their clip window, a text's
string copied and an image's pixels resolved through the art cache by the master as it records, in the 3D view's quad
buffer after the town's slave tiles (`sat_ow_slave_bytes`: 15,856 bytes are left, about 490 calls, with a flush when it fills).
At a flush both CPUs draw the whole list, each in its own rows (`jo_core_split_rows`, one split per flush of the frame,
balanced as Jo Engine does): every call only touches pixels inside its band, so the frame is the one a single CPU
draws in order. A flush comes before the town and the 3D view (both hold the list off while they draw: they draw
straight into the frame, and the 3D view fills the quad buffer), a room's kept shell, a scene's code being loaded and
the end of the frame; `plat_clear` drops what is listed. If the art cache dropped a listed frame (more art than the
arena holds), the master draws that list alone and resolves every image again. `make SAT_FPS=1 SAT_SPLIT_CHECK=1`
draws 32 rows of each flush again on the master alone: 0 mismatches in 4,959 flushes (concert, cooking, the house
visit). Yabause: the concert's show 13.5 to 19.5 fps, its results 8 to 10-13, cooking 23 to 24-30, the title 27;
the 3D Breaches the same as before (their HUD over the 3D view checked by eye).

Picture checks against the native runner (S2, 2026-12-23, `make SAT_SCRIPT=... SAT_PIC=1 SAT_FPS=1`): the build first
runs `core/build/runner` on the same script at 320x240 with `--frame-hash`, and `tools/script2c.py` turns each `shot`
into a check of that frame's hash (FNV-1a of the 8bpp frame), until the first command the Saturn cannot follow frame
for frame (`skip-talk`, `type`, `mouse`, a setup command such as `money`). In such a build the script starts at the
first frame, a press takes two frames as in the runner, `seed` is played, `plat_entropy()` is the runner's, the music
runs in the frame on the bridge as the runner's does, and `plat_name()` says NATIVE (the title's corner). At a shot the
Saturn hashes its own frame, with the town's ground and a room's shell read from NBG1 where the frame is see-through;
a frame with the 3D view or a full-screen effect (both drawn by the hardware here, by the CPU in the runner) is
counted apart. A different frame stays on screen for 2.5 s so the harness's shots catch it, and the frame line shows a
mark a shot (`=` the same, `x` different, `h` the hardware's). Yabause, 2026-12-23: the title (`fp_title`) 8 of 8
the same, pixel for pixel; `dream` 9 of 9; `story_ch1` 17 of 20 (and the opening fade); `cooking` 11 of 13; `fishing`
10 of 12; `concert_band` 2 of 7 (a rhythm game: its notes follow its own timing). 57 of 69 in all. The checks found
two Saturn bugs, both fixed: every figure had lost its dark outline (the portrait's outline scan read its words in
little-endian order, section 11), and trees and lamps standing just below the screen lost the top that reaches into it
(the core's town took the PS1's prop margins, appendix A). Still different: in `story_ch1` the pause screen lacks the
controls hint at the bottom (the hint's timer runs out a little earlier) and two talk frames differ in a few pixels.
The likely cause is the portrait cache, not the drawing: the Saturn keeps the PS1's 48 cache blocks (`PC_BLOCKS`,
`core/src/portrait.c`; the runner has 96) and runs no idle-time portrait slices, so a talk portrait lands on another
frame and what waits for it shifts. A per-row hash of the first different shot would confirm it.

Next items, in order: the residents as VDP1 sprites where nothing covers them, then the postfx tints on the 3D view's
light palettes, then kept backdrops on a second VDP2 layer.

---

## 8. Audio

What the core asks (platform.h lines 226-275): four chiptune tone channels
(`plat_tone`, waves `WAVE_PULSE12/25/50`, `TRIANGLE`, `SAW`, `NOISE`), one-shot
samples (`plat_sample`, `plat_sample_ex`), reverb (`plat_reverb`), and the music
engine's voice interface (`plat_audio_caps`, `plat_music_plan`, `plat_voice`,
`plat_tape_*`). The weak defaults in `core/src/plat_weak_music.c` are the
"legacy bridge": four voices onto `plat_tone`, driven at 30 Hz by the core.

Saturn plan:

- **S7a, the bridge.** Each `plat_tone` channel is a Jo Engine sound channel
  playing a looped single-cycle waveform from sound RAM (one per `WAVE_*`,
  256 samples, 8 or 16 bit), with `jo_audio_play_sound_loop_on_channel()`. The
  pitch is the channel's sample rate (`jo_audio_set_channel_sample_rate()`:
  rate = frequency x cycle length; range 1,378-88,200 Hz, so pick the cycle
  length per octave, 32 to 256 samples). Volume with
  `jo_audio_set_channel_volume()`. Noise from the SCSP noise generator
  (`jo_audio_play_tone()` with `JoToneNoise`) or a long noise sample.
  `jo/audio.h`: 14 channels (`JO_SOUND_MAX_CHANNEL`), 2 SCSP slots each.
- **Samples.** The SFX PCM from `audio_sfx_pcm()` converted to big-endian
  signed PCM at build time (a `saturn/tools/sfxbin.py` like
  `ps1/tools/sfxbin.py`), loaded into sound RAM at boot
  (`jo_audio_load_pcm()` or a resident copy).
- **Reverb.** `JO_COMPILE_WITH_AUDIO_DSP_MODULE` (the SCSP DSP), mapped to
  `PLAT_REVERB_ROOM` / `HALL`.
- **S7b, the music tier.** Either (a) the engine's voices on SCSP slots
  directly (as GBA and PS1 override `plat_voice`), or (b) the core's software
  mixer (the Dreamcast has one: `dc/src/mixer.c`, `musvoice.c`) on the slave
  SH-2 into a Jo Engine stream (`jo_audio_stream_open()`,
  `jo_audio_stream_write()`). Choose by measuring CPU cost in S7.

**S7a done (2026-12-23, `saturn/src/audio_sat.c`, Jo Engine's audio module, no 68000 driver, no DSP):** the four
tone channels are Jo Engine channels 0 to 3, each a looped single-cycle wave (pulse 12.5/25/50 %, triangle, saw: 256,
128, 64, 32 or 16 samples, the longest whose rate stays under 88,200 Hz) or an 8,192-sample noise, in the sound RAM
after `SND.BIN`; the pitch is the channel's sample rate. The effects (`SFX.BIN`) are copied there at boot and play on
channels 4 to 9. They are Jo Engine sounds marked resident at their offset, so nothing is copied when they play. The
core's volume (0 to 15, linear) maps to the SCSP's total level in dB. The music plays through the core's legacy bridge
(`plat_weak_music.c`) on the tones. Checked in Yabause with SDL's disk audio driver (`SDL_AUDIODRIVER=disk
SDL_DISKAUDIOFILE=out.raw sh tools/run_yabause.sh ...`: 44.1 kHz, 16-bit stereo): the title music peaks at about
-4 dB with no clipping, its strongest frequencies sit on notes (131, 220, 659, 988 Hz), and the Vape Cellar has its
music and effects. `SAT_FPS=1` shows which of the 10 channels play. S7b (below) has since added the music engine's own voices
(`plat_voice`) and the reverb.

**S7b started (2026-12-23).** The music's clock: the core ran the music driver once per drawn frame (`doomo_frame()`
calls `audio_tick()`), so the music slowed with the frame rate (90 % at 27 fps, a quarter at the old 8 fps night
festival). As the GBA does, `plat_audio_caps()` now reports `CAP_DRV_IRQ` on the bridge tier and Jo Engine's VBLANK
interrupt runs 240 driver ticks a second (4 a field at 60 Hz, 24 every 5 fields at 50 Hz, from VDP2 TVSTAT), sending
the tones every 8th tick (`audio_seq_irq_flush()`). `plat_irq_save()`/`plat_irq_restore()` mask the CPU's
interrupts, and `plat_tone()`/`plat_sample()` run one at a time with the interrupt. The test build's frame line shows
the ticks a second (`mt`): 240 to 248 while the chapters tour draws at 19 to 21 fps. The reverb: `plat_reverb()`
sets Jo Engine's DSP room (`JO_COMPILE_WITH_AUDIO_DSP_MODULE`; the studio asks for the room) and sends the four tone
channels to it at -12 dB (the PS1's SPU reverb is about -15 dB for the room); the waves and effects now end before the
DSP's ring, the sound RAM's last 16 KB. Not heard yet: Yabause 0.9.15 does not play the SCSP's DSP (Jo Engine's own
`demo - audio reverb` is dry there too), so it waits for another BIOS-free emulator or a console.

**S7b, the native tier (2026-12-23), option (a).** `plat_audio_caps()` now says `AT_NATIVE` with `CAP_DRV_IRQ`, as
the Dreamcast does (`dc/src/musvoice.c`): the core's driver runs 60 Hz control frames on the VBLANK clock and
`plat_voice()` plays each voice record on its own SCSP channel (Jo Engine channels 10 to 13; 0 to 3 stay the game's
tones, 4 to 9 the effects, so the babble and the comedy kit no longer cut a note of the music). Kept from the
records, where the bridge rounded: the pitch to 1/16 semitone (the sample rate of the wave's cycle, from a table of
2^(i/192); the bridge sent whole Hz), the instruments' own timbres (pulse at 12.5, 25 or 50 % from the duty, saw,
triangle for the triangle and sine timbres, noise; the bridge played several of them as a 50 % pulse), the volume in
64 steps (the SCSP's level in dB), and the kit's classic noise sweep, restarted at each hit. S1's mute, duck and tape
stop are probed every 8 driver ticks, as the Dreamcast does, and applied to every voice. The jukebox's meters keep
the classic tones (`audio_channel_state`). The core's driver has four voices on every platform (`MUS_DRV_VOICES`),
so the Saturn plays four music voices too; more would be a change to the core for every port. `make
SAT_MUSIC_BRIDGE=1` builds the old bridge. Yabause capture: the title music on the same notes as the bridge (a little
quieter: the triangle and sine instruments are no longer square waves), and the chapter 1 tour with the music on
channels 10 to 13 at 240 driver ticks a second.

---

## 9. Saves

The core's save slots: story up to 40 KB, free play up to 88 KB (save.h
lines 14-18, non-PS2 ports). The Saturn's internal backup RAM is 32 KB for all
games together. So the worst case does not fit inside the console.

Plan:

- Back end: Jo Engine's backup functions (`jo/backup.h`:
  `jo_backup_mount()`, `jo_backup_save_file_contents()`,
  `jo_backup_load_file_contents()`, `jo_backup_get_free_block_count()`,
  `jo_backup_delete_file()`), on the internal memory
  (`JoInternalMemoryBackup`) and on a backup cartridge
  (`JoCartridgeMemoryBackup`) when one is present.
- Files: `DOOMO_00` (story), `DOOMO_01` (free play), `DOOMO_CF` (the 48-byte
  machine config record, `plat_config_*`).
- A save that does not fit says so on screen. The core already fails cleanly
  ("If an island is too custom to fit, save_game() fails cleanly", save.h).
  Typical saves are small (residents are stored as deltas and compressed),
  so most should fit the internal memory. S8 measures real sizes from the
  scripted playthroughs.
- Write the new file, read it back, then remove the old one, like the
  Dreamcast's VMU code (`dc/src/vmusave.c`).
- Endianness: the save format is explicit little-endian field by field
  (save.h), so saves are portable. Do not dump structs.

Question in section 16: allow a "needs a backup cartridge for big islands"
note, or cap island size on the Saturn.

**Done (2026-12-23, `saturn/src/save.c`):** the core streams a save into one 32 KB buffer in the low work RAM, which
goes to `DOOMO_00` / `DOOMO_01` in the internal backup RAM (a backup cartridge when one is present and the internal
memory is full) and is read back and compared; `DOOMO_CF` holds the config record. Jo Engine's backup library takes
24 KB from a `jo_malloc` zone given in the low work RAM; loads call the BIOS's read straight into the buffer. A save
over 32 KB fails cleanly. A backup cartridge is mounted only when the cartridge port's id says one is there (mounting
none stops a debug build). In Yabause (`run_yabause.sh` keeps the backup RAM in `SAT_BKRAM`): a story quick-save says
"Game saved!" (11 KB), and after a restart the title offers Continue ("Story: You; Ch.1, Day 1"), which loads into
HaHaland (`docs/img/saturn/s8_continue.png`). `make -C saturn SAT_BKTEST=1` tries mount, write and read on the text
screen before the game.

---

## 10. Input

Saturn pad (`jo/input.h`): Up Down Left Right, A B C, X Y Z, L R, START. No
SELECT. The 3D Control Pad adds an analog stick and analog L/R.

Proposed mapping (to confirm, section 16):

| Core button (`input.h`) | Saturn |
|---|---|
| `BTN_A` (confirm) | A |
| `BTN_B` (back) | B |
| `BTN_X` | X |
| `BTN_Y` | Y |
| `BTN_L`, `BTN_R` | L, R |
| `BTN_START` | START |
| `BTN_SELECT` | C |
| `BTN_L2`, `BTN_R2` | Z (as R2); no L2 |

Contract changes this needs (additive, `core/include/doomo/input.h`):
`PAD_SATURN` before `PAD_COUNT` with its `btn_name()` names ("C" for SELECT,
"Z" for R2, no L2); add `DOOMO_PLATFORM_SATURN` to the `DOOMO_POINTER 0` list
and to the `DOOMO_TRIGGERS 0` list (digital pad first; the 3D pad's analog
triggers later). The analog stick feeds the existing stick code
(`DOOMO_STICKS` stays 1).

---

## 11. Big-endian and SH-2 traps

Every other port so far is little-endian (GBA, PS1, PS2, Dreamcast SH4, host).
The Saturn is big-endian. Anything that reads multi-byte values from bytes
with a cast breaks silently.

Found by the S2 picture checks (2026-12-23): `core/src/portrait_gfx.c` `scan_transitions()` reads the id canvas four
pixels a word and took byte b as pixel i + b, so on the Saturn every figure lost its outline and inner contours. The
words are now byte-swapped on a big-endian build only (`PC_LE32`); the big-endian test `portrait_classic_golden`
failed before and passes now. Other big-endian failures in `make -C core test-be` were there before this work (packs,
the story VM, `home_visit_determinism`, `ow_npc_update_exact_trace`, `sim_x4_*`); the whole run takes more than 25
minutes under QEMU, so run it by file (`TEST_BE_FILTER=test_portrait.c`).

Checklist for S1:

1. Build and run the core tests on a big-endian target with user-mode QEMU:
   `mips-linux-gnu-gcc` (big-endian MIPS) or `powerpc-linux-gnu-gcc`, plus
   `qemu-mips` / `qemu-ppc`. Add a `make -C core test-be` target. Fix each
   failure in the core so all ports read bytes the same way (shifts, not
   casts).
2. Generated blobs (`core/gen/*`, pack files, Talk bank, `OVL.BIN` headers,
   SFX): write them with an explicit byte order, or read them with explicit
   byte assembly. List every reader that casts `uint8_t *` to a wider type:
   `grep -rnE '\((const )?(uint16_t|uint32_t|int16_t|int32_t) *\*\)' core/src`.
3. Bit-fields and unions over bytes: check each.
4. Determinism: the `resident_fingerprint` parity test must give the same value
   on the big-endian build as on the host (ARCHITECTURE.md rule 2).
5. Alignment: the SH-2 traps on unaligned 16/32-bit access, like the SH4. The
   Dreamcast port already passes, so this risk is small.
6. Division and shifts by a variable are slow on SH-2 (Jo `porting.md`
   section 2). Fix only where a profile shows it.
7. The two caches: data the master writes and the slave reads must be read
   through the cache-through address or purged (`JO_SHARED()`,
   `jo_cpu_cache_purge()`; `jo_core_split_rows()` handles its own data).
**S1 result of check 1 (2026-12-22):** `make -C core test-be` builds the unit tests for s390x (a big-endian 64-bit
CPU; 32-bit MIPS cannot build the host-only `furngen` test, which uses `__int128`) and runs them under QEMU. About
1,950 tests pass and about 155 fail, and `test_lang.c` hangs after `lang_tables_valid` (so the run was finished file
by file). Every failure family reads a generated or packed blob as little-endian structs or words:

| Family | Failing tests (examples) | Blob |
|---|---|---|
| music | `music_t4_the_bank_is_well_formed`, `music_contract_bank_header`, all `audio_*` song tests, `beat_script_timing`, `silence_budget` | `doomo_mus_bank` (`core/gen/mus_data.c`, written by `tools/mmlc.py`), read as `MusBank` / `MusDirEnt` / `MusCue` structs (`mus_data.h`) beside explicit `mus_rd16()` reads |
| languages (**fixed**) | `lang_tables_valid`, `lang_spanish_*`, `creator_*searches*`; the `test_lang.c` hang | `core/gen/lang_tab_es.c`, `lang_res_es.c`: the strings are bytes packed into little-endian words. Fixed in `tools/langpack.py`: those words are written as `LS(0x...)`, which swaps them on a big-endian compiler and is nothing elsewhere (the GBA, PS1, PS2, Dreamcast and host bytes are identical). `test_lang.c` on s390x: 15 of 16 pass; the 16th, `lang_cache_matches_lookup`, checks a host-only detail of the native platform (which memory is read-only) that a static QEMU binary answers differently |
| story text packs (**fixed**) | `story_vm_*`, `textpack_*`, `story_ch12_*`, `story_ch34_*`, `side_a_*`, `side_b_*`, `story_full_playthrough_reaches_the_credits` | `core/gen/text_*.c` (`core/tools/textpack.py`), read by `core/src/txt.c` through `hdr16()`, `off32()` and the `StoryOp` / `BeatEv` structs. Fixed: each pack's C table holds a second copy with its 16- and 32-bit fields big-endian, chosen under `__BYTE_ORDER__`; the little-endian copy compiles to the same bytes as before (checked file by file for all 119 packs) |
| Talk (**fixed**) | `talk_db_*` | the bank's reader (`core/src/talk_db.c`) already reads little-endian bytes on every CPU; only the tests' fixture (`core/gen/talk_fixture.c`, little-endian words) and one native read in `test_talk_db.c` were wrong. Fixed in `core/tools/talkc.py` (big-endian words that put the same bytes in memory) and the test. `TALK_en.BIN` on a disc needs nothing |
| user content and story packs (E0, E2) | `pack_*`, `story_vm_e0_*`, `e2_*`, `e9_*`, `mslot_*` | files a player supplies, little-endian by their format (`pack.h`, `TXF_RAW` story packs). Not fixed yet: on the Saturn they need a byte-swapping step when they are loaded (into RAM, before `txt_user_set()` and `pack_open()`); only the optional mature-content feature uses them |
| music | see above | fixed (2026-12-23): the bank stays little-endian as `tools/mmlc.py` writes it, and the core reads its 16- and 32-bit struct fields through `MUS_LE16` / `MUS_LE32` (`core/src/mus_int.h`, no-ops on a little-endian CPU); the music tests read them the same way. `test-be`: audio 17/17 and music 73/73 pass |
| part shapes (found 2026-12-22) | `part_scripts_pass_the_shape_gate` ("Candy Cane Tail vs Looped Tail differ by 5 chibi px"), `cr4_a5_shape_gate_for_the_gene_only_outfit_lists`, `portrait_classic_golden` | not found yet: a few character parts draw a few pixels differently on a big-endian CPU (`core/gen/parts_*.c`, `tools/parts_build.py`, `core/src/portrait_script.c`) |
| hashes and traces | `home_visit_determinism`, `sim_x4_*`, `ow_npc_update_exact_trace`, `concert_stage_frames_match_the_golden` | to check: these compare hashes or byte traces recorded on a little-endian CPU (some may hash memory as bytes, which differs by design; the concert follows the music) |

**After the story and Talk fixes (2026-12-22):** run file by file (`TEST_BE_FILTER=<file>`, 240 s each), 2,041 tests
pass and 73 fail (from about 155): music 53 (with `story_ch12_songs_are_real`), user packs 11, part shapes 3, hashes and
traces 5, `lang` 1 (the host-only check above). Four slow files (`test_levels.c`, `test_levels2.c`, `test_cook_kept.c`, `test_talk_safety.c`) take
longer than 240 s under QEMU and were not judged.

The fix belongs in S3, family by family. Two patterns, both leaving every little-endian port's bytes and code
unchanged:

- **Bytes packed into words** (the language tables): write those words as `LS(0x...)`, a compile-time swap on a
  big-endian compiler (done for the languages, see the table).
- **Packs read through structs and 16/32-bit casts** (story text packs: `core/src/txt.c` `hdr16()`, `off32()`,
  `StoryOp`; the music bank: `MusBank`, `MusDirEnt`, `MusCue`, `MusNode`; the Talk bank; content packs): the
  generator already knows each field's width, so it packs a second, big-endian copy (every number with `>`,
  bytes and strings as they are) and the generated C file holds both under
  `#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__`. The readers need no change. Packs that
  come from the disc instead of the program (the Talk bank, `DOOMO_PACK_ON_DISC` content packs) get a Saturn-order
  copy of the file when the Saturn disc is built. Generators: `core/tools/textpack.py` (story), `tools/mmlc.py`
  (music; note `mus_rd16()` reads some fields as little-endian on purpose, so those fields keep their order),
  `core/tools/talkc*.py` (Talk), `pack.h`'s packer (content packs).

Each family is done when its tests pass in `make -C core test-be TEST_BE_FILTER=<test file>`, `make -C core
check-gen` is clean and `make -C core test` stays green.

8. PS1-only choices in the core: there are about 173 `DOOMO_PLATFORM_PS1`
   conditionals in 81 files (`grep -rn 'DOOMO_PLATFORM_PS1\b' core`). Most are
   about the 320x240 screen or the 2 MB RAM, and the Saturn wants the same
   choice. S1 lists each one in an appendix of this file with the decision
   (add `|| defined(DOOMO_PLATFORM_SATURN)`, or not) and why.

---

## 12. Toolchain, emulators and CI

**Install (pinned, like the other consoles).** A new stage `saturn` in
`tools/dev_setup.sh`:

```sh
# reads the pin from saturn/tools/jo_pins.env:
#   JO_REPO=https://github.com/johannes-fetz/joengine
#   JO_COMMIT=09fc86a382ba10268eedb190863df598b72c1ad2
#   JO_VERSION=2026.13
sh tools/dev_setup.sh saturn      # -> /opt/joengine (about 640 MB on disk)
```

The stage clones the pinned commit with `--depth 1` into `/opt/joengine`,
checks `jo_engine/jo/core.h` says 2026.13, and runs
`/opt/joengine/Compiler/LINUX/bin/sh-elf-gcc --version`. `saturn/Makefile`
reads `JO_ROOT ?= /opt/joengine`.

**Disc image.** Jo Engine's makefile builds `game.iso` and a BIN/CUE with its
`IP.BIN` (`Compiler/COMMON/IP.BIN`, `ip.S`; game title and version from
`JO_GAME_TITLE`, `JO_GAME_VERSION`). Linux needs `xorriso` or `mkisofs` (check
`jo_engine_makefile` in S0). Output: `saturn/build/doomogachi_saturn.cue` and
`.bin`.

**Emulators (BIOS-free only).** Found in S0: **Ubuntu's `yabause-qt` (0.9.15) with `-nb` (its emulated BIOS)
boots Jo Engine 2026.13 discs** headless under Xvfb. `saturn/tools/run_yabause.sh CUE OUTDIR [SECONDS]` boots a disc
and saves one picture of the 320x240 display per second (Yabause shows it 640x363 at (0,53) in its window: 2x wide,
about 1.5x high). It also sets up, in Yabause's own settings file (group `[0.9.11]` of
`~/.config/yabause/qt/yabause.ini`, in a temporary home): the 4 MB RAM cartridge (`Cartridge\Type=7`;
`SAT_CART=none` for none) and pad 1 on the keyboard (arrows, Return = START, z/x/c = A/B/C, a/s/d = X/Y/Z, q/e = L/R).
`SAT_KEYS="9:Return 12:z"` presses keys at those seconds (xdotool, XTEST). S0 checked all 255 palette swatches of
`saturn/hello` in that picture: every one matches the core's palette exactly. Emulator timing is not console timing,
so key times need slack (the same script reaches a screen a few seconds earlier or later from run to run).

Debug builds turn on Jo Engine's watchdog (`-DJO_CORE_WATCHDOG`, 10 s): when no frame ends, it shows the last PC and
PR of each CPU (look them up in `saturn/game.map`). Its screen is text, which the frame buffer hides, so
`saturn/src/main.c` stops the frame buffer half a second before it fires. Jo's exception screen ("Illegal
instruction", the registers) shows the same way.

The Jo Engine release bundles Windows builds
(SSF, Nova, Kronos, YabaSanshiro, Yabause) and install notes for Mednafen and
Ymir. On Linux CI:

- First choice: a **libretro core with HLE BIOS** in a headless frontend,
  the way the Dreamcast harness runs Flycast (`dc/harness/dcrun.c`, a small
  libretro frontend with a RAM mailbox and PNG shots). Candidates: the
  Yabause libretro core and YabaSanshiro / Kronos libretro cores, built from
  source at a pinned commit (like `dc/harness/build_flycast.sh`), each run
  with its HLE BIOS option. S0 finds which one boots a Jo Engine disc.
- Not usable in CI: Mednafen and Ymir (they need a real BIOS), SSF and Nova
  (Windows only).

**Harness `satrun`.** `saturn/harness/satrun.c`, adapted from `dcrun.c`: load
the core, boot the CUE, play a runner script (the same language as the native
runner, GBA and DC harnesses), press Saturn buttons, read the mailbox, save
PNG shots. `saturn/harness/compare.py` compares shots with the native runner's
320x240 shots (copy of `dc/harness/compare.py`).

**CI job.** `.github/workflows/saturn.yml`, built like `dreamcast.yml`:
on push to main and `dot/*` for `saturn/**`, `core/**`, the workflow file;
plus `workflow_dispatch`. Steps: cache `/opt/joengine` by `JO_COMMIT`, run the
`saturn` stage on a miss, `make -C core test` (fast), `make -C saturn -j4`,
`make -C saturn sizes` (RAM ledger gate), `make -C saturn disc`, build the
pinned libretro core (cached), `make -C saturn boot-test` (boot to title, shot
compare), later `make -C saturn family-test`. Upload the disc and shots as
artifacts. Keep it separate from `ci.yml` so a Saturn failure never blocks
the other consoles.

**xcheck.** Add a Saturn leg to `core/tools/xcheck.sh`: compile every core
source with `sh-elf-gcc -m2 -std=c99 -Wall -Wextra -Werror` when
`/opt/joengine` exists, else print the usual WARNING line.

---

## 13. Roadmap (phases)

Each phase ends with something that runs and a check that proves it.

| Phase | Goal | Done when |
|---|---|---|
| **S0** Toolchain spike | Jo Engine builds a sample here; it boots in a BIOS-free emulator; `saturn/hello` shows the game's palette and font | a PNG of the Jo sample and of `saturn/hello` from the emulator, or a written reason why no BIOS-free emulator boots it |
| **S1** Core on the SH-2 | every core source compiles with `-m2 -Werror`; a stub Saturn platform links; sizes measured; big-endian core tests pass; PS1 conditionals listed | `make -C saturn` links; `make -C core test-be` passes; RAM ledger written; appendix A in this file |
| **S2** First real picture | 2D software path, pad, 30 Hz loop: the title screen and Options on a real Saturn disc | `satrun` boots to the title; shots match the native runner within the gate; 0 late frames on the title |
| **S3a** Development layout (done) | code in work RAM, const data and big buffers in the 4 MB RAM cartridge | the title, then New Game to the first town, in Yabause (done 2026-12-22) |
| **S3b** Disc data and overlays (**no cartridge: done 2026-12-22**) | CD files, overlays (OVL.BIN), LWRAM data blob, pack and Talk banks, no cartridge | New Game to the first town in Yabause with `SAT_CART=none`; no `STUB:` lines (`--assert-no-stubs` equivalent) |
| **S4** Towns | S4a software top-down town; S4b VDP2 floor + VDP1 buildings and residents | town walk scripts pass; S4b matches S4a within the gate and holds 30 fps in the emulator |
| **S5** First person and combat | S5a half-res raycaster on both CPUs; S5b VDP1 walls | breach and combat scripts pass; frame times logged per level |
| **S6** House, concert, studio, pet | S6a reference room; S6b VDP1 room | family and house scripts pass |
| **S7** Audio | S7a tone bridge and SFX; S7b music tier | audio test: tones at the right pitch (FFT check of a captured stream), no underruns |
| **S8** Saves | backup RAM saves, config record, cartridge if present | save, power off, load: same world (fingerprint); full-memory message works |
| **S9** Speed and release | draw list on both CPUs, VDP2 layers for kept backdrops, speed tour at 30 | speed tour table in this file; CI builds the disc; README and ROADMAP updated |

Order: S0, S1, then **S3's memory work before S2's picture** (S1 measured why: the program is 4.5 MB and the boot
image has 991 KB). After S3, S4 to S8 can run side by side on different machines (they touch different `saturn/src`
files; see the file owners in section 15).

---

## 14. Risks

| Risk | Effect | What we do |
|---|---|---|
| The boot image (about 991 KB) is too small for the resident code | does not link | measure in S1; move cold code to LWRAM; more overlay groups; data from CD |
| Big-endian bugs in the core or generated data | wrong pictures, bad saves | big-endian core tests in S1 before any picture work |
| No BIOS-free emulator boots Jo Engine discs headless | no CI boot tests | try 3 libretro cores in S0; if none work, CI builds and size-checks only, and the owner tests by hand |
| Emulator speed differs from a console | false "30 fps" | mark numbers "emulator"; ask the owner for console or Mednafen checks |
| Software 2D too slow at 320x240 | menus under 30 | split rows on both CPUs; VDP2 layers for still parts; VDP2 for fades |
| VDP1 has no Z-buffer and no UV | towns and walls sort badly or warp | follow Jo Engine's guides (`depth_sorting.md`, `texture_perspective.md`); keep the software reference as the gate |
| 32 KB internal backup RAM | big islands cannot be saved | clear message; cartridge support; owner decision |
| Jo Engine changes between versions | build breaks | pin the commit; move the pin on purpose and re-measure |
| PS1 conditionals chosen wrongly for the Saturn | wrong layout or memory blow-up | the appendix A table, reviewed in S1 |
| Other streams change the core while the port grows | Saturn build breaks | the Saturn CI job runs on every core change; xcheck leg |

---

## 15. Handoff: how another assistant can pick up a phase

Read first, in this order: this file; `CLAUDE.md`; `ARCHITECTURE.md` (the core
rules); `core/include/doomo/platform.h` and `plat_ext.h`; `core/native/README.md`
(what each `plat_*` must do); `docs/PS1.md` (the 2 MB port, overlays);
`docs/DREAMCAST.md` and `dc/harness/README.md` (the SH CPU port and the libretro
harness). Then Jo Engine's `Documentation/porting.md` and `memory.md`.

General rules for every phase:

- Work on a branch, one phase per branch. Commit small. Never force-push.
- Before each commit: `make -C core -j8 test` (must end "N passed, 0 failed"),
  `make -C core check-gen`. If the commit touched `core/`, also
  `make -C gba -j8 && make -C gba test && make -C gba sizes` and say whether
  the PS1 margin was measured.
- Update `docs/design/held/status/SATURN.md` (what landed, numbers, what is
  open) and `ROADMAP.md` when a phase finishes.
- Code style: plain C99 for `saturn/src` where possible (Jo Engine headers
  compile as gnu99), fixed tables, no allocation in hot paths.
- Saturn-only files live under `saturn/`. Core changes are additive and listed
  under "Contract changes" in the commit message.

### S0: toolchain spike

Files to create:

- `saturn/tools/jo_pins.env` (the three pins in section 12)
- `saturn/tools/setup_jo.sh` (clone the pinned commit to `$JO_ROOT`, check the
  version, print the compiler version)
- `saturn/hello/main.c`, `saturn/hello/makefile`
- `saturn/README.md` (what is in `saturn/`, how to build, credits: Jo Engine,
  MIT, Johannes Fetz)

Functions: none of the game's. `saturn/hello/main.c` uses `jo_main()`,
`jo_core_init()`, `jo_core_set_screen_resolution(320, 240)`, a 256-colour
palette filled from `doomo_palette` (link `core/src/palette.c` or copy the
table), `jo_vdp2_start_framebuffer(false, palette_id, &pitch)`, then draws a
strip of all 256 colours and one line of text with the core's font
(`core/src/font.c`, `font.h`).

Read: Jo `Samples/demo - minimal`, `demo - software rendering`,
`demo - 8bits tga`; `Documentation/vdp2_memory.md`; `jo/vdp2.h` (search
`jo_vdp2_start_framebuffer`), `jo/palette.h`.

Commands:

```sh
sh saturn/tools/setup_jo.sh                 # JO_ROOT=/opt/joengine by default
cp -r "/opt/joengine/Samples/demo - minimal" /tmp/jo_min
(cd /tmp/jo_min && sed -i 's#\.\./\.\./#/opt/joengine/#' makefile && ./compile.sh)
make -C saturn/hello                        # -> saturn/hello/game.cue
```

Then boot both in the chosen BIOS-free emulator and save a PNG of a frame:
`saturn/tools/run_yabause.sh saturn/hello/game.cue /tmp/hello.png` (needs `apt install genisoimage yabause-qt xvfb
x11-apps imagemagick`).

**S0 result (2026-12-22, done):** `demo - minimal` and `saturn/hello` build with the pinned compiler in about 2 s each
and boot in Yabause 0.9.15 with `-nb`. `saturn/hello` draws all 256 palette swatches and the font into the NBG0 8bpp
frame buffer (`jo_vdp2_start_framebuffer(false, pal.id, &pitch)`, pitch 512); every swatch in the emulator's picture
equals the core's colour (worst difference 0). Note for S2: `jo_palette.data[k]` is colour index k + 1 (index 0 is
the back screen colour), and the frame is drawn in work RAM and copied to VRAM 32 bits at a time.

Checks: both build with no warning; the emulator shows the sample and the
palette strip; the PNG is committed under `docs/img/saturn/` (small); a short
note in `docs/design/held/status/SATURN.md` names the emulator, its version,
and the HLE BIOS option used. If no emulator boots without a BIOS, say so
there and stop.

### S1: core on the SH-2

Files to create:

- `saturn/Makefile` (wraps `$(JO_ROOT)/Compiler/COMMON/jo_engine_makefile`;
  `SRCS` = `$(CORE_SRCS)` from `core/sources.mk` + `saturn/src/*.c`;
  `CCFLAGS += -DDOOMO_PLATFORM_SATURN=1 -I../core/include`; targets `all`,
  `sizes`, `disc`, `clean`)
- `saturn/src/main.c` (`jo_main`, `plat_init_hw`, the frame callback)
- `saturn/src/plat_stub.c` (every `plat_*` the link asks for, doing nothing
  safe; copy the list from `dc/src/plat_stub.c` and the linker's errors)
- `saturn/tools/ram_ledger.py` (reads `game.map`; prints and gates the
  numbers of section 6)
- `core/Makefile`: target `test-be` (big-endian cross build + QEMU)
- `core/tools/xcheck.sh`: the Saturn leg
- this file: "Appendix A: PS1 conditionals and the Saturn"

Functions to implement (stubs that compile): all `REQUIRED` ones the linker
reports. Declarations: `core/include/doomo/platform.h` (lines in section 4),
`plat_ext.h`, `game.h`. Signatures to copy exactly from those headers, for
example:

```c
int  plat_screen_w(void);                                   /* platform.h 28 */
int  plat_screen_h(void);                                   /* platform.h 29 */
void plat_begin_frame(void);                                /* platform.h 30 */
void plat_end_frame(void);                                  /* platform.h 31 */
uint32_t plat_entropy(void);                                /* platform.h 412 */
uint32_t plat_ticks(void);                                  /* platform.h 413 */
void     plat_log(const char *msg);                         /* platform.h 414 */
const char *plat_name(void);                                /* platform.h 416 */
```

Contract changes (additive): `DOOMO_PLATFORM_SATURN` in the `input.h` lists
(section 10), `PAD_SATURN`; and the PS1 conditionals appendix A decides.

Read: Jo `Documentation/porting.md` (sections 1-2), `memory.md` (all);
`Compiler/COMMON/jo_engine_makefile` (the variables at the top: `JO_MINIMAL`,
`JO_FRAMERATE`, `JO_COMPILE_WITH_*`, `JO_LOW_WORK_RAM_FOR_MALLOC`,
`JO_COMPILE_WITH_LOW_WORK_RAM_CODE`); `core/sources.mk`; `dc/Makefile` (how
the DC port builds the core with its own flags).

Commands:

```sh
make -C saturn -j4                          # links game.elf, writes game.map
python3 /opt/joengine/Compiler/COMMON/jo_map_report.py saturn/build/game.map
make -C saturn sizes                        # ram_ledger.py
make -C core test-be                        # big-endian core tests under QEMU
sh core/tools/xcheck.sh                     # all legs, Saturn included
```

Checks: the link succeeds (or the size report says exactly what is over);
`test-be` ends "N passed, 0 failed"; `resident_fingerprint` equal on both
byte orders; the ledger table is in `status/SATURN.md`; GBA sizes and core
tests unchanged.

**S1 result (2026-12-22, done).** What was built, and what it found:

- `saturn/Makefile`: Jo Engine's makefile does the link and the disc; the core is compiled into `saturn/build/core`
  (-Os, like the PS1) and linked as objects. `saturn/src`: `main.c` (boot, the 30 Hz loop), `fb.c` (palette to colour
  RAM, the 320x240 8bpp frame copied to the VDP2 NBG0 bitmap), `pad.c` (section 10's mapping), `plat_saturn.c` (the
  2D calls as the native platform draws them, saves and sound as clean placeholders), `views.c` (the native
  reference `plat_overworld` and `plat_view3d`, unchanged). The core's weak defaults cover every other `plat_*`: the
  link reports no undefined symbol.
- **The core builds in its PS1 configuration** (`-DDOOMO_PLATFORM_PS1=1 -DDOOMO_PLATFORM_SATURN=1`). Appendix A.
- `core/native/native.h`: `NAT_MAX_W` / `NAT_MAX_H` can be set smaller by a console build (the host is unchanged).
- `core/tools/xcheck.sh` has a Saturn leg (Jo's sh-elf-gcc, `-m2`, `-Werror`): **all 450 core files compile**.
- `make -C saturn measure` links with Jo's linker script minus its size check and prints the RAM ledger
  (`saturn/tools/ram_ledger.py`). `make -C saturn` (the disc) stops with Jo's "Program too big" until S3.
- `make -C core test-be`: the unit tests on a big-endian CPU (s390x under QEMU). Results in section 11.

The RAM ledger on main at S1 (everything resident, nothing packed yet):

| Section | Size |
|---|---|
| `.text` (code) | 1,452 KB |
| `.rodata` (const data) | 2,382 KB |
| `.data` | 1 KB |
| `.bss` | 640 KB |
| Jo Engine work area | 77 KB |
| **total** | **4,552 KB, over the 991 KB of high work RAM by 3,561 KB** |

Biggest const data: `art_data` 817 KB, `part_icons_data` 303 KB, `roster_data` 135 KB, `lang_tab_es` 126 KB, the
town and level maps about 30 KB each (about 300 KB), `sfx_data` 47 KB, `furn_data` 47 KB. Biggest RAM: the engine and
the Saturn layer about 376 KB together (link-time-optimised, so not split by file in the map; the 75 KB frame and the
raycaster's tables are in it), `town` 88 KB, `ui_raster` 35 KB, `map` 32 KB.

What S3 must do with these numbers (the PS1 does the same, see `docs/PS1.md`): the art, maps, part icons and SFX as
packed disc data (`DOOMO_PACKED_ART`, `DOOMO_PACKED_MAPS`, `DOOMO_ICONS_RLE`, `DOOMO_PARTS_VM`, `DOOMO_SFX_ON_DISC`;
the Saturn's sound RAM can hold what the PS1 keeps in SPU RAM), the scene code in overlay groups
(`DOOMO_OVERLAYS`), the Spanish table on the disc, and the low work RAM for the packed data and the cold code.

### S2: first real picture

Files to create:

- `saturn/src/fb.c`, `fb.h` (the 8bpp frame in high work RAM; copy to VDP2 at
  the end of the frame)
- `saturn/src/gfx2d.c` (2D calls; start from `core/native/plat_native.c`)
- `saturn/src/pad.c` (Saturn pad to `BTN_*`, section 10)
- `saturn/src/timer.c` (`plat_ticks`, frame timing, late frames)
- `saturn/src/mailbox.c`, `saturn/harness/sat_mailbox.h` (for the harness)
- `saturn/harness/satrun.c`, `Makefile`, `build_core.sh`, `compare.py`
  (from `dc/harness/`)

Functions to implement (platform.h): `plat_clear` (34), `plat_rect` (35),
`plat_shade_rect` (38), `plat_line` (39), `plat_text` (42), `plat_text_outline`
(49), `plat_image` (54), `plat_checker` (62), `plat_figure_obj` (72),
`plat_stage_obj_begin`, `plat_stage_obj`, `plat_stage_bake`, `plat_stage_mini`
(86-96), `plat_panel_begin`, `plat_panel_end`, `plat_panel_hole`,
`plat_panel_solid` (134-142), `plat_image_xform` (328), `plat_post_offset`,
`plat_post_scale`, `plat_post_blend`, `plat_post_iris` (339-342),
`plat_pal_lerp` (345), `plat_begin_frame`, `plat_end_frame`. Keep
`plat_view3d`, `plat_overworld`, `plat_room` as stubs that fill the viewport.

Read: `core/native/README.md` (semantics), `core/native/plat_native.c`,
`panel.c`, `stage_native.c`; Jo `jo/vdp2.h` (`jo_vdp2_start_framebuffer`,
remarks on 32-bit writes and the B bus), `jo/core.h` (`jo_core_split_rows`,
`jo_core_get_late_frame_count`), `jo/input.h`; samples `demo - software
rendering`, `demo - gamepad`, `demo - benchmark`.

Commands:

```sh
make -C saturn -j4 disc
make -C saturn/harness && make -C saturn/harness core   # satrun + pinned libretro core
saturn/harness/build/satrun --cue saturn/build/doomogachi_saturn.cue \
    --script core/tests/scripts/fp_title.txt --shots /tmp/sat_shots
make -C core runner && core/build/runner --w 320 --h 240 \
    --script core/tests/scripts/fp_title.txt --shots /tmp/nat_shots
python3 saturn/harness/compare.py /tmp/sat_shots /tmp/nat_shots
```

Checks: the title (`fp_title.txt`, `title_clarity.txt`) and Options
(`pause_options.txt`) screens match the native runner (same gate as
the DC's ui-compare, known differences listed in
`saturn/harness/known_diffs.tsv` with reasons); 0 late frames on the title;
button names say A/B/C/X/Y/Z.

### S3: disc data and overlays

**S3a is done** (2026-12-22): `saturn/saturn.ld`, `saturn/src/regions.c`, `saturn/tools/objcopy_boot.sh`, the
cartridge and keyboard set-up in `saturn/tools/run_yabause.sh` (section 6, "S3a as built"; section 12). Check it:

```sh
make -C saturn -j4
SAT_KEYS="9:Return 12:z 15:z 18:z 21:z 24:z 27:z 30:z 33:z 36:z 39:z 42:z 45:z 48:z 51:z" \
    sh saturn/tools/run_yabause.sh saturn/game.cue /tmp/sat 60
# /tmp/sat/s00.png .. last.png: loading, title, menu, New story, the opening scenes, chapter card, bus, hero pick,
# HaHaland with the first goal ("Say hi to Mayor Giggs at the Fountain")
```

**S3b** (next) takes the cartridge away. **First part done (2026-12-22): the story text** (`cd/TEXT.BIN`,
`saturn/src/txtload.c`, `textpack.py --bin-be`; 359 KB out of the cartridge; same run in Yabause). What is left in
`CART.BIN`, measured from `saturn/game.map` (KB): generated art 816, maps 362, part icons 328, roster 135, languages
126, SFX 47, furniture 47, part scripts 22, music 17, then small tables. The PS1 already reads each of the big ones
from its disc (`ps1/tools/packart.py`, `packmaps.py`, the icons' RLE, `sfxbin.py`). Order for the Saturn:

1. **Maps** (362 KB): **done 2026-12-22** the PS1's way: `ps1/tools/packmaps.py` LZ-packs each map's cells (single
   bytes, the same on every CPU), `saturn/src/packmaps.c` decodes them into the live map when it loads. CART.BIN
   2.07 -> 1.73 MB. (The PS1 keeps them packed in RAM, not on the disc; the Saturn can do the same once the cartridge
   goes.)
2. **Part icons, SFX, roster, languages**: the same pattern, each with its PS1 tool. Part icons **done 2026-12-22**:
   `DOOMO_ICONS_RLE=1` in `SAT_DEFS` (a core switch the PS1 uses; `test_part_icons.c` checks the packed icons unpack to
   the raw ones, also on the big-endian test CPU): CART.BIN 1.73 -> 1.54 MB.
3. **Art** (816 KB): **done 2026-12-22** with a CPU-side cache (`saturn/src/artcache.c`): packed by the PS1's `packart.py`, the three pixel arrays at virtual addresses (`saturn.ld`), and every software reader asks `sat_art_pix()` / `NAT_PIX()` (`core/native/native.h`, identity on other builds) for the decoded frame. Before that, the plan was: `packart.py` works because the PS1 never reads texture pixels
   on the CPU (its GPU caches decode a frame on a miss), while the Saturn's picture is still the native software
   renderer, which reads every texel from `doomo_art_*`. So the art leaves the cartridge together with S4 / S5's VDP1
   texture caches (decode a frame into VDP1 VRAM on a miss, like the PS1's `vram.c`), or with a CPU-side frame cache
   that the native renderer asks for each frame it draws.

Files to create:

- `saturn/src/cdfile.c` (open, read at offset, read whole, on `jo_fs_*`)
- `saturn/src/overlay.c` (from `ps1/src/overlay.c`: header, group table,
  load into the LWRAM slot, `jo_cpu_cache_purge()`)
- `saturn/saturn_ovl.ld` (the `OVERLAY` slot in LWRAM, `NOCROSSREFS`, the
  `EXTERN()` list for LTO)
- `saturn/src/packdisc.c`, `saturn/src/talkdisc.c` (from `ps1/src/`)
- `saturn/src/datablob.c` (loads the LWRAM const-data file at boot)
- `saturn/tools/` wrappers for `ps1/tools/ovl_plan.py`, `ovl_pack.py`,
  `packart.py` with an SH-2 / big-endian option
- the disc file list in `saturn/Makefile` (`cd/` directory)

Functions (plat_ext.h): `plat_features` (65), `plat_scene_scratch` (183),
`plat_loading` (211), `plat_busy`, `plat_busy_step` (227-228),
`plat_pack_blob`, `plat_pack_read` (290-291), `plat_mslot_buf`,
`plat_mslot_script_buf` (295-299), `plat_talk_load`, `plat_talk_read`,
`plat_talk_image` (314-318).

Read: `docs/PS1.md` sections on overlays and RAM (search "overlay", "OVL"),
`ps1/src/overlay.c`, `ps1/tools/ovl_plan.py`, `ps1/tools/test_ovl_guard.py`;
Jo `Documentation/memory.md` section 4, `streaming.md`, `jo/fs.h`.

One SH-2 difference for `ovl_plan.py` (checked 2026-12-22 with the host's `readelf -r -W` on `saturn/build/core`
objects, which reads SH relocations fine): on MIPS a call is `R_MIPS_26` and an address taken is `HI16/LO16/32`, so
the plan tells them apart. On the SH-2 both are `R_SH_DIR32` in the literal pool of `.text` (`mov.l @(lit), rN; jsr
@rN` for a call; the same literal when code stores a function's address). A first, safe rule for a Saturn
`ovl_plan`: a `R_SH_DIR32` to a code section from a `.data` / `.rodata` section is an escape (resident, as on the
PS1); from `.text` it is a call **unless** the same function also appears as a stored value (check the code that
writes it: the callbacks the PS1 plan lists in `GUARDED` and `HOLD`). Gate it the PS1's way: a guard test that
fails when an overlay function's address reaches resident data. Start with the groups saturn.ld already places in
the high work RAM (studio, weld, concert, cook, exorcism, fish, dream, cutscene, levels, grumbleguts, family, arena,
workshop): the slot can be in the high work RAM, where those families sit today.

Commands: `make -C saturn -j4 disc`; `satrun` with
`core/tests/scripts/story_newgame_hero.txt` to the first town; `make -C saturn sizes`.

Checks: New Game reaches Story with no `STUB:` lines and no overlay errors, with `SAT_CART=none`;
the ledger stays inside section 6; an overlay guard test like
`ps1/tools/test_ovl_guard.py` passes. Overlay slots must be in work RAM (Yabause runs no code from the cartridge).

### S4: towns

Files: `saturn/src/overworld.c` (S4a: from `core/native/overworld.c`);
then `saturn/src/town_vdp.c`, `town_vdp.h` (S4b: RBG0 floor, VDP1 walls,
roofs, sprites).

Functions: `plat_overworld(const DoomoOverworldView *v)` (platform.h 225; the
struct is at lines 210-224); `plat_overworld_edge_follow` (plat_ext.h 68) if
needed.

Read: `core/native/README.md` (overworld semantics); `ps1/src/overworld.c`,
`dc/src/overworld.c`, `ps2/src/ref_overworld.c` (the polygon towns);
`core/include/doomo/ow_roof.h`, `town_camera.h`, `surface_light.h`;
`docs/ROOFS.md`, `docs/PARK_LIGHT_AND_LANDMARKS.md`; Jo `demo - mode7`,
`demo - vdp2 plane`, `demo - 3D map`, `Documentation/depth_sorting.md`,
`coordinates_3d.md`.

Checks: town walk scripts pass on `satrun`; S4b compared with S4a by
`compare.py` (gate set in the phase, written in `status/SATURN.md`);
frame times per town logged; 30 fps in the emulator or the gap written down.

### S5: first person and combat

Files: `saturn/src/view3d_soft.c` (S5a: `core/native/raycast.c` at half
resolution, rows through `jo_core_split_rows()`, NBG0 zoom 2x); then
`saturn/src/view3d_vdp1.c` (S5b).

Functions: `plat_view3d(const DoomoView3D *v)` (platform.h 208; struct
158-185; billboards 146-152).

Read: `core/native/raycast.c` and its README section; `dc/src/view3d.c` and
`docs/DREAMCAST.md` section 9 (a polygon version of the same view and its
parity gate); `ps1/src/view3d.c`, `r3d.c`; Jo `demo - first person shooter`,
`demo - 3D fog`, `demo - 3D dynamic lights`, `Documentation/texture_perspective.md`,
`lighting.md`; `jo/vdp2.h` NBG0 zoom (`jo_vdp2_zoom_nbg0_fixed()`).

Checks: the seven breach scripts and the combat scripts pass; parity with the
native raycaster at full size (S5a gate: same picture scaled; S5b gate like
`make -C dc v3d-test`); frame times per level.

### S6: house, concert, studio, pet

Files: `saturn/src/room.c` (S6a reference; S6b VDP1 quads).

Functions: `plat_room(const DoomoRoomView *v)` (platform.h 406; struct
358-405), `plat_room_ui_opaque` (408), `plat_room_project` (plat_ext.h 326).

Read: `ps1/src/room.c`, `dc/src/room.c`, `core/src/room_ref.c`; `docs/HOUSING.md`,
`docs/STUDIO.md`, `docs/HOUSEHOLD_PLAY.md`.

Checks: house and family scripts pass (`home_visit` and the family list the DC
uses, `dc/tests/`); concert and studio scripts pass with sound on.

### S7: audio

Files: `saturn/src/audio.c` (tones, samples, reverb), `saturn/tools/sfxbin.py`,
`saturn/tools/waves.py` (the single-cycle waveforms), later
`saturn/src/musvoice.c`.

Functions: `plat_tone` (platform.h 232), `plat_reverb` (236), `plat_sample`
(239); later `plat_audio_caps` (259), `plat_music_plan` (260), `plat_voice`
(261), `plat_audio_bus` (262), `plat_audio_fx` (263), `plat_music_stall` (264),
`plat_tape_*` (265-268), `plat_sample_ex` (269), `plat_irq_save` /
`plat_irq_restore` (271-272); `plat_tone_pan`, `plat_tone_name`
(plat_ext.h 402-406).

Read: platform.h lines 226-275; `core/src/plat_weak_music.c`;
`docs/AUDIO.md`; `docs/design/music/SPEC.md` section 9.4; `ps1/src/spu.c`,
`dc/src/audio.c`, `mixer.c`, `musvoice.c`; Jo `jo/audio.h`, samples
`demo - audio`, `demo - audio reverb`, `demo - tracker music`.

Checks: a harness audio capture (the libretro core's audio callback into a
WAV) of the title tune; pitch within a few cents of the core's frequencies
(FFT); no underruns over a 60-second run.

### S8: saves

Files: `saturn/src/backup.c`.

Functions: `plat_save_write`, `plat_save_read`, `plat_save_erase`
(platform.h 283-285), `plat_save_scratch` (297), `plat_save_stream_begin`,
`plat_save_stream_write`, `plat_save_stream_end`, `plat_save_read_at`
(313-316), `plat_config_read`, `plat_config_write` (plat_ext.h 83-84).

Read: `core/include/doomo/save.h`, `save_budget.h`; `dc/src/vmusave.c`,
`vmucard.c` (write, verify, replace); `ps1/src/memcard.c`; Jo `jo/backup.h`,
`demo - backup`.

Checks: save, restart the emulator, load: the world fingerprint is the same;
a full backup memory shows the core's "could not save" card and the old save
stays; the config record survives a restart.

### S9: speed and release

Files: `saturn/src/drawlist.c` (record and split rasterising), VDP2 layer use
for kept backdrops (`plat_stage_*`, `plat_panel_*`), the speed tour script
list.

Read: section 7; `docs/TIMING.md`, `docs/CI_SLOWFRAMES.md`; the DC speed tour
(`dc/harness/speed2.sh`).

Checks: the speed tour table in this file (windows at 30 / under 30, worst
frame); CI `saturn.yml` builds the disc and runs the boot and family tests;
`README.md` names the Saturn port; `ROADMAP.md` entry.

**Where S9 stands (2026-12-23).** The draw list is in `saturn/src/plat_saturn.c` (section 7a), not a file of its
own. The speed tour so far, measured in Yabause 0.9.15 with `make SAT_FPS=1 SAT_SCRIPT=...` (frames a second the
frame line shows over a second; an emulator, so a console may differ either way):

| Stretch | Script | fps | What limits it |
|---|---|---|---|
| Title | `fp_title` | 27 to 30 | the parade's figures |
| HaHaland, bus stop | `home_visit`, `story_ch1` | 25 to 30 | the town's raised blocks and residents (both CPUs) |
| HaHaland, plaza | `story_ch1` | 19 to 25 | the same, more blocks in view |
| Night festival | `story_chapters` | 20 | the night tint over the town (both CPUs) |
| House rooms | `home_visit`, `home_rooms` | 27 to 30 | the pieces (the shell is kept on NBG1) |
| Entering a room | `home_visit` | 13 for a second | the second of the walk in, with the fade and the room's first frame (the shell drawn and copied); then 30 |
| Concert show | `concert_band` | 19.5 | the game's own work (`gm` 15 to 30 ms) and the stage |
| Concert results | `concert_band` | 10 to 13 | five screens of rects a frame |
| Cooking | `cooking` | 24 to 30 | the striped kitchen's rects |
| Vape Cellar (3D) | `levels2_vape_cellar` | 16 to 20 | the 3D view's quads (both CPUs) |
| Plushie Factory (3D) | `levels2_factory` | 14 to 19 | the same, more quads |

CI: `.github/workflows/saturn.yml` (2026-12-23) fetches Jo Engine at the pin (`tools/setup_jo.sh`, cached by its
commit), builds the disc and the RAM ledger, builds the chapter 1 script disc, and keeps the disc for 14 days. It is a
build check only: no BIOS and no emulator run there. Not done yet: kept backdrops on a VDP2 layer (`plat_stage_*`, `plat_panel_*`), the residents as VDP1 sprites (S4b: the town's
sprites cost 1 to 3 ms of a 35 ms frame, so it waits behind the rest).

### File owners inside `saturn/` (for parallel work after S3)

| Phase | Owns |
|---|---|
| S4 | `src/overworld.c`, `src/town_vdp.*` |
| S5 | `src/view3d_*.c` |
| S6 | `src/room.c` |
| S7 | `src/audio.c`, `src/musvoice.c`, `tools/sfxbin.py`, `tools/waves.py` |
| S8 | `src/backup.c` |
| shared (change with care, say so in status) | `src/main.c`, `src/gfx2d.c`, `src/fb.*`, `Makefile`, `saturn_ovl.ld` |

---

## 16. Questions for the owner

1. **Real timings.** Can you run test discs on a Saturn (or in Mednafen with
   your own BIOS) and send frame-time screenshots? CI can only use BIOS-free
   emulators, whose speed is not the console's.
2. **RAM cartridge.** Should the game require the 1 MB / 4 MB RAM cartridge,
   support it when present, or ignore it? The plan assumes "not required".
3. **Big saves.** Inside the console there is 32 KB of backup memory for all
   games. Should large islands need a backup cartridge, or should the Saturn
   cap the island size?
4. **Buttons.** Is A = confirm, B = back, C = SELECT, Z = R2 right for you?
5. **PAL.** NTSC only for now, or PAL (50 Hz) too?
6. **Hoof.** This plan is the first game only. Should the sequel follow later?
7. **Look.** The first pictures are the same 320x240 frames as the PS1. Do you
   want Saturn-only touches later (VDP2 skies, transparent water, coloured
   lights from the new Jo Engine 3D pipeline)?

---

## Appendix A: PS1 conditionals and the Saturn

**Decision (S1):** the Saturn compiles the core with `DOOMO_PLATFORM_PS1` defined as well as
`DOOMO_PLATFORM_SATURN`. The core has 173 PS1 conditionals in 81 files. Nearly all of them trim content or tables to fit
the PS1's 2 MB, or pick the 320x240 layouts, and the Saturn has the same 2 MB and the same screen. Taking the PS1's side
of every one keeps the Saturn's content equal to the PS1's, and needs no edit in 81 files that other streams own.

Measured effect: with the PS1 configuration the link is 4,552 KB; without it, 5,627 KB.

Known exceptions, where a Saturn check must come first (`#if defined(DOOMO_PLATFORM_SATURN)` before the PS1 one):

| Where | Why | When |
|---|---|---|
| `core/src/input.c` `input_pad()`, `pad_names` | **done 2026-12-22:** `PAD_SATURN` (C = SELECT, Z = R2, no L2), with rows in `core/src/fp_options.c` (`help_controls`, `help_turn`, `help_camera`), `lib_help.c` (the buttons page), `tips.c` (a tip's SELECT says C), `combat_card.c` (`CC_SEL` "C") and `core/native/runner_main.c` (`--pad saturn`). The new pad does not exist in a GBA build (`input.h`), so the GBA's bytes are unchanged; the host tests that loop over every pad cover it | S2 |
| `core/include/doomo/save_budget.h`, `save.h` | the PS1's card budgets; the Saturn's backup RAM is smaller (section 9) | S8 |
| `core/include/doomo/talk.h`, `song.h`, `song_ext.h` | sizes picked for the PS1's SPU and RAM; keep them unless S7 measures otherwise | S7 |
| `core/src/overworld.c` `build_billboards()` | **done 2026-12-23:** the props' prefilter margins. The PS1's suit its 3D town; the Saturn draws the native top-down town at four units a pixel, so it takes the native and PS2 margins (with the PS1's, a tree just below the screen lost its top) | S4 |
| anything that calls PS1-only platform hooks | none found: the link of S1 has no undefined symbol | - |

The core's own PS1 build compiles the core without `-Werror` (the PS1 configuration has unused-variable warnings),
so `saturn/Makefile` does too; `xcheck.sh`'s Saturn leg keeps `-Werror` on the plain Saturn configuration.
