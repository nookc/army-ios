import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Hinh cua ban Bai Mau: cac hinh con nam trong vai tam (BmBang, tu sinh boi nhap/ve/ve_bai_mau.py), ve theo diem neo. 1 la bai = nen mau + ky hieu
 * giua + 2 ky hieu goc -> 108 la chi can 5 nen va 15 ky hieu. La tren ban nghieng duoc 5 goc (-14, -7, 0, 7, 14 do), la up moi 15 do.
 */
final class BmHinh {
    static final int LAY_T = 40, CAO_T = 56, LAY_B = 48, CAO_B = 67, LAY_N = 26, CAO_N = 36;
    private static short[] b;
    private static Image[] tam;
    private static final Image[] ban = new Image[4];
    /** nap truoc: so tam da xet xong, cho mat ban kieu nao */
    private static int daNap, napCho = -2;

    private BmHinh() {
    }

    // ------------------------------------------------------------------ thoi gian, nhip mem (1024 = 1)

    static int phan(long bay, long t0, int dai) {
        long t = bay - t0;
        return t <= 0 ? 0 : t >= dai ? 1024 : (int) (t * 1024 / dai);
    }

    static int chia(int v) {
        return v >= 0 ? (v + 512) >> 10 : -((512 - v) >> 10);
    }

    /** nhanh roi cham dan */
    static int ra(int t) {
        int u = 1024 - t;
        return 1024 - (((u * u) >> 10) * u >> 10);
    }

    /** cham - nhanh - cham */
    static int giua(int t) {
        if (t < 512) {
            return (((t * t) >> 9) * t) >> 9;
        }
        int u = 1024 - t;
        return 1024 - ((((u * u) >> 9) * u) >> 9);
    }

    /** vuot qua mot chut roi ve (bat len) */
    static int bat(int t) {
        int u = t - 1024, u2 = (u * u) >> 10;
        return 1024 + ((2766 * ((u2 * u) >> 10) + 1742 * u2) >> 10);
    }

    // ------------------------------------------------------------------ hinh con

    static void nap() {
        if (b == null) {
            String s = BmBang.B;
            short[] v = new short[s.length()];
            for (int i = 0; i < v.length; i++) {
                v[i] = (short) (s.charAt(i) - 256);
            }
            tam = new Image[BmBang.TAM.length];
            b = v;
        }
    }

    /** tam k co dung toi o co man nay khong (kb = kieu mat ban, xem BmCho.ban) */
    private static boolean can(int k, int kb) {
        String s = BmBang.TAM[k];
        if (s.endsWith("xep2")) {
            return VeBan.hd();                                       // 2 goc nghieng nhieu: chi app net cao co
        }
        if (s.endsWith("nho1")) {
            return kb != 0 && kb != 1;
        }
        return s.indexOf("hao") < 0 || s.endsWith(kb == 0 ? "hao_ngang" : kb == 1 ? "hao_doc" : "hao1");
    }

    /** nap 1 tam nua (goi moi nhip luc con o phong cho, de luc vao van khong phai doi) ; false = da du */
    static boolean napDan(int kb) {
        nap();
        if (napCho != kb) {
            napCho = kb;
            daNap = 0;
        }
        while (daNap < tam.length) {
            int k = daNap++;
            if (tam[k] == null && can(k, kb)) {
                tamAnh(k);
                return true;
            }
        }
        if (kb >= 0 && ban[kb] == null) {
            anhBan(kb);
            return true;
        }
        return false;
    }

    /** app net cao dung ban 4x o luong nen ke tu lan ve dau tien: cham vao 1 diem trong suot cua tung tam de no lam san */
    static void danhThuc(Graphics g) {
        if (b == null || !VeBan.hd()) {
            return;
        }
        for (int i = 0; i < tam.length; i++) {
            danhThuc(g, tam[i]);
        }
        for (int i = 0; i < ban.length; i++) {
            danhThuc(g, ban[i]);
        }
    }

    private static void danhThuc(Graphics g, Image a) {
        if (a != null) {
            g.drawRegion(a, a.getWidth() - 1, a.getHeight() - 1, 1, 1, 0, 2, 2, 0);       // goc phai duoi cua moi tam luon trong
        }
    }

    private static Image tamAnh(int k) {
        Image a = tam[k];
        if (a == null) {
            a = VeBan.anh(BmBang.TAM[k]);
            tam[k] = a;
        }
        return a;
    }

    /** ve hinh i, diem neo tai (x, y) */
    static void ve(Graphics g, int i, int x, int y) {
        int k = i * 7;
        Image a = tamAnh(b[k]);
        if (a != null) {
            g.drawRegion(a, b[k + 1], b[k + 2], b[k + 3], b[k + 4], 0, x - b[k + 5] + 200, y - b[k + 6] + 200, 0);
        }
    }

    /** lat guong trai - phai */
    static void lat(Graphics g, int i, int x, int y) {
        int k = i * 7;
        Image a = tamAnh(b[k]);
        if (a != null) {
            g.drawRegion(a, b[k + 1], b[k + 2], b[k + 3], b[k + 4], 2, x - b[k + 3] + b[k + 5] - 200, y - b[k + 6] + 200, 0);
        }
    }

    /** quay nua vong */
    static void quay(Graphics g, int i, int x, int y) {
        int k = i * 7;
        Image a = tamAnh(b[k]);
        if (a != null) {
            g.drawRegion(a, b[k + 1], b[k + 2], b[k + 3], b[k + 4], 3, x - b[k + 3] + b[k + 5] - 200, y - b[k + 4] + b[k + 6] - 200, 0);
        }
    }

    /** ve phong q / 256 quanh diem neo (chi app net cao ; may khac ve nguyen co). q nen lay it nac vi may ve nho tung co */
    static void phong(Graphics g, int i, int x, int y, int q) {
        if (q == 256 || !VeBan.hd()) {
            ve(g, i, x, y);
            return;
        }
        int k = i * 7;
        Image a = tamAnh(b[k]);
        if (a == null || q < 8) {
            return;
        }
        try {
            g.setStrokeStyle(0x47000000 | q);
        } catch (Throwable e) {
            ve(g, i, x, y);
            return;
        }
        g.drawRegion(a, b[k + 1], b[k + 2], b[k + 3], b[k + 4], 0, x - chia256((b[k + 5] - 200) * q), y - chia256((b[k + 6] - 200) * q), 0);
        try {
            g.setStrokeStyle(0x47000000);
        } catch (Throwable e) {
        }
    }

    private static int chia256(int v) {
        return v >= 0 ? (v + 128) >> 8 : -((128 - v) >> 8);
    }

    static int rong(int i) {
        return b[i * 7 + 3];
    }

    /** mat ban: 0 ngang, 1 doc, 2 ngang nho, 3 doc nho */
    static Image anhBan(int k) {
        if (ban[k] == null) {
            ban[k] = VeBan.anh(k == 0 ? "bm_ban_ngang" : k == 1 ? "bm_ban_doc" : k == 2 ? "bm_ban_ngang_nho" : "bm_ban_doc_nho");
        }
        return ban[k];
    }

    // ------------------------------------------------------------------ la bai

    static int mau(int la) {
        return la >= 100 ? 4 : la / 25;
    }

    static int so(int la) {
        return la >= 104 ? 14 : la >= 100 ? 13 : (la % 25 + 1) / 2;
    }

    static int diem(int la) {
        int s = so(la);
        return s <= 9 ? s : s <= 12 ? 20 : 50;
    }

    /** thu tu xep tren tay: theo mau roi theo so, la Doi mau sau cung */
    static int hang(int la) {
        return mau(la) * 1000 + so(la) * 10 + (la & 1);
    }

    /** la tren tay 40 x 56, ngua, tam (x, y) */
    static void la(Graphics g, int la, int x, int y) {
        int s = so(la);
        ve(g, BmBang.NEN + mau(la), x, y);
        ve(g, BmBang.MAT + s, x, y);
        ve(g, BmBang.GOC + s, x - 13, y - 20);
        quay(g, BmBang.GOC + s, x + 13, y + 20);
    }

    private static final byte[] GX = {-20, -18, -14, -10}, GY = {-20, -22, -25, -26};

    /** la tren ban 48 x 67, ngua, kieu nghieng a = 0..3 (-12, -5, 5, 12 do) */
    static void laBan(Graphics g, int la, int x, int y, int a) {
        int s = so(la), k = BmBang.PN + mau(la) * 2;
        if (!VeBan.hd()) {
            a = a < 2 ? 1 : 2;                                       // may thuong: chi co 2 goc nho (tam bm_xep2 de trong)
        }
        if (a >= 2) {
            ve(g, k + a - 2, x, y);
        } else {
            lat(g, k + 1 - a, x, y);
        }
        ve(g, BmBang.PM + s * 4 + a, x, y);
        ve(g, BmBang.PG + s * 4 + a, x + GX[a], y + GY[a]);
        quay(g, BmBang.PG + s * 4 + a, x - GX[a], y - GY[a]);
    }

    /** la dang lat (bop ngang): i 0..2 mat lung hep dan, 3..4 mat ngua (chua thay so) rong dan ; co = co luc lat xong (0 nho, 1 tren tay, 2 tren ban): vua lat vua to dan toi do */
    static void laLat(Graphics g, int la, int x, int y, int i, int co) {
        phong(g, i < 3 ? BmBang.LATU + i : BmBang.LATN + (la < 0 ? 4 : mau(la)) * 2 + i - 3, x, y, 232 + i * (co == 2 ? 18 : co == 1 ? 6 : -16));
    }

    /** la nho 26 x 36, ngua */
    static void laNho(Graphics g, int la, int x, int y) {
        int m = mau(la);
        ve(g, BmBang.NN + m, x, y);
        if (m < 4) {
            ve(g, BmBang.NE + m, x + 4, y + 8);
        }
        ve(g, BmBang.NM + so(la), x, y);
    }

    /** la up co vua (36 x 50), xoay g0 do (thuan chieu kim dong ho) */
    static void up(Graphics g, int x, int y, int g0) {
        int v = ((g0 % 180) + 180 + 7) % 180 / 15;                       // nac 15 do gan nhat, lung bai doi xung 180
        if (v <= 6) {
            ve(g, BmBang.UM + v, x, y);
        } else {
            lat(g, BmBang.UM + 12 - v, x, y);
        }
    }

    /** anh sang mau nen mem giua ban (4 manh doi xung) */
    static void vung(Graphics g, int mau, int x, int y) {
        int k = BmBang.VUNG + mau;
        ve(g, k, x, y);
        lat(g, k, x, y);
        quay(g, k, x, y);
        bien(g, k, 1, x, y);
    }

    /** hao quang mau hat ra san quanh ban k (1/4 hinh lat 4 phia), e = be day thanh ban */
    static void hao(Graphics g, int k, int mau, int x, int y, int e) {
        int i = BmBang.HAO + k * 4 + mau;
        ve(g, i, x, y);
        lat(g, i, x, y);
        quay(g, i, x, y + e);
        bien(g, i, 1, x, y + e);
    }

    /** chum tia sang quay cham (10 tia, 4 pha tu 1 hinh) */
    static void tia(Graphics g, int pha, int x, int y) {
        pha &= 3;
        bien(g, BmBang.TIA, pha == 0 ? 0 : pha == 1 ? 7 : pha == 2 ? 5 : 2, x, y);
    }

    /** hai dai lua xoay, pha 0..11 (nac 15 do, hinh doi xung nua vong) */
    static void dao(Graphics g, int pha, int x, int y) {
        pha = (pha % 12 + 12) % 12;
        bien(g, BmBang.DAO + pha % 6, pha < 6 ? 0 : 5, x, y);
    }

    /** ve voi phep bien hinh t cua MIDP, diem neo cung bien theo */
    static void bien(Graphics g, int i, int t, int x, int y) {
        int k = i * 7;
        Image a = tamAnh(b[k]);
        if (a == null) {
            return;
        }
        int w = b[k + 3], h = b[k + 4], ax = b[k + 5] - 200, ay = b[k + 6] - 200, nx, ny;
        switch (t) {
            case 1:
                nx = ax;
                ny = h - ay;
                break;
            case 2:
                nx = w - ax;
                ny = ay;
                break;
            case 3:
                nx = w - ax;
                ny = h - ay;
                break;
            case 5:
                nx = h - ay;
                ny = ax;
                break;
            case 7:
                nx = h - ay;
                ny = w - ax;
                break;
            default:
                t = 0;
                nx = ax;
                ny = ay;
        }
        g.drawRegion(a, b[k + 1], b[k + 2], w, h, t, x - nx, y - ny, 0);
    }

    /** mat ban, goc trai tren tai (x, y) */
    static void veBan(Graphics g, int k, int x, int y) {
        Image a = anhBan(k);
        if (a != null) {
            g.drawImage(a, x, y, 0);
        }
    }

    private static int neoX(int i) {
        return b[i * 7 + 5] - 200;
    }

    /** so nho mau trang vien dam (huy hieu), giua tai (x, y), chu cach theo be rong that */
    static void soNho(Graphics g, int n, int x, int y) {
        if (n < 0) {
            n = 0;
        }
        int k = n >= 100 ? 3 : n >= 10 ? 2 : 1, w = 0, v = n;
        for (int i = 0; i < k; i++) {
            w += rong(BmBang.SOB + v % 10) - 1;
            v /= 10;
        }
        int xx = x + (w + 2) / 2;                                        // mep phai, ve tu hang don vi
        for (int i = 0; i < k; i++) {
            int h = BmBang.SOB + n % 10;
            xx -= rong(h) - 1;
            ve(g, h, xx + neoX(h) - 1, y);
            n /= 10;
        }
    }

    /** "+N" to (vang vien do), tam (x, y), phong q / 256 */
    static void cong(Graphics g, int n, int x, int y, int q) {
        int c = n >= 10 ? n / 10 % 10 : -1, d = n % 10;
        int w = rong(BmBang.SOL + 10) + rong(BmBang.SOL + d) - 7 + (c >= 0 ? rong(BmBang.SOL + c) - 4 : 0);
        if (!VeBan.hd()) {
            q = 256;
        }
        int xx = x * 256 - w * q / 2;
        xx = chu(g, BmBang.SOL + 10, xx, y, q) - 3 * q;
        if (c >= 0) {
            xx = chu(g, BmBang.SOL + c, xx, y, q);
        }
        chu(g, BmBang.SOL + d, xx, y, q);
    }

    private static int chu(Graphics g, int h, int xx, int y, int q) {
        phong(g, h, (xx + neoX(h) * q) / 256, y, q);
        return xx + (rong(h) - 4) * q;
    }

    static void soTo(Graphics g, int n, int x, int y) {
        ve(g, BmBang.SOL + (n < 0 ? 0 : n % 10), x, y);
    }
}
