# Nhan vat chibi NHIN NGANG (quay phai) - ve moi hoan toan bang code (demo kieu "nhin ngang nhu tranh" cho quan tri xem).
# Don vi: diem anh HD (cung ti le nhan vat trong game: dau ~78 px, dung cao ~132 px). Goc toa do = hong (khop hang).
import math
from PIL import Image, ImageDraw, ImageFilter, ImageChops

SS = 6                      # sieu lay mau
W, H = 160, 184             # khung ve (diem anh HD)
OX, OY = 84, 146            # vi tri hong trong khung

MAU = {
    'test1': dict(toc=(246, 222, 80), toc_t=(214, 178, 52), toc_s=(255, 244, 168), toc_v=(132, 98, 22),
                  da=(255, 218, 184), da_t=(238, 178, 138), da_v=(150, 86, 54), ma=(255, 160, 150),
                  ao=(98, 188, 222), ao_t=(58, 138, 182), ao_s=(166, 226, 244), ao_v=(22, 72, 104), nut=(232, 246, 252),
                  quan=(212, 206, 176), quan_t=(170, 164, 132), quan_v=(98, 92, 64),
                  giay=(74, 156, 184), giay_t=(42, 108, 140), giay_v=(18, 58, 82), de=(236, 240, 236),
                  mat=(38, 38, 46), mat2=(110, 118, 136)),
    'tim':   dict(toc=(170, 96, 214), toc_t=(126, 62, 172), toc_s=(220, 168, 246), toc_v=(70, 30, 98),
                  da=(255, 218, 184), da_t=(238, 178, 138), da_v=(150, 86, 54), ma=(255, 160, 150),
                  ao=(84, 172, 86), ao_t=(52, 122, 58), ao_s=(150, 214, 136), ao_v=(24, 70, 30), nut=(236, 246, 230),
                  quan=(70, 78, 104), quan_t=(46, 52, 74), quan_v=(22, 24, 40),
                  giay=(236, 236, 242), giay_t=(176, 180, 196), giay_v=(80, 82, 100), de=(120, 124, 140),
                  mat=(40, 34, 52), mat2=(120, 92, 168)),
    'do':    dict(toc=(74, 62, 70), toc_t=(46, 38, 48), toc_s=(128, 112, 124), toc_v=(20, 14, 22),
                  da=(255, 218, 184), da_t=(238, 178, 138), da_v=(150, 86, 54), ma=(255, 160, 150),
                  ao=(226, 70, 62), ao_t=(172, 40, 44), ao_s=(250, 130, 110), ao_v=(96, 16, 24), nut=(255, 226, 120),
                  quan=(58, 62, 78), quan_t=(38, 40, 54), quan_v=(16, 16, 26),
                  giay=(240, 200, 70), giay_t=(196, 150, 40), giay_v=(104, 72, 14), de=(250, 240, 210),
                  mat=(40, 30, 30), mat2=(150, 84, 60)),
    'hong':  dict(toc=(250, 150, 178), toc_t=(220, 104, 140), toc_s=(255, 206, 222), toc_v=(130, 50, 78),
                  da=(255, 218, 184), da_t=(238, 178, 138), da_v=(150, 86, 54), ma=(255, 150, 150),
                  ao=(255, 250, 250), ao_t=(214, 206, 222), ao_s=(255, 255, 255), ao_v=(120, 104, 130), nut=(250, 120, 160),
                  quan=(250, 150, 178), quan_t=(214, 108, 140), quan_v=(120, 50, 78),
                  giay=(250, 120, 160), giay_t=(200, 80, 120), giay_v=(110, 30, 60), de=(255, 236, 242),
                  mat=(52, 30, 40), mat2=(186, 96, 120)),
}


def cr(pts, n=10, kin=True):
    """Catmull-Rom qua cac diem (duong cong tron, kin)."""
    out = []
    m = len(pts)
    rng = range(m) if kin else range(m - 1)
    for i in rng:
        p0 = pts[(i - 1) % m] if kin or i > 0 else pts[0]
        p1 = pts[i]
        p2 = pts[(i + 1) % m]
        p3 = pts[(i + 2) % m] if kin or i + 2 < m else pts[-1]
        for k in range(n):
            t = k / n
            t2, t3 = t * t, t * t * t
            x = 0.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * t + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * t2 + (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * t3)
            y = 0.5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * t + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * t2 + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * t3)
            out.append((x, y))
    if not kin:
        out.append(pts[-1])
    return out


class Lop:
    """1 lop ve (sieu lay mau) + mau vien rieng."""
    def __init__(self, vien, day=1.6):
        self.im = Image.new('RGBA', (W * SS, H * SS), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.im)
        self.vien = vien
        self.day = day

    @staticmethod
    def P(x, y):
        return ((OX + x) * SS, (OY + y) * SS)

    def poly(self, pts, mau):
        self.d.polygon([self.P(*p) for p in pts], fill=mau)

    def tron(self, cx, cy, rx, ry, mau):
        self.d.ellipse([self.P(cx - rx, cy - ry), self.P(cx + rx, cy + ry)], fill=mau)

    def ong(self, a, b, r1, r2, mau):
        ax, ay = a
        bx, by = b
        L = math.hypot(bx - ax, by - ay) or 1e-6
        nx, ny = -(by - ay) / L, (bx - ax) / L
        self.poly([(ax + nx * r1, ay + ny * r1), (bx + nx * r2, by + ny * r2), (bx - nx * r2, by - ny * r2), (ax - nx * r1, ay - ny * r1)], mau)
        self.tron(ax, ay, r1, r1, mau)
        self.tron(bx, by, r2, r2, mau)

    def net(self, pts, mau, rong):
        self.d.line([self.P(*p) for p in pts], fill=mau, width=max(1, int(rong * SS)), joint='curve')


def ghep(lops):
    """vien tung lop (gian alpha) roi chong theo thu tu -> anh HD (thu nho trung binh)."""
    out = Image.new('RGBA', (W * SS, H * SS), (0, 0, 0, 0))
    for lp in lops:
        if lp is None:
            continue
        if lp.day > 0:
            a = lp.im.split()[3]
            g = a.filter(ImageFilter.GaussianBlur(lp.day * SS / 1.3)).point(lambda v: 255 if v > 25 else 0)
            v = Image.new('RGBA', out.size, lp.vien + (255,))
            v.putalpha(g)
            out.alpha_composite(v)
        out.alpha_composite(lp.im)
    return out.reduce(SS)


def mo(im, he=0.72, xanh=(30, 30, 60)):
    """lam toi (phia xa)"""
    r, g, b, a = im.split()
    r = r.point(lambda v: int(v * he + xanh[0] * (1 - he) * 0.5))
    g = g.point(lambda v: int(v * he + xanh[1] * (1 - he) * 0.5))
    b = b.point(lambda v: int(v * he + xanh[2] * (1 - he) * 0.5))
    return Image.merge('RGBA', (r, g, b, a))


def dau(m, toc_kieu, hx, hy):
    """dau + toc nhin ngang. (hx, hy) = tam so."""
    R = 35.0
    # --- mat da
    ld = Lop(m['da_v'], 1.5)
    ld.tron(hx, hy, R - 1, R - 2, m['da'])
    mat_ngoai = [(hx + 28, hy - 20), (hx + 34, hy - 8), (hx + 36, hy + 4), (hx + 38.5, hy + 11), (hx + 36.4, hy + 14.6),
                 (hx + 35.6, hy + 19.5), (hx + 33.6, hy + 25.5), (hx + 28, hy + 30.5), (hx + 18, hy + 33.4), (hx + 6, hy + 33),
                 (hx - 6, hy + 28), (hx - 10, hy + 10), (hx + 6, hy - 18)]
    ld.poly(cr(mat_ngoai, 8), m['da'])
    # bong da duoi cam / sau ma (nhe)
    ld.poly(cr([(hx - 8, hy + 18), (hx + 6, hy + 30), (hx + 18, hy + 32.6), (hx + 8, hy + 33.4), (hx - 4, hy + 29)], 6), m['da_t'])
    # ma hong
    mk = Image.new('L', ld.im.size, 0)
    ImageDraw.Draw(mk).ellipse([Lop.P(hx + 13, hy + 13.5), Lop.P(hx + 29, hy + 21.5)], fill=170)
    mk = ImageChops.multiply(mk.filter(ImageFilter.GaussianBlur(SS * 1.5)), ld.im.split()[3])
    ld.im.paste(Image.new('RGBA', ld.im.size, m['ma'] + (255,)), (0, 0), mk)
    # tai
    lt = Lop(m['da_v'], 1.3)
    lt.tron(hx - 1, hy + 9, 6.5, 8.5, m['da'])
    lt.poly(cr([(hx - 3.6, hy + 4), (hx + 1.6, hy + 7), (hx + 1.0, hy + 12.5), (hx - 3, hy + 14)], 6), m['da_t'])
    # mat (1 con mat to kieu game, nhin ve truoc)
    lm = Lop(m['da_v'], 0.0)
    ex, ey = hx + 25.5, hy + 6.5
    lm.poly(cr([(ex - 4.2, ey - 7.5), (ex + 3.6, ey - 7.9), (ex + 4.8, ey + 1), (ex + 3.4, ey + 7.6), (ex - 2.4, ey + 8.2), (ex - 5.0, ey + 1)], 8), m['mat'])
    lm.poly(cr([(ex - 3.4, ey + 1.2), (ex + 3.8, ey + 1.4), (ex + 3.0, ey + 6.9), (ex - 2.2, ey + 7.3)], 6), m['mat2'])
    lm.tron(ex - 1.4, ey - 3.6, 1.9, 2.3, (255, 255, 255))
    lm.tron(ex + 2.2, ey + 4.6, 0.9, 0.9, (235, 240, 255))
    # mi tren day + duoi mi hat ra sau
    lm.net(cr([(ex - 7.6, ey - 9.6), (ex - 2, ey - 10.6), (ex + 4.6, ey - 9.2), (ex + 6.2, ey - 7.0)], 6, kin=False), (30, 22, 20), 2.2)
    lm.net([(ex - 6.4, ey - 9.8), (ex - 9.6, ey - 11.8)], (30, 22, 20), 1.6)
    # long may
    lm.net(cr([(ex - 6.5, ey - 15.5), (ex - 1, ey - 16.6), (ex + 5.2, ey - 15.0)], 6, kin=False), m['toc_v'], 1.6)
    # mieng
    lm.net([(hx + 33.8, hy + 23.2), (hx + 31.0, hy + 24.0)], (150, 70, 60), 1.1)
    # --- toc
    lh = Lop(m['toc_v'], 1.6)
    if toc_kieu == 'test1':
        khoi = [(hx + 30, hy - 15), (hx + 43, hy - 3.5), (hx + 33, hy - 7.5), (hx + 36, hy + 1.5), (hx + 25.5, hy - 9.5),
                (hx + 19, hy - 7), (hx + 15.5, hy + 4), (hx + 12.5, hy + 18.5), (hx + 8.5, hy + 5), (hx + 3, hy - 1),
                (hx - 7, hy - 0.5), (hx - 10, hy + 12), (hx - 16.5, hy + 28.5), (hx - 21, hy + 17), (hx - 30.5, hy + 25),
                (hx - 34, hy + 10), (hx - 40, hy - 4), (hx - 36.5, hy - 24), (hx - 22, hy - 37.5), (hx - 6, hy - 41.5),
                (hx - 1, hy - 49), (hx + 5, hy - 40.5), (hx + 20, hy - 36), (hx + 33, hy - 26)]
        lh.poly(cr(khoi, 10), m['toc'])
        # bong toc phia sau gay
        lh.poly(cr([(hx - 7, hy - 0.5), (hx - 10, hy + 12), (hx - 16.5, hy + 28.5), (hx - 21, hy + 17), (hx - 30.5, hy + 25),
                    (hx - 34, hy + 10), (hx - 38.5, hy - 2), (hx - 26, hy + 4), (hx - 16, hy - 4)], 8), m['toc_t'])
        # mang sang tren dinh
        lh.poly(cr([(hx - 26, hy - 26), (hx - 14, hy - 34.5), (hx + 4, hy - 35.6), (hx + 20, hy - 30), (hx + 8, hy - 28.5),
                    (hx - 6, hy - 27.5), (hx - 18, hy - 22)], 8), m['toc_s'])
        lh.poly(cr([(hx + 22, hy - 25), (hx + 29, hy - 20), (hx + 27, hy - 15), (hx + 20, hy - 19)], 6), m['toc_s'])
        # soi toc (net mo)
        for a0, a1 in (((hx - 30, hy - 8), (hx - 18, hy - 22)), ((hx - 20, hy + 2), (hx - 8, hy - 16)), ((hx + 6, hy - 14), (hx + 18, hy - 22))):
            lh.net([a0, a1], m['toc_t'], 1.4)
    elif toc_kieu == 'tim':
        nen = [(hx + 31, hy - 15), (hx + 37, hy - 6), (hx + 27, hy - 9), (hx + 16, hy - 6), (hx + 8, hy - 2), (hx - 5, hy + 0),
               (hx - 10, hy + 12), (hx - 20, hy + 22), (hx - 34, hy + 12), (hx - 40, hy - 6), (hx - 35, hy - 25), (hx - 20, hy - 37),
               (hx + 2, hy - 40.5), (hx + 22, hy - 34)]
        lh.poly(cr(nen, 10), m['toc_t'])
        gai = [(-37, -6, -52, 2), (-35, -20, -51, -22), (-27, -31, -40, -45), (-14, -38, -19, -57), (0, -40, 2, -61), (13, -37, 22, -56), (25, -30, 40, -42)]
        for (bx, by, tx, ty) in gai:
            ang = math.atan2(ty - by, tx - bx)
            nx, ny = -math.sin(ang), math.cos(ang)
            lh.poly([(hx + bx + nx * 8.5, hy + by + ny * 8.5), (hx + tx, hy + ty), (hx + bx - nx * 8.5, hy + by - ny * 8.5)], m['toc'])
        lh.poly(cr([(hx - 36, hy - 10), (hx - 30, hy - 27), (hx - 14, hy - 37), (hx + 6, hy - 39), (hx + 24, hy - 31), (hx + 30, hy - 17),
                    (hx + 16, hy - 20), (hx - 6, hy - 22), (hx - 24, hy - 12)], 8), m['toc'])
        lh.poly(cr([(hx - 24, hy - 28), (hx - 6, hy - 35.5), (hx + 14, hy - 32.5), (hx + 2, hy - 29), (hx - 14, hy - 25)], 6), m['toc_s'])
    else:   # hong: toc buoc duoi ngua
        khoi = [(hx + 30, hy - 15), (hx + 41, hy - 2), (hx + 31, hy - 6), (hx + 22, hy - 9), (hx + 14, hy + 2), (hx + 12, hy + 16),
                (hx + 6, hy + 2), (hx - 6, hy - 1), (hx - 12, hy + 14), (hx - 24, hy + 22), (hx - 36, hy + 8), (hx - 40, hy - 10),
                (hx - 32, hy - 30), (hx - 12, hy - 41), (hx + 10, hy - 40), (hx + 26, hy - 31)]
        lh.poly(cr(khoi, 10), m['toc'])
        duoi = [(hx - 30, hy - 26), (hx - 50, hy - 22), (hx - 62, hy - 4), (hx - 58, hy + 22), (hx - 50, hy + 8), (hx - 44, hy - 8), (hx - 34, hy - 14)]
        lh.poly(cr(duoi, 10), m['toc_t'])
        lh.tron(hx - 33, hy - 22, 6, 6, m['nut'])
        lh.poly(cr([(hx - 24, hy - 28), (hx - 6, hy - 36), (hx + 14, hy - 34), (hx + 2, hy - 30), (hx - 14, hy - 26)], 8), m['toc_s'])
    return ld, lt, lm, lh


def ve(m_ten='test1', tu_the='cuoi', pha=0.0, toc=None):
    """tra ve dict lop anh HD (W x H, hong tai OX, OY): 'tay_xa','chan_xa','than','chan','dau','tay' + diem neo canh.
    tu_the: 'cuoi' (ngoi cuoi thu), 'dung', 'di' (pha 0..1 chu ky buoc)."""
    m = MAU[m_ten]
    toc = toc or {'do': 'test1'}.get(m_ten, m_ten)
    s2 = math.sin(pha * 2 * math.pi)
    nhun = 0.0
    if tu_the == 'di':
        nhun = -abs(math.sin(pha * 2 * math.pi)) * 2.2 + 1.0
    elif tu_the == 'cuoi':
        nhun = 0.0
    oy = nhun
    lean = 0.10 if tu_the == 'cuoi' else 0.04       # nghieng ve truoc (rad)

    def N(x, y):      # xoay than quanh hong theo do nghieng
        return (x * math.cos(lean) - y * math.sin(lean), x * math.sin(lean) + y * math.cos(lean) + oy)

    lops = {}
    # ---------- CHAN ----------
    if tu_the == 'cuoi':
        hip, goi, ca = (2, 1), (17.5, 4.5), (15.5, 19.5)
        chan = [(hip, goi, ca)]
        xa = None
    else:
        def chan_xy(g):    # g: goc dui (rad, + = ra truoc)
            hip = (1.5, 1.5 + oy)
            dui = 11.5
            gx = hip[0] + math.sin(g) * dui
            gy = hip[1] + math.cos(g) * dui
            gap = max(0.0, -g) * 1.1 + 0.05     # chan sau gap goi
            ox_ = gx + math.sin(g - gap) * 10.5
            oy_ = gy + math.cos(g - gap) * 10.5
            return hip, (gx, gy), (ox_, oy_)
        if tu_the == 'di':
            chan = [chan_xy(0.46 * s2)]
            xa = chan_xy(-0.46 * s2)
        else:
            chan = [chan_xy(0.06)]
            xa = chan_xy(-0.05)

    def ve_chan(lp, hip, goi, ca, mq, mqt, mg, mgt, mde):
        lp.ong(hip, goi, 7.2, 6.0, mq)
        lp.ong(goi, (ca[0], ca[1] - 1), 5.8, 5.2, mq)
        # nep quan (bong phia duoi)
        lp.ong((hip[0] - 1, hip[1] + 3.5), (goi[0] - 0.5, goi[1] + 2.5), 2.6, 2.2, mqt)
        # giay
        hx_, hy_ = ca
        giay = [(hx_ - 6.0, hy_ - 4.0), (hx_ + 3, hy_ - 5.2), (hx_ + 9.6, hy_ - 1.6), (hx_ + 10.4, hy_ + 2.6), (hx_ + 2, hy_ + 3.6), (hx_ - 6.4, hy_ + 3.0)]
        lp.poly(cr(giay, 6), mg)
        lp.poly([(hx_ - 6.6, hy_ + 1.2), (hx_ + 10.6, hy_ + 1.0), (hx_ + 10.2, hy_ + 3.4), (hx_ - 6.6, hy_ + 3.6)], mde)
        lp.poly(cr([(hx_ - 5.6, hy_ - 3.0), (hx_ - 1.0, hy_ - 4.4), (hx_ - 2.0, hy_ + 0.4), (hx_ - 6.0, hy_ + 0.6)], 5), mgt)

    if xa is not None:
        lx = Lop(m['quan_v'], 1.5)
        ve_chan(lx, *xa, m['quan_t'], m['quan_t'], m['giay_t'], m['giay_t'], m['de'])
        lops['chan_xa'] = lx
    lc = Lop(m['quan_v'], 1.5)
    for (hip, goi, ca) in chan:
        ve_chan(lc, hip, goi, ca, m['quan'], m['quan_t'], m['giay'], m['giay_t'], m['de'])
    lops['chan'] = lc
    # ---------- THAN ----------
    lb = Lop(m['ao_v'], 1.6)
    than = [N(-12.0, -29.5), N(-14.0, -16), N(-12.5, -2), N(-10.5, 4.5), N(11.0, 4.0), N(13.6, -7), N(13.4, -20), N(9.0, -30.5), N(-1.5, -32.5)]
    lb.poly(cr(than, 8), m['ao'])
    lb.poly(cr([N(-12.0, -29.5), N(-14.0, -16), N(-12.5, -2), N(-10.5, 4.5), N(-7.5, 4.4), N(-9.6, -10), N(-9.0, -27)], 8), m['ao_t'])
    # bong dau do xuong vai
    lb.poly(cr([N(-10.5, -30.0), N(8.5, -31.0), N(11.0, -26.5), N(2.0, -24.5), N(-10.0, -25.5)], 6), m['ao_t'])
    lb.poly(cr([N(7.0, -27.0), N(11.6, -20), N(11.6, -10), N(8.0, -9.0), N(6.0, -18)], 6), m['ao_s'])
    # nep ao truoc + 2 nut
    lb.net([N(9.2, -26), N(10.6, -12), N(10.2, 2.5)], m['ao_t'], 1.2)
    lb.tron(*N(11.4, -19), 1.4, 1.4, m['nut'])
    lb.tron(*N(11.6, -10), 1.4, 1.4, m['nut'])
    # co ao
    lb.poly(cr([N(-6.0, -32.5), N(5.0, -33.5), N(9.5, -30.0), N(1.0, -28.5), N(-7.0, -29.0)], 6), m['ao_t'])
    # that lung
    lb.poly([N(-12.2, -1.2), N(12.4, -1.8), N(12.0, 2.6), N(-11.6, 3.0)], m['quan_v'])
    lops['than'] = lb
    # ---------- TAY ----------
    vai = N(0.5, -26.0)
    if tu_the == 'cuoi':
        khuyu, co = N(10.0, -13.0), N(21.5, -15.5)
        khuyu_x, co_x = N(13.5, -16.0), N(24.5, -18.5)
    elif tu_the == 'di':
        g = -0.55 * s2
        khuyu = (vai[0] + math.sin(g) * 11.5, vai[1] + math.cos(g) * 11.5)
        co = (khuyu[0] + math.sin(g + 0.35) * 9.0, khuyu[1] + math.cos(g + 0.35) * 9.0)
        g2 = 0.55 * s2
        khuyu_x = (vai[0] + 1.5 + math.sin(g2) * 11.5, vai[1] + math.cos(g2) * 11.5)
        co_x = (khuyu_x[0] + math.sin(g2 + 0.35) * 9.0, khuyu_x[1] + math.cos(g2 + 0.35) * 9.0)
    else:
        khuyu, co = N(1.5, -14.5), N(4.0, -5.5)
        khuyu_x, co_x = N(3.5, -14.5), N(6.0, -6.0)
    la = Lop(m['da_v'], 1.4)
    la.ong(khuyu, co, 4.0, 3.6, m['da'])
    la.tron(co[0] + 0.8, co[1] + 0.2, 4.6, 4.4, m['da'])
    la2 = Lop(m['ao_v'], 1.5)
    la2.ong(vai, ((vai[0] + khuyu[0] * 1.6) / 2.6, (vai[1] + khuyu[1] * 1.6) / 2.6), 6.4, 5.6, m['ao'])
    la2.ong((vai[0] - 1.6, vai[1] + 2), ((vai[0] + khuyu[0] * 1.6) / 2.6 - 1.2, (vai[1] + khuyu[1] * 1.6) / 2.6 + 1.0), 3.0, 2.6, m['ao_t'])
    lops['tay'] = (la, la2)
    lx = Lop(m['da_v'], 1.4)
    vai_x = N(4.0, -27.0)
    lx.ong(vai_x, khuyu_x, 5.4, 4.2, m['ao_t'])
    lx.ong(khuyu_x, co_x, 3.8, 3.4, m['da_t'])
    lx.tron(co_x[0] + 0.8, co_x[1] + 0.2, 4.3, 4.1, m['da_t'])
    lops['tay_xa'] = lx
    # ---------- DAU ----------
    hx, hy = N(7.0, -64.0)
    lops['dau'] = dau(m, toc, hx, hy)
    # diem neo canh (giua 2 ba vai phia sau) cho canh gan / canh xa
    neo_gan = N(-9.0, -21.0)
    neo_xa = N(-4.0, -24.0)
    return lops, neo_gan, neo_xa


def anh_nguoi(m_ten='test1', tu_the='cuoi', pha=0.0, toc=None):
    """ghep cac lop nguoi -> (anh_sau (tay xa + chan xa), anh_truoc (than, chan, dau, tay)), neo canh."""
    lops, ng, nx = ve(m_ten, tu_the, pha, toc)
    ld, lt, lm, lh = lops['dau']
    la, la2 = lops['tay']
    sau = ghep([lops.get('chan_xa'), lops['tay_xa']])
    truoc = ghep([lops['than'], lops['chan'], ld, lt, lm, lh, la2, la])
    return sau, truoc, ng, nx


if __name__ == '__main__':
    import sys
    o = Image.new('RGBA', (W * 6, H * 2), (150, 166, 170, 255))
    import time; t0 = time.time()
    x = 0
    for (mt, tt, ph) in (('test1', 'cuoi', 0), ('test1', 'dung', 0), ('test1', 'di', 0.25), ('test1', 'di', 0.75), ('tim', 'cuoi', 0), ('hong', 'cuoi', 0)):
        s, t, ng, nx = anh_nguoi(mt, tt, ph)
        im = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        im.alpha_composite(mo(s))
        im.alpha_composite(t)
        o.alpha_composite(im, (x, 0))
        o.alpha_composite(im.resize((W, H)), (x, H))
        x += W
    o = o.crop((0, 0, W * 6, H))
    o.resize((o.width * 2, o.height * 2), Image.NEAREST).save('/tmp/t118/ngang/xem/nv_thu.png')
    print('ok', round(time.time() - t0, 1))
