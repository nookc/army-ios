import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.util.Hashtable;

/**
 * Ban 63 - MA HINH RONG. Game goc chi co ma hinh 16 bit (65.536 ma, da dung gan het). May chu (lan 247+) gui bang
 * "ma mon -> 15 ma hinh 32 bit" (kenh 119 muc S_BANG) ; tu the nao co ma rong thi ve bang hinh do, hinh tai qua kenh 119
 * (C_ANH hoi, S_ANH tra). Tu the khong co ma rong / may chu cu: ve nhu truoc bang ma 16 bit trong fa.c.
 * PatchAnhRong doi 3 cho ve mon do (fa.a, gr x 2: "fx.b(ThuMuot.anh(p.c[i], g))") sang AnhRong.lay(p, i, g),
 * va chen AnhRong.tin vao dau TuDong.tin.
 */
public final class AnhRong {
    static final int S_BANG = 90, C_ANH = 91, S_ANH = 92, S_DONG = 93, S_THU = 94, S_KHUNG = 95, S_DONG_DI = 96, S_XE = 97, S_PET = 98, S_DONG_DUNG = 99, S_DI = 116;     // ban 66: S_THU = thu bay muot (ThuBay) ; ban 69: S_DONG_DI = khung dong luc DANG DI, S_XE = sieu xe trong Dua Xe (DxKieu), S_PET = pet tien hoa (PetFx)
    private static final Hashtable bang = new Hashtable();      // Integer ma mon -> int[15]
    private static final Hashtable anh = new Hashtable();       // Integer ma hinh -> f
    /**
     * Ban 64 - KHUNG DONG: Integer ma mon -> int[] {ms moi khung, ma hinh khung 0, khung 1, ...}. May chu (lan 266+) gui qua kenh 119 muc S_DONG.
     * Mon co danh sach nay thi MOI tu the ve khung theo THOI GIAN (hao quang lua chay, canh vo theo so khung quan tri chon...),
     * ma hinh < 100000 la ma 16 bit cua game (fx.b), con lai la ma rong. Chi chay khi da tai du moi khung ; chua du thi ve nhu cu.
     */
    private static final Hashtable dong = new Hashtable();
    private static final Hashtable dongDu = new Hashtable();    // Integer ma mon -> long[] {lan kiem gan nhat (ms), 1 = da tai du}
    /** ban 69: nhu 'dong' nhung chi dung luc nhan vat dang di (sieu xe: banh quay, lua phut) ; khong co thi dung vong thuong */
    private static final Hashtable dongDi = new Hashtable(), dongDiDu = new Hashtable();
    /**
     * Ban 72: ao / quan co khung dong (vai bay, hoa van sang): chi chay o nhung tu the DUNG CHUNG hinh voi tu the 0 (dung, tho) ;
     * di, gio tay, ngoi, nam van ve hinh rieng cua tu the do. May chu lan 289+ gui qua 119 muc S_DONG_DUNG.
     */
    private static final Hashtable dongDung = new Hashtable(), dongDungDu = new Hashtable();
    /** nhan vat dang ve co dang di khong (ThuMuot.cuoiTruoc dat, cuoiSau xoa) */
    static boolean di;
    private static long donLuc;

    private AnhRong() {
    }

    // ------------------------------------------------------------------ ban 78: luong dung hinh nguoi cua Chien Truong Sinh Ton
    /** luong do (null = khong co) : nguoi trong tran chi can dung yen 1 tu the -> chi tai dung hinh can, khong tai moi tu the, moi khung nhu ngoai game (20 nguoi mac do la 13 MB) */
    static volatile Thread it;
    /** hao quang dang ve: 1 = du khung (minh), 3 = 1/3 so khung (nguoi khac) */
    static int itBuoc = 1;
    /** Integer mon * 4 + buoc -> long[] {lan kiem gan nhat, 1 = du khung} */
    private static final Hashtable itDu = new Hashtable();

    private static f layIt(fa p, int tuThe) {
        Integer k = new Integer(p.g);
        int[] d = (int[]) dong.get(k);
        if (d != null && d.length >= 3 && d[0] > 0) {
            if (p.j != 3) {
                return anhMa(d[1], 0);
            }
            int n = d.length - 1, b = n < 6 ? 1 : itBuoc;
            long nay = System.currentTimeMillis();
            Integer m = new Integer(p.g * 4 + b);
            long[] du = (long[]) itDu.get(m);
            if (du == null) {
                du = new long[2];
                itDu.put(m, du);
            }
            if (du[1] == 0 && (nay - du[0] >= 400 || nay < du[0])) {
                du[0] = nay;
                boolean ok = true;
                for (int i = 0; i < n; i += b) {
                    ok &= co(anhMa(d[1 + i], 0));
                }
                du[1] = ok ? 1 : 0;
            }
            if (du[1] != 0) {
                f a = anhMa(d[1 + (int) (nay / d[0] % n) / b * b], 0);
                if (co(a)) {
                    return a;
                }
                du[0] = du[1] = 0;                              // khung vua bi don khoi bo nho: lay lai
            }
            return anhMa(d[1], 0);
        }
        int[] x = (int[]) bang.get(k);
        return x != null && tuThe >= 0 && tuThe < x.length && x[tuThe] != 0 ? hinh(x[tuThe], 0) : null;
    }

    /** Integer mon -> long[] {khung mo rong nhat (-1 dang hoi may chu, 255 khong biet), luc hoi} */
    private static final Hashtable rong = new Hashtable();

    static void canhRong(int mon, int khung) {
        rong.put(new Integer(mon), new long[]{khung, 0});
    }

    static boolean laApp() {
        return !mayJava();
    }

    /** KhoAnh: hinh vua giai nen xong */
    static void dat(int ma, f a) {
        a.d = (int) (System.currentTimeMillis() / 1000L);
        anh.put(new Integer(ma), a);
    }

    public static f lay(fa p, int tuThe, gr g) {
        try {
            if (it != null && Thread.currentThread() == it) {
                f a = layIt(p, tuThe);
                return a != null ? a : fx.b(ThuMuot.anh(p.c[tuThe], g));
            }
            boolean coDong = !dong.isEmpty(), coBang = !bang.isEmpty();
            if (coDong || coBang) {                    // dongDung chi co khi da co bang
                Integer k = new Integer(p.g);          // 1 lan tao khoa cho ca 2 bang (ham nay chay moi lan ve 1 mon do)
                if (coDong) {
                    if (g != null) {                   // ban 77: pet dang di -> vong chay theo quang duong
                        f a = ThuDi.hinh(k, g);
                        if (a != null) {
                            return a;
                        }
                    }
                    f a = khungDong(k);
                    if (a != null) {
                        return a;
                    }
                }
                if (coBang) {
                    int[] x = (int[]) bang.get(k);
                    giu(k, x);
                    if (x != null && !dongDung.isEmpty() && tuThe >= 0 && tuThe < x.length && x[tuThe] == x[0] && dongDung.containsKey(k)) {
                        f a = khungDong(k, dongDung, dongDungDu);
                        if (a != null) {
                            return a;
                        }
                    }
                    if (x != null && tuThe >= 0 && tuThe < x.length && x[tuThe] != 0) {
                        if (x[tuThe] != x[0] && mayJava()) {
                            cham(x[0]);                // dang di / ngoi: giu hinh dung -> dung lai khong mat ao quan
                        }
                        return hinh(x[tuThe], 0);
                    }
                }
            }
        } catch (Throwable t) {
        }
        return fx.b(ThuMuot.anh(p.c[tuThe], g));
    }

    /** ban 72: Integer ma mon -> long[] {lan giu gan nhat}. Hinh tu the (di, ngoi, gio tay...) cua mon dang thay tren man hinh: hoi ngay luc gap, 30 giay cham lai 1 lan
     * de don() khong bo -> buoc di dau khong mat ao quan. CHI app: may Java it bo nho, o do chi ve tam hinh dung trong luc cho (tuThe) */
    private static final Hashtable giuLuc = new Hashtable();
    private static int laApp = -1;

    /** may Java that (khong phai app iPhone / Android / PC): it bo nho, co cach don hinh rieng (donJava) */
    private static boolean mayJava() {
        if (laApp < 0) {
            laApp = System.getProperty("j2n.app") != null ? 1 : 0;
        }
        return laApp == 0;
    }

    private static void giu(Integer k, int[] x) {
        if (x == null || mayJava()) {
            return;
        }
        long nay = System.currentTimeMillis();
        long[] l = (long[]) giuLuc.get(k);
        if (l == null) {
            l = new long[1];
            giuLuc.put(k, l);
        } else if (nay - l[0] < 30000L && nay >= l[0]) {
            return;
        }
        l[0] = nay;
        for (int i = 0; i < x.length; i++) {
            if (x[i] != 0 && (i == 0 || x[i] != x[i - 1])) {
                hinh(x[i]);
            }
        }
    }

    /** ban 72: tu the a (tru nam 5) chua tai xong ma tu the dung da co: ve tam tu the dung */
    static int tuThe(ld p, int a) {
        try {
            if (a <= 1 || a == 5 || bang.isEmpty() || !(p instanceof fa)) {
                return a;
            }
            int[] x = (int[]) bang.get(new Integer(p.g));
            if (x == null || a >= x.length || x[a] == 0 || x[a] == x[0] || co(hinh(x[a], 0))) {
                return a;
            }
            return x[0] != 0 && co(hinh(x[0], 0)) ? 0 : a;
        } catch (Throwable t) {
            return a;
        }
    }

    private static long thieuLuc;
    private static boolean thieu;

    /** ban 72: app HD bao kho anh net cao het cho (qua nhieu canh, hao quang khac nhau tren man hinh) ; hoi 2 lan / giay. May Java: luon false */
    private static boolean thieuCho(long nay) {
        if (nay - thieuLuc > 500 || nay < thieuLuc) {
            thieuLuc = nay;
            thieu = "1".equals(System.getProperty("j2n.khodoi"));
        }
        return thieu;
    }

    /** ban 69: PetFx ghi ma hinh rong cua pet tien hoa (goi gon hon S_BANG) */
    static void ghi(Integer k, int[] x) {
        bang.put(k, x);
    }

    static boolean co(f a) {
        return a != null && a.d != -1 && a.a != null;
    }

    static f anhMa(int ma) {
        return anhMa(ma, 6);
    }

    private static f anhMa(int ma, int them) {
        return ma >= 100000 ? hinh(ma, them) : fx.b((short) ma);
    }

    /** ban 65: mon nay co danh sach khung dong (may chu gui) khong - HaoQuang hoi de khong chong them hieu ung cua app len hao quang da tu chuyen dong */
    static boolean coDong(int maMon) {
        try {
            if (dong.isEmpty()) {
                return false;
            }
            int[] d = (int[]) dong.get(new Integer(maMon));
            return d != null && d.length >= 3 && d[0] > 0;
        } catch (Throwable t) {
            return false;
        }
    }

    /** khung hien tai (theo thoi gian) cua mon co danh sach khung ; null = mon khong co danh sach / chua tai du khung */
    static f khungDong(Integer k) {
        if (di && !dongDi.isEmpty()) {
            f a = khungDong(k, dongDi, dongDiDu);
            if (a != null) {
                return a;
            }
        }
        return khungDong(k, dong, dongDu);
    }

    /** ban 77: khung vong "luc di" cua pet ; pha = phan nghin vong (theo quang duong), -1 = theo thoi gian ; null = khong co / chua tai du */
    static f khungDi(Integer k, int pha) {
        f a = khungDong(k, dongDi, dongDiDu);
        if (a == null || pha < 0) {
            return a;
        }
        int[] d = (int[]) dongDi.get(k);
        int n = d.length - 1;
        f b = anhMa(d[1 + pha * n / 1000 % n]);
        return co(b) ? b : a;
    }

    private static f khungDong(Integer k, Hashtable dong, Hashtable dongDu) {
        int[] d = (int[]) dong.get(k);
        if (d == null || d.length < 3 || d[0] <= 0) {
            return null;
        }
        long nay = System.currentTimeMillis();
        long[] du = (long[]) dongDu.get(k);
        if (du == null) {
            du = new long[2];
            dongDu.put(k, du);
        }
        int buoc = mayJava() ? buocKhung : 1;
        if (du[1] == 0) {
            if (nay - du[0] < 400 && nay >= du[0]) {
                return null;
            }
            du[0] = nay;
            boolean ok = true;
            for (int i = 1; i < d.length; i += buoc) {
                if (!co(anhMa(d[i], 0))) {
                    ok = false;                 // van goi het cac khung de app hoi tai ca loat
                }
            }
            if (!ok) {
                return null;
            }
            du[1] = 1;
        }
        int n = d.length - 1, v = (int) ((nay / d[0]) % n);
        if (laApp == 0) {
            return khungJava(d, du, nay, v - v % buoc);
        }
        if (n >= 8 && thieuCho(nay)) {
            v &= ~1;                            // ban 72: kho anh cua app dang het cho -> chi dung khung chan
        }
        f a = anhMa(d[1 + v]);     // cung 1 dong ho cho moi mon: 2 lop (truoc / sau) cua 1 hao quang luon khop khung
        if (!co(a)) {                           // khung bi don khoi bo nho: tai lai, trong luc cho ve nhu cu
            du[1] = 0;
            du[0] = 0;
            return null;
        }
        return a;
    }

    // ------------------------------------------------------------------ may Java: giu bo nho hinh trong muc
    /** may Java: 1 = ve du khung, 2 / 4 = chi giu va ve 1/2, 1/4 so khung (rieng hinh DANG ve tren man da qua nhieu) */
    private static int buocKhung = 1;
    /** so lan hoi may chu, so hinh da bo, byte hinh dang giu (de do) */
    static int soHoi, soBo, byteGiu;
    private static long gcLuc, quenLuc, veLuc;
    private static boolean het;

    /** khung v cua 1 vong da tai du ; khung vua bi bo / vua tang lai so khung: hoi lai, trong luc cho ve khung gan nhat truoc do (khong quay ve hinh tinh) */
    private static f khungJava(int[] d, long[] du, long nay, int v) {
        du[0] = nay;                            // lan ve gan nhat: donJava giu moi khung cua mon con dang ve, ke ca khi may cham ve sot khung
        f a = anhMa(d[1 + v], 0);
        for (int n = d.length - 1, i = 1; !co(a) && i < n; i++) {
            int ma = d[1 + (v - i + n) % n];
            if (ma >= 100000) {
                a = (f) anh.get(new Integer(ma));
            }
        }
        if (!co(a)) {
            du[1] = 0;
            du[0] = 0;
            return null;
        }
        return a;
    }

    private static void cham(int ma) {
        f a = (f) anh.get(new Integer(ma));
        if (a != null && a.d >= 0) {
            a.d = Math.max(a.d, (int) (System.currentTimeMillis() / 1000L));
        }
    }

    /** cac mon dong dang ve (2 giay gan day): cham het khung cua no -> khong bao gio bo hinh dang hien tren man */
    private static void chamKhung(Hashtable dong, Hashtable dongDu, long nay) {
        java.util.Enumeration e = dongDu.keys();
        while (e.hasMoreElements()) {
            Object k = e.nextElement();
            long[] du = (long[]) dongDu.get(k);
            int[] d = (int[]) dong.get(k);
            if (du != null && d != null && du[1] != 0 && nay - du[0] < 2000L) {
                for (int i = 1; i < d.length; i += buocKhung) {
                    if (d[i] >= 100000) {
                        cham(d[i]);
                    }
                }
            }
        }
    }

    private static void chamHet(long nay) {
        chamKhung(dong, dongDu, nay);
        chamKhung(dongDi, dongDiDu, nay);
        chamKhung(dongDung, dongDungDu, nay);
    }

    private static boolean sapHet() {
        Runtime r = Runtime.getRuntime();
        return r.freeMemory() < r.totalMemory() / 6;
    }

    /** bo hinh khong ve trong 'giay' giay gan day */
    private static void bo(int giay) {
        int nay = (int) (System.currentTimeMillis() / 1000L);
        java.util.Vector bo = new java.util.Vector();
        java.util.Enumeration e = anh.keys();
        while (e.hasMoreElements()) {
            Object k = e.nextElement();
            f a = (f) anh.get(k);
            if (a != null && a.d > 0 && nay - a.d >= giay) {
                bo.addElement(k);
            }
        }
        for (int i = 0; i < bo.size(); i++) {
            anh.remove(bo.elementAt(i));
        }
        soBo += bo.size();
    }

    /**
     * May Java, 3 giay 1 lan: cong so byte (rong x cao x 4) cua moi hinh dang giu. Qua 5 MB: bo hinh 6 giay khong ve ; qua 8 MB hoac may sap het bo nho:
     * 3 giay. May nhieu bo nho thi muc tang theo (1/6 bo nho). Rieng hinh dang ve ma da qua 8 MB (dong nguoi mac do SSSSS): bot con 1/2, 1/4 so khung.
     */
    private static void donJava(long nay) {
        if (quenLuc != 0 && nay > quenLuc) {    // co hinh tao khong noi vi het bo nho: 10 giay sau cho hoi lai
            quenLuc = 0;
            quenCho();
        }
        chamHet(nay);
        int giay = (int) (nay / 1000L), tong = 0, dung = 0;
        java.util.Enumeration e = anh.elements();
        while (e.hasMoreElements()) {
            f a = (f) e.nextElement();
            if (co(a)) {
                int b = a.b * a.c * 4;
                tong += b;
                if (giay - a.d < 3) {
                    dung += b;
                }
            }
        }
        byteGiu = tong;
        if (!sapHet()) {
            het = false;
        } else if (nay - gcLuc > 10000L || nay < gcLuc) {
            gcLuc = nay;
            System.gc();                        // freeMemory tinh ca rac: don rac roi moi ket luan, giu ket luan do toi lan sau
            het = sapHet();
        }
        int muc = (int) Math.max(5000000L, Runtime.getRuntime().totalMemory() / 6);
        if (het || tong > muc / 5 * 8) {
            bo(3);
        } else if (tong > muc) {
            bo(6);
        }
        if (buocKhung < 4 && dung > (het ? 1000000 : muc / 5 * 8)) {
            buocKhung *= 2;
        } else if (buocKhung > 1 && !het && dung < muc / 5 * 2) {
            buocKhung /= 2;
        }
    }

    /** hinh ma rong lau khong dung (2 phut) thi bo khoi bo nho - khung dong nhieu hinh, de mai se day may yeu */
    private static void don(long nay) {
        if (mayJava()) {
            if (nay - veLuc > 1500L) {
                donLuc = nay;                   // vua ngung ve (doi khu, co cuoc goi): cho ve lai 3 giay roi moi xet, khong bo nham hinh sap ve
            }
            veLuc = nay;
            if (nay - donLuc >= 3000L || nay < donLuc) {
                donLuc = nay;
                donJava(nay);
            }
            return;
        }
        if (nay - donLuc < 30000L && nay >= donLuc) {
            return;
        }
        donLuc = nay;
        if (anh.size() < 160) {
            return;
        }
        int giay = (int) (nay / 1000L);
        java.util.Vector bo = new java.util.Vector();
        java.util.Enumeration e = anh.keys();
        while (e.hasMoreElements()) {
            Object k = e.nextElement();
            f a = (f) anh.get(k);
            if (a != null && a.d > 0 && giay - a.d > 120) {
                bo.addElement(k);
            }
        }
        for (int i = 0; i < bo.size(); i++) {
            anh.remove(bo.elementAt(i));
        }
    }

    /** ban 64: hinh ma rong dau tien cua mon (de ve o ruong / cua hang) ; null = mon khong co ma rong. Hinh chua tai xong thi f.d = -1 (da hoi may chu). */
    public static f cuaMon(int id) {
        try {
            if (bang.isEmpty()) {
                return null;
            }
            int[] x = (int[]) bang.get(new Integer(id));
            if (x == null) {
                return null;
            }
            for (int k = 0; k < x.length; k++) {
                if (x[k] != 0) {
                    return hinh(x[k], 0);
                }
            }
        } catch (Throwable t) {
        }
        return null;
    }

    /**
     * Ban 72 (Chien Truong Sinh Ton: may ve 3D tu vay canh tu MOT hinh): khung mo rong nhat cua canh. tuThe[0] = tu the chua khung do (lay do lech).
     * null = con khung chua tai ve (da hoi may chu).
     */
    static f canhMo(fa p, int[] tuThe) {
        Integer k = new Integer(p.g);
        int[] d = (int[]) dong.get(k), x = (int[]) bang.get(k);
        boolean theoGio = d != null && d.length >= 3;
        int n = theoGio ? d.length - 1 : p.c.length;
        if (KhoAnh.hoTro && (theoGio || x != null)) {               // ban 78: may chu bao khung nao mo rong nhat -> chi tai dung 1 hinh
            long nay = System.currentTimeMillis();
            long[] v = (long[]) rong.get(k);
            if (v == null) {
                v = new long[]{-1, nay};
                rong.put(k, v);
                KhoAnh.hoiRong(p.g);
            }
            if (v[0] < 0 && nay - v[1] < 3000 && nay >= v[1]) {
                return null;
            }
            if (v[0] >= 0 && v[0] < n) {
                int i = (int) v[0];
                f a = theoGio ? anhMa(d[1 + i], 0) : i < x.length && x[i] != 0 ? hinh(x[i], 0) : fx.b(p.c[i]);
                tuThe[0] = theoGio ? 0 : i;
                return co(a) ? a : null;
            }
        }
        f r = null;
        boolean thieu = false;
        for (int i = 0; i < n; i++) {
            f a = theoGio ? anhMa(d[1 + i]) : x != null && i < x.length && x[i] != 0 ? hinh(x[i]) : fx.b(p.c[i]);
            if (!co(a)) {
                thieu = true;
            } else if (r == null || a.b > r.b) {
                r = a;
                tuThe[0] = theoGio ? 0 : i;
            }
        }
        return thieu ? null : r;
    }

    /** goi tu lop khac (thu bay, sieu xe: 5 giay moi cham het khung 1 lan): may Java giu them 6 giay */
    static f hinh(int ma) {
        return hinh(ma, 6);
    }

    private static f hinh(int ma, int them) {
        try {
            don(System.currentTimeMillis());
        } catch (Throwable t) {
        }
        Integer k = new Integer(ma);
        f a = (f) anh.get(k);
        if (a == null) {
            a = new f();                 // d = -1: chua co hinh (noi ve tu bo qua)
            anh.put(k, a);
            if (!KhoAnh.xin(ma)) {
                hoi(ma);
            }
        } else if (a.d >= 0) {
            a.d = (int) (System.currentTimeMillis() / 1000L);
            if (laApp == 0) {
                a.d += them;
            }
        }
        return a;
    }

    /** ket noi moi (may chu gui lai bang tu dau): hinh da hoi ma chua ve (dut mang giua chung) thi quen di, lan ve sau hoi lai - khong thi canh / thu tang hinh toi khi mo lai app */
    private static void quenCho() {
        try {
            java.util.Vector bo = new java.util.Vector();
            java.util.Enumeration e = anh.keys();
            while (e.hasMoreElements()) {
                Object k = e.nextElement();
                f a = (f) anh.get(k);
                if (a == null || a.d == -1) {
                    bo.addElement(k);
                }
            }
            for (int i = 0; i < bo.size(); i++) {
                anh.remove(bo.elementAt(i));
            }
        } catch (Throwable t) {
        }
    }

    static void hoi(int ma) {
        soHoi++;
        try {
            jr m = new jr((byte) 119);
            DataOutputStream o = m.c();
            o.writeByte(C_ANH);
            o.writeInt(ma);
            kt.a().a(m);
        } catch (Throwable t) {
        }
    }

    /** tao hinh vua tai ve. May Java het bo nho: bo moi hinh khong ve trong 1 giay, thu lai 1 lan ; van thieu thi bo qua hinh nay (10 giay sau hoi lai), luong mang khong chet */
    private static f tao(DataInputStream d, int len) throws java.io.IOException {
        byte[] b = null;
        for (int lan = 0;; lan++) {
            try {
                if (b == null) {
                    byte[] c = new byte[len];
                    d.readFully(c);
                    b = c;
                }
                return new f(aw.a(b));
            } catch (OutOfMemoryError e) {
                if (!mayJava()) {
                    throw e;
                }
                if (lan > 0) {
                    quenLuc = System.currentTimeMillis() + 10000L;
                    throw e;
                }
                chamHet(System.currentTimeMillis());
                bo(2);                          // giay lam tron: 2 = chac chan hon 1 giay khong ve
                System.gc();
            }
        }
    }

    /** TuDong.tin goi dau tien ; true = da xu ly */
    public static boolean tin(int sub, DataInputStream d) {
        if (sub == S_THU) {
            ThuBay.tin(d);
            return true;
        }
        if (sub == S_KHUNG) {
            NoiKhung.tin(d);                    // ban 66: may chu dat che do khung xen giua (muot)
            return true;
        }
        if (sub == S_DI) {
            ThuDi.tin(d);                       // ban 77: pet di theo chu
            return true;
        }
        if (sub == KhoAnh.S_KHO) {
            try {
                KhoAnh.tin(d);                  // ban 78: hinh giu trong may
            } catch (Throwable t) {
            }
            return true;
        }
        if (sub == BanDoTp.S_KHU) {
            try {
                BanDoTp.tin(d);                 // ban 78: khu Chien truong sinh ton tren ban do thanh pho
            } catch (Throwable t) {
            }
            return true;
        }
        if (sub == NenGach.S_NEN) {
            NenGach.tin(d);                     // ban 78: nen gach
            return true;
        }
        if (sub == S_XE) {
            DxKieu.tin(d);
            return true;
        }
        if (sub == S_PET) {
            PetFx.tin(d);
            return true;
        }
        if (sub != S_BANG && sub != S_ANH && sub != S_DONG && sub != S_DONG_DI && sub != S_DONG_DUNG) {
            return false;
        }
        try {
            if (sub == S_BANG) {
                if (d.readByte() != 0) {
                    bang.clear();
                    giuLuc.clear();
                    rong.clear();
                    itDu.clear();
                    quenCho();
                }
                int n = d.readShort();
                for (int i = 0; i < n; i++) {
                    int id = d.readShort();
                    int[] x = new int[15];
                    for (int k = 0; k < 15; k++) {
                        x[k] = d.readInt();
                    }
                    bang.put(new Integer(id), x);
                }
            } else if (sub != S_ANH) {
                Hashtable dong = sub == S_DONG ? AnhRong.dong : sub == S_DONG_DI ? dongDi : dongDung, dongDu = sub == S_DONG ? AnhRong.dongDu : sub == S_DONG_DI ? dongDiDu : dongDungDu;
                if (d.readByte() != 0) {
                    dong.clear();
                    dongDu.clear();
                }
                int n = d.readShort();
                for (int i = 0; i < n; i++) {
                    int id = d.readShort();
                    int ms = d.readShort();
                    int so = d.readByte() & 0xFF;
                    int[] x = new int[so + 1];
                    x[0] = ms;
                    for (int k = 0; k < so; k++) {
                        x[1 + k] = d.readInt();
                    }
                    dong.put(new Integer(id), x);
                    dongDu.remove(new Integer(id));
                }
            } else {
                int ma = d.readInt();
                int len = d.readInt();
                if (len > 0 && len < 2000000) {
                    if (mayJava()) {
                        f a = tao(d, len);
                        a.d = (int) (System.currentTimeMillis() / 1000L);
                        anh.put(new Integer(ma), a);
                    } else {                                        // app: giai nen o luong rieng, giu lai trong may
                        byte[] b = new byte[len];
                        d.readFully(b);
                        KhoAnh.nhan(ma, b, d.available() == 0 || d.readByte() != 1);
                    }
                }
            }
        } catch (Throwable t) {
        }
        return true;
    }
}
