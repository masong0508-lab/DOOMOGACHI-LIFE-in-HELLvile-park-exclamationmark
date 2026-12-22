#!/usr/bin/env python3
"""ovl_pack_sat.py - write the scene overlay groups of the linked Saturn ELF to OVL.BIN (docs/SATURN.md S3b).

    ovl_pack_sat.py OBJCOPY game.elf OVL.BIN

The output sections .ovl_01 .. .ovl_NN (build/ovl_slot.ld) all have the slot as their address. OVL.BIN is read by
saturn/src/overlay.c, in 2048-byte sectors: sector 0 = big-endian u32s {"SOVL", 1, N, slot address, slot size
(__ovl_slot_end - __ovl_slot), then per group: first sector, bytes}; every group starts on a sector boundary.
Groups are stored raw (the PS1's LZ packing can come later). Stdlib only, deterministic.
"""
import os
import re
import struct
import subprocess
import sys
import tempfile

SECTOR = 2048


def main(argv):
    if len(argv) != 4:
        sys.stderr.write(__doc__)
        return 2
    objcopy, elf, out = argv[1:]
    secs = subprocess.run(["readelf", "-S", "-W", elf], check=True, capture_output=True, text=True).stdout
    groups = sorted((int(m.group(1)), int(m.group(2), 16), int(m.group(3), 16))
                    for m in re.finditer(r"\]\s+\.ovl_(\d+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)", secs))
    syms = subprocess.run(["readelf", "-s", "-W", elf], check=True, capture_output=True, text=True).stdout
    val = {m.group(2): int(m.group(1), 16) for m in re.finditer(r":\s+([0-9a-f]+)\s+\d+\s+\w+\s+\w+\s+\w+\s+\S+\s+(\S+)$",
                                                                 syms, re.M)}
    slot, end = val["__ovl_slot"], val["__ovl_slot_end"]
    if [g[0] for g in groups] != list(range(1, len(groups) + 1)) or any(g[1] != slot for g in groups):
        sys.stderr.write("ovl_pack_sat: the .ovl_NN sections are not 1..N at the slot\n")
        return 1
    body, table, sector = b"", [], 1
    with tempfile.TemporaryDirectory() as tmp:
        for k, _, size in groups:
            path = os.path.join(tmp, "g.bin")
            subprocess.run([objcopy, "-O", "binary", "-j", ".ovl_%02d" % k, elf, path], check=True)
            data = open(path, "rb").read()
            if len(data) != size:
                sys.stderr.write("ovl_pack_sat: .ovl_%02d is %d bytes, the section says %d\n" % (k, len(data), size))
                return 1
            table += [sector, size]
            data += bytes(-len(data) % SECTOR)
            body += data
            sector += len(data) // SECTOR
    head = struct.pack(">5I", 0x534F564C, 1, len(groups), slot, end - slot) + struct.pack(">%dI" % len(table), *table)
    if len(head) > SECTOR:
        sys.stderr.write("ovl_pack_sat: too many groups for one header sector\n")
        return 1
    with open(out, "wb") as f:
        f.write(head + bytes(SECTOR - len(head)) + body)
    print("ovl_pack_sat: %s: %d groups, %d KB, slot %d KB at 0x%08X" % (out, len(groups), len(body) // 1024,
                                                                        (end - slot) // 1024, slot))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
