import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Dua Xe ban 69 - LUA: ong xa phut lua 3 muc (dang chay, dang tien, nitro / mui ten tang toc), banh sau boc chay va de lai vet chay tren mat duong khi nitro,
 * tan lua, anh lua hat xuong duong, qua cau lua luc vua bam nitro. Chi luong ve dung ; khong dung toi mo phong (moi app thay giong nhau, khong doi luat).
 */
final class DxLua {
    /** mieng ong xa cua tung xe trong khung 68 x 44 (x, y) */
    private static final int[] ONG = {2, 30, 2, 33, 1, 29, 1, 29, 4, 29};
    /** tam banh sau */
    private static final int[] BANH = {16, 33, 16, 33, 15, 33, 16, 33, 15, 31};
    /** duoi xe thap xuong / nhac len theo goc nghieng 0..4 */
    private static final int[] LECH = {3, 1, 0, -1, -3};
    /** 3 dai lua: goc lua o cot nao, cao 1 khung, so khung, ms moi khung */
    private static final int[] RX = {40, 61, 106}, CAO = {20, 28, 44}, SO = {12, 12, 16}, MS = {38, 36, 34};
    private static final int[] TAN = {0, 2, 4, 9};
    private static final int DOI = 640, VN = 16;

    private static DxDua cua;
    private static long truoc;
    private static final int[] muc = new int[5], vN = new int[5];
    private static final long[] luc = new long[5], no = new long[5], kCu = new long[5];
    /** vet chay: cho tren duong, luc boc chay, hang ngang (1/256 diem), kieu */
    private static final long[][] vX = new long[5][VN], vT = new long[5][VN];
    private static final int[][] vY = new int[5][VN], vB = new int[5][VN];

    private DxLua() {
    }

    static int muc(int ghe) {
        return muc[ghe];
    }

    /** xe nay luc nay dang ra phut lua muc may */
    private static int can(DxDua d, DxXe x, long nay) {
        DxMoPhong m = x.mp;
        if (x.roi || m.choang > 0) {
            return 0;
        }
        if (m.nitroT > 0 || m.day > 0) {
            return 3;
        }
        if (nay < d.goc) {                          // den do: ai cung ne po theo nhip ga
            int p = (int) ((nay + x.ghe * 317) % 1000);
            return d.goc - nay < 4200 && p < 220 ? p < 120 ? 2 : 1 : 0;
        }
        if (m.v < 6000 || m.vl < -4000 || m.dangPhanh()) {
            return 0;
        }
        return m.vl > 4000 ? 2 : 1;
    }

    /** moi khung 1 lan, sau khi DxVe tinh xong cho dung cua 5 xe */
    static void nhip(DxBo b, DxDua d, long nay) {
        if (cua != d || nay < truoc || nay - truoc > 2500) {
            for (int i = 0; i < 5; i++) {
                muc[i] = 0;
                luc[i] = no[i] = 0;
                kCu[i] = Long.MAX_VALUE;
                for (int j = 0; j < VN; j++) {
                    vT[i][j] = 0;
                }
            }
        }
        cua = d;
        truoc = nay;
        long met = DxBo.TRUOC * (long) DxMoPhong.M;
        long cach = (b.w >= 400 ? 15 : 11) * met / b.truoc;
        for (int i = 0; i < 5; i++) {
            DxXe x = d.xe[i];
            int c = x == null ? 0 : can(d, x, nay);
            long t = nay - luc[i];
            if (c > muc[i] && t >= 55) {            // lon dan: nho -> vua -> phut manh
                luc[i] = nay;
                if (++muc[i] == 3 && nay - no[i] > 700) {
                    no[i] = nay;
                }
            } else if (c < muc[i] && t >= (c == 0 ? 45 : 110)) {
                luc[i] = nay;
                muc[i]--;
            }
            if (x == null) {
                continue;
            }
            int X = (DxVe.px[i] >> 8) - DxXeVe.MUI + 16 - xien(b, DxVe.py[i]);
            long q = (X - b.mui + DxVe.cuon) * met / b.truoc, k = q / cach;
            if (muc[i] == 3 && x.mp.nhay == 0 && k > kCu[i] && k > 0) {
                for (long j = k - kCu[i] > 3 ? k - 2 : kCu[i] + 1; j <= k; j++) {
                    int o = vN[i]++ % VN;
                    vX[i][o] = j * cach;
                    vT[i][o] = nay;
                    vY[i][o] = DxVe.py[i];
                    vB[i][o] = (int) (j * 7 % 3) * 9;
                }
            }
            kCu[i] = k;
        }
    }

    private static int xien(DxBo b, int py) {
        return b.xien((py - b.doc(0)) * 2 / 11) >> 8;
    }

    /** nam sat mat duong: anh lua hat xuong + vet chay (ve truoc moi vat can va moi xe) */
    static void duong(Graphics g, DxBo b, DxDua d, long nay) {
        for (int i = 0; i < 5; i++) {
            int x0 = (DxVe.px[i] >> 8) - DxXeVe.MUI, m = muc[i];
            if (m > 0 && d.xe[i] != null && x0 > -30 && x0 < b.w + 130) {
                DxHinh.khung(g, DxKieu.lua(d.xe[i].mac, 6), m - 1, 26, x0 + ONG[i * 2] - 110 + (int) (nay / 45 & 1), (DxVe.py[i] >> 8) - 14, false);
            }
        }
        if (DxHinh.luaVet == null) {
            return;
        }
        for (int i = 0; i < 5; i++) {
            boolean toi = d.xe[i] != null && d.xe[i].toi;
            Image vet = d.xe[i] != null ? DxKieu.lua(d.xe[i].mac, 4) : DxHinh.luaVet;
            for (int n = vN[i], j = n - VN < 0 ? 0 : n - VN; j < n; j++) {
                int o = j % VN;
                long t = nay - vT[i][o];
                if (t < 0 || t >= DOI) {
                    continue;
                }
                int f = (int) (t * 9 / DOI), x = (b.ngang(vX[i][o], DxVe.cuon) >> 8) + xien(b, vY[i][o]), y = vY[i][o] >> 8;
                if (x < -20 || x > b.w + 20) {
                    continue;
                }
                if (toi) {                          // hang banh ben kia
                    DxHinh.khung(g, vet, (vB[i][o] + 9) % 27 + f, 24, x - 15, y - 25, false);
                }
                DxHinh.khung(g, vet, vB[i][o] + f, 24, x - 18, y - 18, false);
            }
        }
    }

    /** lua ong xa: ve TRUOC than xe (goc lua nam trong mieng ong) */
    static void ong(Graphics g, int ghe, int x0, int y0, int ng, int m, long nay, DxKieu q) {
        Image im = m > 0 ? q != null ? q.lua(m - 1) : DxHinh.luaOng[m - 1] : null;
        if (im == null) {
            return;
        }
        m--;
        int o = q != null ? 0 : ghe * 2;
        DxHinh.khung(g, im, (int) ((nay + ghe * 97) / MS[m] % SO[m]), CAO[m], x0 + ONG[o] - RX[m] + 1, y0 + ONG[o + 1] + LECH[ng] - CAO[m] / 2, false);
    }

    /** ve SAU than xe: banh boc chay, qua cau lua luc bam nitro, tan lua bay */
    static void sau(Graphics g, int ghe, int x0, int y0, int ng, long nay, DxKieu q) {
        int m = muc[ghe], o = q != null ? 0 : ghe * 2, cap = q != null ? q.cap : 0, x = x0 + ONG[o], y = y0 + ONG[o + 1] + LECH[ng];
        if (m == 3 || cap >= 4 && m == 2 || cap >= 5 && m == 1) {           // sieu xe SSSS, SSSSS: banh chay ca luc khong nitro
            DxHinh.khung(g, q != null ? q.lua(3) : DxHinh.luaBanh, (int) ((nay + ghe * 61) / 36 % 12), 32, x0 + BANH[o] - 39, y0 + BANH[o + 1] - 18 - ng, false);
        }
        long t = nay - no[ghe];
        if (t >= 0 && t < 7 * 46) {
            DxHinh.khung(g, q != null ? q.lua(5) : DxHinh.luaBung, (int) t / 46, 60, x - 34 - (int) t / 8, y - 30, false);
        }
        for (int j = 0; j < cap - 1 && cap >= 3; j++) {                      // sieu xe: sao lap lanh quanh than, cap cao nhieu hon
            int p = 520 + j * 97, u = (int) ((nay + j * 311) % p), h = DxVe.bam((int) ((nay + j * 311) / p) * 17 + j, ghe + 9);
            if (u < 330) {
                DxHinh.khung(g, DxHinh.sao, 4 + u / 110 % 3, 12, x0 + h % 62 - 2, y0 + 6 + (h >> 8) % 26, false);
            }
        }
        Image tan = q != null ? q.lua(7) : DxHinh.luaTan;
        if (tan == null) {
            return;
        }
        for (int j = 0; j < TAN[m]; j++) {
            int p = 380 + j * 53 % 240;
            long k = (nay + j * 211 + ghe * 83) / p;
            int u = (int) ((nay + j * 211 + ghe * 83) % p), h = DxVe.bam((int) k * 31 + j, ghe + 5), xa = (90 + h % 110) * (m + 1) / 3;
            DxHinh.khung(g, tan, u * 6 / p, 6, x - 8 - xa * u / 1000 - (h >> 7) % (m * 9 + 4), y - 3 + (h >> 11) % 9 - 4 - (8 + (h >> 15) % 34) * u / 1000, false);
        }
    }
}
