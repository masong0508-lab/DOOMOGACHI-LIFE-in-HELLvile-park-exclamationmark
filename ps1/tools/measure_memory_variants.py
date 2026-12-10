#!/usr/bin/env python3
"""Measure PS1 overlay placement variants with the same compiled game objects."""
import hashlib
import json
import re
import shutil
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[2]
evidence = root / 'memory-evidence'
evidence.mkdir(exist_ok=True)
planner = root / 'ps1/tools/ovl_plan.py'
base = planner.read_text()
shared = 'SHARED = r"fishcook$|catalog$|ui$|song_player$|fp_common$|audio$"'
group = '|playas_scene$"),'
assert base.count(shared) == base.count(group) == 1
variants = {
    'baseline': base,
    'song_ext': base.replace(shared, shared[:-1] + '|song_ext$"'),
    'song_and_ext': base.replace(shared, shared[:-1] + '|song_ext$|song$"'),
    'family_group': base.replace(group, '|playas_scene$|family$|shared_home$"),'),
}
sha = lambda data: hashlib.sha256(data).hexdigest()
source = subprocess.check_output(['git', 'show', '-s', '--format=%H %T'], cwd=root, text=True).strip()
(evidence / 'source.txt').write_text(source + '\n')
summary = {'source': source, 'scope': 'Same full game, toolchain, intro and build flags; only overlay planner placement varies.', 'variants': {}}
with (evidence / 'configure.log').open('w') as log:
    subprocess.run(['cmake', '--preset', 'ps1', '-DDOOMO_INTRO_REQUIRED=ON'], cwd=root/'ps1', stdout=log, stderr=subprocess.STDOUT, check=True)
try:
    for name, content in variants.items():
        target = evidence/name
        target.mkdir(exist_ok=True)
        planner.write_text(content)
        (target/'ovl_plan.py').write_text(content)
        with (target/'build.log').open('w') as log:
            built = subprocess.run(['cmake', '--build', '--preset', 'ps1'], cwd=root/'ps1', stdout=log, stderr=subprocess.STDOUT)
        log_text = (target/'build.log').read_text()
        margins = re.findall(r'elf2exe: (-?\d+) B left below the stack top', log_text)
        item = {'build_exit': built.returncode, 'planner_sha256': sha(content.encode()), 'headroom_bytes': int(margins[-1]) if margins else None}
        item['existing_72k_gate_passed'] = built.returncode == 0 and item['headroom_bytes'] is not None and item['headroom_bytes'] >= 73728
        if built.returncode == 0:
            for filename in ('doomogachi.elf', 'doomogachi.ldmap', 'ovl.ld', 'ovl_table.c'):
                path = root/'ps1/build'/filename
                if path.exists(): shutil.copy2(path, target/filename)
            with (target/'ledger.md').open('w') as log:
                subprocess.run(['python3', 'tools/ram_ledger.py', 'build/doomogachi.ldmap', '--ld', 'build/ovl.ld', '--readelf', 'mipsel-linux-gnu-readelf', '--elf', 'build/doomogachi.elf', '--objs', '40', '--syms', '40', '--gate', '73728', '--md'], cwd=root/'ps1', stdout=log, stderr=subprocess.STDOUT, check=True)
        summary['variants'][name] = item
        (evidence/'comparison.json').write_text(json.dumps(summary, indent=2)+'\n')
finally:
    planner.write_text(base)
baseline = summary['variants']['baseline']
assert baseline['existing_72k_gate_passed'], baseline
for item in summary['variants'].values():
    if item['headroom_bytes'] is not None:
        item['recovered_bytes'] = item['headroom_bytes'] - baseline['headroom_bytes']
(evidence/'comparison.json').write_text(json.dumps(summary, indent=2)+'\n')
print(json.dumps(summary, indent=2))
