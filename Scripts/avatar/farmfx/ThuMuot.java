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
    // Ban 39: dai thu ba - 100 canh 3D (quan tri 08/12 gui goi "canh 3d 100", "add vo luon nha"): ma anh -26600 .. -26001 = 100 canh
    // x 6 khung (may chu lan 117+). Cung cach doi khung nhu canh VIP.
    static final int F0 = -26600, F1 = -26000;
    private static final boolean[] duF = new boolean[(F1 - F0) / CN];
    private static final long[] xemF = new long[(F1 - F0) / CN];
    // Ban 60 (quan tri 13/12 gui "bo Tet ban 14"): dai thu tu - 11 canh Tet 22120..22130, ma anh -24460 .. -24395 (may chu lan 218+).
    static final int H0 = -24460, H1 = -24394;
    private static final boolean[] duH = new boolean[(H1 - H0) / CN];
    private static final long[] xemH = new long[(H1 - H0) / CN];
    // Ban 60: thu cuoi di dat tu con thu 5 tro di (con >= E_MOI): 48 khung muot MUOT2B + (con - E_MOI) * 48 (dai MUOT2 cu dung dai thu bay).
    static final int E_MOI = 4, MUOT2B = 31600;
    // Ban 60: HAO QUANG DUOI CHAN 12 khung 2 lop (bo Tet): moi mon QN ma anh tu Q0: +0..11 lop SAU (ve sau nguoi), +12..23 lop TRUOC (ve de
    // len chan nguoi), +24 / +25 = 2 anh gop ma mon khai bao (app cu ve 2 anh nay), +26 bieu tuong. 1 vong HQ_MS.
    static final int Q0 = 32100, QN = 28, Q_SO = 11, Q1 = Q0 + QN * Q_SO, HQ_MS = 1250;
    private static final boolean[] duQ = new boolean[Q_SO];
    private static final long[] xemQ = new long[Q_SO];
    private static int hqLop;                                   // 0 = dang ve lop sau, 1 = lop truoc
    private static ld hqP;                                      // hao quang Tet cua nguoi dang ve (cho ve lop truoc o cuoiSau)
    private static int hqA, hqX, hqY, hqD;

    /** canh 3D ve "nguyen ban" (100 canh 3D + 11 canh Tet) */
    public static boolean laCanh3d(int c0) {
        return (c0 >= F0 && c0 < F1) || (c0 >= H0 && c0 < H1);
    }

    /** mon hao quang duoi chan 12 khung 2 lop (bo Tet) */
    public static boolean laHqTet(ld p) {
        try {
            if (p == null || p.j != 3 || !(p instanceof fa)) {
                return false;
            }
            short[] c = ((fa) p).c;
            return c != null && c.length > 0 && c[0] >= Q0 && c[0] < Q1;
        } catch (Throwable e) {
            return false;
        }
    }

    /** ma anh gop (+24 / +25) -> khung theo thoi gian cua lop dang ve ; chua tai du 24 khung: giu anh gop (lop truoc: -1 = khong ve) */
    private static short hq(short id) {
        int h = (id - Q0) / QN;
        int goc = Q0 + h * QN;
        if (id - goc < 24 || id - goc > 25) {
            return id;
        }
        long nay = System.currentTimeMillis();
        if (!duQ[h]) {
            if (nay - xemQ[h] < 500 && nay >= xemQ[h]) {
                return id;
            }
            xemQ[h] = nay;
            boolean ok = true;
            for (int i = 0; i < 24; i++) {
                f a = fx.b((short) (goc + i));
                if (a == null || a.d == -1 || a.a == null) {
                    ok = false;
                }
            }
            if (!ok) {
                return id;
            }
            duQ[h] = true;
        }
        int x = TocDo.x < 1 ? 1 : TocDo.x;
        int k = (int) (((nay * x + h * 137L) % HQ_MS) * N / HQ_MS);
        short moi = (short) (goc + (hqLop == 1 ? 12 : 0) + k);
        f a = fx.b(moi);
        if (a == null || a.d == -1 || a.a == null) {
            duQ[h] = false;
            xemQ[h] = 0;
            return id;
        }
        return moi;
    }

    /** HdUi.vePhan: vua ve lop sau cua hao quang Tet -> nho lai de ve lop truoc sau khi ve xong nguoi */
    public static void hqNho(ld p, int a, int x, int y, int d) {
        hqP = p;
        hqA = a;
        hqX = x;
        hqY = y;
        hqD = d;
    }

    /** cuoi hn.a(Graphics): lop truoc cua hao quang Tet (phan vong gan nguoi xem) ve de len chan nguoi / chan thu, o mat dat */
    private static void hqTruoc(Graphics g) {
        ld p = hqP;
        hqP = null;
        if (p == null) {
            return;
        }
        try {
            int h = (((fa) p).c[0] - Q0) / QN;
            if (h < 0 || h >= Q_SO || !duQ[h]) {
                return;                                         // chua tai du khung: app dang ve anh gop (1 lop)
            }
            hqLop = 1;
            HdUi.vePhan0(p, g, hqA, hqX, hqY, hqD);
        } catch (Throwable e) {
        } finally {
            hqLop = 0;
        }
    }

    // Ban 36: thu cuoi 3D canh lua (Creature Kit, quan tri 06/12: "canh thay bang lua dang chay ruc ro khi vay"): anh goc
    // 30900..30959 (4 anh / con, toi da 15 con) -> khung muot 31180 + con * 12 + khung (may chu lan 106+). Cung cach doi khung theo
    // thoi gian nhu ngua canh; thieu anh muot (may chu cu / dang tai) -> 4 anh goc.
    static final int E0 = 30900, E1 = 30960, MUOT2 = 31180;
    private static final boolean[] duE = new boolean[(E1 - E0) / 4];
    private static final long[] xemE = new long[(E1 - E0) / 4];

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
        short moi = (short) (goc + khungCanh(nay, cap));
        f a = fx.b(moi);
        if (a == null || a.d == -1 || a.a == null) {
            duC[cap] = false;
            xemC[cap] = 0;
            return id;
        }
        return moi;
    }

    /**
     * khung vo canh 0..5. Ban 39 (quan tri 08/12: "thiet ke sao cho khi ngoi len thu canh voi thu no cho ngau"): nguoi DANG CUOI thu
     * -> canh vo cung nhip voi thu (1 lan vo / 1 vong buoc chan / vong bay cua thu, theo toc do game); khong cuoi -> theo thoi gian.
     */
    private static int khungCanh(long nay, int cap) {
        if (dangCuoi != null && kCuoi >= 0 && kCuoi < N) {
            return kCuoi * CN / N;
        }
        return (int) (((nay + cap * 137L) % CANH) * CN / CANH);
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
            if (id >= F0 && id < F1) {
                return canh(id, F0, duF, xemF);
            }
            if (id >= H0 && id < H1) {
                return canh(id, H0, duH, xemH);
            }
            if (id >= Q0 && id < Q1) {
                return hq(id);
            }
            if (id >= E0 && id < E1) {
                if (((id - E0) >> 2) >= E_MOI) {
                    return id;                                  // ban 60: thu moi chi co bo 48 khung o MUOT2B (dung khi cuoi) - o day giu anh goc
                }
                return muot(id, p, E0, MUOT2, M2, duE, xemE);      // ban 71: moi con cach nhau 48 khung (truoc nham 12 -> o xem truoc, Bach Long hien khung cua Hon Don)
            }
            if (id < ANH0 || id >= ANH1) {
                return id;
            }
            return muot(id, p, ANH0, MUOT0, N, du, xem);
        } catch (Throwable e) {
            return id;
        }
    }

    /** 4 anh goc / con (A0 + con * 4 + j) -> 12 khung muot (M0 + con * buoc + khung) theo thoi gian */
    private static short muot(short id, gr p, int A0, int M0, int buoc, boolean[] du, long[] xem) {
        int cap = (id - A0) >> 2;
        long nay = System.currentTimeMillis();
        int k = khung(p, nay);
        if (!du[cap]) {
            if (nay - xem[cap] < 500 && nay >= xem[cap]) {
                return id;
            }
            xem[cap] = nay;
            boolean ok = true;
            for (int i = 0; i < N; i++) {                   // fx.b tu xin may chu anh chua co
                f a = fx.b((short) (M0 + cap * buoc + i));
                if (a == null || a.d == -1 || a.a == null) {
                    ok = false;
                }
            }
            if (!ok) {
                return id;
            }
            du[cap] = true;
        }
        short moi = (short) (M0 + cap * buoc + k);
        f a = fx.b(moi);
        if (a == null || a.d == -1 || a.a == null) {        // bo nho dem vua xoa (thu ra khoi man hinh lau): tai lai
            du[cap] = false;
            xem[cap] = 0;
            return id;
        }
        return moi;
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
        PetFx.truoc(p, g);                          // ban 69: hao quang chay cua pet tien hoa cap III, IV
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
        PetFx.sau(p, g);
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

    // ======================================================================================================================
    // CUOI THU THAT (ban 36, quan tri 06/12: "do la thu cuoi, nguoi se ngoi tren con thu, con thu se di duoi dat va vay canh"):
    // mon thu cuoi 3D canh lua (anh goc E0..E1) khong con la thu DI THEO (gr) nua: ve NGAY DUOI nhan vat (hn.a(Graphics)):
    //   1. lop SAU (thu + canh lua) tai mat dat = diem neo nhan vat (dx / dy cua mon)
    //   2. nang nguoi cuoi len NANG diem (Graphics.translate) -> nguoi ngoi tren yen; bong chan nhan vat (ir.r) bo di
    //   3. ve nhan vat o khung dung / dong tac, phan than duoi mat yen khong ve (ban 39: chan khuat trong long thu)
    //   4. tra translate, ve lop TRUOC (dai than thu ngay duoi mat yen, che cho hong cham yen; ban 39 bo, ban 40 ve lai)
    // Anh: 31180 + con * 48 + [0..11 sau-dung, 12..23 sau-di, 24..35 truoc-dung, 36..47 truoc-di]; chua tai du -> 4 anh goc.
    // Ban 39: lop sau ve HOAN toi mon than dau tien (veSauCho) - do sau lung / hao quang / canh cua nguoi cuoi nam sau thu.
    static final int CAO_YEN = 40, NANG = 32, M2 = 48, DAY = 7;     // DAY: mat dat cach mep duoi anh 7 diem (moi anh thu cuoi that)
    // ban 39 (quan tri 08/12 "van lech yen ngua", 13:16 "cho no ngoi kieu khac dc k, ngoi kieu nay xau qua" - khung 3 ngoi ghe dui
    // dua ra truoc): nguoi cuoi giu tu the dung / dong tac cua game (khung buoc chan 2, ngoi 3, ngoi xom 4, nam 5 -> dung 0), mong
    // dat tren mat yen, phan than duoi mat yen KHONG ve (HdUi.vePhan cat cac mon than lop >= 10 o duong CAT diem tren chan) -> chan
    // khuat trong long thu nhu dang ngoi dang chan tren lung thu; tren yen thay tu hong tro len.
    static final int CAT = 7;                                       // hong nhan vat: 7 diem tren ban chan (khung dung)
    // ban 40 (quan tri 08/12 gui "huong dan chinh tu the thu cuoi": diem ngoi rieng tung thu, hong cham yen, lop than thu phia truoc
    // che cho tiep xuc): nguoi cuoi ha 1 diem (NANG 32: hong o 39 = mat yen do tren anh, truoc day ngoi tren mat yen 1 diem);
    // tam yen thu di dat (do tu phan yen toi khung dung): 0 Hon Don +1, 1 Bach Long +2, 2 Ngan Ha +2, 3 Anh Dao -2 (duong: ve phia dau).
    static final byte[] YEN_DAT = { 1, 2, 2, -2 };
    /** ban 57: dy chuan (khung dau) cua tung thu di dat / cua moi thu bay - dy tu may chu lech bao nhieu thi nguoi cuoi nhich bay nhieu */
    static final byte[] DY_DAT = { -69, -75, -75, -82, -83, -83 };    // ban 62: them con 4 / 5 (bo Tet) - truoc thieu nen doi co / dich thu khong keo nguoi cuoi theo
    static final int DY_BAY = -83;
    // canh nguoi dang cuoi kieu nhin ngang (HdUi.veCanhNghieng, quan tri gui anh mau "Da chinh lai"): goc canh lui CANH_LUI ve sau lung;
    // canh xa nhich CANH_XA_X ve phia dau, CANH_XA_Y len cao
    static final int CANH_LUI = 3, CANH_XA_X = 3, CANH_XA_Y = 3;
    static final int CANH_TIEN = 4;                                 // ban 46: duong cat canh nguoi cuoi tien 4 diem ve phia truoc truc canh
    static final int CANH_LUI45 = 1;                                // ban 45: nguoi cuoi ve nguyen canh, goc canh lui 1 diem sau lung
    static final boolean TRUOC_DAT = true;                          // thu di dat cung ve lop than truoc (che cho hong cham yen)
    static final int CANH_KIEU = 1;

    /** kieu canh nguoi dang cuoi: 0 = 2 canh chinh dien (sau than thu), 1 = nhin ngang 2 canh, 2 = nhin ngang 1 canh */
    public static int canhKieu() {
        return CANH_KIEU;
    }
    // So khung muot can tai khi khong ve lop truoc (chi 24 khung lop SAU).
    static final int M2_SAU = 24;
    // Ban 39: 20 THU CUOI BAY (quan tri 08/12 gui goi "thu cuoi bay", "moi thu cuoi nay deu co xe rach khong gian"; may chu lan 117+):
    // mon 20080..20099, anh goc B0 + b * 4 (b = 0..19), khung muot MUOT3 + b * 48 (bo cuc 48 khung nhu dai E). Bay, khong buoc chan:
    // khung theo thoi gian x Toc do game (bay tai cho THO, dang bay BAY ms / vong). Co lop TRUOC (dai than + yen ngay duoi mat yen).
    static final int B0 = 31400, B1 = 31480, MUOT3 = -25960, BAY = 760;
    static final int NE = (E1 - E0) / 4, NB = (B1 - B0) / 4;
    static final boolean TRUOC_BAY = true;
    private static final boolean[] duR = new boolean[NE + NB];      // [0, NE): thu cuoi di dat (dai E), [NE, NE + NB): thu bay
    private static final long[] xemR = new long[NE + NB];
    private static int kCuoi = -1;                                  // khung thu cua nguoi dang ve (canh vo cung nhip)
    private static final Hashtable phaR = new Hashtable();          // hn -> int[] {pha (phan nghin khung), moc ms}
    private static hn dangCuoi;                                     // nhan vat dang ve (giua cuoiTruoc .. cuoiSau)
    private static int truocId = -1;
    private static int truocDx, truocK, giuY = -1;

    // Ban 39 (quan tri 08/12: "cho no toc do theo game luon nhe, truoc co may con co canh bo di r nen h khong can nua"): thu cuoi
    // that khong con canh -> khung thu chay theo TOC DO GAME, khong theo dong ho: dang di thi chan buoc khop quang duong nhan vat di
    // that (G diem / nhip logic, 20 nhip / giay x Toc do game) - het canh than luot nhanh ma chan buoc cham; dung yen tho 1,25 s /
    // vong chia Toc do game. SAI = quang duong (don vi game) cua 1 vong di 12 khung, do tu ban chan cham dat cua khung dung 3D.
    static final int[] SAI = { 53, 63 };                            // 0 Hon Don: chan cham dat lui 21,5 diem nguon / khung x 0,409; 1 Bach Long x 0,485
    static final int SAI_MD = 58, THO = 1250;
    // Ban 39 (quan tri: "fix lai cai nguoi ngoi no bi lech thu", "cho no can bang"): mat yen nhun len xuong / xo toi lui theo tung
    // khung di (khung 3D: +-1,7 diem doc, +-1,3 diem ngang) ma nguoi cuoi truoc day dung yen -> yen truot duoi mong nguoi. Bang do lech
    // mat yen tung khung di (diem anh HD = nua don vi game; duong: ve phia dau thu / xuong duoi) cua tung con, lay tu ghe.json.
    private static final byte[][] YEN_X = {
        { -1, -2, -3, -2, -1, 0, 1, 2, 3, 2, 1, 0 },            // 0 Hon Don Bang Hoa
        { -2, -2, -3, -2, -1, 0, 2, 2, 3, 2, 1, 0 },            // 1 Bach Long
    };
    private static final byte[][] YEN_Y = {
        { 0, -3, -3, 0, 3, 3, 0, -3, -3, 0, 3, 3 },
        { 0, -4, -4, -1, 3, 3, 0, -3, -3, 1, 4, 3 },
    };
    // Ban 39: lop SAU cua thu khong ve ngay dau hn.a nua ma HOAN lai toi mon dau tien tu lop 4 tro len (veSauCho): hao quang (3) va do
    // lop 0 cua nguoi cuoi nam SAU thu (vong hao quang duoi chan ve o mat dat - vongDat); canh (5) + than nguoi ve de len thu nhu ban cu.
    // (Da thu: canh nam han sau thu -> nua duoi khuat, "treo tren dau"; cat doi canh 2 lop -> vet cat doc qua dau - quan tri khong chiu.)
    private static int sauId = -1;
    private static int sauX, sauY, sauDx, sauK, sauCon;
    private static boolean sauCho;
    private static int dichX, dichY;                                 // da translate nguoi cuoi (diem man hinh)

    /** mon thu cuoi that cua nhan vat (null: khong cuoi) */
    static fa thuCuoi(hn p) {
        try {
            if (p == null || p.V <= 0) {
                return null;
            }
            Object o = fx.a(p.V);
            if (!(o instanceof fa)) {
                return null;
            }
            fa f = (fa) o;
            if (f.g < 2000 || f.c == null || f.c.length < 4 || f.d == null || f.e == null
                    || !((f.c[0] >= E0 && f.c[0] < E1) || (f.c[0] >= B0 && f.c[0] < B1))) {
                return null;
            }
            return f;
        } catch (Throwable e) {
            return null;
        }
    }

    /** gr.a(Graphics) dau ham: thu cuoi that thi KHONG ve thu di theo (da ve duoi nguoi) */
    public static boolean boQua(gr p) {
        return p != null && thuCuoi(p.r) != null;
    }

    private static int phaCuoi;                                     // ban 66: pha (0 .. N * 1000 - 1) cua nguoi vua tinh o khungCuoi

    private static int khungCuoi(hn p, long nay, boolean di, int con, boolean bay, ThuBay tb) {
        int t = (int) (nay & 0x3fffffffL);
        int[] s = (int[]) phaR.get(p);
        if (s == null) {
            if (phaR.size() > 80) {
                phaR.clear();
            }
            s = new int[] { (p.hashCode() & 0x7fff) % (N * 1000), t };
            phaR.put(p, s);
        }
        int dt = t - s[1];
        if (dt < 0 || dt > 250) {
            dt = 50;                                                // app ra nen / may treo: coi nhu 1 nhip
        }
        s[1] = t;
        int x = TocDo.x < 1 ? 1 : TocDo.x;
        long buoc;                                                  // phan nghin khung trong dt ms
        if (bay || tb != null) {
            buoc = (long) dt * x * N * 1000 / (tb != null ? (di ? tb.msBay : tb.msDung) : di ? BAY : THO);       // thu bay: khong buoc chan, nhip theo toc do game
        } else if (di) {
            int g = p.G <= 0 ? 4 : p.G;
            int sai = con >= 0 && con < SAI.length ? SAI[con] : SAI_MD;
            buoc = (long) dt * g * 20 * x * N * 1000 / (1000L * sai);  // quang duong dt ms (don vi game) / sai * 12 khung
        } else {
            buoc = (long) dt * x * N * 1000 / THO;
        }
        s[0] = (int) ((s[0] + buoc) % (N * 1000));
        phaCuoi = s[0];
        return s[0] / 1000;
    }

    /** do lech mat yen khung k (diem anh HD = nua don vi game) -> diem man hinh theo ti le s */
    private static int yen(byte[][] b, int con, int k, int s) {
        if (con < 0 || con >= b.length || k < 0 || k >= N) {
            return 0;
        }
        int v = b[con][k] * s;
        return v >= 0 ? (v + 1) / 2 : -((-v + 1) / 2);
    }

    /** du n anh muot (tu m0) cua con thu o o idx da tai chua (lan dau / bi xoa: xin tai, 0.5 s xem lai 1 lan) */
    private static boolean duCuoi(int idx, int m0, int n) {
        long nay = System.currentTimeMillis();
        if (duR[idx]) {
            return true;
        }
        if (nay - xemR[idx] < 500 && nay >= xemR[idx]) {
            return false;
        }
        xemR[idx] = nay;
        boolean ok = true;
        for (int i = 0; i < n; i++) {
            f a = fx.b((short) (m0 + i));
            if (a == null || a.d == -1 || a.a == null) {
                ok = false;
            }
        }
        duR[idx] = ok;
        return ok;
    }

    /** may HD: anh thu cuoi 3D da tu co khoi / vien / bong -> bao may ve ve NGUYEN BAN (0x4855: khong khoi noi, khong bong do),
     *  ve xong tra lai che do vat the dong (0x4850). May J2ME that khong goi (setStrokeStyle chi nhan 0 / 1). */
    private static void nguyenBan(Graphics g, boolean bat) {
        if (!HdUi.hd()) {
            return;
        }
        try {
            g.setStrokeStyle(bat ? 0x4855 : 0x4850);
        } catch (Throwable e) {
        }
    }

    /** dang ve nguoi cuoi tren lung thu (giua cuoiTruoc .. cuoiSau): HdUi khong cho tung mon do cua nguoi do bong xuong
     *  (duong chan da bi nang len -> bong in len lung thu) */
    public static boolean dangVeCuoi() {
        return dangCuoi != null;
    }

    /** ve anh thu cuoi: mat dat cua anh (DAY diem tren mep duoi) dat dung diem neo (x, y) cua nhan vat */
    static boolean ve(Graphics g, int id, int x, int y, int dx, int k, int s) {
        f b = id >= 100000 ? AnhRong.hinh(id) : fx.b((short) id);            // ban 66: ma >= 100000 = ma hinh rong
        if (b == null || b.d == -1 || b.a == null) {
            return false;
        }
        if (id < 100000 && dx + b.b / 2 < -6) {
            dx = -(b.b / 2);                                    // ban 71: thu cap SSS tro len co hinh ma rong to hon hinh goc (dx theo hinh to) - trong luc cho tai thi ve hinh goc dung giua, khong lech
        }
        int dy = DAY - b.c;
        int xx = x * s + dx * s - (k == gx.J ? ((dx * gy.Y << 1) + b.b * gy.Y) : 0);
        nguyenBan(g, true);
        try {
            g.drawRegion(b.a, 0, 0, b.b, b.c, k, xx, (y + dy) * s, 0);
        } finally {
            nguyenBan(g, false);
        }
        return true;
    }

    /** ban 42: hinh thu chua tai xong -> luot ve nay an ca nguoi cuoi (khong de nguoi ngoi lo lung roi thu moi hien) */
    private static boolean anNguoi;

    public static boolean anNguoi() {
        return dangCuoi != null && anNguoi;
    }

    /** dau hn.a(Graphics) */
    public static void cuoiTruoc(hn p, Graphics g) {
        AnhRong.di = p != null && p.H == 1;         // ban 69: mon co vong khung rieng luc di (sieu xe)
        hqP = null;
        hqLop = 0;
        dangCuoi = null;
        anNguoi = false;
        sauCho = false;
        kCuoi = -1;
        VaoKhu.truoc(p, g);                         // ban 38: khe nut khong gian luc nhan vat xuat hien trong khu
        try {
            fa f = thuCuoi(p);
            if (f == null || p.L) {
                if (!p.L) {
                    XuongThu.khongCuoi(p, g);           // ban 46: thu vua bi cat -> chui vao khe nut, nguoi ha xuong dat
                }
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            boolean bay = f.c[0] >= B0;
            int con = bay ? (f.c[0] - B0) >> 2 : (f.c[0] - E0) >> 2;
            int idx = bay ? NE + con : con;
            int m0 = bay ? MUOT3 + con * M2 : con >= E_MOI ? MUOT2B + (con - E_MOI) * M2 : MUOT2 + con * M2;      // ban 60: dai moi cho thu di dat con >= 4
            boolean di = p.H == 1;
            ThuBay tb = ThuBay.cua(f.g);                            // ban 66: thu muot (may chu gui) - thu bay va ca thu di dat (Ky Lan / Bach Ho Nghenh Xuan)
            int k = khungCuoi(p, System.currentTimeMillis(), di, con, bay, tb);
            int sau, truoc = -1, nhun = 0;
            boolean coTruoc = bay ? TRUOC_BAY : TRUOC_DAT;
            boolean muot = tb == null && duCuoi(idx, m0, coTruoc ? M2 : M2_SAU);
            if (tb != null) {
                fx.b(f.c[3]);                                       // ban 71: xin hinh goc TRUOC 24 khung lon -> mang cham van thay thu ngay, khong phai cho tai xong moi hien nguoi
            }
            int maThu = tb == null ? 0 : tb.hinh(di, phaCuoi);
            if (maThu != 0) {
                sau = maThu;
                nhun = tb.nhun(phaCuoi);
            } else if (muot) {
                sau = m0 + (di ? 12 : 0) + k;
                if (coTruoc) {
                    truoc = m0 + 24 + (di ? 12 : 0) + k;
                }
            } else {
                sau = f.c[di ? (k < 6 ? 0 : 1) : 3];
            }
            // ban 42 (quan tri 08/12 17:22: "xe rach xong sau day van chua muot"): hinh thu dang tai -> an nguoi cuoi toi khi co hinh
            try {
                f b0 = sau >= 100000 ? AnhRong.hinh(sau) : fx.b((short) sau);
                anNguoi = b0 == null || b0.d == -1 || b0.a == null;
            } catch (Throwable e2) {
                anNguoi = false;
            }
            int dx = f.d[0];
            int huong = p.K == gx.J ? gx.J : 0;     // chi 0 (phai) / 2 (trai): huong la tu may chu khong duoc lat doc anh thu
            // lop sau: hoan toi mon dau tien cua than nguoi (veSauCho) -> canh / hao quang nguoi cuoi nam sau than thu
            XuongThu.nho(p, sau, dx, huong);         // ban 46
            sauId = sau;
            sauX = p.aw;
            sauY = p.ax;
            sauDx = dx;
            sauK = huong;
            sauCon = idx;
            sauCho = true;
            kCuoi = k;
            // nguoi cuoi: nang len mat yen + theo mat yen nhun / xo cua khung di (lat ngang khi quay trai)
            int ox = 0, oy = 0;
            if (!bay && con < YEN_DAT.length) {
                ox = YEN_DAT[con] * s;                          // ban 40: tam yen rieng tung thu
            }
            if (muot && di && !bay && con < E_MOI) {              // ban 60: thu moi (con >= 4) ve yen dung yen 1 cho ca luc di -> nguoi khong nhun theo bang cu
                ox += yen(YEN_X, con < YEN_X.length ? con : 0, k, s);       // thu 2, 3 cung bo khung di voi thu 0
                oy = yen(YEN_Y, con < YEN_Y.length ? con : 0, k, s);
            }
            if (nhun != 0) {
                int v = nhun * s;                               // diem anh HD = nua don vi game
                oy = v >= 0 ? (v + 1) / 2 : -((-v + 1) / 2);
            }
            if (huong == gx.J) {
                ox = -ox;
            }
            dichX = ox;
            // ban 57 (quan tri 11/12 14:56 "vi tri ngoi thu cuoi cung chinh duoc luon dung k"): quan tri dich hinh thu len / xuong o trang
            // quan tri (Vi tri do) -> dy cua mon lech khoi so chuan. Thu van dung tren mat dat, NGUOI CUOI nhich nguoc lai bay nhieu diem
            // (thu xuong 3 = nguoi ngoi cao hon 3). Ngang: thu ve theo dx cua mon nen tu lech theo.
            int lechYen = 0;
            try {
                int chuan = bay ? DY_BAY : (con >= 0 && con < DY_DAT.length ? DY_DAT[con] : f.e[0]);
                lechYen = f.e[0] - chuan;
                // ban 62 (quan tri 13/12 20:58 "chinh nho di thi no bi ngoi tren khong trung, add vo vi tri nguoi ngoi"): cho ngoi rieng tung
                // thu cuoi do quan tri dat (S_O_CO, duong = len) cong them, khong dich hinh con thu
                lechYen += OAnh.ngoi(f.g);
                if (lechYen < -48) {
                    lechYen = -48;
                } else if (lechYen > 48) {
                    lechYen = 48;
                }
            } catch (Throwable e3) {
                lechYen = 0;
            }
            dichY = oy - (NANG + lechYen) * s;
            NgoiNgang.dau();
            if (NgoiNgang.BAT) {
                dichY += NgoiNgang.HA * s;           // ban 41: than ngoi nhin ngang - ha ca nguoi cho mong cham yen
            }
            g.translate(dichX, dichY);
            dangCuoi = p;
            truocId = truoc;
            truocDx = dx;
            truocK = huong;
            giuY = p.y;
            int kh = p.y;
            if (kh >= 2 && kh <= 5) {
                p.y = 0;                            // buoc chan / ngoi ghe / ngoi xom / nam -> khung dung (chan khuat duoi mat yen)
            }
        } catch (Throwable e) {
        }
    }

    /**
     * HdUi.vePhan truoc moi mon cua nguoi dang cuoi: toi mon dau tien tu lop 4 (canh 5, than 10..) thi ve lop sau cua thu (bo translate
     * nguoi cuoi tam thoi). Cac mon lop thap hon (hao quang 3, do lop 0) da ve truoc do -> nam sau thu.
     */
    public static void veSauCho(Graphics g) {
        if (!sauCho || dangCuoi == null) {
            return;
        }
        sauCho = false;
        try {
            int s = js.ay <= 0 ? 1 : js.ay;
            g.translate(-dichX, -dichY);
            try {
                if (!ve(g, sauId, sauX, sauY, sauDx, sauK, s)) {
                    duR[sauCon] = false;
                    xemR[sauCon] = 0;
                    truocId = -1;
                }
            } finally {
                g.translate(dichX, dichY);
            }

        } catch (Throwable e) {
        }
    }

    /**
     * Hao quang (lop 3) dang VONG / HOA / SAO trai duoi chan (khung dy >= -26; hao quang lua / hat quanh than cao hon): nguoi dang
     * cuoi thi ve o MAT DAT duoi chan thu (xuongDat), khong nang theo nguoi - truoc day vong nam lo lung ngang lung thu.
     */
    public static boolean vongDat(ld p, int a) {
        try {
            if (dangCuoi == null || p == null || p.j != 3 || !(p instanceof fa)) {
                return false;
            }
            fa f = (fa) p;
            if (laHqTet(p)) {
                return true;                                    // ban 60: hao quang duoi chan (khung cao 90, dy -75) luon nam o mat dat
            }
            if (f.g >= 28240 && f.g < 28280) {
                return true;                                    // ban 72: 40 hao quang Tet Dinh Mui (rong, phuong, lan, den, trong... quanh vanh)
            }
            return f.e != null && a >= 0 && a < f.e.length && f.e[a] >= -31;       // ban 57: -26 -> -31 (hao quang bo suu tap lui 5 diem o may chu lan 200)
        } catch (Throwable e) {
            return false;
        }
    }

    /** xuong = true: bo nang nguoi cuoi (ve o mat dat); false: nang lai */
    public static void xuongDat(Graphics g, boolean xuong) {
        if (xuong) {
            g.translate(-dichX, -dichY);
        } else {
            g.translate(dichX, dichY);
        }
    }

    /** truoc moi return cua hn.a(Graphics) */
    public static void cuoiSau(hn p, Graphics g) {
        AnhRong.di = false;
        XuongThu.sau(g);                            // ban 46
        try {
            if (dangCuoi != null && dangCuoi == p) {
                veSauCho(g);                        // phong khi nguoi khong co mon than nao (khong xay ra): van ve thu
                NgoiNgang.xa(g, null);              // ban 41: nguoi khong co mon dau nao -> than nhin ngang ve o day
                boolean ngang = NgoiNgang.daVe();
                dangCuoi = null;
                int s = js.ay <= 0 ? 1 : js.ay;
                g.translate(-dichX, -dichY);
                dichX = dichY = 0;
                if (giuY >= 0) {
                    p.y = giuY;
                    giuY = -1;
                }
                if (truocId != -1 && !ngang) {      // ban 41: than nhin ngang -> chan vat ngoai suon thu, khong ve lop truoc de len
                    ve(g, truocId, p.aw, p.ax, truocDx, truocK, s);
                }
            }
        } catch (Throwable e) {
        }
        sauCho = false;
        kCuoi = -1;
        boolean an = anNguoi;
        anNguoi = false;
        if (!an) {
            hqTruoc(g);                             // ban 60: lop truoc cua hao quang Tet
        } else {
            hqP = null;
        }
        VaoKhu.sau(p, g);                           // ban 38: tra vung cat (sau lop truoc cua thu cuoi), hat sang
    }

    /** ir: dau chon (ae.d) tren dau nguoi dang chon (ir.p) - nguoi dang cuoi thu that: nang len NANG diem nhu nguoi cuoi */
    public static void dauChon(Graphics g, Image im, int x, int y, int a) {
        try {
            js q = ir.p;
            if (q instanceof hn && !((hn) q).L && thuCuoi((hn) q) != null) {
                y -= NANG * gy.Y;
            }
        } catch (Throwable e) {
        }
        g.drawImage(im, x, y, a);
    }

    /** ban 44: menu bieu tuong (cd) ve lai nhan vat cua minh o mat dat - dang cuoi thu that thi bo (canh da ve nguoi ngoi tren thu) */
    public static void veMenu(hn p, Graphics g, int x, int y, boolean b) {
        try {
            if (p != null && !p.L && thuCuoi(p) != null) {
                return;
            }
        } catch (Throwable e) {
        }
        p.a(g, x, y, b);
    }

    /** hn.a(Graphics): bong chan nhan vat (ir.r) - dang cuoi thi bo (thu cuoi co bong rieng duoi chan) */
    public static void bong(Graphics g, Image im, int x, int y, int a) {
        if (dangCuoi != null) {
            return;
        }
        g.drawImage(im, x, y, a);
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
