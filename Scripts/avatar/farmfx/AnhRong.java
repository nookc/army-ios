import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.util.Hashtable;

/**
 * Ban 63 - MA HINH RONG. Game goc chi co ma hinh 16 bit (65.536 ma, da dung gan het). May chu (lan 247+) gui bang
 * "ma mon -> 15 ma hinh 32 bit" (kenh 119 muc S_BANG) ; tu the nao co ma rong thi ve bang hinh do, hinh tai qua kenh 119
 * (C_ANH hoi, S_ANH tra). Tu the khong co ma rong / may chu cu: ve nhu truoc bang ma 16 bit trong fa.c.
 * PatchAnhRong doi 3 cho ve mon do (fa.a, gr x 2: "fx.b(ThuMuot.anh(p.c[i], g))") sang AnhRong.lay(p, i, g),
 * va chen AnhRong.tin vao dau TuDong.tin.
 */
public final class AnhRong {
    static final int S_BANG = 90, C_ANH = 91, S_ANH = 92;
    private static final Hashtable bang = new Hashtable();      // Integer ma mon -> int[15]
    private static final Hashtable anh = new Hashtable();       // Integer ma hinh -> f

    private AnhRong() {
    }

    public static f lay(fa p, int tuThe, gr g) {
        try {
            if (!bang.isEmpty()) {
                int[] x = (int[]) bang.get(new Integer(p.g));
                if (x != null && tuThe >= 0 && tuThe < x.length && x[tuThe] != 0) {
                    return hinh(x[tuThe]);
                }
            }
        } catch (Throwable t) {
        }
        return fx.b(ThuMuot.anh(p.c[tuThe], g));
    }

    /** ban 64: hinh ma rong dau tien cua mon (de ve o ruong / cua hang) ; null = mon khong co ma rong. Hinh chua tai xong thi f.d = -1 (da hoi may chu). */
    public static f cuaMon(int id) {
        try {
            if (bang.isEmpty()) {
                return null;
            }
            int[] x = (int[]) bang.get(new Integer(id));
            if (x == null) {
                return null;
            }
            for (int k = 0; k < x.length; k++) {
                if (x[k] != 0) {
                    return hinh(x[k]);
                }
            }
        } catch (Throwable t) {
        }
        return null;
    }

    static f hinh(int ma) {
        Integer k = new Integer(ma);
        f a = (f) anh.get(k);
        if (a == null) {
            a = new f();                 // d = -1: chua co hinh (noi ve tu bo qua)
            anh.put(k, a);
            hoi(ma);
        } else if (a.d >= 0) {
            a.d = (int) (System.currentTimeMillis() / 1000L);
        }
        return a;
    }

    private static void hoi(int ma) {
        try {
            jr m = new jr((byte) 119);
            DataOutputStream o = m.c();
            o.writeByte(C_ANH);
            o.writeInt(ma);
            kt.a().a(m);
        } catch (Throwable t) {
        }
    }

    /** TuDong.tin goi dau tien ; true = da xu ly */
    public static boolean tin(int sub, DataInputStream d) {
        if (sub != S_BANG && sub != S_ANH) {
            return false;
        }
        try {
            if (sub == S_BANG) {
                if (d.readByte() != 0) {
                    bang.clear();
                }
                int n = d.readShort();
                for (int i = 0; i < n; i++) {
                    int id = d.readShort();
                    int[] x = new int[15];
                    for (int k = 0; k < 15; k++) {
                        x[k] = d.readInt();
                    }
                    bang.put(new Integer(id), x);
                }
            } else {
                int ma = d.readInt();
                int len = d.readInt();
                if (len > 0 && len < 2000000) {
                    byte[] b = new byte[len];
                    d.readFully(b);
                    anh.put(new Integer(ma), new f(aw.a(b)));
                }
            }
        } catch (Throwable t) {
        }
        return true;
    }
}
