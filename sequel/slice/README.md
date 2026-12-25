# BOREagotchi TIME! at the EDGE of the UNIVERSE'S HOOF...

The GBA, PlayStation, Dreamcast and PlayStation 2 builds play the same opening field study in United Park. Parks has sent a shovel to fill what the work order calls a cart rut. Before filling it, Riley and Jules can walk out to the survey basin, trace the impression and take a specimen to Park Lab. The founder can finish the report, or another household member can finish it using the same evidence.

## Build and play

Run these commands from the repository root. The ROM build needs Make, Python 3 and the ARM bare-metal GCC toolchain with newlib. The native tests use a host C compiler. The cartridge tests also need the libmGBA development files. [GBA build requirements](../../docs/GBA.md)

| Command | Result |
| --- | --- |
| `make -C gba hoof` | Builds `gba/build/hoof.gba` with cartridge title `HOOF` and game code `BHFE`. Open this file in mGBA. |
| `make -C sequel/slice test` | Runs the native mission-model and save-journal tests. |
| `make -C gba test-hoof` | Builds the cartridge and harness, then drives the journey through controller inputs in mGBA. |

The console editions share the district, household and research progression. Each
has a separate boot image and uses its own memory-card or VMU files.

| Console | Build from the repository root | Boot image |
| --- | --- | --- |
| PlayStation | Configure `sequel/ports/ps1` with the PSn00bSDK toolchain, then build the `hoof_disc` target. | Open `hoof.cue` with `hoof.bin` alongside it. |
| Dreamcast | `make -C dc hoof` | `dc/build/hoof/hoof.cdi` |
| PlayStation 2 | `make -C ps2 hoof-disc` | `ps2/build/hoof_ps2.iso` |

[PlayStation controls and memory card](../ports/ps1/README.md) · [Dreamcast controls and VMU](../../dc/README.md#universes-hoof-field-study) · [PlayStation 2 controls and memory card](../../ps2/README.md#hoof-field-study)

On GBA, press **A** or **START** at the title to begin or continue. A new household starts with Riley and Jules, 60 funds, six servings of food and 20 materials.

| Control | In the district |
| --- | --- |
| D-pad | Walk. The upper bar names the current station and resident. The lower bar shows the next objective and its compass bearing. |
| SELECT | Cycle the view: raised (the chase view), lower (a closer, lower view over the shoulder with more sky) and the overhead map at your current position. The bottom bar names the next view. Movement and station controls work in every view. |
| A | Perform the activity shown at the station. Relief stops open a two-page scene; read on with A, then confirm the named action on the second page. After filing the relief receipt, A at home opens Home Together, at the market opens its food counter, and at Park Lab opens its work desk. Release and press again for a separate input. |
| B | Open or close the shared notebook anywhere. Inside, Left opens the household overview and returns to the case file. A switches between the case file and collection. R opens the Parks work order; press R again for the case file. |
| L | Switch between Riley and Jules at home. Deliver a carried specimen or linen bundle before switching. |
| R | Spend one household day at home. The residents follow their routines using their current needs and shared resources. At the bandstand after completing the relief order, read the shelter follow-up. |
| START | Save progress to cartridge flash. Save before quitting, including after filing the report. |

On GBA the camera has exactly these two views. Over the 20 timed district-walk legs (Riley and Jules), mean frame work is 27.0 ms raised and 25.8 ms lower against a 33.3 ms budget; the heaviest leg averages 30.2 ms raised and 28.3 ms lower, and every leg draws 30.0 frames a second. The lower view adds 672 bytes of EWRAM (its scaled walker pose).

**Camera on the 3D fields.** The PS2 GS field, the Dreamcast PVR field and the PS1 GTE field (see the port pages) have a camera you control. Walking is camera-relative: Up walks away from the camera, turned to the park's nearest axis and kept while you hold a direction. The camera never goes under the ground; a building or tree between the camera and the walker is hidden, as is one round the camera. The choice lasts for the session; it is not saved.

| Control | 3D field camera |
| --- | --- |
| Right analog stick | Orbit (left/right) and tilt (up looks up, from a high view down to a low view over the shoulder). PS1 DualShock, PS2 DualShock 2, and Dreamcast pads with a second stick. |
| L2 / R2 | Orbit left / right (PlayStation). |
| Hold Square (X on Dreamcast) | The D-pad orbits (Left/Right) and tilts (Up/Down); L1 / R1 (the triggers on Dreamcast) zoom in and out. Walking and station controls wait while it is held. |
| Tap Square (X on Dreamcast), or R3 | Swing the camera back behind the walker at the chase height and distance. |
| SELECT (Y on Dreamcast) | The same cycle as above: lower swings the camera down over the shoulder, the map follows, and leaving the map returns to the chase height, keeping the turn. |

The GBA controller test measured 30.0–30.2 drawn frames per second across 26 third-person walking segments. Riley and Jules each walked from home past the bandstand to the lab, crossed the sloping basin, and returned through the park. Drawing adjoining stretches of level ground together reduced mean frame work from 21.37 to 20.30 ms across these walks. All 544 moving frames captured for comparison matched pixel for pixel. [Terrain measurements](../../docs/benchmarks/hoof-field-terrain-batching-2026-12-03.json) · [Route timings, audio and screenshot hashes](../../docs/benchmarks/hoof-field-collection-studio-gba.json)

## Create your two players

Press **R** on the title for the current player. At home, use **B → Up → START** from the field. Switch players with **L** at home when their hands are free. The two household members keep their own looks, names, voices, preferences and park records. Changing a player keeps their place in the story, including evidence they signed and songs they wrote.

* On PlayStation and PS2 use **Cross / Circle** for A / B and **L1 / R1** for L / R. On Dreamcast the view button is **Y**. Elsewhere use **Select**.
* Turn pages with L / R. Up and Down select a row. Left and Right edit it. Try a species first to set its starting silhouette, then mix ears, tails, expressions, patterns and clothing layers.
* On Given name, open the keyboard with Right. A types, L erases, R clears and START keeps up to eleven characters. Small labels use the first five. Each player can have a family name too.
* Use the view button to check the character, face, walk cycle and dusk colors. START opens tools for renaming, shuffling a page or appearance, undoing a tool change, resetting the look or reading the player card.
* Try the voice in the booth. The studio and park use that player's sound. Movement affects turning in the games, attitude affects dash recovery and expression changes the preview.
* A applies your changes. B discards the draft. Save with START after returning to the notebook or field. Quick wardrobe edits change just the selected layers.

### Compare eight choices at a time

On an editable row, tap **START twice**. Given name opens the keyboard. Other options open a gallery. Each part is drawn on the player you are editing. A small teal mark shows the current choice, and the gold frame follows your cursor. Move with the D-pad and use L / R to turn pages. On appearance rows the view button rotates among the face, outfit and rear views. Voice rows play a sample as you browse. A copies the selection to your draft. B goes back without changing the row. Apply the draft and save as usual.

## Play in United Park

Press **L** at the title, or **B → Select** from anywhere in the district. Choose a game and press A. Each run leaves your field position, supplies, day and current assignment intact. During a run steer with the D-pad, jump with A and dash with R. The bar above the controls refills as your dash recovers. B pauses, then A resumes or B quits. You can also jump and dash on open stretches of the 3D walk.

| Event | How to play | Trail reward |
| --- | --- | --- |
| Gate Dash | Run north through nine pairs of flags. Jump the gold hurdles. If you miss a gate, line up with it and try again. | 800 points for Ribbon |
| Firefly Rush | Chase twelve lights across the night meadow. Follow the direction hints and jump for high lights. | 1,000 points for Fireflies |
| Star Catch | Move left and right under falling stars. Dodge pink rain to keep your points and chain. | 1,600 points for Comet |

Chain pickups within 2.2 seconds for bigger scores. Catches in the air earn an extra 40 points. A perfect finish pays out the time left. Save personal bests with START at the results screen. A immediately retries. Under **Coat and aura → Trail**, Auto wears your highest unlocked trail during movement. Pick an earned trail or turn it off.

Existing household saves still load. The first saved custom player or personal best uses the new HFS1-P record. Back up your old save before using this build if you plan to return to an earlier version. It keeps the same 512-byte envelope and uses the space reserved for eight unoccupied members of this two-person story.

### Park Rivals

Choose any of the three events and use **Select** in the games lobby (**Y** on Dreamcast). Two people can share one controller, or you can play both turns yourself. The current story player goes first. Pass the controller at the handoff. The clock stays stopped until the second player starts. The second player sees the first score beside P2 during the run. The higher score wins, and ties are possible.

Both residents use their own appearances, handling, voices and trails. Press START on the result to save both personal bests, A for a rematch or B to pick a different event. The individual scores and unlocks persist. The match itself ends when you leave. Your campaign character stays on the same job throughout.

## Play with your console

On an open stretch of the walk, **L** (L1 on PlayStation) opens something only that console has. The Game Boy Advance has a loupe that zooms into the live view to find five star grains. The PlayStation has a call-and-answer echo on the four shape buttons. On the PlayStation 2, skip stones at a pond by how hard you squeeze L1. On the Dreamcast, the VMU's screen leads you to six buried keepsakes. Nothing is saved or spent. [Details for both games](../../docs/CONSOLE_FEATURES.md).

## Read the household at a glance

In the notebook, **Left** shows both residents' live needs, health, work
skill, usual wage and last household-day activity. It also shows who is
active, present or away, and the household's full day count, funds and food.
An unemployed resident displays no wage. **Left** returns to the case file;
the other notebook shortcuts and the studio return still work.

This page changes no needs, progress or saved fields. START remains an
explicit save of the live state. Use Home Together's separate preview
control to see what a selected plan would do next.

## Make a song in United Park

At home, press **B** for the notebook, then **L** for the Household Studio. The first song starts with Riley singing “Meet at the gate,” followed by a duet. The editor, bandstand and portable jukebox all read the same household score.

| Control in the Studio | Result |
| --- | --- |
| L / R | Choose one of four passages. |
| Up / Down, then Left / Right | Choose a row, then change its value. Each passage has a root note, a four-word melodic phrase and a cast (rest, either singer or duet). Tempo, accompaniment and lead assignment apply across passages. |
| SELECT (Y on Dreamcast) | Loop the highlighted four-beat passage. While it plays, use Left or Right to hear an individual singer or the choir. Soloing the second singer lets you hear their written harmony. A stops on the same passage. |
| A on Band | Open the drum kit for the current passage. |
| A on any other row | Rehearse the entire score in a loop. Press A again to stop. Singers take a breath between words. The second singer harmonizes a third below the melody during a duet. |
| START | Stop and save the score with the field study. |
| B | Return to the notebook. Press B again to return to the district. |

On the **Band** row, Left and Right still select the accompaniment. Press **A** to open its four-beat drum kit. Choose a beat with Left or Right and change it with Up or Down. Each beat can be a rest, kick, snare or hi-hat. An edit sounds the hit. A loops the kit by itself while you edit. L and R switch passages, B returns to Band, and START stops and saves. The band and jukebox play the pattern with **Bass + kit** or **Harp + kit**. A cappella and harp keep the pattern stored.

Walk east from home along the main avenue to the pink-roofed **MUSIC** bandstand, halfway to Park Lab. Press **A** at “Take the stage,” then **A** to perform once. **B** returns to the field. While the band plays, press **Up** to clap along. A clap within a quarter beat of a word counts, once per beat. At the end the stage shows how many of the 16 beats you caught, and a full set reads “Perfect time!” Entering through notebook **L** returns you to the notebook instead. Elsewhere in the district, notebook **L** opens the jukebox for continuous replay. A concert admits both living residents. At home the rehearsal checks their attendance. The jukebox follows the saved cast. Four accompaniment settings range from unaccompanied singing to harp and percussion. The words appear on the beat, and the two chip-synthesized voices use different timbres.

**Skipping stones.** Stand on the bank of any of the three ponds and the field line reads “L Skip a stone.” Press **L** to pick up a stone. A white mark swings along a bar; press **L** again when it sits on the gold middle. A dead-centre throw skips seven times, and each skip plinks a little higher. The field line shows the count and says when you beat your best. Nothing is saved, and L away from the water still switches residents at home.

## Follow the specimen

1. **Prepare the kit at home.** Press A to move 14 household materials into institutional supplies. Six materials remain at home.
2. **Find the impression.** Follow the main path east. At the first of the two northbound survey paths, turn north toward the sandy plot. An alternate approach follows the gray gravel lane just east of home. Turn north onto it, follow its eastward bend and turn north again where it meets the survey path. Both approaches descend into the basin. The west rim and east soil pegs flank the two toes. Press A at each peg, in either order. The west rim yields a rubbing and the east soil yields a soil card. Each entry credits the resident who collected it.
3. **Collect at the south peg.** Step just south of the track and press A. The notebook now records the site and identifies the active resident as both collector and custodian. Its collection page lists the four initial field items, their stations and their contributors. Returning to a peg preserves the original entry. Each observation and collection earns 20 points, completing the 60-point survey.
4. **Deliver to Park Lab.** Head south to the main path and east to the mint-colored lab with a rooftop skylight. Press A outside to transfer custody. The collector credit stays with the original resident. Delivery earns the first 20 archive points.
5. **Choose who finishes.** Stay at the lab to continue as the collector. To hand off the work, walk west along the main path, press L at home and return east to the lab. Both residents can read the same notebook.
6. **Finish the report.** Press A separately to compare the jar with the soil card, seal the specimen and reply to the fill order. Each stage earns 20 archive points, bringing the archive to 80. The report names the collector and records the filing analyst's decision. Press START on the completion screen to save, or A/B to return to the field. Read the filed order again with B, then R from the notebook's case file.

7. **Watch the returning footprint.** After filing the report, return to the south peg. Press A and watch both toes against the cord. Use Left or Right to identify which rose first, then A to sign your tracing. You can replay the movement or leave and come back. The field collection credits whoever actually watched, even if the other resident collected the specimen or filed the report.
8. **Optional: corroborate the tracing.** Return home, switch residents with L, and walk back to the south peg. The objective and compass now guide the signed resident home, then guide the other resident to the peg. The second resident must watch the movement and identify the first toe independently. The original signer retains their credit; the collection page then shows Both and the signed card names Riley + Jules. This extra investigation consumes no lab materials and cannot be farmed for research points.
9. **Bring the observation into a song.** In the studio, select the Words row. Cycling left from “Meet” finds the new phrase “West lifts east follows.” Its two rising fourths follow the movement at the peg. Assign it to either voice or a duet, then rehearse it or take it to the bandstand. The signed tracing also unlocks four fieldwork verses: “Cord marks two prints,” “Keep the pegs safe,” “Porch holds our song” and “Steps wake old stone.” Cycle left again from West to browse them, or right from Hush. All five field verses work with each tempo, cast and accompaniment.

10. **Relief order: deliver the shelter's first clean sheets.** Once both residents have signed the tracing, return to Park Lab and read the relief order. Each of the four stops has two pages, with a different response from Riley or Jules. A reads on; on the second page its label names the action: accept the order, pack the linens at home, hand them over at the bandstand, or file the receipt at the lab. Filing pays a one-time reward of 20 household funds (subject to the funds cap). B leaves either page without performing the task. START saves the existing progress while reading; after restarting, reopen the scene from its first page.

You may switch residents before packing or after delivery; the courier must keep custody until handing off the bundle. Open the notebook and press Right to see the four tasks and both signatures. The compass points to the current delivery station. The bandstand studio is still accessible with B then L while the delivery is active.

After delivery, the folded sheets remain on a table under the bandstand canopy in both the perspective field and overhead map. After filing, return there and press **R** for a two-page shelter follow-up with the saved courier and receipt-filer names. Reading it never repeats the payment. **A** still opens the music stage.

[Screenshots of the shelter scenes](../../docs/media/hoof-relief/README.md) · [December 6 validation](../../docs/benchmarks/hoof-relief-validation-2026-12-06.json). The complete mGBA journey passed 50 separate controller-driven processes, including the original fieldwork, studio, old-save protection, second witness and relief order. Its 37 named timing windows measured 30.0–30.2 drawn frames and logic ticks per second. Following one payment-wording clarification, the exact final cartridge passed all seven relief processes again; the seven relief walks measured 30.0 FPS. The native model, journal, score, studio and relief suites passed both UBSan and ASan/UBSan, including 50 scene-reading, cancellation and stale-confirmation cases. The checkpoint remains 512 bytes. This pass adds 3,612 ROM bytes and eight EWRAM bytes, with no increase in IWRAM use. These measurements are from emulation, not physical console hardware.

Each of the seven research activities consumes two institutional supplies. The final balance is zero. Walking, resting, opening the notebook and restarting award no research.

## A day at home together

After filing the relief receipt, walk home and press **A** (**Cross** on the
PlayStation ports). Riley and Jules have a short exchange over the kettle and
offer **Share supper**, **Follow our usual routine**, **Rest and eat**, or
**Maybe tomorrow**.
Use Up/Down and A/Cross to choose; B/Circle leaves without changing the world.

Supper consumes two food and one actual household day. It improves both
residents' fullness and social needs, spends energy, and records reciprocal
social activities. It takes the place of that day's jobs, so wages are not
also collected. If a founder needs rest or care, or the cupboard lacks two
food, the request changes nothing. The routine choice uses the same
needs-first simulation as the existing **R** shortcut, which remains
available with one press (**R1** on PlayStation). Its field label is **Day**
because the household may work, eat or rest according to its actual needs.

Choose **Rest and eat (2 food)** when the pair need a quiet day. From the
default supper choice, press Down twice and A/Cross. They each eat a serving
and rest, improving fullness, energy and health while social needs decline
normally. Tired or unwell adults can take this plan. It uses one day and both
activities, so it pays no wages. The result shows each resident's actual
Full, Health and Rest values. Two servings must already be in the cupboard;
the plan refuses without changing the day when they are missing.

### Preview before choosing a day

On any home, market or lab plan, including the Kitchen and Jobs pages, press **SELECT** (**Y** on
Dreamcast) to see the plan before spending the day. The preview names the
selected plan and shows both residents' expected activities and needs, and
the resulting food and funds. A successful work-practice preview also shows
the resulting skill and next-work wage in the same row as the committed result.
A hungry housemate may eat instead of earning wages; the preview includes
that actual routine and any shelter-kitchen portions due that day.

Press **A**, **B** or the preview button to return to the same choice.
Confirming afterward requires another press. Reading the preview cannot
spend food or funds, advance time, practice a skill or change the daily
kitchen decision. **START saves the current day**, including while the
preview is open. An unavailable plan explains the refusal, and **Maybe
tomorrow** previews leaving everything as it is.

### Plan the next provisions trip

From Home Together, press **Right** to open **Home Pantry**. Left and Right
cycle through Together, Pantry and Work; Left from Pantry returns to Together.
The original four home choices stay on their own page.
The pantry shows the household's current funds and food. **Buy 2 food
(12 funds)** takes one actual day and reserves the active resident's shopping
activity. **Maybe tomorrow** or B/Circle cancels without changing the day.

The active adult must be at home and have at least 30 energy and 35 health
after the normal daily costs. Twelve funds must already be available, and the
pantry must have room for both servings (at most 97 food). Refusal changes
nothing. The trip costs another five energy; the shopper cannot also work,
eat, rest or research in that day's featured activity. The other resident
follows their usual needs-first routine and may eat a purchased portion,
rest or earn their existing skill-based wage. One explicit trip buys exactly
two servings; it never triggers a second automatic purchase.

The result displays each resident's real activity and needs, the 12-fund
receipt, and the remaining food and funds. In the controller journey after
recovery, Riley buys the food while Jules earns nine funds: day 3 becomes
day 4, food rises from four to six, and funds change from 98 to 95. Actual
results depend on the household's needs and the saved day's kitchen return.
The purchase is paid before any wages or kitchen return; opening and
cancelling the menu cannot use those later rewards. START saves the result.

[Pantry and purchase screenshots](../../docs/media/hoof-pantry/README.md)

### Practice for a later workday

From Home Together, press **Left** to open **Home Work** (or Right twice).
The active resident practices using the completed shelter receipts.
**Practice work (6 funds)** spends one actual day and six funds already held
when the day starts. It raises that resident's existing work skill by ten,
up to 100. Practice takes their featured activity and earns no wages;
the other resident follows the same needs-first routine as usual.

The learner must be a present, employed adult with skill below 100. After
normal daily needs, they need at least 45 fullness, 45 energy and 35 health.
Practice spends another 12 energy. Insufficient funds, a full skill meter,
or unmet needs leave the entire day unchanged. The other resident's later
wages cannot pay the opening fee. Choose Maybe tomorrow or B/Circle to leave
without committing; holding a button cannot repeat the lesson.

The page shows current and next skill and **the actual usual wage**. Paid
work earns `8 + floor(skill / 20)` funds, so Riley's 20→30 practice leaves the
usual wage at nine. Jules's 30→40 practice changes it from nine to ten.
The next-raise explanation counts the one or two successful practices needed
to reach the next wage tier; at skill 100 it reads **Work skill complete**.
This goal uses the resident's current skill and does not bypass the funds or
needs requirements. A refused preview explains the reason without displaying
a training gain.
Practice never guarantees that the following day will be a workday: food,
rest and social priorities still determine both residents' activities.

The controller journey branches from the already earned day-zero relief
checkpoint with both founders' needs at 85, 80 funds and six food. Jules
practices while Riley works, leaving 83 funds and eight food after the
existing day-one kitchen return. On the following actual routine, both work
and the balance becomes 102. Preview and result use the same learned-skill
and next-wage row, followed by actual food/funds. The six-fund price remains
in the choice; START saves the current day manually.

[Work practice screenshots and verification](../../docs/media/hoof-home-work/README.md)

### Visit the market and the lab work desk

Once the relief receipt is filed, the district has two working destinations
for ordinary household days. The green-roofed **MARKET** is northwest of the
MUSIC bandstand. Walk east from home, turn north across the grass before
reaching the bandstand, and approach the signed counter. The market is
visible in both the perspective field and overhead map. Press **A/Cross**
at its door to choose **Buy 2 food (12 funds)** or **Buy 6 food (30 funds)**.
The six-portion basket costs five funds per serving; it needs 30 opening
funds and room for all six portions, so it refuses above 93 food. Both
baskets take one day and the shopper's activity, using the same needs and
energy requirements as Home Pantry. The other resident follows their real
home routine and may eat one of the purchased portions. The shopper's
receipt shows the complete purchase and the actual remaining household
resources.

Continue east along the main avenue to **PARK LAB**. After the receipt is
filed, **A/Cross** opens its work desk. **Work a paid shift** reserves the
active employee's day for sorting field receipts and pays the displayed
usual wage: `8 + floor(work skill / 20)`. The worker needs at least 45
fullness, 45 energy and 35 health after the normal daily costs. The shift
uses another 18 energy. A full funds balance refuses the shift; wages are
never truncated. The other resident follows their usual routine and can
earn their own wage when their needs permit. **Practice work (6 funds)**
is also available at the desk, with the same fee, skill gain and needs as
the existing Home Work lesson.

Neither destination moves the visitor home. Their saved position and
absence remain real, while their recorded activity describes the shopping
or work they completed. The household notebook shows those live needs and
the visitor's away status. Walking between stations costs no household day.
All choices support preview, B/Circle cancellation, Maybe tomorrow and an
explicit START save. A new day is unsaved until START succeeds.

### Eat at the market or work for food

After filing the relief receipt, open **MARKET** and tap **Left or Right**
for **Market Kitchen**. Tap either direction again for the original baskets.

- **Hot soup** costs 5 funds. The visitor eats while the other resident
  follows their usual routine.
- **Soup for two** costs 9 funds. Both residents spend the day eating
  together and each gains 15 social points. If you start with no food and
  fewer than 9 funds, the shelter pays for both bowls. The menu shows when
  this applies. Even exhausted residents can eat.
- **Stock shelves** earns two pantry portions in place of a cash wage.
  Start with 40 energy, 35 health and room for both portions. The work
  uses 18 extra energy. A hungry housemate may eat one portion right away.

Each bowl restores 50 fullness, 20 energy and 8 health after daily costs.
Soup comes straight from the kitchen and uses no pantry food. The usual
shelter deliveries still arrive on their scheduled days.

### Progress from trainee to census lead

At **PARK LAB**, open the work desk and tap **Left or Right** for **Jobs**.
The same control returns to the desk. Each resident earns their own rank
through work skill. Existing practice and housemate lessons count too.

| Job | Minimum skill | Starting energy | Pay | Skill improves up to |
| --- | ---: | ---: | ---: | ---: |
| Catalog samples | 0 | 55 | 4 | 40 |
| Map trails | 40 | 65 | 13 | 80 |
| Lead a census | 80 | 75 | 20 | 100 |

Start with at least 57 fullness and 35 health. A job takes one day and
raises skill by up to five points. Cataloging, mapping and leading use
12, 22 and 30 extra energy respectively. Reach 40 skill to become a
surveyor and 80 to become a lead. You can still take a lighter job for pay
after reaching its skill limit. **SELECT** (**Y** on Dreamcast) previews
the new rank, pay and actual household totals. **START** saves the live
day. Returning from a preview leaves the choice highlighted.

After filing the relief receipt, open the notebook and press **Left** from
the case file to see each employed resident's Park Lab rank beside their
name. You can check both ranks from anywhere, including after a restart.

### Share skills, rest individually, or walk together

Inside any original home-plan page, press **L or R** (**L1 or R1** on
PlayStation) for **Household Plans**. The same shoulder control returns to
Home Together. Left/Right still cycle the original Together, Pantry and
Work pages exactly as before. The extra choices have separate consequences:

| Plan | What the actual day does |
| --- | --- |
| **Rest for me (1 food)** | The active adult eats one serving and rests. After daily costs, fullness rises by 40, energy by 35 and health by four, bounded at 100. Tired or unwell adults can use it. The housemate keeps their own routine and may work, eat or rest. It requires one opening serving; it cannot use a later kitchen return to pay for the meal. |
| **Learn from housemate** | The active employee learns from the other employed adult. The tutor needs work skill of at least 40 and more skill than the learner. The learner gains up to ten points, never beyond the tutor's skill. Both need at least 45 fullness, 45 energy and 35 health after daily costs. Both study, spend another 12 energy and gain 12 social points. Neither earns wages; no lesson fee is charged. The preview and receipt show the learner's actual skill and next-work wage. |
| **Walk in the park** | Both present adults spend the day together, gain 35 social points and use another 14 energy after daily costs. They need at least 35 fullness, 45 energy and 35 health. The walk consumes no food and pays no wages. Both record reciprocal social activities, so one resident cannot also work that day. The household plans the outing from home and returns there; this is a scheduled household activity, not a new explorable region. |

For a naturally earned learning route, let Jules take the existing paid
practice from the day-zero relief checkpoint. Her skill reaches 40. Switch
to Riley and choose Learn from housemate: Riley reaches 30 while Jules
keeps 40, and both spend the day studying. Choose Rest for me on the next
day; Riley eats and recovers, while tired Jules chooses her own ordinary
rest. They are then ready for a shared park outing. Nothing is gained just
by reading the menu, opening a preview or restarting.

For a separate market-and-work route from the same day-zero checkpoint,
Riley can buy six food and then work a shift at the lab. With the founders'
initial needs, the market day ends with 59 funds and 14 food, including the
existing day-one kitchen return; the next lab shift pays Riley and Jules
nine each, leaving 77 funds and 14 food. These are results of that particular
route, not guaranteed wages for a hungry or exhausted household.

The native tests cover both residents, actual station travel, preview and
confirmation, skill and resource caps, unmet needs, stale selections,
cancellation, held controls, controller-specific text bounds, and save
round trips. The console scripts extend their existing journeys with all
five activities and cold-restored household views; each console still
requires its own exact-build gate before a release claim.


On some completed home days, the shelter kitchen sends back two portions.
This encounter is determined by the founders' seeds and the saved day; a
reload or repeated confirmation cannot award it again. The result screen
shows each resident's actual activity and needs. Save with START as usual.
The footer confirms a successful save or explains a failed attempt. Choosing
a new day clears the previous save confirmation; save again to keep that day.
All progress uses the existing household fields, including the established
Rest activity for a care day, Shop for provisions, and the existing study
activity plus work-skill byte for practice: the checkpoint remains 512 bytes and the HFX1–HFX5 layouts are unchanged. Home Together's earlier three-choice builds
can load the new day's food, needs and activity history. A prior pantry cartridge
was also cold-booted on a trained checkpoint, resaved it, and paid the trained
wage on a later ordinary workday; the current cartridge read that resave.

[Household controls, exact effects and persistence](../../docs/HOUSEHOLD_PLAY.md)
· [Rest and eat screenshots and validation](../../docs/media/hoof-home-care/README.md)

## GBA flash saves and recovery

### The rim path

After the shelter receipt is filed, use L (L1 on PlayStation) at Park Lab.
A cart erased the chalk line beside the footprint. Parks lends the household
a set of glass plates to check whether the edge itself has moved. Visit both
pegs in either order, spend a day through any household or district plan,
and return to the same two pegs. Riley and Jules can share the exposures.
Read the overlay against the fixed notches at the lab, then use L at the
bandstand to mark the paved delivery road with chalk or a posted map.
The sign and arrows appear in the field. The shelter board records the
driver's return. The relief page in the notebook opens the signed plates
with Down. Matching the plates completes the campaign's Imaging project.

Starting this case writes HFX6. Bytes 492–502 hold the stage, four
photographers, analyst, poster and little-endian baseline day. Earlier
checkpoints open at their existing progress, including filed HFX5 receipts.

### The PS2 park

Walk east from home to the bandstand to see the organ pipes, or follow the gravel lane northwest to the western pond. From its south bank you can look across at the working waterwheel. The PS2 camera also shows the depth of the field station's new bay and dormer. The ordinary and 480p discs use the same memory-card records.

### Home wardrobe

At home, open the notebook and press Up. Select cycles between Park Hoodie,
Field Jacket, Market Overalls and Choir Cape. On Dreamcast use Y. Left/right
selects headwear and up/down changes the dye. Turn with the shoulders to see
both the daylight colours and the Night Call lighting from every angle.
The outlined swatch shows the selected fabric and trim. Each resident has
64 combinations and keeps their own clothes at home and on stage.

Wear applies the new outfit. Cancel leaves the field sprites alone. Use Start
after leaving the fitting to save. The fitting builds just the visible pose
on demand, caching up to four walking frames for that view. Only wearing a
changed outfit rebuilds all sixteen field poses.

The record stays 512 bytes. A household in the original clothes keeps zero
bytes at 441–443. Classic hat and dye changes retain the W marker at 441.
If either resident wears a new style, the marker becomes F. Bytes 442 and 443
hold Riley's and Jules's outfits respectively. Bits 0–1 select the hat,
2–3 the dye and 4–5 the style. Earlier builds protect unfamiliar markers
and cannot load those outfits. Switch both residents back to Park Hoodie
and save again to write the classic wardrobe format.

### The Night Call

After marking the paved route, visit the market porter with L (L1 on PlayStation).
Play the household score all the way through on the bandstand. The porter copies
the last line that anyone sings. A silent arrangement can be given a voice in
the home studio. Switch residents at home and take the other resident to the
market. The slip shows the tune in order and labels the four directions with
words. Listen with A or X, then sing it back using the D-pad. Guide the broth
cart to the bandstand shelter and unload with R or R1. The porter keeps the receipt.
Press A (Cross on PlayStation) on the signed receipt to hear the escort sing
from the cart and the caller answer from inside. The receipt keeps the performed
line and both voices after a restart or a studio edit. Revisit the porter
to hear it again without repeating the delivery.

Accepting the job writes HFX7. Bytes 503–507 hold the stage, performed phrase,
root and the two resident signatures. Loading an older route opens the job at the
market. A cart on the road resumes with the same escort after a restart.

### The Second Bell

The paving gets the soup through, but the bend is too narrow for two carts.
After the delivery, bring the escort to the market. Open the signed receipt
with L and use R to meet the porter at the bell. Left picks one ring to ask
for the road. Press A to send it. On PlayStation use L1, R1 and Cross.

Switch to the original singer at home. Take the avenue east to the bandstand
and press R to watch the lane. Let the last wheel of the linen cart pass the
striped post, choose two rings with Right and press A. The caption confirms
when the lane is clear. You can take as long as you need. Leaving and returning
starts a fresh watch. An early answer costs nothing.

Both 3D posts carry one pennant while the soup cart waits and two after it
crosses. The chalk and map crews leave different notes. Revisit either post
and press A to watch the crossing again. The two voices on the receipt and the
shelter's old relief note are still available. Use R from the shelter watch
to read the note.

The first accepted ring changes the extension to HFX8. Byte 503 records the
request (5) or the cleared lane (6). The score, signatures and 512-byte size
stay intact. Saves through the signed delivery still use HFX7. Earlier builds
treat the new extension as foreign. Keep a backup before switching versions.

### The Quiet Beat

After the second bell, take either resident to **Park Lab** and press **R**
(**R1** on PlayStation). Someone heard your sealed jar rattle after the cart
was gone. Press **A** (**Cross**) to take a recorder. Follow the field
bearing to the **south peg** and press **R**. Compare the two rows with
**Left** and **Right**. Mark the tug that came after both wheels passed.
The previous choice of chalk or map changes the trace. The moving line is
a guide. You can take your time and try again at no cost.

The evidence settles the fill order and leaves the shovel shed empty.
Compare two plans with **Left** and **Right**. **A signs the highlighted
plan permanently.** You can leave before signing and return to the peg.
Either resident can take the key to the new premises. Press **R**, then
**A**, to open the door and unlock the benefit.

- The **morning kitchen** at the market pays three pantry portions for
  stocking shelves. Leave room for all three.
- The **listening room** at Park Lab pays eight funds for cataloging
  samples. Other lab wages stay the same.

Your route notes keep the signer's name. Revisit the door to see the
ending again. Only regular workdays pay the new rates.

#### Answer the jar

The tapping continues after the door opens. Press **R** on the signed
opening card to answer it. Either resident can play. The resident who
signed the plan sets the four notes. Each readout shows your current
level followed by the target, also marked by a gold line.

- In the kitchen, move **Left** or **Right** to select two neighboring
  bowls. **Up** pours one measure to the left. **Down** pours one to the
  right. You have eight measures in all.
- In the listening room, select a needle with **Left** or **Right**.
  Adjust its height with **Up** or **Down**.

Press **A** to sound the call. If a level is off, the cursor points you
back to it. Watch the two sets of prints as the answer comes in. Press
**A** again to see what changes at the bend the next morning.

**B** leaves the shed. The puzzle starts fresh each visit. Saving keeps
your signed plan and work benefits. Playing costs no household time.

Back up your save before changing versions or trying both outcomes.
Reading the invitation keeps HFX8. Saving after accepting the recorder
uses HFXQ in the same 512 bytes. Byte 503 keeps the cleared bell in bits
0–2, the chapter stage in bits 3–5 and the signer in bits 6–7. Older
readers treat HFXQ as foreign and block saving.

After the standard GBA journey, replay both branches on copies of its
checkpoint with this command from the repository root. Add
`--older-rom path/to/prior.gba` to check protection in an HFX8 build.

```sh
python3 sequel/slice/test_quiet_gba.py --rom gba/build/hoof.gba \
  --harness gba/build/harness --save gba/build/hoof-journey/rim-path.sav \
  --out gba/build/hoof-quiet
```

### Saving and recovery

Saving is manual. The game reads both flash regions and writes the next generation to the other region. A checkpoint contains an exact 512-byte `HFS1` payload, including the 432-byte two-resident `HFW1` world, position, completed activities, specimen provenance and a CRC32. A tagged `HFX1` extension uses 24 of the original 48 spare bytes for field credits and the household score. Signing the peg tracing writes an `HFX2` extension with the witness in byte 467. This unlocks five field lyrics for the household (13 phrases total). The original tracing retains its lyric ID, and the four new IDs are appended; the score and checkpoint sizes are unchanged. A custom drum pattern uses the `HFX3` extension. Bytes 484–487 each store one passage, with the first beat in the low two bits. A second witness or an appended lyric uses `HFX4`, including the complete score and byte 488 (0 or 1) for corroboration. Older readers recognize the new tag as foreign rather than overwriting it; the new reader also loads expanded lyrics from the earlier HFX2/HFX3 builds. The relief order uses a separate `HFX5` extension: bytes 489–491 store stage, courier and receipt filer. It retains the first witness and the full score. The record remains 512 bytes, and readers from before this mission protect the new tag as foreign. With no expanded lyric, second witness or relief order, the original HFX1–HFX3 encodings are unchanged. All four consoles also read checkpoints from before the studio was introduced. The kit, rubbing and soil card retain their collected status and display as unsigned when the older checkpoint lacked a contributor. The recorded specimen collector keeps the credit. The cartridge commits the 12-byte `HFSV` flash trailer after writing the payload. It advances the running generation only after reading the complete record back, comparing its bytes and decoding it successfully.

On startup the game chooses the newest valid generation. If the newest write is damaged and the older generation is valid, it resumes the older record. Only two erased regions start a fresh household. Corrupt-only data, ambiguous generations and foreign data keep the title in its protected state. A retries the load. If storage is unavailable, B starts a new household in memory for that session. The first game's `DMSV` trailer identifies its own save and blocks Hoof writes.

## Scope

The playable district is 24 by 18 cells. It contains two adult household members, five field-study stations, a community bandstand, a provisions market and the lab's paid-work desk. Voluntary switching spends no life. The existing life ledger retains 100 playable lives and reveals the count at ten remaining. The existing portable world limit is 1,000 residents. This fixture measures two residents on emulated GBA flash. The controller test covers the main avenue, the gravel approach, the bandstand and lab paths, the sloping field and the overview round-trip, with new branches for the market and work desk. Timed walking segments check a minimum of 29 drawn frames and 29 logic ticks per second.

The current Hoof prototype has English-only authored text. The market offers
two food baskets, kitchen meals and a stocking job. Park Lab offers a regular
shift, practice and three paid jobs with rank progression. Seven desks in
the outer districts add suppers, crew shifts, farm and survey work, with one
help-wanted card a day (`docs/sequel/OPEN_WORLD.md`, section 10). Scarce shop
stock, wider career changes, a house interior, pet care, broader schooling,
the longer terrestrial campaign, neighboring regions and later instruments
remain development goals. The Parkship transition is targeted for 80–140 hours into ordinary future campaign progression. [Sequel preproduction](../../docs/sequel/PREPRODUCTION.md)

## Workshop and park performance

The GBA gallery draws the selected part first and keeps responding while other parts fill in. PS2 and NTSC Dreamcast can draw intermediate movement during the three park games and free jumps. [See the frame timings and regression tests](../../docs/benchmarks/hoof-frame-pacing.md).

## Last Light Relay

From the title, press L (L1 on PlayStation) to enter the park games,
then Start for the relay and A (Cross) to run. Clear nine gates, catch
six fireflies and collect eight stars before a shared 70 seconds runs out.
Rain breaks the streak. The clock stops between events. Continue with A
to carry the combo forward, or pass to your housemate with R (R1) for
five more seconds and a fresh combo. Finish with time left for a bonus.
A on the results screen offers another attempt. B leaves the relay.

The best relay score lasts for this session. Playing leaves the household,
story, rival challenges and solo records alone.

Before the first leg, press Left or Right to choose Storm. The west
line runs the other way, leaving 45 seconds to light the last bus stop.
Pink rain costs two seconds per hit and falls more often. You can still
switch runners between legs. Each course tracks its own session best.
