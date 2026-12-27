/**
 * Ban 33 (quan tri: "Khi bam tat muc danh sach nang cap no se tu dong dung nang", "Chu tat ma no van nang chay qua cv roi van thay dang
 * nang"): DONG bang luoi do (dp.d() - phim Dong / nut X; ca bang Nang cap, Ruong do, Cua hang...) -> bao may chu bang lenh -78 voi ma
 * boss rieng 2_000_009_299 (AutoDap.ID_DONG_KHUNG) de may chu DUNG auto dap dang chay. May chu cu khong biet ma nay thi bo qua.
 * dp.k = true nghia la lan "dong" nay chi huy 1 thao tac (khong dong bang) -> khong bao.
 */
public final class KhungDong {

    public static final int ID_DONG = 2000009299;

    private KhungDong() {
    }

    public static void dong() {
        try {
            if (!dp.k) {
                RuongHoi.traThe();              // ban 76
                bf.a().c(ID_DONG, 0, 0);
            }
        } catch (Throwable t) {
        }
    }
}
