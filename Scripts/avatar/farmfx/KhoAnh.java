import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.util.Hashtable;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 78 (may chu lan 307+) - hinh mon do, canh, thu, hao quang tai ve 1 lan thi GIU TRONG MAY, lan sau vao game lay tu may ra, khong tai lai. Hinh may chu da doi thi may chu gui
 * hinh moi (app gui dau cua hinh dang giu di doi chieu). Giai nen hinh cung lam o luong rieng nay: truoc lam o luong mang, gap 1 loat canh moi la tin vi tri nguoi choi phai dung cho.
 * Trong may chi co 1 tep, ma hoa theo app va theo may (runtime/khoma.c): mo ra khong thay hinh, khong thay ma mon, chep sang may khac khong dung duoc.
 * Vao Chien Truong Sinh Ton: tai san tat ca hinh can cho nguoi trong tran (danh sach may chu lap tu do nguoi choi dang mac), khong giai nen, chi cat vao may.
 * Chi app iPhone / Android / PC ; may Java van nhu cu.
 */
final class KhoAnh implements Runnable {
    static final int S_KHO = 115;
    /** ma hinh 16 bit cua game trong kho: ma & 0xFFFF | HEP */
    static final int HEP = 0x40000000;
    private static final int MA = 0x4B480000;

    /** may chu lan 307+ (biet muc 115) */
    static volatile boolean hoTro;
    /** 0 khong giu hinh, 1 dang mo kho (luong rieng), 2 dang giu */
    private static volatile int tt;
    private static volatile boolean loiGhi;
    private static Graphics cua;

    /** viec cho luong rieng: Object[] {Integer ma, byte[] (null = lay tu may), Boolean giu, (co phan tu thu 4 = tai san: chi cat, khong giai nen)} */
    private static final Vector viec = new Vector();
    private static Thread luong;
    /** hinh da doi chieu voi may chu trong lan ket noi nay ; hinh dang cho gui di doi chieu: ma, crc, ma, crc... */
    private static final Hashtable daXet = new Hashtable();
    private static final Vector xet = new Vector();
    private static long xetLuc;

    /** do: so hinh lay tu may, so hinh tai tu may chu, byte da tai */
    static int tuMay, tuMang, byteMang;

    private KhoAnh() {
    }

    // ------------------------------------------------------------------ kho trong may (khoma.c)

    private static int[] lenh(int[] a) {
        Graphics g = cua;
        if (g == null) {
            cua = g = Image.createImage(1, 1).getGraphics();
        }
        g.drawRGB(a, MA, 1, 0, 0, 1, 1, false);
        return a;
    }

    /** kho dang giu hinh nay khong: so byte, 0 = khong */
    private static int co(int ma) {
        int[] a = lenh(new int[]{2, ma, 0, 0});
        return a[0] != 0 ? a[2] : 0;
    }

    /** crc cua hinh vua doc / vua cat (chi luong rieng) */
    private static int crcVua;

    private static byte[] doc(int ma) {
        int n = co(ma);
        if (n <= 0) {
            return null;
        }
        int[] a = new int[4 + (n + 3) / 4];
        a[0] = 3;
        a[1] = ma;
        lenh(a);
        if (a[0] != 1 || a[2] != n) {
            return null;
        }
        crcVua = a[3];
        byte[] b = new byte[n];
        for (int i = 0; i < n; i++) {
            b[i] = (byte) (a[4 + (i >> 2)] >> (i & 3) * 8);
        }
        return b;
    }

    /** cat 1 hinh vao kho ; het cho trong thi thoi cat toi luc mo lai app, hinh van hien binh thuong */
    private static boolean cat(int ma, byte[] b) {
        if (loiGhi || tt != 2) {
            return false;
        }
        int n = b.length;
        int[] a = new int[4 + (n + 3) / 4];
        a[0] = 4;
        a[1] = ma;
        a[2] = n;
        for (int i = 0; i < n; i++) {
            a[4 + (i >> 2)] |= (b[i] & 255) << (i & 3) * 8;
        }
        lenh(a);
        crcVua = a[3];
        if (a[0] == 0) {
            loiGhi = true;
            return false;
        }
        Integer k = new Integer(ma);
        synchronized (viec) {
            daXet.put(k, k);
        }
        return true;
    }

    // ------------------------------------------------------------------ tin tu may chu (luong mang)

    static void tin(DataInputStream d) throws java.io.IOException {
        int k = d.readByte();
        if (k == 0) {
            boolean b = d.readByte() != 0;
            int v = d.readInt();
            hoTro = true;
            if (AnhRong.laApp()) {
                tt = b ? 1 : 0;
                sanTt = 0;
                them(new Object[]{null, null, new int[]{b ? 1 : 0, v}});      // mo kho o luong rieng ; hinh xin tu luc nay xep sau viec do
            }
        } else if (k == 2) {
            AnhRong.canhRong(d.readShort(), d.readByte() & 255);
        } else if (k == 3) {
            sanDs(d);
        } else if (k == 4) {
            int ma = d.readInt();
            byte[] b = new byte[d.available()];
            d.readFully(b);
            them(new Object[]{new Integer(ma), b, Boolean.TRUE, Boolean.TRUE});
        }
    }

    private static void gui(byte[] b) {
        try {
            jr m = new jr((byte) 119);
            m.c().write(b);
            kt.a().a(m);
        } catch (Throwable t) {
        }
    }

    /** hoi khung mo rong nhat cua 1 canh */
    static void hoiRong(int mon) {
        gui(new byte[]{(byte) S_KHO, 2, (byte) (mon >> 8), (byte) mon});
    }

    /** can hinh nay: co trong may thi luong rieng lay ra, tra ve true ; chua co: false (noi goi hoi may chu) */
    static boolean xin(int ma) {
        int t = tt;
        if (t == 0 || t == 2 && co(ma) == 0) {
            return false;
        }
        them(new Object[]{new Integer(ma), null, null});
        return true;
    }

    /** fx.b: chua co hinh 16 bit nay */
    public static void hep(cx c, short ma) {
        if (!hoTro || !xin(ma & 0xFFFF | HEP)) {
            c.c(ma);
        }
    }

    /** tin -98: may chu gui hinh 16 bit (truoc day giai nen ngay o luong mang) */
    public static void nhanHep(short ma, byte[] b) {
        if (hoTro && AnhRong.laApp()) {
            nhan(ma & 0xFFFF | HEP, b, true);
        } else {
            datHep(ma, new f(aw.a(b)));
        }
    }

    private static void datHep(short ma, f a) {
        fx.i.put(String.valueOf((int) ma), a);
    }

    private static void dat(int ma, f a) {
        if ((ma & HEP) != 0) {
            datHep((short) ma, a);
        } else {
            AnhRong.dat(ma, a);
        }
    }

    /** may chu vua gui hinh toi (luong mang): giai nen, giu lai o luong rieng */
    static void nhan(int ma, byte[] b, boolean giu) {
        tuMang++;
        byteMang += b.length;
        them(new Object[]{new Integer(ma), b, giu ? Boolean.TRUE : Boolean.FALSE});
    }

    private static void them(Object[] v) {
        synchronized (viec) {
            viec.addElement(v);
            if (luong == null) {
                luong = new Thread(new KhoAnh());
                luong.start();
            }
            viec.notify();
        }
    }

    // ------------------------------------------------------------------ luong rieng

    public void run() {
        while (true) {
            Object[] v = null;
            boolean guiXet = false;
            synchronized (viec) {
                if (viec.isEmpty()) {
                    long nay = System.currentTimeMillis();
                    if (!xet.isEmpty() && Math.abs(nay - xetLuc) > 400) {
                        guiXet = true;
                    } else {
                        try {
                            if (xet.isEmpty()) {
                                viec.wait();
                            } else {
                                viec.wait(450);
                            }
                        } catch (InterruptedException e) {
                        }
                    }
                }
                if (!viec.isEmpty()) {
                    v = (Object[]) viec.elementAt(0);
                    viec.removeElementAt(0);
                }
            }
            try {
                if (guiXet || xet.size() >= 160) {
                    guiXet();
                }
                if (v != null && v[0] == null) {
                    mo((int[]) v[2]);
                } else if (v != null && v.length > 3) {
                    sanVe(((Integer) v[0]).intValue(), (byte[]) v[1]);
                } else if (v != null) {
                    lam(((Integer) v[0]).intValue(), (byte[]) v[1], v[2] == Boolean.TRUE);
                }
            } catch (Throwable e) {
                System.out.println("[KhoAnh] " + e);
            }
        }
    }

    /** vua ket noi: mo kho ; may chu doi cach ve (hoac doi do net) thi bo het hinh da giu */
    private static void mo(int[] v) {
        synchronized (viec) {
            daXet.clear();
            xet.removeAllElements();
        }
        int t = 0;
        if (v[0] != 0) {
            int[] a = lenh(new int[]{1, v[1], 0, 0});
            t = a[0] == 1 ? 2 : 0;
            System.out.println("[KhoAnh] kho " + (t == 2 ? a[1] + " hinh, " + a[2] + " KB" : "khong mo duoc"));
        }
        tt = t;
    }

    private static void lam(int ma, byte[] b, boolean giu) {
        if (b != null) {
            dat(ma, new f(aw.a(b)));
            if (giu) {
                cat(ma, b);
            }
            return;
        }
        if (tt == 2) {
            try {
                b = doc(ma);
                if (b != null) {
                    int crc = crcVua;
                    f a = new f(aw.a(b));
                    if (a.a != null) {
                        dat(ma, a);
                        tuMay++;
                        Integer k = new Integer(ma);
                        synchronized (viec) {
                            if (daXet.put(k, k) == null) {
                                if (xet.isEmpty()) {
                                    xetLuc = System.currentTimeMillis();
                                }
                                xet.addElement(k);
                                xet.addElement(new Integer(crc));
                            }
                        }
                        return;
                    }
                }
            } catch (Throwable e) {
            }
            lenh(new int[]{5, ma, 0, 0});                           // mat / hong: tai lai tu may chu
        }
        if ((ma & HEP) != 0) {
            cx.a().c((short) ma);
        } else {
            AnhRong.hoi(ma);
        }
    }

    private static void guiXet() throws java.io.IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        DataOutputStream d = new DataOutputStream(o);
        int n;
        synchronized (viec) {
            n = Math.min(100, xet.size() / 2);
            d.writeByte(S_KHO);
            d.writeByte(1);
            d.writeByte(n);
            for (int i = 0; i < n; i++) {
                d.writeInt(((Integer) xet.elementAt(2 * i)).intValue());
                d.writeInt(((Integer) xet.elementAt(2 * i + 1)).intValue());
            }
            for (int i = 0; i < 2 * n; i++) {
                xet.removeElementAt(0);
            }
        }
        if (n > 0) {
            gui(o.toByteArray());
        }
    }

    // ------------------------------------------------------------------ tai san hinh cho Chien Truong Sinh Ton

    /** 0 chua hoi, 1 dang hoi danh sach, 2 dang tai, 3 xong / khong can */
    private static volatile int sanTt;
    private static int[] sanDs, sanCan;
    private static int sanCo, sanKe, sanLan;
    private static volatile int sanTong, sanXong, sanXin, sanByte;
    private static long sanHoi, sanVeT, sanDoT;
    private static int sanDo, sanCua = 16;
    private static final Object khoa = new Object();

    /** may chu gui 1 trang danh sach: trang, tong hinh, n, n x ma */
    private static void sanDs(DataInputStream d) throws java.io.IOException {
        int bd = d.readInt(), tong = d.readInt(), n = d.readUnsignedShort();
        if (sanTt != 1 || tong < 0 || tong > 60000) {
            return;
        }
        if (bd == 0) {
            sanDs = new int[tong];
            sanCo = 0;
        }
        int[] a = sanDs;
        if (a == null || a.length != tong || bd != sanCo) {
            return;
        }
        for (int i = 0; i < n && sanCo < tong; i++) {
            a[sanCo++] = d.readInt();
        }
        if (sanCo < tong) {
            return;
        }
        sanDs = null;
        int m = 0;
        for (int i = 0; i < tong; i++) {
            if (co(a[i]) == 0) {
                a[m++] = a[i];
            }
        }
        sanCan = a;
        sanTong = m;
        sanKe = sanXong = sanXin = sanDo = 0;
        sanCua = 16;
        sanVeT = sanDoT = System.currentTimeMillis();
        System.out.println("[KhoAnh] tai san: can " + tong + " hinh, con thieu " + m);
        sanTt = m == 0 ? 3 : 2;
    }

    /** luong rieng: 1 hinh tai san vua toi */
    private static void sanVe(int ma, byte[] b) {
        tuMang++;
        byteMang += b.length;
        if (b.length > 0 && !cat(ma, b) && loiGhi) {
            sanTt = 3;                                              // het cho trong: thoi, luc can thi tai tung hinh nhu thuong
        }
        sanByte += b.length;
        synchronized (khoa) {
            sanXin--;
            sanXong++;
        }
        sanVeT = System.currentTimeMillis();
    }

    /** goi moi khung hinh khi dang o man vao, sanh, khu cho. Trong tran thi khong goi: duong mang danh cho vi tri. tai = false: moi hoi danh sach (dang tai ban do) */
    static void nhip(long nay, boolean tai) {
        int t = sanTt;
        if (t == 3 || !hoTro || tt == 1) {
            return;
        }
        if (tt == 0 || loiGhi) {
            sanTt = 3;
            return;
        }
        if (t == 0) {
            sanTt = 1;
            sanHoi = nay;
            sanLan = 0;
            gui(new byte[]{(byte) S_KHO, 3});
            return;
        }
        if (t == 1) {
            if (nay - sanHoi > 6000 || nay < sanHoi) {
                sanHoi = nay;
                if (++sanLan > 2) {
                    sanTt = 3;                                      // may chu tat phan nay
                } else {
                    gui(new byte[]{(byte) S_KHO, 3});
                }
            }
            return;
        }
        if (!tai) {
            sanVeT = sanDoT = nay;
            return;
        }
        int xin, xong;
        synchronized (khoa) {
            xin = sanXin;
            xong = sanXong;
        }
        if (xong >= sanTong) {
            sanTt = 3;
            sanCan = null;
            System.out.println("[KhoAnh] tai san xong " + xong + " hinh, " + sanByte / 1024 + " KB");
            return;
        }
        if (xin > 0 && nay - sanVeT > 12000) {                      // lau khong ve hinh nao: hoi lai danh sach (hinh da co thi bo qua)
            sanTt = 0;
            return;
        }
        if (nay - sanDoT >= 500) {
            sanCua = Math.max(16, Math.min(360, (int) ((xong - sanDo) * 1500L / (nay - sanDoT)) + 30));
            sanDoT = nay;
            sanDo = xong;
        }
        int[] a = sanCan;
        if (a == null || xin * 3 > sanCua * 2 || sanKe >= sanTong) {
            return;
        }
        int n = Math.min(Math.min(100, sanCua - xin), sanTong - sanKe);
        byte[] b = new byte[3 + 4 * n];
        b[0] = (byte) S_KHO;
        b[1] = 4;
        b[2] = (byte) n;
        for (int i = 0; i < n; i++) {
            int v = a[sanKe++];
            for (int k = 0; k < 4; k++) {
                b[3 + 4 * i + k] = (byte) (v >> 24 - 8 * k);
            }
        }
        synchronized (khoa) {
            sanXin += n;
        }
        if (xin == 0) {
            sanVeT = nay;
        }
        gui(b);
    }

    /** phan nghin da tai, -1 = khong co gi phai tai */
    static int phan() {
        int t = sanTt, n = sanTong;
        return !hoTro || t == 3 || tt == 0 ? -1 : t < 2 || n <= 0 ? 0 : Math.min(1000, (int) (sanXong * 1000L / n));
    }

    /** con thieu nhieu (lan dau): man vao cho tai xong moi vao sanh */
    static boolean nhieu() {
        int t = sanTt;
        return hoTro && tt != 0 && (t < 2 || t == 2 && sanTong > 150);
    }

    static String chu() {
        return VeBan.so(sanXong) + " / " + VeBan.so(sanTong) + " hình";
    }
}
