import java.io.DataInputStream;
import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;

/**
 * Ban 26 (quan tri: "Chu v binh thuong o truoc hoac gi cho no dung hang dau, xong den logo clan, xong den ten xong den ki hieu yeu
 * cuoi gi nhe"): the ten cua nhan vat theo thu tu  [danh hieu: chu V / sao]  [logo hoi]  TEN  [sao / tim / nhan].
 *
 * App goc chi co MOT o bieu tuong truoc ten (hn.X) va mot o sau ten (hn.aa). Truoc ban 26 may chu cho chu V, sao va logo hoi thay
 * phien nhau trong o truoc ten (4 giay doi mot lan). Ban 26: may chu de LOGO HOI o o truoc ten va gui them bieu tuong danh hieu
 * qua kenh 119 (muc con S_ICON2); lop nay nho theo ma nguoi choi va ve no ben TRAI logo hoi.
 *  - S_ICON2: byte kieu (0 = cap nhat, 1 = danh sach ca khu: xoa het roi nhan), short n, n x (int ma nguoi choi, short hinh; -1 = bo)
 *  - PatchFarmFx: trong hn.a(Graphics, II) doi lan goi fx.a(g, this.X, x, y, 3) sang ve(g, X, x, y, 3, this).
 * Nguoi chi co danh hieu (khong co hoi) hoac chi co hoi: may chu van dat vao o truoc ten nhu cu, khong co bieu tuong thu hai.
 *
 * Ban 73: bieu tuong DONG (chu V moc nap, sao su kien). S_ICON2 kieu 2: short n, n x (short hinh tinh, short khung dau, byte so khung,
 * short ms / khung, short ms nghi). Chua tai du khung thi hien hinh tinh. Bieu tuong rong hon o 14 diem thi lui ra ngoai cho khoi de len ten.
 */
public final class TenIcon {

    private TenIcon() {
    }

    static final int S_ICON2 = 58;
    private static final Hashtable BANG = new Hashtable();
    /** moi dong: hinh tinh, khung dau, so khung, ms, nghi, 1 = da tai du */
    private static int[][] dong = new int[0][];
    private static long hoiLuc;

    /** TuDong.tin (kenh 119, muc con S_ICON2) */
    public static void tin(DataInputStream d) {
        try {
            int kieu = d.readByte();
            int n = d.readShort();
            if (kieu == 2) {
                int[][] a = new int[n < 0 || n > 200 ? 0 : n][];
                for (int i = 0; i < a.length; i++) {
                    int[] x = new int[6];
                    x[0] = d.readShort();
                    x[1] = d.readShort();
                    x[2] = d.readByte();
                    x[3] = d.readShort();
                    x[4] = d.readShort();
                    if (x[2] < 1 || x[3] < 20) {
                        x[2] = 1;
                        x[3] = 100;
                    }
                    a[i] = x;
                }
                dong = a;
                return;
            }
            if (kieu == 1) {
                BANG.clear();
            }
            for (int i = 0; i < n; i++) {
                int id = d.readInt();
                short ic = d.readShort();
                if (ic < 0) {
                    BANG.remove(new Integer(id));
                } else {
                    BANG.put(new Integer(id), new Short(ic));
                }
            }
            if (BANG.size() > 600) {
                BANG.clear();           // phong khi may chu khong gui danh sach moi trong thoi gian dai
            }
        } catch (Throwable e) {
        }
    }

    private static boolean co(f a) {
        return a != null && a.d != -1 && a.a != null;
    }

    /** ma hinh cua khung dang chay ; chua tai du thi hinh tinh */
    private static int khung(int hinh, int lech) {
        int[][] ds = dong;
        for (int i = 0; i < ds.length; i++) {
            int[] x = ds[i];
            if (x[0] != hinh) {
                continue;
            }
            long nay = System.currentTimeMillis();
            if (x[5] == 0) {
                if (nay - hoiLuc < 300 && nay >= hoiLuc) {
                    return hinh;                                // chua du: 0,3 giay moi do lai 1 lan
                }
                hoiLuc = nay;
                boolean du = true;
                for (int k = 0; k < x[2]; k++) {
                    if (!co(fx.c((short) (x[1] + k)))) {        // chua co thi fx tu hoi may chu
                        du = false;
                    }
                }
                if (!du) {
                    return hinh;
                }
                x[5] = 1;
            }
            int k = (int) (((nay + (lech & 1023) * 7L) % (x[2] * x[3] + x[4])) / x[3]);
            if (k >= x[2]) {
                k = 0;                                          // dang nghi giua 2 lan
            }
            if (co(fx.c((short) (x[1] + k)))) {
                return x[1] + k;
            }
            x[5] = 0;                                           // may don bot bo nho hinh: tai lai
            return hinh;
        }
        return hinh;
    }

    private static int rong(int hinh) {
        try {
            f a = fx.c((short) hinh);
            if (co(a)) {
                return a.a.getWidth();
            }
        } catch (Throwable e) {
        }
        return 12 * js.ay;
    }

    /** bieu tuong rong hon o 14 diem: phai lui bao nhieu cho khoi de len ten */
    private static int lui(int hinh) {
        int r = rong(hinh) / 2 - 7 * js.ay;
        return r > 0 ? r + js.ay : 0;
    }

    /** thay fx.a(g, this.X, x, y, neo) trong hn.a(Graphics, II): ve logo o truoc ten + danh hieu (neu co) ben trai no */
    public static void ve(Graphics g, int hinh, int x, int y, int neo, hn h) {
        int lech = h == null ? 0 : h.w, mot = khung(hinh, lech);
        if (mot != hinh) {
            x -= lui(mot);
        }
        fx.a(g, mot, x, y, neo);
        try {
            if (h == null || BANG.isEmpty()) {
                return;
            }
            Short s = (Short) BANG.get(new Integer(h.w));
            if (s == null) {
                return;
            }
            int hai = khung(s.shortValue(), lech);
            fx.a(g, hai, x - (rong(mot) + rong(hai)) / 2 - js.ay, y, neo);
        } catch (Throwable e) {
        }
    }

    /** ban 73: thay fx.a(g, this.aa, x, y, neo) trong hn.a(Graphics, II): bieu tuong SAU ten (sao su kien, tim, nhan) */
    public static void sau(Graphics g, int hinh, int x, int y, int neo, hn h) {
        fx.a(g, khung(hinh, h == null ? 0 : h.w), x, y, neo);
    }
}
