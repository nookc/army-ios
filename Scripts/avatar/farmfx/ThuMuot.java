import java.util.Hashtable;

import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Thu cung 3D co CHU KY MUOT (moi ban, ca ban doc): 3 con ngua canh (anh goc 30700..30759, 4 anh / cap, 15 cap).
 *
 * Game goc chi dung 4 anh / thu cung: dang di doi qua lai 2 anh (khung 0 / 1, 3 nhip doi 1 lan), dung yen 1 anh co dinh
 * -> canh "giat cuc", chan dung im ("bi cung khi vay canh hoac di chuyen").
 * Ban moi: may chu co them 12 anh / cap (31000 + cap * 12 + khung): du 1 nhip dap canh + chan phi + bom duoi bay, lap lien
 * mach. gr.a(...) / fa.a(...) goi fx.b(ma anh) -> truoc do ThuMuot.anh(ma, thu) doi sang khung theo THOI GIAN (khong theo
 * nhip game): dung yen 1 nhip canh / giay, dang chay theo chu nhanh hon; moi con 1 pha rieng (khong vo deu tam tap).
 * Chi dung khi da tai du ca 12 khung cua cap do (dang tai / may chu cu khong co anh -> ve 4 anh cu nhu truoc).
 */
public final class ThuMuot {

    static final int ANH0 = 30700, ANH1 = 30760, MUOT0 = 31000, N = 12;
    static final int DUNG = 1000, CHAY = 600;                 // ms / nhip canh

    private static final Hashtable pha = new Hashtable();      // gr -> int[] {pha (phan nghin khung), moc ms, ms / nhip}
    private static final boolean[] du = new boolean[(ANH1 - ANH0) / 4];
    private static final long[] xem = new long[(ANH1 - ANH0) / 4];

    private ThuMuot() {
    }

    // Lan 79: 1000 canh ma 21000..21999, moi canh 6 khung lien nhau (ma anh -32768 + canh * 6 + khung). Game goc chi doi 2 khung luc di ->
    // o day doi du 6 khung theo THOI GIAN (ca luc dung yen). Chi doi khi ca 6 khung da tai xong; chua xong thi ve khung game dinh ve.
    static final int C0 = -32768, C1 = -26768, CN = 6, CANH = 900;
    private static final boolean[] duC = new boolean[(C1 - C0) / CN];
    private static final long[] xemC = new long[(C1 - C0) / CN];
    // Ban 33: dai thu hai cho canh VIP moi (quan tri 05/12: "them 20 cai canh cung tuong tu nhu nay, nhung dep hon, vip hon"): ma anh
    // -26760 .. -26641 = 20 canh x 6 khung (may chu lan 99+). Cung cach doi khung theo thoi gian nhu 1000 canh.
    static final int D0 = -26760, D1 = -26640;
    private static final boolean[] duD = new boolean[(D1 - D0) / CN];
    private static final long[] xemD = new long[(D1 - D0) / CN];

    private static short canh(short id) {
        return canh(id, C0, duC, xemC);
    }

    private static short canh(short id, int C0, boolean[] duC, long[] xemC) {
        int cap = (id - C0) / CN;
        int goc = C0 + cap * CN;
        long nay = System.currentTimeMillis();
        if (!duC[cap]) {
            if (nay - xemC[cap] < 500 && nay >= xemC[cap]) {
                return id;
            }
            xemC[cap] = nay;
            boolean ok = true;
            for (int i = 0; i < CN; i++) {
                f a = fx.b((short) (goc + i));
                if (a == null || a.d == -1 || a.a == null) {
                    ok = false;
                }
            }
            if (!ok) {
                return id;
            }
            duC[cap] = true;
        }
        short moi = (short) (goc + (int) (((nay + cap * 137L) % CANH) * CN / CANH));
        f a = fx.b(moi);
        if (a == null || a.d == -1 || a.a == null) {
            duC[cap] = false;
            xemC[cap] = 0;
            return id;
        }
        return moi;
    }

    /** ma anh game goc dinh ve -> ma anh khung muot (hoac giu nguyen) */
    public static short anh(short id, gr p) {
        try {
            if (id >= C0 && id < C1) {
                return canh(id);
            }
            if (id >= D0 && id < D1) {
                return canh(id, D0, duD, xemD);
            }
            if (id < ANH0 || id >= ANH1) {
                return id;
            }
            int cap = (id - ANH0) >> 2;
            long nay = System.currentTimeMillis();
            int k = khung(p, nay);
            if (!du[cap]) {
                if (nay - xem[cap] < 500 && nay >= xem[cap]) {
                    return id;
                }
                xem[cap] = nay;
                boolean ok = true;
                for (int i = 0; i < N; i++) {                   // fx.b tu xin may chu anh chua co
                    f a = fx.b((short) (MUOT0 + cap * N + i));
                    if (a == null || a.d == -1 || a.a == null) {
                        ok = false;
                    }
                }
                if (!ok) {
                    return id;
                }
                du[cap] = true;
            }
            short moi = (short) (MUOT0 + cap * N + k);
            f a = fx.b(moi);
            if (a == null || a.d == -1 || a.a == null) {        // bo nho dem vua xoa (thu ra khoi man hinh lau): tai lai
                du[cap] = false;
                xem[cap] = 0;
                return id;
            }
            return moi;
        } catch (Throwable e) {
            return id;
        }
    }

    // ---- HIEU UNG "SSS" (app may ve net cao, lan 42 - quan tri: "hieu ung sss vip hon"): quang sang tho theo nhip canh phia
    // sau ngua + bui sao lap lanh roi quanh than; dang chay theo chu thi sao nhieu hon. Chi ve khi dang phat chu ky muot.
    private static final int[] MAU = { 0x9FD8FF, 0xB48CFF, 0xFFA23A };      // ngua trang / den / lua

    private static fa doCua(gr p) {
        try {
            Object o = fx.a(p.r.V);
            if (o instanceof fa) {
                fa f = (fa) o;
                if (f.g >= 2000 && f.c != null && f.c.length > 0 && f.c[0] >= ANH0 && f.c[0] < ANH1 && du[(f.c[0] - ANH0) >> 2]) {
                    return f;
                }
            }
        } catch (Throwable e) {
        }
        return null;
    }

    /** dau gr.a(Graphics): quang sang phia sau */
    public static void truoc(gr p, Graphics g) {
        try {
            if (!HdUi.hd() || p == null || p.r == null || p.r.L) {
                return;
            }
            fa f = doCua(p);
            if (f == null) {
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            int cao = -f.e[0];
            if (cao < 20) {
                return;
            }
            int[] st = (int[]) pha.get(p);
            int k = st == null ? 0 : st[0] / 1000;                    // 0..11: 0 canh gio cao, ~5 canh dap xuong
            int nhip = k <= 5 ? k : N - k;                             // 0..6..0
            int rw = (cao * 46 / 100 + nhip) * s, rh = (cao * 34 / 100 + nhip) * s;
            int x = p.aw * s, y = (p.ax - cao * 52 / 100) * s;
            HdUi.kieu(g, 5, x - rw, y - rh, 2 * rw, 2 * rh, rh, MAU[((f.c[0] - ANH0) >> 2) / 5 % 3]);
        } catch (Throwable e) {
        }
    }

    /** truoc moi return cua gr.a(Graphics): bui sao */
    public static void sau(gr p, Graphics g) {
        try {
            if (!HdUi.hd() || p == null || p.r == null || p.r.L) {
                return;
            }
            fa f = doCua(p);
            if (f == null) {
                return;
            }
            Image sao = HdTrangTri.sao();
            if (sao == null) {
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            int cao = -f.e[0];
            if (cao < 20) {
                return;
            }
            long now = System.currentTimeMillis();
            int so = p.H == 1 ? 9 : 5;
            int rong = cao * 60 / 100;
            for (int i = 0; i < so; i++) {
                int doi = 760 + i * 37;                                 // ms 1 doi sao
                long t = now + i * 211L + (p.hashCode() & 0x3ff);
                int tuoi = (int) (t % doi);
                if (tuoi > doi * 62 / 100) {
                    continue;                                           // nua sau doi: tat
                }
                int r = (int) ((t / doi) * 7919L + i * 104729L) & 0x7FFFFFFF;
                int px = (r % (2 * rong + 1)) - rong;
                int py = (r >> 9) % (cao * 85 / 100 + 1);
                int roi = tuoi * 9 / doi;                               // roi xuong dan
                g.drawImage(sao, (p.aw + px) * s, (p.ax - cao + py + roi) * s, Graphics.VCENTER | Graphics.HCENTER);
            }
        } catch (Throwable e) {
        }
    }

    private static int khung(gr p, long nay) {
        if (p == null) {
            return (int) ((nay % DUNG) * N / DUNG);
        }
        int t = (int) (nay & 0x3fffffffL);
        int muon = p.H == 1 ? CHAY : DUNG;
        int[] s = (int[]) pha.get(p);
        if (s == null) {
            if (pha.size() > 80) {
                pha.clear();
            }
            s = new int[] { (p.hashCode() & 0x7fff) % (N * 1000), t, muon };
            pha.put(p, s);
        }
        int dt = t - s[1];
        if (dt < 0 || dt > 400) {
            dt = 60;
        }
        s[1] = t;
        if (dt > 0) {
            int d = muon - s[2];                                // doi toc do tu tu: khong giat luc dung <-> chay
            s[2] += d > 40 ? 40 : d < -40 ? -40 : d;
            s[0] = (s[0] + dt * N * 1000 / s[2]) % (N * 1000);
        }
        return s[0] / 1000;
    }
}
