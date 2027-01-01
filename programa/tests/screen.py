#!/usr/bin/env python3
"""Taps through the app's screen on a PC. Needs PySide6-Essentials.

Also looks for names in the QML that a PC knows and the unit's Qt 5.1 does not: one of them is enough for a black tile."""
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LACKING = re.compile(r"\bdrag\s*[.{]|\bDrag\b|\bDropArea\b|import QtQuick 2\.[1-9]|import Qt(?!Quick 2\.0)|\bCanvas\b|\bmipmap\b"
                     r"|\b(left|right|top|bottom)?[pP]adding:|=>|`|\blet\s+\w+\s*=|\bconst\s+\w"
                     r"|\.(includes|startsWith|endsWith|repeat|padStart|padEnd|find|findIndex|fill|entries|values)\("
                     r"|Object\.(assign|values|entries)|Number\.is|Math\.(sign|trunc|log10|hypot)|\bfor\s*\([^;)]* of ")
for f in glob.glob(os.path.join(HERE, "qml", "*.qml")):
    for i, ln in enumerate(open(f, encoding="utf-8"), 1):
        if LACKING.search(ln.split("//")[0]):
            sys.exit("%s:%d: the unit's Qt does not know this: %s" % (f, i, ln.strip()))

os.environ["QT_QUICK_BACKEND"] = "software"
os.environ["QT_QPA_PLATFORM"] = "offscreen"
from PySide6.QtCore import QPointF, Qt, QUrl  # noqa: E402
from PySide6.QtGui import QGuiApplication  # noqa: E402
from PySide6.QtQuick import QQuickView  # noqa: E402
from PySide6.QtTest import QTest  # noqa: E402

app = QGuiApplication(sys.argv[:1])
view = QQuickView()
view.setResizeMode(QQuickView.ResizeMode.SizeRootObjectToView)
view.setSource(QUrl.fromLocalFile(os.path.join(HERE, "qml", "main.qml")))
if view.errors():
    sys.exit("\n".join(e.toString() for e in view.errors()))
root = view.rootObject()
view.resize(768, 1024)
view.show()
for k, v in dict(safeX=8, safeY=320, safeWidth=748, safeHeight=576, freeY=499, layoutState=3).items():
    root.setProperty(k, v)
asked = []
root.asked.connect(asked.append)
root.fullScreenAsked.connect(lambda: asked.append("full"))


def find(item, name):
    if item.objectName() == name:
        return item
    return next((f for c in item.childItems() for f in [find(c, name)] if f), None)


def tap(name):
    b = find(root, name)
    QTest.qWait(20)
    QTest.mouseClick(view, Qt.MouseButton.LeftButton, Qt.KeyboardModifier.NoModifier, b.mapToScene(QPointF(b.width() / 2, b.height() / 2)).toPoint())


def expect(what, props, *taps):
    asked.clear()
    for k, v in props.items():
        root.setProperty(k, v)
    for n in taps:
        tap(n)
    if asked != what:
        sys.exit("FAILED: %s after %s, expected %s" % (asked, props, what))


QTest.qWait(200)
LOOKS = ("clock", "use", "fuel", "care")
expect([1, 2, 3, 4, "full"], {}, *LOOKS, "full screen")
expect([10, 11, 12, 13, 14], {}, *("tone%d" % i for i in range(5)))
expect([4], dict(now=4), "care")                                   # the program takes it off then
expect([12], dict(drives=1), "clock", "care", "tone2")             # the colours may be chosen at any time
expect([1, 4, 14], dict(drives=0, layoutState=4, safeX=10, safeY=56, safeHeight=856, freeY=56), "clock", "care", "tone4")
for full in (0, 1):
    for k, v in (dict(layoutState=4, safeX=10, safeY=56, safeHeight=856, freeY=56) if full else dict(layoutState=3, safeX=8, safeY=320, safeHeight=576, freeY=499)).items(): root.setProperty(k, v)
    QTest.qWait(50); b = find(root, "tone0"); end = b.mapToScene(QPointF(0, b.height())).y()
    if end > root.property("safeY") + root.property("safeHeight"): sys.exit("FAILED: the colours end at %d, outside of the app's place" % end)
import re as _re
for n in _re.findall(r'give_up\(L"([^"]+)"', open(os.path.join(HERE, "src", "display.c"), encoding="utf-8").read()):
    root.setProperty("now", 0); root.setProperty("drives", 0); root.setProperty("note", n); QTest.qWait(20)
    if find(root, "note").property("text").startswith("Nepavyko."): sys.exit("FAILED: no Lithuanian words for: " + n)
print("ok    the screen: what each tap asks for, all inside its place, and every message in Lithuanian")
