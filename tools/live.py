"""Shows the simulator with the real planes that are flying right now.

Run:  python tools/live.py                   around Dubai airport
      python tools/live.py 51.47 -0.45       around another place
Then open http://localhost:8129

Browsers aren't allowed to read adsb.fi directly, so this passes the data on.
It only listens to your own computer.
"""
import http.server, json, os, re, sys, time, urllib.error, urllib.request

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "simulator")
LAT, LON = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (25.2532, 55.3657)
last = [0.0, b""]


def get(url):
    req = urllib.request.Request(url, headers={"User-Agent": "esp32-desk-flight-radar"})
    with urllib.request.urlopen(req, timeout=10) as r:
        return r.read()


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **k):
        super().__init__(*a, directory=ROOT, **k)

    def do_GET(self):
        route = re.fullmatch(r"/live/route/([A-Z0-9]{2,8})", self.path)
        try:
            if self.path == "/live/place":
                body = json.dumps({"lat": LAT, "lon": LON}).encode()
            elif self.path == "/live/flights":
                if time.time() - last[0] > 8:      # never ask more often than the gadget does
                    last[:] = time.time(), get(f"https://opendata.adsb.fi/api/v3/lat/{LAT:.4f}/lon/{LON:.4f}/dist/44")
                body = last[1]
            elif route:
                body = get(f"https://api.adsbdb.com/v0/callsign/{route[1]}")
            else:
                return super().do_GET()
        except (urllib.error.URLError, TimeoutError) as e:
            return self.send_error(502, f"No answer: {e}"[:80])
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *a):
        pass


print("Open http://localhost:8129  (Ctrl+C stops it)")
http.server.ThreadingHTTPServer(("127.0.0.1", 8129), Handler).serve_forever()
