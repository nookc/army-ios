/** 1 la da danh, nam tren ban (khong doi sau khi tao) */
final class BmLaBo {
    final int la;
    /** lech tam, goc -2..2 (x 7 do) */
    final int dx, dy, goc;
    /** mau da chon (la Doi mau), -1 = khong */
    final int mau;
    /** hien tu luc nay (la dang bay toi) */
    final long tu;

    BmLaBo(int la, int dx, int dy, int goc, int mau, long tu) {
        this.la = la;
        this.dx = dx;
        this.dy = dy;
        this.goc = goc;
        this.mau = mau;
        this.tu = tu;
    }
}
