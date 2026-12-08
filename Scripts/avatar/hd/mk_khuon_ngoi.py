# Sinh KHUON than nguoi ngoi nhin ngang (ve bang code - nv.py) cho app: moi diem = vung (0 ao, 1 quan, 2 da, 3 giay) + do sang (0..14) + alpha (0..9)
# -> 2 chuoi Java (KHUON_M, KHUON_A) + kich thuoc + diem hong. Kem ham to mau giong het ben Java de xem truoc.
import sys, math
sys.path.insert(0, '/tmp/t118/ngang')
import nv
nv.SS = 9                                    # 9 / 7 * 0.857... = 3 diem anh / don vi game (may HD: he so 3)
from PIL import Image
def ma(v, sh): return (v * 50 + 25, sh, 0)
nv.MAU['ma'] = dict(toc=ma(0,160), toc_t=ma(0,160), toc_s=ma(0,160), toc_v=ma(0,60),
    da=ma(2,160), da_t=ma(2,128), da_v=ma(2,62), ma=ma(2,160),
    ao=ma(0,160), ao_t=ma(0,118), ao_s=ma(0,212), ao_v=ma(0,56), nut=ma(0,236),
    quan=ma(1,160), quan_t=ma(1,118), quan_v=ma(1,52),
    giay=ma(3,160), giay_t=ma(3,118), giay_v=ma(3,52), de=ma(3,236), mat=ma(2,60), mat2=ma(2,60))
CHIA = 11                                    # 9 / 14 * 2 (don vi nv = 1/2 ... ) -> than + chan cao ~14 don vi game nhu nhan vat goc, 3 diem anh / don vi
def ve_ss():
    lops, ng, nx = nv.ve('ma', 'cuoi', 0, 'test1')
    la, la2 = lops['tay']
    ds = [lops['tay_xa'], lops['than'], lops['chan'], la2, la]
    from PIL import ImageFilter
    out = Image.new('RGBA', (nv.W * nv.SS, nv.H * nv.SS), (0, 0, 0, 0))
    for lp in ds:
        a = lp.im.split()[3]
        g = a.filter(ImageFilter.GaussianBlur(lp.day * 1.6 * nv.SS / 1.3)).point(lambda v: 255 if v > 25 else 0)
        v = Image.new('RGBA', out.size, lp.vien + (255,)); v.putalpha(g)
        out.paste(v, (0, 0), g)                      # dan cung (khong pha mau ma vung)
        a2 = a.point(lambda v: 255 if v > 127 else 0)
        out.paste(lp.im, (0, 0), a2)
    return out
def khuon():
    im = ve_ss(); px = im.load(); Wd, Hd = im.size
    w, h = Wd // CHIA, Hd // CHIA
    V = [[-1] * w for _ in range(h)]; S = [[0] * w for _ in range(h)]; A = [[0] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            dem = [0] * 4; tong = 0; n = 0
            for yy in range(CHIA):
                for xx in range(CHIA):
                    r, g, b, a = px[x * CHIA + xx, y * CHIA + yy]
                    if a > 127:
                        dem[min(3, max(0, (r - 25 + 25) // 50))] += 1; tong += g; n += 1
            if n:
                V[y][x] = dem.index(max(dem)); S[y][x] = min(14, int(round(tong / n / 255 * 14))); A[y][x] = min(9, int(round(n / (CHIA * CHIA) * 9)))
    xs = [x for y in range(h) for x in range(w) if A[y][x] > 0]; ys = [y for y in range(h) for x in range(w) if A[y][x] > 0]
    x0, x1, y0, y1 = min(xs), max(xs) + 1, min(ys), max(ys) + 1
    HX0, HY0 = nv.OX * nv.SS // CHIA, int(round(nv.OY * nv.SS / CHIA))
    x0 -= (x0 - HX0) % 3; y0 -= (y0 - HY0) % 3      # hong cach mep boi so cua 3 (toa do logic nguyen)
    while (x1 - x0) % 6: x1 += 1
    while (y1 - y0) % 6: y1 += 1
    M = ''; AA = ''
    for y in range(y0, y1):
        for x in range(x0, x1):
            if x >= w or y >= h or x < 0 or y < 0 or A[y][x] == 0: M += ' '; AA += '0'
            else: M += chr(40 + V[y][x] * 15 + S[y][x]); AA += str(A[y][x])
    hx = HX0 - x0; hy = HY0 - y0
    return M, AA, x1 - x0, y1 - y0, int(round(hx)), int(round(hy))
def sang(c, sh):       # giong NgoiNgang.sang ben Java
    t = sh * 255 // 14
    out = []
    for v in c:
        if t <= 160: out.append(v * (t + 24) // 184)
        else: out.append(v + (255 - v) * (t - 160) * 6 // (95 * 10))
    return tuple(out)
def to(M, AA, w, h, mau):
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0)); px = im.load()
    for i, ch in enumerate(M):
        if ch == ' ': continue
        k = ord(ch) - 40
        px[i % w, i // w] = sang(mau[k // 15], k % 15) + (int(AA[i]) * 255 // 9,)
    return im
if __name__ == '__main__':
    M, AA, w, h, hx, hy = khuon()
    print('kich thuoc', w, h, 'hong', hx, hy, 'ky tu la', sorted(set(M))[:3], sorted(set(M))[-1])
    assert '"' not in M
    open('/tmp/t119/khuon.txt', 'w').write(f'{w} {h} {hx} {hy}\n{M}\n{AA}\n')
    o = Image.new('RGBA', (w * 6 * 4 + 20, h * 6 + 8), (150, 166, 170, 255))
    for i, mau in enumerate([[(98,188,222),(212,206,176),(255,218,184),(74,156,184)], [(84,172,86),(70,78,104),(255,218,184),(236,236,242)],
                             [(30,30,36),(226,70,62),(196,140,104),(240,200,70)], [(255,250,250),(250,150,178),(255,218,184),(250,120,160)]]):
        o.alpha_composite(to(M, AA, w, h, mau).resize((w * 6, h * 6), Image.NEAREST), (4 + i * (w * 6 + 4), 4))
    o.save('/tmp/t119/khuon_xem.png'); print(o.size)
