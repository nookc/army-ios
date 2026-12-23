import java.util.Vector;

/** trang thai 1 van Bai Mau tren man. Luong mang chi bo goi vao hang ; vong lap game sua (thay ca mang) ; luong ve chi doc */
final class BmVan {
    // ---- cai dat van (goi 20)
    int giay, muc, giayHo, phut, bit, toi;
    /** ten tung ghe luc bat dau (nguoi thang co the da roi ban luc hien ket qua) */
    final String[] ten = new String[4];
    boolean chong, coHo, traDiem;

    // ---- trang thai theo may chu
    int soLuot = -1, luot = -1, luotCu = -1, pha, phat, loaiPhat, noc = 108, mau, chieu = 1, laRut = -1;
    /** so la tung ghe (tinh ca la dang bay toi) ; 0 khong, 1 da ho, 2 con 1 la chua ho */
    final int[] soLa = new int[4];
    final int[] ho = new int[4];
    /** dong ho luot: bat dau chay, het gio (ms may nay) ; giay cua luot nay */
    long luotTu, luotHet, vanHet;
    int giayLuot;
    /** ghe dang phai do / boc phat lon (-1 khong) */
    int bi = -1;
    /** nut HO cua toi: 0 an, 1 dau luot, 2 dang dem gio toi hoHet */
    int nutHo;
    long hoTu, hoHet;
    /** da bam HO, dang cho may chu xac nhan */
    boolean daBam;

    // ---- dang hien
    BmLaTay[] tay = new BmLaTay[0];
    BmLaBo[] bo = new BmLaBo[0];
    BmBay[] bay = new BmBay[0];
    BmHieu[] hieu = new BmHieu[0];
    BmVong vong = new BmVong(0, 1, 1, 0);
    int mauCu;
    /** luc bat dau doi sang mau moi (song mau lan ra tu day) */
    long mauTu;
    /** luc ban hien ra (den bat sang dan) */
    long moLuc;
    /** chia bai: bat dau, xong */
    long chiaTu, chiaXong;
    /** la dang chon tren tay (-1 khong) ; la Doi mau dang cho chon mau */
    int chon = -1, laMau = -1;
    long mauMo;
    /** la vua danh, may chu chua tra loi */
    int choXac = -1, choSo;
    long choLuc;
    /** vua xin rut / giu: khong gui lan nua truoc luc nay */
    long xinToi;
    /** loi nhac ngan luc toi luot minh (null = khong can) */
    String nhac;
    /** tay lac vi bam la khong danh duoc */
    int laLac = -1;
    long lacLuc;

    // ---- hang goi cho dien
    final Vector hang = new Vector();
    /** canh truoc dien xong luc nay */
    long ranh;

    // ---- het van
    boolean het;
    int thang = -1, lyDo;
    long hetLuc;
    final int[] diem = new int[4], tien = new int[4];
    final int[][] con = new int[4][];

    boolean trong(int g) {
        return g >= 0 && g < 4 && (bit >> g & 1) != 0;
    }

    int soNguoi() {
        int n = 0;
        for (int i = 0; i < 4; i++) {
            n += bit >> i & 1;
        }
        return n;
    }

    /** ghe ke tiep con trong van theo chieu d */
    int ke(int g, int d) {
        for (int k = 1; k <= 4; k++) {
            int i = (g + d * k + 8) & 3;
            if (trong(i)) {
                return i;
            }
        }
        return g;
    }

    void themBay(BmBay b) {
        BmBay[] m = new BmBay[bay.length + 1];
        System.arraycopy(bay, 0, m, 0, bay.length);
        m[bay.length] = b;
        bay = m;
    }

    void themHieu(BmHieu h) {
        BmHieu[] m = new BmHieu[hieu.length + 1];
        System.arraycopy(hieu, 0, m, 0, hieu.length);
        m[hieu.length] = h;
        hieu = m;
    }

    /** thoi ngay hieu ung loai nay cua ghe g */
    void boHieu(int loai, int g) {
        BmHieu[] h = hieu;
        int n = 0;
        for (int i = 0; i < h.length; i++) {
            n += h[i].loai == loai && h[i].ghe == g ? 0 : 1;
        }
        if (n < h.length) {
            BmHieu[] m = new BmHieu[n];
            n = 0;
            for (int i = 0; i < h.length; i++) {
                if (h[i].loai != loai || h[i].ghe != g) {
                    m[n++] = h[i];
                }
            }
            hieu = m;
        }
    }

    void themBo(BmLaBo b) {
        int n = bo.length < 6 ? bo.length : 6;
        BmLaBo[] m = new BmLaBo[n + 1];
        System.arraycopy(bo, bo.length - n, m, 0, n);
        m[n] = b;
        bo = m;
    }

    /** bo nhung thu da xong */
    void don(long t) {
        int n = 0;
        BmBay[] a = bay;
        for (int i = 0; i < a.length; i++) {
            if (a[i].het() > t) {
                n++;
            }
        }
        if (n < a.length) {
            BmBay[] m = new BmBay[n];
            n = 0;
            for (int i = 0; i < a.length; i++) {
                if (a[i].het() > t) {
                    m[n++] = a[i];
                }
            }
            bay = m;
        }
        n = 0;
        BmHieu[] h = hieu;
        for (int i = 0; i < h.length; i++) {
            if (h[i].t0 + h[i].dai > t) {
                n++;
            }
        }
        if (n < h.length) {
            BmHieu[] m = new BmHieu[n];
            n = 0;
            for (int i = 0; i < h.length; i++) {
                if (h[i].t0 + h[i].dai > t) {
                    m[n++] = h[i];
                }
            }
            hieu = m;
        }
    }

    /** so la dang hien cua ghe g (tru nhung la con dang bay toi) */
    int soHien(int g, long t) {
        int n = soLa[g];
        BmBay[] a = bay;
        for (int i = 0; i < a.length; i++) {
            if (a[i].ghe == g && a[i].het() > t) {
                n--;
            }
        }
        return n < 0 ? 0 : n;
    }

    /** toi vua xin rut hoac la rut dang bay toi tay ? */
    boolean dangRut(long t) {
        if (t < xinToi) {
            return true;
        }
        BmBay[] a = bay;
        for (int i = 0; i < a.length; i++) {
            if (a[i].ghe == toi && a[i].het() > t) {
                return true;
            }
        }
        return false;
    }

    /** so la con trong noc dang hien (cong nhung la chua roi noc) */
    int nocHien(long t) {
        int n = noc;
        BmBay[] a = bay;
        for (int i = 0; i < a.length; i++) {
            if (a[i].ghe >= 0 && a[i].t0 > t) {
                n++;
            }
        }
        return n;
    }

    BmLaTay timTay(int la) {
        BmLaTay[] a = tay;
        for (int i = 0; i < a.length; i++) {
            if (a[i].la == la) {
                return a[i];
            }
        }
        return null;
    }

    /** dang co thu gi chuyen dong nhanh ? */
    boolean dong(long t) {
        if (bay.length > 0 || hieu.length > 0 || t < mauTu + 900 || t < moLuc + 900 || (laMau >= 0 && t < mauMo + 500) || (het && t < hetLuc + 6000) || t < lacLuc + 400) {
            return true;
        }
        BmLaTay[] a = tay;
        for (int i = 0; i < a.length; i++) {
            if (!a[i].yen(t)) {
                return true;
            }
        }
        return false;
    }
}
