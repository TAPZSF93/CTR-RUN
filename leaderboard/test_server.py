import io
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import tempfile
import unittest

from server import DailyBoard


class DailyTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.db = Path(self.temp.name) / "board.sqlite3"
        self.now = 86400 * 20000 + 86399
        self.app = DailyBoard(self.db, lambda: self.now)
        self.day, self.seed, _ = self.board()[0].split()

    def board(self):
        return self.app.handle("GET", "/v1/daily", "")[1].splitlines()

    def start(self):
        status, body = self.app.handle("POST", "/v1/start", self.day)
        self.assertEqual(status, "200 OK")
        header, ticket = body.splitlines()
        self.assertEqual(header, self.board()[0])
        return ticket

    def post(self, ticket, row="ABC 2 3 90000"):
        return self.app.handle("POST", "/v1/score", f"{self.day} {ticket} {row}")[0]

    def test_midnight(self):
        ticket = self.start()
        self.assertEqual(self.post(ticket), "200 OK")
        self.assertTrue(self.board()[0].endswith(" 1"))
        self.now += 1
        newday, seed, ttl = self.board()[0].split()
        self.assertNotEqual(seed, self.seed)
        self.assertNotEqual(newday, self.day)
        self.assertEqual(ttl, "86400")
        self.assertEqual(self.board()[1:], ["END"])
        self.assertEqual(self.post(ticket), "409 Conflict")
        self.assertEqual(self.app.handle("POST", "/v1/start", self.day)[0], "409 Conflict")
        self.day = newday
        self.assertEqual(self.post(ticket), "403 Forbidden")
        self.assertEqual(self.post(self.start()), "200 OK")

    def test_ranking_and_stable_ties(self):
        for wins in range(1, 13):
            self.assertEqual(self.post(self.start(), f"AAA 0 {wins} 4000"), "200 OK")
        self.post(self.start(), "TIE 0 12 4000")
        self.post(self.start(), "WIN 0 12 3980")
        rows = self.board()[1:-1]
        self.assertEqual(len(rows), 10)
        self.assertEqual(rows[:3], ["WIN 0 12 3980", "AAA 0 12 4000", "TIE 0 12 4000"])
        self.assertEqual(rows[-1], "AAA 0 5 4000")

    def test_concurrent_retries_and_restart(self):
        token = self.start()
        with ThreadPoolExecutor(6) as pool:
            self.assertEqual(list(pool.map(self.post, [token] * 12)), ["200 OK"] * 12)
        other = self.start()
        self.app = DailyBoard(self.db, lambda: self.now)
        self.assertEqual(self.post(token, "BAD 4 300 4000"), "200 OK")
        self.assertEqual(self.board()[1:], ["ABC 2 3 90000", "END"])
        self.assertEqual(self.post(other), "200 OK")
        self.assertEqual(len(self.board()), 4)

    def test_reject_invalid_data(self):
        token = self.start()
        self.assertEqual(self.post("0" * 96), "403 Forbidden")
        for row in ["ABC 15 1 5000", "aBC 2 1 40", "ABC 0 0 12", "ABC 0 1 0", "ABC 0 1 86500000"]:
            self.assertEqual(self.post(token, row), "400 Bad Request")
        self.assertEqual(self.board()[1:], ["END"])
        for data, expected in [(b"x" * 257, "413"), (b"\xff", "400")]:
            codes = []
            self.app({"REQUEST_METHOD": "POST", "PATH_INFO": "/v1/score", "wsgi.input": io.BytesIO(data),
                      "CONTENT_LENGTH": str(len(data))}, lambda status, headers: codes.append(status))
            self.assertTrue(codes[0].startswith(expected))


if __name__ == "__main__":
    unittest.main()
