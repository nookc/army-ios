import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 78 (quan tri 28/12 15:12: "o app moi them 1 khu nay nua rieng biet thanh chien truong sinh ton") - ban do thanh pho co them khu Chien truong sinh ton o cai ho nho ben trai
 * Khu nha o: doanh trai co choi canh, co bay, du tha thung. Bam la vao thang sanh cho (truoc phai ra San bay, chon trong danh sach). May chu bao co cho nguoi nay thay khu do khong
 * (kenh 119 muc 118): dang dong thi chi quan tri va nguoi duoc vao test moi thay. Ban78.java noi cac lop ae, ea, o, p cua game toi day.
 */
public final class BanDoTp {
    static final int S_KHU = 118;
    static final String TEN = "Chiến trường sinh tồn";
    /** o cua khu nay tren ban do 34 x 26 o ; tam ho nuoc = mui ghim */
    private static final int OX = 3, OY = 6;
    private static volatile boolean hien;
    /** thu tu cua khu nay trong danh sach ghim, -1 = khong co */
    private static int cho = -1;
    private static Image dao, co, du, no, dau, tranh;
    private static boolean daNap;

    private BanDoTp() {
    }

    /** may chu bao */
    static void tin(DataInputStream d) throws java.io.IOException {
        hien = d.readByte() != 0;
    }

    /** ae.t(): vua dung xong danh sach khu */
    public static void mo(ea o, ht t, byte[] q, Vector r, byte u, int v, by l) {
        cho = -1;
        if (hien) {
            kb k = new kb();
            k.a = OX;
            k.b = OY;
            k.c = TEN;
            k.d = 819;
            cho = r.size();
            r.addElement(k);
        }
        o.a(t, q, r, u, v, l);
    }

    private static boolean co() {
        ea o = ea.b();
        return cho >= 0 && ea.j && o.r != null && cho < o.r.size() && ((kb) o.r.elementAt(cho)).c == TEN;
    }

    /** p.a(): bam lai ghim dang chon. true = khu nay, da gui lenh vao */
    public static boolean vao() {
        if (!co() || ea.b().e != cho) {
            return false;
        }
        try {
            jr m = new jr((byte) 119);
            DataOutputStream d = m.c();
            d.writeByte(S_KHU);
            kt.a().a(m);
        } catch (Throwable e) {
        }
        return true;
    }

    /** o.a(): may co phim, mui ten vua doi khu dang chon tu o.e sang moi. Khu nha o (0), Cong vien (5) ma khong co khu nao ke ben: sang khu nay */
    public static void oMoi(ea o, int moi) {
        if (co()) {
            if (o.e == cho) {
                moi = 0;
            } else if (moi == o.e && (moi == 0 || moi == 5)) {
                moi = cho;
            }
        }
        o.e = moi;
    }

    private static Image anh(String s) {
        try {
            return Image.createImage("/ct/" + s + ".png");
        } catch (Throwable e) {
            return null;
        }
    }

    private static void khung(Graphics g, Image im, int k, int h, int x, int y) {
        if (im != null) {
            int w = im.getWidth();
            g.drawRegion(im, 0, k * h, w, h, 0, x - w / 2, y - h, 0);
        }
    }

    /** ea.b(Graphics): vua ve xong nen, chua ve ghim va ten khu */
    public static void nen(ea o, Graphics g) {
        if (!co()) {
            return;
        }
        if (!daNap) {
            daNap = true;
            dao = anh("tp_dao");
            co = anh("tp_co");
            du = anh("tp_du");
            no = anh("tp_no");
            dau = anh("tp_dau");
            tranh = anh("tp_ghim");
        }
        int x = OX * o.u + o.u / 2, y = OY * o.u, t = (int) (System.currentTimeMillis() % 72000);
        khung(g, dao, 0, 62, x, y + 18);
        khung(g, co, t / 130 % 4, 9, x + 26, y - 34);
        int k = t % 5200 / 110, c = t / 5200;                       // cu 5 giay 1 tieng no o 1 trong 3 ho dan
        if (k < 6) {
            khung(g, no, k, 18, x + (c % 3 == 0 ? 15 : c % 3 == 1 ? -12 : 2), y + (c % 3 == 0 ? 7 : c % 3 == 1 ? 11 : -3));
        }
        if (o.e != cho) {
            double a = t * 6.2831853 / 4800;
            khung(g, du, 0, 32, x - 4 + (int) (2.5 * Math.sin(a)), y - 7 + (int) (3.4 * Math.sin(a * 1.5)));
        }
    }

    /** tranh trong ghim lon cua khu dang chon */
    public static void ghim(ht h, int k, int x, int y, int d, int neo, Graphics g) {
        if (co() && k == cho) {
            if (tranh != null) {
                g.drawImage(tranh, x, y, neo);
            }
            return;
        }
        h.a(k, x, y, d, neo, g);
    }

    /** ghim nho cua khu khong chon */
    public static void dau(Graphics g, Image im, int x, int y, int neo) {
        ea o = ea.b();
        if (dau != null && co() && x == OX * o.u + o.u / 2 && y <= OY * o.u && y > OY * o.u - 8) {
            g.drawImage(dau, x, y + 2, neo);
            return;
        }
        g.drawImage(im, x, y, neo);
    }

    /** KeyTap.nhanBanDo: ten khu nay nam tren noc choi canh (ghim nho thap hon choi canh) */
    static int yNhan(Graphics g, String s, int y) {
        if (s != TEN) {
            return y;
        }
        if (co() && ea.b().e != cho) {
            y -= 34;
        }
        return Math.max(y, 2 - g.getTranslateY());
    }
}
