import java.io.DataInputStream;
import java.util.Vector;

/**
 * Ban 76 - the "Rương clan" nam canh "Rương đồ", "Đang mặc" trong cua so Ruong do (may chu: avatar.play.HoiDo).
 * May chu gui S_RUONG ngay truoc tin mo ruong ; ae.q() goi mo() thay cho dp.a(ten the, o, null) (Ban76 va). Bam Mac / Cat: gui C_MAC, may chu doi do nhu mon thuong.
 */
public final class RuongHoi implements ii {
    static final int S_RUONG = 82, C_MAC = 83;
    /** mon cua Ruong clan: {hx, Boolean dang mac} ; null = khong o clan nao */
    private static Vector ds;
    private final int item;

    private RuongHoi(int item) {
        this.item = item;
    }

    /** TuDong (luong mang). co: 0 = khong o clan, 1 = cua so Ruong do sap mo, 2 = mo rieng Ruong clan (tu NPC, Hoi nhom, Menu) */
    static void tin(DataInputStream d) throws Exception {
        int co = d.readByte();
        int n = d.readShort();
        Vector v = new Vector();
        for (int i = 0; i < n; i++) {
            hx x = new hx((short) d.readInt());
            x.b = (byte) (100 - d.readByte());
            boolean dang = d.readBoolean();
            x.c = (dang ? "Đang mặc. " : "") + d.readUTF();
            v.addElement(new Object[]{x, dang ? Boolean.TRUE : Boolean.FALSE});
        }
        ds = co != 0 ? v : null;
        if (co == 2 && main.a.r != cd.a) {
            dp w = dp.b();
            w.m = true;
            w.a(new String[]{TEN}, new Vector[]{cacO()}, null);
            if (main.a.r != w) {
                w.a();
            }
            main.a.h();
        }
    }

    private static final String TEN = "Rương clan";

    /** o cua tung mon: chon thi xem thong tin, nut Mac / Cat */
    private static Vector cacO() {
        Vector l = new Vector();
        for (int i = 0; i < ds.size(); i++) {
            Object[] a = (Object[]) ds.elementAt(i);
            hx x = (hx) a[0];
            l.addElement(new fz(ae.b(), a[1] == Boolean.TRUE ? "Cất" : "Mặc", new RuongHoi(x.a), x, i, 0));
        }
        return l;
    }

    public static void mo(dp d, String[] ten, Vector[] o, Vector w) {
        if (ds != null) {
            int n = ten.length;
            String[] t = new String[n + 1];
            Vector[] l = new Vector[n + 1];
            System.arraycopy(ten, 0, t, 0, n);
            System.arraycopy(o, 0, l, 0, n);
            t[n] = TEN;
            l[n] = cacO();
            ten = t;
            o = l;
        }
        d.a(ten, o, w);
        traiThe(ten);
    }

    /** app HD: cua so Ruong do trai the ra cho moi the deu co ten (goc: the khong chon chi la mep trang 17 diem). null = bang khac, kieu goc */
    public static String[] tenThe;
    private static int buocGoc;

    private static void traiThe(String[] ten) {
        if (!HdUi.hd()) {
            return;
        }
        je k = je.a();
        int lon = 0;
        for (int i = 0; i < ten.length; i++) {
            lon = Math.max(lon, main.a.K.a(ten[i]) + 10);
        }
        k.i = 0;
        k.a(ten[0], 0);                                     // tinh lai so the hien duoc theo buoc goc
        buocGoc = k.j;
        k.j = Math.min(80, (k.f - 34) / ten.length);
        k.i = Math.max(k.j - 2, lon);
        tenThe = ten;
    }

    /** the ve be rong goc: luc dat bang khac (HdUi.bangY), luc dong bang (KhungDong) */
    public static void traThe() {
        if (tenThe != null) {
            tenThe = null;
            je.a().j = buocGoc;
        }
    }

    public void a() {
        MoHop.gui(C_MAC, new byte[]{(byte) (item >> 24), (byte) (item >> 16), (byte) (item >> 8), (byte) item});
    }
}
