import java.io.DataInputStream;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/**
 * PET SONG DONG (ban 85, viet lai phan di chuyen cua ban 77 theo y quan tri 29/12: "all pet no hoi bi do, lam cho no linh hoat tu do", "di chuyen tu do, di chuyen nhieu hon",
 * "khong che nguoi la hop ly roi, nhung no phai di chuyen nhieu hon, co mot vai con pet con ruc sau dit").
 *  - Chu DI: pet khong bam sau lung nua. Cu 1 - 3 giay lai doi cho: chay sau, vot len truoc, tut lai roi phong theo, lech hang tren / duoi ; luc nao cung cach than chu mot khoang.
 *  - Chu DUNG: chay choi gan nhu lien tuc quanh chu: phong qua phong lai, luon vong quanh chu, duoi pet khac, nhay cang ; nghi rat ngan.
 *  - Duong di cong mem (co van toc, re dan), toi noi thi phanh lai. Khung chay tinh theo QUANG DUONG nen ban chan khong truot tren dat.
 *  - Dang luc ve (dang, uon, nhay): nhun khi chay, nghieng nguoi theo da, tho phap phong, uon theo gio -> con pet cu chi co 1 - 2 hinh cung song dong. May ve C lam (Graphics 0x54 / 0x55) ;
 *    do hoa thuong va may Java chi co phan nhay (doi do cao luc ve).
 *  - Ve: pet nao dang de len mot nguoi (chu hay bat cu ai) thi ve TRUOC nguoi do -> khong bao gio che nguoi.
 * May chu lan 306+ gui bang S_DI (119 / 116): ma mon -> quang duong 1 vong chay x 10, kieu (0 chay bang chan, 1 bay, 2 boi), nua be ngang than. Pet khong co trong bang: lay be ngang hinh.
 * Loi bat ky thi tra ve false = dung ham goc. May chu tat duoc phan chay choi (bit 2 cua byte dau goi S_DI): pet dung canh chu nhu cu.
 */
final class ThuDi {
    private static final Hashtable bang = new Hashtable();      // Integer ma mon -> int[] {sai x 10, kieu, nua than}
    private static final Hashtable tt = new Hashtable();        // gr -> int[] trang thai
    private static final Hashtable ban = new Hashtable();       // gr -> gr dang duoi
    private static final int X = 0, Y = 1, CX = 2, CY = 3, MON = 4, LAN = 5, VX = 6, VY = 7, KI = 8, TX = 9, TY = 10, TD = 11, DEM = 12, GOC = 13, RX = 14, RY = 15, CH = 16, NGHI = 17, PHA = 18, DI = 19,
        NG = 20, NGV = 21, N0 = 22, NN = 23, HX = 24, OX = 25, OY = 26, DK = 27, YEN = 28, QUA = 29, CAO = 30, SO = 31;
    private static final int K_NGHI = 0, K_CHAY = 1, K_VONG = 2, K_DUOI = 3;
    private static final int NGUOI = 14, HO = 9;                // nua be ngang nguoi, khe ho giua nguoi va pet
    private static final int HOP = 420;                         // ms 1 cu nhay
    private static final int VUOT = 46;                         // vat can hep hon chung nay (bui hoa, ghe) thi pet phong toi nhay qua
    private static int lan;
    private static boolean chayChoi = true;

    private ThuDi() {
    }

    static void tin(DataInputStream d) {
        try {
            int dau = d.readByte();
            if (dau != 0) {
                bang.clear();
                chayChoi = (dau & 2) == 0;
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

    /** 1 nhip logic (50 ms) cua pet (dau gr.b) ; true = da xu ly */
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
                s[CX] = ox;
                s[CY] = oy;
                s[HX] = c.K == 0 ? 1 : -1;
                tt.put(p, s);
            }
            s[LAN] = lan;
            int vx = ox - s[CX], vy = oy - s[CY], xa = NGUOI + HO + nua(p, b);
            s[CX] = ox;
            s[CY] = oy;
            if (moi || vx > 40 || vx < -40 || vy > 40 || vy < -40) {        // vua hien ra / chu vua chuyen cho: dung canh chu
                int ben = c.K == 0 ? -1 : 1, x = cho(ox, oy, ben, xa + 12);
                if (x < 0) {
                    x = cho(ox, oy, -ben, xa + 12);
                }
                s[X] = (x < 0 ? ox + ben * 8 : x) * 16;
                s[Y] = (oy - 2) * 16;
                s[VX] = s[VY] = s[DI] = s[YEN] = s[DK] = 0;
                s[KI] = K_NGHI;
                s[NGHI] = 4 + HdDi.ngauNhien(16);
                dat(p, s, c.K, false);
                return true;
            }
            if (vx != 0 || vy != 0) {
                if (vx != 0) {
                    s[HX] = vx > 0 ? 1 : -1;
                }
                if (s[YEN] > 0) {
                    s[DK] = 0;
                }
                s[YEN] = 0;
                theo(s, ox, oy, vx, vy, xa);
            } else {
                if (++s[YEN] > 9000) {
                    s[YEN] = 100;
                }
                if (s[YEN] == 1) {
                    s[KI] = K_NGHI;
                    s[NGHI] = HdDi.ngauNhien(8);                // chu vua dung: chay tiep luon hoac nghi chut
                }
                if (chayChoi) {
                    choi(p, s, ox, oy, xa);
                } else {                                        // quan tri tat chay choi: ve dung canh chu
                    int x = cho(ox, oy, -s[HX], xa), dx, dy;
                    x = x < 0 ? ox - s[HX] * 8 : x;
                    dx = x * 16 - s[X];
                    dy = (oy - 2) * 16 - s[Y];
                    lai(s, dx / 4, dy / 4, 8 * 16, 8);
                }
            }
            buoc(p, s, b, vx != 0 || vy != 0, c.K);
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    /** chu dang di: cho muon toi so voi chu (OX theo huong di cua chu: am = sau, duong = truoc) doi lien tuc */
    private static void theo(int[] s, int ox, int oy, int vx, int vy, int xa) {
        if (--s[DK] <= 0) {
            int r = HdDi.ngauNhien(100);
            s[DK] = 18 + HdDi.ngauNhien(46);
            s[OX] = r < 42 ? -(xa + 4 + HdDi.ngauNhien(26)) : r < 78 ? xa + 12 + HdDi.ngauNhien(44) : -(xa + 40 + HdDi.ngauNhien(44));
            s[OY] = HdDi.ngauNhien(34) - 18;
            if (HdDi.ngauNhien(5) == 0) {
                cang(s, 1);
            }
        }
        int h = s[HX], x = ox + h * s[OX], y = oy + s[OY];
        if (!di(x, y)) {
            y = oy - 2;
            if (!di(x, y)) {
                int ben = s[OX] < 0 ? -h : h;
                x = cho(ox, oy, ben, xa);
                if (x < 0) {
                    x = cho(ox, oy, -ben, xa);
                }
                if (x < 0) {
                    x = ox - h * 8;
                }
            }
        }
        int dx = x * 16 - s[X], dy = y * 16 - s[Y], v = can(vx * vx + vy * vy);
        lai(s, vx * 16 + dx / 6, vy * 16 + dy / 6, (v + (dx > 3000 || dx < -3000 || dy > 2400 || dy < -2400 ? 16 : 8)) * 16, 6);
    }

    /** re dan ve van toc (wx, wy) (1/16 diem / nhip), khong vuot qua toi da ; k / 16 = do nhay */
    private static void lai(int[] s, int wx, int wy, int toiDa, int k) {
        while (wx > 4000 || wx < -4000 || wy > 4000 || wy < -4000) {
            wx /= 2;
            wy /= 2;
        }
        int w = can(wx * wx + wy * wy);
        if (w > toiDa) {
            wx = wx * toiDa / w;
            wy = wy * toiDa / w;
        }
        s[VX] += (wx - s[VX]) * k / 16;
        s[VY] += (wy - s[VY]) * k / 16;
    }

    /** chu dang dung yen: chay choi */
    private static void choi(gr p, int[] s, int ox, int oy, int xa) {
        if (s[KI] == K_NGHI) {
            s[VX] = s[VX] * 9 / 16;
            s[VY] = s[VY] * 9 / 16;
            if (--s[NGHI] <= 0) {
                chon(p, s, ox, oy, xa);
            }
            return;
        }
        if (--s[DEM] <= 0) {
            toi(p, s, ox, oy, xa);
            return;
        }
        if (s[KI] == K_DUOI) {
            gr q = (gr) ban.get(p);
            if (q == null || q.r == null || q.aw - ox > 190 || ox - q.aw > 190) {
                toi(p, s, ox, oy, xa);
                return;
            }
            s[TX] = (q.aw + (s[X] < q.aw * 16 ? -22 : 22)) * 16;
            s[TY] = (q.ax + 2) * 16;
        }
        int dx = s[TX] - s[X], dy = s[TY] - s[Y], d = can(dx * dx + dy * dy), g = s[TD];
        if (s[KI] == K_VONG) {
            if (d < 30 * 16) {
                s[GOC] = s[GOC] + s[CH] * 3 & 63;
                int x = ox + VaoKhu.SIN[s[GOC] + 16 & 63] * s[RX] / 1024, y = oy - 4 + VaoKhu.SIN[s[GOC]] * s[RY] / 1024;
                s[TX] = x * 16;
                s[TY] = y * 16;
            }
            if (d == 0) {
                d = 1;
            }
            lai(s, dx * g / d, dy * g / d, g, 7);
            return;
        }
        if (d < g || d < 40) {
            toi(p, s, ox, oy, xa);
            return;
        }
        if (d < g * 4) {
            g = d / 4;
            g = g < 28 ? 28 : g;                                // cham dan khi toi noi
        }
        lai(s, dx * g / d, dy * g / d, g, 5);
    }

    /** vua toi noi: phan nua chay tiep luon, con lai nghi chut ; doi khi nhay cang */
    private static void toi(gr p, int[] s, int ox, int oy, int xa) {
        int r = HdDi.ngauNhien(100);
        ban.remove(p);
        if (r < 46) {
            chon(p, s, ox, oy, xa);
            return;
        }
        s[KI] = K_NGHI;
        s[NGHI] = r < 84 ? 5 + HdDi.ngauNhien(16) : 26 + HdDi.ngauNhien(44);
        if (HdDi.ngauNhien(3) == 0) {
            cang(s, 1 + HdDi.ngauNhien(3));
        }
        if (HdDi.ngauNhien(5) < 2) {
            p.K = ox * 16 >= s[X] ? (byte) 0 : gx.J;            // ngoanh ve phia chu
        }
    }

    /** chon tro choi ke tiep. Khong co cho nao chay duoc (phong chat): nghi, lau lau thu lai */
    private static void chon(gr p, int[] s, int ox, int oy, int xa) {
        int px = s[X] >> 4, py = s[Y] >> 4;
        for (int i = 0; i < 9; i++) {
            int r = HdDi.ngauNhien(100), t = HdDi.ngauNhien(100);
            int nhanh = t < 40 ? 112 + HdDi.ngauNhien(40) : t < 80 ? 74 + HdDi.ngauNhien(30) : 44 + HdDi.ngauNhien(20);          // 1/16 diem moi nhip
            if (r < 8) {
                cang(s, 2 + HdDi.ngauNhien(2));
                s[KI] = K_NGHI;
                s[NGHI] = s[NN] * 9 + 3;
                return;
            }
            if (r < 30) {                                       // luon vong quanh chu
                int rx = xa + 12 + HdDi.ngauNhien(34), ry = 13 + HdDi.ngauNhien(12);
                if (!vongDuoc(ox, oy - 4, rx, ry) || thong(px, py, px < ox ? ox - rx : ox + rx, oy - 4) == 0) {
                    continue;
                }
                s[QUA] = 1;
                s[RX] = rx;
                s[RY] = ry;
                s[CH] = HdDi.ngauNhien(2) == 0 ? 1 : -1;
                s[GOC] = px < ox ? 32 : 0;
                s[TX] = (px < ox ? ox - rx : ox + rx) * 16;
                s[TY] = (oy - 4) * 16;
                s[TD] = 84 + HdDi.ngauNhien(44);
                s[DEM] = 46 + HdDi.ngauNhien(70);
                s[KI] = K_VONG;
                return;
            }
            if (r < 44) {                                       // duoi pet khac dang o gan
                gr q = null;
                for (int j = 0, k = soPet == 0 ? 0 : HdDi.ngauNhien(soPet); j < soPet && q == null; j++) {
                    gr e = pet[(j + k) % soPet];
                    if (e != null && e != p && e.r != null && !e.r.L && e.aw - ox < 150 && ox - e.aw < 150 && e.ax - oy < 46 && oy - e.ax < 46 && thong(px, py, e.aw, e.ax) != 0) {
                        q = e;
                    }
                }
                if (q == null) {
                    continue;
                }
                ban.put(p, q);
                s[QUA] = 1;
                s[TD] = 100 + HdDi.ngauNhien(44);
                s[DEM] = 40 + HdDi.ngauNhien(60);
                s[KI] = K_DUOI;
                return;
            }
            int x = ox + (HdDi.ngauNhien(2) == 0 ? -1 : 1) * (xa + HdDi.ngauNhien(118)), y = oy - 34 + HdDi.ngauNhien(62);
            int duong = x - px < 34 && px - x < 34 ? 0 : thong(px, py, x, y);
            if (duong == 0) {
                continue;
            }
            s[QUA] = duong - 1;
            if (duong == 2 && nhanh < 108) {
                nhanh = 108;                                    // co vat can thap tren duong: lay da phong qua
            }
            s[TX] = x * 16;
            s[TY] = y * 16;
            s[TD] = nhanh;
            s[DEM] = 90;
            s[KI] = K_CHAY;
            return;
        }
        s[KI] = K_NGHI;
        s[NGHI] = 16 + HdDi.ngauNhien(40);
        if (HdDi.ngauNhien(2) == 0) {
            cang(s, 1 + HdDi.ngauNhien(2));
        }
    }

    /** nhay cang n cai */
    private static void cang(int[] s, int n) {
        s[N0] = (int) System.currentTimeMillis();
        s[NN] = n;
        s[CAO] = 0;
    }

    /** dat pet toi cho moi theo van toc ; dung vat can thi truot theo canh, ket thi doi tro choi */
    private static void buoc(gr p, int[] s, int[] b, boolean chuDi, byte kc) {
        int nx = s[X] + s[VX], ny = s[Y] + s[VY];
        if (di(s[X] >> 4, s[Y] >> 4) && !di(nx >> 4, ny >> 4)) {
            if (chuDi || s[QUA] != 0) {
                if (cangLuc(s, System.currentTimeMillis()) < 0) {
                    cang(s, 1);
                    s[CAO] = 26;                                // nhay qua vat can: cao hon
                }
            } else if (di(nx >> 4, s[Y] >> 4)) {
                ny = s[Y];
                s[VY] = 0;
            } else if (di(s[X] >> 4, ny >> 4)) {
                nx = s[X];
                s[VX] = 0;
            } else {
                nx = s[X];
                ny = s[Y];
                s[VX] = s[VY] = 0;
                s[KI] = K_NGHI;
                s[NGHI] = 3;
            }
        }
        s[X] = nx;
        s[Y] = ny;
        int v = can(s[VX] * s[VX] + s[VY] * s[VY]);
        boolean dangDi = v >= (s[DI] != 0 ? 9 : 14);
        byte k = p.K;
        if (dangDi) {
            if (s[VX] > 12 || s[VX] < -12) {
                k = s[VX] > 0 ? (byte) 0 : gx.J;
            }
            s[PHA] = (s[PHA] + v * 10 * 1000 / 16 / (b == null ? 420 : b[0])) % 1000;
        }
        s[DI] = dangDi ? 1 : 0;
        dat(p, s, k, dangDi);
    }

    /** duong thang tu (x, y) toi (u, v): 0 khong di duoc, 1 trong, 2 co vat can hep (nhay qua) ; dich phai la cho trong */
    private static int thong(int x, int y, int u, int v) {
        int dx = u - x, dy = v - y, n = ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy)) / 8 + 1, vuong = 0, kq = 1, buoc = Math.max(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy) / n + 1;
        if (!di(u, v)) {
            return 0;
        }
        for (int i = 1; i <= n; i++) {
            if (di(x + dx * i / n, y + dy * i / n)) {
                vuong = 0;
            } else {
                kq = 2;
                vuong += buoc;
                if (vuong > VUOT) {
                    return 0;
                }
            }
        }
        return kq;
    }

    /** vong quanh (x, y) chay duoc khong: 12 diem tren vong, khong qua 1 diem lien tiep bi vuong, ca vong khong qua 3 */
    private static boolean vongDuoc(int x, int y, int rx, int ry) {
        int vuong = 0;
        boolean truoc = false;
        for (int i = 0; i <= 12; i++) {
            int a = i * 64 / 12;
            boolean ok = di(x + VaoKhu.SIN[a + 16 & 63] * rx / 1024, y + VaoKhu.SIN[a & 63] * ry / 1024);
            if (!ok && (truoc || ++vuong > 3)) {
                return false;
            }
            truoc = !ok;
        }
        return true;
    }

    private static void dat(gr p, int[] s, byte k, boolean di) {
        p.aw = p.C = s[X] + 8 >> 4;
        p.ax = p.D = s[Y] + 8 >> 4;
        p.K = k;
        p.R = 0;
        int dich = s[VX] * 2;                                   // nghieng nguoi theo da chay, co do dan hoi (phanh gap thi chui toi roi bat lai)
        s[NGV] = (s[NGV] + ((dich - s[NG]) * 6 >> 4)) * 11 >> 4;
        s[NG] += s[NGV];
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

    // ------------------------------------------------------------------ dang luc ve (theo dong ho, muot theo man hinh, khong theo nhip logic)
    /** hinh sin: ms, chu ky ms -> -1024 .. 1024 */
    private static int sin(long ms, int chuKy) {
        int q = (int) (ms % chuKy) * 1024 / chuKy, i = q >> 4, f = q & 15;
        return (VaoKhu.SIN[i & 63] * (16 - f) + VaoKhu.SIN[i + 1 & 63] * f) / 16;
    }

    /** do cao cu nhay cang luc nay (1/4 diem) ; -1 = khong nhay */
    private static int cangLuc(int[] s, long nay) {
        int t = (int) nay - s[N0];
        if (s[NN] <= 0 || t < 0 || t >= s[NN] * HOP) {
            return -1;
        }
        t = t % HOP - 70;                                       // 70 ms dau nen nguoi lay da
        return t <= 0 ? 0 : (int) (4L * (52 + s[CAO]) * t * (HOP - 70 - t) / ((HOP - 70) * (HOP - 70)));
    }

    private static boolean bay(gr p, int[] b) {
        return p.T || b != null && b[1] != 0;
    }

    /** goi 0x54 cua may ve: nhay (1/4 diem) << 16 | co - vuon (1/4 %) << 8 | nghieng (.5 %) */
    static int dang(gr p) {
        try {
            int[] s = (int[]) tt.get(p);
            if (s == null || p.r == null || p.r.L) {
                return 0;
            }
            long nay = System.currentTimeMillis();
            int[] b = (int[]) bang.get(new Integer(s[MON]));
            int le = (p.hashCode() & 0x3FF) * 7, nhay = cangLuc(s, nay), co = 0, ngh = s[NG] >> 4;
            if (nhay >= 0) {
                int t = ((int) nay - s[N0]) % HOP;
                co = t < 70 ? -40 * (35 - Math.abs(t - 35)) / 35 : nhay < 30 ? 22 : 8;
            } else if (bay(p, b)) {
                nhay = 9 + 9 * sin(nay + le, 1500) / 1024;
            } else if (s[DI] != 0) {
                nhay = 0;
                if (b == null) {                                // pet cu it hinh: nhun nhay theo quang duong (2 nhip 1 vong)
                    int f = s[PHA] * 2 % 1000, d = Math.min(f, 1000 - f);
                    nhay = 4 * 26 * f / 1000 * (1000 - f) / 1000;
                    co = d < 170 ? -34 * (170 - d) / 170 : 12;
                }
            } else {
                nhay = 0;
                co = (b == null ? 11 : 4) * sin(nay + le, 1900) / 1024;
            }
            ngh = b == null ? ngh : ngh * 5 / 8;
            ngh = ngh > 40 ? 40 : ngh < -40 ? -40 : ngh;
            return (nhay > 255 ? 255 : nhay) << 16 | (co & 0xFF) << 8 | ngh & 0xFF;
        } catch (Throwable e) {
            return 0;
        }
    }

    /** goi 0x55: uon phan ngon (1/8 diem): gio khi dung, tre lai phia sau khi chay */
    static int uon(gr p) {
        try {
            int[] s = (int[]) tt.get(p);
            if (s == null || p.r == null || p.r.L) {
                return 0;
            }
            int[] b = (int[]) bang.get(new Integer(s[MON]));
            int u = (b == null ? 13 : 5) * sin(System.currentTimeMillis() + (p.hashCode() & 0x3FF) * 5, 2300) / 1024 - (s[NGV] >> 3);
            return u > 60 ? 60 : u < -60 ? -60 : u;
        } catch (Throwable e) {
            return 0;
        }
    }

    /** do hoa thuong, may Java: chi doi do cao (diem game) */
    static int nhay(gr p) {
        return (dang(p) >> 16 & 0xFF) + 2 >> 2;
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
            ban.remove(bo.elementAt(i));
        }
        if (tt.size() > 400) {
            tt.clear();
            ban.clear();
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
        PhaoNo.dau();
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
