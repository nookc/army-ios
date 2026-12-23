/** 1 hieu ung (khong doi sau khi tao), ve theo dong ho */
final class BmHieu {
    static final int SONG = 1, KHOA = 2, DAO = 3, CONG = 4, HO = 5, QUEN = 6, BUI = 7, RUNG = 8, CHU = 9, THEM = 10, HOA = 11;
    final int loai;
    final long t0;
    final int dai;
    /** ghe (KHOA, HO, QUEN, RUNG, CONG), x / y (SONG, BUI), so (CONG ; HOA: canh da chon, -1 = huy), mau */
    final int ghe, x, y, so, mau;
    final String chu;

    BmHieu(int loai, long t0, int dai, int ghe, int x, int y, int so, int mau, String chu) {
        this.loai = loai;
        this.t0 = t0;
        this.dai = dai;
        this.ghe = ghe;
        this.x = x;
        this.y = y;
        this.so = so;
        this.mau = mau;
        this.chu = chu;
    }
}
