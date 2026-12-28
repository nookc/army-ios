import java.util.Vector;

/** Chien Truong Sinh Ton: 1 nguoi choi hoac 1 boss. Giu vai anh chup gan nhat cua may chu, noi suy ra cho dung luc ve (tre 130 ms) nen di chuyen muot. */
final class CtNv {
    private static final int N = 6;
    final int id;
    /** 100 minh, 101 nguoi khac, 2..7 boss */
    final int loai;
    final boolean boss;
    String ten = "";
    /** do dang mac (hx) de dung nhan vat 3D */
    Vector mac;
    int max = 1000, hp, sung = CtTran.DAM, tt, ha, hang;
    /** so doi trong tran (don: = ma nguoi) ; vang = cho nay chua co ai (khu cho) ; cau vua chat */
    int doi;
    boolean vang;
    String noi;
    long noiT = -99999;
    /** thanh mau keo muot 0..1 */
    float hpHien = 1;
    /** bi loai han / da co anh chup ; dang nhin thay (khong bi nui, nha che) */
    boolean biLoai, co, thay;
    long ttT, banT = -99999, trungT = -99999, thayT = -99999;
    private final long[] t = new long[N];
    private final float[] ax = new float[N], ay = new float[N], az = new float[N], aw = new float[N], ad = new float[N];
    private int n;
    /** cho ve luc nay */
    float x, y, z, yaw, doc;
    /** may 3D: vua xuat hien (khong keo tu cho cu) */
    boolean moi = true;
    /** dinh dau tren man (diem), -9999 = sau lung ; xa may nhin */
    int sx = -9999, sy;
    float xa = 9999;
    /** da dua hinh vao may 3D may lan, lan toi vao luc nao */
    /** so lan da dung hinh cho may ve 3D (0 = chua co hinh) ; hinhDu: 1 = da dung voi du mon, 2 = dung lai lan cuoi (ban net cao) */
    int hinhLan, hinhDu;
    /** tang moi khi hinh cua nguoi nay phai dung lai tu dau (doi nguoi, doi do): luong dung hinh lam xong ban cu thi khong tinh */
    int hinhMoc;
    /** hao quang: cap nhat luc nao, dang co hinh trong may ve khong */
    long hqT;
    boolean hq;
    /** vaoT: nguoi nay hien ra o cho nay tu luc nao (cho tai du hinh do roi moi ve) */
    long hinhT, vaoT = System.currentTimeMillis();
    /** ban may Java: do mac tam (mon chua tai kip thay bang do mac dinh) va lan soat gan nhat */
    Vector macTam;
    long macTamT;
    /** dang cuu ai (ma nguoi dang guc, -1 = khong), tu luc nao toi luc nao */
    int cuuAi = -1;
    long cuuBd, cuuDen;
    /** boss: don dang danh huong ve dau */
    float dx, dz;

    CtNv(int id, int loai) {
        this.id = id;
        this.loai = loai;
        boss = loai < 100;
    }

    /** cho cua nguoi / boss trong may ve 3D (0..79) */
    int cho() {
        return id;
    }

    boolean song() {
        return !biLoai && tt != CtTran.T_CHET;
    }

    float cao() {
        return boss ? CtTran.CAO[loai - 2] : tt == CtTran.T_GUC ? .75f : 1.55f;
    }

    /** atan2 (CLDC 1.1 khong co Math.atan2: may Java dung chuan se bao thieu ham) ; sai toi da 0,0003 rad */
    static double at2(double y, double x) {
        double a = Math.abs(x), b = Math.abs(y);
        if (a < 1e-12 && b < 1e-12) {
            return 0;
        }
        double k = Math.min(a, b) / Math.max(a, b), s = k * k, r = ((-.0464964749 * s + .15931422) * s - .327622764) * s * k + k;
        if (b > a) {
            r = 1.5707963267948966 - r;
        }
        if (x < 0) {
            r = Math.PI - r;
        }
        return y < 0 ? -r : r;
    }

    static float goc(float a) {
        while (a > 3.1415927f) {
            a -= 6.2831853f;
        }
        while (a < -3.1415927f) {
            a += 6.2831853f;
        }
        return a;
    }

    void anh(long ts, float x1, float y1, float z1, float yaw1, float doc1) {
        if (n > 0 && ts <= t[n - 1]) {
            return;
        }
        if (n > 0) {
            float a = x1 - ax[n - 1], b = z1 - az[n - 1];
            if (a * a + b * b > 100) {                      // nhay cho (hoi sinh, boss hien cho moi): khong keo
                n = 0;
                moi = true;
            }
        }
        if (n == N) {
            for (int i = 1; i < N; i++) {
                t[i - 1] = t[i];
                ax[i - 1] = ax[i];
                ay[i - 1] = ay[i];
                az[i - 1] = az[i];
                aw[i - 1] = aw[i];
                ad[i - 1] = ad[i];
            }
            n--;
        }
        t[n] = ts;
        ax[n] = x1;
        ay[n] = y1;
        az[n] = z1;
        aw[n] = yaw1;
        ad[n++] = doc1;
        co = true;
    }

    /** dung lai hinh nguoi nay tu dau */
    synchronized void doiHinh() {
        hinhMoc++;
        hinhLan = hinhDu = 0;
        hinhT = 0;
    }

    synchronized void xongHinh(int moc, long nay) {
        if (moc == hinhMoc) {
            hinhLan = Math.max(1, hinhLan);
            hinhT = nay;
        }
    }

    void xoaAnh() {
        n = 0;
        moi = true;
    }

    /** cho nay vua co nguoi moi vao (khu cho, vao thay nguoi ao), hoac vua trong lai (ten = null) */
    void thayNguoi(String ten1, Vector mac1, int doi1) {
        vang = ten1 == null;
        ten = vang ? "" : ten1;
        mac = mac1;
        doi = doi1;
        doiHinh();
        vaoT = System.currentTimeMillis();
        macTam = null;
        ha = 0;
        noi = null;
        sung = CtTran.DAM;
        banT = trungT = -99999;
        hpHien = 1;
        biLoai = co = false;
        cuuAi = -1;
        sx = -9999;
        xoaAnh();
    }

    /** tinh cho dung luc ts (gio tran) */
    void noi(long ts) {
        if (n == 0) {
            return;
        }
        int k = n - 1;
        while (k > 0 && t[k] > ts) {
            k--;
        }
        if (k == n - 1 && n > 1 && t[k] < ts) {             // het anh chup: di tiep toi da 120 ms
            float q = t[k] - t[k - 1], f = q > 0 ? (ts - t[k] > 120 ? 120 : ts - t[k]) / q : 0;
            x = ax[k] + (ax[k] - ax[k - 1]) * f;
            y = ay[k] + (ay[k] - ay[k - 1]) * f;
            z = az[k] + (az[k] - az[k - 1]) * f;
            yaw = aw[k];
            doc = ad[k];
        } else if (k == n - 1 || t[k] > ts) {
            x = ax[k];
            y = ay[k];
            z = az[k];
            yaw = aw[k];
            doc = ad[k];
        } else {
            float f = (ts - t[k]) / (float) (t[k + 1] - t[k]);
            x = ax[k] + (ax[k + 1] - ax[k]) * f;
            y = ay[k] + (ay[k + 1] - ay[k]) * f;
            z = az[k] + (az[k + 1] - az[k]) * f;
            yaw = goc(aw[k] + goc(aw[k + 1] - aw[k]) * f);
            doc = ad[k] + (ad[k + 1] - ad[k]) * f;
        }
    }

    void dat(int tt1, long nay) {
        if (tt1 != tt) {
            tt = tt1;
            ttT = nay;
        }
    }

    /** xep do mac theo lop (quan, ao, dau, mat, toc, mu...): may chu / game gui theo thu tu luc mac, ve sai thu tu thi da dau de len toc */
    static void xep(java.util.Vector mac) {
        for (int i = 1; i < mac.size(); i++) {
            Object o = mac.elementAt(i);
            int j = lop(o), k = i;
            while (k > 0 && lop(mac.elementAt(k - 1)) > j) {
                mac.setElementAt(mac.elementAt(k - 1), k);
                k--;
            }
            if (k != i) {
                mac.setElementAt(o, k);
            }
        }
    }

    private static int lop(Object o) {
        ld p = fx.a(((hx) o).a);
        return p == null ? 999 : p.j;
    }
}
