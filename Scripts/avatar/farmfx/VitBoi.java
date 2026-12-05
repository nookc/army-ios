import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;

/**
 * Ban 29 (quan tri gui video hai con thien nga boi lai gan nhau, gap nhau thi hien tim): vit tren ho cong vien BOI QUA LAI.
 *
 * May chu (lan 91, cau hinh vit_boi) gui vit bang ba loai vat the rieng: 106 = vit lon nhin phai (hinh 1300), 108 = vit lon nhin trai
 * (hinh 1306 = 1300 lat san, vi app goc khong lat duoc vat the ban do), 107 = vit con (1301). App cu ve ba loai nay dung yen nhu
 * vit lan 85; app tu ban 29 cho chung chuyen dong:
 *  - Vit lon: chu ky 12 giay - boi ve phia truoc mat 13 diem (2 con dat cach nhau 2 o, quay mat vao nhau thi vua cham mo), dung lai
 *    2,4 giay, quay dau boi ve cho cu. Hai con cung ho chay cung nhip; luc cham mo thi hien TIM bay len giua hai con.
 *  - Vit con: lon ton qua lai 6 diem quanh cho cua no, chu ky 7 giay.
 * Chi doi toa do ngang (js.aw) va loai (kq.b: 106 <-> 108 de quay dau) cua vat the ngay truoc khi app goc ve no, nen thu tu ve truoc / sau
 * theo hang giu nguyen. Vat the cong vien di nhanh kq.d = true cua kq.a (ve nguyen hinh theo ma hinh cua loai, khong co phep lat).
 * PatchFarmFx: dau kq.a(Graphics) them VitBoi.buoc(this, g).
 */
public final class VitBoi {

    private VitBoi() {
    }

    static final int LOAI_VIT = 106, LOAI_CON = 107, LOAI_VIT_TRAI = 108;
    static final int T_VIT = 12000, T_CON = 7000, XA = 13, RONG = 22;

    /** kq -> {x goc, lat goc, o nho} */
    private static final Hashtable GOC = new Hashtable();
    /** vi tri cac con vit lon vua ve (de biet "dang cham mo") */
    private static final int[] VX = new int[8], VY = new int[8], VL = new int[8];
    private static final long[] VT = new long[8];

    /** 0..1000 theo dang "ra - dung - ve - nghi" cua chu ky; huong[0] = dang boi ve (true) */
    private static int ra(int p, boolean[] ve) {
        // p: 0..999 phan nghin chu ky. 0-320 boi ra, 320-520 dung, 520-840 boi ve, 840-1000 nghi o cho cu
        ve[0] = p >= 520 && p < 840;
        if (p < 320) {
            return em(p * 1000 / 320);
        }
        if (p < 520) {
            return 1000;
        }
        if (p < 840) {
            return 1000 - em((p - 520) * 1000 / 320);
        }
        return 0;
    }

    /** vao - ra em (0..1000 -> 0..1000) */
    private static int em(int u) {
        if (u < 500) {
            return 2 * u * u / 1000;
        }
        int v = 1000 - u;
        return 1000 - 2 * v * v / 1000;
    }

    public static void buoc(kq o, Graphics g) {
        try {
            int loai = o.b;
            if (!o.d || (loai != LOAI_VIT && loai != LOAI_CON && loai != LOAI_VIT_TRAI)) {
                return;                                 // vat the ban do cong vien di nhanh "d" cua kq.a (ve nguyen hinh theo ma hinh cua loai)
            }
            ag kieu = ir.f(loai);
            if (kieu == null || (kieu.b != 1300 && kieu.b != 1301 && kieu.b != 1306)) {
                return;                                 // khong phai hinh vit (de phong ma loai trung voi do noi that)
            }
            int[] e = (int[]) GOC.get(o);
            if (e == null) {
                if (GOC.size() > 48) {
                    GOC.clear();                       // vat the cua cac ban do da roi
                }
                e = new int[]{o.aw, loai, GOC.size() & 7};
                GOC.put(o, e);
            }
            long t = System.currentTimeMillis();
            if (e[1] == LOAI_CON) {                     // vit con: troi qua lai 5 diem, khong quay dau (khong co hinh lat)
                int p = (int) ((t + e[0] * 37L) % T_CON) * 1000 / T_CON;
                int u = p < 500 ? em(p * 2) : 1000 - em((p - 500) * 2);
                o.aw = e[0] + u * 5 / 1000;
                return;
            }
            boolean phai = e[1] != LOAI_VIT_TRAI;       // huong luc nghi = huong cua loai goc (106 nhin phai, 108 nhin trai)
            // hai con cung ho (cach nhau khong qua 9 o) dung chung nhip; ho khac lech nua chu ky
            long lech = ((e[0] / 216) & 1) * (T_VIT / 2);
            int p = (int) ((t + lech) % T_VIT) * 1000 / T_VIT;
            boolean[] ve = new boolean[1];
            int u = ra(p, ve);
            int x = e[0] + (phai ? 1 : -1) * (u * XA / 1000);
            o.aw = x;
            // app goc khong lat duoc vat the cong vien -> quay dau bang cach doi sang loai co hinh lat san (106 <-> 108)
            o.b = (short) ((phai ^ ve[0]) ? LOAI_VIT : LOAI_VIT_TRAI);
            int k = e[2];
            VX[k] = x;
            VY[k] = o.ax;
            VL[k] = phai ? 1 : -1;
            VT[k] = t;
            if (!phai || p < 300 || p >= 540) {
                return;                                 // tim do con quay phai ve, luc hai con dang o gan nhau
            }
            for (int i = 0; i < 8; i++) {
                if (i == k || VL[i] != -1 || t - VT[i] > 400 || VY[i] != o.ax) {
                    continue;
                }
                int kc = VX[i] - x;
                if (kc >= RONG - 4 && kc <= RONG + 6) {
                    tim(g, x + (RONG + kc) / 2, o.ax, (int) ((t + lech) % T_VIT) - 300 * T_VIT / 1000);
                    return;
                }
            }
        } catch (Throwable ignored) {
        }
    }

    /** 7 x 6 diem */
    private static final int[] HINH = {0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08};

    /** tim bay len tu giua hai con vit; ms = thoi gian tu luc bat dau gap nhau */
    private static void tim(Graphics g, int xGiua, int y, int ms) {
        int z = js.ay < 1 ? 1 : js.ay;
        for (int n = 0; n < 2; n++) {                   // 2 trai tim lech nhau 0,7 giay, moi trai bay 1,4 giay
            int m = (ms - n * 700) % 1400;
            if (ms - n * 700 < 0) {
                continue;
            }
            int len = m * 13 / 1400;                     // bay len 13 diem
            int cx = (xGiua - 3 + (n == 0 ? -2 : 3)) * z, cy = (y - 4 - len) * z;
            for (int r = 0; r < 6; r++) {
                for (int c = 0; c < 7; c++) {
                    if ((HINH[r] & (0x40 >> c)) != 0) {
                        boolean sang = (r == 1 && c == 1) || (r == 0 && c == 1);
                        g.setColor(sang ? 0xFFD0E0 : (m > 1050 ? 0xFF8FB0 : 0xFF3B6B));
                        g.fillRect(cx + c * z, cy + r * z, z, z);
                    }
                }
            }
        }
    }
}
