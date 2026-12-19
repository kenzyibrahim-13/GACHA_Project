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
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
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
            try:
                data = json.loads(out.stdout)
            except ValueError:
                # Engine printed nothing / not JSON: show WHY instead of "Expecting value".
                msg = "engine returned no valid JSON (exit code %s). stderr: %s" % (
                    out.returncode, (out.stderr or "").strip()[:300] or "<empty>")
                print("[server] " + cmd + " " + " ".join(args) + "\n         " + msg)
                return self.reply(500, {"ok": False, "error": msg + " -- rebuild with build.bat / build.sh"})
            self.reply(200, data)
        except FileNotFoundError:
            self.reply(500, {"ok": False, "error": "engine not built - run build.bat / build.sh first"})
        except Exception as e:  # bad request body, timeout, ...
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
    newest_src = max(os.path.getmtime(os.path.join(ROOT, "engine", f)) for f in os.listdir(os.path.join(ROOT, "engine")))
    if os.path.getmtime(ENGINE) < newest_src:
        print("WARNING: engine is OLDER than the C++ sources - rebuild (build.bat / build.sh) or the UI will misbehave.")
    url = f"http://127.0.0.1:{PORT}"
    print(f"GACHA-OPT running at {url}  (Ctrl+C to stop)")
    if "--no-browser" not in sys.argv:
        webbrowser.open(url)
    try:
        ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
    except OSError:
        print(f"Port {PORT} is busy - an old server.py is probably still running. Close it and try again.")
        sys.exit(1)