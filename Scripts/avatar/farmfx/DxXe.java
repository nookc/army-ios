import java.util.Vector;

/** Dua Xe - 1 chiec xe tren man hinh: nguoi lai, mo phong, vi tri HIEN (xe nguoi khac: doan toi buoc cua minh, sai lech tan dan - luon luot, khong nhay) */
final class DxXe {
    /** xe nguoi khac hien cham hon dong ho cua minh bao nhieu buoc (it, de so hon kem khi ve dich van dung mat) */
    static final int TRE = 2;
    private static final int TAN_X = 210, TAN_Y = 90, TAN_Z = 60;

    final int ghe, id;
    final boolean toi;
    String ten;
    /** do dang mac luc bat dau (hx) : nguoi roi ban roi van ve duoc */
    Vector mac;
    short mat;
    /** xe minh: su that ; xe khac: doan truoc tu 'that' */
    final DxMoPhong mp;
    final DxMoPhong that;
    boolean coThat, roi;
    long roiLuc;
    int hang, veUs;
    int evXem;
    /** ve mat (h.S) dang hien toi luc nao */
    int vui;
    long vuiToi;
    // sai lech luc 'luc' (x: 1/65536 met, y: 1/1024 lan, z: diem * 256), tan dan theo dong ho
    private long saiX;
    private int saiY, saiZ, saiL;
    private long luc;

    DxXe(DxMoPhong duong, int ghe, int id, boolean toi) {
        this.ghe = ghe;
        this.id = id;
        this.toi = toi;
        mp = new DxMoPhong(duong, ghe);
        that = toi ? null : new DxMoPhong(duong, ghe);
        if (!toi) {
            mp.maQua = true;
        }
    }

    /** he so con lai (0..1024) sau dt ms voi hang so thoi gian t: gan dung e^(-dt/t) */
    private static int con(long dt, int t) {
        if (dt <= 0) {
            return 1024;
        }
        if (dt >= t * 6) {
            return 0;
        }
        int n = (int) (dt * 256 / t), k = 1024;
        while (n >= 64) {
            k = k * 797 >> 10;                  // e^-0,25
            n -= 64;
        }
        return k * (1024 - n * 4 + n * n / 128) >> 10;
    }

    /**
     * ms tu buoc cua 'mp' toi cho dang hien (t = buoc dua luc nay, le = ms le). Binh thuong 0..19 ; AM khi trang thai may chu gui toi con moi hon cho dang hien
     * (xe may, nguoi choi mang nhanh) hay luong khac vua chay qua mot buoc: noi nguoc lai theo toc do, khong thi xe rung lui 1 buoc (6 diem) moi goi tin
     */
    private int cach(int t, int le) {
        return (t - (toi ? 0 : TRE) - mp.tick) * DxMoPhong.MS + le;
    }

    long hienX(int t, int le, long nay) {
        return mp.x + (long) (mp.v + mp.vl) * cach(t, le) / DxMoPhong.MS + saiX * con(nay - luc, TAN_X) / 1024;
    }

    /** xe dang o truoc (+) / sau (-) nhip chay bao xa: may quay bam theo nhip chay, xe minh nhich len / tut lai ngay tren man */
    long hienLech(int t, int le, long nay) {
        return mp.lech + (long) mp.vl * cach(t, le) / DxMoPhong.MS + (long) saiL * con(nay - luc, TAN_X) / 1024;
    }

    int hienY(int t, int le, long nay) {
        int y = mp.y + mp.vy * cach(t, le) / DxMoPhong.MS + saiY * con(nay - luc, TAN_Y) / 1024;
        return y < 0 ? 0 : y > 4 * DxMoPhong.LAN ? 4 * DxMoPhong.LAN : y;
    }

    /** do cao khi nhay, diem * 256 */
    int hienZ(int t, int le, long nay) {
        int z = cao(mp.nhay, cach(t, le)) + saiZ * con(nay - luc, TAN_Z) / 1024;
        return z < 0 ? 0 : z > 40 * 256 ? 40 * 256 : z;
    }

    static int cao(int nhay, int le) {
        if (nhay <= 0) {
            return 0;
        }
        int t = (nhay * DxMoPhong.MS + le) * 100 / (DxMoPhong.NHAY_DAI * DxMoPhong.MS);
        return t >= 100 || t <= 0 ? 0 : 27 * 256 * 4 * t / 100 * (100 - t) / 100;
    }

    /** dat trang thai moi cho 'mp' ma mat van thay lien mach: goi truoc (nho cho dang hien) va sau */
    private long cuX;
    private int cuY, cuZ, cuL;

    void nho(int t, int le, long nay) {
        cuX = hienX(t, le, nay);
        cuY = hienY(t, le, nay);
        cuZ = hienZ(t, le, nay);
        cuL = (int) hienLech(t, le, nay);
    }

    void noi(int t, int le, long nay) {
        saiX = saiY = saiZ = saiL = 0;
        long dx = cuX - hienX(t, le, nay);
        int dy = cuY - hienY(t, le, nay), dz = cuZ - hienZ(t, le, nay), dl = cuL - (int) hienLech(t, le, nay);
        if (dx > 40 * DxMoPhong.M || dx < -40 * DxMoPhong.M) {
            dx = dl = 0;                        // lech qua xa (mat mang lau): nhay thang toi cho dung
        }
        saiX = dx;
        saiY = dy;
        saiZ = dz;
        saiL = dl;
        luc = nay;
    }

    /** nguoi khac: chay ban doan toi buoc t */
    void doan(int t) {
        int n = 0;
        while (mp.tick < t && n++ < 200) {
            mp.buoc();
        }
    }
}
