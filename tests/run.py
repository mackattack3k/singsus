#!/usr/bin/env python3
"""Tests the plain C of src/ on this computer: the reading of the unit's memory (made up here) and the lyrics, with a made-up LRCLIB.
Needs cc. Nothing goes to the internet."""
import glob
import http.server
import json
import os
import shutil
import subprocess
import sys
import threading
from urllib.parse import parse_qs, urlparse

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = os.path.join(HERE, "build", "test")
os.makedirs(out, exist_ok=True)
SRC, BR = os.path.join(HERE, "src"), os.path.join(HERE, "third_party", "bearssl")
FLAGS = ["cc", "-g", "-Wall", "-Wextra", "-fsanitize=address,undefined"]


class Lrclib(http.server.BaseHTTPRequestHandler):
    protocol_version, asked = "HTTP/1.1", []

    def log_message(self, *a): pass

    def do_GET(self):
        u = urlparse(self.path); q = {k: v[0] for k, v in parse_qs(u.query).items()}; self.asked.append((u.path, q, self.headers["User-Agent"]))
        title, code, a = q["track_name"], 200, None
        if title == "Broken": code, a = 503, {}
        elif u.path == "/api/get":
            if title.startswith("Sång"): a = {"duration": 200.0, "instrumental": False, "syncedLyrics": "[00:01.00] Första raden\n[00:02.00] Andra \"raden\""}
            elif title == "Instrumental": a = {"instrumental": True, "syncedLyrics": None}
            else: code, a = 404, {"code": 404, "name": "TrackNotFound"}
        elif title == "Known":
            a = [{"duration": 240, "syncedLyrics": "[00:01.00] too long a recording"}, {"duration": 180, "syncedLyrics": None}, {"duration": 182.0, "syncedLyrics": "[00:01.00] nearly"}, {"duration": 180.4, "syncedLyrics": "[00:01.00] the right length"}]
        else: a = []
        b = json.dumps(a, ensure_ascii=len(self.asked) % 2 == 0).encode()
        self.send_response(code); self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b)


h = 2166136261
for _ in range(64): h = h * 16777619 & 0xFFFFFFFF         # the checksum of 64 zeros, which stand in for the unit's code
exe = os.path.join(out, "playing_test")
subprocess.check_call(FLAGS + ["-DCODE_SUM=%du" % h, "-DAUTO_SUM=%du" % h, "-o", exe] + [os.path.join(HERE, *p) for p in (("tests", "playing_test.c"), ("src", "playing.c"), ("src", "util.c"))])
bad = subprocess.call([exe])

lib = os.path.join(out, "bearssl.a")
if not os.path.exists(lib):
    subprocess.check_call(["cc", "-O1", "-w", "-c", "-I", os.path.join(BR, "inc"), "-I", os.path.join(BR, "src")] + glob.glob(os.path.join(BR, "src", "**", "*.c"), recursive=True), cwd=out)
    objects = glob.glob(os.path.join(out, "*.o")); subprocess.check_call(["ar", "rcs", lib] + objects)
    for o in objects: os.remove(o)
exe = os.path.join(out, "lyrics_test")
subprocess.check_call(FLAGS + ['-DAPP_VERSION="test"', "-I", os.path.join(BR, "inc"), "-o", exe, os.path.join(HERE, "tests", "lyrics_test.c"), os.path.join(HERE, "tests", "host_os.c")]
                      + [os.path.join(SRC, f) for f in ("lyrics.c", "http.c", "json.c", "util.c")] + [lib])
delays, files = os.path.join(out, "delays_test"), os.path.join(out, "files")
shutil.rmtree(files, ignore_errors=True); os.makedirs(files)
subprocess.check_call(FLAGS + ["-o", delays] + [os.path.join(HERE, *p) for p in (("tests", "delays_test.c"), ("tests", "host_os.c"), ("src", "delays.c"), ("src", "settings.c"), ("src", "util.c"))])
bad |= subprocess.call([delays, files], env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Lrclib); threading.Thread(target=srv.serve_forever, daemon=True).start()
# what it has at the end is not given back, which only Linux looks for
r = subprocess.run([exe, "http://127.0.0.1:%d" % srv.server_port, HERE], stderr=subprocess.PIPE, text=True, errors="replace", env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
if r.returncode: bad = 1; print(r.stderr[-3000:])
path, q, agent = Lrclib.asked[0]
if (path, q, agent) != ("/api/get", {"track_name": 'Sång på "svenska" & mer', "artist_name": "Någon", "album_name": "Albumet", "duration": "200"}, "Singsus/test"): print("FAIL what LRCLIB is asked:", path, q, agent); bad = 1
sys.exit(bad)
