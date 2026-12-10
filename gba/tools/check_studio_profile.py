#!/usr/bin/env python3
"""Gate the measured Studio route while retaining cold-entry timings."""
import argparse
from pathlib import Path
from speedtable import incomplete, parse, table

STEADY = (
    'studio expert steady',
    'studio expert edited steady',
    'studio choir capacity steady',
    'studio choir after concert',
)
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('log')
args=ap.parse_args()
route=Path(__file__).resolve().parents[1]/'harness/scripts/studio_expert_profile.txt'
lines=route.read_text().splitlines()
timed={line[4:] for line in lines if line.startswith('fps ') and line!='fps start'}
hashed={line.split(' ',2)[2]:int(line.split(' ',2)[1]) for line in lines if line.startswith('vhash-seq ')}
assert len(timed)==8 and len(hashed)==6 and sum(hashed.values())==122, 'Studio route coverage changed'
scenes, errors=parse(args.log)
assert not errors, errors
by={s.label:s for s in scenes}
assert {s.label for s in scenes if s.fps is not None}==timed, 'Missing or extra timing windows'
assert {s.label:s.want for s in scenes if s.seq is not None}==hashed, 'Missing or extra image windows'
for name in hashed:
    assert incomplete(by[name]) is None, (name,incomplete(by[name]))
for name in STEADY:
    s=by[name]
    assert s.logic>=29 and s.fps>=29, (name,'steady Studio window below 29',s.logic,s.fps)
print(table(scenes))
print('Studio: all 8 windows observed; all 122 image frames complete; all 4 steady windows meet 29 drawn FPS and 29 logic TPS.')
