import java.io.DataInputStream;
import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;
import main.GameMidlet;

/**
 * Ban 69 - PET TIEN HOA. May chu gui bang qua kenh 119 muc AnhRong.S_PET: ma mon -> cap (0..4), mau quang (0..9), tam + kich thuoc than, 4 ma hinh (tu the 0..3).
 * Hinh than net cao da co san quang mem va sao ; app ve them phan CHUYEN DONG: cap III lua mem boc quanh, cap IV lua hai mau + hai dai sang bay vong (nua sau ve
 * truoc con vat, nua truoc ve de len). Hinh hao quang dung chung cho moi pet: 146000 + mau * 300 + co * 100 + {0..11 cap III, 20..35 cap IV sau, 40..55 cap IV truoc}.
 * Chi app may ve net cao ; dong nguoi thi chi ve cho pet cua minh va may con dau tien moi khung hinh cho khoi lag.
 */
final class PetFx {
    private static final int GOC = 146000, TOI_DA = 9;
    private static final Hashtable bang = new Hashtable();      // Integer ma mon -> int[] {cap, mau, cx, cy, co}
    private static final Hashtable du = new Hashtable();        // Integer ma hinh dau bo -> long[] {lan xem, 1 = du}
    private static long khungLuc;
    private static int daVe;
    private static int[] dang;                                  // pet dang ve (giua truoc va sau)

    private PetFx() {
    }

    /** byte 1 = xoa bang cu, short n, n x (short ma mon, byte cap, byte mau, byte cx, byte cy, byte rong, byte cao, 4 x int ma hinh) */
    static void tin(DataInputStream d) {
        try {
            if (d.readByte() != 0) {
                bang.clear();
            }
            int n = d.readShort();
            for (int i = 0; i < n; i++) {
                Integer k = new Integer(d.readShort());
                int[] x = new int[5];
                x[0] = d.readByte();
                x[1] = d.readByte();
                x[2] = d.readByte();
                x[3] = d.readByte();
                int w = d.readByte() & 0xFF, h = d.readByte() & 0xFF, m = w > h ? w : h;
                x[4] = m < 31 ? 0 : m < 43 ? 1 : 2;
                int[] a = new int[15];
                for (int j = 0; j < 4; j++) {
                    a[j] = d.readInt();
                }
                for (int j = 4; j < 15; j++) {
                    a[j] = a[0];
                }
                AnhRong.ghi(k, a);
                if (x[0] >= 3) {
                    bang.put(k, x);
                } else {
                    bang.remove(k);
                }
            }
        } catch (Throwable e) {
        }
    }

    /** du ca bo khung chua (hoi het de tai ca loat) ; 6 giay cham lai 1 lan cho khoi bi don khoi bo nho */
    private static boolean co(int dau, int so, long nay) {
        Integer k = new Integer(dau);
        long[] s = (long[]) du.get(k);
        if (s == null) {
            s = new long[2];
            du.put(k, s);
        }
        long c = nay - s[0];
        if (s[1] != 0 ? c < 6000 && c >= 0 : c < 400 && c >= 0) {
            return s[1] != 0;
        }
        s[0] = nay;
        boolean ok = true;
        for (int i = 0; i < so; i++) {
            if (!AnhRong.co(AnhRong.hinh(dau + i))) {
                ok = false;
            }
        }
        s[1] = ok ? 1 : 0;
        return ok;
    }

    private static void ve(gr p, Graphics g, int[] x, int dau, int so, int ms, long nay) {
        int s = js.ay <= 0 ? 1 : js.ay;
        f a = AnhRong.hinh(dau + (int) ((nay + (p.hashCode() & 0x7ff)) / ms % so));
        if (AnhRong.co(a)) {
            g.drawImage(a.a, (p.aw + (p.K == gx.J ? -x[2] : x[2])) * s, (p.ax + p.R + x[3] - 5) * s, 3);
        }
    }

    /** dau gr.a(Graphics): lop sau con vat */
    static void truoc(gr p, Graphics g) {
        dang = null;
        try {
            if (bang.isEmpty() || p == null || p.r == null || p.r.L || !HdUi.hd()) {
                return;
            }
            int[] x = (int[]) bang.get(new Integer(p.r.V));
            if (x == null || main.a.Z > 0 && main.a.r == cd.b()) {
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            if ((p.aw + 50) * s < Cam.x() || (p.aw - 50) * s > Cam.x() + main.a.m) {
                return;                                         // ngoai man hinh
            }
            long nay = System.currentTimeMillis();
            if (nay - khungLuc > 14 || nay < khungLuc) {        // khung hinh moi
                khungLuc = nay;
                daVe = 0;
            }
            if (p.r != GameMidlet.i && ++daVe > TOI_DA) {
                return;
            }
            int goc = GOC + x[1] * 300 + x[4] * 100;
            if (x[0] == 3) {
                if (co(goc, 12, nay)) {
                    ve(p, g, x, goc, 12, 75, nay);
                }
            } else if (co(goc + 20, 16, nay) & co(goc + 40, 16, nay)) {
                ve(p, g, x, goc + 20, 16, 70, nay);
                dang = x;
            }
        } catch (Throwable e) {
        }
    }

    /** cuoi gr.a(Graphics): lop truoc con vat (nua truoc cua dai sang) */
    static void sau(gr p, Graphics g) {
        int[] x = dang;
        dang = null;
        if (x == null) {
            return;
        }
        try {
            ve(p, g, x, GOC + x[1] * 300 + x[4] * 100 + 40, 16, 70, System.currentTimeMillis());
        } catch (Throwable e) {
        }
    }
}
