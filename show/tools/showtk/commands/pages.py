"""show pages - do the pilot's pages agree with each other? (showtk/pages.py)

    show pages [--fix]

Compares every document that repeats the pilot's times with the headings of
docs/show/PILOT_BEATSHEET.md, every word count in the script with its text, and
every scene's words with the most its length holds (cap).
--fix first writes the counted numbers (used, the act sums, the cast's lines)
into the script; times are never changed by a tool.
"""


def _run(a):
    from .. import pages
    if a.fix:
        print("show pages: %d lines of the script counted again" % pages.fix())
    wrong = pages.check()
    for w in wrong:
        print(w)
    print("show pages: %s" % ("%d things disagree" % len(wrong) if wrong else "every page agrees"))
    return 1 if wrong else 0


def register(sub):
    p = sub.add_parser("pages", help="check that the pilot's script, beat sheet and road maps agree")
    p.add_argument("--fix", action="store_true", help="write the counted words and lines into the script first")
    p.set_defaults(func=_run)
