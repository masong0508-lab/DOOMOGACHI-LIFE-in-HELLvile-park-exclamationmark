"""pages.py - the pilot's pages, checked against each other (story pass, SP5).

    from showtk import pages
    pages.check()                 # [] when every page agrees
    pages.fix()                   # writes the counted numbers into the script

The headings of PILOT_BEATSHEET.md are the only source of time (slug.beats()).
Whatever repeats one of those numbers has to agree with them: the sheet's own
tables and appendices, the script's scene lines, and the rundowns in the road
maps, the treatment, the rebuild plan and the series overview. Every word count
in the script is the count of its text, so nobody has to keep one by hand, and no
scene has more words than its length holds (`cap`).

What counts as a spoken word (`used N`): every word of a line that ends in a
line id, walla included. Not counted: words in round brackets, {marks},
*(directions)*, the pet's beeps, the hums, "gurgle.", the soft beds (w_kids_*,
w_lulla*), and Clinker's layer in the fog, which speaks the fog's own words. A
line whose direction says SUNG is counted apart and written `(+ N sung)`.
"""
from __future__ import annotations

import collections
import re

from . import paths, slug

FPS = 30
SHEET = paths.DOCS_SHOW / "PILOT_BEATSHEET.md"
SCRIPT = paths.DOCS_SHOW / "ep101" / "PILOT_SCRIPT_v2.md"
RUNDOWNS = tuple(paths.DOCS_SHOW / n for n in
                 ("PRODUCTION_ROADMAP.md", "PILOT_ROADMAP.md", "PILOT_TREATMENT.md"))
OVERVIEW = paths.DOCS_SHOW / "SERIES_OVERVIEW.md"
REBUILD = paths.DOCS_SHOW / "ep101" / "REBUILD_PLAN.md"
SEGMENTS = ("CO", "MT", "1", "EC1", "2", "EC2", "3", "EC3", "4", "T", "CR", "PC")
RANGE = r"(\d\d:\d\d)-(\d\d:\d\d)"


def mmss(sec):
    return "%02d:%02d" % divmod(sec, 60)


def length(sec):
    return "%d:%02d" % divmod(sec, 60)


# ---- the source of time ---------------------------------------------------------
Seg = collections.namedtuple("Seg", "id start end secs")


def beat_table():
    """{beat id: (start, end)} in seconds, in programme order"""
    return collections.OrderedDict(
        (b.id, (b.start // FPS, (b.start + b.frames) // FPS)) for b in slug.beats(SHEET))


def segments(beats):
    out = []
    for s in SEGMENTS:
        rows = [v for k, v in beats.items() if k.split("-")[0] == s]
        if rows:
            out.append(Seg(s, rows[0][0], rows[-1][1], [e - a for a, e in rows]))
    return out


class Report(list):
    """the list of what disagrees; expect() adds one line when two values differ"""

    def __init__(self, path):
        super().__init__()
        self.path = path

    def expect(self, what, got, want):
        if got != want:
            self.append("%s: %s: is %s, should be %s" % (paths.rel(self.path), what, got, want))


def _part(text, head):
    """the text from one `## ` heading to the next"""
    i = text.index(head)
    j = text.find("\n## ", i + 3)
    return text[i:j if j > 0 else len(text)]


# ---- the beat sheet against its own headings ------------------------------------
def check_sheet(beats):
    r = Report(SHEET)
    text = SHEET.read_text(encoding="utf-8")
    segs = segments(beats)
    r.expect("number of beats", len(beats), 60)
    r.expect("whole episode", sum(b.frames for b in slug.beats(SHEET)), 39600)
    r.expect("segments, in order", [k.split("-")[0] for k in beats],
             [s.id for s in segs for _ in s.secs])
    at = 0
    for b, (a, e) in beats.items():
        r.expect("start of " + b, mmss(a), mmss(at))
        at = e
    want = [(mmss(s.start), mmss(s.end), length(s.end - s.start)) for s in segs]
    r.expect("the line under each segment's heading",
             re.findall(r"^\*\*(\d\d:\d\d) to (\d\d:\d\d) \((\d+:\d\d); \d+ beats?\)\*\*$", text, re.M), want)
    r.expect("beats a segment",
             [int(n) for n in re.findall(r"^\*\*\d\d:\d\d to \d\d:\d\d \(\d+:\d\d; (\d+) beats?\)\*\*$", text, re.M)],
             [len(s.secs) for s in segs])
    r.expect("rundown", re.findall(r"^\| .+? \| (\d\d:\d\d) \| (\d\d:\d\d) \| (\d+:\d\d) \|",
                                   _part(text, "## Rundown"), re.M), want)
    r.expect("runtime proof", re.findall(r"^\| .+? \| (\d+) \| (\d+) s \((\d+:\d\d)\) \| (\d\d:\d\d) \|",
                                         _part(text, "## Runtime proof"), re.M),
             [(str(len(s.secs)), str(s.end - s.start), length(s.end - s.start), mmss(s.end)) for s in segs])
    acts = [s for s in segs if s.id in "1234"]
    r.expect("act checks", re.findall(r"^\*Act check: (.+?) = (\d+) s = (\d+:\d\d)\.\*$", text, re.M),
             [(" + ".join(map(str, s.secs)), str(sum(s.secs)), length(sum(s.secs))) for s in acts])
    r.expect("act outs", re.findall(r"^> \*\*ACT (?:OUT|END) \((\d\d:\d\d)\)\.\*\*", text, re.M),
             [mmss(s.end) for s in acts])
    r.expect("programme check", re.findall(r"acts (\d:\d\d) / (\d:\d\d) / (\d:\d\d) / (\d:\d\d)", text),
             [tuple(length(sum(s.secs)) for s in acts)])
    for b, tc in re.findall(r"^\| \d \| (\S+) \| (\d\d:\d\d) \|", _part(text, "## Appendix A."), re.M):
        r.expect("appendix A, " + b, tc, mmss(beats[b][0]))
    for b, tc in re.findall(r"^\| ([A-Z0-9]\S+) \((\d\d:\d\d)\) \|", _part(text, "## Appendix B."), re.M):
        r.expect("appendix B, " + b, tc, mmss(beats[b][0]))
    r.expect("appendix F", re.findall(r"^    X\(e101_(\w+)\s*,\s*([\d.]+)\) /\* (\d\d:\d\d) ", text, re.M),
             [(b.lower().replace("-", "_"), "%.1f" % (e - a), mmss(a)) for b, (a, e) in beats.items()])
    return r


# ---- the script -------------------------------------------------------------------
Line = collections.namedtuple("Line", "id role words sung")
Scene = collections.namedtuple("Scene", "sc beat at head lines")      # at = index of the head line

_WORD = re.compile(r"[A-Za-z0-9][A-Za-z0-9'\u2019.\-]*")
_LINE = re.compile(r"^> (.*?)\s*<!-- (\S.*?) -->\s*$")


def spoken(text):
    """the number of words somebody says in one line of dialogue"""
    text = re.sub(r"\{[^}]*\}|\*\([^)]*\)\*|\([^)]*\)", " ", text)
    return len(_WORD.findall(text))


def _skip(lid, text, direction):
    return ("_pet_" in lid or lid.startswith(("w_kids_", "w_lulla")) or text.startswith("Mm-mm")
            or text == "gurgle." or direction.startswith("*(same words"))


def script_scenes(text):
    """the scenes with their lines of dialogue; a line may run over several rows and has its id on the last"""
    out, scene, role, direction, above = [], None, "", "", ""
    lines = text.split("\n")
    for i, line in enumerate(lines):
        m = re.match(r"^### (SC\d+) · (\S+) · ", line)
        if m:
            scene = Scene(m.group(1), m.group(2), i + 1, lines[i + 1], [])
            out.append(scene)
            continue
        if line.startswith("## "):
            scene = None
        m = re.match(r"^> \*\*([^*]+)\*\*", line)
        if m and not m.group(1).startswith("ACT "):
            role, direction, above = m.group(1), "", ""
            continue
        if line.startswith("> *("):
            direction, above = line[2:], ""
            continue
        m = _LINE.match(line)
        if m and scene:
            said, lid = m.groups()
            n = 0 if _skip(lid, said, direction) else spoken(above + said)
            scene.lines.append(Line(lid, role, n, direction.startswith("*(SUNG")))
            above = ""
        elif line.startswith("> ") and line[2] not in "[*":
            above += line[2:] + " "
        elif not line.startswith("> "):
            above = ""
    return out


def line_ids(scenes):
    """every line id; `a + b` is one line recorded twice, a note in brackets is not an id"""
    return [one for s in scenes for x in s.lines for one in re.sub(r" \(.*\)$", "", x.id).split(" + ")]


def _set_used(head, scene):
    used = sum(x.words for x in scene.lines if not x.sung)
    sung = sum(x.words for x in scene.lines if x.sung)
    tail = re.search(r"· used \d+(.*)`$", head).group(1)
    if sung:
        tail = " (+ %d sung)" % sung
    return re.sub(r"· used \d+.*`$", lambda m: "· used %d%s`" % (used, tail), head)


def _set_act(head, scenes):
    """the act's cap and used are the sums of its scenes"""
    for key in ("cap", "used"):
        n = sum(int(re.search(r"%s (\d+)" % key, s.head).group(1)) for s in scenes)
        head = re.sub(r"%s \d+" % key, "%s %d" % (key, n), head)
    return head


# the cast table's name -> the names over the lines
CAST = {"MAYOR GIGGS": ("MAYOR",), "NANA PUDDIN": ("NANA",), "PIP": ("PIP",), "FATHER FUZZ": ("FUZZ",),
        "BONEJANGLES": ("BONEJANGLES", "POSSESSED BONEJANGLES"), "CLINKER": ("CLINKER",), "DR. BLOOM": ("BLOOM",),
        "STEAMY": ("STEAMY",), "KEVIN": ("KEVIN",), "HATTIE HAHA": ("HATTIE",), "MISS LULLA": ("MISS LULLA",),
        "GURGLE": ("GURGLE",)}


def cast_lines(scenes):
    c = collections.Counter(one for s in scenes for x in s.lines for one in x.role.split(" / "))
    return {name: sum(c[r] for r in roles) for name, roles in CAST.items()}


def counted(text):
    """the script with every counted number put right: used, the act sums, the cast's lines"""
    lines = text.split("\n")
    for s in script_scenes(text):
        if " · used " in s.head:
            lines[s.at] = _set_used(s.head, s)
    text = "\n".join(lines)
    lines = text.split("\n")
    scenes = script_scenes(text)
    for i, line in enumerate(lines):
        m = re.match(r"^`%s · \S+ · \d+ beats? · SC(\d+)-SC(\d+) · cap " % RANGE, line)
        if m:
            lo, hi = int(m.group(3)), int(m.group(4))
            lines[i] = _set_act(line, [s for s in scenes if lo <= int(s.sc[2:]) <= hi])
    text = "\n".join(lines)
    for name, n in cast_lines(scenes).items():
        text = re.sub(r"^(\| \*\*%s\*\* .*?\| .*? \| )\d+" % re.escape(name), lambda m: m.group(1) + str(n), text,
                      count=1, flags=re.M)
    return text


def check_script(beats):
    r = Report(SCRIPT)
    text = SCRIPT.read_text(encoding="utf-8")
    scenes = script_scenes(text)
    r.expect("scenes, in the sheet's order", [s.beat for s in scenes],
             [b for b in beats if not b.startswith("MT-")])
    for s in scenes:
        a, e = beats[s.beat]
        want = (mmss(a), mmss(e), length(e - a))
        m = re.match(r"^`%s · (\d+:\d\d)" % RANGE, s.head)
        r.expect("%s (%s) scene line" % (s.sc, s.beat), m and m.groups(), want)
    talk = {s.sc: sum(x.words for x in s.lines if not x.sung) for s in scenes}
    cap = {s.sc: int(m.group(1)) for s in scenes for m in [re.search(r"· cap (\d+)", s.head)] if m}
    body = re.split(r"^### (SC\d+) · (\S+) · .*$", text, flags=re.M)
    for sc, beat, part in zip(body[1::3], body[2::3], body[3::3]):
        a, e = beats[beat]
        # no more words than the scene holds, and its timing note counts the words it has now
        if talk[sc] > cap.get(sc, talk[sc]):
            r.append("%s: %s: %d words, and the scene holds %d" % (paths.rel(SCRIPT), sc, talk[sc], cap[sc]))
        for x in re.findall(r"^\*\*Timing\.\*\*.*?(\d+) words?\b(?! a second)", part, re.M):
            r.expect(sc + " words in the timing note", int(x), talk[sc])
        for x in re.findall(r"^\*\*Timing\.\*\* %s · beat ([\d.]+) s" % RANGE, part, re.M):
            r.expect(sc + " timing note", x, (mmss(a), mmss(e), "%.1f" % (e - a)))
        for x in re.findall(r"^\*\*Timing\.\*\* ([\d.]+) s", part, re.M):
            r.expect(sc + " timing note", x, "10.0" if beat.startswith("EC") else "%.1f" % (e - a))
        # a layout never runs past its beat
        for x in re.findall(r"(?<![\d:.])(\d+\.\d) s\b", " ".join(re.findall(r"Layout: .*?(?:\*\*|$)", part, re.M))):
            if float(x) > e - a:
                r.append("%s: %s: a layout time of %s s in a beat of %d s" % (paths.rel(SCRIPT), sc, x, e - a))
    segs = segments(beats)
    want = [(mmss(s.start), mmss(s.end), length(s.end - s.start)) for s in segs]
    r.expect("the line under each segment's heading",
             re.findall(r"^## .+\n`(?:SC\d+-SC\d+ · )?%s · (\d+:\d\d)" % RANGE, text, re.M), want)
    r.expect("act outs", re.findall(r"^> \*\*ACT (?:OUT|END) \((\d\d:\d\d)\)\.\*\*", text, re.M),
             [mmss(s.end) for s in segs if s.id in "1234"])
    twice = [k for k, n in collections.Counter(line_ids(scenes)).items() if n > 1]
    r.expect("line ids used twice", twice, [])
    for i, (got, want) in enumerate(zip(text.split("\n"), counted(text).split("\n"))):
        r.expect("line %d, counted numbers (`show pages --fix` writes them)" % (i + 1), got, want)
    return r


# ---- the documents that repeat the rundown -----------------------------------------
def check_rundowns(beats):
    segs = segments(beats)
    out = []
    want = [(mmss(s.start), length(s.end - s.start)) for s in segs]
    for path in RUNDOWNS:
        r = Report(path)
        got = []
        for line in path.read_text(encoding="utf-8").split("\n"):
            m = (re.match(r"^\| (\d\d:\d\d) \| [^|]+ \| (\d+:\d\d) \|", line)
                 or re.match(r"^\| [^|]+ \| (\d\d:\d\d) \| (\d+:\d\d) \|", line))
            if m:
                got.append(m.groups())
        r.expect("rundown", got[:len(want)], want)
        out += r
    r = Report(OVERVIEW)
    acts = tuple(length(sum(s.secs)) for s in segs if s.id in "1234")
    r.expect("shape B, the pilot's acts", re.findall(
        r"acts of (\d:\d\d), (\d:\d\d), (\d:\d\d) and (\d:\d\d)", OVERVIEW.read_text(encoding="utf-8")), [acts])
    out += r
    r = Report(REBUILD)
    text = REBUILD.read_text(encoding="utf-8")
    for sc, beat, n in re.findall(r"^\| (SC\d+) (\d-\d\d|T-\d) [^|]*\| (\d+:\d\d) \|", text, re.M):
        r.expect("%s (%s)" % (sc, beat), n, length(beats[beat][1] - beats[beat][0]))
    r.expect("the acts' headings", re.findall(r"^### Act (?:One|Two|Three|Four) .*\((\d:\d\d)\)$", text, re.M),
             list(acts))
    return out + r


def check():
    beats = beat_table()
    return check_sheet(beats) + check_script(beats) + check_rundowns(beats)


def fix():
    """write the counted numbers into the script; returns how many lines changed"""
    text = SCRIPT.read_text(encoding="utf-8")
    new = counted(text)
    if new != text:
        SCRIPT.write_text(new, encoding="utf-8")
    return sum(a != b for a, b in zip(text.split("\n"), new.split("\n")))
