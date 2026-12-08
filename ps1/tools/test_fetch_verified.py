#!/usr/bin/env python3
"""Exercise the archive downloader against real HTTP responses and cache bytes."""
import hashlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import subprocess
import tempfile
import threading
import unittest


SCRIPT = Path(os.environ.get("FETCH_VERIFIED_SCRIPT",
                             Path(__file__).with_name("fetch_verified.sh")))
PAYLOAD = b"pinned emulator fixture\x00\xff\x10"
DIGEST = hashlib.sha256(PAYLOAD).hexdigest()


class ArchiveHandler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        self.server.requests += 1
        if self.server.failures:
            self.server.failures -= 1
            self.send_error(404, "temporary CDN miss")
            return
        data = self.server.payload
        self.send_response(200)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)


class VerifiedFetchTests(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.target = Path(self.folder.name) / "archives with spaces" / "redux.zip"
        self.target.parent.mkdir()
        self.server = ThreadingHTTPServer(("127.0.0.1", 0), ArchiveHandler)
        self.server.requests = 0
        self.server.failures = 0
        self.server.payload = PAYLOAD
        thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        thread.start()
        self.addCleanup(thread.join)
        self.addCleanup(self.server.server_close)
        self.addCleanup(self.server.shutdown)
        self.url = f"http://127.0.0.1:{self.server.server_port}/redux.zip"

    def fetch(self):
        return subprocess.run(["sh", str(SCRIPT), self.url, DIGEST, str(self.target)],
                              text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                              timeout=30, env=dict(os.environ, NO_PROXY="127.0.0.1",
                                                   no_proxy="127.0.0.1"))

    def test_recovers_after_temporary_404_without_changing_pinned_bytes(self):
        self.server.failures = 1
        result = self.fetch()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.target.read_bytes(), PAYLOAD)
        self.assertEqual(self.server.requests, 2)

    def test_verified_cache_remains_usable_when_server_is_unavailable(self):
        self.target.write_bytes(PAYLOAD)
        self.server.failures = 100
        result = self.fetch()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.target.read_bytes(), PAYLOAD)
        self.assertEqual(self.server.requests, 0)

    def test_wrong_download_hash_never_enters_cache(self):
        self.server.payload = b"different emulator"
        result = self.fetch()
        self.assertEqual(result.returncode, 1)
        self.assertFalse(self.target.exists())
        self.assertEqual(list(self.target.parent.iterdir()), [])
        self.assertEqual(self.server.requests, 1)

    def test_corrupt_cache_is_rejected_before_use(self):
        self.target.write_bytes(b"damaged archive")
        result = self.fetch()
        self.assertEqual(result.returncode, 1)
        self.assertEqual(self.target.read_bytes(), b"damaged archive")
        self.assertEqual(self.server.requests, 0)

    def test_persistent_404_stops_after_five_attempts_without_cache(self):
        self.server.failures = 100
        result = self.fetch()
        # Only a transport failure may select the same-source build fallback.
        # A corrupt download/cache above must never be mistaken for one.
        self.assertEqual(result.returncode, 75)
        self.assertEqual(self.server.requests, 5)
        self.assertEqual(list(self.target.parent.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
