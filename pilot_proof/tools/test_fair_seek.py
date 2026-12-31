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
    for name in (sys.argv[2:] or ['sc14', 'sc15', 'sc16', 'sc17', 'sc18', 'sc19', 'sc20', 'sc21', 'sc22', 'sc23', 'sc24', 'sc25', 'sc26', 'sc27', 'sc28', 'sc29', 'sc30', 'sc31', 'sc32', 'sc33', 'sc34', 'sc35', 'sc36', 'sc37', 'sc38', 'sc39', 'sc40', 'sc41', 'sc42', 'sc43', 'sc44', 'sc45', 'sc46', 'sc47', 'sc48', 'sc49', 'sc50', 'sc51', 'sc52', 'sc53', 'sc54', 'sc55', 'sc56', 'end']):
        exe = str(build / name)
        listing = subprocess.check_output([exe, '--list'], text=True)
        shots = re.findall(r'^(\w+)\s+start\s+[\d.]+s\s+[\d.]+s\s+(\d+) frames$', listing, re.M)
        assert shots, listing
        wanted, offset = {}, 0
        for shot, count in shots:
            n = int(count)
            frames_to_check = {0, 1, n//4, n//2, n-1}
            # The Act Two ritual scenes use a single timeline shot with
            # internal camera cuts. Exercise both sides of the cuts and
            # the physical interaction/audio cues rather than just quarters.
            cue_times = {
                'sc14': (1.7,1.93,3,5.5,5.93,6.63,6.9,8.5,8.8,12.8),
                'sc15': (0.47,2.4,2.67,3.2,3.53,4.03,4.37,4.67,5.1,5.33,5.83,6.57,7.07,7.5,8.47,9.73,12.03,12.23,12.53,13.8,14.07,15.8,17.87,17.93,18.4,18.6),
                'sc16': (0.5,1.2,2.2,2.7,3.23,4,5.15,5.85,7.25,7.75,8.1,8.8,9.75,10.55,11.45),
                'sc17': (1.43,2.83,3.62,4.83,5.5,5.83,6.43,7.6,8.0,8.33,9,9.5,10,11.03,11.3,12.2,13.75,14.05,14.4,15.2),
                'sc18': (0.3,1.4,2.67,2.9,3.5,5.1,6.84,7.1,7.4,8,8.2),
                'sc19': (0.45,0.85,1.35,1.42,1.5,1.55,2,3.03,3.87,7.2,8,8.45,8.56,8.67,8.95,9.06,9.17,9.6,10.3,11.4,13,13.95,14.3,14.4,14.5,14.7,14.95,15.35),
                'sc20': (0.95,1.1,1.3,1.42,1.9,2.15,2.9,6.5,6.68,6.86,7.06,7.16,7.26,7.52,7.62,7.72,7.88,9,9.15,9.7,9.85,9.9,9.97,12,12.1,12.35,12.6),
                'sc21': (1.5,3.97,5.15,6.15,7.1,7.95,8.62,9.7,10.7,14.2,14.75,16.65,17.9,19.75,21.3,24.85,25.75,27.62,27.95,28.15,29.95,31.63,34.8,36.95,38.4,38.87,41.65,45.3,46.2,47.27,47.9),
                'sc22': (0.4,0.6,3.75,4.42,4.8,5.25,5.6,5.85,6.5,7.25,7.72,8.12,8.72,9.2,11.35,13,13.9,14.2,14.4,14.75,15.45,16,17.2,17.9,19.3,20.17,22.6,22.72,23.5,23.7,24.2,24.7,25.1,25.75,26.6,26.85,27.7,28.5,28.93,29.07,29.15,30.95,32.45,32.6,33.03,33.3,33.95,34.95,35.2,36.4,36.8,37.6,39.4,40.2,41.4,43.1,43.35,43.6,45.8,46.55,47.6,48.2,48.5,48.75,49.2,50.0,50.8,51.4,52.2,52.9,53.17,54.1,54.3),
                'sc23': (0.27,0.6,0.92,1.24,1.5,2.3,2.55,2.7,2.95,3.17,3.36,4.55,5.05,5.9,6.12,6.43,6.65,7.85,8.14,8.4,8.72,9,9.5,9.62,9.98,10.35,11.8,13,13.4,15.4,17.38,17.5,17.93,18,18.68,19.62,20.6,21.6,21.75,22.03,22.17,23.25,24.2,24.4,25.22,25.52,25.72,26.03,26.3,26.8667,27.28,28.3667,29.42,29.95,30.9667,31.3,31.45),
                'sc24': (0.1,1.45,2.27,2.7,3,4.2,7.5,8,8.13,8.2667,8.37,9.1,9.48,9.92,10.35,10.8,11.22,11.85,12.75,13.3,14.4,14.9,15.05,15.95,16.9),
                'sc34': (3.3, 6.6, 8.2, 8.6, 11.2, 12.8, 14.8, 15.4, 15.9, 16.4, 17.2, 22.0, 26.6, 26.8),
                'sc35': (0.8, 3.6, 4.2, 5.2, 7, 8.4, 12, 15.257, 16, 20, 24, 26.3, 28, 28.3, 31, 32.3, 33.58, 34.5, 37.5),
                'sc36': (0.6, 4.4, 4.6, 5.4, 8.2, 10.4, 13.6, 16.6, 17, 20.2, 22.2, 25.2, 28.2, 30, 31.22, 31.9, 34.8),
                'sc37': (1.1, 1.5, 2.1, 2.52, 3.6, 7, 8.3, 9.5, 11, 11.433, 12, 13.6, 15.4, 18, 20.4, 21.55, 22.4, 22.6, 22.7, 22.97, 24.2, 25),
                'sc38': (0.13, 1.33, 2.67, 4.9),
                'sc39': (0.13, 1.33, 2.67, 3.10, 4.2, 4.9),
                'sc41': (0.4,1.35,2.6,3.6,4.1,4.6,6.2,6.47,6.74,7.3,8.4,9.4,10.6,14.6),
                'sc42': tuple(f/30 for f in (75,100,135,143,160,195,230,300,360,475,483,520,545,590,630,655,685,735,800,840,870,925,965,990,1150,1160)),
                'sc43': (1.2,1.6,3.2,3.8,6.6,9.2,9.6,9.95,11.6,13.4,17.6,18,19.2,19.5,22,24.4,25.6,26,30.6,32.6),
                'sc44': tuple(f/30 for f in (130,150,200,205,260,360,380,420,450,600,630,660,681,760,780,800,830,840)),
                'sc45': (3,4,5,5.45,6,6.22,6.72,9,9.4,9.6,12,14,14.6,15,15.47,16.64,17.1,18,20.35,21.2,24.5,27.6,31,31.75),
                'sc46': (0.5,2.6,7.4,9.6,10.6,11.6,12.4,15.6,16.4,24.3,24.5,25.4,26.4,29.9,33.35,33.5,34.4,35.05,40,40+8/30),
                'sc47': (0.13, 1.33, 2.67, 4.9),
                'sc48': (0.13, 1.33, 2.67, 4.9),
                'sc49': (.3, 3, 4.4, 6.5, 7, 9.2, 9.6, 10.1, 11.2, 12.1, 13.2, 15.1, 15.6, 16.6, 17.2, 19),
                'sc50': (2.6, 4, 5, 7, 9, 10.4, 11, 11.55, 12.1, 12.4, 12.6, 12.8, 13.8, 14.85, 15.6, 17.6, 18.5, 19.6, 20.6, 21, 21.5, 22.2, 24, 24.7, 29.9),
                'sc51': (.4,2,3,9,11.6,13,15,21,24,31,33,36,37.2),
                'sc52': (1.6,3.2,4.6,7.6,8.4,11,13.6,19.9),
                'sc53': (1.4,5.8,6,7.4,9.2,11,13.4,14.2,17,20,21.5),
                'sc54': (1.4,3.2,5.4,8,11.6,13.2,15,17,18.6,19.2,20.2,22.4,24,25.4,29,32),
                'sc55': (5.8,6,6+8/30,8),
                'sc40': (0.5, 1.4, 3, 3.5, 6, 7.6, 7.7333, 8.05, 12, 12.3, 16.4, 16.5333, 19.5, 20.9, 21.7, 23.4, 23.6, 25.8, 26.4, 27.0, 27.2, 28, 28.2, 30, 33, 36, 39),
            }
            for cue in cue_times.get(name, ()):          # seconds from the start of the scene
                center = round(cue * 30) - offset
                frames_to_check.update(f for f in (center-1, center, center+1) if 0 <= f < n)
            for frame in sorted(frames_to_check):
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
            if name == 'sc45' and frame in (450, 540, 735):
                # At the left edge of the signup sheet only Nana's hand can
                # cross the dark margin. It enters once and leaves completely.
                margin = [data[(y * 240 + 3) * 3:(y * 240 + 3) * 3 + 3] for y in range(160)]
                bands = sum(color != margin[0] and prev == margin[0] for prev, color in zip(margin, margin[1:]))
                assert bands == (1 if frame == 540 else 0), (name, frame, 'hand in margin', bands)
            assert frames[i] == data, (name, shot, frame, 'seek mismatch')
            checked += 1
print(f'{checked} standalone-vs-continuous fair scene frames match exactly')
