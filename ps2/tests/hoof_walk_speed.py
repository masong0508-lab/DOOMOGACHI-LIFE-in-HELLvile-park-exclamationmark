"""Report how fast an optional Hoof disc walks in Play!, against the shipped disc.

The first fieldwork walk holds Right for 1.3 seconds. At 30 game ticks a
second the shipped disc stops at x=380. A slower disc stops short of it.
This only reports; it does not fail the build.
"""
import argparse
import os
from pathlib import Path

from hoof_play import disable_key_repeat, record, run_disc, setup_pad

HOME_X, FULL_SPEED_X = 224, 380


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("play", type=Path)
    parser.add_argument("iso", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    config = out / "config"
    setup_pad(config)
    env = dict(os.environ, XDG_CONFIG_HOME=str(config), QT_QPA_PLATFORM="xcb",
               LIBGL_ALWAYS_SOFTWARE="1", GALLIUM_DRIVER="llvmpipe", ALSOFT_DRIVERS="null")
    disable_key_repeat(out, env)
    run_disc(args.play.resolve(), args.iso.resolve(), out, env, False)
    x = record(config / "Play Data Files/vfs/mc0/HOOF", "FIELDA", 1)[0]
    share = 100 * (x - HOME_X) // (FULL_SPEED_X - HOME_X)
    print(f"{args.iso.name}: walk reached x={x}, about {share}% of the shipped disc's speed")


if __name__ == "__main__":
    main()
