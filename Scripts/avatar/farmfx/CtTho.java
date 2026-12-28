import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Chien Truong Sinh Ton, app ve bang GPU: luong rieng ve hinh do dang mac (toc, ao, canh, hao quang) cua tung nguoi roi dua cho may ve 3D. Truoc day luong ve khung hinh
 * lam viec nay: 20 nguoi mac do 5S don vao mot cho la khung hinh khung lien tuc.
 */
final class CtTho extends Thread {
    private final CtVe3 ve;
    private static final String[] HINH = {"bando", "can", "num", "nho", "nho2", "nho2_n", "nho3", "nho3_n", "nhom", "dam", "dam_n", "nut", "nut_n", "chieu", "chieu_n", "phim", "phim_n", "cuu", "cuu_n",
        "tam", "huong", "so", "sung", "ten", "tenb", "dau", "dau2", "boss", "bossn", "lm", "lmn", "top"};
    /** nguoi can co hinh luc nay (luong ve dat moi khung) */
    volatile CtNv[] ng;
    private volatile boolean chay = true, xong;

    CtTho(CtVe3 v) {
        ve = v;
    }

    public void run() {
        Graphics g = Image.createImage(1, 1).getGraphics();
        AnhRong.it = this;
        // hinh giao dien trong tran: nap san luc con o sanh, vao tran khoi khung vi giai nen
        for (int i = 0; i < HINH.length && chay; i++) {
            CtHinh.a(HINH[i]);
        }
        while (chay) {
            boolean viec = false;
            try {
                CtNv[] a = ng;
                viec = a != null && ve.lamRieng(g, a, System.currentTimeMillis());
            } catch (Throwable e) {
                System.out.println("[Ct] tho: " + e);
                nghi(300);
            }
            nghi(viec ? 3 : 14);
        }
        if (AnhRong.it == this) {
            AnhRong.it = null;
        }
        xong = true;
    }

    private static void nghi(int ms) {
        try {
            Thread.sleep(ms);
        } catch (InterruptedException e) {
        }
    }

    /** roi man: doi luong nay lam not viec dang do (toi da ~1 giay) roi moi tra bo nho cua may ve */
    void dung() {
        chay = false;
        for (int i = 0; i < 100 && !xong; i++) {
            nghi(10);
        }
    }
}
