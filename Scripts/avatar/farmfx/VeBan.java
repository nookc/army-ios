import java.io.DataOutputStream;
import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Do dung chung cua 3 ban choi moi (KhungBan): nut, khung, hinh, so, goi tin. Lop rieng vi trong lop con cua kx khong goi duoc lop aw, ae... */
public final class VeBan {
    private static final Hashtable KHO = new Hashtable();
    private static final Object KHONG = new Object();

    private VeBan() {
    }

    /** app do hoa net cao ? */
    static boolean hd() {
        return HdUi.hd();
    }

    /** hinh /tro/<ten>.png trong jar (1 diem anh / diem) ; app HD tu thay bang ban 4x (hdx/). null = khong co */
    static Image anh(String ten) {
        Object o = KHO.get(ten);
        if (o == null) {
            try {
                o = Image.createImage("/tro/" + ten + ".png");
            } catch (Throwable e) {
                o = KHONG;
            }
            KHO.put(ten, o);
        }
        return o == KHONG ? null : (Image) o;
    }

    /** bo hinh khoi bo nho (roi tro nang nhu Dua Xe) ; dau = phan dau cua ten */
    static void boAnh(String dau) {
        java.util.Enumeration e = KHO.keys();
        java.util.Vector v = new java.util.Vector();
        while (e.hasMoreElements()) {
            String s = (String) e.nextElement();
            if (s.startsWith(dau)) {
                v.addElement(s);
            }
        }
        for (int i = 0; i < v.size(); i++) {
            KHO.remove(v.elementAt(i));
        }
    }

    /** nut bo goc: HD = nut mau bong vien trang (HdUi.kieu 4) ; ban thuong = o dac co vien. bat = false: xam, van ve */
    static void nut(Graphics g, int x, int y, int w, int h, int mau, String chu, boolean bat) {
        int c = bat ? mau : 0x6B7480;
        if (hd()) {
            HdUi.kieu(g, 4, x, y, w, h, 8, c);
        } else {
            g.setColor(c);
            g.fillRoundRect(x, y, w, h, 8, 8);
            g.setColor(bat ? 0xFFFFFF : 0xB8C0CC);
            g.drawRoundRect(x, y, w - 1, h - 1, 8, 8);
        }
        if (chu != null) {
            main.a.L.a(g, chu, x + w / 2, y + h / 2 - main.a.L.a() / 2, 2);
        }
    }

    /** nen toi trong suot (HD) / dac (ban thuong) cho chu, bang diem */
    static void khung(Graphics g, int x, int y, int w, int h, int bo) {
        if (hd()) {
            HdUi.kieu(g, 3, x, y, w, h, bo, 0);
        } else {
            g.setColor(0x0B2B30);
            g.fillRoundRect(x, y, w, h, bo * 2, bo * 2);
            g.setColor(0x4E8C8E);
            g.drawRoundRect(x, y, w - 1, h - 1, bo * 2, bo * 2);
        }
    }

    /** vua NHA ngon ma ca diem nhan lan diem nha deu trong o ? (goi trong dieuKhien() ; dung xong tu xoa co) */
    static boolean bam(int x, int y, int w, int h) {
        if (main.a.f && trong(main.a.j, main.a.k, x, y, w, h) && trong(main.a.h, main.a.i, x, y, w, h)) {
            main.a.f = false;
            main.a.g = false;
            return true;
        }
        return false;
    }

    /** ngon tay dang giu trong o (nhan tu trong o) ? */
    static boolean giu(int x, int y, int w, int h) {
        return main.a.e && trong(main.a.j, main.a.k, x, y, w, h);
    }

    static boolean trong(int px, int py, int x, int y, int w, int h) {
        return px >= x && py >= y && px < x + w && py < y + h;
    }

    /** 1024 * sin(do) , 1024 * cos(do) */
    static int sin(int d) {
        return aw.a((d % 360 + 360) % 360);
    }

    static int cos(int d) {
        return aw.b((d % 360 + 360) % 360);
    }

    /** ngau nhien 0..n-1 (chi cho hieu ung hinh, khong cho luat choi) */
    static int ngau(int n) {
        return n <= 1 ? 0 : aw.e(n);
    }

    /** 1.234.567 */
    static String so(long v) {
        String s = String.valueOf(v < 0 ? -v : v);
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < s.length(); i++) {
            if (i > 0 && (s.length() - i) % 3 == 0) {
                b.append('.');
            }
            b.append(s.charAt(i));
        }
        return v < 0 ? "-" + b : b.toString();
    }

    /** gon: 950, 12k, 12.5k, 1.25tr, 20tr */
    static String gon(long v) {
        long a = v < 0 ? -v : v;
        String s;
        if (a >= 1000000) {
            s = le(a / 10000) + "tr";
        } else if (a >= 10000) {
            s = le(a / 10) + "k";
        } else {
            s = so(a);
        }
        return v < 0 ? "-" + s : s;
    }

    /** x = 100 lan so -> "12", "12.5", "12.25" */
    private static String le(long x) {
        long n = x / 100, l = x % 100;
        return so(n) + (l == 0 ? "" : l % 10 == 0 ? "." + l / 10 : "." + (l < 10 ? "0" : "") + l);
    }

    /** mo dau 1 goi rieng trong van gui may chu: [phong][ban][muc] ; ghi tiep vao m.c() roi gui(m) */
    static jr moi(int muc) {
        jr m = new jr((byte) KhungBan.LENH);
        try {
            DataOutputStream o = m.c();
            o.writeByte(kx.p);
            o.writeByte(kx.q);
            o.writeByte(muc);
        } catch (Throwable e) {
        }
        return m;
    }

    static void gui(jr m) {
        kt.a().a(m);                        // xep hang, luong mang gui trong ~10 ms
    }

    /** goi ngan: [phong][ban][muc][int so] */
    static void gui(int muc, int so) {
        jr m = moi(muc);
        try {
            m.c().writeInt(so);
        } catch (Throwable e) {
        }
        gui(m);
    }

    /** trong van: bao NoiKhung man hinh dang chuyen dong them ms nua -> ve du khung xen giua (40..60 khung / giay). Goi trong nhip() */
    static void dong(int ms) {
        NoiKhung.dongDen = System.currentTimeMillis() + ms;
    }
}
