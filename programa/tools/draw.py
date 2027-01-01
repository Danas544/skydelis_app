"""The driver display's picture on a PC: the same src/draw.c as on the unit, built as a DLL. Needs ziglang."""
import ctypes
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DLL = os.path.join(HERE, "build", "draw.dll")
NONE = -9999999
INTS = ("year month day weekday hour minute range average book oil_km oil_day oil_part ta insurance").split()
LATER = ("price metres east north diesel minutes").split()


class Facts(ctypes.Structure):
    _fields_ = [(n, ctypes.c_int) for n in INTS] + [("uses", ctypes.c_int * 8)] + [(n, ctypes.c_int) for n in LATER] + [("name", ctypes.c_char * 52)]


def library():
    src = [os.path.join(HERE, "src", n) for n in ("draw.c", "draw.h", "glyphs.h")]
    if not os.path.exists(DLL) or os.path.getmtime(DLL) < max(map(os.path.getmtime, src)):
        os.makedirs(os.path.dirname(DLL), exist_ok=True)
        subprocess.check_call([sys.executable, "-m", "ziglang", "cc", "-O2", "-Wall", "-Wextra", "-Wno-missing-braces", "-shared", "-o", DLL, src[0]])
    return ctypes.CDLL(DLL)


def sample(**more):
    """made-up facts"""
    f = Facts(2027, 1, 1, 5, 14, 20, 430, 68, 1, 6300, 20960, 580, 20950, 20700)
    f.uses[:] = [71, 68, 79, 64, 73, 0, 0, 0]
    f.price, f.metres, f.east, f.north, f.minutes, f.name = 1419, 2400, 1700, 1690, 8, "Baltic Petroleum".encode()
    for k, v in more.items():
        if k == "uses": f.uses[:] = (list(v) + [0] * 8)[:8]
        else: setattr(f, k, v.encode() if isinstance(v, str) else v)
    return f


_scenes = {}


def scene(tone):
    """the landscape of a tone, as the unit's Qt gives it"""
    if tone not in _scenes:
        from PySide6.QtGui import QImage
        name = library().draw_scene; name.restype = ctypes.c_char_p
        im = QImage(os.path.join(HERE, "qml", "scenes", name(tone).decode() + ".png")).convertToFormat(QImage.Format.Format_RGB32)
        assert (im.width(), im.height(), im.bytesPerLine()) == (640, 480, 2560)
        _scenes[tone] = (ctypes.c_uint32 * (640 * 480)).from_buffer_copy(bytes(im.constBits()))
    return _scenes[tone]


def picture(look, tone, facts, plain=False):
    """640 x 480, as B G R A bytes; plain: as if the landscape could not be read"""
    to = (ctypes.c_uint32 * (640 * 480))()
    library().draw_picture(to, look, tone, ctypes.byref(facts), None if plain else scene(tone))
    return bytes(to)


def sun(facts):
    a, b = ctypes.c_int(), ctypes.c_int()
    library().draw_sun(ctypes.byref(facts), ctypes.byref(a), ctypes.byref(b))
    return "%d:%02d %d:%02d" % (*divmod(a.value, 60), *divmod(b.value, 60))
