"""Write the shared district pad journeys using Dreamcast's Y preview key."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "sequel/slice"))
from district_plan_checks import plan_route, restart_route


def main(build):
    folder = build / "district-scripts"
    folder.mkdir(exist_ok=True)
    header = "wait 2\nexpect-log Hoof: title load=1\npress A\n"
    for plan in ("bulk", "shift", "learn", "personal", "outing"):
        # The existing cancellation checkpoint is at home as Jules, before
        # any practice. Switching is ordinary controller input, not a patch.
        body = ("press L\n" if plan == "bulk" else "") + plan_route(plan)
        (folder / f"{plan}.txt").write_text(header + body.replace("press SELECT", "press Y"))
    for branch, plan in (("market", "shift"), ("household", "outing")):
        (folder / f"{branch}-restart.txt").write_text(header + restart_route(plan))


if __name__ == "__main__":
    main(Path(sys.argv[1]))
