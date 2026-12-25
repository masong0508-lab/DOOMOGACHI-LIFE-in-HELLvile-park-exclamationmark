#!/usr/bin/env python3
"""flicker_check.py - find sprite flicker in a recorded frame sequence (every port).

Reads a frame sequence and reports two kinds of flicker:

  blink   a block of the picture holds the same content for HOLD frames, changes for one
          or two frames, then shows exactly the old content again for HOLD frames. This is
          a sprite (or a piece of scenery) that vanished for one or two frames and came back:
          the mark of a sprite cap, a dropped draw, a cache miss or an unstable sort.
  toggle  a block alternates between two contents every frame for TOGGLE frames in a row
          (A B A B A B ...): the mark of sprite multiplexing or of two sprites whose draw
          order flips each frame.

Inputs (all frames in order):
  --rgb FILE --size WxH    raw RGB24 frames back to back (gba harness --record-rgb,
                           core runner --record-rgb, dc/ps2 host dumps)
  --dir DIR                a folder of .png / .ppm frames, sorted by name

A picture repeated over several refreshes counts as round(repeats / REFRESH) drawn frames
(--refresh 2 for a 30 fps game recorded at every 60 Hz refresh, 1 for one picture a tick),
so HOLD and the blink length count drawn frames. The camera may scroll: each frame's whole-
picture shift against the previous one is found (within +/-SHIFT pixels) and blocks are
tracked in world position. A picture that differs from the last one by more than CUT of
its blocks after the best shift is a cut (scene change, fade): history restarts there.

Options:
  --crop X,Y,W,H           only look inside this rectangle (leave out the HUD)
  --allow X,Y,W,H          ignore blocks inside this rectangle (may repeat): known effects
  --block N                block size in pixels (default 8)
  --hold N                 frames of steady content before and after a blink (default 4)
  --min-pixels N           changed pixels a block needs to count (default 12)
  --toggle N               alternating frames that make a toggle (default 6)
  --max-events N           fail when more than N blinks and toggles (default 0)
  --fail-jitter            one-pixel jitters (a bob's one-frame peak) fail too; else reported
  --report FILE            write every event as a line of text
  --skip N                 leave out the first N refreshes (boot, title, loading)
  --dump DIR               write before / during / after pictures of the first events
Exit status 0 when clean, 1 on flicker, 2 on bad input. Needs numpy.
"""
import argparse
import glob
import os
import struct
import sys
import zlib

import numpy as np


def read_png(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(path + ': not a PNG')
    pos, idat, w = 8, [], 0
    while pos < len(data):
        n, kind = struct.unpack('>I4s', data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if kind == b'IHDR':
            w, h, depth, ctype = struct.unpack('>IIBB', body[:10])
            if depth != 8 or ctype not in (2, 6):
                raise ValueError(path + ': only 8-bit RGB/RGBA PNGs')
            bpp = 3 if ctype == 2 else 4
        elif kind == b'IDAT':
            idat.append(body)
        pos += 12 + n
    raw = zlib.decompress(b''.join(idat))
    stride = w * bpp
    out = np.zeros((h, stride), np.uint8)
    prev = np.zeros(stride, np.int32)
    for y in range(h):
        ft = raw[y * (stride + 1)]
        line = np.frombuffer(raw, np.uint8, stride, y * (stride + 1) + 1).astype(np.int32)
        if ft == 1:
            line = line.copy()
            for x in range(bpp, stride):
                line[x] = (line[x] + line[x - bpp]) & 255
        elif ft == 2:
            line = (line + prev) & 255
        elif ft == 3:
            line = line.copy()
            for x in range(stride):
                a = line[x - bpp] if x >= bpp else 0
                line[x] = (line[x] + ((a + prev[x]) >> 1)) & 255
        elif ft == 4:
            line = line.copy()
            for x in range(stride):
                a = line[x - bpp] if x >= bpp else 0
                c = prev[x - bpp] if x >= bpp else 0
                b = prev[x]
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                line[x] = (line[x] + pr) & 255
        out[y] = line
        prev = line
    return out.reshape(h, w, bpp)[:, :, :3]


def read_ppm(path):
    with open(path, 'rb') as f:
        data = f.read()
    parts, pos = [], 0
    while len(parts) < 4:
        while data[pos:pos + 1].isspace():
            pos += 1
        if data[pos:pos + 1] == b'#':
            pos = data.index(b'\n', pos) + 1
            continue
        end = pos
        while not data[end:end + 1].isspace():
            end += 1
        parts.append(data[pos:end])
        pos = end
    pos += 1
    w, h = int(parts[1]), int(parts[2])
    return np.frombuffer(data, np.uint8, w * h * 3, pos).reshape(h, w, 3)


def frames_from(args):
    if args.rgb:
        w, h = (int(v) for v in args.size.lower().split('x'))
        size = w * h * 3
        with open(args.rgb, 'rb') as f:
            while True:
                b = f.read(size)
                if len(b) < size:
                    return
                yield np.frombuffer(b, np.uint8).reshape(h, w, 3)
    else:
        names = sorted(glob.glob(os.path.join(args.dir, '*.png')) +
                       glob.glob(os.path.join(args.dir, '*.ppm')))
        for n in names:
            yield read_png(n) if n.endswith('.png') else read_ppm(n)


WEIGHTS = (np.random.RandomState(12345).randint(1, 2**62, 256, dtype=np.int64) * 2 + 1).astype(np.uint64)


def write_png(path, rgb):
    h, w, _ = rgb.shape
    raw = b''.join(b'\x00' + rgb[y].tobytes() for y in range(h))
    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


def is_shift(a, ax, ay, b, bx, by, size):
    """True when the changes in picture b's size x size block at (bx, by) against picture a's
    block at (ax, ay) are mostly the content of a moved by one or two pixels: a sprite that moved a pixel
    and back (a bob that touches its peak for one frame, a rounding flip), not one that vanished."""
    h, w = a.shape
    m = 2
    if not (0 <= bx and bx + size <= b.shape[1] and 0 <= by and by + size <= b.shape[0]):
        return False
    got = b[by:by + size, bx:bx + size]
    old = a[ay:ay + size, ax:ax + size]
    changed = got != old
    n = int(np.count_nonzero(changed))
    if n == 0:
        return True
    # A block at the sprite's edge holds little of it, and the ground it uncovers matches nothing:
    # with 40 to 60% matched, the 16-pixel window around the block decides, by the same move and the
    # same 60%. A sprite that vanished matches neither (it is its own pixels that are missing).
    p = size // 2
    wide = (0 <= bx - p and bx + size + p <= b.shape[1] and 0 <= by - p and by + size + p <= b.shape[0] and
            m <= ax - p and ax + size + p + m <= w and m <= ay - p and ay + size + p + m <= h)
    for dy in range(-m, m + 1):
        for dx in range(-m, m + 1):
            if (dx or dy) and 0 <= ax + dx and ax + dx + size <= w and 0 <= ay + dy and ay + dy + size <= h:
                moved = a[ay + dy:ay + dy + size, ax + dx:ax + dx + size]
                hit = int(np.count_nonzero((moved == got) & changed))
                if hit * 10 >= n * 6:
                    return True
                if wide and hit * 10 >= n * 4:
                    got2 = b[by - p:by + size + p, bx - p:bx + size + p]
                    chg2 = got2 != a[ay - p:ay + size + p, ax - p:ax + size + p]
                    mov2 = a[ay + dy - p:ay + dy + size + p, ax + dx - p:ax + dx + size + p]
                    if int(np.count_nonzero((mov2 == got2) & chg2)) * 10 >= int(np.count_nonzero(chg2)) * 6:
                        return True
    return False


def unpack(cur):
    return np.stack([(cur >> 16) & 255, (cur >> 8) & 255, cur & 255], axis=2).astype(np.uint8)


def pack(frame):
    f = frame.astype(np.uint32)
    return (f[:, :, 0] << 16) | (f[:, :, 1] << 8) | f[:, :, 2]


def best_shift(prev, cur, limit):
    """The (dx, dy) that best maps prev onto cur (cur[y][x] = prev[y+dy][x+dx]) and the
    share of pixels still different; checks only a centre window for speed."""
    h, w = cur.shape
    m = limit
    if h <= 4 * m or w <= 4 * m:
        return 0, 0, float(np.mean(prev != cur))
    core = cur[2 * m:h - 2 * m:2, 2 * m:w - 2 * m:2]
    still = float(np.mean(prev[2 * m:h - 2 * m:2, 2 * m:w - 2 * m:2] != core))
    if still <= 0.05:
        return 0, 0, still          # a still camera: only sprites moved (do not follow one)
    best = (0, 0, 2.0)
    for dy in range(-m, m + 1):
        for dx in range(-m, m + 1):
            win = prev[2 * m + dy:h - 2 * m + dy:2, 2 * m + dx:w - 2 * m + dx:2]
            d = float(np.mean(win != core))
            if d < best[2] or (d == best[2] and abs(dx) + abs(dy) < abs(best[0]) + abs(best[1])):
                best = (dx, dy, d)
    return best


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--rgb')
    ap.add_argument('--size')
    ap.add_argument('--dir')
    ap.add_argument('--crop')
    ap.add_argument('--allow', action='append', default=[])
    ap.add_argument('--block', type=int, default=8)
    ap.add_argument('--hold', type=int, default=4)
    ap.add_argument('--min-pixels', type=int, default=12)
    ap.add_argument('--toggle', type=int, default=6)
    ap.add_argument('--shift', type=int, default=6)
    ap.add_argument('--refresh', type=int, default=1)
    ap.add_argument('--cut', type=float, default=0.45)
    ap.add_argument('--max-events', type=int, default=0)
    ap.add_argument('--report')
    ap.add_argument('--fail-jitter', action='store_true', help='one-pixel jitters fail too')
    ap.add_argument('--skip', type=int, default=0, help='leave out the first N refreshes (boot, title)')
    ap.add_argument('--dump', help='write before / during / after pictures of the first events here')
    ap.add_argument('--label', default='')
    args = ap.parse_args()
    if bool(args.rgb) == bool(args.dir) or (args.rgb and not args.size):
        ap.error('give --rgb FILE --size WxH, or --dir DIR')
    allows = [tuple(int(v) for v in a.split(',')) for a in args.allow]
    crop = tuple(int(v) for v in args.crop.split(',')) if args.crop else None
    B = args.block
    hold, tog, R = args.hold, args.toggle, max(1, args.refresh)
    events = []
    # Per world block: [last drawn frame seen, runs], runs = [[hash, length, tile, first frame], ...]
    # (run-length history; lengths count drawn frames).
    hist = {}
    state = {'ox': 0, 'oy': 0, 'drawn': 0, 'cuts': 0, 'prev': None, 'dumped': 0}
    recent = []

    def check(runs, ax, ay):
        n = len(runs)
        last = runs[-1]
        # blink: (A >= hold) (X) [(Y)] (A reaching hold now), the middle 1 or 2 frames long
        if last[1] == hold:
            for m in (1, 2):
                if n < m + 2:
                    break
                first = runs[n - m - 2]
                mid = runs[n - m - 1:n - 1]
                if first[0] != last[0] or first[1] < hold or any(r[0] == last[0] for r in mid):
                    continue
                if sum(r[1] for r in mid) > 2:
                    continue
                changed = max(int(np.count_nonzero(r[2] != last[2])) for r in mid)
                if changed >= args.min_pixels:
                    events.append(('blink', mid[0][3], ax, ay, sum(r[1] for r in mid), changed))
                break
        # toggle: TOG one-frame runs alternating A B A B ... (reported when it reaches TOG)
        if tog and n >= tog and last[1] == 1:
            seq = runs[n - tog:]
            a, b = seq[0][0], seq[1][0]
            if a != b and all(r[1] == 1 and r[0] == (a if q % 2 == 0 else b) for q, r in enumerate(seq)):
                longer = n > tog and runs[n - tog - 1][1] == 1 and runs[n - tog - 1][0] == b
                changed = int(np.count_nonzero(seq[0][2] != seq[1][2]))
                if not longer and changed >= args.min_pixels:
                    events.append(('toggle', seq[0][3], ax, ay, tog, changed))

    def take(cur, reps):
        prev = state['prev']
        if prev is not None:
            dx, dy, diff = best_shift(prev, cur, args.shift)
            if diff > args.cut:
                hist.clear()
                state['cuts'] += 1
            else:
                state['ox'] += dx
                state['oy'] += dy
        state['prev'] = cur
        ox, oy, drawn = state['ox'], state['oy'], state['drawn']
        recent.append((drawn, cur, ox, oy))
        if len(recent) > 2 * hold + 8:
            del recent[0]
        before_events = len(events)
        h, w = cur.shape
        x0, y0 = (-ox) % B, (-oy) % B
        nx, ny = (w - x0) // B, (h - y0) // B
        state['drawn'] = drawn + reps
        if nx <= 0 or ny <= 0:
            return
        tiles = cur[y0:y0 + ny * B, x0:x0 + nx * B].reshape(ny, B, nx, B).transpose(0, 2, 1, 3)
        tiles = tiles.reshape(ny, nx, B * B)
        hashes = (tiles.astype(np.uint64) * WEIGHTS[:B * B]).sum(axis=2, dtype=np.uint64)
        cx, cy = (crop[0], crop[1]) if crop else (0, 0)
        keep = 2 * tog + 6
        for j in range(ny):
            sy = y0 + j * B
            for i in range(nx):
                sx = x0 + i * B
                ax, ay = sx + cx, sy + cy
                if allows and any(ax >= a[0] and ay >= a[1] and ax + B <= a[0] + a[2] and
                                  ay + B <= a[1] + a[3] for a in allows):
                    continue
                key = (sx + ox, sy + oy)
                hv = int(hashes[j, i])
                hs = hist.get(key)
                if hs is None or hs[0] != drawn - 1:
                    hs = hist[key] = [drawn, []]
                hs[0] = drawn + reps - 1
                runs = hs[1]
                for _ in range(reps):
                    if runs and runs[-1][0] == hv:
                        runs[-1][1] += 1
                    else:
                        runs.append([hv, 1, tiles[j, i], drawn])
                        if len(runs) > keep:
                            del runs[0]
                    if runs[-1][1] > hold and len(runs) == 1:
                        break                       # a long steady run: nothing more to learn
                    check(runs, ax, ay)
                    if runs[-1][1] > hold + 1:
                        break
        # A block whose odd frame is the steady picture moved by one pixel is a jitter (a bob that
        # touches its peak for one frame, a rounding flip), not a sprite that vanished.
        for q in range(before_events, len(events)):
            ev = events[q]
            mid = None
            for d0, f, mox, moy in recent:
                if d0 <= ev[1]:
                    mid = (f, mox, moy)
            if mid is None:
                continue
            wx, wy = ev[2] - (crop[0] if crop else 0) + ox, ev[3] - (crop[1] if crop else 0) + oy
            if is_shift(cur, wx - ox, wy - oy, mid[0], wx - mid[1], wy - mid[2], B):
                events[q] = ('jitter',) + ev[1:]
        if args.dump and len(events) > before_events and state['dumped'] < 12:
            ev = events[before_events]
            pics = []
            for want in (ev[1] - 1, ev[1], drawn):
                pic = None
                for d0, f, _, _ in recent:
                    if d0 <= want:
                        pic = f
                pics.append(unpack(pic if pic is not None else cur).copy())
            bx, by = ev[2] - (crop[0] if crop else 0), ev[3] - (crop[1] if crop else 0)
            for pic in pics:
                pic[max(0, by - 1):by + B + 1, max(0, bx - 1)] = (255, 0, 255)
                pic[max(0, by - 1):by + B + 1, min(pic.shape[1] - 1, bx + B)] = (255, 0, 255)
                pic[max(0, by - 1), max(0, bx - 1):bx + B + 1] = (255, 0, 255)
                pic[min(pic.shape[0] - 1, by + B), max(0, bx - 1):bx + B + 1] = (255, 0, 255)
            strip = np.concatenate([np.repeat(np.repeat(p, 2, 0), 2, 1) for p in pics], axis=1)
            os.makedirs(args.dump, exist_ok=True)
            write_png(os.path.join(args.dump, '%02d_%s_f%d_%d_%d.png' % (state['dumped'], ev[0], ev[1], ev[2], ev[3])),
                      strip)
            state['dumped'] += 1

    raw = 0
    run_frame, run_count = None, 0
    for frame in frames_from(args):
        raw += 1
        if raw <= args.skip:
            continue
        cur = pack(frame)
        if crop:
            cur = cur[crop[1]:crop[1] + crop[3], crop[0]:crop[0] + crop[2]]
        if run_frame is not None and np.array_equal(run_frame, cur):
            run_count += 1
            continue
        if run_frame is not None:
            take(run_frame, max(1, (run_count + R // 2) // R))
        run_frame, run_count = cur, 1
    if run_frame is not None:
        take(run_frame, max(1, (run_count + R // 2) // R))
    seen_any = run_frame is not None
    drawn, cuts = state['drawn'], state['cuts']
    if not seen_any:
        print('flicker_check: no frames', file=sys.stderr)
        return 2
    label = (args.label + ': ') if args.label else ''
    lines = ['%s at drawn frame %d, block (%d,%d) on screen, %d frame(s), %d pixels' % e for e in events]
    jitters = sum(e[0] == 'jitter' for e in events)
    bad = len(events) - (0 if args.fail_jitter else jitters)
    if args.report:
        with open(args.report, 'w') as f:
            f.write('\n'.join(lines) + ('\n' if lines else ''))
    print('flicker_check: %s%d refreshes, %d drawn frames, %d cut(s), %d blink(s), %d toggle(s), '
          '%d small jitter(s)' %
          (label, raw, drawn, cuts, sum(e[0] == 'blink' for e in events),
           sum(e[0] == 'toggle' for e in events), jitters))
    for line in lines[:20]:
        print('  ' + line)
    if len(lines) > 20:
        print('  ... %d more' % (len(lines) - 20))
    return 1 if bad > args.max_events else 0


if __name__ == '__main__':
    sys.exit(main())
