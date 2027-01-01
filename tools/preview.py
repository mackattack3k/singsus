#!/usr/bin/env python3
"""Draws the pictures in docs/screenshots with the app's own screen and a song that is too old for copyright. Needs PySide6-Essentials.

    python tools/preview.py"""
import os
from PySide6.QtCore import QRect, QTimer, QUrl
from PySide6.QtGui import QGuiApplication
from PySide6.QtQuick import QQuickView

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SONG = dict(title="Amazing Grace", artist="John Newton", time="CarPlay  1:12 / 3:24", line0="Amazing grace! How sweet the sound",
            line1="That saved a wretch like me!", line2="I once was lost, but now am found", line3="Was blind, but now I see")
VIEWS = {"full": dict(safeX=0, safeY=0, safeWidth=768, safeHeight=1024, freeY=0, small=0), "small": dict(safeX=8, safeY=320, safeWidth=748, safeHeight=576, freeY=499, small=1)}
SONG["delay"] = 500
VIEWS["settings"] = dict(VIEWS["full"], settings=True)
app, view, left = QGuiApplication([]), QQuickView(), list(VIEWS)
view.setSource(QUrl.fromLocalFile(os.path.join(HERE, "qml", "main.qml")))
view.resize(768, 1024)


def show():
    for k, v in {**SONG, **VIEWS[left[0]]}.items(): view.rootObject().setProperty(k, v)
    QTimer.singleShot(500, keep)


def keep():
    name = left.pop(0); v = VIEWS[name]; im = view.grabWindow()
    k = im.width() / 768                                 # a Mac draws two dots for each of ours
    im = im.copy(QRect(*(round(n * k) for n in (v["safeX"], v["freeY"], v["safeWidth"], v["safeY"] + v["safeHeight"] - v["freeY"]))))
    im.setDevicePixelRatio(1); im.scaledToWidth(v["safeWidth"]).save(os.path.join(HERE, "docs", "screenshots", name + ".png"))
    show() if left else app.quit()


view.show(); show(); app.exec()
