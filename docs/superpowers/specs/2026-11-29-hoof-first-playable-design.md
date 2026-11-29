# Hoof: the first playable footprint journey

## Intent and authority

Continue the owner's request to bring the sequel into fruition alongside
improvements to the original game. Implement the already documented milestone
in `docs/sequel/PREPRODUCTION.md`: home, terrestrial footprint, sample custody,
laboratory delivery, shared analysis, restart, and a second eligible resident.
The owner has repeatedly authorized execution and verified direct-to-main
updates; this pass continues that work without another approval checkpoint.

This is a short playable opening slice, not the complete proposed campaign.
The primary first executable is a separate GBA cartridge using the existing
C99 engine. Portable mechanics remain usable by later PS1/DC/PS2 frontends.
The original four ports continue to build. No existing game content is removed.

## Approaches

1. Add more standalone mechanics tests: low integration risk, but no playable
   journey. This does not satisfy the new emphasis on bringing the sequel alive.
2. Add a browser/SDL frontend: potentially easy to inspect, but creates another
   rendering/input integration before using the existing console engine.
3. A separate Hoof GBA build using the existing renderer, controller loop and
   assets, with a portable mission model and isolated saves. Selected by the
   implementer because it delivers a real cartridge while retaining port reuse.

## Playable scope

- One connected United Park district, 24 by 18 cells of 64 world units.
- Two adult household residents (IDs 0 and 1), freely switchable at home after
  delivery or before pickup. This is a slice fixture, not a new population cap.
- Home at (224,864), survey edge at (1056,352), soil at (1184,352), sample at
  (1120,416), lab at (1248,864). Walkable routes connect all five places.
- D-pad movement, A for the contextual activity, B for the shared notebook,
  a home-only character switch, and an explicit save action. On-screen controls
  and next objective must be readable at 240x160. Held A must not repeat work.
- Prepare a survey kit by donating 14 of 20 household materials to institutional
  supplies once. Two observations and collection each contribute 20 survey
  points; the existing goal is 60. Delivery contributes 20 archive points once;
  three distinct analysis steps contribute 20 each, reaching the existing 80.
- Work consumes the existing two supplies per 20 points. No research is awarded
  merely by walking, reopening a screen, loading, or waiting at home.
- Record the sample site and collector persistently. While carried its custodian
  is the collecting resident. Delivery removes it from personal custody and
  retains the same institutional record. Switching while carrying is rejected
  with a clear explanation; there is no implicit sample teleport or duplication.
- The founder can finish everything. Alternatively, deliver, return home, switch
  to the second resident, and finish the same archive. No death is required.
- Home can explicitly advance one household day using the existing scheduler
  without a requested research project. Needs, pantry, jobs and funds remain
  real state. The short mission does not force annual aging or succession.
- No early coordinates, cosmic reveal or Parkship. The later 80–140-hour
  progression target remains a design target, not implemented playtime.

The district uses the familiar terrain, buildings and resident artwork. The
footprint is a visible impression in terrestrial ground, with survey markers;
it must not be a floating sign or a menu-only destination. The opening and
completion text clearly identify a playable slice and preserve the exact title
BOREagotchi TIME! at the EDGE of the UNIVERSE'S HOOF...

## Portable model and transaction

`sequel/slice/slice.h` exposes `HoofSlice`: existing `HoofWorld world`,
`HoofResident people[2]`, uint16 coordinates `x,y`, uint8 `flags`, and uint32
`site,collector,custodian,analyst`. HOOF_NONE remains the absent-ID sentinel.
Eight completion bits, in order: kit, edge, soil, collection, delivery,
comparison, sealing, report. Initial shared funds=60, food=6, materials=20;
institutional stock=0. Initial needs are 85 and both residents have adult/job
flags. Work-related need costs, if any, must be explicit and deterministic.

Public interfaces:

```c
#define HOOF_SLICE_PEOPLE 2u
#define HOOF_SLICE_WIRE 512u
#define HOOF_SLICE_W 24u
#define HOOF_SLICE_H 18u
typedef enum { HOOF_ACT_KIT, HOOF_ACT_EDGE, HOOF_ACT_SOIL,
  HOOF_ACT_COLLECT, HOOF_ACT_DELIVER, HOOF_ACT_COMPARE, HOOF_ACT_SEAL,
  HOOF_ACT_REPORT, HOOF_ACT_SWITCH, HOOF_ACT_REST } HoofSliceAction;
typedef enum { HOOF_PLACE_HOME, HOOF_PLACE_EDGE, HOOF_PLACE_SOIL,
  HOOF_PLACE_SAMPLE, HOOF_PLACE_LAB, HOOF_PLACE_NONE } HoofSlicePlace;
void hoof_slice_new(HoofSlice *s);
int hoof_slice_valid(const HoofSlice *s);
int hoof_slice_move(HoofSlice *s, int dx, int dy);
int hoof_slice_act(HoofSlice *s, HoofSliceAction action, uint32_t event);
HoofSlicePlace hoof_slice_near(const HoofSlice *s);
char hoof_slice_tile(unsigned x, unsigned y);
int hoof_slice_encode(const HoofSlice *s, uint32_t generation,
                      uint8_t *out, size_t size);
int hoof_slice_decode(HoofSlice *s, const uint8_t *in, size_t size);
```

Movement accepts one cardinal step of at most four units. Tile '#' or '~' is
blocked, all other authored tiles are traversable; out-of-map is blocked.
Use a 40-unit Manhattan interaction radius and a 64-unit home-presence radius.
Crossing home presence calls the existing world command with the next serial.
Other meaningful commands require a fresh, nonzero event greater than the
campaign serial. Reject invalid/stale/repeated/remote/out-of-order commands
without changing world, roster, specimen, supplies, location or generation.
Keep world generation unchanged until verified save completion.

The HFS1 512-byte envelope contains the unchanged two-person HFW1 checkpoint
(432 bytes), location and specimen state, zeroed reserved bytes and CRC32.
Reject invalid coordinates, unknown owners, impossible flags or research totals,
bad CRC, nonzero reserved data, and unsupported lengths atomically. The HFW1 and
all existing prototype formats stay unchanged; this does not migrate old saves.

## Save isolation and recovery

The new cartridge uses a distinct filename/title/game code and HFSV flash trailer.
The original game retains its existing DMSV trailer, boot names and formats.
Never call original-game scene/save harness commands from the Hoof frame loop.

The slice saves alternating generations in the existing two physical flash
regions. Read both before choosing a bank. Treat erased, corrupt/torn,
foreign-original-game, and unavailable storage distinctly. Never turn an I/O
failure or corrupt-only image into an empty game. Reject foreign data before
any erase/program operation. Recover a valid older generation if the newest
one is interrupted. Refuse ambiguous equal generations and generation wrap.
After writing, decode and compare exact readback before updating live generation.

Capture actual erase-sector/record sizes, linked RAM, stack reserve and observed
save/load stack high-water. The small fixture does not establish the storage
capacity of a future 500/1000-resident sequel world or physical-console safety.

## Adjacent original-game improvement

The measured Talk reply startup is 90.8ms. A profile covering that exact tick
attributes substantial work to dialogue lint boundary scans. Add a first-character
rejection before boundary decoding for ordinary nonempty rules and exact allow
phrases. Preserve leading/trailing wildcards, empty-rule behavior, hyphen and
space semantics, allow blanking, rule order, RNG and generated content. Add no
buffer or RAM reservation. Measure the same normal-ROM windows and compare
the complete deterministic Talk replay; keep the optimization only with parity.

## Acceptance

Native tests cover the real journey, rejected commands, independent observation
bits, exact resource/credit totals, switching without a life cost, malformed
envelopes, and failed-write recovery. Real mGBA processes exercise normal inputs
and restart after collection, delivery and second-resident completion. Also test
latest-bank corruption and unchanged first-game save bytes under the sequel ROM.
Inspect actual title, route, footprint, notebook and lab screenshots, plus frame
timing and memory. Run existing suites, independent review and exact-head hosted
builds. Deliver a verified Hoof GBA image alongside updated original-game ports.
