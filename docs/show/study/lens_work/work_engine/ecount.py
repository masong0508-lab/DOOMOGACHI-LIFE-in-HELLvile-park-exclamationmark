"""Counts for the engine lens (episode 1 -> 3). Reads only; prints compact tables."""
import statistics as st
from load import *  # rows, ser, cards, C, sfam, SF, tone, TONE, DL

REL = ['same_format_new_case', 'continues_serial', 'new_cast_member_focus', 'expands_world']
END = ['cliffhanger', 'ominous_hint', 'vow_or_setting_out', 'new_normal', 'gag_button', 'quiet_image', 'other']
AV = ['none', 'world_narration', 'everyday_intro', 'inciting_incident', 'mystery_image', 'flashforward', 'gag_sketch',
      'recap', 'continues_cliffhanger', 'mood_or_scenery', 'other', 'unknown']
CP = ['none', 'gag_button', 'sting_or_reveal', 'epilogue', 'preview_only', 'other']
W = ['join_or_belong', 'get_object_or_place', 'protect_or_save', 'win_or_prove', 'solve_or_find_out',
     'escape_or_survive', 'keep_things_as_they_are', 'do_a_job_or_mission', 'none_clear']
LT = ['newcomer', 'resident_meets_newcomer', 'ordinary_to_chosen', 'expert', 'resident', 'ensemble', 'other']
HOOK = ('cliffhanger', 'ominous_hint')


def cols(groups, field, order, title, multi=False):
    """groups: list of (label, rows). One line per code: n of N per group."""
    print(f"\n## {title}")
    print('code'.ljust(26) + ''.join(f"{l[:15]:>17}" for l, _ in groups))
    for k in order:
        cells = []
        for _, rs in groups:
            n = sum(1 for r in rs if (k in r[field].split('|') if multi else r[field] == k))
            cells.append(f"{n:>4} of {len(rs):<3}({100 * n / max(1, len(rs)):>3.0f}%)")
        print(k[:25].ljust(26) + ''.join(f"{c:>17}" for c in cells))


E = {e: [r for r in rows if r['episode'] == e] for e in (1, 2, 3)}
CE = {e: [r for r in E[e] if r['comp'] == 1] for e in (1, 2, 3)}
later = E[2] + E[3]
tri = [s for s, v in ser.items() if set(v) >= {1, 2, 3}]
print('series', len(ser), 'with eps 1-3:', len(tri), 'comp series:', sum(1 for s in ser if ser[s][1]['comp'] == 1))
print('ep1 conf:', C(r['conf'] for r in E[1]), 'ep2-3 conf:', C(r['conf'] for r in later))

# A. relation_to_ep1
cols([('eps 2-3 all', later), ('ep 2', E[2]), ('ep 3', E[3]), ('eps 2-3 subs', [r for r in later if r['conf'] == 'S']),
      ('comps eps 2-3', CE[2] + CE[3]), ('non-comp 2-3', [r for r in later if r['comp'] == 0])],
     'relation_to_ep1', REL, 'A1 relation_to_ep1 (base: episode 2 and 3 cards)')
cols([(f, [r for r in later if r['sfam'] == f]) for f in SF if any(r['sfam'] == f for r in later)],
     'relation_to_ep1', REL, 'A2 relation by series family (exclusive, from series genre tags; base eps 2-3 cards)')
cols([(t, [r for r in later if r['tone'] == t]) for t in TONE], 'relation_to_ep1', REL,
     'A3 relation by series tone (dark = some card threat or worse; funny = half the cards have a comedy engine)')
print('\nA4 series-level (ep2, ep3) relation patterns, base: series with eps 1-3 =', len(tri))
pat = C()
for s in tri:
    a, b = ser[s][2]['relation_to_ep1'], ser[s][3]['relation_to_ep1']
    serial = {'continues_serial'}
    if a == b == 'same_format_new_case': k = 'format both'
    elif a == b == 'continues_serial': k = 'serial both'
    elif 'continues_serial' in (a, b) and 'same_format_new_case' in (a, b): k = 'one format, one serial'
    elif 'continues_serial' in (a, b): k = 'serial + new cast/world'
    elif 'same_format_new_case' in (a, b): k = 'format + new cast/world'
    else: k = 'new cast/world both'
    pat[k] += 1
    ser[s][1]['pat'] = k
for k, n in pat.most_common(): print(f"  {k:28s} {n:3d} of {len(tri)}  comps {sum(1 for s in tri if ser[s][1]['pat']==k and ser[s][1]['comp']==1)}")
print('  comp base:', sum(1 for s in tri if ser[s][1]['comp'] == 1))
print('\nA5 ep1 ending_kind -> series pattern (base: series with eps 1-3)')
for e in END:
    ss = [s for s in tri if ser[s][1]['ending_kind'] == e]
    if ss: print(f"  {e:20s} N={len(ss):3d}  " + ', '.join(f"{k}:{sum(1 for s in ss if ser[s][1]['pat']==k)}" for k in ('format both', 'serial both', 'one format, one serial', 'serial + new cast/world', 'format + new cast/world', 'new cast/world both')))
print('\nA6 tone x pattern (series with eps 1-3)')
for t in TONE:
    ss = [s for s in tri if ser[s][1]['tone'] == t]
    print(f"  {t:18s} N={len(ss):3d} " + ', '.join(f"{k}:{sum(1 for s in ss if ser[s][1]['pat']==k)}" for k, _ in pat.most_common()))

# B. ending kind and C-part by episode
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3]), ('comps ep1', CE[1]), ('comps ep2', CE[2]), ('comps ep3', CE[3])],
     'ending_kind', END, 'B1 ending_kind by episode (base: cards of that episode)')
for lab, d in (('all', E), ('comps', CE)):
    print(f"  hook (cliffhanger+ominous) {lab}: " + ' | '.join(f"ep{e} {sum(1 for r in d[e] if r['ending_kind'] in HOOK)} of {len(d[e])}" for e in (1, 2, 3)))
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3]), ('comps ep1', CE[1]), ('comps ep2', CE[2]), ('comps ep3', CE[3])],
     'c_part_job', CP, 'B2 c_part_job by episode')
print('\nB3 paired: series whose ep1 ends on a hook; do eps 2 and 3? (base series with eps 1-3)')
h1 = [s for s in tri if ser[s][1]['ending_kind'] in HOOK]
print('  ep1 hook', len(h1), 'of', len(tri), '; of these ep2 hook', sum(1 for s in h1 if ser[s][2]['ending_kind'] in HOOK), ', ep3 hook', sum(1 for s in h1 if ser[s][3]['ending_kind'] in HOOK))
nh1 = [s for s in tri if ser[s][1]['ending_kind'] not in HOOK]
print('  ep1 no hook', len(nh1), '; of these ep2 hook', sum(1 for s in nh1 if ser[s][2]['ending_kind'] in HOOK), ', ep3 hook', sum(1 for s in nh1 if ser[s][3]['ending_kind'] in HOOK))
print('  same ending_kind ep1=ep2:', sum(1 for s in tri if ser[s][1]['ending_kind'] == ser[s][2]['ending_kind']), ' ep2=ep3:', sum(1 for s in tri if ser[s][2]['ending_kind'] == ser[s][3]['ending_kind']), ' all three:', sum(1 for s in tri if ser[s][1]['ending_kind'] == ser[s][2]['ending_kind'] == ser[s][3]['ending_kind']))
print('\nB4 ep1 ending_kind x ep1 dark_level (base ep1 cards)')
for d in DL:
    rs = [r for r in E[1] if r['dark_level'] == d]
    print(f"  {d:14s} N={len(rs):3d} " + ' '.join(f"{e[:10]}:{sum(1 for r in rs if r['ending_kind']==e)}" for e in END))
print('\nB5 ep1 ending_kind x ep1 lead_type (base ep1 cards)')
for l in LT:
    rs = [r for r in E[1] if r['lead_type'] == l]
    if rs: print(f"  {l:24s} N={len(rs):3d} " + ' '.join(f"{e[:10]}:{sum(1 for r in rs if r['ending_kind']==e)}" for e in END))
print('\nB6 next_hook / c-part presence by episode (cards)')
for e in (1, 2, 3):
    rs = E[e]
    print(f"  ep{e}: c_part present {sum(1 for r in rs if ((cards[r['id']].get('structure') or {}).get('c_part') or '').strip().lower() not in ('', 'none', 'null'))} of {len(rs)}")

# C. cold open by episode
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3]), ('comps ep1', CE[1]), ('comps ep2-3', CE[2] + CE[3])],
     'avant_job', AV, 'C1 avant_job by episode')


def avlen(r):
    a = ((cards[r['id']].get('structure') or {}).get('avant') or {})
    v = a.get('length_s') if isinstance(a, dict) else None
    return v if isinstance(v, (int, float)) and not isinstance(v, bool) and r['conf'] == 'S' else None


for e2 in (2, 3):
    pr = [(avlen(ser[s][1]), avlen(ser[s][e2])) for s in ser if e2 in ser[s]]
    pr = [(a, b) for a, b in pr if a is not None and b is not None and a > 0 and b > 0]
    d = [a - b for a, b in pr]
    print(f"\nC2 paired avant length ep1 vs ep{e2} (subtitle cards, both present): n={len(pr)} ep1 longer {sum(1 for x in d if x>0)}, shorter {sum(1 for x in d if x<0)}, equal {sum(1 for x in d if x==0)}; median ep1 {st.median(a for a,_ in pr)} s, ep{e2} {st.median(b for _,b in pr)} s; ep1 longer by 30 s+ {sum(1 for x in d if x>=30)}")
for e in (1, 2, 3):
    ls = [avlen(r) for r in E[e] if avlen(r)]
    print(f"  ep{e} avant length (S, present): n={len(ls)} median {st.median(ls)}; >=120 s {sum(1 for x in ls if x>=120)}; >=180 s {sum(1 for x in ls if x>=180)}")
    lc = [avlen(r) for r in CE[e] if avlen(r)]
    print(f"     comps: n={len(lc)} median {st.median(lc)}; >=120 s {sum(1 for x in lc if x>=120)}")
for e in (1, 2, 3):
    print(f"C3 op_position ep{e}:", dict(C((cards[r['id']].get('structure') or {}).get('op_position') for r in E[e])))
for e in (1, 2, 3):
    rt = [cards[r['id']].get('runtime_min') for r in E[e]]
    rt = [x for x in rt if isinstance(x, (int, float))]
    print(f"C4 runtime ep{e}: n={len(rt)} median {st.median(rt)}; >=30 min {sum(1 for x in rt if x>=30)}; <=15 min {sum(1 for x in rt if x<=15)}")
for e in (1, 2, 3):
    print(f"C5 op_withheld_or_moved ep{e}: {sum(1 for r in E[e] if 'op_withheld_or_moved' in r['music_story_use'].split('|'))} of {len(E[e])}")
print('C6 ep1 avant_job -> ep2 avant_job (series):')
for a in AV:
    ss = [s for s in ser if 2 in ser[s] and ser[s][1]['avant_job'] == a]
    if ss: print(f"  {a:20s} N={len(ss):3d} -> " + ', '.join(f"{k}:{n}" for k, n in C(ser[s][2]['avant_job'] for s in ss).most_common(4)))

# D. want and lead
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3]), ('comps ep1', CE[1]), ('comps ep2', CE[2]), ('comps ep3', CE[3])],
     'want_kind', W, 'D1 want_kind by episode')
print('\nD2 want repeats? (base series with eps 1-3 =', len(tri), ')')
for lab, ss in (('all', tri), ('comps', [s for s in tri if ser[s][1]['comp'] == 1])):
    w = lambda s, e: ser[s][e]['want_kind']
    print(f"  {lab}: N={len(ss)} ep1=ep2 {sum(1 for s in ss if w(s,1)==w(s,2))}, ep1=ep3 {sum(1 for s in ss if w(s,1)==w(s,3))}, ep2=ep3 {sum(1 for s in ss if w(s,2)==w(s,3))}, all three {sum(1 for s in ss if w(s,1)==w(s,2)==w(s,3))}, all differ {sum(1 for s in ss if len({w(s,1),w(s,2),w(s,3)})==3)}")
for wk in W:
    ss = [s for s in tri if ser[s][1]['want_kind'] == wk]
    if ss: print(f"  ep1 {wk:24s} N={len(ss):3d} kept ep2 {sum(1 for s in ss if ser[s][2]['want_kind']==wk):3d} kept ep3 {sum(1 for s in ss if ser[s][3]['want_kind']==wk):3d}; ep2 goes to {C(ser[s][2]['want_kind'] for s in ss).most_common(3)}")
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3]), ('comps ep1', CE[1]), ('comps ep2-3', CE[2] + CE[3])],
     'lead_type', LT, 'D3 lead_type by episode')
for l in ('newcomer', 'resident_meets_newcomer', 'ordinary_to_chosen'):
    ss = [s for s in tri if ser[s][1]['lead_type'] == l]
    print(f"  ep1 {l} N={len(ss)}: ep2 {C(ser[s][2]['lead_type'] for s in ss).most_common(3)}; ep3 {C(ser[s][3]['lead_type'] for s in ss).most_common(3)}")
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3]), ('comps ep1', CE[1]), ('comps ep2-3', CE[2] + CE[3])],
     'lead_agency', ['acts', 'helps', 'watches', 'fails', 'na'], 'D4 lead_agency by episode')
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3])], 'exposition', ['newcomer_asks', 'withheld', 'mentor_explains', 'narrator_or_text', 'gag_demonstrates', 'discovered_by_lead', 'shown_by_breaking', 'none_needed'], 'D5 exposition by episode (multi)', multi=True)
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3])], 'ep_shape', ['single_story', 'a_plot_b_plot', 'two_or_three_segments', 'many_sketches', 'other'], 'D6 ep_shape by episode')
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3]), ('comps ep1', CE[1]), ('comps ep2-3', CE[2] + CE[3])], 'climax_kind',
     ['fight_or_chase', 'choice_or_confession', 'performance_or_event', 'reveal_or_twist', 'gag_topper', 'quiet_gesture', 'ritual_or_cure', 'other'], 'D7 climax_kind by episode')
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3])], 'dark_level', DL, 'D8 dark_level by episode')
cols([('ep 1', E[1]), ('ep 2', E[2]), ('ep 3', E[3])], 'first_wrongness', ['cold_open', 'first_third', 'middle', 'last_third', 'final_minute', 'none'], 'D9 first_wrongness by episode')
