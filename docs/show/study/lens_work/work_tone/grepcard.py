import sys, re, kw
cards = kw.cards
def g(cid, pat, w=260):
    rx = re.compile(pat, re.I)
    for name, txt in kw.text_of(cards[cid]):
        for m in rx.finditer(txt):
            s = max(0, m.start() - w // 2)
            print('  %s [%s] ...%s...' % (cid, name, txt[s:s + w].replace('\n', ' ')))
            break
if __name__ == '__main__':
    for arg in sys.argv[1:]:
        cid, pat = arg.split('=', 1); g(cid, pat)
