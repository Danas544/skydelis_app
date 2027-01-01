#!/usr/bin/env python3
"""The app on a PC (needs PySide6-Essentials and ziglang): python tools/preview.py [FOLDER for pictures instead of a window]

Both displays in one window. The driver display is drawn by the same src/draw.c as in the car, with made-up facts."""
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draw  # noqa: E402

folder = sys.argv[1] if len(sys.argv) > 1 else None
if folder:
    os.environ.setdefault("QT_QUICK_BACKEND", "software")
from PySide6.QtCore import QTimer, QUrl  # noqa: E402
from PySide6.QtGui import QFont, QGuiApplication, QImage, QKeySequence, QShortcut  # noqa: E402
from PySide6.QtQuick import QQuickImageProvider, QQuickView  # noqa: E402

app = QGuiApplication(sys.argv[:1])
app.setFont(QFont("Segoe UI"))
blank = QImage(640, 480, QImage.Format.Format_RGB32)
blank.fill(0xFF11181D)
state = dict(pic=blank)


class Dim(QQuickImageProvider):
    def __init__(self): super().__init__(QQuickImageProvider.ImageType.Image)
    def requestImage(self, _id, _size, _wanted): return state["pic"]


view = QQuickView()
view.setTitle("Skydelis")
view.engine().addImageProvider("dim", Dim())
view.setResizeMode(QQuickView.ResizeMode.SizeRootObjectToView)
view.setSource(QUrl.fromLocalFile(os.path.join(draw.HERE, "tools", "Pc.qml")))
if view.errors():
    sys.exit("\n".join(e.toString() for e in view.errors()))
pc = view.rootObject()
unit = pc.property("unit")
view.resize(1480, 800)


def paint():
    now = unit.property("now")
    t = time.localtime()
    f = draw.sample(year=t.tm_year, month=t.tm_mon, day=t.tm_mday, weekday=(t.tm_wday + 1) % 7, hour=t.tm_hour, minute=t.tm_min)
    today = draw.library().draw_today(f)
    f.oil_day, f.ta, f.insurance = today + 212, today + 131, today + 24
    state["pic"] = QImage(draw.picture(now, unit.property("tone"), f), 640, 480, QImage.Format.Format_RGB32).copy() if now else blank
    pc.setProperty("shot", pc.property("shot") + 1)


def place(half):
    for k, v in (dict(safeX=8, safeY=320, safeWidth=748, safeHeight=576, freeY=499, layoutState=3) if half else dict(safeX=10, safeY=56, safeWidth=748, safeHeight=856, freeY=56, layoutState=4)).items():
        unit.setProperty(k, v)


def asked(n):
    if n >= 10: unit.setProperty("tone", n - 10)
    else: unit.setProperty("now", 0 if unit.property("now") == n else n)
    paint()


def drive(on):
    unit.setProperty("drives", int(on))
    if on: unit.setProperty("now", 0)
    paint()


unit.asked.connect(asked)
unit.fullScreenAsked.connect(lambda: place(False))
place(False)
paint()
view.show()
if folder:
    os.makedirs(folder, exist_ok=True)
    STATES = {"pradzia": dict(), "rodo": dict(now=1, tone=1), "kelyje": dict(drives=1), "klaida": dict(note="Another app has the driver display. Close Android Auto first.", tone=4)}
    steps = [(n, half) for n in STATES for half in (True, False)]

    def shoot(i=0):
        if i: view.grabWindow().save(os.path.join(folder, "%s-%s.png" % (steps[i - 1][0], "puse" if steps[i - 1][1] else "visas")))
        if i == len(steps): return app.quit()
        place(steps[i][1])
        for k, v in {**dict(now=0, note="", drives=0, tone=0), **STATES[steps[i][0]]}.items(): unit.setProperty(k, v)
        paint()
        QTimer.singleShot(200, lambda: shoot(i + 1))
    QTimer.singleShot(400, shoot)
else:
    QShortcut(QKeySequence("H"), view).activated.connect(lambda: place(unit.property("layoutState") == 4))
    QShortcut(QKeySequence("V"), view).activated.connect(lambda: drive(not unit.property("drives")))
    tick = QTimer(); tick.timeout.connect(paint); tick.start(10000)
app.exec()
