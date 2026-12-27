import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Chien Truong Sinh Ton: tra bo nho cua may ve 3D sau khi roi man (chay o luong ve) */
final class CtDon implements Runnable {
    private final CtVe3 v;

    /** true = chi do lai co man cua man game */
    private final boolean co;

    CtDon(CtVe3 v) {
        this.v = v;
        co = false;
    }

    CtDon() {
        v = null;
        co = true;
    }

    public void run() {
        try {
            if (CtGame.inst != null) {
                return;                                             // da mo lai man moi: goi dang dung la cua man moi, no tu tra khi dong
            }
            if (co) {
                if (main.a.m != main.a.a.getWidth()) {
                    main.a.a.b();
                }
                return;
            }
            CtHinh.dong();
            CtTai.don();
            if (v != null || CtVe3.co()) {                          // dong luc con dang tai / dang nap: cung phai tra mat ve GL va goi ban do
                Graphics g = Image.createImage(4, 4).getGraphics();
                (v != null ? v : new CtVe3()).bo(g);
            }
        } catch (Throwable e) {
        }
    }
}
