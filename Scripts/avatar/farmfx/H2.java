import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.Font;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * JAR NET CAO (J2ME: J2ME Loader, KEmulator, FreeJ2ME...). Game van chay TOA DO THUONG (gy.Y = 1, man logic = man that / 2),
 * con moi lenh ve / tao anh / hoi kich thuoc cua javax.microedition.lcdui duoc PatchH2 doi sang cac ham tinh o day: nhan
 * toa do len S (2) truoc khi goi may that. Anh trong jar va anh thuong cua may chu duoc phong x2 luc tao; anh HD x2 cua may
 * chu (co chunk "apHd" sau IHDR, y nhu app native - HdAnh.loai bao loai 1) duoc dung NGUYEN -> nhan vat, do, thu cung, ban
 * do net gap doi.
 *  - Chi bat khi jar co tep danh dau "/h2.cfg" (PatchH2 them vao, chi ban JAR J2ME) VA canh ngan cua man hinh >= 440 diem
 *    (480x800, 480x640, 540x960, 960x540...). Man nho hon (240x320, 640x360...) chay nhu cu: S = 1, moi ham chuyen thang.
 *  - FishGame (ban ban ca) co ty le rieng (Z) va Canvas rieng: PatchH2 KHONG doi lop do.
 */
public final class H2 {
    private static int S;

    private H2() {
    }

    /** he so ve: 1 = nhu cu, 2 = net cao. Tinh 1 lan luc khoi dong. */
    public static int s() {
        int v = S;
        if (v != 0) {
            return v;
        }
        v = 1;
        try {
            H2C c = new H2C();
            if (c.getClass().getResourceAsStream("/h2.cfg") != null) {
                try {
                    c.setFullScreenMode(true);
                } catch (Throwable e) {
                }
                int w = c.getWidth(), h = c.getHeight();
                if ((w < h ? w : h) >= 440) {
                    v = 2;
                }
            }
        } catch (Throwable e) {
        }
        S = v;
        return v;
    }

    // ------------------------------------------------------------------ kich thuoc man hinh, cham
    public static int getWidth(Displayable d) {
        int w = d.getWidth();
        return s() == 2 && d instanceof Canvas ? w >> 1 : w;
    }

    public static int getHeight(Displayable d) {
        int h = d.getHeight();
        return s() == 2 && d instanceof Canvas ? h >> 1 : h;
    }

    /** toa do cham / kich thuoc that -> logic */
    public static int d(int v) {
        return s() == 2 ? v >> 1 : v;
    }

    // ------------------------------------------------------------------ anh
    private static int[] x2(int[] a, int w, int h) {
        int W = w << 1;
        int[] b = new int[W * (h << 1)];
        for (int y = 0; y < h; y++) {
            int i = y * w, o = (y << 1) * W;
            for (int x = 0; x < w; x++) {
                int p = a[i++];
                b[o] = p;
                b[o + 1] = p;
                b[o + W] = p;
                b[o + W + 1] = p;
                o += 2;
            }
        }
        return b;
    }

    private static Image to(Image im) {
        int w = im.getWidth(), h = im.getHeight();
        int[] a = new int[w * h];
        im.getRGB(a, 0, w, 0, 0, w, h);
        return Image.createRGBImage(x2(a, w, h), w << 1, h << 1, true);
    }

    private static Image nho(Image im) {
        int w = im.getWidth() >> 1, h = im.getHeight() >> 1;
        if (w < 1 || h < 1) {
            return im;
        }
        int[] a = new int[w * h];
        int[] hang = new int[w << 1];
        for (int y = 0; y < h; y++) {
            im.getRGB(hang, 0, w << 1, 0, y << 1, w << 1, 1);
            int o = y * w;
            for (int x = 0; x < w; x++) {
                a[o + x] = hang[x << 1];
            }
        }
        return Image.createRGBImage(a, w, h, true);
    }

    /** PNG co chunk "apHd" ngay sau IHDR = anh HD x2 cua may chu */
    private static boolean laHd(byte[] d, int off, int len) {
        return len > 45 && d[off + 1] == 'P' && d[off + 37] == 'a' && d[off + 38] == 'p' && d[off + 39] == 'H' && d[off + 40] == 'd';
    }

    public static Image createImage(String ten) throws java.io.IOException {
        Image im = Image.createImage(ten);
        return s() == 2 ? to(im) : im;
    }

    public static Image createImage(byte[] d, int off, int len) {
        Image im = Image.createImage(d, off, len);
        boolean hd = false;
        try {
            hd = laHd(d, off, len);
        } catch (Throwable e) {
        }
        if (s() == 2) {
            return hd ? im : to(im);
        }
        // man nho ma gap anh HD (du lieu luu tu luc chay man lon): thu ve co thuong
        return hd ? nho(im) : im;
    }

    public static Image createImage(int w, int h) {
        int k = s();
        return Image.createImage(w * k, h * k);
    }

    public static Image createImage(Image src, int x, int y, int w, int h, int kieu) {
        int k = s();
        return Image.createImage(src, x * k, y * k, w * k, h * k, kieu);
    }

    public static Image createRGBImage(int[] a, int w, int h, boolean alpha) {
        if (s() != 2) {
            return Image.createRGBImage(a, w, h, alpha);
        }
        return Image.createRGBImage(x2(a, w, h), w << 1, h << 1, alpha);
    }

    public static int getWidth(Image im) {
        return s() == 2 ? im.getWidth() >> 1 : im.getWidth();
    }

    public static int getHeight(Image im) {
        return s() == 2 ? im.getHeight() >> 1 : im.getHeight();
    }

    public static void getRGB(Image im, int[] a, int off, int scan, int x, int y, int w, int h) {
        if (s() != 2) {
            im.getRGB(a, off, scan, x, y, w, h);
            return;
        }
        int W = w << 1;
        int[] hang = new int[W];
        for (int j = 0; j < h; j++) {
            im.getRGB(hang, 0, W, x << 1, (y + j) << 1, W, 1);
            int o = off + j * scan;
            for (int i = 0; i < w; i++) {
                a[o + i] = hang[i << 1];
            }
        }
    }

    // ------------------------------------------------------------------ chu he thong
    public static Font getFont(int mat, int kieu, int co) {
        if (s() == 2) {
            co = Font.SIZE_LARGE;
        }
        return Font.getFont(mat, kieu, co);
    }

    public static int getHeight(Font f) {
        return s() == 2 ? (f.getHeight() + 1) >> 1 : f.getHeight();
    }

    public static int stringWidth(Font f, String t) {
        return s() == 2 ? (f.stringWidth(t) + 1) >> 1 : f.stringWidth(t);
    }

    // ------------------------------------------------------------------ lenh ve
    public static void drawImage(Graphics g, Image im, int x, int y, int neo) {
        int k = s();
        g.drawImage(im, x * k, y * k, neo);
    }

    public static void drawRegion(Graphics g, Image im, int sx, int sy, int w, int h, int kieu, int x, int y, int neo) {
        int k = s();
        g.drawRegion(im, sx * k, sy * k, w * k, h * k, kieu, x * k, y * k, neo);
    }

    public static void drawString(Graphics g, String t, int x, int y, int neo) {
        int k = s();
        g.drawString(t, x * k, y * k, neo);
    }

    public static void fillRect(Graphics g, int x, int y, int w, int h) {
        int k = s();
        g.fillRect(x * k, y * k, w * k, h * k);
    }

    public static void drawRect(Graphics g, int x, int y, int w, int h) {
        if (s() != 2) {
            g.drawRect(x, y, w, h);
            return;
        }
        if (w < 0 || h < 0) {
            return;
        }
        int X = x << 1, Y = y << 1, W = (w << 1) + 2, H = (h << 1) + 2;
        g.fillRect(X, Y, W, 2);
        g.fillRect(X, Y + H - 2, W, 2);
        g.fillRect(X, Y, 2, H);
        g.fillRect(X + W - 2, Y, 2, H);
    }

    public static void drawLine(Graphics g, int x1, int y1, int x2, int y2) {
        if (s() != 2) {
            g.drawLine(x1, y1, x2, y2);
            return;
        }
        if (y1 == y2) {
            int a = x1 < x2 ? x1 : x2, b = x1 < x2 ? x2 : x1;
            g.fillRect(a << 1, y1 << 1, ((b - a) << 1) + 2, 2);
        } else if (x1 == x2) {
            int a = y1 < y2 ? y1 : y2, b = y1 < y2 ? y2 : y1;
            g.fillRect(x1 << 1, a << 1, 2, ((b - a) << 1) + 2);
        } else {
            int X1 = x1 << 1, Y1 = y1 << 1, X2 = x2 << 1, Y2 = y2 << 1;
            g.drawLine(X1, Y1, X2, Y2);
            g.drawLine(X1 + 1, Y1, X2 + 1, Y2);
            g.drawLine(X1, Y1 + 1, X2, Y2 + 1);
            g.drawLine(X1 + 1, Y1 + 1, X2 + 1, Y2 + 1);
        }
    }

    public static void fillRoundRect(Graphics g, int x, int y, int w, int h, int aw, int ah) {
        int k = s();
        g.fillRoundRect(x * k, y * k, w * k, h * k, aw * k, ah * k);
    }

    public static void drawRoundRect(Graphics g, int x, int y, int w, int h, int aw, int ah) {
        if (s() != 2) {
            g.drawRoundRect(x, y, w, h, aw, ah);
            return;
        }
        int X = x << 1, Y = y << 1, W = (w << 1) + 1, H = (h << 1) + 1;
        g.drawRoundRect(X, Y, W, H, aw << 1, ah << 1);
        if (W > 2 && H > 2) {
            g.drawRoundRect(X + 1, Y + 1, W - 2, H - 2, aw > 1 ? (aw << 1) - 2 : 0, ah > 1 ? (ah << 1) - 2 : 0);
        }
    }

    public static void fillArc(Graphics g, int x, int y, int w, int h, int a, int b) {
        int k = s();
        g.fillArc(x * k, y * k, w * k, h * k, a, b);
    }

    public static void drawArc(Graphics g, int x, int y, int w, int h, int a, int b) {
        if (s() != 2) {
            g.drawArc(x, y, w, h, a, b);
            return;
        }
        int X = x << 1, Y = y << 1, W = (w << 1) + 1, H = (h << 1) + 1;
        g.drawArc(X, Y, W, H, a, b);
        if (W > 2 && H > 2) {
            g.drawArc(X + 1, Y + 1, W - 2, H - 2, a, b);
        }
    }

    public static void fillTriangle(Graphics g, int x1, int y1, int x2, int y2, int x3, int y3) {
        int k = s();
        g.fillTriangle(x1 * k, y1 * k, x2 * k, y2 * k, x3 * k, y3 * k);
    }

    public static void drawRGB(Graphics g, int[] a, int off, int scan, int x, int y, int w, int h, boolean alpha) {
        if (s() != 2) {
            g.drawRGB(a, off, scan, x, y, w, h, alpha);
            return;
        }
        int W = w << 1;
        int[] b = new int[W * (h << 1)];
        for (int j = 0; j < h; j++) {
            int i = off + j * scan, o = (j << 1) * W;
            for (int t = 0; t < w; t++) {
                int p = a[i++];
                b[o] = p;
                b[o + 1] = p;
                b[o + W] = p;
                b[o + W + 1] = p;
                o += 2;
            }
        }
        g.drawRGB(b, 0, W, x << 1, y << 1, W, h << 1, alpha);
    }

    public static void setClip(Graphics g, int x, int y, int w, int h) {
        int k = s();
        g.setClip(x * k, y * k, w * k, h * k);
    }

    public static void clipRect(Graphics g, int x, int y, int w, int h) {
        int k = s();
        g.clipRect(x * k, y * k, w * k, h * k);
    }

    public static void translate(Graphics g, int x, int y) {
        int k = s();
        g.translate(x * k, y * k);
    }

    public static int getClipX(Graphics g) {
        return s() == 2 ? g.getClipX() >> 1 : g.getClipX();
    }

    public static int getClipY(Graphics g) {
        return s() == 2 ? g.getClipY() >> 1 : g.getClipY();
    }

    public static int getClipWidth(Graphics g) {
        return s() == 2 ? (g.getClipWidth() + 1) >> 1 : g.getClipWidth();
    }

    public static int getClipHeight(Graphics g) {
        return s() == 2 ? (g.getClipHeight() + 1) >> 1 : g.getClipHeight();
    }

    public static int getTranslateX(Graphics g) {
        return s() == 2 ? g.getTranslateX() >> 1 : g.getTranslateX();
    }

    public static int getTranslateY(Graphics g) {
        return s() == 2 ? g.getTranslateY() >> 1 : g.getTranslateY();
    }
}
