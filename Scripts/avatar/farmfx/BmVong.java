/** chieu chay cua cac den tren ban (khong doi sau khi tao). Dao chieu: cham lai, quay dau, vot nhanh roi ve toc do thuong */
final class BmVong {
    /** 1/1024 vong moi giay luc thuong */
    static final int NHANH = 105;
    static final int QUAY = 260, VOT = 700;
    final int pha0, d0, d1;
    final long t0;

    BmVong(int pha0, int d0, int d1, long t0) {
        this.pha0 = pha0;
        this.d0 = d0;
        this.d1 = d1;
        this.t0 = t0;
    }

    /** vi tri den dau (0..65535 = 1 vong) ; tang = nguoc chieu kim dong ho */
    int pha(long bay) {
        long t = bay - t0;
        if (t <= 0 || d0 == d1) {
            return (int) ((pha0 + d1 * t * NHANH * 64 / 1000) & 0xFFFF);
        }
        int dung = d0 * (int) (NHANH * 64L * QUAY / 1000) * 6 / 10;            // truot them mot chut roi moi quay lai
        if (t < QUAY) {
            return (pha0 + dung * VeBan.sin((int) (t * 90 / QUAY)) / 1024) & 0xFFFF;
        }
        long q = t - QUAY;
        int vot = d1 * 15000 * BmHinh.ra(BmHinh.phan(q, 0, VOT)) / 1024;
        return (int) ((pha0 + dung + vot + d1 * q * NHANH * 64 / 1000) & 0xFFFF);
    }

    /** 0..1024: dang vot nhanh (duoi den dai ra) */
    int voi(long bay) {
        long t = bay - t0 - QUAY;
        return d0 == d1 || t < 0 || t > VOT ? 0 : (int) (1024 - t * 1024 / VOT);
    }
}
