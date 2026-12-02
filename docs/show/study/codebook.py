#!/usr/bin/env python3
"""codebook.py - the coding scheme of the anime structure study, and its tools.

    python3 docs/show/study/codebook.py shards CARDS_DIR OUT_DIR       one shard file per card file (ids added, links dropped)
    python3 docs/show/study/codebook.py check SHARD.json CODES.jsonl   validate one coder's output (exit 1 on any problem)
    python3 docs/show/study/codebook.py tally SHARDS_DIR CODES_DIR OUT_DIR   merge, count, write codes.csv + codes_stats.md
    python3 docs/show/study/codebook.py agree CODES_A.jsonl CODES_B.jsonl    agreement of two coders on the same cards
    python3 docs/show/study/codebook.py print                              the codebook as text (for a coder's prompt)

Every card (one episode) gets one code per dimension (or up to two where "multi" is set).
Version 1.1 (2026-12-02): after the first 252 cards the coders named cases with no fitting code; six
codes were added (continues_cliffhanger, mood_or_scenery, ritual_or_cure, vow_or_setting_out,
do_a_job_or_mission, resident) and the cards that had fallen into a catch-all were coded again.
The codes are closed lists with definitions, so two coders can agree and the counts mean something.
"""
import collections
import csv
import glob
import json
import os
import re
import sys

# name: (question, multi?, {code: definition})
BOOK = collections.OrderedDict([
 ("avant_job", ("What job does the scene BEFORE the opening song do?", False, collections.OrderedDict([
    ("none", "there is no scene before the opening song (or the episode has no cold open)"),
    ("flashforward", "it starts inside a later moment of this story (often the climax) and then goes back"),
    ("mystery_image", "an unexplained scene from the past or from elsewhere that the episode or series will explain"),
    ("world_narration", "a narrator, text, legend or storybook states the rule or history of the world"),
    ("everyday_intro", "the lead's ordinary life or routine before anything changes"),
    ("inciting_incident", "the event that starts the story happens before the song"),
    ("gag_sketch", "a short joke or sketch that stands on its own"),
    ("recap", "a recap of earlier episodes"),
    ("continues_cliffhanger", "it picks up straight from the last episode's final beat (episodes 2 and later)"),
    ("mood_or_scenery", "a wordless or atmospheric opening: place and tone, no story event yet"),
    ("other", "something else"),
    ("unknown", "the card does not say"),
 ]))),
 ("ep_shape", ("What is the shape of the whole episode?", False, collections.OrderedDict([
    ("single_story", "one continuous story with one main line"),
    ("a_plot_b_plot", "two lines that run side by side and meet or echo"),
    ("two_or_three_segments", "two or three separate stories, often with their own titles"),
    ("many_sketches", "four or more short sketches"),
    ("other", "something else"),
 ]))),
 ("midpoint_kind", ("What happens at the middle (around the eyecatch)?", False, collections.OrderedDict([
    ("reveal", "new information changes what the problem is"),
    ("arrival", "a new character or threat arrives"),
    ("escalation", "the same problem gets worse or bigger"),
    ("reversal", "a win turns into a loss, or a loss into a chance"),
    ("location_change", "the story moves to a new place or a new phase of the day"),
    ("segment_break", "only a break between unrelated segments"),
    ("none_clear", "no clear turn"),
 ]))),
 ("climax_kind", ("What kind of scene is the climax?", False, collections.OrderedDict([
    ("fight_or_chase", "a fight, a chase, a rescue under danger"),
    ("choice_or_confession", "the lead says or chooses something hard"),
    ("performance_or_event", "a concert, a festival, a game, a contest, a meal: a public event"),
    ("reveal_or_twist", "the truth comes out, or the ground shifts"),
    ("gag_topper", "the biggest joke of the episode"),
    ("quiet_gesture", "a small kind act or a shared quiet moment"),
    ("ritual_or_cure", "a calm procedure decides it: a cure, a rite, an exorcism, a naming, a rule carried out"),
    ("other", "something else"),
 ]))),
 ("lead_agency", ("At the climax, what does the lead do?", False, collections.OrderedDict([
    ("acts", "the lead's own choice or action decides it"),
    ("helps", "the lead makes it possible and someone else finishes it"),
    ("watches", "others or luck decide it; the lead looks on"),
    ("fails", "the lead tries and fails, or is cut off (cliffhanger)"),
    ("na", "no single lead, or cannot tell"),
 ]))),
 ("ending_kind", ("What is the last story beat before the ending song?", False, collections.OrderedDict([
    ("cliffhanger", "open danger or an unanswered shock"),
    ("ominous_hint", "calm on top, with one detail that is wrong or a threat only we see"),
    ("new_normal", "settled: the lead now has a place, a friend, a job or a promise"),
    ("gag_button", "a last joke"),
    ("quiet_image", "a held image or small gesture, neither joke nor threat"),
    ("vow_or_setting_out", "the lead states a goal, takes up a challenge or sets out: the engine starts"),
    ("other", "something else"),
 ]))),
 ("c_part_job", ("What does the scene AFTER the ending song do?", False, collections.OrderedDict([
    ("none", "there is none"),
    ("gag_button", "one more joke"),
    ("sting_or_reveal", "a new threat, twist or mystery"),
    ("epilogue", "an emotional close or a look at what came of it"),
    ("preview_only", "only a next-episode preview"),
    ("other", "something else"),
 ]))),
 ("want_kind", ("What does the lead want in this episode?", False, collections.OrderedDict([
    ("join_or_belong", "to be accepted, make a friend, find a home or a place in a group"),
    ("get_object_or_place", "to get or reach a concrete thing or place"),
    ("protect_or_save", "to protect or save someone"),
    ("win_or_prove", "to win, to be the best, to prove something"),
    ("solve_or_find_out", "to solve a mystery or learn a truth"),
    ("escape_or_survive", "to get away or stay alive"),
    ("keep_things_as_they_are", "to keep a quiet life; the lead resists the plot"),
    ("do_a_job_or_mission", "to carry out a task, an order or a duty given by someone else"),
    ("none_clear", "no clear want"),
 ]))),
 ("want_shown_by", ("How do we learn the want?", False, collections.OrderedDict([
    ("action", "we see the lead reach for it or work at it"),
    ("spoken", "the lead says it"),
    ("others_tell", "someone else says it about the lead"),
    ("narration", "a narrator or inner voice says it"),
    ("not_shown", "it is not shown"),
 ]))),
 ("lead_type", ("Who is the lead, relative to the world of the show?", False, collections.OrderedDict([
    ("newcomer", "the lead arrives in a new place or group and learns it with us"),
    ("resident_meets_newcomer", "the lead is at home and a stranger or strange thing arrives"),
    ("ordinary_to_chosen", "an ordinary person gets a power, a contract or a mission"),
    ("expert", "the lead already knows the job and we catch up"),
    ("resident", "the lead simply lives in this world; nobody new arrives (everyday shows, and later episodes of any show)"),
    ("ensemble", "a group with no single lead"),
    ("other", "something else"),
 ]))),
 ("exposition", ("How is the world's rule taught? (up to two)", True, collections.OrderedDict([
    ("newcomer_asks", "someone new asks, or is told, on our behalf"),
    ("shown_by_breaking", "someone breaks the rule and we see the cost"),
    ("mentor_explains", "a guide or expert explains"),
    ("narrator_or_text", "a narrator, a caption, a sign, a book"),
    ("gag_demonstrates", "a joke shows the rule"),
    ("discovered_by_lead", "the lead finds it out alone from what they see"),
    ("withheld", "it is kept as a mystery on purpose"),
    ("none_needed", "the world needs no special rule"),
 ]))),
 ("comedy_engine", ("What makes it funny? (up to two)", True, collections.OrderedDict([
    ("straight_man_and_fool", "one says or does the absurd thing, one reacts (boke and tsukkomi)"),
    ("deadpan_understatement", "calm or flat reactions to big things"),
    ("escalation_rule_of_three", "a thing repeats and grows, often three times"),
    ("running_gag_callback", "a joke returns later, changed"),
    ("absurd_logic_played_straight", "a strange premise followed with full seriousness"),
    ("slapstick_or_visual", "bodies, falls, faces, visual gags"),
    ("parody_or_meta", "jokes about other works or about being a show"),
    ("character_gap", "the gap between how someone looks and what they are"),
    ("awkwardness", "shyness, embarrassment, social pain"),
    ("wordplay", "puns and misheard words"),
    ("none", "it is not a funny episode"),
 ]))),
 ("dark_level", ("How dark does the episode get?", False, collections.OrderedDict([
    ("none", "nothing dark"),
    ("hint", "unease only: a wrong detail, a sad shadow"),
    ("threat", "real danger or a monster is shown"),
    ("death_or_gore", "death, blood or body horror on screen"),
 ]))),
 ("shift", ("How does it move between light and dark? (up to two)", True, collections.OrderedDict([
    ("none", "it does not move between them"),
    ("hard_cut_silence", "a hard cut, and the music stops"),
    ("wrong_detail_in_cute_frame", "a cute picture with one thing wrong in it"),
    ("calm_reaction", "people treat the horror as normal; the calm is the joke or the chill"),
    ("slow_dread_build", "unease grows step by step"),
    ("sudden_violence", "violence arrives with no warning"),
    ("gag_undercuts_dark", "a joke lands right after or inside the dark moment"),
    ("dark_undercuts_gag", "a joke turns real: someone is really hurt, really gone"),
    ("music_change", "the score changes key, tempo or instrument to turn the mood"),
    ("mask_slip", "a kind or cute character shows another face for a moment"),
 ]))),
 ("first_wrongness", ("Where does the first dark or wrong signal appear?", False, collections.OrderedDict([
    ("none", "nowhere"),
    ("cold_open", "before the opening song"),
    ("first_third", "in the first third of the story"),
    ("middle", "around the middle"),
    ("last_third", "in the last third"),
    ("final_minute", "only in the last minute or after the credits"),
 ]))),
 ("payoff_style", ("What kind of setups and pay-offs does it use? (up to two)", True, collections.OrderedDict([
    ("object_returns", "a thing seen early matters later"),
    ("line_returns", "a line or word comes back with a new meaning"),
    ("running_gag_tops", "a repeated joke gets a final, bigger turn"),
    ("skill_or_rule_used", "a rule or skill explained early is used to win"),
    ("promise_kept_or_broken", "a promise, plan or fear from early comes true"),
    ("visual_echo", "an early image returns, changed"),
    ("none", "none worth naming"),
 ]))),
 ("music_story_use", ("What does music do inside the story? (up to two; only what the card says)", True, collections.OrderedDict([
    ("none_noted", "the card notes nothing"),
    ("diegetic_song_or_tune", "characters sing, play or hum in the story"),
    ("music_stops_for_gag_or_scare", "the score stops to make a joke or a scare land"),
    ("insert_song_at_climax", "a song plays over the climax"),
    ("ed_over_final_scene", "the ending song starts over the last scene"),
    ("op_withheld_or_moved", "the opening song is missing, late or played at the end"),
    ("leitmotif_noted", "a repeated theme tied to a person or idea"),
 ]))),
 ("relation_to_ep1", ("For episodes 2 and 3: how does the episode relate to episode 1?", False, collections.OrderedDict([
    ("na_ep1", "this IS episode 1"),
    ("same_format_new_case", "the same engine again with a new case, guest or gag"),
    ("continues_serial", "it carries straight on from the last episode's events"),
    ("new_cast_member_focus", "it brings in or centres on a new main character"),
    ("expands_world", "it opens a new part of the world or a new rule"),
 ]))),
])
DIMS = list(BOOK)


def as_text():
    out = []
    for d, (qn, multi, codes) in BOOK.items():
        out.append(f"{d}  ({'one or two codes, as a list' if multi else 'exactly one code'}): {qn}")
        for c, text in codes.items():
            out.append(f"    {c}: {text}")
    return "\n".join(out)


def load_cards(cards_dir):
    cards = []
    for f in sorted(glob.glob(os.path.join(cards_dir, "cards_*.json"))):
        g = os.path.basename(f)[6:-5]
        for i, c in enumerate(json.load(open(f, encoding="utf-8"))):
            if isinstance(c, dict) and c.get("series"):
                c = {k: v for k, v in c.items() if k != "sources"}
                c["id"] = f"{g}-{i + 1:02d}"
                cards.append(c)
    # one card per episode: the strongest source wins; between equals the later file (digest.py does the same)
    ground = {"subtitles": 3, "transcript": 3, "synopsis": 2, "memory": 1}
    best = {}
    for i, c in enumerate(cards):
        k = (c["series"], c.get("episode"))
        if k not in best or ground.get(c.get("confidence"), 0) >= ground.get(cards[best[k]].get("confidence"), 0):
            best[k] = i
    return [c for i, c in enumerate(cards) if best[(c["series"], c.get("episode"))] == i]


def cmd_shards(cards_dir, out_dir):
    """one shard per card file: shard_<group>.json, the cards with ids <group>-NN and no source links"""
    cards = load_cards(cards_dir)
    os.makedirs(out_dir, exist_ok=True)
    by = collections.OrderedDict()
    for c in cards:
        by.setdefault(c["id"].rsplit("-", 1)[0], []).append(c)
    for g, cs in by.items():
        path = os.path.join(out_dir, f"shard_{g}.json")
        text = json.dumps(cs, ensure_ascii=False, indent=1)
        if not os.path.exists(path) or open(path, encoding="utf-8").read() != text:
            tmp = path + ".tmp"
            open(tmp, "w", encoding="utf-8").write(text)
            os.replace(tmp, path)          # never a moment without the file (coders may be reading)
    for old in glob.glob(os.path.join(out_dir, "shard_*.json")):
        if os.path.basename(old)[6:-5] not in by:
            os.remove(old)                 # a group whose cards were all replaced by a re-read
    print(f"{len(cards)} cards -> {len(by)} shards in {out_dir}")


def read_codes(path):
    rows = []
    for ln, line in enumerate(open(path, encoding="utf-8"), 1):
        line = line.strip()
        if line:
            try:
                rows.append(json.loads(line))
            except Exception as e:  # noqa: BLE001
                raise SystemExit(f"{path}:{ln}: not JSON ({e})")
    return rows


def problems(shard, rows):
    want = [c["id"] for c in shard]
    eps = {c["id"]: c.get("episode") for c in shard}
    got = [r.get("id") for r in rows]
    bad = []
    for i in want:
        if got.count(i) != 1:
            bad.append(f"id {i}: {got.count(i)} rows (need exactly 1)")
    for r in rows:
        if r.get("id") not in want:
            bad.append(f"unknown id {r.get('id')}")
            continue
        for d, (_, multi, codes) in BOOK.items():
            v = r.get(d)
            if multi:
                if not isinstance(v, list) or not 1 <= len(v) <= 2 or any(x not in codes for x in v) or len(set(v)) != len(v):
                    bad.append(f"{r['id']}.{d}: {v!r} (need a list of 1-2 codes from the book)")
            elif v not in codes:
                bad.append(f"{r['id']}.{d}: {v!r} (not a code)")
        ep1 = eps.get(r["id"]) == 1
        if r.get("relation_to_ep1") in BOOK["relation_to_ep1"][2] and (r["relation_to_ep1"] == "na_ep1") != ep1:
            bad.append(f"{r['id']}.relation_to_ep1: {r['relation_to_ep1']!r} but the card is episode {eps.get(r['id'])}")
    return bad


def cmd_check(shard_path, codes_path):
    bad = problems(json.load(open(shard_path, encoding="utf-8")), read_codes(codes_path))
    for b in bad:
        print("PROBLEM", b)
    print("ok" if not bad else f"{len(bad)} problem(s)")
    sys.exit(1 if bad else 0)


COMPS = None


def is_comp(series):
    global COMPS
    if COMPS is None:
        src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "digest.py"), encoding="utf-8").read()
        m = re.search(r"COMPS = \[(.*?)\n\]", src, re.S)
        COMPS = re.findall(r'"([^"]+)"', m.group(1)) if m else []
    s = series.lower()
    return any(k in s for k in COMPS)


def cmd_tally(shards_dir, codes_dir, out_dir):
    cards = {}
    for f in sorted(glob.glob(os.path.join(shards_dir, "shard_*.json"))):
        for c in json.load(open(f, encoding="utf-8")):
            if c.get("confidence") != "memory":       # memory-only cards are not evidence (digest.py drops them too)
                cards[c["id"]] = c
    codes, bad = {}, []
    for f in sorted(glob.glob(os.path.join(codes_dir, "codes_*.jsonl"))):
        for r in read_codes(f):
            if r.get("id") in cards:
                codes[r["id"]] = r
    missing = [i for i in cards if i not in codes]
    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "codes.csv"), "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh)
        w.writerow(["id", "series", "episode", "year", "confidence", "comp"] + DIMS)
        for i, c in cards.items():
            r = codes.get(i)
            if not r:
                continue
            w.writerow([i, c["series"], c.get("episode"), c.get("year"), c.get("confidence"), int(is_comp(c["series"]))]
                       + ["|".join(r[d]) if isinstance(r.get(d), list) else r.get(d) for d in DIMS])
    groups = collections.OrderedDict([
        ("all", lambda c: True),
        ("episode 1", lambda c: c.get("episode") == 1),
        ("episodes 2-3", lambda c: c.get("episode") in (2, 3)),
        ("on subtitles", lambda c: c.get("confidence") in ("subtitles", "transcript")),
        ("closest comps", lambda c: is_comp(c["series"])),
        ("closest comps, ep 1", lambda c: is_comp(c["series"]) and c.get("episode") == 1),
    ])
    L = ["# Anime structure study: the coded counts", "",
         "Made by `docs/show/study/codebook.py tally`. Do not edit by hand.", "",
         f"Cards coded: **{len(codes)}** of {len(cards)}." + (f" Missing: {len(missing)}." if missing else ""), "",
         "Each cell is the number of cards with that code, then the share of the column. Dimensions marked *multi* allow two codes per card, so their columns can add up to more than 100%.", ""]
    stats = {}
    for d, (qn, multi, book) in BOOK.items():
        L += [f"## {d}" + (" *(multi)*" if multi else ""), "", qn, "",
              "| code | " + " | ".join(groups) + " |", "|---|" + "---|" * len(groups)]
        stats[d] = {}
        cols = {}
        for g, fn in groups.items():
            ids = [i for i, c in cards.items() if i in codes and fn(c)]
            cnt = collections.Counter()
            for i in ids:
                v = codes[i].get(d)
                for x in (v if isinstance(v, list) else [v]):
                    cnt[x] += 1
            cols[g] = (len(ids), cnt)
            stats[d][g] = dict(n=len(ids), counts=dict(cnt))
        for code in book:
            L.append(f"| {code} | " + " | ".join(
                (f"{cols[g][1][code]} ({100 * cols[g][1][code] / cols[g][0]:.0f}%)" if cols[g][0] else "-") for g in groups) + " |")
        L.append("| **cards** | " + " | ".join(f"**{cols[g][0]}**" for g in groups) + " |")
        L.append("")
    open(os.path.join(out_dir, "codes_stats.md"), "w", encoding="utf-8").write("\n".join(L))
    json.dump(dict(n_cards=len(cards), n_coded=len(codes), missing=missing, dims=stats),
              open(os.path.join(out_dir, "codes_stats.json"), "w"), indent=1)
    print(f"coded {len(codes)} of {len(cards)}; missing {len(missing)}; wrote codes.csv, codes_stats.md, codes_stats.json in {out_dir}")


def cmd_agree(a_path, b_path):
    a = {r["id"]: r for r in read_codes(a_path)}
    b = {r["id"]: r for r in read_codes(b_path)}
    ids = sorted(set(a) & set(b))
    out = {}
    for d, (_, multi, _c) in BOOK.items():
        if multi:   # agree when the two sets share at least one code
            hit = sum(1 for i in ids if set(a[i].get(d) or []) & set(b[i].get(d) or []))
        else:
            hit = sum(1 for i in ids if a[i].get(d) == b[i].get(d))
        out[d] = round(100 * hit / len(ids), 1) if ids else None
    print(json.dumps(dict(n=len(ids), agreement_percent=out), indent=1))


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a or a[0] == "print":
        print(as_text())
    elif a[0] == "shards":
        cmd_shards(a[1], a[2])
    elif a[0] == "check":
        cmd_check(a[1], a[2])
    elif a[0] == "tally":
        cmd_tally(a[1], a[2], a[3])
    elif a[0] == "agree":
        cmd_agree(a[1], a[2])
    else:
        raise SystemExit(__doc__)
