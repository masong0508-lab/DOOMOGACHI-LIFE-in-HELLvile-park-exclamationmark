#!/usr/bin/env python3
"""Assemble the current EP101 proof, in scene order, at exact 30-fps boundaries.

Usage: python3 tools/assemble_episode.py BUILD TITLE_MP4 OUTPUT_DIR [--jobs 4]
BUILD contains pilot, title, sc14..sc56, end. TITLE_MP4 supplies the approved
provisional sung mix; all picture frames are freshly rendered from BUILD.
Pass - for TITLE_MP4 to review picture with the title's effects-only track.
All other audio comes from the corresponding renderer's scratch WAV. No take
libraries or voice models are required. This is a review cut, not a final dub.
"""
import argparse
import concurrent.futures as cf
import hashlib
import json
import re
import subprocess as sp
from pathlib import Path

FPS, W, H, SAMPLE_RATE = 30, 240, 160, 48000
FRAME_BYTES = W * H * 3
# In the finished script the breath leaves and the hug lands (SC52) before Bonejangles wakes up (SC51).
ORDER = [*range(14, 51), 52, 51, *range(53, 57)]
NAMES = ['pilot', 'title'] + [f'sc{i}' for i in ORDER] + ['end']
ACTS = {'pilot': 'Cold open', 'title': 'Main title', 'sc14': 'Act One',
        'sc28': 'Break One', 'sc30': 'Act Two', 'sc38': 'Break Two',
        'sc40': 'Act Three', 'sc47': 'Break Three', 'sc49': 'Act Four',
        'end': 'Morning'}


def run(args, **kw):
    return sp.run(args, check=True, **kw)


def probe(path):
    return json.loads(sp.check_output(['ffprobe', '-v', 'error', '-show_streams',
                                      '-show_format', '-of', 'json', str(path)]))


def listing(exe):
    s = sp.check_output([str(exe), '--list'], text=True)
    shots = [(m[0], int(m[1])) for m in re.findall(r'^(\w+)\s+start\s+[\d.]+s\s+[\d.]+s\s+(\d+) frames$', s, re.M)]
    if not shots or any(n <= 0 for _, n in shots):
        raise ValueError(f'Invalid renderer timeline: {exe}: {s}')
    return shots


def render_one(build, title_mix, work, scale, name):
    exe = build / name
    shots = listing(exe)
    n = sum(x[1] for x in shots)
    if name == 'title' and n != 2940:
        raise ValueError('Title must remain exactly 98 seconds')
    video, audio = work / f'{name}.mp4', work / f'{name}.pcm'
    wav = work / f'{name}.wav'
    # WAV render intentionally includes a 0.5 s tail; cut it at the actual
    # picture boundary, not the rounded printed duration or AAC padding.
    use_mix = name == 'title' and title_mix is not None
    if use_mix:
        source, audio_label = title_mix, 'supplied title mix'
    else:
        run([str(exe), '--wav', str(wav)], stdout=sp.DEVNULL)
        source = wav
        audio_label = 'title effects only' if name == 'title' else 'renderer scratch WAV'
    samples = n * (SAMPLE_RATE // FPS)
    run(['ffmpeg', '-nostdin', '-v', 'error', '-y', '-threads', '1', '-i', str(source),
         '-map', '0:a:0', '-af', f'aresample={SAMPLE_RATE},apad,atrim=end_sample={samples}',
         '-ac', '2', '-ar', str(SAMPLE_RATE), '-f', 's16le', str(audio)])
    if audio.stat().st_size != samples * 4:
        raise ValueError(f'Wrong PCM sample count: {name}')
    cmd = ['ffmpeg', '-nostdin', '-v', 'error', '-y', '-threads', '1', '-filter_threads', '1',
           '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', str(FPS), '-i', '-',
           '-an', '-vf', f'scale={W*scale}:{H*scale}:flags=neighbor', '-c:v', 'libx264',
           '-preset', 'veryfast', '-tune', 'animation', '-crf', '19', '-pix_fmt', 'yuv420p',
           '-threads', '1', '-video_track_timescale', '30000', str(video)]
    sha = hashlib.sha256()
    with sp.Popen([str(exe), '--raw'], stdout=sp.PIPE) as renderer, sp.Popen(cmd, stdin=sp.PIPE) as encoder:
        count = 0
        while True:
            data = renderer.stdout.read(FRAME_BYTES * 16)
            if not data:
                break
            count += len(data)
            sha.update(data)
            encoder.stdin.write(data)
        encoder.stdin.close()
        if renderer.wait() or encoder.wait():
            raise RuntimeError(f'Render failed: {name}')
    if count != n * FRAME_BYTES:
        raise ValueError(f'Wrong raw frame count: {name}: {count}')
    v = next(x for x in probe(video)['streams'] if x['codec_type'] == 'video')
    if int(v['nb_frames']) != n or v['r_frame_rate'] != '30/1':
        raise ValueError(f'Wrong encoded frame count or rate: {name}')
    print(f'{name}: {n} frames, {samples} stereo samples', flush=True)
    return {'name': name, 'frames': n, 'samples': samples, 'shots': shots,
            'rgb_sha256': sha.hexdigest(), 'audio_source': audio_label}


def verify_output(output, frames):
    streams = probe(output)['streams']
    video = next(x for x in streams if x['codec_type'] == 'video')
    audio = next(x for x in streams if x['codec_type'] == 'audio')
    if int(video['nb_frames']) != frames or video['r_frame_rate'] != '30/1' or video['time_base'] != '1/30000':
        raise ValueError('Episode video frame count, rate or timebase mismatch')
    if abs(float(video['duration']) - frames / FPS) > 1 / FPS:
        raise ValueError('Episode video duration mismatch')
    audio_delta = float(audio['duration']) - frames / FPS
    if int(audio['sample_rate']) != SAMPLE_RATE or int(audio['channels']) != 2 or abs(audio_delta) > 1 / FPS:
        raise ValueError('Episode audio format or duration mismatch')
    packets = sp.check_output(['ffprobe', '-v', 'error', '-select_streams', 'v:0',
                               '-show_entries', 'packet=pts', '-of', 'csv=p=0', str(output)], text=True)
    pts = sorted(int(line.strip().split(',')[0]) for line in packets.splitlines() if line.strip())
    # Decode order may differ because H.264 uses B frames. Presentation
    # timestamps must nevertheless occupy every point on the exact grid.
    if pts != list(range(0, frames * 1000, 1000)):
        raise ValueError('Non-consecutive or duplicated video timestamps')
    run(['ffmpeg', '-nostdin', '-v', 'error', '-xerror', '-threads', '3', '-i', str(output),
         '-map', '0:v:0', '-map', '0:a:0', '-f', 'null', '-'])
    sha = hashlib.sha256()
    with output.open('rb') as f:
        while data := f.read(1024 * 1024):
            sha.update(data)
    return {'width': video['width'], 'height': video['height'], 'video_packets': len(pts),
            'exact_30fps_pts': True, 'audio_duration_delta_seconds': audio_delta,
            'complete_decode_passed': True, 'file_sha256': sha.hexdigest(), 'bytes': output.stat().st_size}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('build', type=Path)
    p.add_argument('title_mix', type=Path, help='title audio/video file, or - for effects only')
    p.add_argument('out', type=Path)
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--scale', type=int, choices=(1, 2, 3, 4), default=2)
    a = p.parse_args()
    build, out = a.build.resolve(), a.out.resolve()
    title_mix = None if a.title_mix == Path('-') else a.title_mix.resolve()
    if title_mix is not None and not title_mix.is_file():
        p.error(f'title mix file does not exist: {title_mix}')
    work = out / 'segments'
    work.mkdir(parents=True, exist_ok=True)
    with cf.ThreadPoolExecutor(max_workers=max(1, a.jobs)) as pool:
        rows = list(pool.map(lambda name: render_one(build, title_mix, work, a.scale, name), NAMES))
    # Concatenate only homogeneous *video-only* segments; the single audio
    # track is encoded once from exact per-scene PCM lengths, so AAC priming
    # or packet padding cannot accumulate at 45 cuts.
    playlist = work / 'video.ffconcat'
    playlist.write_text('ffconcat version 1.0\n' + ''.join(f"file '{r['name']}.mp4'\n" for r in rows))
    pcm = work / 'episode.pcm'
    with pcm.open('wb') as dest:
        for row in rows:
            with (work / f"{row['name']}.pcm").open('rb') as inp:
                while data := inp.read(1024 * 1024):
                    dest.write(data)
    chapters, frame = [], 0
    for row in rows:
        row['start_frame'] = frame
        row['end_frame'] = frame + row['frames']
        if row['name'] in ACTS:
            chapters.append((frame, ACTS[row['name']]))
        if row['name'] == 'end':
            f = frame
            for shot, count in row['shots']:
                if shot in ('credits', 'button'):       # the shots before these two are the tag
                    chapters.append((f, 'End credits' if shot == 'credits' else 'Post-credits'))
                f += count
        frame += row['frames']
    if pcm.stat().st_size != frame * (SAMPLE_RATE // FPS) * 4:
        raise ValueError('Episode PCM length mismatch')
    metadata = work / 'chapters.ffmeta'
    with metadata.open('w') as f:
        f.write(';FFMETADATA1\ntitle=BOREagotchi TIME! in HELLVILE PARK... — Mingle Night (review cut)\n')
        for i, (start, name) in enumerate(chapters):
            end = chapters[i + 1][0] if i + 1 < len(chapters) else frame
            f.write(f'[CHAPTER]\nTIMEBASE=1/30\nSTART={start}\nEND={end}\ntitle={name}\n')
    output = out / 'BOREagotchi_EP101_Mingle_Night_review.mp4'
    run(['ffmpeg', '-nostdin', '-v', 'error', '-y', '-f', 'concat', '-safe', '0', '-i', str(playlist),
         '-f', 's16le', '-ar', str(SAMPLE_RATE), '-ac', '2', '-i', str(pcm), '-i', str(metadata),
         '-map', '0:v:0', '-map', '1:a:0', '-map_metadata', '2', '-map_chapters', '2',
         '-c:v', 'copy', '-c:a', 'aac', '-b:a', '160k', '-movflags', '+faststart', str(output)])
    verification = verify_output(output, frame)
    report = {'frames': frame, 'seconds': frame / FPS, 'samples': frame * (SAMPLE_RATE // FPS),
              'fps': FPS, 'chapters': chapters, 'scenes': rows, **verification,
              'audio_status': ('supplied title mix and renderer scratch audio' if title_mix else
                               'title effects only and renderer scratch audio; sung title mix unavailable')}
    (out / 'episode_render_report.json').write_text(json.dumps(report, indent=2) + '\n')
    print(f'Complete: {frame} frames, {frame/FPS:.3f}s, {output}', flush=True)


if __name__ == '__main__':
    main()
