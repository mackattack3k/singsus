#!/usr/bin/env python3
"""Build Singsus for the Sensus head unit.

  python build.py package    build/pkg: the app folder as it sits on the unit
  python build.py car [XX]   the same, then build/car: a VBF for a USB stick; XX = version letters, higher than those of the one that is
                             in the car. Left out: those of the release, which follow from Version in app.conf

Needs Python 3.9 or later and `pip install ziglang` (zig is the compiler, linker and archiver)."""
import glob
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "ihu"))
import manifest  # noqa: E402
import toolchain  # noqa: E402

SDK, OUT, SRC = os.path.join(HERE, "ihu", "openihu"), os.path.join(HERE, "build"), os.path.join(HERE, "src")
BR = os.path.join(HERE, "third_party", "bearssl")
BR_FLAGS = "-w -DBR_USE_WIN32_RAND=0 -DBR_USE_WIN32_TIME=0 -DBR_USE_UNIX_TIME=0 -DBR_USE_URANDOM=0 -DBR_USE_GETENTROPY=0 -DBR_LE_UNALIGNED=0 -DBR_BE_UNALIGNED=0".split()
CONF = manifest.read_conf(os.path.join(HERE, "app.conf"))


def program():
    out = os.path.join(OUT, "ihu")
    os.makedirs(out, exist_ok=True)
    tc = toolchain.Ihu(SDK, out)
    tc.imports("coredll", [os.path.join(SDK, "spec", "coredll.spec"), os.path.join(HERE, "ihu", "coredll_auto.spec")])
    tc.cxx_imports("qt", os.path.join(SRC, "qt.imports"))
    flags = tc.cflags + ["-ffile-prefix-map=%s=." % HERE, "-I", os.path.join(HERE, "ihu", "libc"), '-DAPP_VERSION="%s"' % CONF["VersionName"], '-DLYRICS_SERVER="https://lrclib.net"', "-Wall", "-Wextra", "-Wframe-larger-than=3900", "-I", os.path.join(BR, "inc")]
    jobs = [((tc.cxx + flags + tc.cxxflags if f.endswith(".cpp") else tc.cc + flags), f, os.path.join(out, os.path.splitext(os.path.basename(f))[0] + ".o"))
            for f in sorted(glob.glob(os.path.join(SRC, "*.c*")))]
    os.makedirs(os.path.join(out, "br"), exist_ok=True)
    jobs += [(tc.cc + tc.cflags + BR_FLAGS + ["-I", os.path.join(HERE, "ihu", "libc"), "-I", os.path.join(BR, "inc"), "-I", os.path.join(BR, "src")], f, os.path.join(out, "br", os.path.splitext(os.path.basename(f))[0] + ".o"))
             for f in sorted(glob.glob(os.path.join(BR, "src", "**", "*.c"), recursive=True))]

    def one(j):
        if os.path.dirname(j[2]).endswith("br") and os.path.exists(j[2]) and os.path.getmtime(j[2]) > os.path.getmtime(j[1]): return 0, ""      # does not change
        r = subprocess.run(j[0] + ["-c", "-o", j[2], j[1]], capture_output=True, text=True)
        return r.returncode, r.stderr.strip()
    with ThreadPoolExecutor(min(8, os.cpu_count() or 4)) as pool:
        results = list(pool.map(one, jobs))
    for _, text in results:
        if text: print(text)
    if any(code for code, _ in results): sys.exit("FAILED")
    return tc.link(CONF["ViewProcess"], [j[2] for j in jobs], ["coredll", "qt"])


def package():
    exe, pkg = program(), os.path.join(OUT, "pkg")
    shutil.rmtree(pkg, ignore_errors=True)
    os.makedirs(pkg)
    for d in ("qml", "content"): shutil.copytree(os.path.join(HERE, d), os.path.join(pkg, d))
    for f in glob.glob(os.path.join(HERE, "assets", "*.png")) + [exe, os.path.join(HERE, "LICENSE"), os.path.join(HERE, "THIRD-PARTY.md")]:
        shutil.copy(f, pkg)
    manifest.write_manifest(CONF, os.path.join(pkg, "ManifestFile.ini"))
    print("package folder %s (%d kB)" % (pkg, sum(os.path.getsize(os.path.join(r, f)) for r, _, fs in os.walk(pkg) for f in fs) // 1024))
    return pkg


def release_letters():                                   # CC for Version 3, CD for 4: above those of other apps with this part number
    n = 51 + int(CONF["Version"])
    if n >= 26 * 26: sys.exit("no letters are left")
    return chr(65 + n // 26) + chr(65 + n % 26)


def car(letters):
    if not re.fullmatch("[A-Z]{2}", letters): sys.exit("the version letters are two capitals: AA, AB, ...")
    pkg, out, lzss = package(), os.path.join(OUT, "car"), os.path.join(OUT, "lzss")
    subprocess.check_call(toolchain.zig("cc") + ["-O2", "-w", "-o", lzss, os.path.join(HERE, "tools", "lzss.c")])
    shutil.rmtree(out, ignore_errors=True)
    subprocess.check_call([sys.executable, os.path.join(HERE, "tools", "deploy-vbf.py"), "pack", pkg, out, "--lzss", lzss,
                           "--sw-version", letters, "--app-version", CONF["VersionName"]])
    made, = glob.glob(os.path.join(out, "*.vbf"))         # deploy-vbf.py keeps eight letters of the name
    os.rename(made, os.path.join(out, "%s_v%s.vbf" % (CONF["ApplicationName"], CONF["VersionName"])))


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["package"]: package()
    elif a[:1] == ["car"] and len(a) < 3: car(a[1] if a[1:] else release_letters())
    else: sys.exit(__doc__)
