import javax.microedition.lcdui.Graphics;

/**
 * Dua Xe (ban 69) - CAN TRON man ngang va PHIM 4 HUONG man doc: doi cho ngon tay thanh lenh lai, ve can / phim.
 * Luong su kien cham ghi (moi lan ngon tay nhich la tinh lai ngay, khong doi khung hinh sau), luong ve doc.
 * <ul>
 *   <li>Can tron: dat ngon o dau thi tam vanh o do. Len / xuong tinh theo quang ngon di (het co o ~19 diem = 4,6 mm), day phai / keo trai = tien / lui.
 *       Ngon ra khoi vanh KEO diem thi vanh chay theo: dao chieu khong phai keo nguoc ca quang dai.</li>
 *   <li>Phim 4 huong: cham dung phim nao an phim do ; da cham roi thi tinh theo ngon TRUOT (tam huong chay theo, cach ngon toi da 26 diem): truot tu len sang xuong ~36 diem,
 *       khong can nhac tay, mat khong can nhin phim.</li>
 * </ul>
 */
final class DxCan {
    /** num can di xa tam nhat ; ngon ra khoi vanh them bao nhieu thi vanh chay theo ; phim: tam huong cach ngon xa nhat */
    private static final int XA = 28, KEO = 14, TAM = 26;

    /** co ngon tay dang giu ; dang la phim 4 huong (khong phai can tron) */
    boolean giu, phim;
    /** tam vanh (tam huong), cho ngon tay */
    int tx, ty, nx, ny;
    /** len xuong: can -8..8, phim -1..1 ; tien lui -1..1 */
    int y, g;
    /** can cham sat mep man hinh: con bao nhieu diem de keo xuong / keo trai */
    private int coDuoi, coTrai;
    /** luc cham / nha gan nhat, cho ngon luc nha (num bat ve giua) */
    long luc;
    int bx, by;

    private static int can(int v) {
        int r = v, t = v + 1 >> 1;
        while (t < r) {
            r = t;
            t = t + v / t >> 1;
        }
        return r;
    }

    /** dat ngon xuong: can tron */
    void dat(DxBo b, int x, int y0) {
        phim = false;
        tx = nx = x;
        ty = ny = y0;
        coDuoi = b.h - 2 - y0;
        coTrai = x - 1;
        y = g = 0;
        giu = true;
        luc = System.currentTimeMillis();
    }

    /** dat ngon xuong: phim 4 huong */
    void datPhim(DxBo b, int x, int y0) {
        phim = true;
        tx = b.pX;
        ty = b.pY;
        nx = x;
        ny = y0;
        y = g = 0;
        giu = true;
        luc = System.currentTimeMillis();
        tinhPhim();
    }

    void keo(int x, int y0) {
        nx = x;
        ny = y0;
        if (phim) {
            tinhPhim();
        } else {
            tinhCan();
        }
    }

    void nha() {
        if (giu) {
            bx = nx - tx;
            by = ny - ty;
            luc = System.currentTimeMillis();
        }
        giu = false;
        y = g = 0;
    }

    private void tinhCan() {
        int dx = nx - tx, dy = ny - ty, r = can(dx * dx + dy * dy);
        if (r > XA + KEO) {
            tx = nx - dx * (XA + KEO) / r;
            ty = ny - dy * (XA + KEO) / r;
            dx = nx - tx;
            dy = ny - ty;
        }
        if (dy > 0 && coDuoi < 24) {
            dy = dy * 24 / (coDuoi < 8 ? 8 : coDuoi);
        }
        if (dx < 0 && coTrai < 16) {
            dx = dx * 16 / (coTrai < 6 ? 6 : coTrai);
        }
        int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, chet = 5 + ax / 6;          // day het sang phai: ngon cai hay cheo len / xuong mot chut, bo qua
        int m = ay < chet ? 0 : 1 + (ay - chet) / 2;
        m = m > 8 ? 8 : m;
        y = dy < 0 ? -m : m;
        g = ax < (g != 0 ? 8 : 11) || ax * (g != 0 ? 3 : 2) < ay ? 0 : dx > 0 ? 1 : -1;
    }

    private void tinhPhim() {
        int dx = nx - tx, dy = ny - ty, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        boolean d = y != 0 ? ay >= 7 && ay * 2 >= ax : ay >= 10 && ay * 3 >= ax * 2, n = g != 0 ? ax >= 7 && ax * 2 >= ay : ax >= 10 && ax * 3 >= ay * 2;
        y = !d ? 0 : dy < 0 ? -1 : 1;
        g = !n ? 0 : dx < 0 ? -1 : 1;
        int m = ax > ay ? ax : ay;
        if (m > TAM) {                              // giu nguyen huong, chi keo tam lai gan
            tx = nx - dx * TAM / m;
            ty = ny - dy * TAM / m;
        }
    }

    /** ma lenh cua can tron */
    int ma() {
        return DxMoPhong.CAN + (g + 1) * 17 + y + 8;
    }

    // ------------------------------------------------------------------ ve

    void ve(Graphics g0, DxBo b, long nay) {
        if (b.lai == DxBo.L_CAN) {
            veCan(g0, b, nay);
        } else if (b.lai == DxBo.L_DOC) {
            for (int k = 0; k < 4; k++) {
                vePhim(g0, k, b.pX + (k == 2 ? -b.pC : k == 3 ? b.pC : 0), b.pY + (k == 0 ? -b.pC : k == 1 ? b.pC : 0), giu && phim && (k < 2 ? y == (k == 0 ? -1 : 1) : g == (k == 2 ? -1 : 1)));
            }
        }
    }

    /** k: 0 len, 1 xuong, 2 trai, 3 phai ; (x, y) = tam phim */
    static void vePhim(Graphics g, int k, int x, int y, boolean bam) {
        DxHinh.khung(g, DxHinh.phim, k + (bam ? 4 : 0), 56, x - 28, y - 28, false);
    }

    private void veCan(Graphics g0, DxBo b, long nay) {
        boolean on = giu && !phim;
        int x = on ? tx : b.cX, y0 = on ? ty : b.cY, dx = 0, dy = 0;
        if (on) {
            dx = nx - tx;
            dy = ny - ty;
        } else if (nay - luc < 110 && nay >= luc) {             // vua nha: num bat ve giua
            int k = (int) (110 - (nay - luc));
            dx = bx * k * k / 12100;
            dy = by * k * k / 12100;
        }
        int r = can(dx * dx + dy * dy);
        if (r > XA) {
            dx = dx * XA / r;
            dy = dy * XA / r;
        }
        DxHinh.khung(g0, DxHinh.vanh, on ? 1 : 0, 92, x - 46, y0 - 46, false);
        if (on) {
            if (y != 0) {
                DxHinh.khung(g0, DxHinh.huong, y < 0 ? 0 : 1, 24, x - 12, y0 - 12 + (y < 0 ? -33 : 33), false);
            }
            if (g != 0) {
                DxHinh.khung(g0, DxHinh.huong, g < 0 ? 2 : 3, 24, x - 12 + (g < 0 ? -33 : 33), y0 - 12, false);
            }
        }
        DxHinh.khung(g0, DxHinh.num, on ? 1 : 0, 46, x + dx - 23, y0 + dy - 23, false);
    }
}
