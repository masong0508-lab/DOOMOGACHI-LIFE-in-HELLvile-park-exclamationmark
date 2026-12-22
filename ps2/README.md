# BOREagotchi TIME! in HELLVILE PARK... — PlayStation 2 Deluxe (PS2-0)

The shared-game ISO boots the portable core in Play! and reaches Story using
the Qt virtual controller. The independent diagnostic ELFs remain available
for renderer and startup checks. The ISO also includes disc-backed Talk,
SPU2 audio and journaled memory-card saves. The clock and the pressure
throw are this port's own: [console features](../docs/CONSOLE_FEATURES.md).

The controller gate compares the same unmodified ISO with and without input.
It checks the ISO checksum, capture times and input schedule before comparing
the frames. The full PCSX2 and physical-console walkthroughs remain open.
[Play! controller evidence](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/44965048660)

## Perspective towns and PS2 field scenery

In Hellvile Park, enter Story and walk from the fountain toward a shop or out to the pier. The town uses the same 832-world-unit follow distance as the PlayStation and Dreamcast polygon views. The Emotion Engine projects textured roofs, terrain, wall faces and upright sprites into the 320×240 game surface. A 16-bit depth buffer allows a roof to hide the feet of someone behind it. The camera follows the resident to the shoreline. The Graphics Synthesizer presents the indexed scene and HUD in both supported video modes.

Since December 20 the standard disc draws Story's town in 3D with the
Graphics Synthesizer at 640×480. In Play! a walked town holds 30 game ticks
a second, with about one late refresh every few seconds. This has not been
tried on a PS2 console yet. For the older indexed town, run
`make -C ps2 disc PS2_TOWN=soft`. This writes
`ps2/build/doomogachi_ps2_game_softtown.iso` (`PS2_VIDEO=480p` gives
`ps2/build/doomogachi_ps2_game_480p_softtown.iso`).
The two builds share the same save format.

In the GS build, walk around the plaza fountain, follow the shop awnings
to the houses and visit the pier at dusk. Street lights, windows and
cloud shadows follow the town clock. The GS draws roofs, trees, benches,
lamps and water around the original character art. The HUD stays on the
320×240 grid at 2× scale. If the depth buffer or texture allocation fails,
or a frame needs more texture slots or packet space, the indexed renderer
draws the town for that frame.

Run `make -C ps2 test-town` to check occlusion, viewport clipping, fades,
atlas pressure and HUD transfers against the host GS and DMA mocks.
`make -C ps2 -j4 town-preview` writes nine comparison images under
`ps2/build/town/` with indexed rendering at left and the host GS at right.
Each pair uses the same map, camera and staged cast. These are
renderer tests. Frame times on the host cannot establish PS2 performance.

Hoof's PS2 GS field (the default `hoof_ps2.iso` since Dec 20; `make -C ps2 hoof-disc PS2_FIELD=soft`
writes `hoof_ps2_soft.iso` with the older indexed field) draws the shared 3D field (`../sequel/slice/field3d/`, also used by the
Dreamcast); `src/hoof3d/h3_gif.c` packs its triangle stream into GIF packets. It uses the same chase camera and
the same district as the other builds, at the full 640-pixel width with a 16-bit Z buffer, dithered 16-bit
colour, Gouraud sunlight with ambient occlusion, tiling textures made at boot from the game palette, a sky
with drifting clouds and two ranges of hills, distance fog, soft roof and tree shadows, mirror reflections
in the ponds, and lamp light at dusk. Residents are 2x (Scale2x) billboards with contact shadows. The HUD
bars of the indexed frame sit above and below the field at 2x. On Play! it holds the 30 ticks a second
every screen must hold: one packet per tick, back faces skipped, and a frame that runs late gives up its odd
field. CI plays both discs and reports the GS disc's walking speed. On the GS field the
camera orbits: the right stick or L2/R2 turn it, holding Square makes the D-pad orbit and tilt and L1/R1 zoom,
and a tap of Square or R3 returns it behind the walker ([controls](../sequel/slice/README.md)). The host
preview adds sixteen turned, tilted and zoomed views and the park's four edges (worst 10,005 triangles,
within the 12,000 budget). `make -C ps2 test-hoof` renders eleven views through a
host software GS that reads the real GIF packets and checks them against the triangle and packet budgets;
the previews land in `build/hoof/tests/gs/` (old field left, GS field right).

Before the GS field, Hoof used a dedicated field rasterizer on PS2. The home has a dormer, the bandstand has organ pipes and the west pond has a working waterwheel. Approach the pond along its southern bank to see the paddles turn. The notebook and overhead map retain the same coordinates as the other builds.

## Hoof field study

With PS2SDK and gsKit configured, `make -C ps2 hoof` builds
`ps2/build/hoof_ps2.elf`. `make -C ps2 hoof-disc` packages the same
program for disc boot as `ps2/build/hoof_ps2.iso` using xorriso.
For progressive displays, run `make -C ps2 hoof-disc PS2_VIDEO=480p` to build
`ps2/build/hoof_ps2_480p.iso`. Both video modes use the same memory card records.
`make -C ps2 test-hoof` runs the host GS presentation and card
transport tests with a native C compiler.

Cross enters the district and performs the nearby activity. The D-pad or left
stick walks, Select cycles the raised and lower street views and the overhead map, and Circle opens
the notebook. At home, L1 switches resident and R1 rests. Start saves to the
first memory card. The two 512-byte field records live in
`mc0:/HOOF/FIELDA` and `mc0:/HOOF/FIELDB`. The GS shows the 240×160
picture at exactly 2× (480×320), centred in a dark matte, in both video
modes. Every source pixel is a 2×2 block. The Play! controller check boots
the shipping ISO, walks out of the home station, checks the field image, then
cold-boots the same card and recovers the position and kit.

During Hoof's perspective walk the GS displays a new camera position every NTSC field. Movement and audio update once per two fields. The map retains its pixel-grid movement. [Play! scanout measurements and regression](../docs/HOOF_CONSOLE_CADENCE.md)

## Indexed sprite shadows

`IMG_SHADOW` now shades the existing background through palette level 5,
matching the native renderer, instead of painting an opaque dark-gray block.
Black stays black and colored surfaces retain their palette shading. Transparent
texels, scale clamping, horizontal flip, silhouette foregrounds, the shadow
offset and foreground draw order are unchanged. The renderer clips each
pass to visible source texels and trims partially visible blocks at the
screen edges. Fully visible 1× foregrounds use the
fast path even when they cast a shadow.

The host fixture compares 1,152 image cases at each game resolution. It
covers scales 1–4, out-of-range scales, clipping, all image flags, a zero
silhouette ink and a 37×23 asymmetric portrait. The recording GS fixture
also decodes the DMA chain, transfer bounds and cache range in both modes.
Full campaign, audio, persistent-save and physical-console verification
remain open work for this experimental port.

## Build

Install the [ps2dev toolchain](https://github.com/ps2dev/ps2dev)
with PS2SDK and gsKit. Environment:

```sh
export PS2DEV=/usr/local/ps2dev
export PS2SDK="$PS2DEV/ps2sdk"
export GSKIT="$PS2DEV/gsKit"
export PATH="$PATH:$PS2DEV/bin:$PS2DEV/ee/bin:$PS2SDK/bin"
make -C ps2 -j2
# Gameplay ISO with the generated Talk bank and PS2SDK sound modules.
make -C ps2 -j2 disc
# Progressive-scan image for displays that support PS2 480p.
make -C ps2 -j2 disc PS2_VIDEO=480p
# Optional, if CMake is installed:
# cmake -S ps2 -B ps2/build -DCMAKE_TOOLCHAIN_FILE="$PS2DEV/share/ps2dev.cmake"
# cmake --build ps2/build --parallel
```

ELF: `ps2/build/doomogachi_ps2.elf` (launch on PCSX2 or on homebrew-enabled
PS2 with ps2link/ps2client). The PS2 GitHub workflow compiles that ELF in
the upstream `ps2dev/ps2dev` container and uploads it on success.

The standard `doomogachi_ps2_game.iso` uses a 640×480 interlaced
field-mode frame. `doomogachi_ps2_game_480p.iso` uses 640×480 progressive
scan. Both exactly double each 320×240 source pixel in both directions
with nearest sampling. In 480i each field shows every other frame line,
so each source row appears once in each field. The presenter always picks
the largest whole-number scale that fits the frame and fills the rest
with the matte, so no column or row is thinner than another. GS pixels
are treated as square. On a 4:3 NTSC set a 640-pixel line spans about
8/9 of the full picture width, so the image is about 9% narrower than 4:3.
It applies to the title, interface, overworld,
portraits, rooms, and combat through the same GS presentation path.
Both images use the same memory-card format and 30-tick game loop.
The video mode changes the GS screen buffers, while the compact
texture holds palette indices. The full 320×240 index plane is 75 KiB. The palette
is installed separately. Both games keep one aligned GIF chain and set the destination row through
TRXPOS. A single changed line sends 320 bytes in Hellvile Park or 240 in
Hoof, even in the middle of a GS page. A disjoint update includes the gap
between the outermost changed rows. Held fields reuse the resident image.

At the west inlet, the PS2 field renderer clips the waterwheel reflection
to the projected pond banks. Each paddle kicks up spray and two small waves.
The mill roof, rushes and wheel pins use the same day and evening lighting
as the surrounding park. The field test follows the reflection for an entire
wheel revolution in each light.

## Verified functionality to aim for

- GS: NTSC 640x480 interlaced field mode, double-buffered 2D screen.
- PADMAN: DualShock 2 D-pad; Cross=A, Circle=B, Square=X,
  Triangle=Y, L/R shoulders, triggers, stick clicks, Start/Select;
  clean disconnection handling. The map is validated by a native test
  for every button and all-buttons pressed.
- On-time frames take two display refreshes per logic tick, for a
  nominal 30 Hz simulation. The 480p output holds the finished image
  on the second refresh. The 480i output draws the alternate field
  from the same resident texture.
- Developer diagnostic UI (NOT a substitute for the actual game's
  title/Free Play/Story screens). Press D-pad to change a row,
  Cross or Start to toggle details, Circle to hide, Start+Select to exit.
- Explicit build provenance in artifact; no binaries are claimed until CI
  successfully produces the ELF.

## Remaining console checks

- Exercise card removal, power loss, corruption and full cards in emulation
  and on physical cards. Each slot already uses two CRC-verified files.
- Walk through the menus and both campaigns in PCSX2 and on real hardware.
  The game logic runs at 30 ticks per second.
- Audit written control hints and test additional display options.
  Button icons use blue Cross and pink Circle on menu keycaps. Plain
  captions use the same shapes in the text colour.

## PS2-1 experimental shared-core game (in progress)

`make -C ps2 game` attempts a separate `doomogachi_ps2_game.elf`.
Unlike the PS2-0 debug ELF, it **compiles and links all portable
`core/src` and `core/gen` sources directly** and invokes the actual
`doomo_init()` and `doomo_frame()` at 30 logic ticks per second.
A 320×240 indexed surface combines the shared font, portraits and interface with the PS2 polygon town, first-person height raycaster and room views. The GS samples the resident texture with nearest filtering. The world geometry and transparent resident pixels share one depth-tested town view. The depth buffer occupies 150 KiB of EE memory.

The Story controller and cold-boot save checks exercise ordinary discs in Play!. Physical PS2 performance and the full PCSX2 walkthrough still need independent measurements.

## Fidelity and controller safety

`python3 ps2/tests/check_reference_parity.py` checks the shared first-person raycaster against its native source. `bash ps2/tests/test_town_projection.sh` exercises the shipping PS2 town with real textures under AddressSanitizer and UndefinedBehaviorSanitizer. It checks perspective scaling, transparent sprite edges, roof occlusion, depth order, camera follow at the shore and viewport boundaries.

If PADMAN reports a disconnected controller or an unready pad, the
new EE game loop releases its analog vector as well as its digital
buttons. The core receives the generated left-stick D-pad mask, allowing
its existing analog movement/camera damping to distinguish a stick from
the physical D-pad. Digital-only or short PADMAN replies supply no axes.
On a stable digital reply from a capable DualShock, the game requests
analog mode asynchronously. Temporary on-screen button labels reuse the PS1
DualShock convention (Cross / Circle / Square / Triangle).

## PS2-2 memory-card persistence

The **game** ELF now uses the PS2SDK `libmc` IOP service and the native
`save_game()` / `load_game()` codec. A formatted PlayStation 2 memory card
in port 0 / slot 0 stores two alternating image files for each core save
slot under `/DOOMOGACHI/` (`STORYA`, `STORYB`, `ISLANDA`,
`ISLANDB`). Each file consists of a 16-byte DMS2 generation/length/CRC
header followed by the **unchanged** checksummed DMOO save image.

A new save writes only the older or invalid copy, flushes and closes the
file, then reopens and verifies the entire content before returning success.
A load reads both 16-byte journal headers to choose which generation to
try first. It checks the entire selected payload against the stored CRC,
even for a 48-byte save-menu preview. If that read or checksum fails,
it tries the other generation. With two healthy 512 KiB island saves,
the host libmc test counts 512 payload reads per preview or load, down
from 1,536. Physical-card latency still needs measurement. Missing or
unformatted cards return an error.

The save code uses 1 KiB of aligned IOP transfer scratch, no heap and no
extra framebuffer. No auto-format or deletion of unrelated card content.
Play! verified two Free Play saves, reload after an emulator restart,
and rollback after corrupting the newest generation in a copy of the
test card. The host `save_journal_test` checks CRC, torn-write fallback,
bounds and generation rollover. PS2-6 tracks a formatted card across
successive MCMAN `mcGetInfo` polls and resets the state on removal.
An incomplete `mcSync` poll fails the current operation but preserves the last
confirmed card state. This lets the next successful unchanged-card poll recover
without reinserting the card. The host integration test reproduces that lost
reply, verifies the prior save, then saves and reloads a new generation on the
same inserted card: 101 checks pass. The suite also rejects a write after a
confirmed removal followed by a lost replacement-card insertion notification,
until fresh insertion is confirmed. Completed missing or unformatted media
results still invalidate readiness; the journal's 4,002 checks also pass.
Story persistence, card removal during a write, and console playback
remain part of the release walkthrough.

The transport uses the PS2SDK's IOP open flags for libmc readback and writes.
The host mock enforces those flags and rejects writes through read-only
handles. It checks both save slots, truncated writes, corrupt banks and RPC
reinitialization.

## PS2-3/4/5: SPU2, live Talk disc and GS throughput

The **shared-game** target, `make -C ps2 game`, now builds and links
`audio.c`, `synth.c` and `talkdisc.c`. The audio path generates exactly
735 16-bit stereo PCM frames per 30 Hz game tick at 22050 Hz through
PS2SDK audsrv, with four procedural tone channels and three overlapping
SFX voices. PS2-6 adds actual left/center/right tone routing, -64..64
sample stereo panning, semitone pitch adjustment and priority-aware
replacement of overlapping SFX, without expanding the PCM buffer. The audio renderer advances even when SPU2 is behind, so
skipped audio cannot accelerate or delay the simulation. Where the ROM
provides LIBSD, the game uses it. BIOS-free Play! can use `FREESD.IRX`
from the disc. Load the sound driver before calling audsrv. If audsrv
cannot initialize, the game logs the failure and continues muted.

The disc path exposes the same `TALK_EN.BIN` compiled by
`make -C core talk`; no new or hand-authored substitute language file
is introduced. It reads the ISO file through the SDK filesystem with a
2048-byte aligned block cache behind the core's 256-byte window.
The raw CDVD path could find the directory entry but failed its sector
read in Play!. The actual Talk scene
is now linked, with controller-accessible quick replies, Ask about
their day and a real social-memory ledger. On an ELF boot without the
language disc it does not advertise Talk. Typed entry is off because
this version has no PS2 keyboard backend.

In groups, residents remember the topic they personally answered. A
day-plan reply uses the resident's actual activity and names the place
they are visiting. **Plan a visit** highlights that destination in the
outing picker when the resident can receive an invitation. In Free Play,
meeting a care or item need raised in
Talk earns Helping Paw and its Pigtails reward through the shared
simulation. The existing memory-card format stores the results.

Free Play venue menus offer one meetup choice per available guest. A
confirmed meetup stays with the named resident in Story and Free Play.
In Talk, **Options > Our history > Outing journal** lists completed visits
by date. The PS2 stores up to 1,584 outings per save, about 33 game years
at one outing per week across the island. The journal can jump to the
oldest or newest page. **Options > Life Sim > Elder memory lapses** is
off by default. With it enabled, lapses grow more frequent over time
for affected elders, and a dated journal entry can help them remember.
The archive stays available after Town News rotates.
Talk waits through a full pause after controller input before a resident
starts an idle exchange.

Talk retains two aligned disc sectors in 4 KiB for lookups that alternate
between the language bank's tables and text. The core reads from those
sectors directly and uses smaller transient buffers for untraced replies.

Same-day meetup plans now survive a memory-card save and reload. They
belong to the character who made them, and a guest's saved activity
determines whether they are still there. A used plan still counts toward
the day's invitation limit.

In the earlier PS2-5 build, the 320×240 RGB5551 presentation texture used 150 KiB of EE staging and 160 KiB of page-aligned GS VRAM. Its 512×256 predecessor used 256 KiB in each. gsKit rounds the sampler dimensions independently of the upload.
PCSX2 and hardware remain part of the visual acceptance walkthrough.

For a disc image:

```sh
make -C ps2 disc
# ps2/build/doomogachi_ps2_game.iso
```

This stage requires `xorriso`, Python 3, PS2SDK/gsKit, and the SDK's
`audsrv.irx` and `freesd.irx`. `SYSTEM.CNF`, the built ELF, the
Talk bank and both sound modules go into the ISO root. The original
sound module sources are in [PS2SDK](https://github.com/ps2dev/ps2sdk/tree/master/iop/sound).

GitHub's PS2 workflow now tests the PS2 host controls, audio mixer,
Talk filename security, save-journal rollback and mocked libmc I/O.
The *shared game ELF* is a required step rather than a warning-only
prototype; an attempted disc build verifies all required root assets.
The real PCSX2 acceptance route is in
`ps2/tests/PCSX2_PLAYTHROUGH.md`. No emulator/BIOS is bundled in CI
and a green compile alone is **not** gameplay verification.

## Reproducible PS2 build and BIOS-free emulator test lab

A developer with Docker on Linux can build the real game ELF and ISO with
one command from the repository root:

```sh
sh ps2/tools/build_container.sh
# Output: ps2/build/doomogachi_ps2_game.iso
```

This uses the official `ps2dev/ps2dev:latest` cross-toolchain image,
not the host's compiler. It installs Make, Python and xorriso in the
temporary image, runs the diagnostic and real-game builds, and packages
the disc-side `TALK_EN.BIN`, `AUDSRV.IRX` and `FREESD.IRX`. The
image uses the game's own assets and open-source SDK modules.

### First real emulator attempt (no BIOS required)

Play! is a free open-source emulator with its **own high-level BIOS**
implementation. On Ubuntu/Debian Linux with an X11-capable desktop:

```sh
sudo apt-get install xvfb xauth imagemagick xdotool libgl1-mesa-dri libegl1 libx11-xcb1
mkdir -p /tmp/boregotchi-play
curl --fail --location 'https://purei.org/downloads/play/stable/0.70/Play!-0bd77c19-x86_64.AppImage' \
  -o /tmp/boregotchi-play/Play.AppImage
echo '81568990056a2efb4bbdb267daa18278dd9494b79b8925da373d19a7bcf589ad  /tmp/boregotchi-play/Play.AppImage' | sha256sum -c -
chmod +x /tmp/boregotchi-play/Play.AppImage
(cd /tmp/boregotchi-play && ./Play.AppImage --appimage-extract >/dev/null)
ALSOFT_DRIVERS=null dbus-run-session -- xvfb-run -a -s '-screen 0 1280x720x24' \
  python3 ps2/tools/play_biosfree_smoke.py \
  ps2/build/doomogachi_ps2_game.iso --seconds 35 --software-gl \
  --emulator /tmp/boregotchi-play/squashfs-root/AppRun \
  --emulator-package /tmp/boregotchi-play/Play.AppImage
```

The runner preserves `ps2/build/play-smoke/emulator.log`, the separate
guest `ps2_stdout.txt` / `ps2_stderr.txt`, `boot-1.png`, `boot-2.png`,
`emulator-provenance.json` and `report.json`. Provenance includes the ISO,
launcher and AppImage SHA256, reported emulator version, and the initial
config/input-profile hashes. Each capture uses a new `play-config`
directory; choose another `--out` directory when repeating a run. It
never loads the user's existing settings, card data, or appended logs.
The original-game CI now uses the same pinned release as Hoof, while
retaining its own provenance for every original-game capture. A Flatpak
fallback remains available when `--emulator` / `PLAY_EMULATOR` are unset;
its actual package information and commit are recorded separately.
Headless CI uses the same explicit OpenAL null sink as the Hoof runner;
the host audio-backend setting is recorded. This route does not verify
audible playback or substitute for the separate audio acceptance checks.
On GitHub Actions the `biosfree-play-smoke` job runs **after** the actual
EE game ELF and ISO have succeeded, retrieves that exact ISO, and
uploads these outputs as `doomogachi-ps2-play-biosfree-capture`.

**Interpretation is strict:** a process still running after 35 seconds
and two PNG files only establish that Play! started and presented
windows. They DO NOT establish that the game rendered, that its controls
work, or that Talk, saves and audio are correct. Inspect the PNGs and
video/logic telemetry before calling anything playable. A Play! HLE
incompatibility is not necessarily a game bug.

For deeper gameplay/PS2 fidelity, use PCSX2 with a BIOS dumped from
your **own PS2**, and run the full acceptance walkthrough in
`ps2/tests/PCSX2_PLAYTHROUGH.md`. No external BIOS is ever fetched by
this project. PCSX2 and hardware acceptance are separate from the
BIOS-free smoke job.

The model's temporary terminal may not have Docker/PS2SDK/Play!
installed and may not have outbound network access. In that situation,
the GitHub Actions job is the repeatable remote environment; the
absence of a completed run must be reported rather than presenting
queued actions as tests that already passed.

## PS2-6 portable follow-up checks

The Talk disc host test executes `ps2/src/talkdisc.c` against an isolated
file at the SDK's disc path. It verifies cached blocks, cross-block
reads, bounds checking, short reads, invalid headers, missing media, and
reinitialization after a failed open. The full test is in
`ps2/tests/talkdisc_mock_test.c`. The SPU2 mixer test now exercises
six waveforms, stereo routing, pitched samples, priority stealing and
voice-state bounds. No new audio heap allocations or expanded buffers.

The branch's PS2 build/test jobs may be queued while shared hosted runners
are busy; the workflow cancels superseded PS2 runs for the same branch.
Use emulator or hardware playback to validate SPU2 output and disc reads
in addition to the host tests. Play! verified the English Talk bank with
a resident greeting and the interactive quick-reply menu. Keep the PR
draft through the PCSX2 acceptance walkthrough.

## PS2-7 exact-content GS upload suppression

This earlier PS2-7 implementation compared the indexed frame against the persistent 320×240 RGB5551 staging image. An unchanged frame reuses the resident
texture. A changed frame uploads 150 KiB, down from 256 KiB. At 30
changed frames per second this saves up to 3,180 KiB/s of GIF texture
payload. The compact staging image saves 106 KiB in EE memory and the
page-aligned texture saves 96 KiB in GS VRAM.

The opaque game picture covers the entire progressive frame, so the GS
can draw it without a background clear. Interlaced presentation repaints
only the two matte side bars on both GS buffers. Nearest sampling and the
game viewport sizes stay the same in both modes.

The host test checks packed pixel order, random mutations, identical
frames, and buffer guards. Play! produced pixel-identical viewport
captures for all seven phases of the separate GS texture animation
using the old and new layouts. Measure frame times on the target
console during the PCSX2 and hardware acceptance walkthrough.

The software raycaster reuses floor and ceiling depths by screen row and
advances the wall texture sample with exact integer steps. This removes
repeated divisions from both pixel loops. Distance shading uses a
small table for the current view range. Adjacent cells share projected
edges with their faces and clipping windows. Sky rows are mapped once
per view and billboard rows once per sprite. Native runs matched 906
frame hashes across the Bone levels, general combat, and Hell Breach.

The 60 fps target calls for a new image every refresh during motion,
about 16.7 ms per frame in NTSC modes, with the current gameplay and
audio timing preserved. The current loop still draws at most one new
game image per two refreshes. Measure image updates separately from the
display refresh rate when testing progress toward the target.

### Cadence diagnostic

Build an instrumented game ISO for either output mode:

```sh
make -C ps2 -j2 disc PS2_VIDEO=480i PS2_CADENCE=1
make -C ps2 -j2 disc PS2_VIDEO=480p PS2_CADENCE=1
```

The files are `ps2/build/doomogachi_ps2_game_cadence.iso` and
`ps2/build/doomogachi_ps2_game_480p_cadence.iso`. CI cross-builds both
variants and packages the progressive ISO as
`doomogachi-ps2-game-480p-cadence-iso`. The game loop follows the same
tick, texture upload, and flip schedule. The diagnostic replaces the
framebuffer-hash heartbeat with `PS2_CADENCE` console records every four
EE seconds, for up to 300 records.

Each record includes elapsed EE time, VBLANK-start interrupts, completed
logic ticks, exact changed-texture uploads, GS flips, and progressive
holds. The phase peaks cover input plus core update/draw, audio, frame
preparation (palette conversion and upload calls), GS queue and flip
including sync wait, and the progressive hold wait. `skipped_refreshes`
counts interrupts beyond the first between completed loop boundaries.
If `zero_vblank_iterations` is nonzero, check interrupt delivery and
boundary alignment before interpreting skipped refreshes. A GS flip can
reuse an image, and a changed upload counts GS work. Use an external
capture to measure changed images reaching scanout.

Play! 0.70 sends the guest console to a separate `ps2_stdout.txt` when
`iop.fileio.stdlogging` is enabled. The capture runner enables that option
only in its isolated config. The host's `emulator.log` is kept separately
and is never used as a substitute for guest records. Upstream implementation:
[`Iop_Ioman.cpp` at 0bd77c19](https://github.com/jpd002/Play-/blob/0bd77c19fbbdb83e98988fc5b7944dbeee9eee3e/Source/iop/Iop_Ioman.cpp).
The diagnostic explicitly flushes libc stdout after each record and before
starting the next timed window. Play! also flushes its forwarded stream on
each guest write. Ordinary shipping builds do not gain this diagnostic call.

CI runs the existing 480p diagnostic ISO with `--require-cadence` and
requires at least three complete four-second EE windows after the final
controller input. Already-delivered records and the next window crossing
that input are excluded from the aggregate; every raw record is retained.
With no input, the first complete window is discarded. The parser rejects
incomplete or unterminated records, window resets,
mixed modes, impossible counter relationships, or a reported unavailable
timer. It preserves interrupt gaps, zero-interrupt iterations, each phase
peak and the raw records. These are **rates per emulated EE second**:
neither GS flips nor changed uploads establish changed-image scanout FPS.
Host delivery timestamps are recorded separately at 100 ms polling
intervals, with extra delays possible during captures and button delivery.
They can reveal slow emulation but do not turn the guest timer into a
physical-console benchmark. The ordinary shipping ISO remains a separate
controller/visual run without cadence instrumentation.

For PCSX2 or a homebrew PS2, capture the forwarded EE console as well.
Record the build, mode, scene and emulator speed with the log and use
the [60 fps acceptance walkthrough](tests/PCSX2_PLAYTHROUGH.md#60-fps-acceptance)
for the corresponding video capture.

## PS2-9 compact disc images and low-storage CI artifacts

Three outputs are available from the **same, real game build**:

| Format | How to use | Is it natively playable? |
|---|---|---|
| ISO | Game image for PS2 homebrew loaders, disc tools, Play! and PCSX2 | Yes, subject to successful game/loader testing |
| CHD | Losslessly compressed DVD image for modern PCSX2 and other CHD-enabled emulators | Yes on compatible emulators; not a generic PS2 hardware/OPL format |
| ISO.ZST | High-ratio Zstandard download/backup of the ISO | No. Decompress to ISO first |

The native disc recipe includes `SYSTEM.CNF`, `DOOMOG.ELF`,
`TALK_EN.BIN`, `AUDSRV.IRX` and `FREESD.IRX`. It uses xorriso's -no-pad option by
default so the ISO does not carry the historical 300 KiB trailing pad.
For a physical disc project where extra padding is desirable, use
PS2_ISO_PAD=1. No gameplay resources, Talk words or music are discarded.

### Local build

On Linux, install MAME's chdman (typically mame-tools), zstd and
xorriso alongside the existing PS2SDK/gsKit toolchain:

```sh
make -C ps2 compact
# Native ISO: ps2/build/doomogachi_ps2_game.iso
# Emulator CHD: ps2/build/compact/doomogachi_ps2_game.chd
# Archive: ps2/build/compact/doomogachi_ps2_game.iso.zst
# Verification: ps2/build/compact/manifest.json
#               ps2/build/compact/SHA256SUMS.txt
#               ps2/build/compact/SIZE_REPORT.md
```

The Zstandard level defaults to 15 and can be tuned with
PS2_ZSTD_LEVEL=19 for stronger (slower) compression, or a lower level
for faster turnaround. To compress a prebuilt ISO without rebuilding
the PS2 application:

```sh
python3 ps2/tools/compact_iso.py \
  --iso ps2/build/doomogachi_ps2_game.iso \
  --out-dir ps2/build/compact --zstd-level 15
```

To restore the original bytes:

```sh
chdman extractdvd -i ps2/build/compact/doomogachi_ps2_game.chd -o restored.iso
zstd -d -f -o restored.iso ps2/build/compact/doomogachi_ps2_game.iso.zst
```

Use different output paths if restoring both formats concurrently.
The packager validates the ISO9660 primary volume descriptor and all
required boot/data files before conversion. It then runs chdman verify,
extracts the CHD, decompresses the .iso.zst archive, and compares each
entire restored ISO's length and SHA-256 to the baseline. Any mismatch
stops artifact publication. The manifest reports actual bytes saved;
CHD might save less than Zstandard depending on the generated build.

### GitHub Actions workflow and retention

The existing PS2 EE workflow has a **compact-images** job that
downloads the game ISO produced by the exact same workflow, rather
than rebuilding a different game. It uploads compact files, SHA256SUMS
and a size comparison for **14 days**. The temporary uncompressed ISO
artifact remains available for **3 days** so that the Play! boot job
can still retrieve it. GitHub's upload step disables redundant ZIP
recompression of CHD and Zstandard files.

The independent **PS2 compact-image packaging tests** workflow runs
real chdman and zstd against a synthetic ISO fixture, checking the
complete round trip, required disc files and failure paths. This
host-side test can run even if the EE compiler is unavailable. It does
not claim that the synthetic ELF is executable or that the real game
has passed emulator testing. The release gate is still an actual
cross-compiled game ISO and successful Play!/PCSX2 walkthrough.


## PS2-10: disc ELF size and actual Play! visual evidence

The unstripped game ELF contains DWARF debugging information. Previously
all of that metadata was copied to the ISO, inflating downloads without
adding gameplay content. Now the `disc` target builds a second ELF using
PS2DEV's MIPS strip tool with `--strip-debug`. The original unstripped
`build/doomogachi_ps2_game.elf` stays available for debugging; only the
smaller `build/doomogachi_ps2_disc.elf` becomes `DOOMOG.ELF` in the
ISO. `ps2/tools/check_disc_elf.py` compares the original and compact
ELFs' **entry points and every byte in every loadable program segment**.
Any change to actual loaded code/data, or a stripping run that fails to
reduce size, halts packaging rather than shipping an unverified image.
This is an on-disc storage reduction, not a reduction in running RAM.

A review of the earlier Play! screenshots (run 44950195103) revealed
that although the emulator loaded DOOMOG.ELF and its process survived
35 seconds, the entire game viewport was black at both 12 and 35
seconds. The previous capture was only a process-liveness pass, **not a
rendering success**. The optional EE-console heartbeat was also absent
from the emulator log (possibly not forwarded by Play!), so gameplay
execution remains unverified. The new capture gate computes visible
pixel coverage inside the game viewport using ImageMagick, excluding
the emulator's menu/status bars, and rejects two black frames. Its
failure still uploads both screenshots, the log and JSON evidence.

You can repeat the visual check against captures using:

```sh
python3 ps2/tools/check_play_frames.py \\
  ps2/build/play-smoke/boot-1.png ps2/build/play-smoke/boot-2.png
```

Only a successful newly built disc and a visible gameplay screenshot
may clear the visual boot gate; an actual playable release also requires
controller, Talk, sound, memory-card persistence and scene traversal.


## PS2-11 graphics-first startup and PCSX2 visual verification

The PS2 shared game's startup now creates the GS video context and
presents a four-color loading/progress screen *before* initiating SIF RPC,
memory card, disc, audio, and controller services. Graphics setup and
gameplay use 16-bit CT16 GS display buffers to preserve VRAM alongside
the presentation texture. The progress bar advances between optional
IOP init stages, making a frozen dependency easier to locate in a real
emulator. This is not a fake main-menu replacement and the real shared
core still supplies all gameplay and scenes. The host
`ps2/tests/test_boot_order.py` guards the startup ordering.

The previous BIOS-free Play! builds opened but displayed black
screens in both the game and hardware diagnostics. Its hosted runner
now records `glxinfo -B` and forces llvmpipe/Mesa software OpenGL in
the pinned Play! emulator, to distinguish software-GL/Xvfb rendering trouble
from a bug in the EE game. The capture gate still **fails** on a black
viewport, preserving its images and error log.

For the more accurate PS2 compatibility target, on **Linux** with
an official PCSX2 installation, a locally configured BIOS dumped from
your own PS2, ImageMagick and X11/Xvfb:

```sh
python3 ps2/tools/pcsx2_visual_check.py \
  ps2/build/doomogachi_ps2_game.iso --seconds 45
```

The runner captures two frames, records the source ISO SHA-256,
the console log, image brightness diagnostics and a JSON report under
`ps2/build/pcsx2-smoke/`. It does not bundle/download any BIOS.
A non-black screenshot only verifies that pixels appeared, and can
still be the BIOS/settings UI. **It is not permission to declare the game
playable:** finish the actual PCSX2 playthrough checklist for controls,
Talk, SPU2 audio, saves surviving an emulator restart, menus, and 3D.

## PS2 population / lifetime profile (candidate)

The linked game ELF from 795e636 (artifact 15244678535) was downloaded and
inspected with readelf/nm: the sole PT_LOAD occupies 7,416,392 bytes, starts
at 0x00100000 and ends at 0x00812a48. The remaining address range up to
32 MiB is 25,089,464 bytes (23.93 MiB), NOT measured free runtime heap.
The town symbol is 89,504 bytes, the 1,000 resident records are 76,000
bytes, and the old full-save scratch is 104,704 bytes. Runtime gsKit heap,
stack, IOP and SPU2 allocations are separate unknowns. The EE audit now
reports exact linked-image usage and requires 8 MiB static headroom.

This candidate retains 1,000 resident IDs (500 per district), 2,048
relationship edges and the existing 20 household slots. Ten-bit IDs in
news, visits, links and events and the 1,024-resident save codec limit
prevent simply increasing the town array; the player and household IDs
also occupy that namespace. A future population migration needs new IDs,
map/home addressing, migration, save and simulation scheduling tests.

The PS2-only Talk memory rises from 48 to 240 recent rich records, with
the existing byte-count wire layout. The independent optional THST v1
chunk stores first and latest actual completed spoken-session dates and
a saturating conversation count for 1,021 person IDs, aggregated across
playable avatars. It costs at most 12,256 bytes resident RAM and 14,296
raw save bytes. It is sparse on card, cleared on new islands and on ID
reuse, and displayed in Talk > Our history. It is not a conversation
transcript or a permanent memorial for deleted residents. Old saves
without THST load with no invented history. The host codec test covers
1,021 IDs, 1,000+ game years, the maximum 32-bit day, malformed rows and
ID reuse. Legacy outing/event/grave dates are still 16-bit; 336-day
calendar years put their cutoff near 195 years. Town-wide aging and a
long-dated event archive are separate future work.

Story and island slot caps are now 256 KiB / 512 KiB on PS2 only. The
shared budget meter uses the same caps. Default whole-image scratch
becomes 547,072 bytes, versus 104,704 before; the two journal generations
of both max-size slots take 1.5 MiB plus headers and filesystem overhead.
No larger GBA/PS1/Dreamcast buffers or wire IDs. Existing smaller saves
still load; expanded saves/history are PS2-only and must not be assumed
portable to smaller ports. Physical-card free space and real full-save
latency still need checking. The host libmc tests exercise max-size
writes, reboot readback, too-large rejection and interrupted-write rollback.
Actual emulator boot, gameplay, audio, FPS and persistent saves on real
media remain unverified for this candidate.

### Full population detailed memory (next candidate)

PS2 TALK payload v6 extends the former 240-record table to all 1,021
resident/hero/household IDs. Its 14-byte wire rows carry 32-bit dates,
two topic IDs, actual shared-event flags, discovered preferences and
request state. The outer extension tag/version is unchanged. PS2
imports the old v1-v5 records with their original low dates (unknown
epochs are not guessed); other ports keep their existing layouts and
limits. Expanded PS2 chunks are not backward-compatible with older
executables that do not recognize payload v6.

An aligned 16-byte runtime row plus a 2-byte ID index gives a maximum
18,386-byte table including its header. The index makes reads constant
time; only LRU mutation reindexes moved rows. At most 14,458 raw bytes
are needed on card including traits and same-day invitations, below
the 16 KiB PS2 per-chunk limit. The independent lifetime ledger stays
in place. These are actual current-person memories, not unbounded
transcripts or a generational memorial archive.

Verification: standalone wire regression (1,036 checks locally),
plus a real talk_save.c host integration exercising every resident
ID, old-format import, repeated LRU moves, removal/reinsertion, save
round-trip, and the 65,536-day refusal expiration boundary in CI.
Full EE build, frame timing and real memory card reload remain gates.
The GBA scaler also avoids a GNU assembler conditional mnemonic
rejected by CI (video_loops.s:692); no FPS thresholds were changed.

### Bounded disc access and distant sprite occlusion

- PS2 Talk transport now has 64 aligned 2 KiB sectors (128 KiB), four
  exact LRU ways per set, rather than two sectors. The test wraps real
  file reads: 852 checks pass, including 768 warm queries with zero new
  file reads, cross-sector bytes, LRU replacement, truncation and reopen.
  This measures file reads, not actual PS2 CD latency.
- Native and PS2 reference raycasters retain changed visibility windows
  only, coalesce equal-depth boundaries, and query by binary search.
  They reserve all 96 DDA steps instead of only 64 (80 KiB extra on PS2).
  This prevents late walls disappearing from sprite occlusion records.
  87,182 host oracle comparisons passed; actual geometry captures and
  frame-time measurements are still required.
- Shared mover lookup preserves the one-hit/miss caches and bounds
  cold lookups on maps with eight or more doors/lifts using their
  existing sorted registration order. No new GBA/PS1/Dreamcast RAM
  allocation. A 24-mover animation/reload test exercises the real core.
  Existing full-screen and FPS regression gates are not relaxed.

The two standalone tests above were run with ASan/UBSan on the host.
Full builds and emulator evidence must still be collected for this
exact candidate; this is not a release certification.

### Town sprites and the park market

The polygon town trims transparent margins on enlarged billboards once per
source row. A translucent billboard starts on the first visible checkerboard
square and steps by two. Cropping, mirroring and the depth test still use
screen coordinates. Run `bash ps2/tests/test_town_projection.sh` from the
project root to exercise these cases.

Hoof's PS2 market now has a copper cupola, a forked cloth pennant, a scalloped
awning, painted counter panels and lanterns. Look north from the avenue
between the home and bandstand. The pennant moves with the field clock.
The lamps use the same daylight and dusk glass colours as the shelter.
Run `make -C ps2 -f tests/hoof.mk test-hoof` for the PS2 field comparisons,
memory-card checks and controller glyph tests.
