import java.io.DataInputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/**
 * Ban 67 (lan 277) - KHUNG CHUNG cua cac tro moi trong sanh OnGame: Poker (PokerBan), Bai Mau (MauBan), Dua Xe (XeBan), ban 68: To 3 Cay (BaCayBan).
 * Phong, ban, ghe ngoi, san sang, bat dau, muc cuoc, mat khau, moi ra, ket ban, chat, tien bay: do lop goc kx lo san (y nhu Tien Len).
 * Lop con chi viet PHAN TRONG VAN: tu goi 20 (bat dau) toi goi 51 (het van) + nut "Tiep tuc".
 *
 * 3 luong cung cham vao ban: mang (a(jr)), vong lap game (k(), l()), ve (a(Graphics)). Quy tac: tao doi tuong moi roi gan MOT tham chieu,
 * khong sua mang dang duoc ve. Ve KHONG duoc doi trang thai (NoiKhung ve them khung xen giua) - moi chuyen dong tinh tu System.currentTimeMillis().
 * 1 nhip k() KHONG phai 50 ms that (nguoi choi dat duoc toc do game x1..x10).
 * Ten truong: khong trung i j k l m n o p q r s t u v w x y z A..J cua kx ; trong lop con cua kx, ac..ax la TRUONG nen khong goi duoc lop cung ten
 * (aw, ae...) -> nho VeBan.
 */
public abstract class KhungBan extends kx implements kk {

    /** k = 0 Poker, 1 Bai Mau, 2 Dua Xe, 3 To 3 Cay. O sanh ae.i = 4 + k ; ma tro voi may chu = MA[k] */
    static final int[] MA = {23, 24, 25, 26};
    static final int[] SO_GHE = {7, 4, 5, 7};               // ban 72 (quan tri "poker 3 cay lieng thanh 7 nguoi choi"): Poker, To 3 Cay 4 -> 7 ghe
    static final String[] TEN = {"Poker", "B\u00e0i M\u00e0u", "\u0110ua Xe", "T\u1ed1 3 C\u00e2y"};
    private static final KhungBan[] BAN = new KhungBan[MA.length];

    /** goi rieng trong van, ca 2 chieu: [phong][ban][muc]... */
    static final int LENH = 101;
    /** so lenh cho nut mem cua lop con: 60..99 */
    static final int NUT_GIUA = 60, NUT_PHAI = 61;

    /** ghe[cho] = diem chan nhan vat luc CHO (0 trai / tren, ..., 2 = minh). 4 ghe: kx.F ; 5 ghe: ghe5() ; 7 ghe: ghe7() */
    static dr[] ghe;
    /** 0 Poker, 1 Bai Mau, 2 Dua Xe, 3 To 3 Cay */
    final int tro;
    /** muc cuoc cua ban: dung tu luc BAT DAU van (goi 20). Luc cho kx tu giu va tu ve (truong private), goi 19 khong bao cho lop nay */
    int mucCuoc;

    KhungBan(int tro) {
        super();                    // kx() goi e() (xep ghe) khi cac truong cua lop con con = 0 / null
        this.tro = tro;
    }

    // ------------------------------------------------------------------ moc tu lop goc (PatchTro67)

    /** ae.m(): cx.b(n) -> cx.b(KhungBan.maTro(n, ae.i)) : o sanh -> ma tro */
    public static int maTro(int cu, int sanh) {
        int k = sanh - 4;
        return k >= 0 && k < MA.length ? MA[k] : cu;
    }

    /** kn.a(jr) goi 61 (may chu cho vao tro): true = tro cua minh, kn xin danh sach phong nhu thuong */
    public static boolean moTro(int ma) {
        for (int k = 0; k < MA.length; k++) {
            if (MA[k] == ma) {
                kx.H = SO_GHE[k];                                       // TRUOC khi tao ban: kx() goi e()
                kx.j = kx.k = kx.l = false;
                if (BAN[k] == null) {
                    BAN[k] = k == 0 ? (KhungBan) new PokerBan() : k == 1 ? (KhungBan) new MauBan() : k == 2 ? (KhungBan) new XeBan() : new BaCayBan();
                }
                jp.e = kx.H >= 5 ? jp.d : jp.c;                         // bo hinh ban o danh sach ban: 4 hay 5 ghe ; 7 ghe: hinh 5 ghe + chu so nguoi (veHinhBan)
                el.c = TEN[k];                                          // tieu de "Phong <TEN>"
                kn.d = BAN[k];
                kn.a.c = BAN[k];
                return true;
            }
        }
        return false;
    }

    /** kn.a(jr) goi 7: chu muc cuoc o danh sach ban ; 20.000.000 -> 20tr, 2.500.000 -> 2.5tr, 500.000 -> 500k (o ban man 240 chi rong 80) */
    public static String gonTien(int v) {
        if (v >= 1000000 && v % 100000 == 0) {
            int le = v % 1000000 / 100000;
            return v / 1000000 + (le == 0 ? "" : "." + le) + "tr ";
        }
        return v >= 10000 && v % 1000 == 0 ? v / 1000 + "k " : main.a.b(v);
    }

    /** kx.b / kx.e: muc cuoc o phong cho "1.000.000 xu" (truoc la "1000000XU": 2 trieu va 20 trieu nhin nhu nhau) */
    public static String tienPhong(int v) {
        return VeBan.so(v) + " ";
    }

    /** kn.a(jr) goi 52: chu tien bay, giu trong man hinh, chay duoc ca o ghe thu 5 */
    public static void bayTien(int id, int v) {
        hn h = kx.h(id);
        if (h != null && h.O != null && main.a.r instanceof KhungBan && !PkVe.coChu(h)) {
            h.O = null;                             // chu rong: game goc (kx.a, ngay truoc ham nay) vua tao 1 bong trang rong ; bo ngay o day, doi toi luc ve thi con loe len 1 khung
        }
        if (h != null && v != 0) {
            main.a.a(v, giua(h.aw, main.a.O.a(v > 0 ? "+" + v : String.valueOf(v)) / 2 + 2), h.ax, -1, -1);
        }
    }

    /** x doi vao trong de vat rong 2 * r, tam x, nam gon trong man */
    static int giua(int x, int r) {
        return x < r ? r : x > main.a.m - r ? main.a.m - r : x;
    }

    /** HdUi.nenPhong: vong ghe trong ; null = phong cua game goc (kx.F) */
    public static dr[] gheVe() {
        return main.a.r instanceof KhungBan ? ghe : null;
    }

    /** dang choi 1 van, khong co hop thoai / menu / o chat nao che ? */
    static boolean dangChoi() {
        return main.a.r instanceof KhungBan && kx.j && !kx.l && main.a.t == null && main.a.v == null && main.a.A == null && !im.c;
    }

    /**
     * KeyTap.xep (luong su kien, NGAY luc cham - khong doi toi nhip sau): loai 0 nhan, 1 keo, 2 nha. Lop con tra ve true = da nhan,
     * game goc khong thay lan cham nay. Dung cho tro can phan xa nhanh (Dua Xe) ; mac dinh khong dung.
     */
    public static boolean chamNgay(int loai, int x, int y) {
        try {
            if (main.a.r instanceof KhungBan) {
                return ((KhungBan) main.a.r).cham1(loai, x, y);
            }
        } catch (Throwable e) {
            e.printStackTrace();
        }
        return false;
    }

    /** KbHook.ngon2 (luong su kien): ngon tay thu hai (app), loai 0 nhan, 1 keo (ban 69), 2 nha ; true = da nhan */
    public static boolean ngonHai(int loai, int x, int y) {
        try {
            if (main.a.r instanceof KhungBan) {
                return ((KhungBan) main.a.r).cham2(loai, x, y);
            }
        } catch (Throwable e) {
            e.printStackTrace();
        }
        return false;
    }

    /** nut mem / MENU. Lop con nhan so cua minh (60..89), con lai goi super */
    public void a(int n, int e) {
        if (n == 0) {                               // MENU: y nhu kx.a(0, ..) + "Luat choi"
            int co = 0;
            for (int i = 0; i < kx.H; i++) {
                if (((hn) kx.m.elementAt(i)).w != -1) {
                    co++;
                }
            }
            Vector v = new Vector();
            if (kx.r == main.GameMidlet.i.w && !kx.j) {
                v.addElement(new by(kf.ab, 1));
                if (co > 1) {
                    v.addElement(new by(kf.v, 2));
                }
            }
            if (co > 1) {
                v.addElement(new by(kf.y, 3));
            }
            v.addElement(new by(kf.q, 4));
            v.addElement(new by(kf.u, 5));          // "Roi ban" truoc: bang chi thay 5 dong, chu ban dang co khach da du 5
            v.addElement(new by("Lu\u1eadt ch\u01a1i", new KbLuat(MA[tro])));
            le.a().a(v, 0);
            return;
        }
        super.a(n, e);
    }

    // ------------------------------------------------------------------ LOP CON VIET (trong van)

    /** goi 20 sau phan chung [giay byte][muc int]: doc phan rieng, dat trang thai moi, this.n (id nguoi toi luot), kx.t (han, ms), this.ad / this.ae */
    abstract void batDau(DataInputStream d) throws Exception;

    /** goi 101: [phong][ban] da doc, muc = byte dau */
    abstract void tin(int muc, DataInputStream d) throws Exception;

    /** goi 51: het van, ket qua. Tien cong / tru toi bang goi 52 (kn tu bay chu). Sau ham nay nut giua thanh "Tiep tuc" */
    abstract void ketThuc(DataInputStream d) throws Exception;

    /** xoa sach trang thai van (vao ban, roi ban, bam Tiep tuc, truoc van moi) - co the bi goi khi cac truong con null */
    abstract void xoaVan();

    /** ve ban choi, duoi nhan vat (kx.j) */
    abstract void veBan(Graphics g);

    /** ve bai / quan / chu, tren nhan vat (kx.j) */
    abstract void veVan(Graphics g);

    /** moi nhip khi dang trong van (ca luc hien ket qua) */
    void nhip() {
    }

    /** phim + cham khi dang trong van (vong lap game ; khong goi khi mo hop thoai / menu / o chat). Nut: VeBan.bam(x, y, w, h) */
    void dieuKhien() {
    }

    /** cho dung luc dang choi (null = nhu luc cho) */
    dr[] gheVan() {
        return null;
    }

    boolean cham1(int loai, int x, int y) {
        return false;
    }

    boolean cham2(int loai, int x, int y) {
        return false;
    }

    // ------------------------------------------------------------------ xep cho

    /** goi boi kx() va main.a.b() (doi co man: ban phim ao, xoay may) */
    public void e() {
        super.e();
        ghe = kx.H <= 4 ? kx.F : kx.H == 7 ? ghe7() : ghe5();
        if (kx.H <= 4 && !HdUi.hd() && kx.F[0].b < 62) {    // do hoa thuong: "OK" / "CHU" tren dau nguoi ngoi tren bi cat mat dinh (ban HD: HdUi.ghe da sua). Bang rieng, khong sua kx.F cua Tien Len
            ghe = new dr[]{new dr(kx.F[0].a, 62, kx.F[0].c), kx.F[1], kx.F[2], kx.F[3]};
        }
        if (kx.j || kx.k) {
            f();
        }
    }

    /** 5 ghe: 0 trai tren, 1 trai duoi, 2 minh, 3 phai duoi, 4 phai tren ; 2 ghe tren khong cao hon y = 100 (dau + ten + "CHU" can 68 diem) */
    static dr[] ghe5() {
        int cy = main.a.q / 2, d = main.a.q / 8, u = main.a.q * 15 / 100;
        int yt = cy - (d < 45 ? 45 : d), yd = cy + (u < 60 ? 60 : u), ym = main.a.q - main.a.T - 10;
        if (yt < 100) {
            yt = 100;
        }
        if (yd > ym - 10) {
            yd = ym - 10;
        }
        return HdUi.ghe(new dr[]{new dr(22, yt, 0), new dr(22, yd, 0), new dr(main.a.o, ym, 2), new dr(main.a.m - 22, yd, 1), new dr(main.a.m - 22, yt, 1)});
    }

    /** ban 72, 7 ghe: 2 minh ; di vong tu tay phai minh: 3 phai duoi, 4 phai tren, 5 tren phai, 6 tren trai, 0 trai tren, 1 trai duoi. Man ngang: 2 ben + 2 tren ; man dung: moi ben 3 */
    static dr[] ghe7() {
        int w = main.a.m, h = main.a.q, ym = h - main.a.T - 10, x = 22;
        boolean hd = HdUi.hd();
        int dau = hd ? 100 : 66;                                               // dau + ten + "CHU" tren hang cao nhat
        dr[] g;
        if (w * 5 >= h * 6) {
            int yd = ym - 12, y0 = dau + (yd - dau) / 4, xt = w / 7 < 52 ? 52 : w / 7, yt = hd ? 74 : 62;
            g = new dr[]{new dr(x, y0, 0), new dr(x, yd, 0), new dr(main.a.o, ym, 2), new dr(w - x, yd, 1), new dr(w - x, y0, 1), new dr(w / 2 + xt, yt, 1), new dr(w / 2 - xt, yt, 0)};
        } else {
            int yd = ym - 34, trai = hd ? dau : dau + 44;                      // do hoa thuong: goc trai tren la hinh ban phim + chat
            g = new dr[]{new dr(x, (trai + yd) / 2, 0), new dr(x, yd, 0), new dr(main.a.o, ym, 2), new dr(w - x, yd, 1), new dr(w - x, (dau + yd) / 2, 1), new dr(w - x, dau, 1), new dr(x, trai, 0)};
        }
        return HdUi.ghe(g);
    }

    /**
     * Ban 72, ban 7 ghe: cho ngoi TRONG VAN cua tung ghe (-1 = khong choi van nay). Tu 4 nguoi tro xuong xep nhu ban 4 ghe cu: 0 tren, 1 trai, 2 minh, 3 phai ;
     * tu 5 nguoi: 7 cho (nhu ghe7()) ; 6 nguoi thi hang tren chi co cho 5 (lop ban dat no ra giua). Vong di luon la 2 (minh), 3, 4, 5, 6, 0, 1. Tinh 1 lan luc bat dau van, giu toi het van.
     */
    static int[] xepGhe(int minh, boolean[] choi) {
        int n = choi.length, so = 0;
        int[] c = new int[n];
        for (int i = 0; i < n; i++) {
            c[i] = -1;
            so += choi[i] ? 1 : 0;
        }
        int[] thu = so <= 2 ? new int[]{0} : so == 3 ? new int[]{3, 1} : so == 4 ? new int[]{3, 0, 1} : so == 5 ? new int[]{3, 5, 6, 1} : so == 6 ? new int[]{3, 4, 5, 0, 1} : new int[]{3, 4, 5, 6, 0, 1};       // 5, 6 nguoi: don cho can hai ben, ghe trong khong de ho mot phia
        int k = 0;
        for (int j = 1; j < n; j++) {
            int i = (minh + j) % n;
            if (choi[i]) {
                c[i] = thu[k++];
            }
        }
        if (minh >= 0 && minh < n && choi[minh]) {
            c[minh] = 2;
        }
        return c;
    }

    /** ban 72: van nay tu 5 nguoi -> kieu xep 7 cho */
    static boolean dong(boolean[] choi) {
        int so = 0;
        for (int i = 0; i < choi.length; i++) {
            so += choi[i] ? 1 : 0;
        }
        return so > 4;
    }

    /** cho cua ghe trong van dang choi (lop con co kieu xep rieng thi viet lai) ; -1 = khong ve */
    int choVan(int ghe) {
        return kx.x[ghe];
    }

    /** 7 cham quanh ban, tu dinh di theo chieu kim dong ho: cos, sin x 1000 */
    private static final short[] CHAM = {0, -1000, 782, -623, 975, 223, 434, 901, -434, 901, -975, 223, -782, -623};

    /** ban 72 (PatchBay72: jp.c(Graphics) goi thay ht.a): hinh ban o danh sach ban. Ban 7 ghe ve tay: bao nhieu nguoi la bay nhieu cham vang to */
    public static void veHinhBan(ht h, int khung, int x, int y, int lat, int neo, Graphics g, dl d) {
        if (kx.H != 7) {
            h.a(khung, x, y, lat, neo, g);
            return;
        }
        int u = gy.Y, w = 52 * u, c = 30 * u, co = d.c < 2 || d.c > 7 ? 7 : d.c;
        g.setColor(0x0B6E6E);
        g.fillArc(x - w / 2, y - c / 2, w, c, 0, 360);
        g.setColor(0xFFFFFF);
        g.drawArc(x - w / 2, y - c / 2, w, c, 0, 360);
        g.drawArc(x - w / 2 + 1, y - c / 2 + 1, w - 2, c - 2, 0, 360);
        for (int i = 0; i < co; i++) {
            int px = x + CHAM[2 * i] * (w / 2 - 8 * u) / 1000, py = y + CHAM[2 * i + 1] * (c / 2 - 7 * u) / 1000, r = i < khung ? 4 * u : 2 * u;
            g.setColor(i < khung ? 0xFFD54A : 0xFFFFFF);
            g.fillArc(px - r, py - r, 2 * r, 2 * r, 0, 360);
        }
    }

    /** dat moi nguoi vao cho cua minh */
    public void f() {
        dr[] g = kx.j ? gheVan() : null;
        if (g == null) {
            g = ghe;
        }
        if (g == null || kx.m == null || !kx.j && g.length < kx.H) {
            return;                                 // goi tu kx.e() truoc khi ban san sang
        }
        Cam.datNgang(0);                            // may quay ve 0, 0: chu tien bay ve theo may quay
        Cam.datDoc(0);
        Cam.dich(-Cam.x(), 0);
        for (int i = 0; i < kx.H && i < kx.m.size(); i++) {
            hn h = (hn) kx.m.elementAt(i);
            if (h == null || h.w == -1) {
                continue;
            }
            int k = kx.j ? choVan(i) : kx.x[i];
            if (k < 0 || k >= g.length) {
                continue;
            }
            h.h = 0;
            h.b((byte) 0);                          // dung
            h.f(h.H);
            h.a(g[k].a, g[k].b);                    // vi tri + dich di toi
            h.K = h.t = quay(k);
        }
    }

    /** huong nhin cua nguoi o cho k: 0 = sang phai, 2 (gx.J) = sang trai */
    byte quay(int k) {
        return (byte) (k >= 2 && (kx.H != 7 || k <= 5) ? gx.J : 0);
    }

    // ------------------------------------------------------------------ vong doi

    /** goi 8: vao ban */
    public void a(byte phong, byte ban, int chu, int muc, Vector v) {
        kx.j = kx.k = kx.l = false;
        mucCuoc = muc;
        xoaVan();
        super.a(phong, ban, chu, muc, v);
    }

    /**
     * Ghe may chu -> cho tren man (kx.x). kx.n(): minh luon o cho 2 ; con dung 2 nguoi thi nguoi kia ra cho 0 va MOI ghe trong cung = 0
     * -> o day cho ghe trong nhan cho con trong that. Dang choi thi khong ai doi cho.
     */
    public void n() {
        for (int i = 0; i < kx.H && i < kx.m.size(); i++) {
            sapLop((hn) kx.m.elementAt(i));
        }
        if (kx.j && kx.x.length == kx.H) {
            return;
        }
        super.n();
        int[] x = new int[kx.H];
        boolean[] co = new boolean[kx.H];
        for (int i = 0; i < kx.H; i++) {
            if (((hn) kx.m.elementAt(i)).w != -1) {
                x[i] = kx.x[i];
                co[x[i]] = true;
            }
        }
        int k = 0;
        for (int i = 0; i < kx.H; i++) {
            if (((hn) kx.m.elementAt(i)).w == -1) {
                while (k < kx.H - 1 && co[k]) {
                    k++;
                }
                x[i] = k;
                co[k] = true;
            }
        }
        kx.x = x;
    }

    /** quan ao dung thu tu lop (kn khong sap ; man ban do thi co) */
    private static void sapLop(hn h) {
        try {
            if (h != null && h.w != -1 && h.e != null) {
                h.h();
            }
        } catch (Throwable e) {
        }
    }

    public void a_() {
        super.a_();                                 // j = k = l = false, t = u = 0
        xoaVan();
    }

    /** nut "Tiep tuc" sau van -> ve phong cho */
    public void g() {
        a_();
        super.g();
        n();
        f();
    }

    /** nguoi choi ngoi ghe may chu i (null = ghe trong) */
    static hn nguoi(int i) {
        if (kx.m == null || i < 0 || i >= kx.m.size()) {
            return null;
        }
        hn h = (hn) kx.m.elementAt(i);
        return h == null || h.w == -1 ? null : h;
    }

    // ------------------------------------------------------------------ goi tin (luong mang)

    public void a(jr m) {
        try {
            DataInputStream d = m.b();
            byte phong = d.readByte(), ban = d.readByte();
            if (!kx.a(phong, ban)) {
                return;                             // khong phai ban cua minh
            }
            switch (m.a) {
                case 20:
                    int giay = d.readByte() & 0xff;
                    mucCuoc = d.readInt();
                    kx.r();                         // bo co OK cua moi nguoi
                    kx.k = kx.l = false;            // kx.k = true thi "Roi ban" khong hoi lai
                    dongLuat();
                    kx.v = giay;
                    kx.t = 0;
                    this.n = -1;
                    this.ad = null;
                    this.ae = null;
                    xoaVan();
                    batDau(d);
                    kx.j = true;                    // sau cung: luong ve chuyen sang man choi o day
                    f();
                    main.a.h();                     // dong "Xin cho"
                    return;
                case LENH:
                    tin(d.readByte(), d);
                    return;
                case 51:
                    ketThuc(d);
                    kx.t = 0;
                    kx.l = true;
                    this.ad = kx.C;                 // "Tiep tuc" -> lenh 3 -> g()
                    this.ae = null;
                    main.a.h();
                    return;
                default:
            }
        } catch (Throwable e) {
            System.out.println("[" + TEN[tro] + "] tin " + m.a + ": " + e);
            e.printStackTrace();
        }
    }

    /** ban 68: van bat dau ma bang "Luat choi" con mo thi dong lai, khong thi no nuot het cham va het gio cua minh troi qua sau bang */
    private static void dongLuat() {
        try {
            if (jb.a != null && main.a.A == jb.a) {
                main.a.A = null;
                jb.a = null;
            }
        } catch (Throwable e) {
        }
    }

    // ------------------------------------------------------------------ nhip + dieu khien (vong lap game)

    public void k() {
        super.k();
        if (main.a.l % 20 == 10) {                  // quan ao con dang tai luc sap lop
            for (int i = 0; i < kx.H && i < kx.m.size(); i++) {
                hn h = (hn) kx.m.elementAt(i);
                if (h != null && h.aD) {
                    sapLop(h);
                }
            }
        }
        if (!kx.j && !kx.k) {
            q();                                    // "Bat dau" / "San sang" / "Khong s.sang"
            this.ae = null;
            return;
        }
        if (kx.t != 0 && !kx.l) {
            kx.u = System.currentTimeMillis();
        }
        // luong mang doi van (goi 20 / 51) dung luc vong lap game dang dat nut -> nut cu ket lai: moi nhip xem lai cho dung
        if (kx.l) {
            if (this.ad != kx.C) {
                this.ad = kx.C;                     // "Tiep tuc"
                this.ae = null;
            }
        } else if (kx.j) {
            if (this.ad != null && this.ad.c < NUT_GIUA) {
                this.ad = null;                     // "Bat dau" / "San sang" cua phong cho
            }
            if (this.ae != null && this.ae.c < NUT_GIUA) {
                this.ae = null;
            }
        }
        nhip();
    }

    public void l() {
        super.l();                                  // chat, thu, nut mem
        if (kx.j) {
            dieuKhien();
        }
    }

    // ------------------------------------------------------------------ ve

    public void a(Graphics g) {
        b(g);
        super.a(g);                                 // thong bao, nut mem / nut HD, "12+", hinh ban phim + chat
        main.a.c(g);
        for (int i = 0; i < kx.H; i++) {            // bong chat len tren MENU, nut chat: dong dau cua cau dai khong bi che ; goi 52 khong kem chu tao bong rong: khong ve
            hn h = nguoi(i);
            fh o = h == null ? null : h.O;
            String[] d = o == null ? null : o.d;
            if (d != null && d.length > 0 && (d.length > 1 || d[0] != null && d[0].trim().length() > 0)) {
                o.a(g);
            }
        }
    }

    public void b(Graphics g) {
        super.b(g);                                 // nen ; luc cho: "P: - B:", muc cuoc, (HD) ban ni + vong ghe
        boolean van = kx.j || kx.k;
        if (van) {
            veBan(g);
        }
        veNguoi(g);
        if (van) {
            veVan(g);
        }
        kx.d(g);                                    // bong chat ve lai tren cung
        main.a.c(g);
    }

    /** nhan vat o cho cua minh + ten ; luc choi: tien duoi chan. Lop con co the viet lai */
    void veNguoi(Graphics g) {
        for (int i = 0; i < kx.H; i++) {
            hn h = nguoi(i);
            if (h == null) {
                continue;
            }
            h.a(g, h.aw, h.ax, false);                                      // than + do mac + bong chat
            h.a(g, giua(h.aw, h.aG / 2 + 8), h.ax);                         // bieu tuong nhom + ten
            kx.a(g, giua(h.aw, 21), h.ax - 50, 3, h);                       // "CHU" / "OK" luc cho: rong 39, ghe sat mep man 240 khong bi cat
            if (kx.j) {
                String t = main.a.b(h.c());
                main.a.Q.a(g, t, giua(h.aw, main.a.Q.a(t) / 2 + 2), h.ax + 4, 2);
            }
        }
    }
}
