/**
 * Ban 32 (quan tri gui anh muc "Nang chuong ga vit" trong bang Cham soc nhanh: "co bang nang cap ca bo gi nhu nang cap dat ay, bo nhu nay
 * di. lam lai app moi"): BIEN "MUA" RIENG cho chuong ga vit trong nong trai cua minh, bam vao hien bang hoi gia + 2 nut xu / luong y nhu
 * bien cua chuong bo va ao ca.
 *
 * App goc chi co 2 bien: o ban do 187 (chuong bo -> loai o 95 -> lenh 80) va 188 (ao ca -> loai o 96 -> lenh 81). Bien moi:
 *  - dat(n): cuoi ham dung ban do ir.a(InputStream, n, boolean) cua nong trai (n = 25). Tim o loai 95 (bien chuong bo - chi nong trai
 *    CUA MINH moi co), dat them mot o loai 95 cach 4 o ve ben phai, thap hon 1 hang (bai co, sat ben phai o ga) va ve cung hinh bien
 *    (vat the cc loai -10 nhu app goc). Chuong bo mo rong thi ca cum doi theo vi vi tri tinh tu bien chuong bo.
 *  - cham(x, y): dau ir.a(int, int) (xu ly o vua bam / o truoc mat) - nho diem ban do cua o do.
 *  - goi(it, n, cach): thay moi loi goi it.f(n, cach) (lenh 80). n = 0 (vua bam bien): o vua bam la o bien ga thi gui byte 2
 *    (hoi gia chuong ga vit), khong thi byte 3 (hoi thang chuong bo - may chu khong hien bang 2 lua chon cua app cu nua).
 *    n = 1 (bam nut xu / luong): dang hoi chuong ga thi cach tra + 2 (2 = xu, 3 = luong).
 * May chu tu lan 95 (MoRongNongTrai.nangCap) hieu cac byte nay.
 */
public final class ChuongGa {

    private ChuongGa() {
    }

    /** o (chi so trong ir.g) cua bien chuong ga; -1 = ban do nay khong co bien ga */
    static int gaO = -1;
    /** diem ban do cua o vua bam (ir.a(int, int)) */
    static int chamX = -1, chamY = -1;
    /** bang dang mo la cua chuong ga vit */
    static boolean hoiGa;

    public static void dat(int n) {
        try {
            gaO = -1;
            if (n != 25 || ir.g == null || ir.e <= 0 || ir.l == null || go.m == null) {
                return;
            }
            int bo = -1;
            for (int i = 0; i < ir.g.length; i++) {
                if (ir.g[i] == 95) {
                    bo = i;
                    break;
                }
            }
            if (bo < 0) {
                return;                          // nong trai nguoi khac: khong co bien
            }
            int cot = bo % ir.e, hang = bo / ir.e;
            int[] lc = {4, 5, 3, 4, 5}, lh = {1, 1, 1, 0, 0};       // hang duoi (ngang o ga) truoc: di ngang hang bien chuong bo khong dung phai
            for (int k = 0; k < lc.length; k++) {
                int c = cot + lc[k], h = hang + lh[k], o = h * ir.e + c;
                if (c >= ir.e || o >= ir.g.length || ir.g[o] != 80) {
                    continue;                    // chi dat len o trong di lai duoc
                }
                ir.g[o] = 95;
                ir.l.addElement(new cc(-10, c * ir.i + 20, h * ir.i + 20, go.m.getWidth()));
                ir.a(ir.l);
                gaO = o;
                return;
            }
        } catch (Throwable t) {
            gaO = -1;
        }
    }

    public static void cham(int x, int y) {
        chamX = x;
        chamY = y;
    }

    public static void goi(it a, int n, int cach) {
        int b = n, c = cach;
        try {
            if (n == 0) {
                hoiGa = gaO >= 0 && ir.a == 24 && ir.d(chamX, chamY) == gaO;
                b = hoiGa ? 2 : 3;
                c = 0;
            } else if (n == 1 && hoiGa) {
                c = cach + 2;
            }
        } catch (Throwable t) {
            b = n;
            c = cach;
        }
        a.f(b, c);
    }
}
