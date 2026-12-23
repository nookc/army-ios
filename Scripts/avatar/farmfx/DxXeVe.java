import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Dua Xe - ve 1 chiec xe + nguoi lai: bong, lua ong xa, lop sau, nguoi, banh, lop truoc, bong khien, sao choang */
final class DxXeVe {
    /** khung xe 68 x 44: mui xe o cot 63, mat dat hang 40 ; 0-4 lop sau (nghieng), 5-9 lop truoc */
    static final int KW = 68, KH = 44, MUI = 63, DAT = 40, NX = 29, NY = 30;
    /** tam 2 banh (x, y) nhan 2, banh truoc cua xe 4 nho hon */
    private static final int[][] BANH = {{31, 65, 103, 65}, {31, 65, 105, 65}, {29, 65, 103, 65}, {31, 65, 103, 65}, {30, 62, 109, 67}};
    /** cho den duoi cua tung xe trong khung (ban 69: den phanh) */
    private static final int[] DUOI = {5, 25, 6, 24, 5, 25, 5, 24, 8, 24};
    /** lech banh, nguoi khi xe nghieng 0..4 */
    private static final int[] N_BANH = {2, 1, 0, -1, -2}, N_NGUOI = {-2, -1, 0, 1, 2};

    private DxXeVe() {
    }

    /** X = mui xe, Y = duong chan (1/256 diem), Z do cao ; nghieng 0..4 */
    static void ve(Graphics g, DxBo b, DxXe x, int X, int Y, int Z, int ng, long nay) {
        int x0 = (X >> 8) - MUI, dat = (Y >> 8), y0 = dat - DAT - (Z >> 8);
        if (x0 < -KW - 50 || x0 > b.w + 20) {
            return;
        }
        DxMoPhong m = x.mp;
        int v = m.v;
        DxHinh.khung(g, DxHinh.bong, Math.min(5, (Z >> 8) * 5 / 26), 12, x0 + 1, dat - 7, false);            // bong: cang cao cang nho (khung 0..5)
        veThan(g, x.ghe, x.mac, bieu(x, nay), x0, y0, ng, v, nay, m.nhay == 0, DxLua.muc(x.ghe), m.choang > 0 ? 3 : v > 0 ? 1 : 2);
        DxLua.sau(g, x.ghe, x0, y0, ng, nay, DxKieu.cua(x.mac));
        if ((m.vl < -4000 || m.dangPhanh()) && !x.roi) {                 // dang tut lai / phanh: den duoi do
            DxHinh.anh(g, DxHinh.phanh, x0 + DUOI[x.ghe * 2], y0 + DUOI[x.ghe * 2 + 1] + N_BANH[ng], 3);
        }
        if (m.khien > 0 && DxHinh.bao != null) {
            DxHinh.khung(g, DxHinh.bao, (int) (nay / 160 % 3), 64, x0 - 7, y0 - 14, false);
        }
        if (m.choang > 0 && DxHinh.sao != null) {
            for (int i = 0; i < 4; i++) {
                int go = (int) (nay / 3 % 360) + i * 90, cos = VeBan.cos(go), sin = VeBan.sin(go);
                DxHinh.khung(g, DxHinh.sao, (int) (nay / 80 + i) % 4, 12, x0 + NX - 6 + cos * 15 / 1024, y0 - 12 + sin * 4 / 1024, false);
            }
        }
    }

    /** moi anh sang hat xuong mat duong (den pha, gam xe, quang lua nitro) cua CA 5 xe: ve truoc moi vat can va moi xe, khong lam nhat mau xe nao */
    static void sang(Graphics g, DxBo b, DxDua d, long nay) {
        for (int i = 0; i < 5; i++) {
            DxXe x = d.xe[i];
            int x0 = (DxVe.px[i] >> 8) - MUI;
            if (x == null || x0 < -KW - 100 || x0 > b.w + 40) {
                continue;
            }
            int dat = DxVe.py[i] >> 8, z = DxVe.pz[i] >> 8;
            den(g, i, x0, dat, z, nay);
            DxKieu q = DxKieu.cua(x.mac);
            if (q != null) {
                q.den(g, x0, dat, nay);
            }
        }
        DxLua.duong(g, b, d, nay);
    }

    /** truong dua toi: anh sang gam xe tren mat duong (cung mau xe) + chum den pha ; duoi moi thu khac */
    static void den(Graphics g, int ghe, int x0, int dat, int cao, long nay) {
        if (DxHinh.gam != null) {
            DxHinh.khung(g, DxHinh.gam, ghe, 20, x0 - 9, dat - 11, false);
        }
        if (DxHinh.pha != null) {
            DxHinh.anh(g, DxHinh.pha, x0 + MUI - 6 - ((nay + ghe * 190) % 1700 < 60 ? 1 : 0), dat - 24 - cao, 0);
        }
    }

    /** ve mat cua nguoi lai luc nay */
    static int bieu(DxXe x, long nay) {
        if (nay < x.vuiToi) {
            return x.vui;
        }
        return (nay / 130 + x.ghe * 11) % 29 == 0 && x.mat == 4 ? 606 : x.mat;     // chop mat
    }

    /**
     * than xe + nguoi. lua: ong xa phut lua muc 0..3 ; che do rung: 0 dung yen, 1 dang chay, 2 no may tai cho, 3 bi choang (lac manh)
     */
    static void veThan(Graphics g, int ghe, java.util.Vector mac, int bieu, int x0, int y0, int ng, int v, long nay, boolean datDat, int lua,
            int rung) {
        int dy = 0, dx = 0, p = (int) (nay + ghe * 137 & 0xFFFFFF);
        if (rung == 1) {
            dy = datDat && v > 20000 && (p / 90 + p / 230 & 3) == 0 ? -1 : 0;
        } else if (rung == 2) {
            dy = (p / 60 & 3) == 0 ? -1 : 0;
        } else if (rung == 3) {
            dx = VeBan.sin(p * 2 % 360) * 2 / 1024;
        }
        Image xe = DxHinh.xe[ghe];
        DxKieu q = DxKieu.cua(mac);                             // dang mac sieu xe: chay chinh chiec do
        if (xe == null && q == null) {
            return;
        }
        DxLua.ong(g, ghe, x0 + dx, y0 + dy, ng, lua, nay, q);
        int y = y0 + dy;
        if (q != null) {
            q.than(g, false, ng, x0 + dx, y);
        } else {
            DxHinh.vung(g, xe, 0, ng * KH, KW, KH, 0, x0 + dx, y, 0);
        }
        if (mac != null) {
            DxNguoi.ve(g, mac, bieu, DxNguoi.LAI, x0 + NX + N_NGUOI[ng] + dx, y + NY + (rung == 1 && (p / 170 & 1) == 0 ? 0 : 0), 0, false);
        }
        int f = v > 13000 ? 4 + (p / 40 & 1) : v > 300 ? p * (v / 500 + 1) / 700 % 4 : 0;
        for (int k = 0; k < 2; k++) {
            Image w = q != null ? q.banh() : k == 1 && ghe == 4 ? DxHinh.banhNho : DxHinh.banh[ghe];
            int[] bx = BANH[q != null ? 0 : ghe];
            if (w != null) {
                int c = w.getWidth();
                DxHinh.khung(g, w, f, c, x0 + (bx[k * 2] - c + 1) / 2 + dx, y0 + (bx[k * 2 + 1] - c + 1) / 2 + (k == 0 ? N_BANH[ng] : -N_BANH[ng]), false);
            }
        }
        if (q != null) {
            q.than(g, true, ng, x0 + dx, y);
        } else {
            DxHinh.vung(g, xe, 0, (5 + ng) * KH, KW, KH, 0, x0 + dx, y, 0);
        }
    }

    // cho dat ten tren dau (chi luong ve dung): ten cung cho thi ten nguoi khac nhich dan len tren, khong de len ten minh
    private static final int[] tX = new int[5], tY = new int[5], tW = new int[5];
    /** ten nguoi khac dang ngang mat minh: ve TRUOC xe minh (nam sau dau), khong bao gio che mat minh */
    private static final boolean[] tSau = new boolean[5];

    /** tinh cho cua moi ten (goi truoc khi ve xe) */
    static void xepTen(DxBo b, DxDua d, long nay) {
        int t = d.toi.ghe, s = (int) (nay - d.goc), dauX = 0, dauY = 0;
        s = s <= 0 ? 0 : s >= 450 ? 1024 : s * 1024 / 450;
        s = (int) ((long) s * s * (3072 - 2 * s) >> 20);
        for (int k = -1; k < 5; k++) {
            int i = k < 0 ? t : k;
            DxXe x = d.xe[i];
            if (k == t || x == null || x.ten == null) {
                continue;
            }
            int cx = (DxVe.px[i] >> 8) - MUI + NX + 1, y = (DxVe.py[i] - DxVe.pz[i] >> 8) - DAT + NY - 51, w = main.a.Q.a(x.ten) / 2 + 2;
            tW[i] = 0;
            if (k < 0) {
                dauX = cx;
                dauY = y + 10;
            }
            if (cx < -30 || cx > b.w + 30) {
                continue;
            }
            if (s < 1024) {                                 // dem nguoc: ten nam ben phai mui xe
                int sx = (DxVe.px[i] >> 8) + 22 + w, sy = (DxVe.py[i] >> 8) - 14;
                cx = sx + (cx - sx) * s / 1024;
                y = sy + (y - sy) * s / 1024;
            }
            cx = cx < w + b.trai - 4 ? w + b.trai - 4 : cx > b.w - w ? b.w - w : cx;
            for (int q = -1; q < k; q++) {
                int j = q < 0 ? t : q;
                if (j == i || q == t || d.xe[j] == null || tW[j] == 0) {
                    continue;
                }
                int chong = w + tW[j] - (cx < tX[j] ? tX[j] - cx : cx - tX[j]), dy = y < tY[j] ? tY[j] - y : y - tY[j];
                if (chong > 0 && dy < 10) {
                    y = tY[j] - dy - (10 - dy) * (chong > 12 ? 12 : chong) / 12;
                }
            }
            tX[i] = cx;
            tY[i] = y = y < 2 ? 2 : y;
            tW[i] = w;
            tSau[i] = !x.toi && (cx < dauX ? dauX - cx : cx - dauX) < w + 14 && y + 9 > dauY && y < dauY + 25;
        }
    }

    /** sau = true: chi cac ten phai nam sau dau minh ; false: cac ten con lai + ten minh (tren cung) */
    static void ten(Graphics g, DxDua d, boolean sau) {
        int t = d.toi.ghe;
        for (int k = 0; k < 6; k++) {
            int i = k < 5 ? k : t;
            DxXe x = d.xe[i];
            if (x == null || x.ten == null || tW[i] == 0 || x.toi != (k == 5) || tSau[i] != sau) {
                continue;
            }
            if (x.toi) {
                int cx = (DxVe.px[i] >> 8) - MUI + NX + 1, y = (DxVe.py[i] - DxVe.pz[i] >> 8) - DAT + NY - 42;
                g.setColor(0xFFFFFF);
                g.fillTriangle(cx - 3, y, cx + 3, y, cx, y + 3);
            }
            (x.toi ? main.a.P : main.a.Q).a(g, x.ten, tX[i], tY[i], 2);
        }
    }
}
