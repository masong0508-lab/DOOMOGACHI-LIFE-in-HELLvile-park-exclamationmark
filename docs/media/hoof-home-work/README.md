# Hoof: practice for a later workday

These are unscaled 240×160 captures from the real GBA cartridge, driven with
controller inputs in mGBA. The existing fieldwork, music, relief, care and
pantry journeys remain in the test. The practice branch copies its already
earned day-zero home save; it does not edit needs, funds, employment or story
state.

## Read the actual skill and wage

![Jules previews practice: skill 30 to 40, usual wage 9 to 10, fee 6 funds](work-plan.png)

Left from Home Together opens Home Work. Jules offers to study the shelter
receipts. The page shows the current and next work skill, the current and next
usual wage, available funds and the fee. Riley's 20→30 practice retains a
nine-fund wage; the integer wage increases only at the existing 20-point
thresholds. Neither resident earns wages for the day they practice.

## Confirm one day, then save it

![The unsaved result: Riley works, Jules practices, funds 83 and food 8](work-unsaved.png)

The actual starting balance is 80. Jules spends six funds and learns ten
skill points; Riley completes paid work for nine. The result therefore shows
83 funds. The founders' established day-one kitchen return adds two food,
bringing the pantry from six to eight. Fullness, energy and social costs are
also applied. The practice result makes no change to institutional research.

![The same result with Fieldwork saved confirmation](work-saved.png)

START writes the resulting live state. The successful-save message belongs
to this completed day. Reading the page, canceling, or holding confirmation
does not advance another day or repeat the skill gain.

## Recover the skill and earn the later wage

![A cold boot restores skill 40 and previews a later practice at the same wage](work-restored-plan.png)

Cold boot restores skill 40, the study history, actual needs and the 83-fund
balance. Its next preview correctly shows skill 40→50 with an unchanged
usual wage of ten. A manual live resave retains the same household state.

![The following real routine records both residents going to work](later-workday.png)

These rested founders can both work on day two. Riley earns nine and Jules
earns ten, taking the balance to 102. A further cold boot and live resave
retain those wages. Other starting needs may instead produce meals, rest or
social time under the existing routine.

## Verification and scope

The local cartridge test passed **73 separate emulator processes**: the
67-process complete candidate journey plus six prior-cartridge compatibility
processes (two for the existing pantry checkpoint and four for practiced
skill, live resaves and later wages). The prior pantry cartridge itself
loaded the skill-40 checkpoint, resaved it and paid the ten-fund wage on its
ordinary workday. The candidate then loaded and resaved that older reader's
result.

All 42 named timing windows measured 30.0–30.3 drawn frames and logic ticks
per second against the unchanged minimum of 29. The cartridge uses 150,116
EWRAM bytes and 25,116 IWRAM bytes, unchanged from the preceding local build;
ROM use increases by 1,496 bytes. Measured maximum stack use was 2,776 bytes.
The preceding PR24 journey's 31 physical flash files matched byte for byte.
Of 256 shared captures, 245 matched exactly; the remaining eleven differ
only in the Home Together header's `Pantry`→`Plans` navigation wording.

The 617-check native work suite covers both founders, wage thresholds,
near-cap skill gains, real later wages, unmet needs, opening funds, absence,
employment, cancellation, stale plans and checkpoint preservation. The real
controller/native journal suite passes 5,132 checks, including mapped
PlayStation labels, all page cancellation paths, held/chord controls and
manual-save feedback. The complete eleven slice suites pass UBSan and
ASan/UBSan; all fifteen portable prototype suites pass UBSan. Sixteen valid-CRC
mutations verify that the independent work wire checker rejects plausible
wrong fees, repeated gains, missing energy costs, incorrect wages and lost
story credits.

All four console adapters include the earned-save practice branch, physical
card/flash checks, cold live resaves and the later workday. This gallery's
measurements are from local GBA emulation; final four-port integration CI is
reported separately. No physical-console result is claimed here.

The `HFS1` payload remains **512 bytes** with unchanged `HFX1`–`HFX5`
layouts. The existing employment skill and study activity store the result;
there is no new saved activity ID or wire field. A new transient slice
command selects the practice plan. Full careers, schooling, institutional
research progression, the M1 shop/pet/interior goals and localization remain
open. Hoof's authored text remains English-only.

[Player guide](../../../sequel/slice/README.md#practice-for-a-later-workday)
· [Native work tests](../../../sequel/slice/test_home_work.c)
· [Independent saved-byte checks](../../../sequel/slice/home_day_checks.py)
· [GBA controller journey](../../../sequel/slice/test_gba.py)
