/** 1 la tren tay minh (khong doi sau khi tao): dang truot tu (x0, y0) toi (x1, y1) */
final class BmLaTay {
    final int la;
    final int x0, y0, x1, y1;
    final long t0;
    final int dai;
    /** chua hien truoc luc nay (dang bay toi) */
    final long hien;
    /** danh duoc luc nay ; dang duoc chon ; lam mo (toi luot minh ma khong danh duoc) */
    final boolean duoc, chon, mo;

    BmLaTay(int la, int x0, int y0, int x1, int y1, long t0, int dai, long hien, boolean duoc, boolean chon, boolean mo) {
        this.la = la;
        this.x0 = x0;
        this.y0 = y0;
        this.x1 = x1;
        this.y1 = y1;
        this.t0 = t0;
        this.dai = dai < 1 ? 1 : dai;
        this.hien = hien;
        this.duoc = duoc;
        this.chon = chon;
        this.mo = mo;
    }

    private int s(long bay) {
        return BmHinh.ra(BmHinh.phan(bay, t0, dai));
    }

    int x(long bay) {
        return x0 + BmHinh.chia((x1 - x0) * s(bay));
    }

    int y(long bay) {
        return y0 + BmHinh.chia((y1 - y0) * s(bay));
    }

    boolean yen(long bay) {
        return bay >= t0 + dai && bay >= hien;
    }
}
