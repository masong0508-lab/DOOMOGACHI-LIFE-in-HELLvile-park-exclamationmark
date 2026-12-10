#!/usr/bin/env python3
"""Run/read the diagnostic windows; ordinary FPS results remain separate."""
import argparse
import json
import os
import pathlib
import subprocess

WINDOWS = ['choir_cold', 'choir_steady', 'scratch_reclaim', 'choir_after_concert']


def run(args, label, memo, rom, nm):
    folder = args.output / label
    folder.mkdir(parents=True, exist_ok=True)
    log = folder / 'audit.log'
    env = dict(os.environ, STUDIO_AUDIT_MEMO_BYTES=str(memo))
    with log.open('w') as stream:
        result = subprocess.run([str(args.harness), str(rom), '--nm', str(nm),
                                 '--sync-keys', '--script', str(args.script), '--shots', str(folder),
                                 '--fail-on-stub'], env=env, stdout=stream, stderr=subprocess.STDOUT,
                                timeout=180)
    rows = [json.loads(line[len('BAKE_AUDIT '):]) for line in log.read_text().splitlines()
            if line.startswith('BAKE_AUDIT ')]
    if result.returncode or [r['window'] for r in rows] != WINDOWS:
        raise RuntimeError(f'{label}: incomplete or failed diagnostic; inspect {log}')
    for r in rows:
        if r['errors'] or not r['calls'] or r['calls'] != r['returns'] or not r['images_checked']:
            raise RuntimeError(f'{label}: missing complete call/bounds observations: {r}')
        if r['memo_bytes'] != memo or r['max_top'] > r['pool_bytes'] or r['max_entries'] > 40:
            raise RuntimeError(f'{label}: allocation or variant mismatch: {r}')
    if rows[2]['studio_claims'] < 1:
        raise RuntimeError(f'{label}: scratch-reclaim window did not observe Studio acquire scratch')
    return rows


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--harness', type=pathlib.Path, required=True)
    parser.add_argument('--before-rom', type=pathlib.Path, required=True)
    parser.add_argument('--before-nm', type=pathlib.Path, required=True)
    parser.add_argument('--after-rom', type=pathlib.Path, required=True)
    parser.add_argument('--after-nm', type=pathlib.Path, required=True)
    parser.add_argument('--output', type=pathlib.Path, required=True)
    parser.add_argument('--script', type=pathlib.Path, default=pathlib.Path(__file__).with_name('choir-audit.txt'))
    args = parser.parse_args()
    args.harness, args.output, args.script = args.harness.resolve(), args.output.resolve(), args.script.resolve()
    before = run(args, 'before', 0, args.before_rom, args.before_nm)
    after = run(args, 'after', 48, args.after_rom, args.after_nm)
    differences = []
    for a, b in zip(before, after):
        if a['claim_bytes'] != b['claim_bytes'] or a['pool_bytes'] - b['pool_bytes'] != 48:
            raise RuntimeError('Scratch trade does not preserve the total claim exactly')
        differences.append({'window': a['window'],
                            'extra_fallbacks': b['fallbacks'] - a['fallbacks'],
                            'extra_pool_resets': b['pool_resets'] - a['pool_resets'],
                            'before_high_water': a['max_top'], 'after_high_water': b['max_top'],
                            'after_unused_at_high_water': b['pool_bytes'] - b['max_top']})
    result = {'status': 'bounds_and_observations_passed', 'before': before, 'after': after,
              'differences': differences,
              'timing_note': 'Host instruction tracing is diagnostic only. Use the separate uninstrumented paired FPS result.',
              'review_required': any(r['extra_fallbacks'] > 0 or r['extra_pool_resets'] > 0 for r in differences)}
    (args.output / 'comparison.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
