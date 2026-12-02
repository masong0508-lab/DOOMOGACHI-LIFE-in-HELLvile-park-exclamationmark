"""Boot the shipping Hoof ISO twice using Play!'s Qt controller and file-backed card."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import time
import xml.etree.ElementTree as ET
import zlib


def setup_pad(config):
    profile = config / "Play Data Files/inputprofiles/default.xml"
    profile.parent.mkdir(parents=True)
    root = ET.Element("Config")
    for button, key in {"cross": 90, "dpad_right": 0x01000014, "dpad_left": 0x01000012,
                        "dpad_up": 0x01000013, "dpad_down": 0x01000015, "start": 0x01000004}.items():
        for name, value in {"bindingtype": 1, "bindingtarget1.keyType": 0,
                            "bindingtarget1.providerId": int.from_bytes(b"QtKy", "big"),
                            "bindingtarget1.keyId": key}.items():
            ET.SubElement(root, "Preference", Name=f"input.pad1.{button}.{name}",
                          Type="integer", Value=str(value))
    ET.ElementTree(root).write(profile)


def run_disc(emulator, iso, out, env, again):
    tag = "reload" if again else "first"
    with (out / f"{tag}.log").open("wb") as log:
        proc = subprocess.Popen([emulator, "--disc", iso], env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            result = subprocess.check_output(
                ["xdotool", "search", "--sync", "--onlyvisible", "--name", "Play! -"],
                text=True, timeout=45)
            window = result.splitlines()[-1]
            subprocess.run(["xdotool", "windowfocus", "--sync", window], check=True)

            def key(name, duration=0.4):
                subprocess.run(["xdotool", "keydown", name], check=True)
                time.sleep(duration)
                subprocess.run(["xdotool", "keyup", name], check=True)
                time.sleep(0.7)

            def screenshot(stage):
                subprocess.run(["import", "-window", window, str(out / f"{tag}-{stage}.png")],
                               check=True, timeout=15)

            time.sleep(12)
            screenshot("title")
            key("z")                        # Cross enters the district
            screenshot("field")
            if not again:
                key("z")                    # Pack the kit at the home station
                key("Right", 1.3)
                screenshot("walk")
            key("Return")                   # Start writes via PADMAN and libmc
            time.sleep(2)
            screenshot("save")
            if proc.poll() is not None:
                raise RuntimeError(f"Play! exited early with code {proc.returncode}")
        finally:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()


def field_sample(png):
    # The centre contains the play surface at either window size. Exclude Qt
    # chrome and the lower HUD so a changed label cannot satisfy the walk check.
    rgb = subprocess.check_output(["convert", png, "-gravity", "center", "-crop", "60%x40%+0+0",
                                   "+repage", "-sample", "64x32!", "-depth", "8", "rgb:-"])
    if len(rgb) != 64 * 32 * 3:
        raise ValueError(f"Missing field pixels in {png.name}")
    return list(zip(rgb[::3], rgb[1::3], rgb[2::3]))


def verify_field(out):
    title, home, walk = [field_sample(out / f"first-{stage}.png")
                         for stage in ("title", "field", "walk")]
    for before, after in ((title, home), (home, walk)):
        if len(set(after)) < 12 or sum(x != y for x, y in zip(before, after)) < len(after) // 20:
            raise ValueError("Expected visible district geometry to change after entering and walking")


def record(card, name, generation):
    data = (card / name).read_bytes()
    if len(data) != 512 or data[:8] != b"HFS1HFW1" or zlib.crc32(data[:508]) != int.from_bytes(data[508:], "little"):
        raise ValueError(f"Invalid Hoof card record {name}")
    if struct.unpack_from("<I", data, 8)[0] != generation:
        raise ValueError(f"Unexpected save generation in {name}")
    x, y, flags = struct.unpack_from("<HHB", data, 436)
    if x <= 224 or y != 864 or flags != 1:
        raise ValueError(f"Expected the walker east of home with kit packed, got {x}, {y}, {flags}")
    return x, y, flags


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("play", type=Path)
    parser.add_argument("iso", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    config = out / "config"
    setup_pad(config)                       # Fails if the run directory already has a card/profile.
    env = dict(os.environ, XDG_CONFIG_HOME=str(config), QT_QPA_PLATFORM="xcb",
               LIBGL_ALWAYS_SOFTWARE="1", GALLIUM_DRIVER="llvmpipe", ALSOFT_DRIVERS="null")
    card = config / "Play Data Files/vfs/mc0/HOOF"
    run_disc(args.play.resolve(), args.iso.resolve(), out, env, False)
    first = record(card, "FIELDA", 1)
    verify_field(out)
    run_disc(args.play.resolve(), args.iso.resolve(), out, env, True)
    if record(card, "FIELDB", 2) != first:
        raise ValueError("Cold boot did not restore the original walk and kit")
    if record(card, "FIELDA", 1) != first:
        raise ValueError("Second save lost the previous generation")
    print(f"PS2 disc entered the field, earned its kit, walked to {first[:2]}, saved and restored")


if __name__ == "__main__":
    main()
