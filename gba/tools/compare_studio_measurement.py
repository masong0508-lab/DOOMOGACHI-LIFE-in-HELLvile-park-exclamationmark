#!/usr/bin/env python3
"""Compare complete Studio routes; ordinary timing and deterministic pixels are separate."""
import hashlib, importlib.util, io, json, sys
from pathlib import Path
from PIL import Image

repo=Path(__file__).resolve().parents[2]
root=repo.parent/'evidence'
spec=importlib.util.spec_from_file_location('speedtable',repo/'gba/tools/speedtable.py')
speed=importlib.util.module_from_spec(spec); spec.loader.exec_module(speed)
route=repo/'gba/harness/scripts/studio_expert_profile.txt'
expected_fps=[line[4:] for line in route.read_text().splitlines() if line.startswith('fps ') and line!='fps start']
expected_hash={line.split(' ',2)[2]:int(line.split(' ',2)[1]) for line in route.read_text().splitlines() if line.startswith('vhash-seq ')}
expected_shots=[line.split(' ',1)[1]+'.png' for line in route.read_text().splitlines() if line.startswith('shot ')]
assert len(expected_fps)>=8 and sum(expected_hash.values())>=122 and len(expected_shots)>=6
out={'route_sha256':hashlib.sha256(route.read_bytes()).hexdigest(),'ordinary':{},'deterministic':{},'complete_image_checks':{}}
data={}
for mode in ('ordinary','deterministic'):
    data[mode]={}
    for variant in ('baseline','candidate'):
        scenes,failures=speed.parse(root/f'{variant}-{mode}.log')
        assert not failures,(variant,mode,failures)
        by={s.label:s for s in scenes}
        assert {s.label for s in scenes if s.fps is not None}==set(expected_fps),(variant,mode,'missing/extra timing window')
        assert {s.label:s.want for s in scenes if s.seq is not None}==expected_hash,(variant,mode,'missing/extra image window')
        for label in expected_hash: assert speed.incomplete(by[label]) is None,(variant,mode,label,speed.incomplete(by[label]))
        data[mode][variant]=scenes
        out[mode][variant]={s.label:{'logic_tps':s.logic,'drawn_fps':s.fps,'work_avg_ms':s.avg,'work_max_ms':s.max,'hashed_frames':s.nframes} for s in scenes}
buf=io.StringIO()
assert speed.parity(data['deterministic']['candidate'],data['deterministic']['baseline'],buf),buf.getvalue()
(root/'deterministic-parity.txt').write_text(buf.getvalue())
out['deterministic_frames_identical']=sum(expected_hash.values())
for name in expected_shots:
    paths=[root/f'{v}-deterministic-shots'/name for v in ('baseline','candidate')]
    imgs=[Image.open(p).convert('RGBA') for p in paths]
    assert imgs[0].size==imgs[1].size==(240,160),(name,'dimensions')
    raw=[im.tobytes() for im in imgs]
    assert raw[0]==raw[1],(name,'whole-image pixels differ')
    out['complete_image_checks'][name]=hashlib.sha256(raw[0]).hexdigest()
(root/'comparison.json').write_text(json.dumps(out,indent=2)+'\n')
(root/'ordinary-timings.md').write_text(speed.table(data['ordinary']['candidate'],data['ordinary']['baseline'])+'\n')
print((root/'ordinary-timings.md').read_text())
print(buf.getvalue())
print('All expected complete screenshots match; no cropped or reduced-detail oracle.')
