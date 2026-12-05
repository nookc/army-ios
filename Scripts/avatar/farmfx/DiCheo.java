import javax.microedition.lcdui.Graphics;

/**
 * Ban 26 (quan tri: "Chinh phim di chuyen co the 1 luc bam len va sang trai hoac phai, xuong cung the. De mn co thoi quen di cheo
 * cho nhanh"): di cheo tren ban phim ao cua game (lop b, o che do mui ten).
 *
 * Game goc da tinh duoc buoc cheo khi 2 phim huong cung dang giu (hn.e() xet doc roi ngang), nhung ban phim ao chi nhan MOT phim
 * theo o dang cham. Lop nay chia them "vung cheo" tren cac o mui ten:
 *  - o mui ten ke CANH mot o mui ten vuong goc (vd Trai | Xuong): dai sat canh chung (24% o) = giu ca hai phim;
 *  - o mui ten ke GOC mot o mui ten vuong goc (vd Len va Trai): goc chung (36% x 36% o) = giu ca hai phim.
 * Cham / truot ngon vao vung cheo la di cheo; truot sau hon vao trong o la ve lai mot huong nhu cu. Vung cheo co dau tam giac nho.
 *
 * KbHook (co o moi ban: app va jar J2ME) goi vung() luc cham / truot ngon chinh va cho ngon thu hai (chi ban app gui duoc).
 */
public final class DiCheo {

    private DiCheo() {
    }

    public static boolean laHuong(int k) {
        return k == -1 || k == -2 || k == -3 || k == -4;
    }

    /** hai phim huong vuong goc nhau (mot doc, mot ngang) */
    static boolean vuong(int a, int b) {
        return (a == -1 || a == -2) != (b == -1 || b == -2);
    }

    private static boolean hop(b p) {
        return p != null && !p.a && p.u != null && p.f > 0 && p.g > 0 && p.l > 0;
    }

    /** phim cua o (cx, cy); ngoai luoi / khong phai mui ten -> 0 */
    private static int huongO(b p, int cx, int cy) {
        if (cx < 0 || cy < 0 || cx >= p.l) {
            return 0;
        }
        int i = cy * p.l + cx;
        if (i >= p.u.length) {
            return 0;
        }
        int k = p.u[i];
        return laHuong(k) ? k : 0;
    }

    /**
     * Diem (x, y) tren ban phim ao: tra ve o dang cham + ((o thu hai + 1) << 8); o thu hai chi co khi diem nam trong vung cheo.
     * Ngoai ban phim -> -1.
     */
    public static int vung(b p, int x, int y) {
        if (!hop(p) || x < p.b || y < p.c) {
            return -1;
        }
        int cx = (x - p.b) / p.f, cy = (y - p.c) / p.g;
        if (cx >= p.l) {
            return -1;
        }
        int v = cy * p.l + cx;
        if (v < 0 || v >= p.u.length) {
            return -1;
        }
        int k = p.u[v];
        if (!laHuong(k) || KeyTap.diCheo < 2) {
            return v;                   // ban 33: bo han vung cheo (KeyTap.diCheo = 0) - moi o chi 1 phim
        }
        int lx = x - p.b - cx * p.f, ly = y - p.c - cy * p.g;
        int ex = p.f * 24 / 100, ey = p.g * 24 / 100, gx = p.f * 36 / 100, gy = p.g * 36 / 100;
        // goc truoc
        for (int dy = -1; dy <= 1; dy += 2) {
            for (int dx = -1; dx <= 1; dx += 2) {
                int kn = huongO(p, cx + dx, cy + dy);
                if (kn != 0 && vuong(k, kn) && (dx < 0 ? lx < gx : lx >= p.f - gx) && (dy < 0 ? ly < gy : ly >= p.g - gy)) {
                    return v | (((cy + dy) * p.l + cx + dx + 1) << 8);
                }
            }
        }
        int kn = huongO(p, cx - 1, cy);
        if (kn != 0 && vuong(k, kn) && lx < ex) {
            return v | ((v - 1 + 1) << 8);
        }
        kn = huongO(p, cx + 1, cy);
        if (kn != 0 && vuong(k, kn) && lx >= p.f - ex) {
            return v | ((v + 1 + 1) << 8);
        }
        kn = huongO(p, cx, cy - 1);
        if (kn != 0 && vuong(k, kn) && ly < ey) {
            return v | ((v - p.l + 1) << 8);
        }
        kn = huongO(p, cx, cy + 1);
        if (kn != 0 && vuong(k, kn) && ly >= p.g - ey) {
            return v | ((v + p.l + 1) << 8);
        }
        return v;
    }

    /** phim chinh cua mot ket qua vung() (0 = o ABC / khong co) */
    public static int phim1(b p, int z) {
        return z < 0 ? 0 : p.u[z & 0xFF];
    }

    /** phim thu hai (di cheo) cua mot ket qua vung(); khong co -> 0 */
    public static int phim2(b p, int z) {
        int o = z < 0 ? 0 : (z >> 8) & 0xFF;
        return o == 0 ? 0 : p.u[o - 1];
    }

    // ------------------------------------------------------------------ dau vung cheo tren ban phim ao

    private static int dxCua(int k) {
        return k == -3 ? -1 : k == -4 ? 1 : 0;
    }

    private static int dyCua(int k) {
        return k == -1 ? -1 : k == -2 ? 1 : 0;
    }

    /** tam giac vuong nho, goc vuong chi ve huong cheo (dx, dy) */
    private static void tam(Graphics g, int x, int y, int dx, int dy, int s) {
        g.fillTriangle(x + dx * s, y + dy * s, x - dx * s, y + dy * s, x + dx * s, y - dy * s);
    }

    /** KeyTap.nhan goi cuoi b.a(Graphics): ve dau o moi vung cheo (moi cap o mui ten vuong goc ke canh / ke goc) */
    public static void ve(b p, Graphics g) {
        if (!hop(p)) {
            return;
        }
        int s = (p.f < p.g ? p.f : p.g) / 9;
        if (s < 2) {
            s = 2;
        }
        g.setColor(0x3F8F86);
        int hang = (p.u.length + p.l - 1) / p.l;
        for (int cy = 0; cy < hang; cy++) {
            for (int cx = 0; cx < p.l; cx++) {
                int k = huongO(p, cx, cy);
                if (k == 0) {
                    continue;
                }
                int x0 = p.b + cx * p.f, y0 = p.c + cy * p.g;
                // chi xet o ben phai va 3 o hang duoi: moi cap ve mot lan
                int kn = huongO(p, cx + 1, cy);
                if (kn != 0 && vuong(k, kn)) {
                    tam(g, x0 + p.f, y0 + p.g / 2, dxCua(k) + dxCua(kn), dyCua(k) + dyCua(kn), s);
                }
                kn = huongO(p, cx, cy + 1);
                if (kn != 0 && vuong(k, kn)) {
                    tam(g, x0 + p.f / 2, y0 + p.g, dxCua(k) + dxCua(kn), dyCua(k) + dyCua(kn), s);
                }
                kn = huongO(p, cx + 1, cy + 1);
                if (kn != 0 && vuong(k, kn)) {
                    tam(g, x0 + p.f, y0 + p.g, dxCua(k) + dxCua(kn), dyCua(k) + dyCua(kn), s);
                }
                kn = huongO(p, cx - 1, cy + 1);
                if (kn != 0 && vuong(k, kn)) {
                    tam(g, x0, y0 + p.g, dxCua(k) + dxCua(kn), dyCua(k) + dyCua(kn), s);
                }
            }
        }
    }
}
