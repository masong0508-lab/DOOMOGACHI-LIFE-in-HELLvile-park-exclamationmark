#!/usr/bin/env python3
"""story_ledger.py - the set-up ledger's check (STORY_SPINE_PLAN.md step SP2; part of `make -C core story-check`).

core/data/story/ledger.txt lists what the main story pays off, and where each payoff was planted. This tool
reads it next to the real scripts and fails when a payoff has lost its set-up:

  L1  a quoted line is not where the ledger says (pack, script, words)
  L2  a plant does not come before its payoff: it must stand in an EARLIER episode
  L3  a payoff has too few plants that nobody can miss. A payoff needs two, a person one; `need=N` in the
      entry changes that and must give its reason.
  L4  a person speaks for the first time before the plant that announces them
  L5  a person with a big part in the main story (10 lines or more) who first speaks after Chapter 1's party is
      not in the ledger at all. This is the guard against the next one who comes out of nowhere.

"Nobody can miss it" is worked out, not believed: the line must stand on every way through its script (choices and
flags included), and the script must not be an idle or repeat line. A way that only puts the scene off does not count:
an option like "Maybe later", or an end that never reaches the script's `beat` (the story waits for that beat). A plant
marked `maybe` may be missed; it is checked like the others, and it does not count. Common packs (ch1..ch4) and side
missions can only hold `maybe` plants.

The ledger's format is explained at its top.

  python3 core/tools/story_ledger.py             # check; exit 1 on a finding
  python3 core/tools/story_ledger.py --list      # the ledger as a table for a writer
  python3 core/tools/story_ledger.py --selftest  # the seeded bad ledger fails exactly as marked
  options: --data DIR (another .dsc tree; its ledger.txt lives in DIR too)
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import textpack as tp  # noqa: E402

ROOT = os.path.dirname(tp.CORE)
BIG_PART = 10                                             # lines in the main story that make a person matter (L5)
NEED = {"payoff": 2, "person": 1}
IDLE = re.compile(r"(_idle|_again|_closed|_hint)\d*$")    # a script the player may never hear, or hears by asking again
LATER = re.compile(r'^"(maybe later|later|not yet|not now)\b', re.I)     # an option that puts the scene off


class LedgerError(Exception):
    pass


def plain(s):
    """A line as the player reads it: no typewriter codes, no line or box breaks, single spaces."""
    s = re.sub(r"\{[^}]*\}", "", s).replace("//", " ").replace("/", " ")
    return " ".join(s.split())


# ---- the scripts --------------------------------------------------------------------------------------------

def load_story():
    comp = tp.Compiler(tp.load_symbols())
    files = []
    for d, _, fs in os.walk(tp.DATA):
        files += [os.path.join(d, f) for f in fs if f.endswith(".dsc")]
    for f in sorted(files):
        comp.read(f)
    comp.build()
    return comp


class Body:
    """One script: its statements with the lines each can go to next."""

    def __init__(self, name, raw):
        self.name = name
        self.lines = []                                   # (statement, [texts], speaker or None)
        self.label = {}
        for _, r in raw:
            line = tp.strip_comment(r).strip()
            if not line:
                continue
            if re.match(r"^[A-Za-z_]\w*:$", line):
                self.label[line[:-1]] = len(self.lines)
                continue
            who = None
            if not line.startswith("["):
                tk = tp.tokens(line)
                if tk and tk[0][1].lower() == "say" and len(tk) > 1:
                    who = tk[1][1].lower()
            texts = [plain(t) for t in re.findall(r'"((?:[^"\\]|\\.)*)"', line)]
            self.lines.append((line, texts, who))

    def next(self, i):
        line = self.lines[i][0]
        if line.startswith("["):
            return [i + 1]
        cmd = line.split()[0].lower()
        if cmd in ("end", "ret", "goto"):
            return []
        w = line.split()
        if cmd == "jmp":
            return [self.label[w[1]]]
        if cmd in ("jif", "jifn"):
            return [self.label[w[2]], i + 1]
        if cmd in ("jge", "jlt"):
            return [self.label[w[3]], i + 1]
        if cmd in ("choice", "player_line"):
            m = re.search(r"\{(.*)\}\s*$", line)
            out = []
            for part in (p.strip() for p in (m.group(1) if m else "").split(";")):
                if part and not LATER.match(part):
                    to = re.search(r'"\s*->\s*(\w+)$', part)
                    out.append(self.label[to.group(1)] if to else i + 1)
            return out or [i + 1]
        return [i + 1]

    def ends_without(self, skip):
        """Can the script be played to its end without passing any statement of `skip`? A script with a `beat` is only
        over once a beat has run: until then the story waits and the scene comes again."""
        beats = {i for i, (line, _, _) in enumerate(self.lines) if line.split()[0].lower() == "beat"}
        seen, todo = set(), [(0, not beats)]
        while todo:
            i, over = todo.pop()
            if (i, over) in seen or i in skip:
                continue
            seen.add((i, over))
            over = over or i in beats
            nx = self.next(i) if i < len(self.lines) else []
            if not nx and over:
                return True
            todo += [(j, over) for j in nx]
        return False


class Story:
    def __init__(self, comp):
        self.kind = {p.name: p.kind for p in comp.packs}
        self.body = {}                                    # (pack, script) -> Body
        self.beats = set()
        self.names = {}                                   # pack -> {string NAME: text}
        for p in comp.packs:
            for s in p.scripts:
                if not s[0].startswith("__"):
                    self.body[(p.name, s[0])] = Body(s[0], s[1])
            for b in p.beats:
                self.body[(p.name, b[0])] = Body(b[0], b[1])
                self.beats.add((p.name, b[0]))
            self.names[p.name] = {nm: plain(text) for nm, text, _ in p.named}
        self.rows = {}                                    # true names of the possessors: TALLYWORN -> pack
        self.comp = comp

    def find(self, pack, script, words):
        """(found, nobody can miss it)"""
        words = plain(words)
        if script == "string":
            return any(words in t for t in self.names.get(pack, {}).values()), False
        body = self.body.get((pack, script))
        if body is None:
            return False, False
        hits = {i for i, (_, texts, _) in enumerate(body.lines) if any(words in t for t in texts)}
        if not hits:
            return False, False
        if (pack, script) in self.beats:                  # a beat script plays from its first tick to its last
            return True, True
        return True, not IDLE.search(script) and not body.ends_without(hits)

    def speakers(self, order):
        """who -> (first pack, lines) over the main story's `say` lines"""
        first, count = {}, {}
        for pack in order:
            for (p, s), body in self.body.items():
                if p == pack and (p, s) not in self.beats:
                    for _, _, who in body.lines:
                        if who and who not in ("nar", "narrator", "me", "player", "target"):
                            first.setdefault(who, pack)
                            count[who] = count.get(who, 0) + 1
        return {w: (first[w], count[w]) for w in first}


# ---- the ledger ---------------------------------------------------------------------------------------------

class Entry:
    def __init__(self, kind, name, title, where):
        self.kind, self.name, self.title, self.where = kind, name, title, where
        self.pays, self.plants = [], []                   # (pack, script, words, where) ; (sure?, pack, script, words, where)
        self.need, self.why = None, None
        self.news = None                                  # person: the reason why no plant is wanted
        self.marks = []                                   # selftest: the findings this entry must raise


REF = re.compile(r'^(\S+)\s+(\S+)\s+"((?:[^"\\]|\\.)*)"$')


def load_ledger(path):
    order, party, entries, cur = [], None, [], None
    for no, raw in enumerate(open(path, encoding="utf-8"), 1):
        where = "%s:%d" % (os.path.relpath(path, ROOT), no)
        line = raw.strip()
        mark = re.search(r"\s*#!\s*(L\d(?:\s+L\d)*)\s*$", line)
        marks = mark.group(1).split() if mark else []
        if mark:
            line = line[:mark.start()]
        if not line or line.startswith("#"):
            continue
        word, _, rest = line.partition(" ")
        rest = rest.strip()
        if word == "order":
            order += rest.split()
            continue
        if word == "party":                               # the last episode in which a new face needs no set-up
            party = rest
            continue
        if word in NEED:
            m = re.match(r'^(\S+)\s+"([^"]*)"$', rest)
            if not m:
                raise LedgerError('%s: expected: %s NAME "what it is"' % (where, word))
            cur = Entry(word, m.group(1), m.group(2), where)
            cur.marks = marks
            entries.append(cur)
            continue
        if cur is None:
            raise LedgerError("%s: \"%s\" stands before the first entry" % (where, word))
        cur.marks += marks
        if word == "need":
            m = re.match(r'^(\d+)\s+"([^"]+)"$', rest)
            if not m:
                raise LedgerError('%s: expected: need N "the reason"' % where)
            cur.need, cur.why = int(m.group(1)), m.group(2)
        elif word == "news":
            m = re.match(r'^"([^"]+)"$', rest)
            if not m or cur.kind != "person":
                raise LedgerError('%s: expected, in a person: news "why nobody announces them"' % where)
            cur.news = m.group(1)
        elif word in ("pays", "plant", "maybe"):
            m = REF.match(rest)
            if not m:
                raise LedgerError('%s: expected: %s PACK SCRIPT "words of the line"' % (where, word))
            ref = m.groups() + (where,)
            if word == "pays":
                cur.pays.append(ref)
            else:
                cur.plants.append((word == "plant",) + ref)
        else:
            raise LedgerError("%s: unknown word \"%s\"" % (where, word))
    if not order or party not in order:
        raise LedgerError("%s: needs `order PACK...` and `party PACK` (one of them)" % path)
    names = [e.name for e in entries]
    for n in names:
        if names.count(n) > 1:
            raise LedgerError("%s: two entries are called %s" % (path, n))
    return order, party, entries


def check(story, order, party, entries):
    """[(entry or None, rule, message)]"""
    out = []
    at = {p: i for i, p in enumerate(order)}
    people = story.speakers(order)

    def ref_ok(e, pack, script, words, where):
        if pack == "file":                                # a payoff outside the game's scripts: `file PATH "words"`
            path = os.path.join(ROOT, script)
            if os.path.exists(path) and words in open(path, encoding="utf-8", errors="replace").read():
                return True
            out.append((e, "L1", "%s: %s does not say \"%s\"" % (where, script, words)))
            return False
        ok, _ = story.find(pack, script, words)
        if not ok:
            out.append((e, "L1", "%s: %s %s does not say \"%s\"" % (where, pack, script, words)))
        return ok

    for e in entries:
        due = None                                        # the place in the order of the payoff or the first word
        if e.kind == "payoff":
            if not e.pays:
                out.append((e, "L1", "%s: %s pays nothing (no `pays` line)" % (e.where, e.name)))
                continue
            for pack, script, words, where in e.pays:
                if ref_ok(e, pack, script, words, where):
                    pos = len(order) if pack == "file" else at.get(pack)
                    if pos is None:
                        out.append((e, "L1", "%s: pack %s is not in the main story's order" % (where, pack)))
                    else:
                        due = pos if due is None else min(due, pos)
        else:
            if e.name in people:
                due = at[people[e.name][0]]
            for pack, script, words, where in e.pays:     # a person who first "speaks" in a caption
                if ref_ok(e, pack, script, words, where) and pack in at:
                    due = at[pack] if due is None else min(due, at[pack])
            if due is None:
                out.append((e, "L1", "%s: %s says nothing in the main story" % (e.where, e.name)))
                continue
            if e.news:
                continue
        if due is None:
            continue
        sure = 0
        for counts, pack, script, words, where in e.plants:
            if not ref_ok(e, pack, script, words, where):
                continue
            pos = at.get(pack)
            if pos is None and counts:
                out.append((e, "L3", "%s: %s is not on the main road; write `maybe`" % (where, pack)))
                continue
            if pos is not None and pos >= due:
                rule = "L2" if e.kind == "payoff" else "L4"
                out.append((e, rule, "%s: this plant is not in an earlier episode than \"%s\"" % (where, e.title)))
                continue
            if counts:
                if not story.find(pack, script, words)[1]:
                    out.append((e, "L3", "%s: a player can miss this line; write `maybe`, or move it" % where))
                    continue
                sure += 1
        need = NEED[e.kind] if e.need is None else e.need
        if sure < need:
            out.append((e, "L3", "%s: \"%s\" has %d plant(s) that nobody can miss, and needs %d" %
                        (e.where, e.title, sure, need)))

    known = {e.name for e in entries if e.kind == "person"}
    for who, (pack, lines) in sorted(people.items()):
        if lines >= BIG_PART and at[pack] > at[party] and who not in known:
            out.append((None, "L5", "%s speaks %d lines in the main story, first in %s, and nothing in the ledger "
                        "announces them (person %s ...)" % (who, lines, pack, who)))
    return out


# ---- running it ---------------------------------------------------------------------------------------------

def run(list_it):
    path = os.path.join(tp.DATA, "ledger.txt")
    order, party, entries = load_ledger(path)
    story = Story(load_story())
    out = check(story, order, party, entries)
    for _, rule, msg in out:
        print("story_ledger: %s %s" % (rule, msg))
    if list_it:
        for e in entries:
            print("%s: %s" % (e.name, e.title))
            for sure, pack, script, words, _ in e.plants:
                print("    %-7s %-5s %-16s %s" % ("planted" if sure else "(maybe)", pack, script, plain(words)))
            for pack, script, words, _ in e.pays:
                print("    PAID    %-5s %-16s %s" % (pack, script, plain(words)))
            if e.news:
                print("    no plant: %s" % e.news)
    pays = [e for e in entries if e.kind == "payoff"]
    print("story_ledger: %d payoffs and %d people, %d plants (%d of them nobody can miss); %d finding(s)" % (
        len(pays), len(entries) - len(pays), sum(len(e.plants) for e in entries),
        sum(1 for e in entries for p in e.plants if p[0]), len(out)))
    return 1 if out else 0


def selftest():
    """core/tests/story_ledger: a tiny story whose ledger marks each expected finding with #! Ln"""
    tp.DATA = os.path.join(tp.CORE, "tests", "story_ledger")
    order, party, entries = load_ledger(os.path.join(tp.DATA, "ledger.txt"))
    want = [(e.name, m) for e in entries for m in e.marks]
    want += [("-", "L5")]                                 # the tree holds one unannounced person
    got = [(e.name if e else "-", rule) for e, rule, _ in check(Story(load_story()), order, party, entries)]
    if sorted(want) != sorted(got):
        print("story_ledger: selftest FAILED: expected %s, got %s" % (sorted(want), sorted(got)))
        return 1
    print("story_ledger: selftest: the seeded ledger fails as marked (%s)" % ", ".join(
        "%s x%d" % (r, sum(1 for _, g in got if g == r)) for r in sorted({g for _, g in got})))
    return 0


def main(argv):
    if "--data" in argv:
        i = argv.index("--data")
        tp.DATA = os.path.abspath(argv[i + 1])
        del argv[i:i + 2]
    if "--selftest" in argv:
        return selftest()
    if [a for a in argv if a not in ("--list", "--check")]:
        print(__doc__)
        return 2
    return run("--list" in argv)


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except (tp.Fail, LedgerError) as err:
        print("story_ledger: error: %s" % err, file=sys.stderr)
        sys.exit(1)
