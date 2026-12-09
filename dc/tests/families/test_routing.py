"""Exercise the real family dispatcher with a small controller-runner stand-in."""
from collections import Counter
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class FamilyRoutingTest(unittest.TestCase):
    def test_override_keeps_two_fresh_runs_per_unique_route(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            here = root / "dc/tests/families"
            here.mkdir(parents=True)
            dispatcher = here / "run_flycast.sh"
            shutil.copyfile(Path(__file__).with_name("run_flycast.sh"), dispatcher)
            for name in (
                "core/tests/scripts/creator_base.txt",
                "core/tests/scripts/creator_gba_chords.txt",
                "dc/tests/families/scripts/creator_gba_chords.txt",
                "dc/tests/families/scripts/dc_only.txt",
            ):
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("# route fixture\n")
            runner = root / "record_runner.py"
            runner.write_text("""#!/usr/bin/env python3
import json
import os
from pathlib import Path
import sys
args = sys.argv[1:]
root = Path(os.environ['ROUTE_FIXTURE_ROOT'])
script = Path(args[args.index('--script') + 1])
run = Path(args[args.index('--run-dir') + 1])
shots = Path(args[args.index('--shots') + 1])
with (root / 'calls.jsonl').open('a') as stream:
    stream.write(json.dumps({'script': str(script.relative_to(root)),
        'run': str(run.relative_to(root)), 'fresh': '--fresh' in args}) + '\\n')
shots.mkdir(parents=True, exist_ok=True)
(shots / 'fixture.png').write_bytes(b'deterministic route fixture')
print('dcrun: work over 33333 us on 0 of 1 ticks; worst 1 us')
print('dcrun: 1 video frames, 1 ticks, 0 failures')
""")
            runner.chmod(0o755)
            result = subprocess.run(
                ["sh", str(dispatcher), "flycast", str(runner), "disc", "symbols", str(root / "shots")],
                env={**os.environ, "FAMILY_GLOBS": "creator*.txt", "ROUTE_FIXTURE_ROOT": str(root)},
                text=True, capture_output=True, timeout=30,
            )
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            calls = [json.loads(line) for line in (root / "calls.jsonl").read_text().splitlines()]
            expected = {
                "core/tests/scripts/creator_base.txt": 2,
                "dc/tests/families/scripts/creator_gba_chords.txt": 2,
                "dc/tests/families/scripts/dc_only.txt": 2,
            }
            self.assertEqual(dict(Counter(call["script"] for call in calls)), expected)
            self.assertEqual([Path(call["script"]).stem for call in calls],
                             ["creator_base", "creator_base", "creator_gba_chords",
                              "creator_gba_chords", "dc_only", "dc_only"])
            self.assertTrue(all(call["fresh"] for call in calls))
            self.assertEqual(len({call["run"] for call in calls}), 6)
            summary = (root / "shots/summary.txt").read_text().splitlines()
            self.assertEqual(len(summary), 3)
            self.assertTrue(all(": pass (runs 0 0)" in line for line in summary))


if __name__ == "__main__":
    unittest.main()
