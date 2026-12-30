#!/usr/bin/env python3
"""Tests src/playing.c on this computer, with a made-up memory of the unit's program. Needs cc."""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = os.path.join(HERE, "build", "test")
os.makedirs(out, exist_ok=True)
h = 2166136261
for _ in range(64): h = h * 16777619 & 0xFFFFFFFF         # the checksum of 64 zeros, which stand in for the unit's code
exe = os.path.join(out, "playing_test")
subprocess.check_call(["cc", "-g", "-Wall", "-Wextra", "-fsanitize=address,undefined", "-DCODE_SUM=%du" % h, "-o", exe]
                      + [os.path.join(HERE, *p) for p in (("tests", "playing_test.c"), ("src", "playing.c"), ("src", "util.c"))])
sys.exit(subprocess.call([exe]))
