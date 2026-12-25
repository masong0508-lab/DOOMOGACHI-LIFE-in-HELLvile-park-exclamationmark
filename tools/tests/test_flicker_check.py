#!/usr/bin/env python3
"""Seeded cases for tools/flicker_check.py: each must be found (or not) as stated.

Frames are 96x64 RGB24 with a textured ground, a scrolling camera and a few sprites.
"""
import os
import subprocess
import sys
import tempfile

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOL = os.path.join(ROOT, 'tools', 'flicker_check.py')
W, H = 96, 64
rng = np.random.RandomState(7)
WORLD = rng.randint(0, 255, (400, 400, 3)).astype(np.uint8)


FLAT = np.zeros_like(WORLD)
FLAT[:, :] = (40, 160, 60)          # plain grass


def frame(t, sprites, scroll=(0, 0), world=None):
    sx, sy = 40 + scroll[0] * t, 40 + scroll[1] * t
    f = (WORLD if world is None else world)[sy:sy + H, sx:sx + W].copy()
    for (wx, wy, col, show) in sprites:
        if not show(t):
            continue
        x, y = wx - sx, wy - sy
        y0, x0 = max(0, y), max(0, x)
        y1, x1 = max(0, y + 12), max(0, x + 10)
        shade = (np.arange(y0 - y, y1 - y) * 17 % 64)[:, None, None]     # rows of different shades
        f[y0:y1, x0:x1] = np.clip(np.array(col)[None, None, :] // 2 + shade, 0, 255)
    return f


def run(frames, *extra):
    with tempfile.NamedTemporaryFile(suffix='.rgb', delete=False) as tf:
        for f in frames:
            tf.write(f.tobytes())
            tf.write(f.tobytes())          # every frame shown twice (30 fps at 60 Hz)
        name = tf.name
    try:
        r = subprocess.run([sys.executable, '-I', TOOL, '--rgb', name, '--size', '%dx%d' % (W, H), '--refresh', '2'] + list(extra),
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)
    finally:
        os.unlink(name)
    return r.returncode, r.stdout


def case(name, want, frames, *extra):
    rc, out = run(frames, *extra)
    ok = rc == want
    print('%s %s (exit %d, wanted %d)' % ('ok  ' if ok else 'FAIL', name, rc, want))
    if not ok:
        print(out)
    return ok


def main():
    good = True
    always = lambda t: True
    walker = lambda t: True
    n = 30
    # A steady crowd, still camera: clean.
    good &= case('steady crowd', 0, [frame(t, [(60, 60, (255, 0, 0), always), (90, 50, (0, 255, 0), always)])
                                     for t in range(n)])
    # A sprite missing for one drawn frame: a blink.
    good &= case('one-frame drop', 1, [frame(t, [(60, 60, (255, 0, 0), lambda t: t != 12)]) for t in range(n)])
    # Missing for two drawn frames: a blink.
    good &= case('two-frame drop', 1, [frame(t, [(60, 60, (255, 0, 0), lambda t: t not in (12, 13))])
                                       for t in range(n)])
    # The same drop while the camera scrolls two pixels a frame.
    good &= case('drop while scrolling', 1, [frame(t, [(70, 60, (255, 0, 0), lambda t: t != 12)], (2, 1))
                                             for t in range(n)])
    # Scrolling with a steady sprite: clean.
    good &= case('steady while scrolling', 0, [frame(t, [(70, 60, (255, 0, 0), always)], (2, 1))
                                               for t in range(n)])
    # A sprite that leaves for good: not a blink.
    good &= case('sprite leaves', 0, [frame(t, [(60, 60, (255, 0, 0), lambda t: t < 12)]) for t in range(n)])
    # A walk cycle with five frames a pose: not a blink.
    good &= case('slow animation', 0, [frame(t, [(60, 60, (255, 0, 0) if (t // 5) & 1 else (0, 0, 255), always)])
                                       for t in range(n)])
    # A drop over plain grass is still a blink (not taken for a one-pixel jitter).
    good &= case('drop over grass', 1, [frame(t, [(60, 60, (255, 0, 0), lambda t: t != 12)], world=FLAT)
                                        for t in range(n)])
    # A marker that bobs up a pixel for one frame (a sine's peak): a jitter, reported, not failed.
    good &= case('one-frame bob peak', 0, [frame(t, [(60, 60 - (t == 12), (255, 0, 0), always)], world=FLAT)
                                           for t in range(n)])
    good &= case('bob peak with --fail-jitter', 1,
                 [frame(t, [(60, 60 - (t == 12), (255, 0, 0), always)], world=FLAT) for t in range(n)],
                 '--fail-jitter')
    # The same peak over a textured ground: the uncovered ground at the edges is no blink.
    for ox in range(8):
        good &= case('bob peak over texture %d' % ox, 0,
                     [frame(t, [(60 + ox, 60 + ox - (t == 12), (255, 0, 0), always)]) for t in range(n)])
    # A sprite that vanishes right beside a bobbing one, in the same frame, is still a blink.
    for ox in range(8):
        good &= case('drop beside a bob %d' % ox, 1,
                     [frame(t, [(60 + ox, 60 - (t == 12), (255, 0, 0), always),
                                (70 + ox, 60, (0, 0, 255), lambda t: t != 12)]) for t in range(n)])
    # Three frames away is not a blink (a short animation or a walker), only one or two.
    good &= case('three-frame gap', 0, [frame(t, [(60, 60, (255, 0, 0), lambda t: t not in (12, 13, 14))])
                                        for t in range(n)])
    # Two sprites trading places each frame (order flips): a toggle.
    good &= case('order toggles', 1, [frame(t, [(60, 60, (255, 0, 0), always),
                                                (64, 62, (0, 0, 255), lambda t: t & 1)]) for t in range(n)])
    # The same toggle inside an allowed rectangle: clean.
    good &= case('allowed toggle', 0, [frame(t, [(60, 60, (255, 0, 0), always),
                                                 (64, 62, (0, 0, 255), lambda t: t & 1)]) for t in range(n)],
                 '--allow', '0,0,96,64')
    # A walker crossing the view: clean.
    good &= case('walker', 0, [frame(t, [(45 + 2 * t, 60, (255, 0, 0), walker)]) for t in range(n)])
    print('test_flicker_check: %s' % ('all passed' if good else 'FAILED'))
    return 0 if good else 1


if __name__ == '__main__':
    sys.exit(main())
