#!/usr/bin/env python3
"""qml/pictures: each look in each colour with made-up facts, and a strip of each landscape, for the app's own screen. Needs PySide6-Essentials and ziglang."""
import os
from PySide6.QtCore import QRect, Qt
from PySide6.QtGui import QImage
import draw
to = os.path.join(draw.HERE, "qml", "pictures")
os.makedirs(to, exist_ok=True)
for i, name in enumerate(("clock", "use", "fuel", "care"), 1):
    for tone in range(5):
        QImage(draw.picture(i, tone, draw.sample()), 640, 480, QImage.Format.Format_RGB32).copy(QRect(80, 44, 480, 364)).scaled(330, 250, Qt.AspectRatioMode.IgnoreAspectRatio, Qt.TransformationMode.SmoothTransformation).save(os.path.join(to, "%s%d.png" % (name, tone)))
for tone in range(5):
    QImage(bytes(draw.scene(tone)), 640, 480, QImage.Format.Format_RGB32).copy(QRect(96, 176, 448, 224)).scaled(172, 86, Qt.AspectRatioMode.IgnoreAspectRatio, Qt.TransformationMode.SmoothTransformation).save(os.path.join(to, "tone%d.png" % tone))
