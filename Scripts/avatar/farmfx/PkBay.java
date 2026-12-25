/** Poker: 1 vat dang bay (chip). Diem dau / cuoi la MA cho (PokerBan.diemX / diemY) nen xoay man giua chung van dung */
final class PkBay {
    /** ma diem: 0..6 the ten cua cho, 7..13 cho dat cuoc, 14 hu */
    static final int THE = 0, CUOC = 7, HU = 14;

    int tu, den;
    long t0;
    int dai, cao;
    /** so tien (ve thanh chong) ; am = 1 chip le mau -so - 1 */
    int so;
    /** lech diem cuoi + dau cho tu nhien */
    int lx, ly;

    PkBay(int tu, int den, long t0, int dai, int cao, int so) {
        this.tu = tu;
        this.den = den;
        this.t0 = t0;
        this.dai = dai;
        this.cao = cao;
        this.so = so;
    }
}
