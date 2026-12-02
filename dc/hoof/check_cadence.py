"""Verify the shipping CDI's moving park pixels against the Dreamcast VBlank IRQ."""
import csv
from itertools import groupby
import sys


def main(path):
    with open(path, newline="") as trace:
        groups = groupby(csv.DictReader(trace), key=lambda row: int(row["buttons"]))
        frames = changed = ticks = directions = 0
        passed = True
        for buttons, records in groups:
            moves = list(records)
            if buttons not in (16, 32, 64, 128) or len(moves) < 10:
                continue
            # Maple polls and the PVR queue can still carry the preceding input
            # around a direction change. Measure the held movement between them.
            steady = moves[5:-3]
            first, last = steady[0], steady[-1]
            blanks = int(last["vblanks"]) - int(first["vblanks"])
            updates = int(last["ticks"]) - int(first["ticks"])
            distinct = sum(a["field_hash"] != b["field_hash"] for a, b in zip(steady, steady[1:]))
            print(f"pad {buttons:3}: {distinct}/{blanks} refreshes changed, {updates} logic ticks")
            if blanks <= 0 or distinct < .97 * blanks:
                passed = False
            frames += blanks
            changed += distinct
            ticks += updates
            directions |= buttons
    if directions != 240 or frames < 1200 or not .49 <= ticks / frames <= .51:
        raise SystemExit("incomplete controller route or incorrect simulation clock")
    print(f"{changed}/{frames} refreshes changed, {ticks} logic ticks")
    if not passed:
        raise SystemExit("perspective movement fell below 97% of display refresh")


if __name__ == "__main__":
    main(sys.argv[1])
