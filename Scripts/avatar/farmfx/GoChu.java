import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Command;
import javax.microedition.lcdui.CommandListener;
import javax.microedition.lcdui.Display;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.Font;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;
import javax.microedition.lcdui.TextBox;
import javax.microedition.lcdui.TextField;

/**
 * Lan 73 - O GO CHAT dung chung cho cac man choi rieng (ban Tai xiu, ban Ban ca). Quan tri: "ban ca voi gi deu co khung chat, an chat
 * xong ban phim se tu an di, hoac bam ben ngoai ban phim cung tu dong".
 *  - App (APK / IPA, System.getProperty("j2n.app") khac null): thanh go chu ve ngay trong man choi, xin ban phim dien thoai qua
 *    "j2n.phim:1:<day vung phai nam tren ban phim>"; ban phim gui tung ky tu thanh phim (ma Unicode), xoa = -8, Gui / Enter = -5.
 *    Gui xong (Enter hoac nut Gui tren thanh) -> dong thanh + "j2n.phim:0:0" (ban phim tu an). Cham ra ngoai thanh -> cung dong.
 *  - Jar J2ME: mo hop nhap chu cua may (TextBox, nut Gui / Huy); bam xong la ve lai man choi.
 * Man ban ca tren app ve o Canvas phong to x2 ma chu he thong cua app chi co 1 co -> chu chat qua nho: veChu(..., phong = 2) ve chu vao
 * anh nho roi nhan doi diem anh (ve() va bong chat cua ban ca dung ham nay). Lop nay KHONG bi PatchH2 doi (ban ca tu tinh toa do that).
 * Man choi: goi bat() khi bam nut chat; chuyen phim qua phim(), cham qua cham(); moi khung goi lay() de lay cau can gui; ve() de ve thanh.
 */
public final class GoChu implements CommandListener {

    static final int TOI_DA = 60;
    private static int app = -1;

    /** dang mo thanh go (app) */
    public boolean mo;
    private final StringBuffer chu = new StringBuffer();
    private String gui;
    private final int[] rThanh = new int[4], rGui = new int[4];
    private Canvas man;
    private TextBox tb;
    private Command ok, huy;

    private static final java.util.Hashtable khoChu = new java.util.Hashtable();

    public static int rongChu(Font f, String s, int phong) {
        return f.stringWidth(s) * (phong < 1 ? 1 : phong);
    }

    /** ve 1 dong chu mau 'mau' tai (x, y) - neo LEFT / HCENTER / RIGHT + TOP; phong >= 2: chu to gap 'phong' lan */
    public static void veChu(Graphics g, Font f, String s, int x, int y, int neo, int mau, int phong) {
        if (s == null || s.length() == 0) {
            return;
        }
        if (phong <= 1) {
            g.setFont(f);
            g.setColor(mau);
            g.drawString(s, x, y, neo);
            return;
        }
        try {
            String khoa = phong + "|" + mau + "|" + s;
            Image im = (Image) khoChu.get(khoa);
            if (im == null) {
                int w = f.stringWidth(s) + 2, h = f.getHeight();
                Image nho = Image.createImage(w, h);
                Graphics gn = nho.getGraphics();
                gn.setColor(0);
                gn.fillRect(0, 0, w, h);
                gn.setFont(f);
                gn.setColor(0xffffff);
                gn.drawString(s, 1, 0, Graphics.LEFT | Graphics.TOP);
                int[] a = new int[w * h];
                nho.getRGB(a, 0, w, 0, 0, w, h);
                int W2 = w * phong, H2 = h * phong;
                int[] b = new int[W2 * H2];
                for (int yy = 0; yy < H2; yy++) {
                    int hang = (yy / phong) * w, ra = yy * W2;
                    for (int xx = 0; xx < W2; xx++) {
                        int do_ = (a[hang + xx / phong] >> 8) & 0xff;      // do sang (kenh xanh la) = do dam cua net chu
                        b[ra + xx] = (do_ << 24) | (mau & 0xffffff);
                    }
                }
                im = Image.createRGBImage(b, W2, H2, true);
                if (khoChu.size() > 48) {
                    khoChu.clear();
                }
                khoChu.put(khoa, im);
            }
            int dx = (neo & Graphics.HCENTER) != 0 ? -im.getWidth() / 2 : (neo & Graphics.RIGHT) != 0 ? -im.getWidth() : 0;
            g.drawImage(im, x + dx - phong, y, Graphics.LEFT | Graphics.TOP);
        } catch (Throwable e) {
            g.setFont(f);
            g.setColor(mau);
            g.drawString(s, x, y, neo);
        }
    }

    public static boolean laApp() {
        if (app < 0) {
            try {
                app = System.getProperty("j2n.app") != null ? 1 : 0;
            } catch (Throwable e) {
                app = 0;
            }
        }
        return app == 1;
    }

    private static void banPhim(int kieu, int vung) {
        try {
            System.getProperty("j2n.phim:" + kieu + ":" + vung);
        } catch (Throwable e) {
        }
    }

    /** bam nut chat. vung = toa do day cua thanh go (diem anh Canvas): app giu phan do nam tren ban phim */
    public void bat(Canvas c, int vung) {
        if (mo || tb != null) {
            return;
        }
        chu.setLength(0);
        if (laApp()) {
            mo = true;
            banPhim(1, vung);
            return;
        }
        try {
            man = c;
            tb = new TextBox("Chat", "", TOI_DA, TextField.ANY);
            ok = new Command("Gửi", Command.OK, 1);
            huy = new Command("Hủy", Command.BACK, 2);
            tb.addCommand(ok);
            tb.addCommand(huy);
            tb.setCommandListener(this);
            Display.getDisplay(main.GameMidlet.h).setCurrent(tb);
        } catch (Throwable e) {
            tb = null;
        }
    }

    /** dong thanh go + an ban phim (khong gui) */
    public void tat() {
        if (!mo) {
            return;
        }
        mo = false;
        chu.setLength(0);
        banPhim(0, 0);
    }

    public void commandAction(Command c, Displayable d) {
        TextBox t = tb;
        if (t == null) {
            return;
        }
        tb = null;
        try {
            String s = t.getString();
            if (c == ok && s != null && s.trim().length() > 0) {
                gui = s.trim();
            }
        } catch (Throwable e) {
        }
        try {
            Display.getDisplay(main.GameMidlet.h).setCurrent(man);
        } catch (Throwable e) {
        }
    }

    private void guiDi() {
        String s = chu.toString().trim();
        if (s.length() > 0) {
            gui = s;
        }
        tat();
    }

    /** cau chat nguoi choi vua gui (lay 1 lan), null neu khong co */
    public String lay() {
        String s = gui;
        gui = null;
        return s;
    }

    /** phim tu Canvas; true = thanh go da dung phim nay */
    public boolean phim(int k) {
        if (!mo) {
            return false;
        }
        if (k == -8 || k == 8 || k == 127) {
            if (chu.length() > 0) {
                chu.setLength(chu.length() - 1);
            }
        } else if (k == -5 || k == 10 || k == 13) {
            guiDi();
        } else if (k == -6 || k == -7 || k == -21 || k == -22 || k == 27) {
            tat();
        } else if (k >= 32 && k < 0xffff && chu.length() < TOI_DA) {
            chu.append((char) k);
        }
        return true;
    }

    /** cham tu Canvas; true = dang mo thanh go (cham vao nut Gui thi gui, ra ngoai thanh thi dong) */
    public boolean cham(int x, int y) {
        if (!mo) {
            return false;
        }
        if (x >= rGui[0] && y >= rGui[1] && x < rGui[0] + rGui[2] && y < rGui[1] + rGui[3]) {
            guiDi();
        } else if (!(x >= rThanh[0] && y >= rThanh[1] && x < rThanh[0] + rThanh[2] && y < rThanh[1] + rThanh[3])) {
            tat();
        }
        return true;
    }

    /** ve thanh go trong o (x, y, w, h); phong = do phong chu (1 thuong, 2 man phong to cua ban ca tren app) */
    public void ve(Graphics g, Font f, int x, int y, int w, int h, long now, int phong) {
        if (!mo) {
            return;
        }
        if (phong < 1) {
            phong = 1;
        }
        int bo = h / 2, fh = f.getHeight() * phong;
        rThanh[0] = x;
        rThanh[1] = y;
        rThanh[2] = w;
        rThanh[3] = h;
        String nhan = "G\u1eedi";
        int gw = rongChu(f, nhan, phong) + h;
        rGui[0] = x + w - gw;
        rGui[1] = y;
        rGui[2] = gw;
        rGui[3] = h;
        g.setColor(0x060a12);
        g.fillRoundRect(x, y + 2 * phong, w, h, bo, bo);
        g.setColor(0xf4f7fb);
        g.fillRoundRect(x, y, w, h, bo, bo);
        g.setColor(0xf2c230);
        g.drawRoundRect(x, y, w - 1, h - 1, bo, bo);
        g.setColor(0x1f9d55);
        g.fillRoundRect(rGui[0] + 2 * phong, y + 2 * phong, gw - 4 * phong, h - 4 * phong, bo, bo);
        veChu(g, f, nhan, rGui[0] + gw / 2, y + (h - fh) / 2, Graphics.HCENTER | Graphics.TOP, 0xffffff, phong);
        // chu dang go: dai qua thi chi hien phan cuoi
        String s = chu.toString();
        int cho = w - gw - h;
        int tu = 0;
        while (tu < s.length() && rongChu(f, s.substring(tu), phong) > cho) {
            tu++;
        }
        s = s.substring(tu);
        int tx = x + h / 2, ty = y + (h - fh) / 2;
        if (chu.length() == 0) {
            veChu(g, f, "Nh\u1eadp chat...", tx, ty, Graphics.LEFT | Graphics.TOP, 0x8a94a6, phong);
        } else {
            veChu(g, f, s, tx, ty, Graphics.LEFT | Graphics.TOP, 0x10203a, phong);
        }
        if (((now / 450) & 1) == 0) {
            int cx = tx + rongChu(f, s, phong) + phong;
            g.setColor(0x10203a);
            g.fillRect(cx, ty + phong, 2 * phong, fh - 2 * phong);
        }
    }
}
