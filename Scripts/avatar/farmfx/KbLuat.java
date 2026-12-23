/**
 * Ban 67: muc "Luat choi" trong MENU cua ban choi (KhungBan.a). Muc menu mang so lenh chay vao kx.d(II) (final, khong them so moi duoc)
 * nen phai dung ii. Bam -> kenh 119 lenh con TuDong.C_LUAT [ma tro] ; may chu tra bang chu (lenh -58, bang jb) theo dung cai dat dang dung.
 */
final class KbLuat implements ii {
    private final int ma;

    KbLuat(int ma) {
        this.ma = ma;
    }

    public void a() {
        try {
            jr m = new jr((byte) 119);
            m.c().writeByte(TuDong.C_LUAT);
            m.c().writeByte(ma);
            kt.a().a(m);
        } catch (Throwable t) {
        }
    }
}
