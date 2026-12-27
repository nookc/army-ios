import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Chien Truong Sinh Ton: tra bo nho cua may ve 3D sau khi roi man (chay o luong ve) */
final class CtDon implements Runnable {
    private final CtVe3 v;

    CtDon(CtVe3 v) {
        this.v = v;
    }

    public void run() {
        try {
            if (CtGame.inst != null) {
                return;                                             // da mo lai man moi: goi dang dung la cua man moi, no tu tra khi dong
            }
            CtHinh.dong();
            CtTai.don();
            if (v != null) {
                Graphics g = Image.createImage(4, 4).getGraphics();
                v.bo(g);
            }
        } catch (Throwable e) {
        }
    }
}
