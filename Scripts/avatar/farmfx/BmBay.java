/** 1 la bai dang bay (khong doi sau khi tao): vi tri, goc, lat mat tinh theo dong ho luc ve */
final class BmBay {
    /** ma la, -1 = khong biet (up) */
    final int la;
    final int x0, y0, x1, y1;
    final long t0;
    final int dai;
    /** do cao vong cung (diem) */
    final int vong;
    /** goc dau, goc cuoi (do, thuan chieu kim dong ho) */
    final int g0, g1;
    /** 0 up suot duong, 1 up -> ngua giua duong, 2 ngua suot */
    final int lat;
    /** co la: 0 nho, 1 tren tay, 2 tren ban */
    final int c0, c1;
    /** dang bay toi tay ghe nay (dem so la hien ra), -1 = khong */
    final int ghe;

    BmBay(int la, int x0, int y0, int x1, int y1, long t0, int dai, int vong, int g0, int g1, int lat, int c0, int c1, int ghe) {
        this.la = la;
        this.x0 = x0;
        this.y0 = y0;
        this.x1 = x1;
        this.y1 = y1;
        this.t0 = t0;
        this.dai = dai < 1 ? 1 : dai;
        this.vong = vong;
        this.g0 = g0;
        this.g1 = g1;
        this.lat = lat;
        this.c0 = c0;
        this.c1 = c1;
        this.ghe = ghe;
    }

    long het() {
        return t0 + dai;
    }
}
