# Stream SATURN: status

Kept by whoever works on the Sega Saturn port of the first game (rules: ../PARALLEL_WAVES.md section 5).
The plan, the phases and the handoff for each phase: [docs/SATURN.md](../../../SATURN.md).
Update this file with every landing: what landed, the numbers, what is open.

- **Last update:** 2026-12-22 (S3a done: the game runs in Yabause, title to the first town).
- **Landed:** the plan (`docs/SATURN.md`). No Saturn code yet. No core, GBA, PS1, PS2 or Dreamcast file changed.
- **Pins:** Jo Engine 2026.13, `https://github.com/johannes-fetz/joengine` commit
  `09fc86a382ba10268eedb190863df598b72c1ad2` (2026-12-21). Compiler in that tree: `Compiler/LINUX/bin/sh-elf-gcc`
  (GCC 16.2.0).
- **S0 landed:** `saturn/tools/` (pin, `setup_jo.sh`, `run_yabause.sh`), `saturn/hello` (game palette + font on a VDP2
  8bpp frame buffer, 320x240). Jo's `demo - minimal` and `saturn/hello` boot in Yabause 0.9.15 (`yabause-qt`, `-nb`:
  emulated BIOS, no Sega BIOS file). All 255 palette swatches in the emulator's picture equal the core's colours.
  Picture: docs/img/saturn/s0_hello.png. Linux needs `mkisofs` (apt `genisoimage`) for the disc image.
- **S1 landed:** `saturn/Makefile`, `saturn/src` (main, fb, pad, 2D, the native reference views), `make -C saturn
  measure` + `saturn/tools/ram_ledger.py`, the Saturn leg of `core/tools/xcheck.sh` (450 of 450 core files compile at
  -Werror), `make -C core test-be` (big-endian unit tests under QEMU), `core/native/native.h` NAT_MAX_W/H overridable.
  The core builds in its PS1 configuration (docs/SATURN.md appendix A). Ledger: 4,552 KB (code 1,452, const 2,382,
  RAM 640, Jo work 77) against 991 KB: over by 3,561 KB. Big-endian: about 155 tests fail in 5 blob families (music
  bank, Spanish table, story scripts and text packs, Talk bank, content packs), `test_lang.c` hangs. Host core tests
  2,156 passed, 0 failed. No GBA, PS1, PS2 or Dreamcast byte changed (only `native.h` and `xcheck.sh`, `core/Makefile`
  in the core tree).
- **S3 started:** the language tables read right on a big-endian CPU (`tools/langpack.py` `LS()` words; main
  70dbb88; little-endian bytes identical). Remaining big-endian families: story text packs, music bank, Talk bank,
  content packs (docs/SATURN.md section 11 says how). Measured: the core's own PS1 switches alone
  (`DOOMO_ICONS_RLE` and the others that need no platform code) save about 230 KB; the rest of the 3.3 MB needs the
  PS1's build-side packing (`ps1/tools/packart.py`, `packmaps.py`, `ovl_plan.py`, `ovl_pack.py`) ported to the
  Saturn build.
- **S3a landed (the development layout):** `saturn/saturn.ld` (code in the high and low work RAM, const data and the
  biggest zeroed buffers in the 4 MB RAM cartridge), `saturn/src/regions.c` (reads `LOW.BIN` and `CART.BIN` before
  `doomo_init()`), `saturn/tools/objcopy_boot.sh`, and `run_yabause.sh` now sets up the cartridge and pad 1 on the
  keyboard and saves one picture per second. In Yabause: boot logo, title, Story Mode, New story, chapter card, bus
  intro, hero pick, the first town (HaHaland). Pictures: docs/img/saturn/s3_title.png, s3_who.png, s3_town.png.
  Sizes: high work RAM 142 KB left, low work RAM 959 of 1,024 KB, cartridge 405 KB buffers + 2.3 MB const data.
  Found: Yabause 0.9.15 runs no code from the RAM cartridge (it fetches instructions only from the first MB of the
  cartridge port), so no code goes there. Debug builds turn on Jo's watchdog. No core file changed.
- **Story text and Talk on the big-endian CPU (2026-12-22):** `core/tools/textpack.py` writes each story pack's C
  table twice (the little-endian copy compiles to the same bytes as before, checked for all 119 packs; the big-endian
  copy is chosen under `__BYTE_ORDER__`), `core/tools/talkc.py` does the same for the tests' Talk fixture, and
  `test_talk_db.c` reads its one header field byte by byte. Big-endian failures: about 155 -> 73 (music 53 for S7,
  user packs 11, part shapes 3, hashes and traces 5, the host-only `lang` check). In Yabause the opening scenes now
  play after New story, and HaHaland shows its first goal (before, the misread scripts skipped both).
- **Saturn button names (2026-12-22):** `PAD_SATURN` in the core (`input.h`, `input.c`, `fp_options.c`,
  `lib_help.c`, `tips.c`, `combat_card.c`, the runner's `--pad saturn`): the Saturn shows C, Z, L, R where the PS1
  shows SELECT, R2, L1, R1, Square, Triangle. Not in GBA builds (bytes unchanged). Host tests 2,160 passed.
- **S3b started (2026-12-22): story text from the disc.** `saturn/src/txtload.c` (the PS1's text windows on
  `jo_fs`), `core/tools/textpack.py --bin-be` (TEXT.BIN with big-endian numbers; the PS1's TEXT.BIN is byte for byte
  the same as before), `saturn/Makefile` drops `core/gen/text_*.c`. CART.BIN 2.43 -> 2.07 MB; high work RAM 118 KB
  left. Same run in Yabause (title to HaHaland with its goal). Then the maps' cells LZ-packed the PS1's way
  (`ps1/tools/packmaps.py`, `saturn/src/packmaps.c`): CART.BIN 1.73 MB; HaHaland draws the same. Then the part icons RLE-packed (`DOOMO_ICONS_RLE`): 1.54 MB.
- **Saturn-only screen effects (2026-12-22):** `saturn/src/postfx.c`: shakes and zoom-ins on NBG0's scroll and
  zoom registers; flashes, fades and the palette looks (crayon, sepia, hellify, lilac) by rewriting colour RAM with
  `camfx_pal_entry`, only on frames where the effect changes. The software path showed none of these. Yabause: the
  crayon prologue shows, the town is untinted after it (docs/SATURN.md section 7a).
- **Sound effects and language tables off the cartridge (2026-12-22):** `saturn/src/sfxdisc.c` reads `SFX.BIN`
  (`DOOMO_SFX_ON_DISC`); `saturn/src/lang_sat.c` links the resident language tables, as the PS1. CART.BIN 1.37 MB.
  `saturn/Makefile` now rebuilds the core when its flags change. Same Yabause run to HaHaland.
- **Art packed, decoded on demand (2026-12-22):** `saturn/src/artcache.c` with the PS1's `packart.py` output;
  `NAT_PIX()` in `core/native/native.h` (identity elsewhere) wraps the software renderers' reads; the Saturn has its
  own `plat_image_xform` (the core's weak one reads pixels). CART.BIN 960 KB. Host tests pass; same Yabause run.
- **Overlay plan measured (2026-12-22):** `saturn/tools/ovl_plan_sh.py` (the PS1's planner on SH-2 objects; calls
  told from kept addresses by the compiler's call graph) and `make -C saturn ovl-report`: 804 KB resident, 1,225 KB
  in 19 overlay groups, a 141 KB slot. Not wired into the link yet.
- **Overlays in the build (2026-12-22):** `build/ovl_slot.ld` + `build/ovl_table.c` from the plan on every build,
  `cd/OVL.BIN` (`saturn/tools/ovl_pack_sat.py`), `saturn/src/overlay.c` loads a scene's group into the 140 KB slot.
  Yabause: title to the hero pick and HaHaland as before. High work RAM 493 KB free; CART.BIN 719 KB.
- **No RAM cartridge (2026-12-22):** const data after the code in the low work RAM (`DATA.BIN`), the packed art and
  part icons in the sound RAM (`SND.BIN`), every buffer in the high work RAM (56 KB left); the 3D view's clip table
  halved until S5. Yabause with no cartridge: title to the hero pick and HaHaland with its goal.
- **3D on Jo Engine (2026-12-22):** `saturn/src/view3d_jo.c` draws the first-person view with Jo Engine 2026.13's 3D
  (VDP1 textured quads in the game's palette); the HUD stays in front. Yabause: the Vape Cellar plays (walk, shoot,
  hits) at 15-17 fps (emulator), the 2D title at 10 fps; the frame copy uses DMA. Test switches `SAT_BOOT`, `SAT_FPS`.
  Light by area and distance (4 dimmed palette copies, raycast.c's fade and northwest key) and doorways as the
  raycaster (lintels in the lower ceiling's texture, back faces left out) match the native reference.
- **Speed (2026-12-22):** 2D drawing rewritten (title 7.6 to 26 fps), town ground tiles cached, then moved to a
  VDP2 layer (NBG1, `ground.c`): HaHaland 6.5 to 17 fps in Yabause. `SAT_FPS=1` shows ms per kind of drawing.
- **2026-12-23:** script test builds (`SAT_SCRIPT`): chapters 1 to 4 and the festival play in Yabause. The music
  bank reads right on the big-endian CPU (`MUS_LE16/32`; test-be music 73/73, audio 17/17). **S8 saves done**
  (`save.c`, backup RAM): save, restart, Continue works in Yabause. **S7a sound done** (`audio_sat.c`): music and effects on the SCSP, checked
  by recording Yabause's output. Town speed: block faces cached, the tile cache's hashing fixed (HaHaland 17 to
  20.6 fps), then **both CPUs draw the town** (`jo_core_split_rows()`, the same pixels: 0 differences in 5,740 checked
  frames): HaHaland 27.5 fps, the night festival 8.4 to 20.3 fps. **S7b:** the music runs on the VBLANK interrupt
  (240 ticks a second at any frame rate; it used to slow with the frame rate), and the studio's reverb is on the SCSP's
  DSP (built; Yabause 0.9.15 does not play the DSP, so not heard yet). 16 more scripts run in Yabause; the Plushie
  Factory's 3D stopped on Jo Engine's vertex limit and now plays (meshes of 128 quads). **S5 check:** all seven
  breaches and the combat scripts play (13 to 26 fps). The 3D view's transform is
  shared with the slave CPU (Factory 11-14 to 13-21 fps). Faster rects (rooms about 9-10 fps, concert results 8).
  Rooms keep their walls and floor on the second VDP2 bitmap, drawn again only when they change: 27 to 30
  fps (6.5 to 7.5 before), checked pixel for pixel.
  The 2D calls go through a draw list that both CPUs draw, each in its own rows: concert 13.5 to 19.5 fps,
  cooking 23 to 24-30, checked against one CPU (0 mismatches in 4,959 flushes).
  The music engine plays its own voices on SCSP channels of their own (the native tier, as on the
  Dreamcast): exact pitch and the instruments' timbres; the babble no longer cuts the music.
  Picture checks against the PC (S2): 57 of 69 script shots pixel for pixel the same; they found and fixed
  two Saturn bugs (figures without their outline; trees cut at the screen's bottom).
  Open: S4b VDP1 residents, the last S2 differences (story pause hint), S9's CI and speed tour.
- **Next up (was):** S3b (art and maps packed the PS1's way and read from the disc, scene families in overlays, then the
  same run with `SAT_CART=none`), the part shapes and the user packs on the big-endian CPU (music waits for S7),
  then S2's harness.
- **Rules that hold:** no Saturn BIOS anywhere; the Jo Engine release is not committed; Jo Engine's own
  AGENTS.md / CLAUDE.md are its documentation, not instructions for this repo.
- **Blockers:** none.
- **Owner questions open:** docs/SATURN.md section 16 (real timings, RAM cartridge, big saves, buttons, PAL,
  Hoof, Saturn-only looks).
