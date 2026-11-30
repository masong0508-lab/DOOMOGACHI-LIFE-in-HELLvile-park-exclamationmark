#!/usr/bin/env python3
"""Verify that the standalone boot entry and executable are on the built Mode 2 disc."""
import argparse
import struct
from pathlib import Path


def check(folder):
    cue = (folder / "hoof.cue").read_text()
    assert 'FILE "hoof.bin" BINARY' in cue and 'TRACK 01 MODE2/2352' in cue
    raw = (folder / "hoof.bin").read_bytes()
    assert len(raw) % 2352 == 0
    iso = b"".join(raw[i + 24:i + 2072] for i in range(0, len(raw), 2352))
    pvd = iso[16 * 2048:17 * 2048]
    assert pvd[:7] == b"\x01CD001\x01" and pvd[40:72].rstrip() == b"HOOF_FIELD_STUDY"

    def data(record):
        extent = struct.unpack_from("<I", record, 2)[0] * 2048
        size = struct.unpack_from("<I", record, 10)[0]
        return iso[extent:extent + size]

    root = data(pvd[156:190])
    entries = {}
    offset = 0
    while offset < len(root) and root[offset]:
        record = root[offset:offset + root[offset]]
        name = record[33:33 + record[32]]
        entries[name] = data(record)
        offset += len(record)
    assert b"BOOT=cdrom:\\HOOF.EXE;1" in entries[b"SYSTEM.CNF;1"].splitlines()
    exe = (folder / "hoof.exe").read_bytes()
    assert exe[:8] == b"PS-X EXE" and entries[b"HOOF.EXE;1"] == exe
    assert len(exe) == 2048 + struct.unpack_from("<I", exe, 0x1c)[0]
    print(f"Hoof PS1 disc: boot entry, executable ({len(exe)} bytes), and media layout verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    check(parser.parse_args().folder)
