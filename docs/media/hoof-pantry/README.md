# Plan provisions at Home Pantry

Native-resolution captures from the December 8 GBA controller journey.
Home Pantry uses the same controller scene and household model on GBA,
PlayStation, Dreamcast and PlayStation 2. These captures and measurements
concern the isolated GBA feature build; final combined console validation is
tracked in [Port objectives](../../PORT_OBJECTIVES.md).

The final combined local cartridge also completed the entire journey and
both older-cartridge compatibility boots: 64 processes, with all 262 common
captures and 32 flash images byte-identical to the isolated feature build.
The images below therefore also represent that verified combined build.
Its ROM SHA-256 is
`322e12b557e22cf5b1408ccd2c3ea95d579e852a3003a6782e92ad019477cbdb`;
see the [combined measurements](../../benchmarks/boregotchi-hoof-pantry-rendering-2026-12-08.md).

## Choose the trip

![Home Pantry with actual funds and food](pantry.png)

After filing the relief receipt, open Home Together at the house. Left/Right
opens the pantry page, leaving the four original home choices intact.
Buying two food costs twelve opening funds, one actual day and the active
adult's featured activity. The other resident follows their own needs.
Maybe tomorrow or Back leaves the household unchanged.

## Read the actual result

![The paid shopping result and the housemate's work](purchase.png)

This route starts after supper, a workday and shared recovery. Riley buys
two portions while Jules earns nine funds at work. Day 3 becomes day 4;
food changes from four to six and funds from 98 to 95. Riley's energy falls
from 68 to 53; Jules's falls to 40. Both have 88 fullness and 76 social,
while health stays 89 and materials stay six. Day 4 has no kitchen return.
The result has cleared the previous save notice: START is still needed to
save the new day.

## Verification

The isolated cartridge passed 62 controller processes and 256 captures,
including the prior field study, music, both witnesses, relief order,
supper, routine and recovery journeys. Forty named timing windows passed
at 30.0–30.3 drawn FPS, including pantry planning and the result page. Eight
plausible wrong shopping records with repaired nested checksums were rejected
by the independent physical-save checker.

The earlier `7dda6e0` cartridge also cold-loaded and resaved the actual
shopping checkpoint. The new cartridge loaded and resaved its output with
the same household and field/music/story bytes; old and new notebook captures
matched exactly. The checkpoint remains 512 bytes. Shopping uses existing
Shop activity 3, and adds no save fields, IWRAM, EWRAM or transient menu bytes.
The feature adds 1,628 ROM bytes with the same GCC 13.2.1 toolchain.

Strict native UBSan and ASan/UBSan cover atomic refusals, both active founders,
hungry housemates, capped needs/food, one purchase per day, stale menus,
held and simultaneous input, successful/failed manual saves and port button
label bounds. LeakSanitizer was unavailable under this host's tracing;
ASan memory checks and UBSan remained enabled. The current Hoof authored
text is English only. Full M1 shops, pets and interiors remain future work.
