# saturn/ — Sega Saturn port of the first game (work in progress)

The plan, the phases and a handoff for each phase: [docs/SATURN.md](../docs/SATURN.md).
Status: [docs/design/held/status/SATURN.md](../docs/design/held/status/SATURN.md).

| Path | What |
|---|---|
| `tools/jo_pins.env` | the Jo Engine pin (version 2026.13, commit) |
| `tools/setup_jo.sh` | fetches Jo Engine at the pin into `$JO_ROOT` (default `/opt/joengine`, about 640 MB) |
| `tools/run_yabause.sh` | boots a disc in Yabause with its emulated BIOS, headless, and saves a PNG |
| `hello/` | phase S0: the game's palette and font on a VDP2 8bpp frame buffer |

## Build and run (Ubuntu 24.04)

```sh
sh saturn/tools/setup_jo.sh                         # Jo Engine 2026.13 -> /opt/joengine
apt install genisoimage yabause-qt xvfb x11-apps imagemagick
make -C saturn/hello                                # -> saturn/hello/game.cue + game.bin
saturn/tools/run_yabause.sh saturn/hello/game.cue /tmp/hello.png
```

No Sega Saturn BIOS is used or needed anywhere: Yabause runs with `-nb` (its own emulated BIOS).
Emulator timing is not console timing.

## Credits

Built with [Jo Engine](https://jo-engine.org/) by Johannes Fetz, MIT licence. Jo Engine is fetched at
build time and is not part of this repository.
