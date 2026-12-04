/**
 * Lan 83 (app ban 25) - quan tri: "Fix lai loi bo ra ngoai". Gia suc trong chuong (lop dt) chon diem den trong long chuong, nhung moi lan
 * vuong vat can (bien MUA o goc phai chuong) app day con vat lech di mot doan roi cho dung (ai.e() -> gx.b / gx.c); lech nhieu lan thi
 * troi sang cot hang rao ben phai. Moi lan con vat dung lai (dt.h()) kep vi tri vao long chuong:
 *   x: go.C.a + 12 .. go.C.a + 8 + go.w * 24   (dung khoang diem den dt.c() chon: long chuong rong go.w o)
 *   y: go.C.b + 12 .. go.C.b + 80             (3 hang o ben trong, hang thu 4 la hang rao duoi + cong)
 * PatchFarmFx.chuongBo chen "ChuongBo.kep(this)" vao dau dt.h().
 */
public final class ChuongBo {

    private ChuongBo() {
    }

    public static void kep(ai a) {
        try {
            if (a == null || go.C == null || go.w <= 0 || a.f) {
                return;                          // a.f: dang duoc dat ra diem ban (dt.r) - khong kep
            }
            int x0 = go.C.a + 12, x1 = go.C.a + 8 + go.w * 24;
            int y0 = go.C.b + 12, y1 = go.C.b + 80;
            if (a.aw < x0) {
                a.aw = x0;
            } else if (a.aw > x1) {
                a.aw = x1;
            }
            if (a.ax < y0) {
                a.ax = y0;
            } else if (a.ax > y1) {
                a.ax = y1;
            }
        } catch (Throwable t) {
        }
    }
}
