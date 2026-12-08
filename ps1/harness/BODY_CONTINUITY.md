# Original PS1 body continuity regression

Run the checker against the **original game's canonical build**, with its disc
available for scene overlays:

```sh
python3 ps1/harness/test_body_continuity.py --self-test
python3 ps1/harness/test_body_continuity.py --build ps1/build \
  --out ps1/build/body-continuity --emu /path/to/pcsx-redux \
  --bios /path/to/openbios.bin
```

The CI job `hoof-ps1-journey` downloads both games' artifacts and uses its existing
checksum-pinned PCSX-Redux/OpenBIOS installation. The original artifact now
includes `doomogachi.map`, covered by `SHA256SUMS.txt`. The observer resolves its
addresses from that exact map and fails on missing or ambiguous symbols or an
unexpected cache ABI. It does not modify game RAM. The original EXE is side-loaded
with its canonical disc mounted, skipping only the unrelated intro FMV. The
existing standalone Hoof disc/card journey is unchanged.

CI first tries official Linux build 516, archive SHA256
`9d6eaaf5df79711dcb3b50197a1d82b48a6c26981dbd657cd85636e0b28b4b14`.
If the archive transport remains unavailable after its bounded retries, it
builds PCSX-Redux and OpenBIOS at the same full source commit
`ee9be68de5a482e7fea8eff7f4b1ddbc0f43b81e` using `tools/dev_setup.sh redux`.
That existing recipe also builds SDL `release-3.4.20`. A downloaded or cached
checksum mismatch fails the job; it does not select the source fallback.
Both installation paths run all three runtime routes and upload exact emulator
and BIOS hashes in `ps1-emulator-provenance`. Source builds can differ in host
compiler and dependencies from the official AppImage, so their provenance is
reported explicitly. A verified archive is saved immediately, before gameplay
checks, so a later regression cannot prevent it from entering the Actions cache.

The source fallback is also saved before gameplay, keyed by Ubuntu version,
architecture, the full Redux commit and the setup/cache recipe hashes. Its
source/resources, executable, BIOS and copied SDL3 runtime stay together in
`/opt/ps1emu`; a fresh runner does not need the previous `/usr/local` SDL install.
On reuse, `ps1/tools/redux_cache.py` checks the source HEAD and stamp against
the recipe pin, then verifies the recorded file set, symlinks and SHA256 hashes.
A missing/changed file, different recipe or invalid cache fails the job. It does
not trigger an unverified emulator replacement. The full manifest and resolved
library paths accompany the provenance artifact. The official-archive checksum
gate still runs first, and all three game routes run for a restored source build.
`python3 ps1/tools/test_redux_cache.py` checks corruption, missing/extra resources,
source/recipe mismatches, SDL independence and runtime-path rejection.

## Finite coverage

The route enters Chapter 1, reaches the plaza objective to greet Mayor Giggs, and
observes **96 consecutive game ticks**: twelve ticks in each of four directions,
first walking and then running. On every tick it checks:

- Input reached the requested direction and the player actually moved.
- Every resident eligible for the shared core's billboard list has one complete,
  non-busy body entry with the right resident ID, position, and current facing.
- Its pixel block and dimensions are valid, and the same UID never describes
  different resident/pose/pixel content.
- A current PS1 image-cache entry has the correct page generation, and its
  uploaded PAL8 VRAM texels exactly match that body's pixels.
- The controlled player and resident bodies safely inside the projected view
  have an actual `POLY_FT4` packet with the corresponding texture page/UV/size.
  The captured GTE matrix determines the conservative interior region; an
  eight-pixel margin avoids assumptions about GTE divide rounding at the edge.

The observer runs while the existing lockstep mailbox has paused between ticks,
after `DrawSync`. Raw captures and logs remain on failure. A successful run writes
`body-continuity.json`, per-body pixel hashes, and ten scene captures, then removes
the bulky raw RAM/VRAM snapshots. Use `--keep-captures` to retain them.
The pinned emulator returns a two-megabyte GPU backing allocation. The checker
uses the physical PS1's first 512 rows, matching the existing screenshot decoder;
it accepts only that known allocation size or a complete one-megabyte physical
dump, and rejects truncated or unknown sizes.

`--self-test` uses independently constructed body, texture, and GPU-packet data.
It verifies ten failures are rejected: missing body, stale facing, busy/partial
job, swapped identity, reused UID, incorrect VRAM texels, stale page generation,
missing polygon, transparent pixels, and NULL body. It also checks capture/map
parsing and compilation of the 96-tick route.

This does not cover every scene, GPU occlusion, arbitrary camera placements,
portrait transition, crowded map, or physical PS1 timing. The independent shared
core tests cover deferred-batch eviction, all 48 body slots, lazy modes, orphaned
preview jobs, and scheduling fairness; the GBA policy fixture rejects voluntary
slices to exercise its deadlines. Hoof prebuilds its residents' directional
images and uses a distinct PS1 framebuffer renderer, so this original-game cache
observer is intentionally not applied to Hoof.

## First-person draw distance and pacing

`test_view_distance.py` uses the same canonical original disc and existing
`COMBAT 3` first-person scene as `scripts/perf_combat.txt`:

```sh
python3 ps1/harness/test_view_distance.py --self-test
python3 ps1/harness/test_view_distance.py --build ps1/build \
  --out ps1/build/view-distance --emu /path/to/pcsx-redux \
  --bios /path/to/openbios.bin
```

At Normal (18 cells) and Near (12 cells), the read-only observer checks 64
consecutive turning ticks. It requires the selected distance and completed
camera far plane to agree, a live first-person player, and emitted world
geometry/GPU primitives. It records the renderer's measured CPU work and
requires the camera yaw to change. The separate `view_distance_test.c` host
fixture places a fullbright body near the distance boundary and changes the
workload; the emulator route does not edit the map or place synthetic actors.

Each mode also runs 180 idle ticks and 180 turning ticks uninterrupted between
`fps`/`fpsend`. No observation, screenshot or mailbox command occurs inside
those windows. The existing harness reports presented FPS and the vsync gap
histogram; the idle window retains `perf_combat.txt`'s 27 FPS regression floor.
Turning-window measurements are retained for review without inventing an
unmeasured performance floor. `view-distance.json`, eight screenshots and the
raw observations are uploaded by CI. These are emulator measurements for one
finite route, not physical PS1 timing or an all-level performance census.
