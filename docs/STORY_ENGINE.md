# The story engine

Package S2 of [`docs/design/story/SPEC.md`](design/story/SPEC.md) (with its
binding §12) turned Story Mode from C tables into data: one resident
bytecode VM runs every conversation, episode, side mission and "Later"
callback; the words live in compressed text packs; the story's own save
chunk `STRY` keeps what the old flags could not. This page is the
reference for writers (the `.dsc` language) and for engine work (the VM,
the packs, the save, the verbs, the minigames, the PS1 window).

The timing half (beats, tweens, camera effects, dialogue codes) is
[`docs/TIMING.md`](TIMING.md) (package S1).

## The pieces

| File | What | PS1 |
|---|---|---|
| `core/src/scriptvm.c` | the VM (`story_vm.h`), the line formatter, `story_rng`, `story_fingerprint` | resident |
| `core/src/txt.c` | the pack reader and the canonical-Huffman decoder (`txt.h`), the caption stash | resident |
| `core/src/stry_save.c` | the `STRY` save chunk (96 B), episode bits, side rows, migration of old saves | resident |
| `core/tools/textpack.py` | the `.dsc` compiler and all of its lints | host |
| `core/gen/text_*.c`, `txt_dict.c`, `side_table.c`, `possess_table.c`, `story_ids.h` | generated from `core/data/story/**/*.dsc` (`make -C core gen`) | `text_*.c` are not linked on the PS1 (`TEXT.BIN` instead) |
| `ps1/src/txtload.c` | the PS1 text window: `TEXT.BIN` sectors into resident slots | resident |
| `core/src/story.c` | the VM's host: `VM_EXT` / `VM_PUSHED` ops, conversations, callbacks, re-arming possessions | story group |
| `core/src/story_verbs.c` | the side-mission verbs | story group |
| `core/src/story_mg.c` | `SCENE_STORY_MG`, the side-minigame shell | `storymg` group |
| `core/src/story_timing.c` | `SCENE_STORY_TIMING`, the comic-timing press minigame | `storymg` group |
| `core/src/story_side.c` | the 49 old quests and the walker over the new S100-S217 rows | story group |
| `core/src/story_script.c` | the beat logic for Chapters 3-4 (the legacy port; Ch1-2 delegate to `story_ch12.c`) | story group |
| `core/src/story_ch12.c`, `story_ch12.h` | Chapters 1-2: the glue between the legacy beat spine and the `ch1/`, `ch2/` packs (cast, doors, talks, objectives, the `CB_C12` actions, the wrongness rows, idle lines) | story group |
| `core/src/story_recap.c` | the episodes' names, the reason of every goal, "Last time" after a load, the episode card's moment (SP3; docs/STORY.md "What just happened, and why") | story group |
| `core/src/cutscene_ch12.c` | the Ch1-2 beat stages: P0, the Bottle, F1 and the `CUTV_*` vignettes (fog, rite, gate) | cutscene group |
| `core/src/mml_mingle.c`, `mml_heehee_jingle.c` | `SONG_MINGLE`, `SONG_HEEHEE_JINGLE` | resident (`audio_songs`) |
| `core/src/dream.c` | `SCENE_DREAM`'s scripted mode (the story's own dreams, D1 / D2) | dream group |

Names follow SPEC R4: resident files never match an overlay group's regex
(`scriptvm.c`, `txt.c`, `stry_save.c`), overlay-only story code keeps the
`story_` prefix.

## The VM (`story_vm.h`, `scriptvm.c`)

A script is an array of 4-byte ops `{u8 op, u8 a, u16 b}` in a pack. Script,
text and beat ids are all `pack:7 | index:9` (R6). The VM state is ~84 B of
`.bss`: the script, pc, a 4-deep call stack, 16 vars (`v0..v15`), the open
choice's labels and the last host op.

`vm_tick()` runs ops until one waits, and returns:

| Result | Meaning | The host |
|---|---|---|
| `VM_IDLE` | no script | — |
| `VM_RUN` | running or waiting (a box, a WAIT, a beat) | call again next tick |
| `VM_EXT` | a host-kind op is in `vm_ext_op()` | handle it in scene code, call `vm_tick()` again (same tick) |
| `VM_PUSHED` | a `PUSH` / `HOME DEFEND` / `HOME VISIT` | push the scene; after the pop, `vm_resume(result)` (var 0) |

**Resident code never calls overlay code (SPEC C6).** The VM runs text,
flags, vars, jumps, calls, waits, audio, camfx, inventory, the house's
resident API (`house_api.h`), `TIME`, `LATER`, `RNG` and `STASH` itself.
Everything that needs scene code comes back as `VM_EXT`: `CAST`, `NPC`,
`CAM`, `TELEPORT`, `BEAT`, `INSERT`, `CUT`, `FREEZE_CAP`, `TINT`, `REWARD`,
`BEFRIEND`, `SET_BEAT`, `POSSESS`, `UNPOSSESS`, `NATIVE`, (E0) `SHOW`. The overworld
(`story.c host_ext`) is the host today; a cutscene, the house or combat
host the same way.

**Dialogue.** `SAY` decodes the line, formats it and copies it into the
dialogue queue entry at once (nothing resident points into a pack), so a
script's lines queue in order. Every op that is not a line, a choice, a
flag, a var, a jump (`JMAT` too), a call, `LATER`, `RNG`, `GIVE`/`TAKE`, `QUEST` or
`STASH` waits until the box has closed: a sting or a push lands after the
reader dismissed the line before it.

**Text codes** in `SAY` / `CHOICE` lines: `@P` the player, `@E` the pet,
`@T` the conversation's subject, `@D` its demon, `@V` Vex's flavour of the
day, `@0..@9` a VM var, `@@`. The typewriter codes are S1's (`{.} {..}
{...} {d} {!} {big}…{/} {w} {r} {punch} {p n} {cut n}`, `/` a line break,
`//` a page break); `textpack.py` rejects any other `{code}`.

**Endings, mature slots and the Mature guard (E0; `ending.h`, `pack.h`).**
Two ops and two push kinds, appended (ids are stored in packs):

| Op / kind | Operands | What happens |
|---|---|---|
| `OP_JMAT` (56) | a = level (`MATURE_CENSORED` 1, `MATURE_ON` 2, `MATURE_PACK` 3) \| `JMAT_NOT`, b = label | the VM jumps if `opt_mature()` is at least the level (with `JMAT_NOT`: below it); pure rule `vm_jmat_hit(a, level)`. Runs in the VM, no wait |
| `OP_SHOW` (57) | a = `PK_KIND_CG` / `PORTRAIT` / `FIGURE` or `SHOW_OFF`, b = the art index | `VM_EXT`: the mature-slot scene (E2) or the ending card (E1) draws the pack's or the ending's art; the overworld host ignores it |
| `PEND_ENDING` (16) | arg = `ENDING_*` (0..14) | `VM_PUSHED`: `SCENE_ENDING_CARD` (E1). Until E1 hosts it, `story.c` resumes at once with 1 |
| `PEND_MSLOT` (17) | arg = the slot, 0..63 | `VM_PUSHED`: `SCENE_MSLOT` (E2): the pack's scene or the fade-to-black fallback; result in var 0 |

`opt_mature()` is U0's (OPT_MATURE: Off / Censored / On / On + pack); until
U0 lands its weak default in `core/src/weak_endings.c` says Off, so every
guard takes its cutaway. The endings contract (`ending.h`): 14 endings
`ENDING_E01..E14` (4 good, 4 bad, 3 secret, 3 sexy; the sexy ones hidden
while Mature is Off) and the very secret bonus `ENDING_NOPE` (index 14,
not one of the 14), unlock ids `UL_STORY_END(k)` = 711 + k, the 32-byte
`DoomoEnds` record of the `ENDS` chunk, the romance routes and
`mature_adult_ok()`; every function is weak in `weak_endings.c` (nothing
seen, nobody qualifies, no pack) until E1 / E2 define the strong ones.

**Determinism (C18).** `story_rng(ctx)` is an xorshift of `doomo_town.seed ^
day ^ beat ^ ctx`; every caller passes its own documented ctx (`RNG` ops:
`0x524E0000 | pool`, the timing game's drift: `0x54494D00 | ...`). No wall
clock. `story_fingerprint()` hashes `STRY`, the story flags, chapter and
beat (the I9 parity checks; the runner's `story-fp`).

## The `.dsc` language (`core/data/story/<package>/*.dsc`)

```
@pack ep16 kind=episode chapter=1 minutes=30
@mission S135 giver=69 side=hill ch=2-3 verbs=find,timing chain=J step=2 requires=S134
        later=10m offer=s135_offer active=s135_again title="Three Nights" trophy="Nobody Knows Who"
@possessor name="TALLYWORN" host=steamy name_res=712 offer="A|B|C|D" clue="a|b|c|d" skin=EXS_STANDARD
@armed steamy row=0 from=C2_SCREAM to=C2_EXORCISE unless=SF_STEAMY_SAVED|SF_STEAMY_LOST
string NAME "a named line (TXT_NAME in story_ids.h)"

script s135_offer
  say fizz SURPRISE "It beeps at everything." [HEART]
  choice nar "Three nights?" { "Sure." -> yes ; "Later." -> no }
yes:
  quest S135 active
  push timing pattern=three skin=thump
  jlt v0 2 meh
  reward 50 furn=vapor_detector
  later 10m s135_later
no:
end
```

* **Pack kinds and caps** (bytes, packed): `episode` 12 KB, `common` 6 KB,
  `side` 8 KB, `feast` 10 KB, `legacy` 12 KB. At most 128 packs of 512
  strings / scripts each. A pack may span files (`@pack` again with the
  same kind).
* **Ops** (one per line; `WHO` is `nar`, `me`, `target`, a cast name or a
  resident id; `vN` is a var): `say WHO [EXPR] "line" [HEART|PUNCH|PILL|SHOUT|DEADPAN|GURGLE]`,
  `choice WHO "q" { "a" -> L ; "b" }`, `player_line`, `setf/clrf FLAG`,
  `jif/jifn FLAG L`, `jlt/jge vN VALUE L`, `jmp L`, `setv/addv vN N`,
  `beat BEAT_*`, `give/take ITEM [n]`, `reward H$ [ITEM [n]] [unlock=ID] [furn=KEY]`,
  `befriend WHO n`, `possess WHO ROW`, `unpossess WHO`,
  `push KIND [ARG] [captions=NAME,NAME]` (kinds: `combat exorcism exo_practice
  cutscene pet workshop creator credits home cooking concert dream timing
  minigame other`; every ARG must be listed in `core/data/story/push_args.txt`,
  C12; a side pack's `push combat` needs `captions=`),
  `push timing pattern=three|knock|prayer|rimshot skin=thump|laugh|bell|heart [drift]`,
  `stash SLOT "line"|NAME`, `verb escort|find|photo|deliver [WHO] [cell=x,y] [map=hill|hell|park] [fragile] then=SCRIPT`,
  `native CB [arg]` (legacy glue only), `wait/hold/waita N`, `sfx SFX_*`,
  `music SONG_*`, `mute [n]`, `duck gain n`, `tapestop [n]`, `resume_on_beat`,
  `shake SHK_*`, `punch dx dy`, `flash PAL_* level frames`, `fade level`,
  `pal PAL_* level`, `tint TINT_* level`, `iris [heart] r`, `cut shot`,
  `insert id 3|4`, `freeze_cap style "caption"`, `cast WHO x y [arg]`,
  `npc WHO NACT_* [arg]`, `cam CAM_* [arg]`, `teleport MAPID_* x y`,
  `home HOME_* [arg]`, `quest S1xx offered|active|done`, `time day|night|advance n`,
  `rng vN pool`, `later Nm SCRIPT`, `call SCRIPT`, `ret`, `runbeat BEATSCRIPT`, `end`.
* **(E0) Endings and mature content.** `jmat [censored|on|pack] L` jumps when
  the Mature option is at least that level (bare: On); `jmatn [...] L` when
  it is below. A guarded moment reads (SCRIPT_STYLE §12.2):
  `jmat full` / `jmat censored mosaic` / the cutaway; the register lint
  (K3) refuses any `jmat` in a kid's or the pet's scene.
  `push ending E03|NOPE|ENDING_*` and `push mslot N` (both in
  `push_args.txt`). `show cg|portrait|figure N` and `show off` are only
  for packs marked `@pack NAME kind=... role=mslot|ending`.
* **Bracket codes** (the closed list, C14; anything else fails the build):
  `[R2]..[R26]` (a wait on the ladder), `[HOLD n]`, `[MUTE n]`, `[DUCK g n]`,
  `[TAPESTOP]`, `[SCRATCH]` (tape-stop 5 + `SHK_BRAKE` + mute 14),
  `[SILENCE]` (mute until the next `music`), `[WAIT A]`, `[FLASH Wa,b]`,
  `[SHK_*]`, `[DAY n]`, `[NIGHT]`, `[NO BUTTON]`, `[NO GAG]` (lint markers),
  `[INSERT n]`, `[EXPR x]` and the expression names (`[SAD]`, `[SHOCK]`, ...:
  the next line's expression), `[SFX x]` and the SFX names (`[TINK]`, ...).
* **Beat scripts** (`beatscript NAME ... end`): `LABEL:` lines and
  `+FRAMES op args ; op args` (S1's `beat.h` events; `L_PUNCH` and
  `L_BUTTON` are label ids 30 and 31).
* **The compiler rejects** a page over 3 x 28 at 240x160 (legacy packs
  page automatically and are exempt), more than one `{d}` in a script, a
  jump to an undefined label, an unknown name, a pack over its cap, a
  mission without `later=`, "Ten years I" outside Ep 4.1 / S139 / S179 /
  S187, an option over 27 characters, an unlisted push arg, (E0) `show`
  outside a `role=mslot|ending` pack, a built-in pack past id 111 (ids
  112..127 are the user packs').

`make -C core gen` runs `textpack.py`; `make -C core check-gen` regenerates
everything byte-identical. Fix a failing lint in the `.dsc`, never in
`core/gen/`.

## Packs (`txt.h`, `txt.c`)

Each pack: a 40-byte header (`'TX'`, version, id, counts, flags = legacy |
kind << 4), then the string offsets, the scripts (`{first_op, n_ops,
n_labels, pack}`), the ops, the beat spans, the beat events (8 B) and the
Huffman streams. The codec (SF §16.3): symbols 0..255 are bytes, 256 + k is
one of 256 dictionary words and phrases chosen over all text; one global
canonical Huffman code (lengths ≤ 16) in `core/gen/txt_dict.c`. Decoding
is per string into the caller's buffer (~15 cycles a bit).

`txt_plat_pack(p)` says where a live pack's bytes are: `core/gen/text_dir.c`
points into ROM on the GBA and native; on the PS1 `ps1/src/txtload.c`
points into its window and `txt_plat_load(p)` reads the pack from
`TEXT.BIN` (a build product, never committed: sector 0 = `{'TEXT', n, n x
{sector, bytes}}`, then every pack sector-aligned; CMake runs `textpack.py
--bin` and `iso.xml` puts it on the disc).

**(E0) Flags and user packs.** The header's flags word is `TXF_LEGACY` (1),
`TXF_RAW` (2) and the kind in bits 4..7. A `TXF_RAW` pack stores its
strings as plain NUL-terminated bytes (the streams section; `txt_get`
copies them, one flag test on the decode path): that is what a **user
pack** is, the scene scripts of a player's content pack (E2, E7), built
outside the game where the shared dictionary is not available:

    python3 core/tools/textpack.py --user SCENE.dsc --out SCENE.bin [--pack-id 112..127]

One `@pack` per file, strings and scripts only (no beat scripts, missions
or possessors), only the ops of `pack.h`'s `PACK_OPS_LO/HI` whitelist (say,
choice, waits, vars and their jumps, story flags read-only, sound, screen
effects, `call` inside the pack, `jmat`, `show`; never a flag write, an
item, a push, a callback, time or a built-in script), the usual box and
cap lints. Pack ids 112..127 are reserved for them: a content pack's
`PK_KIND_SCRIPT` entry is registered with `txt_user_set(id, bytes)`
(checks the id, the magic and the raw flag), after which script
`TXT_ID(id, k)` runs in the VM like any other. Built-in packs are never
raw. The fixture `core/tests/fixtures/e0_user.dsc` is rebuilt by
`make -C core story-check` and compared byte for byte with
`e0_user.pack`; the eight `core/tests/fixtures/e0_bad/*.dsc` must fail.

**The caption stash (C5).** `txt_stash(slot, id)` decodes a line into one
of 4 resident 64-byte slots; `stash` ops and `push ... captions=` fill it
before a push, so a scene in another overlay group (combat's HUD, the
scripted dream, the text-entry game) reads its lines without the story's
packs.

## `STRY` (`stry_save.c`, story.h `DoomoStry`)

Exactly 96 B, version 1, written after the town in the save stream
(`save_ext.h`, `doomo_save_ext_story2`): the house phase, 38 episode bits,
branches, the 118 side rows x 2 bits (0 none, 1 offered, 2 active, 3 done),
knocks, nests, clues, the Feast state, Grumbleguts' story-only counters,
the spawner cooldowns and four pending `LATER` callbacks `{script, due
game-minute}`. There is no spare byte: the next field needs `STRY` v2.

**Old saves (C19).** A save without `STRY` resets the chunk after the town
body is read; `reset()` tells a new town (quest 0, `SF_STARTED` clear) from
a migration and derives the episode bits and the house phase from
`doomo_town.story.quest`: the 28 legacy `BEAT_C*` ids alias onto episodes
(`story_beat_episode`) and are never reordered.

**Authored possessions across a reload.** exorcism.c's armed possessor
slots (S3) are not in the save. The story re-arms them: on every resume
(`SCENE_STORY` continue, a debug jump, a new game) `story_rearm_possessors()`
clears the slots and arms every host that is still possessed inside one of
its `@armed` windows (the beats in which that row is the story's
possession, unless a flag says it is over). Any other possession is the
sim's own pick: `exorcism_authored_row()` no longer guesses (the
`INTEGRATION_TODO` S3.M1 risk; tests `possessor_survives_a_reload_in_story_mode`,
`story_save_round_trip_mid_story`).

## Side missions S100-S217

`@mission` headers become `core/gen/side_table.c` (`StorySideRow`, 26 B,
indexed by mission number - 100; unwritten rows are kind 0). The walker
(`story_side.c`) offers a mission when its giver is fine and
`story_side2_gate()` says so: inside its chapter window, after `requires=`,
part k of a chain after part k - 1, at most one part of a chain per
chapter, and parts 3+ of a chain that crosses the Wall only from Ep 4.1.
Talking to the giver runs `offer=` (state 0 / 1) or `active=` (state 2);
the scripts set the state (`quest S1xx active|done`). Hillvile givers stand
in the invaded town in Ch3 (`story_side2_giver_map`). The 49 old quests
keep their table and their bits in the story flags.

**S4 additions.** `@mission` takes `at=X,Y` (where the giver stands on
their map: `StorySideRow.spot`, the row's padding byte, into
`doomo_side_spots`; in Ch3 the Hillvile givers shelter around the church
instead), `after=BEAT_*` (an episode that must be done first: the `tag`
byte) and `hint="..."` (the quest log's line, stored right after the
title: hint id = title id + 1). Every `@mission` header lives in the one
index pack `quests` (`core/data/story/quests49/index.dsc`; reopen it with
`@pack quests kind=side` above each header), with the 49 old quests'
titles and hints: the PS1 keeps one side pack resident, and a quest log
reading titles from many packs would re-read the disc every frame. The
missions' scripts live in their own side packs, loaded when a script
starts; `story_text_prefetch` loads only the index. The old quests'
offers and thank-yous are re-timed scripts (`q49a`, `q49b`): the offer ends
on the accept choice, the thank-you is followed by the table's reward.
`native CB_SIDE_HAVE ITEM_X` (and `CB_SIDE_STATE`, `_NIGHT`, `_STATUS`,
`_QUEST`, `_MONEY`, `_DAY`, story_int.h) put an answer the VM cannot get
by itself into var 0. The overworld keeps a running verb's resident (the
escort's follower, the photo's subject, the delivery's recipient) on the
map through cast refreshes, and Ch3-5 idle lines let a side mission's
business go first (`story_ch34.c idle()`). The verb key is SF sec.14's
(`fetch deliver find photo combat exorcism weld pet minigame fishing
cooking concert housing creator escort timing`; talk is implicit).

**The thread first (SP4, `story_side.c`; test `test_side_thread.c`).**
`@mission ... thread=1` marks a mission that carries the town's mystery
(`StorySideRow.kind` 2). There are twelve: S107 S108 S121 S127 S134 S135
S137 S142 S157 S158 S196 S199. Their givers show a purple "?" and come
before all others when the map is filled (`side_cast()`): first the people
you work for, then the thread, then the rest. While a thread mission waits
to be taken, Chapters 1 and 2 show at most three other people who ask: this
chapter's offers before older ones, missions and errands by turns. Whatever
you take makes room for the next, and a giver you meet by chance still asks.

**Nobody pops in or out (SP4, `overworld_npc.c`).** When the cast changes,
whoever is in view stays. Somebody whose part is over becomes a passer-by,
somebody new waits until their spot is out of view (`ow_sees()`,
`ownpc_cast_tick()`, at most eight wait). Only what a scene asks for with
`cast` happens at once.

**A second game in one session (SP4).** `story_session_reset()` (story.c)
clears everything the story keeps outside the save: a running verb, the
counted friends, Interlude III's step, who asked last. Every load and every
new game calls it. Put a new static of the story there too.

**Batch A** (`core/data/story/side_a/`, 54 missions: chains A-J and S,
S143-S150, the grafts S196-S204; one side pack per chain or pair, each
under 8 KB). Every mission is offer -> task -> the comic beat on the
ladder -> the heart (or the scare) -> reward (`furn=` keys are the
catalogue's `reward Sxxx` rows) -> its Later. Rules learned the hard way:

* **Grafts** (rows from `STORY_SIDE2_GRAFT_FIRST`, S196+) sit outside the
  one-part-per-chapter count: a graft may follow a part of the same chapter
  and finishing one holds nothing back; "part 3+ of a cross-border chain"
  counts the chain's own parts. Without that, sec.14's chapter table
  (S196 + S107 in Ch1, S118 + S201 in Ch3, chain B's grafts in Ch4) could
  never finish (`side_a_chains_can_finish`).
* **One resident, two lists**: talking to a giver hands in an old quest
  that is ready first, then runs the S100+ mission under way, then the
  offers (an old one and a new one take turns, so declining one never hides
  the other), then an old quest's "still on it?" (`story_side.c side_npc`).
  On the map the giver keeps the old quest's spot and shows both "?".
* **Verb cells** must be walkable on every map the mission can run on (the
  invaded town in Ch3 has rubble where the town has grass); a `deliver`
  always names the cell its resident is put on (`cell=`), so the delivery
  never depends on the plot's cast; a delivery across the Wall carries a
  `# map=hell|hill` comment for the checker.
* `native CB_SIDE_CHAPTER` (the chapter, 1..5), `CB_SIDE_ONCE SONG_X` (play
  a song once and list it in the jukebox), `CB_SIDE_MUSIC` (the map's music
  back after a `[SILENCE]`).
* Decorate-for: `push home 0x4004` then `home DECORATE_FOR <id>` with the
  layouts of `core/data/home/layouts_a.txt` (4 Mr. Flops's corner, 5
  Steamy's bath house, 6 Towers 7B, 7 Mascotty's room, 8 the shared flower
  bed).
* The reverse rite (S133): `possess sprinklepop 10` arms exorcism row 10 on
  a soul that is lost; autowin un-fails it too (story.c).

**Batch B** (`core/data/story/side_b/`, S5, 55 missions: chains K M N O P
Q R L U T V and the stand-alones S176, S178-S182, S187, S191, S192, S195,
S211-S217; one side pack per chain or pair, `s139`/`s179`/`s187` for the
three "Ten years I" missions). With batch A the table is complete: 118 rows,
109 live, the 9 retired ones empty; chapter counts 17/19/18/32/23 (by first
chapter); every verb used. What batch B added:

* **The post-game is exempt** from one-part-per-chapter (`story_side2_gate`,
  `chapter < STORY_CH_DONE`): chains L, U and T live in Chapter 5, which has
  no chapter after it to space them out; their Laters do.
* **S186, the Feast,** is a live row with no scripts, title or spot yet (the
  Feast package writes them): it keeps chain T's count and the table's
  counts honest; `test_side_table.c` knows the exemption.
* More `native` questions and actions (story_int.h, `side_callback`):
  `CB_SIDE_NEWS` (the Later's headline, stash slot 0, goes to the Herald:
  only the four news-ticker Laters, S140 S156 S168 S191), `CB_SIDE_GRUMBLE
  GRB_DISH|GRB_EXES n|GRB_PACIFIST` (Grumbleguts' story-only counters),
  `CB_SIDE_FRIENDS`, `CB_SIDE_BRANCH 0|1|2` (Wisp's answer in Ep 4.4, the
  Say It line, the Feast: that 2-bit field of `STRY.branch`).
* **Reserved callback blocks (K0, LIFESIM_PLAN R6)** right after
  `CB_SIDE_BRANCH`, still in `side_callback`'s 64..127: `CB_LIFE_FIRST..+15`
  (84..99, LS5's life sim hooks), `CB_END_FIRST..+7` (100..107, E1's ending
  picker), `CB_ROUTE_FIRST..+7` (108..115, romance routes) and
  `CB_FAM_FIRST..+7` (116..123, F5 pets / uplift and F6 loss; LIFESIM_PLAN
  section 6); 124..127 stay free. A package
  names its callbacks inside its own block only; an unfilled id does
  nothing (`test_contracts_k0.c`).
* **Decorate-for with its layout as the param** (`push_args.txt`): `push home
  0x4A04` = `HOME_ARG_STORY(HSM_DECORATE_FOR) | 10 << 8`, then `home
  DECORATE_FOR 10`; layouts 10-13 in `core/data/home/layouts_b.txt` (the
  two-door clinic, the gatehouse, the Florist's stall, Tallyworn's second
  wall). S208/S210 use the home goals (`0x4101..0x4501`, `HG_COSY ..
  HG_ETERNAL`); S210's Annex is the ETERNAL goal, not a layout.
* **After the Feast** (`SF_GRUMBLE_DEAD`): every Ch4-5 mission Grumbleguts
  appears in branches with `jif SF_GRUMBLE_DEAD` (S153 Big Snarl is the first
  patient, S159 Snarl sleeps under the mats, S162 Nox buys one rose, S174
  the exes hold a quiet supper, S216 nobody says "Hey.", S217 @E signs for
  him); his own givers' rows go quiet with him (the giver must be alive).
* Wisp's epilogue lines let Wisp's own missions go first (`story_ch34.c`,
  as `idle()` does for the others), so S168, S205 and S206 can be offered
  after the credits.
* A new game resets `story_side.c`'s session state (`story_side_reset`: the
  old-quest / S100+ turn and the chapter each chain last moved in).

**Grumbleguts** (`story_grumble.c`, R22 / C13) is roster resident 729; the
sim owns his friendship, romance, death and grave. `STRY.grumble` keeps
dishes fed (4 bits, capped at 15), pacifist (1), exes met (3) and, in bit
8, "the obituary line was posted". `story_grumble_dead()` is the Feast's
flag or a sim death; `story_rite_blocker(729)` is the graveyard's no-rite
clause (`fp_ghost_rite_blocker`, one marked hunk: "He went out full. The
rite won't take him."). **The dating ticker** ("Hell's Biggest Flirt", from
S173 on): once a day, at the first quiet minute after 13:00, the Herald runs
one line (`story_grumble_headline`): a flirt with an adult citizen - the
sim's romance gate and the roster's KID/TEEN traits both checked - the Gate,
Father Fuzz's horror, the black book, or his partner if the sim has given
him one; he is turned down kindly every time. After the Feast, one last
line ("...now reads 'deceased'.") and nothing more. Every line fits the
Herald's 63 characters; the toast is the short "Herald: Hell's Biggest
Flirt!" (35 characters fit a 240-pixel toast).

**Trophies (R8)** are not unlock ids: a done row with a `trophy=` name is
listed in the quest log's Trophies tab (`story_trophies()`).

## Verbs (`story_verbs.c`)

`verb KIND [WHO] [cell=x,y] [map=hill|hell|park] [fragile] then=SCRIPT` starts
one overworld verb (one at a time); the VM stays free, so the plot can still
talk, and SCRIPT runs with `v1` = the result when it ends. The HUD objective
shows the verb.

| Verb | The player | Result |
|---|---|---|
| `escort WHO cell=x,y` | walks WHO to the cell; WHO waits when you get 3 cells ahead and is lost after 5 s more than 9 cells behind | 1 arrived, 0 lost |
| `find cell=x,y` | walks onto the hidden cell; toasts say cold, getting warmer (9 cells), warmer (5), hot (2) | 1 |
| `photo WHO [cell=x,y]` | presses A facing WHO, 2-6 cells away, inside a ~53° frame; with a cell, WHO has to stand within 2 cells of it | 2 centred, 1 in the frame (a miss lets you retry) |
| `deliver WHO [fragile]` | walks slower (200/256; fragile 160/256 and no running) and talks to WHO | 2 perfect, 1 with spills |

The rules are pure functions (`story_escort_judge`, `story_photo_judge`,
`story_find_heat`) with their frames and distances in one table.

**Which town (SP4).** A verb belongs to one town. It is the giver's own
(`side=`), or the one that `map=` names when the task leads across the Wall
or into the park. In the other town the objective says so and nothing can be
found, photographed or delivered. **The cell has to be one that a person on
foot can reach.** S196, one of the town's mysteries, could never be finished
because its little grave lay inside the graveyard's fence.
`core/tests/test_walk.c` walks every mission and every old errand on foot and
fails when one cannot be finished (`MISSION=134` or `ERRAND=16` for one of
them, `WALK=1..3` for a trace).

**The person a verb needs (SP4).** `ownpc_send()` brings WHO to the cell when
nobody looks. If you stand at a photo's place and they are not there,
`ownpc_come()` lets them walk in from the edge of the picture, at a little
less than your pace. If there is no way on foot they hop in beside you. One of
the plot's people is only *lent* to a side mission (`NSF_LENT`): they go back
to their own spot when the verb is over and nobody looks. The same holds for a
`cast` line in a side pack: that person is a guest and the plot takes them
back.

## The story minigames

**`SCENE_STORY_TIMING`** (`push timing`; arg = `TPAT_* | (TSKIN_* |
TIMING_DRIFT) << 8`). A metronome clicks at 15 frames a beat; a ball hops
along the round's pattern and the last dot is the punchline: A within 2
frames is PERFECT, within 5 GOOD. Three rounds per pattern (the rule of
three 3-1, 3-1-2, 3-1-2-1; the knocks; Hattie's prayer; the rimshot). Skins
change the click, the punch and the crowd (thump, a laugh track, bell,
heartbeat). `drift` (S155) moves each beat by up to 2 frames, from
`story_rng`, so the player has to listen. Result: the rounds landed, 0..3.

**`SCENE_STORY_MG`** (`push minigame ID`, `story_mg.c`) is the frame around
S4's and S5's side minigames (`story_mg_a.c`, `story_mg_b.c`, read through
the weak registry pointers): a title card, the game's `enter/update/draw`
(update returns 1 + its result), a result card. On the PS1 the shell, the
timing game and the registry's games are the `storymg` overlay group (a
scene edge from the story, like the cutscenes). Built in:
`STORY_MG_TEXT_ENTRY` types the stashed answer (slot 1) to the stashed
prompt (slot 0), case and spaces forgiven (Sprinklepop's EXORCISM
UNFAILED).

The registry reader `story_mg_find` lives in `story_mg.c` (S4; stubs.c's
weak one is resident and would pin every registry game in resident RAM on
the PS1); `ps1/tools/ovl_plan.py`'s `LOCAL_REGISTRIES` lets the games load
with the `storymg` group (17 KB with S4's six, 36 KB with S5's seven too;
resident RAM unchanged).

S4's six (`SMG_A_*`, story_int.h; state in the scene scratch, 0 B EWRAM):
`SMG_A_HOPSCOTCH` (S150: ten stone slabs over lava, A on the beat, the pet
goes first; three sizzles lose), `SMG_A_ROLLER` (S143: paint the town sign,
the counter rolls 500 -> 1000 on the s12 ease), `SMG_A_WHACK` /
`SMG_A_WHACK_OFF` (S146: the lit cabinet, Father Fuzz pops up too - result
2 if you bonk him; switched off the imps come slower with glowing eyes and
the last one says "beep."), `SMG_A_BALLOONS` (S130: pop the grey ones, the
pink ones float into your bundle; a grey one left alone pops one of yours)
and `SMG_A_BOBBER` (S144: pull when the float dips, not when it twitches).

S5's seven (`SMG_B_*`, story_mg_b.c; scene scratch, 0 B EWRAM; every one
ends by itself with no input). Four engines: STEER - `SMG_B_BUBBLES` (S140,
the Fun Fair: the pet pops the clear bubbles from Vex's rig, the grape ones
must float away; the first is always grape) and `SMG_B_FIREFLY` (S195: pick
a heart / two faces / the fountain, it shows dotted in the sky; the pet's
glow leads the fireflies, a lit one passing a free point settles there;
result 1 + the shape; Glowbug helps after 90 s); BEAT, one judge for timed
presses and releases - `SMG_B_BUBBLES_STAGE` (S140, pop each bubble as its
ring closes), `SMG_B_NAPOFF` (S159, hold A to breathe in, let go to breathe
out, with Dozy Doe and Batty Betty upside down; Grumbleguts snores in
another key) and `SMG_B_DUET` (S184, two burners, flip the ready pan; every
third ingredient never lands); CHALK - `SMG_B_POEM` (S164, Clinker's board:
the 3-line text entry in chalk words, result 1 + the lines with a death);
SQUEEZE - `SMG_B_HUGS` (S216, hold A, let go in the hugger's zone; the
citizens' own portraits; Grumbleguts backs in rear first with the record
scratch and wants it all the way; the counter reaches 1,000). The static
sets are display lists (`scenery()`: rects, rounded rects, circles and
ellipses in 1/256ths of the screen, so one list serves both resolutions).
Code size: 9.8 KB of THUMB code and 2.2 KB of tables and words on the GBA
(over the SPEC's 8 KB line, which planned four games: the three restaged
ones - the stage, the duet, the hug line - are the difference; ROM only on
the GBA, the `storymg` overlay on the PS1, 0 B of resident RAM either way).
The Feast's clue rounds and fullness meter belong in `story_feast.c`, which
shrinks with the cut.

**Runner commands for side missions** (S4, `runner_main.c`): `side M
[STATE]` sets a mission's state (a chain's earlier parts), `talk ID` talks
to a resident, `cell X Y` steps on a cell (a find verb), `skip-to "TEXT"`
presses A until the dialogue says TEXT, `skip-to-scene NAME` until a scene
is on top, `skip-talk` until the conversation is over
(`core/tests/scripts/side_sample_a.txt`; S5's `side_sample_b.txt` pushes
each game with `push STORY_MG 2817..2823`, and `side_chains.txt` walks
chains K, R, U and T one offer at a time, answering "Later." with `wait 30`,
`press DOWN`, `press A` once the choice is open). `skip-to` matches the
text as shown: a `/` line break in the script is a newline on screen.

**Scripted dreams** (`push dream 0x4000|n`, `DREAM_ARG_SCRIPTED`): you
dream, the Peek is forced (no tiptoeing away), the vignettes are the row's
(D1 "Teeth Like Muffins", D2 "The Ninth Cloud") and the captions are the
stashed lines (slots 0-2, the wake-up line in 3), arriving as floating
letters. No stats change and the dream journal is not written.

## Other S2 hooks

* **Go inside**: the cottage's door menu has "Go inside" once you have the
  key and have seen it (`SF_HOME_SEEN`): `SCENE_HOME` with
  `HOME_ARG_OWN(HOME_COTTAGE)`.
* **Unlocks 677-710** (`unlocks_story.c`, R7): the 12 new cutscenes
  (gallery, granted when the story pushes them), the 9 new songs (the
  jukebox, granted the first time a script plays them in Story Mode) and 13
  misc entries (3 title variants, 6 Breach variants, 2 arena modes, 2
  creator part sets) that S3 / S5 content grants.
* **The HUD objective** is a resident copy that the story group refreshes
  every tick (`story_objective_refresh`), so combat's HUD and the quest log
  read it without pinning the plot's code resident on the PS1.
* **Debug jumps** to the 38 new ids set up the legacy beat in progress at
  that point of the story order, with every episode before it done
  (`STORY_ARG_DEBUG_BEAT + id` works for them too).
* **Runner commands** (`core/native/runner_main.c`): `seed N` (the town seed
  and `plat_entropy()` from now), `expect-text "..."` (the dialogue line
  contains it), `expect-flag F [V]`, `story-fp [HEX]`, and (P0) `lang
  CODE` (any code of `core/lang/languages.tsv`, L1: `en`, `es`, `pt-BR`,
  ..., ready or not: the language, as if picked on the Options page) and
  `expect-lang CODE` (fails unless that is the language now). The
  GBA / PS1 harnesses get the same commands from H2 / H3 (SPEC C2).

## Chapters 1-2 (S2 content)

P0, Ep 1.1-1.6, Interlude I, Ep 2.1-2.7, F1, D1 and the Bottle
(story_final.md §9-11) are VM content in `core/data/story/ch1/` and `ch2/`:
one episode pack each (`ep11` .. `ep27`, ≤ 2 KB), `p0`, `int1`, `f1`,
`d1`, and a chapter-common pack per chapter (`ch1`, `ch2`: the HUD
objectives, the cast's idle lines, the W1-W15 wrongness captions and
scripts, the `@possessor` / `@armed` rows of TALLYWORN and WHEEZLE). About
22 KB packed in all.

**The spine.** The 18 legacy beats `BEAT_C1_ARRIVE` .. `BEAT_C2_CELLAR`
stay the saved spine (old saves and `test_story.c` keep working): each
holds an episode or two, and `quest_step` is the stage inside the beat.
`story_set_beat` marks every episode that comes before the beat's episode
done (`STRY` episode bits), so the debug jumps, the gallery and the
`expect-flag` checks agree. `story_script.c` hands every Ch1-2 beat to
`story_ch12.c` at the top of each function (`ch12_beat(b)`), which answers
from tables: who stands where (`cast_rows`), whose talk runs which script
(`npc_rows`: a flavour line lets a side quest's business go first; a
door is its keeper's plot line), what the HUD says, where its arrow
points, what starts by itself on an idle overworld (`script_auto` from
`story_vm_pump`: P0 before the first day, the hatching, the thumping, the
interlude, the Ch2 mornings). Scripts change the state with VM ops and the
`native CB_C12 C12A_*` actions (`story_ch12.h`).

**The beat stages.** `story_push_cutscene(CUT_P0 | CUT_BOTTLE | CUT_F1 |
CUTV_FOG | CUTV_RITE_FAIL | CUTV_GATE_CRACKS)` (the `CUTV_*` args
0x120.. are in `push_args.txt`) opens `SCENE_CUTSCENE`, whose S2 hunk hands
them to `cutscene_ch12.c`: the beat script comes out of the episode's pack
(`txt_beat`), the captions are text ids, the host kinds SHOT, CAPTION,
POP (an object and its `TWT_*` table), INSERT (3-4 frames drawn instead of
the stage) and IRIS are handled there, and the stage draws from the shot,
the shot's age, the caption count, the pops and `beat_age(L_PUNCH)`. The
scenery is tables of prims in stage units (s px, s = 1 or 2) around an
origin, because on the PS1 the file sits in the cutscene overlay and that
group is the slot's size class. Grumbleguts is drawn by `grumbleguts_gfx`
as built (cartoon-modest; his lines are the director's notes').

**The PS1 text window** has a third resident slot for the chapter-common
pack (2 KB, `txtload.c`): objectives, idle lines and wrongness captions are
read while an episode runs and must not evict it. A common pack too big
for it falls back to the episode slot. An episode that `call`s into
another pack (D1, F1) evicts the episode for that span; the VM reloads it
on return (`bind`, one ~0.1 s read).

## The legacy port

The old beats of Chapters 3-4 still run as C glue in `story_script.c`
around the `legacy` pack (`legacy_ch34.dsc`, which S3 replaces); the 49 old
side quests' text was the `legside` pack until S4 re-timed it into
`quests49/` (the `quests`, `q49a` and `q49b` packs). `legacy_ch12.dsc` is
gone: Ch1-2 are the packs above.

## Tests

`test_story_vm.c` (every op, the stash, verbs, the minigames, the walker,
`STRY` and its migration, `story_vm_scripts_valid`), `test_textpack.c`
(the codec round trip, the box), `test_story_lint.c` (`beat_script_timing`,
`silence_budget`, `story_style_rations`, `story_length_budget`; the chapter
gates bite once a chapter has episode packs with declared minutes),
`test_story.c` (the playthrough, debug jumps to all 66 ids, `STRY` at every
episode boundary, Go inside, the reload), `test_exorcism_authored.c` (the
re-arm), `test_story_ch12.c` (every beat stage plays to its end and START
skips it, every Ch1-2 beat has its pack, objective and target, the
wrongness rows and idle lines decode, the two songs are real),
`test_story_recap.c` (every goal of the main story has a reason that fits the
box and the quest log, every episode has a name, one card per episode, one
"Last time" per load). Runner:
`story_engine.txt` (the timing game, the minigame shell, the scripted
dream, the Trophies tab, the story checks; both resolutions, no stubs),
`story_p0.txt` (the prologue, shot by shot), `story_ch1.txt` (P0 skipped,
the card, the arrival, Ep 1.1, the quest log, the fog), `story_int1.txt`
(the interlude to the Ch2 card), `story_ch2.txt` (Ep 2.1-2.2 and every Ch2
stage). GBA: `gba/harness/scripts/story_ch1.txt` (`make -C gba
test-story`, part of `test`) measures the stages' fps: P0 23-30, the fog
30, the gate 24 (gate: ≥ 15).

Register (E5): `test_story_register.c` holds the PG-21 kid rules over the
compiled packs (K1, K2, K4 and the caps, read from the ops, the beat
scripts a script runs, **every beat script on its own** (C code plays the
cutscene ones directly), the side-mission givers and the `@scene` globs
that name a pack, like P0; the `@scene` entries that name a script, verbs
and `jmat` are the source lint's), checks the matcher (hyphenated and
cut-off words) and that `register.tsv` and `kid_cast.txt` parse and match
the roster.

Side missions: `test_side_a.c` (S4), `test_side_b.c` (S5: the batch's rows
live, titled, spotted and reachable; the seven `story_mg_b` games end, the
poem scores 1/2/3 deaths as written, the hug line reaches 1,000; the six
songs pass `audio_song_check`; layouts 10-13; Grumbleguts' counters, 2,000
days of ticker lines with no child in them, the obituary once, the no-rite
lock; S142, S164, S166, S183, S206, S211 and S216 - alive and after the
Feast - through the real talk path) and `test_side_table.c` (the table-wide
rules of story_final.md sec.14: 118 / 109 / 9 retired, the chapter counts,
every verb, both towns' givers, chains monotone and finishable, the post-game
exemption, no chain withholding its button - `[NO BUTTON]` or `[NO GAG]` on
the ending - twice in a row, exactly four ticker Laters, Grumbleguts' LOVE
lines never in a child's conversation; the markers the compiler drops are
read from the `.dsc` sources). Runner: `side_sample_b.txt`, `side_chains.txt`.

## Script tools

Package P0 of the script rewrite: the guardrails every rewrite package
(W1-W19) works inside. The rules they enforce are written up in
[`design/story/SCRIPT_STYLE.md`](design/story/SCRIPT_STYLE.md) (the style
guide) and [`design/story/SCRIPT_LOCKS.md`](design/story/SCRIPT_LOCKS.md)
(what must not break). None of these tools writes to `core/gen`.

| Command | What it does |
|---|---|
| `make -C core story-check` | Runs the checks below (the Spanish TSVs, the locks, the sizes, the set-up ledger and the register lint with their self tests and (E0) the user pack fixtures); part of `make -C core test`. `STORY_ES=strict` makes stale or missing Spanish fatal (the default, `STORY_ES=rewrite`, only reports them while the English is rewritten) |
| `python3 core/tools/textpack.py --check-es [--allow-missing] [--allow-stale]` | The Spanish story TSVs against the packs. Exit 1 on: a stale row (its English is no longer a string of the pack; listed by file and line), a missing translation (unless `--allow-missing`; **every** pack is translated, so a pack with no TSV or with every Spanish cell empty counts as all missing), a Spanish line over the box (option over 27 characters, a page over 3 × 28, a line over 199), a Spanish pack too big for any PS1 slot, or an **English** side or common pack that falls out of its PS1 slot (side over 8,192 B, common over 2,048 B) into the episode slot, where it would evict the running episode's pack (`ps1/src/txtload.c`). Warnings only: a Spanish pack over its kind's cap, and a Spanish pack out of its PS1 slot. (The plan's "a Spanish blob over its English cap fails" is deliberately a warning: a Spanish pack over its cap loads from slot E, the hard Spanish limit, 12 KB; the L8 Spanish batches keep every pack under its cap.) Baseline (P0): 0 stale, 0 missing, 0 overflow, 0 out of slot, 2 warnings (the Spanish `quests` pack, 8,560 B). Since W5 shortened the quest index (English `quests` 7,968 -> 7,552 B) the Spanish `quests` pack is under slot S again (7,824 B) and the warnings are 0 |
| `python3 core/tools/textpack.py --sync-es` | Rewrites every `core/lang/story/<pack>.tsv` in pack string order: keeps every translation, refreshes the `# where` column, moves stale rows into a trailing `# STALE (reuse when retranslating)` block (`#~ ` lines, which the compiler ignores) and appends new strings as `TODO` rows. A pack with no TSV yet gets one, every row `TODO`. On the unchanged tree it rewrites every file byte-identical |
| `python3 core/tools/textpack.py --sizes` | Every pack: English and Spanish bytes, the cap, the English headroom (keep 5%), the PS1 slot and what is left in it. Flags the English under 5% headroom, a side or common pack within 10% of its own PS1 slot, and every slot fallback (at P0: `quests`, 176 B of English headroom and of slot S, its Spanish fell back to slot E; `ch1`'s Spanish, 164 B left in slot C. After W5: `quests` 640 B of English headroom, both languages in slot S) |
| `textpack.py --es-dir DIR`, `--data DIR` | Read the TSVs / the `.dsc` tree from elsewhere (tests and scratch copies) |
| `python3 core/tools/story_opslock.py --check` | The two locks next to the `.dsc` sources. **`save.lock`** (hard): pack ids, the ids of every `later` target (`STRY.later` holds script ids), the mission rows, the possessor rows and the 587 `SCR_`/`BSCR_`/`TXT_`/`PACK_` names the C code uses. **`flow.lock`** (soft): every script's ops without its `say` lines, text masked, jumps as positions, plus the beat scripts, the `@` rows and the pack attributes. Prints the first differing op per script |
| `story_opslock.py --write` / `--write-save` | Regenerate `flow.lock` (a deliberate restructure, with the reason in the commit) / `save.lock` (only with a save-format change: never to make a rewrite pass) |
| `python3 core/tools/story_stats.py [PACK...] [--csv FILE]` | Style metrics per pack: lines, words, words a line, narrator parentheticals %, two-word non-option lines %, pause codes a line, ominous keywords %, `{d}`, HEART and PUNCH counts, `box27`: lines said beside a portrait (any speaker but the narrator) that need a 4th line at the real 27-column width (`ui_dialog.c`; the lint allows 28; report only, 89 in the game today), and (E5) `strong`, `crude`, `sexual`: the register words of `core/data/story/register.tsv` the pack uses (report only; 0 / 0 / 4 in the game today, the four a "flirt" in Grumbleguts' adult scenes). For the before/after table in every rewrite commit |
| `python3 core/tools/story_register.py [--data DIR]` / `--selftest` | (E5) The PG-21 register lint (`design/story/SCRIPT_STYLE.md` §5 R3): per script, with the beat scripts it runs and its mission giver, and per beat script on its own (C code plays the cutscene ones), **K1** no register word (`core/data/story/register.tsv`) when the cast has a KID or TEEN citizen, a `kid_cast.txt` citizen or the script is a listed kids' scene (with only the pet in it: no sexual word); **K2** no LOVE face there; **K3** no `jmat` mature branch there or with the pet; **K4** every KID citizen a script names is on `core/data/story/kid_cast.txt`; **S1** every `@scene` glob there matches a script, beat script or pack; **C1** the game-wide caps over the English packs (the full f-word 1, the s-word 3). A hyphen joining two words makes one word (*fuck-up*), a cut-off dash ends one (*"Shit- I mean"*). Exit 1 on any finding. `--selftest` compiles `core/tests/story_register/` and passes only if every `# expect: RULE` line is reported and nothing else (plus direct K3 and S1 checks and the matcher's cases). Baseline: 729 scripts and 33 beat scripts, 78 with a kid (77 scripts and P0's beat script), 57 with the pet, 0 findings |
| `python3 core/tools/story_ledger.py [--list] [--data DIR]` / `--selftest` | (SP2) The set-up ledger (`core/data/story/ledger.txt`): what the main story pays off and where it was planted. Fails when a named line is gone (**L1**), a plant is not in an earlier episode than its payoff (**L2**), a payoff has fewer than two plants, or a person fewer than one, that nobody can miss (**L3**; the tool follows every choice and flag of the script, and an entry may ask for another number with its reason), a person speaks before they are announced (**L4**), or somebody with ten or more lines arrives after Ep 1.5 and is not in the ledger (**L5**). `--list` prints the ledger as a table. `--selftest` runs the seeded story in `core/tests/story_ledger/`, which must fail exactly as marked. Baseline: 18 payoffs, 10 people, 54 plants, 0 findings |
| `python3 core/tools/story_read.py PACK... [--ops]` | The reading script: each script in file order with speaker names resolved (cast names and roster ids), expressions, lines broken at `/` and `//`, tags, choices with their labels, and the waits, beats, pushes, flags and quests between them. The rewrite is reviewed from this |
| `python3 tools/langstale.py [--quiet] [--lang CODE]` | UI translations (`core/lang/<code>/ui_*.tsv`, default `es`) whose English no longer matches any C string literal in `core/src`, `core/gen` or `core/include` (a reworded literal silently drops its Spanish). Report only. Baseline: 3 of 3,275 rows (`es/ui_main.tsv` 169, 170, 201) |

Runner: `core/tests/scripts/story_es.txt` switches to Spanish (`lang es`),
shoots Ep 1.1, Ep 2.2, the S117 offer and the quest log at both
resolutions, then switches back. It pins no words on purpose: while the
English is rewritten, a line without a Spanish row must fall back to its
English in the same box. It checks, without words, that the language took
and survives every scene load (`expect-lang`) and that a dialogue line is
up at each dialogue shot (`expect-text ""`); the box fit is read from the
shots.

## Memory

Measured on clean builds against 4ba4e96 (the commit before S2's engine).

| | GBA | PS1 |
|---|---|---|
| S2 `.bss` (VM 88 B, `STRY` 96 B, the stash 256 B, the HUD objective 96 B, the verb, minigame and walker state) | ~1 KB of EWRAM: 8,160 -> 7,104 B free | resident |
| `scriptvm.c`, `txt.c`, `stry_save.c`, `txt_dict.c`, `txtload.c` | ROM | ~12 KB resident |
| the text window | ROM pointers | 20 KB resident (episode slot 12 KB, side slot 8 KB) + a 256 B directory |
| the legacy port's packs | ROM (+13 KB of ROM in all: 3,076,700 B) | `TEXT.BIN`, 22 KB on the disc |

**The PS1 resident ledger (SPEC C5).** The story's text and the plot code
it pinned left resident memory (resident text + rodata 1,140 -> 1,086 KB),
the VM, the decoder, the window and the stash came in (`.bss` 526 -> 548
KB): **108 KB below the stack top** (was 75 KB; gates: >= 72 KB, >= 64 KB
for `elf2exe`). The overlay slot stays 116 KB (combat). The side slot moves
into the overlay slot's tail once H3's `ovl_tail()` lands (C5: -8 KB).

**Groups.** The story group is 99 KB (47 KB before; C4's cap is 75 KB): it
now holds the plot code that the escaping strings used to pin resident. It
fits the slot and C5's tail rule (<= slot - 14 KB = 102 KB). The minigame
shells are their own `storymg` group (6 KB). Levers, in order: Ch1-2
content replaces `story_script.c`'s legacy glue (~12 KB) and moves
`story_talk.c`'s chatter into packs (~11 KB); `credits.c` as its own group
only frees 3 KB (most of it is shared with the overworld).

**Chapters 1-2 content (S2), measured against 9fd4327.** GBA: ROM +38 KB
(3,115,480 B), EWRAM 7,104 -> 6,712 B free (the HUD objective 76 B, the
stage state 164 B, the idle line 112 B; IWRAM unchanged, 6,320 B of
stack). PS1: 108 -> 103 KB below the stack top (the common slot 2 KB, the
two songs' MML, the stage and idle buffers); the cutscene group 98,912 ->
118,444 B (the stages: 20 KB; still under combat's 118,896 B, so the slot
stays 116 KB); the story group 101,748 -> 104,640 B (`story_ch12.c` 7 KB in,
`story_script.c` 3 KB out), about 200 B over C5's tail line (slot - 14 KB),
which only matters once H3's `ovl_tail()` lands.

**Side missions batch B (S5), measured against 81d4a76.** GBA: ROM
3,287,856 -> 3,357,944 B (+68 KB: the 55 missions' text, the seven games,
six songs, four layouts), EWRAM 5,632 -> 5,632 B free and IWRAM unchanged
(6,320 B of stack): the Herald's posted day is 2 B of `.bss`, side_npc's
offer turn moved into `chain_done_ch`'s alignment slack. PS1: S5 costs
1,676 B of resident rodata - the six songs in the music bank 1,356 B (the
bank is resident), the 13 new packs' table rows 180 B, the giver spots 56
B, the rite lock 120 B, less the stubs it replaces - and wins 496 B back:
`doomo_txt_pack_names` (532 B) left resident RAM (TEXT.BIN carries each
pack's name in its last sector's padding and `txtload.c` logs it from the
window, so `"txt: pack ep46"` reads as before), and story_mg_b's small
tables left the PS1's resident `.sdata` (objects of 8 B or less stay there
whatever group the code is in). After the merge with MU1 M4 (whose own
tree is at 73.2 KB): **72.1 KB below the stack top** (gate 72 KB; before
the merge, against 81d4a76: 99 -> 97 KB). The `storymg` group 17 -> 36 KB,
the story group 112 -> 115 KB (`story_grumble.c`), both well under the
156 KB slot; `OVL.BIN` 866 -> 882 KB packed. fps: the seven games run at
the 30 fps cap on both consoles (GBA work 11-26 ms a frame; PS1 30.4-32.7
measured), the Ch5 overworld is unchanged (GBA 13.9 -> 14.3 drawn fps, PS1
30).
