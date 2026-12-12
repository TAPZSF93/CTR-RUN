"""CTR Run daily leaderboard. The protocol is ASCII and versioned by its URL."""

import argparse
from contextlib import closing
from datetime import datetime, timezone
import hashlib
import hmac
import os
import re
import secrets
import sqlite3
import time
from wsgiref.simple_server import make_server


class DailyBoard:
    def __init__(self, database, clock=time.time):
        self.database = database
        self.clock = clock
        with closing(self.connect()) as db, db:
            db.execute("PRAGMA journal_mode=WAL")
            db.execute("CREATE TABLE IF NOT EXISTS settings (id INTEGER PRIMARY KEY, key BLOB NOT NULL)")
            db.execute("INSERT OR IGNORE INTO settings VALUES (1, ?)", (secrets.token_bytes(32),))
            self.key = db.execute("SELECT key FROM settings WHERE id=1").fetchone()[0]
            db.execute("""CREATE TABLE IF NOT EXISTS scores (
                id INTEGER PRIMARY KEY, day TEXT NOT NULL, nonce TEXT NOT NULL UNIQUE,
                initials TEXT NOT NULL, racer INTEGER NOT NULL, wins INTEGER NOT NULL, ms INTEGER NOT NULL)""")
            db.execute("CREATE INDEX IF NOT EXISTS ranking ON scores(day, wins DESC, ms, id)")

    def connect(self):
        return sqlite3.connect(self.database, timeout=5)

    def signature(self, day, nonce):
        return hmac.digest(self.key, f"{day}/{nonce}".encode("ascii"), "sha256").hex()

    def handle(self, method, path, body):
        now = int(self.clock())
        day = datetime.fromtimestamp(now, timezone.utc).date().isoformat()
        # Odd multiplier gives distinct seeds on successive UTC days, including wraparound.
        seed = ((now // 86400) * 2654435761 + 1013904223) & 0xffffffff
        header = f"{day} {seed} {86400 - now % 86400}\n"
        if (method, path) == ("POST", "/v1/start"):
            if body != day:
                return "409 Conflict", "Day expired\n"
            nonce = secrets.token_hex(16)
            return "200 OK", header + nonce + self.signature(day, nonce) + "\n"
        submit = (method, path) == ("POST", "/v1/score")
        if not submit and (method, path, body) != ("GET", "/v1/daily", ""):
            return "404 Not Found", "Unknown request\n"

        with closing(self.connect()) as db, db:
            if submit:
                match = re.fullmatch(
                    r"(\d{4}-\d{2}-\d{2}) ([0-9a-f]{32})([0-9a-f]{64}) ([A-Z]{3}) "
                    r"([0-9]{1,2}) ([0-9]{1,10}) ([0-9]{1,15})", body, re.ASCII)
                if not match:
                    return "400 Bad Request", "Invalid score\n"
                issued, nonce, signature, initials, racer, wins, ms = match.groups()
                if issued != day:
                    return "409 Conflict", "Day expired\n"
                if not hmac.compare_digest(signature, self.signature(issued, nonce)):
                    return "403 Forbidden", "Invalid attempt\n"
                racer, wins, ms = int(racer), int(wins), int(ms)
                if racer > 14 or not 1 <= wins <= 0xffffffff or not 1 <= ms <= 86400000:
                    return "400 Bad Request", "Score outside daily limits\n"
                # An identical retry after a lost response cannot create or replace an entry.
                db.execute("DELETE FROM scores WHERE day < ?", (day,))
                db.execute("INSERT OR IGNORE INTO scores(day,nonce,initials,racer,wins,ms) VALUES (?,?,?,?,?,?)",
                           (day, nonce, initials, racer, wins, ms))
            rows = db.execute("SELECT initials,racer,wins,ms FROM scores WHERE day=? "
                              "ORDER BY wins DESC, ms, id LIMIT 10", (day,))
            return "200 OK", header + "".join(f"{i} {r} {w} {m}\n" for i, r, w, m in rows) + "END\n"

    def __call__(self, environ, start_response):
        try:
            length = int(environ.get("CONTENT_LENGTH") or 0)
            if not 0 <= length <= 256:
                status, body = "413 Content Too Large", "Request too large\n"
            else:
                data = environ["wsgi.input"].read(length).decode("ascii")
                status, body = self.handle(environ["REQUEST_METHOD"], environ["PATH_INFO"], data)
        except (ValueError, UnicodeError):
            status, body = "400 Bad Request", "Invalid request\n"
        except sqlite3.Error:
            status, body = "503 Service Unavailable", "Database unavailable\n"
        payload = body.encode("ascii")
        start_response(status, [("Content-Type", "text/plain; charset=us-ascii"),
                                ("Content-Length", str(len(payload))), ("Cache-Control", "no-store")])
        return [payload]


def create_app():
    return DailyBoard(os.environ.get("CTR_RUN_DB", "daily.sqlite3"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Start a local CTR Run daily leaderboard")
    parser.add_argument("--port", type=int, default=8787)
    parser.add_argument("--db", default="daily.sqlite3")
    args = parser.parse_args()
    with make_server("127.0.0.1", args.port, DailyBoard(args.db)) as server:
        print(f"Daily leaderboard listening on http://127.0.0.1:{server.server_port}", flush=True)
        server.serve_forever()
