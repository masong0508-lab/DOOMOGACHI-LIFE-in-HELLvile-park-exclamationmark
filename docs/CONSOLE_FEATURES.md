# What only one console can do

Each console has one feature of its own in each game (December 22). It uses a part that the other consoles lack, and the prompt bar offers it only where that part is there. Nothing here changes a save: finds, bests and favourites last until the console is switched off.

## BOREagotchi TIME!

Open your Boreagotchi's screen and press **L** (L1 on the PlayStations, the left trigger on Dreamcast).

| Console | Prompt | What happens | The part it uses |
|---|---|---|---|
| Game Boy Advance | Pocket nap | The whole console sleeps until you hold **L and R together**. The pet then tells you its dream. | The low-power Stop mode |
| PlayStation | Sniff card | The pet smells the saves on the card in slot 1 and says what each one smells of. **A** asks for its favourite. It reads only the names and changes nothing. | The memory card |
| PlayStation 2 | Clock | The console's own time and date, a greeting for the hour and the holidays, and a bell on the hour (**A** turns it on). | The battery clock |
| Dreamcast | Peek | The pet hides under one of three cups. Only the VMU's screen shows which. Follow the swaps on the TV, five rounds. Three finds count as a won game. | The VMU's screen |

On Dreamcast the pet also lives on the VMU's screen the whole time you play, with its hunger and joy hearts and a blinking **!** when it calls.

## Universe's Hoof

These are on the walk in the open field, away from a door, the bandstand or a job. The bottom line shows the button.

| Console | Prompt | What happens | The part it uses |
|---|---|---|---|
| Game Boy Advance | L Loupe | Look closer at the live view, 2 to 4 times (**R** zooms, the D-pad looks around). Five star grains show only through it: hold one in the middle at 3 times or closer. | The screen's scaling hardware |
| PlayStation | L1 Echo | The hill sings a call on Cross, Circle, Square and Triangle. Sing it back. Each call is a note longer, up to eight. | The sound chip's hall reverb |
| PlayStation 2 | L1 Hold, at a pond | Skip a stone by how hard you squeeze L1. Keep the squeeze in the drifting gold band, then let go. | The DualShock 2's pressure buttons |
| Dreamcast | L Dig | Six keepsakes are buried in the park. The VMU's screen has a needle, bars and a count, and the Jump Pack beats as you get near. | The VMU's screen and the Jump Pack |

A Dreamcast with no VMU in the controller keeps the field as it was. A PlayStation 2 pad that reports no pressure keeps the timing bar at the ponds.

## Where the code is

The first game's features are in `core/src/pet_extra.inc`, the sequel's in `sequel/slice/field_toys.inc`. The consoles' parts are small functions declared in `core/include/doomo/plat_ext.h`:

| Function | Console file |
|---|---|
| `plat_pocket_nap` | `gba/src/nap.c` |
| `plat_card_sniff` | `ps1/src/cardsniff.c` |
| `plat_wall_clock` | `ps2/src/wallclock.c` |
| `plat_lcd48` | `dc/src/vmulcd.c`, and `dc/src/vmupet.c` for the living pet |

The computer build has all of them, so the tests play each one with `pet_extra_kind` or `hoof_toy_kind`. The Saturn has none of these.

## Tests

| Check | Command |
|---|---|
| All four pet features | `make -C core test` (`core/tests/test_pet_extra.c`) |
| All four field features | `make -C sequel/slice test` |
| The pet on the VMU's screen | `make -C dc/tests/vmu test` |
| The PS2 clock's fields | `ps2/tests/clock_test.c` in the PS2 workflow |
| GBA in mGBA | `make -C gba test-nap`, and the loupe in `make -C gba test-hoof` |
| PS1 in PCSX-Redux | `ps1/harness/test_card_sniff.py`, and the echo in `sequel/ports/ps1/test_card.py` |
| Dreamcast in Flycast | the `vmupet` check in `make -C dc vmu-test`, and `dc/hoof/finder.txt` in `make -C dc hoof-flycast` |
| PS2 in Play! | the clock line in the boot log |

No emulator here can show everything. [HARDWARE_CHECK.md](HARDWARE_CHECK.md) lists what needs a real console.
