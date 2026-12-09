# Rest and eat at Home Together

Native-resolution captures from the December 8 GBA controller journey. These
screens show the shared scene used by all four Hoof ports; the measurements
below concern this GBA build and host validation.

## Choose a recovery day

![Rest and eat selected](care-plan.png)

After filing the relief receipt, open Home Together at the house. Down twice
selects **Rest and eat (2 food)**. The plan takes one day and both residents'
activities. The menu explains the food, rest and wage tradeoff before
confirmation. Supper remains the default; Up still selects Maybe tomorrow.

## The committed result

![Both residents have eaten and rested](care-unsaved.png)

This route first shares supper and follows a working day. Both residents are
then too tired for another supper. Rest and eat advances day 2 to day 3,
spends two servings, and changes each resident's fullness from 88 to 100,
energy from 43 to 68, social from 92 to 84 and health from 85 to 89. Funds
remain 98 and materials remain six. Day 3 has no shelter-kitchen return.

The result displays the real Full, Health and Rest values. Each person's
saved activity is the existing Rest action. The day still needs a manual
save, including when the preceding menu was already saved.

![Successful manual save](care-saved.png)

## Validation and scope

The exact GBA cartridge passed 58 controller-driven processes, including the
existing field study, witnesses, music, relief order and save protection.
The four added care processes cover cancellation, the tired supper refusal,
care confirmation, a read-only cold boot and an explicit resave of restored
RAM. The 38 named timing windows measured 30.0–30.2 drawn frames and logic
ticks per second; 34 of those windows cover walking.

The previous `4fd2cd45` cartridge also read and resaved the care checkpoint;
the new cartridge loaded that resave with the same food, needs, Rest history
and field/music/relief credits. The checkpoint remains 512 bytes and uses the
unchanged HFX5 layout. The care choice adds 828 ROM bytes and no IWRAM, EWRAM,
main-stack reservation or transient menu-state bytes.

The combined continuation also includes the shared GBA rectangle change.
That cartridge uses 25,116 IWRAM bytes and retains 6,884 bytes of main-stack
capacity. All 242 journey captures remain byte-identical to the isolated
care build pictured here. [Combined measurements and port gates](../../benchmarks/boregotchi-hoof-care-rendering-2026-12-08.md)

Strict C99/UBSan and ASan/UBSan passed the shared slice suites. The focused
care suite checks 949 outcomes/guards, including both actors, asymmetric
needs, caps, severe hunger, adult presence, food refusal, stale input and
save/reload. The shared controller/text/save-feedback test passes 2,184
checks with GBA and PlayStation labels, including 240×160 bounds and the
centered 320×240 PlayStation surface. LeakSanitizer could not run under this
environment's ptrace; ASan/UBSan ran with `detect_leaks=0`. This pass does not
claim physical-console verification. Other console controller and storage
journeys remain separate integration gates.

[Machine-readable measurements](../../benchmarks/hoof-home-care-2026-12-08.json)
· [Household effects and severe-hunger ordering](../../HOUSEHOLD_PLAY.md)

Reproduce the shared and GBA checks from the repository root:

```sh
make -C sequel/slice test
ASAN_OPTIONS=detect_leaks=0 make -C sequel/slice test SAN=address,undefined
make -C sequel/slice test BUILD=build/ps1-labels CPPFLAGS='-DDOOMO_PLATFORM_PS1=1 -I../../core/include'
make -C gba hoof harness
python3 sequel/slice/test_gba.py --out gba/build/hoof-care-journey
```
