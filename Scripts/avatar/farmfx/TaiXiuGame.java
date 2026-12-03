import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Display;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.Font;
import javax.microedition.lcdui.Graphics;

/**
 * Lan 73 (app ban 23) - BAN TAI XIU (quan tri: "tai xiu cho no vo ban, hien nhu kieu game tai xiu that" + "hien lich su 20 cau
 * gan day de nguoi choi quan sat").
 * Man rieng (Canvas rieng nhu ban ban ca, nhung KHONG dang ky ve phong to: chu he thong cua may chi co 1 co nen de nguyen ti le
 * man game - ban HD van ve hinh tron, o bo goc va chu o do net cao): dia + bat o giua (dem nguoc luc dat cuoc; het gio thi lac bat roi mo 3 vien xuc xac),
 * cua TAI ben trai / XIU ben phai (tong tien + so nguoi dang dat, cuoc cua minh), day 20 cau gan nhat, hang phinh de cong tien,
 * nut doi xu / luong, Xoa, DAT CUOC. Moi hinh deu ve bang net (khong dung anh) nen net o moi co man: ngang, doc, J2ME.
 * Kenh 119: gui 50 (vao ban), 51 (roi ban), 52 (dat: byte cua 0 Tai / 1 Xiu, byte tien 0 xu / 1 luong, int so tien);
 * nhan 53 (trang thai, may chu gui moi giay) va 54 (dong bao). May chu giu luat: moi phien dat 1 lan, toi da 50 trieu xu / 5.000 luong.
 * Nguoi ngoi ban ("thay duoc nhung ai dang choi o day, hien nhan vat"): may chu gui 57 (danh sach: ma, ten, cua da dat, do dang mac) moi khi
 * danh sach doi; app ve NHAN VAT THAT cua tung nguoi (lop hn cua game, ve bang hn.a(g, x, y, false)), tat ca dung MOT HANG tren san go
 * ngay duoi ban ("cho mot hang dung o duoi cung"); ai da dat thi co cham do (Tai) / xanh (Xiu) canh dau. Chat: nut bong chat o thanh tren -> GoChu (thanh go + ban phim dien thoai, gui xong / cham ra ngoai la
 * ban phim tu dong); gui 55 (UTF), may chu phat 56 (ma, ten, chu) cho ca ban -> bong chat tren dau nhan vat (khong thay nhan vat thi hien dong bao).
 * Phim (may khong cam ung): trai / phai chon cua, len = cong phinh dang chon, xuong = doi phinh, 5 / OK = dat,
 * phim mem trai / * = doi xu - luong, 0 = xoa, phim mem phai / # = thoat.
 */
public final class TaiXiuGame extends Canvas implements Runnable {

    static final int C_MO = 50, C_DONG = 51, C_CUOC = 52, S_TRANG_THAI = 53, S_BAO = 54, C_CHAT = 55, S_CHAT = 56, S_NGUOI = 57;
    /** kich thuoc 1 nhan vat (diem anh game) */
    static final int AV_W = 30, AV_H = 42;
    static final int[] CHIP_XU = { 10000, 100000, 1000000, 5000000, 10000000 };
    static final int[] CHIP_LUONG = { 1, 10, 50, 100, 500 };
    static final String[] TEN_XU = { "10K", "100K", "1M", "5M", "10M" };
    static final String[] TEN_LUONG = { "1", "10", "50", "100", "500" };
    static final int[] MAU_CHIP = { 0x3f8fd6, 0x2fae6a, 0xe0932b, 0xc8433c, 0x8a55c8 };
    /** 7 thanh cua so: bit 0 = a (tren), 1 = b, 2 = c, 3 = d (duoi), 4 = e, 5 = f, 6 = g (giua) */
    static final int[] THANH = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
    static final int VANG = 0xf2c230, DO = 0xa81f24, XANH = 0x1d4f9e, KEM = 0xfff4d6;

    /** thoi gian lac bat truoc khi mo (ms) */
    static final int LAC_MS = 1800;

    static TaiXiuGame inst;

    Displayable prev;
    boolean running;
    int W, H, U;
    Font fS, fM, fL;

    // ---- may chu gui
    boolean coTin;
    int phien, giaiDoan, conLai;
    long[] tong = new long[4];
    int nTai, nXiu;
    int cuaToi = -1, tienToi, soToi;
    long xu, luong;
    int[] xx = new int[3];
    int[] cau = new int[0];
    int maxXu = 50000000, maxLuong = 5000;

    // ---- nguoi choi dang chon
    int cua = -1, tien, chip = 1;
    long cho;
    String toast = "", baoCho;
    long baoChoLuc, xuHien, luongHien;
    long toastDen, kqLuc, now, moLuc;
    int phienKq = -1;

    // ---- bo cuc (tinh lai moi khung hinh)
    int[] rTai = new int[4], rXiu = new int[4], rCau = new int[4], rTien = new int[4], rXoa = new int[4], rDat = new int[4], rThoat = new int[4];
    int[][] rChip = new int[5][4];
    int dX, dY, dR, topH, bangH;
    /** le an toan (tai tho, goc bo) cua man hinh - app HD bao qua "j2n.le"; vung ve duoc: X0..X1, 0..Y1 */
    int leL, leR, leB, X0, X1, Y1;
    int[] rChat = new int[4];
    final GoChu go = new GoChu();
    // ---- nguoi dang ngoi ban (may chu gui lenh 57) + cho dung cua nguoi chua dat cuoc
    final Object khoa = new Object();
    int[] ngId = new int[0], ngCua = new int[0];
    String[] ngTen = new String[0], ngKy = new String[0];
    Object[] ngHn = new Object[0];
    int tongNguoi;
    int[] rNguoi = new int[4];
    boolean manNho;
    long xepLuc;
    int[] viX = new int[0], viY = new int[0];
    // ---- bong chat
    int[] bbId = new int[6];
    String[] bbTen = new String[6], bbChu = new String[6];
    long[] bbDen = new long[6];
    int[] bongX = new int[6], bongY = new int[6], bongW = new int[6], bongH = new int[6];
    int soBong;
    boolean ngang;

    private TaiXiuGame() {
    }

    // ------------------------------------------------------------------ mo / dong / mang

    /** bam o "Tài Xỉu" o sanh OnGame */
    public static void mo() {
        try {
            if (inst != null) {
                return;
            }
            TaiXiuGame g = new TaiXiuGame();
            g.setFullScreenMode(true);
            Display disp = Display.getDisplay(main.GameMidlet.h);
            g.prev = disp.getCurrent();
            g.fS = Font.getFont(Font.FACE_SYSTEM, Font.STYLE_BOLD, Font.SIZE_SMALL);
            g.fM = Font.getFont(Font.FACE_SYSTEM, Font.STYLE_BOLD, Font.SIZE_MEDIUM);
            g.fL = Font.getFont(Font.FACE_SYSTEM, Font.STYLE_BOLD, Font.SIZE_LARGE);
            g.moLuc = System.currentTimeMillis();
            try {
                String le = System.getProperty("j2n.le");           // "trai,phai,duoi,..." (chi app HD); jar J2ME tra null
                if (le != null && le.length() > 0) {
                    int a = le.indexOf(','), b = le.indexOf(',', a + 1), c = le.indexOf(',', b + 1);
                    g.leL = Integer.parseInt(le.substring(0, a));
                    g.leR = Integer.parseInt(le.substring(a + 1, b));
                    g.leB = Integer.parseInt(c < 0 ? le.substring(b + 1) : le.substring(b + 1, c));
                }
            } catch (Throwable e) {
                g.leL = g.leR = g.leB = 0;
            }
            g.bao(g.goiY());
            g.toastDen = g.moLuc + 6000;
            inst = g;
            g.running = true;
            disp.setCurrent(g);
            new Thread(g).start();
            gui(C_MO, null);
        } catch (Throwable t) {
            inst = null;
            t.printStackTrace();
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

    /** TuDong.tin: lenh 53 / 54 tu may chu (luong mang) */
    public static void tin(int sub, DataInputStream d) {
        TaiXiuGame g = inst;
        if (g == null) {
            return;
        }
        try {
            if (sub == S_BAO) {
                String s = d.readUTF();
                long luc = System.currentTimeMillis();
                // bao thang / thua toi luc bat con dang lac: giu lai, mo bat xong moi hien (khong lo ket qua truoc)
                if (g.cuaToi >= 0 && (g.giaiDoan == 1 ? luc - g.kqLuc < LAC_MS : g.conLai <= 2)) {
                    g.baoCho = s;
                    g.baoChoLuc = luc;
                } else {
                    g.bao(s);
                }
                return;
            }
            if (sub == S_CHAT) {
                g.nhanChat(d.readInt(), d.readUTF(), d.readUTF());
                return;
            }
            if (sub == S_NGUOI) {
                g.nhanNguoi(d);
                return;
            }
            int p = d.readInt(), gd = d.readByte(), cl = d.readByte() & 0xff;
            long[] t = new long[4];
            for (int i = 0; i < 4; i++) {
                t[i] = d.readLong();
            }
            int a = d.readShort(), b = d.readShort();
            int ct = d.readByte(), tt = d.readByte(), st = d.readInt();
            long x = d.readLong(), l = d.readLong();
            int[] v = new int[3];
            for (int i = 0; i < 3; i++) {
                v[i] = d.readByte();
            }
            int n = d.readByte();
            int[] c = new int[n < 0 ? 0 : n];
            for (int i = 0; i < c.length; i++) {
                c[i] = d.readByte();
            }
            g.maxXu = d.readInt();
            g.maxLuong = d.readInt();
            long bayGio = System.currentTimeMillis();
            if (gd == 1 && p != g.phienKq) {
                g.phienKq = p;
                g.kqLuc = cl >= 6 ? bayGio : bayGio - 3000;     // vao ban giua luc mo ket qua: khong lac lai
            }
            if (p != g.phien) {
                g.cho = 0;
            }
            g.phien = p;
            g.giaiDoan = gd;
            g.conLai = cl;
            g.tong = t;
            g.nTai = a;
            g.nXiu = b;
            g.cuaToi = ct;
            g.tienToi = tt;
            g.soToi = st;
            g.xu = x;
            g.luong = l;
            g.xx = v;
            g.cau = c;
            g.coTin = true;
        } catch (Throwable t) {
        }
    }

    void nhanNguoi(DataInputStream d) throws Exception {
        int tong = d.readShort(), n = d.readByte();
        int[] id = new int[n], cua = new int[n];
        String[] ten = new String[n], ky = new String[n];
        Object[] h = new Object[n];
        int[] cuId = ngId;
        String[] cuKy = ngKy;
        Object[] cuHn = ngHn;
        for (int i = 0; i < n; i++) {
            id[i] = d.readInt();
            ten[i] = d.readUTF();
            cua[i] = d.readByte();
            d.readByte();
            d.readInt();
            int m = d.readByte();
            short[] mon = new short[m < 0 ? 0 : m];
            StringBuffer sb = new StringBuffer();
            for (int k = 0; k < mon.length; k++) {
                mon[k] = d.readShort();
                sb.append(mon[k]).append(',');
            }
            ky[i] = sb.toString();
            // nguoi cu, do khong doi: giu nguyen nhan vat (khong tao lai, khong nhay hinh)
            for (int k = 0; k < cuId.length; k++) {
                if (cuId[k] == id[i] && cuKy[k].equals(ky[i])) {
                    h[i] = cuHn[k];
                    break;
                }
            }
            if (h[i] == null) {
                try {
                    hn a = new hn();
                    a.w = id[i];
                    a.a(ten[i]);
                    for (int k = 0; k < mon.length; k++) {
                        a.a(new hx(mon[k]));
                    }
                    a.h();
                    h[i] = a;
                } catch (Throwable e) {
                }
            }
        }
        synchronized (khoa) {
            ngId = id;
            ngTen = ten;
            ngCua = cua;
            ngKy = ky;
            ngHn = h;
            tongNguoi = tong;
        }
    }

    void nhanChat(int id, String ten, String chu) {
        if (chu == null || chu.length() == 0) {
            return;
        }
        int o = 0;
        long bayGio = System.currentTimeMillis();
        for (int i = 0; i < bbId.length; i++) {
            if (bbChu[i] != null && bbId[i] == id) {
                o = i;
                break;
            }
            if (bbChu[i] == null || bbDen[i] < bbDen[o]) {
                o = i;
            }
        }
        bbId[o] = id;
        bbTen[o] = ten;
        bbDen[o] = bayGio + 4500;
        bbChu[o] = chu;
    }

    void bao(String s) {
        toast = s == null ? "" : s;
        toastDen = System.currentTimeMillis() + 2800;
    }

    void dong() {
        if (!running) {
            return;
        }
        running = false;
        go.tat();
        gui(C_DONG, null);
        if (inst == this) {
            inst = null;
        }
        try {
            Display disp = Display.getDisplay(main.GameMidlet.h);
            if (prev != null) {
                disp.setCurrent(prev);
            } else {
                disp.setCurrent(main.a.a);
            }
        } catch (Throwable t) {
        }
    }

    public void run() {
        while (running) {
            long t0 = System.currentTimeMillis();
            try {
                String c = go.lay();
                if (c != null) {
                    ByteArrayOutputStream bo = new ByteArrayOutputStream();
                    new DataOutputStream(bo).writeUTF(c);
                    gui(C_CHAT, bo.toByteArray());
                }
                repaint();
                serviceRepaints();
            } catch (Throwable e) {
            }
            long dt = System.currentTimeMillis() - t0;
            try {
                Thread.sleep(dt < 45 ? 50 - dt : 5);
            } catch (InterruptedException e) {
            }
        }
    }

    // ------------------------------------------------------------------ bo cuc

    int d(int n) {
        return n * U / 16;
    }

    static void dat(int[] r, int x, int y, int w, int h) {
        r[0] = x;
        r[1] = y;
        r[2] = w;
        r[3] = h;
    }

    static boolean trong(int[] r, int x, int y) {
        return x >= r[0] && y >= r[1] && x < r[0] + r[2] && y < r[1] + r[3];
    }

    /** o cua thap (man ngang, man nho): so lieu gom 1 dong */
    boolean cuaThap(int[] r) {
        return r[3] < d(104);
    }

    /** chieu cao khoi chu lon "TAI" / "XIU" trong 1 o cua */
    int caoChu(int[] r) {
        int fh = fS.getHeight();
        int chuB = cuaThap(r) ? fh + d(2) : fM.getHeight() + fh + d(3);
        int hc = (r[3] - chuB - d(8)) * 100 / 150;
        if (hc * 23 / 10 > r[2] - d(16)) {
            hc = (r[2] - d(16)) * 10 / 23;
        }
        if (hc > d(40)) {
            hc = d(40);
        }
        return hc < 8 ? 8 : hc;
    }

    void boCuc() {
        W = getWidth();
        H = getHeight();
        int nho = W < H ? W : H;
        U = nho * 16 / 240;
        if (U < 12) {
            U = 12;
        }
        ngang = W > H;
        X0 = leL;
        X1 = W - leR;
        Y1 = H - leB;
        int w = X1 - X0;
        int p = d(4);
        topH = d(24);
        int nut = d(30), tenH = fS.getHeight();
        dat(rThoat, X1 - p - nut, (topH - d(20)) / 2 + d(1), nut, d(20));
        dat(rChat, rThoat[0] - p - nut, rThoat[1], nut, d(20));
        bangH = 0;
        int ngH = AV_H + tenH + d(5);             // hang nguoi dung: nhan vat + ten
        if (ngang) {
            manNho = false;
            int botH = d(46), cauH = d(20);
            int y0 = topH, h = Y1 - topH - cauH - botH - ngH;
            int pw = w * 30 / 100;
            dat(rTai, X0 + p, y0 + p, pw, h - 2 * p);
            dat(rXiu, X1 - p - pw, y0 + p, pw, h - 2 * p);
            dR = h / 2 - d(2);
            int gioi = (w - 2 * pw - 4 * p) / 2;
            if (dR > gioi) {
                dR = gioi;
            }
            dX = X0 + w / 2;
            dY = y0 + h / 2;
            dat(rNguoi, X0 + p, y0 + h, w - 2 * p, ngH);
            dat(rCau, X0 + p, y0 + h + ngH, w - 2 * p, cauH);
            int by = Y1 - botH + p, bh = botH - 2 * p;
            int cw = bh;
            for (int i = 0; i < 5; i++) {
                dat(rChip[i], X0 + p + i * (cw + p), by, cw, bh);
            }
            int conX = X0 + p + 5 * (cw + p), conW = X1 - conX - p;
            int w1 = conW * 26 / 100, w2 = conW * 22 / 100, w3 = conW - w1 - w2 - 2 * p;
            dat(rTien, conX, by, w1, bh);
            dat(rXoa, conX + w1 + p, by, w2, bh);
            dat(rDat, conX + w1 + w2 + 2 * p, by, w3, bh);
        } else {
            manNho = Y1 < d(420);                  // may nho (240x320...): bo dai thong bao, 20 cau xep 1 hang, nut thap hon
            int chipH = manNho ? d(40) : d(48), nutH = manNho ? d(30) : d(36), cauH = manNho ? d(16) : d(34);
            bangH = manNho ? 0 : 2 * fS.getHeight() + d(6);   // man doc: 1 dai thong bao co dinh ngay duoi thanh tren (2 dong chu)
            int conLaiH = Y1 - topH - bangH - chipH - nutH - cauH - ngH - 6 * p;
            int py, ph;
            dX = X0 + w / 2;
            if (manNho) {
                // may nho: dia nam GIUA 2 o cua tren cung 1 hang (dia dat tren 2 o nhu man lon thi so dem be khong doc duoc)
                ph = conLaiH + p > d(120) ? d(120) : conLaiH + p;
                py = topH + p;
                int pwN = w * 29 / 100;
                dR = ph / 2 - d(1);
                if (dR > (w - 2 * pwN - 4 * p) / 2) {
                    dR = (w - 2 * pwN - 4 * p) / 2;
                }
                dY = py + ph / 2;
                dat(rTai, X0 + p, py, pwN, ph);
                dat(rXiu, X1 - p - pwN, py, pwN, ph);
            } else {
                dR = w * 23 / 100;
                if (dR * 2 > conLaiH * 50 / 100) {
                    dR = conLaiH * 25 / 100;
                }
                dY = topH + bangH + p + dR;
                py = dY + dR + p;
                ph = Y1 - py - ngH - cauH - chipH - nutH - 5 * p;
                int pw = (w - 3 * p) / 2;
                dat(rTai, X0 + p, py, pw, ph);
                dat(rXiu, X0 + 2 * p + pw, py, pw, ph);
            }
            dat(rNguoi, X0 + p, py + ph + p, w - 2 * p, ngH);
            dat(rCau, X0 + p, py + ph + ngH + 2 * p, w - 2 * p, cauH);
            int cy = py + ph + ngH + cauH + 3 * p;
            int cw = (w - 6 * p) / 5;
            if (cw > chipH) {
                cw = chipH;
            }
            int cx0 = X0 + (w - (5 * cw + 4 * p)) / 2;
            for (int i = 0; i < 5; i++) {
                dat(rChip[i], cx0 + i * (cw + p), cy + (chipH - cw) / 2, cw, cw);
            }
            int ny = cy + chipH + p;
            int w1 = (w - 4 * p) * 30 / 100, w2 = (w - 4 * p) * 24 / 100, w3 = w - 4 * p - w1 - w2;
            dat(rTien, X0 + p, ny, w1, nutH);
            dat(rXoa, X0 + 2 * p + w1, ny, w2, nutH);
            dat(rDat, X0 + 3 * p + w1 + w2, ny, w3, nutH);
        }
    }

    // ------------------------------------------------------------------ ve

    Font vua(int cao) {
        if (fL.getHeight() <= cao) {
            return fL;
        }
        if (fM.getHeight() <= cao) {
            return fM;
        }
        return fS;
    }

    static String cham(long v) {
        String s = Long.toString(v < 0 ? -v : v);
        StringBuffer sb = new StringBuffer();
        for (int i = 0; i < s.length(); i++) {
            if (i > 0 && (s.length() - i) % 3 == 0) {
                sb.append('.');
            }
            sb.append(s.charAt(i));
        }
        return (v < 0 ? "-" : "") + sb.toString();
    }

    /** so gon: 12,5M / 3,2 ti / 850K */
    static String gon(long v) {
        if (v >= 1000000000L) {
            return (v / 1000000000L) + "," + (v % 1000000000L) / 100000000L + " tỷ";
        }
        if (v >= 1000000) {
            long le = (v % 1000000) / 100000;
            return (v / 1000000) + (le != 0 ? "," + le : "") + "M";
        }
        if (v >= 10000) {
            return (v / 1000) + "K";
        }
        return cham(v);
    }

    static int isqrt(int v) {
        if (v <= 0) {
            return 0;
        }
        int r = v, t = (r + 1) / 2;
        while (t < r) {
            r = t;
            t = (r + v / r) / 2;
        }
        return r;
    }

    /** net day co dau tron: xep cac cham tron sat nhau doc theo net (ban HD ve hinh tron net cao nen canh net muot, khong rang cua) */
    static void net(Graphics g, int x1, int y1, int x2, int y2, int day) {
        if (day < 2) {
            day = 2;
        }
        int dx = x2 - x1, dy = y2 - y1;
        int len = isqrt(dx * dx + dy * dy);
        int h = day / 2, buoc = day / 4;
        if (buoc < 1) {
            buoc = 1;
        }
        int n = len / buoc;
        if (n < 1) {
            n = 1;
        }
        for (int i = 0; i <= n; i++) {
            g.fillArc(x1 + dx * i / n - h, y1 + dy * i / n - h, day, day, 0, 360);
        }
    }

    /** chu "TÀI" (loai 0) hoac "XỈU" (loai 1) ve bang net, cao h (khong tinh dau), can giua tai cx; y = dinh chu */
    static void chuLon(Graphics g, int loai, int cx, int y, int h) {
        int s = h / 5;
        if (s < 2) {
            s = 2;
        }
        int w = h * 62 / 100, wi = s, k = h * 22 / 100;
        int tongW = w + k + (loai == 0 ? w + k + wi : wi + k + w);
        int x = cx - tongW / 2;
        int b = y + h;
        if (loai == 0) {
            // T
            net(g, x, y, x + w, y, s);
            net(g, x + w / 2, y, x + w / 2, b, s);
            x += w + k;
            // A + dau huyen
            net(g, x, b, x + w / 2, y, s);
            net(g, x + w, b, x + w / 2, y, s);
            net(g, x + w * 24 / 100, y + h * 64 / 100, x + w * 76 / 100, y + h * 64 / 100, s * 3 / 4);
            net(g, x + w * 28 / 100, y - h * 34 / 100, x + w * 52 / 100, y - h * 14 / 100, s * 3 / 4);
            x += w + k;
            // I
            net(g, x + wi / 2, y, x + wi / 2, b, s);
        } else {
            // X
            net(g, x, y, x + w, b, s);
            net(g, x + w, y, x, b, s);
            x += w + k;
            // I + dau hoi
            int ix = x + wi / 2;
            net(g, ix, y, ix, b, s);
            int a = h * 11 / 100, hy = y - h * 20 / 100, t = s * 2 / 3;
            net(g, ix - a, hy - a, ix, hy - a * 2, t);
            net(g, ix, hy - a * 2, ix + a, hy - a, t);
            net(g, ix + a, hy - a, ix, hy + a / 2, t);
            x += wi + k;
            // U
            int r = w / 2;
            net(g, x, y, x, b - r, s);
            net(g, x + w, y, x + w, b - r, s);
            int px = x, py = b - r;
            for (int i = 1; i <= 6; i++) {
                // nua duong tron duoi: goc 180 -> 360 do, 6 doan
                int[] co = { -1000, -866, -500, 0, 500, 866, 1000 };
                int[] si = { 0, 500, 866, 1000, 866, 500, 0 };
                int nx = x + r + co[i] * r / 1000, ny = b - r + si[i] * r / 1000;
                net(g, px, py, nx, ny, s);
                px = nx;
                py = ny;
            }
        }
    }

    /** 1 chu so kieu 7 thanh trong o (x, y, w, h) */
    static void so7(Graphics g, int so, int x, int y, int w, int h) {
        int t = w / 5;
        if (t < 2) {
            t = 2;
        }
        int m = THANH[so], hh = (h - 3 * t) / 2, r = t;
        if ((m & 1) != 0) g.fillRoundRect(x + t, y, w - 2 * t, t, r, r);
        if ((m & 2) != 0) g.fillRoundRect(x + w - t, y + t, t, hh, r, r);
        if ((m & 4) != 0) g.fillRoundRect(x + w - t, y + 2 * t + hh, t, hh, r, r);
        if ((m & 8) != 0) g.fillRoundRect(x + t, y + h - t, w - 2 * t, t, r, r);
        if ((m & 16) != 0) g.fillRoundRect(x, y + 2 * t + hh, t, hh, r, r);
        if ((m & 32) != 0) g.fillRoundRect(x, y + t, t, hh, r, r);
        if ((m & 64) != 0) g.fillRoundRect(x + t, y + t + hh, w - 2 * t, t, r, r);
    }

    static void soLon(Graphics g, int v, int cx, int cy, int h) {
        String s = Integer.toString(v < 0 ? 0 : v);
        int w = h * 52 / 100, k = h * 16 / 100;
        int tongW = s.length() * w + (s.length() - 1) * k;
        int x = cx - tongW / 2;
        for (int i = 0; i < s.length(); i++) {
            so7(g, s.charAt(i) - '0', x, cy - h / 2, w, h);
            x += w + k;
        }
    }

    /** 1 vien xuc xac canh c, tam (cx, cy) */
    static void vien(Graphics g, int v, int cx, int cy, int c) {
        int x = cx - c / 2, y = cy - c / 2, bo = c / 3;
        g.setColor(0x7a6a50);
        g.fillRoundRect(x + c / 14, y + c / 10, c, c, bo, bo);
        g.setColor(0xffffff);
        g.fillRoundRect(x, y, c, c, bo, bo);
        g.setColor(0xd9d2c3);
        g.drawRoundRect(x, y, c - 1, c - 1, bo, bo);
        int r = c / 9;
        if (r < 1) {
            r = 1;
        }
        int q = c * 27 / 100;
        g.setColor(v == 1 || v == 4 ? 0xd3262b : 0x20242c);
        if (v == 1) {
            int r1 = c / 6;
            g.fillArc(cx - r1, cy - r1, r1 * 2, r1 * 2, 0, 360);
            return;
        }
        if (v % 2 == 1) {
            g.fillArc(cx - r, cy - r, r * 2, r * 2, 0, 360);
        }
        if (v >= 2) {
            g.fillArc(cx - q - r, cy - q - r, r * 2, r * 2, 0, 360);
            g.fillArc(cx + q - r, cy + q - r, r * 2, r * 2, 0, 360);
        }
        if (v >= 4) {
            g.fillArc(cx + q - r, cy - q - r, r * 2, r * 2, 0, 360);
            g.fillArc(cx - q - r, cy + q - r, r * 2, r * 2, 0, 360);
        }
        if (v == 6) {
            g.fillArc(cx - q - r, cy - r, r * 2, r * 2, 0, 360);
            g.fillArc(cx + q - r, cy - r, r * 2, r * 2, 0, 360);
        }
    }

    void tron(Graphics g, int cx, int cy, int r, int mau) {
        g.setColor(mau);
        g.fillArc(cx - r, cy - r, r * 2, r * 2, 0, 360);
    }

    void chu(Graphics g, Font f, String s, int x, int y, int mau, int neo) {
        g.setFont(f);
        g.setColor(0x08101c);
        g.drawString(s, x + 1, y + 1, neo);
        g.setColor(mau);
        g.drawString(s, x, y, neo);
    }

    void nut(Graphics g, int[] r, String s, int mau, int mauChu, boolean sang) {
        int bo = d(8);
        g.setColor(0x060a12);
        g.fillRoundRect(r[0], r[1] + d(2), r[2], r[3], bo, bo);
        g.setColor(mau);
        g.fillRoundRect(r[0], r[1], r[2], r[3], bo, bo);
        g.setColor(sang ? 0xffffff : 0x0c1524);
        g.drawRoundRect(r[0], r[1], r[2] - 1, r[3] - 1, bo, bo);
        Font f = vua(r[3] - d(6));
        while (f != fS && f.stringWidth(s) > r[2] - d(6)) {
            f = f == fL ? fM : fS;
        }
        chu(g, f, s, r[0] + r[2] / 2, r[1] + (r[3] - f.getHeight()) / 2, mauChu, Graphics.HCENTER | Graphics.TOP);
    }

    void veCua(Graphics g, int[] r, int loai) {
        boolean thang = giaiDoan == 1 && now - kqLuc >= LAC_MS && (xx[0] + xx[1] + xx[2] >= 11) == (loai == 0);
        boolean chon = cua == loai || cuaToi == loai;
        int bo = d(12);
        g.setColor(0x060a12);
        g.fillRoundRect(r[0], r[1] + d(3), r[2], r[3], bo, bo);
        g.setColor(loai == 0 ? DO : XANH);
        g.fillRoundRect(r[0], r[1], r[2], r[3], bo, bo);
        g.setColor(loai == 0 ? 0xc8343a : 0x2d6fd0);
        g.fillRoundRect(r[0] + d(3), r[1] + d(3), r[2] - d(6), r[3] * 46 / 100, bo, bo);
        boolean nhay = thang && ((now / 260) & 1) == 0;
        g.setColor(nhay ? 0xffffff : (chon || thang) ? VANG : (loai == 0 ? 0x6a1216 : 0x123466));
        for (int i = 0; i < (chon || thang ? d(3) : d(1)) + 1; i++) {
            g.drawRoundRect(r[0] + i, r[1] + i, r[2] - 1 - 2 * i, r[3] - 1 - 2 * i, bo, bo);
        }
        int cx = r[0] + r[2] / 2;
        int fh = fS.getHeight();
        boolean thap = cuaThap(r);
        int hc = caoChu(r);
        int chuB = thap ? fh + d(2) : fM.getHeight() + fh + d(3);
        int yc = r[1] + (r[3] - (hc * 150 / 100 + chuB)) / 2 + hc * 40 / 100;
        g.setColor(0x08101c);
        chuLon(g, loai, cx + d(1), yc + d(2), hc);
        g.setColor(loai == 0 ? VANG : 0xeaf4ff);
        chuLon(g, loai, cx, yc, hc);
        int y = yc + hc + hc / 10 + d(3);
        long tx = tong[loai], tl = tong[2 + loai];
        int soN = loai == 0 ? nTai : nXiu;
        String s = gon(tx) + " xu" + (tl > 0 ? " + " + gon(tl) + " L" : "");
        if (thap) {                     // 1 dong: tong tien + so nguoi (tien cua minh xem o nut Dat)
            String s1 = s + " \u00b7 " + soN + " ng\u01b0\u1eddi";
            chu(g, fS, fS.stringWidth(s1) <= r[2] - d(6) ? s1 : s, cx, y, 0xffffff, Graphics.HCENTER | Graphics.TOP);
            return;
        }
        Font f = fM.stringWidth(s) > r[2] - d(6) ? fS : fM;
        chu(g, f, s, cx, y, 0xffffff, Graphics.HCENTER | Graphics.TOP);
        y += f.getHeight() + d(1);
        int rongO = r[2] - d(8);
        if (cuaToi == loai && soToi > 0) {
            String m0 = "B\u1ea1n: " + gon(soToi) + (tienToi == 0 ? " xu" : " l\u01b0\u1ee3ng");
            String m = m0 + (soN > 1 ? " \u00b7 " + soN + " ng\u01b0\u1eddi" : "");
            if (fS.stringWidth(m) + d(10) > rongO) {
                m = fS.stringWidth(m0) + d(10) > rongO ? "B\u1ea1n " + gon(soToi) : m0;
            }
            int mw = fS.stringWidth(m) + d(10);
            g.setColor(0x0b1422);
            g.fillRoundRect(cx - mw / 2, y - d(1), mw, fh + d(2), d(8), d(8));
            chu(g, fS, m, cx, y, VANG, Graphics.HCENTER | Graphics.TOP);
        } else {
            // o hep (may nho): bo bot chu cho vua o
            String m = (loai == 0 ? "11 - 18" : "3 - 10") + " \u00b7 " + soN + " ng\u01b0\u1eddi \u0111\u1eb7t";
            if (fS.stringWidth(m) > rongO) {
                m = soN + " ng\u01b0\u1eddi \u0111\u1eb7t";
            }
            if (fS.stringWidth(m) > rongO) {
                m = soN + " ng\u01b0\u1eddi";
            }
            chu(g, fS, m, cx, y, 0xffe9b0, Graphics.HCENTER | Graphics.TOP);
        }
    }

    // ------------------------------------------------------------------ nguoi ngoi ban

    String catTen(String s, int w) {
        if (s == null) {
            return "";
        }
        if (fS.stringWidth(s) <= w) {
            return s;
        }
        while (s.length() > 1 && fS.stringWidth(s + "..") > w) {
            s = s.substring(0, s.length() - 1);
        }
        return s + "..";
    }

    void veMotNguoi(Graphics g, Object nv, String ten, boolean laToi, int x, int y, int huong, int rongTen, int dau) {
        boolean xong = false;
        try {
            if (nv != null) {
                hn a = (hn) nv;
                a.K = huong == 0 ? gx.J : gx.I;
                a.a(g, x, y, false);
                xong = true;
            }
        } catch (Throwable e) {
        }
        g.setClip(0, 0, W, H);
        if (!xong) {                    // chua tai duoc nhan vat: hinh nguoi don gian
            tron(g, x, y - AV_H + 12, 9, 0xf3d3ae);
            g.setColor(0x4a78c8);
            g.fillRoundRect(x - 8, y - AV_H + 22, 16, 20, 6, 6);
        }
        chu(g, fS, catTen(ten, rongTen), x, y + 1, laToi ? VANG : 0xffffff, Graphics.HCENTER | Graphics.TOP);
        if (dau >= 0) {                 // da dat cuoc: cham do = Tai, xanh = Xiu o canh dau
            int bx = x + (huong == 0 ? -13 : 13), by = y - AV_H + 6;
            tron(g, bx, by, 6, 0xffffff);
            tron(g, bx, by, 5, dau == 0 ? 0xd3262b : 0x2d6fd0);
        }
    }

    void veNguoi(Graphics g) {
        int[] id, cuaN;
        String[] ten;
        Object[] nv;
        int tong;
        synchronized (khoa) {
            id = ngId;
            cuaN = ngCua;
            ten = ngTen;
            nv = ngHn;
            tong = tongNguoi;
        }
        int n = id.length;
        if (viX.length != n) {
            viX = new int[n];
            viY = new int[n];
        }
        if (now - xepLuc > 1000) {      // do tai ve dan: xep lai lop do (quan - ao - toc - canh...) moi giay
            xepLuc = now;
            for (int i = 0; i < n; i++) {
                try {
                    if (nv[i] != null) {
                        ((hn) nv[i]).h();
                    }
                } catch (Throwable e) {
                }
            }
        }
        int toi = -1;
        try {
            toi = main.GameMidlet.i.w;
        } catch (Throwable e) {
        }
        // 1 hang, can giua: du cho thi dung thua (toi da AV_W + 40 / nguoi), dong thi dung sat; khong du thi o cuoi ghi "+N"
        int toiDa = rNguoi[2] / (AV_W + 2);
        int hien = n;
        if (hien > toiDa || tong > n) {
            if (hien > toiDa - 1) {
                hien = toiDa - 1;
            }
        }
        int du = tong - hien;
        int soO = hien + (du > 0 ? 1 : 0);
        int buoc = soO > 0 ? rNguoi[2] / soO : 0;
        if (buoc > AV_W + 40) {
            buoc = AV_W + 40;
        }
        int giua = rNguoi[0] + rNguoi[2] / 2, chan = rNguoi[1] + d(2) + AV_H;
        for (int i = 0; i < n; i++) {
            viX[i] = -1;
            if (i >= hien) {
                continue;
            }
            int x = giua + (2 * i - (soO - 1)) * buoc / 2;
            viX[i] = x;
            viY[i] = chan;
            veMotNguoi(g, nv[i], ten[i], id[i] == toi, x, chan, x <= giua ? 0 : 1, buoc - 2, cuaN[i]);
        }
        if (du > 0) {
            String s = "+" + du;
            int x = giua + (2 * hien - (soO - 1)) * buoc / 2, sw = fS.stringWidth(s) + d(8);
            g.setColor(0x0b1422);
            g.fillRoundRect(x - sw / 2, chan - AV_H / 2 - fS.getHeight() / 2 - d(1), sw, fS.getHeight() + d(2), d(8), d(8));
            chu(g, fS, s, x, chan - AV_H / 2 - fS.getHeight() / 2, 0xffffff, Graphics.HCENTER | Graphics.TOP);
        }
        // bong chat (ve sau cung de nam tren moi thu)
        soBong = 0;
        for (int b = 0; b < bbId.length; b++) {
            String c = bbChu[b];
            if (c == null) {
                continue;
            }
            if (now > bbDen[b]) {
                bbChu[b] = null;
                continue;
            }
            int o = -1;
            for (int i = 0; i < n; i++) {
                if (id[i] == bbId[b] && viX[i] >= 0) {
                    o = i;
                    break;
                }
            }
            if (o < 0) {                // nguoi nay khong co hinh tren ban: hien thanh dong bao
                bbChu[b] = null;
                bao(bbTen[b] + ": " + c);
                continue;
            }
            String[] dg = haiDong(fS, c, d(104));
            int fh = fS.getHeight(), bw = 0;
            for (int i = 0; i < dg.length; i++) {
                int wi = fS.stringWidth(dg[i]);
                if (wi > bw) {
                    bw = wi;
                }
            }
            bw += d(10);
            int bh = dg.length * fh + d(4);
            // bong nam sat dinh dau (khong che so dem giua dia); 2 bong de len nhau thi bong sau day len tren
            int bx = viX[o] - bw / 2, by = viY[o] - AV_H + d(4) - bh;
            if (bx < X0 + 2) {
                bx = X0 + 2;
            }
            if (bx + bw > X1 - 2) {
                bx = X1 - 2 - bw;
            }
            for (int k = 0; k < soBong; k++) {
                if (bx < bongX[k] + bongW[k] + 2 && bongX[k] < bx + bw + 2 && by < bongY[k] + bongH[k] && bongY[k] < by + bh) {
                    by = bongY[k] - bh - d(3);
                }
            }
            if (by < topH + 2) {
                by = topH + 2;
            }
            if (soBong < bongX.length) {
                bongX[soBong] = bx;
                bongY[soBong] = by;
                bongW[soBong] = bw;
                bongH[soBong] = bh;
                soBong++;
            }
            int duoi = viY[o] - AV_H + d(4);
            g.setColor(0x10203a);
            g.fillRoundRect(bx - 1, by - 1, bw + 2, bh + 2, d(8), d(8));
            if (by + bh >= duoi) g.fillTriangle(viX[o] - d(4) - 1, by + bh, viX[o] + d(4) + 1, by + bh, viX[o], by + bh + d(5) + 1);
            g.setColor(0xffffff);
            g.fillRoundRect(bx, by, bw, bh, d(8), d(8));
            if (by + bh >= duoi) g.fillTriangle(viX[o] - d(4), by + bh - 1, viX[o] + d(4), by + bh - 1, viX[o], by + bh + d(4));
            g.setFont(fS);
            g.setColor(0x10203a);
            for (int i = 0; i < dg.length; i++) {
                g.drawString(dg[i], bx + bw / 2, by + d(2) + i * fh, Graphics.HCENTER | Graphics.TOP);
            }
        }
    }

    void veDia(Graphics g) {
        int r = dR;
        tron(g, dX, dY + d(4), r, 0x060a12);
        tron(g, dX, dY, r, 0x8a5a14);
        tron(g, dX, dY, r - d(2), VANG);
        tron(g, dX, dY, r - d(6), 0x5b3a0c);
        tron(g, dX, dY, r - d(8), KEM);
        tron(g, dX, dY, r * 62 / 100, 0xf3e3b8);
        if (!coTin) {
            chu(g, fS, "Đang vào bàn...", dX, dY - fS.getHeight() / 2, 0x5b3a0c, Graphics.HCENTER | Graphics.TOP);
            return;
        }
        if (giaiDoan == 0) {
            boolean gap = conLai <= 5;
            boolean coNhan = r >= d(44);            // dia nho: bo dong chu duoi so dem, de so to het co
            int h = coNhan ? r * 62 / 100 : r * 80 / 100;
            if (!gap || ((now / 300) & 1) == 0) {
                g.setColor(gap ? 0xd3262b : 0x2a2018);
                soLon(g, conLai, dX, coNhan ? dY - d(3) : dY, h);
            }
            if (coNhan) {
                chu(g, fS, gap ? "Sắp khóa cược" : "Đặt cược", dX, dY + h / 2 + d(1), 0x7a5a20,
                        Graphics.HCENTER | Graphics.TOP);
            }
            return;
        }
        long qua = now - kqLuc;
        int c = r * 40 / 100;
        if (qua < LAC_MS) {
            // dang lac: bat up, rung
            int rung = d(3);
            int jx = (int) ((now / 37) % 5) - 2, jy = (int) ((now / 53) % 5) - 2;
            int bx = dX + jx * rung / 2, by = dY + jy * rung / 2, br = r * 78 / 100;
            tron(g, bx, by + d(3), br, 0x3a2408);
            tron(g, bx, by, br, 0x8e1b1f);
            tron(g, bx, by, br - d(3), 0xc02a30);
            tron(g, bx - br / 4, by - br / 4, br * 45 / 100, 0xd8474c);
            tron(g, bx, by, br * 22 / 100, 0x8a5a14);
            tron(g, bx, by, br * 16 / 100, VANG);
            return;
        }
        int tongDiem = xx[0] + xx[1] + xx[2];
        vien(g, xx[0], dX, dY - c * 62 / 100, c);
        vien(g, xx[1], dX - c * 62 / 100, dY + c * 46 / 100, c);
        vien(g, xx[2], dX + c * 62 / 100, dY + c * 46 / 100, c);
        // nhan ket qua
        String kq = tongDiem + (tongDiem >= 11 ? " - TÀI" : " - XỈU");
        Font f = vua(r * 30 / 100);
        int w = f.stringWidth(kq) + d(12), hh = f.getHeight() + d(2);
        int ly = dY + r - hh - d(1);
        g.setColor(tongDiem >= 11 ? DO : XANH);
        g.fillRoundRect(dX - w / 2, ly, w, hh, d(8), d(8));
        g.setColor(VANG);
        g.drawRoundRect(dX - w / 2, ly, w - 1, hh - 1, d(8), d(8));
        chu(g, f, kq, dX, ly + d(1), 0xffffff, Graphics.HCENTER | Graphics.TOP);
    }

    void veCau(Graphics g) {
        int n = cau.length;
        if (n > 0 && giaiDoan == 1 && now - kqLuc < LAC_MS) {
            n--;                                // dang lac bat: chua hien cau cua phien nay
        }
        boolean mot = ngang || manNho;
        int hang = mot ? 1 : 2, moiHang = mot ? 20 : 10;
        int nhanW = 0;
        if (ngang) {
            String nh = "20 cầu gần nhất";
            nhanW = fS.stringWidth(nh) + d(8);
            chu(g, fS, nh, rCau[0] + d(2), rCau[1] + (rCau[3] - fS.getHeight()) / 2, 0xb9c8e0, Graphics.LEFT | Graphics.TOP);
        }
        int rong = rCau[2] - nhanW, o = rong / moiHang;
        int oh = rCau[3] / hang;
        if (o > oh) {
            o = oh;
        }
        int rr = o * 42 / 100;
        if (rr < 2) {
            rr = 2;
        }
        int x0 = rCau[0] + nhanW + (rong - o * moiHang) / 2;
        for (int i = 0; i < 20; i++) {
            int k = i - (20 - n);            // cau moi nhat nam cuoi cung (ben phai / hang duoi)
            int cx = x0 + (i % moiHang) * o + o / 2, cy = rCau[1] + (i / moiHang) * oh + oh / 2;
            if (k < 0) {
                tron(g, cx, cy, rr, 0x1b2a44);
                continue;
            }
            boolean tai = cau[k] >= 11;
            if (k == n - 1) {
                tron(g, cx, cy, rr + d(2), 0xffffff);
            }
            tron(g, cx, cy, rr, 0x08101c);
            tron(g, cx, cy, rr - 1, tai ? 0xd3262b : 0x2d6fd0);
            if (o >= fS.getHeight() + 2) {
                chu(g, fS, tai ? "T" : "X", cx, cy - fS.getHeight() / 2, 0xffffff, Graphics.HCENTER | Graphics.TOP);
            }
        }
    }

    void veChip(Graphics g, int i) {
        int[] r = rChip[i];
        int rr = (r[2] < r[3] ? r[2] : r[3]) / 2 - d(1);
        int cx = r[0] + r[2] / 2, cy = r[1] + r[3] / 2;
        boolean chon = chip == i;
        tron(g, cx, cy + d(2), rr, 0x060a12);
        tron(g, cx, cy, rr, chon ? 0xffffff : 0xe8e0cc);
        tron(g, cx, cy, rr - d(2), MAU_CHIP[i]);
        g.setColor(0xffffff);
        for (int k = 0; k < 8; k++) {
            g.fillArc(cx - rr + d(2), cy - rr + d(2), (rr - d(2)) * 2, (rr - d(2)) * 2, k * 45 + 8, 14);
        }
        tron(g, cx, cy, rr * 76 / 100, 0xffffff);
        tron(g, cx, cy, rr * 76 / 100 - 1, MAU_CHIP[i]);
        String s = tien == 0 ? TEN_XU[i] : TEN_LUONG[i];
        Font f = vua(rr);
        if (f.stringWidth(s) > rr * 145 / 100) {
            f = fS;
        }
        chu(g, f, s, cx, cy - f.getHeight() / 2, 0xffffff, Graphics.HCENTER | Graphics.TOP);
        if (chon) {
            g.setColor(VANG);
            g.drawArc(cx - rr - 1, cy - rr - 1, rr * 2 + 2, rr * 2 + 2, 0, 360);
            g.drawArc(cx - rr - 2, cy - rr - 2, rr * 2 + 4, rr * 2 + 4, 0, 360);
        }
    }

    protected void paint(Graphics g) {
        try {
            now = System.currentTimeMillis();
            boCuc();
            boolean dangLac = giaiDoan == 1 && now - kqLuc < LAC_MS;
            if (!dangLac) {                     // dang lac bat: chua doi so du, chua bao thang thua
                xuHien = xu;
                luongHien = luong;
            }
            if (baoCho != null && (giaiDoan == 1 ? !dangLac : now - baoChoLuc > 5000)) {
                bao(baoCho);
                baoCho = null;
            }
            // nen: xanh dem + mat ban
            g.setColor(0x0b1424);
            g.fillRect(0, 0, W, H);
            g.setColor(0x10203a);
            g.fillRect(0, 0, W, topH);
            int mx = X0 + d(2), my = topH, mw = X1 - X0 - d(4), mh = rNguoi[1] - topH - d(1);
            g.setColor(0x0e5a3c);
            g.fillRoundRect(mx, my, mw, mh, d(16), d(16));
            g.setColor(0x127048);
            g.fillRoundRect(mx + d(3), my + d(3), mw - d(6), mh - d(6), d(14), d(14));
            g.setColor(0x0a4a30);
            g.drawRoundRect(mx + d(3), my + d(3), mw - d(6) - 1, mh - d(6) - 1, d(14), d(14));
            // san go cho nguoi dung (ngay duoi ban) + nen day cau
            int sx = rNguoi[0], sy = rNguoi[1] + d(1), sw = rNguoi[2], sh = rNguoi[3] - d(2);
            g.setColor(0x4a321f);
            g.fillRoundRect(sx, sy, sw, sh, d(10), d(10));
            g.setColor(0x6b4a2e);
            g.fillRoundRect(sx + d(2), sy + d(2), sw - d(4), sh - d(4), d(8), d(8));
            g.setColor(0x5a3d26);
            for (int vx = sx + d(26); vx < sx + sw - d(6); vx += d(26)) {
                g.fillRect(vx, sy + d(3), 1, sh - d(6));
            }
            g.setColor(0x7d5937);
            g.fillRect(sx + d(8), sy + d(3), sw - d(16), 1);
            g.setColor(0x10203a);
            g.fillRoundRect(rCau[0], rCau[1] + 1, rCau[2], rCau[3] - 1, d(10), d(10));
            // thanh tren
            Font ft = vua(topH - d(6));
            int ty = (topH - ft.getHeight()) / 2;
            // thanh tren: ten ban (+ so phien neu du cho) ben trai, so du ben phai; chat thi rut gon so du, roi bo so phien
            String td = "TÀI XỈU" + (coTin ? "  #" + phien : "");
            String sd = cham(xuHien) + " xu  |  " + cham(luongHien) + " L";
            Font fs2 = ft;
            int rong = rChat[0] - d(16) - X0 - d(6);
            if (ft.stringWidth(td) + fs2.stringWidth(sd) > rong) {
                fs2 = fS;
            }
            if (ft.stringWidth(td) + fs2.stringWidth(sd) > rong) {
                sd = gon(xuHien) + " xu | " + gon(luongHien) + " L";
            }
            if (ft.stringWidth(td) + fs2.stringWidth(sd) > rong) {
                td = "TÀI XỈU";
            }
            if (ft.stringWidth(td) + fs2.stringWidth(sd) > rong) {
                td = "";
            }
            chu(g, ft, td, X0 + d(6), ty, VANG, Graphics.LEFT | Graphics.TOP);
            if (coTin) {
                chu(g, fs2, sd, rChat[0] - d(6), (topH - fs2.getHeight()) / 2, 0xffffff, Graphics.RIGHT | Graphics.TOP);
            }
            nut(g, rThoat, "X", 0xb5262c, 0xffffff, false);
            // nut chat: bong chat trang co 3 cham
            nut(g, rChat, "", 0x2d6fd0, 0xffffff, go.mo);
            int kx = rChat[0] + rChat[2] / 2, ky = rChat[1] + rChat[3] / 2 - d(1), kw = d(16), kh = d(11);
            g.setColor(0xffffff);
            g.fillRoundRect(kx - kw / 2, ky - kh / 2, kw, kh, d(6), d(6));
            g.fillTriangle(kx - d(4), ky + kh / 2 - 1, kx, ky + kh / 2 - 1, kx - d(5), ky + kh / 2 + d(3));
            for (int i = -1; i <= 1; i++) {
                tron(g, kx + i * d(4), ky, d(1) > 0 ? d(1) : 1, 0x2d6fd0);
            }
            veCua(g, rTai, 0);
            veCua(g, rXiu, 1);
            veDia(g);
            veCau(g);
            for (int i = 0; i < 5; i++) {
                veChip(g, i);
            }
            nut(g, rTien, tien == 0 ? "Xu" : "Lượng", tien == 0 ? 0xb9861a : 0x7a4fc0, 0xffffff, false);
            nut(g, rXoa, "Xóa", 0x3a4a66, 0xffffff, false);
            boolean duoc = giaiDoan == 0 && cuaToi < 0 && cua >= 0 && cho > 0;
            String dc;
            if (cuaToi >= 0) {
                dc = "Đã đặt " + gon(soToi) + (tienToi == 0 ? " xu " : " L ") + (cuaToi == 0 ? "Tài" : "Xỉu");
            } else if (cho > 0) {
                dc = "Đặt " + gon(cho) + (cua == 0 ? " Tài" : cua == 1 ? " Xỉu" : "");
            } else {
                dc = "Đặt cược";
            }
            nut(g, rDat, dc, duoc ? 0x1f9d55 : 0x2c5a44, duoc ? 0xffffff : 0xa9c4b6, duoc);
            veBao(g);
            veNguoi(g);
            if (go.mo) {                // thanh go chat: ngay duoi thanh tren (ban phim dien thoai che phan duoi man hinh)
                int gh = fS.getHeight() + d(8);
                go.ve(g, fS, X0 + d(4), topH + d(1), X1 - X0 - d(8), gh, now, 1);
            }
        } catch (Throwable t) {
        }
    }

    String goiY() {
        return hasPointerEvents() ? "Ch\u1ea1m c\u1eeda T\u00c0I ho\u1eb7c X\u1ec8U, ch\u1ea1m ph\u1ec9nh \u0111\u1ec3 c\u1ed9ng ti\u1ec1n r\u1ed3i b\u1ea5m \u0110\u1eb7t"
                : "Tr\u00e1i/ph\u1ea3i: c\u1eeda. L\u00ean: c\u1ed9ng ti\u1ec1n. Xu\u1ed1ng: \u0111\u1ed5i ph\u1ec9nh. 5: \u0111\u1eb7t";
    }

    /** dong trang thai cua dai thong bao (man doc) khi khong co bao moi */
    String trangThai() {
        if (!coTin) {
            return "";
        }
        if (giaiDoan == 1) {
            int t = xx[0] + xx[1] + xx[2];
            return now - kqLuc < LAC_MS ? "\u0110ang l\u1eafc..." : "K\u1ebft qu\u1ea3 phi\u00ean #" + phien + ": " + t + (t >= 11 ? " - T\u00e0i" : " - X\u1ec9u");
        }
        if (cuaToi >= 0) {
            return "B\u1ea1n \u0111\u00e3 \u0111\u1eb7t " + gon(soToi) + (tienToi == 0 ? " xu" : " l\u01b0\u1ee3ng") + " v\u00e0o " + (cuaToi == 0 ? "T\u00e0i" : "X\u1ec9u")
                    + ", ch\u1edd m\u1edf b\u00e1t";
        }
        return goiY();
    }

    /** cat 1 dong thanh toi da 2 dong vua be rong w (cat theo dau cach) */
    static String[] haiDong(Font f, String s, int w) {
        if (f.stringWidth(s) <= w) {
            return new String[] { s };
        }
        int cat = -1;
        for (int i = 0; i < s.length(); i++) {
            if (s.charAt(i) == ' ') {
                if (f.stringWidth(s.substring(0, i)) > w) {
                    break;
                }
                cat = i;
            }
        }
        if (cat <= 0) {
            return new String[] { s };
        }
        String b = s.substring(cat + 1);
        while (b.length() > 4 && f.stringWidth(b) > w) {
            b = b.substring(0, b.length() - 4) + "...";
        }
        return new String[] { s.substring(0, cat), b };
    }

    void veBao(Graphics g) {
        boolean moi = now < toastDen && toast.length() > 0;
        if (bangH > 0) {
            // man doc: dai co dinh; co bao moi thi vien vang + chu trang, khong thi chu nhat (trang thai / goi y)
            int x = X0 + d(4), y = topH + d(2), w = X1 - X0 - d(8), h = bangH - d(2);
            g.setColor(moi ? 0x16263f : 0x0d1a2e);
            g.fillRoundRect(x, y, w, h, d(8), d(8));
            g.setColor(moi ? VANG : 0x22385c);
            g.drawRoundRect(x, y, w - 1, h - 1, d(8), d(8));
            String[] dg = haiDong(fS, moi ? toast : trangThai(), w - d(10));
            int fh = fS.getHeight(), ty = y + (h - dg.length * fh) / 2;
            for (int i = 0; i < dg.length; i++) {
                chu(g, fS, dg[i], (X0 + X1) / 2, ty + i * fh, moi ? 0xffffff : 0xb9c8e0, Graphics.HCENTER | Graphics.TOP);
            }
            return;
        }
        if (!moi) {
            return;
        }
        // man ngang: bang bao treo ngay duoi thanh tren (khong che so dem, xuc xac, day cau)
        String[] dg = haiDong(fS, toast, X1 - X0 - d(28));
        int fh = fS.getHeight(), w = 0;
        for (int i = 0; i < dg.length; i++) {
            int wi = fS.stringWidth(dg[i]);
            if (wi > w) {
                w = wi;
            }
        }
        w += d(18);
        int h = dg.length * fh + d(8), x = (X0 + X1 - w) / 2, y = topH + d(1);
        g.setColor(0x060a12);
        g.fillRoundRect(x, y + d(2), w, h, d(10), d(10));
        g.setColor(0x16263f);
        g.fillRoundRect(x, y, w, h, d(10), d(10));
        g.setColor(VANG);
        g.drawRoundRect(x, y, w - 1, h - 1, d(10), d(10));
        for (int i = 0; i < dg.length; i++) {
            chu(g, fS, dg[i], (X0 + X1) / 2, y + d(4) + i * fh, 0xffffff, Graphics.HCENTER | Graphics.TOP);
        }
    }

    // ------------------------------------------------------------------ thao tac

    long toiDa() {
        long so = tien == 0 ? xu : luong, tran = tien == 0 ? maxXu : maxLuong;
        return so < tran ? so : tran;
    }

    void congChip(int i) {
        chip = i;
        if (giaiDoan != 0 || cuaToi >= 0) {
            bao(cuaToi >= 0 ? "Bạn đã đặt phiên này rồi" : "Đang mở kết quả, chờ phiên mới");
            return;
        }
        long them = tien == 0 ? CHIP_XU[i] : CHIP_LUONG[i];
        long tran = toiDa();
        if (cho + them > tran) {
            if (cho >= tran) {
                bao(tran <= 0 ? "Bạn không đủ " + (tien == 0 ? "xu" : "lượng") : "Đã tới mức tối đa " + gon(tran));
                return;
            }
            cho = tran;
        } else {
            cho += them;
        }
    }

    void doiTien() {
        tien = 1 - tien;
        cho = 0;
    }

    void datCuoc() {
        if (cuaToi >= 0) {
            bao("Bạn đã đặt phiên này rồi");
            return;
        }
        if (giaiDoan != 0) {
            bao("Đang mở kết quả, chờ phiên mới");
            return;
        }
        if (cua < 0) {
            bao("Chọn cửa TÀI hoặc XỈU trước");
            return;
        }
        if (cho <= 0) {
            bao("Chạm phỉnh để chọn số tiền");
            return;
        }
        try {
            ByteArrayOutputStream bo = new ByteArrayOutputStream();
            DataOutputStream d = new DataOutputStream(bo);
            d.writeByte(cua);
            d.writeByte(tien);
            d.writeInt((int) cho);
            gui(C_CUOC, bo.toByteArray());
            cho = 0;
        } catch (Throwable t) {
        }
    }

    void moChat() {
        go.bat(this, topH + d(1) + fS.getHeight() + d(12));
    }

    protected void pointerPressed(int x, int y) {
        try {
            if (go.cham(x, y)) {            // dang go chat: cham nut Gui = gui, cham ra ngoai thanh go = dong ban phim
                return;
            }
            if (trong(rChat, x, y)) {
                moChat();
                return;
            }
            if (trong(rThoat, x, y) || (x >= rThoat[0] - d(2) && y <= topH + d(4))) {
                dong();
                return;
            }
            if (trong(rTai, x, y)) {
                cua = 0;
                return;
            }
            if (trong(rXiu, x, y)) {
                cua = 1;
                return;
            }
            for (int i = 0; i < 5; i++) {
                if (trong(rChip[i], x, y)) {
                    congChip(i);
                    return;
                }
            }
            if (trong(rTien, x, y)) {
                doiTien();
            } else if (trong(rXoa, x, y)) {
                cho = 0;
            } else if (trong(rDat, x, y)) {
                datCuoc();
            }
        } catch (Throwable t) {
        }
    }

    protected void keyPressed(int k) {
        try {
            if (go.phim(k)) {
                return;
            }
            if (k == KEY_NUM1 || k == KEY_NUM7) {       // may ban phim: 1 / 7 = mo chat
                moChat();
                return;
            }
            int ga = 0;
            try {
                ga = getGameAction(k);
            } catch (Throwable e) {
            }
            if (k == -7 || k == -22 || k == KEY_POUND) {
                dong();
            } else if (k == -6 || k == -21 || k == KEY_STAR) {
                doiTien();
            } else if (k == KEY_NUM0) {
                cho = 0;
            } else if (ga == LEFT || k == KEY_NUM4) {
                cua = 0;
            } else if (ga == RIGHT || k == KEY_NUM6) {
                cua = 1;
            } else if (ga == UP || k == KEY_NUM2) {
                congChip(chip);
            } else if (ga == DOWN || k == KEY_NUM8) {
                chip = (chip + 1) % 5;
            } else if (ga == FIRE || k == KEY_NUM5 || k == -5) {
                datCuoc();
            }
        } catch (Throwable t) {
        }
    }
}
