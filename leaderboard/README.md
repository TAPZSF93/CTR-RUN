# Host the CTR Run daily leaderboard

Everyone who connects to your host sees the same seed and top ten. At **00:00 UTC**, the server opens an empty board with a new seed. Its clock controls the cutoff. Keep the host clock synchronized.

## Put the board online

1. On a host with Docker and Docker Compose, copy this directory into its own folder. The server can run independently of the game and its disc assets.
2. Point a DNS name you control at the host. Allow inbound TCP ports 80 and 443 and forward them to the host if it sits behind a router. Set any published IPv6 record to a working IPv6 address for the same host.
3. In the folder with `compose.yaml`, create a file named `.env` with one line. Replace the example domain with yours.

   ```dotenv
   CTR_RUN_DOMAIN=ctr.example.com
   ```

4. Start the services.

   ```sh
   docker compose up -d --build
   docker compose ps
   ```

5. Open `https://ctr.example.com/v1/daily` using your own hostname. The first line shows the UTC date, seed and seconds remaining. An empty board ends with `END`. If the page is unavailable, run `docker compose logs https board` and check DNS and port forwarding.
6. Create **ctr-run-server.txt** beside **ctr-run.exe** in the Windows build you give testers. Put just your public HTTPS origin on the first line, for example `https://ctr.example.com`. Everyone must use the same host and game build. Each separately hosted server has its own scores.

The supplied Caddy configuration provisions and renews HTTPS. Waitress serves the Python application on the internal Compose network. Keep the named volumes when updating or restarting. The `scores` volume holds the SQLite database and signing key, and `certificates` holds Caddy's TLS state. Back up those volumes privately. [Caddy HTTPS requirements](https://caddyserver.com/docs/automatic-https) · [Waitress runner](https://docs.pylonsproject.org/projects/waitress/en/stable/runner.html)

## Try it on one PC

With Python 3.10 or newer installed, open a terminal in this folder and run:

```powershell
py -3 server.py --port 8787
```

Keep that terminal open and put `http://127.0.0.1:8787` in `ctr-run-server.txt` beside the game. This address reaches the server on the same computer. For remote testers, distribute your public HTTPS origin. The optional `CTR_RUN_DAILY_URL` environment variable overrides the file.

## Play and score

Open **CTR Run → Daily Run** to see the date, seed and top ten. Confirm to enter character select, or press **Select / Create** to refresh the board. Everyone gets the same tracks and scheduled events for each race number, including after shop rerolls. Racers, engines and upgrades are still player choices.

Daily attempts run in one session. Win at least one race, finish the run, then enter three initials and confirm to post before midnight UTC. You can retry a failed connection from that screen. The server accepts one score per issued attempt. More wins rank higher, followed by less total time spent on winning races. Exact ties keep submission order. Players may make multiple attempts.

The Windows client sends the attempt ticket, three initials, finishing racer, win count and cumulative winning time. Scores are client-reported. The ticket prevents duplicate submissions for a run. Regular runs, local high scores and Adventure saves stay on the player’s computer.

## Check the service

Run the service tests from this folder:

```sh
python -m unittest discover -v
```

From the source tree on Windows, the CMake tests `ctr_daily_server` and `ctr_daily_http` cover midnight rollover and the native HTTP client. The latter starts an isolated loopback server and launches separate submitting and viewing clients.
