from enotes import *
print('\n==== extra')
EPF = ('CASE', 'MONSTER', 'HOUSEGUEST', 'PLACE', 'SKETCH')
for f in ('PLACE', 'HOUSEGUEST', 'CASE', 'MONSTER', 'SERIAL'):
    g = [n for n in R if n['fam'] == f]
    print(f, 'eps2-3 relation:', dict(C(x for n in g for x in n['rel23'])), '| eps2-3 ending:', dict(C(ser[n['s']][e]['ending_kind'] for n in g for e in (2, 3) if e in ser[n['s']])))
epi = [n for n in R if n['fam'] in EPF]
print('episodic read', len(epi), 'FULL', sum(1 for n in epi if n['unit_in_ep1'] == 'FULL'), '; serial PART', sum(1 for n in R if n['fam'] == 'SERIAL' and n['unit_in_ep1'] == 'PART'), 'of', sum(1 for n in R if n['fam'] == 'SERIAL'))
# my judgment list: ep1 hands the lead a named, repeatable tool or procedure that ends each later episode's trouble
TOOL = {37: 'book of names', 105: "mother's ghost book and sleeping chant", 56: 'the card book and sealing', 44: 'the watch and medals', 157: 'the straw doll and thread',
        89: 'the pendant dance', 40: 'form, truth and regret before the sword', 91: 'the secret-leak ritual', 45: 'sending spirits home', 107: 'the demon hand',
        39: 'the wish and its price', 31: 'the eggs', 27: 'the head test', 30: 'collecting souls', 149: 'the weapons and coins', 58: 'the brooch and tiara',
        55: 'swallow and copy', 94: 'the judging game', 122: 'reasoning on request'}
print('repeatable tool/procedure given in ep1 (reading):', len(TOOL), 'of', len(R), 'read;', sum(1 for i in TOOL if any(n['i'] == i and n['fam'] in EPF for n in R)), 'of', len(epi), 'episodic')
print('ep1 end H among newcomer-led ep1 read:', sum(1 for n in R if ser[n['s']][1]['lead_type'] == 'newcomer' and n['end1'] == 'H'), 'of', sum(1 for n in R if ser[n['s']][1]['lead_type'] == 'newcomer'))
# whole corpus with earlier notes for the 78 not read (label map), as a secondary estimate
OMAP = {'VISITOR': 'HOUSEGUEST', 'SCHEME': 'HOUSEGUEST', 'CASE': 'CASE', 'SERIAL': 'SERIAL', 'SERIAL_PIECE': 'SERIAL', 'SERIAL_PREMISE': 'SERIAL', 'SERIAL_FIGHT': 'SERIAL',
        'WORLD_ROOMS': 'SERIAL', 'JOURNEY': 'JOURNEY', 'SKETCH': 'SKETCH', 'RULE_GAG': 'SKETCH', 'OCCASION': 'PLACE', 'EVENT_OVER_SECRET': 'PLACE', 'CAST_ROUND': 'PLACE',
        'GROUP_GIG': 'GOAL', 'GOAL_STEP': 'GOAL'}
import notes as old
mine = {n['i'] for n in R}
rest = [old.N[i] for i in old.N if i not in mine]
print('earlier-notes labels on the', len(rest), 'unread series:', dict(C(r['family'] for r in rest)))
allf = C(n['fam'] for n in R) + C(OMAP.get(r['family'], 'OTHER:' + r['family']) for r in rest)
print('all 162 (84 mine + 78 earlier notes):', dict(allf))
agree = sum(1 for n in R if n['i'] in old.N and OMAP.get(old.N[n['i']]['family']) == n['fam'])
print('family agreement on overlap with this map:', agree, 'of', len(R))
# dark+comedy family and comps: ending ep1 kinds
for lab, ss in (('dark+comedy ep1', [r for r in rows if r['episode'] == 1 and r['sfam'] == 'dark+comedy']), ('comedy/everyday ep1', [r for r in rows if r['episode'] == 1 and r['sfam'] == 'comedy / everyday only'])):
    print(lab, len(ss), dict(C(r['ending_kind'] for r in ss)))
# comps: tone 'dark and funny' pattern
print('comps pattern by tone dark and funny:', dict(C(ser[s][1].get('pat') for s in ser if ser[s][1]['comp'] == 1 and ser[s][1]['tone'] == 'dark and funny')))
