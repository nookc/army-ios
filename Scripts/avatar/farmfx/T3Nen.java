import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * To 3 Cay: nen + ban choi ghep san 1 lan vao anh ngoai man hinh (nhu PkNen cua Poker). Ban ni do, vien da den chi vang,
 * vong elip chim quanh hu, hoa van 3 la bai.
 */
final class T3Nen {
    static final int LE = 12, GOC = 76, SAU = 40, LAP = 8;
    /** mau ni: giua, mep */
    private static final int GIUA = 0xC23A46, MEP = 0x5C0C1C;

    private T3Nen() {
    }

    /** ghep anh nen cho cach xep x ; null = khong du bo nho (ve thang) */
    static Image lam(T3Cho x, int w, int h) {
        try {
            Image a = Image.createImage(w, h);
            ve(a.getGraphics(), x, w, h);
            return a;
        } catch (Throwable e) {
            return null;
        }
    }

    static void ve(Graphics g, T3Cho x, int w, int h) {
        g.setClip(0, 0, w, h);
        main.a.S.b(g);
        if (VeBan.hd()) {
            HdUi.kieu(g, 7, 0, 0, w, h, 0, 0);
        }
        ni(g, x);
        g.setClip(0, 0, w, h);
        if (x.vong > 0) {
            giua(g, x.vong == 1 ? "t3_vong" : "t3_vong2", x.vx0, x.vy0);
        }
        if (x.ey > 0) {
            giua(g, "t3_hoa", x.ex, x.ey);
        } else if (x.vong == 1) {
            giua(g, "t3_chu", x.vx0, x.vy0 - 29);
        }
        thanh(g, x);
    }

    private static void giua(Graphics g, String ten, int x, int y) {
        Image v = VeBan.anh(ten);
        if (v != null) {
            g.drawImage(v, x - v.getWidth() / 2, y - v.getHeight() / 2, 0);
        }
    }

    private static int tron(int a, int b, int t, int n) {
        int r = 0;
        for (int s = 16; s >= 0; s -= 8) {
            int u = a >> s & 255, v = b >> s & 255;
            r |= (u + (v - u) * t / n) << s;
        }
        return r;
    }

    /** mat ni: sang diu o giua, toi dan ra mep ; van vai lap lai */
    private static void ni(Graphics g, T3Cho x) {
        int bx = x.bx + 6, by = x.by + 6, bw = x.bw - 12, bh = x.bh - 12, bo = T3Cho.BO - 6;
        g.setColor(MEP);
        g.fillRoundRect(bx, by, bw, bh, bo * 2, bo * 2);
        int cx = x.bx + x.bw / 2, cy = x.by + x.bh / 2 - 4, n = 46;
        for (int i = 0; i < n; i++) {
            int rx = (bw / 2 - 2) * (n - i) / n, ry = (bh / 2 - 4) * (n - i) / n;
            g.setColor(tron(MEP, GIUA, i * (2 * n - i) / n, n));      // sang nhanh o ngoai, phang dan o giua
            g.fillArc(cx - rx, cy - ry, 2 * rx, 2 * ry, 0, 360);
        }
        Image v = VeBan.anh("pk_ni");
        if (v == null) {
            return;
        }
        for (int y = 0; y < bh; y += 2) {
            int d = 0, u = y + 1;
            if (u < bo) {
                d = bo - PkNen.can(bo * bo - (bo - u) * (bo - u));
            } else if (u > bh - bo) {
                d = bo - PkNen.can(bo * bo - (u - bh + bo) * (u - bh + bo));
            }
            int x0 = bx + d, x1 = bx + bw - d;
            g.setClip(x0, by + y, x1 - x0, 2);
            for (int tx = x0 - x0 % 32; tx < x1; tx += 32) {
                g.drawImage(v, tx, (by + y) / 32 * 32, 0);
            }
        }
    }

    /** thanh ban quanh mep: 9 manh, thanh lap lai moi 8 diem */
    private static void thanh(Graphics g, T3Cho x) {
        Image goc = VeBan.anh("t3_b_goc"), tren = VeBan.anh("t3_b_tren"), ben = VeBan.anh("t3_b_ben");
        if (goc == null || tren == null || ben == null) {
            g.setColor(0x24222E);
            for (int i = 0; i < 8; i++) {
                g.drawRoundRect(x.bx + i, x.by + i, x.bw - 1 - 2 * i, x.bh - 1 - 2 * i, 2 * (T3Cho.BO - i), 2 * (T3Cho.BO - i));
            }
            return;
        }
        int x0 = x.bx - LE, y0 = x.by - LE, x1 = x.bx + x.bw + LE, y1 = x.by + x.bh + LE;
        for (int i = x0 + GOC; i < x1 - GOC; i += LAP) {
            int w = x1 - GOC - i < LAP ? x1 - GOC - i : LAP;
            g.drawRegion(tren, 0, 0, w, SAU, 0, i, y0, 0);
            g.drawRegion(tren, 0, SAU, w, SAU, 0, i, y1 - SAU, 0);
        }
        for (int i = y0 + GOC; i < y1 - GOC; i += LAP) {
            int h = y1 - GOC - i < LAP ? y1 - GOC - i : LAP;
            g.drawRegion(ben, 0, 0, SAU, h, 0, x0, i, 0);
            g.drawRegion(ben, 0, 0, SAU, h, 2, x1 - SAU, i, 0);
        }
        g.drawRegion(goc, 0, 0, GOC, GOC, 0, x0, y0, 0);
        g.drawRegion(goc, 0, 0, GOC, GOC, 2, x1 - GOC, y0, 0);
        g.drawRegion(goc, 0, GOC, GOC, GOC, 0, x0, y1 - GOC, 0);
        g.drawRegion(goc, 0, GOC, GOC, GOC, 2, x1 - GOC, y1 - GOC, 0);
    }
}
