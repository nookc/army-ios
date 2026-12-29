import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/** Ban 85: phao hoa no tren troi thi ve SAU moi vat va moi nguoi trong khu. ThuDi.dauKhung dem so vat cua khung, HdUi.veDong / veVat / veKhac bao tung vat da qua. */
final class PhaoNo {
    private static final jo[] cho = new jo[48];
    private static int so, con;

    private PhaoNo() {
    }

    private static int dai(Vector v) {
        return v == null ? 0 : v.size();
    }

    static void dau() {
        so = 0;
        con = dai(ir.m) + dai(ir.l) + dai(ir.n);
    }

    /** true = la phao, de lai ve sau */
    static boolean giu(js o) {
        if (!(o instanceof jo) || !((jo) o).phao()) {
            return false;
        }
        if (so < cho.length) {
            cho[so++] = (jo) o;
        }
        return true;
    }

    /** qua 1 vat ; vat cuoi cung thi ve het phao dang cho */
    static void qua(Graphics g) {
        if (--con > 0 || so == 0) {
            return;
        }
        int n = so;
        so = 0;
        for (int i = 0; i < n; i++) {
            try {
                cho[i].a(g);
            } catch (Throwable e) {
            }
            cho[i] = null;
        }
    }
}
