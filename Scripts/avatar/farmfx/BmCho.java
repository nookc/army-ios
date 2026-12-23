/** cho dung cua moi thu tren ban Bai Mau, tinh 1 lan theo co man (doi co man thi tao cai moi). Khong doi sau khi tao */
final class BmCho {
    /** man rong, cao ; day = mep duoi dung duoc */
    final int W, H, day;
    final boolean hd, doc;
    /** man qua thap (ban phim ao dang mo): khong ve mat ban, bai tren ban dung co nho */
    final boolean thap;
    /** tam ban, ban kinh ranh den */
    final int cx, cy, vx, vy;
    /** hinh mat ban 0..3 (-1 khong ve) va goc trai tren cua hinh */
    final int ban, banX, banY;
    /** chong noc, bai da danh */
    final int nocX, nocY, boX, boY;
    /** chan nhan vat o 4 cho (0 tren, 1 trai, 2 minh, 3 phai) */
    final dr[] ghe = new dr[4];
    /** quat bai cua 3 doi thu ; dong ho so ; cho hien bai con lai luc het van (goc trai tren, rong) */
    final int[] qx = new int[4], qy = new int[4], hx = new int[4], hy = new int[4], kqx = new int[4], kqy = new int[4], kqr = new int[4];
    /** het van: tam chong bai giua ban, dai ruy bang, dong ly do */
    final int ketY, rbY, lyY;
    /** dong chu "Chon mau" ; loi nhac luot minh */
    final int hoaChuX, hoaChu, nhacX, nhacY;
    /** dong "Van con N giay" trong phut cuoi: goc trong phia tren, khong de len nguoi choi, quat bai, nut */
    final int vanX, vanY;
    /** nhan "HO!" canh quat bai cua doi thu con 1 la ; [2] = cho no ra khi chinh toi ho */
    final int[] hqx = new int[4], hqy = new int[4];
    /** hao quang quanh ban: 2 nua tren / duoi cach nhau (thanh ban) ; ban kinh ngang, doc cua mep ban */
    final int haoE, haoR, haoD;
    /** bai tren tay: mep trai, mep phai, tam hang duoi */
    final int tx0, tx1, ty;
    /** nut HO */
    final int hoX, hoY, hoR;
    /** duong den chay: MOC diem cach deu nhau, x va y nhan 16, tu phai di len (nguoc chieu kim dong ho) */
    static final int MOC = 256;
    final short[] dx = new short[MOC], dy = new short[MOC];
    /** chu vi ranh den (diem) ; so den hat */
    final int vi, soHat;
    /** 24 den dong ho quanh nguoi: lech so voi chan */
    static final int SO_DEN = 24;
    static final byte[] DX = new byte[SO_DEN], DY = new byte[SO_DEN];

    static {
        for (int i = 0; i < SO_DEN; i++) {
            int a = i * 360 / SO_DEN;                       // 0 = dinh, thuan chieu kim dong ho
            DX[i] = (byte) (22 * VeBan.sin(a) / 1024);
            DY[i] = (byte) (-22 - 27 * VeBan.cos(a) / 1024);
        }
    }

    BmCho() {
        W = main.a.m;
        hd = VeBan.hd();
        H = main.a.q;
        int T = main.a.T, nang = 0, leT = 0, leP = 0, gocP = 0;
        if (hd) {
            HdUi.docLe();
            nang = HdUi.nang();
            leT = HdUi.leT;
            leP = HdUi.leP;
            gocP = HdUi.gocP;
        }
        doc = W < H;
        int o = W / 2, b, y0, y1;
        boolean qua = false;
        if (hd && !doc) {                                   // app net cao, nam ngang: 600 x 270, 542 x 244...
            day = H - 3 - nang;
            ty = day - 28;
            ghe[2] = new dr(leT + 32, day - 9, 0);
            tx0 = ghe[2].a + 24;
            tx1 = W - gocP - 124;
            y0 = 56;
            y1 = ty - 38;
            cx = o;
            cy = (y0 + y1) / 2;
            b = 0;
            ghe[0] = new dr(o, 53, 0);
            ghe[1] = new dr(leT + 24, cy + 4, 0);
            ghe[3] = new dr(W - leP - 24, cy + 4, 0);
            dat(0, o + 47, 33, o - 31, 33);
            dat(1, ghe[1].a + 47, cy - 16, ghe[1].a, cy - 57);
            dat(3, ghe[3].a - 47, cy - 16, ghe[3].a, cy - 57);
            dat(2, 0, 0, ghe[2].a, ghe[2].b - 58);
            hoR = 29;
            hoX = W - gocP - 46;
            hoY = (cy + 20 + H - 25 - nang) / 2 + 2;
            ket(0, o + 26, 14, W - leP - o - 30);
            ket(1, ghe[1].a + 26, cy - 40, o - 40 - ghe[1].a - 26);
            ket(3, o + 40, cy - 40, ghe[3].a - 26 - o - 40);
        } else if (doc && H - T >= 420) {                   // man doc cao: app 270 x 600, may thuong 360 x 640
            day = hd ? H - 18 - 3 - nang - 5 : H - T - 4;
            ty = day - 28;
            ghe[2] = new dr((hd ? leT : 4) + 28, ty - 82, 0);
            tx0 = hd ? 8 : 6;
            tx1 = W - tx0;
            y0 = 112;
            y1 = ty - 130;
            cx = o;
            cy = (y0 + y1) / 2 + 12;
            b = 1;
            ghe[0] = new dr(o, hd ? 100 : 96, 0);
            int yb = cy - 84;
            ghe[1] = new dr((hd ? leT : 6) + 24, yb, 0);
            ghe[3] = new dr(W - (hd ? leP : 6) - 24, yb, 0);
            dat(0, o + 47, ghe[0].b - 20, o - 31, ghe[0].b - 20);
            dat(1, ghe[1].a + 2, yb + 32, ghe[1].a, yb - 58);
            dat(3, ghe[3].a - 2, yb + 32, ghe[3].a, yb - 58);
            dat(2, 0, 0, ghe[2].a, ghe[2].b - 58);
            hoR = 29;
            hoX = W - (hd ? gocP : 6) - 34;
            hoY = ty - 104;
            ket(0, o + 26, ghe[0].b - 40, W - o - 32);
            ket(1, 8, cy + 38, W / 2 - 14);
            ket(3, W / 2 + 6, cy + 38, W / 2 - 14);
        } else {                                            // man nho: 240 x 320, 320 x 240, ban phim ao mo
            day = H - T - 3;
            qua = day < 185 || (doc && day < 245);
            int tren = hd && doc ? 74 : 53;                 // app net cao co nut ban phim o (100..124, 4..28): nguoi o tren ngoi thap xuong
            ty = day - 28;
            y0 = tren + 7;
            y1 = ty - 36;
            hoR = 20;
            cx = o;
            int dong = !hd && W < 300 ? 13 : 20;            // man 240: dong ho cua nguoi o tren ha xuong mot chut, khong de len hinh chat
            if (!doc || qua) {                              // nam ngang / rat thap
                ghe[2] = new dr(20, day - 11, 0);
                tx0 = 40;
                tx1 = W - 4;
                cy = qua ? (tren + 9 + ty - 36) / 2 : (y0 + y1) / 2 + 2;
                b = qua ? -1 : 2;
                ghe[0] = new dr(o, tren, 0);
                ghe[1] = new dr(18, qua ? tren + 41 : cy + 2, 0);
                ghe[3] = new dr(W - 18, ghe[1].b, 0);
                dat(0, o + 45, tren - 19, o - 29, tren - dong);
                dat(1, qua ? 48 : 58, ghe[1].b - 16, 18, ghe[1].b - 56);
                dat(3, W - (qua ? 48 : 58), ghe[1].b - 16, W - 18, ghe[1].b - 56);
                hoX = W - 26;
                hoY = ghe[1].b + 34;
                ket(0, o + 24, tren - 37, W - o - 24 - 44);
                ket(1, 38, cy - 40, o - 44);
                ket(3, o + 6, cy - 40, o - 44);
            } else {                                        // nam doc
                ghe[2] = new dr(20, ty - 48, 0);
                tx0 = 3;
                tx1 = W - 3;
                cy = (y0 + ty - 42) / 2;
                b = 3;
                ghe[0] = new dr(o, tren, 0);
                ghe[1] = new dr(18, cy - 18, 0);
                ghe[3] = new dr(W - 18, cy - 18, 0);
                dat(0, o + 45, tren - 19, o - 29, tren - dong);
                int yq = Math.min(cy + 8, ghe[2].b - 71);     // quat bai ben trai nam tron tren ten cua toi (sau khi xoay may / tat ban phim ao man con thap hon 15 diem)
                dat(1, 33, yq, 18, cy - 76);
                dat(3, W - 33, yq, W - 18, cy - 76);
                hoX = W - 26;
                hoY = ty - 56;
                ket(0, o + 24, tren - 37, W - o - 28);
                ket(1, 4, cy - 2, W / 2 - 8);
                ket(3, W / 2 + 4, cy - 2, W / 2 - 8);
            }
            if (doc && !qua) {
                dat(2, 0, 0, ghe[2].a + 27, ghe[2].b - 34);
            } else {
                dat(2, 0, 0, ghe[2].a, ghe[2].b - 58);
            }
        }
        thap = qua;
        ban = b;
        vx = b == 0 ? 98 : b == 1 ? 84 : b == 2 ? 78 : b == 3 ? 66 : 62;
        vy = b == 0 ? 42 : b == 1 ? 68 : b == 2 ? 35 : b == 3 ? 47 : 22;
        banX = cx - (b == 0 ? 174 : b == 1 ? 132 : b == 2 ? 110 : 92);
        banY = cy - (b == 0 ? 72 : b == 1 ? 112 : b == 2 ? 53 : 68);
        nocX = cx - (qua ? 18 : 29);
        nocY = cy - (qua ? 0 : 2);
        boX = cx + (qua ? 18 : 28);
        boY = cy;
        ketY = b == 0 ? cy - 12 : b == 1 ? cy - 44 : b == 2 ? cy - 6 : b == 3 ? cy + 26 : cy;
        rbY = b == 0 ? cy + 21 : b == 1 ? cy - 12 : b == 2 ? cy + 20 : b == 3 ? cy - 42 : cy + 17;
        lyY = b == 0 ? cy + 46 : b == 1 ? cy + 13 : b == 2 ? cy + 42 : b == 3 ? cy - 18 : -1;                 // man qua thap: khong du cho cho dong ly do
        boolean ben = b == 2 || qua || (b == 0 && ty - 47 < cy + 60);     // man thap: chu o ben phai, khong de len canh hoa duoi
        hoaChuX = ben ? cx + 98 : cx;
        hoaChu = b == 1 ? cy + 84 : b == 3 ? cy + 78 : ben ? cy + 42 : ty - 38;
        nhacX = b == 3 ? (56 + W) / 2 : cx;
        nhacY = doc ? ty - 60 : b == 2 ? ty - 41 : ty - 46;          // 320 x 240: thap hon mot chut de khong che so la con trong noc
        boolean trai = b == 3 && !hd;                                // may 240 x 320: goc phai co quat bai -> nam duoi 2 hinh ban phim, chat o goc trai
        vanX = trai ? 42 : W - (b == 0 || b == 1 ? 54 + (hd ? gocP : 6) : qua ? 32 : 42);
        vanY = trai ? 46 : hd ? 15 : 12;
        for (int i = 0; i < 4; i++) {
            boolean duoi = i != 0 && (b == 1 || b == 3);        // quat nam duoi chan: nhan de len la up, khong che tien
            hqx[i] = duoi ? qx[i] - 5 : qx[i];
            hqy[i] = duoi ? qy[i] + 1 : qy[i] < 38 ? 16 : qy[i] - 22;     // nguoi ngoi sat mep tren: nhan cao 30, khong de cut dau
        }
        boolean canh = b == 3;                               // man doc nho: ngay tren dau toi la quat bai + tien cua nguoi ben trai -> hien ben canh toi
        hqx[2] = canh ? ghe[2].a + 52 : KhungBan.giua(ghe[2].a, 26);
        hqy[2] = canh ? ghe[2].b - 24 : ghe[2].b - 66;
        haoE = b == 0 ? 8 : b == 1 ? 10 : 6;
        haoR = b == 0 ? 162 : b == 1 ? 122 : b == 2 ? 104 : 86;
        haoD = b == 0 ? 60 : b == 1 ? 102 : b == 2 ? 47 : 62;
        // duong den chay
        int[] dai = new int[361];
        int px = vx * 1024, py = 0;
        for (int i = 1; i <= 360; i++) {
            int x = vx * VeBan.cos(i), y = -vy * VeBan.sin(i);
            int ax = (x - px) >> 6, ay = (y - py) >> 6;     // 1/16 diem
            dai[i] = dai[i - 1] + can(ax * ax + ay * ay);
            px = x;
            py = y;
        }
        vi = dai[360] / 16;
        soHat = vi / 36 * 4;                                 // ~9 diem 1 den, chia het cho 4
        int j = 1;
        for (int i = 0; i < MOC; i++) {
            int can = dai[360] * i / MOC;
            while (j < 360 && dai[j] < can) {
                j++;
            }
            int l = dai[j] - dai[j - 1], u = l <= 0 ? 0 : (can - dai[j - 1]) * 64 / l;
            int x0 = vx * VeBan.cos(j - 1), y = -vy * VeBan.sin(j - 1), x1 = vx * VeBan.cos(j), yy = -vy * VeBan.sin(j);
            dx[i] = (short) ((x0 + (x1 - x0) / 64 * u) / 64);
            dy[i] = (short) ((y + (yy - y) / 64 * u) / 64);
        }
    }

    private void dat(int k, int quatX, int quatY, int dongX, int dongY) {
        qx[k] = quatX;
        qy[k] = quatY;
        hx[k] = dongX;
        hy[k] = dongY;
    }

    private void ket(int k, int x, int y, int rong) {
        kqx[k] = x;
        kqy[k] = y;
        kqr[k] = rong;
    }

    /** can bac hai */
    static int can(int v) {
        if (v <= 0) {
            return 0;
        }
        int r = v > 65536 ? v / 256 : 256;
        for (int i = 0; i < 20; i++) {
            int n = (r + v / r) / 2;
            if (n == r || n == r + 1) {
                break;
            }
            r = n;
        }
        return r;
    }

    int denX(int i) {
        i &= MOC - 1;
        return cx + ((dx[i] + 8) >> 4);
    }

    int denY(int i) {
        i &= MOC - 1;
        return cy + ((dy[i] + 8) >> 4);
    }

    boolean cu() {
        return W != main.a.m || H != main.a.q || (!hd && day != main.a.q - main.a.T - (doc && main.a.q - main.a.T >= 420 ? 4 : 3));
    }
}
