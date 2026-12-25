import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.InputStream;
import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Display;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.Graphics;

/**
 * Ban 72 - DAO SAN BOSS (quan tri 25/12: chien truong boss map rong, boss phai di san, tim tran ~10 nguoi, bo thu, ~10 phut, Top 1 vao bang xep hang).
 * Man rieng (Canvas rieng nhu ban Tai xiu). Vao ban do 28 thi hoi may chu (lenh 100) ; may chu dang mo che do nay thi hien sanh cho. Kenh 119, lenh con
 * 100..106 (may chu: avatar.fashion.DaoBoss). App: canh 3D (CtVe3) ; jar may Java: nhin tu tren xuong (CtVe2). Luong ve lam het viec cua 1 khung.
 */
public final class CtGame extends Canvas implements Runnable {
    static final int C_VAO = 100, C_TIM = 101, C_DI = 102, C_BAN = 103, C_CHIEU = 104, C_THOAT = 105, C_HANG = 106;
    /** goi may chu bao app mo che do nay */
    static final int S_MO = 107;
    /** vai cua ngon tay */
    private static final int V_KHONG = 0, V_CAN = 1, V_NHIN = 2, V_BAN = 3, V_PHIM = 4, V_NUT = 5, V_CUON = 6;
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
    private boolean nap, loiNap, daVeTai, dongRoi;
    private long khungT, taiT, hienT;
    // ---- sanh
    int bat = 1, can = 10, dang, conGiay, choi;
    boolean toiTim;
    int[] tk = new int[5];
    long sanhT, baoT = -99999, xinSanhT;
    String bao;
    private CtNv toiNv;
    // ---- bang xep hang
    boolean hangMo, hangCo;
    int hangKieu, hangCuon, hangMax, hX, hY;
    int[] hangId = new int[0], hangA = new int[0], hangB = new int[0];
    String[] hangTen = new String[0];
    // ---- nut chu (x y w h), ngon tay
    final int[] r1 = new int[4], r2 = new int[4], r3 = new int[4];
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
            try {
                String le = System.getProperty("j2n.le");
                if (le != null && le.length() > 0) {
                    int[] v = new int[5];
                    int p = 0;
                    for (int i = 0; i < 5; i++) {
                        int c = le.indexOf(',', p);
                        v[i] = Integer.parseInt(c < 0 ? le.substring(p) : le.substring(p, c));
                        if (c < 0) {
                            break;
                        }
                        p = c + 1;
                    }
                    o.leT = v[0];
                    o.leP = v[1];
                    o.leD = v[2];
                }
            } catch (Throwable e) {
            }
            inst = o;
            o.chay = true;
            o.taiT = System.currentTimeMillis();
            disp.setCurrent(o);
            new Thread(o).start();
        } catch (Throwable t) {
            inst = null;
        }
    }

    /** TuDong.tin: lenh 100..106 tu may chu (luong mang) */
    static void tin(int sub, DataInputStream d) throws java.io.IOException {
        CtGame o = inst;
        if (sub == S_MO) {
            xin();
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
                gui(C_THOAT, null);                                 // vua bam X, tran mo tre: bo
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
            case 100:
                o.bat = d.readByte();
                o.can = d.readByte();
                o.dang = d.readByte();
                o.toiTim = d.readByte() != 0;
                o.conGiay = d.readShort();
                o.choi = d.readShort();
                int[] k = new int[5];
                for (int i = 0; i < 5; i++) {
                    k[i] = d.readInt();
                }
                o.tk = k;
                o.sanhT = System.currentTimeMillis();
                CtTran t0 = o.tran;
                if (t0 != null && t0.kq == null && o.sanhT - t0.nhanLuc > 3000) {      // may chu khong con giu minh trong tran nay
                    o.tran = null;
                    o.nhaHet();
                    o.toiNv = null;
                    o.bao = "Mất mạng quá lâu nên đã rời trận";
                    o.baoT = o.sanhT;
                }
                break;
            case 101: {
                BanDo3D m = o.banDo();
                CtTran t = new CtTran(d, m);
                t.phang = !CtVe3.co();
                o.hangMo = o.banDoTo = o.hoiThoat = o.xemTiep = o.toiTim = false;
                o.nhaHet();
                o.tran = t;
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
                if (kieu == o.hangKieu) {
                    o.hangId = new int[0];
                    o.hangTen = ten;
                    o.hangA = a;
                    o.hangB = c;
                    o.hangId = id;
                    o.hangCo = true;
                    o.tk = k2;
                }
                break;
            }
            case 106:
                o.bao = d.readUTF();
                o.baoT = System.currentTimeMillis();
                break;
            default:
                break;
        }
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
        gui(C_THOAT, null);
        inst = null;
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
            try {
                Thread.sleep(d < 14 ? 16 - d : 2);
            } catch (InterruptedException e) {
            }
        }
        CtAm.dong();
        // tra bo nho cua may 3D o luong ve
        try {
            Display.getDisplay(main.GameMidlet.h).callSerially(new CtDon(ve3));
        } catch (Throwable e) {
        }
    }

    // ------------------------------------------------------------------ ve

    protected void paint(Graphics g) {
        int w = getWidth(), h = getHeight();
        long nay = System.currentTimeMillis();
        g.setClip(0, 0, w, h);
        boolean cham = hasPointerEvents();
        if (b == null || !b.la(w, h, cham)) {
            b = new CtBo(w, h, leT, leP, leD, cham);
            nhaHet();
        }
        if (!chay) {
            g.setColor(0);
            g.fillRect(0, 0, w, h);
            return;
        }
        try {
            if (!nap) {
                tai(g, w, h, nay);
                return;
            }
            float dt = (nay - khungT) * .001f;
            khungT = nay;
            dt = dt < .001f ? .001f : dt > .1f ? .1f : dt;
            CtTran t = tran;
            if (t == null) {
                sanh(g, nay, dt);
                return;
            }
            t.doc_ = b.doc;
            phim(t, nay, dt);
            t.buoc(nay, dt);
            CtAm.nhip(t, nay);
            if (ve3 != null) {
                ve3.lamHinh(g, t.ng, nay);
                ve3.ve(g, t, b.vx, b.vy, b.vw, b.vh, nay, dt);
            } else {
                ve2.ve(g, t, b.vx, b.vy, b.vw, b.vh, nay, dt);
            }
            if (xemTiep && t.het && nay - t.tinT > 3500) {          // dang xem ma tran xong: ve bang ket qua
                xemTiep = false;
            }
            CtHud.ve(g, this, t, b, nay);
        } catch (Throwable e) {
            if (nay - loiT > 3000) {
                loiT = nay;
                System.out.println("[Ct] ve: " + e);
                e.printStackTrace();
            }
        }
    }

    private long loiT;

    private void tai(Graphics g, int w, int h, long nay) {
        g.setColor(0x101820);
        g.fillRect(0, 0, w, h);
        CtSanh.tieuDe(g, w < 264, w / 2, h / 2 - 92);
        CtHinh.chu(g, loiNap ? "Không tải được bản đồ" : "Đang vào chiến trường...", w / 2, h / 2 + 18, 2, 0);
        CtHinh.giua(g, "nho", 0, 28, b.xX, b.xY);
        if (!daVeTai) {
            daVeTai = true;                                         // khung dau: chi hien chu, khung sau moi nap
            return;
        }
        if (loiNap || map == null && nay - taiT < 6000) {
            return;
        }
        if (map == null || !map.ok) {
            loiNap = true;
            return;
        }
        if (CtVe3.co()) {
            ve3 = new CtVe3();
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

    private void sanh(Graphics g, long nay, float dt) {
        if (toiNv == null) {
            toiNv = new CtNv(0, 100);
        }
        if ((toiNv.mac == null || macThieu && Math.abs(nay - macT) > 600) && main.GameMidlet.i != null) {      // vua dang nhap: app chua biet het mon dang mac -> tinh lai
            macT = nay;
            toiNv.mac = CtGame.doMac();
            toiNv.hinhLan = 0;
        }
        if (ve3 != null) {
            CtNv[] m = {toiNv};
            if (toiNv.mac != null) {
                ve3.lamHinh(g, m, nay);
            }
            ve3.sanh(g, toiNv, map, 0, 0, b.w, b.h, nay, dt, b.doc);
        } else {
            ve2.sanh(g, toiNv, b, nay);
        }
        CtSanh.ve(g, this, b, nay);
    }

    private static boolean macThieu;
    private long macT;

    /** do minh dang mac (hx) + do mac dinh cho lop con thieu */
    private static java.util.Vector doMac() {
        java.util.Vector v = DxNguoi.chep(main.GameMidlet.i);
        macThieu = false;
        int[][] md = {{10, 89}, {20, 88}, {30, 0}, {40, 4}, {50, 14}};
        for (int i = 0; i < md.length; i++) {
            boolean co = false;
            for (int k = 0; k < v.size(); k++) {
                ld p = fx.a(((hx) v.elementAt(k)).a);
                macThieu |= p == null;
                co |= p == null || p.j == md[i][0];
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
            if (vai[k] == V_NUT && VeBan.trong(nx[k], ny[k], r[0], r[1], r[2], r[3]) && VeBan.trong(dx0[k], dy0[k], r[0], r[1], r[2], r[3])) {
                return true;
            }
        }
        return false;
    }

    private void nhaHet() {
        vai[0] = vai[1] = V_KHONG;
        kLen = kXuong = kTrai = kPhai = kBan = kXoayT = kXoayP = false;
        giu = 0;
        CtTran t = tran;
        if (t != null) {
            t.canX = t.canY = 0;
            t.ban = false;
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
        if (c == null || !nap || t == null) {
            if (c != null && nap && hangMo && !CtBo.trong(x, y, hX, hY, 20) && !VeBan.trong(x, y, r1[0], r1[1], r1[2], r1[3]) && !VeBan.trong(x, y, r2[0], r2[1], r2[2], r2[3])) {
                vai[k] = V_CUON;
            }
            return;
        }
        if (hoiThoat || t.kq != null || banDoTo || CtBo.trong(x, y, c.xX, c.xY, 16) || !t.phang && (CtBo.trong(x, y, c.aX, c.aY, 15) || CtBo.trong(x, y, c.tX, c.tY, 15)) || VeBan.trong(x, y, c.dX, c.dY, c.dC, c.dC)) {
            return;
        }
        if (!t.conSong()) {
            return;
        }
        for (int i = 0; i < 4; i++) {
            if (VeBan.trong(x, y, c.gX + i * (c.gW + c.gC), c.gY - 3, c.gW + c.gC, c.gH + 7)) {
                if (t.sung != i) {
                    t.sung = i;
                    CtAm.keu(CtAm.NUT, 50);
                }
                return;
            }
        }
        boolean du = t.t.tt == CtTran.T_DU;
        if (!du) {
            if (CtBo.trong(x, y, c.sX, c.sY, 29 * c.co / 100)) {
                chieuBam = nay;
                t.chieu(nay);
                return;
            }
            if (CtBo.trong(x, y, c.lX, c.lY, 25 * c.co / 100)) {
                t.lan(nay);
                return;
            }
            if (!t.phang && CtBo.trong(x, y, c.nX, c.nY, 25 * c.co / 100)) {
                t.ngam = !t.ngam;
                return;
            }
            if (CtBo.trong(x, y, c.bX, c.bY, 45 * c.co / 100)) {
                vai[k] = V_BAN;
                t.ban = true;
                return;
            }
        }
        if (c.doc) {
            if (y >= c.vh && x < c.pX + c.pC * 5 / 2 && vai[1 - k] != V_PHIM) {
                vai[k] = V_PHIM;
                canTX = c.pX;
                canTY = c.pY;
                keoPhim(t, x, y);
                return;
            }
        } else if (x < c.w * 43 / 100 && y > c.h * 26 / 100 && vai[1 - k] != V_CAN) {
            vai[k] = V_CAN;
            canTX = Math.max(c.leT + 48, x);
            canTY = Math.min(c.h - 34, y);
            keoCan(t, x, y);
            return;
        }
        vai[k] = V_NHIN;
    }

    private void keoCan(CtTran t, int x, int y) {
        int a = x - canTX, c = y - canTY, r = (int) Math.sqrt(a * a + c * c);
        if (r > 52) {                                               // ngon ra xa: can chay theo
            canTX = x - a * 52 / r;
            canTY = y - c * 52 / r;
            a = x - canTX;
            c = y - canTY;
            r = 52;
        }
        canNX = r > 34 ? a * 34 / r : a;
        canNY = r > 34 ? c * 34 / r : c;
        if (r < 6) {
            t.canX = t.canY = 0;
        } else {
            float m = r >= 34 ? 1 : (r - 6) / 28f * .72f + .28f;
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
        t.canX = ng ? a > 0 ? s : -s : 0;
        t.canY = du ? c > 0 ? -s : s : 0;
    }

    private void keo(int k, int x, int y) {
        int a = x - nx[k], c = y - ny[k];
        nx[k] = x;
        ny[k] = y;
        CtTran t = tran;
        if (vai[k] == V_CUON) {
            hangCuon -= c;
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
        if (v == V_KHONG) {
            return;
        }
        if (v == V_NUT) {
            bamNut(k, x, y);
        }
        vai[k] = V_KHONG;
        if (t == null) {
            return;
        }
        if (v == V_CAN || v == V_PHIM) {
            t.canX = t.canY = 0;
        } else if (v == V_BAN && !kBan && vai[1 - k] != V_BAN) {
            t.ban = false;
        }
    }

    private boolean trongCa(int k, int x, int y, int[] r) {
        return VeBan.trong(x, y, r[0], r[1], r[2], r[3]) && VeBan.trong(dx0[k], dy0[k], r[0], r[1], r[2], r[3]);
    }

    /** nha ngon tren nut (nhan va nha cung 1 nut) */
    private void bamNut(int k, int x, int y) {
        CtBo c = b;
        CtTran t = tran;
        if (c == null) {
            return;
        }
        boolean oX = CtBo.trong(x, y, c.xX, c.xY, 20) && CtBo.trong(dx0[k], dy0[k], c.xX, c.xY, 20), oL = CtVe3.co() && CtBo.trong(x, y, c.aX, c.aY, 17) && CtBo.trong(dx0[k], dy0[k], c.aX, c.aY, 17);
        if (!nap) {
            if (oX) {
                dong();
            }
            return;
        }
        if (t == null) {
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
            if (oX) {
                dong();
            } else if (oL) {
                CtAm.bat = !CtAm.bat;
            } else if (trongCa(k, x, y, r1)) {
                if (!toiTim && bat != 0) {
                    tim(true);
                }
            } else if (trongCa(k, x, y, r2)) {
                if (toiTim) {
                    tim(false);
                } else {
                    hangMo = true;
                    moHang(0);
                }
            }
            return;
        }
        if (hoiThoat) {
            if (trongCa(k, x, y, r1)) {
                veSanh();
            } else if (trongCa(k, x, y, r2) || oX) {
                hoiThoat = false;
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
                tim(true);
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
            hoiThoat = true;
        } else if (VeBan.trong(x, y, c.dX, c.dY, c.dC, c.dC) && VeBan.trong(dx0[k], dy0[k], c.dX, c.dY, c.dC, c.dC) || !t.phang && CtBo.trong(x, y, c.tX, c.tY, 17)) {
            banDoTo = true;
        }
    }

    void tim(boolean on) {
        toiTim = on;
        sanhT = System.currentTimeMillis();
        gui(C_TIM, new byte[]{(byte) (on ? 1 : 0)});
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
        gui(C_THOAT, null);
        tran = null;
        nhaHet();
        toiNv = null;
        gui(C_VAO, null);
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
        phimCung(n, true);
    }

    protected void keyReleased(int n) {
        if (n <= -(1 << 24)) {
            nha(1, nx[1], ny[1]);
            return;
        }
        phimCung(n, false);
    }

    private void phimCung(int n, boolean on) {
        CtTran t = tran;
        long nay = System.currentTimeMillis();
        n = n == -21 ? -6 : n == -22 ? -7 : n == -38 ? -1 : n == -39 ? -2 : n == 10 ? -5 : n;      // may khac hang: nhu main.a
        if (on && (n == -7 || n == -11 || n == 27)) {               // phim mem phai / Back
            if (hangMo) {
                hangMo = false;
            } else if (t == null) {
                dong();
            } else if (t.kq != null) {
                if (xemTiep) {
                    xemTiep = false;
                } else if (nay - t.kqT > 1700) {
                    veSanh();
                }
            } else {
                hoiThoat = !hoiThoat;
            }
            return;
        }
        if (t == null || !nap) {
            if (!on || !nap) {
                return;
            }
            if (hangMo) {
                hangCuon += n == -2 || n == '8' ? 38 : n == -1 || n == '2' ? -38 : 0;
                if (n == -3 || n == '4' || n == -4 || n == '6') {
                    moHang(1 - hangKieu);
                }
            } else if (n == -5 || n == '5' || n == 10) {
                if (bat != 0) {
                    tim(!toiTim);
                }
            } else if (n == -6 || n == '*' || n == '0') {
                hangMo = true;
                moHang(0);
            }
            return;
        }
        if (hoiThoat && on) {
            if (n == -6) {
                veSanh();
            } else if (n == -5 || n == '5') {
                hoiThoat = false;
            }
            return;
        }
        if (t.kq != null) {
            if (!on || nay - t.kqT < 1700) {
                return;
            }
            int di = n == -4 || n == '6' ? 1 : n == -3 || n == '4' ? -1 : 0;
            if (xemTiep) {
                if (di != 0) {
                    t.doiXem(di);
                }
            } else if (n == -5 || n == '5') {
                veSanh();
                tim(true);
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
                if (on) {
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
                if (on && !t.phang && t.conSong()) {
                    t.ngam = !t.ngam;
                } else if (on && t.phang) {
                    banDoTo = !banDoTo;
                }
                break;
            case '*':
            case -6:
                if (on) {
                    t.sung = t.sung + 1 & 3;
                }
                break;
            case '#':
                if (on) {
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
