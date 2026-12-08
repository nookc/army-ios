import java.util.Hashtable;
import java.util.Vector;

import javax.microedition.lcdui.Graphics;

/**
 * Ban 38 - quan tri (lan 112, 2 thu cuoi that): "truoc khi vao khu nao 1 giay xe rach khong gian roi buoc ra".
 * Khi 1 nhan vat XUAT HIEN trong khu (minh vua vao khu / chuyen khu, hoac nguoi khac buoc vao luc minh dang dung o do), trong 1,1
 * giay: khe nut khong gian rach doc ra sau cho dung (hinh tia chop, ben trong khoang khong tim than co sao), nhan vat buoc ra tu
 * khe (hien dan tu giua ra hai ben), khe khep lai loe sang, hat sang bay ra. Nguoi da o san trong khu luc minh vao thi khong.
 * May chu bao ai co hieu ung (lenh 119 muc 40, byte thu 2 - TuDong): 0 tat, 1 nguoi dang cuoi thu cuoi that (mac dinh), 2 moi
 * nguoi. May ve HD: khe ve tung diem anh (HdUi.kieu 12 -> hd3d.c hd_khe); do hoa Thuong / jar: ve bang tam giac + duong.
 * ThuMuot.cuoiTruoc (dau hn.a) -> truoc(); ThuMuot.cuoiSau (truoc moi return cua hn.a) -> sau(). Chi so nguyen (CLDC 1.0).
 */
public final class VaoKhu {

    /** 0 tat, 1 nguoi cuoi thu cuoi that, 2 moi nguoi (may chu dat) */
    static int che = 1;
    static final int DAI = 1100;                    // ms ca hieu ung
    static final int MAU = 0x8F62FF;                // tim pha lam (vien + quang)
    static final int MAU2 = 0x6FE3FF;               // xanh bang (hat)

    private static final Hashtable daThay = new Hashtable();      // hn -> co (da co trong khu, khong hieu ung nua)
    private static final Object CO = new Object();                // CLDC 1.0: khong co Boolean.TRUE
    private static final Hashtable hieu = new Hashtable();        // hn -> long[] {luc bat dau}
    private static int khuB = -999, khuC = -999;
    private static hn catNguoi;                     // dang cat vung ve cho nguoi nay (giua truoc .. sau)
    private static int cX, cY, cW, cH;

    private VaoKhu() {
    }

    /** ban 46 (XuongThu): nguoi nay vua goi thu -> chay lai hieu ung xe rach khong gian */
    static void lai(hn p) {
        daThay.remove(p);
        hieu.remove(p);
    }

    static boolean hop(hn p) {
        if (che >= 2) {
            return true;
        }
        return che == 1 && ThuMuot.thuCuoi(p) != null;
    }

    /** dau hn.a(Graphics) (qua ThuMuot.cuoiTruoc): ve khe sau nhan vat + cat vung ve luc nhan vat dang buoc ra */
    public static void truoc(hn p, Graphics g) {
        if (catNguoi != null && g != null) {
            try {
                g.setClip(cX, cY, cW, cH);          // lan ve truoc bi ngat giua chung (loi trong hn.a): tra vung cat
            } catch (Throwable e) {
            }
        }
        catNguoi = null;
        if (che <= 0 || p == null || g == null) {
            return;
        }
        try {
            if (main.a.r != ae.b()) {
                return;                             // chi o man khu (khong ve o hinh xem thu do / bang xep hang...)
            }
            long nay = System.currentTimeMillis();
            if (ae.b != khuB || ae.c != khuC) {
                khuB = ae.b;
                khuC = ae.c;
                daThay.clear();
                hieu.clear();
                Vector m = ir.m;                    // nguoi da o san luc minh vao khu: khong hieu ung (tru chinh minh)
                if (m != null) {
                    for (int i = 0; i < m.size(); i++) {
                        Object o = m.elementAt(i);
                        if (o instanceof hn && o != main.GameMidlet.i) {
                            daThay.put(o, CO);
                        }
                    }
                }
            }
            if (p.L) {
                return;                             // dang an (vua vao bang tin 51, chua co tin di lai dau tien)
            }
            if (daThay.get(p) == null) {
                if (daThay.size() > 400) {
                    daThay.clear();
                }
                daThay.put(p, CO);
                if (hop(p)) {
                    hieu.put(p, new long[] {nay});
                }
            }
            long[] h = (long[]) hieu.get(p);
            if (h == null) {
                return;
            }
            int t = (int) (nay - h[0]);
            if (t < 0 || t >= DAI) {
                hieu.remove(p);
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            boolean cuoi = ThuMuot.thuCuoi(p) != null;
            int w = (cuoi ? 120 : 66) * s, hh = (cuoi ? 132 : 86) * s;
            int x = p.aw * s - w / 2, y = (p.ax + 10) * s - hh;
            int pt = t * 1000 / DAI;
            if (HdUi.hd()) {
                HdUi.kieu(g, 12, x, y, w, hh, pt, MAU);
            } else {
                veThuong(g, p, x, y, w, hh, pt);
            }
            // nhan vat buoc ra: an het luc khe dang rach (0..0,29 giay), roi hien dan tu duong giua khe ra 2 ben (toi 0,65 giay)
            if (pt < 590) {
                int bw = 0;
                if (pt > 264) {
                    int u = (pt - 264) * 1000 / 326;            // 0..1000
                    bw = w * (u * u / 1000 * (3000 - 2 * u) / 1000) / 1000;
                }
                cX = g.getClipX();
                cY = g.getClipY();
                cW = g.getClipWidth();
                cH = g.getClipHeight();
                catNguoi = p;
                g.clipRect(p.aw * s - bw / 2, y - 60 * s, bw, hh + 90 * s);
            }
        } catch (Throwable e) {
        }
    }

    /** truoc moi return cua hn.a(Graphics) (qua ThuMuot.cuoiSau): tra vung cat, ve hat sang phia truoc */
    public static void sau(hn p, Graphics g) {
        if (p == null || g == null) {
            return;
        }
        try {
            if (catNguoi == p) {
                catNguoi = null;
                g.setClip(cX, cY, cW, cH);
            }
            long[] h = (long[]) hieu.get(p);
            if (h == null) {
                return;
            }
            int t = (int) (System.currentTimeMillis() - h[0]);
            if (t < 0 || t >= DAI) {
                return;
            }
            int pt = t * 1000 / DAI;                                                // phan nghin cua hieu ung
            if (pt < 109) {
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            boolean cuoi = ThuMuot.thuCuoi(p) != null;
            int hh = (cuoi ? 132 : 86) * s;
            int cx = p.aw * s, cy = (p.ax + 10) * s - hh * 54 / 100;
            int seed = (p.w * 131) ^ khuC;
            int cu = g.getColor();
            // hat sang bay ra tu khe (24 hat, moi hat sinh luc khac nhau, bay theo huong rieng, tat dan)
            for (int i = 0; i < 24; i++) {
                int sinh = 109 + bam(seed, i) % 473;                                // phan nghin
                int tuoi = (pt - sinh) * DAI / 1000;                                // ms
                if (tuoi < 0 || tuoi > 560) {
                    continue;
                }
                int goc = bam(seed + 3, i) % 64;
                int toc = (cuoi ? 70 : 46) + bam(seed + 5, i) % 40;                 // diem / giay
                int di = toc * tuoi / 1000;
                int hx = cx + COS[goc] * di / 1024 * s;
                int hy = cy + (SIN[goc] * di / 1024) * 3 / 4 * s - (tuoi * tuoi / 60000) * s;
                int co = tuoi < 360 ? (i % 3 == 0 ? 2 : 1) : 1;
                g.setColor(i % 4 == 0 ? 0xFFFFFF : i % 2 == 0 ? MAU2 : 0xD9C8FF);
                g.fillRect(hx - co * s / 2, hy - co * s / 2, co * s, co * s);
            }
            // luc khep: 4 tia sang chu thap loe ra o tam khe
            if (pt > 636 && pt < 818) {
                int u = 818 - pt;                                                   // 182 .. 0
                int dai = (cuoi ? 30 : 20) * s * (182 - u) / 182 + 2 * s;
                g.setColor(0xFFFFFF);
                g.fillRect(cx - dai, cy, dai * 2 + s, s);
                g.fillRect(cx, cy - dai, s, dai * 2 + s);
                g.setColor(MAU);
                g.fillRect(cx - dai / 2, cy - s, dai + s, s);
                g.fillRect(cx - dai / 2, cy + s, dai + s, s);
            }
            g.setColor(cu);
        } catch (Throwable e) {
        }
    }

    // ---------------------------------------------------------------- do hoa Thuong / jar: khe bang tam giac

    private static void veThuong(Graphics g, hn p, int x, int y, int w, int hh, int pt) {
        int mo, cao;                                // phan nghin
        if (pt < 220) {
            int u = pt * 1000 / 220;
            mo = u * u / 1000 * (3000 - 2 * u) / 1000 * 108 / 100;
            cao = 300 + 700 * (1000 - (1000 - u) * (1000 - u) / 1000) / 1000;
        } else if (pt < 680) {
            mo = 1000;
            cao = 1000;
        } else {
            int u = (pt - 680) * 1000 / 320;
            mo = (1000 - u) * (1000 - u) / 1000;
            cao = 1000 - 350 * u / 1000;
        }
        if (mo <= 10) {
            return;
        }
        int cx = x + w / 2, cy = y + hh * 46 / 100;
        int nuaCao = hh * 46 / 100 * cao / 1000;
        int nuaRong = w * 205 / 1000 * mo / 1000;
        int seed = (p.w * 131) ^ khuC;
        final int N = 12;
        int[] lx = new int[N + 1], rx = new int[N + 1], yy = new int[N + 1];
        for (int i = 0; i <= N; i++) {
            int ny = -1000 + 2000 * i / N;                  // -1000 .. 1000
            int f = 1000 - ny * ny / 1000;                  // 0 .. 1000
            int hy = nuaRong * can(f * 1000) / 1000;        // ~ f^0.5
            hy = hy * (850 + bam(seed + 7, i) % 300) / 1000;
            int lech = (bam(seed, i) % 1000 - 500) * w * 16 / 100 / 1000 * f / 1000;
            yy[i] = cy + nuaCao * ny / 1000;
            lx[i] = cx + lech - hy;
            rx[i] = cx + lech + hy;
        }
        int cu = g.getColor();
        g.setColor(0x24124A);
        for (int i = 0; i < N; i++) {
            g.fillTriangle(lx[i], yy[i], rx[i], yy[i], lx[i + 1], yy[i + 1]);
            g.fillTriangle(rx[i], yy[i], rx[i + 1], yy[i + 1], lx[i + 1], yy[i + 1]);
        }
        for (int k = 0; k < 2; k++) {
            g.setColor(k == 0 ? MAU : 0xF2ECFF);
            int o = k == 0 ? 2 : 0;
            for (int i = 0; i < N; i++) {
                g.drawLine(lx[i] - o, yy[i], lx[i + 1] - o, yy[i + 1]);
                g.drawLine(rx[i] + o, yy[i], rx[i + 1] + o, yy[i + 1]);
            }
        }
        g.setColor(cu);
    }

    // ---------------------------------------------------------------- toan so nguyen

    /** sin / cos x 1024, 64 buoc mot vong */
    static final int[] SIN = new int[64], COS = new int[64];

    static {
        // bang 1/4 vong (17 diem: 0..16), x 1024
        int[] q = {0, 100, 200, 297, 392, 483, 569, 650, 724, 792, 851, 903, 946, 980, 1004, 1019, 1024};
        for (int i = 0; i < 64; i++) {
            int a = i % 32, v = a <= 16 ? q[a] : q[32 - a];
            SIN[i] = i < 32 ? v : -v;
        }
        for (int i = 0; i < 64; i++) {
            COS[i] = SIN[(i + 16) % 64];
        }
    }

    static int bam(int a, int b) {
        int h = a * 374761393 + b * 668265263;
        h = (h ^ (h >>> 13)) * 1274126177;
        return (h ^ (h >>> 16)) & 0x7FFFFFFF;
    }

    /** can bac hai so nguyen */
    static int can(int v) {
        if (v <= 0) {
            return 0;
        }
        int r = v, x = (v + 1) / 2;
        while (x < r) {
            r = x;
            x = (x + v / x) / 2;
        }
        return r;
    }
}
