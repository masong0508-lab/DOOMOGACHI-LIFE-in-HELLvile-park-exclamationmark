"""Synthetic fault injection for the PS1 RAM/VRAM/display-list observer."""
import copy
from pathlib import Path
import struct
import tempfile

from test_body_continuity import inspect, read_capture, route, symbols, textured_quads, REQUIRED


def fixture():
    def blob(tag, address, size):
        sections[tag] = (address, bytearray(size))
        return sections[tag][1]

    sections = {}
    ent_addr, pool_addr, bb_addr, npc_addr = 0x80100000, 0x80101000, 0x80106000, 0x80107000
    meta = blob("META", 0, 20)
    struct.pack_into("<5I", meta, 0, 280, 2, 1, bb_addr, npc_addr)
    ow = blob("OWST", 0x80108000, 224)
    struct.pack_into("<ii", ow, 0, 1600, 1600)
    ow[8:11] = bytes([2, 1, 0])
    struct.pack_into("<ii", ow, 20, 1600, 1600)
    ent = blob("ENTR", ent_addr, 48 * 36)
    pool = blob("POOL", pool_addr, 48 * 384)
    npc = blob("NPCS", npc_addr, 40)
    struct.pack_into("<hBBii", npc, 0, 7, 0, 0, 1760, 1600)
    npc[28] = 2
    bb = blob("BILL", bb_addr, 40)
    textures = blob("TEXE", 0x80109000, 8192)
    pages = blob("PAGE", 0x8010b000, 1080)
    struct.pack_into("<H", pages, 0, 640)
    struct.pack_into("<I", pages, 16, 1)
    prims = blob("PRIM", 0x8010c000, 80)
    vram = bytearray(1024 * 512 * 2)
    for i, rid in enumerate((1000, 7)):
        e = i * 36
        struct.pack_into("<HHIIIIIIhBBBB", ent, e, 16, 24, pool_addr + i * 384,
                         101 + i, 2, 0, 0, 0, rid, 2, i, 1, 0)
        pixels = bytes((index * 13 + 17 + i * 31) % 256 for index in range(384))
        pool[i * 384:(i + 1) * 384] = pixels
        struct.pack_into("<iiiIHBB", bb, i * 20, (100 + i * 10) << 16,
                         100 << 16, 0, ent_addr + e, 256, 8, 0)
        u = 1 + i * 24
        struct.pack_into("<IIIBBBB", textures, i * 16, 101 + i,
                         (16 << 13) | (24 << 21), 1, 0, 1, u, 0)
        for row in range(24):
            start = ((256 + row) * 1024 + 640) * 2 + u
            vram[start:start + 16] = pixels[row * 16:(row + 1) * 16]
        p = i * 40
        struct.pack_into("<II", prims, p, 0x09ffffff, 0x2c808080)
        prims[p + 12:p + 14] = bytes([u, 0])
        prims[p + 20:p + 24] = bytes([u + 15, 0, 0x9a, 0])
        prims[p + 28:p + 30] = bytes([u, 23])
        prims[p + 36:p + 38] = bytes([u + 15, 23])
    perf = blob("PERF", 0x8010d000, 24)
    struct.pack_into("<II", perf, 16, 80, 2)
    r3 = blob("R3ST", 0x8010e000, 32)
    struct.pack_into("<H", r3, 10, 2)
    cam = blob("CAMR", 0x8010f000, 132)
    struct.pack_into("<3i", cam, 0, 100, -900, 0)
    struct.pack_into("<4i", cam, 32, -4096, 0, 0, 4096)
    struct.pack_into("<9h", cam, 48, 4096, 0, 0, 0, 0, -4096, 0, 4096, 0)
    struct.pack_into("<i", cam, 84, 10)
    struct.pack_into("<7i", cam, 92, 0, 0, 320, 240, 160, 120, 256)
    struct.pack_into("<i", cam, 128, 2000)
    return sections, vram


def self_test():
    valid, vram = fixture()
    identities = {}
    frame = inspect(valid, vram, 2, identities)
    assert len(frame["bodies"]) == 2 and all(b["primitive"] for b in frame["bodies"])
    assert len(textured_quads(valid["PRIM"][1])) == 2
    count = 0

    def rejects(name, mutate, message):
        nonlocal count
        sections, pixels = copy.deepcopy(valid), bytearray(vram)
        mutate(sections, pixels)
        try:
            inspect(sections, pixels, 2, dict(identities))
        except ValueError as error:
            assert message in str(error), f"{name}: wrong rejection: {error}"
        else:
            raise AssertionError(f"{name}: checker accepted the regression")
        count += 1

    def disappeared(s, _):
        struct.pack_into("<I", s["META"][1], 4, 1)
        s["BILL"] = (s["BILL"][0], s["BILL"][1][:20])

    rejects("body disappearance", disappeared, "missing from body batch")
    rejects("stale facing", lambda s, _: s["ENTR"][1].__setitem__(12, 0), "stale facing")
    rejects("partial job", lambda s, _: s["ENTR"][1].__setitem__(33, 1), "incomplete/busy")
    rejects("identity swap", lambda s, _: struct.pack_into("<h", s["ENTR"][1], 28, 7), "different world position")
    rejects("UID mutation", lambda s, _: s["POOL"][1].__setitem__(0, 99), "UID reused")
    rejects("stale upload", lambda _, v: v.__setitem__((256 * 1024 + 640) * 2 + 1, 99), "VRAM pixels differ")
    rejects("stale page", lambda s, _: s["PAGE"][1].__setitem__(16, 2), "no current VRAM texture")
    rejects("dropped polygon", lambda s, _: s["PRIM"][1].__setitem__(7, 0x34), "no textured primitive")
    rejects("empty pixels", lambda s, _: s["POOL"][1].__setitem__(slice(0, 384), bytes(384)), "transparent body")
    rejects("null body pointer", lambda s, _: struct.pack_into("<I", s["BILL"][1], 12, 0), "missing from body batch")
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / "sample.bct"
        raw = b"BCT1" + b"".join(tag.encode() + struct.pack("<II", addr, len(data)) + data
                                 for tag, (addr, data) in valid.items())
        path.write_bytes(raw)
        path.with_suffix(".bvr").write_bytes(vram)
        loaded, video = read_capture(path)
        inspect(loaded, video, 2, {})
        # Canonical Redux returns a two-megabyte backing allocation; only
        # physical PS1 rows 0..511 address the textures. Tail data must not
        # change the interpretation, and a missing physical row must fail.
        path.with_suffix(".bvr").write_bytes(vram + bytes([0xa5]) * len(vram))
        loaded, video = read_capture(path)
        assert video == vram
        inspect(loaded, video, 2, {})
        for size in (len(vram) - 2048, len(vram) + 2048, len(vram) * 3):
            path.with_suffix(".bvr").write_bytes(bytes(size))
            try:
                read_capture(path)
            except ValueError as error:
                assert "incomplete PS1 VRAM capture" in str(error)
            else:
                raise AssertionError("checker accepted an unknown/truncated VRAM size")
        nm = Path(temp) / "test.map"
        nm.write_text("".join(f"{name} b ffffffff80100000 {size or 256:x}\n" for name, size in REQUIRED.items()))
        assert all(s["addr"] == 0x80100000 for s in symbols(nm).values())
    script, samples = route()
    from run import compile_script
    commands, warnings, _ = compile_script(script.splitlines())
    assert len(samples) == 96 and not warnings
    assert sum(c.startswith("observe ") for c in commands) == len(samples)
    print(f"PS1 body checker: valid RAM/VRAM/FT4 frame, capture/map parsing, 96-tick route, {count} rejected faults")


if __name__ == "__main__":
    self_test()
