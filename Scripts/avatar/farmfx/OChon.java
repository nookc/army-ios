import javax.microedition.lcdui.Graphics;

/**
 * Ban 26 (quan tri, kem anh menu bieu tuong co khung do quanh o dang chon + anh luoi do co o dang chon to xanh la: "Co the doi cai
 * khung do bay thanh kieu nhu nay dc k"): o dang chon cua MENU BIEU TUONG (lop cd) khong con vien do; ve o binh thuong roi to long
 * o mau xanh la sang (0x22FF77 - dung mau o dang chon cua luoi do, je.a) co vien nhat. Ban HD co bo giao dien rieng nen giu nguyen.
 * PatchFarmFx doi loi goi main.a.S.a(g, x, y, w, h, kieu) trong cd.a(Graphics) sang oMenu.
 */
public final class OChon {

    private OChon() {
    }

    public static void oMenu(ew s, Graphics g, int x, int y, int w, int h, int kieu) {
        if (kieu != 4) {
            s.a(g, x, y, w, h, kieu);
            return;
        }
        boolean hd = false;
        try {
            hd = HdUi.hd();
        } catch (Throwable e) {
        }
        if (hd || w < 12 || h < 12) {
            s.a(g, x, y, w, h, kieu);
            return;
        }
        s.a(g, x, y, w, h, 0);
        g.setColor(0x22FF77);
        g.fillRect(x + 4, y + 4, w - 8, h - 8);
        g.setColor(0xC8FFDC);
        g.drawRect(x + 4, y + 4, w - 9, h - 9);
    }
}
