import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 86: cay to ngoai troi (vat ma 0 cua lop cc, hinh 243 cua game) ve bang hinh net trong jar app: hdx/p_cay<mau><co>.png.
 * May chu dat mau (byte cuoi cua tin nen gach, xem NenGach.tin): 0 xanh, 1 phong cam, 2 vang, 3 hoa hong, 4 xen ke xanh va cam.
 * Do hoa Thuong va may Java dung hinh nho normal/cay<mau><co>.png ; khong co thi ve hinh 243 may chu gui nhu cu.
 */
final class CayTo {
    static int kieu = 4;
    private static final Image[] anh = new Image[8];
    private static final boolean[] thu = new boolean[8];
    /** nho cho nao dung cay nho: {ma ban do, x, y, 1 = nho} */
    private static final int[] nho = new int[256];

    static void ve(Graphics g, int x, int y) {
        Image im = null;
        try {
            if (HdUi.hd()) {
                im = lay(mau(x, y) * 2 + (che(x, y) ? 1 : 0));
            }
        } catch (Throwable e) {
        }
        if (im == null) {
            try {
                im = layNho(mau(x, y) * 2 + (che(x, y) ? 1 : 0));
            } catch (Throwable e) {
            }
            if (im == null) {
                fx.a(g, 243, x, y, 33);
            } else {
                g.drawImage(im, x, y + 2, 33);
            }
            return;
        }
        g.setStrokeStyle(0x4884);                               // lay nhe theo gio, chan dung yen
        g.drawImage(im, x, y + 2, 33);
        g.setStrokeStyle(0x4880);
    }

    private static int mau(int x, int y) {
        int k = kieu, cd = HdUi.chuDeVe(), c = x / 24, r = y / 24;
        boolean le = ((c * 7 + r * 5 + ir.a) % 10 + 10) % 10 < 4;
        if (cd == 10) {
            return 3;                                       // Hoa anh dao
        }
        if (cd == 13) {
            return le ? 2 : 1;                              // Mua thu
        }
        if (cd == 1 || cd == 4 || cd == 6 || cd == 15 || cd == 16) {
            return 0;                                       // may ve nhuom tan cay xanh theo chu de (tuyet, la kho, san ho...)
        }
        if (k >= 0 && k <= 3) {
            return k;
        }
        return le ? 1 : 0;
    }

    private static Image lay(int i) {
        if (anh[i] == null && !thu[i]) {
            thu[i] = true;
            try {
                anh[i] = Image.createImage("/hdx/p_cay" + (i >> 1) + (i & 1) + ".png");
            } catch (Throwable e) {
            }
        }
        return anh[i];
    }

    private static final Image[] anhNho = new Image[8];
    private static final boolean[] thuNho = new boolean[8];

    /** do hoa Thuong, may Java: hinh 1 diem anh = 1 diem game trong jar (normal/cay<mau><co>.png) */
    private static Image layNho(int i) {
        if (anhNho[i] == null && !thuNho[i]) {
            thuNho[i] = true;
            try {
                anhNho[i] = Image.createImage("/normal/cay" + (i >> 1) + (i & 1) + ".png");
            } catch (Throwable e) {
            }
        }
        return anhNho[i];
    }

    /** tan cay lon che mat loi di phia sau no? -> dung cay nho */
    private static boolean che(int x, int y) {
        int h = ((x * 31 + y) & 63) * 4;
        if (nho[h] == ir.a + 1 && nho[h + 1] == x && nho[h + 2] == y) {
            return nho[h + 3] == 1;
        }
        boolean b = false;
        short[] d = ir.d;
        int e = ir.e, f = ir.f;
        if (d == null || e <= 0) {
            return false;
        }
        for (int r = Math.max(0, (y - 94) / 24); r <= (y - 40) / 24 && r < f && !b; r++) {
            for (int c = Math.max(0, (x - 44) / 24); c <= (x + 44) / 24 && c < e && !b; c++) {
                int i = r * e + c;
                b = i >= 0 && i < d.length && NenGach.duong(d[i]);
            }
        }
        nho[h] = ir.a + 1;
        nho[h + 1] = x;
        nho[h + 2] = y;
        nho[h + 3] = b ? 1 : 0;
        return b;
    }
}
