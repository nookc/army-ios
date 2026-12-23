"""t3.py: hinh rieng cua Tố 3 Cây (ban 68): bieu tuong sanh, vien ban da den, hoa van giua ban, chu ruy bang, cuon la bai luc "nan", mui ten nhac keo. Dung lai do nghe cua Poker."""
import sys; sys.path.insert(0, '/tmp/t277/pk/nhap/ve'); import chung; chung.RA = '/tmp/t277/anh/t3/'
from chung import *; from ni import veChat; import ban as B; from vat import chuVang; from bai import vang
B.xuat = chung.xuat
def la3(c, x, y, w, h, r, goc, ve):
    c.save(); c.translate(x, y); c.rotate(math.radians(goc)); bo(c, -w / 2, -h / 2, w, h, r); ve(c); c.restore()
def bt():
    """o xanh la vien trang, 3 la bai xoe quat"""
    T1, T2 = 0x35C26B, 0x0F8A4A; w = 40
    def lop(f):
        s, c = moi(w, w); f(c); return mang(s)
    def nen(c):
        bo(c, .5, .5, 39, 39, 9.6); c.set_source_rgb(1, 1, 1); c.fill(); bo(c, 2.1, 2.1, 35.8, 35.8, 8.1); c.set_source(doc(2, 38, (0, T1, 1), (1, T2, 1))); c.fill()
    m = lop(nen); xanh = doc(4, 36, (0, 0x2FB765, 1), (1, 0x0F8A4A, 1)); G = [(12.4, 21.6, -21), (27.6, 21.6, 21), (20, 19.4, 0)]
    for i, (x, y, g) in enumerate(G):
        L, H = 13.6, 19.6
        def khe(c): la3(c, x, y, L + 2.6, H + 2.6, 3.4, g, lambda q: (q.set_source(doc(-H / 2, H / 2, (0, 0x2FB765, 1), (1, 0x15904F, 1))), q.fill()))     # khe xanh tach la nay voi la duoi
        def la(c): la3(c, x, y, L, H, 2.5, g, lambda q: (q.set_source_rgb(1, 1, 1), q.fill()))
        def chat(c): c.translate(x, y); c.rotate(math.radians(g)); veChat(c, (1, 3, 2)[i], (-3.0, 3.0, 0)[i], (-3.6, -3.6, 0)[i], (6.0, 6.0, 9.4)[i]); c.set_source_rgb(*rgb(0x16934F)); c.fill()
        for f in (khe, la, chat): m = chong(m, lop(f))
    # khong tran ra ngoai vien trang
    v, c = moi(w, w); bo(c, 2.1, 2.1, 35.8, 35.8, 8.1); c.fill(); trong = mang(v)[..., 3:4]; m = m * trong + lop(nen) * (1 - trong); xuat('bt_bacay', m, .35)
def el(c, x, y, rx, ry): c.save(); c.translate(x, y); c.scale(rx, ry); c.new_sub_path(); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore()
V = (1, .86, .55)
def vong(w, h):
    """khung elip quanh hu: 2 vong + cham + 4 chat o 2 dau"""
    s, c = moi(w, h); x, y = w / 2, h / 2; rx, ry = w / 2 - 2, h / 2 - 2
    for d, k, a in ((0, 1.0, .34), (3.6, .55, .24)): el(c, x, y, rx - d, ry - d); c.set_line_width(k); c.set_source_rgba(*V, a); c.stroke()
    for i in range(48): a = math.radians(i * 7.5); c.arc(x + (rx - 1.8) * math.cos(a), y + (ry - 1.8) * math.sin(a), .5, 0, 7); c.set_source_rgba(*V, .34); c.fill()
    for i, (X, Y) in enumerate(((-.70, -.23), (-.70, .23), (.70, -.23), (.70, .23))): veChat(c, i, x + rx * X, y + ry * Y, 13); c.set_source_rgba(*V, .20); c.fill()
    return s
def chuBan():
    """chu TỐ 3 CÂY chim tren ni, dat trong vong elip khi khong co cho cho hoa van"""
    return to(chuA(72, 15, 'TỐ 3 CÂY', 36, 8.4, 'Paytone', 10.4, 'mm', 1, 0, 1.5) * .40, 0xFFE0A0)
def hoa():
    """hoa van chim 84 x 60: 3 la bai xoe, chu TỐ 3 CÂY"""
    w, h = 84, 60; s, c = moi(w, h); x, y = w / 2, 22
    for i, (X, g) in enumerate(((-15.5, -17), (15.5, 17), (0, 0))):
        la3(c, x + X, y + (1.8 if g else 0), 20, 28, 3, g, lambda q: (q.set_operator(cairo.OPERATOR_CLEAR), q.fill_preserve(), q.set_operator(cairo.OPERATOR_OVER), q.set_source_rgba(*V, .12), q.fill_preserve(), q.set_line_width(.9), q.set_source_rgba(*V, .34), q.stroke()))
        c.save(); c.translate(x + X, y + (1.8 if g else 0)); c.rotate(math.radians(g)); veChat(c, (1, 3, 2)[i], (-2.4, 2.4, 0)[i], (-3, -3, 0)[i], (8.4, 8.4, 11.5)[i]); c.restore(); c.set_source_rgba(*V, .34); c.fill()
    return chong(mang(s), to(chuA(w, h, 'TỐ 3 CÂY', x, 50, 'Paytone', 13.2, 'mm', 1, 0, 1.2) * .36, 0xFFE0A0))
def cuon1(d, h=19):
    """la up dang cuon tu mep duoi len (nan bai): 1 ong ngang 3 khuc 5 + 8 + 5, cao h, ong day d can giua hang 9.5 ; bong do phia duoi"""
    w = 18; ss = SS; Y = (np.arange(h * ss) + .5) / ss; X = (np.arange(w * ss) + .5) / ss; y0 = 9.0 - d / 2
    u = np.clip((Y - y0) / d, 0, 1) * 2 - 1; nz = np.sqrt(np.clip(1 - u * u, 0, 1)); L = np.clip(.80 * nz - .52 * u, 0, 1); sp = np.clip(.93 * nz - .36 * u, 0, 1) ** 22
    k = (.46 + .60 * L)[:, None]; mau_ = np.clip(rgb(0xF4F1FA)[None] * k + sp[:, None] * .35, 0, 1)
    x0, x1 = 1.0, w - 1.0; ax = np.clip((X - x0) * ss, 0, 1) * np.clip((x1 - X) * ss, 0, 1); ay = np.clip((Y - y0) * ss, 0, 1) * np.clip((y0 + d - Y) * ss, 0, 1)
    e = 1.5; mep = np.minimum(X - x0, x1 - X); cao = np.where(mep < e, np.sqrt(np.clip(1 - (1 - np.clip(mep / e, 0, 1)) ** 2, 0, 1)), 1)[None, :]; ph = np.clip((cao - np.abs(u)[:, None]) * d / 2 * ss + .5, 0, 1); a = ph * ay[:, None] * ax[None, :]
    ong = np.zeros((h * ss, w * ss, 4)); ong[..., :3] = mau_[:, None, :] * a[..., None]; ong[..., 3] = a
    for q, al in ((.30, .30), (.62, .16)):                       # 2 lop giay cuon: duong toi manh doc theo ong
        y = y0 + d * q; t = np.exp(-((Y - y) / .16) ** 2)[:, None] * al * a; ong[..., :3] *= (1 - t)[..., None]
    ngang = np.clip((X - 1.6) * 1.2, 0, 1)[None] * np.clip((w - 1.6 - X) * 1.2, 0, 1)[None]; b = np.zeros_like(ong); bd = np.clip(1 - (Y - (y0 + d - 1.2)) / (3.2 + d * .32), 0, 1) * (Y > y0 + d - 1.2); b[..., 3] = (bd ** 1.6 * .58)[:, None] * ngang
    b2 = np.clip((Y - (y0 - 2.4)) / 2.4, 0, 1) * (Y <= y0 + 1); b[..., 3] = np.maximum(b[..., 3], (b2 ** 1.5 * .36)[:, None] * ngang); return chong(b, ong)
def cuon(): xuat('t3_cuon', np.concatenate([cuon1(d) for d in (5.4, 6.8, 8.2, 9.6)], 0), .2)
def hao():
    """hao quang vang quanh la bai cua minh (co 3: 54 x 72, le 9) luc nan ra bai dep: 6 muc sang dan, xep ngang"""
    w, h, L = 54, 72, 9; W, H = w + 2 * L, h + 2 * L; ve = lambda q: (bo(q, L, L, w, h, 5.7), q.fill())
    m = chong(bong(ve, W, H, 3.6, 0, 1.0, 0xFF9A10), bong(ve, W, H, 1.6, 0, 1.0, 0xFFD24A)); s, c = moi(W, H); bo(c, L - .9, L - .9, w + 1.8, h + 1.8, 6.5); c.set_line_width(1.6); c.set_source(doc(L, h + L, (0, 0xFFFDE8, 1), (.5, 0xFFDC5A, 1), (1, 0xFFB01E, 1))); c.stroke(); m = chong(m, mang(s)); s, c = moi(W, H); bo(c, L, L, w, h, 5.7); c.fill(); m = m * (1 - mang(s)[..., 3:4])
    return ghep([m * k for k in (.14, .30, .48, .66, .84, 1.0)])
def keo():
    """mui ten nhac "keo len de nan": 16 x 18"""
    w, h = 16, 18; ve = lambda q: (q.move_to(8, 2.2), q.line_to(14, 8.6), q.line_to(10.3, 8.6), q.line_to(10.3, 15), q.line_to(5.7, 15), q.line_to(5.7, 8.6), q.line_to(2, 8.6), q.close_path())
    m = bong(lambda q: (ve(q), q.set_line_width(1.8), q.set_line_join(cairo.LINE_JOIN_ROUND), q.stroke_preserve(), q.fill()), w, h, .6, .6, .75); s, c = moi(w, h); ve(c); c.set_line_join(cairo.LINE_JOIN_ROUND); c.set_line_width(1.6); c.set_source_rgb(*rgb(0x5A2A02)); c.stroke_preserve(); c.set_source(doc(2, 15, (0, 0xFFF6C0, 1), (.5, 0xFFD040, 1), (1, 0xF59A18, 1))); c.fill(); xuat('t3_keo', chong(m, mang(s)), .3)
TEN = ['Sáp', 'Liêng', 'Ảnh'] + ['%d điểm' % i for i in range(9, -1, -1)] + ['Thắng']
if __name__ == '__main__':
    bt(); xuat('t3_vong', vong(196, 88), 0); xuat('t3_vong2', vong(150, 72), 0); xuat('t3_hoa', hoa(), 0); xuat('t3_chu', chuBan(), 0); cuon(); keo(); xuat('t3_sang', hao(), 0); xuat('t3_ten', np.concatenate([chuVang(140, 21, t, 15.5) for t in TEN], 0), .5)
    k = dict(da=0x2C2A38, vang=0xF0C050, chi=0xE8C98A); Q = B.R + B.M; D = B.SAU + B.M
    xuat('t3_b_goc', np.concatenate([B.ban(-B.M, -B.M, Q, Q, **k), B.ban(-B.M, B.H0 - B.R, Q, Q, **k)], 0)); xuat('t3_b_tren', np.concatenate([B.ban(112, -B.M, 8, D, lap=1, **k), B.ban(112, B.H0 - B.SAU, 8, D, lap=1, **k)], 0)); xuat('t3_b_ben', B.ban(-B.M, 112, D, 8, lap=0, **k)); print('t3 xong')
