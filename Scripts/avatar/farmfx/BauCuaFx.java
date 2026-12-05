/**
 * Bau Cua - ban 34 (may chu lan 99, video quan tri "cong tien nhung hien 0" + anh "-6000000" bi cat mep).
 *
 * 1) Ket thuc van (lenh 51 FINISH): app goc doc 5 so (moi ghe 1 so), hien so do o bong bong tren dau VA cong vao tien tren ghe (so 32 bit).
 *    Nguoi co tren 2.147.483.647 xu: may chu phai gui phan chenh da chan tran (= 0) de tien tren ghe khong tran so -> bong bong hien 0
 *    du da cong tien that. May chu lan 99 gui THEM 5 so that sau 5 so cu (app cu khong doc). Ham nay thay cho ja.a(int[]) trong da.a(jr):
 *    doc 5 so that (neu co), de app goc lam nhu cu (cong phan chenh), roi ghi lai bong bong bang so that.
 * 2) Bong bong o man song bai (fh): app goc chi giu tam bong bong cach mep 30 diem bat ke bong bong rong bao nhieu -> "-6000000" o ghe
 *    sat mep trai bi cat. Kep theo dung nua be rong bong bong.
 */
public final class BauCuaFx {
    // 3) Bong bong cua nguoi ngoi ghe ve cung luc ve nguoi, ma o cuoc (6 o) ve SAU nguoi (ban 28: canh to khong che o) -> bong bong cua ghe
    //    hai ben nam duoi o, so dai bi che. Cuoi ja.b(Graphics) ve lai bong bong len tren cung (kx.d), xem bongTren.

    private BauCuaFx() {
    }

    /** thay cho ja.a(int[] ai) o lenh 51 (PatchFarmFx.bcTienThat) */
    public static void ketThuc(ja o, int[] ai, jr j) {
        int[] that = null;
        try {
            java.io.DataInputStream d = j.b();
            int[] t = new int[ai.length];
            for (int i = 0; i < ai.length; i++) {
                t[i] = d.readInt();                 // may chu cu: het goi -> loi -> giu nhu cu
            }
            that = t;
        } catch (Throwable e) {
            that = null;
        }
        o.a(ai);
        if (that == null) {
            return;
        }
        try {
            int n = kx.m.size();
            for (int i = 0; i < ai.length && i < n && i < 5; i++) {
                hn h = (hn) kx.m.elementAt(i);
                if (h != null && h.w != -1 && that[i] != ai[i]) {
                    kx.a(h.w, String.valueOf(that[i]));
                }
            }
        } catch (Throwable e) {
        }
    }

    /** cuoi ja.b(Graphics) (PatchFarmFx.bcBongTren): dang choi thi ve lai bong bong cac ghe len tren o cuoc / tien bay */
    public static void bongTren(javax.microedition.lcdui.Graphics g) {
        try {
            if (!(kx.j || kx.k)) {
                return;
            }
            main.a.c(g);
            kx.d(g);
        } catch (Throwable e) {
        }
    }

    /** cuoi fh.a() (bong bong con song): o man song bai giu ca bong bong trong man hinh (PatchFarmFx.bongKep) */
    public static void kep(fh o) {
        try {
            if (kx.i == null || main.a.r != kx.i) {
                return;
            }
            int w = main.a.m;
            // be rong bong bong tinh lai nhu fh.a(int, String) (truong f cua fh la private): 1 dong = chu + 20, nhieu dong = 80 * Y, it nhat 30 * Y
            String[] d = o.d;
            int f = d != null && d.length == 1 ? main.a.N.a(d[0]) + 20 : 80 * gy.Y;
            if (f < 30 * gy.Y) {
                f = 30 * gy.Y;
            }
            int nua = f / 2 + 3;
            if (nua * 2 >= w) {
                return;
            }
            if (o.a - nua < 0) {
                o.a = nua;
            }
            if (o.a + nua > w) {
                o.a = w - nua;
            }
        } catch (Throwable e) {
        }
    }
}
