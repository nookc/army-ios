import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Chien Truong Sinh Ton - hinh giao dien (/ct/<ten>.png ; app lay ban net x4 trong /ct4/), chu, o mo */
final class CtHinh {
    private static final Hashtable KHO = new Hashtable();
    private static final Object KHONG = new Object();
    private static int[] mo_ = new int[0];
    private static int moMau, moRong;

    private CtHinh() {
    }

    static Image a(String ten) {
        Object o = KHO.get(ten);
        if (o == null) {
            try {
                o = Image.createImage("/ct/" + ten + ".png");
            } catch (Throwable e) {
                o = KHONG;
            }
            KHO.put(ten, o);
        }
        return o == KHONG ? null : (Image) o;
    }

    /** tep trong jar ; phai hoi qua lop CUA GAME (String nam o bo nap goc: may gia lap khong thay tep) */
    static java.io.InputStream tep(String ten) {
        return main.GameMidlet.h.getClass().getResourceAsStream(ten);
    }

    static void dong() {
        KHO.clear();
        mo_ = new int[0];
        moRong = 0;
    }

    /** khung k cua dai hinh xep doc (khung vuong / cao h), tam tai (x, y) */
    static void giua(Graphics g, String ten, int k, int h, int x, int y) {
        Image im = a(ten);
        if (im == null) {
            return;
        }
        int w = im.getWidth();
        g.drawRegion(im, 0, k * h, w, h, 0, x - w / 2, y - h / 2, 0);
    }

    static void goc(Graphics g, String ten, int k, int h, int x, int y) {
        Image im = a(ten);
        if (im != null) {
            g.drawRegion(im, 0, k * h, im.getWidth(), h, 0, x, y, 0);
        }
    }

    /** chi phan tu cot sx rong sw, tu hang sy cao sh cua khung (thanh hoi chieu) */
    static void phan(Graphics g, String ten, int k, int h, int sy, int sh, int x, int y) {
        Image im = a(ten);
        if (im != null && sh > 0) {
            int w = im.getWidth();
            g.drawRegion(im, 0, k * h + sy, w, sh, 0, x - w / 2, y - h / 2 + sy, 0);
        }
    }

    /** o chu nhat trong mo, argb = do trong << 24 | mau */
    static void mo(Graphics g, int x, int y, int w, int h, int argb) {
        if (w <= 0 || h <= 0) {
            return;
        }
        int r = 128, c = 16;
        if (moMau != argb || moRong == 0) {
            if (mo_.length != r * c) {
                mo_ = new int[r * c];
            }
            for (int i = 0; i < mo_.length; i++) {
                mo_[i] = argb;
            }
            moMau = argb;
            moRong = r;
        }
        for (int j = 0; j < h; j += c) {
            for (int i = 0; i < w; i += r) {
                g.drawRGB(mo_, 0, r, x + i, y + j, Math.min(r, w - i), Math.min(c, h - j), true);
            }
        }
    }

    /** so nguyen bang hinh so (14 x 20), mau 0 trang, 1 vang, 2 do ; tam (x, y) */
    static void so(Graphics g, int v, int mau, int x, int y) {
        Image im = a("so");
        String s = String.valueOf(v);
        if (im == null) {
            return;
        }
        int b = 10, w = s.length() * b;
        x -= w / 2 + 2;
        for (int i = 0; i < s.length(); i++) {
            int c = s.charAt(i) - '0';
            if (c >= 0 && c <= 9) {
                g.drawRegion(im, 0, (mau * 10 + c) * 20, 14, 20, 0, x + i * b, y - 10, 0);
            }
        }
    }

    /** can: 0 trai, 1 phai, 2 giua ; f: 0 dam trang vien toi, 1 nho trang, 2 vang, 3 cam, 4 xanh (dong doi) - app nhuom mau chu dam ; may Java: de trang */
    static void chu(Graphics g, String s, int x, int y, int can, int f) {
        if (s == null) {
            return;
        }
        boolean mau = f >= 2 && CtVe3.co();
        if (mau) {
            g.setStrokeStyle(f == 2 ? 0x49FFD452 : f == 4 ? 0x498CF0A2 : 0x49FFA04E);
        }
        (f == 1 ? main.a.M : main.a.L).a(g, s, x, y, can);
        if (mau) {
            g.setStrokeStyle(0x49000000);
        }
    }

    /** cat bot chu cho vua w diem */
    static String gon(String s, int f, int w) {
        if (rong(s, f) <= w) {
            return s;
        }
        int n = s.length();
        while (n > 1 && rong(s.substring(0, n) + "..", f) > w) {
            n--;
        }
        return s.substring(0, n) + "..";
    }

    static int rong(String s, int f) {
        return s == null ? 0 : (f == 1 ? main.a.M : main.a.L).a(s);
    }
}
