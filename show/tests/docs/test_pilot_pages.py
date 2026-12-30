"""show/tests/docs/test_pilot_pages.py - the pilot's pages agree with each other.

    python3 -m pytest show/tests/docs/test_pilot_pages.py

The headings of docs/show/PILOT_BEATSHEET.md are the only source of time. The
sheet's own tables, the script and the documents that repeat the rundown have to
agree with them, and the script's word counts have to be the counts of its text.
`show/tools/show pages --fix` writes the counts.
"""
import os
import re
import sys

import pytest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools"))

from showtk import pages  # noqa: E402


def _none(wrong):
    assert not wrong, "\n" + "\n".join(wrong)


def test_the_beat_sheet_agrees_with_its_own_headings():
    _none(pages.check_sheet(pages.beat_table()))


def test_the_script_follows_the_beat_sheet():
    _none(pages.check_script(pages.beat_table()))


def test_the_other_documents_repeat_the_same_rundown():
    _none(pages.check_rundowns(pages.beat_table()))


def test_only_spoken_words_are_counted():
    assert pages.spoken("Welcome to HaHaland, where.{..}.{..}.") == 4
    assert pages.spoken("{d}We don't talk about the other side.") == 7
    assert pages.spoken("(laughter)") == 0
    assert pages.spoken("...Hee. Hee.") == 2


def test_a_scene_with_too_many_words_is_reported(tmp_path, monkeypatch):
    text = pages.SCRIPT.read_text(encoding="utf-8")
    old = "> On my stall. I'll get it. <!-- a2_07_nana_05 -->"
    assert text.count(old) == 1
    longer = tmp_path / "script.md"
    longer.write_text(text.replace(old, old.replace("I'll get it.", "I'll go over there and get it.")), encoding="utf-8")
    monkeypatch.setattr(pages, "SCRIPT", longer)
    wrong = pages.check_script(pages.beat_table())
    assert any("SC36: 63 words, and the scene holds 59" in w for w in wrong)
    assert any("SC36 words in the timing note" in w for w in wrong)


def test_a_page_that_disagrees_is_reported():
    beats = pages.beat_table()
    a, e = beats["1-05"]
    beats["1-05"] = (a, e + 1)                      # one second longer than the sheet says
    wrong = pages.check_script(beats) + pages.check_rundowns(beats)
    assert any("SC18 (1-05) scene line" in w for w in wrong)
    assert len(pages.check_sheet(beats)) > 0


def test_the_episode_that_is_already_cut_keeps_its_own_times():
    """October's pilot is timed by show/ep101/rundown.shw. A newer sheet must not move its music."""
    pytest.importorskip("soundfile")
    from showtk.music import audiopaths, spotting

    text = (audiopaths.episode_dir("ep101") / "rundown.shw").read_text(encoding="utf-8")
    own = [(b, int(n)) for b, n in re.findall(r"^\s*beat\s+(\S+)\s+len=(\d+)", text, re.M)]
    assert len(own) == 60
    assert [(b, n) for b, _, n in spotting.rundown("ep101")] == own
