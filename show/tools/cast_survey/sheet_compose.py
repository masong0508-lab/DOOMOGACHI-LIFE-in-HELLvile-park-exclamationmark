#!/usr/bin/env python3
"""sheet_compose.py - put the castdump pictures on labelled reference sheets (survey tool).

READS   show/build/cast_models/build/look_model/sheets2/*.png   (castdump render ... 2)
        show/build/cast_models/cast_looks.json, roster.json
WRITES  show/build/cast_models/sheets_01_named_cast/*.png

Each cell is one castdump sheet: bust, figure, fighter back / side / front, two walk frames,
and the chibi facing down / left / right / up. Every pixel comes from the game's renderer.

    show/build/venv/bin/python -B show/build/cast_models/tools/sheet_compose.py
"""
import json
import os
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.abspath(os.path.join(HERE, ".."))
SRC = os.path.join(OUT, "build", "look_model", "sheets2")
DST = os.path.join(OUT, "sheets_01_named_cast")
LAB = 13
BG = (255, 248, 228)
INK = (36, 36, 52)


def cell(png, label):
    im = Image.open(os.path.join(SRC, png)).convert("RGB")
    c = Image.new("RGB", (im.width, im.height + LAB), BG)
    c.paste(im, (0, LAB))
    d = ImageDraw.Draw(c)
    d.rectangle([0, 0, im.width - 1, LAB - 1], fill=(232, 216, 255))
    d.text((3, 1), label, fill=INK)
    return c


def grid(cells, cols, path):
    w, h = cells[0].size
    rows = (len(cells) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * w + (cols - 1) * 2, rows * h + (rows - 1) * 2), (140, 136, 156))
    for i, c in enumerate(cells):
        sheet.paste(c, ((i % cols) * (w + 2), (i // cols) * (h + 2)))
    sheet.save(path)
    return path


def main():
    os.makedirs(DST, exist_ok=True)
    with open(os.path.join(OUT, "cast_looks.json")) as f:
        cast = json.load(f)
    chars = cast["chars"]
    written = []

    def lab_show(cid):
        c = chars[cid]
        v = c["values"]
        return "SHOW %s (%s) %s %s%s" % (c["name"] or cid, cid, v["species"], c["age"],
                                         " KID" if "KID" in c["tags"] else "")

    def lab_game(cid):
        c = chars[cid]
        return "GAME roster %d %s: %s, %s, drawn at stage %s" % (
            c["roster"], c["roster_name"], c["roster_job"], c["roster_pronoun"].lower(), c["roster_life_stage"])

    # 1. game record next to the show look, for every named character that is a roster citizen
    pairs = [cid for cid in chars if chars[cid].get("roster") is not None and "values" in chars[cid]]
    cells = []
    for cid in pairs:
        cells.append(cell("game_%s_r%d.png" % (cid, chars[cid]["roster"]), lab_game(cid)))
        cells.append(cell("show_%s.png" % cid, lab_show(cid)))
    half = (len(pairs) + 1) // 2 * 2
    written.append(grid(cells[:half], 2, os.path.join(DST, "game_vs_show_1.png")))
    written.append(grid(cells[half:], 2, os.path.join(DST, "game_vs_show_2.png")))

    # 2. the lead: three Sunnys in data (the game's hero preset, the show look) and the game's other heroes
    cells = [cell("game_hero_sunny.png", "GAME hero preset SUNNY (hero.c, seed 0x5A44): she, bunnykin"),
             cell("show_sunny.png", "SHOW look sunny (looks/cast.shw:22): they, bunnykin, adult"),
             cell("game_hero_marvin.png", "GAME hero preset MARVIN (hero.c, seed 0x4D41): he, foxkin"),
             cell("game_hero_ember.png", "GAME co-op hero EMBER: she, imp, The Hearth Imp"),
             cell("game_hero_rook.png", "GAME co-op hero ROOK: he, owlkin, The Night Watch"),
             cell("game_hero_wick.png", "GAME co-op hero WICK: they, mothkin, The Lantern Moth")]
    written.append(grid(cells, 2, os.path.join(DST, "heroes.png")))

    # 3. show-only looks (no roster citizen): Kevin, the pet, demons, inserts, the storybook
    only = [cid for cid in chars if chars[cid].get("roster") is None and "values" in chars[cid] and cid != "sunny"]
    cells = [cell("show_%s.png" % cid, lab_show(cid)) for cid in only]
    cells.append(cell("show_bonejangles_possessed.png", "SHOW bonejangles, status RES_POSSESSED (a state, never a look)"))
    written.append(grid(cells, 2, os.path.join(DST, "show_only_looks.png")))

    # 4. the storybook crowd kids (KID, background)
    cells = [cell("show_sb_bunny_%d.png" % i, "SHOW sb_bunny_%d: child KID, crayon register" % i) for i in range(1, 7)]
    cells += [cell("show_sb_imp_%d.png" % i, "SHOW sb_imp_%d: child KID, crayon register" % i) for i in range(1, 7)]
    written.append(grid(cells, 2, os.path.join(DST, "storybook_kids.png")))

    # 5. the pet engine's forms
    p = os.path.join(OUT, "build", "look_model", "sheets", "pets.png")
    if os.path.exists(p):
        im = Image.open(p).convert("RGB")
        c = Image.new("RGB", (im.width, im.height + 2 * LAB), BG)
        c.paste(im, (0, 2 * LAB))
        d = ImageDraw.Draw(c)
        d.text((3, 1), "GAME pet_render(): egg | 0 Mochiblob 1 Puffling 2 Sprinkle 3 Cupcakeling | 4 Halopup 5 Seraphuff 6 Choirbun "
                       "7 Archangelo | 8 Scruffle 9 Grumblin 10 Feralfloof 11 Wildbeastie | 12 Impkin 13 Hornlet "
                       "14 Hellmuffin 15 Demogorgoo | ghost", fill=INK)
        d.text((3, LAB + 1), "row 1 idle, row 2 happy. 32x32 LCD dots at 3x. Lines: CUTE, ANGEL, FERAL, DEMON; stages baby, child, teen, adult.",
               fill=INK)
        c.save(os.path.join(DST, "pet_forms.png"))
        written.append(os.path.join(DST, "pet_forms.png"))
    for w in written:
        im = Image.open(w)
        print(w, im.size)
    return 0


if __name__ == "__main__":
    sys.exit(main())
