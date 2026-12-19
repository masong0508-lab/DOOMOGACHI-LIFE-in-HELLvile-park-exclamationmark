#!/usr/bin/env python3
"""Check original-game Chapter 1 bodies on the canonical PS1 disc.

The optional harness observer only reads completed frames. Each of 96 consecutive
walking/running ticks checks the full deferred body list, resident identity and
requested direction, immutable UID pixels, uploaded PAL8 texels, and POLY_FT4
packets for bodies safely inside the view. This is finite route coverage, not an
assertion about every scene or about PS1 hardware performance. Hoof's distinct
renderer remains covered by sequel/ports/ps1/test_card.py.

Run --self-test without an emulator to exercise the checker with independently
constructed packets and inject the disappearance, stale-facing, identity-swap,
partial-image, stale-VRAM and dropped-polygon failures that it must reject.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BODY_W, BODY_H, BODY_BYTES = 16, 24, 384
CACHE_SIZE, CACHE_COUNT, NPC_SIZE, BB_SIZE = 36, 48, 40, 20
PLAYER = 1000
DIRECTIONS = (("RIGHT", 2), ("LEFT", 1), ("UP", 3), ("DOWN", 0))
REQUIRED = {"ow": None, "ow_bb_count": 4, "ow_npc_count": 4,
            "ow_scr": 4, "doomo_frame_bb": 4, "ent": CACHE_SIZE * CACHE_COUNT,
            "pool": BODY_BYTES * CACHE_COUNT, "s_images": 512 * 16,
            "s_page": 6 * 180, "g_perf": 24, "g_r3stats": 32,
            "g_cam": None, "g_cur": 4, "s_prim": 2 * (53 * 1024 - 256),
            "g_prim_ptr": 4, "g_loop_frames": 4}


def check(ok, message):
    if not ok:
        raise ValueError(message)


def u16(raw, offset=0):
    return struct.unpack_from("<H", raw, offset)[0]


def u32(raw, offset=0):
    return struct.unpack_from("<I", raw, offset)[0]


def i32(raw, offset=0):
    return struct.unpack_from("<i", raw, offset)[0]


def symbols(path):
    """nm -f posix -l -n, including local objects and sign-extended MIPS addresses."""
    candidates = {name: [] for name in REQUIRED}
    for line in path.read_text().splitlines():
        p = line.split()
        if len(p) < 4 or p[0] not in candidates:
            continue
        name = p[0]
        try:
            address, size = int(p[2], 16) & 0xffffffff, int(p[3], 16)
        except ValueError:
            continue
        if REQUIRED[name] is None or size == REQUIRED[name]:
            candidates[name].append({"addr": address, "size": size})
    result = {}
    for name, values in candidates.items():
        check(len(values) == 1, f"{name}: expected one symbol of size {REQUIRED[name]}, found {values}")
        result[name] = values[0]
    check(result["ow"]["size"] >= 28 and result["g_cam"]["size"] >= 132,
          "unexpected OwState/R3Cam layout")
    return result


def read_capture(path):
    raw = path.read_bytes()
    check(raw[:4] == b"BCT1", f"{path}: bad capture header")
    sections, pos = {}, 4
    while pos < len(raw):
        check(pos + 12 <= len(raw), "truncated capture section")
        tag = raw[pos:pos + 4].decode("ascii")
        addr, size = struct.unpack_from("<II", raw, pos + 4)
        pos += 12
        check(tag not in sections and pos + size <= len(raw), "invalid capture section")
        sections[tag] = (addr, raw[pos:pos + size])
        pos += size
    check(set(sections) == {"META", "OWST", "ENTR", "POOL", "TEXE", "PAGE", "PERF",
                            "R3ST", "CAMR", "NPCS", "BILL", "PRIM"}, "missing capture section")
    vram = path.with_suffix(".bvr").read_bytes()
    # The pinned Redux build exposes a 1024-row GPU backing allocation. PS1
    # display/texture addresses use the first 512 rows, as run.py's existing
    # VRAM screenshot decoder does. Also accept a physical 512-row dump, but
    # reject truncated or otherwise unknown sizes instead of padding pixels.
    physical_size = 1024 * 512 * 2
    check(len(vram) in (physical_size, physical_size * 2), "incomplete PS1 VRAM capture")
    return sections, vram[:physical_size]


def textured_quads(raw):
    """Walk allocated DMA packets; return actual emitted FT4 texture rectangles."""
    result, pos = [], 0
    while pos < len(raw):
        check(pos + 4 <= len(raw), "truncated primitive tag")
        words = u32(raw, pos) >> 24
        size = (words + 1) * 4
        check(words > 0 and pos + size <= len(raw), f"invalid primitive packet at {pos}")
        if words == 9 and raw[pos + 7] & 0xfc == 0x2c:
            p = raw[pos:pos + size]
            result.append({"u": p[12], "v": p[13], "tpage": u16(p, 22),
                           # exclusive right/bottom UVs (r3d.c r3_billboard)
                           "w": (p[20] - p[12]) % 256,
                           "h": (p[29] - p[13]) % 256})
        pos += size
    return result


def safely_in_view(bb, cam):
    """Conservative projection: require every vertex eight pixels inside the view.

    The captured GTE matrix is authoritative. An eight-pixel margin avoids
    claiming bit-exact GTE divide emulation at a clipping boundary. The player
    is independently required to have a textured packet on every sampled tick.
    """
    px, py, pz = struct.unpack_from("<3i", cam)
    sa, ca, sp, cp = struct.unpack_from("<4i", cam, 32)
    matrix = struct.unpack_from("<9h", cam, 48)
    trans = struct.unpack_from("<3i", cam, 68)
    vx, vy, vw, vh, cx, cy, h = struct.unpack_from("<7i", cam, 92)
    clip, far = i32(cam, 84), i32(cam, 128)
    scale = (u16(bb, 16) or 256) * 2
    width, height = BODY_W * scale >> 8, BODY_H * scale >> 8
    x, y, z = [(i32(bb, j * 4) >> 16) - c for j, c in enumerate((px, py, pz))]
    ux, uy = -ca * sp >> 12, -sa * sp >> 12
    for side, top in ((-width // 2, height), (width // 2, height),
                      (-width // 2, 0), (width // 2, 0)):
        q = (x + (-sa * side >> 12) + (ux * top >> 12),
             y + (ca * side >> 12) + (uy * top >> 12), z + (cp * top >> 12))
        c = [sum(matrix[row * 3 + k] * q[k] for k in range(3)) // 4096 + trans[row]
             for row in range(3)]
        if not clip + 8 < c[2] < far - 8:
            return False
        sx, sy = cx + c[0] * h / c[2], cy + c[1] * h / c[2]
        if not vx + 8 <= sx < vx + vw - 8 or not vy + 8 <= sy < vy + vh - 8:
            return False
    return True


def inspect(sections, vram, expected_dir, identities):
    """Validate one finished frame and return compact, reviewable evidence."""
    data = {name: value[1] for name, value in sections.items()}
    frame, count, ncount, _, _ = struct.unpack("<5I", data["META"])
    check(len(data["BILL"]) == count * BB_SIZE and len(data["NPCS"]) == ncount * NPC_SIZE,
          "billboard/NPC capture size mismatch")
    check(len(data["ENTR"]) == CACHE_COUNT * CACHE_SIZE and len(data["POOL"]) == CACHE_COUNT * BODY_BYTES,
          "body cache ABI changed")
    check(data["OWST"][8] == expected_dir, "input did not reach the requested player direction")
    check(data["OWST"][9] != 0, "the walking route did not move the player")
    camx, camy = i32(data["OWST"], 20), i32(data["OWST"], 24)
    wanted = {PLAYER: (expected_dir, i32(data["OWST"]), i32(data["OWST"], 4))}
    for i in range(ncount):
        n = data["NPCS"][i * NPC_SIZE:(i + 1) * NPC_SIZE]
        rid = struct.unpack_from("<h", n)[0]
        x, y = i32(n, 4), i32(n, 8)
        if n[2] == 0 and rid != PLAYER and camx - 640 * 16 <= x <= camx + 640 * 16 and camy - 700 * 16 <= y <= camy + 520 * 16:
            check(rid not in wanted, "duplicate resident in NPC roster")
            wanted[rid] = (n[28], x, y)
    check(len(wanted) >= 2, "route has no resident beside the player")
    quads = textured_quads(data["PRIM"])
    entries, texels, pages = data["ENTR"], data["TEXE"], data["PAGE"]
    found, bodies = set(), []
    for i in range(count):
        bb = data["BILL"][i * BB_SIZE:(i + 1) * BB_SIZE]
        image = u32(bb, 12)
        offset = image - sections["ENTR"][0]
        if not 0 <= offset < len(entries):
            continue  # props, markers, pets use the static sprite pool
        check(offset % CACHE_SIZE == 0, "billboard points inside a cache entry")
        e = entries[offset:offset + CACHE_SIZE]
        rid = struct.unpack_from("<h", e, 28)[0]
        check(e[30] == 2 and e[32] == 1 and e[33] == 0, f"resident {rid}: incomplete/busy body")
        check((u16(e), u16(e, 2)) == (BODY_W, BODY_H), f"resident {rid}: wrong body dimensions")
        check(rid in wanted and rid not in found, f"resident {rid}: body identity swap or duplicate")
        direction, x, y = wanted[rid]
        check(abs((i32(bb) >> 12) - x) <= 16 and (i32(bb, 4) >> 12) == y,
              f"resident {rid}: billboard belongs to a different world position")
        check(u32(e, 12) & 3 == direction, f"resident {rid}: stale facing")
        pix = u32(e, 4) - sections["POOL"][0]
        check(pix == e[31] * BODY_BYTES and 0 <= pix <= len(data["POOL"]) - BODY_BYTES,
              f"resident {rid}: invalid pixel block")
        pixels = data["POOL"][pix:pix + BODY_BYTES]
        check(any(pixels), f"resident {rid}: transparent body")
        uid = u32(e, 8)
        check(uid != 0, f"resident {rid}: no content identity")
        digest = hashlib.sha256(pixels).hexdigest()
        identity = (rid, u32(e, 12), digest)
        check(uid not in identities or identities[uid] == identity, f"resident {rid}: UID reused for changed pixels")
        identities[uid] = identity
        found.add(rid)
        must_draw = rid == PLAYER or safely_in_view(bb, data["CAMR"])
        uploaded, emitted = False, False
        k2 = (BODY_W << 13) | (BODY_H << 21) | ((bb[18] & 1) << 12)
        for j in range(512):
            t = texels[j * 16:(j + 1) * 16]
            if t[13] != 1 or u32(t) != uid or u32(t, 4) != k2:
                continue
            check(t[12] < 6, "invalid image-cache page")
            page = pages[t[12] * 180:(t[12] + 1) * 180]
            if u32(t, 8) != u32(page, 16):
                continue
            vx, u, v = u16(page), t[14], t[15]
            actual = b"".join(vram[((256 + v + row) * 1024 + vx) * 2 + u:
                                    ((256 + v + row) * 1024 + vx) * 2 + u + BODY_W]
                              for row in range(BODY_H))
            expected = b"".join(pixels[row * BODY_W:(row + 1) * BODY_W][::-1]
                                for row in range(BODY_H)) if bb[18] & 1 else pixels
            check(actual == expected, f"resident {rid}: uploaded VRAM pixels differ from body UID")
            uploaded = True
            tpage = 0x80 | 0x10 | (vx // 64)
            emitted = any(q == {"u": u, "v": v, "tpage": tpage, "w": BODY_W, "h": BODY_H} for q in quads)
            break
        check(not must_draw or uploaded, f"resident {rid}: on-screen body has no current VRAM texture")
        check(not must_draw or emitted, f"resident {rid}: on-screen body has no textured primitive")
        bodies.append({"resident": rid, "dir": direction, "pose": (u32(e, 12) >> 2) & 3,
                       "uid": uid, "sha256": digest, "inside_view": must_draw,
                       "vram_matches": uploaded, "primitive": emitted})
    check(found == set(wanted), f"visible residents missing from body batch: {sorted(set(wanted) - found)}")
    check(u16(data["R3ST"], 10) >= sum(b["inside_view"] for b in bodies), "3D sprite counter missed an on-screen resident")
    return {"frame": frame, "billboards": count, "primitive_bytes": u32(data["PERF"], 16),
            "primitives": u32(data["PERF"], 20), "r3_sprites": u16(data["R3ST"], 10), "bodies": bodies}


def route():
    lines = ["seed 0x5EED1234", "scene STORY 0", "wait 30", "expect-scene CUTSCENE",
             "press START", "wait 50", "press A", "wait 60", "press A", "wait 30",
             "press A", "wait 40", "press A", "wait 30", "expect-scene STORY", "wait 20", "shot plaza_start"]
    samples = []
    for mode in ("walk", "run"):
        if mode == "run":
            lines.append("down B")
        for name, direction in DIRECTIONS:
            lines.append("down " + name)
            for tick in range(1, 13):
                label = f"{mode}_{name.lower()}_{tick:02}"
                lines += ["wait 1", "observe " + label]
                samples.append((label, direction))
            lines += ["up " + name, "expect-scene STORY", f"shot {mode}_{name.lower()}"]
        if mode == "run":
            lines.append("up B")
    lines += ["wait 4", "expect-scene STORY", "shot plaza_end"]
    return "\n".join(lines) + "\n", samples


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--build", type=Path)
    p.add_argument("--out", type=Path)
    p.add_argument("--emu", default="/opt/ps1emu/pcsx-redux")
    p.add_argument("--bios", default="/opt/ps1emu/openbios.bin")
    p.add_argument("--self-test", action="store_true")
    p.add_argument("--keep-captures", action="store_true", help="retain raw RAM/VRAM captures after success")
    a = p.parse_args()
    if a.self_test:
        from test_body_continuity_checker import self_test
        self_test()
        return
    if a.build is None or a.out is None:
        p.error("--build and --out are required")
    build, out = a.build.resolve(), a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    check(not any(out.iterdir()), "--out must be empty")
    layout = symbols(build / "doomogachi.map")
    script, samples = route()
    (out / "route.txt").write_text(script)
    (out / "frames").mkdir()
    (out / "frames" / "pcsx.json").write_text("{}\n")
    (out / "layout.json").write_text(json.dumps(layout, indent=2) + "\n")
    (out / "layout.lua").write_text("return {\n" + "".join(
        f"  {name} = {{addr = 0x{value['addr']:08x}, size = {value['size']}}},\n"
        for name, value in layout.items()) + "}\n")
    env = dict(os.environ, PS1_BODY_LAYOUT=str(out / "layout.lua"),
               SDL_AUDIODRIVER="dummy", LIBGL_ALWAYS_SOFTWARE="1")
    # Keep the canonical disc in the drive: scene overlays come from OVL.BIN.
    # Side-loading skips only the unrelated intro FMV, as other original-game
    # harness targets do; it executes the very EXE whose disc CI just built.
    subprocess.run([sys.executable, str(HERE / "run.py"), "--exe", str(build / "doomogachi.exe"),
                    "--cue", str(build / "doomogachi.cue"), "--map", str(build / "doomogachi.map"),
                    "--script", str(out / "route.txt"), "--out", str(out / "frames"),
                    "--observer", str(HERE / "body_continuity.lua"),
                    "--emu", a.emu, "--bios", a.bios, "--timeout", "480"], env=env, check=True)
    identities, results = {}, []
    for label, direction in samples:
        try:
            sections, vram = read_capture(out / "frames" / (label + ".bct"))
            result = inspect(sections, vram, direction, identities)
        except (ValueError, OSError, struct.error) as error:
            raise ValueError(f"{label}: {error}") from error
        result["sample"] = label
        results.append(result)
    check(all(b["frame"] == a["frame"] + 1 for a, b in zip(results, results[1:])),
          "not every consecutive walking tick was observed")
    player_hashes = {b["sha256"] for r in results for b in r["bodies"] if b["resident"] == PLAYER}
    check(len(player_hashes) >= 4, "player body pixels did not change through all four directions")
    summary = {"samples": len(results), "directions": 4, "modes": ["walk", "run"],
               "unique_body_uids": len(identities), "frames": results,
               "coverage": "Chapter 1 original PS1 disc, 96 consecutive movement ticks; no exhaustive scene or hardware claim"}
    (out / "body-continuity.json").write_text(json.dumps(summary, indent=2) + "\n")
    if not a.keep_captures:
        for label, _ in samples:
            for suffix in (".bct", ".bvr"):
                (out / "frames" / (label + suffix)).unlink()
    print(f"PS1 body continuity: {len(results)} consecutive movement frames, 4 directions walking/running, "
          f"{len(identities)} whole immutable body UIDs, current VRAM texels and on-screen textured primitives")


if __name__ == "__main__":
    main()
