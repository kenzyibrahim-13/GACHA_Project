"""
GACHA-OPT local server (Member 4 - integration).
Serves the web dashboard and forwards /api/<command> requests to the C++ engine.
Uses only the Python standard library - no pip install needed.

    python server.py      ->  open http://localhost:8000
"""
import json
import os
import subprocess
import sys
import webbrowser
from http.server import HTTPServer, SimpleHTTPRequestHandler
from urllib.parse import urlparse

ROOT = os.path.dirname(os.path.abspath(__file__))
WEB_DIR = os.path.join(ROOT, "web")
ENGINE = os.path.join(ROOT, "build", "gacha_engine.exe" if os.name == "nt" else "gacha_engine")
ALLOWED = {"dp", "multi", "wish", "simulate", "knapsack", "bench"}
PORT = 8000


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=WEB_DIR, **kwargs)

    def do_POST(self):
        cmd = urlparse(self.path).path.replace("/api/", "", 1)
        if cmd not in ALLOWED:
            return self.reply(404, {"ok": False, "error": "unknown command"})
        try:
            length = int(self.headers.get("Content-Length", 0))
            body = json.loads(self.rfile.read(length) or b"{}")
            args = [str(a) for a in body.get("args", [])]
            out = subprocess.run([ENGINE, cmd] + args, capture_output=True, text=True, timeout=30)
            self.reply(200, json.loads(out.stdout))
        except FileNotFoundError:
            self.reply(500, {"ok": False, "error": "engine not built - run build.bat / build.sh first"})
        except Exception as e:  # bad JSON, timeout, ...
            self.reply(500, {"ok": False, "error": str(e)})

    def reply(self, status, data):
        raw = json.dumps(data).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    def log_message(self, fmt, *args):  # keep the console quiet
        pass


if __name__ == "__main__":
    if not os.path.exists(ENGINE):
        print("Engine not found at", ENGINE, "- run build.bat (Windows) or ./build.sh (Mac/Linux) first.")
        sys.exit(1)
    url = f"http://localhost:{PORT}"
    print(f"GACHA-OPT running at {url}  (Ctrl+C to stop)")
    if "--no-browser" not in sys.argv:
        webbrowser.open(url)
    HTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
