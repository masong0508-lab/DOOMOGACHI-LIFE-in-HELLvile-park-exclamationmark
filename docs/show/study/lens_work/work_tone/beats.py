import sys, kw
def beats(cid, w=92):
    c = kw.cards[cid]; r = kw.R[cid]
    print('== %s %s e%d [%s]' % (cid, r['series'][:26], r['episode'], r['confidence'][:3]))
    for name, txt in kw.text_of(c):
        if name in ('avant',) or name[0] in 'AB' and name[1:].isdigit() or name in ('mid', 'climax', 'ending'):
            print('  %-6s %s' % (name, txt[:w]))
for cid in sys.argv[1:]: beats(cid)
