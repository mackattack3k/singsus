#!/usr/bin/env python3
"""tools/release.py: which version the titles merged since the last release give, and the notes of the release pull request.
And spappstore.json, the list Homebrew's Discover page reads on main once there is a release it can fetch, with our page there.

    .venv/bin/python tests/release_test.py"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools"))
import release  # noqa: E402

fails = 0


def check(what, ok, detail=""):
    global fails
    print(("ok    " if ok else "FAIL  ") + what + ("" if ok else "  -> %s" % (detail,)))
    fails += not ok


for before, titles, want in (
        ("0.2.0", ["fix: a (#1)"], "0.2.1"),
        ("0.2.0", ["fix: a (#1)", "feat: b (#2)", "docs: c (#3)"], "0.3.0"),
        ("0.2.3", ["perf: a"], "0.2.4"),
        ("0.2.0", ["feat!: a"], "0.3.0"),                # while 0.x a break raises the minor
        ("1.4.2", ["feat(ui)!: a", "fix: b"], "2.0.0"),
        ("1.4.2", ["feat(ui): a"], "1.5.0"),
        ("0.2.0", ["docs: a", "chore: b", "ci: c"], None),
        ("0.2.0", ["Rename things", "feat:missing space"], None),      # not conventional: no release
        ("0.2.0", [], None)):
    got = release.next_name(before, titles)
    check("%s with %s gives %s" % (before, titles, want), got == want, got)

n = release.notes(["feat: search (#9)", "fix(ui): the keyboard (#27)", "docs: words", "feat!: a break (#30)", "perf: faster (#31)"])
check("notes list features, then fixes, without their types", n.split("\n") == [
    "### Features", "", "- search (#9)", "- a break (#30)", "", "### Fixes", "", "- the keyboard (#27)", "- faster (#31)", ""], n)
check("a breaking fix is listed once, as a feature", release.notes(["fix!: a (#1)"]).split("\n") == ["### Features", "", "- a (#1)", ""], release.notes(["fix!: a (#1)"]))
check("an indented version is written too", release.write("  Version = 2 ; n\n  VersionName = 0.2.0 ; s\n", "0.3.0", 3) == "  Version = 3 ; n\n  VersionName = 0.3.0 ; s\n")
try: release.write("Version = 2\n", "0.3.0", 3); check("app.conf without VersionName is refused", False)
except SystemExit: check("app.conf without VersionName is refused", True)
check("no notes without a feature or fix", release.notes(["docs: a", "chore: b"]) == "")
log = "# Changelog\n\n## 0.4.0\n\n- Search\n"
new = release.changes(log, "0.5.0", ["feat: play films (#63)", "docs: words (#64)", "fix(ui): Ö is typed (#65)"])
check("the changelog gets the new version on top, without types and numbers", new == "# Changelog\n\n## 0.5.0\n\n- Play films\n- Ö is typed\n\n## 0.4.0\n\n- Search\n", new)
check("an entry that is there already is left alone", release.changes(new, "0.5.0", ["feat: other words (#66)"]) == new)

import subprocess, tempfile                                # a history where a commit edits the version line but not the version
with tempfile.TemporaryDirectory() as d:
    def g(*a): subprocess.run(["git", "-C", d, "-c", "user.name=t", "-c", "user.email=t@t", *a], check=True, capture_output=True)
    def commit(title, conf=None):
        if conf: open(d + "/app.conf", "w").write(conf)
        g("add", "-A"); g("commit", "-q", "--allow-empty", "-m", title)
    g("init", "-q"); commit("start", "Version = 2\nVersionName = 0.2.0 ; shown\n"); commit("feat: search (#9)")
    commit("docs: words (#10)", "Version = 2\nVersionName = 0.2.0 ; the version shown to people\n"); commit("fix: a (#11)")
    here, release.HERE = release.HERE, d
    titles = release.git("log", "--first-parent", "--format=%s", release.last_release() + "..HEAD").splitlines()
    check("an edit of the version line alone is no release: the feature before it still counts", release.next_name("0.2.0", titles) == "0.3.0", titles)
    commit("chore: release 0.3.0", "Version = 3\nVersionName = 0.3.0\n"); commit("fix: b (#12)")
    titles = release.git("log", "--first-parent", "--format=%s", release.last_release() + "..HEAD").splitlines()
    check("after a release only what came since counts", titles == ["fix: b (#12)"], titles)
    release.HERE = here

import json, re                                           # what Homebrew needs to show us and to take the download
from PIL import Image
try: apps = json.load(open(os.path.join(release.HERE, "spappstore.json"), encoding="utf-8"))
except FileNotFoundError: apps = {}                       # no release in Homebrew yet
if apps: check("spappstore.json is on main and may be found", apps.get("format") == 1 and apps.get("discoverable", True) is True and apps.get("apps"), apps)
conf = release.manifest.read_conf(os.path.join(release.HERE, "app.conf"))
for a in apps.get("apps", []):
    check("%s %s in it names the file of that release" % (a["name"], a["version"]), a["url"].startswith("https://") and a["url"].endswith("/releases/download/v%s/%s_v%s.vbf" % (a["version"], a["name"], a["version"]))
          and a["size"] > 0 and re.fullmatch("[0-9a-f]{64}", a["sha256"]), a)
    if a["id"] == conf["PackageID"]: check("and is not newer than app.conf", a["versionCode"] <= int(conf["Version"]), a["versionCode"])
HOME = "pages/0x000000E9/"                                # our page in Homebrew, and the files the list names. What it cannot show it leaves out without a word
for a in apps.get("apps", []):
    for f in (a.get("page"), a.get("changes")):
        if f: check("%s, which the list names, is there" % f, os.path.isfile(os.path.join(release.HERE, f)))
def size(f):
    """(width, height) of a PNG that can be read to its end, or None"""
    try:
        with Image.open(f, formats=["PNG"]) as im: im.load(); return im.size
    except (OSError, SyntaxError, ValueError): return None          # Pillow says a broken PNG in any of these ways
page = open(os.path.join(release.HERE, HOME, "README.md"), encoding="utf-8").read()
shots = re.findall(r"!\[[^\]]*\]\(([^)]+)\)", page)
check("the page has 1 to 12 pictures", 1 <= len(shots) <= 12, shots)
for p in shots:
    f = os.path.normpath(os.path.join(release.HERE, HOME, p))
    wh = size(f)
    # docs/screenshots, as the job homebrew in build.yml copies only that folder
    check("%s can be shown" % p, p.startswith("../../docs/screenshots/") and wh is not None and os.path.getsize(f) <= 1 << 20 and max(wh) <= 2560 and wh[0] * wh[1] <= 3000000, wh)
heads = re.findall(r"(?m)^## (.*)$", open(release.CHANGES, encoding="utf-8").read())
check("the changelog has the version of app.conf", conf["VersionName"] in heads, heads)
check("its newest version is first", heads == sorted(heads, key=lambda v: [int(x) for x in v.split(".")], reverse=True), heads)
check("the README has the word Homebrew searches for", "spappstore" in open(os.path.join(release.HERE, "README.md"), encoding="utf-8").read())

sys.exit(1 if fails else 0)
