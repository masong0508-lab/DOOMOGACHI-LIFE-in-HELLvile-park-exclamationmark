import io, tables as T
def cap(fn, *a, **k):
    T.out = io.StringIO(); fn(*a, **k); return T.out.getvalue()
DARK, FW, END = T.DARK, T.FW, T.END
parts = []
parts.append("""# Tone lens: comedy engines and the move between cute and dark

Study: anime structure study, episodes 1 to 3 of 162 series (482 cards). Lens: tone. Analyst notes and scripts: `lens/work_tone/`.
Every number below is a count I ran with Python on `codes.csv`, `stats.md` or `lens_tone.jsonl`. Bases are named in each table.
"all cards" = 482; "episode 1" = 162; "comps" = the 68 series closest to our show (203 cards, 68 of them episode 1); "on subtitles" = 428 cards that stand on a subtitle file or transcript.

## 1. The question

What makes these episodes funny, how dark do they get, and how do they move from the light to the dark and back?
We want rules for "Mingle Night": where the first wrong detail goes, how the fair turns to fog, how to get back to a joke, how to pay off runner gags, and what must never be a joke.

## 2. What the numbers say

""")
parts.append(cap(T.count_table, 'comedy_engine', bases=('all', 'ep1', 'comp', 'comp1')))
parts.append(cap(T.count_table, 'dark_level', bases=('all', 'ep1', 'sub', 'comp', 'comp1'), order=DARK))
parts.append(cap(T.count_table, 'first_wrongness', bases=('all', 'ep1', 'comp1', 'noncomp1'), order=FW))
parts.append(cap(T.count_table, 'shift', bases=('all', 'ep1', 'comp', 'comp1')))
parts.append(cap(T.xtab, 'shift', 'dark_level', 'all', order2=DARK))
parts.append(cap(T.xtab, 'shift', 'ending_kind', 'all', order2=END))
parts.append(cap(T.xtab, 'dark_level', 'ending_kind', 'ep1', order1=DARK, order2=END))
parts.append(cap(T.xtab, 'first_wrongness', 'dark_level', 'ep1', order1=FW, order2=DARK))
parts.append(cap(T.xtab, 'avant_job', 'first_wrongness', 'ep1', order2=FW))
parts.append(cap(T.count_table, 'payoff_style', bases=('all', 'ep1', 'comp', 'comp1')))
parts.append("""Setups paid off per episode. Base: all 482 cards (stats.md): median 3, quartiles 3 to 4, range 1 to 5. My count on the extract: episode 1 (N=162): 3 pairs on 79 cards, 4 pairs on 71, 5 pairs on 5, fewer than 3 on 7. Comps episode 1 (N=68): 3 pairs on 34, 4 pairs on 32, 2 pairs on 2. The card form allowed at most 5, so this is a floor, not a full count of every callback.

Comedy and danger in one episode. A card with a comedy engine (not "none") and dark_level threat or death_or_gore: 216 of 482 all cards; 90 of 162 episode 1 cards; 44 of 68 comps episode 1 cards. Among the 216, only 15 have shift "none": almost every episode that mixes jokes and danger names a technique for the move.

""")
parts.append("""## 3. Patterns

(filling)

## 4. Rules for our pilot

(filling)

## 5. What does not transfer, and why

(filling)

## 6. Limits of this evidence

(filling)
""")
open('../tone.md', 'w').write(''.join(parts))
print('ok', sum(len(p) for p in parts))
