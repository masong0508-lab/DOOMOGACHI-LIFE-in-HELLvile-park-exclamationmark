# show/ - BOREagotchi TIME! in HELLVILE PARK..., the show

Episode 101 "Mingle Night" and the episodes after it are made here. Every
frame is drawn by the game's own PS1 engine (`show.exe`, captured from
PCSX-Redux at 320x180 inside the 320x240 display, 30 fps, scaled x6 to
1080p); audio is rendered on the host at 48 kHz, 1,600 samples per frame.

The binding design is `docs/show/SHOW_ENGINE_SPEC.md` v1.1 (read it first:
§0-§4, then the section of the package you work on). Decisions taken while
building are in `show/DECISIONS.md`; what was left out, and why, in
`show/DEFERRED.md`.

**The show never edits a game file.** Nothing outside `show/` changes:
not `core/`, `gba/`, `ps1/`, `tools/`, `trailer/`, `docs/` or the repo root.
`show.exe` is a stand-alone CMake project that reads the game's sources by
path and compiles patched *copies* of two portrait files (spec §4.3).
`show check-game` proves it before every push.

## Quick start

### Play or rebuild the October 2026 pilot

The original PS1 picture player for **Mingle Night** uses the game sources
at `b15283495f964fb189680be5c0156f243b891032`, the revision recorded in
the October delivery manifest. From a clone with that commit available,
install the usual PSn00bSDK and MIPS toolchain, put `mkpsxiso` on the path,
and run the following command. It builds in a temporary directory and
writes `show.bin` and `show.cue` into the output directory.

```sh
sh show/tools/rebuild_original_ps1.sh ./ep101-disc
```

Open `ep101-disc/show.cue` in a PlayStation emulator. The disc holds all
244 shots and starts playing the picture on boot. The 48 kHz dialogue,
music and effects were mixed separately for the video master. This rebuild
uses the October show sources with a correction to the player's synchronous
VRAM uploads for textures with an odd number of pixels. The original
delivery and tool hashes are in [the October manifest](ep101/deliveries/web/manifest.json).

### Work on the show player

```sh
export PSN00BSDK_LIBS=/opt/psn00bsdk/lib/libpsn00b
show/tools/show doctor              # is this machine ready? (tools, hashes, disk)
show/tools/show build               # show.exe + show.bin/.cue in show/build/ps1-show/
show/tools/show check-game          # the gate, every commit (milliseconds)
show/tools/show check-game --full   # + the game's EXE/OVL.BIN/TEXT.BIN hash build (~4 min)
```

From the scripts to a picture (episode 101):

```sh
show/tools/show compile ep101                 # .shw -> build/ep101/EP101.SHW + timeline.json + audio_events.json
show/tools/show compile ep101 --shots co01..co03 --out DIR   # just some shots (the rest is slug-carded)
show/tools/show render DIR/EP101.SHW --jobs 2 # capture in PCSX-Redux -> per-shot FFV1 masters (cached)
show/tools/show preview ep101 co01..co03      # x3 960x540 burned-in MP4 (+ the temp mix if built)
show/tools/show sheet ep101 co01..co03        # contact sheet PNG
show/tools/show frame ep101 co02 +13 --overlay  # one frame x3 with safe areas
show/tools/show slug ep101 --render --jobs 2  # the 22:00 slug animatic (M0-T3), one card per beat
```

The pilot's documents (words, times, counts):

```sh
show/tools/show pages              # do the script and the other documents agree with the beat sheet?
show/tools/show pages --fix        # write the counted words into the script
```

A second `render` of an unchanged file is a cache hit (`show/build/cache/shots/`);
`--force` re-captures, and each shot's `frames.sha256` is what two renders compare.

`show/tools/show` is a two-line shell script that runs `python3 -m showtk`
with `show/tools` on the path; it works from any directory. Every command is
headless, exits non-zero on failure and prints problems in one format
(below).

## Commands

| Command | Does |
|---|---|
| `show doctor [--models] [--boot]` | Python and its libraries; the command modules load; cmake, ninja, the mipsel compiler, mkpsxiso, xvfb-run, ffmpeg (libx264, aac, flac, ffv1); the emulator, SDL3, BIOS, SDK and toolchain hashes against `show/vault.lock`; free disk (WARN < 3 GB, FAIL < 2 GB); show.exe built. `--models` also hashes the TTS/ASR models; `--boot` boots show.exe to the test chart in the emulator |
| `show build [--preset ps1-show\|ps1-show-8mb] [--clean] [-j 2]` | Configures `show/engine` into `show/build/<preset>/` and builds `show.exe`, `show.map` (nm, what the harness reads), `show.ldmap`, `ram.txt` (the §8.7 RAM report) and the disc `show.bin/.cue` |
| `show build --variant selftest\|selftest-game` | The AT1.3 test builds, in `show/build/test-<variant>/` |
| `show check-game [--full] [--base REF] [--rebuild-base]` | The game-unchanged gate (§4.4): every path changed since the merge-base with `origin/claude/nice-allen-gr6czm`, and every uncommitted change, must be under `show/`. `--full` builds the game's `ps1` preset from `git archive` of the merge-base and of HEAD and compares `doomogachi.exe`, `OVL.BIN` and `TEXT.BIN` (never the `.bin` image: mkpsxiso stamps it). The merge-base's hashes are cached per game-tree id in `show/build/check-game/` |
| `show vault pack [--out DIR] [--only emu,sdk]` | Packs the stripped emulator + libSDL3 + openbios.bin + the GPL/zlib licences (`vault-emu`) and `/opt/psn00bsdk` + the mipsel cross toolchain (`vault-sdk`) as reproducible `.tar.xz`, split into 95 MiB `.partNN` pieces, into DIR (default `<scratch>/vault/`), and writes every hash to `show/vault.lock`. The models are pinned in `vault.lock` but not packed this week |
| `show vault verify [--dir DIR]` | AT0.3: the installed tools, the models and the archive parts against `show/vault.lock` |
| `show vault fetch DIR [--root /] [--force]` | Restores from a directory holding the parts: checks every part's hash, unpacks under `--root`, never overwrites a file whose content differs (unless `--force`) and never writes through the scratchpad symlink |

Commands still to come (other packages; spec §14):
`render`, `voice`, `music`, `sfx`, `mix`, `sheet`, `timing`, `lint`,
`preview`, `deliver`, `standards`, ...

## Compiler outputs (WP4, `showc`; other lanes build on these)

`show compile ep101 [--shots co01..co03]` and `show slug ep101` write, under
`show/build/ep101/` (`--out DIR` moves it):

| File | Consumer | What |
|---|---|---|
| `EP101.SHW` (`SLUG.SHW` for `show slug`) | show.exe | The binary, `show/include/show/shw_format.h` (mirrored by `showtk/shw_format.py`, AT4.2) |
| `timeline.json` | every host tool (deliver, review, standards, mix) | Acts, beats, scenes, shots, events, lines, strings, tags in absolute frames, with `file`/`line` provenance |
| `audio_events.json` | voice, music, mix, QC (P4) | Every sound: event index `k`, absolute sample (spec §6.6) |
| `captions.json` | captions, deliver | SDH cues, frame-exact in/out |
| `plan.txt`, `lint.txt` | Claude | Per-shot bytes/badge; every diagnostic in the §13.4 format |

All frames are **episode frames** (frame 0 = the first frame of the cold
open) unless a field says `shot_f` (frames from the shot's frame 0). Samples
are at 48 kHz: `smp = 1600 * frame`. `tc` strings are `HH:MM:SS:FF` at 30 fps.
`end` fields are **exclusive** (`start + len`). Every format carries a
`"format"` version string; additions are add-only within a version.

### `EP101.SHW` (what `showc` writes into the player's format)

The file is the player's `shw_format.h` (lane 1 player core; `shw_format.py` mirrors it,
AT4.2 compiles the header with gcc and checks sizes, constants and a C read-back). The
compiler's own working form is `showtk/shw_ir.py` (in memory only). Per shot chunk:

| Record | What the compiler puts there |
|---|---|
| `SHWR_PLANE` + `SHWR_IMAGE` | The set (`stage.resolve_set`, ART's set reader and generators): BANDS skies, IMAGE plates (`tile=` planes get `SHWPF_TILE_X/Y`), every **prop and every prop state as its own IMAGE plane** right after its plane (state planes start `SHWPF_HIDDEN`), lane 2's `SHWP_TILEMAP` (payload `picture.tilemap`, or an IMAGE when over a plane's 64 KB) and `SHWP_STROKES` (payload `picture.strokes`, reveal spans baked in). Variant LUTs (`light=`) are folded into the indices. Plane ids are 1.. in draw order; `order` = file order + 100 x (back 0, front 1, top 2); `par` from `par=x[,y]` exactly; `at` = the image's top-left in show px at camera 0 |
| `SHWR_BEAT` + `SHWR_ARGS` | beat.h ops from `textpack.compile_beat` (fade, iris with a prop slot, expr, pop, shake, labels...), plus show ops `BOP_SHOT, a=0x4000\|op, b=args row`: `SOP_PLANE_SHOW/HIDE [plane id]` (from `+T show <prop>[:<state>]`, `hide <prop>`, `prop.set <prop> state=`, `change <prop>.state=`), and the **proposed** actor/prop ops below |
| `SHWR_STRINGS` | the shot's strings (byte offsets are what args and records reference) |
| `SHWR_AUDIO_K` | `(shot frame, k)` of every audio event in the shot (P4) |
| `SHWR_LOOK` | 48-B DoomoLooks, indexed by `ShwActor.look` |
| `SHWR_ACTOR` | proposed: `{u8 kind (0 bust 1 figure 2 chibi 3 fighter 4 model3d 5 sprite), u8 look, u8 face (0 R 1 L), u8 expr, u8 idle, u8 phase, u8 px, u8 state, i16 x, i16 y, u16 name (string), u16 roster}` 16 B |
| `SHWR_TRACK` | proposed: n x `{u8 actor, u8 kind (0 MOUTH), u16 runs, u32 off}` then `(u8 value, u8 count)` runs from frame 0; MOUTH value 0 = closed, else `MOUTH_* + 1` |
| `SHWR_CROWD` | proposed: `{u8 look_base, n, lane, dir, kind, ripple_lo, ripple_hi, age; u16 spacing_q8; i16 from, y; u16 cycle (string); i32 speed_q16; u32 seed, clock_mask; u8 gen, species, look_k, flags}` 36 B |
| `SHWR_PRIV_L2` (0x100) | lane 2's `PIC1` blob for `show_l2_bind()`: `CAM ` (picture.camera, exact), `FX  ` (look, boil, matte, fade-in, wipes, dissolve), `TEXT` (SUPERs, signs, cards with glyph schedules), `EVTS` (lane-2 ops: `SOP_IRIS` 0x100 for an x,y iris, `SOP_BOIL` 0x101), `SLOT` (slot 0 = 160,90; 1.. props' anchors; 64.. actors). Planes are in `SHWR_PLANE`, not in the blob |
| `SHWR_SLUG` | slug cards (`show slug`, and any beat a shot list does not fill): title `<beat id>  <title>`, the act title, the TC |

Proposed show ops (the actor modules own the final numbers; `args` rows in brackets):
`SOP_ACTOR_BASE+` 0 MOVE `[actor, x, y, over, ease]`, 1 WALK `[actor, x, over]`, 2 SQUASH `[actor, q8, over]`,
3 FACE `[actor, 0 R|1 L]`, 4 POSE `[actor, flipbook str, fps]`, 5 BLINK `[actor, frames]`, 6 STATE `[actor, state]`,
7 SAY `[actor, line text str, end frame, track index]`, 8 STOP `[actor]`, 9 HUM `[actor, on]`;
`SOP_CROWD_BASE+` 0 PROP `[prop, field 0 face|1 x|2 y|3 hide, value]`, 1 FX `[kind str, x, y, n, seed]`;
`SOP_HOST_BASE+0x40` CAM3D `[rail str, from, to]`.
`ShwShotIndex`: `beat` = rundown beat number, `look` 0 pixel 1 crayon 2 sepia 3 lcd 4 hellify,
`base_shot/base_frame`, `replay_shot/replay_from` (provenance; the source's cast is copied into the
shot, `preroll` is 0 for now), `flags` `SHWF_SLUG`/`SHWF_3D`.

### `timeline.json` (`"format": "show-timeline/1"`)

```json
{"format": "show-timeline/1", "episode": "ep101", "id": "e101", "title": "Mingle Night",
 "fps": 30, "rate": 48000, "spf": 1600, "total_frames": 39600, "slug": false,
 "inputs_hash": "<sha256 of every input file>",
 "acts":   [{"id": "CO", "title": "Cold open", "start": 0, "len": 3000, "beats": ["e101_co_1", "..."]}],
 "beats":  [{"id": "e101_co_1", "act": "CO", "title": "INSERT. A CRAYON CALENDAR PAGE", "start": 0, "len": 90,
             "tc_in": "00:00:00:00", "elastic": false, "protected": false, "shots": ["co01"],
             "slug_frames": 0, "file": "show/ep101/rundown.shw", "line": 12}],
 "scenes": [{"id": "co_storybook", "shots": ["co01", "co02", "co03"], "start": 0, "end": 390,
             "children": true, "child_sources": ["crowd co03.bunnies (age=child)"], "gore": "CUTE"}],
 "shots":  [{"id": "co01", "index": 0, "beat": "e101_co_1", "scene": "co_storybook", "start": 0, "len": 90,
             "end": 90, "tc_in": "00:00:00:00", "set": "calendar_page", "set_kind": "2d", "px": 2,
             "look": "crayon", "cut": "FADE", "matte": "open", "gore": "CUTE", "text": "on",
             "insert": false, "slug": false, "base": null, "replay": null, "seed": 1,
             "cast": [{"id": "mayor", "slot": 0, "kind": "figure", "age": "adult", "tags": [], "voice": "mayor"}],
             "crowds": [{"id": "bunnies", "n": 6, "age": "child", "kind": "chibi", "species": "SPECIES_BUNNYKIN"}],
             "lines": ["co15_perfect"], "strings": ["s_co02"], "audio_k": [0, 1, 2],
             "waivers": [{"rule": "CANON-HV107", "reason": "...", "file": "...", "line": 28}],
             "asserts": [{"expr": "bandstand.x == 160", "shot_f": 90, "ok": true, "value": 160}],
             "provisional": false, "chunk_bytes": 1234, "badge": "PS1-LEGAL",
             "file": "show/ep101/shots/co.shw", "line": 3,
             "events": [{"f": 0, "shot_f": 0, "end": 8, "op": "fade", "kind": "engine|show|audio|text|mark",
                         "text": "fade in over=R8", "k": null, "file": "...", "line": 5}]}],
 "lines":  [{"id": "co15_perfect", "speaker": "mayor", "text": "Perfect.", "dir": "...", "shot": "co15",
             "start": 1234, "end": 1270, "provisional": true, "tags": ["innuendo"], "to": null, "ref": null,
             "consent": null, "voice": "mayor", "age": "adult", "file": "...", "line": 3}],
 "strings": [{"id": "s_co02", "text": "...", "shot": "co02", "start": 120, "end": 270, "style": "type"}],
 "tags":   [{"on": "shot|line|scene|string|look", "id": "co03", "shot": "co03", "scene": "co_storybook",
             "tags": ["innuendo"], "to": null, "ref": null, "consent": null, "start": 270, "end": 390,
             "file": "...", "line": 30}],
 "diagnostics": [{"rule": "FMT-RUNTIME", "severity": "warning", "text": "<the §13.4 line>"}]}
```

A beat whose shots do not fill its `len` is padded with a **slug card** for
the rest (`slug_frames`; the shot entry has `"slug": true` and id
`slug:<beat>`), so every compile is a full-length episode: `show slug` is a
compile with no shots at all (60 slug cards, 39,600 frames for 101).

### `audio_events.json` (`"format": "show-audio/1"`)

```json
{"format": "show-audio/1", "episode": "ep101", "rate": 48000, "spf": 1600, "total_smp": 63360000,
 "events": [
  {"k": 0, "smp": 0, "src": "FOL_crayon_scratch", "follow": "co01:circle_midsummer", "bus": "FX", "gain_db": -14},
  {"k": 2, "smp": 96000, "src": "cue:mingle_box", "from": "bar:1.1", "bus": "MX", "gain_db": -12},
  {"k": 3, "smp": 144000, "src": "FX_SHWIP", "bus": "FX", "gain_db": -10, "pan": 0.0},
  {"k": 4, "smp": 144000, "src": "walla:kids_far", "op": "on", "bus": "DX", "gain_db": -28, "cc": "[soft crowd babble]"},
  {"k": 6, "smp": 432000, "src": "walla:kids_far", "op": "to", "gain_db": -20, "over_smp": 48000},
  {"k": 9, "smp": 1234000, "src": "line:co15_perfect", "speaker": "mayor", "bus": "DX", "len_smp": 57600,
   "provisional": true}]}
```

`k` is dense, in (sample, source order). Keys appear only when they apply:
`src` is an SFX/foley id from `series/sfx.shw`, `cue:<id>` (music),
`walla:<bed>`, `amb:<id>` or `line:<id>`; `op` is absent for a one-shot or
cue start and is `on|off|to|stop|mute|duck|bend|tapestop` otherwise; `follow`
(`<shot>:<stroke>`), `from` (`bar:B.b` or `crowd:<shot>.<id>,...`),
`gain_db` (sfx/fol: the library level plus the shot's `gain=` trim;
walla/mx/amb: the absolute level), `pan` (-1..1; `center` = 0.0), `over_smp`,
`len_smp`, `cc` (an SDH caption chained on the same line). Every event's
shot, frame and source line are in `timeline.json` (`events[].k`). A timed op
in `ep101/cues.shw` (`@<beat>+N mx ...`) is placed in the shot (or slug card)
that covers its frame and merged with an identical shot op.

### `captions.json` (`"format": "show-captions/1"`)

`{"cues": [{"in": 90, "out": 270, "text": "[soft crowd babble]", "kind": "sdh|line|super", "shot": "co02"}]}`
(frames, `out` exclusive).

### Scenes and standards tags (the syntax the lints read)

| Where | Syntax |
|---|---|
| Shot header | `shot co01 ... scene=co_storybook gore=CUTE\|BRUTAL`; a shot without `scene=` continues the previous shot's scene (a new act starts none: an untagged first shot is scene `<beat>`) |
| Shot body, setup | `scene <id>` (same as `scene=`); `tag shot <tag>[,<tag>...] [to=<char>] [ref=<char>] [consent=<line>]` (whole shot) |
| Shot body, timed | `+N tag shot <tags> [over=+a..+b]` (a frame range); `+N tag line <line id> <tags> ...`; `tag scene <tags>` |
| `lines.shw` | `line <id> <speaker> "<text>" [dir="..."] [tags=innuendo,advance] [to=<char>] [ref=<char>] [consent=<line id>]` |
| `strings.shw` | `string <id> "<text>" [font=] [tags=...]` |
| Ages | `age=adult\|teen\|child` on every `char` (cast.shw), `kset`/crowd and `voice` |

Tags are the spec's closed list (§5.5, §13.5): `innuendo implied offscreen
suggestive advance contact touch yes no stepback gore_truth rear satire
explicit consent_gag`; the compiler refuses any other word (`STD-TAG`), and
records every tag in `timeline.json` `tags[]` with the scene it falls in and
its frame range. The compiler itself only collects and validates them; the
`STD-*` rules live in `showtk/standards/` (WP17) and read `timeline.json`.
`waive <RULE> "<reason>"` refuses `STD-EXPLICIT`, `STD-CONSENT`, `STD-AGE`,
`STD-KIDS` and `STD-HATE`.

## Adding a command (every workflow does it this way)

Create **one new file** `show/tools/showtk/commands/<name>.py`:

```python
"""show my-verb - one line on what it does."""

def _run(args):
    from .. import errors, paths       # import heavy things here, not at module top
    ...
    return 0                           # the exit code

def register(subparsers):
    p = subparsers.add_parser("my-verb", help="one line for `show --help`")
    p.add_argument("episode")
    p.set_defaults(func=_run)
```

`showtk/cli.py` imports every module in `commands/` at start-up (files
starting with `_` are skipped) and calls its `register(subparsers)`; no
shared file is edited. A module that fails to import is reported by name and
the other commands keep working (`show doctor` lists it as FAIL). Until the
CLI is on your branch, run a module directly with `python3 -m`. Keep imports
at the top of a command module cheap: every `show` invocation imports all of
them.

## Diagnostics (spec §13.4)

```
show/ep101/shots/co.shw:88: co15 +153 [AUD-OVERRUN] line co15_perfect (36 f) ends at +189, after the shot's
  tail hold starts (+180, `button`). Move it to +141, use a shorter take, or set retime="take" in takes.toml.
```

`<file>:<line>: <shot> +<frame> [<RULE>] <message>`, each part optional;
warnings say `warning:` before the message; long lines wrap with a two-space
indent. In code: `from showtk.errors import Diag, ShowError` and
`raise ShowError(Diag("RULE", "message", file=..., line=..., shot="co15", frame=153))`;
the CLI prints it and exits 1. `showtk.errors.report(diags)` prints a list
and returns the error count.

## Paths

`showtk/paths.py` holds every location: `paths.REPO`, `SHOW`, `ENGINE`,
`BUILD` (`show/build/`, gitignored), `build_dir(preset)`, `episode_dir(ep)`,
`SCRATCH` (env `SHOW_SCRATCH`; the session scratchpad by default) with
`VAULT_DIR`, `SHOW_LIB`, `SHOW_OUT`, `SHOW_WORK`, `THEME` under it, and the
machine tools `EMU` (env `SHOW_EMU`), `BIOS` (`SHOW_BIOS`), `PSN00BSDK_LIBS`,
`SDL3`, `GAME_HARNESS` (`ps1/harness/run.py`, run read-only). `paths.rel(p)`
gives the repo-relative form for messages.

## The engine (`show/engine/`, spec §4.1)

| File | What |
|---|---|
| `CMakeLists.txt`, `CMakePresets.json` | The stand-alone project. Presets `ps1-show` (retail 2 MB) and `ps1-show-8mb` (the EMU-ONLY RAM hatch; `SHOW_RAM_KB=8192`). Binary dirs `show/build/<preset>/` |
| `core_sources.cmake`, `ps1_sources.cmake` | The curated link closure (§8.7, §15.1): the portrait engine, beat, camfx, tween, ui/font/palette, txt, resident/catalog/rng, **town.c** (`doomo_town`, referenced by beat.c and hcmd.c), **options.c** (camfx/ui call `opt_get`), art accessors, the house and map modules for ROOM/VIEW3D/OVERWORLD (dropped by `--gc-sections` until a stage uses them); all of `ps1/src` except the engine test. Never game.c, scene.c or a scene |
| `patches/portrait.c.patch`, `patches/portrait_head.c.patch` | The portrait hunks (§4.3): (a) `-DPC_BLOCKS=240` (90 KB) with `static_assert(PC_BLOCKS < PC_FREE)` and the sliced job's entry index widened to `int16_t` (240 entries overflow its `int8_t`; DECISIONS.md); (b)/(b') the mouth override folded into the bust/figure and chibi cache keys; (c) the blink override in `phase_of()`; (f) no per-tick render budget; (d) the mouth override in `mouth()`; (g) a phase due now always gets pool blocks (the soft claim could leave the old blink on screen; DECISIONS.md). All `#if DOOMO_SHOW` |
| `apply_patch.py` | Applies a patch to a copy in `show/build/<preset>/gen/`. No fuzz: a hunk whose context changed stops the show build with the patch, the game file and the hunk (AT1.4); the game build is never involved |
| `show_game.c` | `doomo_init`/`doomo_frame` for the show, plus what game.c and scene.c would define: `doomo_frame_count`, `doomo_image_new_uid`, `doomo_initialized`, and the four no-op scene entry points hcmd.c references (`scene_set`, `scene_push`, `scene_top`, `scene_by_name`) |
| `show_chart.c` | The boot test chart: the 320x180 picture, title-safe box, Wall line at x = 160, palette 0-255, a bust (px=2), a figure and a chibi from the portrait engine, an 8 px ruler, matte bars last |
| `show_actor.c` + `show/include/show/show_portrait.h` | `portrait_show_mouth`, `portrait_show_blink` (-1 = the engine's own) and `show_portrait_overrides(mouth, blink)` |
| `show_audio_stub.c` | The core audio API as strong no-ops (the PS1 never plays sound in a show), so no weak stub runs |
| `show_selftest.c` | AT1.3 only (`-DSHOW_SELFTEST=ON`): CRC32 of busts, figures and chibis for 20 roster looks x 11 expressions on the TTY, plus the override checks |
| `ram_report.py`, `iso_show.xml`, `system.cnf` | The elf2exe step + RAM budget, and the disc (`SHOW.EXE`, episodes under `SHOW/` via `-DSHOW_ISO_FILES=EP101.SHW=/abs/path`) |

## Plug-in API (how lanes 2 and 3 plug into the player)

The contract is `show/include/show/show_api.h` (C) plus
`show/include/show/shw_format.h` (the `.SHW` file, mirrored by
`showtk/shw_format.py`). Both are add-only; a breaking change updates every
user on origin in the same push.

**1. A module is one const struct in your own file.** Everything that draws
or animates is a `ShowModule`:

```c
#include "show/show_api.h"
static void cam_reset(void) { /* EVERY static back to its boot value */ }
static void cam_prep(const ShowShot *s) { n = 0; keys = show_chunk_find(SHWR_CAMKEY, &n, NULL); }
static int  cam_ext(const BeatEv *ev) { int op = show_op_of(ev);
                                        return op >= SOP_CAM_BASE && op < SOP_CAM_BASE + 32 ? (do_op(op, show_args(ev->b)), 1) : 0; }
static void cam_tick(int t) { /* logic: runs on EVERY frame, pre-roll included */ }
static void cam_draw(int layer, int t) { if (layer == SHOW_L_FX) ...; }
static void cam_hash(ShowCrc *c) { show_crc_add(c, &state, sizeof state); }
const ShowModule show_mod_cam = { "cam", SHOW_API_VERSION, 0,
    cam_reset, cam_prep, cam_ext, cam_tick, cam_draw, cam_hash, NULL /* plane kinds */ };
```

Any pointer may be NULL. `show/engine/show_registry.c` already lists every
planned module **as a weak reference**, in call order: `core cast cam stage
tilemap strokes overworld room view3d actor crowd prop fx text hud slug` plus
spare slots `l2_spare1/2`, `l3_spare1/2`. A module that is not linked yet is
skipped, so plugging in needs **no edit to a shared file**: name your struct
`show_mod_<name>` and drop `show_<name>.c` into `show/engine/` (CMake globs
`show_*.c`). Only a brand-new name is a one-line add to the registry.

**2. Plane kinds (stage-kind hosts).** A module may bring a table of
`ShowPlaneKind { kind, name, prep, draw }` ending with `{0}` in its last
field. The core walks the shot's `SHWR_PLANE` list in `order` and calls the
kind's `draw(plane, payload, t)`. Kinds are `SHWP_*` in shw_format.h: lane 1
owns BANDS, IMAGE, GRAIN, FILL; lane 2 TILEMAP, STROKES; lane 3 VIEW3D,
OVERWORLD, ROOM. Every plane starts with the 24-byte `ShwPlane` header (kind,
flags, bytes, order, id, parallax num/den, origin, scale parallax: the same
order as `show_cam.h`'s `ShowPlaneCam`), then the kind's payload. Actor kinds,
text styles and FX are entries in their own module's tables; the core only
needs the module.

**3. The per-frame call order** (`show_api.h` has it in full):
`hcmd_poll` → `show_mbox_poll` (seek) → at a shot start: chunk bind, core
reset, every `reset()`, every plane kind `prep()`, every `prep(shot)`, then
pre-roll/seek frames of logic with drawing off → `camfx_tick`, `beat_tick`
(each `BT_EXT` to the modules' `ext()` in registry order until one returns 1;
the core takes IRIS, TINT, POP, EXPR and show ops 0x000-0x03F) → every
`tick(t)` → draw (only when `show_drawing()`): clear, planes, then
`draw(layer)` for `SHOW_L_PLANES, ACTORS, CROWDS, FX, TEXT_UNDER`, tint,
`camfx_apply()`, `SHOW_L_TEXT, HUD`, matte bars → P1/P4/stats to
`g_show_mbox`. camfx_apply's whole-frame shake offset is a no-op in the show
(`--wrap=plat_post_offset`): the shake is a camera offset the stage camera
applies (`camfx_offset()`), so the frame edge and matte never move.

**4. Reading your `.SHW` data.** Each record type appears at most once per
chunk (the compiler merges). `show_chunk_find(SHWR_x, &n, &bytes)` returns
the payload; `show_str(off)` the shot's strings; `show_args(b)` the
show-op argument row (`BeatEv{op=BOP_SHOT, a=0x4000|op, b=row}`);
`show_image(i)` a decoded `DoomoImage` (fresh uid per shot);
`show_plane(i)` / `show_plane_by_id(id)` the planes. Record types and show-op
ranges are pre-allocated per lane in shw_format.h (lane 2: records 16-47,
ops 0x040-0x0DF; lane 3: records 48-63, ops 0x100-0x17F; private record
ranges 0x100/0x200/0x300). Document your payload layout in your own header
and mirror it in Python next to your packer (`shw_format.Chunk.add(type, n,
payload)` writes any record).

**5. Purity and seeking.** `reset()` restores all your state; seed from
`show_shot()->seed` or `show_rng()`; never `plat_entropy()` or a counter that
crosses shots. `tick()` runs on pre-roll and seek frames too and must make
the same portrait fetches in the same order as a full run; `draw()` only
issues `plat_*` calls. The camera module installs the plane transform with
`g_show_plane_xf_hook` / `g_show_draw_image_hook` in its `prep()` (the core
clears both each shot; the default is a fixed camera at the plane's origin
and the shot's px). An iris centred on an actor uses `g_show_anchor_hook`.

**6. Stats and diagnostics.** `show_stat_add(SHOW_STAT_UPLOADS |
EVICTIONS | POOL_BLOCKS | SPRITES | USER0, n)` per frame; `hash(ShowCrc*)`
adds your state to P1 (fixed layout, no pointers). `show_warn(rule, msg)` /
`show_error(rule, msg)` print `show: W co02 +150 [RULE] msg` on the TTY; the
capture fails a shot on any `show: E`. Audio event ids scheduled outside
`SHWR_AUDIO_K` go to P4 with `show_p4_fire(k)`.

**Coordinates:** the `plat_*` calls take screen pixels; the 320x180
picture is rows 30-209, so draw at `SHOW_Y(y)`.

New player sources: any `show/engine/show_*.c` is compiled automatically
(CMake globs them), so later packages add files without editing the
CMakeLists. Headers go in `show/include/show/`.

**When a game change breaks a patch** (the build stops with
`show: patch ... no longer applies to core/src/portrait.c: hunk N`): copy
the new game file, re-apply the hunk by hand under `#if DOOMO_SHOW`, and
regenerate with `diff -u --label a/core/src/portrait.c --label b/core/src/portrait.c old new > show/engine/patches/portrait.c.patch`.
Then `show build` and `python3 -m pytest show/tests/engine` (AT1.3 must
still say the images are the game's).

### Measured (M0-T4, 2026-10-25, this container)

| What | Value |
|---|---|
| `show.exe` (ps1-show, WP1 skeleton) | 382 KB image + 402 KB .bss; **1,199 KB left** below the stack top; after the two shot-chunk buffers (320 KB) and the rest of the player (120 KB): 759 KB headroom (§8.7 PASS) |
| Portrait pool | 240 x 384 B = 90 KB (`pool` 0x16800 B in show.map) |
| Build | 47 s from clean with `-j2` (89 steps), seconds incremental |
| Boot to the chart, game harness (throttled) | 300 frames in 27 s wall, 26.5 fps shown, 4.0 ms CPU per frame |
| `check-game --full` | two game builds, 131 s each with `-j2`; EXE `44e80cc7`, OVL.BIN `664c8573`, TEXT.BIN `50d371f0` at `d079776` |
| `vault pack` | vault-emu 5.9 MB xz (stripped emulator, SDL3, BIOS, licences) |

### M0 results (M0-T3/T4/T5, 2026-10-25, shared 4-CPU box at load 6-9)

| Test | What | Value |
|---|---|---|
| M0-T3 | `show slug ep101 --render --jobs 2` | 60 cards, **39,600 frames** captured by `show.exe` in PCSX-Redux in **317.6 s** (8.0 ms/frame, FFV1 masters on, 5 boots) |
| M0-T3 | x3 preview (960x540, burned-in, silent: no mix yet) | 60 segments, 766.6 s (51.7 fps; an earlier run at lower load took 527.6 s, 75 fps). Render + encode **1,088 s = 18.1 min** this run, 14.7 min the first: over the 15-min target when the box is loaded, inside it when not. The 156 fps of spec (m) needs an idle box |
| M0-T3 | Second render (`--force --no-encode`, every shot re-captured) | `frames.sha256` **byte-identical** (39,600 lines, all 39,600 frames distinct: every card's grain boils); 184.5 s, 4.66 ms/frame |
| M0-T4 | `elf2exe` RAM (ps1-show, §8.7) | image 702 KB + .bss 889 KB, ends 0x8019d98c; **393 KB left** below the stack top, 265 KB after the 128 KB margin: PASS |
| M0-T4 | ms per frame with the Lua crop | 4.66 ms hashes only, 8.0 ms with FFV1 masters (jobs 2, whole episode); 15.4 ms at jobs 1 on 8 shots (AT3.2) |
| M0-T4 | `--jobs` speed-up (AT3.2, 8 shots) | jobs 2 x1.30, jobs 3 x1.88; hashes identical across job counts |
| M0-T5 | The 8 MB setting | **Works.** `ps1-show-8mb` boots; its RAM probe (`show_game.c`, writes a word 2 MB above another) reads `2MB-mirrored` with the emulator's default and `8MB` after `PCSX.settings.emulator['8Megs'] = true` + `PCSX.resetEmulator()` in the Lua (the key is `emulator`, not `emulation`). Not needed by the pilot (265 KB headroom). PCdrv not tested (deferred) |

### Measured: the player and capture (WP2 + WP3, 2026-10-25, shared 4-CPU box)

`python3 -m pytest show/tests/engine/test_wp23.py` writes these to
`<scratch>/show_work/lane1/at_wp23.json`. The machine is shared by about
ten agents (load average 2-3x the CPU count), so the wall times are upper
bounds; an idle box is faster.

| AT | What | Value |
|---|---|---|
| AT2.1 | Boot to the test chart, unthrottled, `-fastboot` | **0.51 s** of emulator CPU (limit 1.2 s); 369 emulated vsyncs; 2.5 s wall incl. xvfb + process start/exit at load 2.9 |
| AT2.2 | `show slug ep101` | 60 beats, **39,600 frames** |
| AT2.3 | Two renders of 4 shots | identical `frames.sha256` and P1/P4 logs |
| AT3.1 | 600 frames, one emulator, FFV1 on, incl. boot | **7.9 s** wall at load 2.6 (limit 5 s x load); boot 1.8 s |
| AT3.2 | `--jobs` on 8 slug shots (3,570 frames, FFV1 on, load 2.85) | jobs 1: 55.1 s, **15.4 ms/frame**; jobs 2: 42.5 s, 11.9 ms/frame (**x1.30**); jobs 3: 29.3 s, 8.2 ms/frame (**x1.88**). Hashes identical across job counts |
| AT3.3 | Seek to co-2+150 alone | equals the full run's frame (`d7b55752...`) |
| AT3.4 | Corrupt shot chunk | render stops with `co-2` frame 0 named |

Whole episode estimate at jobs 2: 39,600 frames x 11.9 ms = about 8 min
on the loaded box. One boot captures at most `scheduler.MAX_BOOT_FRAMES`
(10,000): PCSX-Redux's `GPU::Vsync` listener leaks Lua stack slots and
overflows after about 15,600 frames, so longer jobs are split into boots.

## Tests

```sh
python3 -m pytest show/tests/engine -m "not slow"   # seconds
python3 -m pytest show/tests/engine                 # + AT1.3 (two builds, two emulator runs), AT1.4, chart boot
```

## Layout

See spec §4.1 for the whole tree. Owners this week: ENGINE `engine/`,
`include/`, `tools/show`, the showtk core modules, `tests/{engine,compiler,
standards,dx_proof}/`, this README, `vault.lock`, `hooks/`; AUDIO `audio/`,
`showtk/voice|music|sfx`, `mix.py`, `master.py`, `lib/music`, `lib/licences`;
ART `art/`, `showtk/art/`, `series/cast.shw`, `acting.shw`, `looks/`, `sets/`.
Everyone appends to `DECISIONS.md` and `DEFERRED.md`. Binaries, renders,
models and audio are never committed (`show/.gitignore`); they live in the
vault and the scratch dirs.

## Staging reference: WP6 actors, crowds, mouths (`show_cast.c`, `show_actor.c`, `show_crowd.c`)

The compiler side is `showtk/actors.py` (`ShotCast`, `parse_actor`, `parse_crowd`);
records are the byte images of `show/include/show/show_actor.h`. A shot's actors
wear the ART lane's looks (`show/series/cast.shw`, `looks/`); slot order is the
declaration order.

```
actor mayor who=mayor kind=figure at=110,150 face=R expr=EXPR_HAPPY idle=on
actor nana  who=nana  kind=bust   at=160,180 px=2
crowd plaza looks=kset:giggle_adults n=150 form=scatter area=0,100,320,60 flip=mix bob=on
end
crowd kids looks=kset:kids n=12 form=lane from=-20,150 spacing=26 speed=2.2 dir=R ripple=0..3 cycle=walk4
end

+0   mayor expr EXPR_SHOCK
+12  mayor headturn 64 2          ; turn 64 (of 256) over 2 frames
+20  mayor move 200,150 over=24 ease=SMOOTH
+20  nana  walk 40 over=30
+30  mayor squash 300 over=6
+40  mayor pop TWT_HOP2
+44  mayor pose wave speed=1.0    ; flipbook; `pose off` returns to the rig
+50  mayor state possessed
+60  mayor freeze 13              ; clock stops: wings/blink hold exactly 13 f
+80  kids  freeze | thaw | pop TWT_HOP2 | face L | speed 0.5 | show off
```

Actor options: `kind=bust|figure|chibi|fighter`, `at=x,y` (feet, show pixels),
`face=L|R|front|back`, `expr=EXPR_*`, `idle=on|still|frozen|none`, `px=1..3`,
`state=normal|possessed|ghost|dead`, `hidden`. Timed ops: `expr`, `blink`, `face`,
`move`, `walk`, `pop`, `squash`, `headturn`, `pose`, `state`, `show on|off`,
`twitch`, `freeze N`/`thaw`, `still`.

Crowd options: `looks=kset:<id>` (K <= 48 looks, reused: 150 citizens draw from
<= 48 images at 0 pool evictions), `n=1..256`, `form=lane|grid|scatter`,
`from=x,y` (lane) or `area=x,y,w,h`, `spacing`, `row`, `speed` (px/f), `dir`,
`ripple=0..R` (per-member clock lag, frames), `cycle=walkN`, `clock=<actor clock>`,
`layer=front`, `flip=mix`, `bob=on`, `special=<member>:<char>,...` (never moves).

Mouths: the AUDIO lane's mouth tracks (spec §9.3/§10.2), one viseme letter per
frame from `XMCEAOUF` (X = rest), mapped through `visemes.shw`; tracks for `expr`
(EXPR_* per frame) and `blink` (`1` shut, `0` open, `.` the clock's own blink)
use the same TRAK records. Crowds never flap.

Player plug-in: `show/engine/show_wp6_mod.c` defines `show_mod_cast`, `show_mod_actor`
and `show_mod_crowd` (show_api.h). Records: SHWR_LOOK, SHWR_ACTOR, SHWR_TRACK,
SHWR_CROWD and the private flipbook record 0x160; show ops SOP_ACTOR_BASE (args
actor, SHOP_*, a, b, c, d) and SOP_CROWD_BASE (args crowd, SHCO_*, a). The compiler
writes all of them with `ShotCast.to_chunk(chunk, ops)` (see `tests/engine/wp6/e2e_shw.py`).

Tests: `python3 -m pytest show/tests/engine/test_wp6.py` (AT6.1-AT6.5, dx_proof and
an EP101.SHW played by show.exe's own shot loop; ~4 min). Sheets in
`<scratch>/show_out/engine/{model_sheets,freeze,crowd_lanes,crowd_klook,blink_patch_f,dx_proof}/`.
## Staging reference: picture (ENGINE lane 2: WP5 planes, WP7 text, WP8 camera/FX)

Engine: `show/engine/show_{cam,fx,strokes,tilemap,text,l2,font_child}.c`, headers in
`show/include/show/`. Compiler side: `show/tools/showtk/picture/` (camera.py, fx.py,
strokes.py, tilemap.py, text.py, pxt.py, bake.py, lints.py, blob.py). Each module's
docstring is the full grammar; the summary:

**Camera** (setup `cam at=X,Y [scale=S]`, `cam drift dx=R [dy=R]`; timed `+T cam to x= y= scale= over=F ease=`,
`cam pan dx=R`, `cam creep dx=R ramp=13`, `cam whip L|R over=6`, `cam crane dy=D over=F`, `cam stop`).
Planes take `par=P` (Q16 parallax), `scale` and `matte=open|letterbox`; drift is exact (no accumulated error).

**Strokes** (crayon register): in a set `strokes <plane> boil=2 ... stroke <id> nib=<colour> w=2 path=...`;
in a shot `+A reveal <stroke> over=+A..+B` (100 % on frame B), `+T stroke <id> show|hide`, `+T boil on|off every=2`.

**Tilemap**: `plane <name> tilemap=gen:<plate>(...) par=P at=X,Y` (16x16 tiles, 128x128 atlas pages).

**Text**: `+T super <string> style=type|pop|deadpan at=lower|title|top|X,Y [over=+A..+B|cps=N] [until=] [font=game|child_hand]`;
`+T sign <string> on=<prop>`; `+T card tvma|act|title|text|black k=v`.

**Effects**: `look crayon|pixel|sepia|lcd|hellify`; `+T iris_in|iris_out at=prop:<id> over=F [shape=heart] [r=R] [hold=end]`;
`+T fade in|out over=F`; `+T flash <colour> <level16> <F>`; `+T shake SHK_*`; `+T pal PAL_SEPIA level over=F`;
`+T wipe brick [dir=R] [hold=F] [out=on]`; `+T split [hold=60] [out=on]`; `+T dissolve over=13`.

Example (co02-style):
```
look crayon boil=2
cam at=0,0
cam drift dx=0.25
+0  iris_in at=prop:bandstand over=13
+30 super "Every Midsummer night, the whole park had one party." style=type at=lower font=child_hand cps=12
+120 super "Now there's a different party." style=pop at=title
+200 iris_out at=prop:bandstand over=20 shape=heart r=40 hold=end
```
Tests: `PYTHONPATH=show/tools python3 -m pytest show/tests/engine/picture -m "not slow"`
(host raster of the same C; AT5.1-5.3, AT7.1-7.2, AT8.1-8.3). Contact sheets:
`python3 show/tests/engine/picture/make_sheets.py`. Until lane 1's shot loop lands, a shot
reaches these modules as a "PIC1" blob (`show_l2_bind/events/draw`, see show_l2.h for the
per-frame order); lane 1 binds that blob from the shot's .SHW chunk.
## Delivery, review and standards (WP12, WP13, WP17)

All read the compiler's sidecars through `showtk/sidecars.py` (`build/<ep>/timeline.json`,
`audio_events.json`, `captions.json`) and the per-shot FFV1 masters (`--masters DIR` with
`<shot>.mkv`, else the cache key in the timeline, else `build/<ep>/render_index.json`).

| Command | Does |
|---|---|
| `show deliver ep101 web --range co01..co03` | EDL -> one H.264 segment per beat (cached) -> x6 1920x1080 30p CRF 16 + AAC 320k, chapters, `.srt`/`.vtt`, QC (ffprobe + sampled frames vs masters x6), `manifest.json` (+ `show/ep101/deliveries/<v>/`) |
| `show deliver ep101 web --release` | also: STD-* lints green, compiler lint report clean, sign-off bound to this render hash -> `build/ep101/release/web/` (MP4, captions, title, description, chapters, tags, 1280x720 thumbnail, upload sheet, standards, sign-off, manifest) |
| `show preview ep101 co01..co03` | x3 960x540 with burn-ins (TC, frame, beat, shot +N, line id, TEMP TTS, badge), temp mix |
| `show timing ep101 co02 [--static]` | each event's frame, the measured picture change, the audio onset (±1 ms), rungs, mouth tracks |
| `show sheet ep101 co01..co03` / `show diff ep101 co02 --against DIR` | contact sheet / before-after sheet |
| `show frame ep101 co02 +13 --overlay` | x3 frame: safe areas, Wall x=160, anchors, off-palette in magenta |
| `show status ep101` · `show notes add|list|done ep101 ...` | states, lints, cache, sign-off · review rounds in `show/ep101/notes/` |
| `show standards ep101` · `show signoff ep101 "all 8 fine"` | the report (`build/ep101/standards.txt/.html`) · the checklist TOML |

Synthetic co01..co03 for trying all of it without a render: `python3 -m showtk.review.synthetic DIR`
then `SHOW_BUILD=DIR/build SHOW_EPISODES=DIR/eps show deliver ep101 web --range co01..co03 --masters DIR/masters`.

### In the player (show_l2_mod.c, Oct 25)

The picture module is plugged into show.exe as `show_mod_cam`: every lane-1 plane (BANDS, IMAGE, GRAIN)
goes through the stage camera (keys, drift, pan, creep, whip, crane, shake, parallax, scale), STROKES and
TILEMAP planes draw, SUPERs/signs/cards draw over the fades, irises (slot-anchored, heart) and the brick
wipe draw, and the blob's events run. What the compiler now also takes:

| Staged | Means |
|---|---|
| `at=center` · `frame:<set frame>` · `prop:/actor:/follow:/crowd:/mark:<id>[.part]` · `@<mark>` | a named position (an id the shot lacks: the frame centre, with a warning) |
| `cam at=frame:north` · `cam at=edge` | the set's `frame` (its at= and scale=) |
| `cam pan|to|crane|whip ...` written as setup | the same move from +0 |
| `fade dither|up over=F` · `fade down` | fade in / fade out |
| `iris_in|iris_out over=5..7` | allowed (hold 0): the a4s40 5-f close |
| `fx <kind> at= n= seed= [nib=] [life=] [size=]` | particles (SOP_L2_PFX): firework, sparkle, sparks, confetti, paint_bloom, pop_heart, heart_fall, smoke, steam, bubbles, embers, dust... (`PFX_KINDS` in showc.py; others warn, not drawn) |
| `lens splat|gib|paint [over=]` · `lens drip on|off` · `lens clear over=F [twos]` | first-person lens blobs (SOP_L2_LENS) |
| `sign/card/fx/tint/zoom/pal/boil/lens/super/flash/shake/button/nobutton` untimed | at +0 |
| `sign ... on=<unknown>` · `reveal <prop>` · `reveal <missing stroke>` | frame anchor / the prop shows / warning |
| `cut=WIPE:brick` | a brick column sweeps the shot in (frames 0..9) |
| `TWT_POP_SMALL`, `PAL_RED`, `PAL_GOLD`... | synonyms (textpack_bridge.SYNONYMS) |
| `cam3d room|turn|tilt ...` | compiles to SOP_CAM3D (text); the hosts do not read it yet |

## Staging reference: standards tags (WP17)

Every statement below is read by the STD-* lints (spec §13.5); none of the hard-limit rules can be waived.

    shot co40 beat=e101_3_03 len=120 set=cellar scene=sc_fp gore=BRUTAL   # scene= starts a scene; gore=BRUTAL never with a child in the scene
      +0  tag shot gore_truth                     # also: innuendo implied offscreen suggestive rear sticker explicit(=error)
    end
    line a2_05_dance mayor "Shall we?"  tags=advance to=nana            # advance/contact/touch name their adult target
    line a2_05_yes   nana  "Gladly."    tags=yes
    line a2_05_hold  mayor ""           tags=contact to=nana consent=a2_05_yes   # consent= cites an earlier spoken yes, same scene
    line a2_06_no    nana  "No, dear."  tags=no                         # the advancer's next line must be tags=stepback
    line a1_09_joke  nana  "..."        tags=innuendo ref=mayor         # ref= who a line is about (never a child if suggestive)
    shot ... tags=hurt:sunny | harm:pet | gore:<cute char>              # STD-SUNNY / STD-PET / STD-GORE errors

`age=adult|teen|child` is required on every `char`, `crowd` and `voice` (STD-AGE). Word lists:
`show/series/lints.shw` (`slur sha256:<hex>` via `python3 -m showtk.standards.lints hash "<word>"`,
`real`, `innuendo`, `brand`). Release metadata (optional) in the timeline's `release` block:
`title=`, `logline=`, `tags=`, `voices=`, `thumb=<shot>+<frame>` (refused in a scene with a child).
