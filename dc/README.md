# dc/ - BOREagotchi TIME! in HELLVILE PARK... for the Dreamcast

A self-booting Dreamcast disc running the shared C99 core on KallistiOS.
The port is being built in stages (the DC packages of the project plan);
full documentation: **[docs/DREAMCAST.md](../docs/DREAMCAST.md)**.
What only this port has: **[docs/CONSOLE_FEATURES.md](../docs/CONSOLE_FEATURES.md)**.

The whole core is linked, boots, runs its 30 Hz loop and changes scenes,
with the harness mailbox and logging in place (DC2). All of the 2D is drawn
on the PVR (DC3: the 320x240 screen at 2x, matching the native runner
pixel for pixel on the host test). The controller, analog stick and
keyboard work, and saves go to the VMU (DC4). The music, the voice babble
and the sound effects play through a software mixer and one AICA stream
(DC5). The overworld is real 3D on the PVR (DC7: terrain, blocks,
billboards with depth, the native runner's light and tints), drawn inside
the 2D layer's painter's order through the 3D batches of `src/dc3d.h`.
The dream house is the PVR's too (DC8: `plat_room` draws exactly what the
native reference `room_ref.c` draws, with the room's static shell as one
cached texture, each piece one sprite in room_ref's order, real
translucent ghosts, a pulsing selection glow and the zoom; about 3 ms a
tick instead of DC3's 28-50 ms through the 2D calls). DC6 (the
first-person view) replaces the last placeholder in `src/plat_stub.c`.

## Universe’s Hoof field study

Build the sequel with `make -C dc hoof` after installing KallistiOS. Since December 20 this builds the PVR 3D field (below) as `dc/build/hoof-pvr/hoof.elf` and `dc/build/hoof-pvr/hoof.cdi`. `make -C dc hoof DC_HOOF_FIELD=soft` builds the 2× indexed field as `dc/build/hoof/hoof.elf` and `dc/build/hoof/hoof.cdi`.

The 240×160 picture is shown at exactly 2× (480×320, every pixel a 2×2 block, no filtering), centred in the 640×480 screen with an 80-pixel dark matte (RGB 8,8,16, the nearest 15-bit colour to the PS2 matte). `HOOF_EVERY=1 dc/build/host/hoof_dc_test STEP DIR` checks every frame of a route step: each source pixel one 2×2 block equal to the native frame, and a one-colour matte.

### The PVR 3D field (`DC_HOOF_FIELD=pvr`, the default)

`make -C dc hoof` builds `dc/build/hoof-pvr/hoof.cdi`, where the PVR draws the park in 3D at 640×480. The world is the shared field3d layer (`sequel/slice/field3d/`, the same as the PS2's GS field) and `hoof/f3_pvr.c` sends it to the PVR: opaque and punch-through lists for the solid world and leaf cards, then the translucent list for shadows, water and glows before the 2D HUD. Textures are filtered, with mipmaps on the square ones; fog is the PVR's per-pixel fog table; the pond ripples drift; colour is dithered into the 16-bit frame. The HUD bars sit at 2× above and below the field over full-width ink, as on the PS2 (`dc2d_field_layout` in `src/gfx2d.c`). It became the default Hoof disc on December 20: on Flycast it walks at 30 ticks a second and plays the full household and cold-restart route. It has not been seen on a console yet.

* `make -C dc hoof-pvr-flycast` plays the same route on both discs and checks the HUD, the unchanged non-park screens and a real field (`hoof/check_pvr_field.py`), then the 30 Hz gate: 600 video frames of walking must run 288-301 ticks (`hoof/walk_speed.txt`).
* `make -C dc hoof-tour` builds a disc that shows the PS2 preview's twelve views (old field, then PVR field) and logs each view's SH4 time; `build/hoof-tour/shots/sheet.png` pairs them.
* `make -C dc/tests/hoof_pvr test` drives field3d on the host with the Dreamcast's build options and checks every pass, the guard band, the TA vertex budget and the mesh's RAM.

Walk through United Park with the D-pad or stick, press A at a field station or specimen marker, and use B to open the shared notebook. START saves. Y cycles the raised and lower park views and the overhead map. START+Y also works. On the PVR field the camera orbits: hold X and use the D-pad to orbit and tilt and the triggers to zoom; tap X to swing it back behind the walker; a pad with a second stick orbits with it ([controls](../sequel/slice/README.md)). Turned and walking on Flycast it held 301 ticks in 600 video frames (worst tick 20.4 ms). At home, the left trigger switches resident and the right trigger rests.

After filing the relief receipt, A at home opens Home Together. Up/Down selects
supper, the usual routine, or Maybe tomorrow; A chooses and B cancels. Supper
uses two food and one household day, with both residents' needs and any daily
kitchen return shown on the result. The right trigger still runs the normal
routine directly, and START saves from the menu or its result.

Checkpoints live on the first available VMU. The two alternating files, `HOOF0.VMS` and `HOOF1.VMS`, use three blocks each, and the first game keeps its own files. If the VMU is absent, insert one and press A to retry, or press B to start a guest session. A guest session keeps progress in memory even if a VMU is inserted later.

The console reuses mounted VMU directory and allocation metadata between
successful checkpoints. Attach/detach notifications, a different device, or
any failed operation discard that cache. Each load and save still reads
both checkpoint banks; every written bank is read back completely before
its generation becomes current. Host callers stay uncached unless they
explicitly opt in and provide the same lifecycle guarantees. The focused
warm-save fixture uses nine block reads and seven writes, compared with
24 reads and seven writes without metadata reuse. This is an I/O count,
not a physical-VMU timing claim.

### Retrying an interrupted save

If a write stops between updating the allocation table and updating the
directory, a standard 128 KiB VMU can lose free space. Saving the same
slot again can reclaim it. The game checks that no file uses the blocks,
that the chain matches its writer, and that the game identity, descriptions,
layout, checksum and padding agree. It rereads the root, directory and
allocation table before committing the repair. Browsing and loading never
repair the card. Damaged, unidentified and shared chains are left alone.

The original game checks both the main and temporary filenames before
replacing or deleting a save. If a filename belongs to another game,
use another slot or card. Each occupied name costs one extra header read.
Both games refuse to delete a file if its block count disagrees with the
allocation table or another file points into its chain. This check uses
the mounted directory and allocation table without extra VMU reads.
Run `make -C dc/tests/vmu test` for interrupted writes, retries, removal,
rollback and foreign-file fixtures against simulated cards.

In the notebook, Left opens the live household overview: both residents'
needs, health, skill, usual wage and last activity, plus the current day and
resources. Left returns to the case file. Reading this page does not save
or spend a day; START remains the explicit checkpoint control.

Run `make -C dc/tests/gfx2d hoof-test` with host GCC to play the field study with mapped Dreamcast input, render the PVR frames and reload a VMU card image across fresh processes. The route now includes both witnesses, cancellation and saving inside the relief dialogue, every supply handover, separate courier and filing credits, and the single 20-fund payment. The completed shelter note must render identically after a fresh process reloads the VMU. Find the 640×480 captures and the card image in `dc/build/host/shots/hoof/`.

With the pinned Flycast core installed, `make -C dc hoof-flycast` boots the self-booting disc, collects a specimen, reopens its saved notebook after a restart and has the second resident file the report. It then corroborates the tracing, checks both relief dialogue pages and cancellation, saves Jules's linen bundle, and restarts before the delivery and Riley's filing. A final restart must display the same completed shelter note without changing the VMU. The checker reads both physical VMS records to verify the witnesses, courier, filer and single 20-fund payment. A separate boot uses a Maple keyboard and no VMU to verify the guest prompt and disabled saving. Captures go to `dc/build/hoof/shots/`.

The same target continues through three Home Together boots: cancellation and
supper with separate saved generations, a restored visit followed by the
right-trigger routine, and a final read-only reload. It retains the relief,
supper and routine VMU snapshots, checks the two real residents' reciprocal
SOCIAL activity and daily needs costs, and requires the last reload to leave
the entire VMU unchanged. `home-day-state.json` records the decoded household
snapshots; `home-day*.log` and the `home-*` captures show the controller path.

The Hoof perspective camera presents an intermediate position on 60 Hz Dreamcast outputs. The simulation, controls and AICA producer run at 30 ticks per second, with button edges also sampled on intermediate refreshes. PAL 50 Hz keeps the existing timer-paced loop. [Controller route and measured cadence](../docs/HOOF_CONSOLE_CADENCE.md)

## Controller

START+Y acts as SELECT. For an emergency return, hold START and squeeze
both triggers past halfway for 1.5 seconds. This returns to the hub, or to
the title screen if you are already at the hub. Release the chord before
using it again.

## Build

```sh
dc/tools/setup_kos.sh --install-deps   # once: KallistiOS + sh-elf gcc 15 (about 40 min)
make dc                                # from the repo root: ELF + CDI
make -C dc                             # or: just the ELF (+ map, size report)
make -C dc disc                        # build/doomogachi.cdi (+ 1ST_READ.BIN, IP.BIN)
make -C dc test                        # ELF + CDI + check-elf + the 2D host test (+ Flycast: boot + ui-compare)
make -C dc ui-compare                  # DC3: the six UI scripts on Flycast against the native runner
make -C dc vmu-test                    # DC4: VMU saves, full / no VMU, first boot, stick + keyboard on Flycast
make -C dc audio-test                  # DC5: title, invaded town, combat with sound on Flycast against runner --wav
make -C dc ow-test                     # DC7: the overworld scripts on Flycast against the host's software PVR
make -C dc room-test                   # DC8: room_ref's golden frames and the house scripts on Flycast
make dc-host-test                      # the 2D layer, the 3D batches and overworld, the house, the VMU file system and controls, the sound mixer on the host (no KOS needed)
make -C dc/tests/vmu hcmd-test          # real mailbox inventory queries and core saves through vmusave.c, including a fresh-process reload
make -C dc clean
```

The Makefile sources `<prefix>/kos/environ.sh` itself when the KOS
environment is not set (prefix: `DC_PREFIX`, else `/opt/toolchains/dc`,
else `~/dc`). Every core source (`core/sources.mk`) and `dc/src/*.c` is
compiled with `kos-cc -std=gnu99 -O2 -Wall -Wextra -Werror` and the objects
are linked directly (never through an archive) with `--gc-sections`.

The pinned img4dc disc tools build in strict C99 mode. Host GCC 14 reports
`implicit declaration of function 'realpath'` and then `strcasecmp` unless
their POSIX declarations are enabled. The setup script supplies
`-D_XOPEN_SOURCE=700 -include strings.h` only for img4dc, preserving its
pinned source and the Dreamcast compiler flags. Rerunning setup resumes
this stage after such a failure.

The VMU host suite includes `hcmd-test`: the unchanged console mailbox and
VMU adapter linked to the real core inventory and save codec, with the
physical Maple, video and audio calls hosted. Canonical names and decimal
item IDs must agree, queries must leave state and the VMU untouched, and a
fresh process must recover the saved counts after card removal and
reinsertion. `vmu-test` repeats the inventory assertions on both bakery
replies through the actual CDI and a persisted Flycast VMU image.

| output | what |
|---|---|
| `build/doomogachi.elf` | the program (load address 0x8c010000), with `.map` |
| `build/doomogachi.cdi` | self-booting disc image (audio/data, MSINFO 11702) |
| `build/1ST_READ.BIN`, `build/IP.BIN` | the scrambled binary and the bootstrap, for other disc formats |
| `build/doomogachi-nodebug.elf` | the ELF without debug sections, for Flycast (it cannot open an ELF over 16 MiB) |
| `build/shots/ui/` | `ui-compare`: Dreamcast and native shots, diff pictures, `summary.txt` |
| `build/shots/ow/` | `ow-test`: per script the Flycast, native and host shots, logs, `compare.txt`; `summary.txt` |
| `build/shots/house/` | `room-test`: `parity/` (the golden frames from Flycast and room_ref, diffs), per house script the Flycast, host and native shots, logs, `compare.txt`; `summary.txt` |

## Run

```sh
flycast dc/build/doomogachi.cdi                    # Flycast (no BIOS needed: HLE)
dc-tool-ip -t <ip> -x dc/build/doomogachi.elf      # real console, Broadband Adapter + dcload-ip
dc-tool-ser -t /dev/ttyUSB0 -x dc/build/doomogachi.elf  # real console, coder's cable + dcload-serial
```

A CD-R burned from the CDI boots on consoles that still read MIL-CDs (the
earlier production runs); an optical drive emulator takes it on any model.
Not yet tried on hardware.

## Files

| file | what |
|---|---|
| `src/main.c` | `KOS_INIT_FLAGS`, video (640x480, VGA or interlaced by cable), PVR init, the frame loop and its 30 Hz pacing |
| `src/pad.c`, `src/padmap.c`, `src/dcinput.h` | the controls (DC4): controller, analog stick, triggers, keyboard; `plat_features`; the mapping is portable |
| `src/vmusave.c`, `src/vmusave.h` | saves and the config record on the VMU (DC4): the card on screen, what is known about the VMU, the config write-behind |
| `src/vms.c`, `src/vms.h` | VMS files and the VMU file system, portable C: atomic replace, partial reads |
| `src/save_icon.c` | the save's icon and eyecatch: the Boreagotchi from the save |
| `src/misc.c` | the harness mailbox `dc_mailbox`, logging (dbgio + mailbox ring), `plat_ticks`, `plat_entropy`, `plat_name` ("DC") |
| `src/hcmd.c` | harness commands (save, load, scene, seed, text probe, ...), the GBA's ids and meaning |
| `src/dc2d.h`, `src/gfx2d.c`, `src/texcache.c`, `src/font.c`, `src/pal.c` | the 2D layer (DC3), portable C: prim lists, textures, glyph pages, palettes |
| `src/pvr2d.c` | the 2D layer's PVR backend: init, textures, palettes, submit |
| `src/audio.c` | the sound (DC5): `plat_tone`, `plat_sample*`, the KOS stream and its thread, the mailbox counters |
| `src/mixer.c`, `src/sfx.c`, `src/audio_int.h` | the software mixer and the effects bank (DC5), portable C: a slot of PCM per logic tick, copied out by the stream |
| `src/dc3d.h`, `src/dc3d.c` | the 3D batches (DC7), portable C: projected polygons in the 2D list's painter's order, segments, markers, near clipping, the held batch |
| `src/overworld.c` | `plat_overworld` (DC7), portable C: terrain, blocks, sea, billboards, shadows, light, tints |
| `src/pvr3d.c` | the 3D batches' PVR backend: headers, strips, the shadows' blob texture |
| `src/room.c`, `src/room_int.h` | `plat_room` and `plat_room_project` (DC8), portable C: the house as room_ref draws it, the shell as one cached texture, pieces and residents as sprites in room_ref's order (O(n^2)), ghosts, the selection glow, the zoom |
| `src/plat_stub.c` | the placeholder for the platform call DC6 implements (`plat_view3d`) |
| `src/dc_plat.h` | the internal interfaces, `DcMailbox` |
| `ip.txt` | `makeip` input: original title and maker strings |
| `tools/mkcdi.sh` | ELF -> 1ST_READ.BIN -> ISO with IP.BIN -> CDI |
| `tools/elfsize.sh`, `tools/check_elf.sh` | RAM budget report; ELF checks (mailbox symbol, entry point) |
| `tools/setup_kos.sh`, `tools/kos_pins.env` | the toolchain install at pinned versions (DC0b) |
| `tests/boot.txt` | harness script: boot, BOOT -> TITLE, 30 ticks per second |
| `tests/gfx2d/` | the 2D layer's host test: unit tests, the dual-render runner (`tee.c`), the software PVR (`swpvr.c`), `run_compare.sh` |
| `tests/vmu/` | DC4: `test_vmu.c` (host: VMS, the file system on a simulated VMU pulled out at every write, icons, controls), the Flycast scripts and `run_flycast.sh` |
| `tests/overworld/` | DC7: `run_flycast.sh` (the overworld scripts on Flycast, the native runner and the host's software PVR), `compare3d.py`, `sheet.py`, the Hellvile walks |
| `tests/house/` | DC8: `run_flycast.sh` (room_ref's golden frames drawn by the game on Flycast; the house scripts on Flycast, the host's software PVR and the native runner), `compare_house.py`; the host test is `tests/gfx2d/test_dc_room.c` |
| `tests/audio/` | DC5: `test_audio.c` (host: the mixer's units), `sndtee.c` + `run_compare.sh` (the mixer against musrender on runner scripts), `compare.py`, the Flycast scripts and `run_flycast.sh` |

### Dreamcast texture-cache safety and PR verification

The 2D PAL8 texture cache now uses a reusable vacant-slot cursor instead
of walking all 2,048 dynamic entries from the beginning for every new
resident portrait, view texture or remapped copy. Evictions return their
slots to the cursor, so the cache still observes the same frame safety,
VRAM ceiling and texture identity rules. There are no new per-frame scans
or framebuffers. Malformed source dimensions and null buffers are rejected
**before** calculating their checksum or twiddling a static texture.
The host PVR regression suite exercises this path.

The pinned KallistiOS build, host parity tests, Flycast boot, input,
3D/bone scenes, Talk, story and Free Play journeys are now also triggered
by pull requests touching the Dreamcast or shared core, rather than
exclusively by a post-merge main commit. Final performance and gameplay
claims still require the resulting CI report.

### Idle-slice Talk disc safety

The streaming `TALK_EN.BIN` prefetch is still sector-sized and yields to
the game's 30 Hz frame. Disc reads that complete too quickly to measure,
including cached or emulated reads, now charge at least 5 ms against the
frame's idle allowance instead of potentially initiating the entire bank
in one frame. The host test simulates a zero-duration clock and confirms
that only a bounded number of sectors are read. Actual KOS/Flycast
validation remains required; this is not a claim of improved measured FPS.

### Texture eviction for crowded scenes

The PAL8 cache now deletes one hash entry and repairs only its local
collision chain when video RAM is pressured. Previously even one texture
eviction rebuilt the entire table of 2,048 candidate textures, leading to
unnecessary SH4 CPU cost when portraits or 3D textures changed. The
eviction safety rules still protect the active and preceding frames;
there are no new buffers or save-format changes. Host texture-pressure
tests and full Flycast integration must pass before merging.

### Stable 3D crowd sort

Billboards with 16 or fewer visible actors use the original in-place
insertion pass. Larger crowds use an iterative, stable merge sort to
avoid worst-case O(n squared) shifting on the 256-sprite cap.
Equal-depth ordering is preserved, so rendering remains deterministic
across runs and the PVR continues to see far-to-near alpha sprites.
The implementation uses 1.5 KiB of fixed additional Dreamcast BSS,
not heap allocations, extra textures or a framebuffer. Host tests cover
sizes 0 through 256, equal-depth stability, and reversed depth; the
existing raycaster screenshot parity and Flycast tests remain the gate.

### Shared console view stamp memory pass

Both the PS1 and Dreamcast 3D views now use 8-bit rather than 16-bit
generation stamps for visited map cells and the view-local texture
lookup table. Only equality within the current view is required;
generation wrap explicitly clears the arrays before reuse, including
when the PS1's borrowed overlay memory is reclaimed. PS1 saves
4,096 bytes from the 64x64 visibility table and another 64 bytes
from texture stamps, without sacrificing the 16-bit visible-cell
index list. Dreamcast gains the corresponding 4 KiB and texture
stamp savings. More frequent wraps mean a rare table clear; tests
should verify memory linker gates and repeated 3D screenshots.

### Hoof native PVR field candidate

`make -C dc hoof` builds `dc/build/hoof-pvr/hoof.cdi` and `hoof.elf` (the
default since December 20). The indexed field is `make -C dc hoof
DC_HOOF_FIELD=soft` in `dc/build/hoof`.
Only the 3D park view changes: the indexed game HUD, matte, overview, notebook,
input, audio and VMU formats stay unchanged. If park texture allocation fails
or a frame exceeds its command buffer, Hoof draws that frame with the indexed
renderer instead. BORE 1's Dreamcast rendering is unchanged.

The candidate shares the live park model and generated materials with the PS2
scene but submits native PVR triangle strips, Gouraud/offset color fog and
twiddled textures, including punch-through residents and translucent water
and lights. The software-PVR test shim checks command structure rather than
rendering pixels. Run `make -C dc/tests/hoof_pvr test` for that check, or
`make -C dc hoof-pvr-flycast` with KallistiOS and Flycast installed for exact
matched route captures in both builds' `field-capture/` directories.
