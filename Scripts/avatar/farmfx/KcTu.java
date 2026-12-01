/**
 * Kim Cuong: TU CHOI (quan tri 01/12: "kim cuong co auto choi"). Bat bang nut "Tu choi" o hang nut tren (app may ve net cao).
 * Den luot minh, ban dang ranh -> cho ~0,9 giay roi tu chon 1 nuoc doi ngoc an duoc (uu tien hang dai nhat) va di bang DUNG
 * duong cua nguoi choi tu vuot ngoc (ek.h = o di, ek.V = o den, ek.u()) - phan gui lenh / an ngoc phia sau game goc lo het.
 * Tat khi roi ban hoac bam lai nut.
 */
public final class KcTu {

    public static boolean bat;
    private static long luc;
    private static ek ban;

    private KcTu() {
    }

    /** cuoi ek.e(): ban doc cua app net cao - ban ngoc nam duoi hang nut tren (MENU, chat, phim ao, Tu choi), khong bi nut che */
    public static void xep(ek o) {
        try {
            if (HdUi.hd() && main.a.m < 400 && main.a.q > 300 && o.f < 40) {
                o.f = 40;
            }
        } catch (Throwable e) {
        }
    }

    /** dau ek.l() (moi nhip) */
    public static void nhip(ek o) {
        try {
            if (o != ban) {
                ban = o;
                bat = false;                    // ban moi: mac dinh tat
                luc = 0;
            }
            if (!bat) {
                return;
            }
            boolean luotMinh = o.B == main.GameMidlet.i.w && o.ad == o.R && o.ad != kx.E && !o.P && !o.Q && o.h == -1 && main.a.A == null;
            if (!luotMinh) {
                luc = 0;
                return;
            }
            long nay = System.currentTimeMillis();
            if (luc == 0) {
                luc = nay + 900;
                return;
            }
            if (nay < luc) {
                return;
            }
            int[] n = chon(o);
            if (n == null) {
                luc = nay + 1500;               // khong co nuoc: game goc tu xin ban moi
                return;
            }
            luc = nay + 2500;
            o.aC = false;
            o.h = n[0];
            o.V = n[1];
            o.u();
        } catch (Throwable e) {
            luc = 0;
        }
    }

    /** tim nuoc doi 2 o ke nhau tao hang >= 3; diem = so o an duoc (hang dai hon thi hon) */
    private static int[] chon(ek o) {
        int[] t = new int[64];
        for (int i = 0; i < 64; i++) {
            dn d = o.d[i / 8][i % 8];
            t[i] = d == null ? -2 : d.j;
        }
        int tot = 0, a0 = -1, b0 = -1;
        for (int a = 0; a < 64; a++) {
            for (int k = 0; k < 2; k++) {
                int b = k == 0 ? a + 1 : a + 8;
                if (b >= 64 || (k == 0 && a % 8 == 7) || t[a] == -2 || t[b] == -2 || t[a] == t[b]) {
                    continue;
                }
                int x = t[a];
                t[a] = t[b];
                t[b] = x;
                int d = hang(t, a) + hang(t, b);
                x = t[a];
                t[a] = t[b];
                t[b] = x;
                if (d > tot || (d == tot && d > 0 && ((a * 31 + System.currentTimeMillis()) & 3) == 0)) {
                    tot = d;
                    a0 = a;
                    b0 = b;
                }
            }
        }
        return tot > 0 ? new int[] { a0, b0 } : null;
    }

    /** so o trong cac hang (ngang + doc) >= 3 di qua o i */
    private static int hang(int[] t, int i) {
        int v = t[i], r = i / 8, c = i % 8, n = 0;
        int l = c, p = c;
        while (l > 0 && t[r * 8 + l - 1] == v) {
            l--;
        }
        while (p < 7 && t[r * 8 + p + 1] == v) {
            p++;
        }
        if (p - l + 1 >= 3) {
            n += p - l + 1;
        }
        int u = r, d = r;
        while (u > 0 && t[(u - 1) * 8 + c] == v) {
            u--;
        }
        while (d < 7 && t[(d + 1) * 8 + c] == v) {
            d++;
        }
        if (d - u + 1 >= 3) {
            n += d - u + 1;
        }
        return n;
    }
}
