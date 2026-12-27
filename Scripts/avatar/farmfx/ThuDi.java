import java.io.DataInputStream;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/**
 * Ban 77 - PET DI THEO CHU (quan tri 28/12: "cho no chay bt o duoi day", "dung co cung nhu khuc go", "all pet k dc bao h che truoc nguoi hoac chay che nguoi nhan vat chu nhan").
 * Thay phan di chuyen cua game goc (gr.b): game goc cho pet dung cach chu 10 - 26 diem, lang thang ngang qua mat chu, cung hang y nen luc ve truoc luc ve sau.
 *  - Cho dung: sau lung chu, cach nua nguoi + nua than pet; hang sau chu 2 diem. Chu quay lai di nguoc thi pet dung cho chu di qua roi moi chay theo, khong dam ngang qua nguoi.
 *  - Toc do theo chu (tre khoang 12 diem), chu dung thi chay cham dan roi dung. Khung chay tinh theo QUANG DUONG da di nen ban chan khong truot tren dat.
 *  - Ve: pet nao dang de len mot nguoi (chu hay bat cu ai) thi ve TRUOC nguoi do -> khong bao gio che nguoi.
 * May chu lan 306+ gui bang S_DI (119 / 116): ma mon -> quang duong 1 vong chay x 10, kieu (0 chay bang chan, 1 bay, 2 boi), nua be ngang than. Pet khong co trong bang: lay be ngang hinh.
 * Chay o moi ban (app, may Java) ; loi bat ky thi tra ve false = dung ham goc.
 */
final class ThuDi {
    private static final Hashtable bang = new Hashtable();      // Integer ma mon -> int[] {sai x 10, kieu, nua than}
    private static final Hashtable tt = new Hashtable();        // gr -> int[] trang thai
    private static final int X = 0, Y = 1, CX = 2, CY = 3, BEN = 4, DOI = 5, DI = 6, PHA = 7, NGHI = 8, THEM = 9, LAN = 10, MON = 11, V0 = 12, SO = 13;
    private static final int NGUOI = 14, HO = 5;                // nua be ngang nguoi, khe ho giua nguoi va pet
    private static int lan;

    private ThuDi() {
    }

    static void tin(DataInputStream d) {
        try {
            if (d.readByte() != 0) {
                bang.clear();
            }
            int n = d.readShort();
            for (int i = 0; i < n; i++) {
                Integer k = new Integer(d.readShort());
                int[] x = new int[3];
                x[0] = d.readShort();
                x[1] = d.readByte();
                x[2] = d.readByte();
                bang.put(k, x);
            }
        } catch (Throwable e) {
        }
    }

    private static int can(int v) {
        if (v <= 0) {
            return 0;
        }
        int r = v, t = (v + 1) >> 1;
        while (t < r) {
            r = t;
            t = (t + v / t) >> 1;
        }
        return r;
    }

    /** nua be ngang than pet (diem game) */
    private static int nua(gr p, int[] b) {
        if (b != null) {
            return b[2];
        }
        try {
            fa a = (fa) fx.a(p.r.V);
            f h = AnhRong.lay(a, 3, p);
            if (h != null && h.d != -1 && h.b > 0) {
                int w = h.b / 2;                                // hinh thuong co le trong suot quanh than
                return w < 8 ? 8 : w > 34 ? 34 : w;
            }
        } catch (Throwable e) {
        }
        return 16;
    }

    private static boolean di(int x, int y) {
        return x >= 6 && x <= ir.e * ir.i - 6 && ir.c(x, y) == 80;
    }

    /** x cho dung canh chu, ben ben (-1 trai / 1 phai) ; khong co cho thi gan lai dan ; -1 = ben nay khong dung duoc */
    private static int cho(int x, int y, int ben, int xa) {
        for (int k = xa; k >= xa / 2; k -= 6) {
            if (di(x + ben * k, y)) {
                return x + ben * k;
            }
        }
        return -1;
    }

    /** 1 nhip logic cua pet (dau gr.b) ; true = da xu ly */
    public static boolean nhip(gr p) {
        try {
            hn c = p.r;
            if (c == null) {
                return false;
            }
            int ox = c.aw, oy = c.ax;
            int[] b = (int[]) bang.get(new Integer(c.V));
            int[] s = (int[]) tt.get(p);
            boolean moi = s == null || s[MON] != c.V;
            if (moi) {
                don();
                s = new int[SO];
                s[MON] = c.V;
                s[BEN] = c.K == 0 ? -1 : 1;
                s[CX] = ox;
                s[CY] = oy;
                s[NGHI] = 60 + HdDi.ngauNhien(120);
                tt.put(p, s);
            }
            s[LAN] = lan;
            int vx = ox - s[CX], vy = oy - s[CY];
            s[CX] = ox;
            s[CY] = oy;
            boolean nhay = moi || vx > 40 || vx < -40 || vy > 40 || vy < -40;
            boolean chuDi = !nhay && (vx != 0 || vy != 0);
            int v = nhay ? 0 : can(vx * vx + vy * vy);
            s[V0] = chuDi ? v : 0;
            // ---- ben nao cua chu: sau lung. Chi doi ben khi chu DI han ve phia do (dung quay mat thi pet o yen)
            int lung = c.K == 0 ? -1 : 1;
            if (lung != s[BEN] && vx * lung < 0) {
                if (++s[DOI] > 5) {
                    s[BEN] = lung;
                    s[DOI] = 0;
                }
            } else if (lung == s[BEN]) {
                s[DOI] = 0;
            }
            int xa = NGUOI + HO + nua(p, b) + s[THEM], ty = oy - 2;
            int tx = cho(ox, oy, s[BEN], xa);
            if (tx < 0) {
                int t2 = cho(ox, oy, -s[BEN], xa);
                if (t2 >= 0 && !chuDi) {
                    s[BEN] = -s[BEN];
                }
                tx = t2 >= 0 ? t2 : ox + s[BEN] * 8;
            }
            if (nhay) {
                s[X] = tx * 16;
                s[Y] = ty * 16;
                s[DI] = 0;
                dat(p, s, c.K, false);
                return true;
            }
            int ex = tx * 16 - s[X], ey = ty * 16 - s[Y];
            int px = s[X] >> 4;
            boolean cho = vx != 0 && ((s[X] - ox * 16) * vx > 0 || (ex > 0) != (vx > 0) && (ex > 16 || ex < -16));   // chu dang tien lai phia pet (hoac pet dang qua sat): dung doi, khong chay lui
            if (cho) {
                ex = 0;
                if (ey < 96 && ey > -96) {
                    ey = 0;
                }
            }
            int d = can(ex * ex + ey * ey);                     // 1/16 diem
            int g;                                              // toc do nhip nay (1/16 diem)
            if (s[DI] == 0 && d <= (chuDi ? 6 : 10) * 16) {
                g = 0;
            } else if (chuDi) {
                g = v * 16 + (d - 12 * 16) / 6;
                if (g > (v + 5) * 16) {
                    g = (v + 5) * 16;
                }
                if (g < 0) {
                    g = 0;
                }
            } else {
                g = d / 4;
                g = g < 32 ? 32 : g > 8 * 16 ? 8 * 16 : g;
            }
            if (d > 200 * 16) {
                g = Math.max(g, 9 * 16);
            }
            if (g > d) {
                g = d;
            }
            if (g > 0) {
                s[X] += ex * g / d;
                s[Y] += ey * g / d;
            }
            boolean dangDi = g >= 12;
            byte k = p.K;
            if (dangDi) {
                int nx = (s[X] >> 4) - px;
                if (!cho && nx != 0 && Math.abs(ex) * 3 > Math.abs(ey)) {
                    k = nx > 0 ? (byte) 0 : gx.J;
                } else if (!cho && chuDi) {
                    k = c.K;
                }
                int sai = b == null ? 420 : b[0];               // diem game x 10 ; g la 1/16 diem -> phan nghin vong
                s[PHA] = (s[PHA] + g * 10 * 1000 / 16 / sai) % 1000;
                s[NGHI] = 60 + HdDi.ngauNhien(120);
            }
            if (cho || !dangDi && s[DI] != 0) {                 // chu dang di toi, hoac vua toi noi: nhin ve phia chu (chu xoay nguoi tai cho thi pet khong lat qua lat lai)
                k = ox * 16 >= s[X] ? (byte) 0 : gx.J;
            }
            s[DI] = dangDi ? 1 : 0;
            if (!dangDi && !chuDi && --s[NGHI] <= 0) {          // dung lau: doi cho mot chut (chi RA XA chu, khong bao gio lai gan)
                s[NGHI] = 90 + HdDi.ngauNhien(160);
                s[THEM] = b == null ? HdDi.ngauNhien(14) : 0;
                if (b == null && HdDi.ngauNhien(3) == 0) {
                    k = k == 0 ? gx.J : (byte) 0;
                }
            }
            dat(p, s, k, dangDi);
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    private static void dat(gr p, int[] s, byte k, boolean di) {
        p.aw = p.C = s[X] + 8 >> 4;
        p.ax = p.D = s[Y] + 8 >> 4;
        p.K = k;
        p.R = 0;
        if (main.a.l % (3 - p.Q) == 0) {
            p.y++;
        }
        if (p.y >= 12) {
            p.y = 0;
        }
        if (di) {
            p.H = 1;
        } else if (p.T) {
            p.H = 2;                                            // con bay: doi 2 tu the dap canh
        } else if (p.H == 1 || p.y == 0) {
            p.H = (byte) (HdDi.ngauNhien(5) == 2 ? 2 : 0);      // pet it khung: thinh thoang cu dong nhu game goc
        }
    }

    /** quet trang thai cua pet da roi khoi khu */
    private static void don() {
        if (tt.size() < 60) {
            return;
        }
        Vector bo = new Vector();
        Enumeration e = tt.keys();
        while (e.hasMoreElements()) {
            Object k = e.nextElement();
            if (lan - ((int[]) tt.get(k))[LAN] > 200) {
                bo.addElement(k);
            }
        }
        for (int i = 0; i < bo.size(); i++) {
            tt.remove(bo.elementAt(i));
        }
        if (tt.size() > 400) {
            tt.clear();
        }
    }

    /** khung hinh cua pet dang di ; null = ve nhu thuong */
    static f hinh(Integer k, gr p) {
        if (p.H != 1) {
            return null;
        }
        int[] s = (int[]) tt.get(p), b = (int[]) bang.get(k);
        return s == null ? null : AnhRong.khungDi(k, b != null && b[1] == 0 ? s[PHA] : -1);
    }

    // ------------------------------------------------------------------ thu tu ve: pet khong bao gio nam tren nguoi
    private static gr[] pet = new gr[16];
    private static boolean[] daVe = new boolean[16];
    private static int soPet;

    /** dau ir.d(Graphics): khung hinh moi */
    public static void dauKhung() {
        soPet = 0;
        try {
            lan++;
            Vector m = ir.m;
            int n = m == null ? 0 : m.size();
            for (int i = 0; i < n; i++) {
                Object o = m.elementAt(i);
                if (o instanceof gr) {
                    if (soPet == pet.length) {
                        gr[] a = new gr[soPet * 2];
                        boolean[] c = new boolean[soPet * 2];
                        System.arraycopy(pet, 0, a, 0, soPet);
                        System.arraycopy(daVe, 0, c, 0, soPet);
                        pet = a;
                        daVe = c;
                    }
                    pet[soPet] = (gr) o;
                    daVe[soPet++] = false;
                }
            }
        } catch (Throwable e) {
        }
    }

    /** dau HdUi.veDong: true = con pet nay da ve roi (nam sau mot nguoi), bo qua luot cua no */
    static boolean truocKhiVe(js o, Graphics g) {
        if (soPet == 0) {
            return false;
        }
        if (o instanceof gr) {
            for (int i = 0; i < soPet; i++) {
                if (pet[i] == o) {
                    if (daVe[i]) {
                        return true;
                    }
                    daVe[i] = true;
                    return false;
                }
            }
            return false;
        }
        if (!(o instanceof hn)) {
            return false;
        }
        for (int i = 0; i < soPet; i++) {
            gr p = pet[i];
            if (daVe[i] || p == null || p.r == null) {
                continue;
            }
            int[] b = (int[]) bang.get(new Integer(p.r.V));
            int w = (b == null ? 22 : b[2] + 8) + 16, dx = p.aw - o.aw, dy = p.ax - o.ax;
            if (p.r == o || dx < w && dx > -w && dy >= 0 && dy < 66) {     // nguoi dung phia sau (cao hon tren man) toi 66 diem van bi than pet cham toi
                daVe[i] = true;
                HdUi.veDong0(p, g);
            }
        }
        return false;
    }
}
