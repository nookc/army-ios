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
    static final int S_BANG = 90, C_ANH = 91, S_ANH = 92, S_DONG = 93, S_THU = 94, S_KHUNG = 95, S_DONG_DI = 96, S_XE = 97, S_PET = 98, S_DONG_DUNG = 99;     // ban 66: S_THU = thu bay muot (ThuBay) ; ban 69: S_DONG_DI = khung dong luc DANG DI, S_XE = sieu xe trong Dua Xe (DxKieu), S_PET = pet tien hoa (PetFx)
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

    public static f lay(fa p, int tuThe, gr g) {
        try {
            boolean coDong = !dong.isEmpty(), coBang = !bang.isEmpty();
            if (coDong || coBang) {                    // dongDung chi co khi da co bang
                Integer k = new Integer(p.g);          // 1 lan tao khoa cho ca 2 bang (ham nay chay moi lan ve 1 mon do)
                if (coDong) {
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
                        return hinh(x[tuThe]);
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

    private static void giu(Integer k, int[] x) {
        if (laApp < 0) {
            laApp = System.getProperty("j2n.app") != null ? 1 : 0;
        }
        if (x == null || laApp == 0) {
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
            if (x == null || a >= x.length || x[a] == 0 || x[a] == x[0] || co(hinh(x[a]))) {
                return a;
            }
            return x[0] != 0 && co(hinh(x[0])) ? 0 : a;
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
        return ma >= 100000 ? hinh(ma) : fx.b((short) ma);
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
        if (du[1] == 0) {
            if (nay - du[0] < 400 && nay >= du[0]) {
                return null;
            }
            du[0] = nay;
            boolean ok = true;
            for (int i = 1; i < d.length; i++) {
                if (!co(anhMa(d[i]))) {
                    ok = false;                 // van goi het cac khung de app hoi tai ca loat
                }
            }
            if (!ok) {
                return null;
            }
            du[1] = 1;
        }
        int n = d.length - 1, v = (int) ((nay / d[0]) % n);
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

    /** hinh ma rong lau khong dung (2 phut) thi bo khoi bo nho - khung dong nhieu hinh, de mai se day may yeu */
    private static void don(long nay) {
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
                    return hinh(x[k]);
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

    static f hinh(int ma) {
        try {
            don(System.currentTimeMillis());
        } catch (Throwable t) {
        }
        Integer k = new Integer(ma);
        f a = (f) anh.get(k);
        if (a == null) {
            a = new f();                 // d = -1: chua co hinh (noi ve tu bo qua)
            anh.put(k, a);
            hoi(ma);
        } else if (a.d >= 0) {
            a.d = (int) (System.currentTimeMillis() / 1000L);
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

    private static void hoi(int ma) {
        try {
            jr m = new jr((byte) 119);
            DataOutputStream o = m.c();
            o.writeByte(C_ANH);
            o.writeInt(ma);
            kt.a().a(m);
        } catch (Throwable t) {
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
                    byte[] b = new byte[len];
                    d.readFully(b);
                    f a = new f(aw.a(b));
                    a.d = (int) (System.currentTimeMillis() / 1000L);
                    anh.put(new Integer(ma), a);
                }
            }
        } catch (Throwable t) {
        }
        return true;
    }
}
