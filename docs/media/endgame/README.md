# Endgame screenshot gallery

## December 3 release

The six views below were recaptured in mGBA from the release cartridge
`25c1c3c4ecf56ec4793b93dea3e03a87e6212ab9421989fbf8e67a1b64398aa7`.
Pipe Works in first person and Gary’s bandstand in third person each averaged 24.5 drawn FPS
over 60 logic ticks with live enemies. Both kept the 120×80 world and the native 240×160 HUD.
[Six endgame screenshots](dec3-review.png) · [Capture route](../../../gba/harness/scripts/endgame_review.txt)

## December 2 Studio and field build

The six native GBA frames come from ROM `8c101bf1aa0e4a0d3f19b82d17ac4ee492d2cf1e66215e2d2ea1e99c69f9970a`. They show the courtyard, Bishop Bonebottom, Pipe Works, Gary’s bandstand, the skybridge and Bone Jester’s organ gate. The sheet enlarges pixels exactly 2×. Both versions of the bandstand capture are included so the objective text can be reviewed separately. [Studio and field sheet](studio-and-field/overview.png) · [Native images](studio-and-field) · [Paired moving-route timings](../../benchmarks/gba-3d-fps-20-dec2.csv)

## December 2 combat follow-up

The six captures come from the GBA release with SHA-256 `76acf700fcb637694dea5914074832f75ad0146c8614f069d5926dabdc67eaef`. They show the same map positions and camera modes used for the earlier critique. The sheet enlarges native 240×160 frames exactly 2×. G04 shows Gary on stage after the objective text clears. The timed entry frame is available separately. [Six-frame sheet](fps-followup/overview.png) · [G03 Pipe Works](fps-followup/G03.png) · [G04 at entry](fps-followup/G04.png) · [G04 after the message](fps-followup/bandstand-clear.png) · [FPS measurements](../../GBA.md#december-2-moving-combat-and-studio-follow-up)

## Preceding December 2 FPS build

This sheet revisits all six marked angles. G04 shows the bandstand after the objective text clears. The original timed frame with the text is also available. Native images are 240×160 and the sheet uses exact 2× enlargement. The game ROM SHA-256 is `477a5ef100446f9b1ceadd52bb8d5002f4d870cf46c9e59d176360bcc5933c35`. [Six-frame sheet](fps-pass/overview.png) · [G03 crossing](fps-pass/G03.png) · [G04 at entry](fps-pass/G04.png) · [G04 after the message](fps-pass/bandstand-clear.png) · [FPS results](../../GBA.md#december-2-combat-fps-and-endgame-captures)

## Earlier level-design review

## The two marked views

Both columns show the same map cell, player heading and camera mode. The left column comes from the cartridge behind the original critique (`7122083d`). The right column comes from the revised cartridge. G03 is the north approach to the lava canal. G04 looks from the audience toward Gravy Train Gary and the Buffet Boys.

![Matching views of the Pipe Works and the bandstand](revisions.png)

[Original G03](g03-before.png) · [Revised G03](g03-hellvile-underbelly.png) · [Original G04](g04-before.png) · [Revised G04](g04-boneyard-buffet.png)

## GBA late Breaches

![Six late-game camera views](gba-overview.png)

![Cloister, reservoir, bridge and bandstand](gba-wings.png)

| Frame | Level | View |
| --- | --- | --- |
| [G01](g01-bone-cathedral.png) | Bone Cathedral | Courtyard arch · First person |
| [G02](g02-bone-cathedral.png) | Bone Cathedral | Bishop Bonebottom at the organ · Third person |
| [G03](g03-hellvile-underbelly.png) | Hellvile Underbelly | Pipe Works over the lava canal · First person |
| [G04](g04-boneyard-buffet.png) | Boneyard Buffet | Gravy Train Gary on stage · Third person |
| [G05](g05-bone-capital.png) | Bone Capital | Skybridge facing the gate · First person |
| [G06](g06-bone-capital.png) | Bone Capital | Bone Jester at the organ gate · First person |
| [G07](g07-the-undercroft.png) | The Undercroft | Chapel of Failures · First person |
| [G08](g08-bone-capital.png) | Bone Capital | Forge annex interior · First person |
| [G09](g09-hellvile-underbelly.png) | Hellvile Underbelly | Gatekeeper Grumbleguts · First person |
| [G10](g10-boneyard-buffet.png) | Boneyard Buffet | Kitchen toward the dining hall · Third person |
| [G11](g11-bellkeepers--cloister.png) | Bellkeepers’ Cloister | Stairs to the raised gallery · First person |
| [G12](g12-ashen-reservoir.png) | Ashen Reservoir | Dry crossing through the reservoir · First person |
| [G13](g13-hellvile-underbelly.png) | Hellvile Underbelly | Straight across the Pipe Works bridge · First person |
| [G14](g14-boneyard-buffet.png) | Boneyard Buffet | Audience view of the musicians · First person |

### Capture and timing

mGBA ran the game ROM in Balanced mode with seed 1. The capture harness placed the player on a walkable cell and let the game calculate ground height, camera position and actor movement. G03 is at (35, 24), facing 69° in first person. G04 is at (6, 8), facing 325° in third person. Each PNG contains the 240×160 screen. These sheets double each pixel in both directions. ROM SHA-256 is `18b034a77cd384b4e1f8c44310bd942fb88ed12595b33ae98ff3ba2ca3a97d0d`.

The timings compare the previous `a54d80a3` gameplay code, built with the corrected linker expression, and the revised game at those same two locations. Each sample covers 60 logic ticks with regular rendering and live enemies. Drawn FPS counts frames presented to the screen.

| View | Previous drawn FPS | Revised drawn FPS | Revised logic ticks/s | Average work, before → after |
| --- | ---: | ---: | ---: | ---: |
| G03, Pipe Works | 17.5 | 15.3 | 30.5 | 49.7 → 53.8 ms |
| G04, bandstand | 15.8 | 17.4 | 29.8 | 55.1 → 49.6 ms |

Looking straight across the canal from (36, 25), the separate control measured 16.3 → 13.3 drawn FPS. The side approach measured 15.1 → 13.6. The integrated build kept the 120×80 floor across all 24 camera routes in the GBA 3D census. This build still falls short of the 30 FPS project target.

The 2× scaler used 5.5–30.0% fewer emulated CPU cycles in four player-controlled levels. A direct pixel check covered 33 calls from Pipe Works and the bandstand, comparing 1,267,200 displayed pixels with the source image. Those percentages describe the scaler alone.

## Revised rooms on console

PCSX-Redux, Flycast and Play! ran the rebuilt discs. P03 and D03 look toward the crossing in Hellvile Underbelly. D04 shows the third-person view of the raised stage. On PS2, a review save enabled Plush Armor. For T03 the player entered Underbelly through the menus, then the harness positioned the player at (36.39, 25.64) in that disc's live map. For T04 the player walked to Gary through the lobby, arcade and dining room. The PlayStation edition offers the first seven Breaches.

| Frame | Level | View |
| --- | --- | --- |
| [P03](p03-hellvile-underbelly.png) | Hellvile Underbelly | Pipe Works crossing · PlayStation · first person |
| [D03](d03-hellvile-underbelly.png) | Hellvile Underbelly | Pipe Works crossing · Dreamcast · first person |
| [D04](d04-boneyard-buffet.png) | Boneyard Buffet | Gary and the Buffet Boys · Dreamcast · third person |
| [T03](t03-hellvile-underbelly.png) | Hellvile Underbelly | Service bridge · PlayStation 2 · first person |
| [T04](t04-boneyard-buffet.png) | Boneyard Buffet | Gary at the bandstand · PlayStation 2 · first person |

## Console references

These six reference frames come from the earlier `7122083d` build. PCSX-Redux ran the PlayStation disc, Flycast ran the Dreamcast disc and Play! ran the PlayStation 2 disc. The individual links preserve original game pixels. The overview fits them to the page.

![Console late-game views](console-overview.png)

| Frame | Level | View |
| --- | --- | --- |
| [P01](p01-bone-cathedral.png) | Bone Cathedral | Skull-lined narthex · PlayStation · third person |
| [P02](p02-hellvile-underbelly.png) | Hellvile Underbelly | Gatekeeper Grumbleguts · PlayStation · first person |
| [D01](d01-the-wall.png) | The Wall | Underground arch · Dreamcast · first person |
| [D02](d02-bone-capital.png) | Bone Capital | Ossuary Gates · Dreamcast · first person |
| [T01](t01-bone-capital.png) | Bone Capital | Northbound gate approach · PlayStation 2 · first person |
| [T02](t02-bone-capital.png) | Bone Capital | Skull-lined street · PlayStation 2 · third person |

## Story ending and sequel field study

Lord Vapula's Chapter 3 battle uses the first-person renderer. Chapter 4 ends in United Park, whose GBA exterior uses an overhead map. The sequel’s playable opening follows the specimen from the survey basin through the Park Lab report. This set was captured on `7122083d`.

![Story ending and the opening field study](story-and-sequel.png)

| Frame | Level | View |
| --- | --- | --- |
| [S01](s01-cloud-nine-spire.png) | Cloud Nine Spire | Lord Vapula at the summit · Chapter 3 · GBA · first person |
| [S02](s02-hellvile.png) | Hellvile | Mayor’s summit · Chapter 4 · GBA · overworld |
| [S03](s03-united-park.png) | United Park | Bridge to the festival grounds · Chapter 4 · GBA · overworld |
| [H01](h01-united-park-field-study.png) | United Park field study | Walking through the survey basin · Sequel · GBA · third person |
| [H02](h02-park-lab.png) | Park Lab | Jules after filing the report · Sequel · Dreamcast · third person |
| [H03](h03-united-park-field-study.png) | United Park field study | Collecting the specimen · Sequel · PlayStation 2 · third person |

### Sequel navigation

From (1052, 864), the west survey peg is four world units east and 512 north. A controller replay reached that spot on both GBA cartridges. The revised compass points north until the target is far enough to the side to warrant a diagonal.

![The same controller stop before and after the compass correction](hoof-compass.png)

## Island entry

The GBA load regression started a new Classic island and checked the first physical refresh after the loading card closed. The screenshot is from that refresh, tick 54 in mGBA. [First visible island frame](island-first.png).
