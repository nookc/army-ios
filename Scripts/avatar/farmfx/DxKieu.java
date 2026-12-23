import java.io.DataInputStream;
import java.util.Hashtable;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 69 - SIEU XE: ai dang mac mon sieu xe thi trong Dua Xe chay chinh chiec do (chi khac hinh, toc do / luat nhu nhau). May chu gui bang qua kenh 119 muc
 * AnhRong.S_XE: ma mon -> ma hinh goc + cap 1..5 + mau. Hinh tai tu may chu (ma rong): goc + 0..4 lop sau, + 5..9 lop truoc (5 goc nghieng, 68 x 44),
 * + 10 banh xe (6 khung doc). Chua tai du / may chu cu / khong mac: ve xe thuong theo cho ngoi. Cap 3 tro len: lua doi mau theo xe (doi bang mau cua PNG).
 */
final class DxKieu {
    private static final Hashtable bang = new Hashtable();          // Integer ma mon -> DxKieu
    /** sieu xe dang giu hinh doi mau trong bo nho */
    private static final Vector coLua = new Vector();
    /** thu tu nap: den gam, quang sang, lua be (hay thay nhat), lua vua, lua banh, bung lua, lua nitro, vet chay tren duong, anh lua hat xuong duong, tan lua */
    private static final String[] TEN = {"gamt", "quangt", "lua1", "lua2", "luabanh", "bung", "lua3", "vetlua", "hat", "tanlua"};
    private static final int[] CAP = {2, 5, 3, 3, 3, 3, 3, 3, 3, 3};
    /** m cua lua(m) -> cho trong TEN */
    private static final int[] CHO = {2, 3, 6, 4, 7, 5, 8, 9};

    private int goc;
    int cap;
    /** toi, giua, sang cua lua ; mau den gam */
    private final int[] mau = new int[4];
    private boolean du;
    private long xem;
    /** hinh da doi mau theo TEN ; net: ban net nhat (xe cua toi) hay ban 2x (xe nguoi khac) */
    private Image[] hinh;
    private boolean net;
    private int nap;

    private DxKieu() {
    }

    /** byte 1 = xoa bang cu, short n, n x (short ma mon, int ma hinh goc, byte cap, int toi, int giua, int sang, int den gam) */
    static void tin(DataInputStream d) {
        try {
            if (d.readByte() != 0) {
                bang.clear();
            }
            int n = d.readShort();
            for (int i = 0; i < n; i++) {
                Integer k = new Integer(d.readShort());
                DxKieu x = new DxKieu();
                x.goc = d.readInt();
                x.cap = d.readByte();
                for (int j = 0; j < 4; j++) {
                    x.mau[j] = d.readInt();
                }
                bang.put(k, x);
            }
        } catch (Throwable e) {
        }
    }

    /** ma mon nay co phai sieu xe khong */
    static boolean la(int mon) {
        return !bang.isEmpty() && bang.containsKey(new Integer(mon));
    }

    /** sieu xe trong do dang mac ; null = khong co hoac chua tai du hinh */
    static DxKieu cua(Vector mac) {
        if (mac == null || bang.isEmpty()) {
            return null;
        }
        try {
            for (int i = mac.size() - 1; i >= 0; i--) {
                DxKieu x = (DxKieu) bang.get(new Integer(((hx) mac.elementAt(i)).a));
                if (x != null) {
                    return x.co() ? x : null;
                }
            }
        } catch (Throwable e) {
        }
        return null;
    }

    private boolean co() {
        long nay = System.currentTimeMillis();
        if (du && nay - xem < 5000 && nay >= xem) {
            return true;
        }
        if (!du && nay - xem < 300 && nay >= xem) {
            return false;
        }
        xem = nay;
        boolean ok = true;
        for (int i = 0; i < 11; i++) {                  // hoi het de app xin tai ca loat ; 5 giay cham lai 1 lan cho khoi bi don khoi bo nho
            f a = AnhRong.hinh(goc + i);
            if (a == null || a.d == -1 || a.a == null) {
                ok = false;
            }
        }
        return du = ok;
    }

    /** 1 khung than xe: ng = goc nghieng, truoc = lop truoc nguoi lai */
    void than(Graphics g, boolean truoc, int ng, int x, int y) {
        DxHinh.anh(g, AnhRong.hinh(goc + (truoc ? 5 : 0) + ng).a, x, y, 0);
    }

    Image banh() {
        return AnhRong.hinh(goc + 10).a;
    }

    // ------------------------------------------------------------------ lua doi mau

    /**
     * Goi 1 lan moi khung o luong ve (ca phong cho): moi khung nap toi da 1 hinh doi mau nen khong giat, xe cua toi truoc ; truoc khi "DI!" la xong het.
     * App HD: xe cua toi ban net nhat (4x), xe nguoi khac ban 2x (nhe bang 1/4) ; may Java: chi xe cua toi (bo nho it). Xe roi ban: tra bo nho.
     */
    static void truoc() {
        try {
            if (bang.isEmpty() || kx.m == null) {
                return;
            }
            boolean hd = VeBan.hd(), xong = false;
            Vector con = new Vector();
            for (int lan = 0; lan < 2; lan++) {
                for (int i = 0; i < 5; i++) {
                    hn h = KhungBan.nguoi(i);
                    if (h == null || (h.w == main.GameMidlet.i.w) != (lan == 0) || lan == 1 && !hd) {
                        continue;
                    }
                    DxKieu x = cua(h.e);
                    if (x == null || con.contains(x)) {
                        continue;
                    }
                    con.addElement(x);
                    if (!xong) {
                        xong = x.nap1(lan == 0);
                    }
                }
            }
            for (int i = coLua.size() - 1; i >= 0; i--) {
                DxKieu x = (DxKieu) coLua.elementAt(i);
                if (!con.contains(x)) {
                    x.boHinh();
                    coLua.removeElementAt(i);
                }
            }
        } catch (Throwable e) {
        }
    }

    /** nap 1 hinh con thieu ; true = khung nay da nap (hoac thu nap) 1 hinh */
    private boolean nap1(boolean toi) {
        if (hinh == null || toi && !net) {              // chua co, hoac truoc la xe nguoi khac nay toi cung di chiec nay
            hinh = new Image[TEN.length];
            net = toi;
            nap = 0;
            if (!coLua.contains(this)) {
                coLua.addElement(this);
            }
        }
        while (nap < TEN.length) {
            int k = nap++;
            if (cap >= CAP[k]) {
                Image t = DxMau.anh(TEN[k], k == 0 ? mau[3] : mau[1], k < 2 ? null : mau, net);
                Image[] a = hinh;
                if (a != null) {
                    a[k] = t;                           // null = khong doi duoc: ve lua thuong
                }
                return true;
            }
        }
        return false;
    }

    private Image lay(int k) {
        Image[] a = hinh;
        return a != null ? a[k] : null;
    }

    private void boHinh() {
        hinh = null;
        nap = 0;
    }

    /** m = 0..2: lua ong xa muc 1..3 ; 3 banh, 4 vet chay, 5 bung, 6 anh hat xuong duong, 7 tan lua. Chua nap xong, cap < 3 hoac khong doi duoc: hinh thuong */
    Image lua(int m) {
        Image t = lay(CHO[m]);
        return t != null ? t : goc(m);
    }

    private static Image goc(int m) {
        return m < 3 ? DxHinh.luaOng[m] : m == 3 ? DxHinh.luaBanh : m == 4 ? DxHinh.luaVet : m == 5 ? DxHinh.luaBung : m == 6 ? DxHinh.luaHat : DxHinh.luaTan;
    }

    /** hinh lua m cua nguoi mac do 'mac': theo mau sieu xe neu co */
    static Image lua(Vector mac, int m) {
        DxKieu q = cua(mac);
        return q != null ? q.lua(m) : goc(m);
    }

    /** den gam xe (cap 2 tro len) va quang sang quanh xe (cap 5) */
    void den(Graphics g, int x0, int dat, long nay) {
        DxHinh.anh(g, lay(0), x0 - 9, dat - 11, 0);
        Image q = lay(1);
        if (q != null) {
            int k = VeBan.sin((int) (nay / 4 % 360)) * 5 / 1024;
            DxHinh.anh(g, q, x0 + 14 - k, dat - 20, 3);
            DxHinh.anh(g, q, x0 + 44 + k, dat - 22, 3);
        }
    }

    /** roi ban: tra bo nho hinh doi mau */
    static void dong() {
        for (int i = coLua.size() - 1; i >= 0; i--) {
            ((DxKieu) coLua.elementAt(i)).boHinh();
        }
        coLua.removeAllElements();
    }
}
