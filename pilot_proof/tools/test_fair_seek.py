#!/usr/bin/env python3
"""Verify standalone fair-scene frames match continuous native RGB renders.
Usage: python3 tools/test_fair_seek.py /path/to/build (requires Pillow).
"""
import pathlib, subprocess, sys, tempfile, re
from PIL import Image

build = pathlib.Path(sys.argv[1]).resolve()
size = 240 * 160 * 3
checked = 0
with tempfile.TemporaryDirectory() as tmp:
    for name in (sys.argv[2:] or ['sc18', 'sc19', 'sc20', 'sc21', 'sc22', 'sc24', 'sc25', 'sc26', 'sc27', 'sc28', 'sc29', 'sc30', 'sc31', 'sc32', 'sc33']):
        exe = str(build / name)
        listing = subprocess.check_output([exe, '--list'], text=True)
        shots = re.findall(r'^(\w+)\s+start\s+[\d.]+s\s+[\d.]+s\s+(\d+) frames$', listing, re.M)
        assert shots, listing
        wanted, offset = {}, 0
        for shot, count in shots:
            n = int(count)
            for frame in sorted({0, 1, n//4, n//2, n-1}):
                wanted[offset + frame] = (shot, frame)
            offset += n
        p = subprocess.Popen([exe, '--raw'], stdout=subprocess.PIPE)
        frames = {}
        for i in range(offset):
            data = p.stdout.read(size)
            assert len(data) == size, (name, i, len(data))
            if i in wanted:
                frames[i] = data
        assert not p.stdout.read(1) and p.wait() == 0, name
        for i in reversed(sorted(wanted)):
            shot, frame = wanted[i]
            target = pathlib.Path(tmp) / 'test.png'
            subprocess.run([exe, '--png', shot, str(frame), str(target)], check=True, stdout=subprocess.DEVNULL)
            with Image.open(target) as img:
                data = img.convert('RGB').resize((240, 160), Image.Resampling.NEAREST).tobytes()
            assert frames[i] == data, (name, shot, frame, 'seek mismatch')
            checked += 1
print(f'{checked} standalone-vs-continuous fair scene frames match exactly')
