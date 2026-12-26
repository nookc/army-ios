import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import main.GameMidlet;

/**
 * Ban 74 (nguoi choi 26/12: "Trung vs sua bo mk cha thay thu hoach dc"): nong trai cua minh - bam vao con ga / vit / bo / cuu dang co san pham thi o DAU TIEN cua bang
 * chon la "Thu hoạch" (hinh trung / sua / long): thu het san pham cua ca loai do, khong phai di toi o trung / binh sua (chuong nang cao thi binh sua cach cong 3 - 4 man hinh).
 * go.a(II) nhanh 2 goi ThuVat.mo thay cho go.a(Vector) (PatchThuVat74).
 */
public final class ThuVat extends by implements ii {

    private final int loai;
    private final short hinh;

    private ThuVat(String ten, int loai, short hinh) {
        super(ten, (ii) null);
        this.loai = loai;
        this.hinh = hinh;
        this.b = this;
    }

    /** thay cho go.a(Vector): them o Thu hoach roi mo bang chon */
    public static void mo(Vector v) {
        try {
            ai c = go.e(((gx) ir.p).w);
            if (c != null && go.b == GameMidlet.i.w) {
                ad l = gb.c(c.k);
                if (l != null && l.h != -1 && dem(c.k) > 0) {
                    v.insertElementAt(new ThuVat("Thu hoạch", c.k, l.h), 0);
                }
            }
        } catch (Throwable t) {
            System.out.println("[ThuVat] " + t);
        }
        go.a(v);
    }

    /** so con cung loai dang co san pham */
    private static int dem(int loai) {
        int n = 0;
        for (int i = 0; i < go.i.size(); i++) {
            ai a = (ai) go.i.elementAt(i);
            if (a.k == loai && a.o > 0) {
                n++;
            }
        }
        return n;
    }

    /** ii: bam o Thu hoach = dung vao o trung / binh sua cua loai nay (go.a(II, Vector): gui lenh 74 cho tung con) */
    public void a() {
        try {
            ad l = gb.c(loai);
            Vector o = l.c == 1 ? go.g : go.h;
            for (int i = 0; i < o.size(); i++) {
                if (((dr) o.elementAt(i)).c == loai) {
                    go.b().a(l.c, i, o);
                    return;
                }
            }
        } catch (Throwable t) {
            System.out.println("[ThuVat] thu loi: " + t);
        }
    }

    public void a(Graphics g, int x, int y) {
        fx.a(g, hinh, x, y, 3);
    }
}
