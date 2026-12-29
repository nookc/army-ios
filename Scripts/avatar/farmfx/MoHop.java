import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.InputStream;
import java.util.Random;
import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Command;
import javax.microedition.lcdui.CommandListener;
import javax.microedition.lcdui.Display;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;
import javax.microedition.lcdui.TextBox;
import javax.microedition.lcdui.TextField;
import javax.microedition.media.Manager;
import javax.microedition.media.Player;

/**
 * Ban 76 (quan tri 27/12 17:12 + 17:17, kem video): MO HOP. Man rieng (Canvas rieng nhu ban Tai xiu): xem hop -> bam Mo -> nap hop bat len -> day the chay ngang,
 * vach dung giua, cham dan roi dung -> the trung phong to, hien mon that to voi ten o tren. Mon vang luc chay chi hien huy chuong "?".
 * 27/12 19:48 ("khi mo hop no quay quay tren dau nhu video nha"): day the chay o PHIA TREN man, duoi no la nhan vat cua nguoi choi dung canh hop dang mo nap ;
 * nguoi cung khu thay dai nho quay tren dau nhan vat (MhTren).
 * 27/12 20:01: khong hien % (may chu khong gui). 20:02: qua xu / luong / do quay so co han (ma mon am). 20:04: day the dung 6 the, can giua, the khong to hon.
 * 20:07: cong tac tu xoa do co han. 20:57: nhap so luong mo 1 luot (C_NHIEU -> S_NHIEU, ra bang tong ket) hoac tu mo tung hop toi khi bam Dung, het tien, day ruong.
 * May chu (avatar.play.HopVip) tru tien + quyet dinh mon ngay khi nhan C_MO ; app chi chay hinh, thoat giua chung mon van da o Ruong do.
 * Kenh 119: S_MAN 120, C_MO / S_KQ 121, S_LOI 122, C_LAI 123.
 * Ban 79: thanh tich luong o dau man + man tu chon do cua moc (MhMoc).
 */
public final class MoHop extends Canvas implements Runnable, CommandListener {
    static final int S_MAN = 120, C_MO = 121, S_KQ = 121, S_LOI = 122, C_LAI = 123, C_TU = 125, C_NHIEU = 126, S_NHIEU = 127;
    /** ma mon am: xu, luong, "do quay so co han" */
    static final int QUA_XU = -1, QUA_LUONG = -2, QUA_DO = -3;
    static final String[] TEN = {"", "Xanh", "Tím", "Cam", "Đỏ", "Vàng"};
    /** mau chu (0x49: app nhuom chu trang), mau tia sang o man hien */
    static final int[] CHU = {0, 0x86B8FF, 0xC9A4FF, 0xFFB061, 0xFF7F78, 0xFFDC5A}, TOI = {0, 0x0E1B30, 0x1B1033, 0x2B180A, 0x2E0B11, 0x2A2106}, TIA = {0, 0x3E78D8, 0x8A54E6, 0xE88A2C, 0xE63C48, 0xF2C43A};
    static final int N = 64, O = 46, SO_THE = 6;
    /** the cua day chay: man ngang rong 84 x 96 ; man doc va man hep nho lai cho vua 6 the */
    private int CW = 84, CH = 96, KHE = 5;
    /** ms: bat nap, chay, dung lai, phong to */
    static final int T_NAP = 900, T_CHAY = 6400, T_DUNG = 420, T_TO = 420;
    static final int XEM = 0, CHO = 1, NAP = 2, CHAY = 3, HIEN = 4, BANG = 5, MOC = 6;
    /** moi luot mo toi da bao nhieu hop: may chu bao (lan 307, admin dat tren web) ; may chu cu: 1.000 */
    static int moToiDa = 1000;
    static final int DAI = 0x12161E;

    static MoHop inst;

    static final class Hop {
        int id, kieu, loaiTien;
        String ten;
        long gia;
        int[] tl = new int[6], item, mau, sl, han, phan;
        boolean[] co;
    }

    /** 1 the cua day chay, ghep san (nen + hinh mon) */
    private static final class The {
        int item, mau, sl;
        Image im;
        boolean du;
    }

    private Displayable prev;
    private volatile boolean chay;
    volatile Hop[] hop = new Hop[0];
    int chon;
    long xu, luong;
    boolean hienTl, tuXoa;
    volatile int tt = XEM;
    private volatile long luc;
    private The[] day;               // N the (the giong nhau dung chung)
    private int trung, lech;         // the trung, lech trong the (1/256 diem)
    private int kqItem, kqMau, kqSl, kqHan;
    private boolean kqBo;            // do co han, da tu xoa
    private int kqDoi;               // ban 78: da co vinh vien, doi ra chung nay luong
    private String bao = "";
    private long baoDen, choLuc, moLuc;
    private int cuon, cuonMax, qua = -1;
    private int W, H, leT, leP, leD, theTruoc = -1;
    private boolean ngang;
    private final int[] rDong = new int[4], rLoa = new int[4], rMo = new int[4], rTruoc = new int[4], rSau = new int[4], rLuoi = new int[4], rLai = new int[4], rXong = new int[4], rBo = new int[4], rTu = new int[4];
    private int px, py, cuon0, bangCuon0;
    private boolean keo, giu;
    private int xemO = -1;
    private final int[] rTru = new int[4], rSo = new int[4], rCong = new int[4], rAuto = new int[4], rBang = new int[4];
    /** so hop mo 1 luot (o nhap) ; ms day the chay cua luot nay (tu mo thi chay nhanh) */
    private int soMo = 1, tChay = T_CHAY;
    /** tu mo tung hop: dang chay, da bam Dung, da mo may hop, mo den may hop thi thoi (0 = khong gioi han) */
    private boolean tuMo, tuDung;
    private int tuDem, tuHet;
    /** bang tong ket: moi dong {mon, mau, so nhan duoc, han, tu xoa, so lan} */
    private java.util.Vector gom = new java.util.Vector();
    private boolean nhieu;           // luot nay mo nhieu hop: hien mon xin nhat roi ra bang
    private int bangSo, bangCuon, bangMax, bangXem = -1;
    private String bangDung = "";
    /** o nhap so hop: ban phim so cua dien thoai (TextBox NUMERIC) ; null = dang khong nhap */
    private TextBox oNhap;
    private Command cXong;
    private final Random rd = new Random();
    /** ban 79: thanh tich luong ; nhanMoc: man hien dang khoe mon vua chon o moc */
    final MhMoc moc = new MhMoc(this);
    private boolean nhanMoc;
    /** chieu cao dai thanh tich (0 = khong co) */
    private int MC;

    private MoHop() {
    }

    // ------------------------------------------------------------------ mang

    static void gui(int sub, byte[] them) {
        try {
            jr m = new jr((byte) 119);
            DataOutputStream d = m.c();
            d.writeByte(sub);
            if (them != null) {
                d.write(them);
            }
            kt.a().a(m);
        } catch (Throwable t) {
        }
    }

    /** TuDong.tin (luong mang) */
    static void tin(int sub, DataInputStream d) throws Exception {
        if (sub == S_MAN) {
            int co = d.readByte();
            boolean tl = (co & 1) != 0;
            long x = d.readLong(), l = d.readLong();
            Hop[] h = new Hop[d.readByte()];
            for (int i = 0; i < h.length; i++) {
                Hop a = h[i] = new Hop();
                a.id = d.readInt();
                a.ten = d.readUTF();
                a.kieu = d.readByte();
                a.loaiTien = d.readByte();
                a.gia = d.readLong();
                for (int m = 1; m <= 5; m++) {
                    a.tl[m] = d.readInt();
                }
                int n = d.readShort();
                a.item = new int[n];
                a.mau = new int[n];
                a.sl = new int[n];
                a.han = new int[n];
                a.phan = new int[n];
                for (int k = 0; k < n; k++) {
                    a.item[k] = d.readInt();
                    a.mau[k] = d.readByte();
                    a.sl[k] = d.readInt();
                    a.han[k] = d.readShort();
                    a.phan[k] = d.readInt();
                }
            }
            int toi = d.available() >= 4 ? d.readInt() : 0;
            moToiDa = toi > 0 ? toi : 1000;
            if (h.length == 0) {
                return;
            }
            MoHop g = inst;
            if (g == null) {
                g = new MoHop();
            } else if (g.tt != XEM && g.tt != CHO && g.tt != BANG && g.tt != MOC) {
                g.xu = x;                        // dang chay hinh: chi lay so du, hop de lan sau
                g.luong = l;
                return;
            }
            int nhan = g.moc.doc(d);
            int id = g.hop.length > g.chon ? g.hop[g.chon].id : -1, c = 0;
            for (int i = 0; i < h.length; i++) {
                if (h[i].id == id) {
                    c = i;
                }
            }
            g.hop = h;
            g.chon = c;
            g.cuon = 0;
            g.xemO = -1;
            g.xu = x;
            g.luong = l;
            g.hienTl = tl;
            g.tuXoa = (co & 2) != 0;
            g.soMo = Math.min(g.soMo, moToiDa);
            if (g.tt == MOC && g.moc.n == 0) {
                g.tt = XEM;
            }
            if (nhan > 0 && g.tt == MOC) {
                if (nhan == 2) {
                    g.quayRuong();
                } else {
                    g.hienMoc();
                }
            }
            if (inst == null) {
                g.mo();
            }
            return;
        }
        MoHop g = inst;
        if (g == null) {
            return;
        }
        if (sub == S_KQ) {
            int id = d.readInt(), item = d.readInt(), mau = d.readByte(), sl = d.readInt(), han = d.readShort();
            int co = d.readByte(), doi = co == 2 ? d.readInt() : 0;         // ban 78: 2 = da co vinh vien, doi ra luong
            boolean bo = co == 1;
            int n = d.readByte();
            int[][] m = new int[n][3];
            for (int i = 0; i < n; i++) {
                m[i][0] = d.readInt();
                m[i][1] = d.readByte();
                m[i][2] = d.readInt();
            }
            g.xu = d.readLong();
            g.luong = d.readLong();
            g.moc.docTich(d);
            if (g.tuMo) {
                g.gomVao(item, mau, sl, han, bo, 1, doi);
            }
            g.nhieu = false;
            g.ketQua(id, item, mau, sl, han, bo, doi, m);
        } else if (sub == S_NHIEU) {
            int id = d.readInt(), so = d.readInt();
            String dung = d.readUTF();
            int n = d.readShort();
            java.util.Vector v = new java.util.Vector();
            for (int i = 0; i < n; i++) {
                int item = d.readInt(), mau = d.readByte(), sl = d.readInt(), han = d.readShort(), co = d.readByte(), doi = co == 2 ? d.readInt() : 0, lan = d.readInt();
                v.addElement(new int[]{item, mau, sl, han, co == 1 ? 1 : 0, lan, doi});
            }
            int c = d.readByte();
            int[][] m = new int[c][3];
            for (int i = 0; i < c; i++) {
                m[i][0] = d.readInt();
                m[i][1] = d.readByte();
                m[i][2] = d.readInt();
            }
            g.xu = d.readLong();
            g.luong = d.readLong();
            g.moc.docTich(d);
            if (n > 0) {
                int[] a = (int[]) v.elementAt(0);
                g.gom = v;
                g.bangSo = so;
                g.bangDung = dung;
                g.nhieu = true;
                g.ketQua(id, a[0], a[1], a[2] / Math.max(1, a[5]), a[3], a[4] != 0, a[6] / Math.max(1, a[5]), m);
            }
        } else if (sub == S_LOI) {
            String s = d.readUTF();
            d.readByte();
            g.xu = d.readLong();
            g.luong = d.readLong();
            if (g.tuMo) {                                    // dang tu mo ma het tien / day ruong: ra bang tong ket
                g.tuMo = false;
                if (g.tuDem > 0) {
                    g.raBang(g.tuDem, s);
                    return;
                }
            }
            if (g.tt == CHO) {
                g.tt = XEM;
            }
            g.moc.dang = false;
            g.bao(s);
        }
    }

    private void mo() {
        try {
            setFullScreenMode(true);
            Display dp = Display.getDisplay(main.GameMidlet.h);
            prev = dp.getCurrent();
            docLe();
            moLuc = System.currentTimeMillis();
            chay = true;
            inst = this;
            dp.setCurrent(this);
            new Thread(this).start();
        } catch (Throwable t) {
            chay = false;
            inst = null;
        }
    }

    private void docLe() {
        try {
            String le = System.getProperty("j2n.le");               // "trai,phai,duoi,..." (chi app)
            if (le != null && le.length() > 0) {
                int a = le.indexOf(','), b = le.indexOf(',', a + 1), c = le.indexOf(',', b + 1);
                leT = Integer.parseInt(le.substring(0, a));
                leP = Integer.parseInt(le.substring(a + 1, b));
                leD = Integer.parseInt(c < 0 ? le.substring(b + 1) : le.substring(b + 1, c));
            }
        } catch (Throwable e) {
        }
    }

    void dong() {
        if (!chay) {
            return;
        }
        chay = false;
        if (inst == this) {
            inst = null;
        }
        try {
            Display dp = Display.getDisplay(main.GameMidlet.h);
            dp.setCurrent(prev != null && prev != this ? prev : main.a.a);
        } catch (Throwable t) {
        }
    }

    public void run() {
        MhAm.nap();
        while (chay) {
            long t0 = System.currentTimeMillis();
            try {
                if (t0 - moLuc > 3000 && !kt.a().b()) {              // mat ket noi: tra man de hop thoai cua game hien ra
                    dong();
                    break;
                }
                nhip(t0);
                repaint();
                serviceRepaints();
            } catch (Throwable e) {
            }
            long d = System.currentTimeMillis() - t0;
            try {
                Thread.sleep(d < 14 ? 16 - d : 2);
            } catch (InterruptedException e) {
            }
        }
        MhAm.dong();
    }

    void bao(String s) {
        bao = s == null ? "" : s;
        baoDen = System.currentTimeMillis() + 3200;
    }

    // ------------------------------------------------------------------ trang thai

    private Hop h() {
        Hop[] a = hop;
        return a[chon < a.length ? chon : 0];
    }

    private void bamMo() {
        Hop a = h();
        nhanMoc = false;
        if (tt == CHO || tt == NAP || tt == CHAY) {
            return;
        }
        if ((a.loaiTien == 0 ? xu : luong) < a.gia) {
            boolean dang = tuMo && tuDem > 0;
            tuMo = false;
            if (dang) {
                raBang(tuDem, "Bạn không đủ " + gia(a) + " để mở.");
            } else {
                tt = XEM;
                bao("Bạn không đủ " + gia(a) + " để mở.");
            }
            return;
        }
        xemO = -1;
        tt = CHO;
        choLuc = luc = System.currentTimeMillis();
        try {
            ByteArrayOutputStream bo = new ByteArrayOutputStream();
            DataOutputStream d = new DataOutputStream(bo);
            d.writeInt(a.id);
            d.writeLong(a.gia);
            d.writeByte(a.loaiTien);
            if (!tuMo && soMo > 1) {
                d.writeInt(soMo);
            }
            gui(!tuMo && soMo > 1 ? C_NHIEU : C_MO, bo.toByteArray());
        } catch (Throwable t) {
        }
    }

    /** tu mo tung hop lien tuc ; bam lan nua = dung */
    private void bamTu() {
        if (tuMo) {
            tuDung = true;
            return;
        }
        if (tt != XEM && tt != BANG) {
            return;
        }
        tuMo = true;
        tuDung = false;
        tuDem = 0;
        tuHet = soMo > 1 ? soMo : 0;
        gom = new java.util.Vector();
        bamMo();
    }

    private void gomVao(int item, int mau, int sl, int han, boolean bo, int lan, int doi) {
        for (int i = 0; i < gom.size(); i++) {
            int[] a = (int[]) gom.elementAt(i);
            if (a[0] == item && a[1] == mau && a[3] == han && a[4] != 0 == bo && a[6] > 0 == doi > 0) {
                a[2] += sl;
                a[5] += lan;
                a[6] += doi;
                return;
            }
        }
        int k = 0;                                              // hiem len truoc, xu luong sau cung trong mau
        while (k < gom.size()) {
            int[] a = (int[]) gom.elementAt(k);
            if (a[1] < mau || a[1] == mau && (a[0] < 0 && item >= 0 || a[6] > 0 && doi == 0 && item >= 0)) {
                break;
            }
            k++;
        }
        gom.insertElementAt(new int[]{item, mau, sl, han, bo ? 1 : 0, lan, doi}, k);
    }

    /** bang tong ket */
    private void raBang(int so, String dung) {
        bangSo = so;
        bangDung = dung == null ? "" : dung;
        bangCuon = 0;
        bangXem = -1;
        tt = BANG;
        luc = System.currentTimeMillis();
    }

    /** may chu da chot mon: xep day the tu mau may chu gui (boc theo ti le that), mon trung dat o the 'trung' */
    private void ketQua(int id, int item, int mau, int sl, int han, boolean bo, int doi, int[][] mau_) {
        Hop a = h();
        if (a.id != id) {
            return;
        }
        xepDay(item, mau, sl, han, bo, doi, mau_);
    }

    /** vua mo ruong cua moc: quay nhu mo hop, day the la do trong ruong ; xong ve man hop, thanh rut ve 0 */
    private void quayRuong() {
        moc.dang = false;
        nhieu = tuMo = false;
        nhanMoc = true;
        xepDay(moc.nhanMon, Math.min(5, moc.nhanNgoc), moc.nhanSl, moc.nhanHan, false, moc.nhanBu, moc.nhanDay);
    }

    private void xepDay(int item, int mau, int sl, int han, boolean bo, int doi, int[][] mau_) {
        boCuc();
        The[] kho = new The[mau_.length], v = new The[N];
        for (int i = 0; i < kho.length; i++) {
            for (int k = 0; k < i && kho[i] == null; k++) {
                if (mau_[k][0] == mau_[i][0] && mau_[k][2] == mau_[i][2]) {
                    kho[i] = kho[k];
                }
            }
            if (kho[i] == null) {
                kho[i] = the(mau_[i][0], mau_[i][1], mau_[i][2]);
            }
        }
        The kq = the(item, mau, sl);
        int[] thuTu = new int[kho.length];
        for (int i = 0; i < N; i++) {
            if (kho.length == 0) {
                v[i] = kq;
                continue;
            }
            int k = i % kho.length;
            if (k == 0) {                                        // moi vong xao lai 1 lan
                for (int q = 0; q < thuTu.length; q++) {
                    int z = rd.nextInt(q + 1);
                    thuTu[q] = thuTu[z];
                    thuTu[z] = q;
                }
            }
            v[i] = kho[thuTu[k]];
        }
        trung = N - 12 + rd.nextInt(5);
        v[trung] = kq;
        lech = (rd.nextInt(CW * 74 / 100) - CW * 37 / 100) * 256;
        kqItem = item;
        kqMau = mau;
        kqSl = sl;
        kqHan = han;
        kqBo = bo;
        kqDoi = doi;
        day = v;
        theTruoc = -1;
        tChay = tuMo ? 2500 : nhieu ? 4200 : T_CHAY;
        tt = NAP;
        luc = System.currentTimeMillis();
        MhAm.keu(MhAm.NAP);
        tiengQuay();
    }

    /** lich the qua vach cua luot nay -> tron san tieng ca vong */
    private void tiengQuay() {
        if (!MhAm.co()) {
            return;
        }
        int[] t = new int[N + 4];
        int n = 0, truoc = -1;
        for (int i = 0; i <= tChay; i += 2) {
            int k = (viTri(i) + (CW + KHE) * 128) / ((CW + KHE) * 256);
            if (k != truoc) {
                if (truoc >= 0 && n < t.length) {
                    t[n++] = i;
                }
                truoc = k;
            }
        }
        MhAm.chuan(t, n, tChay, tChay + T_DUNG + T_TO);
    }

    boolean dangTu() {
        return tuMo;
    }

    private static The the(int item, int mau, int sl) {
        The t = new The();
        t.item = item;
        t.mau = mau;
        t.sl = sl;
        return t;
    }

    /** vua nhan do cua moc: khoe mon do len, xong ve man hop, thanh rut ve 0 */
    private void hienMoc() {
        kqItem = moc.nhanMon;
        kqMau = Math.min(5, moc.nhanNgoc);
        kqSl = moc.nhanSl;
        kqHan = moc.nhanHan;
        kqBo = false;
        kqDoi = 0;
        moc.dang = false;
        nhieu = tuMo = false;
        nhanMoc = true;
        tt = HIEN;
        luc = System.currentTimeMillis();
        MhAm.keu(4);
    }

    private void nhip(long nay) {
        long t = nay - luc;
        moc.nhip(nay, tt == XEM || tt == CHO || tt == BANG || tt == MOC || tt == HIEN && !nhanMoc && coThanhHien());
        if (tt == CHO && nay - choLuc > 9000) {
            tt = XEM;
            tuMo = false;
            bao("Mạng chậm quá, xem lại Rương đồ rồi mở tiếp nhé.");
            gui(C_LAI, null);
        } else if (tt == NAP && t >= T_NAP) {
            tt = CHAY;
            luc = nay;
            MhAm.phat();
        } else if (tt == CHAY && t >= tChay + T_DUNG + T_TO) {
            hien(nay);
        } else if (tt == HIEN && nhieu && t > (kqMau == 5 ? 2900 : 1500)) {
            hetNhieu();
        } else if (tt == HIEN && tuMo && t > (kqMau == 5 ? 3200 : kqMau >= 3 ? 1900 : tuDung ? 500 : 950)) {
            if (tuDung || tuHet > 0 && tuDem >= tuHet) {
                tuMo = false;
                if (tuDem > 1) {
                    raBang(tuDem, "");
                } else {
                    tt = XEM;
                }
            } else {
                bamMo();
            }
        }
        if (tt == CHAY) {
            int k = (viTri(nay - luc) + (CW + KHE) * 128) / ((CW + KHE) * 256);
            if (k != theTruoc) {
                if (theTruoc >= 0) {
                    MhAm.the();
                }
                theTruoc = k;
            }
        }
        if (tt == XEM && !giu && qua >= 0) {
            qua = -1;
        }
    }

    private void hetNhieu() {
        nhieu = false;
        raBang(bangSo, bangDung);
    }

    private void hien(long nay) {
        tt = HIEN;
        luc = nay;
        if (tuMo) {
            tuDem++;
        }
        if (nhieu) {                                     // mo nhieu: cong het tien trung cua ca luot
            for (int i = 0; i < gom.size(); i++) {
                int[] a = (int[]) gom.elementAt(i);
                if (a[0] == QUA_XU) {
                    xu += a[2];
                } else if (a[0] == QUA_LUONG) {
                    luong += a[2];
                }
                luong += a[6];
            }
        } else if (kqItem == QUA_XU) {                   // tien trung: luc nay moi cong len man
            xu += kqSl;
        } else if (kqItem == QUA_LUONG) {
            luong += kqSl;
        }
        if (!nhieu) {
            luong += kqDoi;
        }
        MhAm.im();
        MhAm.keu(kqMau >= 5 || nhanMoc ? MhAm.VANG : kqMau >= 3 ? MhAm.XIN : MhAm.THUONG);
    }

    /** tam vach dang o cho nao cua day the (1/256 diem) */
    private int viTri(long t) {
        int buoc = (CW + KHE) * 256, dau = 3 * buoc, cuoi = trung * buoc + lech;
        if (t >= tChay) {                        // dung han roi nhe nhang nhich vao giua the trung
            int u = (int) Math.min(256, Math.max(0, (t - tChay - T_DUNG / 3) * 256 / (T_DUNG / 2)));
            return trung * buoc + lech * (256 - em(u)) / 256;
        }
        long v = 4096 - t * 4096 / tChay, v2 = v * v >> 12, v4 = v2 * v2 >> 12;
        return dau + (int) ((cuoi - dau) * (4096 - v4) >> 12);
    }

    /** 0..256 -> 0..256 mem hai dau */
    private static int em(int u) {
        return u * u * (768 - 2 * u) >> 16;
    }

    // ------------------------------------------------------------------ ve

    static boolean hd() {
        return VeBan.hd();
    }

    static String gia(Hop a) {
        return VeBan.so(a.gia) + (a.loaiTien == 0 ? " xu" : " lượng");
    }

    static String pt(int trieu) {
        int v = trieu / 10000, l = trieu % 10000;
        if (l == 0) {
            return v + "%";
        }
        String s = String.valueOf(10000 + l).substring(1);
        int n = 4;
        while (s.charAt(n - 1) == '0') {
            n--;
        }
        return v + "," + s.substring(0, v >= 10 && n > 2 ? 2 : n) + "%";
    }

    static void dat(int[] r, int x, int y, int w, int h) {
        r[0] = x;
        r[1] = y;
        r[2] = w;
        r[3] = h;
    }

    static boolean trong(int[] r, int x, int y) {
        return r[2] > 0 && x >= r[0] && y >= r[1] && x < r[0] + r[2] && y < r[1] + r[3];
    }

    private static void to(Graphics g, int q, int x, int y) {
        g.setStrokeStyle(0x52000000 | x & 0xFFFFFF);
        g.setStrokeStyle(0x53000000 | y & 0xFFFFFF);
        g.setStrokeStyle(0x51000000 | q);
    }

    static void thoi(Graphics g) {
        g.setStrokeStyle(0x51000000);
    }

    /** hinh phong q / 256, tam (x, y) ; may Java khong phong duoc: ve co goc */
    private static void hinh(Graphics g, String ten, int q, int x, int y) {
        Image im = VeBan.anh(ten);
        if (im == null) {
            return;
        }
        int w = im.getWidth(), h = im.getHeight();
        if (hd() && q != 256) {
            g.setStrokeStyle(0x47000000 | q & 0xFFFF);
            g.drawRegion(im, 0, 0, w, h, 0, x, y, 3);
        } else {
            g.drawImage(im, x, y, 3);
        }
    }

    static void khung(Graphics g, String ten, int k, int cao, int x, int y) {
        Image im = VeBan.anh(ten);
        if (im != null) {
            g.drawRegion(im, 0, k * cao, im.getWidth(), cao, 0, x, y, 0);
        }
    }

    static void chu(Graphics g, String s, int x, int y, int can, int mau) {
        boolean m = mau != 0 && hd();
        if (m) {
            g.setStrokeStyle(0x49000000 | mau);
        }
        main.a.L.a(g, s, x, y, can);
        if (m) {
            g.setStrokeStyle(0x49000000);
        }
    }

    /** chu to hon q / 256 quanh (x, y) */
    static void chuTo(Graphics g, String s, int x, int y, int mau, int q, int rongMax) {
        int w = main.a.L.a(s);
        if (!hd()) {
            chu(g, CtHinh.gon(s, 0, rongMax), x, y, 2, mau);
            return;
        }
        if (w * q / 256 > rongMax) {
            q = rongMax * 256 / Math.max(1, w);
        }
        if (q < 256) {
            q = 256;
            s = CtHinh.gon(s, 0, rongMax);
        }
        to(g, q, x, y + main.a.L.a() / 2);
        chu(g, s, x, y, 2, mau);
        thoi(g);
    }

    static String tenMon(int item, int sl, int han) {
        if (item == QUA_DO) {
            return "Đồ quay số " + han + " ngày";
        }
        if (item < 0) {
            return VeBan.so(sl) + (item == QUA_XU ? " xu" : " lượng");
        }
        String t = "";
        try {
            ld p = fx.a((short) item);
            if (p != null) {
                t = fx.a(p);
            }
        } catch (Throwable e) {
        }
        if (t == null) {
            t = "";
        }
        return t.trim() + (sl > 1 ? " x" + VeBan.so(sl) : "") + (han > 0 ? " (" + han + " ngày)" : "");
    }

    /** hinh mon vua o w x h, tam (x, y) ; xu, luong, hop qua la hinh rieng. false = hinh chua ve kip */
    static boolean veMon(Graphics g, int item, int x, int y, int w, int h, boolean to) {
        if (item >= 0) {
            return OAnh.veTo(item, g, x, y, w, h, to);
        }
        String ten = item == QUA_XU ? "mh_xu" : item == QUA_LUONG ? "mh_luong" : "mh_qua";
        Image im = VeBan.anh(ten);
        if (im != null) {
            int c = Math.min(w, h);
            if (hd()) {
                hinh(g, ten, c * 256 / im.getWidth(), x, y);
            } else {
                Image n = c == im.getWidth() ? im : OAnh.javaPhong(im, new int[]{0, 0, im.getWidth(), im.getHeight()}, c * 256 / im.getWidth());
                g.drawImage(n == null ? im : n, x, y, 3);
            }
        }
        return true;
    }

    /** cat chu thanh cac dong khong rong qua w */
    static String[] xuong(String s, int w) {
        java.util.Vector v = new java.util.Vector();
        String d = "";
        int i = 0;
        while (i < s.length()) {
            int c = s.indexOf(' ', i);
            if (c < 0) {
                c = s.length();
            }
            String t = s.substring(i, c), x = d.length() == 0 ? t : d + " " + t;
            if (d.length() > 0 && main.a.L.a(x) > w) {
                v.addElement(d);
                d = t;
            } else {
                d = x;
            }
            i = c + 1;
        }
        v.addElement(d);
        String[] r = new String[v.size()];
        v.copyInto(r);
        return r;
    }

    private void boCuc() {
        W = getWidth();
        H = getHeight();
        ngang = W > H;
        int x0 = leT, x1 = W - leP, y1 = H - leD;
        dat(rDong, x1 - 40, 3, 36, 22);
        dat(rLoa, MhAm.co() ? x1 - 74 : -100, 3, 30, 22);
        int n = Math.max(1, hop.length);
        MC = moc.cao(ngang);
        if (ngang) {
            int w = Math.min((x1 - x0) * 40 / 100, 250), cx = x0 + w / 2 + 4, r = Math.min(230, w - 10), xm = cx - r / 2;
            dat(rMo, xm, y1 - 40, r - 74, 32);
            dat(rAuto, xm + r - 70, y1 - 40, 70, 32);
            int xs = cx - 65;
            dat(rTru, xs, y1 - 71, 30, 26);
            dat(rSo, xs + 34, y1 - 71, 62, 26);
            dat(rCong, xs + 100, y1 - 71, 30, 26);
            dat(rTruoc, n > 1 ? x0 + 6 : -100, 74 + MC * 2 / 3, 28, 44);
            dat(rSau, n > 1 ? x0 + w - 26 : -100, 74 + MC * 2 / 3, 28, 44);
            dat(rLuoi, x0 + w + 12, 32 + MC, x1 - x0 - w - 20, y1 - 40 - MC);
        } else {
            int g = khoang(y1);
            dat(rMo, x0 + 6, y1 - 40, x1 - x0 - 12 - 78, 34);
            dat(rAuto, x1 - 6 - 74, y1 - 40, 74, 34);
            dat(rTru, x0 + 6, y1 - 68, 26, 25);
            dat(rSo, x0 + 34, y1 - 68, 46, 25);
            dat(rCong, x0 + 82, y1 - 68, 26, 25);
            dat(rTruoc, n > 1 ? x0 + 4 : -100, 28 + MC + g / 2 - 22, 28, 44);
            dat(rSau, n > 1 ? x1 - 32 : -100, 28 + MC + g / 2 - 22, 28, 44);
            int y = 28 + MC + g + main.a.L.a() + 8;
            dat(rLuoi, x0 + 6, y, x1 - x0 - 12, y1 - 46 - y);
        }
        int bw = Math.min(150, (x1 - x0 - 24) / 2);
        dat(rLai, W / 2 - bw - 5, y1 - 40, bw, 32);
        dat(rXong, W / 2 + 5, y1 - 40, bw, 32);
        dat(rBo, x1 - 98, y1 - 33, 90, 26);
        int yb = 32 + MC + main.a.L.a() * 3 / 2 + (bangDung.length() > 0 ? main.a.L.a() + 3 : 0);
        dat(rBang, x0 + 8, yb, x1 - x0 - 16, y1 - 46 - yb);
        int rt = main.a.L.a(TU_XOA) + 26;
        if (ngang) {
            dat(rTu, (rLuoi[0] + rLuoi[2] / 2 + W / 2) / 2 - rt / 2, 2, rt, 24);
        } else {
            dat(rTu, Math.max(x0 + 112, x1 - 6 - rt), rMo[1] - 28, Math.min(rt, x1 - x0 - 116), 25);
            rLuoi[3] -= 26;
        }
        // the cua day chay: 6 the vua be ngang (man ngang giu co 84 x 96)
        int o6 = (Math.min(W, 6 * 89 + 20) - 10) / SO_THE;
        KHE = o6 >= 70 ? 5 : 3;
        CW = Math.min(84, o6 - KHE);
        CH = CW * 96 / 84;
    }

    /** man doc: khoang cho hinh hop, duoi dai thanh tich */
    private int khoang(int y1) {
        return Math.min(150, MC == 0 ? (y1 - 30) * 40 / 100 : (y1 - 30 - MC) * (hd() ? 40 : 34) / 100);
    }

    /** man hien mon trung: man doc con cho o duoi thi thanh tich nam ngay tren hang nut (tu mo lien tuc van thay thanh day dan) */
    private boolean coThanhHien() {
        return MC > 0 && !ngang && hd() && !nhieu && H - leD - 52 - MC > H / 2 - 14 + Math.min(W * 72 / 100, 170) / 2 + 34;
    }

    private static final String TU_XOA = "Tự xóa đồ có hạn";

    /** o danh dau bat / tat tu xoa do co han */
    private void veTu(Graphics g) {
        int x = rTu[0] + 3, y = rTu[1] + rTu[3] / 2 - 8;
        g.setColor(tuXoa ? 0x2FA562 : 0x1B2536);
        g.fillRoundRect(x, y, 16, 16, 6, 6);
        g.setColor(tuXoa ? 0x8FE6B4 : 0x7C8AA0);
        g.drawRoundRect(x, y, 15, 15, 6, 6);
        if (tuXoa) {
            g.setColor(0xFFFFFF);
            for (int i = 0; i < 2; i++) {
                g.drawLine(x + 4, y + 7 + i, x + 7, y + 10 + i);
                g.drawLine(x + 7, y + 10 + i, x + 12, y + 4 + i);
            }
        }
        chu(g, TU_XOA, x + 21, rTu[1] + rTu[3] / 2 - main.a.L.a() / 2, 0, tuXoa ? 0x9FF0C0 : 0);
    }

    /** giua day the: o tren cung man, duoi thanh tien */
    private int cyDay() {
        return ngang ? 41 + CH / 2 : 28 + main.a.L.a() + 34 + CH / 2;
    }

    protected void paint(Graphics g) {
        try {
            boCuc();
            g.setClip(0, 0, W, H);
            long nay = System.currentTimeMillis();
            Hop a = h();
            if (tt == HIEN) {
                veHien(g, a, nay);
                if (!nhanMoc && coThanhHien() && nay - luc > (kqMau == 5 ? 1500 : 450)) {
                    moc.ve(g, leT + 4, W - leP - 4, H - leD - 48 - MC, nay, false, false);
                }
            } else if (tt == BANG) {
                veNen(g, a, nay);
                veBang(g, nay);
                moc.ve(g, leT, W - leP, 28, nay, ngang, false);
            } else if (tt == MOC) {
                veNen(g, a, nay);
                moc.ve(g, leT, W - leP, 28, nay, ngang, true);
                moc.veMan(g, W, H, leT, leP, leD, ngang, nay);
            } else {
                veNen(g, a, nay);
                if (tt == NAP || tt == CHAY) {
                    veMo(g, a, nay);
                } else {
                    veXem(g, a, nay);
                    moc.ve(g, leT, W - leP, 28, nay, ngang, false);
                    napHinh(a);
                }
            }
            veDau(g, nay);
        } catch (Throwable t) {
            thoi2(g);
        }
    }

    private static Graphics nhap;

    /** xin truoc hinh cua moi mon trong hop (moi khung vai mon) de luc day chay the nao cung co hinh */
    private void napHinh(Hop a) {
        if (a.co == null) {
            a.co = new boolean[a.item.length];
        }
        if (nhap == null) {
            nhap = Image.createImage(4, 4).getGraphics();
        }
        for (int i = 0, n = 0; i < a.co.length && n < 6; i++) {
            if (!a.co[i]) {
                n++;
                a.co[i] = veMon(nhap, a.item[i], 2, 2, 4, 4, false);
            }
        }
    }

    private static void thoi2(Graphics g) {
        try {
            thoi(g);
            g.setStrokeStyle(0x49000000);
        } catch (Throwable e) {
        }
    }

    private void veNen(Graphics g, Hop a, long nay) {
        g.setColor(0x0E1117);
        g.fillRect(0, 0, W, H);
        if (hd()) {
            if (nenW != W || nenH != H) {
                nenW = W;
                nenH = H;
                lamNen();
            }
            if (nen != null) {
                g.drawImage(nen, 0, 0, 0);
            }
        }
    }

    private Image nen;
    private int nenW, nenH;

    /** nen phu kin man, ve san 1 lan. May ve chi phong duoc hinh toi 1600 x 1600 diem anh that (man doc, man net x4 la qua) nen phong tung goc phan tu, 4 goc gap nhau o giua man */
    private void lamNen() {
        nen = null;
        try {
            Image im = VeBan.anh("mh_nen");
            if (im == null) {
                return;
            }
            int w = im.getWidth() / 2, h = im.getHeight() / 2, q = (Math.max((W * 128 + w - 1) / w, (H * 128 + h - 1) / h) + 63) / 64 * 64;      // boi cua 64: goc phan tu ra so diem chan, khong ho mach giua
            Image a = Image.createImage(W, H);
            Graphics g = a.getGraphics();
            g.setColor(0x0E1117);
            g.fillRect(0, 0, W, H);
            for (int i = 0; i < 4; i++) {
                g.setStrokeStyle(0x47000000 | q);
                g.drawRegion(im, i % 2 * w, i / 2 * h, w, h, 0, W / 2, H / 2, (i % 2 == 0 ? Graphics.RIGHT : Graphics.LEFT) | (i / 2 == 0 ? Graphics.BOTTOM : Graphics.TOP));
            }
            nen = a;
        } catch (Throwable e) {
        }
    }

    private void veDau(Graphics g, long nay) {
        CtHinh.mo(g, 0, 0, W, 28, 0x8C000000);
        int y = 14 - main.a.L.a() / 2;
        String s = VeBan.so(luong) + " lượng", x = VeBan.gon(xu) + " xu";
        if (leT + 22 + main.a.L.a(s) + main.a.L.a(x) > (rLoa[0] > 0 ? rLoa[0] : rDong[0])) {
            s = VeBan.gon(luong) + " lượng";                        // ban 83: man doc do hoa Thuong chu rong, xu de len hinh cai loa
        }
        chu(g, s, leT + 8, y, 0, 0x9CE8FF);
        chu(g, x, leT + 18 + main.a.L.a(s), y, 0, 0xFFDC5A);
        if (ngang && (tt == NAP || tt == CHAY)) {
            chu(g, nhanMoc ? moc.nhanTen : h().ten, W / 2, y, 2, 0);
        }
        VeBan.nut(g, rDong[0], rDong[1], rDong[2], rDong[3], 0xC23A36, "X", true);
        if (rLoa[0] > 0) {
            khung(g, "mh_loa", MhAm.bat ? 0 : 1, 24, rLoa[0] + 3, rLoa[1] - 1);
        }
        if (tt == XEM || tt == CHO) {
            veTu(g);
        }
        if (nay < baoDen && bao.length() > 0) {
            String[] d = xuong(bao, Math.min(W - 60, 320));
            int bh = d.length * (main.a.L.a() + 2) + 12, bw = 0;
            for (int i = 0; i < d.length; i++) {
                bw = Math.max(bw, main.a.L.a(d[i]));
            }
            bw += 28;
            int by = H / 2 - bh / 2;
            VeBan.khung(g, W / 2 - bw / 2, by, bw, bh, 8);
            for (int i = 0; i < d.length; i++) {
                chu(g, d[i], W / 2, by + 6 + i * (main.a.L.a() + 2), 2, 0);
            }
        }
    }

    /** nhu hinh, them may Java: thu nho 1 lan roi giu lai */
    static void hinhHop(Graphics g, String ten, int q, int x, int y) {
        Image im = VeBan.anh(ten);
        if (im != null && q != 256 && !hd()) {
            Image k = OAnh.javaPhong(im, new int[]{0, 0, im.getWidth(), im.getHeight()}, q);
            g.drawImage(k == null ? im : k, x, y, 3);
        } else {
            hinh(g, ten, q, x, y);
        }
    }

    // ---- xem hop + luoi mon
    private void veXem(Graphics g, Hop a, long nay) {
        int y0 = 28 + MC, day = ngang ? rTru[1] - main.a.L.a() - 7 : y0 + khoang(H - leD) - 2, cx = ngang ? rSo[0] + rSo[2] / 2 : W / 2, cy = MC > 0 ? (y0 + day) / 2 - (day - y0 < 104 ? 9 : 4) : ngang ? Math.max(82, (28 + rTru[1] - main.a.L.a() - 8) / 2 + 2) : 28 + khoang(H - leD) / 2;
        int co = MC > 0 && day - y0 < 112 ? Math.max(170, (day - y0) * 256 / 112) : 256;        // co thanh tich thi cho hinh hop hep hon: thu nho cho vua
        int rung = 0, nang = (int) (VeBan.sin((int) (nay / 9 % 360)) * 3 / 1024);
        if (tt == CHO) {
            rung = VeBan.sin((int) (nay * 2 % 360)) * 3 / 1024;
            nang = 0;
        }
        hinhMo(g, "mh_sang", 256 * 4, cx, cy + 6, 0x6E8FC8);
        hinhHop(g, "mh_than" + a.kieu, co, cx + rung, cy + nang);
        hinhHop(g, "mh_nap" + a.kieu, co, cx + rung, cy + nang);
        chuTo(g, a.ten, cx, day, 0, 330, ngang ? rLuoi[0] - leT - 20 : W - 30);
        for (int k = 0; k < 2; k++) {
            int[] r = k == 0 ? rTruoc : rSau;
            if (r[0] >= 0) {
                VeBan.nut(g, r[0], r[1], r[2], r[3], 0x33445E, k == 0 ? "<" : ">", true);
            }
        }
        VeBan.nut(g, rMo[0], rMo[1], rMo[2], rMo[3], tt == CHO ? 0x54606E : giu && trong(rMo, px, py) ? 0xB97A12 : 0xE09A1E, tt == CHO ? "đang mở..." : chuMo(a, soMo, rMo[2] - 10), true);
        VeBan.nut(g, rAuto[0], rAuto[1], rAuto[2], rAuto[3], tuMo ? 0xB04A3A : giu && trong(rAuto, px, py) ? 0x1F6B4A : 0x2A8A5E, tuMo ? "Dừng" : "Tự mở", true);
        VeBan.nut(g, rTru[0], rTru[1], rTru[2], rTru[3], 0x33445E, "-", soMo > 1);
        VeBan.nut(g, rCong[0], rCong[1], rCong[2], rCong[3], 0x33445E, "+", soMo < moToiDa);
        CtHinh.mo(g, rSo[0], rSo[1], rSo[2], rSo[3], 0xB0000000);
        g.setColor(0x7C8AA0);
        g.drawRect(rSo[0], rSo[1], rSo[2] - 1, rSo[3] - 1);
        chu(g, VeBan.so(soMo), rSo[0] + rSo[2] / 2, rSo[1] + rSo[3] / 2 - main.a.L.a() / 2, 2, 0xFFDC5A);
        veLuoi(g, a);
    }

    private static String chuMo(Hop a, int so, int rong) {
        if (so <= 1) {
            return "Mở: " + gia(a);
        }
        long t = a.gia * so;
        String ten = a.loaiTien == 0 ? " xu" : " lượng", s = "Mở " + VeBan.so(so) + " hộp: " + VeBan.so(t) + ten;
        if (main.a.L.a(s) > rong) {
            s = "Mở " + VeBan.so(so) + ": " + VeBan.so(t) + ten;
        }
        if (main.a.L.a(s) > rong) {
            s = "Mở " + VeBan.so(so) + ": " + VeBan.gon(t) + ten;
        }
        return s;
    }

    /** dang tu mo: dem + nut Dung */
    private void veDung(Graphics g) {
        VeBan.nut(g, rBo[0], rBo[1], rBo[2], rBo[3], tuDung ? 0x54606E : 0xB04A3A, tuDung ? "đang dừng" : "Dừng", true);
        String s = "Tự mở " + VeBan.so(Math.max(1, tt == HIEN ? tuDem : tuDem + 1)) + (tuHet > 0 ? "/" + VeBan.so(tuHet) : "");
        chu(g, s, rBo[0] + rBo[2] / 2, rBo[1] - main.a.L.a() - 4, 2, 0x9FF0C0);
    }

    // ---- bang tong ket: mo nhieu hop hoac het luot tu mo
    private void veBang(Graphics g, long nay) {
        chuTo(g, "Đã mở " + VeBan.so(bangSo) + " hộp", W / 2, 32 + MC, 0xFFDC5A, 360, W - 40);
        if (bangDung.length() > 0) {
            chu(g, CtHinh.gon(bangDung, 0, W - 20), W / 2, 32 + MC + main.a.L.a() * 3 / 2 - 1, 2, 0xFFB0A0);
        }
        int x0 = rBang[0], y0 = rBang[1], w = rBang[2], h = rBang[3], n = gom.size(), cot = Math.max(1, Math.min(n, (w - 6) / (O + 4))), le = (w - cot * (O + 4) + 4) / 2, hang = (n + cot - 1) / cot, cao = hang * (O + 4);
        CtHinh.mo(g, x0, y0, w, h, 0x66000000);
        bangMax = Math.max(0, cao + 6 - h);
        bangCuon = Math.max(0, Math.min(bangCuon, bangMax));
        int yy = y0 + 4 + Math.max(0, (h - 8 - cao) / 2) - bangCuon, dang = (int) ((nay - luc) / 45);
        g.setClip(x0, y0, w, h);
        for (int i = 0; i < n && i <= dang; i++) {                  // hien lan luot
            int[] a = (int[]) gom.elementAt(i);
            int x = x0 + le + i % cot * (O + 4), y = yy + i / cot * (O + 4);
            if (y + O <= y0 || y >= y0 + h) {
                continue;
            }
            khung(g, "mh_o", a[1] - 1, O, x, y);
            veMon(g, a[0], x + O / 2, y + O / 2 - 2, O - 8, O - 12, false);
            String s = a[0] < 0 ? VeBan.gon(a[2]) : a[5] > 1 || a[2] > 1 ? "x" + VeBan.gon(Math.max(a[2], a[5])) : "";
            if (s.length() > 0) {
                chu(g, s, x + O - 3, y + O - 6 - main.a.L.a(), 1, a[0] < 0 ? 0xFFE27A : 0);
            }
            if (a[4] != 0) {                                        // do co han, da tu xoa: mo di va ghi ro, khoi tuong mat do
                String t = main.a.L.a("đã xóa") > O - 2 ? "xóa" : "đã xóa";
                CtHinh.mo(g, x + 1, y + 1, O - 2, O - 2, 0x9E0B1018);
                chu(g, t, x + O / 2, y + O / 2 - main.a.L.a() / 2 - 1, 2, 0xFFB0A0);
            } else if (a[6] > 0) {                                  // da co: mo di, ghi so luong doi duoc
                CtHinh.mo(g, x + 1, y + 1, O - 2, O - 2, 0x8E0B1018);
                chu(g, "+" + VeBan.gon(a[6]), x + O / 2, y + O / 2 - main.a.L.a() / 2 - 1, 2, 0xFFE27A);
            }
            if (bangXem == i) {
                g.setColor(0xFFFFFF);
                g.drawRect(x, y, O - 1, O - 1);
                g.drawRect(x + 1, y + 1, O - 3, O - 3);
            }
        }
        g.setClip(0, 0, W, H);
        if (bangMax > 0) {
            int bh = Math.max(16, h * h / (h + bangMax));
            g.setColor(0x7C8AA0);
            g.fillRect(x0 + w - 3, y0 + (h - bh) * bangCuon / bangMax, 2, bh);
        }
        if (bangXem >= 0 && bangXem < n) {
            int[] a = (int[]) gom.elementAt(bangXem);
            String s = tenMon(a[0], a[2], a[3]) + (a[4] != 0 ? ", đã tự xóa" : a[6] > 0 ? (a[5] > 1 ? " x" + VeBan.so(a[5]) : "") + ", đã có: +" + VeBan.so(a[6]) + " lượng" : "");
            int bw = Math.min(w, main.a.L.a(s) + 20), bh = main.a.L.a() + 10;
            VeBan.khung(g, x0 + (w - bw) / 2, y0 + h - bh - 3, bw, bh, 7);
            chu(g, CtHinh.gon(s, 0, w - 16), x0 + w / 2, y0 + h - bh + 2, 2, CHU[a[1]]);
        }
        VeBan.nut(g, rLai[0], rLai[1], rLai[2], rLai[3], giu && trong(rLai, px, py) ? 0xB97A12 : 0xE09A1E, chuMo(h(), soMo, rLai[2] - 10), true);
        VeBan.nut(g, rXong[0], rXong[1], rXong[2], rXong[3], 0x3A475A, "Xong", true);
    }

    private int oBang(int x, int y) {
        int w = rBang[2], h = rBang[3], n = gom.size(), cot = Math.max(1, Math.min(n, (w - 6) / (O + 4))), le = (w - cot * (O + 4) + 4) / 2, cao = (n + cot - 1) / cot * (O + 4), yy = rBang[1] + 4 + Math.max(0, (h - 8 - cao) / 2) - bangCuon;
        if (!trong(rBang, x, y) || x < rBang[0] + le || y < yy) {
            return -1;
        }
        int c = (x - rBang[0] - le) / (O + 4), i = (y - yy) / (O + 4) * cot + c;
        return c < cot && i < n ? i : -1;
    }

    // ---- nhap so hop bang ban phim cua dien thoai
    private int toiDa() {
        Hop a = h();
        long n = a.gia <= 0 ? 1 : (a.loaiTien == 0 ? xu : luong) / a.gia;
        return (int) Math.max(1, Math.min(moToiDa, n));
    }

    private void moNhap() {
        if (oNhap != null) {
            return;
        }
        try {
            TextBox t = new TextBox("Mở mấy hộp? (tối đa " + VeBan.so(toiDa()) + ")", "", 6, TextField.NUMERIC);
            t.addCommand(cXong = new Command("OK", Command.OK, 1));
            t.addCommand(new Command("Hủy", Command.BACK, 2));
            t.setCommandListener(this);
            oNhap = t;
            Display.getDisplay(main.GameMidlet.h).setCurrent(t);
        } catch (Throwable e) {
            oNhap = null;
        }
    }

    public void commandAction(Command c, Displayable d) {
        TextBox t = oNhap;
        if (t == null || d != t) {
            return;
        }
        oNhap = null;
        if (c == cXong) {
            try {
                int n = Integer.parseInt(t.getString().trim());
                if (n > 0) {
                    soMo = Math.min(moToiDa, n);
                }
            } catch (Throwable e) {
            }
        }
        if (chay && inst == this) {
            try {
                Display.getDisplay(main.GameMidlet.h).setCurrent(this);
            } catch (Throwable e) {
            }
        }
    }

    /** quang sang nhuom mau (app) */
    static void hinhMo(Graphics g, String ten, int q, int x, int y, int mau) {
        if (hd()) {
            g.setStrokeStyle(0x49000000 | mau);
            hinh(g, ten, q, x, y);
            g.setStrokeStyle(0x49000000);
        }
    }

    private void veLuoi(Graphics g, Hop a) {
        int x0 = rLuoi[0], y0 = rLuoi[1], w = rLuoi[2], h = rLuoi[3], cot = Math.max(1, (w - 6) / (O + 4)), le = (w - cot * (O + 4) + 4) / 2, y = y0 + 4 - cuon, hc = main.a.L.a() + 5;
        CtHinh.mo(g, x0, y0, w, h, 0x66000000);
        g.setClip(x0, y0, w, h);
        for (int m = 5; m >= 1; m--) {
            int n = 0;
            for (int i = 0; i < a.item.length; i++) {
                if (a.mau[i] != m) {
                    continue;
                }
                if (n == 0) {
                    if (y + hc > y0 && y < y0 + h) {
                        g.setColor(CHU[m]);
                        g.fillRect(x0 + le, y + 2, 4, hc - 6);
                        chu(g, TEN[m], x0 + le + 9, y, 0, CHU[m]);
                        if (hienTl) {
                            chu(g, pt(a.tl[m]), x0 + w - le, y, 1, CHU[m]);
                        }
                    }
                    y += hc;
                }
                int x = x0 + le + n % cot * (O + 4), yy = y + n / cot * (O + 4);
                if (yy + O > y0 && yy < y0 + h) {
                    khung(g, "mh_o", m - 1, O, x, yy);
                    veMon(g, a.item[i], x + O / 2, yy + O / 2 - 2, O - 8, O - 12, false);
                    if (a.sl[i] > 1 && a.item[i] >= 0) {
                        chu(g, "x" + VeBan.gon(a.sl[i]), x + O - 3, yy + O - 6 - main.a.L.a(), 1, 0);
                    }
                    if (xemO == i) {
                        g.setColor(0xFFFFFF);
                        g.drawRect(x, yy, O - 1, O - 1);
                        g.drawRect(x + 1, yy + 1, O - 3, O - 3);
                    }
                }
                n++;
            }
            if (n > 0) {
                y += (n + cot - 1) / cot * (O + 4) + 4;
            }
        }
        cuonMax = Math.max(0, y + cuon - y0 - h);
        if (cuon > cuonMax) {
            cuon = cuonMax;
        }
        g.setClip(0, 0, W, H);
        if (cuonMax > 0) {
            int bh = Math.max(16, h * h / (h + cuonMax));
            g.setColor(0x7C8AA0);
            g.fillRect(x0 + w - 3, y0 + (h - bh) * cuon / cuonMax, 2, bh);
        }
        if (xemO >= 0 && xemO < a.item.length) {
            String s = tenMon(a.item[xemO], a.sl[xemO], a.han[xemO]);
            if (a.item[xemO] == QUA_XU || a.item[xemO] == QUA_LUONG) {
                s = "Tới " + s;
            }
            int bw = Math.min(w, main.a.L.a(s) + 20), bh = main.a.L.a() + 10;
            VeBan.khung(g, x0 + (w - bw) / 2, y0 + h - bh - 3, bw, bh, 7);
            chu(g, CtHinh.gon(s, 0, w - 16), x0 + w / 2, y0 + h - bh + 2, 2, CHU[a.mau[xemO]]);
        }
    }

    /** o luoi tai (x, y) -> chi so mon */
    private int oTai(int px, int py) {
        Hop a = h();
        int x0 = rLuoi[0], y0 = rLuoi[1], w = rLuoi[2], cot = Math.max(1, (w - 6) / (O + 4)), le = (w - cot * (O + 4) + 4) / 2, y = y0 + 4 - cuon, hc = main.a.L.a() + 5;
        if (!trong(rLuoi, px, py)) {
            return -1;
        }
        for (int m = 5; m >= 1; m--) {
            int n = 0;
            for (int i = 0; i < a.item.length; i++) {
                if (a.mau[i] != m) {
                    continue;
                }
                if (n == 0) {
                    y += hc;
                }
                int x = x0 + le + n % cot * (O + 4), yy = y + n / cot * (O + 4);
                if (px >= x && px < x + O && py >= yy && py < yy + O) {
                    return i;
                }
                n++;
            }
            if (n > 0) {
                y += (n + cot - 1) / cot * (O + 4) + 4;
            }
        }
        return -1;
    }

    // ---- day the chay
    /** nen the mau m, cao h = w * 96 / 84 */
    static void nenThe(Graphics g, int m, int x, int y, int w, int h) {
        if (hd() || w == 84) {
            Image im = VeBan.anh("mh_the");
            if (im != null) {
                if (w != 84) {
                    g.setStrokeStyle(0x47000000 | (w * 256 + 83) / 84);
                }
                g.drawRegion(im, 0, (m - 1) * 96, 84, 96, 0, x + w / 2, y + h / 2, 3);
                return;
            }
        }
        int b = TIA[m], a = 0x2A3242;                              // may Java, the nho: tu ve
        for (int i = 0; i < h; i++) {
            int k = i * i * 256 / h / h, v = i == 0 || i == h - 1 ? 2 : i == 1 || i == h - 2 ? 1 : 0;
            g.setColor(i >= h - 4 ? b : pha(a, b, k * 150 / 256));
            g.fillRect(x + v, y + i, w - 2 * v, 1);
        }
        g.setColor(pha(a, 0xFFFFFF, 60));
        g.fillRect(x + 2, y, w - 4, 1);
    }

    /** the ghep san 1 lan (nen + hinh mon) de cuon tung phan diem ma hinh va nen khong lech nhau */
    private Image the(The t) {
        Image im = t.im;
        if (im != null && t.du) {
            return im;
        }
        if (im == null) {
            im = Image.createImage(CW, CH);
        }
        Graphics g = im.getGraphics();
        g.setColor(DAI);
        g.fillRect(0, 0, CW, CH);
        nenThe(g, t.mau, 0, 0, CW, CH);
        boolean ok = true;
        int cy = CH / 2 - (CH > 60 ? 4 : 2);
        if (t.mau == 5) {
            huy(g, CW / 2, cy, Math.min(64, CW - 6));
        } else {
            int day = t.sl > 1 ? (CH > 60 ? 12 : 4) : 0;
            ok = veMon(g, t.item, CW / 2, cy - day / 2, CW - (CW > 60 ? 14 : 6), CH - (CH > 60 ? 26 : 12) - day, false);
            if (t.sl > 1) {
                chu(g, (t.item < 0 ? "" : "x") + VeBan.gon(t.sl), CW / 2, CH - (CH > 60 ? 10 : 4) - main.a.L.a(), 2, 0);
            }
        }
        t.im = im;
        t.du = ok;
        return im;
    }

    /** mon vang luc dang quay: huy chuong "?" duong kinh w */
    static void huy(Graphics g, int x, int y, int w) {
        Image im = VeBan.anh("mh_huy");
        if (im != null && (hd() || w == 64)) {
            hinh(g, "mh_huy", w * 4, x, y);
            return;
        }
        g.setColor(0x7A4E06);
        g.fillArc(x - w / 2, y - w / 2, w, w, 0, 360);
        g.setColor(0xF2BE2E);
        g.fillArc(x - w / 2 + 2, y - w / 2 + 2, w - 4, w - 4, 0, 360);
        main.a.L.a(g, "?", x, y - main.a.L.a() / 2, 2);
    }

    /** day the: dung 6 the, can giua man, hai dau mo dan */
    private void veDay(Graphics g, int vt, int cy) {
        int buoc = CW + KHE, rong = SO_THE * buoc, x0 = W / 2 - rong / 2, y = cy - CH / 2, dau = Math.max(0, vt / (buoc * 256) - SO_THE / 2 - 1), cuoi = Math.min(N - 1, vt / (buoc * 256) + SO_THE / 2 + 2);
        boolean min = hd();
        CtHinh.mo(g, 0, y - 7, W, CH + 14, 0xE8000000 | DAI);
        g.setColor(0x39465C);
        g.fillRect(0, y - 8, W, 1);
        g.fillRect(0, y + CH + 7, W, 1);
        g.setClip(x0, y - 6, rong, CH + 12);
        if (min) {
            g.setStrokeStyle(0x53000000 | cy & 0xFFFFFF);
            g.setStrokeStyle(0x51000000 | 257);
        }
        for (int i = dau; i <= cuoi; i++) {
            int x256 = (W / 2 - CW / 2) * 256 + i * buoc * 256 - vt, x = x256 >> 8;
            Image im = the(day[i]);
            if (min) {
                g.setStrokeStyle(0x52000000 | x - (x256 & 255) & 0xFFFFFF);
            }
            g.drawImage(im, x, y, 0);
        }
        if (min) {
            thoi(g);
        }
        g.setClip(0, 0, W, H);
        moMep(g, x0, x0 + rong, cy, CH + 12, buoc * 3 / 4);
    }

    private static Image[] mep;
    private static int mepR, mepC;

    /** hai dau day the toi dan vao mau nen (khong cat cut the) ; rong r, cao c */
    static void moMep(Graphics g, int x0, int x1, int cy, int c, int r) {
        if (mep == null || mepR != r || mepC != c) {
            Image[] m = new Image[2];
            for (int b = 0; b < 2; b++) {
                int[] p = new int[r * c];
                for (int x = 0; x < r; x++) {
                    int d = b == 0 ? r - x : x + 1, a = d * d * 255 / r / r;             // dam o ngoai, trong o trong
                    for (int y = 0; y < c; y++) {
                        p[y * r + x] = a << 24 | DAI;
                    }
                }
                m[b] = Image.createRGBImage(p, r, c, true);
            }
            mep = m;
            mepR = r;
            mepC = c;
        }
        g.drawImage(mep[0], x0, cy - c / 2, 0);
        g.drawImage(mep[1], x1 - r, cy - c / 2, 0);
    }

    /** nhan vat cua nguoi choi, chan tai (x, y), quay mat ve phia hop ; app: to gap 1,5 */
    private static void nguoi(Graphics g, int x, int y, boolean phai) {
        try {
            hn h = main.GameMidlet.i;
            if (h == null || h.e == null) {
                return;
            }
            if (hd()) {
                to(g, 384, x, y);
            }
            g.drawImage(ir.r, x, y - 1, 3);
            int n = h.e.size(), d = phai ? 0 : 2;
            for (int i = 0; i < n; i++) {
                ld p = fx.a(((hx) h.e.elementAt(i)).a);
                if (p != null) {
                    HdUi.vePhanAn(p, g, h.y > 1 ? 0 : h.y, x, y, d);
                }
            }
        } catch (Throwable e) {
        }
        if (hd()) {
            thoi(g);
        }
    }

    /** vach vang giua day, cao c */
    static void vach(Graphics g, int x, int cy, int c) {
        Image v = VeBan.anh("mh_vach");
        if (v != null && (hd() || c == 112)) {
            hinh(g, "mh_vach", c * 256 / 112, x, cy);
            return;
        }
        int t = cy - c / 2;
        g.setColor(0xFFD66A);
        g.fillRect(x, t, 1, c);
        g.fillTriangle(x - 5, t - 2, x + 6, t - 2, x, t + 4);
        g.fillTriangle(x - 5, t + c + 2, x + 6, t + c + 2, x, t + c - 4);
    }

    /** NAP + CHAY: day the quay o phia tren ; duoi: nguoi choi dung canh hop, nap bat len, anh sang hat tu hop len day the */
    private void veMo(Graphics g, Hop a, long nay) {
        boolean nap = tt == NAP;
        long t = nay - luc, tong = nap ? t : t + T_NAP;
        int cyD = cyDay(), day = Math.min(H - leD - 6, cyD + CH / 2 + (ngang ? 130 : 300)), co = ngang && hd() ? 226 : 256, hx = W / 2 + (ngang ? 26 : 34), hy = day - 56 * co / 256, tr = 22 * co / 256;   // man ngang: hop be hon chut cho nap mo khong bi day the che
        int u = em((int) Math.min(256, Math.max(0, (tong - 220) * 256 / 330))), len = u * (ngang ? 25 : 46) / 256, rung = tong < 220 ? VeBan.sin((int) (nay * 2 % 360)) * 3 / 1024 : 0;
        int k = VeBan.sin((int) (nay / 5 % 360));
        if (u > 0 && hd()) {
            hinhMo(g, "mh_tia1", vua(256 * (ngang ? 19 : 24) / 10 * u / 256 + 8, 160), hx, hy - tr - 2, pha(0x3A3018, 0xC79A3C, 150 + k * 70 / 1024));
        }
        nguoi(g, hx - (hd() ? 124 : 74), day, true);
        int kieu = nhanMoc ? moc.nhanKieu : a.kieu;
        hinh(g, "mh_than" + kieu, co, hx + rung, hy);
        if (u > 0) {
            hinhMo(g, "mh_sang", (256 + u * 5 / 2) * co / 256, hx, hy - tr - len / 2, 0xFFF3C4);
        }
        hinh(g, "mh_nap" + kieu, co, hx + rung, hy - len);
        for (int i = 0; u > 0 && i < 12; i++) {                     // dom sang bay tu hop len day the
            int q = (int) ((nay + i * 733) % 1500), x = hx - 48 + (i * 397 % 97) + VeBan.sin((q / 3 + i * 50) % 360) * 5 / 1024, y = hy - tr - q * (hy - tr - cyD - CH / 2) / 1500;
            khung(g, "mh_sao", (q / 90 + i) % 5, 16, x - 8, y - 8);
        }
        if (nap && tong > 220 && tong < 420) {
            CtHinh.mo(g, 0, 0, W, H, (int) ((420 - tong) * 110 / 200) << 24 | 0xFFF6DC);
        }
        int vt = nap ? viTri(0) : viTri(t), cy = cyD;
        if (nap) {                                                    // day the truot tu mep tren xuong
            int v = em((int) Math.min(256, Math.max(0, (t - 330) * 256 / (T_NAP - 330))));
            if (v == 0) {
                return;
            }
            cy -= (256 - v) * (cyD + CH / 2 + 12) / 256;
        }
        veDay(g, vt, cy);
        // vach giua: nay nhe moi khi qua 1 the
        int buoc = (CW + KHE) * 256, d = (vt + buoc / 2) % buoc, nghieng = !nap && t < tChay && d < 9 * 256 ? 2 - d / (4 * 256) : 0;
        vach(g, W / 2 - nghieng, cy, CH + 16);
        if (!ngang) {
            chuTo(g, nhanMoc ? moc.nhanTen : a.ten, W / 2, 28 + 10, 0, 340, W - 40);
        }
        if (nap) {
            return;
        }
        long w = t - tChay - T_DUNG;
        if (w > 0) {                                // the trung phong to dan ra giua man, nen toi lai
            int z = em((int) Math.min(256, w * 256 / T_TO)), y = cy + ((ngang ? H / 2 + 6 : H / 2 - 14) - cy) * z / 256;
            CtHinh.mo(g, 0, 28, W, H - 28, z * 200 / 256 << 24 | 0x05070B);
            if (hd()) {
                to(g, 256 + z * 230 / 256, W / 2, y);
            }
            g.drawImage(the(this.day[trung]), W / 2 - CW / 2, y - CH / 2, 0);
            if (hd()) {
                thoi(g);
            }
            if (w > T_TO - 160) {
                CtHinh.mo(g, 0, 0, W, H, (int) Math.min(255, (w - T_TO + 160) * 255 / 160) << 24 | chop(kqMau));
            }
        } else if (tuMo) {
            veDung(g);
        } else if (t > 900 && t < tChay - 300) {
            VeBan.nut(g, rBo[0], rBo[1], rBo[2], rBo[3], 0x3A475A, "Bỏ qua", true);
        }
    }

    // ---- hien mon trung
    private void veHien(Graphics g, Hop a, long nay) {
        long t = nay - luc;
        int m = nhanMoc ? moc.nhanNgoc : kqMau, cx = W / 2, cy = ngang ? H / 2 + 6 : H / 2 - 14, goc = (int) (nay / 60 % 360);
        int[] TOI = nhanMoc ? MhMoc.TOI : MoHop.TOI, TIA = nhanMoc ? MhMoc.TIA : MoHop.TIA, CHU = nhanMoc ? MhMoc.CHU : MoHop.CHU;
        g.setColor(TOI[m]);
        g.fillRect(0, 0, W, H);
        if (hd() && VeBan.anh("mh_tia1") != null) {         // tia sang mem mau cua mon, sang toi nhe theo nhip
            int R = vua((int) ((W + H) * 256L * 62 / 100 / 80), 160), k = VeBan.sin((int) (nay / 14 % 360));
            hinhMo(g, "mh_tia1", R, cx, cy, pha(TOI[m], TIA[m], 196 + k * 60 / 1024));
        } else {
            g.setColor(TIA[m]);
            int R = W + H;
            for (int i = 0; i < 14; i++) {              // tia sang quay cham
                int b = goc * 10 + i * 3600 / 14, c = b + 126;
                g.fillTriangle(cx, cy, cx + (int) ((long) R * cos10(b) >> 10), cy + (int) ((long) R * sin10(b) >> 10), cx + (int) ((long) R * cos10(c) >> 10), cy + (int) ((long) R * sin10(c) >> 10));
            }
        }
        int nho = Math.min(W, H - 90), s = ngang ? Math.min(150, H - 120) : Math.min(W * 72 / 100, 170);
        hinhMo(g, "mh_sang", vua(s * 256 / 26, 64), cx, cy, TIA[m]);
        hinhMo(g, "mh_sang", s * 256 / 52, cx, cy, pha(CHU[m], 0xFFFFFF, 150));
        boolean huy = m == 5 && t < 900 && !nhanMoc;            // mon vang: huy chuong hien truoc, chop sang roi lo mon
        int u = (int) Math.min(256, (huy ? t : m == 5 && !nhanMoc ? t - 900 : t) * 256 / 380), q = u < 256 ? 150 + em(u) * 122 / 256 : 256 + (int) Math.max(0, 16 - (t - (m == 5 && !nhanMoc ? 1280 : 380)) / 14);
        int to = hd() ? s * q / 256 : s;                // phong bang co o ve (lenh phong ca lop khong di cung lenh phong 1 hinh)
        if (huy) {
            hinh(g, "mh_huy", hd() ? 2 * q : 256, cx, cy);
        } else {
            OAnh.phong = 4;                                // hinh be phong qua 4 lan thi nhin ro hat
            boolean co = veMon(g, kqItem, cx, cy, kqItem < 0 ? to * 3 / 4 : to, kqItem < 0 ? to * 3 / 4 : to, true);
            OAnh.phong = OAnh.PHONG_MAX;
            if (!co) {
                chu(g, "...", cx, cy - 6, 2, 0);
            }
        }
        for (int i = 0; i < (m >= 3 ? 16 : 8); i++) {          // sao lap lanh quanh mon
            int k = (int) ((nay + i * 397) / 90 % 14), b = i * 1447 + (int) ((nay + i * 397) / 1260) * 811, r = s * (45 + (b >> 3) % 40) / 100;
            if (k < 5) {
                khung(g, "mh_sao", k, 16, cx + (r * VeBan.cos(b) >> 10) - 8, cy + (r * VeBan.sin(b) >> 10) - 8);
            }
        }
        if (huy) {
            if (t > 740) {
                CtHinh.mo(g, 0, 0, W, H, (int) Math.min(255, (t - 740) * 255 / 160) << 24 | chop(m));
            } else if (t < 200) {                       // anh chop tan dan roi moi thay huy chuong
                CtHinh.mo(g, 0, 0, W, H, (int) (255 - t * 255 / 200) << 24 | chop(m));
            }
        } else {
            chuTo(g, tenMon(kqItem, kqSl, kqHan), cx, ngang ? 38 : Math.max(36, cy - s / 2 - 44), CHU[m], 380, W - 30);
            if (kqBo && t > 500) {
                chu(g, "Đồ có hạn, đã tự xóa", cx, Math.min(cy + s / 2 + 8, rLai[1] - main.a.L.a() - 6), 2, 0xFFB0A0);
            } else if (kqDoi > 0 && t > 500) {
                chuTo(g, "Đã có: +" + VeBan.so(kqDoi) + " lượng", cx, Math.min(cy + s / 2 + 8, rLai[1] - main.a.L.a() * 3 / 2 - 6), 0xFFE27A, 280, W - 30);
            }
            if (nhanMoc && kqDoi == 0 && t > 300) {
                chu(g, moc.tieuNhan(), cx, Math.min(cy + s / 2 + 8, rLai[1] - main.a.L.a() - 6), 2, 0xFFE27A);
            }
            long w = m == 5 && !nhanMoc ? t - 900 : t;
            if (w < 200) {
                CtHinh.mo(g, 0, 0, W, H, (int) (255 - w * 255 / 200) << 24 | (nhanMoc ? pha(TIA[m], 0xFFFFFF, 64) : chop(m)));
            }
        }
        if (nhieu) {
            return;
        }
        if (nhanMoc) {
            if (t > 700) {
                VeBan.nut(g, W / 2 - 70, rXong[1], 140, rXong[3], 0xE09A1E, "Xong", true);
            }
            return;
        }
        if (tuMo) {
            veDung(g);
            return;
        }
        if (t > (m == 5 ? 1700 : 700)) {
            VeBan.nut(g, rLai[0], rLai[1], rLai[2], rLai[3], giu && trong(rLai, px, py) ? 0xB97A12 : 0xE09A1E, soMo > 1 ? chuMo(a, soMo, rLai[2] - 10) : "Mở tiếp: " + (a.gia >= 1000000 ? VeBan.gon(a.gia) + (a.loaiTien == 0 ? " xu" : " lượng") : gia(a)), true);
            VeBan.nut(g, rXong[0], rXong[1], rXong[2], rXong[3], 0x3A475A, "Xong", true);
        }
    }

    private static int net;

    /** he so phong q / 256 cho hinh canh {@code canh} diem: may ve khong phong duoc o dich qua 1600 x 1600 diem anh that */
    static int vua(int q, int canh) {
        if (net == 0) {
            try {
                net = Math.max(1, Integer.parseInt(System.getProperty("j2n.hdk")));
            } catch (Throwable e) {
                net = 2;
            }
        }
        return Math.min(q, 1590 * 256 / canh / net);
    }

    /** tron 2 mau: k = 0 mau a, 256 mau b */
    /** mau anh chop luc lo mon: theo mau cua mon, khong trang loa */
    private static int chop(int m) {
        return pha(TIA[m], 0xFFFFFF, 64);
    }

    static int pha(int a, int b, int k) {
        int r = 0;
        for (int d = 0; d <= 16; d += 8) {
            int x = a >> d & 255, y = b >> d & 255;
            r |= (x + (y - x) * k / 256 & 255) << d;
        }
        return r;
    }

    private static int cos10(int b) {
        return sin10(b + 900);
    }

    /** 1024 * sin, goc 1/10 do */
    private static int sin10(int b) {
        b %= 3600;
        if (b < 0) {
            b += 3600;
        }
        int d = b / 10, l = b % 10, x = VeBan.sin(d), y = VeBan.sin(d + 1);
        return x + (y - x) * l / 10;
    }

    // ------------------------------------------------------------------ cham, phim

    private void doiHop(int d) {
        if (tt == XEM && hop.length > 1) {
            chon = (chon + d + hop.length) % hop.length;
            cuon = 0;
            xemO = -1;
        }
    }

    protected void pointerPressed(int x, int y) {
        px = x;
        py = y;
        giu = true;
        keo = false;
        cuon0 = cuon;
        bangCuon0 = bangCuon;
        moc.nhan(x, y);
        qua = 0;
    }

    protected void pointerDragged(int x, int y) {
        if (tt == BANG && trong(rBang, px, py)) {
            if (Math.abs(y - py) > 6) {
                keo = true;
            }
            if (keo) {
                bangCuon = Math.max(0, Math.min(bangMax, bangCuon0 + py - y));
            }
        } else if (tt == XEM && trong(rLuoi, px, py)) {
            if (Math.abs(y - py) > 6) {
                keo = true;
            }
            if (keo) {
                cuon = Math.max(0, Math.min(cuonMax, cuon0 + py - y));
            }
        } else if (tt == MOC && moc.trongLuoi(px, py)) {
            if (Math.abs(y - py) > 6) {
                keo = true;
            }
            if (keo) {
                moc.keo(py - y);
            }
        } else if ((tt == XEM || tt == MOC) && !keo && Math.abs(x - px) > 50 && y > 28) {
            keo = true;
            if (tt == MOC) {
                moc.sang(x < px ? 1 : -1);
            } else {
                doiHop(x < px ? 1 : -1);
            }
        }
    }

    protected void pointerReleased(int x, int y) {
        giu = false;
        if (keo) {
            keo = false;
            return;
        }
        if (y < 30 && x > rDong[0] - 6 && trong(rDong, px, py)) {
            if (tt == MOC) {
                tt = XEM;
            } else {
                dong();
            }
        } else if (trong(rLoa, x, y)) {
            MhAm.doi();
        } else if (tt == XEM) {
            if (trong(rMo, x, y) && trong(rMo, px, py)) {
                bamMo();
            } else if (trong(rAuto, x, y) && trong(rAuto, px, py)) {
                bamTu();
            } else if (trong(rTru, x, y)) {
                soMo = Math.max(1, soMo - 1);
            } else if (trong(rCong, x, y)) {
                soMo = Math.min(moToiDa, soMo + 1);
            } else if (trong(rSo, x, y)) {
                moNhap();
            } else if (trong(rTruoc, x, y)) {
                doiHop(-1);
            } else if (trong(rSau, x, y)) {
                doiHop(1);
            } else if (trong(rTu, x, y)) {
                doiTu();
            } else if (moc.n > 0 && trong(moc.rThanh, x, y) && trong(moc.rThanh, px, py)) {
                moc.mo(x);
                tt = MOC;
            } else {
                int o = oTai(x, y);
                xemO = o == xemO ? -1 : o;
            }
        } else if (tuMo && (tt == CHAY || tt == NAP || tt == HIEN || tt == CHO)) {
            if (trong(rBo, x, y)) {
                bamTu();
            }
        } else if (tt == CHAY && trong(rBo, x, y)) {
            boQua();
        } else if (tt == HIEN && nhieu) {
            if (System.currentTimeMillis() - luc > 500) {
                hetNhieu();
            }
        } else if (tt == BANG) {
            if (trong(rLai, x, y) && trong(rLai, px, py)) {
                bamMo();
            } else if (trong(rXong, x, y)) {
                tt = XEM;
            } else if (moc.n > 0 && trong(moc.rThanh, x, y)) {
                moc.mo(x);
                tt = MOC;
            } else {
                int o = oBang(x, y);
                bangXem = o == bangXem ? -1 : o;
            }
        } else if (tt == MOC) {
            moc.tha(x, y, px, py);
        } else if (tt == HIEN && nhanMoc) {
            if (System.currentTimeMillis() - luc > 700) {
                nhanMoc = false;
                tt = XEM;
            }
        } else if (tt == HIEN && hetHien()) {
            if (trong(rLai, x, y) && trong(rLai, px, py)) {
                bamMo();
            } else if (trong(rXong, x, y)) {
                tt = XEM;
            }
        }
    }

    private void doiTu() {
        tuXoa = !tuXoa;
        gui(C_TU, new byte[]{(byte) (tuXoa ? 1 : 0)});
        bao(tuXoa ? "Đã bật: mở trúng đồ có hạn thì bỏ luôn, không vào rương." : "Đã tắt: đồ có hạn vào rương như thường.");
    }

    private boolean hetHien() {
        return System.currentTimeMillis() - luc > (kqMau == 5 ? 1700 : 700);
    }

    private void boQua() {
        long t = System.currentTimeMillis() - luc;
        if (t > 900 && t < tChay - 300) {
            hien(System.currentTimeMillis());
        }
    }

    protected void keyPressed(int k) {
        int ga = 0;
        try {
            ga = getGameAction(k);
        } catch (Throwable e) {
        }
        if (tuMo && tt != XEM) {                             // dang tu mo: phim nao cung la Dung
            tuDung = true;
            return;
        }
        if (tt == BANG) {
            if (k == -7 || k == -22 || k == KEY_POUND) {
                tt = XEM;
            } else if (ga == FIRE || k == KEY_NUM5 || k == -5 || k == -6 || k == -21) {
                bamMo();
            } else if (ga == UP || k == KEY_NUM2) {
                bangCuon = Math.max(0, bangCuon - 40);
            } else if (ga == DOWN || k == KEY_NUM8) {
                bangCuon = Math.min(bangMax, bangCuon + 40);
            }
            return;
        }
        if (tt == HIEN && nhieu) {
            hetNhieu();
            return;
        }
        if (tt == HIEN && nhanMoc) {
            if (System.currentTimeMillis() - luc > 700) {
                nhanMoc = false;
                tt = XEM;
            }
            return;
        }
        if (tt == MOC) {
            boolean lui = k == -7 || k == -22 || k == KEY_POUND, ok = !lui && (ga == FIRE || k == KEY_NUM5 || k == -5 || k == -6 || k == -21);
            if (moc.phim(ok, lui, ga == LEFT || k == KEY_NUM4 ? -1 : ga == RIGHT || k == KEY_NUM6 ? 1 : 0, ga == UP || k == KEY_NUM2 ? -1 : ga == DOWN || k == KEY_NUM8 ? 1 : 0)) {
                tt = XEM;
            }
            return;
        }
        if (tt == XEM && k == KEY_NUM7 && moc.n > 0) {             // 7: thanh tich luong
            moc.mo(-1);
            tt = MOC;
            return;
        }
        if (tt == XEM && (k == KEY_NUM0 || k == KEY_NUM9 || k == KEY_NUM1 || k == KEY_NUM3)) {       // 0 nhap so, 9 tu mo, 1 bot, 3 them
            if (k == KEY_NUM0) {
                moNhap();
            } else if (k == KEY_NUM9) {
                bamTu();
            } else {
                soMo = Math.max(1, Math.min(moToiDa, soMo + (k == KEY_NUM1 ? -1 : 1)));
            }
            return;
        }
        if (k == -7 || k == -22 || k == KEY_POUND) {
            if (tt == HIEN) {
                tt = XEM;
            } else {
                dong();
            }
        } else if (ga == FIRE || k == KEY_NUM5 || k == -5 || k == -6 || k == -21) {
            if (tt == CHAY) {
                boQua();
            } else if (tt == XEM || tt == HIEN && hetHien()) {
                bamMo();
            }
        } else if (k == KEY_STAR && tt == XEM) {
            doiTu();
        } else if (ga == LEFT || k == KEY_NUM4) {
            doiHop(-1);
        } else if (ga == RIGHT || k == KEY_NUM6) {
            doiHop(1);
        } else if (ga == UP || k == KEY_NUM2) {
            cuon = Math.max(0, cuon - 40);
        } else if (ga == DOWN || k == KEY_NUM8) {
            cuon = Math.min(cuonMax, cuon + 40);
        }
    }

    protected void keyRepeated(int k) {
        int ga = 0;
        try {
            ga = getGameAction(k);
        } catch (Throwable e) {
        }
        if (ga == UP || ga == DOWN || k == KEY_NUM2 || k == KEY_NUM8) {
            keyPressed(k);
        }
    }
}
