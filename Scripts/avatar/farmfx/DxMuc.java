import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/**
 * Muc cuoc cua ban luc CHO nam trong truong private cua kx (goi 19 khong bao cho lop con). kx.b(g) ve no bang phong chu main.a.Q -> goi ve nen goc 1 lan voi
 * vung cat rong bang 0 va thay phong Q bang lop nay de NGHE lai chuoi "100000xu". Khong ve gi ra man, chay duoc moi ban.
 */
final class DxMuc implements cs {
    private final cs goc;
    private int so = -1;

    private DxMuc(cs goc) {
        this.goc = goc;
    }

    /** muc cuoc dang dat ; -1 = khong doc duoc */
    static int lay(Graphics g) {
        cs cu = main.a.Q;
        DxMuc m = new DxMuc(cu);
        int x = g.getClipX(), y = g.getClipY(), w = g.getClipWidth(), h = g.getClipHeight();
        try {
            main.a.Q = m;
            XeBan b = (XeBan) main.a.r;
            b.nenGoc(g);
        } catch (Throwable e) {
        } finally {
            main.a.Q = cu;
        }
        main.a.c(g);
        g.setClip(x, y, w, h);
        return m.so;
    }

    public void a(Graphics g, String s, int x, int y, int c) {
        int n = s == null ? 0 : s.length(), k = 0, v = 0;
        while (k < n && s.charAt(k) >= '0' && s.charAt(k) <= '9' && k < 10) {
            v = v * 10 + s.charAt(k) - '0';
            k++;
        }
        if (k > 0 && k < n && s.substring(k).equals(kf.k())) {
            so = v;
        }
    }

    public int a(String s) {
        return goc.a(s);
    }

    public String[] a(String s, int w) {
        return goc.a(s, w);
    }

    public Vector b(String s, int w) {
        return goc.b(s, w);
    }

    public String a(String s, String t, String u) {
        return goc.a(s, t, u);
    }

    public String[] a(String s, String t) {
        return goc.a(s, t);
    }

    public int a() {
        return goc.a();
    }
}
