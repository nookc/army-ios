#!/usr/bin/env python3
"""Ve vat trang tri / cho chup anh cho ban "Avatar 250 HD" (tu ve bang hinh hoc, khong dung anh cua ai).
Ra hdx/p_<ten>.png: anh x4 (chunk apHd = 4), nen trong suot. May ve HD tu them khoi noi + bong do luc chay.

  python3 mkprops.py <thu muc ra hdx> [--xem tong_hop.png]
"""
import io, math, os, struct, sys, zlib, random
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

S, SS = 4, 2
U = S * SS                                      # diem ve / 1 diem logic
HERE = os.path.dirname(os.path.abspath(__file__))
TTF = os.path.join(HERE, 'Baloo2.ttf')


def toi(c, f):
    return tuple(max(0, min(255, int(v * f))) for v in c[:3])


def tron(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


class Cv:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.im = Image.new('RGBA', (w * U, h * U), (0, 0, 0, 0))

    def _mask(self):
        return Image.new('L', self.im.size, 0)

    def _to(self, m, fill, fill2=None, vien=None, dv=0.55, sang=None):
        """to mat na m: mau fill (-> fill2 tu tren xuong), vien mau 'vien' day dv diem logic, sang = (cx, cy, rx, ry, do).
        Chi lam trong khung bao cua hinh (nhanh)."""
        bb = m.getbbox()
        if not bb:
            return
        r = max(1, int(dv * U)) if vien is not None else 0
        x0, y0 = max(0, bb[0] - r - 2), max(0, bb[1] - r - 2)
        x1, y1 = min(m.size[0], bb[2] + r + 2), min(m.size[1], bb[3] + r + 2)
        mc = m.crop((x0, y0, x1, y1))
        if vien is not None:
            o = mc.filter(ImageFilter.MaxFilter(2 * r + 1))
            self.im.paste(Image.new('RGBA', mc.size, tuple(vien) + (255,)), (x0, y0), o)
        lop = Image.new('RGBA', mc.size, tuple(fill) + (255,))
        if fill2 is not None:
            g = Image.linear_gradient('L').resize((bb[2] - bb[0], bb[3] - bb[1]))
            a = Image.new('RGB', g.size, tuple(fill)); b = Image.new('RGB', g.size, tuple(fill2))
            lop.paste(Image.composite(b, a, g), (bb[0] - x0, bb[1] - y0))
        if sang:
            cx, cy, rx, ry, do = sang
            h = Image.new('L', mc.size, 0)
            ImageDraw.Draw(h).ellipse([(cx - rx) * U - x0, (cy - ry) * U - y0, (cx + rx) * U - x0, (cy + ry) * U - y0], fill=int(255 * do))
            h = h.filter(ImageFilter.GaussianBlur(max(rx, ry) * U * 0.35))
            lop = Image.composite(Image.new('RGBA', mc.size, (255, 255, 255, 255)), lop, h)
        self.im.paste(lop, (x0, y0), mc)

    def ell(self, cx, cy, rx, ry, fill, fill2=None, vien='auto', **k):
        m = self._mask()
        ImageDraw.Draw(m).ellipse([(cx - rx) * U, (cy - ry) * U, (cx + rx) * U, (cy + ry) * U], fill=255)
        self._to(m, fill, fill2, toi(fill2 or fill, 0.5) if vien == 'auto' else vien, **k)

    def poly(self, pts, fill, fill2=None, vien='auto', **k):
        m = self._mask()
        ImageDraw.Draw(m).polygon([(x * U, y * U) for x, y in pts], fill=255)
        self._to(m, fill, fill2, toi(fill2 or fill, 0.5) if vien == 'auto' else vien, **k)

    def rrect(self, x0, y0, x1, y1, r, fill, fill2=None, vien='auto', **k):
        m = self._mask()
        ImageDraw.Draw(m).rounded_rectangle([x0 * U, y0 * U, x1 * U, y1 * U], radius=r * U, fill=255)
        self._to(m, fill, fill2, toi(fill2 or fill, 0.5) if vien == 'auto' else vien, **k)

    def line(self, pts, w, fill, vien=None, dv=0.55, **k):
        m = self._mask()
        d = ImageDraw.Draw(m)
        P = [(x * U, y * U) for x, y in pts]
        d.line(P, fill=255, width=max(1, int(w * U)), joint='curve')
        r = w * U / 2
        for x, y in (P[0], P[-1]):
            d.ellipse([x - r, y - r, x + r, y + r], fill=255)
        self._to(m, fill, None, vien, dv, **k)

    def arc(self, cx, cy, rx, ry, a0, a1, w, fill, vien=None, n=40, dv=0.55, **k):
        pts = [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
        self.line(pts, w, fill, vien, dv, **k)

    def chu(self, s, cx, cy, co, fill, vien=None, dv=0.6, wght=800):
        f = ImageFont.truetype(TTF, int(co * U))
        try:
            f.set_variation_by_axes([wght])
        except Exception:
            pass
        m = self._mask()
        ImageDraw.Draw(m).text((cx * U, cy * U), s, font=f, fill=255, anchor='mm')
        self._to(m, fill, None, vien, dv)

    def tim(self, cx, cy, r, fill, fill2=None, vien='auto', **k):
        pts = []
        for i in range(60):
            t = 2 * math.pi * i / 60
            x = 16 * math.sin(t) ** 3
            y = -(13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t))
            pts.append((cx + x * r / 16.0, cy + y * r / 16.0))
        self.poly(pts, fill, fill2, vien, sang=(cx - r * 0.38, cy - r * 0.42, r * 0.3, r * 0.22, 0.75), **k)

    def sao(self, cx, cy, r, fill, fill2=None, vien='auto', n=5, trong=0.45, goc=-90, **k):
        pts = []
        for i in range(n * 2):
            a = math.radians(goc + i * 180.0 / n)
            rr = r if i % 2 == 0 else r * trong
            pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
        self.poly(pts, fill, fill2, vien, **k)

    def hoa(self, cx, cy, r, mau, nhuy=(255, 214, 60), canh=5):
        for i in range(canh):
            a = 2 * math.pi * i / canh - math.pi / 2
            self.ell(cx + r * 0.62 * math.cos(a), cy + r * 0.62 * math.sin(a), r * 0.52, r * 0.52, mau, toi(mau, 0.82), dv=0.35)
        self.ell(cx, cy, r * 0.36, r * 0.36, nhuy, toi(nhuy, 0.8), dv=0.3)

    def la(self, cx, cy, r, goc, mau=(70, 170, 70)):
        a = math.radians(goc)
        pts = []
        for i in range(24):
            t = 2 * math.pi * i / 24
            x, y = r * math.cos(t), r * 0.48 * math.sin(t) * (1 - 0.3 * math.cos(t))
            pts.append((cx + x * math.cos(a) - y * math.sin(a), cy + x * math.sin(a) + y * math.cos(a)))
        self.poly(pts, tron(mau, (255, 255, 255), 0.12), toi(mau, 0.8), dv=0.35)

    def xong(self):
        return self.im.resize((self.w * S, self.h * S), Image.LANCZOS)


# ------------------------------------------------------------------ cac vat
GO = (176, 120, 70); GO2 = (128, 82, 46)
XANH = (64, 168, 72); XANH2 = (36, 120, 52)


def cong_hoa():
    c = Cv(80, 74)
    rnd = random.Random(3)
    c.rrect(8, 26, 14, 72, 2, GO, GO2); c.rrect(66, 26, 72, 72, 2, GO, GO2)            # 2 cot
    c.arc(40, 30, 30, 24, 180, 360, 6.5, XANH2, toi(XANH2, 0.55))
    for i in range(34):                                                                 # la quanh vom + cot
        a = math.radians(180 + i * 180 / 33)
        c.la(40 + 30 * math.cos(a) + rnd.uniform(-2, 2), 30 + 24 * math.sin(a) + rnd.uniform(-2, 2), 4.6, rnd.uniform(0, 360), rnd.choice([XANH, (90, 190, 80), (50, 150, 70)]))
    for x in (11, 69):
        for y in range(32, 70, 5):
            c.la(x + rnd.uniform(-2.5, 2.5), y, 4.2, rnd.uniform(0, 360), rnd.choice([XANH, (90, 190, 80)]))
    mau = [(255, 120, 170), (255, 220, 80), (255, 255, 255), (190, 130, 255), (255, 150, 90), (255, 90, 110)]
    for i in range(15):
        a = math.radians(184 + i * 172 / 14)
        c.hoa(40 + 30 * math.cos(a), 30 + 24 * math.sin(a), 3.4 + rnd.uniform(0, 1.2), mau[i % len(mau)])
    for x in (11, 69):
        for j, y in enumerate((38, 50, 62)):
            c.hoa(x + (1.5 if j % 2 else -1.5), y, 3.2, mau[(j + x) % len(mau)])
    return c.xong()


def khung_anh():
    c = Cv(78, 66)
    c.rrect(6, 14, 12, 64, 1.5, GO, GO2); c.rrect(66, 14, 72, 64, 1.5, GO, GO2)
    c.rrect(4, 10, 74, 22, 3, (255, 196, 70), (240, 150, 40))                           # bang tren
    c.chu('CHECK-IN', 39, 15.4, 8.6, (255, 255, 255), (150, 70, 20), 0.55)
    c.rrect(10, 52, 68, 58, 1.5, GO, GO2)                                               # thanh duoi
    for i in range(9):                                                                  # bong den
        x = 9 + i * 7.6
        c.ell(x, 24.5, 1.9, 1.9, (255, 244, 170), (255, 206, 80), sang=(x - 0.5, 24, 0.9, 0.9, 0.9))
    for y in (30, 38, 46):
        for x in (9, 69):
            c.ell(x, y, 1.7, 1.7, (255, 244, 170), (255, 206, 80))
    c.sao(8, 9, 5, (255, 226, 70), (250, 170, 30)); c.sao(70, 9, 5, (255, 226, 70), (250, 170, 30))
    c.tim(39, 6.5, 4.6, (255, 90, 130), (220, 40, 90))
    return c.xong()


def _huong_duong(c, x, y0, cao, r):
    c.line([(x, y0), (x + 0.6, y0 - cao * 0.5), (x, y0 - cao)], 1.6, (70, 150, 60), (36, 96, 40), 0.4)
    c.la(x - 4.5, y0 - cao * 0.35, 4.8, 200, XANH); c.la(x + 4.8, y0 - cao * 0.55, 4.8, -20, XANH)
    cy = y0 - cao
    for i in range(14):
        a = 2 * math.pi * i / 14
        c.ell(x + r * 0.9 * math.cos(a), cy + r * 0.9 * math.sin(a), r * 0.42, r * 0.42, (255, 214, 50), (246, 160, 20), dv=0.3)
    c.ell(x, cy, r * 0.66, r * 0.66, (150, 90, 40), (96, 54, 24), sang=(x - r * 0.2, cy - r * 0.2, r * 0.25, r * 0.2, 0.35))


def huong_duong():
    c = Cv(40, 50)
    _huong_duong(c, 10, 49, 26, 6.2); _huong_duong(c, 30, 49, 30, 6.6); _huong_duong(c, 20, 49, 38, 7.4)
    return c.xong()


def _bi(c, x, y, r, mat=False, sang=False):
    for dx, f in ((-0.55, 0.78), (0.55, 0.78), (-0.28, 0.92), (0.28, 0.92), (0, 1.0)):
        c.ell(x + dx * r, y, r * 0.52, r * 0.86 * f + r * 0.08, (255, 150, 40), (226, 96, 20), dv=0.4, sang=(x + dx * r - r * 0.15, y - r * 0.4, r * 0.2, r * 0.25, 0.35))
    c.rrect(x - r * 0.12, y - r * 1.2, x + r * 0.14, y - r * 0.72, 0.6, (96, 140, 50), (60, 100, 40), dv=0.35)
    if mat:
        m = (255, 236, 120) if sang else (70, 34, 10)
        v = (120, 50, 10) if sang else None
        c.poly([(x - r * 0.55, y - r * 0.12), (x - r * 0.2, y - r * 0.12), (x - r * 0.37, y - r * 0.5)], m, vien=v, dv=0.25)
        c.poly([(x + r * 0.55, y - r * 0.12), (x + r * 0.2, y - r * 0.12), (x + r * 0.37, y - r * 0.5)], m, vien=v, dv=0.25)
        c.poly([(x - r * 0.6, y + r * 0.15), (x - r * 0.3, y + r * 0.3), (x - r * 0.1, y + r * 0.16), (x + r * 0.1, y + r * 0.3), (x + r * 0.3, y + r * 0.16), (x + r * 0.6, y + r * 0.15),
                (x + r * 0.34, y + r * 0.58), (x, y + r * 0.44), (x - r * 0.34, y + r * 0.58)], m, vien=v, dv=0.25)


def rom_bi():
    c = Cv(50, 34)
    for x0, y0, w, h in ((3, 12, 26, 20), (22, 4, 24, 15), (26, 18, 22, 14)):
        c.rrect(x0, y0, x0 + w, y0 + h, 2.2, (238, 204, 110), (204, 156, 66))
        for i in range(1, 4):
            c.line([(x0 + w * i / 4.0, y0 + 1), (x0 + w * i / 4.0, y0 + h - 1)], 0.5, (180, 130, 50))
        c.line([(x0 + 1, y0 + h * 0.5), (x0 + w - 1, y0 + h * 0.5)], 0.9, (150, 96, 40))
    _bi(c, 12, 27, 6.0); _bi(c, 40, 28, 4.6)
    return c.xong()


def bu_nhin():
    c = Cv(36, 52)
    c.rrect(17, 18, 19.4, 51, 0.8, GO, GO2)                                             # coc
    c.rrect(3, 22, 33, 25, 1, GO, GO2)                                                  # tay
    c.poly([(9, 21), (27, 21), (29, 40), (7, 40)], (80, 140, 220), (50, 96, 180))       # ao
    c.poly([(3, 21.5), (9, 21), (9, 27), (3, 26)], (80, 140, 220), (50, 96, 180)); c.poly([(33, 21.5), (27, 21), (27, 27), (33, 26)], (80, 140, 220), (50, 96, 180))
    for x in (1.5, 34.5):                                                               # rom o tay
        for dy in (-1.6, 0, 1.6):
            c.line([(x - 1.2, 23.6 + dy * 1.4), (x + 1.2, 23.6 + dy)], 0.7, (236, 200, 100), (170, 120, 40), 0.25)
    c.rrect(13, 26, 17, 30, 0.5, (236, 96, 80), (200, 60, 50), dv=0.3); c.rrect(20, 31, 24, 35, 0.5, (250, 210, 80), (220, 160, 40), dv=0.3)     # mieng va
    c.ell(18, 13, 7, 7, (246, 216, 150), (224, 180, 110), sang=(16, 10.5, 2.2, 1.8, 0.4))    # dau
    c.ell(15.4, 12.4, 1.0, 1.2, (50, 30, 20), vien=None); c.ell(20.6, 12.4, 1.0, 1.2, (50, 30, 20), vien=None)
    c.arc(18, 14.2, 3.0, 2.2, 20, 160, 0.6, (120, 60, 30))
    c.poly([(7, 8.5), (29, 8.5), (24.5, 5.5), (22, -0.2 + 1.5), (14, 1.3), (11.5, 5.5)], (214, 160, 70), (170, 112, 40))                           # non rom
    c.line([(12, 6), (24, 6)], 1.3, (200, 60, 50))
    return c.xong()


def co_day():
    c = Cv(124, 52)
    c.rrect(3, 6, 6.4, 51, 1, GO, GO2); c.rrect(117.6, 6, 121, 51, 1, GO, GO2)
    c.ell(4.7, 5, 2.6, 2.6, (255, 214, 60), (240, 160, 30)); c.ell(119.3, 5, 2.6, 2.6, (255, 214, 60), (240, 160, 30))
    f = lambda x: 9 + 9 * (1 - ((x - 62) / 57.0) ** 2)                                  # day vong
    c.line([(x, f(x)) for x in range(5, 120, 3)], 0.8, (120, 90, 60))
    mau = [(255, 90, 90), (255, 200, 50), (80, 200, 120), (80, 160, 255), (200, 120, 255), (255, 130, 200)]
    for i in range(11):
        x = 12 + i * 10
        c.poly([(x - 4, f(x - 4)), (x + 4, f(x + 4)), (x, f(x) + 11)], mau[i % 6], toi(mau[i % 6], 0.78), dv=0.4)
    return c.xong()


def cay_thong():
    c = Cv(60, 88)
    c.rrect(26, 74, 34, 87, 1.2, GO, GO2)
    for i, (y, w, h) in enumerate(((60, 27, 26), (44, 22, 24), (29, 17, 22), (15, 12, 18))):
        c.poly([(30 - w, y + 16), (30, y - h + 16), (30 + w, y + 16), (30 + w * 0.5, y + 13.5), (30, y + 17.5), (30 - w * 0.5, y + 13.5)], (60, 170, 90), (26, 110, 60))
        c.poly([(30 - w * 0.62, y + 3), (30, y - h + 17.5), (30 + w * 0.62, y + 3), (30 + w * 0.3, y + 5.6), (30, y + 3.2), (30 - w * 0.3, y + 5.6)], (246, 250, 255), (214, 230, 248), vien=None)   # tuyet
    rnd = random.Random(8)
    mau = [(255, 80, 80), (255, 210, 60), (90, 170, 255), (255, 130, 210), (255, 255, 255)]
    for i in range(16):
        y = 16 + i * 3.7
        w = 5 + (y - 10) * 0.33
        x = 30 + rnd.uniform(-w, w)
        m = mau[i % 5]
        c.ell(x, y, 2.3, 2.3, m, toi(m, 0.7), dv=0.35, sang=(x - 0.7, y - 0.8, 0.9, 0.8, 0.8))
    c.sao(30, 5.5, 6.2, (255, 232, 90), (250, 176, 30))
    return c.xong()


def nguoi_tuyet():
    c = Cv(38, 46)
    c.line([(8, 24), (2, 16)], 1.0, GO2); c.line([(30, 24), (36, 15)], 1.0, GO2)
    c.ell(19, 33, 12, 11.5, (252, 254, 255), (208, 224, 244), sang=(15, 28, 4, 3, 0.6))
    c.ell(19, 17, 8.4, 8, (252, 254, 255), (214, 228, 246), sang=(16, 13.5, 3, 2.4, 0.6))
    c.rrect(10.5, 22.4, 27.5, 25.6, 1.4, (236, 70, 70), (196, 40, 50)); c.rrect(22, 24, 25.4, 33, 1.2, (236, 70, 70), (196, 40, 50))       # khan
    c.ell(16, 15.6, 1.1, 1.3, (40, 40, 50), vien=None); c.ell(22, 15.6, 1.1, 1.3, (40, 40, 50), vien=None)
    c.poly([(19, 17.4), (26.5, 19.2), (19, 20.2)], (255, 150, 50), (236, 110, 30), dv=0.3)
    for x, y in ((19, 30), (19, 35), (19, 40)):
        c.ell(x, y, 1.2, 1.2, (50, 50, 60), vien=None)
    c.rrect(11.5, 8.4, 26.5, 10.6, 0.8, (50, 54, 70), (30, 32, 44)); c.rrect(14, 0.8, 24, 9.4, 1.2, (60, 64, 82), (34, 36, 50)); c.rrect(14, 6, 24, 8, 0.2, (236, 70, 70), vien=None)
    return c.xong()


def ong_noel():
    c = Cv(40, 50)
    DO = (228, 50, 50); DO2 = (176, 26, 36); TR = (255, 255, 255); TR2 = (220, 228, 240)
    c.poly([(26, 26), (39, 30), (38, 46), (27, 47)], (150, 100, 60), (104, 66, 36))      # bao qua
    c.rrect(11.5, 43, 18.5, 49.4, 1.6, (50, 44, 44), (24, 22, 24)); c.rrect(20.5, 43, 27.5, 49.4, 1.6, (50, 44, 44), (24, 22, 24))   # giay
    c.rrect(8, 22, 31, 45, 6, DO, DO2, sang=(14, 27, 4, 3, 0.25))                        # than
    c.rrect(8, 39.4, 31, 43.4, 1.6, TR, TR2); c.rrect(17.6, 22, 21.4, 42, 0.4, TR, TR2, vien=None)
    c.rrect(8, 31.4, 31, 35, 0.6, (50, 44, 44), (24, 22, 24), dv=0.3); c.rrect(16.8, 30.6, 22.2, 35.8, 0.8, (255, 214, 70), (236, 160, 30), dv=0.35)
    c.rrect(2.4, 24, 9.6, 36, 3, DO, DO2); c.rrect(29.4, 24, 36.6, 36, 3, DO, DO2)        # tay
    c.ell(6, 37, 3.3, 3.1, TR, TR2); c.ell(33, 37, 3.3, 3.1, TR, TR2)
    c.ell(19.5, 15, 8.2, 7.8, (255, 214, 180), (240, 180, 140))                           # mat
    c.poly([(11, 15.6), (28, 15.6), (27, 23), (19.5, 29), (12, 23)], TR, TR2)             # rau
    c.ell(19.5, 17.8, 1.9, 1.5, (246, 150, 130), (226, 110, 96), dv=0.3)
    c.ell(16.2, 14, 1.0, 1.2, (40, 30, 30), vien=None); c.ell(22.8, 14, 1.0, 1.2, (40, 30, 30), vien=None)
    c.arc(15.6, 19.6, 4.2, 2.2, 180, 350, 1.5, TR, TR2, n=12); c.arc(23.4, 19.6, 4.2, 2.2, 190, 360, 1.5, TR, TR2, n=12)       # ria
    c.poly([(11.2, 10.5), (27.8, 10.5), (31.5, 1.8), (20, 2.4)], DO, DO2)                 # mu
    c.rrect(10, 8.6, 29, 12.4, 1.8, TR, TR2); c.ell(32.2, 2.6, 2.6, 2.6, TR, TR2)
    return c.xong()


def _hop(c, x0, y0, w, h, mau, no):
    c.rrect(x0, y0, x0 + w, y0 + h, 1, mau, toi(mau, 0.72))
    c.rrect(x0 + w * 0.42, y0, x0 + w * 0.58, y0 + h, 0, no, toi(no, 0.8), vien=None)
    c.rrect(x0 - 0.8, y0 - 1.5, x0 + w + 0.8, y0 + 2.6, 0.8, tron(mau, (255, 255, 255), 0.18), mau)
    c.ell(x0 + w * 0.36, y0 - 2.6, 2.3, 1.7, no, toi(no, 0.75), dv=0.3); c.ell(x0 + w * 0.64, y0 - 2.6, 2.3, 1.7, no, toi(no, 0.75), dv=0.3)


def hop_qua():
    c = Cv(46, 30)
    _hop(c, 2, 11, 17, 18, (236, 70, 80), (255, 220, 90)); _hop(c, 27, 14, 16, 15, (80, 150, 240), (255, 255, 255)); _hop(c, 14, 6, 15, 12, (80, 190, 110), (255, 90, 100))
    return c.xong()


def cong_tim():
    c = Cv(82, 76)
    for i in range(17):
        a = math.radians(180 + i * 180 / 16)
        m = [(255, 86, 120), (255, 150, 180), (236, 50, 90)][i % 3]
        c.tim(41 + 31 * math.cos(a), 36 + 26 * math.sin(a) + 1, 6.4, m, toi(m, 0.76))
    for x in (10, 72):
        for j, y in enumerate((44, 54, 64)):
            m = [(255, 150, 180), (255, 86, 120), (236, 50, 90)][j]
            c.tim(x, y, 6.0, m, toi(m, 0.76))
    c.rrect(8, 68, 12, 75, 0.8, GO, GO2); c.rrect(70, 68, 74, 75, 0.8, GO, GO2)
    c.tim(41, 8.5, 9.5, (255, 70, 110), (214, 30, 80))
    c.poly([(26, 6), (33, 9), (33, 13), (25, 12)], (255, 255, 255), (226, 232, 246)); c.poly([(56, 6), (49, 9), (49, 13), (57, 12)], (255, 255, 255), (226, 232, 246))    # canh nho
    return c.xong()


def chu_love():
    c = Cv(90, 40)
    c.rrect(4, 31, 86, 38, 2.4, (255, 190, 210), (240, 140, 170))
    f = ImageFont.truetype(TTF, int(30 * U))
    try:
        f.set_variation_by_axes([800])
    except Exception:
        pass
    for s, x in (('L', 13), ('V', 54), ('E', 76)):
        m = c._mask(); ImageDraw.Draw(m).text((x * U, 19 * U), s, font=f, fill=255, anchor='mm')
        sh = ImageChops.offset(m, int(1.2 * U), int(1.4 * U))
        c._to(sh, (150, 20, 60), None, None)
        c._to(m, (255, 96, 130), (226, 40, 90), (120, 10, 50), 0.6)
    c.tim(33.5, 19, 10, (255, 80, 120), (220, 30, 84))
    return c.xong()


def gau_tim():
    c = Cv(36, 38)
    NAU = (206, 150, 96); NAU2 = (160, 104, 60)
    c.ell(10, 7, 4.4, 4.4, NAU, NAU2); c.ell(26, 7, 4.4, 4.4, NAU, NAU2)
    c.ell(18, 27, 11, 10.5, NAU, NAU2); c.ell(8, 34, 4.6, 3.6, NAU, NAU2); c.ell(28, 34, 4.6, 3.6, NAU, NAU2)
    c.ell(18, 13, 10.4, 9.6, NAU, NAU2, sang=(14.5, 9, 3, 2.4, 0.3))
    c.ell(18, 16, 4.6, 3.6, (246, 220, 180), (226, 190, 150), dv=0.3)
    c.ell(18, 14.6, 1.5, 1.1, (60, 36, 24), vien=None); c.ell(13.8, 11.4, 1.1, 1.3, (50, 30, 20), vien=None); c.ell(22.2, 11.4, 1.1, 1.3, (50, 30, 20), vien=None)
    c.tim(18, 27, 7.6, (255, 80, 120), (220, 30, 84))
    c.ell(9.4, 25.4, 3.4, 3.0, NAU, NAU2); c.ell(26.6, 25.4, 3.4, 3.0, NAU, NAU2)
    return c.xong()


def cong_bong():
    c = Cv(86, 66)
    rnd = random.Random(5)
    mau = [(255, 90, 90), (255, 200, 50), (80, 200, 120), (80, 160, 255), (200, 120, 255), (255, 130, 200), (70, 210, 220)]
    pts = []
    for i in range(26):
        a = math.radians(180 + i * 180 / 25)
        pts.append((43 + 33 * math.cos(a), 36 + 28 * math.sin(a)))
    pts = [(10, 62), (10, 52), (10, 44)] + pts + [(76, 44), (76, 52), (76, 62)]
    for j, (x, y) in enumerate(pts):
        for d in range(2):
            m = mau[(j * 2 + d) % 7]
            r = 5.0 + rnd.uniform(-0.6, 0.8)
            xx, yy = x + rnd.uniform(-2.4, 2.4), y + rnd.uniform(-2.4, 2.4)
            c.ell(xx, yy, r * 0.92, r, m, toi(m, 0.7), dv=0.4, sang=(xx - r * 0.3, yy - r * 0.4, r * 0.28, r * 0.24, 0.75))
    return c.xong()


def sao_vui():
    c = Cv(46, 56)
    c.rrect(21.4, 26, 24.6, 55, 1, (236, 236, 244), (180, 184, 204))
    for i, m in enumerate(((255, 90, 90), (80, 160, 255), (255, 200, 50), (80, 200, 120))):
        c.line([(23, 30), (23 + (-1) ** i * (9 + i), 40 + i * 3)], 1.2, m, toi(m, 0.6), 0.3)
    c.sao(23, 16, 15.5, (255, 226, 70), (250, 166, 30), sang=(18, 11, 4, 3, 0.5))
    c.ell(18.4, 14.4, 1.3, 1.7, (60, 40, 20), vien=None); c.ell(27.6, 14.4, 1.3, 1.7, (60, 40, 20), vien=None)
    c.arc(23, 17.4, 4.6, 3.6, 15, 165, 1.0, (150, 70, 20))
    c.ell(15.4, 18.2, 1.6, 1.1, (255, 150, 150), vien=None); c.ell(30.6, 18.2, 1.6, 1.1, (255, 150, 150), vien=None)
    return c.xong()


def bi_ngo():
    c = Cv(52, 36)
    _bi(c, 13, 25, 8.6, True, True); _bi(c, 38, 26, 7.4, True, True); _bi(c, 26, 14, 6.4, True, True)
    return c.xong()


def cay_ma():
    c = Cv(66, 86)
    T = (84, 64, 86); T2 = (44, 32, 54)
    c.poly([(24, 85), (27, 52), (22, 36), (9, 26), (4, 14), (9, 15), (14, 23), (23, 28), (20, 12), (24, 4), (27, 13), (30, 28), (36, 18), (37, 6), (41, 8), (41, 20), (37, 32),
            (48, 26), (55, 13), (59, 15), (54, 28), (61, 30), (60, 34), (50, 34), (40, 44), (40, 58), (44, 85)], T, T2)
    c.ell(29.5, 50, 2.6, 3.4, (250, 190, 60), (236, 120, 30), dv=0.4); c.ell(37, 50, 2.6, 3.4, (250, 190, 60), (236, 120, 30), dv=0.4)        # mat
    c.poly([(28, 60), (31, 63), (33.5, 60.6), (36, 63), (39, 60), (37, 68), (33.5, 66), (30, 68)], (250, 190, 60), (236, 120, 30), dv=0.4)     # mieng
    c.line([(9, 26), (9, 38)], 0.6, (60, 50, 60)); _bi(c, 9, 43, 4.6, True, True)                                                                # den bi ngo treo
    return c.xong()


def bia_mo():
    c = Cv(50, 34)
    c.ell(25, 31, 23, 3.2, (96, 120, 90), (70, 92, 70), dv=0.3)
    for x, w, h in ((13, 15, 24), (36, 13, 19)):
        c.poly([(x - w / 2, 31)] + [(x + w / 2 * math.cos(math.radians(a)), 31 - h + w / 2 + w / 2 * -math.sin(math.radians(a))) for a in range(180, -1, -12)] + [(x + w / 2, 31)], (176, 180, 196), (120, 124, 146))
        c.chu('RIP', x, 31 - h * 0.48, 5.4, (84, 86, 104))
    # ma nho ngo ra
    c.poly([(21.5, 30), (21.5, 20), (23, 16.4), (26, 15.2), (29, 16.4), (30.5, 20), (30.5, 30), (28.6, 28), (26.8, 30), (25, 28), (23.2, 30)], (250, 252, 255), (214, 224, 244))
    c.ell(24.2, 20.6, 0.9, 1.2, (40, 40, 60), vien=None); c.ell(27.8, 20.6, 0.9, 1.2, (40, 40, 60), vien=None)
    return c.xong()


def canh_tt():
    """buc tuong ve doi canh thien than - dung truoc de chup anh"""
    c = Cv(84, 70)
    c.rrect(3, 4, 81, 66, 4, (120, 200, 236), (70, 150, 214))                            # bang nen troi
    c.rrect(3, 62, 81, 69, 2, GO, GO2)
    for x, y, r in ((14, 14, 5), (70, 12, 4), (60, 54, 4.5), (22, 56, 3.6)):             # may
        c.ell(x, y, r * 1.5, r * 0.8, (255, 255, 255), (232, 242, 252), vien=None); c.ell(x - r * 0.7, y - r * 0.5, r * 0.8, r * 0.7, (255, 255, 255), vien=None)
        c.ell(x + r * 0.5, y - r * 0.6, r * 0.9, r * 0.8, (255, 255, 255), vien=None)
    for sx in (-1, 1):                                                                   # 2 canh: 3 tang long
        cx = 42 + sx * 6
        for i in range(7):
            a = math.radians(-58 + i * 15)
            L = 30 - i * 1.6
            x1, y1 = cx + sx * L * math.cos(a), 30 + L * math.sin(a) * 0.95
            c.line([(cx, 32), ((cx + x1) / 2 + sx * 1.5, (32 + y1) / 2 - 3), (x1, y1)], 6.2 - i * 0.25, (255, 255, 255), (150, 190, 226), 0.5)
        for i in range(6):
            a = math.radians(-40 + i * 16)
            L = 19 - i * 1.2
            x1, y1 = cx + sx * L * math.cos(a), 31 + L * math.sin(a)
            c.line([(cx, 32), (x1, y1)], 5.0, (240, 248, 255), (170, 200, 232), 0.4)
        c.ell(cx + sx * 3, 31, 6, 7.5, (255, 255, 255), (226, 238, 252), vien=(150, 190, 226), dv=0.4)
    c.arc(42, 13, 8, 2.6, 0, 360, 1.5, (255, 226, 80), (214, 150, 20), dv=0.4)              # vong hao quang
    c.sao(12, 40, 3, (255, 240, 150), (255, 210, 80)); c.sao(72, 36, 3.4, (255, 240, 150), (255, 210, 80)); c.sao(66, 22, 2.2, (255, 255, 255), None, vien=None)
    return c.xong()


def dai_phun():
    c = Cv(78, 64)
    DA = (214, 220, 232); DA2 = (150, 160, 182); NC = (120, 206, 246); NC2 = (60, 150, 226)
    c.ell(39, 53, 36, 9.5, DA, DA2)                                                      # be duoi
    c.ell(39, 51, 32, 7.4, NC, NC2, vien=(90, 110, 150), dv=0.4, sang=(30, 49, 9, 2, 0.5))
    c.rrect(35, 30, 43, 52, 2, DA, DA2)                                                  # tru
    c.ell(39, 31, 19, 5.2, DA, DA2); c.ell(39, 29.6, 16, 3.6, NC, NC2, vien=(90, 110, 150), dv=0.35)
    c.rrect(36.6, 14, 41.4, 30, 1.6, DA, DA2)
    c.ell(39, 14.5, 9.5, 3.0, DA, DA2); c.ell(39, 13.6, 7.6, 2.0, NC, NC2, vien=(90, 110, 150), dv=0.3)
    for sx in (-1, 1):                                                                   # tia nuoc
        for r, y0, y1, w in ((13, 13, 29, 1.6), (24, 29, 50, 1.9)):
            pts = [(39 + sx * r * t, y0 - 9 * math.sin(math.pi * min(1, t * 1.0)) * (1 - t) * 2.2 + (y1 - y0) * t * t) for t in [i / 14.0 for i in range(15)]]
            c.line(pts, w, (214, 242, 255), (110, 180, 236), 0.3)
    c.line([(39, 13), (39, 4)], 1.8, (214, 242, 255), (110, 180, 236), 0.3)
    for x, y in ((39, 3), (36, 5.5), (42, 5.5), (15, 44), (63, 44), (26, 26), (52, 26)):
        c.ell(x, y, 1.3, 1.3, (236, 250, 255), vien=(110, 180, 236), dv=0.25)
    return c.xong()


def khi_cau():
    c = Cv(58, 92)
    mau = [(255, 96, 96), (255, 206, 70), (90, 190, 120), (80, 160, 250), (255, 150, 60), (190, 120, 250)]
    for i in range(6):                                                                   # mui bong tu ngoai vao
        f = 1.0 - i * 0.2 if i < 3 else None
    for i, fx in enumerate((1.0, 0.72, 0.42, 0.14)):
        for sx in (-1, 1):
            m = mau[(i * 2 + (0 if sx < 0 else 1)) % 6]
            c.ell(29 + sx * 0.0, 30, 26 * fx, 28, m, toi(m, 0.74), vien=(96, 50, 40) if i == 0 else None, dv=0.5)
            if i == 0:
                break
    c.ell(21, 18, 5, 8, (255, 255, 255), vien=None, sang=None) if False else None
    c.poly([(16, 52), (42, 52), (36, 62), (22, 62)], (236, 120, 60), (196, 80, 40))       # vay duoi bong
    for x0, x1 in ((18, 22.5), (40, 35.5), (26, 26.5), (32, 31.5)):
        c.line([(x0, 56), (x1, 76)], 0.6, (110, 80, 60))
    c.rrect(21, 75, 37, 89, 2.2, (206, 150, 90), (150, 100, 56))                          # gio
    for y in (79, 83, 86.5):
        c.line([(21.6, y), (36.4, y)], 0.5, (130, 86, 46))
    c.rrect(20, 73.6, 38, 77, 1.4, (226, 172, 110), (170, 116, 66))
    c.ell(20, 18, 4.6, 7.5, (255, 255, 255), None, vien=None)
    c.im.putalpha(c.im.getchannel('A'))
    return c.xong()


def xich_du():
    c = Cv(70, 62)
    c.line([(8, 60), (16, 6)], 3.2, GO, GO2, 0.45); c.line([(24, 60), (16, 6)], 3.2, GO, GO2, 0.45)
    c.line([(62, 60), (54, 6)], 3.2, GO, GO2, 0.45); c.line([(46, 60), (54, 6)], 3.2, GO, GO2, 0.45)
    c.rrect(10, 3, 60, 8.4, 2, GO, GO2)
    for x in (24, 46):
        c.line([(x, 8), (x, 40)], 0.9, (236, 236, 244), (120, 124, 146), 0.3)
    c.rrect(19, 26, 51, 40, 3, (255, 150, 180), (236, 96, 140))                           # lung ghe
    c.tim(35, 33, 4.4, (255, 255, 255), (255, 226, 236), vien=(214, 80, 120))
    c.rrect(17, 39, 53, 45.6, 2.4, (255, 180, 200), (240, 120, 160))                      # mat ghe
    rnd = random.Random(11)
    for i in range(9):
        x = 12 + i * 5.8
        c.hoa(x, 5.4 + rnd.uniform(-1.2, 1.2), 2.6, [(255, 120, 170), (255, 220, 80), (255, 255, 255), (190, 130, 255)][i % 4])
    return c.xong()


def den_long():
    c = Cv(96, 56)
    c.rrect(3, 4, 6.2, 55, 1, (60, 70, 96), (34, 40, 60)); c.rrect(89.8, 4, 93, 55, 1, (60, 70, 96), (34, 40, 60))
    f = lambda x: 8 + 7 * (1 - ((x - 48) / 43.0) ** 2)
    c.line([(x, f(x)) for x in range(5, 92, 3)], 0.7, (90, 80, 70))
    mau = [(255, 80, 80), (255, 190, 60), (255, 120, 190), (120, 210, 120), (110, 170, 255)]
    for i in range(6):
        x = 13 + i * 14
        y = f(x) + 8.5
        m = mau[i % 5]
        c.rrect(x - 2, y - 7.6, x + 2, y - 5.6, 0.4, (90, 60, 40), vien=None)
        c.ell(x, y, 5.2, 6.2, m, toi(m, 0.72), dv=0.4, sang=(x - 1.4, y - 2, 1.8, 2.2, 0.75))
        c.rrect(x - 2, y + 5.6, x + 2, y + 7.2, 0.4, (90, 60, 40), vien=None)
        c.line([(x, y + 7.2), (x, y + 11.5)], 0.6, (255, 220, 90))
    return c.xong()


def chau_hoa():
    c = Cv(64, 30)
    rnd = random.Random(21)
    for i, (x, m) in enumerate(((11, (255, 120, 170)), (32, (255, 220, 80)), (53, (190, 130, 255)))):
        for j in range(5):
            c.la(x + rnd.uniform(-7, 7), 14 + rnd.uniform(-3, 2), 4.4, rnd.uniform(0, 360), XANH)
        for j in range(5):
            c.hoa(x + (j - 2) * 3.4 + rnd.uniform(-0.6, 0.6), 9.5 + (abs(j - 2)) * 1.6 + rnd.uniform(-1, 1), 3.2, m if j % 2 == 0 else (255, 255, 255))
        c.poly([(x - 8, 16), (x + 8, 16), (x + 6, 29), (x - 6, 29)], (226, 130, 80), (176, 86, 50))
        c.rrect(x - 9, 14.4, x + 9, 18, 1.2, (240, 150, 96), (196, 100, 60))
    return c.xong()


def cong_trai():
    """cong chao nong trai (dat sau cong "FARM" cua game): 2 tru da + mai go + bang ten + den + hoa"""
    c = Cv(132, 92)
    DA = (206, 196, 180); DA2 = (150, 138, 124)
    for x in (10, 122):                                                                  # tru da
        c.rrect(x - 8, 34, x + 8, 90, 2, DA, DA2)
        for yy in range(40, 90, 9):
            c.line([(x - 7.4, yy), (x + 7.4, yy)], 0.5, (128, 116, 104))
            c.line([(x + (2 if (yy // 9) % 2 else -2), yy), (x + (2 if (yy // 9) % 2 else -2), yy + 9)], 0.5, (128, 116, 104))
        c.rrect(x - 10, 30, x + 10, 36, 1.6, (226, 216, 200), (170, 158, 142))
        c.rrect(x - 3.4, 16, x + 3.4, 30, 1, (70, 60, 56), (40, 34, 34))                  # den
        c.ell(x, 23, 2.8, 4.4, (255, 240, 150), (255, 196, 70), dv=0.3, sang=(x - 0.8, 21.5, 1.0, 1.4, 0.9))
        c.poly([(x - 5.6, 16.6), (x + 5.6, 16.6), (x, 10)], (150, 60, 50), (104, 36, 34))
    c.poly([(2, 36), (66, 6), (130, 36), (126, 42), (66, 15), (6, 42)], (190, 96, 60), (136, 56, 40))    # mai
    for i in range(1, 8):
        t = i / 8.0
        c.line([(2 + 64 * t, 36 - 30 * t + 2.2), (4 + 62 * t, 42 - 27 * t - 0.5)], 0.5, (110, 44, 30))
        c.line([(130 - 64 * t, 36 - 30 * t + 2.2), (128 - 62 * t, 42 - 27 * t - 0.5)], 0.5, (110, 44, 30))
    c.rrect(26, 30, 106, 50, 4, (246, 214, 150), (214, 160, 90), vien=(110, 66, 30), dv=0.7)     # bang ten
    c.chu('NÔNG TRẠI', 66, 39.4, 13.5, (120, 60, 20), None)
    c.line([(34, 30), (34, 24)], 0.8, (110, 80, 60)); c.line([(98, 30), (98, 24)], 0.8, (110, 80, 60))
    rnd = random.Random(31)
    for x in (10, 122):                                                                  # day leo + hoa quanh tru
        for yy in range(42, 88, 6):
            c.la(x + rnd.uniform(-7, 7), yy, 4.0, rnd.uniform(0, 360), rnd.choice([XANH, (90, 190, 80)]))
        for j, yy in enumerate((46, 60, 74)):
            c.hoa(x + (4 if j % 2 else -4), yy, 3.0, [(255, 120, 170), (255, 220, 80), (255, 255, 255)][j])
    _bi(c, 24, 84, 6.0); _bi(c, 108, 85, 5.0)
    c.sao(66, 6.5, 5.6, (255, 226, 70), (250, 170, 30))
    return c.xong()


TIMM = (150, 80, 200); TIMM2 = (96, 44, 150)


def _mat_bi(c, x, y, r, m=(255, 236, 120), v=(120, 50, 10)):
    c.poly([(x - r * 0.55, y - r * 0.1), (x - r * 0.18, y - r * 0.1), (x - r * 0.36, y - r * 0.5)], m, vien=v, dv=0.25)
    c.poly([(x + r * 0.55, y - r * 0.1), (x + r * 0.18, y - r * 0.1), (x + r * 0.36, y - r * 0.5)], m, vien=v, dv=0.25)
    c.poly([(x - r * 0.6, y + r * 0.16), (x - r * 0.3, y + r * 0.3), (x - r * 0.1, y + r * 0.16), (x + r * 0.1, y + r * 0.3), (x + r * 0.3, y + r * 0.16), (x + r * 0.6, y + r * 0.16),
            (x + r * 0.34, y + r * 0.6), (x, y + r * 0.44), (x - r * 0.34, y + r * 0.6)], m, vien=v, dv=0.25)


def _mu_pt(c, x, y, r):
    """mu phu thuy: vanh + chop cong, dai cam"""
    c.ell(x, y, r * 1.5, r * 0.34, TIMM, TIMM2)
    c.poly([(x - r * 0.8, y - r * 0.05), (x - r * 0.3, y - r * 1.5), (x + r * 0.5, y - r * 2.1), (x + r * 1.0, y - r * 1.9), (x + r * 0.55, y - r * 1.6), (x + r * 0.8, y - r * 0.05)], TIMM, TIMM2)
    c.poly([(x - r * 0.72, y - r * 0.28), (x + r * 0.76, y - r * 0.28), (x + r * 0.8, y - r * 0.02), (x - r * 0.8, y - r * 0.02)], (255, 150, 40), (226, 100, 20), dv=0.3)
    c.rrect(x - r * 0.2, y - r * 0.34, x + r * 0.2, y + r * 0.02, 0.4, (255, 220, 80), (236, 170, 40), dv=0.3)


def bi_chong():
    c = Cv(26, 46)
    _bi(c, 13, 36, 8.6); _bi(c, 13, 24, 6.6)
    for dx, f in ((-0.5, 0.8), (0.5, 0.8), (0, 1.0)):                                     # bi trang tren cung
        c.ell(13 + dx * 4.6, 13.5, 2.9, 4.4 * f + 0.4, (255, 252, 240), (226, 214, 190), dv=0.35)
    c.rrect(12.4, 6.4, 13.8, 9.4, 0.4, (96, 140, 50), (60, 100, 40), dv=0.3)
    _mat_bi(c, 13, 13.4, 4.6, (250, 170, 50), (150, 70, 10))
    c.poly([(5, 40), (10, 37.6), (10, 42.4)], TIMM, TIMM2, dv=0.35); c.poly([(21, 40), (16, 37.6), (16, 42.4)], TIMM, TIMM2, dv=0.35)       # no tim
    c.ell(13, 40, 2.0, 2.0, (190, 120, 236), TIMM, dv=0.3)
    return c.xong()


def _nen(lech):
    c = Cv(22, 24)
    for x, y0, cao in ((5.5, 22, 9), (11, 22.6, 14), (16.6, 22, 7)):
        c.rrect(x - 2.2, y0 - cao, x + 2.2, y0, 1, (255, 248, 226), (232, 210, 170))
        c.ell(x - 1.2, y0 - cao + 2.2, 0.9, 1.6, (255, 255, 255), vien=None)                # sap chay
        fx = x + (lech if x != 11 else -lech) * 0.5
        c.poly([(fx, y0 - cao - 6.4), (fx + 1.9, y0 - cao - 2), (fx, y0 - cao - 0.4), (fx - 1.9, y0 - cao - 2)], (255, 226, 90), (255, 150, 40), vien=(200, 90, 20), dv=0.3)
        c.ell(fx, y0 - cao - 2, 0.8, 1.2, (255, 255, 230), vien=None)
    return c.xong()


def nen():
    return _nen(0.0)


def nen_2():
    return _nen(1.6)


def vac_thuoc():
    c = Cv(48, 54)
    c.line([(6, 52), (24, 5)], 2.4, GO, GO2, 0.4); c.line([(42, 52), (24, 5)], 2.4, GO, GO2, 0.4); c.line([(24, 46), (24, 5)], 2.0, GO2, toi(GO2, 0.6), 0.4)
    c.rrect(21, 3, 27, 8, 1, (214, 170, 90), (170, 120, 50))
    c.line([(24, 8), (24, 26)], 0.7, (60, 60, 70))
    for i, m in enumerate(((255, 120, 30), (255, 200, 60), (255, 90, 30))):                 # lua
        x = 18 + i * 6
        c.poly([(x, 43 - (4 if i == 1 else 0)), (x + 3.4, 50), (x, 53), (x - 3.4, 50)], m, toi(m, 0.8), vien=(170, 60, 10), dv=0.3)
    c.ell(24, 36, 12.5, 9.5, (64, 60, 78), (30, 28, 40), sang=(19, 32, 3, 2.4, 0.3))        # vac
    c.ell(24, 28.4, 11.5, 3.4, (84, 80, 100), (44, 42, 56))
    c.ell(24, 28.2, 9.6, 2.4, (140, 240, 90), (70, 190, 50), vien=(40, 110, 30), dv=0.3)    # thuoc xanh
    for x, y, r in ((20, 25, 1.6), (27, 23, 1.2), (24, 20, 0.9)):
        c.ell(x, y, r, r, (190, 255, 150), (110, 220, 80), vien=(40, 130, 30), dv=0.25)
    _bi(c, 40, 48, 3.8)
    return c.xong()


def bi_to():
    c = Cv(116, 96)
    for sx in (-1, 1):                                                                    # canh cay kho + den long
        x = 58 + sx * 44
        c.line([(x, 92), (x - sx * 2, 60), (x + sx * 5, 40), (x + sx * 2, 22)], 3.0, (96, 70, 60), (56, 38, 36), 0.45)
        c.line([(x - sx * 1, 56), (x - sx * 12, 44), (x - sx * 14, 34)], 1.8, (96, 70, 60), (56, 38, 36), 0.4)
        c.line([(x + sx * 4, 42), (x + sx * 11, 34)], 1.4, (96, 70, 60), (56, 38, 36), 0.4)
        for lx, ly in ((x - sx * 14, 40), (x + sx * 2, 28)):
            c.rrect(lx - 2.4, ly - 1, lx + 2.4, ly + 6.6, 0.8, (255, 214, 90), (250, 150, 40), vien=(70, 40, 30), dv=0.4)
    c.ell(58, 86, 44, 8.5, (136, 150, 130), (96, 108, 100))                                # be da
    for i in range(12):
        a = math.pi * i / 11.0
        c.ell(58 - 40 * math.cos(a), 88 + 3 * math.sin(a), 4.6, 2.6, (176, 180, 190), (120, 126, 140), dv=0.3)
    R = 24
    for dx, f in ((-0.62, 0.74), (0.62, 0.74), (-0.34, 0.9), (0.34, 0.9), (0, 1.0)):       # bi khong lo
        c.ell(58 + dx * R, 62, R * 0.5, R * 0.84 * f + 2, (255, 156, 40), (226, 98, 20), dv=0.5, sang=(58 + dx * R - 3, 50, 4, 5, 0.3))
    _mat_bi(c, 58, 62, 21)
    _mu_pt(c, 58, 44, 15)
    _bi(c, 24, 80, 7.5, True, True); _bi(c, 92, 81, 6.6, True, True)
    c.poly([(30, 62), (36, 56), (44, 60), (42, 70), (34, 72)], (250, 252, 255), (214, 224, 244))        # ma nho
    c.ell(35.6, 62.6, 0.9, 1.2, (40, 40, 60), vien=None); c.ell(39.2, 63, 0.9, 1.2, (40, 40, 60), vien=None)
    for x in (12, 104, 46, 72):
        c.hoa(x, 90, 2.6, [(255, 150, 60), (200, 120, 250)][x % 2])
    return c.xong()


# ------------------------------------------------------------------ ban 34: vat GIUA QUANG TRUONG Cong vien theo chu de
# (quan tri 05/12: "ve cay thong hoac trang tri theo chu de no o day, chinh giua nhu nay, cay thong phai to dep, halowin thi thay bang bi,
# qua bi, voi ca them chu de co hon ... o day se co mot dau lau to dep")

def cay_thong_to():
    """cay thong Noel TO: 6 tang la ru, tuyet tren mep tang, day kim tuyen vang xoan, 30 qua chau 5 mau co bong sang, 34 bong den nho, sao
    vang lon tren dinh, chau do vien vang, 4 hop qua duoi goc"""
    c = Cv(112, 170)
    X = 56
    # chau
    c.rrect(X - 19, 150, X + 19, 167, 3, (214, 46, 52), (150, 20, 34), sang=(X - 8, 154, 8, 3, 0.35))
    c.rrect(X - 21, 147, X + 21, 152.5, 2, (255, 214, 90), (226, 160, 40), dv=0.4)
    c.rrect(X - 4, 138, X + 4, 149, 1.2, GO, GO2)
    rnd = random.Random(2412)
    tang = ((140, 50, 30), (118, 44, 30), (97, 37, 29), (77, 30, 27), (58, 23, 25), (40, 16, 22))     # (day tang, nua rong, cao)
    for i, (y, w, h) in enumerate(tang):
        dinh = y - h
        pts = [(X - w, y)]
        n = 7
        for k in range(n):                                     # mep duoi gon song (canh la ru xuong)
            x0 = X - w + 2 * w * k / n
            x1 = X - w + 2 * w * (k + 1) / n
            pts += [((x0 + x1) / 2, y + 3.2), (x1, y)]
        pts += [(X + w * 0.5, y - h * 0.45), (X, dinh), (X - w * 0.5, y - h * 0.45)]
        c.poly(pts, (66, 178, 96), (18, 96, 56), dv=0.55, sang=(X - w * 0.35, y - h * 0.55, w * 0.32, h * 0.22, 0.18))
        # bong toi giua than (khoi) + tuyet tren mep tang
        c.poly([(X - w * 0.12, y + 1), (X, dinh + h * 0.35), (X + w * 0.55, y + 1)], (34, 120, 70), (14, 80, 48), vien=None)
        for k in range(n):
            x = X - w + 2 * w * (k + 0.5) / n
            c.ell(x, y + 1.6, w / n * 0.9, 1.9, (250, 252, 255), (206, 222, 244), vien=None, sang=(x - 1, y + 1, 1.5, 0.8, 0.6))
        c.poly([(X - w * 0.42, y - h * 0.62), (X, dinh + 0.5), (X + w * 0.42, y - h * 0.62), (X + w * 0.2, y - h * 0.55), (X, y - h * 0.62),
                (X - w * 0.2, y - h * 0.55)], (250, 252, 255), (214, 228, 246), vien=None)
    # day kim tuyen vang xoan quanh cay
    for i, (y, w, h) in enumerate(tang[:-1]):
        pts = []
        for k in range(17):
            t = k / 16.0
            pts.append((X - w * 0.92 + 2 * w * 0.92 * t, y - h * (0.28 + 0.36 * t) + 1.5 * math.sin(t * 9)))
        c.line(pts, 1.6, (255, 214, 80), (176, 120, 20), 0.25, sang=None)
    # qua chau
    mau = [(232, 40, 52), (255, 200, 50), (60, 140, 255), (236, 236, 250), (250, 110, 200)]
    for i in range(30):
        tt = tang[rnd.randrange(len(tang) - 1)]
        y = tt[0] - rnd.uniform(4, tt[2] - 6)
        w = tt[1] * (1 - (tt[0] - y) / tt[2]) * 0.85
        x = X + rnd.uniform(-w, w)
        m = mau[i % 5]; r = rnd.uniform(2.6, 4.2)
        c.line([(x, y - r - 1.6), (x, y - r)], 0.6, (220, 190, 120))
        c.ell(x, y, r, r, m, toi(m, 0.62), dv=0.35, sang=(x - r * 0.35, y - r * 0.38, r * 0.35, r * 0.3, 0.9))
    # bong den nho
    for i in range(34):
        tt = tang[rnd.randrange(len(tang))]
        y = tt[0] - rnd.uniform(2, tt[2] - 3)
        w = tt[1] * (1 - (tt[0] - y) / tt[2]) * 0.9
        x = X + rnd.uniform(-w, w)
        m = [(255, 244, 170), (255, 170, 90), (170, 230, 255)][i % 3]
        c.ell(x, y, 1.3, 1.3, m, toi(m, 0.85), vien=None, sang=(x, y, 1.3, 1.3, 1.0))
    # sao dinh
    c.sao(X, 14, 13, (255, 240, 120), (248, 172, 30), dv=0.6, sang=(X - 3, 10, 5, 4, 0.7))
    c.sao(X, 14, 6.5, (255, 252, 220), (255, 222, 120), vien=None)
    # hop qua
    for x, w, h, m, n in ((24, 15, 12, (60, 150, 255), (255, 230, 90)), (12, 11, 9, (240, 60, 80), (255, 255, 255)),
                          (88, 15, 13, (250, 110, 200), (255, 230, 90)), (100, 10, 8, (90, 200, 120), (240, 60, 80))):
        _hop(c, x - w / 2, 167 - h, w, h, m, n)
    return c.xong()


def bi_khong_lo():
    """qua bi ngo KHONG LO khac mat sang ruc tu trong, cuong + day leo + la, 4 bi nho, nen, mu phu thuy nghieng tren dinh"""
    c = Cv(136, 128)
    X, Y, R = 68, 82, 40
    for sx in (-1, 1):                                                                     # day leo
        c.line([(X + sx * 10, Y - R + 2), (X + sx * 30, Y - R - 8), (X + sx * 48, Y - R + 6), (X + sx * 58, Y - 6), (X + sx * 50, Y + 22)], 1.8,
               (96, 150, 60), (56, 100, 40), 0.35)
        for lx, ly, g in ((X + sx * 32, Y - R - 6, -20 * sx), (X + sx * 56, Y - 4, 70 * sx), (X + sx * 50, Y + 20, 120 * sx)):
            c.la(lx, ly, 6.5, g, (100, 170, 70))
    for dx, f in ((-0.78, 0.66), (0.78, 0.66), (-0.5, 0.84), (0.5, 0.84), (-0.22, 0.96), (0.22, 0.96), (0, 1.0)):
        c.ell(X + dx * R, Y, R * 0.42, R * 0.86 * f + 3, (255, 152, 36), (214, 84, 14), dv=0.6, sang=(X + dx * R - 5, Y - R * 0.42, 6, 7, 0.32))
    c.rrect(X - 4.5, Y - R - 12, X + 5, Y - R + 4, 1.4, (110, 150, 56), (64, 100, 36), dv=0.45)                       # cuong
    c.line([(X + 4, Y - R - 10), (X + 12, Y - R - 16), (X + 18, Y - R - 12)], 1.2, (96, 140, 50), (60, 100, 40), 0.3)
    # mat khac: sang ruc tu trong (vang -> cam), vien nau
    m1, v1 = (255, 244, 150), (140, 56, 10)
    c.poly([(X - 30, Y - 4), (X - 9, Y - 4), (X - 19, Y - 26)], m1, vien=v1, dv=0.5, sang=(X - 19, Y - 10, 6, 6, 0.8))
    c.poly([(X + 30, Y - 4), (X + 9, Y - 4), (X + 19, Y - 26)], m1, vien=v1, dv=0.5, sang=(X + 19, Y - 10, 6, 6, 0.8))
    c.poly([(X - 4, Y + 4), (X + 4, Y + 4), (X, Y - 5)], m1, vien=v1, dv=0.5)
    mieng = [(X - 34, Y + 10)]
    for k in range(9):
        x = X - 34 + 68 * (k + 1) / 9.0
        mieng.append((x - 3.8, Y + (17 if k % 2 == 0 else 12)))
        mieng.append((x, Y + 10 + (6 if k % 2 else 0)))
    mieng += [(X + 34, Y + 10), (X + 22, Y + 30), (X, Y + 34), (X - 22, Y + 30)]
    c.poly(mieng, (255, 200, 70), (255, 120, 20), vien=v1, dv=0.5, sang=(X, Y + 22, 18, 6, 0.75))
    _mu_pt(c, X + 6, Y - R - 2, 15)
    for x, r in ((14, 9.5), (122, 10.5), (30, 7.2), (106, 7.6)):                             # bi nho
        _bi(c, x, 118, r, True, True)
    for x in (44, 92):                                                                        # nen
        c.rrect(x - 2.6, 108, x + 2.6, 124, 0.8, (250, 244, 226), (214, 200, 170), dv=0.35)
        c.ell(x, 105, 2.0, 3.6, (255, 236, 140), (255, 150, 40), vien=None, sang=(x, 105, 2, 3.4, 1.0))
    return c.xong()


def dau_lau_to():
    """chu de Co hon: DAU LAU KHONG LO tren dong xuong / da: so trang nga co bong, 2 sung cong do tham, mat lua do ruc, rang, vet nut,
    xich, 2 cay nen do, lua do bay quanh"""
    c = Cv(136, 132)
    X = 68
    DA, DA2 = (70, 46, 54), (36, 20, 28)
    c.ell(X, 122, 58, 10, DA, DA2, dv=0.6)                                                         # dong da / xuong
    for x, y, r in ((22, 116, 9), (112, 117, 10), (40, 120, 7), (96, 121, 7), (68, 124, 8)):
        c.ell(x, y, r, r * 0.7, (92, 64, 74), DA2, dv=0.4)
    for x0, y0, x1, y1 in ((10, 114, 34, 106), (104, 104, 126, 114), (44, 126, 62, 118)):        # xuong
        c.line([(x0, y0), (x1, y1)], 2.6, (232, 222, 206), (150, 136, 126), 0.35)
        for xx, yy in ((x0, y0), (x1, y1)):
            c.ell(xx, yy - 1, 2.2, 2.2, (240, 232, 218), (160, 146, 136), dv=0.3)
    for sx in (-1, 1):                                                                              # sung cong
        c.poly([(X + sx * 26, 46), (X + sx * 40, 30), (X + sx * 50, 12), (X + sx * 47, 2), (X + sx * 44, 14), (X + sx * 34, 28), (X + sx * 18, 38)],
               (170, 30, 40), (70, 8, 18), dv=0.55, sang=(X + sx * 40, 22, 3, 6, 0.35))
    # so
    c.ell(X, 58, 34, 33, (246, 238, 222), (176, 160, 150), dv=0.7, sang=(X - 12, 42, 12, 9, 0.45))
    c.poly([(X - 30, 66), (X - 25, 92), (X - 14, 100), (X + 14, 100), (X + 25, 92), (X + 30, 66)], (240, 230, 214), (170, 152, 144), dv=0.65)
    c.ell(X - 27, 74, 7, 9, (226, 214, 198), (150, 136, 128), vien=None)                          # go ma
    c.ell(X + 27, 74, 7, 9, (226, 214, 198), (150, 136, 128), vien=None)
    for sx in (-1, 1):                                                                              # hoc mat + mat lua
        c.ell(X + sx * 14, 64, 11, 10, (36, 10, 16), (10, 0, 4), dv=0.4)
        c.ell(X + sx * 14, 65, 6.4, 6.0, (255, 40, 30), (150, 0, 12), vien=None)
        c.ell(X + sx * 14, 65, 3.6, 3.4, (255, 150, 70), (240, 40, 20), vien=None, sang=(X + sx * 14, 64, 2.4, 2.2, 0.6))
        c.ell(X + sx * 14 - 0.8, 64, 1.2, 1.2, (255, 236, 190), (255, 200, 140), vien=None)
    c.poly([(X, 74), (X - 5, 84), (X - 2, 86), (X, 84), (X + 2, 86), (X + 5, 84)], (40, 12, 18), (12, 2, 6), dv=0.35)     # mui
    c.rrect(X - 20, 88, X + 20, 100, 2, (30, 8, 14), (10, 0, 4), dv=0.3)                         # mieng
    for k in range(8):
        x = X - 18 + k * 5.1
        c.rrect(x, 88.5, x + 4.4, 94, 0.9, (250, 244, 232), (198, 186, 174), dv=0.25)
        c.rrect(x, 95, x + 4.4, 99.5, 0.9, (240, 232, 220), (190, 176, 166), dv=0.25)
    c.line([(X + 4, 26), (X + 10, 36), (X + 6, 44), (X + 13, 52)], 0.9, (110, 92, 92))       # vet nut
    c.line([(X - 20, 32), (X - 14, 40), (X - 18, 46)], 0.8, (110, 92, 92))
    # xich
    for sx in (-1, 1):
        for k in range(7):
            x = X + sx * (30 + k * 4.2); y = 86 + k * 3.4
            c.ell(x, y, 2.4, 1.6, (150, 140, 150), (80, 72, 86), dv=0.3)
    for x in (26, 110):                                                                              # nen do
        c.rrect(x - 3, 92, x + 3, 112, 1, (200, 30, 40), (120, 10, 24), dv=0.4)
        c.ell(x, 89, 2.4, 4.4, (255, 220, 140), (255, 80, 30), vien=None, sang=(x, 88, 2.6, 4, 1.0))
    rnd = random.Random(15)
    for i in range(14):                                                                              # tan lua do bay
        x = X + rnd.uniform(-56, 56); y = rnd.uniform(8, 100)
        c.ell(x, y, 1.1, 1.1, (255, 120, 60), (220, 30, 20), vien=None, sang=(x, y, 1.2, 1.2, 1.0))
    return c.xong()


def la_thu():
    c = Cv(30, 14)
    rnd = random.Random(41)
    for i, (x, y) in enumerate(((6, 8), (15, 5.4), (23, 9), (11, 10.6), (19.6, 10.4))):
        m = [(255, 140, 40), (236, 80, 40), (255, 200, 60), (250, 110, 30), (255, 170, 50)][i]
        c.sao(x, y, 4.4, m, toi(m, 0.78), n=5, trong=0.5, goc=rnd.uniform(0, 72), dv=0.3)
    return c.xong()


def mang_tuyet():
    """mang tuyet PHANG tren san (anh mau Giang sinh): vet tuyet det, mep xanh nhat - nam sat dat, nhan vat di de len"""
    c = Cv(56, 16)
    c.ell(28, 9.4, 26.5, 5.6, (214, 230, 248), None, vien=None)
    c.ell(27, 8.2, 25.0, 4.9, (255, 255, 255), (236, 244, 255), vien=None)
    c.ell(17, 6.8, 10.5, 2.6, (255, 255, 255), None, vien=None)
    c.ell(39, 9.0, 9.0, 2.2, (246, 250, 255), None, vien=None)
    return c.xong()


def mang_nhen():
    c = Cv(34, 34)
    for i in range(6):
        a = math.radians(i * 18)
        c.line([(1, 1), (1 + 32 * math.cos(a), 1 + 32 * math.sin(a))], 0.5, (255, 255, 255), (150, 160, 180), 0.2)
    for r in (9, 17, 25, 31):
        c.arc(1, 1, r, r, 0, 90, 0.45, (255, 255, 255), (150, 160, 180), n=12, dv=0.2)
    c.ell(15, 13, 1.6, 2.0, (50, 44, 60), vien=None)
    return c.xong()


def bu_nhin_bi():
    c = Cv(40, 58)
    c.rrect(6, 44, 34, 57, 2, (238, 204, 110), (204, 156, 66)); c.line([(7, 50.5), (33, 50.5)], 0.8, (150, 96, 40))
    c.rrect(18.6, 26, 21, 46, 0.8, GO, GO2); c.rrect(5, 28, 35, 31, 1, GO, GO2)
    c.poly([(11, 27), (29, 27), (31, 45), (9, 45)], (80, 110, 200), (50, 70, 150))
    c.poly([(5, 27.6), (11, 27), (11, 33), (5, 32)], (236, 80, 70), (190, 50, 50)); c.poly([(35, 27.6), (29, 27), (29, 33), (35, 32)], (236, 80, 70), (190, 50, 50))
    for x in (3.4, 36.6):
        for dy in (-1.6, 0, 1.6):
            c.line([(x - 1.2, 29.6 + dy * 1.4), (x + 1.2, 29.6 + dy)], 0.7, (236, 200, 100), (170, 120, 40), 0.25)
    _bi(c, 20, 19, 8.2, True, True)
    _mu_pt(c, 20, 12.5, 6.6)
    return c.xong()


def cay_den():
    """cay den lap lanh: non trang xanh ket bang nhieu bong tuyet / dom sang, sao tren dinh"""
    c = Cv(38, 66)
    rnd = random.Random(51)
    c.poly([(19, 6), (35, 62), (3, 62)], (222, 242, 255), (170, 214, 250), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 110 // 255))
    for i in range(46):
        y = rnd.uniform(11, 61)
        hw = (y - 6) / 56.0 * 15.5
        x = 19 + rnd.uniform(-hw, hw)
        r = rnd.uniform(1.3, 2.6)
        if i % 3 == 0:
            c.sao(x, y, r * 1.2, (255, 255, 255), None, vien=(150, 200, 244), n=6, trong=0.4, dv=0.25)
        else:
            c.ell(x, y, r * 0.6, r * 0.6, (255, 255, 255), vien=(160, 206, 246), dv=0.25)
    c.sao(19, 6.4, 5.4, (236, 250, 255), (170, 220, 255), vien=(110, 170, 230), dv=0.4)
    return c.xong()


def gau_trang():
    c = Cv(40, 42)
    TR = (252, 253, 255); TR2 = (206, 214, 230)
    c.ell(11, 8, 4.0, 4.0, TR, TR2); c.ell(29, 8, 4.0, 4.0, TR, TR2)
    c.ell(20, 29, 13, 12, TR, TR2); c.ell(9, 37.6, 5.2, 3.8, TR, TR2); c.ell(31, 37.6, 5.2, 3.8, TR, TR2)
    c.ell(20, 14, 11, 10, TR, TR2, sang=(16, 10, 3, 2.4, 0.5))
    c.ell(20, 17.6, 4.6, 3.4, (255, 255, 255), (226, 232, 244), dv=0.3)
    c.ell(20, 16.2, 1.5, 1.1, (50, 50, 60), vien=None); c.arc(15.4, 12.6, 1.6, 1.2, 200, 340, 0.6, (50, 50, 60), n=8); c.arc(24.6, 12.6, 1.6, 1.2, 200, 340, 0.6, (50, 50, 60), n=8)
    c.rrect(10.5, 21.6, 29.5, 25.4, 1.6, (90, 160, 236), (50, 110, 200)); c.rrect(23, 24, 26.6, 33, 1.2, (90, 160, 236), (50, 110, 200))
    c.ell(10, 28, 3.4, 4.2, TR, TR2); c.ell(30, 28, 3.4, 4.2, TR, TR2)
    return c.xong()


def xe_tuyet():
    c = Cv(64, 44)
    DO = (226, 50, 56); DO2 = (170, 26, 40); VANG = (255, 214, 80); VANG2 = (226, 160, 40)
    c.arc(30, 36, 26, 5, 20, 160, 1.3, VANG, VANG2, n=16, dv=0.35); c.arc(6, 34, 4, 5, 90, 270, 1.3, VANG, VANG2, n=10, dv=0.35)      # can truot
    c.line([(16, 40), (16, 34)], 1.0, VANG, VANG2, 0.3); c.line([(44, 40), (44, 34)], 1.0, VANG, VANG2, 0.3)
    _hop(c, 24, 8, 12, 12, (80, 190, 110), (255, 220, 90)); _hop(c, 36, 4, 12, 15, (80, 150, 240), (255, 255, 255)); _hop(c, 14, 12, 11, 10, (255, 200, 60), (236, 70, 80))
    c.poly([(4, 20), (10, 16), (14, 22), (50, 22), (56, 10), (62, 12), (58, 34), (10, 34), (5, 28)], DO, DO2)                        # than xe
    c.poly([(8, 19), (12, 17.4), (15, 23), (50, 23), (55.4, 12.6), (59, 13.6), (57.6, 17), (53, 26), (12, 26)], (255, 255, 255), (226, 232, 244), vien=None)   # vien tuyet
    c.sao(22, 29.6, 2.2, VANG, None, vien=None); c.sao(34, 29.6, 2.2, VANG, None, vien=None); c.sao(46, 29.6, 2.2, VANG, None, vien=None)
    return c.xong()


def qua_cau():
    c = Cv(32, 40)
    c.poly([(5, 39), (27, 39), (24.4, 30), (7.6, 30)], (226, 50, 56), (170, 26, 40)); c.rrect(4, 36.4, 28, 39.6, 1, (255, 214, 80), (226, 160, 40), dv=0.3)
    c.ell(16, 17, 14, 14, (214, 238, 255), (150, 200, 244), vien=(90, 140, 200), dv=0.45)
    c.ell(16, 27, 10.5, 3.4, (255, 255, 255), (226, 236, 250), vien=None)
    for y, w in ((24, 6.4), (19, 5.0), (14.4, 3.6)):
        c.poly([(16 - w, y), (16, y - 7), (16 + w, y)], (60, 170, 90), (26, 110, 60), dv=0.3)
    c.sao(16, 7.4, 2.4, (255, 232, 90), (250, 176, 30), dv=0.25)
    for x, y in ((8, 12), (24, 10), (22, 21), (9, 21), (13, 5.4), (25.4, 16)):
        c.ell(x, y, 0.8, 0.8, (255, 255, 255), vien=None)
    c.ell(10.4, 10, 2.6, 4.2, (255, 255, 255), vien=None)
    return c.xong()


def bo_hoa():
    c = Cv(32, 38)
    c.poly([(9, 22), (23, 22), (19, 37), (13, 37)], (255, 190, 214), (240, 130, 170))
    c.poly([(11, 28), (21, 28), (20.4, 31), (11.6, 31)], (255, 255, 255), (236, 226, 240), dv=0.3)
    rnd = random.Random(61)
    for i in range(6):
        c.la(16 + rnd.uniform(-9, 9), 18 + rnd.uniform(-2, 3), 4.4, rnd.uniform(0, 360), XANH)
    for x, y in ((9, 13), (16, 9), (23, 13), (12.4, 19), (19.6, 19), (16, 15)):
        c.ell(x, y, 4.2, 4.0, (240, 50, 80), (180, 20, 56), sang=(x - 1.2, y - 1.4, 1.2, 1.0, 0.45))
        c.arc(x, y, 2.0, 1.8, 30, 300, 0.6, (150, 10, 44), n=10)
    return c.xong()


def bong_tim():
    c = Cv(40, 64)
    for x, y in ((13, 30), (27, 30), (20, 34)):
        c.line([(x, y), (20, 63)], 0.5, (150, 150, 160))
    for x, y, r, m in ((11, 18, 9.0, (255, 120, 160)), (29, 18, 9.0, (236, 50, 90)), (20, 12, 10.5, (255, 80, 120))):
        c.tim(x, y, r, m, toi(m, 0.76))
    return c.xong()


def banh_kem():
    c = Cv(46, 50)
    c.ell(23, 44, 21, 5, (236, 236, 244), (190, 194, 214))
    for y0, y1, w, m in ((30, 44, 18, (255, 190, 214)), (19, 31, 13, (255, 236, 170)), (10, 20, 8.5, (190, 226, 255))):
        c.rrect(23 - w, y0, 23 + w, y1, 2.4, m, toi(m, 0.82))
        for i in range(int(w * 2 / 4.2)):
            x = 23 - w + 2.4 + i * 4.2
            c.ell(x, y0 + 1.0, 2.3, 2.6, (255, 255, 255), (236, 240, 250), dv=0.3)
    for x, m in ((17, (255, 90, 90)), (23, (255, 200, 60)), (29, (90, 170, 255))):
        c.rrect(x - 0.8, 3.6, x + 0.8, 10, 0.3, m, toi(m, 0.8), dv=0.25)
        c.poly([(x, 0.2), (x + 1.3, 2.6), (x, 3.8), (x - 1.3, 2.6)], (255, 226, 90), (255, 150, 40), dv=0.25)
    for x, y, m in ((11, 37, (255, 90, 110)), (23, 38, (120, 200, 120)), (35, 37, (120, 160, 255)), (15, 25, (255, 150, 60)), (31, 25, (200, 120, 250))):
        c.ell(x, y, 1.8, 1.8, m, toi(m, 0.75), dv=0.25)
    return c.xong()


def _khe(bac):
    """cay khe cua nong trai, 5 bac (0 cay non .. 4 co thu ngan nam). Neo chan giua; tam tan cay cach chan ~40 (cho qua khe game ve)."""
    W = [70, 80, 90, 100, 108][bac]; H = [76, 84, 92, 100, 106][bac]
    c = Cv(W, H)
    rnd = random.Random(170 + bac)
    cx = W / 2.0
    ty = H - 2.5
    tr = [3.0, 3.8, 4.6, 5.4, 6.0][bac]                                                 # nua be rong than
    VO = [(160, 112, 66), (156, 108, 64), (146, 102, 64), (132, 108, 84), (126, 108, 92)][bac]
    VO2 = toi(VO, 0.62)
    rx = W / 2.0 - 6; ry = [23, 26, 29, 32, 34][bac]
    cy = ty - 18 - ry * 0.92
    c.ell(cx, ty + 0.4, tr * 4.2, 2.0, (70, 120, 60), None, vien=None)                    # vet co duoi goc
    # than cong nhe + 2 canh
    c.poly([(cx - tr * 2.4, ty), (cx - tr * 1.05, ty - 5), (cx - tr * 0.8, cy + ry * 0.5), (cx + tr * 0.8, cy + ry * 0.5), (cx + tr * 1.15, ty - 5), (cx + tr * 2.6, ty),
            (cx + tr * 0.9, ty - 1.4), (cx, ty - 0.2), (cx - tr * 0.9, ty - 1.4)], VO, VO2)
    c.line([(cx - tr * 0.4, cy + ry * 0.78), (cx - rx * 0.5, cy + ry * 0.2)], tr * 0.8, VO, VO2, 0.4)
    c.line([(cx + tr * 0.4, cy + ry * 0.74), (cx + rx * 0.52, cy + ry * 0.16)], tr * 0.8, VO, VO2, 0.4)
    c.line([(cx - tr * 0.3, ty - 4), (cx - tr * 0.3, cy + ry * 0.6)], tr * 0.5, tron(VO, (255, 255, 255), 0.22), None)      # vet sang doc than
    for i in range(2 + bac):
        yy = ty - 5 - i * 3.6
        c.arc(cx + rnd.uniform(-0.6, 0.6), yy, tr * 0.6, 1.2, 200, 340, 0.4, toi(VO, 0.58), n=6)
    if bac >= 3:                                                                         # reu tren than gia
        for i in range(5):
            c.ell(cx + rnd.uniform(-tr * 0.8, tr * 0.8), ty - rnd.uniform(3, 16), 1.6, 1.1, (120, 160, 74), (88, 128, 58), vien=None)
    DAM = [(48, 150, 62), (44, 146, 60), (40, 138, 60), (36, 128, 58), (40, 134, 62)][bac]
    VUA = [(104, 204, 76), (98, 198, 74), (90, 188, 72), (80, 176, 70), (88, 184, 76)][bac]
    SANG = [(184, 240, 104), (176, 236, 100), (164, 228, 96), (150, 216, 92), (170, 230, 104)][bac]
    # la nhon quanh ria (tan cay khe: la kep nho) - pha vo dang tron
    nr = 22 + bac * 4
    for i in range(nr):
        a = 2 * math.pi * i / nr + rnd.uniform(-0.08, 0.08)
        d = rnd.uniform(0.92, 1.06)
        c.la(cx + rx * d * math.cos(a), cy + ry * d * math.sin(a), rnd.uniform(4.6, 6.2), math.degrees(a) + rnd.uniform(-25, 25), DAM)
    # khoi tan: 3 lop cum la, sang dan ve phia tren - trai
    n1 = 10 + bac * 2
    for i in range(n1):
        a = 2 * math.pi * i / n1
        r = rnd.uniform(8.0, 10.5)
        c.ell(cx + (rx - r * 0.75) * math.cos(a), cy + (ry - r * 0.75) * math.sin(a), r, r * 0.94, DAM, toi(DAM, 0.78), dv=0.45)
    c.ell(cx, cy, rx - 7, ry - 6, VUA, DAM, vien=None)
    n2 = 9 + bac * 2
    for i in range(n2):
        a = 2 * math.pi * i / n2 + 0.3
        r = rnd.uniform(6.5, 9.0)
        x, y = cx - 2 + (rx - 13) * 0.9 * math.cos(a), cy - 3 + (ry - 11) * 0.9 * math.sin(a)
        c.ell(x, y, r, r * 0.9, VUA, toi(VUA, 0.8), vien=toi(DAM, 0.72), dv=0.3)
    for i in range(7 + bac * 2):
        a = rnd.uniform(math.pi * 0.85, math.pi * 1.95)
        d = rnd.uniform(0.1, 0.72)
        r = rnd.uniform(4.6, 6.8)
        x, y = cx - 3 + (rx - 13) * d * math.cos(a), cy - 4 + (ry - 11) * d * math.sin(a)
        c.ell(x, y, r, r * 0.86, SANG, VUA, vien=toi(VUA, 0.74), dv=0.25, sang=(x - r * 0.3, y - r * 0.35, r * 0.32, r * 0.24, 0.45))
    # la nho ro tung chiec o mat truoc
    for i in range(20 + bac * 6):
        a = rnd.uniform(0, 2 * math.pi); d = rnd.uniform(0.15, 0.95)
        x, y = cx + (rx - 4) * d * math.cos(a), cy + (ry - 4) * d * math.sin(a)
        sang = (x - cx) * 0.5 + (y - cy) < 0
        c.la(x, y, rnd.uniform(2.6, 3.6), rnd.uniform(0, 360), SANG if sang else VUA)
    for i in range(4 + bac):                                                             # chum hoa khe tim hong
        a = rnd.uniform(0, 2 * math.pi); d = rnd.uniform(0.35, 0.85)
        x, y = cx + (rx - 7) * d * math.cos(a), cy + (ry - 7) * d * math.sin(a)
        c.hoa(x, y, 1.9, (240, 150, 220), nhuy=(255, 240, 150)); c.hoa(x + 2.6, y + 1.4, 1.5, (250, 190, 230), nhuy=(255, 240, 150))
    if bac >= 4:                                                                         # co thu ngan nam: la vang kim
        for i in range(14):
            a = rnd.uniform(0, 2 * math.pi); d = rnd.uniform(0.3, 1.0)
            c.la(cx + (rx - 4) * d * math.cos(a), cy + (ry - 4) * d * math.sin(a), 3.4, rnd.uniform(0, 360), (252, 216, 84))
    return c.xong()


def khe_0():
    return _khe(0)


def khe_1():
    return _khe(1)


def khe_2():
    return _khe(2)


def khe_3():
    return _khe(3)


def khe_4():
    return _khe(4)


def lap_lanh():
    c = Cv(9, 9)
    c.sao(4.5, 4.5, 4.2, (255, 255, 255), None, vien=None, n=4, trong=0.22, goc=0)
    c.ell(4.5, 4.5, 1.1, 1.1, (255, 255, 255), vien=None)
    return c.xong()


def _mem(w, h, f):
    """anh mem (do trong suot lien tuc) w x h diem logic: f(u, v) voi u, v trong [-1, 1] -> (r, g, b, a 0..255) tung diem"""
    im = Image.new('RGBA', (w * S, h * S), (0, 0, 0, 0))
    px = im.load()
    for y in range(h * S):
        v = (y + 0.5) / (h * S) * 2 - 1
        for x in range(w * S):
            u = (x + 0.5) / (w * S) * 2 - 1
            r, g, b, a = f(u, v)
            if a > 0:
                px[x, y] = (int(r), int(g), int(b), max(0, min(255, int(a))))
    return im


def vong():
    """vong sang duoi chan nhan vat cua minh (elip det, vien sang mem + long nhat)"""
    def f(u, v):
        d = math.sqrt(u * u + v * v)
        a = 170 * math.exp(-((d - 0.80) / 0.085) ** 2)
        if d < 0.80:
            a += 34 * (d / 0.80) ** 2
        return 255, 240, 170, a
    return _mem(36, 15, f)


def _bui(ban, duc):
    def f(u, v):
        a = 0.0
        for (cx, cy, r) in ((-0.34, 0.10, 0.52), (0.30, 0.16, 0.48), (0.0, -0.22, 0.56)):
            d = math.hypot((u - cx * ban) / (r * ban), (v - cy * ban) / (r * ban))
            if d < 1:
                a = max(a, (1 - d * d) ** 1.4)
        return 226, 212, 186, a * duc
    return _mem(18, 12, f)


def bui_0():
    return _bui(0.55, 205)


def bui_1():
    return _bui(0.72, 165)


def bui_2():
    return _bui(0.88, 112)


def bui_3():
    return _bui(1.0, 58)


# ------------------------------------------------------------------ nut giao dien (ban HD dot 3): tu ve, kieu nut trang
# bo goc co bieu tuong + nut MENU hinh the mau xanh vien trang
def _bong_nut(c, x0, y0, x1, y1, r, lech=1.3, mo=0.9, duc=86):
    """bong mo duoi 1 nut bo goc"""
    m = c._mask()
    ImageDraw.Draw(m).rounded_rectangle([x0 * U, (y0 + lech) * U, x1 * U, (y1 + lech) * U], radius=r * U, fill=duc)
    m = m.filter(ImageFilter.GaussianBlur(mo * U))
    c.im.paste(Image.new('RGBA', c.im.size, (8, 26, 54, 255)), (0, 0), m)


def _tam_nut():
    """tam nut trang bo goc 24 x 24 (anh 26 x 28: chua cho cho bong)"""
    c = Cv(26, 28)
    _bong_nut(c, 1.6, 1.6, 24.4, 24.6, 6)
    c.rrect(1, 1, 25, 25, 6.2, (255, 255, 255), (222, 232, 245), vien=(104, 128, 160), dv=0.42)
    c.rrect(2.3, 2.3, 23.7, 12.5, 4.6, (255, 255, 255), None, vien=None)           # mang sang nua tren
    return c


def nut_thu():
    c = _tam_nut()
    c.rrect(5.6, 8.0, 20.4, 18.6, 1.5, (255, 248, 222), (250, 224, 150), vien=(170, 112, 40), dv=0.5)
    c.line([(6.2, 18.0), (11.4, 13.4)], 0.55, (214, 170, 96))
    c.line([(19.8, 18.0), (14.6, 13.4)], 0.55, (214, 170, 96))
    c.poly([(5.9, 8.4), (20.1, 8.4), (13.0, 14.6)], (255, 252, 236), (252, 236, 188), vien=(170, 112, 40), dv=0.42)
    return c.xong()


def nut_chat():
    c = _tam_nut()
    m = c._mask()
    d = ImageDraw.Draw(m)
    d.ellipse([(13 - 7.7) * U, (11.8 - 5.9) * U, (13 + 7.7) * U, (11.8 + 5.9) * U], fill=255)
    d.polygon([(8.4 * U, 15.6 * U), (6.8 * U, 20.4 * U), (12.6 * U, 17.0 * U)], fill=255)
    c._to(m, (104, 192, 252), (30, 124, 226), (20, 86, 172), 0.5, sang=(11.0, 8.9, 5.2, 1.9, 0.5))
    for i in range(3):
        c.ell(9.6 + i * 3.4, 12.0, 1.05, 1.05, (255, 255, 255), vien=None)
    return c.xong()


def nut_cam_xuc():
    c = _tam_nut()
    c.ell(13, 13, 7.8, 7.8, (255, 230, 96), (250, 182, 32), vien=(170, 106, 12), dv=0.5, sang=(10.6, 9.2, 3.6, 2.2, 0.6))
    c.ell(10.2, 11.6, 1.05, 1.55, (86, 50, 18), vien=None)
    c.ell(15.8, 11.6, 1.05, 1.55, (86, 50, 18), vien=None)
    c.arc(13, 13.4, 4.3, 3.7, 22, 158, 1.05, (86, 50, 18))
    c.ell(8.3, 14.4, 1.3, 0.9, (255, 150, 120), vien=None)
    c.ell(17.7, 14.4, 1.3, 0.9, (255, 150, 120), vien=None)
    return c.xong()


def nut_hanh_dong():
    c = _tam_nut()
    mau, v = (246, 104, 52), (150, 46, 16)
    # nguoi dang chay (hinh que net day): tay sau, chan sau, than, chan truoc, tay truoc, dau
    c.line([(13.4, 10.4), (10.0, 10.6), (8.2, 13.0)], 1.7, mau, vien=v, dv=0.42)
    c.line([(11.8, 15.0), (9.2, 17.4), (6.2, 17.8)], 2.0, mau, vien=v, dv=0.42)
    c.line([(14.3, 9.6), (11.8, 15.0)], 2.9, mau, vien=v, dv=0.42)
    c.line([(11.8, 15.0), (15.4, 16.6), (15.0, 20.8)], 2.0, mau, vien=v, dv=0.42)
    c.line([(14.0, 10.6), (17.4, 12.6), (19.6, 10.8)], 1.7, mau, vien=v, dv=0.42)
    c.ell(15.6, 6.6, 2.35, 2.35, (255, 132, 72), mau, vien=v, dv=0.42)
    return c.xong()


def nut_them():
    c = _tam_nut()
    mau = [((92, 180, 250), (36, 128, 226)), ((126, 212, 104), (58, 164, 60)), ((255, 196, 84), (242, 150, 26)), ((250, 136, 170), (228, 76, 122))]
    for i, (a, b2) in enumerate(mau):
        x = 7.0 + (i % 2) * 6.5
        y = 7.0 + (i // 2) * 6.5
        c.rrect(x, y, x + 5.5, y + 5.5, 1.5, a, b2, vien=toi(b2, 0.62), dv=0.38)
    return c.xong()


def _nut_phim(bat):
    """nut bat / tat BAN PHIM AO (ban doc): chu thap 4 huong + 1 nut tron; dang bat thi chu thap mau xanh"""
    c = _tam_nut()
    if bat:
        a, b2, v = (112, 196, 255), (34, 128, 228), (18, 84, 170)
    else:
        a, b2, v = (150, 164, 184), (98, 114, 140), (62, 76, 100)
    c.rrect(9.9, 5.2, 16.1, 20.8, 1.7, a, b2, vien=v, dv=0.45)
    c.rrect(5.2, 9.9, 20.8, 16.1, 1.7, a, b2, vien=v, dv=0.45)
    c.rrect(10.35, 5.65, 15.65, 20.35, 1.3, a, b2, vien=None)          # xoa net vien o cho 2 thanh giao nhau
    c.ell(13, 13, 1.9, 1.9, (255, 255, 255), (228, 238, 250), vien=v, dv=0.35)
    t = (255, 255, 255)
    c.poly([(13, 6.5), (14.6, 8.7), (11.4, 8.7)], t, None, vien=None)
    c.poly([(13, 19.5), (14.6, 17.3), (11.4, 17.3)], t, None, vien=None)
    c.poly([(6.5, 13), (8.7, 11.4), (8.7, 14.6)], t, None, vien=None)
    c.poly([(19.5, 13), (17.3, 11.4), (17.3, 14.6)], t, None, vien=None)
    return c.xong()


def nut_phim():
    return _nut_phim(False)


def nut_phim_bat():
    return _nut_phim(True)


def nut_dong():
    """nut DONG tron: nen trang vien xam xanh, dau X do (goc tren phai cua bang shop / ruong - theo mau quan tri gui)"""
    c = Cv(26, 28)
    _bong_nut(c, 1.6, 1.6, 24.4, 24.6, 11.4)
    c.ell(13, 13, 11.8, 11.8, (255, 255, 255), (226, 234, 246), vien=(104, 128, 160), dv=0.5)
    c.ell(13, 9.6, 8.6, 5.4, (255, 255, 255), None, vien=None)
    do, v = (232, 64, 64), (150, 28, 34)
    c.line([(8.4, 8.4), (17.6, 17.6)], 3.3, do, vien=v, dv=0.45)
    c.line([(17.6, 8.4), (8.4, 17.6)], 3.3, do, vien=v, dv=0.45)
    c.line([(9.0, 8.6), (12.2, 11.8)], 0.9, (255, 150, 140))
    return c.xong()


def nut_menu():
    """nut MENU: the nhon dau ben trai, vien trang, than xanh chuyen mau, chu trang (anh 54 x 26, nut 50 x 22 tai (1, 1))"""
    c = Cv(54, 26)

    def hinh(x0, y0, x1, y1, r, mui):
        m = c._mask()
        d = ImageDraw.Draw(m)
        d.rounded_rectangle([(mui + 6.5) * U, y0 * U, x1 * U, y1 * U], radius=r * U, fill=255)
        d.polygon([(mui * U, (y0 + y1) / 2 * U), ((mui + 7.6) * U, y0 * U), ((mui + 9.5) * U, y0 * U), ((mui + 9.5) * U, y1 * U), ((mui + 7.6) * U, y1 * U)], fill=255)
        return m
    m = hinh(0, 1.4, 51, 23.4, 4, 2.2)
    m2 = m.filter(ImageFilter.GaussianBlur(0.9 * U)).point(lambda v: v * 86 // 255)
    c.im.paste(Image.new('RGBA', c.im.size, (8, 26, 54, 255)), (0, int(1.2 * U)), m2)
    c._to(hinh(0, 1, 51, 23, 4.2, 1.0), (255, 255, 255), (232, 240, 250), (86, 116, 156), 0.4)
    c._to(hinh(0, 2.7, 49.3, 21.3, 2.9, 3.6), (112, 196, 252), (26, 108, 208), (22, 84, 170), 0.36, sang=(30, 6.6, 20, 2.6, 0.34))
    c.chu('MENU', 30.2, 11.4, 11.6, (255, 255, 255), vien=(20, 74, 156), dv=0.5)
    return c.xong()


def _bao(chu):
    c = Cv(15, 15)
    c.ell(7.5, 7.5, 5.6, 5.6, (255, 104, 88), (220, 36, 32), vien=(255, 255, 255), dv=1.05, sang=(6.2, 5.0, 2.8, 1.5, 0.45))
    c.chu(chu, 7.5, 7.2, 9.6 if len(chu) == 1 else 8.0, (255, 255, 255), None)
    return c.xong()


def _bao_n(i):
    def f():
        return _bao(str(i))
    f.__name__ = 'bao_%d' % i
    return f


def bao_n():
    return _bao('!')


# ================================================================== ban 36: GIANG SINH "PHU TUYET CA BAN DO" (quan tri gui anh mau 05/12)
# Vat nho dat ven loi di / bai co theo bo cuc tung ban do (HdTrangTri.tuDat): keo gay, keo mut, pha le bang, hop qua nho, tat Noel,
# chim canh cut, gau mu Noel, thong phu tuyet, nguoi tuyet mu Noel; cay thong BANG to dat giua (Cong vien).
TUYET = (250, 252, 255); TUYET2 = (204, 222, 244)
DO_N = (226, 48, 56); DO_N2 = (162, 22, 36)
XANH_N = (54, 160, 84); XANH_N2 = (26, 104, 56)


def _u_tuyet(c, cx, cy, rx, ry):
    """u tuyet nho duoi chan vat"""
    c.ell(cx, cy, rx, ry, TUYET, TUYET2, vien=(170, 196, 228), dv=0.3)
    c.ell(cx - rx * 0.25, cy - ry * 0.3, rx * 0.5, ry * 0.4, (255, 255, 255), None, vien=None)


def _no(c, cx, cy, s, mau, mau2):
    """no (no ruy bang) 2 canh + nut + 2 duoi"""
    c.poly([(cx, cy), (cx - 2.6 * s, cy + 3.2 * s), (cx - 1.2 * s, cy + 3.4 * s)], mau, mau2, dv=0.25)
    c.poly([(cx, cy), (cx + 2.6 * s, cy + 3.2 * s), (cx + 1.2 * s, cy + 3.4 * s)], mau, mau2, dv=0.25)
    c.ell(cx - 1.9 * s, cy - 0.5 * s, 2.0 * s, 1.4 * s, mau, mau2, dv=0.25)
    c.ell(cx + 1.9 * s, cy - 0.5 * s, 2.0 * s, 1.4 * s, mau, mau2, dv=0.25)
    c.ell(cx, cy - 0.2 * s, 0.95 * s, 0.95 * s, tron(mau, (255, 255, 255), 0.15), mau2, dv=0.25)


def keo_gay():
    """keo gay trang soc do CHEO (cat theo hinh keo), no xanh o cho cong, cam tren u tuyet"""
    c = Cv(16, 36)
    _u_tuyet(c, 7.2, 33.4, 5.6, 2.2)
    pts = [(6.4, 33 - i * 1.0) for i in range(0, 23)]                       # than thang 33 -> 11
    for i in range(1, 19):
        a = math.radians(180 - i * 10)
        pts.append((9.8 + 3.4 * math.cos(a), 11 - 3.4 * math.sin(a)))      # moc cong sang phai
    c.line(pts, 3.6, (255, 255, 255), vien=(150, 40, 48), dv=0.45)
    # mat na than keo (hep hon 1 chut de giu vien)
    m = c._mask()
    d = ImageDraw.Draw(m)
    P = [(x * U, y * U) for x, y in pts]
    d.line(P, fill=255, width=int(3.3 * U), joint='curve')
    for x, y in (P[0], P[-1]):
        r = 1.65 * U
        d.ellipse([x - r, y - r, x + r, y + r], fill=255)
    # soc cheo: moi 2,4 don vi doc theo duong
    lop = Image.new('L', c.im.size, 0)
    dl = ImageDraw.Draw(lop)
    dai = 0.0
    for k in range(1, len(pts)):
        (x0, y0), (x1, y1) = pts[k - 1], pts[k]
        seg = math.hypot(x1 - x0, y1 - y0)
        tx, ty = (x1 - x0) / seg, (y1 - y0) / seg
        nx, ny = -ty, tx
        while dai <= seg:
            px, py = x0 + tx * dai, y0 + ty * dai
            q = [(px + nx * 2.4 - tx * 0.5 + tx * 1.1, py + ny * 2.4 - ty * 0.5 + ty * 1.1), (px + nx * 2.4 + tx * 0.6 + tx * 1.1, py + ny * 2.4 + ty * 0.6 + ty * 1.1),
                 (px - nx * 2.4 + tx * 0.6 - tx * 1.1, py - ny * 2.4 + ty * 0.6 - ty * 1.1), (px - nx * 2.4 - tx * 0.5 - tx * 1.1, py - ny * 2.4 - ty * 0.5 - ty * 1.1)]
            dl.polygon([(a * U, b * U) for a, b in q], fill=255)
            dai += 2.4
        dai -= seg
    soc = ImageChops.multiply(lop, m)
    c.im.paste(Image.new('RGBA', c.im.size, tuple(DO_N) + (255,)), (0, 0), soc)
    c.line([(5.5, 31.5), (5.5, 13.5)], 0.6, (255, 230, 230))                 # vet sang
    _no(c, 6.6, 15.6, 1.0, XANH_N, XANH_N2)
    return c.xong()


def _keo_mut(mau, mau2, no, no2):
    c = Cv(20, 36)
    _u_tuyet(c, 10, 33.6, 5.4, 2.0)
    c.line([(10, 33), (10, 15)], 1.5, (250, 246, 236), vien=(176, 160, 136), dv=0.3)
    c.ell(10, 9.4, 8.4, 8.4, (255, 255, 255), (238, 242, 250), vien=toi(mau2, 0.85), dv=0.45)
    # xoan oc 2 vong
    pts = []
    for i in range(0, 120):
        t = i / 119.0
        a = t * 4.4 * math.pi
        r = 0.6 + 7.2 * t
        pts.append((10 + r * math.cos(a), 9.4 + r * math.sin(a)))
    c.line(pts, 1.9, mau, None)
    c.ell(7.4, 6.6, 2.2, 1.4, (255, 255, 255), None, vien=None)                   # bong sang
    _no(c, 10, 18.4, 1.05, no, no2)
    return c.xong()


def keo_mut():
    return _keo_mut(DO_N, DO_N2, DO_N, DO_N2)


def keo_mut2():
    return _keo_mut((60, 176, 96), XANH_N2, DO_N, DO_N2)


def pha_le():
    """cum pha le bang xanh nhat trong suot nhe, mat cat sang toi, dom sang"""
    c = Cv(28, 24)
    _u_tuyet(c, 14, 21.6, 11, 2.4)

    def tinh(x, y, dai, rong, goc, sang=1.0):
        a = math.radians(goc)
        ux, uy = math.sin(a), -math.cos(a)                  # huong len
        vx, vy = math.cos(a), math.sin(a)                   # ngang
        d = [(x - vx * rong, y - vy * rong), (x - vx * rong + ux * dai * 0.78, y - vy * rong + uy * dai * 0.78),
             (x + ux * dai, y + uy * dai), (x + vx * rong + ux * dai * 0.78, y + vy * rong + uy * dai * 0.78), (x + vx * rong, y + vy * rong)]
        c.poly(d, tron((196, 236, 255), (255, 255, 255), 0.2 * sang), (110, 178, 236), vien=(64, 120, 196), dv=0.35)
        # mat trai sang
        c.poly([d[0], d[1], d[2], (x + ux * dai * 0.5, y + uy * dai * 0.5)], (240, 252, 255), (180, 226, 255), vien=None)
        c.line([(x + ux * dai * 0.2 - vx * rong * 0.2, y + uy * dai * 0.2 - vy * rong * 0.2), (x + ux * dai * 0.85, y + uy * dai * 0.85)], 0.5, (255, 255, 255))
    tinh(7.4, 21, 10, 2.2, -24, 0.8)
    tinh(20.8, 21, 11, 2.3, 22, 0.8)
    tinh(10.6, 21.2, 14, 2.8, -8)
    tinh(17, 21.2, 17, 3.2, 6)
    tinh(13.6, 21.6, 8, 2.0, -40, 0.6)
    for x, y in ((12, 6), (21, 9), (6, 13)):
        c.sao(x, y, 1.6, (255, 255, 255), None, vien=None, n=4, trong=0.3)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 236 // 255))
    return c.xong()


def qua_nho():
    c = Cv(20, 20)
    _u_tuyet(c, 10, 18.2, 8.4, 1.8)
    _hop(c, 2.4, 6.6, 15.2, 11.4, DO_N, (255, 220, 90))
    return c.xong()


def tat_noel():
    """tat Noel do co vien long trang, keo gay + qua nho thoi ra, dua tren u tuyet"""
    c = Cv(22, 28)
    _u_tuyet(c, 11, 25.6, 9, 2.2)
    c.line([(13.5, 9), (13.5, 2.6), (15.6, 1), (17.6, 2.6)], 1.5, (255, 255, 255), vien=(150, 40, 48), dv=0.35)      # keo gay thoi ra
    c.line([(13.5, 8.6), (13.5, 6.4)], 1.2, DO_N); c.line([(13.5, 4.6), (13.5, 3.0)], 1.2, DO_N)
    c.rrect(5.4, 3.6, 11.4, 9.0, 0.8, (80, 150, 240), (40, 100, 200), dv=0.3)                # qua nho xanh duong
    c.rrect(7.8, 3.6, 9.0, 9.0, 0, (255, 255, 255), None, vien=None)
    # than tat: ong + ban chan quay phai
    c.poly([(5, 9), (16, 9), (16, 18), (20.6, 19.6), (20.8, 23.6), (17, 25), (8.6, 24.6), (5.4, 21)], DO_N, DO_N2, dv=0.45)
    c.ell(18, 22.4, 2.6, 2.4, (255, 255, 255), (226, 232, 244), dv=0.3)                    # mui tat trang
    c.rrect(3.6, 7.4, 17.4, 12.2, 2.2, (255, 255, 255), (220, 228, 242), dv=0.4)            # vien long
    c.ell(8, 9.4, 1.0, 0.8, (255, 255, 255), None, vien=None)
    c.sao(10.6, 17, 2.4, (255, 214, 80), (230, 160, 40), dv=0.25)
    return c.xong()


def _mu_noel(c, cx, cy, w, cao, nghieng=1):
    """mu Noel do: day vien trang rong w tai (cx, cy), dinh cong sang phai, qua bong trang"""
    c.poly([(cx - w / 2, cy), (cx + w / 2, cy), (cx + w * 0.62 * nghieng, cy - cao * 0.82), (cx + w * 0.2 * nghieng, cy - cao)], DO_N, DO_N2, dv=0.35)
    c.rrect(cx - w / 2 - 1, cy - 1.6, cx + w / 2 + 1, cy + 1.6, 1.4, (255, 255, 255), (224, 230, 244), dv=0.3)
    c.ell(cx + w * 0.66 * nghieng, cy - cao * 0.84, 1.8, 1.8, (255, 255, 255), (224, 230, 244), dv=0.3)


def canh_cut():
    """chim canh cut mu Noel, khan do, om hop qua"""
    c = Cv(24, 30)
    c.ell(12, 28, 8, 1.8, (196, 214, 236), None, vien=None)
    c.ell(8.6, 27.4, 2.6, 1.2, (255, 160, 40), (226, 110, 20), dv=0.25); c.ell(15.4, 27.4, 2.6, 1.2, (255, 160, 40), (226, 110, 20), dv=0.25)
    c.ell(12, 19, 8.2, 9, (48, 52, 70), (22, 24, 34), sang=(9, 14, 2.4, 3, 0.25))                  # than
    c.ell(12, 20.4, 5.6, 7, (255, 255, 255), (226, 232, 244), vien=None)                          # bung
    c.ell(4.6, 18.6, 2, 4.4, (40, 44, 60), (20, 22, 30), dv=0.3); c.ell(19.4, 18.6, 2, 4.4, (40, 44, 60), (20, 22, 30), dv=0.3)
    c.ell(12, 9.4, 6.4, 6, (48, 52, 70), (22, 24, 34))                                            # dau
    c.ell(12, 10.6, 4.4, 3.8, (255, 255, 255), (232, 236, 246), vien=None)
    c.ell(10.2, 9.6, 0.9, 1.1, (24, 24, 30), vien=None); c.ell(13.8, 9.6, 0.9, 1.1, (24, 24, 30), vien=None)
    c.ell(9.8, 9.2, 0.35, 0.35, (255, 255, 255), vien=None); c.ell(13.4, 9.2, 0.35, 0.35, (255, 255, 255), vien=None)
    c.poly([(10.6, 11.4), (13.4, 11.4), (12, 13.2)], (255, 170, 40), (236, 120, 20), dv=0.25)    # mo
    c.ell(9.2, 12, 1.0, 0.6, (255, 150, 160), None, vien=None); c.ell(14.8, 12, 1.0, 0.6, (255, 150, 160), None, vien=None)
    c.rrect(6.2, 14.2, 17.8, 16.4, 1.1, DO_N, DO_N2, dv=0.3); c.rrect(14.2, 15, 16.6, 20.6, 0.9, DO_N, DO_N2, dv=0.3)     # khan
    _mu_noel(c, 12, 5.0, 12, 6.4)
    _hop(c, 8.4, 20.6, 7.2, 5.6, (80, 190, 110), (255, 220, 90))                                 # om qua
    return c.xong()


def gau_noel():
    """gau bong trang ngoi, mu Noel, khan do"""
    c = Cv(26, 28)
    TR = (255, 251, 244); TR2 = (220, 210, 198)
    c.ell(7.2, 24.6, 4.0, 3.0, TR, TR2); c.ell(18.8, 24.6, 4.0, 3.0, TR, TR2)                    # chan
    c.ell(7.2, 24.8, 1.8, 1.4, (246, 196, 186), None, vien=None); c.ell(18.8, 24.8, 1.8, 1.4, (246, 196, 186), None, vien=None)
    c.ell(13, 19.6, 7.6, 7.2, TR, TR2)                                                            # than
    c.ell(5.6, 18, 2.4, 3.6, TR, TR2); c.ell(20.4, 18, 2.4, 3.6, TR, TR2)                        # tay
    c.ell(6.2, 6.6, 2.6, 2.6, TR, TR2); c.ell(19.8, 6.6, 2.6, 2.6, TR, TR2)                       # tai
    c.ell(13, 9.6, 7.2, 6.4, TR, TR2, sang=(10.4, 7, 2.2, 1.6, 0.4))                             # dau
    c.ell(13, 11.6, 3.2, 2.3, (255, 255, 255), (236, 230, 222), dv=0.25)
    c.ell(13, 10.8, 1.1, 0.8, (60, 44, 40), vien=None)
    c.ell(10.2, 9.0, 0.8, 1.0, (40, 30, 28), vien=None); c.ell(15.8, 9.0, 0.8, 1.0, (40, 30, 28), vien=None)
    c.ell(9.0, 11.4, 1.1, 0.6, (255, 160, 170), None, vien=None); c.ell(17.0, 11.4, 1.1, 0.6, (255, 160, 170), None, vien=None)
    c.rrect(7.2, 14.2, 18.8, 16.4, 1.1, DO_N, DO_N2, dv=0.3); c.rrect(15.2, 15, 17.6, 20.6, 0.9, DO_N, DO_N2, dv=0.3)
    _mu_noel(c, 13, 5.2, 12.6, 6.4)
    return c.xong()


def thong_tuyet():
    """thong phu tuyet day (nhu hang thong goc ban do trong anh mau)"""
    c = Cv(26, 44)
    c.rrect(11.4, 36, 14.6, 42.6, 0.8, GO, GO2)
    _u_tuyet(c, 13, 42.4, 9, 1.8)
    for i, (y, w) in enumerate(((37, 12.4), (29, 10.2), (21.4, 8), (14.4, 5.8))):
        h = 10.5 - i * 1.2
        c.poly([(13 - w, y), (13, y - h), (13 + w, y), (13 + w * 0.5, y - 1.6), (13, y + 0.4), (13 - w * 0.5, y - 1.6)], (52, 132, 110), (28, 88, 80), dv=0.35)
        # tuyet day tren moi tang
        c.poly([(13 - w * 0.86, y - 1.2), (13, y - h + 0.4), (13 + w * 0.86, y - 1.2), (13 + w * 0.56, y - 0.4), (13 + w * 0.2, y - 2.2), (13 - w * 0.2, y - 0.6), (13 - w * 0.56, y - 2.0)],
               TUYET, TUYET2, vien=(176, 200, 232), dv=0.25)
    c.ell(13, 4.6, 2.2, 1.6, TUYET, TUYET2, vien=(176, 200, 232), dv=0.25)
    return c.xong()


def nguoi_tuyet2():
    """nguoi tuyet mu Noel, khan do (ban 36: nhu anh mau)"""
    c = Cv(34, 42)
    _u_tuyet(c, 17, 39.6, 13, 2.4)
    c.line([(7, 24), (1.6, 18)], 1.0, GO2); c.line([(1.6, 18), (0.6, 15.6)], 0.7, GO2); c.line([(27, 24), (32.4, 18)], 1.0, GO2); c.line([(32.4, 18), (33.6, 15.4)], 0.7, GO2)
    c.ell(17, 30.6, 11, 9.6, TUYET, TUYET2, sang=(13, 26, 4, 3, 0.6))
    c.ell(17, 16.6, 7.8, 7.2, TUYET, TUYET2, sang=(14, 13.4, 3, 2.4, 0.6))
    c.ell(13.8, 15.6, 1.0, 1.2, (40, 40, 50), vien=None); c.ell(20.2, 15.6, 1.0, 1.2, (40, 40, 50), vien=None)
    c.poly([(17, 17.2), (23.6, 18.8), (17, 19.8)], (255, 150, 50), (236, 110, 30), dv=0.3)
    c.ell(12.4, 18.6, 1.1, 0.6, (255, 170, 180), None, vien=None); c.ell(21.6, 18.6, 1.1, 0.6, (255, 170, 180), None, vien=None)
    for y in (27.6, 31.6, 35.2):
        c.ell(17, y, 1.1, 1.1, DO_N, DO_N2, dv=0.25)
    c.rrect(9, 21.4, 25, 24.4, 1.4, DO_N, DO_N2); c.rrect(19.6, 23, 23, 31.6, 1.2, DO_N, DO_N2)
    c.line([(19.8, 31.2), (23, 31.2)], 0.6, (255, 255, 255))
    _mu_noel(c, 17, 10.6, 13.6, 9.6)
    return c.xong()


def cay_bang():
    """CAY THONG BANG to (giua Cong vien): 5 tang pha le xanh trong, vet sang, hoa tuyet tren dinh, cum pha le + qua duoi goc"""
    c = Cv(84, 128)
    # bong mo xanh quanh cay
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([16 * U, 26 * U, 68 * U, 116 * U], fill=110)
    h = h.filter(ImageFilter.GaussianBlur(7 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (214, 240, 255, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    # chan de pha le + tuyet
    c.ell(42, 121, 30, 5.4, TUYET, TUYET2, vien=(170, 196, 228), dv=0.35)
    tang = ((112, 34, 20), (94, 29, 19), (77, 24, 18), (61, 19, 16), (46, 14, 15))
    for i, (y, w, cao) in enumerate(tang):
        # tang hinh rang cua (3 mui) chieu sang tu trai
        pts = [(42 - w, y)]
        for j in range(1, 6):
            pts.append((42 - w + j * w * 2 / 6, y + (2.6 if j % 2 else 0)))
        pts += [(42 + w, y), (42, y - cao)]
        c.poly(pts, (178, 228, 255), (60, 130, 214), vien=(40, 90, 176), dv=0.5)
        c.poly([(42 - w * 0.94, y - 0.6), (42, y - cao + 0.8), (42 - w * 0.12, y - 1.4)], (236, 250, 255), (160, 214, 252), vien=None)    # mat trai sang
        c.poly([(42 + w * 0.2, y - 1.2), (42, y - cao + 1.2), (42 + w * 0.94, y - 0.6)], (110, 176, 236), (54, 116, 204), vien=None)     # mat phai toi
        c.line([(42 - w * 0.5, y - 3), (42 - w * 0.08, y - cao * 0.7)], 0.6, (255, 255, 255))
        # tuyet dong mep tang
        for j in range(5):
            x = 42 - w * 0.8 + j * w * 0.4
            c.ell(x, y - 0.4, 2.6, 1.3, TUYET, None, vien=None)
    # day den / ngoc pha le
    rnd = random.Random(36)
    for i in range(26):
        y = rnd.uniform(36, 108)
        w = (y - 26) * 0.36
        x = 42 + rnd.uniform(-w, w)
        m = [(255, 255, 255), (190, 240, 255), (255, 230, 120), (180, 210, 255)][i % 4]
        c.ell(x, y, 1.5, 1.5, m, toi(m, 0.75), dv=0.25, sang=(x - 0.4, y - 0.5, 0.6, 0.5, 0.9))
    # hoa tuyet tren dinh
    for a in range(0, 180, 30):
        r = math.radians(a)
        c.line([(42 - 7.2 * math.cos(r), 23 - 7.2 * math.sin(r)), (42 + 7.2 * math.cos(r), 23 + 7.2 * math.sin(r))], 1.5, (255, 255, 255), vien=(90, 160, 230), dv=0.35)
    c.ell(42, 23, 2.4, 2.4, (255, 255, 255), (210, 236, 255), vien=(90, 160, 230), dv=0.3)
    # cum pha le + qua duoi goc
    for x, y, d, g in ((22, 119, 11, -28), (28, 120, 14, -10), (60, 119, 12, 26), (55, 120, 15, 8), (16, 120, 7, -40), (67, 120, 8, 40)):
        a = math.radians(g)
        ux, uy, vx, vy = math.sin(a), -math.cos(a), math.cos(a), math.sin(a)
        r = 2.4
        c.poly([(x - vx * r, y - vy * r), (x - vx * r + ux * d * 0.8, y - vy * r + uy * d * 0.8), (x + ux * d, y + uy * d), (x + vx * r + ux * d * 0.8, y + vy * r + uy * d * 0.8), (x + vx * r, y + vy * r)],
               (210, 244, 255), (90, 160, 236), vien=(50, 100, 190), dv=0.4)
    _hop(c, 33, 112, 9, 7.6, DO_N, (255, 220, 90)); _hop(c, 43.6, 113.4, 8, 6.4, (80, 150, 240), (255, 255, 255))
    return c.xong()


# ================================================================== ban 37: TET NGUYEN DAN (chu de 7)
MAI = (255, 212, 40); MAI2 = (236, 150, 20)
DAO = (255, 160, 196); DAO2 = (226, 96, 146)
THAN_M = (96, 58, 40); THAN_M2 = (58, 32, 22)
DO_T = (220, 36, 40); DO_T2 = (150, 14, 24)
VANG_T = (255, 214, 90); VANG_T2 = (214, 150, 30)


def _canh_cay(c, pts, w0, w1):
    """canh cay xu xi: doan thang noi diem, be rong giam dan w0 -> w1"""
    n = len(pts) - 1
    for i in range(n):
        w = w0 + (w1 - w0) * i / max(1, n - 1)
        c.line([pts[i], pts[i + 1]], w, THAN_M, vien=THAN_M2, dv=0.35)


def _hoa5(c, x, y, r, mau, mau2, nhuy=(236, 120, 20)):
    """hoa 5 canh (mai / dao) nho, canh tron co vien mong"""
    for i in range(5):
        a = 2 * math.pi * i / 5 - math.pi / 2
        c.ell(x + r * 0.6 * math.cos(a), y + r * 0.6 * math.sin(a), r * 0.5, r * 0.5, mau, mau2, dv=0.22)
    c.ell(x, y, r * 0.3, r * 0.3, nhuy, toi(nhuy, 0.8), vien=None)


def _long_do(c, x, y, r, tua=True):
    """den long do: than bau duc + 2 nap vang + tua vang"""
    c.rrect(x - r * 0.45, y - r * 1.22, x + r * 0.45, y - r * 0.92, 0.3, VANG_T, VANG_T2, dv=0.25)
    c.ell(x, y, r, r * 0.95, DO_T, DO_T2, dv=0.35, sang=(x - r * 0.35, y - r * 0.4, r * 0.3, r * 0.35, 0.6))
    for k in (-0.5, 0, 0.5):
        c.arc(x + k * r * 0.1, y, abs(k) * r * 1.3 + 0.01, r * 0.92, -90, 90, 0.35, toi(DO_T, 0.75))
    c.rrect(x - r * 0.45, y + r * 0.9, x + r * 0.45, y + r * 1.2, 0.3, VANG_T, VANG_T2, dv=0.25)
    if tua:
        c.line([(x, y + r * 1.2), (x, y + r * 2.1)], 0.7, VANG_T, vien=VANG_T2, dv=0.2)


def _chau_su(c, x, y0, w, h, mau=(250, 250, 255), mau2=(196, 214, 236), hoa_van=(40, 90, 190)):
    """chau su trang men xanh: than + vanh + dai hoa van song"""
    c.poly([(x - w * 0.5, y0), (x + w * 0.5, y0), (x + w * 0.4, y0 + h), (x - w * 0.4, y0 + h)], mau, mau2, sang=(x - w * 0.22, y0 + h * 0.35, w * 0.12, h * 0.3, 0.6))
    c.rrect(x - w * 0.56, y0 - 2.2, x + w * 0.56, y0 + 0.8, 1.0, mau, mau2)
    pts = [(x - w * 0.47 + i * w * 0.94 / 24, y0 + h * 0.45 + 1.1 * math.sin(i * 1.3)) for i in range(25)]
    c.line(pts, 0.9, hoa_van)
    c.line([(x - w * 0.46, y0 + h * 0.2), (x + w * 0.46, y0 + h * 0.2)], 0.5, hoa_van)
    c.line([(x - w * 0.42, y0 + h * 0.75), (x + w * 0.42, y0 + h * 0.75)], 0.5, hoa_van)


def mai_to():
    """CAY MAI VANG TO giua Cong vien (Tet): goc xu xi trong chau su lon, tan hoa mai vang day, li xi + den long do treo"""
    c = Cv(110, 132)
    X = 55
    rnd = random.Random(2027)
    # quang sang vang mo sau tan
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([10 * U, 6 * U, 100 * U, 96 * U], fill=120)
    h = h.filter(ImageFilter.GaussianBlur(8 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 236, 160, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    # than + canh
    _canh_cay(c, [(X + 2, 108), (X - 3, 92), (X + 3, 78), (X - 1, 62)], 6.0, 3.4)
    for pts, w0 in (([(X - 1, 66), (X - 16, 54), (X - 30, 46), (X - 42, 34)], 2.6), ([(X + 1, 70), (X + 16, 58), (X + 32, 50), (X + 44, 38)], 2.6),
                    ([(X - 1, 62), (X - 8, 44), (X - 18, 28), (X - 22, 14)], 2.2), ([(X + 1, 62), (X + 10, 42), (X + 20, 26), (X + 26, 12)], 2.2),
                    ([(X - 2, 80), (X - 20, 74), (X - 36, 68)], 2.0), ([(X + 2, 82), (X + 22, 76), (X + 40, 72)], 2.0),
                    ([(X, 60), (X + 2, 40), (X - 2, 22), (X + 1, 8)], 2.0)):
        _canh_cay(c, pts, w0, 0.9)
    # hoa: day tren vung tan (ellipse) - ve nu truoc, hoa no sau
    canh = []
    for i in range(170):
        a = rnd.uniform(0, 2 * math.pi); rr = math.sqrt(rnd.random())
        x = X + math.cos(a) * rr * 50; y = 44 + math.sin(a) * rr * 36
        if y > 84 or (abs(x - X) < 5 and y > 70):
            continue
        canh.append((x, y, rnd.uniform(2.0, 3.1), rnd.random()))
    canh.sort(key=lambda t: t[1])
    for x, y, r, q in canh:
        if q < 0.18:
            c.ell(x, y, r * 0.45, r * 0.5, (150, 196, 80), (90, 140, 50), dv=0.2)            # loc non xanh
        elif q < 0.3:
            c.ell(x, y, r * 0.38, r * 0.42, MAI, MAI2, dv=0.2)                              # nu
        else:
            _hoa5(c, x, y, r, MAI if q < 0.9 else (255, 236, 120), MAI2)
    # li xi + den long nho treo canh
    for x, y in ((X - 30, 52), (X + 30, 56), (X - 12, 70), (X + 14, 68), (X - 40, 40), (X + 42, 44), (X + 4, 30)):
        c.line([(x, y - 5), (x, y - 1)], 0.4, VANG_T2)
        c.rrect(x - 2.2, y - 1.2, x + 2.2, y + 4.6, 0.5, DO_T, DO_T2, dv=0.25)
        c.ell(x, y + 1.4, 0.8, 0.8, VANG_T, VANG_T2, vien=None)
    for x, y in ((X - 22, 62), (X + 24, 64), (X - 4, 50)):
        c.line([(x, y - 6), (x, y - 3.6)], 0.4, VANG_T2)
        _long_do(c, x, y, 2.8)
    # chau su lon + no do
    _chau_su(c, X, 106, 52, 22)
    c.rrect(X - 6, 108, X + 6, 113, 1.0, DO_T, DO_T2, dv=0.3)
    c.chu('Tết', X, 110.4, 4.4, VANG_T, vien=None)
    # de go
    c.rrect(X - 24, 128, X + 24, 131.5, 1.0, (150, 90, 50), (100, 56, 30))
    return c.xong()


def dao_chau():
    """chau DAO hong (Tet): canh nau, hoa dao hong 5 canh, nu, chau gom nau"""
    c = Cv(48, 58)
    X = 24
    rnd = random.Random(77)
    _canh_cay(c, [(X, 46), (X - 1, 36), (X + 1, 28)], 3.0, 2.0)
    for pts in ([(X, 32), (X - 10, 24), (X - 18, 16)], [(X, 30), (X + 10, 22), (X + 19, 14)], [(X, 28), (X - 2, 16), (X + 1, 6)], [(X, 38), (X - 12, 34)], [(X, 38), (X + 13, 33)]):
        _canh_cay(c, pts, 1.6, 0.7)
    pts = []
    for i in range(70):
        a = rnd.uniform(0, 2 * math.pi); rr = math.sqrt(rnd.random())
        x = X + math.cos(a) * rr * 21; y = 22 + math.sin(a) * rr * 16
        if y < 40:
            pts.append((x, y, rnd.uniform(1.6, 2.5), rnd.random()))
    pts.sort(key=lambda t: t[1])
    for x, y, r, q in pts:
        if q < 0.2:
            c.ell(x, y, r * 0.4, r * 0.45, DAO2, toi(DAO2, 0.8), dv=0.2)
        else:
            _hoa5(c, x, y, r, DAO if q < 0.85 else (255, 214, 230), DAO2, nhuy=(250, 90, 120))
    c.poly([(X - 11, 45), (X + 11, 45), (X + 8.5, 56), (X - 8.5, 56)], (176, 96, 60), (120, 60, 36), sang=(X - 5, 48, 2.6, 3, 0.4))
    c.rrect(X - 12.5, 43, X + 12.5, 46, 1.0, (196, 116, 72), (140, 76, 44))
    c.rrect(X - 4, 48.6, X + 4, 52.6, 0.8, DO_T, DO_T2, dv=0.25)
    return c.xong()


def chau_quat():
    """chau QUAT (Tet): tan tron xanh dam, qua quat cam bong, the do treo, chau do vien vang"""
    c = Cv(42, 50)
    X = 21
    rnd = random.Random(31)
    for x, y, rx, ry in ((X, 22, 17, 15), (X - 9, 26, 9, 9), (X + 9, 25, 9, 9), (X, 12, 11, 8)):
        c.ell(x, y, rx, ry, (70, 150, 70), (30, 96, 46), dv=0.45, sang=(x - rx * 0.35, y - ry * 0.45, rx * 0.35, ry * 0.3, 0.25))
    for i in range(26):
        x, y = X + rnd.uniform(-15, 15), 22 + rnd.uniform(-14, 12)
        if (x - X) ** 2 / 16.0 ** 2 + (y - 22) ** 2 / 15.0 ** 2 > 1:
            continue
        c.la(x, y, 2.2, rnd.uniform(0, 360), (60, 140, 60))
    for i in range(22):
        x, y = X + rnd.uniform(-14, 14), 22 + rnd.uniform(-13, 11)
        if (x - X) ** 2 / 15.0 ** 2 + (y - 22) ** 2 / 14.0 ** 2 > 1:
            continue
        c.ell(x, y, 1.7, 1.7, (255, 150, 30), (226, 96, 10), dv=0.25, sang=(x - 0.6, y - 0.6, 0.6, 0.5, 0.8))
    for x, y in ((X - 8, 28), (X + 9, 18)):
        c.line([(x, y - 3), (x, y)], 0.4, VANG_T2)
        c.rrect(x - 1.8, y, x + 1.8, y + 5.6, 0.4, DO_T, DO_T2, dv=0.25)
        c.line([(x, y + 1.6), (x, y + 4.2)], 0.5, VANG_T)
    c.poly([(X - 12, 38), (X + 12, 38), (X + 9, 49), (X - 9, 49)], DO_T, DO_T2, sang=(X - 6, 41, 2.6, 2.6, 0.4))
    c.rrect(X - 13.5, 36, X + 13.5, 39.2, 1.0, VANG_T, VANG_T2)
    c.chu('Lộc', X, 43.6, 4.6, VANG_T, vien=None)
    return c.xong()


def den_long_tet():
    """cot go treo 2 DEN LONG DO tua vang (Tet)"""
    c = Cv(34, 58)
    X = 17
    c.rrect(X - 1.4, 8, X + 1.4, 56, 0.6, (150, 90, 50), (96, 54, 28))
    c.rrect(X - 15, 7, X + 15, 9.8, 0.8, (150, 90, 50), (96, 54, 28))
    c.ell(X, 7.6, 2.2, 2.2, VANG_T, VANG_T2, dv=0.3)
    c.rrect(X - 5, 54, X + 5, 57.5, 1.0, (120, 70, 40), (80, 44, 22))
    for x in (X - 11, X + 11):
        c.line([(x, 9.6), (x, 13.4)], 0.5, VANG_T2)
        _long_do(c, x, 20.5, 6.2)
    return c.xong()


def banh_chung():
    """chong BANH CHUNG (Tet): 2 banh vuong la dong xanh, lat tre buoc, dat tren khay go do"""
    c = Cv(32, 28)
    c.rrect(1, 22, 31, 26.6, 1.4, DO_T, DO_T2)
    c.rrect(2.5, 25.6, 29.5, 27.6, 0.8, (150, 90, 50), (100, 56, 30))

    def banh(x0, y0, w, h):
        c.rrect(x0, y0, x0 + w, y0 + h, 1.2, (76, 156, 70), (40, 110, 48), sang=(x0 + w * 0.3, y0 + h * 0.3, w * 0.18, h * 0.18, 0.35))
        c.rrect(x0 + 1.2, y0 + 1.2, x0 + w - 1.2, y0 + h - 1.2, 0.8, (96, 176, 84), (56, 130, 60), vien=None)
        for t in (0.33, 0.66):
            c.line([(x0 + w * t, y0 + 0.4), (x0 + w * t, y0 + h - 0.4)], 0.6, (236, 214, 150))
            c.line([(x0 + 0.4, y0 + h * t), (x0 + w - 0.4, y0 + h * t)], 0.6, (236, 214, 150))
    banh(4, 12.6, 14, 10)
    banh(15, 12.6, 14, 10)
    banh(9.5, 3, 14, 10)
    return c.xong()


def cuc_vang():
    """chau CUC VANG nho (Tet)"""
    c = Cv(20, 24)
    X = 10
    for x, y in ((X - 4, 12), (X + 4, 12), (X, 8)):
        c.la(x, y + 5, 2.6, 40 if x < X else 140, (64, 150, 64))
    rnd = random.Random(5)
    for cx, cy, r in ((X - 4, 10, 3.6), (X + 4.2, 10.4, 3.4), (X, 6, 3.8)):
        c.ell(cx, cy, r, r, (255, 196, 30), (236, 140, 10), dv=0.3)
        for i in range(14):
            a = rnd.uniform(0, 2 * math.pi); rr = rnd.uniform(0.3, 0.9) * r
            c.ell(cx + math.cos(a) * rr, cy + math.sin(a) * rr, 0.9, 0.6, (255, 226, 90), None, vien=None)
        c.ell(cx, cy, r * 0.25, r * 0.25, (226, 120, 10), None, vien=None)
    c.poly([(X - 6, 15), (X + 6, 15), (X + 4.6, 23), (X - 4.6, 23)], (176, 96, 60), (120, 60, 36))
    c.rrect(X - 7, 13.6, X + 7, 16, 0.8, (196, 116, 72), (140, 76, 44))
    return c.xong()


def den_long_nho():
    """1 den long do dung tren gia go nho (Tet)"""
    c = Cv(14, 22)
    c.rrect(6.2, 4, 7.8, 21, 0.4, (150, 90, 50), (96, 54, 28))
    c.rrect(3.5, 20, 10.5, 21.8, 0.6, (120, 70, 40), (80, 44, 22))
    c.rrect(6.4, 3, 11.5, 4.4, 0.3, (150, 90, 50), (96, 54, 28))
    c.line([(10.6, 4.4), (10.6, 6.2)], 0.4, VANG_T2)
    _long_do(c, 10.0, 10.4, 3.4)
    return c.xong()


def hop_mut():
    """hop MUT TET son mai do bat giac, nap vang hoa van"""
    c = Cv(20, 16)
    pts = [(10 + 9 * math.cos(math.radians(22.5 + 45 * i)), 10.5 + 4.2 * math.sin(math.radians(22.5 + 45 * i))) for i in range(8)]
    c.poly([(1.5, 9), (18.5, 9), (18.5, 13.2), (17, 15), (3, 15), (1.5, 13.2)], DO_T, DO_T2, sang=(6, 11, 2.5, 1.5, 0.4))
    c.poly(pts, VANG_T, VANG_T2, dv=0.3)
    c.ell(10, 9.6, 5.4, 2.4, DO_T, DO_T2, dv=0.25)
    c.ell(10, 9.4, 2.2, 1.0, VANG_T, VANG_T2, vien=None)
    c.line([(3, 12.6), (17, 12.6)], 0.4, VANG_T)
    return c.xong()


def bang_tet():
    """bang CHUC MUNG NAM MOI giang giua 2 cot do (Tet)"""
    c = Cv(84, 46)
    for x in (4, 80):
        c.rrect(x - 1.8, 4, x + 1.8, 45, 0.8, DO_T, DO_T2)
        c.ell(x, 4, 2.6, 2.6, VANG_T, VANG_T2, dv=0.3)
        c.rrect(x - 3.2, 42, x + 3.2, 45.5, 0.8, VANG_T, VANG_T2)
    c.rrect(7, 7, 77, 30, 2.0, DO_T, DO_T2, sang=(24, 11, 14, 3, 0.25))
    c.rrect(8.6, 8.6, 75.4, 28.4, 1.4, DO_T, DO_T2, vien=VANG_T, dv=0.45)
    c.chu('CHÚC MỪNG', 42, 14.6, 8.4, VANG_T, vien=(150, 70, 10), dv=0.35)
    c.chu('NĂM MỚI', 42, 23.6, 8.4, VANG_T, vien=(150, 70, 10), dv=0.35)
    for x in (13, 71):
        _hoa5(c, x, 18.6, 3.0, MAI, MAI2)
    for x in (20, 64):
        c.line([(x, 30), (x, 33)], 0.4, VANG_T2)
        _long_do(c, x, 36, 2.6)
    return c.xong()


# ================================================================== ban 37: NAM MOI 2027 - PHAO HOA (chu de 8)
TIM_D = (60, 40, 120); TIM_D2 = (30, 18, 70)
VANG_K = (255, 220, 90); VANG_K2 = (214, 150, 30)
BAC = (236, 240, 250); BAC2 = (170, 180, 206)


def _bong(c, x, y, r, mau, day_x, day_y):
    """1 qua bong bay + day mem toi (day_x, day_y)"""
    c.line([(x, y + r * 1.15), (x + (day_x - x) * 0.4 + 1.2, y + r * 1.6 + (day_y - y - r * 1.6) * 0.5), (day_x, day_y)], 0.35, (230, 230, 240))
    c.poly([(x - r * 0.18, y + r * 1.12), (x + r * 0.18, y + r * 1.12), (x, y + r * 0.92)], toi(mau, 0.8), vien=None)
    c.ell(x, y, r * 0.86, r, mau, toi(mau, 0.7), dv=0.3, sang=(x - r * 0.3, y - r * 0.4, r * 0.22, r * 0.3, 0.85))


def _den_bong(c, x, y, r=0.9):
    """bong den nho sang vang tren bien chu"""
    c.ell(x, y, r, r, (255, 250, 210), (255, 214, 120), vien=(170, 110, 30), dv=0.2, sang=(x - r * 0.3, y - r * 0.3, r * 0.4, r * 0.4, 1.0))


def _so_den(c, ch, x0, y0, w, h, nen, nen2):
    """1 chu so hop den (khoi vang day, vien toi, hang bong den doc nam giua net)"""
    c.chu(ch, x0 + w / 2, y0 + h / 2, h * 1.18, nen, vien=(120, 70, 10), dv=0.7, wght=900)


def bang_2027():
    """BIEN 2027 TO giua Cong vien (Nam moi): chu so vang co bong den, khung tim dam sao, 2 chum bong bay 2 ben, bac dung"""
    c = Cv(116, 92)
    X = 58
    # quang sang sau bien
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([8 * U, 4 * U, 108 * U, 74 * U], fill=110)
    h = h.filter(ImageFilter.GaussianBlur(7 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 230, 170, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    # 2 chan + bac
    for x in (X - 34, X + 34):
        c.rrect(x - 2.2, 50, x + 2.2, 84, 0.8, (90, 70, 140), (50, 34, 96))
    c.rrect(X - 44, 82, X + 44, 90.5, 2.0, TIM_D, TIM_D2, sang=(X - 20, 84, 14, 1.6, 0.3))
    c.rrect(X - 46, 80, X + 46, 83.5, 1.2, VANG_K, VANG_K2)
    # khung bien
    c.rrect(X - 50, 16, X + 50, 54, 5, (88, 56, 170), (40, 22, 96), sang=(X - 24, 22, 18, 4, 0.35))
    c.rrect(X - 46.6, 19.4, X + 46.6, 50.6, 3.6, (48, 26, 110), (24, 12, 60), vien=VANG_K, dv=0.7)
    rnd = random.Random(2027)
    for i in range(24):                                                         # sao nho tren nen bien
        x, y = X + rnd.uniform(-44, 44), rnd.uniform(22, 48)
        c.sao(x, y, rnd.uniform(0.7, 1.3), (255, 255, 230), None, vien=None, n=4, trong=0.35)
    for i, ch in enumerate('2027'):
        _so_den(c, ch, X - 40 + i * 20, 20, 20, 30, VANG_K, VANG_K2)
    # vien bong den quanh khung
    for i in range(26):
        t = i / 26.0
        if t < 0.5:
            x, y = X - 48 + t * 2 * 96, 17.6
        else:
            x, y = X - 48 + (t - 0.5) * 2 * 96, 52.4
        _den_bong(c, x, y, 0.85)
    for y in (24, 31, 38, 45):
        _den_bong(c, X - 48.6, y, 0.85); _den_bong(c, X + 48.6, y, 0.85)
    # chu tren dinh
    c.rrect(X - 22, 6, X + 22, 15.5, 3, (236, 40, 90), (170, 16, 60), vien=VANG_K, dv=0.45)
    c.chu('CHÀO', X, 10.6, 7.0, (255, 255, 255), vien=(120, 10, 40), dv=0.3)
    # chum bong 2 ben
    for sx in (-1, 1):
        bx = X + sx * 47
        for (dx, dy, m) in ((-4, 64, (255, 210, 60)), (4, 62, (236, 240, 250)), (0, 56, (90, 150, 255)), (-6, 57, (255, 90, 150)), (6, 56, (190, 120, 255))):
            _bong(c, bx + dx * 0.9, dy, 4.4, m, bx, 84)
    return c.xong()


def chum_bong():
    """chum BONG BAY vang / bac / xanh buoc vao qua nang (Nam moi)"""
    c = Cv(30, 52)
    X = 15
    for (dx, y, m) in ((-7, 16, (255, 210, 60)), (7, 15, BAC), (0, 8, (90, 150, 255)), (-9, 6, (255, 90, 150)), (9, 5, (255, 210, 60)), (0, 21, (190, 120, 255))):
        _bong(c, X + dx, y, 5.0, m, X, 46)
    c.ell(X, 48, 3.4, 3.0, (236, 60, 90), (170, 20, 60), dv=0.3, sang=(X - 1, 47, 1, 0.8, 0.6))
    _no(c, X, 45.4, 0.7, VANG_K, VANG_K2)
    return c.xong()


def hop_qua_vang():
    """hop qua vang ruy bang tim + sao (Nam moi)"""
    c = Cv(24, 24)
    c.rrect(2.5, 9, 21.5, 23, 1.2, VANG_K, VANG_K2, sang=(7, 13, 3, 3, 0.5))
    c.rrect(1.5, 6.4, 22.5, 10.6, 1.2, (255, 232, 130), VANG_K2)
    c.rrect(10.4, 6.4, 13.6, 23, 0.4, (150, 80, 220), (96, 40, 160), vien=None)
    _no(c, 12, 6.2, 1.1, (170, 100, 240), (110, 50, 180))
    c.sao(17.6, 16.6, 2.2, (255, 255, 255), None, vien=None, n=4, trong=0.35)
    return c.xong()


def den_sao():
    """cot den NGOI SAO vang phat sang (Nam moi)"""
    c = Cv(26, 60)
    X = 13
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([1 * U, 1 * U, 25 * U, 25 * U], fill=150)
    h = h.filter(ImageFilter.GaussianBlur(3 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 236, 150, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    c.rrect(X - 1.3, 20, X + 1.3, 58, 0.5, (70, 60, 110), (40, 30, 70))
    c.rrect(X - 5, 56, X + 5, 59.5, 1.0, (70, 60, 110), (40, 30, 70))
    c.sao(X, 13, 10.5, (255, 236, 110), (250, 170, 30), sang=(X - 3, 9, 3, 2.4, 0.7))
    c.sao(X, 13, 4.6, (255, 252, 220), (255, 226, 130), vien=None)
    return c.xong()


def gian_phao():
    """GIAN PHAO HOA (Nam moi): 5 ong phao mau soc tren gia go, tia lua bung o mieng"""
    c = Cv(34, 44)
    c.rrect(2, 36, 32, 40, 1.0, (150, 96, 56), (100, 60, 32))
    c.rrect(4, 39.5, 7, 43.5, 0.6, (120, 74, 40), (80, 46, 22)); c.rrect(27, 39.5, 30, 43.5, 0.6, (120, 74, 40), (80, 46, 22))
    mau = [(236, 50, 70), (60, 140, 255), (255, 200, 40), (120, 200, 90), (190, 110, 250)]
    for i, m in enumerate(mau):
        x = 6 + i * 5.5
        cao = 16 + (i % 3) * 4
        c.rrect(x - 2.2, 36 - cao, x + 2.2, 36.5, 0.8, m, toi(m, 0.7))
        for y in range(int(36 - cao + 3), 35, 4):
            c.line([(x - 2, y), (x + 2, y + 1)], 0.6, (255, 255, 255))
        c.ell(x, 36 - cao, 2.2, 0.9, toi(m, 0.5), vien=None)
        for a in range(-60, 61, 30):                                              # tia lua
            r = math.radians(a - 90)
            c.line([(x + 1.2 * math.cos(r), 34.6 - cao + 1.2 * math.sin(r)), (x + 4.4 * math.cos(r), 34.6 - cao + 4.4 * math.sin(r))], 0.5, (255, 230, 120))
    return c.xong()


def mu_tiec():
    """mu tiec non chop vang soc, bong long tren dinh, phao giay quanh chan (Nam moi)"""
    c = Cv(16, 22)
    c.poly([(2.5, 19), (13.5, 19), (8, 3)], (150, 90, 240), (96, 50, 180), sang=(6.4, 12, 1.6, 3, 0.4))
    for t in (0.35, 0.62, 0.86):
        y = 3 + 16 * t; w = 5.5 * t
        c.line([(8 - w, y), (8 + w, y - 1.0)], 0.9, VANG_K)
    c.ell(8, 2.6, 2.0, 2.0, (255, 255, 255), (220, 220, 240), dv=0.25)
    for x, m in ((2, (255, 90, 120)), (14, (60, 170, 255)), (5, (255, 210, 60)), (11.5, (120, 210, 120))):
        c.rrect(x - 0.9, 19.6, x + 0.9, 21, 0.2, m, vien=None)
    return c.xong()


def keo_no():
    """phao giay (party popper) chuc len, giay mau + day kim tuyen bung ra (Nam moi)"""
    c = Cv(20, 26)
    c.poly([(7.5, 25), (12.5, 25), (14.5, 13), (5.5, 13)], (255, 90, 120), (190, 30, 70), sang=(8, 18, 1.2, 3, 0.4))
    for y in (16, 20):
        c.line([(6.4, y), (13.6, y - 0.6)], 0.7, VANG_K)
    rnd = random.Random(8)
    for i in range(18):
        a = math.radians(rnd.uniform(-150, -30)); r = rnd.uniform(3, 10)
        x, y = 10 + r * math.cos(a), 12 + r * math.sin(a)
        m = [(255, 210, 60), (60, 170, 255), (120, 210, 120), (255, 255, 255), (190, 120, 255)][i % 5]
        c.rrect(x - 0.7, y - 0.4, x + 0.7, y + 0.4, 0.2, m, vien=None)
    for k in (-1, 1):
        c.arc(10 + k * 3, 6, 3, 3.5, 180, 360, 0.5, VANG_K)
    return c.xong()


# ================================================================== ban 37: KEO NGOT (chu de 9)
HONG_K = (255, 150, 196); HONG_K2 = (226, 90, 150)
BAC_HA = (150, 236, 206); BAC_HA2 = (80, 190, 160)
SO_CO = (150, 92, 56); SO_CO2 = (100, 58, 32)
GUNG = (206, 128, 70); GUNG2 = (150, 84, 40)
KEM = (255, 250, 240); KEM2 = (226, 220, 236)


def _xoan(c, x, y, r, mau, vong=2.2, day=1.8):
    pts = []
    for i in range(0, 120):
        t = i / 119.0
        a = t * vong * 2 * math.pi
        rr = 0.5 + (r - 0.8) * t
        pts.append((x + rr * math.cos(a), y + rr * math.sin(a)))
    c.line(pts, day, mau, None)


def _gay_soc(c, pts, w, mau1, mau2, buoc=2.2):
    """gay soc 2 mau doc theo duong pts (keo gay / than keo mut)"""
    c.line(pts, w, mau1, vien=toi(mau2, 0.7), dv=0.35)
    dai = 0.0; lan = 0
    for k in range(1, len(pts)):
        (x0, y0), (x1, y1) = pts[k - 1], pts[k]
        seg = math.hypot(x1 - x0, y1 - y0)
        while dai < seg:
            if lan % 2 == 0:
                t0 = dai / seg; t1 = min(1.0, (dai + buoc * 0.5) / seg)
                c.line([(x0 + (x1 - x0) * t0, y0 + (y1 - y0) * t0), (x0 + (x1 - x0) * t1, y0 + (y1 - y0) * t1)], w * 0.9, mau2, None)
            dai += buoc * 0.5; lan += 1
        dai -= seg


def nha_keo():
    """NHA KEO GUNG giua Cong vien (Keo ngot): tuong banh gung, mai kem trang, keo dua mau, ong khoi soc, cua vom vien keo gay"""
    c = Cv(110, 106)
    X = 55
    rnd = random.Random(909)
    # nen loi di keo
    c.ell(X, 100, 46, 5.5, (255, 214, 230), (236, 160, 196), sang=(X - 20, 98, 12, 2, 0.4))
    # ong khoi
    c.rrect(X + 20, 20, X + 30, 46, 1.0, (255, 255, 255), (230, 230, 240))
    for y in range(22, 46, 5):
        c.rrect(X + 20.4, y, X + 29.6, y + 2.4, 0.4, (236, 60, 90), vien=None)
    # than nha
    c.rrect(X - 36, 52, X + 36, 98, 2.4, GUNG, GUNG2, sang=(X - 20, 60, 10, 10, 0.25))
    for y in (62, 74, 86):
        pts = [(X - 35 + i * 3.5, y + (1.2 if i % 2 else 0)) for i in range(21)]
        c.line(pts, 1.1, KEM)
    # mai kem tam giac + dua mau
    c.poly([(X - 44, 56), (X, 16), (X + 44, 56)], KEM, KEM2, vien=(196, 170, 190), dv=0.5)
    c.poly([(X - 38, 52), (X, 22), (X + 38, 52)], (255, 182, 214), (236, 120, 170), vien=None)
    for i in range(9):                                                          # gio kem nho xuong mep mai
        x = X - 40 + i * 10
        c.ell(x, 56.5, 3.2, 2.4, KEM, KEM2, vien=(196, 170, 190), dv=0.3)
    mau = [(255, 90, 110), (90, 190, 255), (255, 214, 60), (120, 220, 120), (200, 130, 255)]
    for i in range(16):
        t = rnd.uniform(0.12, 0.92); side = rnd.choice((-1, 1))
        x = X + side * 38 * t * rnd.uniform(0.2, 0.95); y = 22 + 30 * t
        m = mau[i % 5]
        c.ell(x, y, 2.4, 2.0, m, toi(m, 0.7), dv=0.25, sang=(x - 0.7, y - 0.6, 0.7, 0.5, 0.9))
    # cua vom + khung keo gay
    c.rrect(X - 9, 74, X + 9, 98, 8, SO_CO, SO_CO2)
    _gay_soc(c, [(X - 10.5, 98), (X - 10.5, 80)] + [(X + 10.5 * math.cos(math.radians(180 - a)), 80 - 10.5 * math.sin(math.radians(180 - a))) for a in range(0, 181, 15)] + [(X + 10.5, 98)],
             2.0, (255, 255, 255), (236, 50, 70))
    c.ell(X + 5, 88, 1.3, 1.3, (255, 214, 60), (226, 160, 30), dv=0.25)
    # 2 cua so kem
    for sx in (-1, 1):
        x = X + sx * 23
        c.rrect(x - 7, 64, x + 7, 78, 1.5, (255, 236, 160), (255, 200, 90), vien=KEM, dv=0.9, sang=(x - 3, 67, 2, 2, 0.7))
        c.line([(x, 64), (x, 78)], 0.9, KEM); c.line([(x - 7, 71), (x + 7, 71)], 0.9, KEM)
    # keo mut 2 ben
    for x, m in ((X - 44, (90, 190, 255)), (X + 44, (255, 110, 160))):
        c.line([(x, 99), (x, 76)], 1.4, (255, 255, 255), vien=(190, 190, 206), dv=0.3)
        c.ell(x, 70, 7, 7, (255, 255, 255), KEM2, vien=toi(m, 0.7), dv=0.4)
        _xoan(c, x, 70, 6.6, m)
    return c.xong()


def keo_mut_cao():
    """KEO MUT CAO xoan cau vong tren gay soc + no (Keo ngot)"""
    c = Cv(28, 62)
    X = 14
    _gay_soc(c, [(X, 61), (X, 24)], 2.2, (255, 255, 255), (236, 60, 110), 2.6)
    c.ell(X, 13, 12.5, 12.5, (255, 255, 255), KEM2, vien=(170, 90, 150), dv=0.5)
    for i, m in enumerate(((255, 90, 120), (255, 196, 60), (90, 200, 140), (90, 160, 255), (190, 120, 255))):
        pts = []
        for j in range(0, 50):
            t = j / 49.0
            a = t * 1.4 * math.pi + i * 2 * math.pi / 5
            r = 1.0 + 10.6 * t
            pts.append((X + r * math.cos(a), 13 + r * math.sin(a)))
        c.line(pts, 2.2, m, None)
    c.ell(X - 4, 8.4, 2.6, 1.6, (255, 255, 255), None, vien=None)
    _no(c, X, 27, 1.3, (255, 110, 170), (210, 60, 120))
    return c.xong()


def cupcake_to():
    """BANH CUPCAKE TO: kem hong xoan, hat duong, qua anh dao, vo giay soc (Keo ngot)"""
    c = Cv(36, 42)
    X = 18
    c.poly([(X - 12, 24), (X + 12, 24), (X + 9.5, 41), (X - 9.5, 41)], (150, 200, 255), (90, 140, 220), sang=(X - 5, 30, 2, 5, 0.4))
    for i in range(7):
        x = X - 10 + i * 3.4
        c.line([(x, 25), (x + (x - X) * 0.18, 40)], 0.6, (110, 160, 236))
    for y, w in ((21, 14), (15, 11), (9.5, 7.6)):
        c.ell(X, y, w, 5.4, HONG_K, HONG_K2, dv=0.45, sang=(X - w * 0.4, y - 2, w * 0.25, 1.4, 0.6))
    rnd = random.Random(12)
    for i in range(22):
        x, y = X + rnd.uniform(-12, 12), rnd.uniform(6, 24)
        if abs(x - X) > 13 - (24 - y) * 0.3:
            continue
        m = [(255, 255, 255), (255, 214, 60), (90, 190, 255), (120, 220, 120)][i % 4]
        c.rrect(x - 0.8, y - 0.3, x + 0.8, y + 0.3, 0.2, m, vien=None)
    c.line([(X + 0.5, 4.2), (X + 3, 0.8)], 0.5, (90, 150, 60))
    c.ell(X, 5, 2.6, 2.6, (230, 30, 60), (170, 10, 40), dv=0.3, sang=(X - 0.8, 4.2, 0.7, 0.6, 0.9))
    return c.xong()


def kem_que():
    """KEM OC QUE 3 vien (dau / bac ha / vani) chay giot, oc que caro (Keo ngot)"""
    c = Cv(26, 48)
    X = 13
    c.poly([(X - 8, 26), (X + 8, 26), (X, 47)], (226, 170, 90), (176, 116, 50), sang=(X - 3, 31, 1.6, 4, 0.4))
    for i in range(-3, 4):
        c.line([(X - 8 + (i + 3) * 2.6, 26), (X + i * 1.2, 44)], 0.5, (170, 110, 46))
        c.line([(X + 8 - (i + 3) * 2.6, 26), (X - i * 1.2, 44)], 0.5, (170, 110, 46))
    for (x, y, m, m2) in ((X - 4, 23, (255, 236, 200), (226, 200, 150)), (X + 4, 22, BAC_HA, BAC_HA2), (X, 14, HONG_K, HONG_K2)):
        c.ell(x, y, 6.8, 6.0, m, m2, dv=0.4, sang=(x - 2.2, y - 2.2, 1.8, 1.4, 0.7))
        c.ell(x + 2, y + 5, 1.2, 2.2, m, m2, dv=0.25)
    c.ell(X, 7.4, 1.8, 1.8, (230, 30, 60), (170, 10, 40), dv=0.25)
    return c.xong()


def cay_keo_bong():
    """CAY KEO BONG: tan keo bong hong / tim mem, than keo gay, keo tron mau (Keo ngot)"""
    c = Cv(42, 58)
    X = 21
    _gay_soc(c, [(X, 57), (X, 30)], 3.0, (255, 255, 255), (236, 60, 110), 2.8)
    rnd = random.Random(44)
    for x, y, r, m in ((X - 9, 22, 9, (255, 182, 220)), (X + 9, 21, 9, (230, 180, 255)), (X, 14, 11, (255, 200, 230)), (X - 4, 26, 8, (210, 190, 255)), (X + 6, 27, 8, (255, 170, 210))):
        c.ell(x, y, r, r * 0.88, m, toi(m, 0.86), dv=0.4, sang=(x - r * 0.35, y - r * 0.35, r * 0.3, r * 0.25, 0.6))
    for i in range(9):
        x, y = X + rnd.uniform(-14, 14), rnd.uniform(10, 30)
        m = [(255, 90, 110), (90, 190, 255), (255, 214, 60)][i % 3]
        c.ell(x, y, 1.6, 1.6, m, toi(m, 0.7), dv=0.25, sang=(x - 0.5, y - 0.5, 0.5, 0.4, 0.9))
    return c.xong()


def keo_gay2():
    """keo gay soc do trang cam tren co (Keo ngot)"""
    c = Cv(14, 30)
    pts = [(5.5, 29 - i * 1.0) for i in range(0, 20)]
    for i in range(1, 19):
        a = math.radians(180 - i * 10)
        pts.append((8.6 + 3.1 * math.cos(a), 10 - 3.1 * math.sin(a)))
    _gay_soc(c, pts, 3.0, (255, 255, 255), DO_N, 2.4)
    c.line([(4.8, 27), (4.8, 12)], 0.5, (255, 236, 236))
    return c.xong()


def keo_deo():
    """3 VIEN KEO DEO hinh vom phu duong (Keo ngot)"""
    c = Cv(22, 14)
    for x, y, m in ((6, 12, (255, 90, 110)), (16, 12, (90, 190, 255)), (11, 9.6, (120, 220, 120))):
        c.poly([(x - 4.6, y + 1), (x - 4, y - 3), (x - 1.6, y - 5.4), (x + 1.6, y - 5.4), (x + 4, y - 3), (x + 4.6, y + 1)], m, toi(m, 0.72), dv=0.35,
               sang=(x - 1.6, y - 3.4, 1.2, 1.0, 0.7))
        for dx, dy in ((-2, -2), (1, -3.6), (2.4, -0.8), (-0.6, 0)):
            c.ell(x + dx, y + dy, 0.35, 0.35, (255, 255, 255), vien=None)
    return c.xong()


def banh_quy():
    """chong BANH QUY socola chip + banh macaron (Keo ngot)"""
    c = Cv(22, 16)
    for y in (13, 10.4):
        c.ell(8, y, 6.6, 2.4, (226, 170, 100), (176, 120, 60), dv=0.3)
    for x, y in ((6, 9.8), (9.5, 10.6), (7.6, 9.2)):
        c.ell(x, y, 0.7, 0.45, SO_CO2, vien=None)
    for i, m in enumerate(((255, 182, 214), (150, 236, 206), (255, 236, 150))):
        x = 16.5; y = 13.6 - i * 3.4
        c.ell(x, y, 4.2, 1.6, m, toi(m, 0.8), dv=0.3)
        c.line([(x - 3.8, y + 0.2), (x + 3.8, y + 0.2)], 0.5, (255, 255, 255))
    return c.xong()


# ================================================================== ban 37: HOA ANH DAO (chu de 10)
AD = (255, 196, 214); AD2 = (238, 138, 170)
DA = (196, 196, 190); DA2 = (140, 140, 136)


def _tan_anh_dao(c, cx, cy, rx, ry, n, rnd, to=1.0):
    """tan hoa anh dao: nhieu dam mem hong + hoa 5 canh nho rai len"""
    for i in range(int(n * 0.35)):
        a = rnd.uniform(0, 2 * math.pi); rr = math.sqrt(rnd.random())
        x, y = cx + math.cos(a) * rr * rx, cy + math.sin(a) * rr * ry
        r = rnd.uniform(4.5, 7.5) * to
        m = tron(AD, (255, 255, 255), rnd.uniform(0, 0.35))
        c.ell(x, y, r, r * 0.86, m, toi(m, 0.9), vien=None, sang=(x - r * 0.3, y - r * 0.35, r * 0.3, r * 0.25, 0.35))
    for i in range(n):
        a = rnd.uniform(0, 2 * math.pi); rr = math.sqrt(rnd.random())
        x, y = cx + math.cos(a) * rr * rx, cy + math.sin(a) * rr * ry
        q = rnd.random()
        _hoa5(c, x, y, rnd.uniform(1.6, 2.4) * to, (255, 214, 226) if q < 0.6 else (255, 236, 242), AD2, nhuy=(236, 90, 130))


def anh_dao_to():
    """CAY ANH DAO TO giua Cong vien (Hoa anh dao): than xam nau uon, tan hoa hong day 3 cum, canh roi, vong da quanh goc"""
    c = Cv(120, 128)
    X = 60
    rnd = random.Random(1010)
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([6 * U, 4 * U, 114 * U, 92 * U], fill=110)
    h = h.filter(ImageFilter.GaussianBlur(8 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 226, 236, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    TH = (110, 84, 80); TH2 = (66, 46, 44)
    def cnh(pts, w0, w1):
        n = len(pts) - 1
        for i in range(n):
            w = w0 + (w1 - w0) * i / max(1, n - 1)
            c.line([pts[i], pts[i + 1]], w, TH, vien=TH2, dv=0.35)
    cnh([(X, 118), (X - 2, 100), (X + 3, 84), (X, 70)], 7.0, 4.0)
    for pts, w0 in (([(X, 74), (X - 18, 62), (X - 34, 54), (X - 48, 46)], 3.0), ([(X + 1, 78), (X + 18, 66), (X + 34, 58), (X + 50, 50)], 3.0),
                    ([(X, 70), (X - 6, 52), (X - 14, 36)], 2.6), ([(X + 1, 70), (X + 8, 50), (X + 16, 34)], 2.6), ([(X, 68), (X + 1, 46), (X - 1, 24)], 2.2)):
        cnh(pts, w0, 1.0)
    _tan_anh_dao(c, X - 30, 48, 28, 20, 70, rnd)
    _tan_anh_dao(c, X + 30, 50, 28, 20, 70, rnd)
    _tan_anh_dao(c, X, 32, 34, 24, 90, rnd)
    for i in range(16):                                                     # canh roi duoi tan
        x, y = X + rnd.uniform(-50, 50), rnd.uniform(74, 112)
        c.ell(x, y, 1.1, 0.7, (255, 200, 216), AD2, vien=None)
    # vong da quanh goc + canh hoa tren dat
    c.ell(X, 120, 22, 5.6, DA, DA2, sang=(X - 8, 118, 6, 1.4, 0.4))
    c.ell(X, 119, 15, 3.4, (150, 120, 96), (110, 84, 64), vien=None)
    for i in range(14):
        x, y = X + rnd.uniform(-18, 18), 119 + rnd.uniform(-2.4, 2.4)
        c.ell(x, y, 1.0, 0.6, (255, 196, 214), None, vien=None)
    return c.xong()


def den_da():
    """DEN DA: de, tru, hop den sang am, mai cong, nup tren dinh (Hoa anh dao)"""
    c = Cv(24, 46)
    X = 12
    c.rrect(X - 8, 41, X + 8, 45.5, 1.0, DA, DA2)
    c.rrect(X - 3, 28, X + 3, 41.5, 0.8, DA, DA2, sang=(X - 1.4, 32, 0.8, 3, 0.4))
    c.rrect(X - 7, 25, X + 7, 29, 1.0, DA, DA2)
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([(X - 9) * U, 9 * U, (X + 9) * U, 27 * U], fill=150)
    h = h.filter(ImageFilter.GaussianBlur(2.4 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 226, 150, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    c.rrect(X - 5.6, 14.6, X + 5.6, 25.2, 0.8, DA, DA2)
    c.rrect(X - 3.6, 16.6, X + 3.6, 23.4, 0.6, (255, 230, 150), (255, 186, 80), vien=None, sang=(X - 1, 18, 1.4, 1.4, 0.9))
    c.poly([(X - 11, 15.4), (X - 7, 11), (X + 7, 11), (X + 11, 15.4), (X + 9, 16.4), (X - 9, 16.4)], DA, DA2)
    c.ell(X, 9.6, 2.6, 2.2, DA, DA2, dv=0.3)
    c.ell(X, 6.8, 1.3, 1.3, DA, DA2, dv=0.3)
    return c.xong()


def chau_anh_dao():
    """CHAU BONSAI ANH DAO trong chau gom det (Hoa anh dao)"""
    c = Cv(36, 40)
    X = 18
    rnd = random.Random(202)
    TH = (110, 84, 80); TH2 = (66, 46, 44)
    for pts, w in (([(X, 33), (X - 2, 26), (X + 2, 20)], 2.4), ([(X + 1, 24), (X + 9, 18)], 1.4), ([(X, 26), (X - 9, 20)], 1.4)):
        for i in range(len(pts) - 1):
            c.line([pts[i], pts[i + 1]], w, TH, vien=TH2, dv=0.3)
    _tan_anh_dao(c, X - 7, 16, 9, 7, 22, rnd, 0.8)
    _tan_anh_dao(c, X + 8, 14, 9, 7, 22, rnd, 0.8)
    _tan_anh_dao(c, X, 10, 10, 7, 26, rnd, 0.8)
    c.poly([(X - 14, 32), (X + 14, 32), (X + 12, 38.5), (X - 12, 38.5)], (90, 110, 150), (54, 70, 110), sang=(X - 6, 34, 3, 1.4, 0.35))
    c.rrect(X - 15, 30.6, X + 15, 33, 0.8, (110, 130, 170), (70, 86, 130))
    return c.xong()


def o_giay():
    """O GIAY DO cam canh ghe go phu khan do (Hoa anh dao)"""
    c = Cv(40, 48)
    X = 20
    c.rrect(X - 15, 36, X + 15, 39.5, 0.8, (236, 60, 70), (170, 30, 44))
    for x in (X - 13, X + 13):
        c.rrect(x - 1, 39, x + 1, 47, 0.4, (150, 96, 56), (100, 60, 32))
    c.line([(X + 4, 47), (X + 4, 14)], 0.9, (150, 96, 56))
    c.poly([(X + 4 - 18, 16), (X + 4, 4), (X + 4 + 18, 16)], (236, 60, 70), (176, 30, 44), sang=(X - 4, 9, 5, 2, 0.35))
    for i in range(9):
        x = X + 4 - 18 + i * 4.5
        c.line([(X + 4, 4.6), (x, 15.6)], 0.4, (255, 190, 190))
    c.arc(X + 4, 16, 18, 1.6, 0, 180, 0.6, (176, 30, 44))
    return c.xong()


def den_giay():
    """den giay trang hong tren gia tre nho (Hoa anh dao)"""
    c = Cv(12, 22)
    c.line([(6, 21.5), (6, 5)], 0.8, (150, 120, 70))
    c.line([(6, 5), (9.5, 5)], 0.6, (150, 120, 70))
    c.line([(9.5, 5), (9.5, 7)], 0.4, (110, 90, 60))
    c.ell(9.5, 11, 2.8, 3.8, (255, 244, 236), (255, 196, 210), dv=0.3, sang=(8.6, 9.6, 1, 1.4, 0.8))
    for y in (9.2, 11, 12.8):
        c.line([(6.9, y), (12.1, y)], 0.25, (226, 150, 170))
    c.rrect(8, 14.6, 11, 15.6, 0.2, (90, 60, 50), vien=None)
    return c.xong()


def canh_hoa_dong():
    """dong canh hoa anh dao tren co (vat phang)"""
    c = Cv(22, 8)
    rnd = random.Random(33)
    for i in range(28):
        x, y = 11 + rnd.gauss(0, 4.4), 4.4 + rnd.gauss(0, 1.3)
        c.ell(x, y, 1.2, 0.75, tron(AD, (255, 255, 255), rnd.uniform(0, 0.4)), AD2, vien=None)
    return c.xong()


# ================================================================== ban 37: TRUNG THU (chu de 11)
DO_TT = (236, 48, 44); DO_TT2 = (160, 18, 24)
CAM_TT = (255, 150, 40); CAM_TT2 = (214, 90, 20)
VANG_TT = (255, 220, 80); VANG_TT2 = (214, 150, 30)
TRE = (196, 160, 96); TRE2 = (140, 106, 56)


def _sao_long(c, x, y, r, mau=DO_TT, mau2=DO_TT2, tua=True):
    """den ong sao: sao 5 canh giay do vien vang, nan tre, nhan sang trong long"""
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([(x - r * 1.2) * U, (y - r * 1.2) * U, (x + r * 1.2) * U, (y + r * 1.2) * U], fill=150)
    h = h.filter(ImageFilter.GaussianBlur(r * 0.35 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 214, 120, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    c.sao(x, y, r, mau, mau2, vien=VANG_TT, dv=max(0.4, r * 0.06), sang=(x - r * 0.2, y - r * 0.15, r * 0.3, r * 0.25, 0.55))
    c.sao(x, y, r * 0.45, (255, 236, 150), (255, 190, 80), vien=None)
    for i in range(5):
        a = math.radians(-90 + i * 72)
        c.line([(x, y), (x + r * 0.92 * math.cos(a), y + r * 0.92 * math.sin(a))], max(0.3, r * 0.04), TRE)
    if tua:
        for i in (1, 4):
            a = math.radians(-90 + i * 72)
            tx, ty = x + r * math.cos(a), y + r * math.sin(a)
            c.line([(tx, ty), (tx, ty + r * 0.7)], max(0.4, r * 0.06), VANG_TT, vien=VANG_TT2, dv=0.2)


def den_ong_sao_to():
    """DEN ONG SAO KHONG LO giua Cong vien (Trung thu): sao do tren cot tre, tua vang, thap banh trung thu duoi chan"""
    c = Cv(96, 128)
    X = 48
    c.rrect(X - 2.2, 50, X + 2.2, 118, 0.8, TRE, TRE2)
    for y in range(56, 118, 9):
        c.line([(X - 2.2, y), (X + 2.2, y)], 0.5, TRE2)
    _sao_long(c, X, 32, 30)
    # thap banh trung thu + khay do
    c.rrect(X - 30, 118, X + 30, 125, 1.8, DO_TT, DO_TT2, sang=(X - 14, 119, 8, 1.4, 0.35))
    for (x, y, r) in ((X - 18, 112, 7.2), (X - 4, 112, 7.2), (X + 10, 112, 7.2), (X + 24, 113, 6), (X - 11, 101, 7), (X + 3, 101, 7), (X - 4, 90.5, 6.6)):
        c.ell(x, y, r, r * 0.72, (226, 160, 80), (176, 106, 40), dv=0.35, sang=(x - r * 0.3, y - r * 0.3, r * 0.3, r * 0.2, 0.45))
        c.ell(x, y - r * 0.08, r * 0.62, r * 0.42, (214, 140, 60), None, vien=(170, 100, 36), dv=0.25)
        c.sao(x, y - r * 0.08, r * 0.3, (236, 176, 96), None, vien=None, n=4, trong=0.5)
    return c.xong()


def den_ca_chep():
    """DEN CA CHEP cam do tren que tre (Trung thu)"""
    c = Cv(40, 52)
    c.line([(6, 51), (20, 8)], 1.2, TRE, vien=TRE2, dv=0.3)
    c.line([(20, 8), (24, 9), (24, 14)], 0.5, (120, 90, 60))
    X, Y = 24, 24
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([(X - 15) * U, (Y - 12) * U, (X + 15) * U, (Y + 12) * U], fill=140)
    h = h.filter(ImageFilter.GaussianBlur(3 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 200, 120, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    c.poly([(X + 10, Y), (X + 17, Y - 7), (X + 15, Y), (X + 17, Y + 7)], CAM_TT, CAM_TT2, dv=0.35)                  # duoi
    c.ell(X, Y, 11, 7.6, CAM_TT, CAM_TT2, dv=0.45, sang=(X - 4, Y - 3, 4, 2, 0.6))
    for i in range(3):
        for j in range(2):
            c.arc(X - 3 + i * 3.6, Y - 2 + j * 4, 1.8, 1.6, 0, 180, 0.4, DO_TT)
    c.poly([(X - 2, Y - 7), (X + 4, Y - 11), (X + 6, Y - 6.6)], DO_TT, DO_TT2, dv=0.3)                         # vay lung
    c.poly([(X - 1, Y + 6.6), (X + 3, Y + 11), (X + 5, Y + 6.2)], DO_TT, DO_TT2, dv=0.3)
    c.ell(X - 7.6, Y - 1.6, 1.4, 1.4, (255, 255, 255), vien=(60, 40, 20), dv=0.3)
    c.ell(X - 7.8, Y - 1.6, 0.6, 0.6, (30, 20, 10), vien=None)
    c.line([(X - 11, Y + 1.6), (X - 14, Y + 4)], 0.4, VANG_TT)
    return c.xong()


def tho_ngoc():
    """THO NGOC trang ngoi om banh trung thu (Trung thu)"""
    c = Cv(28, 36)
    X = 14
    T = (250, 250, 255); T2 = (206, 210, 230)
    c.ell(X, 32, 10, 3, (90, 110, 80), (60, 80, 56), vien=None)
    c.ell(X - 3.4, 3.6, 2.2, 7.4, T, T2, dv=0.35); c.ell(X + 3.4, 3.4, 2.2, 7.4, T, T2, dv=0.35)
    c.ell(X - 3.4, 4.4, 1.0, 5, (255, 190, 206), None, vien=None); c.ell(X + 3.4, 4.2, 1.0, 5, (255, 190, 206), None, vien=None)
    c.ell(X, 24, 9, 8.6, T, T2, dv=0.4, sang=(X - 3, 21, 3, 2.6, 0.6))
    c.ell(X, 13.6, 7, 6.4, T, T2, dv=0.4, sang=(X - 2.4, 11.6, 2.4, 2, 0.6))
    c.ell(X - 2.6, 13.2, 0.9, 1.1, (50, 40, 60), vien=None); c.ell(X + 2.6, 13.2, 0.9, 1.1, (50, 40, 60), vien=None)
    c.ell(X, 15.4, 0.8, 0.6, (255, 140, 170), vien=None)
    c.ell(X - 4.4, 15.8, 1.3, 0.8, (255, 180, 200), None, vien=None); c.ell(X + 4.4, 15.8, 1.3, 0.8, (255, 180, 200), None, vien=None)
    c.ell(X, 24.6, 4.6, 3.4, (226, 160, 80), (176, 106, 40), dv=0.3)
    c.sao(X, 24.4, 1.8, (236, 176, 96), None, vien=None, n=4, trong=0.5)
    return c.xong()


def mam_banh():
    """MAM BANH TRUNG THU tren ban do: dia banh, am tra, buoi + ong sao nho (Trung thu)"""
    c = Cv(40, 34)
    c.rrect(2, 22, 38, 25.5, 1.0, DO_TT, DO_TT2)
    for x in (5, 35):
        c.rrect(x - 1.4, 25, x + 1.4, 33.5, 0.4, DO_TT2, toi(DO_TT2, 0.7))
    c.ell(13, 21.4, 9, 2.2, (255, 255, 255), (210, 214, 230), dv=0.3)
    for x, y in ((9.5, 18.6), (16.5, 18.6), (13, 15.6)):
        c.ell(x, y, 3.6, 2.6, (226, 160, 80), (176, 106, 40), dv=0.3)
    c.ell(29, 18.6, 5, 4, (110, 190, 110), (60, 140, 70), dv=0.35, sang=(27.4, 17, 1.4, 1.2, 0.5))    # buoi
    c.line([(29, 14.6), (30.4, 12.6)], 0.5, (90, 120, 60))
    c.line([(22, 21), (24, 4)], 0.6, TRE)
    _sao_long(c, 24, 6.6, 5.4, tua=False)
    return c.xong()


def banh_tt():
    """chong 3 BANH TRUNG THU hoa van (Trung thu)"""
    c = Cv(20, 16)
    for x, y, r in ((6, 12, 4.6), (14, 12, 4.6), (10, 6.6, 4.4)):
        c.ell(x, y, r, r * 0.68, (226, 160, 80), (176, 106, 40), dv=0.3, sang=(x - r * 0.3, y - r * 0.25, r * 0.3, r * 0.2, 0.5))
        c.ell(x, y - 0.3, r * 0.6, r * 0.38, (214, 140, 60), None, vien=(170, 100, 36), dv=0.2)
    return c.xong()


def den_sao_nho():
    """den ong sao nho cam tren que (Trung thu)"""
    c = Cv(16, 26)
    c.line([(5, 25.5), (8, 11)], 0.8, TRE, vien=TRE2, dv=0.2)
    _sao_long(c, 8.6, 8.2, 6.6, mau=CAM_TT, mau2=CAM_TT2)
    return c.xong()


# ================================================================== ban 37: MUA HE BIEN (chu de 12)
CAT = (244, 220, 160); CAT2 = (210, 176, 110)


def _la_dua(c, x, y, dai, goc, mau=(70, 170, 70)):
    """1 tau la dua hoat hinh: phien la dai cong ru, gan sang giua, vai vet xe la 2 ben"""
    a = math.radians(goc)
    ux, uy = math.cos(a), math.sin(a)
    nx, ny = -uy, ux
    tren, duoi, giua = [], [], []
    for i in range(15):
        t = i / 14.0
        cx = x + dai * t * ux
        cy = y + dai * t * uy + dai * 0.32 * t * t
        w = dai * 0.17 * math.sin(math.pi * min(1.0, t * 1.08)) ** 0.7
        giua.append((cx, cy))
        tren.append((cx + nx * w, cy + ny * w)); duoi.append((cx - nx * w, cy - ny * w))
    c.poly(tren + duoi[::-1], tron(mau, (255, 255, 255), 0.1), toi(mau, 0.72), vien=toi(mau, 0.5), dv=0.35)
    c.line(giua[:-1], 0.5, tron(mau, (255, 255, 255), 0.4))
    for i in range(3, 13, 2):
        (px, py) = giua[i]; (tx, ty) = tren[i]; (dx, dy) = duoi[i]
        c.line([(px, py), (tx * 0.6 + px * 0.4, ty * 0.6 + py * 0.4)], 0.35, toi(mau, 0.6))
        c.line([(px, py), (dx * 0.6 + px * 0.4, dy * 0.6 + py * 0.4)], 0.35, toi(mau, 0.6))


def _cay_dua(c, x, y0, cao, nghieng):
    pts = [(x + nghieng * (t / 10.0) ** 1.6 * cao * 0.25, y0 - cao * t / 10.0) for t in range(11)]
    for i in range(10):
        c.line([pts[i], pts[i + 1]], 3.2 - i * 0.12, (170, 120, 70), vien=(110, 74, 40), dv=0.35)
        c.line([(pts[i][0] - 1.3, pts[i][1] - 0.3), (pts[i][0] + 1.3, pts[i][1] - 0.6)], 0.4, (120, 80, 44))
    tx, ty = pts[-1]
    for g, d in ((-165, 23), (-125, 21), (-55, 21), (-15, 23), (-90, 17), (185, 19), (-5, 19)):
        _la_dua(c, tx, ty, d, g, (64, 168, 72) if g % 2 else (90, 190, 80))
    for dx, dy in ((-2, 2), (2, 2.4), (0, 3.6)):
        c.ell(tx + dx, ty + dy, 1.9, 1.9, (150, 110, 60), (100, 70, 36), dv=0.3)


def dua_bien_to():
    """CUM DUA BAI BIEN giua Cong vien (Mua he): 2 cay dua, vong vai, du soc, van luot, nen cat"""
    c = Cv(118, 120)
    X = 59
    c.ell(X, 112, 52, 7.5, CAT, CAT2, sang=(X - 22, 110, 16, 2, 0.4))
    _cay_dua(c, X - 26, 112, 92, -1.0)
    _cay_dua(c, X + 24, 112, 84, 1.0)
    # vong vai giua 2 cay
    pts = [(X - 26 + 52 * t / 20.0, 62 + 10 * math.sin(math.pi * t / 20.0)) for t in range(21)]
    c.line(pts, 2.4, (255, 120, 90), vien=(176, 60, 40), dv=0.35)
    for i in range(0, 21, 4):
        c.line([pts[i], (pts[i][0], pts[i][1] + 1.4)], 2.4, (255, 220, 90))
    # du soc + van luot
    c.line([(X - 4, 112), (X - 2, 80)], 0.9, (236, 236, 244))
    c.poly([(X - 22, 84), (X - 2, 72), (X + 18, 84)], (255, 90, 90), (200, 40, 50), sang=(X - 8, 78, 6, 2, 0.4))
    for i in range(1, 5):
        c.poly([(X - 22 + i * 10 - 5, 84 - (0 if i % 2 else 0)), (X - 2, 72), (X - 22 + i * 10, 84)], (255, 255, 255) if i % 2 else (255, 90, 90), vien=None)
    c.rrect(X + 34, 78, X + 42, 112, 4, (90, 190, 255), (40, 120, 220), sang=(X + 36, 84, 1.4, 6, 0.6))
    c.line([(X + 38, 80), (X + 38, 110)], 0.7, (255, 255, 255))
    c.ell(X + 20, 108, 4.2, 4.2, (255, 255, 255), (220, 220, 236), dv=0.3)
    for a, m in ((0, (255, 90, 90)), (120, (90, 160, 255)), (240, (255, 210, 60))):
        c.arc(X + 20, 108, 4.0, 4.0, a, a + 60, 2.4, m)
    return c.xong()


def du_bien():
    """DU BIEN soc + ghe bo (Mua he)"""
    c = Cv(40, 46)
    X = 20
    c.line([(X, 45), (X + 1, 10)], 0.9, (236, 236, 244), vien=(150, 150, 170), dv=0.2)
    c.poly([(X - 18, 15), (X + 1, 4), (X + 20, 15)], (255, 255, 255), (220, 226, 240), sang=(X - 6, 9, 5, 2, 0.4))
    for i in range(4):
        x0 = X - 18 + i * 9.5
        if i % 2 == 0:
            c.poly([(x0, 15), (X + 1, 4), (x0 + 9.5, 15)], (60, 160, 255), (30, 110, 210), vien=None)
    c.poly([(4, 38), (30, 38), (34, 44), (8, 44)], (255, 150, 60), (214, 100, 30), dv=0.35)
    c.poly([(4, 38), (8, 30), (12, 30), (10, 38)], (255, 150, 60), (214, 100, 30), dv=0.35)
    for x in (9, 31):
        c.line([(x, 44), (x, 45.5)], 0.6, (150, 100, 60))
    return c.xong()


def phao_boi():
    """chong PHAO BOI + phao hong hac (Mua he)"""
    c = Cv(36, 30)
    for (x, y, m) in ((11, 24, (255, 90, 110)), (11, 18.6, (255, 210, 60)), (11, 13.2, (90, 190, 255))):
        c.ell(x, y, 9.6, 3.6, m, toi(m, 0.72), dv=0.35, sang=(x - 4, y - 1.4, 2.4, 0.8, 0.7))
        c.ell(x, y - 0.4, 4, 1.4, toi(m, 0.55), vien=None)
    P = (255, 150, 186); P2 = (226, 90, 140)
    c.ell(27, 24, 7, 4.4, P, P2, dv=0.35, sang=(25, 22.4, 2, 1, 0.6))
    c.line([(31, 21), (32.5, 14), (30.6, 9.4)], 2.0, P, vien=P2, dv=0.3)
    c.ell(29.4, 9, 2.6, 2.2, P, P2, dv=0.3)
    c.poly([(27, 9.2), (24.6, 10.6), (27.2, 10.6)], (60, 50, 50), vien=None)
    c.ell(29.8, 8.4, 0.5, 0.5, (30, 20, 20), vien=None)
    return c.xong()


def lau_cat():
    """LAU DAI CAT 3 thap + co do + xo xuc (Mua he)"""
    c = Cv(38, 34)
    c.ell(19, 31, 17, 2.8, CAT, CAT2, vien=None)
    for x0, y0, w, h in ((4, 18, 10, 13), (24, 18, 10, 13), (12, 10, 14, 21)):
        c.rrect(x0, y0, x0 + w, y0 + h, 0.8, CAT, CAT2, sang=(x0 + 2, y0 + 3, 1.4, 3, 0.4))
        for i in range(int(w // 3.4) + 1):
            c.rrect(x0 + i * 3.4, y0 - 2, x0 + i * 3.4 + 1.8, y0 + 0.4, 0.3, CAT, CAT2)
    c.rrect(17, 22, 21, 31, 2, CAT2, toi(CAT2, 0.7), vien=None)
    c.line([(19, 8), (19, 1)], 0.5, (150, 100, 60))
    c.poly([(19.2, 1), (24, 2.6), (19.2, 4.2)], (255, 70, 70), (200, 30, 40), dv=0.25)
    c.ell(33, 29.5, 2.4, 1.6, (90, 170, 255), (40, 110, 220), dv=0.3)
    c.line([(33, 28), (35.5, 22)], 0.5, (255, 210, 60))
    return c.xong()


def van_luot():
    """2 VAN LUOT SONG cam tren cat (Mua he)"""
    c = Cv(26, 50)
    c.ell(13, 47, 11, 2.6, CAT, CAT2, vien=None)
    for x, m, g in ((9, (255, 120, 70), -6), (17, (90, 200, 220), 6)):
        a = math.radians(g)
        pts = []
        for i in range(24):
            t = 2 * math.pi * i / 24
            px, py = 3.2 * math.cos(t), 22 * math.sin(t)
            pts.append((x + px * math.cos(a) - py * math.sin(a), 25 + px * math.sin(a) + py * math.cos(a)))
        c.poly(pts, m, toi(m, 0.72), sang=(x - 1, 14, 0.9, 6, 0.6))
        c.line([(x + math.sin(a) * 18, 25 - math.cos(a) * 18), (x - math.sin(a) * 18, 25 + math.cos(a) * 18)], 0.5, (255, 255, 255))
    return c.xong()


def bong_bien():
    """qua BONG BIEN soc mau (Mua he)"""
    c = Cv(14, 14)
    c.ell(7, 7, 6.2, 6.2, (255, 255, 255), (220, 220, 236), dv=0.35)
    for a, m in ((0, (255, 90, 90)), (120, (60, 160, 255)), (240, (255, 210, 60))):
        c.arc(7, 7, 3.6, 3.6, a, a + 60, 4.6, m)
    c.ell(7, 7, 1.2, 1.2, (255, 255, 255), vien=None)
    c.ell(4.8, 4.6, 1.2, 0.9, (255, 255, 255), None, vien=None)
    return c.xong()


def xo_cat():
    """XO + XENG XUC CAT, sao bien (Mua he)"""
    c = Cv(20, 16)
    c.poly([(3, 6), (12, 6), (11, 15), (4, 15)], (255, 210, 60), (220, 160, 30), sang=(5, 9, 1, 2, 0.5))
    c.arc(7.5, 6.4, 4.5, 3.6, 180, 360, 0.5, (120, 120, 130))
    c.line([(12, 15), (16, 4)], 0.6, (90, 170, 255))
    c.ell(16.6, 3.4, 1.6, 2.0, (90, 170, 255), (40, 110, 220), dv=0.25)
    c.sao(15.5, 13.4, 2.8, (255, 140, 90), (226, 90, 50), dv=0.25, trong=0.5)
    return c.xong()


def dua_nuoc():
    """trai DUA NUOC co ong hut + o giay nho (Mua he)"""
    c = Cv(14, 16)
    c.ell(7, 10.6, 5.6, 5, (110, 170, 80), (70, 120, 50), dv=0.35, sang=(5, 8.6, 1.4, 1.2, 0.5))
    c.ell(7, 6.6, 3.4, 1.2, (236, 236, 214), (200, 200, 180), dv=0.25)
    c.line([(8, 6.6), (11, 1.4)], 0.7, (255, 90, 120))
    c.line([(6, 6.4), (4, 2)], 0.4, (150, 110, 70))
    c.poly([(1.4, 2.6), (4, 0.6), (6.6, 2.6)], (255, 210, 60), (220, 160, 30), dv=0.2)
    return c.xong()


# ================================================================== ban 37: MUA THU (chu de 13)
THU = [(236, 90, 40), (250, 150, 40), (255, 196, 60), (200, 60, 40), (226, 120, 50)]


def _la_phong(c, x, y, r, goc, mau):
    """la phong 5 thuy nhon"""
    pts = []
    for i in range(40):
        t = 2 * math.pi * i / 40
        k = 0.55 + 0.45 * abs(math.cos(2.5 * (t - math.pi / 2))) ** 0.6
        rr = r * k * (1.0 if math.sin(t) < 0.6 else 0.75)
        a = t + math.radians(goc)
        pts.append((x + rr * math.cos(a), y + rr * math.sin(a)))
    c.poly(pts, mau, toi(mau, 0.75), dv=0.25)


def cay_phong_to():
    """CAY PHONG DO TO giua Cong vien (Mua thu): than nau, tan la do cam vang nhieu tang, la roi duoi goc, ghe go"""
    c = Cv(118, 126)
    X = 59
    rnd = random.Random(1313)
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([8 * U, 6 * U, 110 * U, 90 * U], fill=110)
    h = h.filter(ImageFilter.GaussianBlur(8 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 200, 140, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    _canh_cay(c, [(X, 116), (X - 2, 98), (X + 2, 82), (X, 68)], 7.0, 4.0)
    for pts in ([(X, 74), (X - 20, 60), (X - 38, 50)], [(X + 1, 76), (X + 20, 62), (X + 40, 52)], [(X, 70), (X - 6, 48), (X - 12, 32)], [(X + 1, 70), (X + 8, 48), (X + 16, 30)]):
        _canh_cay(c, pts, 3.0, 1.2)
    for cx, cy, rx, ry in ((X - 30, 50, 26, 20), (X + 30, 52, 26, 20), (X, 32, 34, 24), (X - 14, 58, 22, 14), (X + 16, 60, 22, 14)):
        for i in range(60):
            a = rnd.uniform(0, 2 * math.pi); rr = math.sqrt(rnd.random())
            x, y = cx + math.cos(a) * rr * rx, cy + math.sin(a) * rr * ry
            _la_phong(c, x, y, rnd.uniform(2.6, 3.8), rnd.uniform(0, 360), THU[rnd.randrange(5)])
    for i in range(22):
        x, y = X + rnd.uniform(-48, 48), rnd.uniform(108, 122)
        _la_phong(c, x, y, rnd.uniform(1.6, 2.4), rnd.uniform(0, 360), THU[rnd.randrange(5)])
    c.rrect(X + 18, 108, X + 44, 111, 0.8, GO, GO2)
    for x in (X + 21, X + 41):
        c.rrect(x - 1, 110, x + 1, 120, 0.4, GO2, toi(GO2, 0.7))
    c.rrect(X + 18, 101, X + 44, 103.6, 0.8, GO, GO2)
    return c.xong()


def dong_la():
    """DONG LA KHO + cao co dung (Mua thu)"""
    c = Cv(36, 30)
    rnd = random.Random(7)
    c.line([(28, 29), (24, 4)], 0.8, GO, vien=GO2, dv=0.25)
    c.poly([(21, 3), (27, 3), (27.5, 5), (20.5, 5)], (120, 120, 130), (80, 80, 90), dv=0.25)
    for i in range(6):
        c.line([(21 + i * 1.3, 5), (21 + i * 1.3, 7)], 0.3, (90, 90, 100))
    c.ell(14, 25, 13, 5.4, (200, 110, 50), (150, 70, 30), vien=None)
    for i in range(70):
        a = rnd.uniform(math.pi, 2 * math.pi); rr = math.sqrt(rnd.random())
        x, y = 14 + math.cos(a) * rr * 12, 26 + math.sin(a) * rr * 9
        _la_phong(c, x, y, rnd.uniform(1.4, 2.2), rnd.uniform(0, 360), THU[rnd.randrange(5)])
    return c.xong()


def gio_tao():
    """GIO TAO do + vai la (Mua thu)"""
    c = Cv(26, 22)
    for x, y in ((8, 9), (13, 7.6), (18, 9), (10.6, 5), (15.6, 5)):
        c.ell(x, y, 3.2, 3.0, (220, 40, 50), (160, 20, 30), dv=0.3, sang=(x - 1, y - 1, 0.9, 0.7, 0.8))
        c.line([(x, y - 2.8), (x + 0.6, y - 4)], 0.4, (110, 70, 40))
    c.poly([(2.5, 10), (23.5, 10), (20.5, 21), (5.5, 21)], (196, 140, 80), (150, 100, 50), sang=(7, 13, 2, 2, 0.3))
    for y in (13, 16, 19):
        c.line([(3.6, y), (22.4, y)], 0.4, (150, 100, 50))
    c.arc(13, 10, 10, 8, 180, 360, 0.8, (150, 100, 50))
    _la_phong(c, 20, 8, 2.4, 20, THU[1])
    return c.xong()


def xe_bi_ngo():
    """XE CUT KIT CHO BI NGO (Mua thu)"""
    c = Cv(40, 30)
    c.poly([(5, 13), (31, 13), (28, 22), (8, 22)], (150, 160, 170), (100, 110, 120), sang=(10, 15, 3, 1.5, 0.4))
    c.line([(29, 15), (38, 21)], 1.1, GO, vien=GO2, dv=0.25)
    c.line([(9, 22), (8, 28)], 0.9, (90, 90, 100)); c.line([(26, 22), (27, 26)], 0.9, (90, 90, 100))
    c.ell(28, 25.5, 3.6, 3.6, (70, 70, 80), (40, 40, 50), dv=0.3)
    c.ell(28, 25.5, 1.2, 1.2, (150, 150, 160), vien=None)
    _bi(c, 12, 9.6, 6.0)
    _bi(c, 23, 10.4, 5.0)
    _bi(c, 17.6, 4.6, 3.6)
    return c.xong()


def nam_thu():
    """cum NAM rung mu nau do cham trang (Mua thu)"""
    c = Cv(18, 14)
    for x, y, r, m in ((6, 13, 4.4, (200, 60, 40)), (12.6, 13, 3.4, (226, 130, 60)), (9.6, 13.4, 2.2, (200, 60, 40))):
        c.rrect(x - r * 0.3, y - r * 1.4, x + r * 0.3, y, r * 0.2, (250, 240, 220), (220, 206, 180), dv=0.25)
        c.poly([(x - r, y - r * 1.3), (x - r * 0.5, y - r * 2.1), (x + r * 0.5, y - r * 2.1), (x + r, y - r * 1.3)], m, toi(m, 0.75), dv=0.3)
        for dx in (-0.4, 0.3):
            c.ell(x + dx * r, y - r * 1.75, r * 0.14, r * 0.12, (255, 250, 240), vien=None)
    return c.xong()


def qua_thong():
    """3 QUA THONG + la phong roi (Mua thu)"""
    c = Cv(18, 12)
    for x, y in ((5, 9.4), (11.4, 9.6)):
        c.ell(x, y, 2.8, 2.2, (150, 96, 50), (100, 60, 30), dv=0.3)
        for i in range(3):
            c.arc(x, y - 1.4 + i * 1.2, 2.2 - i * 0.2, 0.8, 0, 180, 0.35, (90, 56, 26))
    _la_phong(c, 14.6, 5, 2.6, 30, THU[0])
    return c.xong()


# ================================================================== ban 37: THIEU NHI (chu de 14)
def vong_quay_ngua():
    """VONG QUAY NGUA GO giua Cong vien (Thieu nhi): mai che soc do trang, cot vang, 3 ngua go, de tron, co nhieu mau"""
    c = Cv(112, 112)
    X = 56
    c.ell(X, 102, 50, 7.6, (90, 190, 255), (40, 120, 220), sang=(X - 20, 100, 14, 2, 0.4))
    c.ell(X, 98, 48, 5.6, (255, 236, 170), (226, 190, 110), vien=(150, 110, 50), dv=0.4)
    c.rrect(X - 3, 30, X + 3, 98, 1, (255, 214, 80), (214, 150, 30))
    for x in (X - 36, X + 36):
        c.rrect(x - 1.3, 38, x + 1.3, 98, 0.5, (255, 214, 80), (214, 150, 30))
    for x in (X - 18, X + 18):
        c.rrect(x - 1.3, 40, x + 1.3, 100, 0.5, (255, 214, 80), (214, 150, 30))
    # mai che hinh non soc
    for i in range(10):
        x0 = X - 50 + i * 10
        m = (236, 50, 70) if i % 2 == 0 else (255, 255, 255)
        c.poly([(x0, 40), (X, 8), (x0 + 10, 40)], m, toi(m, 0.86), vien=None)
    c.poly([(X - 50, 40), (X, 8), (X + 50, 40)], (0, 0, 0), vien=(150, 30, 40), dv=0.5) if False else None
    for i in range(10):
        x = X - 45 + i * 10
        c.ell(x, 41, 5, 3, (236, 50, 70) if i % 2 == 0 else (255, 255, 255), (200, 200, 210), vien=(150, 30, 40), dv=0.3)
    c.line([(X - 50, 40), (X + 50, 40)], 0.8, (150, 30, 40))
    c.ell(X, 7, 3.2, 3.2, (255, 214, 80), (214, 150, 30), dv=0.3)
    c.line([(X, 4), (X, -1)], 0.5, (120, 90, 60)); c.poly([(X, -1), (X + 7, 0.6), (X, 2.2)], (90, 190, 255), vien=None)
    # 3 ngua go
    for (x, y, m, lat) in ((X - 36, 74, (255, 255, 255), 1), (X + 36, 72, (255, 196, 214), -1), (X - 18, 66, (210, 230, 255), 1), (X + 18, 68, (255, 236, 170), -1)):
        c.ell(x, y, 8, 4.6, m, toi(m, 0.82), dv=0.4)
        c.ell(x + lat * 8, y - 5, 3.4, 4.6, m, toi(m, 0.82), dv=0.35)
        c.ell(x + lat * 11, y - 3.6, 2.4, 1.6, m, toi(m, 0.82), dv=0.3)
        for dx in (-4.6, 4.6):
            c.line([(x + dx, y + 3.4), (x + dx + lat * 1.4, y + 9.6)], 1.2, m, vien=toi(m, 0.6), dv=0.25)
        c.line([(x - lat * 7.4, y - 1), (x - lat * 10.4, y + 4)], 1.2, (236, 120, 60))
        c.line([(x + lat * 5.4, y - 8.6), (x + lat * 7.4, y - 3)], 1.4, (236, 120, 60))
        c.rrect(x - 3, y - 6.4, x + 3, y - 4, 0.6, (236, 50, 70), (170, 20, 40), dv=0.25)
        c.ell(x + lat * 9.2, y - 6.2, 0.6, 0.6, (40, 30, 30), vien=None)
    return c.xong()


def chong_chong():
    """CHAU CHONG CHONG 3 cai nhieu mau (Thieu nhi)"""
    c = Cv(30, 46)
    for x, y, m1, m2, que in ((9, 12, (255, 90, 110), (90, 190, 255), (8, 38)), (20, 8, (255, 210, 60), (120, 210, 120), (19, 38)), (15, 20, (190, 120, 255), (255, 150, 60), (15, 38))):
        c.line([que, (x, y)], 0.7, (250, 250, 250), vien=(170, 170, 180), dv=0.2)
        for i in range(4):
            a = math.radians(i * 90 + 15)
            b = math.radians(i * 90 + 75)
            c.poly([(x, y), (x + 6.4 * math.cos(a), y + 6.4 * math.sin(a)), (x + 4 * math.cos(b), y + 4 * math.sin(b))], m1 if i % 2 == 0 else m2, toi(m1 if i % 2 == 0 else m2, 0.75), dv=0.25)
        c.ell(x, y, 1.0, 1.0, (255, 255, 255), (220, 220, 230), dv=0.2)
    c.poly([(5, 37), (25, 37), (23, 45), (7, 45)], (90, 170, 255), (40, 110, 220), sang=(9, 39, 2, 2, 0.5))
    c.rrect(4, 35.6, 26, 38, 0.8, (120, 190, 255), (60, 130, 230))
    return c.xong()


def ngua_bap_benh():
    """NGUA BAP BENH go do (Thieu nhi)"""
    c = Cv(36, 34)
    c.arc(18, 14, 16, 18, 20, 160, 1.6, (196, 120, 60))
    c.ell(17, 18, 9.6, 5.2, (236, 70, 60), (176, 30, 30), dv=0.4, sang=(13, 16, 3, 1.4, 0.5))
    c.ell(27, 11, 4.6, 5.4, (236, 70, 60), (176, 30, 30), dv=0.35)
    c.ell(31, 13, 3.4, 2.2, (236, 70, 60), (176, 30, 30), dv=0.3)
    c.ell(28.6, 9.4, 0.7, 0.7, (40, 30, 30), vien=None)
    for i in range(5):
        c.line([(24 + i * 1.2, 6 + i * 0.8), (22 + i * 1.2, 9 + i * 0.8)], 1.0, (255, 214, 80))
    c.line([(8, 16), (3, 22)], 1.6, (255, 214, 80))
    for dx in (-5, 5):
        c.line([(17 + dx, 22), (17 + dx * 1.3, 27)], 1.4, (236, 70, 60), vien=(176, 30, 30), dv=0.25)
    c.rrect(13, 13.4, 21, 16, 0.6, (90, 170, 255), (40, 110, 220), dv=0.25)
    return c.xong()


def gau_bong():
    """GAU BONG nau ngoi, no do (Thieu nhi)"""
    c = Cv(26, 30)
    N = (190, 130, 80); N2 = (140, 90, 50)
    c.ell(13, 22, 8.6, 7.4, N, N2, dv=0.4, sang=(10, 19, 3, 2, 0.4))
    for x in (5.6, 20.4):
        c.ell(x, 27, 3.2, 2.6, N, N2, dv=0.3); c.ell(x, 27.4, 1.6, 1.3, (240, 210, 170), vien=None)
    c.ell(13, 10.6, 7.4, 6.8, N, N2, dv=0.4, sang=(10.6, 8.4, 2.4, 1.8, 0.5))
    for x in (7.4, 18.6):
        c.ell(x, 5.4, 2.6, 2.6, N, N2, dv=0.3); c.ell(x, 5.4, 1.3, 1.3, (240, 210, 170), vien=None)
    c.ell(13, 12.6, 3.4, 2.6, (240, 210, 170), (210, 176, 130), dv=0.25)
    c.ell(13, 11.6, 1.1, 0.8, (60, 40, 30), vien=None)
    c.ell(10.4, 9.4, 0.8, 0.9, (40, 30, 30), vien=None); c.ell(15.6, 9.4, 0.8, 0.9, (40, 30, 30), vien=None)
    _no(c, 13, 16.6, 0.9, (236, 50, 70), (170, 20, 40))
    return c.xong()


def khoi_go():
    """KHOI GO do choi chu A B C (Thieu nhi)"""
    c = Cv(22, 18)
    for x0, y0, m, ch in ((1.5, 9, (255, 90, 90), 'A'), (11.5, 9, (90, 170, 255), 'B'), (6.5, 1, (120, 210, 120), 'C')):
        c.rrect(x0, y0, x0 + 8.4, y0 + 8.4, 0.8, m, toi(m, 0.75), sang=(x0 + 2, y0 + 2, 1.4, 1.4, 0.5))
        c.chu(ch, x0 + 4.2, y0 + 4.4, 6.0, (255, 255, 255), vien=toi(m, 0.5), dv=0.3)
    return c.xong()


def bong_da():
    """qua BONG DA trang den (Thieu nhi)"""
    c = Cv(12, 12)
    c.ell(6, 6, 5.2, 5.2, (255, 255, 255), (214, 218, 230), dv=0.35)
    c.poly([(6, 3.6), (8.2, 5.2), (7.4, 7.8), (4.6, 7.8), (3.8, 5.2)], (40, 40, 50), vien=None)
    for a in range(0, 360, 72):
        r = math.radians(a - 90)
        c.line([(6 + 2.4 * math.cos(r), 6 + 2.4 * math.sin(r) + 0.1), (6 + 4.6 * math.cos(r), 6 + 4.6 * math.sin(r))], 0.35, (60, 60, 70))
    return c.xong()


# ================================================================== ban 37: DAI DUONG (chu de 15)
SH1 = (255, 120, 140); SH2 = (255, 170, 90); SH3 = (190, 120, 255)


def _san_ho(c, x, y0, cao, mau, seed):
    """cay san ho nhanh tron: than chia nhanh, dau nhanh tron, cham sang"""
    rnd = random.Random(seed)
    def nhanh(x, y, dai, goc, w, sau):
        a = math.radians(goc)
        x2, y2 = x + dai * math.cos(a), y - dai * math.sin(a)
        c.line([(x, y), (x2, y2)], w, mau, vien=toi(mau, 0.62), dv=0.3)
        if sau <= 0:
            c.ell(x2, y2, w * 0.75, w * 0.75, tron(mau, (255, 255, 255), 0.25), mau, dv=0.25)
            return
        for d in (-1, 1):
            nhanh(x2, y2, dai * 0.72, goc + d * rnd.uniform(22, 38), w * 0.78, sau - 1)
    nhanh(x, y0, cao * 0.34, 90, cao * 0.09, 3)


def lau_dai_bien():
    """LAU DAI DUOI BIEN giua Cong vien (Dai duong): thap vo oc xoan + rong, ruong vang mo, ngoc trai, san ho 2 ben"""
    c = Cv(116, 112)
    X = 58
    c.ell(X, 104, 50, 7, (236, 214, 160), (200, 170, 110), sang=(X - 20, 102, 14, 2, 0.4))
    for x, m, sd in ((X - 40, SH1, 1), (X + 42, SH3, 2), (X - 50, SH2, 3), (X + 52, SH1, 4)):
        _san_ho(c, x, 104, 46 if abs(x - X) < 45 else 34, m, sd)
    # thap vo oc xoan
    for (x, y, w, h, m) in ((X - 20, 50, 16, 54, (120, 190, 230)), (X + 20, 54, 16, 50, (150, 200, 240)), (X, 34, 22, 70, (100, 170, 226))):
        c.rrect(x - w / 2, y, x + w / 2, y + h, 2, m, toi(m, 0.72), sang=(x - w * 0.25, y + 6, w * 0.12, h * 0.3, 0.4))
        pts = [(x - w * 0.62, y + 1), (x, y - w * 1.3), (x + w * 0.62, y + 1)]
        c.poly(pts, (255, 214, 226), (226, 150, 176), dv=0.4)
        for i in range(4):
            c.line([(x - w * (0.52 - i * 0.1), y - i * w * 0.28), (x + w * (0.52 - i * 0.1), y - i * w * 0.28 - w * 0.16)], 0.6, (210, 120, 150))
        c.rrect(x - w * 0.22, y + h * 0.3, x + w * 0.22, y + h * 0.48, w * 0.2, (255, 236, 160), (255, 200, 90), vien=(80, 110, 160), dv=0.4)
    c.rrect(X - 7, 82, X + 7, 104, 7, (60, 100, 150), (30, 60, 100))
    # ruong vang mo + ngoc
    c.rrect(X + 6, 92, X + 30, 104, 1.2, (170, 110, 60), (110, 66, 30), sang=(X + 12, 95, 3, 2, 0.4))
    c.poly([(X + 6, 92), (X + 9, 84), (X + 33, 84), (X + 30, 92)], (190, 126, 70), (130, 80, 40))
    for i in range(9):
        c.ell(X + 9 + i * 2.6, 91.6 - (i % 3) * 0.8, 1.4, 1.1, (255, 214, 60), (220, 150, 20), dv=0.2)
    c.ell(X - 24, 100, 4, 2.6, (255, 236, 236), (220, 190, 200), dv=0.3)
    c.ell(X - 24, 98.6, 1.8, 1.8, (255, 255, 255), (220, 226, 240), dv=0.25, sang=(X - 24.6, 98, 0.6, 0.6, 1.0))
    return c.xong()


def san_ho():
    """CUM SAN HO hong cam tim tren da (Dai duong)"""
    c = Cv(36, 40)
    c.ell(18, 37, 14, 3.4, (150, 150, 160), (100, 100, 110), sang=(13, 36, 4, 1, 0.3))
    _san_ho(c, 11, 37, 30, SH1, 11)
    _san_ho(c, 25, 37, 26, SH3, 12)
    _san_ho(c, 18, 37, 20, SH2, 13)
    return c.xong()


def rong_bien():
    """BUI RONG BIEN cao lac lu (Dai duong)"""
    c = Cv(26, 54)
    for i, (x, cao, m) in enumerate(((8, 48, (60, 170, 110)), (14, 52, (80, 190, 120)), (19, 44, (50, 150, 100)), (11, 38, (90, 200, 140)))):
        pts = [(x + 3.2 * math.sin(t * 0.55 + i), 53 - t * cao / 12.0) for t in range(13)]
        for j in range(12):
            w = 3.2 - j * 0.18
            c.line([pts[j], pts[j + 1]], w, m, vien=toi(m, 0.6), dv=0.25)
    c.ell(13, 52.6, 11, 1.8, (236, 214, 160), (200, 170, 110), vien=None)
    return c.xong()


def ruong_bau():
    """RUONG BAU VAT mo nap, vang + ngoc tran ra (Dai duong)"""
    c = Cv(30, 24)
    c.rrect(3, 11, 27, 23, 1.2, (170, 110, 60), (110, 66, 30), sang=(8, 14, 3, 2, 0.4))
    c.rrect(3, 15.6, 27, 17.2, 0.4, (255, 214, 60), (200, 140, 20), vien=None)
    c.poly([(3, 11), (5, 3), (29, 3), (27, 11)], (190, 126, 70), (130, 80, 40))
    for i in range(10):
        c.ell(5 + i * 2.2, 10.6 - (i % 3) * 0.9, 1.4, 1.1, (255, 214, 60), (220, 150, 20), dv=0.2)
    for x, y, m in ((10, 8.4, (90, 200, 255)), (19, 8, (255, 90, 120)), (14.6, 7, (120, 230, 140))):
        c.ell(x, y, 1.3, 1.3, m, toi(m, 0.7), dv=0.2, sang=(x - 0.4, y - 0.4, 0.4, 0.4, 1.0))
    c.rrect(13.6, 13.6, 16.4, 17.6, 0.4, (255, 214, 60), (200, 140, 20), dv=0.2)
    return c.xong()


def sao_bien_da():
    """SAO BIEN cam tren tang da + vo oc (Dai duong)"""
    c = Cv(26, 20)
    c.ell(13, 15, 11, 4.6, (150, 150, 160), (100, 100, 110), sang=(9, 13, 3, 1, 0.3))
    c.sao(12, 9.6, 6.4, (255, 140, 80), (226, 90, 40), dv=0.35, trong=0.48, sang=(10.4, 8, 1.6, 1.4, 0.5))
    for a in range(5):
        r = math.radians(-90 + a * 72)
        for k in (0.35, 0.65):
            c.ell(12 + 6.4 * k * math.cos(r), 9.6 + 6.4 * k * math.sin(r), 0.45, 0.45, (255, 220, 180), vien=None)
    c.ell(21, 14, 3, 2.2, (255, 220, 230), (220, 170, 190), dv=0.25)
    c.arc(21, 14, 1.6, 1.2, 0, 300, 0.4, (200, 140, 160))
    return c.xong()


def vo_so():
    """VO SO quat hong + vo oc (Dai duong)"""
    c = Cv(16, 12)
    c.poly([(2, 11), (5, 2.6), (8, 1.6), (11, 2.6), (14, 11)], (255, 196, 210), (226, 140, 170), dv=0.3, sang=(6, 5, 1.4, 1.4, 0.5))
    for i in range(5):
        c.line([(8, 11), (3.6 + i * 2.2, 3)], 0.35, (220, 130, 160))
    return c.xong()


def ngoc_trai():
    """CON TRAI MO VO, VIEN NGOC TRAI (Dai duong)"""
    c = Cv(18, 14)
    c.ell(9, 10.4, 7.6, 3.4, (170, 160, 210), (120, 110, 170), dv=0.3)
    c.poly([(1.6, 10), (4, 3), (9, 1.4), (14, 3), (16.4, 10)], (190, 180, 226), (140, 130, 190), dv=0.3)
    c.ell(9, 8.6, 2.4, 2.4, (255, 255, 255), (220, 226, 240), dv=0.25, sang=(8.2, 7.8, 0.8, 0.8, 1.0))
    return c.xong()


# ================================================================== ban 37: RUNG THAN TIEN (chu de 16)
NAM_DO = (226, 50, 60); NAM_DO2 = (160, 20, 36)


def nha_nam():
    """NHA NAM KHONG LO giua Cong vien (Rung than tien): mu nam do cham trang, than nha kem, cua tron, cua so sang, nam nho + dom sang"""
    c = Cv(104, 116)
    X = 52
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([6 * U, 6 * U, 98 * U, 96 * U], fill=110)
    h = h.filter(ImageFilter.GaussianBlur(8 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (200, 255, 220, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    c.ell(X, 108, 40, 6, (110, 170, 90), (70, 120, 60), vien=None)
    c.poly([(X - 26, 108), (X - 22, 52), (X + 22, 52), (X + 26, 108)], (255, 244, 220), (226, 206, 170), sang=(X - 12, 64, 6, 14, 0.4))
    c.rrect(X - 9, 80, X + 9, 108, 9, (150, 96, 56), (100, 60, 32))
    c.ell(X + 5, 94, 1.3, 1.3, (255, 214, 60), (214, 150, 30), dv=0.25)
    for x, y in ((X - 17, 88), (X + 17, 88)):
        c.ell(x, y, 4.6, 4.6, (255, 236, 150), (255, 190, 80), vien=(150, 96, 56), dv=0.6, sang=(x - 1.4, y - 1.4, 1.4, 1.4, 0.9))
        c.line([(x - 4.6, y), (x + 4.6, y)], 0.6, (150, 96, 56)); c.line([(x, y - 4.6), (x, y + 4.6)], 0.6, (150, 96, 56))
    # mu nam
    c.ell(X, 46, 46, 30, NAM_DO, NAM_DO2, dv=0.6, sang=(X - 18, 32, 12, 8, 0.4))
    c.poly([(X - 47, 50), (X + 47, 50), (X + 40, 58), (X - 40, 58)], (255, 236, 220), (230, 200, 180), vien=(170, 130, 110), dv=0.4)
    rnd = random.Random(16)
    for (x, y, r) in ((X - 24, 34, 5), (X + 4, 26, 6), (X + 28, 38, 5), (X - 6, 44, 4), (X + 18, 22, 3.4), (X - 32, 46, 3.4), (X + 36, 48, 3)):
        c.ell(x, y, r, r * 0.8, (255, 255, 255), (230, 230, 240), dv=0.3)
    for x, y, m in ((X - 36, 108, (120, 220, 255)), (X + 38, 108, (190, 140, 255))):
        c.rrect(x - 1.4, y - 9, x + 1.4, y, 1, (255, 250, 240), (220, 210, 200), dv=0.25)
        c.ell(x, y - 10, 5, 3.4, m, toi(m, 0.7), dv=0.3, sang=(x - 1.6, y - 11, 1.4, 0.8, 0.8))
    for i in range(10):
        x, y = X + rnd.uniform(-48, 48), rnd.uniform(8, 100)
        c.sao(x, y, rnd.uniform(0.8, 1.6), (255, 255, 220), None, vien=None, n=4, trong=0.3)
    return c.xong()


def nam_sang():
    """CUM NAM PHAT SANG xanh tim (Rung than tien)"""
    c = Cv(30, 30)
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([1 * U, 4 * U, 29 * U, 30 * U], fill=140)
    h = h.filter(ImageFilter.GaussianBlur(3 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (140, 230, 255, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    for x, y, r, m in ((9, 29, 6.4, (110, 210, 255)), (20, 29, 5.2, (180, 130, 255)), (15, 29, 3.6, (120, 255, 210))):
        c.rrect(x - r * 0.25, y - r * 1.5, x + r * 0.25, y, r * 0.2, (240, 250, 255), (200, 220, 236), dv=0.25)
        c.ell(x, y - r * 1.6, r, r * 0.7, m, toi(m, 0.65), dv=0.3, sang=(x - r * 0.35, y - r * 1.85, r * 0.3, r * 0.2, 0.9))
        for dx in (-0.4, 0.35):
            c.ell(x + dx * r, y - r * 1.7, r * 0.12, r * 0.1, (255, 255, 255), vien=None)
    return c.xong()


def den_tien():
    """DEN TIEN: que go cong, qua cau sang treo, dom sang quanh (Rung than tien)"""
    c = Cv(24, 52)
    c.line([(8, 51), (7, 30), (9, 16), (16, 10)], 1.2, (130, 90, 60), vien=(80, 54, 30), dv=0.3)
    c.line([(16, 10), (16, 14)], 0.4, (200, 200, 210))
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([8 * U, 10 * U, 24 * U, 26 * U], fill=170)
    h = h.filter(ImageFilter.GaussianBlur(2.6 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (200, 255, 200, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    c.ell(16, 18, 4, 4, (230, 255, 210), (150, 236, 160), vien=(90, 160, 110), dv=0.4, sang=(15, 17, 1.4, 1.4, 1.0))
    for x, y in ((11, 8), (21, 12), (19, 25), (10, 22)):
        c.sao(x, y, 1.0, (255, 255, 220), None, vien=None, n=4, trong=0.3)
    for i, a in enumerate((-40, 20, 200)):
        r = math.radians(a)
        c.la(8 + 3 * math.cos(r), 34 + 3 * math.sin(r), 2.6, a, (90, 170, 90))
    return c.xong()


def hoa_pha_le():
    """HOA PHA LE xanh tim trong suot (Rung than tien)"""
    c = Cv(20, 34)
    c.line([(10, 33), (10, 14)], 0.8, (90, 170, 120), vien=(50, 110, 80), dv=0.2)
    c.la(7, 25, 3.2, 210, (90, 180, 120)); c.la(13, 21, 3.2, -30, (90, 180, 120))
    for i in range(6):
        a = math.radians(i * 60)
        x, y = 10 + 4 * math.cos(a), 10 + 4 * math.sin(a)
        c.poly([(10, 10), (10 + 7.5 * math.cos(a - 0.35), 10 + 7.5 * math.sin(a - 0.35)), (10 + 8.5 * math.cos(a), 10 + 8.5 * math.sin(a)),
                (10 + 7.5 * math.cos(a + 0.35), 10 + 7.5 * math.sin(a + 0.35))], (200, 180, 255), (130, 110, 230), vien=(90, 70, 190), dv=0.3)
    c.ell(10, 10, 2.2, 2.2, (255, 255, 220), (255, 220, 120), dv=0.25)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 236 // 255))
    return c.xong()


def dom_dom_lo():
    """LO DOM DOM thuy tinh sang vang (Rung than tien)"""
    c = Cv(14, 18)
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([0, 2 * U, 14 * U, 18 * U], fill=170)
    h = h.filter(ImageFilter.GaussianBlur(2 * U))
    c.im.paste(Image.new('RGBA', c.im.size, (255, 255, 170, 255)), (0, 0), h.point(lambda v: v * 2 // 5))
    c.rrect(3, 5, 11, 17, 2, (220, 240, 255), (170, 200, 226), vien=(110, 140, 170), dv=0.3)
    c.rrect(3.6, 3, 10.4, 5.4, 0.6, (150, 100, 60), (100, 60, 32), dv=0.25)
    for x, y in ((5.6, 9), (8.4, 12), (6.6, 14.4), (8.8, 7.6)):
        c.ell(x, y, 0.8, 0.8, (255, 255, 150), (220, 230, 80), vien=None)
    return c.xong()


# ================================================================== ban 37: NANG CAP TINH NHAN (chu de 2) - phu kin ban do
HO1 = (255, 120, 160); HO2 = (236, 50, 90); HO3 = (255, 176, 200); HO4 = (214, 30, 64)


def _quang(c, x0, y0, x1, y1, mau, muc=110, mo=7):
    """quang sang mo sau vat (hinh elip trong hop x0..x1, y0..y1)"""
    h = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(h).ellipse([x0 * U, y0 * U, x1 * U, y1 * U], fill=muc)
    h = h.filter(ImageFilter.GaussianBlur(mo * U))
    c.im.paste(Image.new('RGBA', c.im.size, tuple(mau) + (255,)), (0, 0), h.point(lambda v: v * 2 // 5))


def _trong_tim(x, y, cx, cy, r):
    """diem (x, y) co nam trong trai tim lon tam (cx, cy) ban kinh r khong"""
    X, Y = (x - cx) / r * 1.18, -(y - cy) / r * 1.18 + 0.3
    q = X * X + Y * Y - 1.0
    return q * q * q - X * X * Y * Y * Y <= 0


def cay_tinh_yeu():
    """CAY TINH YEU giua Cong vien (Tinh nhan): than cong chia canh, tan la ket tu hang chuc trai tim hong / do thanh 1 trai tim lon,
    tim nho treo day, canh hoa rai duoi goc, lap lanh"""
    c = Cv(104, 118)
    X = 52
    _quang(c, 8, 0, 96, 84, (255, 214, 230), 90, 7)
    c.ell(X, 110, 40, 6.4, (120, 186, 96), (80, 140, 70), vien=None)
    # than + canh
    c.poly([(X - 9, 111), (X - 5, 92), (X - 6, 76), (X - 2, 64), (X + 3, 64), (X + 6, 78), (X + 5, 94), (X + 10, 111)], GO, GO2, sang=(X - 4, 90, 2, 10, 0.3))
    _canh_cay(c, [(X - 2, 70), (X - 12, 58), (X - 22, 50)], 4.4, 2.2)
    _canh_cay(c, [(X + 2, 68), (X + 12, 56), (X + 24, 48)], 4.4, 2.2)
    _canh_cay(c, [(X, 66), (X + 1, 50), (X - 2, 38)], 4.0, 2.0)
    for x in (X - 6, X + 4):
        c.line([(x, 100), (x + 1.4, 82)], 0.5, toi(GO2, 0.8))
    # tan: TRAI TIM LON (nen dam) + tim nho xep kin ben trong (lop sau dam, lop truoc sang) -> nhin xa ro hinh trai tim
    c.tim(X, 40, 44, (226, 70, 110), (176, 30, 70), vien=(150, 20, 56), dv=0.6)
    rnd = random.Random(214)
    lop1, lop2 = [], []
    for gy in range(0, 84, 6):
        for gx in range(-52, 53, 6):
            x, y = X + gx + rnd.uniform(-1.6, 1.6) + (3 if (gy // 6) % 2 else 0), gy + rnd.uniform(-1.6, 1.6)
            if _trong_tim(x, y, X, 40, 40):
                (lop1 if rnd.random() < 0.62 else lop2).append((x, y))
    for i, (x, y) in enumerate(sorted(lop1, key=lambda d: d[1])):
        m = (HO2, HO4, HO1, HO2)[i % 4]
        c.tim(x, y, rnd.uniform(4.6, 6.0), toi(m, 0.92), toi(m, 0.66), vien=toi(m, 0.5), dv=0.35)
    for i, (x, y) in enumerate(sorted(lop2, key=lambda d: d[1])):
        m = (HO1, HO3, HO1, (255, 210, 226))[i % 4]
        c.tim(x, y - 1, rnd.uniform(3.6, 5.0), m, toi(m, 0.8), vien=toi(m, 0.55), dv=0.3)
    # tim treo day
    for x, y, d, m in ((X - 30, 58, 12, HO4), (X - 12, 70, 10, HO1), (X + 14, 69, 12, HO2), (X + 32, 56, 10, HO3)):
        c.line([(x, y), (x, y + d)], 0.4, (240, 230, 236))
        c.tim(x, y + d + 2.6, 3.0, m, toi(m, 0.75), dv=0.3)
    # canh hoa duoi goc + tim nho tren co
    for i in range(16):
        x, y = X + rnd.uniform(-36, 36), 110 + rnd.uniform(-3.4, 3.4)
        m = (HO1, HO4, HO3)[i % 3]
        c.ell(x, y, 1.4, 0.8, m, toi(m, 0.8), vien=None)
    for x in (X - 24, X + 22):
        c.tim(x, 107, 3.2, HO2, HO4, dv=0.3)
    for i in range(12):
        x, y = X + rnd.uniform(-46, 46), rnd.uniform(4, 84)
        c.sao(x, y, rnd.uniform(1.0, 1.8), (255, 255, 240), None, vien=None, n=4, trong=0.3)
    return c.xong()


def ghe_tim():
    """GHE DAI LUNG TRAI TIM (Tinh nhan): khung sat trang uon trai tim, mat ghe go hong, nem hong"""
    c = Cv(46, 34)
    TR = (250, 248, 252); TR2 = (206, 200, 216)
    c.ell(23, 32.4, 20, 2.0, (0, 0, 0), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 40 // 255))
    for x in (6, 40):
        c.line([(x, 33), (x, 18)], 1.6, TR, vien=TR2, dv=0.35)
    c.rrect(3, 20, 43, 24, 1.4, (226, 160, 120), (176, 110, 76), sang=(12, 21, 6, 1, 0.3))
    c.rrect(5, 17.6, 41, 21, 1.6, HO3, HO1, dv=0.35)
    c.line([(5, 18), (5, 6), (41, 6), (41, 18)], 1.4, TR, vien=TR2, dv=0.35)
    c.tim(23, 11.6, 6.4, (255, 255, 255), (236, 230, 240), vien=TR2, dv=0.5)
    c.tim(23, 11.6, 4.4, HO2, HO4, dv=0.35)
    for x in (12, 34):
        c.tim(x, 11.6, 2.8, TR, TR2, vien=TR2, dv=0.35)
    for x in (9, 37):
        c.line([(x, 24), (x - 1, 33)], 1.2, TR, vien=TR2, dv=0.3)
    return c.xong()


def hop_socola():
    """HOP SO CO LA TRAI TIM (Tinh nhan): nap do no vang, vai vien so co la lo ra"""
    c = Cv(24, 18)
    c.ell(12, 16.6, 10, 1.6, (0, 0, 0), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 40 // 255))
    c.tim(12, 10.6, 8.6, (176, 22, 46), (120, 10, 30), dv=0.4)
    c.tim(12, 9.0, 8.0, HO4, (160, 16, 40), dv=0.4)
    c.line([(5.4, 4.6), (18.6, 13.6)], 1.0, VANG_T, vien=VANG_T2, dv=0.25)
    for d in (-1, 1):
        c.ell(12 + d * 2.0, 5.6, 2.2, 1.3, VANG_T, VANG_T2, dv=0.25)
    c.ell(12, 5.8, 0.9, 0.9, VANG_T2, vien=None)
    for x in (3.6, 20.4):
        c.ell(x, 15, 1.8, 1.4, (110, 60, 36), (70, 36, 20), dv=0.25, sang=(x - 0.6, 14.4, 0.5, 0.3, 0.6))
    return c.xong()


def hom_thu_tinh():
    """HOM THU TINH YEU (Tinh nhan): hom thu hong tren cot, tim tren cua, thu dan tim cam lo ra"""
    c = Cv(20, 36)
    c.line([(10, 35), (10, 20)], 1.6, (250, 248, 252), vien=(200, 196, 214), dv=0.35)
    c.ell(10, 35, 4, 1.2, (120, 186, 96), (80, 140, 70), vien=None)
    c.rrect(3, 8, 17, 21, 2.4, HO1, (226, 80, 130), sang=(6, 11, 2, 3, 0.4))
    c.ell(10, 8.4, 7, 4.4, HO1, (226, 80, 130), dv=0.5)
    c.rrect(5, 11.4, 15, 12.4, 0.4, (150, 40, 80), vien=None)
    c.tim(10, 16.4, 2.8, (255, 255, 255), (236, 230, 240), dv=0.3)
    for x, g in ((7.6, -14), (12.4, 10)):
        a = math.radians(g)
        c.poly([(x - 2.4 * math.cos(a), 11.6 - 2.4 * math.sin(a)), (x + 2.4 * math.cos(a), 11.6 + 2.4 * math.sin(a)),
                (x + 2.4 * math.cos(a) + 3.4 * math.sin(a), 11.6 + 2.4 * math.sin(a) - 3.4 * math.cos(a)),
                (x - 2.4 * math.cos(a) + 3.4 * math.sin(a), 11.6 - 2.4 * math.sin(a) - 3.4 * math.cos(a))], (255, 252, 240), (226, 220, 200), dv=0.3)
    c.tim(12.2, 8.6, 1.1, HO4, vien=None)
    c.line([(17, 12), (19, 12), (19, 6)], 0.6, (200, 196, 214))
    c.poly([(19, 6), (19, 3.4), (16, 4.4)], HO4, (160, 16, 40), dv=0.25)
    return c.xong()


def nen_tim():
    """NEN TRAI TIM (Tinh nhan): 3 nen trong ly thuy tinh hong dan tim, lua am"""
    c = Cv(26, 20)
    _quang(c, 1, 0, 25, 18, (255, 214, 160), 150, 2.4)
    for x, hh in ((6, 9), (13, 12), (20, 8)):
        y0 = 19 - hh
        c.rrect(x - 3, y0, x + 3, 19, 1.0, (255, 214, 226), (236, 160, 190), vien=(200, 120, 160), dv=0.3)
        c.rrect(x - 2.2, y0 + 2, x + 2.2, 18.4, 0.8, (255, 248, 236), (240, 226, 206), vien=None)
        c.tim(x, y0 + hh * 0.6, 1.4, HO2, vien=None)
        c.line([(x, y0 + 2), (x, y0 + 0.6)], 0.3, (60, 40, 30))
        c.poly([(x, y0 - 3.2), (x + 1.1, y0 - 0.8), (x, y0 + 0.7), (x - 1.1, y0 - 0.8)], (255, 236, 140), (255, 160, 50), vien=None)
        c.ell(x, y0 - 0.9, 0.45, 0.8, (255, 255, 230), vien=None)
    return c.xong()


# ================================================================== ban 37: NANG CAP VUI NHON (chu de 3) - phu kin ban do
VN = [(255, 80, 80), (255, 190, 40), (70, 200, 110), (70, 150, 255), (190, 110, 255), (255, 120, 200), (60, 215, 220)]


def _bong_bay(c, x, y, r, m, day_toi=None):
    c.ell(x, y, r, r * 1.16, m, toi(m, 0.72), dv=0.4, sang=(x - r * 0.36, y - r * 0.46, r * 0.26, r * 0.32, 0.75))
    c.poly([(x - r * 0.18, y + r * 1.22), (x + r * 0.18, y + r * 1.22), (x, y + r * 1.06)], toi(m, 0.8), vien=None)
    if day_toi:
        pts = [(x + math.sin(i * 0.9) * 0.6 * (i % 2), y + r * 1.2 + (day_toi[1] - y - r * 1.2) * i / 6.0 + 0) for i in range(7)]
        pts = [(x + (day_toi[0] - x) * i / 6.0 + math.sin(i * 1.4) * 0.6, y + r * 1.2 + (day_toi[1] - y - r * 1.2) * i / 6.0) for i in range(7)]
        c.line(pts, 0.35, (150, 150, 165))


def banh_kem_to():
    """BANH KEM KHONG LO giua Cong vien (Vui nhon): 3 tang kem chay, rac hat mau, dau tay, nen sinh nhat chay, ngoi sao tren dinh,
    chum bong bay buoc 2 ben"""
    c = Cv(110, 118)
    X = 55
    _quang(c, 6, 4, 104, 112, (255, 236, 200), 110, 8)
    # bong bay 2 ben (sau banh)
    for x, y, m in ((12, 22, VN[3]), (22, 12, VN[0]), (6, 40, VN[1]), (98, 24, VN[4]), (88, 12, VN[5]), (104, 42, VN[2])):
        _bong_bay(c, x, y, 6.6, m, day_toi=(X - 30 if x < X else X + 30, 104))
    # dia bac
    c.ell(X, 108, 46, 8, (240, 242, 250), (186, 192, 214), sang=(X - 18, 106, 12, 2, 0.6))
    tang = ((78, 108, 40, (255, 176, 206), (236, 120, 170)), (54, 80, 31, (255, 236, 176), (240, 200, 120)), (32, 56, 22, (186, 226, 255), (120, 180, 240)))
    rnd = random.Random(303)
    for (y0, y1, w, m, m2) in tang:
        c.rrect(X - w, y0, X + w, y1, 4, m, m2, sang=(X - w * 0.55, y0 + 6, w * 0.16, (y1 - y0) * 0.3, 0.35))
        # kem chay tren mep
        pts = [(X - w - 0.6, y0 + 1)]
        n = int(w / 3.2)
        for i in range(n + 1):
            x = X - w + i * 2 * w / n
            pts.append((x, y0 + 1 + (6.0 if i % 2 else 2.4) + (rnd.uniform(0, 2.4) if i % 2 else 0)))
        pts += [(X + w + 0.6, y0 + 1), (X + w - 2, y0 - 1.6), (X - w + 2, y0 - 1.6)]
        c.poly(pts, (255, 255, 255), (238, 240, 250), vien=(214, 214, 230), dv=0.35)
        for i in range(int(w * 0.9)):
            x, y = X + rnd.uniform(-w + 3, w - 3), rnd.uniform(y0 + 9, y1 - 3)
            mm = VN[i % 7]
            a = rnd.uniform(0, math.pi)
            c.line([(x - math.cos(a) * 1.2, y - math.sin(a) * 1.2), (x + math.cos(a) * 1.2, y + math.sin(a) * 1.2)], 0.9, mm)
        # dau tay quanh chan tang
        for i in range(int(w / 6)):
            x = X - w + 4 + i * (2 * w - 8) / max(1, int(w / 6) - 1)
            c.ell(x, y1 - 1, 2.4, 2.2, (236, 40, 56), (170, 16, 36), dv=0.3, sang=(x - 0.7, y1 - 1.8, 0.6, 0.5, 0.8))
            c.poly([(x - 1.4, y1 - 3), (x, y1 - 4.4), (x + 1.4, y1 - 3)], (90, 180, 80), vien=None)
    # nen
    for x, m in ((X - 12, VN[0]), (X - 4, VN[3]), (X + 4, VN[1]), (X + 12, VN[4])):
        c.rrect(x - 1.3, 21, x + 1.3, 33, 0.5, m, toi(m, 0.8), dv=0.25)
        for j in range(3):
            c.line([(x - 1.2, 23 + j * 3.6), (x + 1.2, 24.6 + j * 3.6)], 0.5, (255, 255, 255))
        c.poly([(x, 14.6), (x + 1.8, 18.4), (x, 20.4), (x - 1.8, 18.4)], (255, 226, 90), (255, 140, 40), dv=0.25)
        c.ell(x, 18.6, 0.7, 1.1, (255, 255, 230), vien=None)
    # sao tren dinh
    c.line([(X, 32), (X, 8)], 0.8, (220, 220, 230))
    c.sao(X, 6.4, 6.0, (255, 220, 70), (240, 160, 20), dv=0.45, sang=(X - 1.6, 4.4, 1.6, 1.4, 0.6))
    for i in range(18):
        x, y = rnd.uniform(4, 106), rnd.uniform(2, 100)
        c.sao(x, y, rnd.uniform(0.9, 1.7), (255, 255, 240), None, vien=None, n=4, trong=0.3)
    return c.xong()


def hop_lo_xo():
    """HOP LO XO VUI NHON (Vui nhon): hop soc mau co tay quay, nap mo, lo xo bat ra mat chu he cuoi doi mu tiec"""
    c = Cv(28, 44)
    c.ell(14, 42.6, 11, 1.6, (0, 0, 0), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 40 // 255))
    c.rrect(4, 26, 24, 43, 1.0, VN[0], toi(VN[0], 0.72), sang=(7, 29, 2, 4, 0.35))
    for i in range(4):
        c.rrect(4 + i * 5, 26, 6.6 + i * 5, 43, 0.2, VN[1], toi(VN[1], 0.8), vien=None)
    c.poly([(4, 26), (24, 26), (27, 19), (7, 19)], VN[3], toi(VN[3], 0.75), dv=0.35)
    c.line([(24, 33), (27, 33), (27, 30)], 0.8, (190, 190, 200))
    c.ell(27, 30, 1.1, 1.1, VN[4], vien=None)
    pts = [(14 + (2.6 if i % 2 else -2.6), 26 - i * 1.6) for i in range(8)]
    c.line(pts, 0.8, (200, 200, 214), vien=(140, 140, 156), dv=0.25)
    c.ell(14, 11, 6.4, 6.0, (255, 236, 220), (236, 206, 190), dv=0.4)
    for x, m in ((8, VN[5]), (20, VN[1]), (9.4, VN[2]), (18.6, VN[6])):
        c.ell(x, 9.6 + (2 if x in (9.4, 18.6) else 0), 2.2, 2.2, m, toi(m, 0.75), dv=0.3)
    for x in (11.6, 16.4):
        c.ell(x, 10.2, 0.8, 1.1, (40, 30, 40), vien=None)
    c.ell(14, 12.4, 1.4, 1.4, (240, 40, 50), (180, 20, 30), dv=0.25)
    c.arc(14, 13.0, 3.0, 2.0, 20, 160, 0.6, (160, 40, 50))
    c.poly([(9.6, 6.2), (14, -3.4 + 4), (18.4, 6.2)], VN[4], toi(VN[4], 0.7), dv=0.3)
    c.ell(14, 0.9, 1.2, 1.2, (255, 255, 255), vien=None)
    return c.xong()


def xe_bong_ngo():
    """XE BONG NGO (Vui nhon): mai che soc do trang, tu kinh day bong ngo vang, banh xe"""
    c = Cv(40, 48)
    c.ell(20, 46.4, 16, 1.6, (0, 0, 0), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 40 // 255))
    for x in (8, 32):
        c.line([(x, 20), (x, 9)], 1.0, (230, 230, 240), vien=(170, 170, 186), dv=0.25)
    pts = [(4, 10), (20, 2), (36, 10)]
    c.poly(pts, (255, 255, 255), (230, 230, 240), dv=0.4)
    for i in range(4):
        x0 = 4 + i * 8
        c.poly([(x0, 10), (20, 2), (x0 + 4, 10)], (230, 40, 56), (180, 20, 36), vien=None)
    for i in range(8):
        c.ell(6 + i * 4, 10.6, 2.0, 1.6, (230, 40, 56) if i % 2 == 0 else (255, 255, 255), dv=0.25)
    c.rrect(8, 18, 32, 32, 1.0, (226, 246, 255), (190, 220, 240), vien=(120, 150, 180), dv=0.4)
    rnd = random.Random(33)
    for i in range(40):
        x, y = rnd.uniform(10, 30), rnd.uniform(22, 31)
        c.ell(x, y, 1.6, 1.4, (255, 246, 210), (240, 206, 120), dv=0.2)
    c.rrect(6, 32, 34, 41, 1.2, (230, 40, 56), (170, 16, 36), sang=(10, 34, 4, 2, 0.35))
    c.rrect(6, 32, 34, 33.6, 0.4, VANG_T, VANG_T2, vien=None)
    for x in (12, 28):
        c.ell(x, 42, 4.0, 4.0, (60, 60, 70), (30, 30, 40), dv=0.35)
        c.ell(x, 42, 1.6, 1.6, (200, 200, 210), vien=None)
    return c.xong()


def keo_bong_gon():
    """KEO BONG GON (Vui nhon): 3 que keo bong hong / xanh / tim cam trong coc soc"""
    c = Cv(22, 34)
    for x, y, m, g in ((6.6, 10, (255, 170, 210), -10), (15.4, 9, (170, 214, 255), 12), (11, 6, (214, 176, 255), 0)):
        a = math.radians(g)
        c.line([(11 + (x - 11) * 0.3, 24), (x, y + 4)], 0.7, (250, 246, 236), vien=(206, 196, 180), dv=0.2)
        for j in range(7):
            u = j * 0.9
            c.ell(x + math.cos(u * 2.1) * 2.2, y + math.sin(u * 1.7) * 2.0 - 1, 3.0, 2.8, m, toi(m, 0.88), vien=None)
        c.ell(x - 1.2, y - 2.0, 1.4, 1.0, tron(m, (255, 255, 255), 0.6), vien=None)
    c.poly([(5, 22), (17, 22), (15.6, 33), (6.4, 33)], (255, 255, 255), (236, 236, 244), dv=0.35)
    for i in range(3):
        c.poly([(6.2 + i * 4, 22), (8.2 + i * 4, 22), (7.8 + i * 3.2, 33), (6.4 + i * 3.2, 33)], (90, 170, 255), toi((90, 170, 255), 0.8), vien=None)
    return c.xong()


# ================================================================== ban 37: NANG CAP CONG VIEN HOA (chu de 5) - phu kin ban do
HOA_M = [(255, 120, 170), (240, 50, 70), (255, 214, 60), (255, 255, 255), (190, 120, 255), (255, 150, 60)]


def _bui_hoa(c, x0, x1, y, cao, seed, n=None, la=True):
    """luong hoa tran: la xanh duoi, hoa 5 canh nhieu mau xep day phia tren"""
    rnd = random.Random(seed)
    w = x1 - x0
    n = n or int(w * 0.9)
    if la:
        for i in range(int(w * 0.6)):
            c.la(rnd.uniform(x0, x1), y - rnd.uniform(0, cao * 0.6), rnd.uniform(2.2, 3.4), rnd.uniform(0, 360), XANH)
    for i in range(n):
        x, yy = rnd.uniform(x0 + 1, x1 - 1), y - rnd.uniform(0, cao)
        m = HOA_M[rnd.randrange(len(HOA_M))]
        _hoa5(c, x, yy, rnd.uniform(1.6, 2.4), m, toi(m, 0.8), (255, 200, 60) if m != (255, 214, 60) else (236, 120, 20))


def thap_hoa():
    """THAP HOA 3 TANG giua Cong vien (Cong vien hoa): chau da tron chong tang tran hoa nhieu mau, day thuong xuan ru xuong, qua cau hoa
    tren dinh, buom dau"""
    c = Cv(104, 118)
    X = 52
    c.ell(X, 111, 46, 6.4, (150, 150, 156), (110, 110, 118), sang=(X - 20, 110, 12, 2, 0.4))
    _bui_hoa(c, X - 46, X + 46, 111, 5, 51, n=60, la=False)
    tang = ((96, 110, 40), (66, 82, 29), (40, 54, 18))
    DA = (226, 220, 206); DA2 = (170, 160, 146)
    # cot da giua do cac tang (khong de chau lo lung)
    c.rrect(X - 7, 36, X + 7, 100, 2, DA, DA2, sang=(X - 3.6, 60, 1.6, 16, 0.4))
    for y in (58, 88):
        c.rrect(X - 9, y, X + 9, y + 4, 1.2, (240, 236, 226), (196, 188, 176))
    for i, (y0, y1, w) in enumerate(tang):
        c.rrect(X - w * 0.86, y0 + 2, X + w * 0.86, y1, 2.4, DA, DA2, sang=(X - w * 0.5, y0 + 5, w * 0.16, 3, 0.35))
        c.rrect(X - w, y0, X + w, y0 + 4, 1.6, (240, 236, 226), (196, 188, 176))
        for j in range(int(w / 5)):
            x = X - w * 0.8 + j * (w * 1.6) / max(1, int(w / 5) - 1)
            c.line([(x, y0 + 6), (x, y1 - 2)], 0.4, toi(DA2, 0.9))
        _bui_hoa(c, X - w + 1, X + w - 1, y0 + 1, 9 if i < 2 else 8, 60 + i)
        rnd = random.Random(70 + i)
        for j in range(6):                                    # day thuong xuan ru xuong
            x = X - w + 3 + j * (2 * w - 6) / 5.0
            pts = [(x + math.sin(q * 0.9 + j) * 1.2, y0 + 3 + q * 2.0) for q in range(int((y1 - y0) / 2.4))]
            c.line(pts, 0.6, (60, 140, 60))
            for q in range(1, len(pts), 2):
                c.la(pts[q][0] + 0.8, pts[q][1], 1.4, 30 + q * 40, (80, 170, 80))
    # qua cau hoa tren dinh
    c.rrect(X - 1.6, 30, X + 1.6, 42, 0.6, (120, 90, 60), (80, 56, 36), dv=0.25)
    c.ell(X, 24, 13, 13, (110, 180, 90), (70, 130, 60), dv=0.4)
    rnd = random.Random(88)
    for i in range(46):
        a, r = rnd.uniform(0, 2 * math.pi), 12 * math.sqrt(rnd.random())
        m = (HOA_M[0], (255, 255, 255), (255, 176, 206), HOA_M[0])[i % 4]
        _hoa5(c, X + r * math.cos(a), 24 + r * math.sin(a) * 0.95, rnd.uniform(1.8, 2.5), m, toi(m, 0.8))
    for x, y, m, g in ((X - 28, 28, (255, 170, 60), -20), (X + 30, 52, (120, 190, 255), 15)):
        for d in (-1, 1):
            c.ell(x + d * 2.4, y - 1, 2.4, 2.0, m, toi(m, 0.7), dv=0.3)
            c.ell(x + d * 1.8, y + 1.6, 1.6, 1.4, m, toi(m, 0.7), dv=0.3)
        c.line([(x, y - 2.4), (x, y + 2.4)], 0.6, (50, 40, 50))
    for i in range(10):
        x, y = rnd.uniform(6, 98), rnd.uniform(6, 96)
        c.sao(x, y, rnd.uniform(0.9, 1.6), (255, 255, 240), None, vien=None, n=4, trong=0.3)
    return c.xong()


def chau_tulip():
    """CHAU HOA TULIP (Cong vien hoa): chau dat nung, 5 bong tulip do / vang / hong, la dai"""
    c = Cv(24, 32)
    for i, (x, y, m) in enumerate(((6, 9, (240, 50, 70)), (12, 6, (255, 200, 50)), (18, 9, (255, 130, 180)), (9, 13, (255, 150, 60)), (15, 12, (240, 60, 110)))):
        c.line([(12 + (x - 12) * 0.3, 22), (x, y + 3)], 0.7, (70, 150, 70))
        c.poly([(x - 2.4, y - 1), (x - 2.0, y + 3), (x + 2.0, y + 3), (x + 2.4, y - 1), (x + 1.2, y + 0.4), (x, y - 2.2), (x - 1.2, y + 0.4)], m, toi(m, 0.72), dv=0.3,
               sang=(x - 0.9, y, 0.5, 1.0, 0.5))
    for g in (-60, -110, 70, 115):
        c.la(12 + (3 if g > 0 else -3), 19, 4.6, g, XANH)
    c.poly([(5, 21), (19, 21), (17, 31), (7, 31)], (214, 110, 60), (160, 70, 36), sang=(8, 24, 1.6, 3, 0.35))
    c.rrect(4, 19.6, 20, 22.6, 0.8, (226, 124, 70), (176, 84, 44))
    return c.xong()


def binh_tuoi():
    """BINH TUOI CAY (Cong vien hoa): binh xanh la voi voi dai, vai giot nuoc, bui hoa nho canh"""
    c = Cv(26, 18)
    _bui_hoa(c, 1, 9, 17, 5, 91, n=6)
    c.poly([(17, 9), (24.6, 3.6), (25.6, 4.8), (19, 11.6)], (90, 180, 140), (50, 130, 100), dv=0.3)
    c.ell(25, 4.0, 1.4, 1.8, (110, 200, 160), (60, 140, 110), dv=0.25)
    c.rrect(9, 7, 19, 17, 2.6, (100, 196, 150), (56, 140, 104), sang=(11, 9, 1.6, 3, 0.4))
    c.arc(14, 7, 4.2, 4.4, 180, 360, 1.0, (60, 140, 104))
    for x, y in ((24.6, 9), (23.4, 12.4)):
        c.poly([(x, y - 1.4), (x + 0.8, y + 0.3), (x, y + 1.0), (x - 0.8, y + 0.3)], (170, 220, 255), (100, 170, 236), dv=0.2)
    return c.xong()


def xe_hoa():
    """XE CUT KIT CHO HOA (Cong vien hoa): thung go, hoa nhieu mau tran day, banh xe truoc, 2 tay cam"""
    c = Cv(40, 30)
    c.ell(20, 28.6, 16, 1.4, (0, 0, 0), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 40 // 255))
    for y in (19, 21):
        c.line([(26, y), (38, y - 4)], 1.0, GO2)
    c.poly([(3, 12), (29, 12), (26, 23), (6, 23)], GO, GO2, sang=(9, 15, 3, 2, 0.3))
    for x in (10, 16, 22):
        c.line([(x, 12.6), (x - 0.4, 22.4)], 0.4, toi(GO2, 0.8))
    _bui_hoa(c, 3, 29, 13, 9, 41, n=34)
    c.line([(14, 23), (12, 28.4)], 0.8, (90, 90, 100))
    c.ell(8, 25, 3.6, 3.6, (60, 60, 70), (30, 30, 40), dv=0.3)
    c.ell(8, 25, 1.3, 1.3, (200, 200, 210), vien=None)
    return c.xong()


# ================================================================== ban 37: NANG CAP CO HON (chu de 6) - phu kin ban do
SON = (176, 30, 30); SON2 = (110, 14, 18)


def _khoi(c, x, y, cao, seed):
    rnd = random.Random(seed)
    pts = [(x + math.sin(i * 0.7 + seed) * (0.6 + i * 0.12), y - i * cao / 10.0) for i in range(11)]
    c.line(pts, 0.5, (226, 226, 230))
    c.im.putalpha(c.im.getchannel('A'))


def mam_cung():
    """MAM CUNG CO HON (Co hon): ban son do thap, dia ngu qua (cam, chuoi), bat chao, nen do, bat huong khoi, xap vang ma"""
    c = Cv(46, 34)
    c.ell(23, 32.6, 20, 1.6, (0, 0, 0), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 50 // 255))
    for x in (6, 40):
        c.rrect(x - 1.4, 24, x + 1.4, 33, 0.4, SON, SON2, dv=0.3)
    c.rrect(2, 20, 44, 25, 1.0, SON, SON2, sang=(10, 21, 6, 1, 0.3))
    c.rrect(2, 20, 44, 21.2, 0.4, (226, 180, 70), (176, 130, 40), vien=None)
    # dia ngu qua
    c.ell(23, 18.6, 9, 2.2, (230, 206, 120), (190, 150, 60), dv=0.3)
    for x, y in ((19, 15), (23, 14.6), (27, 15), (21, 11.4), (25, 11.4), (23, 8.4)):
        c.ell(x, y, 2.4, 2.3, (255, 150, 30), (220, 100, 10), dv=0.25, sang=(x - 0.7, y - 0.7, 0.6, 0.5, 0.7))
    c.arc(17, 13, 4, 4.6, 200, 330, 1.5, (250, 220, 70), vien=(200, 160, 40), dv=0.25)
    # bat chao + nen
    for x in (10, 36):
        c.ell(x, 18.4, 3.6, 1.6, (240, 240, 250), (200, 206, 226), dv=0.3)
        c.ell(x, 17.6, 2.6, 0.8, (250, 244, 226), vien=None)
    for x in (4.6, 41.4):
        c.rrect(x - 0.9, 12, x + 0.9, 20, 0.3, (220, 40, 40), (160, 20, 20), dv=0.2)
        c.poly([(x, 8.6), (x + 0.9, 10.8), (x, 12), (x - 0.9, 10.8)], (255, 226, 120), (255, 150, 40), vien=None)
    # bat huong + nhang + khoi
    c.rrect(29.6, 14, 34.4, 19, 1.0, (200, 190, 150), (150, 140, 100), dv=0.25)
    for j, x in enumerate((31, 32, 33)):
        c.line([(x, 14), (x - 0.6 + j * 0.6, 7)], 0.35, (176, 60, 40))
        c.ell(x - 0.6 + j * 0.6, 7, 0.4, 0.4, (255, 120, 40), vien=None)
        _khoi(c, x - 0.6 + j * 0.6, 6.4, 6, j + 3)
    # xap vang ma
    for i in range(3):
        c.rrect(11 + i * 0.3, 10.4 - i * 1.0, 16 + i * 0.3, 11.4 - i * 1.0, 0.2, (240, 200, 70), (200, 150, 30), dv=0.2)
    return c.xong()


def den_long_trang():
    """DEN LONG GIAY TRANG treo cot tre (Co hon): den tron giay trang mo sang, tua do, cot tre"""
    c = Cv(20, 48)
    _quang(c, 0, 4, 20, 30, (255, 236, 210), 130, 3)
    c.line([(5, 47), (5, 3), (13, 3)], 1.2, (190, 170, 100), vien=(130, 110, 60), dv=0.25)
    for y in (12, 24, 36):
        c.line([(4.2, y), (5.8, y)], 0.5, (130, 110, 60))
    c.line([(13, 3), (13, 7)], 0.3, (60, 50, 40))
    c.rrect(10.6, 6.6, 15.4, 8, 0.3, (60, 50, 40), vien=None)
    c.ell(13, 15, 6.0, 7.4, (255, 250, 236), (236, 220, 196), vien=(200, 180, 150), dv=0.35, sang=(11, 12, 2, 3, 0.7))
    for d in (-3.6, 0, 3.6):
        c.arc(13 + d * 0.15, 15, abs(d) + 0.01, 7.2, -90, 90, 0.3, (220, 200, 170))
    c.rrect(10.6, 22, 15.4, 23.4, 0.3, (60, 50, 40), vien=None)
    c.line([(13, 23.4), (13, 29)], 0.8, (200, 30, 30), vien=(140, 14, 14), dv=0.2)
    c.ell(5, 47, 3, 1, (100, 90, 70), vien=None)
    return c.xong()


def lo_hoa_vang():
    """LO HOA VANG (Co hon): thung sat duc lo, lua chay ruc, tan giay bay, quang do"""
    c = Cv(22, 28)
    _quang(c, 0, 0, 22, 26, (255, 150, 80), 150, 3)
    c.poly([(4, 13), (18, 13), (16.6, 27), (5.4, 27)], (70, 64, 66), (36, 32, 36), dv=0.35)
    rnd = random.Random(66)
    for i in range(9):
        x, y = rnd.uniform(6.4, 15.6), rnd.uniform(15, 25)
        c.ell(x, y, 0.6, 0.6, (255, 150, 50), vien=None)
    c.rrect(3.4, 12, 18.6, 14, 0.6, (90, 84, 86), (50, 46, 50), dv=0.25)
    c.poly([(5, 13), (6, 6), (8, 9), (10, 1.4), (12.4, 7), (14, 3), (16, 9), (17, 13)], (255, 200, 60), (255, 90, 30), vien=(220, 60, 20), dv=0.3)
    c.poly([(7.4, 13), (9, 8), (11, 4.6), (12.6, 9), (14.6, 13)], (255, 250, 180), (255, 190, 60), vien=None)
    for x, y in ((4, 4), (18, 2), (15, 0.8), (7, 1.4)):
        c.rrect(x - 0.8, y - 0.5, x + 0.8, y + 0.5, 0.2, (255, 170, 70), vien=None)
    return c.xong()


def bat_huong():
    """BAT HUONG (Co hon): bat gom men lam, 3 cay nhang dau do, khoi cuon"""
    c = Cv(14, 26)
    for j, x in enumerate((5.6, 7, 8.4)):
        c.line([(7 + (x - 7) * 0.4, 19), (x, 8)], 0.4, (176, 60, 40))
        c.ell(x, 8, 0.5, 0.5, (255, 120, 40), vien=None)
        _khoi(c, x, 7.4, 7, j + 7)
    c.ell(7, 24.4, 6, 1.2, (0, 0, 0), vien=None)
    c.im.putalpha(c.im.getchannel('A').point(lambda v: v * 200 // 255))
    c.poly([(1.6, 18.4), (12.4, 18.4), (11, 24.6), (3, 24.6)], (236, 230, 214), (190, 180, 160), dv=0.3, sang=(4, 20, 1, 2, 0.4))
    c.rrect(1.2, 17.6, 12.8, 19.4, 0.6, (226, 220, 204), (180, 170, 150), dv=0.25)
    c.line([(2.6, 21.4), (11.4, 21.4)], 0.5, (60, 90, 170))
    c.line([(3, 22.6), (11, 22.6)], 0.3, (60, 90, 170))
    return c.xong()


NUT = [nut_menu, nut_thu, nut_chat, nut_cam_xuc, nut_hanh_dong, nut_them, nut_dong, nut_phim, nut_phim_bat, bao_n] + [_bao_n(i) for i in range(1, 10)]

VAT = NUT + [vong, bui_0, bui_1, bui_2, bui_3, cong_hoa, khung_anh, huong_duong, rom_bi, bu_nhin, co_day, cay_thong, nguoi_tuyet, ong_noel, hop_qua, cong_tim, chu_love, gau_tim,
       cong_bong, sao_vui, bi_ngo, cay_ma, bia_mo, canh_tt, dai_phun, khi_cau, xich_du, den_long, chau_hoa, cong_trai,
       bi_chong, nen, nen_2, vac_thuoc, bi_to, cay_thong_to, bi_khong_lo, dau_lau_to, la_thu, mang_nhen, bu_nhin_bi, cay_den, gau_trang, xe_tuyet, qua_cau, bo_hoa, bong_tim, banh_kem, mang_tuyet, lap_lanh, khe_0, khe_1, khe_2, khe_3, khe_4,
       keo_gay, keo_mut, keo_mut2, pha_le, qua_nho, tat_noel, canh_cut, gau_noel, thong_tuyet, nguoi_tuyet2, cay_bang,
       mai_to, dao_chau, chau_quat, den_long_tet, banh_chung, cuc_vang, den_long_nho, hop_mut, bang_tet,
       bang_2027, chum_bong, hop_qua_vang, den_sao, gian_phao, mu_tiec, keo_no,
       nha_keo, keo_mut_cao, cupcake_to, kem_que, cay_keo_bong, keo_gay2, keo_deo, banh_quy,
       anh_dao_to, den_da, chau_anh_dao, o_giay, den_giay, canh_hoa_dong,
       den_ong_sao_to, den_ca_chep, tho_ngoc, mam_banh, banh_tt, den_sao_nho,
       dua_bien_to, du_bien, phao_boi, lau_cat, van_luot, bong_bien, xo_cat, dua_nuoc,
       cay_phong_to, dong_la, gio_tao, xe_bi_ngo, nam_thu, qua_thong,
       vong_quay_ngua, chong_chong, ngua_bap_benh, gau_bong, khoi_go, bong_da,
       lau_dai_bien, san_ho, rong_bien, ruong_bau, sao_bien_da, vo_so, ngoc_trai,
       nha_nam, nam_sang, den_tien, hoa_pha_le, dom_dom_lo,
       cay_tinh_yeu, ghe_tim, hop_socola, hom_thu_tinh, nen_tim,
       banh_kem_to, hop_lo_xo, xe_bong_ngo, keo_bong_gon,
       thap_hoa, chau_tulip, binh_tuoi, xe_hoa,
       mam_cung, den_long_trang, lo_hoa_vang, bat_huong]


def png_hd(im, he_so):
    bo = io.BytesIO(); im.save(bo, 'PNG', optimize=True)
    b = bo.getvalue()
    sau = 8 + 4 + 4 + 13 + 4
    ch = b'apHd' + bytes([he_so])
    return b[:sau] + struct.pack('>I', 1) + ch + struct.pack('>I', zlib.crc32(ch) & 0xFFFFFFFF) + b[sau:]


if __name__ == '__main__':
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    ims = []
    # anh trong suot thay cho cong "FARM" cu cua game (96 x 60 logic, crc32 anh goc 0976e328): cong moi la vat the p_cong_trai
    open(os.path.join(out, '0976e328.png'), 'wb').write(png_hd(Image.new('RGBA', (96 * S, 60 * S), (0, 0, 0, 0)), S))
    for f in VAT:
        im = f()
        if f.__name__ == 'cong_trai':
            im = im.resize((108 * S, 76 * S), Image.LANCZOS)        # vua khoang giua hang rao va may ATM
        # ban 35: vat to giua Cong vien (ve to cho net roi thu lai): cay thong cao ~130 diem (khong cham mep tren man HD)
        CO_GIUA = {'cay_thong_to': (86, 130), 'bi_khong_lo': (112, 105), 'dau_lau_to': (112, 109)}
        if f.__name__ in CO_GIUA:
            im = im.resize((CO_GIUA[f.__name__][0] * S, CO_GIUA[f.__name__][1] * S), Image.LANCZOS)
        open(os.path.join(out, 'p_%s.png' % f.__name__), 'wb').write(png_hd(im, S))
        ims.append((f.__name__, im))
        print('%-12s %dx%d' % (f.__name__, im.size[0] // S, im.size[1] // S))
    if '--xem' in sys.argv:
        W = 1500; x = y = 8; hang = 0
        sh = Image.new('RGBA', (W, 2600), (150, 196, 120, 255))
        for n, im in ims:
            if x + im.size[0] + 8 > W:
                x = 8; y += hang + 10; hang = 0
            sh.alpha_composite(im, (x, y)); x += im.size[0] + 10; hang = max(hang, im.size[1])
        sh.crop((0, 0, W, y + hang + 8)).convert('RGB').save(sys.argv[sys.argv.index('--xem') + 1])
