import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Hashtable;
import javax.microedition.io.Connector;
import javax.microedition.io.StreamConnection;
import javax.microedition.lcdui.Graphics;

/**
 * Chien Truong Sinh Ton - loa mic: noi chuyen bang giong (kenh 119, lenh con 108 goi tieng, 109 trang thai ; may chu: avatar.fashion.LoaMic).
 * Tieng do may lam (Connector "avtmic:", native/runtime/tieng.c) ; may Java that, may khong co loa mic: co() = false, khong hien nut, khong loi.
 * Mic luon TAT khi vao tran, chi thu khi nguoi choi tu bat. Cham nut mic: tat -> doi -> gan ; nut loa: doi -> gan -> tat ; giu nut loa: danh sach tat tieng tung nguoi.
 */
final class CtLoa implements Runnable {
    static final int L_TIENG = 108, L_TT = 109;
    /** 1 goi 40 ms ; khung hinh nut, khoang cach hai nut */
    private static final int GOI = 324, NUT = 30, CACH = 6;
    /** trang thai mic cua may (platform.h) */
    private static final int M_HOI = 1, M_THU = 2, M_CAM = -1, M_LOI = -2, M_NGAT = -3;

    /** -1 chua hoi ; bit 1 nghe duoc, bit 2 noi duoc */
    private static int kn = -1;
    private static StreamConnection noi;
    private static InputStream dVao;
    private static OutputStream dRa;

    /** noi: 0 tat, 1 doi, 2 gan ; loa nguoi choi chon: -1 chua chon, 0 tat, 1 doi, 2 gan */
    private static volatile int mic;
    private static int loaChon = -1;
    /** may chu bao: 1 co loa mic, 2 duoc noi ; ma cua minh ; co dong doi that */
    private static int quyen = 3, toi = -1;
    private static boolean coDoi;
    /** dang o: -1 ngoai khu nay, 0 sanh, 1 khu cho, 2 trong tran */
    private static volatile int noiO = -1;

    private static volatile int luot;
    private static volatile boolean canBao, xinLai;
    private static volatile int daNghe, chuaBao;
    private static long chuaBaoT;
    /** duong len may chu: da gui bao nhieu goi, may chu da nhan toi goi nao, dang cho phep bao nhieu goi tren duong (mang cham thi tu ha: goi cua tran khong phai cho sau tieng noi) */
    private static volatile int soGui, soNhan, cua = 20;
    private static volatile long nhanT, treIt;
    private static final int[] guiSo = new int[256];
    private static final long[] guiT = new long[256];
    private static long baoT, ttT, nhipT;
    private static int micMay, micTo, loaTo;

    // ---- nguoi dang noi / vua noi
    private static final int DS = 8;
    private static final int[] ngId = new int[DS], ngTo = new int[DS];
    private static final long[] ngT = new long[DS];
    private static int ngN;
    /** ma nguoi -> ten, ma nguoi -> luc biet ten (doi cho thi ma doi chu: chi giu ten vua bao) */
    private static final Hashtable TEN = new Hashtable(), TENT = new Hashtable();
    private static final long[] hoiT = new long[DS];
    /** nhung ma da tat tieng */
    private static int[] tat = new int[0];

    // ---- ve, cham
    private static int nX = -999, nY, nCo;
    /** cho ve ten nguoi dang noi (choTen), -1 = ngay duoi hai nut ; lan ve gan nhat */
    private static int tX = -1, tY;
    private static long veT;
    private static final int[] dongY = new int[DS], dongId = new int[DS];
    private static int dongN, dongX, dongW;
    private static int giu;
    private static long giuT, moT, chuT;
    private static boolean giuXong;
    private static String[] chu;
    private static final String HUONG_DAN = "Chạm tên để tắt, mở tiếng";

    private static final byte[] lenh = new byte[3], tt = new byte[32], goiRa = new byte[8 + GOI];
    /** khoa ghi xuong may. KHONG synchronized tren mang so (byte[], int[]): khoa cua no nam ngoai tam nhin cua bo don rac trong app -> hong bo nho */
    private static final Object KHOA = new Object();

    private final int so;

    private CtLoa(int so) {
        this.so = so;
    }

    // ================================================================== may

    /** hien hai nut khong: may lam duoc va may chu dang mo loa mic */
    static boolean co() {
        return may() && (quyen & 1) != 0;
    }

    private static boolean may() {
        if (kn < 0) {
            int k = 0;
            try {
                String s = System.getProperty("avt.mic");       // may Java: null
                k = s == null ? 0 : Integer.parseInt(s);
            } catch (Throwable e) {
            }
            kn = k & 3;
        }
        return kn != 0;
    }

    private static synchronized boolean mo() {
        if (dRa != null) {
            return true;
        }
        try {
            noi = (StreamConnection) Connector.open("avtmic:");
            dVao = noi.openInputStream();
            dRa = noi.openOutputStream();
            return true;
        } catch (Throwable e) {
            kn = 0;
            return false;
        }
    }

    private static void lenh(int viec, int a) {
        try {
            synchronized (KHOA) {
                lenh[0] = 2;
                lenh[1] = (byte) viec;
                lenh[2] = (byte) a;
                dRa.write(lenh, 0, 3);
            }
        } catch (Throwable e) {
        }
    }

    /** loa dang o muc nao: chua chon thi nghe doi ; khong co dong doi that (choi don) thi nghe nguoi o gan */
    private static int loa() {
        return loaChon == 0 ? 0 : loaChon == 2 || !coDoi ? 2 : 1;
    }

    private static boolean loaMo;

    private static void datLoa(boolean lai) {
        boolean b = noiO >= 0 && loa() != 0;
        if (b != loaMo || lai) {                                // lai = doi cho: bo tieng cu dang cho phat
            loaMo = b;
            lenh(2, b ? 1 : 0);
        }
    }

    private static void datMic(int m) {
        int cu = mic;
        if (m != 0 && ((kn & 2) == 0 || (quyen & 2) == 0 || noiO < 0)) {
            m = 0;
        }
        mic = m;
        canBao = true;
        if (m != 0 && cu == 0) {
            soNhan = soGui;
            cua = 20;
            treIt = 1000;
            nhanT = System.currentTimeMillis();
            micMay = M_HOI;
            bao();                                              // may chu phai biet truoc goi tieng dau tien
            lenh(1, 1);
            new Thread(new CtLoa(++luot)).start();
        } else if (m == 0 && cu != 0) {
            lenh(1, 0);
            bao();
            micTo = 0;
        }
    }

    /** luong rieng, chi song trong luc mic bat: lay goi da nen cua may gui di */
    public void run() {
        byte[] b = new byte[2 + GOI];
        while (so == luot && mic != 0 && noiO >= 0) {
            try {
                b[0] = 1;
                int n = dVao.read(b, 0, b.length), k = mic;
                if (n == b.length && k != 0) {
                    long nay = System.currentTimeMillis();
                    if (soGui - soNhan >= cua && Math.abs(nay - nhanT) > 4000) {     // lau khong thay may chu bao gi: thu lai
                        soNhan = soGui;
                        nhanT = nay;
                    }
                    if (soGui - soNhan < cua) {
                        guiSo[b[0] & 255] = ++soGui;
                        guiT[b[0] & 255] = nay;
                        jr m = new jr((byte) 119);
                        DataOutputStream d = m.c();
                        d.writeByte(L_TIENG);
                        d.writeByte(k - 1);
                        d.write(b, 0, n);
                        kt.a().a(m);
                    }
                    continue;
                }
                Thread.sleep(10);
            } catch (InterruptedException e) {
            } catch (Throwable e) {
                break;
            }
        }
    }

    /** bao may chu: dang noi kenh nao, nghe kenh nao, da nghe bao nhieu goi */
    private static void bao() {
        try {
            jr m = new jr((byte) 119);
            DataOutputStream d = m.c();
            d.writeByte(L_TT);
            d.writeByte(0);
            d.writeByte(noiO < 0 ? 0 : mic);
            d.writeByte(noiO < 0 ? 0 : loa());
            d.writeInt(daNghe);
            d.writeByte(xinLai ? 1 : 0);
            xinLai = canBao = false;
            chuaBao = 0;
            baoT = System.currentTimeMillis();
            kt.a().a(m);
        } catch (Throwable e) {
        }
    }

    private static void hoi(int viec, int id, int a) {
        try {
            jr m = new jr((byte) 119);
            DataOutputStream d = m.c();
            d.writeByte(L_TT);
            d.writeByte(viec);
            d.writeInt(id);
            if (a >= 0) {
                d.writeByte(a);
            }
            kt.a().a(m);
        } catch (Throwable e) {
        }
    }

    // ================================================================== goi tu CtGame

    static void vao(int kieu) {
        if (kieu == noiO || !may() || !mo()) {
            return;
        }
        int cu = noiO;
        noiO = kieu;
        if (mic != 0 && !(cu == 0 && kieu == 1 && mic == 1)) {  // chi giu mic khi dang noi voi doi o sanh roi cung vao khu cho ; vao tran, het tran, kenh "gan" doi cho: tat
            datMic(0);
        }
        long nay = System.currentTimeMillis();
        synchronized (TEN) {
            java.util.Vector bo = new java.util.Vector();
            for (java.util.Enumeration e = TENT.keys(); e.hasMoreElements();) {
                Object k = e.nextElement();
                if (Math.abs(nay - ((Long) TENT.get(k)).longValue()) > 2500) {
                    bo.addElement(k);
                }
            }
            for (int i = 0; i < bo.size(); i++) {
                TEN.remove(bo.elementAt(i));
                TENT.remove(bo.elementAt(i));
            }
            tat = new int[0];
            ngN = 0;
        }
        toi = -1;
        moT = 0;
        datLoa(true);
        xinLai = canBao = true;
    }

    static void ra() {
        if (noiO < 0) {
            return;
        }
        datMic(0);
        noiO = -1;
        datLoa(false);
        bao();
        synchronized (TEN) {
            TEN.clear();
            TENT.clear();
            ngN = 0;
        }
        loaChon = -1;
        coDoi = false;
        moT = chuT = 0;
    }

    /** canh ten nguoi nay co bieu tuong khong: dang noi (minh nghe thay), chinh minh dang noi, hoac da bi minh tat tieng (loa gach) */
    static boolean dangNoi(int id) {
        return to(id) > 0 || noiO >= 0 && daTat(id);
    }

    private static int to(int id) {
        if (noiO < 0) {
            return 0;
        }
        if (id == toi && id >= 0) {
            return mic != 0 ? micTo : 0;
        }
        synchronized (TEN) {
            for (int i = 0; i < ngN; i++) {
                if (ngId[i] == id) {
                    return ngTo[i];
                }
            }
        }
        return 0;
    }

    static int veBieuTuong(Graphics g, int id, int x, int y) {
        int t = to(id);
        boolean im = noiO >= 0 && daTat(id);
        if (t <= 0 && !im) {
            return 0;
        }
        CtHinh.goc(g, "lmn", im ? 3 : t > 62 ? 2 : t > 34 ? 1 : 0, 12, x, y);
        return 14;
    }

    static void ten(int id, String s) {
        if (s != null) {
            synchronized (TEN) {
                Integer k = new Integer(id);
                TEN.put(k, s);
                TENT.put(k, new Long(System.currentTimeMillis()));
            }
        }
    }

    static void nhip(long now) {
        if (noiO < 0 || dRa == null) {
            return;
        }
        if (canBao || chuaBao >= 6 || chuaBao > 0 && Math.abs(now - chuaBaoT) > 240 || Math.abs(now - baoT) > 4000) {
            bao();
        }
        if (giu == 2 && !giuXong && now - giuT > 450 && now >= giuT) {
            moDs(now);
        }
        if (Math.abs(now - nhipT) > 500) {
            nhipT = now;
            lenh(3, 0);
            CtGame o = CtGame.inst;
            if (mic != 0 && now - veT > (o != null && o.banDoTo ? 60000 : 12000) && veT != 0) {      // nut mic bi an lau ma mic van bat: nguoi choi khong thay la minh dang noi -> tat (mo ban do to ban duong di: cho 1 phut)
                datMic(0);
            }
        }
        if (Math.abs(now - ttT) < 50) {
            return;
        }
        ttT = now;
        int n = 0;
        try {
            tt[0] = 2;
            n = dVao.read(tt, 0, tt.length);
        } catch (Throwable e) {
        }
        if (n < 3) {
            return;
        }
        micMay = tt[0];
        micTo = tt[1];
        if (mic != 0 && micMay < 0) {                           // may tu ngat: khong co quyen, mic hong, cuoc goi toi, khoa man
            datMic(0);
            noiChu(micMay == M_CAM ? "Chưa cho dùng micro. Mở Cài đặt của máy, chọn Avatar 250, bật quyền Micro." : micMay == M_NGAT ? "Mic đã tự tắt" : "Không mở được micro, có thể app khác đang dùng", now);
        }
        int lon = 0;
        synchronized (TEN) {
            for (int i = 0; i < ngN; i++) {
                ngTo[i] = 0;
            }
            for (int k = 0, p = 3; k < tt[2] && p + 5 <= n; k++, p += 5) {
                int id = (tt[p] & 255) << 24 | (tt[p + 1] & 255) << 16 | (tt[p + 2] & 255) << 8 | tt[p + 3] & 255, i = cho(id, now);
                ngTo[i] = tt[p + 4];
                ngT[i] = now;
                lon = Math.max(lon, tt[p + 4]);
                if (!TEN.containsKey(new Integer(id)) && Math.abs(now - hoiT[i]) > 5000) {
                    hoiT[i] = now;
                    hoi(2, id, -1);
                }
            }
        }
        loaTo = lon;
    }

    /** o cua nguoi nay trong danh sach vua noi ; chua co thi them, day thi thay nguoi im lau nhat */
    private static int cho(int id, long now) {
        int cu = 0;
        for (int i = 0; i < ngN; i++) {
            if (ngId[i] == id) {
                return i;
            }
            if (ngT[i] < ngT[cu]) {
                cu = i;
            }
        }
        int i = ngN < DS ? ngN++ : cu;
        ngId[i] = id;
        ngTo[i] = 0;
        ngT[i] = now;
        hoiT[i] = 0;
        return i;
    }

    // ================================================================== may chu

    static void tin(int sub, DataInputStream d) throws java.io.IOException {
        if (sub == L_TIENG) {
            if (noiO < 0 || dRa == null) {
                return;
            }
            daNghe++;
            if (chuaBao++ == 0) {
                chuaBaoT = System.currentTimeMillis();
            }
            int id = d.readInt(), seq = d.readByte(), c = d.readByte();
            if (loa() == 0 || daTat(id)) {
                return;
            }
            synchronized (KHOA) {
                goiRa[0] = 1;
                goiRa[1] = (byte) (id >> 24);
                goiRa[2] = (byte) (id >> 16);
                goiRa[3] = (byte) (id >> 8);
                goiRa[4] = (byte) id;
                goiRa[5] = (byte) seq;
                goiRa[6] = (byte) (c & 3);
                goiRa[7] = (byte) (c >> 4 & 1);
                d.readFully(goiRa, 8, GOI);
                dRa.write(goiRa, 0, goiRa.length);
            }
            return;
        }
        int viec = d.readByte();
        if (viec == 3) {                                        // may chu da nhan toi goi tieng nay cua minh
            int k = d.readByte() & 255;
            long nay = System.currentTimeMillis(), tre = nay - guiT[k];
            if (guiSo[k] > soNhan && guiSo[k] <= soGui && tre >= 0) {
                soNhan = guiSo[k];
                treIt = Math.min(treIt + 2, tre);
                cua = tre - treIt > 250 ? Math.max(8, cua * 7 / 10) : tre - treIt < 100 ? Math.min(35, cua + 3) : cua;
            }
            nhanT = nay;
        } else if (viec == 2) {
            int id = d.readInt();
            ten(id, d.readUTF());
        } else if (viec == 0) {
            int q = d.readByte();
            toi = d.readInt();
            boolean dd = d.readByte() != 0, doi = dd != coDoi;
            int n = d.readByte();
            int[] t = new int[n < 0 ? 0 : n];
            for (int i = 0; i < t.length; i++) {
                t[i] = d.readInt();
            }
            quyen = q;
            coDoi = dd;
            tat = t;
            datLoa(false);
            canBao |= doi || mic != 0;                          // vua doi cho: may chu da tat mic phia no, bao lai cho khop
            if (doi) {
                if (mic == 1 && !dd) {                          // dong doi roi: khong tu chuyen sang noi cho nguoi la nghe
                    datMic(0);
                }
            }
            if (mic != 0 && (q & 2) == 0) {
                datMic(0);
                noiChu((q & 1) == 0 ? "Loa mic đang tạm đóng" : "Bạn đang bị khóa mic", System.currentTimeMillis());
            }
        }
    }

    private static boolean daTat(int id) {
        int[] t = tat;
        for (int i = 0; i < t.length; i++) {
            if (t[i] == id) {
                return true;
            }
        }
        return false;
    }

    /** tat / mo tieng 1 nguoi ; may chu nho theo tai khoan nen doi khu, vao tran van giu */
    private static void doiTat(int id) {
        int[] t = tat;
        boolean co = daTat(id);
        int[] m = new int[co ? t.length - 1 : t.length + 1];
        for (int i = 0, k = 0; i < t.length; i++) {
            if (t[i] != id) {
                m[k++] = t[i];
            }
        }
        if (!co) {
            m[t.length] = id;
        }
        tat = m;
        hoi(1, id, co ? 0 : 1);
    }

    // ================================================================== ve

    static int rong(int c) {
        return co() ? (kn & 2) != 0 ? 2 * c + CACH : c : 0;
    }

    /** hinh trong lm.png: tat, doi, gan (ca nut) roi hai khung chi co hinh mau (doi, gan) ; 10, 11 vien sang luc dang noi */
    private static void nut(Graphics g, int k, int kieu, int to, int x, int y) {
        CtHinh.goc(g, "lm", k + kieu, NUT, x, y);
        if (to > 0 && kieu > 0) {                               // hinh mic / loa (hang 4 toi 18) do mau tu duoi len theo do to
            int cao = 4 + to * 12 / 100, sy = 18 - (cao > 15 ? 15 : cao);
            CtHinh.goc(g, "lm", 9 + kieu, NUT, x, y);
            CtHinh.phan(g, "lm", k + 2 + kieu, NUT, sy, 19 - sy, x + NUT / 2, y + NUT / 2);
        }
    }

    /** ten nguoi dang noi, danh sach tat tieng ve tu (x, y) tro xuong thay vi ngay duoi hai nut (cho do co vat khac) ; x < 0 = nhu cu */
    static void choTen(int x, int y) {
        tX = x;
        tY = y;
    }

    static void ve(Graphics g, int x, int y, int c) {
        if (!co() || noiO < 0) {
            nX = -999;
            return;
        }
        long now = veT = System.currentTimeMillis();
        nX = x;
        nY = y;
        nCo = c;
        int l = (c - NUT) / 2, m = mic, o = loa();
        if ((kn & 2) != 0) {
            boolean cho = m != 0 && micMay == M_HOI && now / 300 % 2 == 0;       // dang hoi quyen / dang mo micro: nhay
            nut(g, 0, cho ? 0 : m, micMay == M_THU ? micTo : 0, x + l, y + l);
            x += c + CACH;
        }
        nut(g, 5, o, loaTo, x + l, y + l);
        danhSach(g, now);
    }

    /** ten nguoi dang noi, duoi hai nut (nut o nua duoi man thi ve len tren) ; cham vao ten = tat / mo tieng nguoi do */
    private static void danhSach(Graphics g, long now) {
        int W = main.a.m, H = main.a.n;
        CtGame o = CtGame.inst;
        if (o != null) {
            W = o.getWidth();
            H = o.getHeight();
        }
        boolean mo = moT != 0 && now - moT < 6000 && now >= moT, len = nY > H / 2, phai = nX > W / 2;
        int cao = mo ? 24 : 16, rongNut = rong(nCo), y = len ? nY - 3 - cao : nY + nCo + 3, n = 0;
        if (tX >= 0) {
            len = false;
            phai = tX > W / 2;
            y = tY;
            rongNut = 0;
        }
        if (tX < 0 && !len && H > W) {                          // man doc: ngay duoi hai nut la thanh "Dang cho" (khu cho), o cua dong doi (trong tran)
            y += noiO == 1 ? 28 : noiO == 2 && coDoi ? 31 : 0;
        }
        if (tX < 0 && !len && W > H && o != null && o.tran != null && !o.tran.cho && CtHud.bossGan(o.tran, now) != null) {
            y += 28;                                            // man ngang: ten + thanh mau boss nam ngay duoi hai nut
        }
        int gX = tX >= 0 ? tX : nX;
        dongN = 0;
        dongW = mo ? Math.max(128, CtHinh.rong(HUONG_DAN, 1) + 14) : 128;
        dongX = phai ? gX + rongNut - dongW : gX;
        dongX = dongX < 3 ? 3 : dongX + dongW > W - 3 ? W - 3 - dongW : dongX;
        if (chu != null && now - chuT < 4500 && now >= chuT) {
            int rg = 0;
            String[] s = xuongDong(chu[0], Math.min(W - 10, 224) - 14);
            for (int i = 0; i < s.length; i++) {
                rg = Math.max(rg, CtHinh.rong(s[i], 1) + 14);
            }
            int cx = phai ? gX + rongNut - rg : gX;
            cx = cx < 5 ? 5 : cx + rg > W - 5 ? W - 5 - rg : cx;
            int hc = s.length * 14 + 7, cy = tX < 0 && len ? nY - 3 - hc : y;
            CtHinh.mo(g, cx, cy, rg, hc, 0xD8101820);
            for (int i = 0; i < s.length; i++) {
                CtHinh.chu(g, s[i], cx + 7, cy + 4 + i * 14, 0, 1);
            }
            return;
        }
        if (mo) {
            int d = len ? cao - 18 : 0;
            CtHinh.mo(g, dongX, y + d, dongW, 18, 0xD8101820);
            CtHinh.chu(g, ngN == 0 ? "Chưa có ai nói" : HUONG_DAN, dongX + dongW / 2, y + d + 3, 2, 1);
            y += len ? -18 : 18;
        } else if (noiO == 0) {                                 // sanh: bieu tuong loa da nam ngay canh ten nhan vat
            return;
        }
        synchronized (TEN) {
            for (int i = 0; i < ngN && n < (mo ? DS : 4); i++) {
                boolean t = daTat(ngId[i]);
                if (!mo && (now - ngT[i] > 3500 || t && now - ngT[i] > 1500)) {
                    continue;
                }
                Object ten = TEN.get(new Integer(ngId[i]));
                String s = CtHinh.gon(ten == null ? "..." : (String) ten, 1, dongW - 26);
                int w = mo ? dongW : CtHinh.rong(s, 1) + 24, dx = phai ? dongX + dongW - w : dongX;
                CtHinh.mo(g, dx, y, w, cao - (mo ? 0 : 2), mo ? 0xD8101820 : ngTo[i] > 0 ? 0xA0101820 : 0x70101820);
                CtHinh.goc(g, "lmn", t ? 3 : ngTo[i] > 62 ? 2 : ngTo[i] > 34 ? 1 : 0, 12, dx + 4, y + (cao - 2 - 12) / 2);
                CtHinh.chu(g, s, dx + 19, y + (cao - 2 - 12) / 2 - 1, 0, 1);
                dongId[n] = ngId[i];
                dongY[n++] = y;
                y += len ? -cao : cao;
            }
        }
        dongN = n;
    }

    private static String[] xuongDong(String s, int w) {
        java.util.Vector v = new java.util.Vector();
        while (CtHinh.rong(s, 1) > w) {
            int k = s.length();
            while (k > 1 && CtHinh.rong(s.substring(0, k), 1) > w) {
                int c = s.lastIndexOf(' ', k - 1);
                k = c > 0 ? c : k - 1;
            }
            v.addElement(s.substring(0, k));
            s = s.substring(k).trim();
        }
        v.addElement(s);
        String[] r = new String[v.size()];
        v.copyInto(r);
        return r;
    }

    private static void noiChu(String s, long now) {
        chu = new String[]{s};
        chuT = now;
    }

    // ================================================================== cham

    /** 0 khong trung, 1 mic, 2 loa, 3 + i = ten thu i. Vung cham noi ra ngoai toi thieu 32 diem (44 diem that) */
    private static int trung(int px, int py) {
        if (nX < -900 || !co() || Math.abs(System.currentTimeMillis() - veT) > 700) {      // nut dang bi an (bang ket qua, ban do to...): cham vao cho do khong tinh
            return 0;
        }
        int them = nCo < 32 ? (33 - nCo) / 2 : 0, x = nX;
        if (py >= nY - them && py < nY + nCo + them) {
            if ((kn & 2) != 0) {
                if (px >= x - them && px < x + nCo + CACH / 2) {
                    return 1;
                }
                x += nCo + CACH;
            }
            if (px >= x - CACH / 2 && px < x + nCo + them) {
                return 2;
            }
        }
        boolean mo = moT != 0 && System.currentTimeMillis() - moT < 6000;
        for (int i = 0; i < dongN; i++) {
            if (px >= dongX - 4 && px < dongX + dongW + 4 && py >= dongY[i] - 1 && py < dongY[i] + (mo ? 23 : 15)) {
                return 3 + i;
            }
        }
        return 0;
    }

    /** giu nut loa: mo danh sach tat tieng. Them ca nhung nguoi da bi tat, vi may chu khong gui tieng cua ho nua nen ho khong tu hien ra de mo lai */
    private static void moDs(long now) {
        giuXong = true;
        moT = now;
        int[] t = tat;
        synchronized (TEN) {
            for (int i = 0; i < t.length && i < DS; i++) {
                cho(t[i], now);
                if (!TEN.containsKey(new Integer(t[i]))) {
                    hoi(2, t[i], -1);
                }
            }
        }
    }

    static boolean nhan(int px, int py) {
        giu = trung(px, py);
        giuT = System.currentTimeMillis();
        giuXong = false;
        return giu != 0;
    }

    static void nha(int px, int py) {
        giu = 0;
        giuXong = false;
    }

    static boolean cham(int px, int py) {
        long nay = System.currentTimeMillis();
        if (giu == 2 && !giuXong && nay - giuT > 450) {          // may ve cham, nhip() chua kip thay la dang giu
            moDs(nay);
        }
        boolean xong = giuXong;
        int k = trung(px, py);
        k = k == giu ? k : 0;                                   // nhan nut nay truot sang nut kia: khong tinh
        giu = 0;
        giuXong = false;
        if (xong) {                                             // vua giu nut loa mo danh sach: nha tay khong doi che do
            return true;
        }
        if (k == 0) {
            return false;
        }
        CtAm.keu(CtAm.NUT, 50);
        if (k == 1) {
            if ((quyen & 2) == 0) {
                noiChu("Bạn đang bị khóa mic", System.currentTimeMillis());
            } else {
                chuT = 0;
                datMic(mic == 0 ? coDoi ? 1 : 2 : mic == 1 ? 2 : 0);
            }
        } else if (k == 2) {
            int o = loa();
            loaChon = o == 1 ? 2 : o == 2 ? 0 : coDoi ? 1 : 2;
            datLoa(false);
            canBao = true;
        } else {
            int i = k - 3;
            if (i < dongN) {
                doiTat(dongId[i]);
                if (moT != 0) {
                    moT = System.currentTimeMillis();
                }
            }
        }
        return true;
    }
}
