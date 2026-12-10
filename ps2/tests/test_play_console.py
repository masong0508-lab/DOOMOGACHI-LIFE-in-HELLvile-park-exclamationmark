"""Guest log observations cannot borrow stale or host-output measurements."""
import hashlib
from pathlib import Path
import sys
import tempfile
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from play_capture import ConsoleTail, collect_guest_console


class PlayConsoleTests(unittest.TestCase):
    def test_only_complete_guest_records_get_delivery_times(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ps2_stdout.txt"
            tail = ConsoleTail(path, time.monotonic())
            tail.poll()
            self.assertEqual(tail.observations, [])
            path.write_bytes(b"PS2 boot\nPS2_CADENCE window=1")
            tail.poll()
            self.assertEqual(tail.observations, [])
            with path.open("ab") as output:
                output.write(b" mode=480p\r\nPS2_FRAME_HEARTBEAT tick=1\n")
            tail.poll()
            self.assertEqual([o["line"] for o in tail.observations],
                             ["PS2_CADENCE window=1 mode=480p", "PS2_FRAME_HEARTBEAT tick=1"])
            self.assertTrue(all(o["host_observed_seconds"] >= 0 for o in tail.observations))
            tail.poll()
            self.assertEqual(len(tail.observations), 2)
            path.write_bytes(b"new boot\n")
            with self.assertRaisesRegex(RuntimeError, "truncated"):
                tail.poll()

    def test_collection_is_one_immutable_snapshot_and_excludes_host_log(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            data, out = root / "data", root / "out"
            data.mkdir()
            out.mkdir()
            (out / "emulator.log").write_text("PS2_FRAME_HEARTBEAT tick=999\n")
            console, files = collect_guest_console(data, out)
            self.assertEqual(console, "")
            self.assertFalse(files["ps2_stdout.txt"]["present"])
            payload = b"PS2_FRAME_HEARTBEAT tick=1\n"
            (data / "ps2_stdout.txt").write_bytes(payload)
            console, files = collect_guest_console(data, out)
            (data / "ps2_stdout.txt").write_bytes(payload + b"late record\n")
            self.assertEqual(console.encode(), payload)
            self.assertEqual((out / "ps2_stdout.txt").read_bytes(), payload)
            self.assertEqual(files["ps2_stdout.txt"]["sha256"], hashlib.sha256(payload).hexdigest())
            self.assertEqual(files["ps2_stdout.txt"]["bytes"], len(payload))


if __name__ == "__main__":
    unittest.main()
