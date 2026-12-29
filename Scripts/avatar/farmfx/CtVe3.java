import java.io.DataInputStream;
import java.io.InputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Chien Truong Sinh Ton - doi trang thai tran thanh lenh cho may ve 3D trong app (runtime/ct3d.c), goi qua Graphics.drawRGB(int[], 0x43543344, ...).
 * May Java (jar) khong co may nay: xem CtVe2.
 */
final class CtVe3 {
    private static final int MA = 0x43543344, MAANH = 0x435433, E0 = 24, ME = 40, MH = 170, MP = 24, SUNG_DAT = 11, NHIN_SUNG = 78;
    private static int co = -1;
    private final int[] a = new int[E0 + ME * 16 + MH * 13 + MP * 3];
    private boolean coGoi;
    private Image nhap, nhapC, nhapH;
    /** ban 75: canh ve bang GPU (CtTai da nap goi) */
    boolean gpu;
    private static boolean tam8;
    private int hinhKe;
    /** so lieu may ve tra ve: be ngang dang ve, ms trung binh ; nhip: 1 = 60 khung / giay, 2 = 30 khung deu (may khong giu noi 60) */
    int nhip = 1;
    int rong;
    float ms;

    static boolean co() {
        if (co < 0) {
            String s = null;
            try {
                s = System.getProperty("j2n.3d");
            } catch (Throwable e) {
            }
            co = "1".equals(s) ? 1 : 0;
        }
        return co == 1;
    }

    /** ban 75: app man DOC xoay ngang luc vao Chien Truong Sinh Ton, tra ve man doc luc ra. true = app dang xoay (co man doi sau vai tram ms) */
    static boolean xoay(Graphics g, boolean ngang) {
        try {
            int[] q = new int[8];
            q[0] = 10;
            q[1] = ngang ? 1 : 0;
            (g != null ? g : Image.createImage(1, 1).getGraphics()).drawRGB(q, MA, 0, 0, 0, 1, 1, false);
            return q[3] == 1;
        } catch (Throwable e) {
            return false;
        }
    }

    /** nap 1 goi tai nguyen vao may ve ; goi tu luong ve */
    static boolean nap(Graphics g, String ten) {
        try {
            InputStream in = CtHinh.tep(ten);
            DataInputStream d = new DataInputStream(in);
            int n = d.available();
            byte[] b;
            if (n > 0) {
                b = new byte[n];
                d.readFully(b);
            } else {
                return false;
            }
            d.close();
            int[] q = new int[2 + (n + 3) / 4 + 2];
            q[0] = 1;
            q[1] = n;
            int m = n / 4;
            for (int i = 0, p = 0; i < m; i++, p += 4) {
                q[2 + i] = b[p] & 255 | (b[p + 1] & 255) << 8 | (b[p + 2] & 255) << 16 | b[p + 3] << 24;
            }
            for (int i = m * 4; i < n; i++) {
                q[2 + m] |= (b[i] & 255) << (i & 3) * 8;
            }
            b = null;
            g.drawRGB(q, MA, 0, 0, 0, 1, 1, false);
            return q[3] != 0;
        } catch (Throwable e) {
            System.out.println("[Ct] nap " + ten + ": " + e);
            return false;
        }
    }

    boolean napHet(Graphics g) {
        tam8 = gpu;
        if (gpu) {
            coGoi = true;
        }
        if (!coGoi) {
            bo(g);                                                  // man truoc vua dong chua kip tra bo nho: bo het roi nap lai tu dau
            napSo();
            coGoi = nap(g, "/ct/canh.bin") && nap(g, "/ct/nv.bin");
        }
        return coGoi;
    }

    void bo(Graphics g) {
        a[0] = 4;
        g.drawRGB(a, MA, 0, 0, 0, 1, 1, false);
        coGoi = coTam = false;
        nhap = nhapC = nhapH = nhapM = nhapCM = null;
    }

    private static int f(float v) {
        return Float.floatToIntBits(v);
    }

    // ------------------------------------------------------------------ hinh nhan vat

    private static Image tao(int w, int h) {
        String s = System.getProperty("j2n.hdk");
        int k = s == null ? 3 : Integer.parseInt(s);
        return Image.createImage(s == null || k > 4 ? Math.min(k, 4) << 20 | w : w, h);       // do hoa thuong: xin rieng anh nhap net x3 ; may ve x5, x6: hinh nguoi x4 la du (hinh may chu cung x4)
    }

    /** so o cua tam hinh nguoi: 0 dau du mat mui, 1 dau tron, 2 toc, 3 mu, 4-6 ao, 7-9 quan, 10 ca nguoi nam (ct3d.c: O_DAU .. O_NAM) */
    private static final int SO_O = 11;
    /** moi o rong bao nhieu diem (chan o giua), chung cao O_CAO, chan o hang O_CHAN: dau co mu, trai tim cam tay va ca nguoi nam can rong ; ao quan Tet co ta ao, canh lua. Doi thi doi ca C3_ORONG trong a5.c */
    private static final int[] O_RONG = {128, 64, 80, 128, 80, 80, 80, 80, 80, 80, 128};
    private static final int O_TONG = 1008, O_CAO = 84, O_CHAN = 76;

    /** lop do j co ve vao o k khong */
    private static boolean oCo(int k, int j) {
        switch (k) {
            case 0:
                return j == 30 || j == 40 || j >= 50 && j <= 54 || j == 60 || j == 65;
            case 1:
                return j == 30;
            case 2:
                return j == 50;
            case 3:
                return j == 60 || j == 65;
            case 4:
            case 5:
            case 6:
                return j == 20;
            case 10:
                return j == 10 || j == 20 || oCo(0, j);
            default:
                return j == 10;
        }
    }

    private static final int[] KHUNG = {0, 0, 0, 0, 0, 7, 8, 0, 1, 2, 5};
    /** nguoi moi vao: cho hinh do toi da bao lau (ms), qua han thi mac tam do mac dinh - ve ngay thi chi thay cai dau troc lo lung ; du mo khi con cach dat bao nhieu m */
    static final int CHO_HINH = 3000, MO_DU = 66;

    /** hinh cua mon nay (tu the khung) da tai ve chua (chua thi hoi may chu luon) */
    private static boolean du(ld p, int khung) {
        try {
            if (p.g < 0) {
                return false;                                       // moi la cho giu san (fx.a): may chu chua gui mo ta mon nay, chua biet hinh nao
            }
            if (!(p instanceof fa)) {
                return true;
            }
            fa q = (fa) p;
            if (q.c == null || q.c.length == 0) {
                return true;
            }
            if (p.g < 2000) {                                       // do co san: cat tu tam hinh lon chung cua game
                return fx.c(fx.a[q.c[khung < q.c.length ? khung : 0]].b).d != -1;
            }
            return p.j == 5 ? AnhRong.canhMo(q, new int[1]) != null : AnhRong.co(AnhRong.lay(q, khung < q.c.length ? khung : 0, null));
        } catch (Throwable e) {
            return true;
        }
    }

    /** mon nay da co du moi tu the can dung chua (hoi may chu luon nhung hinh con thieu) */
    private static boolean duMon(ld p) {
        if (p == null || p.g < 0) {
            return false;
        }
        if (tam8) {                                                 // may GPU chi can hinh dung
            return du(p, 0);
        }
        boolean du = true;
        for (int k = 0; k < KHUNG.length; k++) {
            if (oCo(k, p.j) || k == 0 && p.j == 5) {
                du &= du(p, KHUNG[k]);
            }
        }
        return du;
    }

    /** moi mon nguoi nay mac da tai du hinh chua */
    private static boolean duHet(Vector mac) {
        boolean du = true;
        for (int i = 0; i < mac.size(); i++) {
            du &= duMon(fx.a(((hx) mac.elementAt(i)).a));
        }
        return du;
    }

    /** cho cuoi trong 24 cho hinh nguoi cua may ve (nguoi choi toi da 20): nguoi mac do mac dinh, dung 1 lan. Ai do chua tai xong, chua dung xong thi mac tam nguoi nay (g3ct.c: NV_TAM) - dich khong bao gio tang hinh */
    private static final int TAM = 23;
    private volatile boolean coTam;

    /** lop do bat buoc -> mon mac dinh co san trong game: quan, ao, dau, mat, toc */
    static final int[][] MAC_DINH = {{10, 89}, {20, 88}, {30, 0}, {40, 4}, {50, 14}};

    /** mang cham, do chua toi: bo nhung mon chua co hinh, lop nao trong thi mac tam do mac dinh - khong thanh cai dau troc lo lung */
    private static Vector tam(Vector mac, boolean dungYen) {
        Vector r = new Vector();
        boolean[] co = new boolean[MAC_DINH.length];
        for (int i = 0; i < mac.size(); i++) {
            ld p = fx.a(((hx) mac.elementAt(i)).a);
            if (dungYen ? p == null || !du(p, 0) : !duMon(p)) {
                continue;
            }
            r.addElement(mac.elementAt(i));
            for (int k = 0; k < co.length; k++) {
                co[k] |= p.j == MAC_DINH[k][0];
            }
        }
        for (int k = 0; k < co.length; k++) {
            if (!co[k]) {
                r.addElement(new hx((short) MAC_DINH[k][1]));
            }
        }
        return r;
    }

    /** canh: ve khung mo rong nhat (may ve tu vay 2 ben), chua tai du thi ve khung dang co */
    private static void veCanh(ld p, Graphics n, int x, int y) {
        try {
            if (p instanceof fa && p.g >= 2000) {
                fa q = (fa) p;
                int[] t = new int[1];
                f h = AnhRong.canhMo(q, t);
                if (h != null) {
                    n.drawRegion(h.a, 0, 0, h.b, h.c, 0, x + q.d[t[0]] * gy.Y, y + q.e[t[0]] * gy.Y, 0);
                    return;
                }
            }
        } catch (Throwable e) {
        }
        HdUi.vePhanAn(p, n, 0, x, y, 0);
    }

    /** may GPU (g3nv.c): 1 tam 8 o, deu tu the dung: dau, mat, toc, mu, mat na + kinh + khuyen, ao, quan, do cam tay ; be ngang moi o (diem), chan o giua */
    private static final int[] O8 = {64, 64, 128, 128, 80, 96, 96, 128};
    private static final int O8_TONG = 784, HQ_W = 190, HQ_H = 170, HQ_Y = 140;

    private static boolean o8(int k, int j) {
        switch (k) {
            case 0:
                return j == 30;
            case 1:
                return j == 40;
            case 2:
                return j == 50 || j == 51;
            case 3:
                return j == 60;
            case 4:
                return j >= 52 && j <= 54;
            case 5:
                return j == 20;
            case 6:
                return j == 10;
            default:
                return j == 65;
        }
    }

    /** may ve da dung xong nguoi 3D cua o hinh nay (ca canh) chua */
    boolean daDung(Graphics g, int cho) {
        if (!gpu) {
            return true;
        }
        int[] h = {9, cho, 0, 0};
        g.drawRGB(h, MA, 0, 0, 0, 1, 1, false);
        return h[0] == 1;
    }

    private static final int[] XOA = {11, 0, 0, 0, 0, 0, 0, 0};

    /** ban 78: xoa ca anh nhap thanh TRONG SUOT - ve 1 lan la co ca mau lan do trong, khong phai ve hai lan tren nen trang va nen den nua */
    private static Graphics trong(Image im, int w, int h) {
        Graphics n = im.getGraphics();
        n.setClip(0, 0, w, h);
        n.drawRGB(XOA, MA, 0, 0, 0, w, h, false);
        return n;
    }

    /** anh nhap net x k (k = 0: hinh cua minh, net nhat may chiu duoc ; nguoi khac x3 la du) */
    private static Image taoK(int w, int h, boolean minh) {
        String s = System.getProperty("j2n.hdk");
        int k = s == null ? 3 : Integer.parseInt(s);
        k = Math.max(2, Math.min(k, minh ? 4 : 3));
        return Image.createImage(k << 20 | w, h);
    }

    private Image nhapM, nhapCM;

    private void hinh8(Graphics g, int cho, Vector mac, boolean lanDau, boolean minh) {
        CtNv.xep(mac);
        Image im = minh ? nhapM : nhap;
        if (im == null) {
            im = taoK(O8_TONG, O_CAO, minh);
            if (minh) {
                nhapM = im;
            } else {
                nhap = im;
            }
        }
        boolean canh = false;
        Graphics n = trong(im, O8_TONG, O_CAO);
        for (int k = 0, ox = 0; k < O8.length; ox += O8[k++]) {
            n.setClip(ox, 0, O8[k], O_CAO);
            for (int i = 0; i < mac.size(); i++) {
                ld p = fx.a(((hx) mac.elementAt(i)).a);
                if (p == null) {
                    continue;
                }
                canh |= p.j == 5;
                if (o8(k, p.j) || k == 7 && p.j == 70 && !DxKieu.la(p.g)) {       // lop 70: do cam tay (keo, duoc, cung, hoa...), tru sieu xe
                    HdUi.vePhanAn(p, n, 0, ox + O8[k] / 2, O_CHAN, 0);
                }
            }
        }
        g.drawRegion(im, cho, 8, 2, 1, MAANH, lanDau ? 1 : 0, canh ? 1 : 0, 0);
        if (canh) {
            im = minh ? nhapCM : nhapC;
            if (im == null) {
                im = taoK(300, 220, minh);
                if (minh) {
                    nhapCM = im;
                } else {
                    nhapC = im;
                }
            }
            n = trong(im, 300, 220);
            for (int i = 0; i < mac.size(); i++) {
                ld p = fx.a(((hx) mac.elementAt(i)).a);
                if (p != null && p.j == 5) {
                    veCanh(p, n, 150, 150);
                }
            }
            g.drawRegion(im, cho, 9, 2, 1, MAANH, 150, 150, 0);
        }
        if (cho < 2) {
            doCanh(canh ? im : null, cho);
        }
    }

    /** canh cua hai nguoi o sanh (o hinh 0, 1): nua be ngang, dinh cao so voi chan (m) ; 0 = khong deo. CtXem lui may cho thay du bo canh */
    final float[] canhR = new float[2], canhC = new float[2];
    private final int[] hangDo = new int[301];

    /** do khung bao tam canh vua ve (300 x 220, chan o 150 150): 3 diem mot hang, o luong dung hinh. Co canh luc o sanh: xem g3_goc_canh (nua be ngang toi da 70 diem) */
    private void doCanh(Image im, int cho) {
        int l = 150, r = 150, t = 150;
        for (int y = 0; im != null && y < 220; y += 3) {
            im.getRGB(hangDo, 0, 301, 0, y, 300, 1);
            for (int x = 0; x < 300; x += 2) {
                if (hangDo[x] >>> 24 > 60) {
                    l = Math.min(l, x);
                    r = Math.max(r, x);
                    t = Math.min(t, y);
                }
            }
        }
        float R = Math.max(150 - l, r - 150), k = R > 70 ? 70 / R : 1;
        canhR[cho] = R * k * .0405f;
        canhC[cho] = R > 0 ? (14.5f + (150 - t - 14.5f) * k) * .0405f : 0;
    }

    private int hqKe;
    private long hqT;
    private static final int HQ_NG = 6;
    private static final float[] GAN = new float[HQ_NG];

    /** mon hao quang nguoi nay dang deo (null = khong) */
    private static ld hqCua(CtNv v) {
        for (int i = 0; i < v.mac.size(); i++) {
            ld q = fx.a(((hx) v.mac.elementAt(i)).a);
            if (q != null && q.g >= 0 && q.j == 3) {
                return q;
            }
        }
        return null;
    }

    /** hao quang chuyen dong nhu ngoai game (luong rieng): minh + 2 nguoi gan nhat ~8 lan / giay, nguoi khac trong tam nhin 2 lan / giay. 1 = vua lam 1 hinh */
    private boolean haoQuang(Graphics g, CtNv[] ng, long nay) {
        if (nay - hqT < 20 && nay >= hqT) {
            return false;
        }
        float[] gan = GAN;                                          // khoang cach cua HQ_NG nguoi gan nhat co hao quang, gan truoc xa sau: xa hon nua thi khong lam (may ve cung khong ve)
        for (int i = 0; i < gan.length; i++) {
            gan[i] = 1e9f;
        }
        for (int i = 0; i < ng.length; i++) {
            CtNv v = ng[i];
            if (v.loai != 100 && v.hq && v.song()) {
                float x = v.xa;
                for (int k = 0; k < gan.length; k++) {
                    if (x < gan[k]) {
                        float q = gan[k];
                        gan[k] = x;
                        x = q;
                    }
                }
            }
        }
        float g2 = gan[1], gx = gan[gan.length - 1];
        for (int l = 0; l < ng.length; l++) {
            CtNv v = ng[(hqKe + l) % ng.length];
            if (v.mac == null || v.hinhLan == 0 || nay - v.hqT < (v.loai == 100 || v.xa <= g2 ? 120 : 500) && nay >= v.hqT || v.loai != 100 && (v.xa > 40 || !v.song() || v.hq && v.xa > gx)) {
                continue;
            }
            ld p = hqCua(v);
            if (p == null && !v.hq) {
                v.hqT = nay + 1500;                                 // khong deo hao quang: lau lau moi xem lai
                continue;
            }
            hqKe = (hqKe + l + 1) % ng.length;
            hqT = v.hqT = nay;
            v.hq = p != null;
            if (nhapH == null) {
                nhapH = Image.createImage(2 << 20 | HQ_W, HQ_H);
            }
            Graphics n = trong(nhapH, HQ_W, HQ_H);
            if (p != null) {
                AnhRong.itBuoc = v.loai == 100 ? 1 : 3;
                HdUi.vePhanAn(p, n, 0, HQ_W / 2, HQ_Y, 0);
                if (HaoQuang.la(p)) {
                    HaoQuang.sao(p, n, 0, HQ_W / 2, HQ_Y, 0);
                }
            }
            g.drawRegion(nhapH, v.id, 10, 2, 1, MAANH, HQ_W / 2, HQ_Y, 0);
            return true;
        }
        return false;
    }

    /** binh phuong khoang cach tu minh toi nguoi nay ; chinh minh -1 */
    private static float cach2(CtNv m, CtNv v) {
        float a = m == null || v == m ? 0 : v.x - m.x, b = m == null || v == m ? 0 : v.z - m.z;
        return v == m ? -1 : a * a + b * b;
    }

    /**
     * App ve bang GPU: goi tu luong rieng (CtTho), moi lan 1 viec: nguoi gan nhat chua co hinh (du mon moi hien, cho toi da CHO_HINH) -> dung lai nguoi con thieu mon
     * khi mon do da tai xong -> hao quang. Tra ve true neu vua lam 1 viec.
     */
    boolean lamRieng(Graphics g, CtNv[] ng, long nay) {
        boolean hq = false;
        try {
            hq = haoQuang(g, ng, nay);
        } catch (Throwable e) {
            hqT = nay + 3000;
        }
        CtNv m = null, c = null;
        for (int i = 0; i < ng.length; i++) {
            if (ng[i].loai == 100) {
                m = ng[i];
            }
        }
        if (!coTam && (m == null || m.hinhLan != 0 || Math.abs(nay - m.vaoT) > 3500)) {      // sau hinh cua minh, truoc moi nguoi khac
            Vector v = tam(new Vector(), false);
            if (duHet(v)) {
                hinh8(g, TAM, v, true, false);
                coTam = true;
                nhapNghi = nay;
                return true;
            }
        }
        float gan = 1e12f, sau = 1e12f;                             // chi xin hinh cho 5 nguoi gan nhat chua co hinh (minh truoc het): mang dung cho nguoi dang o truoc mat
        for (int k = 0; k < 5; k++) {
            float truoc = k == 0 ? -2 : sau;
            sau = 1e12f;
            for (int i = 0; i < ng.length; i++) {
                float q = ng[i].mac == null || ng[i].hinhLan != 0 ? 1e12f : cach2(m, ng[i]);
                if (q > truoc && q < sau) {
                    sau = q;
                }
            }
            if (sau >= 1e12f) {
                break;
            }
        }
        for (int i = 0; i < ng.length; i++) {
            CtNv v = ng[i];
            if (v.mac == null || v.hinhLan != 0) {
                continue;
            }
            boolean du = cach2(m, v) <= sau && duHet(v.mac);
            if (du || v.loai == 100 && (nay - v.vaoT > 3500 || nay < v.vaoT) || v.loai != 100 && (nay < v.vaoT || nay - v.vaoT > CHO_HINH)) {
                float q = cach2(m, v);
                if (q < gan) {
                    gan = q;
                    c = v;
                    v.hinhDu = du ? 1 : 0;
                }
            }
        }
        for (int i = 0; i < ng.length && c == null && !hq; i++) {
            CtNv v = ng[(hinhKe + i) % ng.length];
            if (v.mac == null || v.hinhLan == 0 || v.hinhDu > 1 || Math.abs(nay - v.hinhT) < (v.hinhDu == 1 ? 2500 : v.hinhLan < 40 ? 700 : 4000)) {
                continue;
            }
            hinhKe = (hinhKe + i + 1) % ng.length;
            if (v.hinhDu == 1 || duHet(v.mac)) {
                v.hinhDu++;                                         // du mon roi van dung lai 1 lan sau 2,5 giay: ban net cao toi sau ban thuong
                c = v;
            } else {
                v.hinhT = nay;
                if (++v.hinhLan % 6 == 0 && v.hinhLan < 40) {
                    c = v;                                          // tai lau: thinh thoang dung voi nhung mon da co
                }
            }
        }
        if (c == null) {
            if (nhap != null && nay - nhapNghi > 15000) {           // lau roi khong ai can dung hinh: tra cac tam nhap (vai MB) lai cho may
                nhap = nhapC = nhapM = nhapCM = null;
            }
            return hq;
        }
        int moc = c.hinhMoc;
        try {
            Vector v = c.hinhDu > 0 || c.loai == 100 ? c.mac : tam(c.mac, false);
            hinh8(g, c.id, v, c.hinhLan == 0, c.loai == 100);
        } catch (Throwable e) {
            System.out.println("[Ct] hinh nguoi: " + e);
        }
        c.xongHinh(moc, nay);
        nhapNghi = nay;
        return true;
    }

    /** dung hinh 1 nguoi choi (tat ca lop do dang mac) cho may ve */
    private void hinh(Graphics g, int cho, Vector mac) {
        CtNv.xep(mac);
        if (nhap == null) {
            nhap = tao(O_TONG, 2 * O_CAO);
        }
        Graphics n = nhap.getGraphics();
        boolean canh = false;
        for (int nua = 0; nua < 2; nua++) {
            n.setClip(0, nua * O_CAO, O_TONG, O_CAO);
            n.setColor(nua == 0 ? 0xFFFFFF : 0);
            n.fillRect(0, nua * O_CAO, O_TONG, O_CAO);
            for (int k = 0, ox = 0; k < SO_O; ox += O_RONG[k++]) {
                n.setClip(ox, nua * O_CAO, O_RONG[k], O_CAO);
                for (int i = 0; i < mac.size(); i++) {
                    ld p = fx.a(((hx) mac.elementAt(i)).a);
                    if (p == null) {
                        continue;
                    }
                    if (p.j == 5) {
                        canh = true;
                    }
                    if (oCo(k, p.j)) {
                        HdUi.vePhanAn(p, n, KHUNG[k], ox + O_RONG[k] / 2, nua * O_CAO + O_CHAN, 0);
                    }
                }
            }
        }
        g.drawRegion(nhap, cho, 2, 1, 1, MAANH, 0, 0, 0);
        if (canh) {
            if (nhapC == null) {
                nhapC = tao(300, 440);
            }
            n = nhapC.getGraphics();
            for (int nua = 0; nua < 2; nua++) {
                n.setClip(0, nua * 220, 300, 220);
                n.setColor(nua == 0 ? 0xFFFFFF : 0);
                n.fillRect(0, nua * 220, 300, 220);
                for (int i = 0; i < mac.size(); i++) {
                    ld p = fx.a(((hx) mac.elementAt(i)).a);
                    if (p != null && p.j == 5) {
                        veCanh(p, n, 150, nua * 220 + 150);
                    }
                }
            }
            g.drawRegion(nhapC, cho, 3, 1, 1, MAANH, 150, 150, 0);
        }
    }

    /** ban may Java: do de ve nguoi nay luc nay ; null = vua vao, hinh do chua toi thi khoan ve (toi da CHO_HINH, qua han thi mac tam) */
    static Vector doVe(CtNv v, long nay) {
        if (v.mac == null || v.hinhDu != 0) {
            return v.mac;
        }
        if (v.macTam == null || Math.abs(nay - v.macTamT) > 700) {
            v.macTamT = nay;
            boolean du = true;
            for (int i = 0; i < v.mac.size(); i++) {
                ld p = fx.a(((hx) v.mac.elementAt(i)).a);
                du &= p != null && du(p, 0);
            }
            if (du) {
                v.hinhDu = 1;
                v.macTam = null;
                return v.mac;
            }
            if (nay >= v.vaoT && nay - v.vaoT < CHO_HINH) {
                return null;
            }
            v.macTam = tam(v.mac, true);
        }
        return v.macTam;
    }

    /** moi khung toi da 1 nguoi: nguoi chua co hinh truoc (du mon moi hien, cho toi da CHO_HINH), roi dung lai nguoi con thieu mon khi mon do da tai xong */
    void lamHinh(Graphics g, CtNv[] ng, long nay) {
        int c = -1;
        for (int i = 0; i < ng.length; i++) {
            int k = (choKe + i) % ng.length;
            CtNv v = ng[k];
            if (v.mac == null || v.hinhLan != 0) {
                continue;
            }
            choKe = k + 1;                                          // moi khung chi hoi 1 nguoi dang cho
            boolean du = duHet(v.mac);
            if (du || v.loai == 100 && (!gpu || nay - v.vaoT > 3500 || nay < v.vaoT) || v.loai != 100 && (nay < v.vaoT || nay - v.vaoT > CHO_HINH)) {
                v.hinhDu = du ? 1 : 0;
                c = k;
            }
            break;
        }
        for (int i = 0; i < ng.length && c < 0; i++) {
            int k = (hinhKe + i) % ng.length;
            CtNv v = ng[k];
            if (v.mac == null || v.hinhLan == 0 || v.hinhDu > 1 || Math.abs(nay - v.hinhT) < (v.hinhDu == 1 ? 2500 : v.hinhLan < 40 ? 700 : 4000)) {
                continue;
            }
            if (v.hinhDu == 1 || duHet(v.mac)) {
                v.hinhDu++;                                         // du mon roi van dung lai 1 lan sau 2,5 giay: ban net cao toi sau ban thuong
                c = k;
            } else {
                v.hinhT = nay;
                if (++v.hinhLan % 6 == 0 && v.hinhLan < 40) {
                    c = k;                                          // tai lau: thinh thoang dung voi nhung mon da co
                }
            }
        }
        if (c < 0) {
            if (nhap != null && nay - nhapNghi > 15000) {           // lau roi khong ai can dung hinh: tra hai tam nhap (vai MB) lai cho may
                nhap = nhapC = null;
            }
            return;
        }
        hinhKe = c + 1;
        CtNv v = ng[c];
        try {
            Vector m = v.hinhDu > 0 || v.loai == 100 ? v.mac : tam(v.mac, false);
            hinh(g, v.id, m);
        } catch (Throwable e) {
            System.out.println("[Ct] hinh nguoi: " + e);
        }
        v.hinhLan = Math.max(1, v.hinhLan);
        v.hinhT = nay;
        nhapNghi = nay;
    }

    long nhapNghi;
    private int choKe;

    // ------------------------------------------------------------------ khung hinh

    private int ne, nh, np;
    /** tam ngam nam o may phan nghin chieu cao vung ve */
    private int tamY = 500;

    private void dau(float cx, float cy, float cz, float yaw, float pitch, float fov, float t, float dt, float px, float py, float pz) {
        ne = nh = np = 0;
        a[0] = 2;
        a[3] = 0;
        a[4] = f(cx);
        a[5] = f(cy);
        a[6] = f(cz);
        a[7] = f(yaw);
        a[8] = f(pitch);
        a[9] = f(fov);
        a[10] = f(t);
        a[11] = f(dt);
        a[12] = f(px);
        a[13] = f(py);
        a[14] = f(pz);
        a[15] = a[16] = a[17] = a[18] = a[19] = 0;
    }

    private void nguoi(int cho, int loai, int tex, int sung, int tt, boolean moi, float x, float y, float z, float yaw, float doc, float tg, float ban, float gt, float ngam) {
        if (ne >= ME) {
            return;
        }
        int p = E0 + ne++ * 16;
        a[p] = cho;
        a[p + 1] = loai;
        a[p + 2] = tex;
        a[p + 3] = sung;
        a[p + 4] = tt;
        a[p + 5] = moi ? 1 : 0;
        a[p + 6] = f(x);
        a[p + 7] = f(y);
        a[p + 8] = f(z);
        a[p + 9] = f(yaw);
        a[p + 10] = f(doc);
        a[p + 11] = f(tg);
        a[p + 12] = 0;
        a[p + 13] = f(ban);
        a[p + 14] = f(gt);
        a[p + 15] = f(ngam);
    }

    private void hieu(int loai, int kieu, int cho, float x, float y, float z, float x2, float y2, float z2, float r, float t, int s) {
        if (nh >= MH) {
            return;
        }
        int p = E0 + ne * 16 + nh++ * 13;
        a[p] = loai;
        a[p + 1] = kieu;
        a[p + 2] = cho;
        a[p + 3] = 0xFFFFFF;
        a[p + 4] = f(x);
        a[p + 5] = f(y);
        a[p + 6] = f(z);
        a[p + 7] = f(x2);
        a[p + 8] = f(y2);
        a[p + 9] = f(z2);
        a[p + 10] = f(r);
        a[p + 11] = f(t);
        a[p + 12] = s;
    }

    private void xong(Graphics g, int x, int y, int w, int h) {
        a[1] = ne;
        a[2] = nh;
        a[20] = np;
        a[21] = tamY;
        g.drawRGB(a, MA, 0, x, y, w, h, false);
        rong = a[21];
        ms = Float.intBitsToFloat(a[22]);
        nhip = gpu && a[23] == 2 ? 2 : 1;
    }

    private final CtNv[] ds = new CtNv[ME];

    /** ve 1 khung cua tran vao vung x y w h (diem) ; xong thi ghi cho tren man cua ten, so sat thuong vao CtNv.sx / CtTran.sPx */
    boolean ve(Graphics g, CtTran t, int x, int y, int w, int h, long nay, float dt) {
        int n = 0;
        synchronized (t) {
            tamY = t.tamY();
            CtNv nx = t.nhinAi();
            dau(t.cx, t.cy, t.cz, t.cyaw, t.cpitch, t.cfov, (nay & 0xFFFFFF) * .001f, dt, nx.x, nx.y, nx.z);
            a[15] = f(t.bx);
            a[16] = f(t.bz);
            a[17] = f(Math.max(t.br, .5f));
            long d = nay - t.dauT;
            a[18] = f(d >= 0 && d < 420 ? .55f * (420 - d) / 420f : nx != t.t ? 0 : t.t.tt == CtTran.T_CHET ? .25f : t.conSong() && t.t.hp * 4 < t.mauMax ? .16f + .06f * (float) Math.sin(nay * .008) : 0);
            float bx = nx.x - t.bx, bz = nx.z - t.bz;
            a[19] = f((float) Math.sqrt(bx * bx + bz * bz) > t.br && nx.tt != CtTran.T_CHET ? .5f : 0);
            for (int i = 0; i < t.ng.length + t.bo.length; i++) {
                CtNv v = i < t.ng.length ? t.ng[i] : t.bo[i - t.ng.length];
                v.sx = -9999;
                boolean minh = v == t.t;
                boolean tam = !v.boss && v.hinhLan == 0;                // do chua toi: mac tam do mac dinh ; minh thi doi them chut (hinh cua minh dung truoc het, ~0,3 giay)
                if (v.vang || !minh && !v.co || v.biLoai && nay - v.ttT > 4000 || tam && (!gpu || !coTam || minh && Math.abs(nay - v.vaoT) < 4000)) {
                    continue;
                }
                boolean gan = minh && t.trongMinh();                   // dau may nam trong nguoi minh (dang ngam): may ve GPU ve khau sung truoc mat, khong ve nguoi. Bi ep sat tuong thi may nhin tren dau minh: van ve
                if (v.tt == CtTran.T_CHET && nay - v.ttT > (v.boss ? 5000 : 4500) || gan && (!gpu || !t.ngam || v.sung == CtTran.DAM || v.tt != CtTran.T_THUONG)) {
                    continue;
                }
                float tg = (nay - v.ttT) * .001f, gt = nay - v.trungT < 130 && nay >= v.trungT ? 1 - (nay - v.trungT) / 130f : 0;
                if (v.boss) {
                    nguoi(v.id, v.loai, 84 + v.loai - 2, -1, v.tt, v.moi, v.x, v.y, v.z, v.yaw, 0, tg, 0, gt, 0);
                } else {
                    boolean du = v.tt == CtTran.T_DU, guc = v.tt == CtTran.T_GUC, tay = v.sung == CtTran.DAM, ng = !guc && (nay - v.banT < (tay ? 420 : 1300) && nay >= v.banT || minh && (t.ngam || t.ban));
                    float cao = du ? v.y - t.map.cao(v.x, v.z) : 0;
                    int tt = du ? cao > MO_DU ? 4 : 3 : guc ? 6 : v.tt == CtTran.T_THUONG && t.het && !v.biLoai && t.kq != null ? 5 : v.tt;       // 6 = nam guc, bo (a5.c: D_GUC)
                    float ban = (nay - v.banT) / (v.sung == 1 ? 180f : 130f), huong = v.yaw;
                    CtNv k = guc || du ? null : t.dangCuuAi(v, nay);
                    if (k != null) {                                // 7 = quy cuu (a5.c: D_CUU), mat huong ve nguoi dang nam
                        tt = 7;
                        ng = false;
                        tg = (nay - v.cuuBd) * .001f;
                        huong = (float) CtNv.at2(k.x - v.x, k.z - v.z);
                    }
                    nguoi(v.id, v.loai, v.id, du || guc || tay || v.tt == CtTran.T_CHET ? -1 : v.sung, gan ? 20 : tt, v.moi, v.x, v.y, v.z, huong, v.doc, du ? tt == 3 ? Math.max(0, (MO_DU - cao) / 6.2f) : tg : tg, ban >= 0 && ban < 1 ? 1 - ban : 0, gt, !ng || du ? 0 : minh && !t.ngam && !tay ? .5f : 1);
                }
                if (!v.boss && ne > 0) {                            // chan cao hon mat dung bao nhieu: may ve chon dang nhay
                    if (tam) {
                        a[E0 + (ne - 1) * 16 + 5] |= 2;
                    }
                    a[E0 + (ne - 1) * 16 + 12] = f(v.tt != CtTran.T_THUONG ? 0 : minh ? t.tren : gpu ? Math.max(0, v.y - t.map.mat(v.x, v.z, v.y)) : 0);
                }
                v.moi = false;
                ds[n++] = v;
            }
            sungDat(t);
            for (int i = 0; i < t.hu.length; i++) {
                CtHu e = t.hu[i];
                if (!e.on || nay < e.bd) {
                    continue;
                }
                float s = (nay - e.bd) * .001f;
                if (nay - e.bd >= e.dai) {
                    e.on = false;
                    continue;
                }
                float ex = e.x - t.cx, ez = e.z - t.cz;
                if (ex * ex + ez * ez > 230 * 230) {
                    continue;
                }
                if (e.loai == 6) {                                  // dan boss: vi tri + van toc tren duong bay
                    float k = s * 1000 / e.dai, T = e.dai * .001f, vx = (e.x2 - e.x) / T, vz = (e.z2 - e.z) / T, vy = (e.y2 - e.y) / T + e.h * 4 * (1 - 2 * k) / T;
                    hieu(6, e.kieu, -1, e.x + (e.x2 - e.x) * k, e.y + (e.y2 - e.y) * k + e.h * 4 * k * (1 - k), e.z + (e.z2 - e.z) * k, vx, vy, vz, e.r, s, e.seed);
                } else if (e.loai == 7) {                           // boss phun: may ve lay dau boss lam goc, huong ve cho nhin
                    CtNv b = t.nv(e.cho);
                    if (b == null || !b.song()) {
                        e.on = false;
                        continue;
                    }
                    float yx = (float) Math.sin(b.yaw), yz = (float) Math.cos(b.yaw), do_ = b.loai == 7 ? Math.max(1.5f, b.y - t.map.dat(b.x, b.z)) : .3f, l = (float) Math.sqrt(144 + do_ * do_);
                    hieu(7, e.kieu, e.cho, b.x, b.y + 1.4f, b.z, yx * 12 / l, -do_ / l, yz * 12 / l, e.r, s, e.seed);
                } else {
                    hieu(e.loai, e.kieu, e.cho, e.x, e.y, e.z, e.x2, e.y2, e.z2, e.r, e.loai == 4 ? s * 1000 / e.dai : s, e.seed);
                }
            }
            int p = E0 + ne * 16 + nh * 13;
            for (int i = 0; i < CtTran.NS; i++) {
                a[p++] = f(t.sX[i]);
                a[p++] = f(t.sY[i] + Math.min(1f, (nay - t.sT[i]) * .0011f));
                a[p++] = f(t.sZ[i]);
            }
            np = CtTran.NS;
        }
        xong(g, x, y, w, h);
        for (int i = 0; i < n; i++) {
            int p = E0 + i * 16;
            CtNv v = ds[i];
            v.sx = a[p + 6] == -9999 ? -9999 : a[p + 6] + x;
            v.sy = a[p + 7] + y;
            v.xa = Float.intBitsToFloat(a[p + 8]);
        }
        int p = E0 + ne * 16 + nh * 13;
        for (int i = 0; i < CtTran.NS; i++, p += 3) {
            t.sPx[i] = a[p] == -9999 ? -9999 : a[p] + x;
            t.sPy[i] = a[p + 1] + y;
        }
        return a[3] != 0;
    }

    /** sung nam tren dat quanh may nhin: khau that nam nghieng, quang sang nhe (a8c.c). Nhieu qua thi lay 40 khau gan nhat */
    private void sungDat(CtTran t) {
        int n = 0;
        float xa = NHIN_SUNG * NHIN_SUNG;
        for (int lan = 0; lan < 3; lan++) {
            n = 0;
            for (int i = 0; i < t.nS; i++) {
                float a = t.sGX[i] - t.cx, b = t.sGZ[i] - t.cz;
                n += a * a + b * b < xa ? 1 : 0;
            }
            if (n <= 40) {
                break;
            }
            xa *= .5f;
        }
        for (int i = 0; i < t.nS; i++) {
            float a = t.sGX[i] - t.cx, b = t.sGZ[i] - t.cz;
            if (a * a + b * b < xa) {
                hieu(SUNG_DAT, t.sL[i], -1, t.sGX[i], t.sGY[i], t.sGZ[i], 0, 0, 0, i == t.sungDoi ? 1 : 0, 0, t.sId[i]);
            }
        }
    }

    /** cho tren man cua chan va dinh dau (minh, dong doi / o trong) de sanh ghi ten, dat nut Moi, biet ngon tay cham vao ai ; -9999 = khong thay */
    final int[] sanhX = new int[2], sanhY = new int[2], sanhD = new int[2];
    /**
     * Cho dung o sanh (x, z, huong may nhin). May GPU: mep vach da phia tay ho nuoc, nhin sang dong - nang chieu cheo tu vai phai may nhin vao mat nhan vat, sau lung la
     * ho, vach da, rung va nui lua. May ve cu (khong GPU) co o day cao che het nguoi: dung giua san can cu nhu truoc.
     */
    private static final float[] SANH_CU = {395, 470, 3.051f};
    /**
     * So chinh sanh, may nhin: goi do hoa may chu gui doi duoc (tep "ct/so.txt" trong goi, cach ghi o dau g3so.h), khong phai len app. Thieu tep, thieu ten: so san.
     * sanh.cho x z huong ; sanh.nguoi goc minh, goc ban ; sanh.may xa (lan), cao them (m) ; may (trong tran) xa (lan), cao them (m)
     */
    private static final float[] SO_SAN = {212.5f, 311, 1.693f, 2.60f, 3.68f, 1, 0, 1, 0}, SO_NHO = {8, 8, -7, -7, -7, .6f, -.6f, .7f, -.6f}, SO_LON = {632, 632, 7, 7, 7, 1.8f, 1.5f, 1.5f, 1.2f};
    private static final String[] SO_TEN = {"sanh.cho", "sanh.nguoi", "sanh.may", "may"};
    private static final int[] SO_CHO = {0, 3, 5, 7, 9};
    /** 0 x, 1 z, 2 huong ; 3, 4 goc dung cua minh, ban ; 5, 6 may o sanh ; 7, 8 may trong tran */
    static final float[] so = new float[SO_SAN.length];

    static {
        System.arraycopy(SO_SAN, 0, so, 0, so.length);
    }

    /** doc lai so chinh theo goi do hoa dang co trong may */
    static void napSo() {
        float[] q = new float[so.length];
        System.arraycopy(SO_SAN, 0, q, 0, q.length);
        try {
            java.io.InputStream in = CtHinh.tep("/ct/so.txt");
            if (in != null) {
                byte[] b = new byte[8192];
                int n = 0, r;
                while (n < b.length && (r = in.read(b, n, b.length - n)) > 0) {
                    n += r;
                }
                in.close();
                for (int i = 0; i < n; i++) {
                    int d = i;
                    while (i < n && b[i] != '\n') {
                        i++;
                    }
                    dongSo(b, d, i, q);
                }
            }
        } catch (Throwable e) {
            System.arraycopy(SO_SAN, 0, q, 0, q.length);
        }
        System.arraycopy(q, 0, so, 0, q.length);
    }

    /** 1 dong "ten so so so" (b[d..c)) vao q ; du so moi nhan, ngoai khoang thi kep */
    private static void dongSo(byte[] b, int d, int c, float[] q) {
        while (d < c && b[d] <= ' ') {
            d++;
        }
        int t = d;
        while (t < c && b[t] > ' ') {
            t++;
        }
        for (int k = 0; k < SO_TEN.length; k++) {
            String ten = SO_TEN[k];
            boolean la = ten.length() == t - d;
            for (int i = 0; la && i < t - d; i++) {
                la = ten.charAt(i) == b[d + i];
            }
            if (!la) {
                continue;
            }
            int can = SO_CHO[k + 1] - SO_CHO[k], co = 0;
            float[] v = new float[can];
            int i = t;
            while (co < can) {
                while (i < c && (b[i] <= ' ' || b[i] == ',')) {
                    i++;
                }
                boolean am = i < c && b[i] == '-', so1 = false;
                if (am) {
                    i++;
                }
                float x = 0, le = 0;
                while (i < c && (b[i] >= '0' && b[i] <= '9' || b[i] == '.' && le == 0)) {
                    if (b[i] == '.') {
                        le = 1;
                    } else {
                        so1 = true;
                        if (le == 0) {
                            x = Math.min(1e6f, x * 10 + (b[i] - '0'));
                        } else {
                            le *= .1f;
                            x += le * (b[i] - '0');
                        }
                    }
                    i++;
                }
                if (!so1 || i < c && b[i] > ' ' && b[i] != ',') {
                    return;
                }
                v[co++] = am ? -x : x;
            }
            for (i = 0; i < can; i++) {
                int j = SO_CHO[k] + i;
                q[j] = v[i] < SO_NHO[j] ? SO_NHO[j] : v[i] > SO_LON[j] ? SO_LON[j] : v[i];
            }
            return;
        }
    }

    /** sanh cho: minh (va dong doi neu di doi 2) ; may nhin quay quanh nguoi dang xem theo CtXem (nghieng, phong to, ngam ky), dua nhe khi khong ai dung toi */
    void sanh(Graphics g, boolean hai, CtNv ban, BanDo3D map, int w, int h, long nay, float dt, CtXem v) {
        float[] o = gpu ? so : SANH_CU;
        float t = (nay & 0xFFFFFF) * .001f, yw = o[2] + .020f * (float) Math.sin(t * .3f), sx = (float) Math.sin(yw), sz = (float) Math.cos(yw), rx = (float) Math.cos(o[2]), rz = -(float) Math.sin(o[2]);
        float X = o[0] + rx * v.giua(), Z = o[1] + rz * v.giua(), Y = map.cao(X, Z) + v.cao, xa = v.xa * so[5], cao = xa * (float) Math.sin(v.e) + so[6], ngang = xa * (float) Math.cos(v.e), lech = (w * .5f - v.mx) / v.s;
        X += rx * v.ngang;
        Z += rz * v.ngang;
        float cx = X - sx * ngang + sz * lech, cz = Z - sz * ngang - sx * lech, day = map.dat(cx, cz) + .55f - Y, q = cao - day;
        cao = Math.min(xa * .9f, day + .5f * (q + (float) Math.sqrt(q * q + .02f)));      // may khong chui xuong dat (dat sau lung may cao hon): cham em vao muc thap nhat, van nhin dung nguoi
        ngang = (float) Math.sqrt(xa * xa - cao * cao);
        cx = X - sx * ngang + sz * lech;
        cz = Z - sz * ngang - sx * lech;
        float F = v.s * xa, nga = -(float) CtNv.at2(cao, ngang);
        tamY = (int) (1000 * v.my / h);
        tamY = tamY < 200 ? 200 : tamY > 800 ? 800 : tamY;
        nga += (v.my - tamY * h * .001f) / F;                       // phan le cua tam ngam: bu bang goc ngua, may chay cham khong giat tung diem
        dau(cx, Y + cao, cz, yw, nga, 2 * (float) CtNv.at2(w * .5f, F), t, dt, X, Y - v.cao, Z);
        a[3] = 1;                                                   // may ve: day la sanh, canh giu nguyen co
        for (int i = 0; i < (hai ? 2 : 1); i++) {
            float k = v.cho(i), ax = o[0] + rx * k, az = o[1] + rz * k, ay = map.cao(ax, az), huong = o[2] + so[3 + i] - v.goc(i);
            if (i == 0) {
                nguoi(0, 100, 0, -1, 0, false, ax, ay, az, huong, 0, v.tro(0), 0, 0, 0);
            } else if (ban != null && ban.hinhLan > 0) {
                if (ban.moi) {
                    v.chao(1, nay);
                    huong -= v.goc(1);
                }
                nguoi(1, 101, 1, -1, 0, ban.moi, ax, ay, az, huong, 0, v.tro(1), 0, 0, 0);
                ban.moi = false;
            }
        }
        float k = (float) Math.sin(t * .16f), gx = cx + sx * 150 + sz * (k * 46 - 26), gz = cz + sz * 150 - sx * (k * 46 - 26);
        nguoi(40, 7, 89, -1, 0, false, gx, Y + 33 + 4 * (float) Math.sin(t * .45f), gz, yw + ((float) Math.cos(t * .16f) > 0 ? 1.57f : -1.57f), 0, 0, 0, 0, 0);
        int p = E0 + ne * 16 + nh * 13;
        for (int i = 0; i < 4; i++) {                               // chan hai nguoi, roi dinh dau hai nguoi
            float n = v.cho(i & 1), ax = o[0] + rx * n, az = o[1] + rz * n;
            a[p + i * 3] = f(ax);
            a[p + i * 3 + 1] = f(map.cao(ax, az) + (i > 1 ? CtXem.CAO : 0));
            a[p + i * 3 + 2] = f(az);
        }
        np = 4;
        xong(g, 0, 0, w, h);
        for (int i = 0; i < 2; i++) {
            sanhX[i] = a[p + i * 3];
            sanhY[i] = a[p + i * 3 + 1];
            sanhD[i] = a[p + i * 3 + 7];
        }
    }
}
