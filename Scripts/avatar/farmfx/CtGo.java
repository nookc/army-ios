import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Command;
import javax.microedition.lcdui.CommandListener;
import javax.microedition.lcdui.Display;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.TextBox;
import javax.microedition.lcdui.TextField;

/**
 * Chien Truong Sinh Ton - o go chu (chat, ten nguoi muon moi). App: thanh go nam ngay trong man choi + ban phim dien thoai (nhu GoChu) ; jar may Java: hop nhap chu cua may.
 * viec: 1 = chat, 2 = ten nguoi moi vao doi.
 */
final class CtGo implements CommandListener {
    private static final int TOI_DA = 60;
    boolean mo;
    int viec;
    private String nhac = "", ra;
    private final StringBuffer chu = new StringBuffer();
    private final int[] rT = new int[4], rG = new int[4];
    private Canvas man;
    private TextBox tb;
    private Command ok;

    private static void banPhim(int kieu, int vung) {
        try {
            System.getProperty("j2n.phim:" + kieu + ":" + vung);
        } catch (Throwable e) {
        }
    }

    /** vung = mep duoi cua thanh go: app giu phan do nam tren ban phim */
    void bat(Canvas c, int viec1, String nhac1, int vung) {
        if (mo || tb != null) {
            return;
        }
        viec = viec1;
        nhac = nhac1;
        chu.setLength(0);
        if (GoChu.laApp()) {
            mo = true;
            banPhim(1, vung);
            return;
        }
        try {
            man = c;
            tb = new TextBox(nhac1, "", viec1 == 2 ? 30 : TOI_DA, TextField.ANY);
            ok = new Command(viec1 == 2 ? "Mời" : "Gửi", Command.OK, 1);
            tb.addCommand(ok);
            tb.addCommand(new Command("Hủy", Command.BACK, 2));
            tb.setCommandListener(this);
            Display.getDisplay(main.GameMidlet.h).setCurrent(tb);
        } catch (Throwable e) {
            tb = null;
        }
    }

    void tat() {
        if (mo) {
            mo = false;
            chu.setLength(0);
            banPhim(0, 0);
        }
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
                ra = s.trim();
            }
        } catch (Throwable e) {
        }
        try {
            Display.getDisplay(main.GameMidlet.h).setCurrent(man);
        } catch (Throwable e) {
        }
    }

    private void xong() {
        String s = chu.toString().trim();
        if (s.length() > 0) {
            ra = s;
        }
        tat();
    }

    /** cau vua go xong (lay 1 lan) */
    String lay() {
        String s = ra;
        ra = null;
        return s;
    }

    /** true = thanh go da dung phim nay */
    boolean phim(int k) {
        if (!mo) {
            return false;
        }
        if (k == -8 || k == 8 || k == 127) {
            if (chu.length() > 0) {
                chu.setLength(chu.length() - 1);
            }
        } else if (k == -5 || k == 10 || k == 13) {
            xong();
        } else if (k == -6 || k == -7 || k == -21 || k == -22 || k == 27) {
            tat();
        } else if (k >= 32 && k < 0xFFFF && chu.length() < (viec == 2 ? 30 : TOI_DA)) {
            chu.append((char) k);
        }
        return true;
    }

    /** true = dang mo: cham nut thi gui, cham ra ngoai thi dong */
    boolean cham(int x, int y) {
        if (!mo) {
            return false;
        }
        if (VeBan.trong(x, y, rG[0] - 4, rG[1] - 8, rG[2] + 8, rG[3] + 16)) {
            xong();
        } else if (!VeBan.trong(x, y, rT[0], rT[1] - 6, rT[2], rT[3] + 12)) {
            tat();
        }
        return true;
    }

    void ve(Graphics g, int x, int y, int w, long nay) {
        if (!mo) {
            return;
        }
        int h = 28, gw = 52;
        dat(rT, x, y, w, h);
        dat(rG, x + w - gw, y, gw, h);
        CtHinh.mo(g, x, y, w, h, 0xFF141C22);
        CtHinh.mo(g, x + w - gw, y, gw, h, 0xF0E8962A);
        g.setColor(0xE8A63A);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, viec == 2 ? "Mời" : "Gửi", x + w - gw / 2, y + 7, 2, 0);
        String s = chu.toString();
        int cho = w - gw - 18;
        while (s.length() > 0 && CtHinh.rong(s, 0) > cho) {
            s = s.substring(1);
        }
        if (s.length() == 0) {
            CtHinh.chu(g, nhac, x + 9, y + 8, 0, 1);
        } else {
            CtHinh.chu(g, s, x + 8, y + 7, 0, 0);
        }
        if (nay / 450 % 2 == 0) {
            g.setColor(0xFFD890);
            g.fillRect(x + 9 + (s.length() == 0 ? 0 : CtHinh.rong(s, 0)), y + 6, 2, h - 12);
        }
    }

    private static void dat(int[] r, int x, int y, int w, int h) {
        r[0] = x;
        r[1] = y;
        r[2] = w;
        r[3] = h;
    }
}
