import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Dua Xe - hieu ung: bui banh xe, vat bay, tia no, sao, vet truot, vet gio nitro. Moi thu la ham cua dong ho */
final class DxHieu {
    private DxHieu() {
    }

    static void ve(Graphics g, DxBo b, DxDua d, long nay) {
        int n = d.hN, tu = n - DxDua.HU < 0 ? 0 : n - DxDua.HU;
        for (int i = tu; i < n; i++) {
            int o = i % DxDua.HU;
            long t = nay - d.hT[o];
            if (t < 0 || t > 1500) {
                continue;
            }
            int x = b.ngang(d.hX[o], DxVe.cuon) + b.xien(d.hY[o]) >> 8, y = b.doc(d.hY[o]) >> 8;
            mot(g, b, d, d.hK[o], o, (int) t, x, y);
        }
        DxMoPhong m = d.toi.mp;
        if ((m.nitroT > 0 || m.day > 0) && DxHinh.vet != null) {        // vet gio
            for (int i = 0; i < 9; i++) {
                int per = 240 + i * 23, k = (int) (nay / per), p = (int) (nay % per);
                int yy = 10 + DxVe.bam(k, i) % (b.duoi - 4);
                DxHinh.anh(g, DxHinh.vet, b.w - (b.w + 90) * p / per + 10, yy, 0);
            }
        }
    }

    /** dam bui sau banh sau: gan voi mat duong (vi tri = boi so cua 2,6 met) */
    static void bui(Graphics g, DxBo b, DxXe x, long nay) {
        Image im = DxHinh.bui;
        DxMoPhong m = x.mp;
        int v = m.v + m.vl;
        if (im == null || v < 6000 || m.nhay > 0 || DxLua.muc(x.ghe) == 3) {              // nitro: banh boc chay, khong ve bui de len lua
            return;
        }
        int i = x.ghe, X = (DxVe.px[i] >> 8) - DxXeVe.MUI + 10, Y = DxVe.py[i] >> 8;
        if (X < -40 || X > b.w + 30) {
            return;
        }
        int xi = b.xien((DxVe.py[i] - b.doc(0)) * 2 / 11) >> 8;
        long duoi = (long) (X - xi - b.mui + DxVe.cuon) * DxBo.TRUOC * DxMoPhong.M / b.truoc;
        int cach = m.vy > 60 || m.vy < -60 || m.vl > 5000 || m.dangPhanh() ? 13 * DxMoPhong.M / 5 : 4 * DxMoPhong.M;
        long k = duoi / cach;
        for (int j = 0; j < 4; j++) {
            long q = (k - j) * cach;
            int t = (int) ((duoi - q) * DxMoPhong.MS / v);           // ms tu luc banh xe di qua cho do
            int f = t / 62;
            if (q < 0 || f > 5) {
                continue;
            }
            DxHinh.khung(g, im, f, 22, (b.ngang(q, DxVe.cuon) >> 8) + xi - 11, Y - 14 - f, false);
        }
    }

    private static void mot(Graphics g, DxBo b, DxDua d, int k, int o, int t, int x, int y) {
        int vat = d.hP[o], xe = d.hG[o];
        boolean toi = d.xe[xe] != null && d.xe[xe].toi;
        switch (k) {
            case DxMoPhong.V_NHE:
            case DxMoPhong.V_THAP:
            case DxMoPhong.V_CAO: {
                if (t < 330 && DxHinh.no != null) {
                    DxHinh.khung(g, DxHinh.no, t / 55, 46, x - 25, y - 36, false);
                }
                int loai = vat >= 0 && vat < d.duong.soVat ? d.duong.oK[vat] : -1;
                if (vat >= 0 && toi && loai <= DxMoPhong.THUNG && loai >= 0 && t < 900) {   // coc, thung: bay xoay ra truoc
                    Image im = DxHinh.vat[loai];
                    if (im != null) {
                        int cao = 90 * t / 1000 * 2 - (int) (250L * t * t / 1000000), xx = x + 210 * t / 1000;
                        int lat = t / 90 % 4;
                        DxHinh.vung(g, im, 0, 0, im.getWidth(), im.getHeight(), lat == 0 ? 0 : lat == 1 ? 5 : lat == 2 ? 3 : 6, xx - im.getWidth() / 2, y - 10 - cao, 3);
                    }
                    return;
                }
                if (t < 720) {                          // manh vo
                    int n = k == DxMoPhong.V_NHE ? 6 : 11, mau = loai < 0 ? 0xC8CED8 : DxVe.mauVo(loai);
                    for (int i = 0; i < n; i++) {
                        int h = DxVe.bam(o * 31 + i, vat), vx = h % 260 - 60, vy = 90 + (h >> 9) % 150, c = 2 + (h >> 18) % 3;
                        int xx = x + vx * t / 1000, yy = y - 12 - vy * t / 1000 + (int) (380L * t * t / 1000000);
                        if (yy > y + 4) {
                            yy = y + 4;
                        }
                        g.setColor((h >> 21 & 3) == 0 ? 0xFFFFFF : mau);
                        if ((t / 70 + i & 1) == 0) {
                            g.fillRect(xx, yy, c, c);
                        } else {
                            g.fillTriangle(xx, yy + c, xx + c, yy, xx + c, yy + c);
                        }
                    }
                }
                return;
            }
            case DxMoPhong.V_DO:
                if (t < 330 && DxHinh.no != null) {
                    DxHinh.khung(g, DxHinh.no, t / 55, 46, x - 25, y - 36, false);
                }
                lapLanh(g, x - 30, y - 22, t, 9, 26, o);
                return;
            case DxMoPhong.V_BINH:
            case DxMoPhong.V_KHIEN:
                lapLanh(g, (DxVe.px[xe] >> 8) - 34, (DxVe.py[xe] - DxVe.pz[xe] >> 8) - 18, t, 9, 28, o);
                return;
            case DxMoPhong.V_DAT:
            case DxMoPhong.V_NHAY:
            case DxMoPhong.V_BUN:
                if (DxHinh.bui != null && t < 360) {
                    int f = t / 60;
                    for (int i = 0; i < 3; i++) {
                        DxHinh.khung(g, DxHinh.bui, f, 22, x - 60 + i * 20 + (i - 1) * f * 3, y - 14 - (i == 1 ? f : 0), false);
                    }
                }
                return;
            case DxMoPhong.V_DAU:
                if (t < 1100) {                         // vet banh truot
                    int dai = (DxVe.px[xe] >> 8) - DxXeVe.MUI + 18 - (x - 20), het = b.dai(20 * DxMoPhong.M);         // truot ~20 met
                    dai = dai > het ? het : dai;
                    for (int i = 0; i < dai && DxHinh.truot != null; i += 28) {
                        DxHinh.vung(g, DxHinh.truot, 0, 0, dai - i > 28 ? 28 : dai - i, 9, 0, x - 20 + i, y - 7, 0);
                    }
                }
                return;
            case DxMoPhong.V_DAY_:
            case DxMoPhong.V_NITRO_:
            case DxMoPhong.V_DE_PA:
                lapLanh(g, (DxVe.px[xe] >> 8) - 60, (DxVe.py[xe] >> 8) - 12, t, 6, 22, o);
                return;
            case DxMoPhong.V_DICH:
                giay(g, b.ngang(d.duong.dai, DxVe.cuon) >> 8, b.tren - 30, t, 26, o, 1500);
                return;
            default:
        }
    }

    /** sao lap lanh toa ra */
    private static void lapLanh(Graphics g, int x, int y, int t, int n, int r, int hat) {
        if (t > 520 || DxHinh.sao == null) {
            return;
        }
        for (int i = 0; i < n; i++) {
            int h = DxVe.bam(hat, i), a = i * 360 / n + h % 24, q = r * t / 520 + h % 7;
            int f = 4 + (t / 90 + i) % 3;
            DxHinh.khung(g, DxHinh.sao, f, 12, x - 6 + VeBan.cos(a) * q / 1024, y - 6 + VeBan.sin(a) * q * 3 / 4096, false);
        }
    }

    /** giay mau bung ra tu (x, y) roi roi lac lu ; t ms tu luc bung, het = ms */
    static void giay(Graphics g, int x, int y, int t, int n, int hat, int het) {
        Image im = DxHinh.giay;
        if (im == null || t > het) {
            return;
        }
        for (int i = 0; i < n; i++) {
            int h = DxVe.bam(hat, i), vx = h % 240 - 120, vy = 60 + (h >> 8) % 110;
            int xx = x + vx * t / (t + 700) * 16 / 10 + VeBan.sin((t / 3 + i * 50) % 360) * 5 / 1024, yy = y - vy * t / 1000 + (int) (120L * t * t / 1000000);
            DxHinh.khung(g, im, h % 6 * 4 + (t / 70 + i) % 4, 6, xx, yy, false);
        }
    }
}
