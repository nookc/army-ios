import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/**
 * Lan 277 (app ban 67) - ban choi BAI MAU (phong 60-62). Phong cho, ghe, chat, tien bay: KhungBan / kx. Goi tin: xem dau BaiMau.java (may chu).
 * Luong mang chi doc goi roi bo vao BmVan.hang ; nhip() lay ra dien lan luot theo dong ho ; ve o BmVe / BmKet.
 */
public final class MauBan extends KhungBan {
    /** 1 la bay toi ban mat chung nay ms (may chu tinh theo so nay) */
    static final int BAY = 430;
    private static final int[] GOC = {-12, -5, 5, 12};
    private static final String[] TEN_MAU = {"\u0111\u1ecf", "v\u00e0ng", "xanh l\u00e1", "xanh d\u01b0\u01a1ng"};

    private BmVan van;
    private BmCho cho;
    /** bai tren tay dang xep theo cho nay (khac cho() = vua xoay may / mo ban phim ao: phai xep lai) */
    private BmCho choTay;
    /** goi LUOT moi nhat (de khop lai khi may chu khong nhan la vua danh) */
    private BmTin luotCuoi;
    private String chuGiua, chuPhai;
    /** dang giu ngon tay tren bai ; la duoi ngon luc nhan ; la do da chon tu truoc ? */
    private boolean cham, daChon;
    private int chamLa;
    private long bamHo;
    /** may luot dau tien cua toi tu luc mo tro: nhac cach danh */
    private int soLuotToi;
    private int hoSo = -1;

    MauBan() {
        super(1);
    }

    private BmCho cho() {
        BmCho c = cho;
        if (c == null || c.cu()) {
            c = new BmCho();
            cho = c;
        }
        return c;
    }

    // ------------------------------------------------------------------ goi tin (luong mang)

    void batDau(DataInputStream d) throws Exception {
        while (BmHinh.napDan(cho().ban)) {                           // thuong da nap xong tu phong cho
        }
        BmVan v = new BmVan();
        v.giay = kx.v;
        v.muc = mucCuoc;
        int co = d.readByte();
        v.chong = (co & 1) != 0;
        v.coHo = (co & 2) != 0;
        v.traDiem = (co & 4) != 0;
        v.giayHo = d.readByte();
        v.phut = d.readByte();
        v.bit = d.readByte();
        int mo = d.readUnsignedByte(), ms = d.readShort(), dau = d.readByte(), n = d.readUnsignedByte();
        v.toi = kx.s;
        for (int i = 0; i < 4; i++) {
            v.ten[i] = nguoi(i) == null ? "" : nguoi(i).x;
        }
        int[] la = new int[n];
        for (int i = 0; i < n; i++) {
            la[i] = d.readUnsignedByte();
        }
        BmCho c = cho();
        long t = System.currentTimeMillis();
        choTay = c;
        v.mau = v.mauCu = BmHinh.mau(mo) & 3;
        v.vong = new BmVong(0, 1, 1, t);
        v.moLuc = t;
        chia(v, c, la, mo, ms, dau, t);
        chuGiua = chuPhai = null;
        cham = false;
        hoSo = -1;
        luotCuoi = null;
        van = v;
    }

    void tin(int muc, DataInputStream d) throws Exception {
        BmVan v = van;
        if (v == null) {
            return;
        }
        BmTin t = new BmTin(muc);
        switch (muc) {
            case 1:
                t.a = doc(d, 8, 1 << 1 | 1 << 6 | 1 << 7);
                break;
            case 2: {
                t.a = doc(d, 4, 1 << 2 | 1 << 3);
                t.la = doc(d, t.a[3], -1);
                break;
            }
            case 3: {
                int[] a = new int[23];
                a[0] = d.readInt();
                a[1] = d.readByte();
                a[2] = d.readByte();
                a[3] = d.readShort();
                a[4] = d.readUnsignedByte();
                a[5] = d.readByte() & 3;
                a[6] = d.readByte();
                a[7] = d.readUnsignedByte();
                a[8] = d.readByte();
                a[9] = d.readUnsignedByte();
                for (int i = 0; i < 8; i++) {
                    a[10 + i] = d.readUnsignedByte();
                }
                a[18] = d.readInt();
                a[19] = d.readByte();
                a[20] = d.readShort();
                a[21] = d.readByte();
                a[22] = d.readUnsignedByte();
                t.a = a;
                t.la = doc(d, d.readUnsignedByte(), -1);
                break;
            }
            case 4:
                t.a = doc(d, 2, 0);
                break;
            case 5:
                t.a = new int[]{d.readByte(), d.readUnsignedByte(), d.readInt()};
                break;
            default:
                return;
        }
        if (muc != 3 && (t.a[0] < 0 || t.a[0] > 3)) {
            return;
        }
        v.hang.addElement(t);
    }

    /** n so 1 byte ; bit i cua khong = so thu i khong dau */
    private static int[] doc(DataInputStream d, int n, int khong) throws Exception {
        int[] a = new int[n];
        for (int i = 0; i < n; i++) {
            a[i] = (khong >> (i & 31) & 1) != 0 ? d.readUnsignedByte() : d.readByte();
        }
        return a;
    }

    void ketThuc(DataInputStream d) throws Exception {
        BmVan v = van;
        BmTin t = new BmTin(51);
        int w = d.readByte(), ly = d.readByte(), k = d.readUnsignedByte();
        t.a = new int[2 + 4 * 3];
        t.a[0] = w;
        t.a[1] = ly;
        t.bai = new int[4][];
        for (int i = 0; i < k; i++) {
            int g = d.readByte() & 3;
            t.a[2 + g * 3] = 1;
            t.a[3 + g * 3] = d.readShort();
            t.a[4 + g * 3] = d.readInt();
            t.bai[g] = doc(d, d.readUnsignedByte(), -1);
        }
        if (v != null) {
            v.hang.addElement(t);
        }
    }

    void xoaVan() {
        van = null;
        luotCuoi = null;
    }

    // ------------------------------------------------------------------ cho dung

    dr[] gheVan() {
        return van == null ? null : cho().ghe;
    }

    byte quay(int k) {
        return (byte) (kx.j && van != null ? k == 3 ? gx.J : 0 : k >= 2 ? gx.J : 0);
    }

    // ------------------------------------------------------------------ chia bai

    private void chia(BmVan v, BmCho c, int[] la, int mo, int ms, int dau, long t) {
        int nguoi = v.soNguoi(), n = la.length * nguoi;
        int cach = n > 0 ? (ms - 1350) / n : 40;
        if (cach < 12) {
            cach = 12;
        }
        long t0 = t + 300;
        v.chiaTu = t0;
        v.noc = 108 - n - 1;
        int[] x = new int[la.length], y = new int[la.length];
        viTri(c, la.length, x, y);
        BmLaTay[] tay = new BmLaTay[la.length];
        for (int i = 0; i < la.length; i++) {
            tay[i] = new BmLaTay(la[i], x[i], y[i], x[i], y[i], t0, 1, t0, false, false, false);
        }
        int g = dau;
        for (int k = 0; k < nguoi; k++) {
            int p = place(v, g);
            v.soLa[g] = la.length;
            for (int i = 0; i < la.length; i++) {
                long tu = t0 + (i * nguoi + k) * cach;
                if (g == v.toi) {
                    v.themBay(new BmBay(la[i], c.nocX, c.nocY, x[i], y[i], tu, 380, 16, 0, 180, 1, 0, 1, g));
                    tay[i] = new BmLaTay(la[i], x[i], y[i], x[i], y[i], tu, 1, tu + 370, false, false, false);
                } else {
                    v.themBay(new BmBay(-1, c.nocX, c.nocY, c.qx[p], c.qy[p] + 2, tu, 340, 14, 0, p == 0 ? 180 : p == 1 ? -165 : 165, 0, 0, 0, g));
                }
            }
            g = v.ke(g, 1);
        }
        v.tay = tay;
        long xong = t0 + n * cach + 300;                              // het bai: lat la mo dau, xep lai bai tren tay
        v.themBay(new BmBay(mo, c.nocX, c.nocY, c.boX, c.boY, xong, 420, 18, 0, -5, 1, 0, 2, -1));
        v.themBo(new BmLaBo(mo, 0, 0, 1, -1, xong + 400));
        v.themHieu(new BmHieu(BmHieu.BUI, xong + 400, 600, -1, c.boX, c.boY, 0, v.mau, null));
        v.chiaXong = xong;
        v.mauTu = xong + 400;
        v.ranh = xong + 440;
    }

    private static int place(BmVan v, int g) {
        return BmVe.choCua(g);
    }

    // ------------------------------------------------------------------ xep bai tren tay

    private static void viTri(BmCho c, int n, int[] x, int[] y) {
        int rong = c.tx1 - c.tx0 - 40, nho = c.doc && c.H > 420 ? 15 : 9, hang = n > 1 && rong / (n - 1) < nho && c.doc ? 2 : 1;
        int tren = hang == 2 ? n / 2 : 0;
        for (int h = 0; h < 2; h++) {
            int tu = h == 0 ? 0 : tren, den = h == 0 ? tren : n, m = den - tu;
            if (m <= 0) {
                continue;
            }
            int buoc = m > 1 ? rong * 16 / (m - 1) : 0;
            if (buoc > 36 * 16) {
                buoc = 36 * 16;
            }
            int nua = buoc * (m - 1) / 2, giua = c.W * 8, thap = (c.tx0 + 20) * 16 + nua, cao = (c.tx1 - 20) * 16 - nua;
            int x0 = (giua < thap ? thap : giua > cao ? cao : giua) - nua;       // giua man, tru khi vuong nhan vat / nut mem
            for (int i = 0; i < m; i++) {
                x[tu + i] = (x0 + buoc * i) / 16;
                y[tu + i] = h == 0 ? c.ty - 30 : c.ty;
            }
        }
    }

    /**
     * dat lai bai tren tay: la[] (ma la), duoc[] danh duoc. La da co truot tu cho dang dung ; la moi hien luc hien[i] (dang bay toi).
     * Goi trong vong lap game. tre: cac la danh duoc nhac len lan luot, cach nhau tre ms
     */
    private static void xepTay(BmVan v, BmCho c, int[] la, boolean[] duoc, boolean mo, long[] hien, long t, int dai, int tre) {
        int n = la.length;
        int[] x = new int[n], y = new int[n], thu = new int[n];
        for (int i = 0; i < n; i++) {                                // xep theo mau, so
            int j = i;
            while (j > 0 && BmHinh.hang(la[thu[j - 1]]) > BmHinh.hang(la[i])) {
                thu[j] = thu[j - 1];
                j--;
            }
            thu[j] = i;
        }
        viTri(c, n, x, y);
        BmLaTay[] m = new BmLaTay[n];
        boolean con = false;
        int nang = 0;
        for (int i = 0; i < n; i++) {
            int k = thu[i], id = la[k];
            boolean d = duoc != null && duoc[k], chon = v.chon == id;
            con |= chon;
            int yy = y[i] - (chon ? 18 : d ? 8 : 0);
            BmLaTay cu = v.timTay(id);
            if (cu != null) {
                int cx = cu.x(t), cy = cu.y(t);
                m[i] = new BmLaTay(id, cx, cy, x[i], yy, d ? t + nang++ * tre : t, cx == x[i] && cy == yy ? 1 : dai, cu.hien, d, chon, mo && !d);
            } else {
                m[i] = new BmLaTay(id, x[i], yy, x[i], yy, t, 1, hien == null ? 0 : hien[k], d, chon, mo && !d);
            }
        }
        if (!con) {
            v.chon = -1;
        }
        v.tay = m;
    }

    /** xep lai voi dung bai va trang thai dang co (doi la chon, doi co man) */
    private static void xepLai(BmVan v, BmCho c, long t, int dai) {
        BmLaTay[] a = v.tay;
        int[] la = new int[a.length];
        boolean[] d = new boolean[a.length];
        boolean mo = false;
        for (int i = 0; i < a.length; i++) {
            la[i] = a[i].la;
            d[i] = a[i].duoc;
            mo |= a[i].mo;
        }
        xepTay(v, c, la, d, mo, null, t, dai, 0);
    }

    private static void boKhoiTay(BmVan v, BmCho c, int bo, long t) {
        BmLaTay[] a = v.tay;
        int n = 0;
        int[] la = new int[a.length];
        for (int i = 0; i < a.length; i++) {
            if (a[i].la != bo) {
                la[n++] = a[i].la;
            }
        }
        int[] b = new int[n];
        System.arraycopy(la, 0, b, 0, n);
        v.chon = -1;
        xepTay(v, c, b, null, false, null, t, 260, 0);
    }

    // ------------------------------------------------------------------ nhip: lay goi ra dien lan luot

    public void k() {
        super.k();
        if (!kx.j && !kx.k) {
            BmHinh.napDan(cho().ban);                                // phong cho: moi nhip nap 1 tam hinh
        }
    }

    void nhip() {
        BmVan v = van;
        if (v == null) {
            return;
        }
        BmCho c = cho();
        long t = System.currentTimeMillis();
        if (choTay != c) {                                            // khong so voi cho: e() cua khung chung da tao cho moi truoc roi
            choTay = c;
            f();
            v.bay = new BmBay[0];                                     // la dang bay, hieu ung: toa do cua man cu -> bo
            v.hieu = new BmHieu[0];
            xepLai(v, c, t, 1);
        }
        int lan = 0;
        while (v.hang.size() > 0 && v.ranh <= t + 45 && lan++ < 30) {
            BmTin m = (BmTin) v.hang.elementAt(0);
            v.hang.removeElementAt(0);
            long tu = v.ranh > t ? v.ranh : t;
            try {
                long xong = dien(v, c, m, tu);
                if (v.hang.size() > 6) {                             // nhieu goi don lai (mang nghen, app vua tro lai): dien nhanh
                    xong = tu + (xong - tu) / 4;
                }
                v.ranh = xong;
            } catch (Throwable e) {
                System.out.println("[BaiMau] dien " + m.muc + ": " + e);
                e.printStackTrace();
            }
        }
        v.don(t);
        if (v.chiaXong > 0 && t >= v.chiaXong) {                       // chia xong: xep bai theo mau
            v.chiaXong = 0;
            xepLai(v, c, t, 380);
        }
        if (v.choXac >= 0 && t > v.choLuc + 1600) {                    // may chu khong nhan la vua danh: tra ve tay
            traLa(v, c, t);
        }
        if (v.laMau >= 0) {
            if (v.luot != v.toi || v.timTay(v.laMau) == null) {
                dongHoa(v, c, -1, t);
            } else if (t > v.luotHet - 350) {
                chotMau(v, c, mauNhieu(v, v.laMau), t);              // sap het gio: lay mau minh co nhieu nhat
            }
        }
        if (v.nutHo == 2 && t > v.hoHet + 300) {
            v.nutHo = 0;
        }
        phim(v, t);
        if (v.dong(t)) {
            VeBan.dong(90);
        }
    }

    private void traLa(BmVan v, BmCho c, long t) {
        BmLaBo[] b = v.bo;
        if (b.length > 0 && b[b.length - 1].la == v.choXac) {
            BmLaBo[] m = new BmLaBo[b.length - 1];
            System.arraycopy(b, 0, m, 0, m.length);
            v.bo = m;
        }
        v.choXac = -1;
        if (luotCuoi != null) {
            v.mau = v.mauCu;
            luot(v, c, luotCuoi, t);
        }
    }

    /** nut mem: giua "Danh", phai "Rut" / "Boc N" / "Bo luot" / "Huy" */
    private void phim(BmVan v, long t) {
        if (v.het || kx.l) {
            return;
        }
        String a = null, b = null;
        if (main.a.A != null) {
            b = null;                                                // bang chu (Luat choi) dang mo: "Dong" cua no nam dung cho nut phai -> cat nut cua ban di, khong in chong chu
        } else if (v.laMau >= 0) {
            b = "H\u1ee7y";
        } else if (v.luot == v.toi && v.choXac < 0 && t >= v.luotTu - 150) {
            a = BmVe.coDanhDuoc(v) ? "\u0110\u00e1nh" : null;
            b = v.pha == 1 ? "B\u1ecf l\u01b0\u1ee3t" : v.phat > 0 ? "B\u1ed1c " + v.phat : "R\u00fat";
        }
        if (!bang(a, chuGiua) || (a == null) != (this.ad == null)) {
            chuGiua = a;
            this.ad = a == null ? null : new by(a, NUT_GIUA);
        }
        if (!bang(b, chuPhai) || (b == null) != (this.ae == null)) {
            chuPhai = b;
            this.ae = b == null ? null : new by(b, NUT_PHAI);
        }
    }

    private static boolean bang(String a, String b) {
        return a == null ? b == null : a.equals(b);
    }

    // ------------------------------------------------------------------ dien 1 goi, bat dau luc tu ; tra ve luc xong

    private long dien(BmVan v, BmCho c, BmTin m, long tu) {
        int[] a = m.a;
        switch (m.muc) {
            case 1:
                return dienDanh(v, c, a, tu);
            case 2:
                return dienRut(v, c, a, m.la, tu);
            case 3:
                luot(v, c, m, tu);
                return tu;
            case 4:
                if (a[1] == 1) {
                    v.ho[a[0]] = 1;
                    if (a[0] != v.toi || tu > bamHo + 2500) {
                        v.themHieu(new BmHieu(BmHieu.HO, tu, 1300, a[0], 0, 0, 0, 0, null));
                    }
                    return tu;
                }
                v.ho[a[0]] = 0;
                v.boHieu(BmHieu.HO, a[0]);                           // bam HO tre, may chu khong tinh: thoi hien "HO!"
                v.themHieu(new BmHieu(BmHieu.QUEN, tu, 1700, a[0], 0, 0, 0, 0, "Qu\u00ean h\u00f4!"));
                return tu + 300;
            case 5: {
                int g = a[0], p = place(v, g), n = a[1] < 8 ? a[1] : 8;
                for (int i = 0; i < n; i++) {
                    v.themBay(new BmBay(-1, c.qx[p], c.qy[p], c.nocX, c.nocY, tu + i * 45, 380, 20, 170, 0, 0, 0, 0, -1));
                }
                v.soLa[g] = 0;
                v.bit &= ~(1 << g);
                v.themHieu(new BmHieu(BmHieu.CHU, tu, 2200, -1, 0, 0, 0, 0x6B4AA8, (v.ten[g].length() > 0 ? v.ten[g] : "C\u00f3 ng\u01b0\u1eddi") + " r\u1eddi b\u00e0n, m\u1ea5t " + VeBan.gon(a[2])));
                return tu + 350;
            }
            case 51:
                dienKet(v, c, m, tu);
                return tu;
            default:
                return tu;
        }
    }

    private long dienDanh(BmVan v, BmCho c, int[] a, long tu) {
        int g = a[0], la = a[1], mau = a[2] & 3, co = a[3], cam = a[4], bi = a[5], phat = a[6];
        long dap;
        if (la > 107) {
            return tu;
        }
        if (g == v.toi && v.choXac == la) {                            // da tu dien luc bam
            v.choXac = -1;
            dap = v.choLuc + BAY;
        } else {
            v.choXac = -1;
            dap = tu + BAY;
            if (g == v.toi) {
                BmLaTay l = v.timTay(la);
                toiBan(v, c, la, mau, l == null ? c.nocX : l.x(tu), l == null ? c.ty : l.y(tu), tu, 2, 0);
                boKhoiTay(v, c, la, tu);
            } else {
                int p = place(v, g);
                toiBan(v, c, la, mau, c.qx[p], c.qy[p], tu, 1, p == 0 ? 170 : p == 1 ? -80 : 80);
            }
            doiMau(v, c, la, mau, dap);
        }
        v.soLa[g] = a[7];
        v.ho[g] = 0;
        v.phat = phat;
        v.bi = bi;
        if ((co & 1) != 0) {
            int d = v.vong.d1;
            v.vong = new BmVong(v.vong.pha(dap), d, -d, dap);
            v.themHieu(new BmHieu(BmHieu.DAO, dap, 950, -1, c.boX, c.boY, d > 0 ? 1 : -1, mau, null));
        }
        long xong = dap;
        if (cam >= 0) {
            v.themHieu(new BmHieu(BmHieu.KHOA, dap + ((co & 1) != 0 ? 250 : 0), 1150, cam, 0, 0, 0, 0, null));
            v.themHieu(new BmHieu(BmHieu.RUNG, dap + 280, 300, cam, 0, 0, 0, 0, null));
            xong = dap + 380;
        } else if ((co & 1) != 0) {
            xong = dap + 340;
        }
        if (bi >= 0) {
            v.themHieu(new BmHieu(BmHieu.CONG, dap, 1000, bi, c.boX, c.boY - 20, phat, 0, null));
            v.themHieu(new BmHieu(BmHieu.RUNG, dap + 370, 260, bi, 0, 0, 0, 0, null));
            xong = dap + 280;
        }
        return xong;
    }

    /** la bay toi ban, nam nghieng ngau nhien */
    private static void toiBan(BmVan v, BmCho c, int la, int mau, int x, int y, long t0, int lat, int g0) {
        int cu = v.bo.length > 0 ? v.bo[v.bo.length - 1].goc : 1, goc = cu + 1 + VeBan.ngau(3) & 3;
        int dx = VeBan.ngau(7) - 3, dy = VeBan.ngau(5) - 2;
        v.themBay(new BmBay(la, x, y, c.boX + dx, c.boY + dy, t0, BAY, lat == 2 ? 20 : 26, g0, GOC[goc], lat, 1, 2, -1));
        v.themBo(new BmLaBo(la, dx, dy, goc, BmHinh.so(la) >= 13 ? mau : -1, t0 + BAY - 18));
    }

    private static void doiMau(BmVan v, BmCho c, int la, int mau, long dap) {
        v.themHieu(new BmHieu(BmHieu.BUI, dap - 10, 560, -1, c.boX, c.boY, VeBan.ngau(30), mau, null));
        if (mau != v.mau || BmHinh.so(la) >= 13) {
            v.themHieu(new BmHieu(BmHieu.SONG, dap, 640, -1, c.cx, c.cy, 0, mau, null));
        }
        v.mauCu = v.mau;
        v.mau = mau;
        v.mauTu = dap;
    }

    private long dienRut(BmVan v, BmCho c, int[] a, int[] la, long tu) {
        int g = a[0], vi = a[1], n = a[2], p = place(v, g);
        if (n <= 0) {
            v.themHieu(new BmHieu(BmHieu.CHU, tu, 1500, -1, 0, 0, 0, 0x6B4AA8, "H\u1ebft b\u00e0i \u0111\u1ec3 r\u00fat"));
            return tu + 300;
        }
        int cach = n > 1 ? 1500 / (n - 1) : 0;
        if (cach > 95) {
            cach = 95;
        }
        if (vi == 1 || vi == 2) {
            v.themHieu(new BmHieu(BmHieu.RUNG, tu + 260, 200 + cach * n, g, 0, 0, 0, 0, null));
        }
        v.soLa[g] += n;
        v.noc = v.noc > n ? v.noc - n : 0;
        v.ho[g] = 0;
        v.bi = -1;
        v.xinToi = 0;
        if (g == v.toi && la.length == n) {
            BmLaTay[] cu = v.tay;
            int[] m = new int[cu.length + n];
            long[] hien = new long[cu.length + n];
            for (int i = 0; i < cu.length; i++) {
                m[i] = cu[i].la;
            }
            for (int i = 0; i < n; i++) {
                m[cu.length + i] = la[i];
                hien[cu.length + i] = tu + i * cach + 400;
            }
            xepTay(v, c, m, null, false, hien, tu, 300, 0);
            for (int i = 0; i < n; i++) {
                BmLaTay l = v.timTay(la[i]);
                v.themBay(new BmBay(la[i], c.nocX, c.nocY, l.x1, l.y1, tu + i * cach, 410, 18, 0, 180, 1, 0, 1, g));
            }
        } else {
            for (int i = 0; i < n; i++) {
                v.themBay(new BmBay(-1, c.nocX, c.nocY, c.qx[p], c.qy[p] + 2, tu + i * cach, 380, 18, 0, p == 0 ? 180 : p == 1 ? -165 : 165, 0, 0, 0, g));
            }
        }
        return tu + 360 + cach * (n - 1);
    }

    /** goi LUOT: toan bo trang thai that */
    private void luot(BmVan v, BmCho c, BmTin m, long tu) {
        int[] a = m.a;
        luotCuoi = m;
        if (v.choXac >= 0) {
            boolean con = false;
            for (int i = 0; i < m.la.length; i++) {
                con |= (m.la[i] & 127) == v.choXac;
            }
            if (con && a[0] == v.choSo && tu < v.choLuc + 1500) {
                return;                                              // may chu chua xu ly la vua danh: cho
            }
            v.choXac = -1;
        }
        boolean moi = a[0] != v.soLuot || a[1] != v.luot || a[2] != v.pha;
        v.soLuot = a[0];
        v.pha = a[2];
        v.giayLuot = a[4];
        v.luotTu = m.luc + a[3];
        v.luotHet = v.luotTu + a[4] * 1000;
        if (a[5] != v.mau) {
            v.mauCu = v.mau;
            v.mau = a[5];
            v.mauTu = tu;
        }
        v.chieu = a[6];
        if (v.vong.d1 != a[6]) {
            v.vong = new BmVong(v.vong.pha(tu), v.vong.d1, a[6], tu);
        }
        v.phat = a[7];
        v.bi = a[7] > 0 ? a[1] : -1;
        v.loaiPhat = a[8];
        v.noc = a[9];
        for (int i = 0; i < 4; i++) {
            v.soLa[i] = a[10 + i];
            v.ho[i] = a[14 + i];
        }
        v.vanHet = m.luc + a[18];
        khopBo(v, a[22], a[5], tu);
        v.laRut = a[21];
        if (moi && a[1] != v.luotCu && v.luotCu >= 0 && nguoi(v.luotCu) != null && nguoi(a[1]) != null) {
            v.themHieu(new BmHieu(BmHieu.THEM, tu, 420, v.luotCu, 0, 0, a[1], a[5], null));
        }
        v.luotCu = a[1];
        v.luot = a[1];
        this.n = nguoi(a[1]) == null ? -1 : nguoi(a[1]).w;
        int n = m.la.length;
        int[] la = new int[n];
        boolean[] d = new boolean[n];
        boolean toi = a[1] == v.toi;
        for (int i = 0; i < n; i++) {
            la[i] = m.la[i] & 127;
            d[i] = (m.la[i] & 128) != 0;
        }
        if (toi) {
            v.xinToi = 0;                                            // may chu da tra loi (ca khi khong nhan lenh)
        }
        if (toi && moi) {
            if (a[2] == 1 && a[21] >= 0) {
                v.chon = a[21];                                      // la vua rut danh duoc: nhac san len
            }
            boolean duoc = false;
            for (int i = 0; i < n; i++) {
                duoc |= d[i];
            }
            v.nhac = a[2] == 1 ? "L\u00e1 v\u1eeba r\u00fat \u0111\u00e1nh \u0111\u01b0\u1ee3c!" : a[7] > 0 ? (duoc ? "\u0110\u1ee1 +" + a[7] + " ho\u1eb7c b\u1ed1c " + a[7] + " l\u00e1" : null)
                    : !duoc ? "Kh\u00f4ng c\u00f3 l\u00e1 h\u1ee3p, r\u00fat b\u00e0i nh\u00e9" : soLuotToi++ >= 2 ? null
                    : coCham() ? "Ch\u1ea1m l\u00e1 s\u00e1ng 2 l\u1ea7n \u0111\u1ec3 \u0111\u00e1nh" : "Tr\u00e1i, ph\u1ea3i: ch\u1ecdn l\u00e1. Gi\u1eefa: \u0111\u00e1nh";
        }
        xepTay(v, c, la, d, toi, null, tu, 240, toi && moi ? n > 12 ? 20 : 34 : 0);
        if (a[19] == 0) {
            v.nutHo = 0;
        } else if (!v.daBam || tu > bamHo + 1200) {
            if (v.nutHo == 0) {
                v.hoTu = tu;
            }
            v.nutHo = a[19];
            v.hoHet = m.luc + a[20];
        }
        v.daBam = v.daBam && tu <= bamHo + 1200;
    }

    /** la tren cung theo may chu ; lech (goi bi bo qua) thi dat lai cho dung */
    private static void khopBo(BmVan v, int la, int mau, long t) {
        if (la > 107 || (v.bo.length > 0 && v.bo[v.bo.length - 1].la == la)) {
            return;
        }
        v.themBo(new BmLaBo(la, 0, 0, VeBan.ngau(4), BmHinh.so(la) >= 13 ? mau : -1, t));
    }

    private void dienKet(BmVan v, BmCho c, BmTin m, long tu) {
        int[] a = m.a;
        for (int g = 0; g < 4; g++) {
            v.diem[g] = a[3 + g * 3];
            v.tien[g] = a[4 + g * 3];
            v.con[g] = a[2 + g * 3] != 0 ? m.bai[g] : null;
        }
        v.thang = a[0];
        v.lyDo = a[1];
        v.luot = -1;
        v.nutHo = 0;
        v.laMau = -1;
        v.chon = -1;
        v.choXac = -1;
        if (v.con[v.toi] != null) {
            xepTay(v, c, v.con[v.toi], null, false, null, tu, 260, 0);
        }
        v.hetLuc = tu;
        v.het = true;
    }

    // ------------------------------------------------------------------ nguoi choi bam

    public void a(int cmd, int e) {
        BmVan v = van;
        if (v == null || (cmd != NUT_GIUA && cmd != NUT_PHAI)) {
            super.a(cmd, e);
            return;
        }
        long t = System.currentTimeMillis();
        BmCho c = cho();
        if (cmd == NUT_PHAI) {
            if (v.laMau >= 0) {
                dongHoa(v, c, -1, t);
            } else {
                rut(v, t);
            }
        } else if (v.chon >= 0) {
            danh(v, c, v.chon, -1, t);
        } else {
            doiChon(v, c, 1, t);
        }
    }

    /** rut 1 la / boc het phat / giu la vua rut */
    private void rut(BmVan v, long t) {
        if (v.luot != v.toi || v.choXac >= 0 || t < v.xinToi || v.het || (v.pha == 1 && t < v.luotTu + 350)) {
            return;                                                  // pha 1: cham doi nut "Rut" -> lan 2 khong duoc thanh "Bo luot" luc chua kip nhin la vua rut
        }
        v.xinToi = t + 1500;
        VeBan.gui(v.pha == 1 ? 3 : 2, v.soLuot);
    }

    private void ho(BmVan v, long t) {
        v.daBam = true;
        bamHo = t;
        hoSo = v.soLuot;
        v.themHieu(new BmHieu(BmHieu.HO, t, 1300, v.toi, 0, 0, 0, 0, null));
        VeBan.gui(4, v.soLuot);
    }

    private void danh(BmVan v, BmCho c, int la, int mau, long t) {
        BmLaTay l = v.timTay(la);
        if (l == null || v.het) {
            return;
        }
        if (v.luot != v.toi || v.choXac >= 0 || t < v.xinToi || t < v.luotTu - 400 || !l.duoc) {     // t < xinToi: vua bam Rut, may chu chua tra loi -> khong cho la bay ra roi lai bay ve
            v.laLac = la;
            v.lacLuc = t;
            if (v.luot == v.toi && !l.duoc) {
                String s = v.pha == 1 ? "Ch\u1ec9 \u0111\u00e1nh \u0111\u01b0\u1ee3c l\u00e1 v\u1eeba r\u00fat" : v.phat > 0 ? "C\u1ea7n " + (v.loaiPhat == 12 ? "+2 ho\u1eb7c +4" : "l\u00e1 +4") + ", kh\u00f4ng th\u00ec b\u1ed1c " + v.phat
                        : "C\u1ea7n l\u00e1 " + TEN_MAU[v.mau & 3] + cungLoai(v);
                v.themHieu(new BmHieu(BmHieu.CHU, t, 1400, -1, 0, 0, 0, 0x6B4AA8, s));
            }
            return;
        }
        if (BmHinh.so(la) >= 13 && mau < 0) {
            if (v.tay.length > 1) {
                v.laMau = la;
                v.mauMo = t;
                return;
            }
            mau = v.mau & 3;                                         // la cuoi cung: danh la thang, khoi bat chon mau
        }
        jr m = VeBan.moi(1);
        try {
            DataOutputStream o = m.c();
            o.writeInt(v.soLuot);
            o.writeByte(la);
            o.writeByte(mau < 0 ? 0 : mau);
        } catch (Throwable e) {
        }
        VeBan.gui(m);
        int mm = BmHinh.so(la) >= 13 ? mau : BmHinh.mau(la);
        v.choXac = la;
        v.choLuc = t;
        v.choSo = v.soLuot;
        toiBan(v, c, la, mm, l.x(t), l.y(t), t, 2, 0);
        doiMau(v, c, la, mm, t + BAY);
        boKhoiTay(v, c, la, t);
        v.soLa[v.toi]--;
        v.luot = -1;
        if (v.coHo && v.soLa[v.toi] == 1 && hoSo != v.soLuot) {
            if (v.nutHo == 0) {
                v.hoTu = t + 120;
            }
            v.nutHo = 2;
            v.daBam = false;
            v.hoHet = t + BAY + v.giayHo * 1000;
        } else if (v.soLa[v.toi] != 1) {
            v.nutHo = 0;
        }
    }

    /** " hoac cung so" / " hoac cung hinh" theo la tren cung */
    private static String cungLoai(BmVan v) {
        int s = v.bo.length == 0 ? 13 : BmHinh.so(v.bo[v.bo.length - 1].la);
        return s > 12 ? "" : s > 9 ? " ho\u1eb7c c\u00f9ng h\u00ecnh" : " ho\u1eb7c c\u00f9ng s\u1ed1";
    }

    private static int mauNhieu(BmVan v, int bo) {
        int[] d = new int[4];
        BmLaTay[] a = v.tay;
        for (int i = 0; i < a.length; i++) {
            int m = BmHinh.mau(a[i].la);
            if (a[i].la != bo && m < 4) {
                d[m]++;
            }
        }
        int tot = 0;
        for (int i = 1; i < 4; i++) {
            if (d[i] > d[tot]) {
                tot = i;
            }
        }
        return tot;
    }

    /** phim 4 / 6: chon la ke tiep (toi luot minh thi nhay giua cac la danh duoc) */
    private void doiChon(BmVan v, BmCho c, int d, long t) {
        BmLaTay[] a = v.tay;
        int n = a.length;
        if (n == 0) {
            return;
        }
        int i = -1;
        for (int k = 0; k < n; k++) {
            if (a[k].la == v.chon) {
                i = k;
            }
        }
        if (i < 0) {
            i = d > 0 ? n - 1 : 0;
        }
        boolean loc = v.luot == v.toi && BmVe.coDanhDuoc(v);
        for (int k = 1; k <= n; k++) {
            int j = ((i + d * k) % n + n) % n;
            if (!loc || a[j].duoc) {
                chon(v, c, a[j].la, t);
                return;
            }
        }
    }

    private static void chon(BmVan v, BmCho c, int la, long t) {
        if (v.chon != la) {
            v.chon = la;
            xepLai(v, c, t, 130);
        }
    }

    /** may co man cham ? (may Java chi co phim thi loi nhac phai noi phim) */
    static boolean coCham() {
        try {
            return main.a.a.hasPointerEvents();
        } catch (Throwable e) {
            return true;
        }
    }

    /** la duoi ngon tay: xet dung hinh la truoc, khong trung la nao moi noi rong them vai diem (mep la hang duoi khong cuop cham cua hang tren) */
    private static int laTai(BmVan v, long t, int x, int y) {
        BmLaTay[] a = v.tay;
        for (int r = 0; r < 2; r++) {
            for (int i = a.length - 1; i >= 0; i--) {
                int xx = a[i].x(t), yy = a[i].y(t);
                if (t >= a[i].hien && x >= xx - 20 - r && x < xx + 20 + r && y >= yy - 28 - 6 * r && y < yy + 28 + 10 * r) {
                    return a[i].la;
                }
            }
        }
        return -1;
    }

    void dieuKhien() {
        BmVan v = van;
        if (v == null || v.het || kx.l) {
            return;
        }
        BmCho c = cho();
        long t = System.currentTimeMillis();
        if (v.laMau >= 0) {
            chonMau(v, c, t);
            return;
        }
        if (v.nutHo > 0 && !v.daBam && t >= v.hoTu) {
            int r = c.hoR + 4;
            if (VeBan.bam(c.hoX - r, c.hoY - r, 2 * r, 2 * r) || main.a.a(2)) {
                ho(v, t);
                return;
            }
        }
        if (main.a.a(4)) {
            doiChon(v, c, -1, t);
        }
        if (main.a.a(6)) {
            doiChon(v, c, 1, t);
        }
        if (v.luot == v.toi && v.pha == 0 && VeBan.bam(c.nocX - 26, c.nocY - 36, 52, 76)) {
            rut(v, t);
            return;
        }
        if (main.a.g) {                                              // vua cham
            int la = laTai(v, t, main.a.j, main.a.k);
            cham = la >= 0;
            chamLa = la;
            daChon = la >= 0 && la == v.chon;
            if (la >= 0) {
                chon(v, c, la, t);
            } else if (v.chon >= 0 && main.a.k < c.ty - 50 && v.pha == 0) {
                v.chon = -1;
                xepLai(v, c, t, 160);
            }
        }
        if (!cham) {
            return;
        }
        int dx = main.a.h - main.a.j, dy = main.a.i - main.a.k;
        if (main.a.e && !main.a.g && (dx > 8 || dx < -8) && dy > -22) {      // ria ngon tay ngang bai: chon la duoi ngon
            BmLaTay l = v.timTay(chamLa);
            int la = laTai(v, t, main.a.h, l != null && l.y1 < c.ty - 24 ? c.ty - 54 : c.ty);       // bai 2 hang: ria o hang nao thi chon trong hang do
            if (la >= 0 && la != v.chon) {
                chon(v, c, la, t);
                daChon = false;
                chamLa = la;
            }
        }
        if (main.a.f) {
            cham = false;
            main.a.f = false;
            main.a.g = false;
            boolean hat = dy < -24 && dy < -(dx < 0 ? -dx : dx);             // hat len
            if (v.chon >= 0 && (hat || (daChon && chamLa == v.chon && dx < 14 && dx > -14))) {
                danh(v, c, v.chon, -1, t);
            }
        }
    }

    private void chonMau(BmVan v, BmCho c, long t) {
        int m = -1;
        if (t < v.mauMo + 200) {
            main.a.f = false;
            return;
        }
        if (main.a.a(2)) {
            m = 0;
        } else if (main.a.a(6)) {
            m = 1;
        } else if (main.a.a(8)) {
            m = 2;
        } else if (main.a.a(4)) {
            m = 3;
        }
        for (int k = 0; k < 4 && m < 0; k++) {
            if (VeBan.bam(BmVe.canhX(c, k) - 27, BmVe.canhY(c, k) - 27, 54, 54)) {
                m = k;
            }
        }
        if (m >= 0) {
            chotMau(v, c, m, t);
        }
    }

    /** da chon mau m: canh hoa do chui vao la bai, la bai tu giua hoa bay sang chong bai */
    private void chotMau(BmVan v, BmCho c, int m, long t) {
        int la = v.laMau;
        dongHoa(v, c, m, t);
        danh(v, c, la, m, t);
    }

    /** hoa khep lai ; la Doi mau o giua hoa: tu do bay ve tay (danh() se lay no bay tiep tu cho nay) */
    private static void dongHoa(BmVan v, BmCho c, int m, long t) {
        v.themHieu(new BmHieu(BmHieu.HOA, t, 260, -1, 0, 0, m, 0, null));
        BmLaTay[] a = v.tay, b = new BmLaTay[a.length];
        for (int i = 0; i < a.length; i++) {
            BmLaTay l = a[i];
            b[i] = l.la != v.laMau ? l : new BmLaTay(l.la, BmVe.hoaX(v, c, l, t), BmVe.hoaY(v, c, l, t), l.x1, l.y1, t, 260, l.hien, l.duoc, l.chon, l.mo);
        }
        v.tay = b;
        v.laMau = -1;
    }

    // ------------------------------------------------------------------ ve

    void veBan(Graphics g) {
        BmVan v = van;
        BmCho c = cho;
        if (v != null && c != null) {
            BmVe.nen(g, v, c, System.currentTimeMillis());
        }
    }

    void veNguoi(Graphics g) {
        BmVan v = van;
        if (v == null) {
            super.veNguoi(g);
            BmHinh.danhThuc(g);
            return;
        }
        long t = System.currentTimeMillis();
        for (int i = 0; i < kx.H; i++) {
            hn h = nguoi(i);
            if (h != null) {
                h.a(g, h.aw + rung(v, i, t), h.ax, false);
            }
        }
        for (int i = 0; i < kx.H; i++) {
            hn h = nguoi(i);
            if (h != null) {
                h.a(g, giua(h.aw, h.aG / 2 + 8), h.ax);
            }
        }
    }

    /** tien duoi chan nguoi ngoi ghe i: ve sau quat bai de khong bi che */
    static void veTien(Graphics g, int i) {
        hn h = nguoi(i);
        if (h != null) {
            String s = main.a.b(h.c());
            main.a.Q.a(g, s, giua(h.aw, main.a.Q.a(s) / 2 + 2), h.ax + 4, 2);
        }
    }

    private static int rung(BmVan v, int i, long t) {
        BmHieu[] a = v.hieu;
        for (int k = 0; k < a.length; k++) {
            if (a[k].loai == BmHieu.RUNG && a[k].ghe == i && t >= a[k].t0) {
                return VeBan.sin((int) ((t - a[k].t0) * 5)) * 3 / 1024;
            }
        }
        return 0;
    }

    void veVan(Graphics g) {
        BmVan v = van;
        BmCho c = cho;
        if (v != null && c != null) {
            BmVe.tren(g, v, c, System.currentTimeMillis());
        }
    }
}
