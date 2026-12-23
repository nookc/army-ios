import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/** Dua Xe - ve nguoi ngoi trong xe: dau, toc, mu, kinh, ao cua chinh nhan vat ; BO thu cuoi, canh, hao quang, do cam tay (che het duong) */
final class DxNguoi {
    /** tu the: ngoi, tay dua ra truoc (cam lai) ; gio tay mung */
    static final int LAI = 14, MUNG = 8, DUNG = 0;

    private DxNguoi() {
    }

    static Vector chep(hn h) {
        Vector v = new Vector();
        Vector e = h.e;
        if (e != null) {
            for (int i = 0; i < e.size(); i++) {
                v.addElement(e.elementAt(i));
            }
        }
        return v;
    }

    /** lop do giu lai: 10 quan, 20 ao, 30 mat, 40 mat (bieu cam), 50 toc, 51..54 mat na kinh khuyen tai, 60 mu */
    static boolean giu(ld p, boolean quan) {
        int j = p.j;
        return j >= 20 && j <= 60 || quan && j == 10;
    }

    /** chan (diem moc) o x, y ; huong 0 = nhin phai, 2 = nhin trai ; bieu = ma do mat (4 = mat thuong cua nguoi do) */
    static void ve(Graphics g, Vector mac, int bieu, int khung, int x, int y, int huong, boolean quan) {
        if (mac == null) {
            return;
        }
        try {
            int n = mac.size();
            for (int i = 0; i < n; i++) {
                ld p = fx.a(((hx) mac.elementAt(i)).a);
                if (p == null || !giu(p, quan)) {
                    continue;
                }
                if (p.j == 40 && bieu != 4) {
                    ld q = fx.a((short) bieu);
                    if (q != null) {
                        p = q;
                    }
                }
                HdUi.vePhanAn(p, g, khung, x, y, huong);
            }
        } catch (Throwable e) {
        }
    }
}
