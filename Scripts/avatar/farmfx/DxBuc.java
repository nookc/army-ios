import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Dua Xe - trao giai: buc 3 bac voi 3 nguoi dau, giay mau, bang ket qua (hang, ten, gio, tien) */
final class DxBuc {
    private static final int[] BX = {78, 28, 128}, BY = {-45, -33, -25};

    private DxBuc() {
    }

    static int bucX(DxBo b) {
        return b.doc ? (b.w - 156) / 2 : b.w < 420 ? 2 : (b.trai + bangX(b) - 156) / 2;
    }

    static int bucY(DxBo b) {
        return b.doc ? b.h > 420 ? 236 : 152 : b.h - (b.h > 230 ? 34 : 22);
    }

    static int bangX(DxBo b) {
        return b.doc ? b.trai + 2 : b.w < 420 ? 158 : b.w < 520 ? b.w * 48 / 100 : b.w * 46 / 100 + 4;
    }

    static int bangY(DxBo b) {
        return b.doc ? bucY(b) + 8 : b.h > 230 ? 50 : 44;
    }

    static int hang(DxBo b) {
        return b.doc && b.h > 420 ? 34 : b.h > 230 && !b.doc ? 27 : 23;
    }

    /** cho dung cua nguoi hang i (tien bay, bong chat) */
    static int x(DxBo b, DxDua d, int i) {
        if (i < 3) {
            return bucX(b) + BX[i];
        }
        int bx = bucX(b), le = b.doc ? bx / 2 : b.w < 520 ? 17 : 22;                 // hang 4, 5: dung duoi dat hai ben buc
        return !coCho(b) ? bx + (i == 3 ? 28 : 128) : i == 3 ? bx - le : bx + 156 + le;
    }

    /** hai ben buc con cho cho nguoi hang 4, 5 */
    private static boolean coCho(DxBo b) {
        return bucX(b) >= 36;
    }

    static int y(DxBo b, DxDua d, int i) {
        return i < 3 ? bucY(b) + BY[i] : coCho(b) ? bucY(b) - 1 : System.currentTimeMillis() - d.kqLuc < 3600 ? -400 : bucY(b) + 30;   // chat: tien da co trong bang
    }

    static void ve(Graphics g, DxBo b, DxDua d, long nay) {
        int t = (int) (nay - d.kqLuc) - 340;
        g.setClip(0, 0, b.w, main.a.q);
        DxVe.nen(g, b, DxVe.cuon256 + t * 4, nay);
        int by = bucY(b), bx = bucX(b);
        g.setColor(DxVe.DAT[DxHinh.so()]);
        if (b.hd) {
            HdUi.kieu(g, 11, 0, 0, b.w, main.a.q, 0, 0x0A1430);
        }
        if (DxHinh.quang != null) {
            for (int i = 0; i < 3; i++) {
                DxHinh.anh(g, DxHinh.quang, bx + BX[0] + (i - 1) * 30, by - 74, 3);
            }
        }
        for (int i = 3; i < d.kqN && coCho(b); i++) {
            if (d.kqKieu[i] == 2) {
                continue;
            }
            DxXe x = d.xe[d.kqGhe[i]];
            int px = x(b, d, i), py = y(b, d, i);
            DxNguoi.ve(g, x.mac, x.vui, (t / 300 + i * 3) % 7 < 2 ? DxNguoi.MUNG : DxNguoi.DUNG, px, py, i == 4 ? 2 : 0, true);   // vo tay chuc mung
            ten(g, b, x, i, px, py - 53);
        }
        if (DxHinh.buc != null) {
            DxHinh.anh(g, DxHinh.buc, bx, by, 36);
        }
        for (int i = 2; i >= 0; i--) {
            if (i >= d.kqN || d.kqKieu[i] == 2) {
                continue;
            }
            DxXe x = d.xe[d.kqGhe[i]];
            int px = bx + BX[i], py = by + BY[i], roi = t < 420 + i * 160 ? 0 : 1;
            if (roi == 0) {
                int q = t - i * 160;
                if (q < 0) {
                    continue;
                }
                py -= (420 - q) * (420 - q) / 1900;                 // tung nguoi nhay len buc
            }
            int nhay = i == 0 ? VeBan.sin(t / 2 % 180) * 9 / 1024 : i == 1 ? VeBan.sin(t / 3 % 180) * 3 / 1024 : 0;
            DxNguoi.ve(g, x.mac, x.vui, i == 0 || i == 1 && (t / 420 & 1) == 0 ? DxNguoi.MUNG : DxNguoi.DUNG, px, py - (roi == 0 ? 0 : nhay), i == 2 ? 2 : 0, true);
            ten(g, b, x, i, px, py - 53 - (i == 0 ? 9 : 0));
        }
        // ---- bang ket qua
        int x0 = bangX(b), y0 = bangY(b), hg = hang(b), w = (b.doc ? b.w - b.phai - 2 : b.w - b.phai - (b.w < 420 ? 0 : 4)) - x0;
        VeBan.khung(g, x0, y0, w, 20 + hg * d.kqN + 4, 9);
        boolean rong = w >= 230;
        main.a.L.a(g, "K\u1ebft qu\u1ea3", x0 + 10, y0 + 3, 0);
        main.a.M.a(g, DxHinh.TEN[DxHinh.so()] + " " + d.met + " m", x0 + w - 10, y0 + 4, 1);
        String[] gio = new String[d.kqN], tien = new String[d.kqN];
        int wg = 0, wt = 0;                                         // cot gio, cot tien rong nhat: phan con lai danh cho ten (toi 20 chu)
        for (int i = 0; i < d.kqN; i++) {
            gio[i] = d.kqKieu[i] == 0 ? DxHud.gio(d.kqUs[i] / 1000, true) : d.kqKieu[i] == 1 ? d.kqMet[i] + " m" : "b\u1ecf cu\u1ed9c";
            tien[i] = (d.kqTien[i] > 0 ? "+" : "") + VeBan.gon(d.kqTien[i]);
            wg = Math.max(wg, main.a.M.a(gio[i]));
            wt = Math.max(wt, main.a.L.a(tien[i]));
        }
        int giua = w >= 270 ? w * 62 / 100 : w - 12 - wt - 13 - wg / 2, rt = rong ? giua - wg / 2 - 47 : w - 9 - wt - 9 - 43;
        for (int i = 0; i < d.kqN; i++) {
            DxXe x = d.xe[d.kqGhe[i]];
            int y = y0 + 20 + i * hg, truot = t < 200 + i * 90 ? (200 + i * 90 - t) / 3 : 0, cy = y + hg / 2;
            if (truot > w) {
                continue;
            }
            g.setColor(x.toi ? 0x2F6FD0 : (i & 1) == 0 ? 0x24406A : 0x1C3458);
            g.fillRoundRect(x0 + 5 + truot, y + 1, w - 10 - truot, hg - 2, 8, 8);
            DxHinh.khung(g, DxHinh.hang, i, 26, x0 + 7 + truot, cy - 14, false);
            if (DxHinh.cham != null) {
                DxHinh.khung(g, DxHinh.cham, x.ghe, 12, x0 + 28 + truot, cy - 6, false);
            }
            main.a.L.a(g, DxHud.vua(main.a.L, x.ten, rt), x0 + 43 + truot, cy - 8, 0);
            if (rong) {
                main.a.M.a(g, gio[i], x0 + giua + truot, cy - 7, 2);
                tien(g, tien[i], d.kqTien[i], x0 + w - 12 + truot, cy - 8);
            } else {
                tien(g, tien[i], d.kqTien[i], x0 + w - 9 + truot, hg > 30 ? cy - 14 : y);
                main.a.Q.a(g, gio[i], x0 + w - 9 + truot, hg > 30 ? cy + 3 : y + 14, 1);
            }
        }
        for (int k = 0; k < 3; k++) {                               // giay mau roi lien tuc
            DxHieu.giay(g, bx + 20 + k * 58, by - 96, (t + k * 700) % 2600, 13, k * 9 + (t + k * 700) / 2600, 2600);
        }
    }

    /** ten tren dau nguoi hang i: ten dai lech ra phia ngoai (khong che mat nguoi nhat), khong ra khoi man, khong chui duoi bang ket qua */
    private static void ten(Graphics g, DxBo b, DxXe x, int i, int px, int y) {
        cs f = x.toi ? main.a.P : main.a.Q;
        int r = f.a(x.ten) / 2 + 1, c = px, phai = b.doc ? b.w - 2 : bangX(b) - 2;
        if (i == 1 || i == 3) {
            c = Math.min(px, px + 24 - r);
        } else if (i > 0) {
            c = Math.max(px, px - 24 + r);
        }
        c = c > phai - r ? phai - r : c;
        f.a(g, x.ten, c < r + 2 ? r + 2 : c, y, 2);
    }

    private static void tien(Graphics g, String s, int v, int x, int y) {
        int w = main.a.L.a(s);
        g.setColor(v > 0 ? 0x1F9A4A : v < 0 ? 0xB8323A : 0x55627A);
        g.fillRoundRect(x - w - 5, y, w + 9, VeBan.hd() ? 15 : 14, 7, 7);
        main.a.L.a(g, s, x, y, 1);
    }
}
