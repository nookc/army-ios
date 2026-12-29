import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.InputStream;
import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Display;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.Graphics;
import javax.microedition.rms.RecordStore;

/**
 * Ban 72 - CHIEN TRUONG SINH TON (quan tri 25/12: map rong, boss phai di san, tim tran ~10 nguoi, bo thu, ~10 phut, Top 1 vao bang xep hang ; co khu cho, di don hoac doi 2,
 * nhay du tay khong roi nhat sung, loa mic). Man rieng (Canvas rieng nhu ban Tai xiu): sanh -> khu cho -> tran. Kenh 119, lenh con 100..107, 110..113 (may chu:
 * avatar.fashion.DaoBoss), 108, 109 la loa mic (CtLoa). App: canh 3D (CtVe3) ; jar may Java: nhin tu tren xuong (CtVe2). Luong ve lam het viec cua 1 khung.
 */
public final class CtGame extends Canvas implements Runnable {
    static final int C_VAO = 100, C_TIM = 101, C_DI = 102, C_BAN = 103, C_CHIEU = 104, C_THOAT = 105, C_HANG = 106, C_NHAT = 110, C_DOI = 112, C_CHAT = 113;
    /** may chu -> app: mo che do nay, nhay du, duoc moi vao doi, ban be dang online, chat */
    static final int S_MO = 107, S_NHAY = 110, S_MOI = 111, S_BAN = 112, S_CHAT = 113, S_CUOI = 119;
    /** viec trong goi C_DOI */
    static final int V_MOI = 0, V_MOI_TEN = 1, V_NHAN = 2, V_TU_CHOI = 3, V_ROI = 4, V_SAN = 5, V_BAN_BE = 6;
    /** vai cua ngon tay */
    private static final int V_KHONG = 0, V_CAN = 1, V_NHIN = 2, V_BAN = 3, V_PHIM = 4, V_NUT = 5, V_CUON = 6, V_CUU = 7, V_LOA = 8, V_XOAY = 9;
    static CtGame inst;
    /** dang cho may chu tra loi de mo man */
    private static long xinT;

    private Displayable prev;
    private volatile boolean chay;
    CtTran tran;
    private BanDo3D map;
    private CtVe3 ve3;
    private CtVe2 ve2;
    private CtBo b;
    private int leT, leP, leD;
    /** app man DOC (ban 75): 0 chua xin xoay ngang, 1 dang cho man xoay, 2 xong ; da xin xoay thi luc dong phai tra ve man doc */
    private int manXoay;
    private boolean daXoay;
    private long xoayT, leLuc;
    /** bang ket qua vua hien: chua nhan bam trong ngan nay ms (tay dang bam ban, dang day can) */
    private static final int KQ_CHO = 2100;
    private boolean nap, loiNap, daVeTai, dongRoi;
    private long khungT, taiT, hienT;
    // ---- sanh
    int bat = 1, can = 10, choi;
    boolean doiBat = true;
    int[] tk = new int[5];
    long sanhT, baoT = -99999, xinSanhT;
    String bao;
    private CtNv toiNv;
    /** app: xoay, phong to, ngam ky nhan vat o sanh */
    final CtXem xem = new CtXem();
    private CtNv[] sanhNg;
    private boolean daChao;
    /** 0 don, 1 doi 2 (nho trong may) ; vua bam Tim tran, cho may chu dua vao khu cho */
    int kieu = docKieu();
    long timT = -99999;
    // ---- doi 2 o sanh: dong doi (banTT: 0 dang vao, 1 san sang, 2 chua, 3 trong tran, 4 mat mang)
    boolean coDoi, laChu, toiSan;
    int banUid, banTT;
    CtNv banNv;
    /** loi moi dang hien trong sanh */
    int moiUid = -1;
    /** loi moi hien len man tu luc nao (0 = chua hien) ; hai nut cua no */
    private long moiHien;
    final int[] m1 = new int[4], m2 = new int[4];
    String moiTen = "";
    private long moiT;
    // ---- bang ban be dang online
    boolean banMo, banCo;
    int banCuon, banMax, banChon;
    int[] bId = new int[0], bTT = new int[0];
    String[] bTen = new String[0];
    long[] bMoi = new long[0];
    // ---- go chu (chat, ten nguoi moi)
    final CtGo go = new CtGo();
    private int loaKieu = -1;
    /** luong mang nhan tran moi: dong thanh go chu o luong ve */
    private volatile boolean tatGo;
    // ---- bang xep hang
    boolean hangMo, hangCo;
    int hangKieu, hangCuon, hangMax, hX, hY;
    int[] hangId = new int[0], hangA = new int[0], hangB = new int[0];
    String[] hangTen = new String[0];
    /** so cua minh trong bang dang xem: hang (0 = chua co), top 1, ha guc */
    int[] hangToi = new int[3];
    // ---- nut chu (x y w h), ngon tay
    final int[] r1 = new int[4], r2 = new int[4], r3 = new int[4], r4 = new int[4], r5 = new int[4], r6 = new int[4], r7 = new int[4];
    boolean banDoTo, hoiThoat, xemTiep;
    private final int[] vai = new int[2], nx = new int[2], ny = new int[2], dx0 = new int[2], dy0 = new int[2];
    int canTX, canTY, canNX, canNY;
    long chieuBam = -9999;
    // ---- phim cung
    private boolean kLen, kXuong, kTrai, kPhai, kBan, kXoayT, kXoayP;

    private CtGame() {
    }

    // ------------------------------------------------------------------ mo / dong / mang

    private static long dongLuc;

    /** may chu bao mo (goi 107): vua chon Chien Truong Sinh Ton o San bay, hoac dang nhap lai ma tran cu con dang danh */
    static void xin() {
        if (inst == null) {
            xinT = System.currentTimeMillis();
            gui(C_VAO, null);
        }
    }

    /** lenh ve doi: viec + ma nguoi */
    static void doi(int viec, int uid) {
        gui(C_DOI, new byte[]{(byte) viec, (byte) (uid >> 24), (byte) (uid >> 16), (byte) (uid >> 8), (byte) uid});
    }

    /** lenh kem 1 dong chu ; viec < 0: khong co byte viec */
    static void guiChu(int sub, int viec, String s) {
        try {
            java.io.ByteArrayOutputStream b = new java.io.ByteArrayOutputStream();
            DataOutputStream o = new DataOutputStream(b);
            if (viec >= 0) {
                o.writeByte(viec);
            }
            o.writeUTF(s);
            gui(sub, b.toByteArray());
        } catch (Throwable e) {
        }
    }

    private static final String KHO = "avct";

    /** lua chon don / doi 2 lan truoc */
    private static int docKieu() {
        int k = 0;
        try {
            RecordStore r = RecordStore.openRecordStore(KHO, true);
            if (r.getNumRecords() > 0) {
                byte[] b = r.getRecord(1);
                k = b != null && b.length > 0 && b[0] == 1 ? 1 : 0;
            }
            r.closeRecordStore();
        } catch (Throwable e) {
        }
        return k;
    }

    void datKieu(int k) {
        if (k == kieu || k == 1 && !doiBat) {
            return;
        }
        kieu = k;
        CtAm.keu(CtAm.NUT, 50);
        try {
            byte[] b = {(byte) k};
            RecordStore r = RecordStore.openRecordStore(KHO, true);
            if (r.getNumRecords() > 0) {
                r.setRecord(1, b, 0, 1);
            } else {
                r.addRecord(b, 0, 1);
            }
            r.closeRecordStore();
        } catch (Throwable e) {
        }
    }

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

    private static synchronized void mo() {
        if (inst != null) {
            return;
        }
        try {
            CtGame o = new CtGame();
            o.setFullScreenMode(true);
            Display disp = Display.getDisplay(main.GameMidlet.h);
            o.prev = disp.getCurrent();
            o.docLe();
            CtChinh.mo = false;
            inst = o;
            o.chay = true;
            o.taiT = System.currentTimeMillis();
            disp.setCurrent(o);
            new Thread(o).start();
        } catch (Throwable t) {
            System.out.println("[Ct] mo: " + t);
            inst = null;
        }
    }

    /** le man hinh (tai tho, goc bo tron) theo diem logic ; true = vua doi */
    private boolean docLe() {
        int a = leT, b = leP, c = leD;
        try {
            String le = System.getProperty("j2n.le");
            if (le != null && le.length() > 0) {
                int[] v = new int[5];
                int p = 0;
                for (int i = 0; i < 5; i++) {
                    int k = le.indexOf(',', p);
                    v[i] = Integer.parseInt(k < 0 ? le.substring(p) : le.substring(p, k));
                    if (k < 0) {
                        break;
                    }
                    p = k + 1;
                }
                leT = v[0];
                leP = v[1];
                leD = v[2];
            }
        } catch (Throwable e) {
        }
        return a != leT || b != leP || c != leD;
    }

    /** app man doc: xin xoay ngang o khung ve dau tien, cho man xoay xong (toi da 2,5 giay, khong xoay duoc thi choi man doc nhu cu). true = chua ve gi */
    private boolean choXoay(Graphics g, int w, int h, long nay) {
        if (manXoay == 0) {
            manXoay = 2;
            if (h > w && CtVe3.co() && CtVe3.xoay(g, true)) {
                manXoay = 1;
                daXoay = true;
                xoayT = nay;
            }
        }
        if (manXoay == 1 && (w > h || nay - xoayT > 2500)) {
            manXoay = 2;
        }
        if (nay - leLuc > 400) {                                    // le tai tho: toi sau co man vai khung, va doi ben khi lat nguoc may
            leLuc = nay;
            if (!CtChinh.mo && docLe()) {
                b = new CtBo(w, h, leT, leP, leD, hasPointerEvents());
            }
        }
        return manXoay == 1;
    }

    /** TuDong.tin: lenh 100..119 tu may chu (luong mang), tru 108, 109 */
    static void tin(int sub, DataInputStream d) throws java.io.IOException {
        CtGame o = inst;
        if (sub == S_MO) {
            xin();
            return;
        }
        if (sub == S_MOI) {
            int uid = d.readInt();
            String ten = d.readUTF();
            if (o == null) {                                        // dang o cho khac trong game: hop Co / Khong cua game
                java.util.Vector v = new java.util.Vector();
                v.addElement(new by(kf.o, new CtMoi(uid, true)));
                v.addElement(new by(kf.p, new CtMoi(uid, false)));
                main.a.a(ten + " mời bạn vào đội Chiến Trường Sinh Tồn. Vào chung?", v);
            } else {
                o.moiTen = ten;
                o.moiT = System.currentTimeMillis();
                o.moiUid = uid;
                CtAm.keu(CtAm.THUONG, 60);
            }
            return;
        }
        if (sub == 100 && o == null) {
            if (xinT == 0 || System.currentTimeMillis() - xinT > 15000) {
                return;
            }
            xinT = 0;
            if (d.readByte() == 0) {
                return;                                             // may chu vua dong che do nay
            }
            mo();
            gui(C_VAO, null);                                       // xin lai de co du lieu sanh
            return;
        }
        if (sub == 101 && o == null) {                              // rot mang vao lai giua tran
            if (xinT == 0 && Math.abs(System.currentTimeMillis() - dongLuc) < 8000) {
                gui(C_THOAT, new byte[]{1});                        // vua bam X, tran mo tre: bo
                return;
            }
            xinT = 0;
            mo();
            o = inst;
        }
        if (o == null) {
            return;
        }
        CtTran tr = o.tran;                                         // luong ve co the bo tran bat cu luc nao
        switch (sub) {
            case CtTai.LENH:
                if (o.goi != null) {
                    o.goi.tin(d);
                }
                break;
            case 100:
                o.tinSanh(d);
                break;
            case 101: {
                BanDo3D m = o.banDo();
                CtTran t = new CtTran(d, m);
                t.phang = !CtVe3.co();
                o.hangMo = o.banMo = o.banDoTo = o.hoiThoat = o.xemTiep = false;
                o.timT = -99999;
                o.moiUid = -1;
                o.tatGo = true;
                o.nhaHet();
                o.tran = t;
                break;
            }
            case S_NHAY:
                if (tr != null && tr.cho) {
                    o.giuDi();
                    o.tatGo = true;
                    tr.nhay(d);
                }
                break;
            case S_CHAT:
                if (tr != null) {
                    tr.chat(d.readByte(), d.readUTF());
                } else {
                    int id = d.readByte();
                    String chu = d.readUTF();
                    CtNv v = id == (o.coDoi && !o.laChu ? 1 : 0) ? o.toiNv : o.banNv;
                    if (v != null) {
                        v.noi = chu;
                        v.noiT = System.currentTimeMillis();
                    }
                }
                break;
            case S_BAN: {
                int n = d.readByte();
                int[] id = new int[n], tt = new int[n];
                String[] ten = new String[n];
                for (int i = 0; i < n; i++) {
                    id[i] = d.readInt();
                    ten[i] = d.readUTF();
                    tt[i] = d.readByte();
                }
                o.bId = new int[0];
                o.bTen = ten;
                o.bTT = tt;
                o.bMoi = new long[n];
                o.bId = id;
                o.banCo = true;
                break;
            }
            case 102:
                if (tr != null) {
                    tr.anh(d);
                }
                break;
            case 103:
                if (tr != null) {
                    tr.suKien(d);
                }
                break;
            case 104:
                if (tr != null) {
                    tr.ketQua(d);
                    o.nhaHet();
                    o.banDoTo = o.hoiThoat = false;
                }
                break;
            case 105: {
                int kieu = d.readByte(), n = d.readByte();
                int[] id = new int[n], a = new int[n], c = new int[n];
                String[] ten = new String[n];
                for (int i = 0; i < n; i++) {
                    id[i] = d.readInt();
                    ten[i] = d.readUTF();
                    a[i] = d.readInt();
                    c[i] = d.readInt();
                }
                int[] k2 = new int[5];
                for (int i = 0; i < 5; i++) {
                    k2[i] = d.readInt();
                }
                int[] m = {k2[4], k2[1], k2[2]};                    // dong "Bạn" cua dung bang nay: hang, top 1, ha guc
                for (int i = 0; i < 3 && d.available() > 3; i++) {
                    m[i] = d.readInt();
                }
                if (kieu == o.hangKieu) {
                    o.hangId = new int[0];
                    o.hangTen = ten;
                    o.hangA = a;
                    o.hangB = c;
                    o.hangId = id;
                    o.hangToi = m;
                    o.hangCo = true;
                    o.tk = k2;
                }
                break;
            }
            case 106:
                o.bao = d.readUTF();
                o.baoT = System.currentTimeMillis();
                o.timT = -99999;
                break;
            default:
                break;
        }
    }

    private void tinSanh(DataInputStream d) throws java.io.IOException {
        bat = d.readByte();
        can = d.readByte();
        doiBat = d.readByte() != 0;
        choi = d.readShort();
        int[] k = new int[5];
        for (int i = 0; i < 5; i++) {
            k[i] = d.readInt();
        }
        tk = k;
        sanhT = System.currentTimeMillis();
        int co = d.readByte();
        if (co != 0) {
            int uid = d.readInt();
            String ten = d.readUTF();
            int tt = d.readByte();
            java.util.Vector m = new java.util.Vector();
            for (int i = d.readByte(); i > 0; i--) {
                m.addElement(new hx(d.readShort()));
            }
            CtNv v = banNv;
            if (v == null || uid != banUid) {
                v = new CtNv(1, 101);
            }
            if (!giong(v.mac, m) && m.size() > 0) {                 // doi do: giu hinh cu toi khi do moi tai du roi dung lai
                v.mac = m;
                v.hinhLan = Math.min(v.hinhLan, 1);
                v.hinhDu = 0;
                v.hinhT = 0;
                v.macTam = null;
                v.vaoT = sanhT;
            }
            v.ten = ten.length() > 0 || v.ten.length() == 0 ? ten : v.ten;
            banUid = uid;
            banNv = v;
            banTT = tt;
            if (tran == null) {                                     // dang trong tran (vua dang nhap lai): so 0, 1 la nguoi khac trong tran
                CtLoa.ten((co & 2) != 0 ? 1 : 0, v.ten);
            }
            if (!coDoi && tran == null) {
                CtAm.keu(CtAm.THUONG, 70);
                banMo = false;
                moiUid = -1;
            }
        } else {
            banNv = null;
            banTT = 0;
        }
        laChu = (co & 2) != 0;
        toiSan = (co & 4) != 0;
        coDoi = co != 0;
        CtTran t0 = tran;
        if (t0 != null && t0.kq == null && sanhT - t0.nhanLuc > (t0.cho ? 1500 : 3000)) {      // may chu khong con giu minh trong tran nay
            boolean c = t0.cho;
            tran = null;
            nhaHet();
            toiNv = null;
            if (!c) {
                bao = "Mất mạng quá lâu nên đã rời trận";
                baoT = sanhT;
            }
        }
    }

    private static boolean giong(java.util.Vector a, java.util.Vector b) {
        if (a == null || a.size() != b.size()) {
            return false;
        }
        for (int i = 0; i < a.size(); i++) {                        // hinh da xep theo lop nen so khong ke thu tu
            boolean co = false;
            for (int k = 0; k < b.size() && !co; k++) {
                co = ((hx) a.elementAt(i)).a == ((hx) b.elementAt(k)).a;
            }
            if (!co) {
                return false;
            }
        }
        return true;
    }

    /** goi do hoa vua tai co mang tep rieng: ban do va tieng nap tu truoc phai nap lai theo goi */
    static void napLai() {
        CtGame o = inst;
        if (o == null || o.tran != null) {
            return;
        }
        BanDo3D cu = o.map;
        o.map = null;
        if (o.banDo() == null) {
            o.map = cu;
        }
        CtAm.dong();
        CtAm.nap();
        CtVe3.napSo();
        CtHinh.dong();
    }

    private synchronized BanDo3D banDo() {
        if (map == null) {
            try {
                InputStream in = CtHinh.tep("/ct/dao3d.bin");
                map = new BanDo3D(in);
                in.close();
            } catch (Throwable e) {
                System.out.println("[Ct] ban do: " + e);
            }
        }
        return map;
    }

    int toiId() {
        return main.GameMidlet.i == null ? -1 : main.GameMidlet.i.w;
    }

    static String so(long v) {
        return VeBan.so(v);
    }

    /** dong man, ve lai cho vua o truoc do */
    void dong() {
        if (!chay) {
            return;
        }
        chay = false;
        dongLuc = System.currentTimeMillis();
        go.tat();
        gui(C_THOAT, new byte[]{1});
        inst = null;
        if (daXoay) {
            CtVe3.xoay(null, false);                                // truoc khi man game hien lai: man game ve theo co man doc
        }
        try {
            Display disp = Display.getDisplay(main.GameMidlet.h);
            disp.setCurrent(prev != null ? prev : main.a.a);
        } catch (Throwable t) {
        }
    }

    public void run() {
        try {
            banDo();
            CtAm.nap();
        } catch (Throwable e) {
        }
        long g = System.currentTimeMillis();
        while (chay) {
            long t0 = System.currentTimeMillis();
            if (t0 - taiT > 3000 && !kt.a().b()) {                  // mat ket noi / dang nhap noi khac: dong man de hop thoai cua game (nam phia sau) hien ra
                dong();
                dongLuc = 0;                                        // khong phai nguoi choi tu dong: dang nhap lai la vao thang tran cu
                break;
            }
            try {
                if (main.a.v != null && main.a.v == main.a.s && kf.aO.equals(main.a.s.d)) {      // mat ket noi: hop cua game nam duoi man nay
                    dong();
                    dongLuc = 0;
                    break;
                }
                if (t0 - hienT > 400) {                             // may Java: app bi tam dung roi mo lai -> startApp() hien man game de len man dao: dua man dao len lai
                    hienT = t0;
                    Display dp = Display.getDisplay(main.GameMidlet.h);
                    Displayable dang = dp.getCurrent();
                    if (dang == main.a.a && chay && inst == this) {
                        nhaHet();
                        dp.setCurrent(this);
                    }
                }
                if (tran == null && t0 - xinSanhT > 20000) {        // sanh: lau lau hoi lai cho chac
                    xinSanhT = t0;
                    if (t0 - sanhT > 9000) {
                        gui(C_VAO, null);
                    }
                }
                repaint();
                serviceRepaints();
            } catch (Throwable e) {
            }
            long d = System.currentTimeMillis() - t0;
            int ky = ve3 != null && ve3.nhip == 2 ? 33 : 16;        // may khong giu noi 60 khung / giay thi chay deu 30: khong cai nhanh cai cham
            try {
                Thread.sleep(d < ky - 2 ? ky - d : 2);
            } catch (InterruptedException e) {
            }
        }
        CtLoa.ra();
        CtAm.dong();
        if (tho != null) {
            tho.dung();
        }
        // tra bo nho cua may 3D o luong ve
        try {
            Display.getDisplay(main.GameMidlet.h).callSerially(new CtDon(ve3));
        } catch (Throwable e) {
        }
        for (int i = 0; daXoay && i < 60 && inst == null; i++) {    // man game nap khu o phia sau luc may dang xoay ngang thi giu nham co man ngang: man ve doc roi thi do lai
            try {
                Thread.sleep(100);
                if (main.a.a.getHeight() > main.a.a.getWidth()) {
                    if (main.a.m > main.a.n) {
                        Display.getDisplay(main.GameMidlet.h).callSerially(new CtDon());
                    }
                    break;
                }
            } catch (Throwable e) {
                break;
            }
        }
    }

    // ------------------------------------------------------------------ ve

    protected void paint(Graphics g) {
        int w = getWidth(), h = getHeight();
        long nay = System.currentTimeMillis();
        g.setClip(0, 0, w, h);
        boolean cham = hasPointerEvents();
        if (b == null || !b.la(w, h, cham)) {
            CtChinh.mo = false;                                     // man vua xoay: bo cuc khac, bo phan dang chinh do
            b = new CtBo(w, h, leT, leP, leD, cham);
            nhaHet();
        }
        if (!chay || choXoay(g, w, h, nay)) {
            g.setColor(0);
            g.fillRect(0, 0, w, h);
            return;
        }
        try {
            if (!nap) {
                tai(g, w, h, nay);
                return;
            }
            float dt = gioDeu(nay);
            nay = khungT;
            CtTran t = tran;
            r3[2] = r4[2] = r5[2] = r6[2] = r7[2] = 0;
            if (tatGo) {
                tatGo = false;
                go.tat();
            }
            int lk = t == null ? 0 : t.cho ? 1 : 2;
            if (lk != loaKieu) {
                loaKieu = lk;
                CtLoa.vao(lk);
                xem.lai();
                xem.chao(0, nay + 9999999);
                daChao = false;
                CtNv k = banNv;
                if (lk == 0 && toiNv != null) {
                    CtLoa.ten(coDoi && !laChu ? 1 : 0, toiNv.ten);
                    toiNv.doiHinh();
                }
                if (lk == 0 && k != null) {                         // o hinh cua may ve vua dung cho nguoi trong tran: nap lai hinh dong doi
                    CtLoa.ten(laChu ? 1 : 0, k.ten);
                    k.doiHinh();
                }
            }
            CtLoa.nhip(nay);
            if (t == null) {
                sanh(g, nay, dt);
                if (!CtChinh.mo) {
                    goChu(g, nay);
                }
                return;
            }
            t.doc_ = b.doc;
            if (t.cho) {
                KhoAnh.nhip(nay, true);
            }
            phim(t, nay, dt);
            t.buoc(nay, dt);
            CtAm.nhip(t, nay);
            if (ve3 != null) {
                hinhNguoi(g, t.ng, nay);
                ve3.ve(g, t, b.vx, b.vy, b.vw, b.vh, nay, dt);
            } else {
                ve2.ve(g, t, b.vx, b.vy, b.vw, b.vh, nay, dt);
            }
            if (xemTiep && t.het && nay - t.tinT > 3500) {          // dang xem ma tran xong: ve bang ket qua
                xemTiep = false;
            }
            if (CtChinh.mo && t.kq != null) {                       // het tran luc dang chinh nut: luu lai cho da chinh roi hien bang ket qua
                CtChinh.xong(true);
            }
            if (CtChinh.mo) {
                CtChinh.ve(g, b, t.phang);
                CtHud.chop(g, t, b, nay);
                return;
            }
            CtHud.ve(g, this, t, b, nay);
            goChu(g, nay);
            CtHud.chop(g, t, b, nay);
        } catch (Throwable e) {
            if (nay - loiT > 3000) {
                loiT = nay;
                System.out.println("[Ct] ve: " + e);
                e.printStackTrace();
            }
        }
    }

    /** luong rieng dung hinh nguoi (app ve bang GPU) */
    private CtTho tho;

    private void hinhNguoi(Graphics g, CtNv[] ng, long nay) {
        if (!ve3.gpu) {
            ve3.lamHinh(g, ng, nay);
            return;
        }
        if (tho == null) {
            tho = new CtTho(ve3);
            tho.start();
        }
        tho.ng = ng;
    }

    /**
     * Gio cua khung: tien deu theo nhip khung trung binh roi keo dan ve gio that. Luong ve duoc goi som tre vai ms moi khung; tinh chuyen dong theo dung luc goi thi
     * nhan vat, may nhin rung nhe du so khung / giay van cao. Dat khungT, tra ve so giay da troi.
     */
    private float gioDeu(long that) {
        double d = that - thatT, cu = muotT;
        thatT = that;
        if (d <= 0 || d > 120 || muotT == 0) {                      // khung dau, hoac may vua khung: theo gio that
            muotT = that;
            kyT = 16.7;
        } else {
            kyT += (d - kyT) * (d > kyT * 1.6 || d < kyT * .6 ? .25 : .06);
            muotT += kyT;
            double l = that - muotT;
            muotT = l > 45 || l < -45 ? that : muotT + l * .10;
        }
        khungT = (long) muotT;
        double k = (muotT - cu) * .001;
        return k < .001 ? .001f : k > .1 ? .1f : (float) k;
    }

    private long thatT;
    private double muotT, kyT = 16.7;

    private long loiT;
    /** sanh da mo man: nhan vat 3D dung xong (toi da 4,5 giay) moi cat man nap di */
    private boolean sanhMo;
    private long sanhMoT;

    private boolean san() {
        return nap && (sanhMo || tran != null);
    }

    /** app ban 75: goi ban do ve bang GPU (null = may Java) */
    CtTai goi;

    private void manTai(Graphics g, int w, int h, long nay) {
        CtTai.nen(g, w, h);
        CtSanh.tieuDe(g, w < 264 || h < 262, w / 2, h > w ? h * 12 / 100 : 14);
        if (loiNap) {
            CtHinh.chu(g, "Không tải được bản đồ", w / 2, h * 70 / 100, 2, 0);
        } else {
            goi.ve(g, w, h, nay);
        }
    }

    private void tai(Graphics g, int w, int h, long nay) {
        if (CtVe3.co()) {
            if (goi == null) {
                goi = new CtTai();
            }
            manTai(g, w, h, nay);
        } else {
            g.setColor(0x101820);
            g.fillRect(0, 0, w, h);
            CtSanh.tieuDe(g, w < 264, w / 2, h / 2 - 92);
            CtHinh.chu(g, loiNap ? "Không tải được bản đồ" : "Đang vào chiến trường...", w / 2, h / 2 + 18, 2, 0);
        }
        CtHinh.giua(g, "nho", 0, 28, b.xX, b.xY);
        if (!daVeTai) {
            daVeTai = true;                                         // khung dau: chi hien chu, khung sau moi nap
            return;
        }
        if (loiNap || goi != null && (!goi.nhip(g, nay) || !goi.hinh(nay)) || map == null && nay - taiT < 6000) {
            return;
        }
        if (map == null || !map.ok) {
            loiNap = true;
            return;
        }
        if (CtVe3.co()) {
            ve3 = new CtVe3();
            ve3.gpu = goi != null && goi.xong();
            if (!ve3.napHet(g)) {
                ve3 = null;
                loiNap = true;
                return;
            }
        } else {
            ve2 = new CtVe2();
            ve2.nap();
        }
        nap = true;
        khungT = nay;
    }

    /** cho cua hai nguoi o sanh tren man: k = 0 cot, 1 hang (chan) */
    int[] cho(int k) {
        return ve3 != null ? k == 0 ? ve3.sanhX : ve3.sanhY : k == 0 ? ve2.sanhX : ve2.sanhY;
    }

    /** nguoi o sanh cao bao nhieu diem tren man */
    int caoNguoi() {
        return ve3 != null ? (int) xem.caoMan() : 46;
    }

    /** thanh go chu + gui cau vua go ; loa mic ve sau cung */
    private void goChu(Graphics g, long nay) {
        CtTran t = tran;
        if (CtLoa.rong(b.mcC) > 0 && !hangMo && !banMo && !banDoTo && (t != null ? t.kq == null || t.doi2 && !b.doc && !b.bang : coDoi)) {      // bang ket qua cua tran doi: van noi chuyen duoc
            int s = t == null ? 0 : t.cho ? 1 : 2;
            // ten nguoi dang noi: may tinh bang ngang thi nam duoi cau nhan (ngay duoi nut loa) ; man doc di doi thi luon nam duoi o dong doi, ke ca khi dong doi la nguoi ao
            int ty = s != 2 ? 0 : b.bang ? CtHud.nhanD : b.doc && t.doi2 ? b.dgY + 28 : 0;
            CtLoa.choTen(ty > 0 ? b.dgX : -1, ty);
            CtLoa.ve(g, b.micX(s), b.micY(s), b.mcC);                // ngam ky van hien: mic dang bat thi phai thay
        }
        if (go.mo) {
            int w = Math.min(380, b.w - 24);
            go.ve(g, (b.w - w) / 2, goY(), w, nay);
        }
        String s = go.lay();
        if (s != null) {
            if (go.viec == 2) {
                guiChu(C_DOI, V_MOI_TEN, s);
            } else {
                guiChu(C_CHAT, -1, s);
            }
        }
    }

    private int goY() {
        return b.doc ? b.h * 24 / 100 : 40;
    }

    private void moGo(int viec) {
        CtTran t = tran;
        go.bat(this, viec, viec == 2 ? "Tên nhân vật" : t == null || !t.cho ? "Nhắn đồng đội" : "Nhắn cả khu chờ", goY() + 34);
    }

    /** nut chat: khu cho ai cung nhan duoc ; tran doi 2 va sanh co doi: nhan dong doi */
    boolean coChat(CtTran t) {
        return t == null ? coDoi : t.cho || t.doi2 && t.kq == null;
    }

    private void sanh(Graphics g, long nay, float dt) {
        if (toiNv == null) {
            toiNv = new CtNv(0, 100);
            toiNv.ten = main.GameMidlet.i == null || main.GameMidlet.i.x == null ? "" : main.GameMidlet.i.x;
            toiNv.vaoT = nay;
        }
        if ((toiNv.mac == null || macThieu && Math.abs(nay - macT) > 600) && main.GameMidlet.i != null) {      // vua dang nhap: app chua biet het mon dang mac -> tinh lai
            macT = nay;
            toiNv.mac = CtGame.doMac();
            toiNv.doiHinh();
        }
        boolean hai = kieu == 1 || coDoi;
        CtNv k = coDoi ? banNv : null;
        if (ve3 != null) {
            CtNv k2 = k != null && k.mac != null ? k : null;
            if (sanhNg == null || sanhNg[0] != toiNv || (sanhNg.length > 1 ? sanhNg[1] : null) != k2) {
                sanhNg = k2 != null ? new CtNv[]{toiNv, k2} : new CtNv[]{toiNv};
            }
            if (toiNv.mac != null) {
                hinhNguoi(g, sanhNg, nay);
            }
            if (!daChao && sanhMo && toiNv.hinhLan > 0 && ve3.daDung(g, 0)) {      // hinh 3D cua minh da xong: quay lai chao
                daChao = true;
                xem.chao(0, nay + 200);
            }
            xem.nhip(nay, dt, hai, k != null, b.doc ? .60f : b.w < 420 ? .53f : .58f, ve3.canhR, ve3.canhC);
            xem.khung(b.w, b.h, b.doc, CtSanh.giuaX(b), CtSanh.khuW(b), CtSanh.chan3(b, doiBat));
            ve3.sanh(g, hai, k, map, b.w, b.h, nay, dt, xem);
        } else {
            ve2.sanh(g, toiNv, hai, k, b, doiBat, nay);
        }
        if (!sanhMo) {
            sanhMoT = sanhMoT == 0 ? nay : sanhMoT;
            sanhMo = ve3 == null || !ve3.gpu || nay - sanhMoT > 4500 || nay < sanhMoT || toiNv.hinhDu > 0 && ve3.daDung(g, 0);
            if (!sanhMo) {
                CtSanh.napMui();
                manTai(g, b.w, b.h, nay);
                CtHinh.giua(g, "nho", 0, 28, b.xX, b.xY);
                return;
            }
            CtTai.don();
        }
        if (moiUid >= 0 && (nay - moiT > 85000 || coDoi)) {
            moiUid = -1;
        }
        if (!coMoi()) {
            moiHien = 0;
        } else if (moiHien == 0) {
            moiHien = nay;
            nhaHet();
            xem.tat();
        }
        if (hangMo || banMo || go.mo) {
            xem.tat();
        }
        if (CtChinh.mo) {
            CtChinh.ve(g, b, !CtVe3.co());
        } else {
            CtSanh.ve(g, this, b, toiNv, k, nay, dt);
        }
        KhoAnh.nhip(nay, true);                                           // hinh nhan vat con thieu: tai tiep luc o sanh
        if (KhoAnh.phan() >= 0 && KhoAnh.nhieu() && !CtChinh.mo && !hangMo && !banMo && !coMoi() && xem.an() == 0) {
            CtHinh.chu(g, "Đang tải hình " + KhoAnh.phan() / 10 + "%", b.leT + 10, b.doc ? 34 : 10, 0, 1);
        }
    }

    private static boolean macThieu;
    private long macT;

    /** do minh dang mac (hx) + do mac dinh cho lop con thieu */
    private static java.util.Vector doMac() {
        java.util.Vector v = DxNguoi.chep(main.GameMidlet.i);
        macThieu = false;
        int[][] md = CtVe3.MAC_DINH;
        for (int i = 0; i < md.length; i++) {
            boolean co = false;
            for (int k = 0; k < v.size(); k++) {
                ld p = fx.a(((hx) v.elementAt(k)).a);
                boolean chua = p == null || p.g < 0;                // may chu chua gui mo ta mon nay
                macThieu |= chua;
                co |= chua || p.j == md[i][0];
            }
            if (!co) {
                v.addElement(new hx((short) md[i][1]));
            }
        }
        return v;
    }

    // ------------------------------------------------------------------ dieu khien

    boolean dangCan() {
        return vai[0] == V_CAN || vai[1] == V_CAN;
    }

    /** nut chu r dang bi ngon tay de len */
    boolean bam(int[] r) {
        for (int k = 0; k < 2; k++) {
            if (vai[k] == V_NUT && trongO(nx[k], ny[k], r) && trongO(dx0[k], dy0[k], r)) {
                return true;
            }
        }
        return false;
    }

    /** loi moi dang hien (o sanh, khong trong luc go chu): nam tren cung, nuot moi cham, moi phim */
    boolean coMoi() {
        return moiUid >= 0 && tran == null && !go.mo && san();
    }

    /** loi moi vua hien len: cham, phim dang bam do dang khong duoc tinh la tra loi */
    private boolean moiVuaHien() {
        long d = System.currentTimeMillis() - moiHien;
        return moiHien == 0 || d >= 0 && d < 350;
    }

    private void nhaHet() {
        vai[0] = vai[1] = V_KHONG;
        xem.tha();
        kLen = kXuong = kTrai = kPhai = kBan = kXoayT = kXoayP = false;
        giu = 0;
        CtTran t = tran;
        if (t != null) {
            t.canX = t.canY = 0;
            t.ban = t.giuCuu = false;
        }
    }

    /** khu cho -> nhay du: ngon dang day can, dang xoay nguoi va phim huong dang giu thi giu nguyen, chi tha nut ban, cuu, nut nho */
    private void giuDi() {
        for (int k = 0; k < 2; k++) {
            if (vai[k] == V_BAN || vai[k] == V_NUT || vai[k] == V_CUU || vai[k] == V_CUON) {
                vai[k] = V_KHONG;
            }
        }
        kBan = false;
        CtTran t = tran;
        if (t != null) {
            t.ban = t.giuCuu = false;
        }
    }

    protected void hideNotify() {
        nhaHet();
    }

    protected void pointerPressed(int x, int y) {
        nhan(0, x, y);
    }

    protected void pointerDragged(int x, int y) {
        keo(0, x, y);
    }

    protected void pointerReleased(int x, int y) {
        nha(0, x, y);
    }

    private void nhan(int k, int x, int y) {
        nx[k] = dx0[k] = x;
        ny[k] = dy0[k] = y;
        vai[k] = V_NUT;
        CtBo c = b;
        CtTran t = tran;
        long nay = System.currentTimeMillis();
        if (CtChinh.mo && c != null) {
            vai[k] = V_KHONG;
            CtChinh.nhan(c, k, x, y);
            return;
        }
        if (go.cham(x, y)) {
            vai[k] = V_KHONG;
            return;
        }
        if (coMoi()) {
            vai[k] = moiVuaHien() ? V_KHONG : V_NUT;
            return;
        }
        if (san() && c != null && CtLoa.nhan(x, y)) {
            vai[k] = V_LOA;
            return;
        }
        if (c == null || !san() || t == null) {
            if (c != null && san() && (hangMo || banMo) && !CtBo.trong(x, y, hX, hY, 20) && !trongO(x, y, r1) && !trongO(x, y, r2)) {
                vai[k] = V_CUON;
                keoDai = 0;
            } else if (c != null && san() && ve3 != null && !hangMo && !banMo && !nutSanh(x, y)) {
                vai[k] = V_XOAY;
                nhanCanh(k, x, y, nay);
            }
            return;
        }
        if (t.kq != null && nay - t.kqT < KQ_CHO) {                 // tay dang bam do dang luc bang ket qua hien ra: khong tinh
            vai[k] = V_KHONG;
            return;
        }
        if (hoiThoat || t.kq != null || banDoTo || nutNho(x, y) != 0 || !t.cho && VeBan.trong(x, y, c.dX, c.dY, c.dC, c.dC)) {
            return;
        }
        boolean song = t.conSong();
        if (!song && t.hoiLuc == 0) {                               // bi loai
            return;
        }
        boolean du = t.t.tt == CtTran.T_DU, guc = t.dangGuc();      // cho nhay du lai (khong con song): dat san ngon vao can duoc, khoi phai nhac tay dat lai
        for (int i = 0; i < 2 && !t.cho && song; i++) {
            if (VeBan.trong(x, y, c.gX + i * (c.gW + c.gC), c.gY - 5, c.gW + c.gC, c.gH + 10)) {
                if (!guc) {
                    t.doiTay(i);
                }
                return;
            }
        }
        if (song && t.sungDoi >= 0 && VeBan.trong(x, y, c.eX - 3, c.eY - 5, c.eW + 6, c.eH + 12)) {
            t.doiSung();
            return;
        }
        boolean tay = t.sung == CtTran.DAM || t.cho;
        int m = t.cuuDuoc() ? 1 << CtBo.CUU : 0;
        if (song && !du && !guc) {
            m |= 1 << CtBo.LAN | 1 << CtBo.BAN | (tay ? 0 : 1 << CtBo.CHIEU) | (t.phang ? 0 : 1 << CtBo.NHAY | 1 << CtBo.CHAY | (tay ? 0 : 1 << CtBo.NGAM));
        }
        switch (c.trung(x, y, m)) {
            case CtBo.CUU:
                vai[k] = V_CUU;
                t.giuCuu = true;
                return;
            case CtBo.CHIEU:
                chieuBam = nay;
                t.chieu(nay);
                return;
            case CtBo.LAN:
                t.lan(nay);
                return;
            case CtBo.NHAY:
                t.nhayLen(nay);
                vai[k] = V_NHIN;                                    // giu ngon tren nut nhay ma keo thi van xoay duoc goc nhin
                return;
            case CtBo.CHAY:
                t.doiChay(nay);
                return;
            case CtBo.NGAM:
                t.ngam = !t.ngam;
                return;
            case CtBo.BAN:
                vai[k] = V_BAN;
                t.ban = true;
                return;
            default:
                break;
        }
        if (c.doc) {
            if ((y >= c.vh ? c.pX < c.w / 2 ? x < c.pX + c.pC * 5 / 2 : x > c.pX - c.pC * 5 / 2 : CtBo.trong(x, y, c.pX, c.pY, c.pC * 2)) && vai[1 - k] != V_PHIM) {
                vai[k] = V_PHIM;
                canTX = c.pX;
                canTY = c.pY;
                keoPhim(t, x, y);
                return;
            }
        } else if (vai[1 - k] != V_CAN && c.vungCan(x, y)) {
            int le = 48 * c.CO[CtBo.CAN] / 100, ld = 34 * c.CO[CtBo.CAN] / 100;
            vai[k] = V_CAN;
            canTX = Math.min(c.w - c.leP - le, Math.max(c.leT + le, x));
            canTY = Math.max(ld, Math.min(c.h - ld, y));
            keoCan(t, x, y);
            return;
        }
        vai[k] = V_NHIN;
    }

    /** sanh cua app: cho nay co nut khong (ngon dat vao nut thi khong xoay nhan vat). Dang ngam ky: chi con nut X */
    private boolean nutSanh(int x, int y) {
        int nho = nutNho(x, y);
        if (xem.mo || xem.an() > .1f) {
            return nho == 1;
        }
        return nho != 0 || trongO(x, y, r1) || trongO(x, y, r2) || trongO(x, y, r3) || trongO(x, y, r4) || trongO(x, y, r5) || trongO(x, y, r6) || trongO(x, y, r7);
    }

    /** ngon dat vao canh o sanh: tren nguoi nao (o ngang nao gan hon), cham vao cho cao bao nhieu tren nguoi do */
    private void nhanCanh(int k, int x, int y, long nay) {
        int[] X = ve3.sanhX, Y = ve3.sanhY, D = ve3.sanhD;
        int n = coDoi && banNv != null && X[1] > -9000 && Math.abs(x - X[1]) < Math.abs(x - X[0]) && Math.abs(x - X[1]) < xem.caoMan() * .6f ? 1 : 0, cao = Math.max(1, Y[n] - D[n]);
        boolean tr = xem.mo || X[n] > -9000 && Math.abs(x - X[n]) < Math.max(24, cao * 40 / 100) && y > D[n] - 8 && y < Y[n] + 10;      // dang ngam: cham dau cung duoc (vao canh, vao nen)
        xem.nhan(k, x, y, n, tr, (Y[n] - y) * CtXem.CAO / cao, (x - X[n]) / xem.s, nay);
    }

    private void keoCan(CtTran t, int x, int y) {
        int a = x - canTX, c = y - canTY, r = (int) Math.sqrt(a * a + c * c), co = b.CO[CtBo.CAN], xa = 52 * co / 100, day = 34 * co / 100;
        if (r > xa) {                                               // ngon ra xa: can chay theo
            canTX = x - a * xa / r;
            canTY = y - c * xa / r;
            a = x - canTX;
            c = y - canTY;
            r = xa;
        }
        canNX = r > day ? a * day / r : a;
        canNY = r > day ? c * day / r : c;
        if (r < 6) {
            t.canX = t.canY = 0;
        } else {
            float m = r >= day ? 1 : (r - 6) / (float) (day - 6) * .72f + .28f;
            t.tuChay = false;
            t.canX = a / (float) r * m;
            t.canY = -c / (float) r * m;
        }
    }

    private void keoPhim(CtTran t, int x, int y) {
        int a = x - canTX, c = y - canTY, m = Math.max(Math.abs(a), Math.abs(c)), tam = b.pC;
        if (m > tam * 3 / 2) {                                      // truot ra ngoai: tam chay theo, doi huong khong phai keo nguoc ca quang dai
            canTX = x - a * tam * 3 / 2 / m;
            canTY = y - c * tam * 3 / 2 / m;
            a = x - canTX;
            c = y - canTY;
        }
        int aa = Math.abs(a), ac = Math.abs(c);
        boolean ng = aa > 9 && aa * 12 > ac * 5, du = ac > 9 && ac * 12 > aa * 5;
        float s = ng && du ? .7072f : 1;
        if (ng || du) {
            t.tuChay = false;
        }
        t.canX = ng ? a > 0 ? s : -s : 0;
        t.canY = du ? c > 0 ? -s : s : 0;
    }

    private void keo(int k, int x, int y) {
        int a = x - nx[k], c = y - ny[k];
        nx[k] = x;
        ny[k] = y;
        CtTran t = tran;
        if (CtChinh.mo) {
            CtChinh.keo(k, x, y);
            return;
        }
        if (vai[k] == V_XOAY) {
            xem.keo(k, x, y, System.currentTimeMillis());
            return;
        }
        if (vai[k] == V_CUON) {
            hangCuon -= c;
            banCuon -= c;
            keoDai += Math.abs(c);
            return;
        }
        if (t == null) {
            return;
        }
        if (vai[k] == V_CAN) {
            keoCan(t, x, y);
        } else if (vai[k] == V_PHIM) {
            keoPhim(t, x, y);
        } else if (vai[k] == V_NHIN || vai[k] == V_BAN) {
            synchronized (t) {
                t.keoX += a;
                t.keoY += c;
            }
        }
    }

    private void nha(int k, int x, int y) {
        int v = vai[k];
        CtTran t = tran;
        if (CtChinh.mo) {
            int r = CtChinh.nha(k, x, y);
            if (r > 0) {
                bao = r == 1 ? "Đã lưu cách xếp nút" : null;
                baoT = System.currentTimeMillis();
                CtAm.keu(CtAm.NUT, 60);
            }
            return;
        }
        if (v == V_KHONG) {
            return;
        }
        if (v == V_XOAY) {
            vai[k] = V_KHONG;
            xem.nha(k, System.currentTimeMillis());
            return;
        }
        if (v == V_LOA) {
            if (!CtLoa.cham(x, y)) {
                CtLoa.nha(x, y);
            }
            vai[k] = V_KHONG;
            return;
        }
        if (v == V_NUT) {
            bamNut(k, x, y);
        } else if (v == V_CUON && banMo && keoDai < 12) {
            chamBan(x, y);
        }
        vai[k] = V_KHONG;
        if (t == null) {
            return;
        }
        if (v == V_CUU && vai[1 - k] != V_CUU) {
            t.giuCuu = false;
        }
        if (v == V_CAN || v == V_PHIM) {
            t.canX = t.canY = 0;
        } else if (v == V_BAN && !kBan && vai[1 - k] != V_BAN) {
            t.ban = false;
        }
    }

    private void thoiNgam() {
        xem.tat();
        CtAm.keu(CtAm.NUT, 50);
    }

    /** ngon dang keo danh sach da di bao xa (gan nhu khong di = cham 1 dong) */
    private int keoDai;

    /** trong o nut (o thap duoi 34 diem thi vung cham noi ra tren duoi 3 diem) ; o rong 0 = nut khong co luc nay */
    private static boolean trongO(int x, int y, int[] r) {
        int e = r[3] < 34 ? 3 : 0;
        return r[2] > 0 && VeBan.trong(x, y, r[0] - 2, r[1] - e, r[2] + 4, r[3] + 2 * e);
    }

    /** nut tron nho gan ngon tay nhat: 1 dong, 2 am thanh, 3 ban do, 4 chat, 5 chinh nut (sanh, khu cho) ; 0 = khong trung nut nao */
    private int nutNho(int x, int y) {
        CtBo c = b;
        CtTran t = tran;
        int k = t == null ? 0 : t.cho ? 1 : 2, r = 0, gan = CtBo.CHAM * CtBo.CHAM + 1;
        for (int i = 1; i <= 5; i++) {
            if (i == 2 && !CtVe3.co() || i == 3 && (k != 2 || t.phang) || i == 4 && !coChat(t) || i == 5 && k == 2) {
                continue;
            }
            int a = x - (i == 1 ? c.xX : i == 2 ? c.aX : i == 4 ? c.chatX(k) : c.tX), e = y - (i == 1 ? c.xY : i == 2 ? c.aY : i == 4 ? c.chatY(k) : c.tY), q = a * a + e * e;
            if (q < gan) {
                gan = q;
                r = i;
            }
        }
        return r;
    }

    /** cham 1 dong trong bang ban be: moi */
    private void chamBan(int x, int y) {
        int i = (y - CtSanh.banY + banCuon) / CtSanh.BAN_CAO;
        if (y >= CtSanh.banY && y < CtSanh.banY + CtSanh.banH) {
            moiBan(i);
        }
    }

    private void moiBan(int i) {
        long nay = System.currentTimeMillis();
        if (i >= 0 && i < bId.length && i < bTT.length && bTT[i] == 0 && nay - bMoi[i] > 6000) {
            banChon = i;
            bMoi[i] = nay;
            doi(V_MOI, bId[i]);
            CtAm.keu(CtAm.NUT, 60);
        }
    }

    void moBan() {
        banMo = true;
        banCo = false;
        banCuon = banChon = 0;
        bId = new int[0];
        gui(C_DOI, new byte[]{V_BAN_BE});
        CtAm.keu(CtAm.NUT, 60);
    }

    private boolean trongCa(int k, int x, int y, int[] r) {
        return trongO(x, y, r) && trongO(dx0[k], dy0[k], r);
    }

    /** nha ngon tren nut (nhan va nha cung 1 nut) */
    private void bamNut(int k, int x, int y) {
        CtBo c = b;
        CtTran t = tran;
        if (c == null) {
            return;
        }
        int nho = nutNho(x, y);
        nho = nho != 0 && nutNho(dx0[k], dy0[k]) == nho ? nho : 0;
        boolean oX = nho == 1, oL = nho == 2;
        if (!san()) {
            if (oX) {
                dong();
            } else if (goi != null && goi.cham(x, y)) {
                CtAm.keu(CtAm.NUT, 60);
            }
            return;
        }
        if (t == null) {
            if (coMoi()) {
                if (trongCa(k, x, y, m1)) {
                    traLoiMoi(true);
                } else if (trongCa(k, x, y, m2)) {
                    traLoiMoi(false);
                }
                return;
            }
            if (hangMo) {
                if (CtBo.trong(x, y, hX, hY, 22)) {
                    hangMo = false;
                } else if (trongCa(k, x, y, r1)) {
                    moHang(0);
                } else if (trongCa(k, x, y, r2)) {
                    moHang(1);
                }
                return;
            }
            if (banMo) {
                if (CtBo.trong(x, y, hX, hY, 22)) {
                    banMo = false;
                } else if (trongCa(k, x, y, r1)) {
                    moGo(2);
                } else if (trongCa(k, x, y, r2)) {
                    moBan();
                }
                return;
            }
            if (xem.mo || xem.an() > .1f) {                         // dang ngam ky (hoac vua thoi, bang nut chua ve toi cho): X = ve sanh, khong phai dong man
                if (oX && xem.mo) {
                    thoiNgam();
                }
            } else if (oX) {
                dong();
            } else if (oL) {
                CtAm.bat = !CtAm.bat;
            } else if (nho == 4) {
                moGo(1);
            } else if (nho == 5) {
                chinhNut();
            } else if (trongCa(k, x, y, r1)) {
                nutChinh();
            } else if (trongCa(k, x, y, r2)) {
                hangMo = true;
                moHang(0);
            } else if (trongCa(k, x, y, r4)) {
                chonDon();
            } else if (trongCa(k, x, y, r5)) {
                datKieu(1);
            } else if (trongCa(k, x, y, r6)) {
                roiDoi();
            } else if (trongCa(k, x, y, r7) || trongCa(k, x, y, r3)) {
                moBan();
            }
            return;
        }
        if (hoiThoat) {
            if (trongCa(k, x, y, r1)) {
                veSanh();
            } else if (trongCa(k, x, y, r2) || oX) {
                hoiThoat = false;
            } else if (trongCa(k, x, y, r3)) {
                hoiThoat = false;
                chinhNut();
            }
            return;
        }
        if (oL) {
            CtAm.bat = !CtAm.bat;
            return;
        }
        if (t.kq != null && System.currentTimeMillis() - t.kqT > 1700) {
            if (xemTiep) {
                if (oX) {
                    xemTiep = false;
                } else {
                    t.doiXem(x < c.w / 2 ? -1 : 1);
                }
            } else if (trongCa(k, x, y, r1)) {
                veSanh();
                timLai();
            } else if (trongCa(k, x, y, r2) || oX) {
                veSanh();
            } else if (r3[2] > 0 && trongCa(k, x, y, r3)) {
                xemTiep = true;
                t.doiXem(1);
            }
            return;
        }
        if (banDoTo) {
            banDoTo = false;
        } else if (oX) {
            if (t.cho) {                                            // khu cho: roi luc nao cung duoc, khong hoi
                veSanh();
            } else {
                hoiThoat = true;
            }
        } else if (nho == 4) {
            moGo(1);
        } else if (nho == 5) {
            chinhNut();
        } else if (t.choDongDoi() && trongCa(k, x, y, r1)) {
            veSanh();
        } else if (t.cho) {
            return;
        } else if (VeBan.trong(x, y, c.dX, c.dY, c.dC, c.dC) && VeBan.trong(dx0[k], dy0[k], c.dX, c.dY, c.dC, c.dC) || nho == 3) {
            banDoTo = true;
        }
    }

    /** mo man chinh nut: tha het ngon, dung chay */
    private void chinhNut() {
        nhaHet();
        go.tat();
        CtTran t = tran;
        if (t != null) {
            t.tuChay = false;
        }
        CtChinh.bat(b, t == null ? !CtVe3.co() : t.phang);
        CtAm.keu(CtAm.NUT, 60);
    }

    /** nut to nhat o sanh: Tim tran (mot minh / chu doi), San sang (nguoi duoc moi) */
    private void nutChinh() {
        if (bat == 0) {
            return;
        }
        if (coDoi && !laChu) {
            toiSan = !toiSan;
            gui(C_DOI, new byte[]{V_SAN, (byte) (toiSan ? 1 : 0)});
            CtAm.keu(CtAm.NUT, 60);
        } else if (!coDoi || banTT == 1) {
            tim();
        }
    }

    private void tim() {
        long nay = System.currentTimeMillis();
        if (nay - timT < 3000) {
            return;
        }
        timT = nay;
        gui(C_TIM, new byte[]{1, (byte) (coDoi || kieu == 1 && doiBat ? 1 : 0)});
        CtAm.keu(CtAm.NUT, 60);
    }

    /** chon Don: dang co doi thi roi doi */
    private void chonDon() {
        if (coDoi) {
            roiDoi();
        }
        datKieu(0);
    }

    private void roiDoi() {
        if (coDoi) {
            coDoi = false;
            banNv = null;
            gui(C_DOI, new byte[]{V_ROI});
            CtAm.keu(CtAm.NUT, 60);
        }
    }

    private void traLoiMoi(boolean vao) {
        doi(vao ? V_NHAN : V_TU_CHOI, moiUid);
        moiUid = -1;
        if (vao) {
            hangMo = banMo = false;
            datKieu(1);
        }
        CtAm.keu(CtAm.NUT, 60);
    }

    private void moHang(int kieu) {
        hangKieu = kieu;
        hangCuon = 0;
        hangCo = false;
        hangTen = new String[0];
        hangId = new int[0];
        gui(C_HANG, new byte[]{(byte) kieu});
    }

    /** roi tran (hoac tran xong) ve sanh */
    void veSanh() {
        hoiThoat = banDoTo = xemTiep = false;
        timT = -99999;
        go.tat();
        gui(C_THOAT, new byte[]{0});
        tran = null;
        nhaHet();
        toiNv = null;
        gui(C_VAO, null);
    }

    /** bang ket qua, nut Tran moi: mot minh / chu doi thi tim luon, nguoi duoc moi thi ve sanh cho chu doi */
    private void timLai() {
        if (!coDoi) {
            tim();
        }
    }

    // ---- phim: ngon tay thu hai cua app (ma phim rieng, xem KbHook.ngon2) + ban phim cung / may Java

    protected void keyPressed(int n) {
        if (n <= -(1 << 24)) {
            int m = -n - (1 << 24);
            boolean keo = m >= 1 << 24;
            int x = m & 0xFFF, y = m >> 12 & 0xFFF;
            if (keo) {
                keo(1, x, y);
            } else {
                nhan(1, x, y);
            }
            return;
        }
        if (go.phim(n)) {
            return;
        }
        phimCung(n, true);
    }

    protected void keyReleased(int n) {
        if (n <= -(1 << 24)) {
            nha(1, nx[1], ny[1]);
            return;
        }
        if (go.mo) {
            return;
        }
        phimCung(n, false);
    }

    private void phimCung(int n, boolean on) {
        CtTran t = tran;
        long nay = System.currentTimeMillis();
        n = n == -21 ? -6 : n == -22 ? -7 : n == -38 ? -1 : n == -39 ? -2 : n == 10 ? -5 : n;      // may khac hang: nhu main.a
        if (coMoi()) {
            if (on && !moiVuaHien()) {
                if (n == -7 || n == -11 || n == 27) {
                    traLoiMoi(false);
                } else if (n == -5 || n == '5' || n == -6) {
                    traLoiMoi(true);
                }
            }
            return;
        }
        if (CtChinh.mo) {
            if (on && (n == -7 || n == -11 || n == 27)) {
                CtChinh.xong(false);
            }
            return;
        }
        if (on && (n == -7 || n == -11 || n == 27)) {               // phim mem phai / Back
            if (hangMo || banMo) {
                hangMo = banMo = false;
            } else if (t == null) {
                if (xem.mo) {
                    thoiNgam();
                } else {
                    dong();
                }
            } else if (t.kq != null) {
                if (xemTiep) {
                    xemTiep = false;
                } else if (nay - t.kqT > 1700) {
                    veSanh();
                }
            } else if (t.cho || t.choDongDoi()) {
                veSanh();
            } else {
                hoiThoat = !hoiThoat;
            }
            return;
        }
        if (t == null && ve3 != null && san() && !hangMo && !banMo && xem.phim(n, on, nay)) {
            return;
        }
        if (t == null || !san()) {
            if (!on || !san()) {
                return;
            }
            boolean chon = n == -5 || n == '5' || n == 10, len = n == -1 || n == '2', xuong = n == -2 || n == '8', ngang = n == -3 || n == '4' || n == -4 || n == '6';
            if (hangMo) {
                hangCuon += xuong ? 38 : len ? -38 : 0;
                if (ngang) {
                    moHang(1 - hangKieu);
                }
            } else if (banMo) {
                banChon = Math.max(0, Math.min(bId.length - 1, banChon + (xuong ? 1 : len ? -1 : 0)));
                if (chon) {
                    moiBan(banChon);
                } else if (n == '*' || n == -6 || n == '0') {
                    moGo(2);
                }
                if (len || xuong) {                                 // dong dang chon luon nam trong khung
                    int dong = banChon * CtSanh.BAN_CAO;
                    banCuon = dong < banCuon ? dong : dong + CtSanh.BAN_CAO > banCuon + CtSanh.banH ? dong + CtSanh.BAN_CAO - CtSanh.banH : banCuon;
                }
            } else if (chon) {
                nutChinh();
            } else if (n == -6 || n == '*' || n == '0') {
                hangMo = true;
                moHang(0);
            } else if (ngang && !coDoi) {
                datKieu(1 - kieu);
            } else if (n == '#' || n == '7') {
                if (coDoi) {
                    roiDoi();
                } else if (kieu == 1) {
                    moBan();
                }
            } else if (n == '1' && coDoi) {
                moGo(1);
            }
            return;
        }
        if (hoiThoat && on) {
            if (n == -6) {
                veSanh();
            } else if (n == -5 || n == '5') {
                hoiThoat = false;
            } else if (n == '0' && coChat(t)) {
                hoiThoat = false;
                moGo(1);
            }
            return;
        }
        if (t.kq != null) {
            if (!on || nay - t.kqT < KQ_CHO) {
                return;
            }
            int di = n == -4 || n == '6' ? 1 : n == -3 || n == '4' ? -1 : 0;
            if (xemTiep) {
                if (di != 0) {
                    t.doiXem(di);
                }
            } else if (n == -5 || n == '5') {
                veSanh();
                timLai();
            } else if (di > 0 && r3[2] > 0) {
                xemTiep = true;
                t.doiXem(1);
            }
            return;
        }
        int bit = n <= -1 && n >= -4 ? 1 << -n : n == '1' ? 32 : n == '2' ? 2 : n == '3' ? 64 : n == '4' ? 8 : n == '6' ? 16 : n == '8' ? 4 : 0;
        if (bit != 0) {
            giu = on ? giu | bit : giu & ~bit;
            boolean c1 = (giu & 32) != 0, c3 = (giu & 64) != 0, l = (giu & 8) != 0, r = (giu & 16) != 0;
            kLen = (giu & 2) != 0 || t.phang && (c1 || c3);
            kXuong = (giu & 4) != 0;
            kTrai = c1 || t.phang && l;
            kPhai = c3 || t.phang && r;
            kXoayT = !t.phang && l;
            kXoayP = !t.phang && r;
            return;
        }
        switch (n) {
            case -5:
            case '5':
                kBan = on;
                t.ban = on && t.conSong();
                break;
            case '7':
                if (on && t.sung != CtTran.DAM) {
                    chieuBam = nay;
                    t.chieu(nay);
                }
                break;
            case '9':
                if (on) {
                    t.lan(nay);
                }
                break;
            case '0':
                if (on && t.cho) {
                    moGo(1);
                } else if (on && !t.phang && t.conSong() && t.sung != CtTran.DAM && !t.dangGuc()) {
                    t.ngam = !t.ngam;
                } else if (on && t.phang) {
                    banDoTo = !banDoTo;
                }
                break;
            case '*':
            case -6:
                if (on && !t.dangGuc()) {
                    t.doiTay(1 - t.cam);
                }
                break;
            case '#':                                               // viec dang can nhat: cuu dong doi (giu), lay khau duoi dat, khong thi mo ban do
                if (!on) {
                    t.giuCuu = false;
                } else if (t.cuuDuoc()) {
                    t.giuCuu = true;
                } else if (t.sungDoi >= 0) {
                    t.doiSung();
                } else if (!t.cho) {
                    banDoTo = !banDoTo;
                }
                break;
            default:
                break;
        }
    }

    private boolean phimDi;
    /** phim huong dang giu, moi phim 1 bit */
    private int giu;

    /** phim cung -> can di + xoay nguoi */
    private void phim(CtTran t, long nay, float dt) {
        boolean co = kLen || kXuong || kTrai || kPhai;
        if (co || phimDi) {
            float a = (kPhai ? 1 : 0) - (kTrai ? 1 : 0), c = (kLen ? 1 : 0) - (kXuong ? 1 : 0), m = a != 0 && c != 0 ? .7072f : 1;
            t.canX = a * m;
            t.canY = c * m;
            t.tuChay &= !co;
            phimDi = co;
        }
        if (kXoayT || kXoayP) {
            xoay += (kXoayP ? 1 : -1) * dt * (t.muc != null ? 150 : 300);
            int k = (int) xoay;
            xoay -= k;
            synchronized (t) {
                t.keoX += k;
            }
        } else {
            xoay = 0;
        }
        if (kBan && t.muc == null && t.mucGan == null && !t.phang) {
            t.pitchD += (-.06f - t.pitchD) * Math.min(1, dt * 2);
        }
    }

    private float xoay;
}
