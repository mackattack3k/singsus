#!/usr/bin/env python3
"""The next release, from the titles merged to main since the last one. Each title is a conventional commit: feat raises the minor
number, fix and perf the patch, a ! after the type the major (the minor while it is 0.x). Other types make no release.

    python tools/release.py [notes.md]      prints name=1.2.3 and number=N (nothing when there is no release yet), writes app.conf,
                                            the changelog that Homebrew shows, and the notes; for .github/workflows/release-pr.yml"""
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(HERE, "ihu"))
import manifest  # noqa: E402

RAISES = {"feat": 1, "fix": 2, "perf": 2}               # 0 the major, 1 the minor, 2 the patch
CHANGES = os.path.join(HERE, "pages", "0x000000E9", "CHANGELOG.md")      # what is new, on our page in Homebrew
HEADS = (("Features", ("feat",)), ("Fixes", ("fix", "perf")))


def git(*a): return subprocess.check_output(["git", *a], cwd=HERE, text=True).strip()


def kind(title):
    """(type, breaking) of a conventional title, or None"""
    m = re.match(r"(\w+)(\([^)]*\))?(!)?: \S", title)
    return (m[1], bool(m[3])) if m else None


def next_name(before, titles):
    major, minor, patch = (int(x) for x in before.split("."))
    level = 3
    for t in titles:
        k = kind(t)
        if not k: continue
        if k[1]: level = min(level, 0 if major else 1)
        elif k[0] in RAISES: level = min(level, RAISES[k[0]])
    return (None, "%d.0.0" % (major + 1), "%d.%d.0" % (major, minor + 1), "%d.%d.%d" % (major, minor, patch + 1))[level + 1] if level < 3 else None


def notes(titles):
    out = []
    for head, types in HEADS:
        mine = [t for t in titles if kind(t) and (kind(t)[1] and head == "Features" or kind(t)[0] in types and not kind(t)[1])]      # a break is a feature
        if mine: out += ["### " + head, ""] + ["- " + re.sub(r"^\w+(\([^)]*\))?!?: ", "", t) for t in mine] + [""]
    return "\n".join(out)


def changes(text, name, titles):
    """the changelog with an entry for this version on top; one that is written by hand already stays as it is"""
    if re.search(r"(?m)^## %s$" % re.escape(name), text): return text
    lines = [re.sub(r"( \(#\d+\))+$", "", l) for l in notes(titles).splitlines() if l.startswith("- ")]      # without the numbers of the pull requests
    top, found, rest = text.partition("\n## ")
    return top.rstrip("\n") + "\n\n## %s\n\n" % name + "\n".join("- " + l[2:3].upper() + l[3:] for l in lines) + "\n" + found + rest


def version_at(commit):
    """VersionName in app.conf at a commit, or None where there is none"""
    r = subprocess.run(["git", "show", commit + ":app.conf"], cwd=HERE, capture_output=True, text=True)
    if r.returncode: return None
    with tempfile.NamedTemporaryFile("w", suffix=".conf") as f: f.write(r.stdout); f.flush(); return manifest.read_conf(f.name).get("VersionName")


def last_release():
    """the newest commit on main whose VersionName differs from the one before it; an edit of the line alone is none"""
    for c in git("log", "--first-parent", "--format=%H", "--", "app.conf").split():
        if version_at(c) != version_at(c + "^"): return c
    return git("rev-list", "--max-parents=0", "HEAD").split()[0]


def write(text, name, number):
    """app.conf with this version; the keys may stand indented, as read_conf allows"""
    text, a = re.subn(r"(?m)^(\s*VersionName\s*=\s*)\S+", lambda m: m[1] + name, text)
    text, b = re.subn(r"(?m)^(\s*Version\s*=\s*)\S+", lambda m: m[1] + str(number), text)
    if (a, b) != (1, 1): sys.exit("app.conf needs one Version and one VersionName line")
    return text


if __name__ == "__main__":
    if len(sys.argv) > 2: sys.exit(__doc__)
    path = os.path.join(HERE, "app.conf")
    conf = manifest.read_conf(path)
    since = last_release()
    titles = [t for t in git("log", "--first-parent", "--format=%s", since + "..HEAD").splitlines() if t]
    name = next_name(conf["VersionName"], titles)
    if not name: sys.exit(0)
    number = int(conf["Version"]) + 1
    text = write(open(path, encoding="utf-8").read(), name, number)
    open(path, "w", encoding="utf-8").write(text)
    log = changes(open(CHANGES, encoding="utf-8").read(), name, titles)
    open(CHANGES, "w", encoding="utf-8").write(log)
    if len(sys.argv) == 2: open(sys.argv[1], "w", encoding="utf-8").write(notes(titles))
    print("name=%s\nnumber=%d" % (name, number))
