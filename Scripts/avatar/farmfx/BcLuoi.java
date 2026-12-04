import java.util.Vector;

/**
 * Lan 83 (app ban 25) - quan tri (anh Bau cua tren J2ME): "Chinh cho no len o giua xiu" / "Can chinh ti le".
 * Luoi 6 o Bau cua (ja.R, ja.S va toa do tung o kl.c / kl.d) chi duoc tinh MOT LAN trong ham dung ja() (ja la doi tuong dung chung,
 * tao 1 lan). May / gia lap doi kich thuoc man hinh sau do (J2ME Loader hien ban phim ao: man 256 x 486 -> 256 x 331) thi luoi van
 * nam theo chieu cao cu -> lech xuong sat thanh lenh, trong khi cho ngoi (ja.e(), tinh lai moi lan vao ban) thi dung.
 * PatchFarmFx.bauCua chen vao dau ja.b(Graphics):  R = BcLuoi.r(O, R);  S = BcLuoi.s(O, S);  -> luoi luon o giua man hinh hien tai,
 * giu nguyen tien cuoc dang hien tren tung o (khong tao lai kl).
 */
public final class BcLuoi {

    private BcLuoi() {
    }

    public static int r(Vector o, int r) {
        try {
            int moi = main.a.m / 2 - ja.g - ja.g / 2 - 10;
            if (moi != r && o != null) {
                for (int i = 0; i < o.size(); i++) {
                    ((kl) o.elementAt(i)).c += moi - r;
                }
            }
            return moi;
        } catch (Throwable t) {
            return r;
        }
    }

    public static int s(Vector o, int s) {
        try {
            int moi = main.a.n / 2 - ja.h - 12;
            if (moi != s && o != null) {
                for (int i = 0; i < o.size(); i++) {
                    ((kl) o.elementAt(i)).d += moi - s;
                }
            }
            return moi;
        } catch (Throwable t) {
            return s;
        }
    }
}
