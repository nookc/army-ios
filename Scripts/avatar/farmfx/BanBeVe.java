import javax.microedition.lcdui.Graphics;

/**
 * Lan 83 (app ban 25) - quan tri: "Cho nut xanh do ra xa them 1 quang nho de hien thi logo trai tim hoac nhan cua nhung nguoi da hen ho va
 * ket hon". Danh sach ban be (cy.a(Graphics)): moi dong co 3 hinh - truoc ten (hn.X: hoi nhom), sau ten (hn.aa) va truoc dong trang thai
 * (hn.ab). May chu lan 83 gui nguoi co doi: aa = tim / nhan, ab = cham xanh / do. PatchFarmFx.banBeCham thay lenh ve hinh ab bang ham nay:
 * ve cham TREN DONG TEN, sau tim / nhan mot quang, va khong thut dong trang thai nua.
 */
public final class BanBeVe {

    private BanBeVe() {
    }

    /**
     * Ban 33 (quan tri gui anh danh sach Ban be: "Cho vong tron ra xa 1 khoang nho nua"): hinh sau ten (hn.aa - cham xanh / do, hoac tim /
     * nhan) lui sang phai them KHE diem so voi cho cu (game goc dat tam hinh ngay sat chu cuoi cua ten). Cham tren dong ten sau tim / nhan
     * (cham() ben duoi) lui theo cung khoang.
     */
    static int khe() {
        return 5 * gy.Y;
    }

    /** PatchFarmFx.banBeSau: thay lenh fx.a(g, hn.aa, x, y, neo) trong cy.a(Graphics) */
    public static void sau(Graphics g, int id, int x, int y, int neo) {
        int xx = x;
        try {
            xx = x + khe();
        } catch (Throwable t) {
        }
        fx.a(g, id, xx, y, neo);
    }

    public static void cham(Graphics g, int id, int x, int y, int neo, hn h) {
        try {
            int k = gy.Y;
            int truoc = h.X != -1 ? 6 * k : 0;
            int xx = 60 + 6 * k + (truoc << 1) + (k - 1) * 30 + main.a.K.a(h.x) + (h.aa != -1 ? 14 * k : 0) + khe();
            int yy = y - 15 * k - gy.af / 2 + gy.ah / 2;
            fx.a(g, id, xx, yy, neo);
        } catch (Throwable t) {
            try {
                fx.a(g, id, x, y, neo);
            } catch (Throwable e) {
            }
        }
    }
}
