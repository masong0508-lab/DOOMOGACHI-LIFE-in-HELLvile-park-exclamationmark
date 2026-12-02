"""Compact close-reading view of series lines. Usage: rd.py list | rd.py i j k ..."""
import sys
from load import *

names = list(ser.keys())


def cut(s, n):
    s = (s or '').replace('\n', ' ')
    return s if len(s) <= n else s[:n - 1] + '~'


def show(i):
    s = names[i]
    e = extby[s]
    v = ser[s]
    print(f"=== [{i}] {s[:48]} ({e['year']}) {'COMP' if v[1]['comp'] else ''} {v[1]['sfam']} | {','.join(e['tags'][1:5])}")
    for ep in e['eps']:
        r = v.get(ep['ep'])
        if r:
            print(f" E{ep['ep']}[{ep['conf']}] rel={r['relation_to_ep1'][:12]} av={r['avant_job'][:12]} end={r['ending_kind']} want={r['want_kind'][:12]} lead={r['lead_type'][:10]}/{r['lead_agency']} clx={r['climax_kind'][:12]}")
        if ep['ep'] == 1:
            print('  W:', cut(ep.get('want'), 150))
            print('  1st:', cut(ep.get('first_beat'), 190))
            print('  mid:', cut(ep.get('midpoint'), 150))
            print('  clx:', cut(ep.get('climax'), 170))
            print('  end:', cut(ep.get('ending'), 230))
            print('  hook:', cut(ep.get('next_hook'), 190))
        else:
            print('  1st:', cut(ep.get('first_beat'), 170))
            print('  end:', cut(ep.get('ending'), 140))
            print('  hook:', cut(ep.get('next_hook'), 120))


if __name__ == '__main__':
    if sys.argv[1] == 'list':
        for i, s in enumerate(names):
            v = ser[s]
            print(f"{i}:{s[:26]}|{v[1]['year']}|{'C' if v[1]['comp'] else '-'}|{v[1]['sfam'][:9]}|{v[1]['conf']}", end='  ')
            if i % 3 == 2:
                print()
        print()
    else:
        for i in [int(x) for x in sys.argv[1:]]:
            show(i)
