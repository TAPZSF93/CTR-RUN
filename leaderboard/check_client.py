"""Launch two separate Windows clients against a disposable HTTP leaderboard."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
from wsgiref.simple_server import make_server

from server import DailyBoard


def verify(executable):
    env = os.environ.copy()
    env.pop("CTR_RUN_DAILY_URL", None)
    with tempfile.TemporaryDirectory() as directory:
        config = Path(directory, "ctr-run-server.txt")
        def client(mode):
            subprocess.run([executable, mode], cwd=directory, env=env, check=True, timeout=30)

        client("invalid")
        config.write_text("http://leaderboard.example", encoding="ascii")
        client("invalid")
        app = DailyBoard(Path(directory, "daily.sqlite3"), lambda: 1796256000)
        with make_server("127.0.0.1", 0, app) as server:
            config.write_text(f"http://127.0.0.1:{server.server_port}\n", encoding="utf-8-sig")
            thread = threading.Thread(target=server.serve_forever)
            thread.start()
            try:
                client("post")
                client("read")
                def invalid_board(environ, respond):
                    respond("200 OK", [("Content-Type", "text/plain")])
                    return [b"2026-12-03 128 3600\nAAA 99 1 123\nEND\n"]
                server.set_app(invalid_board)
                client("unavailable")
            finally:
                server.shutdown()
                thread.join()
        client("unavailable")


if __name__ == "__main__":
    verify(Path(sys.argv[1]).resolve())
