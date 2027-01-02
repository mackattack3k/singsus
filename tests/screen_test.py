#!/usr/bin/env python3
"""Taps through qml/main.qml on this computer, with a longer line than most, at every size. What it asks of src/shell.cpp is done here.
Needs PySide6-Essentials, so it is not among the tests on GitHub. With a folder as its argument it leaves pictures there."""
import os
import sys
os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
from PySide6.QtCore import QPoint, Qt, QUrl
from PySide6.QtGui import QGuiApplication
from PySide6.QtQuick import QQuickView
from PySide6.QtTest import QTest

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
app, view, wrong, asked = QGuiApplication([]), QQuickView(), 0, []
view.setSource(QUrl.fromLocalFile(os.path.join(HERE, "qml", "main.qml"))); view.resize(768, 1024); view.show(); page = view.rootObject()


def check(what, ok):
    global wrong
    print("ok   " if ok else "FAIL ", what); wrong += not ok


def put(**k): [page.setProperty(a, b) for a, b in k.items()]; QTest.qWait(30)
def tap(x, y): QTest.mouseClick(view, Qt.LeftButton, Qt.NoModifier, QPoint(x, y)); QTest.qWait(30)
def texts(i=None):
    """every text that shows: (text, top, bottom, left, right, cut short)"""
    out = []
    for c in (i or page).childItems():
        if not c.isVisible(): continue
        if c.property("text") and c.property("font"): p = c.mapToScene(c.boundingRect().topLeft()); out.append((c.property("text"), p.y(), p.y() + c.height(), p.x(), p.x() + c.property("paintedWidth"), c.property("truncated")))
        out += texts(c)
    return out
def shows(t): return any(t in x[0] for x in texts())
def picture(name): view.grabWindow().save(os.path.join(sys.argv[1], name + ".png")) if sys.argv[1:] else None


page.hide.connect(lambda: (asked.append("hide"), put(hideSong=1 - page.property("hideSong"))))
page.parked.connect(lambda: (asked.append("parked"), put(parkedOnly=1 - page.property("parkedOnly"))))
page.smaller.connect(lambda: (asked.append("smaller"), put(textSize=max(0, page.property("textSize") - 1))))
page.bigger.connect(lambda: (asked.append("bigger"), put(textSize=min(2, page.property("textSize") + 1))))
page.full.connect(lambda: asked.append("full")); page.back.connect(lambda: asked.append("back")); page.forth.connect(lambda: asked.append("forth"))
page.later.connect(lambda: (asked.append("later"), put(delay=page.property("delay") + 500))); page.sooner.connect(lambda: (asked.append("sooner"), put(delay=page.property("delay") - 500)))
page.allLater.connect(lambda: (asked.append("allLater"), put(allDelay=page.property("allDelay") + 500))); page.allSooner.connect(lambda: (asked.append("allSooner"), put(allDelay=page.property("allDelay") - 500)))
CAR = dict(safeX=10, safeY=56, safeWidth=748, safeHeight=856, freeY=56, small=0)          # the full screen in the unit: the climate stays below it
FULL, SMALL = dict(safeX=0, safeY=0, safeWidth=768, safeHeight=1024, freeY=0, small=0), dict(safeX=8, safeY=320, safeWidth=748, safeHeight=576, freeY=499, small=1)
LONG = "And this is a line that goes on for longer than most of them do"
put(**FULL, title="The Title", artist="The Artist", time="CarPlay  1:12 / 3:24", line0=LONG, line1=LONG, line2=LONG, line3=LONG)
check("the title and artist show", shows("The Title") and shows("The Artist"))
tap(669, 58); check("Settings opens", shows("Size of the lyrics")); picture("settings")
tap(570, 958); check("what is below it is not pressed", asked == [])
tap(700, 156); tap(669, 58); check("hidden: neither shows", asked == ["hide"] and not shows("The Title") and not shows("The Artist") and shows("Guess the song")); picture("hidden")
put(title="Another"); tap(200, 50); check("a tap there shows the answer", shows("Another") and shows("The Artist"))
put(title="A third"); check("the next song is hidden again", not shows("A third"))
put(**SMALL); check("in the small view too", not shows("A third") and shows("Guess the song")); tap(200, 540); check("where a tap asks for the full screen and tells nothing", asked == ["hide", "full"] and not shows("A third"))
put(**FULL, message="No synced lyrics for this song"); check("nor does a song without lyrics", not shows("A third")); put(message="", hideSong=0, title="")
put(hideSong=1); check("no song: nothing to guess", not shows("Guess")); put(hideSong=0, title="The Title")
tap(669, 58); tap(700, 264); check("only while parked", asked[2:] == ["parked"] and page.property("parkedOnly") == 1)
tap(560, 378); tap(690, 378); tap(690, 378); check("the size goes down and up", asked[3:] == ["smaller", "bigger", "bigger"] and page.property("textSize") == 2)
asked.clear(); tap(690, 486); tap(690, 486); tap(560, 486); check("the delay of all songs goes up and down, and shows", asked == ["allLater", "allLater", "allSooner"] and shows("+0.5 s, the lyrics come later"))
put(allDelay=-1500); check("and below zero", shows("\u22121.5 s, the lyrics come sooner")); put(allDelay=0)
for size in range(3):
    put(**CAR, textSize=size); picture("settings%d" % size); mine = {t[0]: t for t in texts()}
    check("size %d: the preview has the lines that the full screen has, and they fit" % size, ("The line before" in mine) == (size < 2) and "The line to sing" in mine and "The next line" in mine and max(t[2] for t in mine.values() if t[1] > 600) <= 912)
put(**FULL); tap(669, 58)
for size in range(3):
    for name, place in (("full", FULL), ("car", CAR), ("small", SMALL)):
        put(**place, textSize=size); picture("%s%d" % (name, size)); lines = [t for t in texts() if t[0] == LONG]; head = max(t[2] for t in texts() if t[0] in ("The Title", "The Artist"))
        now = lines[1 if name != "small" and size < 2 else 0]
        free = all(t[1] >= head for t in lines) and all(t[2] <= ({"full": 836, "car": 724, "small": 872}[name]) for t in lines) and all(a[2] <= b[1] for a, b in zip(lines, lines[1:]))
        check("size %d, %s: the lines have room between the title and the bottom" % (size, name), free)
        if name != "small": check("size %d, %s: a long line shows to its end" % (size, name), not now[5])
put(**FULL, textSize=1, delay=0); asked.clear(); tap(82, 958); tap(214, 958); check("the arrows move a line", asked == ["back", "forth"] and shows("0 s"))
asked.clear(); tap(420, 958); check("a tap on \u2212: sooner", asked == ["sooner"] and shows("\u22120.5 s")); [tap(690, 958) for _ in range(4)]; check("and on +: later", asked[1:] == ["later"] * 4 and shows("+1.5 s")); picture("delay")
for size in range(3):
    for name, place in (("full", FULL), ("car", CAR)):
        put(**place, textSize=size, line1=LONG + " and then some more of it"); picture("long_%s%d" % (name, size)); lines = [t for t in texts() if t[0].startswith(LONG)]
        check("size %d, %s: a line that is longer still has room too" % (size, name), min(t[1] for t in lines) >= max(t[2] for t in texts() if t[0] in ("The Title", "The Artist")) and max(t[2] for t in lines) <= {"full": 836, "car": 724}[name])
put(**SMALL, settings=True); check("no settings in the small view", not shows("Size of the lyrics"))
sys.exit(wrong > 0)
