"""Isolated Play! setup and collection of its actual guest console files."""
import hashlib
import os
from pathlib import Path
import subprocess
import time
import xml.etree.ElementTree as ET

PINNED_PLAY_SHA256 = "81568990056a2efb4bbdb267daa18278dd9494b79b8925da373d19a7bcf589ad"


def sha256(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as source:
        while block := source.read(1024 * 1024):
            digest.update(block)
    return digest.hexdigest()


def prepare_play(out, image, launch, emulator, package, software_gl):
    config = out / "play-config"
    # Play appends stdout. Never combine a previous boot's counters with this
    # run, and never edit the user's normal Play preferences or memory cards.
    config.mkdir(exist_ok=False)
    data = config / "Play Data Files"
    data.mkdir()
    settings = ET.Element("Config")
    # Upstream 0bd77c19 Source/iop/Iop_Ioman.cpp opens ps2_stdout.txt and
    # ps2_stderr.txt only when this preference is true (or a debugger build).
    ET.SubElement(settings, "Preference", Name="iop.fileio.stdlogging",
                  Type="boolean", Value="true")
    ET.ElementTree(settings).write(data / "config.xml")
    profile = data / "inputprofiles/default.xml"
    profile.parent.mkdir()
    pad = ET.Element("Config")
    keys = {"cross": 90, "circle": 88, "start": 0x01000004,
            "dpad_right": 0x01000014, "dpad_left": 0x01000012,
            "dpad_up": 0x01000013, "dpad_down": 0x01000015}
    for button, key in keys.items():
        for name, value in {"bindingtype": 1, "bindingtarget1.keyType": 0,
                            "bindingtarget1.providerId": int.from_bytes(b"QtKy", "big"),
                            "bindingtarget1.keyId": key}.items():
            ET.SubElement(pad, "Preference", Name=f"input.pad1.{button}.{name}",
                          Type="integer", Value=str(value))
    ET.ElementTree(pad).write(profile)
    env = dict(os.environ, XDG_CONFIG_HOME=str(config), QT_QPA_PLATFORM="xcb")
    if software_gl:
        env.update(LIBGL_ALWAYS_SOFTWARE="1", GALLIUM_DRIVER="llvmpipe",
                   MESA_LOADER_DRIVER_OVERRIDE="llvmpipe")
    if emulator:
        executable = Path(emulator).absolute()
        if not executable.is_file() or not os.access(executable, os.X_OK):
            raise ValueError("--emulator must name an executable Play! launcher")
        provenance = dict(distribution="explicit native Play! launcher",
                          launcher=str(executable), resolved_launcher=str(executable.resolve()),
                          launcher_sha256=sha256(executable))
        if package:
            package = Path(package).resolve()
            digest = sha256(package)
            if digest != PINNED_PLAY_SHA256:
                raise ValueError("Play! package does not match the pinned 0.70 AppImage")
            provenance.update(package=package.name, package_sha256=digest,
                              pinned_release="0.70", upstream_commit="0bd77c19fbbdb83e98988fc5b7944dbeee9eee3e")
        version = subprocess.run([str(executable), "--version"], env=env, cwd=out,
                                 capture_output=True, text=True, timeout=15, check=True)
        provenance["reported_version"] = version.stdout.strip()
        cmd = [str(executable)]
    else:
        if package:
            raise ValueError("--emulator-package requires --emulator")
        info = subprocess.run(["flatpak", "info", "--user", "org.purei.Play"],
                              capture_output=True, text=True, timeout=15, check=True)
        commit = subprocess.run(["flatpak", "info", "--user", "--show-commit", "org.purei.Play"],
                                capture_output=True, text=True, timeout=15, check=True)
        provenance = dict(distribution="Flathub org.purei.Play", flatpak_info=info.stdout,
                          flatpak_commit=commit.stdout.strip())
        flags = [f"--env=XDG_CONFIG_HOME={config}", "--env=QT_QPA_PLATFORM=xcb"]
        if software_gl:
            flags += [f"--env={name}={env[name]}" for name in
                      ("LIBGL_ALWAYS_SOFTWARE", "GALLIUM_DRIVER", "MESA_LOADER_DRIVER_OVERRIDE")]
        if "ALSOFT_DRIVERS" in env:
            flags.append(f"--env=ALSOFT_DRIVERS={env['ALSOFT_DRIVERS']}")
        cmd = ["flatpak", "run", "--user", *flags, f"--filesystem={image.parent}:ro",
               f"--filesystem={out}", "org.purei.Play"]
    provenance.update(input_profile_sha256=sha256(profile),
                      initial_config_sha256=sha256(data / "config.xml"),
                      host_audio_backend=env.get("ALSOFT_DRIVERS", "system default"),
                      guest_console="iop.fileio.stdlogging=true; separate ps2_stdout.txt")
    return cmd + ["--" + launch, str(image)], env, provenance, data


class ConsoleTail:
    """Observe delivery on the host clock; guest timer readings stay separate."""
    poll_seconds = 0.1

    def __init__(self, path, started):
        self.path, self.started = path, started
        self.offset, self.pending, self.observations = 0, b"", []

    def poll(self):
        if not self.path.is_file():
            return
        with self.path.open("rb") as source:
            if source.seek(0, 2) < self.offset:
                raise RuntimeError("Play! guest console was truncated during the capture")
            source.seek(self.offset)
            block = source.read()
            self.offset = source.tell()
        self.pending += block
        while b"\n" in self.pending:
            raw, self.pending = self.pending.split(b"\n", 1)
            line = raw.decode("utf-8", errors="replace").rstrip("\r")
            if "PS2_CADENCE " in line or "PS2_FRAME_HEARTBEAT " in line:
                self.observations.append(dict(host_observed_seconds=round(time.monotonic()-self.started, 6),
                                              line=line))

    def wait_until(self, target):
        while True:
            self.poll()
            remaining = target - time.monotonic()
            if remaining <= 0:
                return
            time.sleep(min(self.poll_seconds, remaining))


def collect_guest_console(data, out):
    files = {}
    for name in ("ps2_stdout.txt", "ps2_stderr.txt"):
        path = data / name
        content = path.read_bytes() if path.is_file() else b""
        (out / name).write_bytes(content)
        files[name] = dict(present=path.is_file(), bytes=len(content),
                           sha256=hashlib.sha256(content).hexdigest())
    return (out / "ps2_stdout.txt").read_text(encoding="utf-8", errors="replace"), files
