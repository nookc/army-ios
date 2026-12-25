import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Poker: ham ve dung chung (bai, chip, the ten, nhan, so...). Ve bang hinh pk_* ; thieu hinh thi bo qua / ve don gian. Khong doi trang thai gi */
final class PkVe {
    private PkVe() {
    }

    // ------------------------------------------------------------------ duong cong chuyen dong (0..1024 -> 0..1024)

    static int kep(long t, int dai) {
        return t <= 0 ? 0 : t >= dai ? 1024 : (int) (t * 1024 / dai);
    }

    /** nhanh roi cham dan */
    static int em(int t) {
        long u = 1024 - t;
        return (int) (1024 - u * u / 1024 * u / 1024);
    }

    /** cham - nhanh - cham */
    static int vao(int t) {
        long a = t;
        return (int) (a * a / 1024 * (3072 - 2 * a) / 1024);
    }

    /** toi noi hoi qua da roi ve cho (nay nhe ~7%) */
    static int nay(int t) {
        long u = t - 1024;
        return (int) (1024 + 2300 * u / 1024 * u / 1024 * u / 1024 + 1276 * u / 1024 * u / 1024);
    }

    static int giua(int a, int b, int t) {
        return a + (int) ((long) (b - a) * t / 1024);
    }

    /** so gia ngau nhien co dinh theo (a, b), 0..n-1 */
    static int bam(int a, int b, int n) {
        int h = a * 374761393 + b * 668265263;
        h = (h ^ h >>> 13) * 1274126177;
        return ((h ^ h >>> 16) & 0x7FFFFFFF) % n;
    }

    // ------------------------------------------------------------------ nguoi

    /** than nguoi (nhu hn.a(g, x, y, false) nhung khong ve bong chat: bong chat ve sau cung) */
    static void nguoi(Graphics g, hn h, int x, int y) {
        try {
            g.drawImage(ir.r, x + (h.K == gx.J ? 2 : -2), y - 1, 3);
        } catch (Throwable e) {
        }
        if (h.e == null) {
            return;
        }
        int n = h.e.size();
        for (int i = 0; i < n; i++) {
            try {
                ld p = fx.a(((hx) h.e.elementAt(i)).a);
                if (p != null && p.j == 40 && h.S != 4) {
                    p = fx.a(h.S);
                }
                if (p != null) {
                    HdUi.vePhanAn(p, g, h.y, x, y, h.K);
                }
            } catch (Throwable e) {
            }
        }
    }

    /** bong chat co chu that khong (goi 52 cua Poker gui chu rong: khong hien bong trang) */
    static boolean coChu(hn h) {
        fh o = h.O;
        String[] d = o == null ? null : o.d;
        return d != null && d.length > 0 && (d.length > 1 || d[0] != null && d[0].trim().length() > 0);
    }

    /** bong chat ve tren cung ; tranh cum nut goc tren trai (game ve de len sau) va, neu trai > 0, 2 la da lat ben trai diem 'trai' */
    static void bong(Graphics g, hn h, int trai) {
        fh o = h.O;
        if (o == null || !coChu(h)) {
            return;
        }
        int r = o.d.length == 1 ? main.a.N.a(o.d[0]) / 2 + 10 : 40, dinh = o.b - o.c, day = VeBan.hd() ? 30 : 42, x = 0, y = 0;
        if (trai > 0 && o.a - r < trai && trai + 2 * r <= main.a.m) {
            x = trai - o.a + r;
        }
        if (dinh < day && o.a + x - r < (VeBan.hd() ? HdUi.gocT + 112 : 90)) {
            y = day - dinh;
        }
        o.a += x;                                   // doi han diem neo (lan sau x = y = 0), khong dich luc ve: KhungBan.a con ve lai moi bong o diem neo -> 2 bong lech nhau
        o.b += y;
        o.a(g);
    }

    // ------------------------------------------------------------------ hinh

    static void hinh(Graphics g, String ten, int x, int y) {
        Image a = VeBan.anh(ten);
        if (a != null) {
            g.drawImage(a, x, y, 0);
        }
    }

    /** o (cot, hang) co rong w cao h cua hinh ghep */
    static void o(Graphics g, String ten, int cot, int hang, int w, int h, int x, int y) {
        Image a = VeBan.anh(ten);
        if (a != null) {
            g.drawRegion(a, cot * w, hang * h, w, h, 0, x, y, 0);
        }
    }

    /** thanh 3 khuc: trai l, giua m lap lai, phai r (hang cao h, dinh sy cua hinh) keo cho rong w */
    static void ba(Graphics g, Image a, int sy, int h, int l, int m, int r, int x, int y, int w) {
        if (a == null) {
            return;
        }
        g.drawRegion(a, 0, sy, l, h, 0, x, y, 0);
        int d = x + w - r;
        for (int i = x + l; i < d; i += m) {
            g.drawRegion(a, l, sy, d - i < m ? d - i : m, h, 0, i, y, 0);
        }
        g.drawRegion(a, l + m, sy, r, h, 0, d, y, 0);
    }

    // ------------------------------------------------------------------ la bai

    /** ban ve la theo co 0..3: tam ngang cua so, o so (rong, dinh), o chat nho (canh, dinh), o chat to, o A, o J Q K (rong, cao) */
    private static final int[] SOX = {7, 8, 9, 12}, SOR = {15, 17, 20, 25}, SOC = {13, 15, 18, 22}, SOY = {1, 2, 2, 3}, NHO = {10, 11, 13, 15}, NHOY = {13, 16, 19, 24}, TO = {18, 22, 26, 33},
            AT = {21, 25, 30, 39}, FR = {22, 27, 32, 41}, FC = {25, 30, 35, 45};
    private static final String[] UP = {"pk_u0", "pk_u1", "pk_u2", "pk_u3"}, THAN = {"pk_la0", "pk_la1", "pk_la2", "pk_la3"}, SO = {"pk_h0", "pk_h1", "pk_h2", "pk_h3"},
            CN = {"pk_n0", "pk_n1", "pk_n2", "pk_n3"}, CT = {"pk_t0", "pk_t1", "pk_t2", "pk_t3"}, CA = {"pk_a0", "pk_a1", "pk_a2", "pk_a3"}, CF = {"pk_f0", "pk_f1", "pk_f2", "pk_f3"},
            LAT = {"pk_x0", "pk_x1", "pk_x2", "pk_x3"}, SANG = {"pk_sang0", "pk_sang1", "pk_sang2", "pk_sang3"}, MO = {"pk_mo0", "pk_mo1", "pk_mo2", "pk_mo3"};
    static final String[] HANG = {"2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"};

    /** la ngua, goc (x, y), co 0..3 */
    static void la(Graphics g, int x, int y, int co, int la) {
        hep(g, x, y, co, la, PkCho.LR[co], true);
    }

    /** la up, goc (x, y) ; co = -1: la nho cua nguoi khac */
    static void up(Graphics g, int x, int y, int co) {
        Image a = VeBan.anh(co < 0 ? "pk_u4" : UP[co]);
        if (a != null) {
            g.drawImage(a, x - 1, y - 1, 0);
        } else {
            g.setColor(0x5B2C8F);
            g.fillRoundRect(x, y, co < 0 ? PkCho.UR : PkCho.LR[co], co < 0 ? PkCho.UC : PkCho.LC[co], 6, 6);
        }
    }

    /** la up dang bay tu tay nguoi chia toi cho co 'co' (tam X, Y): lon dan tung co cho ra dang toi gan ; t = tien do 0..1024 */
    static void upBay(Graphics g, int X, int Y, int co, int t) {
        int c = -1 + t * (co + 2) / 620;
        if (c > co) {
            c = co;
        }
        up(g, X - (c < 0 ? PkCho.UR : PkCho.LR[c]) / 2, Y - (c < 0 ? PkCho.UC : PkCho.LC[c]) / 2, c);
    }

    /** la nho up dang nghieng: con rong w */
    static void upHep(Graphics g, int x, int y, int w) {
        cot(g, VeBan.anh("pk_u4"), 0, 0, PkCho.UR + 4, PkCho.UC + 5, -1, -1, x, y, PkCho.UR, w < 2 ? 2 : w);
    }

    /** la dang lat quanh truc dung: q 0 (up) .. 1024 (ngua). Ban HD: khung phoi canh ve san, ban thuong: bop tung cot */
    static void lat(Graphics g, int x, int y, int co, int la, int q) {
        int d = q * 180 / 1024;
        if (d < 17) {
            up(g, x, y, co);
            return;
        }
        if (d >= 163) {
            la(g, x, y, co, la);
            return;
        }
        int cao = VeBan.sin(d) * 4 / 1024;
        if (VeBan.hd()) {
            Image a = VeBan.anh(LAT[co]);
            if (a != null) {
                int f = d < 47 ? 0 : d < 69 ? 1 : d < 90 ? 2 : d < 111 ? 3 : d < 134 ? 4 : 5, w = PkCho.LR[co] + 4, h = PkCho.LC[co] + 5;
                g.drawRegion(a, f % 3 * w, f < 3 ? 0 : (la & 3) < 2 ? h : 2 * h, w, h, 0, x - 1, y - 1 - cao, 0);
                return;
            }
        }
        int c = VeBan.cos(d);
        hep(g, x, y - cao, co, la, PkCho.LR[co] * (c < 0 ? -c : c) / 1024, d >= 90);
    }

    /** la hep con w diem (w >= co that = ve binh thuong), tam giu nguyen ; ngua = mat bai, khong thi lung bai */
    static void hep(Graphics g, int x, int y, int co, int la, int w, boolean ngua) {
        int W = PkCho.LR[co], H = PkCho.LC[co];
        if (w < 2) {
            w = 2;
        }
        if (!ngua) {
            cot(g, VeBan.anh(UP[co]), 0, 0, W + 4, H + 5, -1, -1, x, y, W, w);
            return;
        }
        Image than = VeBan.anh(THAN[co]), so = VeBan.anh(SO[co]), cn = VeBan.anh(CN[co]);
        if (than == null || so == null || cn == null) {
            g.setColor(0xFFFFFF);
            g.fillRoundRect(x + (W - w) / 2, y, w, H, 8, 8);
            main.a.K.a(g, HANG[la >> 2], x + W / 2, y + 4, 2);
            return;
        }
        int h = la >> 2, c = la & 3, o;
        cot(g, than, 0, 0, W + 4, H + 5, -1, -1, x, y, W, w);
        if (h == 12) {
            o = AT[co];
            cot(g, VeBan.anh(CA[co]), c * o, 0, o, o, W - o - 1, H - o - 2, x, y, W, w);
        } else if (h >= 9) {
            cot(g, VeBan.anh(CF[co]), (h - 9 + (c < 2 ? 0 : 3)) * FR[co], 0, FR[co], FC[co], W - FR[co] - 1, H - FC[co] - 1, x, y, W, w);
        } else {
            o = TO[co];
            cot(g, VeBan.anh(CT[co]), c * o, 0, o, o, W - o - 2, H - o - 3, x, y, W, w);
        }
        cot(g, so, h * SOR[co], c < 2 ? 0 : SOC[co], SOR[co], SOC[co], SOX[co] - SOR[co] / 2, SOY[co], x, y, W, w);
        cot(g, cn, c * NHO[co], 0, NHO[co], NHO[co], SOX[co] - NHO[co] / 2, NHOY[co], x, y, W, w);
    }

    /** ve vung (sx, sy, sw, sh) cua hinh a, dat o (ox, oy) trong la bai rong W goc (x, y), ca la bop con w diem quanh truc giua */
    private static void cot(Graphics g, Image a, int sx, int sy, int sw, int sh, int ox, int oy, int x, int y, int W, int w) {
        if (a == null) {
            return;
        }
        if (w >= W) {
            g.drawRegion(a, sx, sy, sw, sh, 0, x + ox, y + oy, 0);
            return;
        }
        int d0 = x + W / 2 + (ox - W / 2) * w / W, d1 = x + W / 2 + (ox + sw - W / 2) * w / W;
        for (int d = d0; d < d1; d++) {
            int c = W / 2 + ((d - x - W / 2) * 2 + 1) * W / (2 * w) - ox;
            if (c >= 0 && c < sw) {
                g.drawRegion(a, sx + c, sy, 1, sh, 0, d, y + oy, 0);
            }
        }
    }

    /** ve hinh (hoac o dau cua hinh) co w0 x h0 co lai con w x h: bo phan giua, 4 goc giu nguyen */
    private static void bon(Graphics g, Image a, int w0, int h0, int x, int y, int w, int h) {
        int l = w / 2, r = w - l, t = h / 2, b = h - t;
        g.drawRegion(a, 0, 0, l, t, 0, x, y, 0);
        g.drawRegion(a, w0 - r, 0, r, t, 0, x + l, y, 0);
        g.drawRegion(a, 0, h0 - b, l, b, 0, x, y + t, 0);
        g.drawRegion(a, w0 - r, h0 - b, r, b, 0, x + l, y + t, 0);
    }

    /** la ngua NHO 20 x 27 (co UR x UC, bang la up cua nguoi khac): so + chat, cho man chat */
    static void laNho(Graphics g, int x, int y, int la) {
        Image than = VeBan.anh("pk_la0"), so = VeBan.anh("pk_h0"), cn = VeBan.anh("pk_n0");
        if (than == null || so == null || cn == null) {
            g.setColor(0xFFFFFF);
            g.fillRoundRect(x, y, PkCho.UR, PkCho.UC, 6, 6);
            main.a.K.a(g, HANG[la >> 2], x + PkCho.UR / 2, y + 2, 2);
            return;
        }
        int c = la & 3;
        bon(g, than, 34, 45, x - 1, y - 1, PkCho.UR + 4, PkCho.UC + 5);
        g.drawRegion(so, (la >> 2) * 15, c < 2 ? 0 : 13, 15, 13, 0, x, y + 1, 0);       // sat mep trai: la tren chong len 4 diem van thay du
        g.drawRegion(cn, c * 10, 0, 10, 10, 0, x + 3, y + 14, 0);
    }

    /** la nho dang lat: q 0 (up) .. 1024 (ngua) */
    static void latNho(Graphics g, int x, int y, int la, int q) {
        int c = VeBan.cos(q * 180 / 1024), w = PkCho.UR * (c < 0 ? -c : c) / 1024;
        if (q < 512) {
            if (w >= PkCho.UR - 1) {
                up(g, x, y, -1);
            } else {
                upHep(g, x, y, w);
            }
        } else if (w >= PkCho.UR - 1) {
            laNho(g, x, y, la);
        } else {
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            g.clipRect(x + (PkCho.UR - w) / 2, y - 1, w < 2 ? 2 : w, PkCho.UC + 5);
            laNho(g, x, y, la);
            g.setClip(cx, cy, cw, ch);
        }
    }

    /** vien vang / man toi cua la nho */
    static void sangNho(Graphics g, int x, int y) {
        Image a = VeBan.anh("pk_sang0");
        if (a != null) {
            bon(g, a, 44, 54, x - 7, y - 7, PkCho.UR + 14, PkCho.UC + 14);
        }
    }

    static void moNho(Graphics g, int x, int y) {
        Image a = VeBan.anh("pk_mo0");
        if (a != null) {
            bon(g, a, 34, 45, x - 1, y - 1, PkCho.UR + 4, PkCho.UC + 5);
        }
    }

    /** vien vang quanh la bai thuoc bo thang (ve sau la bai) */
    static void sang(Graphics g, int x, int y, int co) {
        Image a = VeBan.anh(SANG[co]);
        if (a != null) {                            // chi ve 4 canh: long khung rong, khoi tron ca o cho nhe
            int w = a.getWidth(), h = a.getHeight(), d = co == 0 ? 8 : 9;
            g.drawRegion(a, 0, 0, w, d, 0, x - 7, y - 7, 0);
            g.drawRegion(a, 0, h - d, w, d, 0, x - 7, y - 7 + h - d, 0);
            g.drawRegion(a, 0, d, d, h - 2 * d, 0, x - 7, y - 7 + d, 0);
            g.drawRegion(a, w - d, d, d, h - 2 * d, 0, x - 7 + w - d, y - 7 + d, 0);
        }
    }

    /** man toi tren la bai khong dung toi */
    static void mo(Graphics g, int x, int y, int co) {
        Image a = VeBan.anh(MO[co]);
        if (a != null) {
            g.drawImage(a, x - 1, y - 1, 0);
        }
    }

    /** vach sang quet qua la bai + sao lap lanh quanh mep ; d = ms tu luc sang */
    static void lapLanh(Graphics g, int x, int y, int co, long d, int so) {
        int w = PkCho.LR[co], h = PkCho.LC[co];
        int t = (int) ((d + 2400 - so * 110) % 2400);
        Image l = VeBan.anh("pk_loe");
        if (l != null && t < 620) {
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            g.clipRect(x + 1, y + 1, w - 2, h - 2);
            g.drawImage(l, x - 34 + (w + 34) * t / 620, y + (h - 76) / 2, 0);
            g.setClip(cx, cy, cw, ch);
        }
        for (int i = 0; i < 2; i++) {
            long q = d + i * 430 + so * 170;
            int v = (int) (q / 860), p = (int) (q % 860);
            if (p > 520) {
                continue;
            }
            int f = p < 130 || p > 400 ? 0 : p < 220 || p > 320 ? 1 : 2, m = bam(v * 7 + so, i, 2 * (w + h)), sx, sy;
            if (m < w) {
                sx = m;
                sy = 0;
            } else if (m < w + h) {
                sx = w;
                sy = m - w;
            } else if (m < 2 * w + h) {
                sx = m - w - h;
                sy = h;
            } else {
                sx = 0;
                sy = m - 2 * w - h;
            }
            o(g, "pk_sao", f, 0, 15, 15, x + sx - 7, y + sy - 7);
        }
    }

    // ------------------------------------------------------------------ chip

    /** 1 chip mau 0..4, day o (x, y) */
    static void chip(Graphics g, int x, int y, int mau) {
        o(g, "pk_chip", mau, 0, 16, 13, x - 8, y - 11);
    }

    /** chong chip cho so tien (theo mu lon), day o (x, y) ; toiDa chip */
    static void chong(Graphics g, int x, int y, int so, int muLon, int toiDa) {
        if (so <= 0) {
            return;
        }
        int[] c = chiaNho(so, muLon, toiDa);
        for (int i = 0; i < c.length; i++) {
            chip(g, x, y - i * 3, c[i]);
        }
    }

    /** chia() nho lai: so tien dat hiem khi doi, moi khung hinh khoi tinh va tao mang moi (nguoi goi chi doc) */
    private static final int[][] CR = new int[32][];
    private static final int[] CK = new int[32 * 3];

    private static int[] chiaNho(int so, int muLon, int toiDa) {
        int h = (so ^ so >>> 5 ^ so >>> 13 ^ toiDa * 7) & 31, k = h * 3;
        int[] r = CR[h];
        if (r == null || CK[k] != so || CK[k + 1] != muLon || CK[k + 2] != toiDa) {
            r = chia(so, muLon, toiDa);
            CK[k] = so;
            CK[k + 1] = muLon;
            CK[k + 2] = toiDa;
            CR[h] = r;
        }
        return r;
    }

    private static int toiDa(int so, int muLon) {
        return so >= muLon * 24 ? 12 : so >= muLon * 7 ? 8 : 4;
    }

    /** so chong chip (1..3) cua 1 hu */
    static int soChong(int so, int muLon) {
        int t = toiDa(so, muLon), n = t / 4, c = chiaNho(so, muLon, t).length;
        if (n > c) {
            n = c < 1 ? 1 : c;
        }
        int k = (c + n - 1) / n;
        if (k > 0 && (n - 1) * k >= c) {
            n = (c + k - 1) / k;
        }
        return n < 1 ? 1 : n;
    }

    /** nhieu chong chip canh nhau (hu to): so chong 1..3 */
    static void dong(Graphics g, int x, int y, int so, int muLon) {
        if (so <= 0) {
            return;
        }
        int n = soChong(so, muLon);
        int[] c = chiaNho(so, muLon, toiDa(so, muLon));
        int k = (c.length + n - 1) / n;
        for (int j = 0; j < n; j++) {
            int cx = n == 1 ? x : n == 2 ? x - 7 + j * 14 : x + (j == 0 ? -13 : j == 1 ? 13 : 0), cy = y + (n == 3 && j == 2 ? 3 : 0);
            for (int i = j * k; i < c.length && i < (j + 1) * k; i++) {
                chip(g, cx, cy - (i - j * k) * 3, c[i]);
            }
        }
    }

    /** doi so tien ra mau chip (duoi len tren: to truoc) */
    static int[] chia(int so, int muLon, int toiDa) {
        int don = muLon < 1 ? 1 : muLon;
        int[] gia = {1, 5, 20, 80, 300};
        long n = (so + don / 2) / don;
        if (n < 1) {
            n = 1;
        }
        int[] tam = new int[toiDa];
        int k = 0;
        for (int i = 4; i >= 0 && k < toiDa; i--) {
            while (n >= gia[i] && k < toiDa) {
                tam[k++] = i;
                n -= gia[i];
            }
        }
        int[] c = new int[k];
        System.arraycopy(tam, 0, c, 0, k);
        return c;
    }

    // ------------------------------------------------------------------ chu, so

    private static final String KY = "0123456789.,ktr+-%";
    private static final int[] VR = {10, 6, 8, 8, 9, 8, 9, 8, 9, 9, 4, 4, 9, 6, 6, 9, 6, 13}, TR = {8, 5, 7, 7, 8, 7, 7, 6, 7, 7, 3, 3, 7, 5, 5, 7, 5, 10};

    /** chu trang vien toi (phong game) */
    static void chu(Graphics g, String s, int x, int y, int neo) {
        main.a.L.a(g, s, x, y, neo);
    }

    /** rong cua day so: vang (to, hu) hoac trang (nho, the ten) */
    static int rongSo(String s, boolean vang) {
        if (!VeBan.hd()) {
            return (vang ? main.a.L : main.a.M).a(s);
        }
        int w = 0;
        for (int i = 0; i < s.length(); i++) {
            int k = KY.indexOf(s.charAt(i));
            w += k < 0 ? 4 : vang ? VR[k] : TR[k];
        }
        return w;
    }

    /** ve so, y = dinh chu so ; neo 0 trai, 1 phai, 2 giua. Ban HD: so tu ve net cao ; ban thuong: phong game */
    static void so(Graphics g, String s, int x, int y, int neo, boolean vang) {
        if (!VeBan.hd()) {
            (vang ? main.a.L : main.a.M).a(g, s, x, y - 3, neo);
            return;
        }
        Image a = VeBan.anh(vang ? "pk_so" : "pk_sot");
        int w = rongSo(s, vang), cw = vang ? 13 : 11, ch = vang ? 18 : 15;
        if (a == null) {
            main.a.L.a(g, s, x, y - 3, neo);
            return;
        }
        int d = neo == 0 ? x : neo == 1 ? x - w : x - w / 2;
        for (int i = 0; i < s.length(); i++) {
            int k = KY.indexOf(s.charAt(i));
            if (k < 0) {
                d += 4;
                continue;
            }
            int r = vang ? VR[k] : TR[k];
            g.drawRegion(a, k * cw, 0, cw, ch, 0, d + (r - cw) / 2, y - (vang ? 5 : 4), 0);
            d += r;
        }
    }

    /**
     * Ten bai cho vua 'rong' diem, dai qua thi gon dan (hang bai quyet dinh thang thua bo sau cung): bo " toi A" ; "Thu K-7 kem A" -> "Thu K-7, A" ;
     * "Thu 9 va 5" -> "Thu 9-5" ; bo phan sau dau phay / ngoac ; bo hang bai ("Mau thau A" -> "Mau thau") ; van dai thi cat.
     */
    static String gonTen(String s, int rong) {
        for (int b = 0; b < 5 && main.a.L.a(s) > rong; b++) {
            int i;
            if (b == 0) {
                i = s.indexOf(" t\u1edbi ");
            } else if (b == 1) {
                s = doi(s, " k\u00e8m ", ", ");
                continue;
            } else if (b == 2) {
                s = doi(s, " v\u00e0 ", "-");
                continue;
            } else if (b == 3) {
                i = s.indexOf(" (");
                i = i > 0 ? i : s.indexOf(", ");
            } else {
                i = s.lastIndexOf(' ');
                if (i > 0 && "0123456789JQKA".indexOf(s.charAt(i + 1)) < 0) {
                    i = -1;
                }
            }
            if (i > 0) {
                s = s.substring(0, i);
            }
        }
        return cat(main.a.L, s, rong);
    }

    private static String doi(String s, String a, String b) {
        int i = s.indexOf(a);
        return i < 0 ? s : s.substring(0, i) + b + s.substring(i + a.length());
    }

    /** cat chu cho vua 'rong' diem (phong f) */
    static String cat(cs f, String s, int rong) {
        if (s == null || f.a(s) <= rong) {
            return s;
        }
        int n = s.length();
        while (n > 1 && f.a(s.substring(0, n) + "..") > rong) {
            n--;
        }
        return s.substring(0, n) + "..";
    }

    // ------------------------------------------------------------------ the ten, nhan

    /** nhan nho mau (0 xam, 1 xanh duong, 2 xanh la, 3 cam, 4 do vang) tam ngang x, dinh y (cao 13) */
    static void nhan(Graphics g, int mau, String s, int x, int y) {
        int w = main.a.L.a(s) + 12;
        if (w < 28) {
            w = 28;
        }
        ba(g, VeBan.anh("pk_nhan"), mau * 17, 17, 10, 8, 10, giuaMan(x, w / 2 + 1) - w / 2 - 1, y - 2, w + 2);
        chu(g, s, giuaMan(x, w / 2 + 1), y - 1, 2);
    }

    /** be rong nhan chu s (nhu nhan()) */
    static int rongNhan(String s) {
        int w = main.a.L.a(s) + 12;
        return w < 28 ? 28 : w;
    }

    /** VeBan.gon nho lai: 7 the ten + cho dat cuoc ve moi khung hinh, so hiem khi doi -> khoi tao chuoi moi. Chi luong ve goi */
    private static final long[] GV = new long[64];
    private static final String[] GS = new String[64];

    static String gon(long v) {
        int h = (int) ((v ^ v >>> 6 ^ v >>> 17) & 63);
        String s = GS[h];
        if (s == null || GV[h] != v) {
            s = VeBan.gon(v);
            GS[h] = s;
            GV[h] = v;
        }
        return s;
    }

    static int giuaMan(int x, int r) {
        return x < r ? r : x > main.a.m - r ? main.a.m - r : x;
    }

    /** nen the ten: 0 thuong, 1 dang toi luot, 2 da bo, 3 thang */
    static void the(Graphics g, int x, int y, int kieu) {
        the(g, x, y, PkCho.TR, kieu);
    }

    /** the ten rong w (50..66): bo bot phan giua cua hinh, hai dau giu nguyen */
    static void the(Graphics g, int x, int y, int w, int kieu) {
        Image a = VeBan.anh("pk_the");
        if (a == null) {
            g.setColor(kieu == 1 ? 0x6B4A12 : 0x12303A);
            g.fillRoundRect(x, y, w, PkCho.TC, 10, 10);
        } else if (w >= PkCho.TR) {
            g.drawRegion(a, 0, kieu * 35, 76, 35, 0, x - 5, y - 5, 0);
        } else {
            int l = w / 2 + 5, r = w + 10 - l;
            g.drawRegion(a, 0, kieu * 35, l, 35, 0, x - 5, y - 5, 0);
            g.drawRegion(a, 76 - r, kieu * 35, r, 35, 0, x - 5 + l, y - 5, 0);
        }
    }

    /**
     * Vien dong ho chay quanh the ten (goc x, y): con lai ph / 1000, chay theo chieu kim dong ho tu giua canh tren, dau vien co dom lua.
     * mau 0 xanh, 1 vang, 2 do.
     */
    static void vong(Graphics g, int x, int y, int ph, int mau, long nay) {
        vong(g, x, y, PkCho.TR, ph, mau, nay);
    }

    /** vien dong ho quanh the ten rong w (50..66) */
    static void vong(Graphics g, int x, int y, int w, int ph, int mau, long nay) {
        Image a = VeBan.anh("pk_gio");
        if (a == null) {
            g.setColor(mau == 0 ? 0x3BE86A : mau == 1 ? 0xFFC22E : 0xFF3A2C);
            g.fillRect(x + 3, y + PkCho.TC - 3, (w - 6) * ph / 1000, 2);
            return;
        }
        // R = rong ca vien, L = nua trai, P = nua phai ; hinh goc rong 76: nua phai lay o x + bu. Hinh dai R * 2 + 30 (182 khi w = 66)
        int R = w + 10, L = R / 2, P = R - L, bu = 76 - R, X = x - 5, Y = y - 5, oy = mau * 35, s = R * 2 + 30, d;
        s -= s * ph / 1000;                                                     // s = doan da chay
        d = s < P ? s : P;                                                      // tren phai: y 0..10
        doan(g, a, oy, L + d, 0, P - d, 10, X, Y, bu);
        d = s < P ? 0 : s < P + 15 ? s - P : 15;                                // phai: y 10..25
        doan(g, a, oy, L, 10 + d, P, 15 - d, X, Y, bu);
        d = s < P + 15 ? R : s < P + 15 + R ? P + 15 + R - s : 0;               // duoi: con lai x 0..d
        doan(g, a, oy, L, 25, d - L, 10, X, Y, bu);
        doan(g, a, oy, 0, 25, d < L ? d : L, 10, X, Y, 0);
        d = s < P + 15 + R ? 0 : s < P + 30 + R ? s - P - 15 - R : 15;          // trai: y 25..10
        doan(g, a, oy, 0, 10, L, 15 - d, X, Y, 0);
        d = s < P + 30 + R ? 0 : s - P - 30 - R;                                // tren trai: x 0..L
        doan(g, a, oy, d, 0, L - d, 10, X, Y, 0);
        int px, py;
        if (s < P) {
            px = L + s;
            py = 5;
        } else if (s < P + 15) {
            px = R - 5;
            py = s - P + 10;
        } else if (s < P + 15 + R) {
            px = P + 15 + R - s;
            py = 30;
        } else if (s < P + 30 + R) {
            px = 5;
            py = 25 - (s - P - 15 - R);
        } else {
            px = s - P - 30 - R;
            py = 5;
        }
        px = px < 6 ? 6 : px > R - 6 ? R - 6 : px;
        if (ph < 995) {
            o(g, "pk_sao", 0, 0, 15, 15, X + L - 7, Y - 2);                     // dau kia cua vien: cham sang nho cho khoi cut ngang
        }
        o(g, "pk_tia", (int) (nay / 60 % 3), 0, 15, 15, X + px - 7, Y + py - 7);
    }

    private static void doan(Graphics g, Image a, int oy, int x, int y, int w, int h, int X, int Y, int bu) {
        if (w > 0 && h > 0) {
            g.drawRegion(a, x + bu, oy + y, w, h, 0, X + x, Y + y, 0);
        }
    }

    /** tam nen toi trong (khung to, dong "Ban co") */
    static void kinh(Graphics g, int x, int y, int w, int h, int bo) {
        if (VeBan.hd()) {
            HdUi.kieu(g, 1, x, y, w, h, bo, 0);
            HdUi.kieu(g, 10, x, y, w, h, bo, 0x06202A);
            HdUi.kieu(g, 10, x, y, w, h, bo, 0x06202A);
        } else {
            g.setColor(0x06202A);
            g.fillRoundRect(x, y, w, h, bo * 2, bo * 2);
        }
    }

    /** dai ruy bang rong w (tam x, dinh y) + chu ten bai thu k (0..10), hoac 'chu' neu khac null ; vach sang quet qua dai moi 2.6 giay, d = ms tu luc hien */
    static void ruy(Graphics g, int x, int y, int w, int k, String chu, long d) {
        Image a = VeBan.anh("pk_ruy"), t = VeBan.anh("pk_ten");
        if (a == null || t == null) {
            return;
        }
        int l = x - w / 2, r = x + w / 2;
        for (int i = l + 26; i < r - 26; i += 8) {
            g.drawRegion(a, 26, 0, r - 26 - i < 8 ? r - 26 - i : 8, 28, 0, i, y, 0);
        }
        g.drawRegion(a, 0, 0, 26, 28, 0, l, y, 0);
        g.drawRegion(a, 0, 0, 26, 28, 2, r - 26, y, 0);
        int c = w - 36 < 140 ? w - 36 : 140;
        if (c > 0 && chu != null) {                 // dai dang no ra: chu bi cat theo dai
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            g.clipRect(x - c / 2, y, c, 24);
            chu(g, chu, x, y + 4, 2);
            g.setClip(cx, cy, cw, ch);
        } else if (c > 0) {
            g.drawRegion(t, 70 - c / 2, k * 21, c, 21, 0, x - c / 2, y + 2, 0);
        }
        Image q = anhLoe();
        int s = (int) ((d + 2000) % 2600);
        if (q != null && d > 500 && s < 700) {
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            g.clipRect(l + 8, y, r - l - 16, 20);
            g.drawImage(q, l - 34 + (w + 34) * s / 700, y - 28, 0);
            g.setClip(cx, cy, cw, ch);
        }
    }

    private static Image anhLoe() {
        return VeBan.anh("pk_loe");
    }

    /** sao van ra tu (x, y): n sao, tien do t 0..1024, ban kinh r ; roi = roi xuong theo trong luc */
    static void saoVan(Graphics g, int x, int y, int n, int t, int r, boolean roi, int hat) {
        if (t <= 0 || t >= 1024) {
            return;
        }
        int e = em(t);
        for (int i = 0; i < n; i++) {
            int goc = i * 360 / n + bam(hat, i, 40), b = r * (60 + bam(i, hat, 40)) / 100 * e / 1024;
            int px = x + VeBan.cos(goc) * b / 1024, py = y - VeBan.sin(goc) * b * 7 / 10240 + (roi ? 46 * t / 1024 * t / 1024 : 0);
            int f = t > 800 ? 0 : t > 560 ? 1 : (t / 90 + i) % 3;
            o(g, "pk_sao", f, 0, 15, 15, px - 7, py - 7);
        }
    }
}
