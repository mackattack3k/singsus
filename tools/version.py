#!/usr/bin/env python3
"""Is this commit a release? It is when VersionName in app.conf differs from the one before.

    python tools/version.py <commit before>      prints release=true or false, and tag=v1.2.3; for .github/workflows/build.yml"""
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(HERE, "ihu"))
import manifest  # noqa: E402

if len(sys.argv) != 2: sys.exit(__doc__)
now = manifest.read_conf(os.path.join(HERE, "app.conf"))
old = subprocess.run(["git", "show", sys.argv[1] + ":app.conf"], cwd=HERE, capture_output=True, text=True)
if old.returncode: sys.exit("app.conf of %s cannot be read: %s" % (sys.argv[1], old.stderr.strip()))
with tempfile.NamedTemporaryFile("w", suffix=".conf") as f: f.write(old.stdout); f.flush(); before = manifest.read_conf(f.name)
name, number = now["VersionName"], int(now["Version"])
release = name != before["VersionName"]
if release and not re.fullmatch(r"\d+\.\d+\.\d+", name): sys.exit("VersionName is not like 1.2.3: " + name)
if release and [int(x) for x in name.split(".")] < [int(x) for x in before["VersionName"].split(".")]: sys.exit("VersionName goes down: %s after %s" % (name, before["VersionName"]))
if release != (number > int(before["Version"])) or number < int(before["Version"]): sys.exit("raise Version and VersionName in app.conf together: the car compares the first, people see the second")
print("release=%s\ntag=v%s" % (str(release).lower(), name))
