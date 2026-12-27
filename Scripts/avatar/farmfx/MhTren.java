import java.io.DataInputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 76 (quan tri 27/12 19:48 "khi mo hop no quay quay tren dau nhu video nha", 20:04 "the kich co v la dep r dung to hon, thay vi hien 3 cai cho no hien 6 cai,
 * can bang cho dep"): ai mo hop thi moi nguoi cung khu thay 1 dai 6 the nho quay ngang, can giua ngay tren dau nhan vat do ; cham dan, dung o mon nao thi mon do
 * hien to voi ten (4 giay). Chi la hinh: may chu da chot mon va trao do truoc do.
 * Kenh 119, lenh con S_XEM = 124: int ma nguoi, byte n, n x (int mon, byte mau, int so luong), int mon trung, byte mau, int so luong, short han.
 */
public final class MhTren {
    static final int S_XEM = 124;
    private static final int R = 28, C = 32, BUOC = 31, RONG = 6 * BUOC, CAO = C + 8, N = 48, T_HIEN = 4200;
    private static final int[] VIEN = {0, 0x4C86E8, 0x9A62F0, 0xF0953A, 0xF0484E, 0xFFD24A};
    private static final Vector DS = new Vector();

    static final class Dai {
        int uid, trung, lech, item, mau, sl, han;
        long luc;
        int[] mon, mauMon, slMon, day;
    }

    private MhTren() {
    }

    /** TuDong.tin (luong mang) */
    static void tin(DataInputStream d) throws Exception {
        Dai a = new Dai();
        a.uid = d.readInt();
        int n = d.readByte();
        a.mon = new int[n + 1];
        a.mauMon = new int[n + 1];
        a.slMon = new int[n + 1];
        for (int i = 0; i < n; i++) {
            a.mon[i] = d.readInt();
            a.mauMon[i] = d.readByte();
            a.slMon[i] = d.readInt();
        }
        a.item = a.mon[n] = d.readInt();
        a.mau = a.mauMon[n] = d.readByte();
        a.sl = a.slMon[n] = d.readInt();
        a.han = d.readShort();
        java.util.Random r = new java.util.Random();
        a.day = new int[N];
        for (int i = 0; i < N; i++) {
            a.day[i] = n > 0 ? r.nextInt(n) : 0;
        }
        a.trung = N - 8 + r.nextInt(3);
        a.day[a.trung] = n;
        a.lech = (r.nextInt(BUOC * 70 / 100) - BUOC * 35 / 100) * 256;
        a.luc = System.currentTimeMillis();
        synchronized (DS) {
            for (int i = DS.size() - 1; i >= 0; i--) {
                if (((Dai) DS.elementAt(i)).uid == a.uid) {
                    DS.removeElementAt(i);
                }
            }
            if (DS.size() < 40) {
                DS.addElement(a);
            }
        }
    }

    /** DauTruong.veTren: sau khi ve moi nhan vat, da dich theo may quay cua ban do */
    static void ve(Graphics g) {
        if (DS.isEmpty()) {
            return;
        }
        long nay = System.currentTimeMillis();
        for (int i = 0; i < DS.size(); i++) {
            Dai a;
            try {
                a = (Dai) DS.elementAt(i);
            } catch (Throwable e) {
                continue;
            }
            long t = nay - a.luc, het = MoHop.T_NAP + MoHop.T_CHAY + MoHop.T_DUNG;
            if (t < 0 || t > het + T_HIEN) {
                DS.removeElementAt(i--);
                continue;
            }
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            try {
                hn me = main.GameMidlet.i, h = me != null && me.w == a.uid ? me : ir.g(a.uid);
                if (h != null) {
                    int x = h.aw * js.ay, y = h.ax * js.ay;
                    if (t >= het) {
                        hien(g, a, t - het, x, Math.max(y - 110 - main.a.L.a(), cy + 62));
                    } else if (x > cx - RONG && x < cx + cw + RONG) {
                        day(g, a, t, x, y, cx, cy, cw, ch);
                    }
                }
            } catch (Throwable e) {
            }
            g.setClip(cx, cy, cw, ch);
            if (VeBan.hd()) {
                g.setStrokeStyle(0x49000000);
            }
        }
    }

    private static int em(long u) {
        return u <= 0 ? 0 : u >= 256 ? 256 : (int) (u * u * (768 - 2 * u) >> 16);
    }

    private static int viTri(Dai a, long t) {
        int b = BUOC * 256, dau = 4 * b, cuoi = a.trung * b + a.lech;
        if (t >= MoHop.T_CHAY) {
            return a.trung * b + a.lech * (256 - em((t - MoHop.T_CHAY) * 384 / MoHop.T_DUNG)) / 256;
        }
        long v = 4096 - t * 4096 / MoHop.T_CHAY, v2 = v * v >> 12, v4 = v2 * v2 >> 12;
        return dau + (int) ((cuoi - dau) * (4096 - v4) >> 12);
    }

    private static void phong(Graphics g, Image im, int q, int x, int y) {
        if (q != 256) {
            g.setStrokeStyle(0x47000000 | q);
        }
        g.drawRegion(im, 0, 0, im.getWidth(), im.getHeight(), 0, x, y, 3);
    }

    /** dai 6 the, can giua tren dau nguoi mo (sat mep man thi dich ca dai vao trong, vach van o giua dai) */
    private static void day(Graphics g, Dai a, long t, int x, int y, int cx, int cy, int cw, int ch) {
        boolean min = VeBan.hd();
        int tren = Math.max(y - 66 - CAO, cy + 38), giua = tren + CAO / 2, xv = Math.max(cx + RONG / 2 + 8, Math.min(cx + cw - RONG / 2 - 8, x));
        int r = RONG * em(t * 256 / 320) / 256;                     // dai mo ra tu giua
        if (r < 8) {
            return;
        }
        int x0 = xv - r / 2;
        g.setColor(0xD9A441);
        g.fillRoundRect(x0 - 5, tren - 1, r + 10, CAO + 2, 12, 12);
        g.setColor(MoHop.DAI);
        g.fillRoundRect(x0 - 4, tren, r + 8, CAO, 10, 10);
        g.clipRect(x0, tren + 2, r, CAO - 4);
        long c = t - MoHop.T_NAP;
        int b = BUOC * 256, vt = viTri(a, Math.max(0, c)), k0 = Math.max(0, vt / b - 3), k1 = Math.min(N - 1, vt / b + 4);
        for (int k = k0; k <= k1; k++) {
            int i = a.day[k], m = a.mauMon[i], X = (xv * 256 + k * b - vt) >> 8, Y = giua - C / 2;
            MoHop.nenThe(g, m, X - R / 2, Y, R, C);
            if (m == 5) {
                MoHop.huy(g, X, giua - 1, 24);
            } else {
                MoHop.veMon(g, a.mon[i], X, giua - 1, R - 4, C - 8, false);
            }
        }
        g.setClip(cx, cy, cw, ch);
        if (r == RONG) {
            MoHop.moMep(g, x0, x0 + r, giua, CAO - 4, BUOC * 3 / 4);
        }
        if (c > MoHop.T_CHAY && (c - MoHop.T_CHAY) / 90 % 2 == 0) {      // da dung: vien the trung nhay sang
            g.setColor(0xFFFFFF);
            g.drawRect(xv - R / 2 - 1, giua - C / 2 - 1, R + 1, C + 1);
        }
        MoHop.vach(g, xv, giua, CAO + 8);
    }

    /** day dung: mon trung hien tren dau, tia sang + ten theo mau */
    private static void hien(Graphics g, Dai a, long t, int x, int y) {
        int w = 26 + 22 * em(t * 256 / 220) / 256 + (t < 420 ? (int) ((420 - Math.max(220, t)) / 34) : 0);
        String s = MoHop.tenMon(a.item, a.sl, a.han);
        int cao = main.a.L.a(), rong = main.a.L.a(s) + 18, yy = y + 26;
        if (VeBan.hd()) {
            Image im = VeBan.anh("mh_sang"), tia = VeBan.anh("mh_tia1");
            g.setStrokeStyle(0x49000000 | VIEN[a.mau]);
            if (tia != null) {
                phong(g, tia, 190, x, y);
            }
            if (im != null) {
                phong(g, im, 330, x, y);
            }
            g.setStrokeStyle(0x49000000);
        }
        MoHop.veMon(g, a.item, x, y, w, w, true);
        VeBan.khung(g, x - rong / 2, yy - 1, rong, cao + 7, 7);
        g.setColor(VIEN[a.mau]);
        g.fillRect(x - rong / 2 + 7, yy + cao + 4, rong - 14, 2);
        MoHop.chu(g, s, x, yy + 2, 2, MoHop.CHU[a.mau]);
    }
}
