import javax.microedition.lcdui.Graphics;

/** ve ban Bai Mau (luong ve): chi doc BmVan / BmCho, moi chuyen dong tinh tu dong ho t */
final class BmVe {
    private BmVe() {
    }

    // ================================================================== duoi nhan vat

    static void nen(Graphics g, BmVan v, BmCho c, long t) {
        if (c.hd) {
            HdUi.kieu(g, 7, 0, 0, c.W, c.H, 0, 0);
        }
        if (t < v.moLuc + 4000) {
            BmHinh.danhThuc(g);
        }
        if (c.ban >= 0) {
            hao(g, v, c, t);
            BmHinh.veBan(g, c.ban, c.banX, c.banY);
            dauSong(g, v, c, t);
        }
        BmHinh.vung(g, t < v.mauTu + 160 ? v.mauCu : v.mau, c.cx, c.cy);
        den(g, v, c, t);
        for (int i = 0; i < 4; i++) {
            hn h = KhungBan.nguoi(i);
            if (h != null && v.trong(i)) {
                BmHinh.ve(g, BmBang.DIA + (!v.het && v.luot == i && t >= v.luotTu - 250 ? 1 + v.mau : 0), h.aw, h.ax - 1);
            }
        }
        if (v.het && v.thang >= 0) {
            hn h = KhungBan.nguoi(v.thang);
            if (h != null) {
                BmHinh.tia(g, (int) ((t - v.hetLuc) / 110), h.aw, h.ax - 24);
                BmHinh.ve(g, BmBang.COT, h.aw, h.ax + 4);
                BmHinh.ve(g, BmBang.DIA + 2, h.aw, h.ax - 1);
            }
        }
        for (int i = 0; i < v.hieu.length; i++) {
            BmHieu h = v.hieu[i];
            if (h.loai == BmHieu.SONG) {
                song(g, h, c, t);
            }
        }
    }

    /** het van: hai chong bai gom vao giua trong bay nhieu ms */
    private static final int GOM = 420;

    /** hao quang mau dang danh quanh ban ; doi mau: mau moi quet theo song den tu phai sang trai ; luc mo ban: sang dan cung kieu */
    private static void hao(Graphics g, BmVan v, BmCho c, long t) {
        long q = t - v.mauTu, m = t - v.moLuc - 80;
        if (m < 512) {
            if (m > 0) {
                int x = quet(c, m);
                g.setClip(x, 0, c.W - x, c.H);
                BmHinh.hao(g, c.ban, v.mauCu, c.cx, c.cy, c.haoE);
                g.setClip(0, 0, c.W, c.H);
            }
            return;
        }
        if (q >= 512 || v.mau == v.mauCu) {
            BmHinh.hao(g, c.ban, v.mau, c.cx, c.cy, c.haoE);
            return;
        }
        int x = q <= 0 ? c.W : quet(c, q);
        if (x > 0) {
            g.setClip(0, 0, x, c.H);
            BmHinh.hao(g, c.ban, v.mauCu, c.cx, c.cy, c.haoE);
        }
        if (x < c.W) {
            g.setClip(x < 0 ? 0 : x, 0, c.W - x, c.H);
            BmHinh.hao(g, c.ban, v.mau, c.cx, c.cy, c.haoE);
        }
        g.setClip(0, 0, c.W, c.H);
    }

    /** hai dau sang chay doc vanh ban, to mau moi len hao quang (che cho mau cu gap mau moi) */
    private static void dauSong(Graphics g, BmVan v, BmCho c, long t) {
        long m = t - v.moLuc - 80, q = m < 512 ? m : t - v.mauTu;
        if (q < 0 || q >= 560 || (m >= 512 && v.mau == v.mauCu)) {
            return;
        }
        int mau = m < 512 ? v.mauCu : v.mau;
        for (int i = 4; i >= 0; i--) {                              // dau + duoi nho dan phia sau
            int k = (int) (q / 4) - i * 7;
            if (k < 0 || k > 128) {
                continue;
            }
            int x = c.cx + (c.denX(k) - c.cx) * c.haoR / c.vx, dy = (c.cy - c.denY(k)) * c.haoD / c.vy;
            int h = BmBang.DOM + mau * 3 + (i < 2 ? 2 : i < 4 ? 1 : 0), z = i == 0 ? 640 : i == 1 ? 512 : 384;
            BmHinh.phong(g, h, x, c.cy - dy, z);
            BmHinh.phong(g, h, x, c.cy + dy + c.haoE, z);
            if (i == 0) {
                BmHinh.ve(g, BmBang.SAO + 2, x, c.cy - dy);
                BmHinh.ve(g, BmBang.SAO + 2, x, c.cy + dy + c.haoE);
            }
        }
    }

    /** mep song den dang o hoanh do nao (do o mep ban) sau q ms */
    private static int quet(BmCho c, long q) {
        int x = c.cx + (c.denX((int) (q / 4)) - c.cx) * (c.haoR + 27) / c.vx;
        return x < 0 ? 0 : x > c.W ? c.W : x;
    }

    /** ranh den quanh ban: den hat sang dan roi tat dan thanh 4 dong chay theo chieu di, tat ca mang mau dang danh */
    private static void den(Graphics g, BmVan v, BmCho c, long t) {
        long q = t - v.mauTu, mo = t - v.moLuc - 60;
        int n = c.vi / 13;
        for (int i = 0; i < n; i++) {
            int k = i * BmCho.MOC / n;
            if (mo < tre(k)) {
                continue;
            }
            BmHinh.ve(g, BmBang.DOM + (q >= tre(k) ? v.mau : v.mauCu) * 3, c.denX(k), c.denY(k));
        }
        BmVong w = v.vong;
        int pha = w.pha(t), duoi = 6400 + w.voi(t) * 5, chieu = t - w.t0 < BmVong.QUAY ? w.d0 : w.d1;
        n = c.soHat;
        for (int i = 0; i < n; i++) {
            int k = i * BmCho.MOC / n, d = chieu * (pha - i * 65536 / n) & 0x3FFF;      // cach dau dong gan nhat bao xa (ve phia duoi)
            if (mo < tre(k)) {
                continue;                                            // moi mo ban: den bat dan
            }
            int l = d < duoi ? 1024 - d * 1024 / duoi : 0;
            l = l * l >> 10;
            if (16384 - d < 1700) {                                  // sap toi: sang len truoc mot chut cho mem
                int s = 1024 - (16384 - d) * 1024 / 1700;
                l = s > l ? s : l;
            }
            long s = q - tre(k);
            if ((s > -60 && s < 260) || mo < tre(k) + 220) {         // mep song mau moi vua quet qua
                l = 1024;
            }
            BmHinh.ve(g, BmBang.HAT + (s >= 0 ? v.mau : v.mauCu) * 6 + (l * 5 + 512 >> 10), c.denX(k), c.denY(k));
        }
    }

    /** mau moi lan theo ranh tu ben phai (cho bai vua danh) ra hai phia: moc k doi mau tre bao nhieu ms */
    private static int tre(int k) {
        return (k < 128 ? k : 256 - k) * 4;
    }

    /** song mau moi lan ra khap ban */
    private static void song(Graphics g, BmHieu h, BmCho c, long t) {
        if (t < h.t0) {
            return;
        }
        int p = BmHinh.phan(t, h.t0, h.dai), s = 300 + BmHinh.ra(p) * 1500 / 1024, n = 40;
        for (int i = 0; i < n; i++) {
            int k = i * BmCho.MOC / n;
            BmHinh.ve(g, BmBang.DOM + h.mau * 3 + (p < 380 ? 2 : p < 720 ? 1 : 0), c.cx + BmHinh.chia((c.denX(k) - c.cx) * s), c.cy + BmHinh.chia((c.denY(k) - c.cy) * s));
        }
    }

    private static void noc(Graphics g, BmVan v, BmCho c, long t) {
        int n = v.nocHien(t);
        boolean moi = v.luot == v.toi && t >= v.luotTu && v.pha == 0 && !v.het && v.choXac < 0 && v.laMau < 0 && !v.dangRut(t);
        int x = c.nocX, y = c.nocY - (t < v.xinToi ? 3 : 0);
        if (v.het) {
            int s = BmHinh.giua(BmHinh.phan(t, v.hetLuc, GOM));
            x += BmHinh.chia((c.cx - x) * s);
            y += BmHinh.chia((c.ketY - y) * s);
        }
        if (n > 0) {
            if (moi && !coDanhDuoc(v)) {                             // khong co la nao danh duoc: moi rut
                BmHinh.ve(g, BmBang.DOM + 14, c.nocX, y - 30);
                BmHinh.ve(g, BmBang.DOM + 14, c.nocX - 20, y);
                BmHinh.ve(g, BmBang.DOM + 14, c.nocX + 20, y);
            }
            if (c.thap) {
                BmHinh.up(g, x, y, 0);
            } else {
                BmHinh.ve(g, BmBang.NOC + (n >= 40 ? 2 : n >= 10 ? 1 : 0), x, y);
            }
        }
        if (v.het) {
            return;
        }
        BmHinh.ve(g, BmBang.HUY, c.nocX, y + (c.thap ? 16 : 27));
        BmHinh.soNho(g, n, c.nocX, y + (c.thap ? 16 : 27));
        if (moi && n > 0 && !coDanhDuoc(v)) {
            BmHinh.ve(g, BmBang.MTEN, c.nocX, y - (c.thap ? 26 : 44) - BmHinh.chia(5 * VeBan.sin((int) (t / 2 % 360))));
        }
    }

    static boolean coDanhDuoc(BmVan v) {
        BmLaTay[] a = v.tay;
        for (int i = 0; i < a.length; i++) {
            if (a[i].duoc) {
                return true;
            }
        }
        return false;
    }

    private static void bo(Graphics g, BmVan v, BmCho c, long t) {
        BmLaBo[] a = v.bo;
        int tu = a.length > 4 ? a.length - 4 : 0, gx = c.boX, gy = c.boY;
        if (v.het) {                                                 // chong bai truot vao giua ban
            int s = BmHinh.giua(BmHinh.phan(t, v.hetLuc, GOM));
            gx += BmHinh.chia((c.cx - gx) * s);
            gy += BmHinh.chia((c.ketY - gy) * s);
        }
        for (int i = tu; i < a.length; i++) {
            BmLaBo b = a[i];
            if (t < b.tu) {
                continue;
            }
            int nay = t < b.tu + 170 ? VeBan.sin((int) ((t - b.tu) * 180 / 170)) * 5 / 1024 : 0;
            int x = gx + b.dx, y = gy + b.dy - nay;
            if (c.thap) {
                BmHinh.laNho(g, b.la, x, y);
            } else {
                BmHinh.laBan(g, b.la, x, y, b.goc);
            }
            if (b.mau >= 0) {
                int p = BmHinh.phan(t, b.tu + 60, 260);
                if (p > 0) {
                    BmHinh.phong(g, BmBang.NT + b.mau, x, y - (BmHinh.so(b.la) == 14 && !c.thap ? 3 : 0), nac(BmHinh.bat(p)));
                }
            }
        }
    }

    /** he so 0..1100 / 1024 -> nac phong (x 1/256), 8 nac cho may ve do phai lam nhieu ban */
    static int nac(int s) {
        int q = (s * 8 + 512) / 1024 * 32;
        return q < 32 ? 32 : q;
    }

    // ================================================================== tren nhan vat

    static void tren(Graphics g, BmVan v, BmCho c, long t) {
        if (!v.het || t < v.hetLuc + GOM) {                          // 2 chong bai nam tren ban, truoc mat nguoi ngoi ben kia: canh, thu cuoi khong che bai
            noc(g, v, c, t);
        }
        bo(g, v, c, t);
        if (!v.het && v.vanHet > 0 && v.vanHet - t < 60000) {        // van sap het gio: het gio la tinh diem ngay
            int s = v.vanHet > t ? (int) ((v.vanHet - t + 999) / 1000) : 0;
            the(g, (c.thap ? "C\u00f2n " : "V\u00e1n c\u00f2n ") + s + (c.ban == 0 || c.ban == 1 ? " gi\u00e2y" : "s"), c.vanX, c.vanY, 0xDB3A3A);
        }
        vongDen(g, v, t);
        for (int i = 0; i < 4; i++) {
            if (v.trong(i) && i != v.toi && KhungBan.nguoi(i) != null) {
                quat(g, v, c, t, i);
            }
        }
        boolean ngang = c.ghe[2].b > c.ty;                           // toi ngoi ngang hang bai: tien cua toi ve sau bai, la dau khong che mat chu so cuoi
        for (int i = 0; i < 4; i++) {                                // so tien luon nam tren quat bai
            if (i != v.toi || !ngang) {
                MauBan.veTien(g, i);
            }
        }
        dongHo(g, v, c, t);
        if (v.het) {
            BmKet.ve(g, v, c, t);
        }
        tay(g, v, c, t);
        if (ngang) {
            MauBan.veTien(g, v.toi);
        }
        if (v.het) {
            BmKet.toi(g, v, c, t);
        }
        if (!v.het && v.tay.length == 1 && v.ho[v.toi] == 1 && v.laMau < 0 && !dangHien(v, BmHieu.HO, v.toi, t)) {     // toi da ho: nhan nho o goc la cuoi cung
            BmHinh.phong(g, BmBang.NHO, v.tay[0].x(t) + 26, v.tay[0].y(t) - 24, 208 + nhip(t, 900) * 32 / 1024 / 16 * 16);
        }
        BmBay[] b = v.bay;
        for (int i = 0; i < b.length; i++) {
            bay(g, b[i], c, t);
        }
        BmHieu[] h = v.hieu;
        for (int i = 0; i < h.length; i++) {
            if (t >= h[i].t0) {
                hieu(g, h[i], v, c, t);
            }
        }
        if (v.laMau >= 0) {
            hoaChon(g, v, c, t);
        } else {
            nhac(g, v, c, t);
            nutHo(g, v, c, t);                                       // sau cung: khong gi duoc nam tren nut HO
        }
        if (v.het) {
            BmKet.phao(g, v, c, t);
        }
    }

    private static final String HO_PHIM = "Ph\u00edm l\u00ean: H\u00d4!";

    private static boolean hienHo(BmVan v, long t) {
        return v.nutHo > 0 && !v.daBam && !v.het && t >= v.hoTu;
    }

    /** loi nhac ngan luc toi luot minh ; may chi co phim: cach ho. Nut HO dang hien ngang hang thi loi nhac dich sang trai, khong du cho thi thoi */
    private static void nhac(Graphics g, BmVan v, BmCho c, long t) {
        boolean ho = hienHo(v, t);
        String s = ho && !MauBan.coCham() ? HO_PHIM : v.luot == v.toi && !v.het && v.choXac < 0 && t >= v.luotTu + 250 && !v.dangRut(t) ? v.nhac : null;
        if (s == null) {
            return;
        }
        int r = main.a.L.a(s) / 2 + 9, x = c.nhacX;
        if (ho && c.nhacY + 9 > c.hoY - c.hoR && c.nhacY - 9 < c.hoY + c.hoR) {
            x = Math.min(x, c.hoX - c.hoR - 10 - r);
            if (x - r < c.ghe[2].a + 22) {
                return;
            }
        }
        the(g, s, x, c.nhacY, 0x3A2A86);
    }

    /** cho tren man cua ghe g */
    static int choCua(int g) {
        return kx.x != null && g >= 0 && g < kx.x.length ? kx.x[g] & 3 : 0;
    }

    private static void quat(Graphics g, BmVan v, BmCho c, long t, int i) {
        int k = choCua(i), n = v.soHien(i, t);
        if (n <= 0 || v.het) {
            return;
        }
        int x = c.qx[k], y = c.qy[k];
        BmHinh.ve(g, BmBang.QUAT + (n > 7 ? 6 : n - 1), x, y);
        if (v.phat > 0 && v.bi == i && !dangHien(v, BmHieu.CONG, i, t)) {      // dang phai do / boc bay nhieu la: hien suot luc nghi
            BmHinh.cong(g, v.phat, x - 6, y - 5, 176 + nhip(t, 800) * 32 / 1024 / 16 * 16);
        }
        int hx = x + (n > 4 ? 22 : n > 2 ? 17 : 12), hy = y + 13;
        boolean mot = v.soLa[i] == 1;                                // that su con 1 la (khong phai dang chia)
        if (mot && v.ho[i] == 1 && !dangHien(v, BmHieu.HO, i, t)) {
            BmHinh.phong(g, BmBang.NHO, c.hqx[k], c.hqy[k], 224 + nhip(t, 900) * 32 / 1024 / 16 * 16);
        }
        BmHinh.phong(g, BmBang.HUY + (mot ? 1 : 0), hx, hy, mot ? 256 + 32 * nhip(t, 700) / 1024 / 16 * 16 : 256);
        BmHinh.soNho(g, n, hx, hy);
    }

    /** hieu ung loai nay cua ghe i dang hien ? */
    private static boolean dangHien(BmVan v, int loai, int i, long t) {
        BmHieu[] h = v.hieu;
        for (int k = 0; k < h.length; k++) {
            if (h[k].loai == loai && h[k].ghe == i) {
                return true;
            }
        }
        return false;
    }

    /** 0..1024..0 theo chu ky ms */
    static int nhip(long t, int ck) {
        return (1024 - VeBan.cos((int) (t % ck * 360 / ck))) / 2;
    }

    /** vong 24 den quanh nguoi dang di, tat dan theo gio (ve duoi quat bai) ; 5 giay cuoi mau do */
    private static void vongDen(Graphics g, BmVan v, long t) {
        hn h = KhungBan.nguoi(v.luot);
        if (!coGio(v, t) || h == null) {
            return;
        }
        long con = v.luotHet > t ? v.luotHet - t : 0;
        int sang = (int) ((con * BmCho.SO_DEN + v.giayLuot * 1000 - 1) / (v.giayLuot * 1000));
        for (int k = 0; k < BmCho.SO_DEN; k++) {
            boolean s = k >= BmCho.SO_DEN - sang;
            BmHinh.ve(g, BmBang.CHAM + (!s ? 1 : con <= 5000 ? 2 : 0), h.aw + BmCho.DX[k], h.ax + BmCho.DY[k]);
        }
    }

    private static boolean coGio(BmVan v, long t) {
        return !v.het && v.luot >= 0 && t >= v.luotTu && v.giayLuot > 0;
    }

    /** so giay con lai cua nguoi dang di */
    private static void dongHo(Graphics g, BmVan v, BmCho c, long t) {
        if (!coGio(v, t) || KhungBan.nguoi(v.luot) == null) {
            return;
        }
        long con = v.luotHet > t ? v.luotHet - t : 0;
        boolean gap = con <= 5000;
        int k = choCua(v.luot), giay = (int) ((con + 999) / 1000);
        int q = gap && con > 0 ? 256 + (int) (con % 1000) * 96 / 1000 / 32 * 32 : 256;
        BmHinh.phong(g, BmBang.HUY + (gap ? 1 : 0), c.hx[k], c.hy[k], q);
        BmHinh.soNho(g, giay, c.hx[k], c.hy[k]);
    }

    // ------------------------------------------------------------------ bai tren tay

    private static void tay(Graphics g, BmVan v, BmCho c, long t) {
        BmLaTay[] a = v.tay;
        int n = a.length;
        for (int i = 0; i < n; i++) {
            BmLaTay l = a[i];
            if (t < l.hien || l.la == v.laMau) {                       // la Doi mau dang nam giua hoa chon mau
                continue;
            }
            int x = l.x(t), y = l.y(t);
            if (l.la == v.laLac && t < v.lacLuc + 320) {
                x += VeBan.sin((int) ((t - v.lacLuc) * 4)) * 3 / 1024;
            }
            boolean cat = false;
            if (i < n - 1 && !l.chon) {                              // la sau de len, ngang hang: chi ve phan nhin thay
                BmLaTay s = a[i + 1];
                int w = s.x(t) - x;
                if (t >= s.hien && s.y(t) == y && w > 0 && w < 32 && !s.chon && s.la != v.laMau) {
                    cat = true;
                    g.setClip(x - 27, y - 40, 7 + w + 7, 80);
                }
            }
            if (l.chon) {
                BmHinh.ve(g, BmBang.QUANG + 1, x, y);
            } else if (l.duoc && t >= l.t0) {
                BmHinh.ve(g, BmBang.QUANG, x, y);
            }
            BmHinh.la(g, l.la, x, y);
            if (l.mo) {
                BmHinh.ve(g, BmBang.MO, x, y);
            }
            if (cat) {
                g.setClip(0, 0, c.W, c.H);
            }
        }
    }

    // ------------------------------------------------------------------ bai bay

    static int gocNac(int d) {
        return d < -8 ? 0 : d < 0 ? 1 : d <= 8 ? 2 : 3;
    }

    private static void bay(Graphics g, BmBay b, BmCho c, long t) {
        if (t < b.t0 || t >= b.het()) {
            return;
        }
        int p = BmHinh.phan(t, b.t0, b.dai), s = (BmHinh.ra(p) + BmHinh.giua(p)) / 2;
        int x = b.x0 + BmHinh.chia((b.x1 - b.x0) * s), y = b.y0 + BmHinh.chia((b.y1 - b.y0) * s) - b.vong * 4 * (s * (1024 - s) >> 10) / 1024;
        int d = b.g0 + BmHinh.chia((b.g1 - b.g0) * s);
        if (b.la >= 0 && b.c1 == 2) {                                // la danh ra keo theo vet sang cung mau
            int m = BmHinh.mau(b.la);
            for (int i = 4; i >= 1; i--) {
                int q = BmHinh.phan(t - i * 26, b.t0, b.dai);
                if (q > 0) {
                    int s2 = (BmHinh.ra(q) + BmHinh.giua(q)) / 2;
                    BmHinh.ve(g, BmBang.DOM + (m > 3 ? i - 1 & 3 : m) * 3 + (i < 3 ? 2 : 1), b.x0 + BmHinh.chia((b.x1 - b.x0) * s2), b.y0 + BmHinh.chia((b.y1 - b.y0) * s2) - b.vong * 4 * (s2 * (1024 - s2) >> 10) / 1024);
                }
            }
        }
        if (b.lat == 0) {
            BmHinh.up(g, x, y, d);
        } else if (b.lat == 1) {
            if (p < 400) {                                           // xoay cho dung thang xong roi moi lat
                BmHinh.up(g, x, y, b.g0 + ((b.g1 == 180 || b.g0 > 90 ? 180 : 0) - b.g0) * BmHinh.ra(p * 1024 / 400) / 1024);
            } else if (p < 650) {
                BmHinh.laLat(g, b.la, x, y, (p - 400) / 50, c.thap && b.c1 == 2 ? 0 : b.c1);
            } else {
                ngua(g, b.la, x, y, b.g1, b.c1, c);
            }
        } else {
            ngua(g, b.la, x, y, d, p < 160 ? b.c0 : b.c1, c);
        }
    }

    private static void ngua(Graphics g, int la, int x, int y, int goc, int co, BmCho c) {
        if (co == 0 || (co == 2 && c.thap)) {
            BmHinh.laNho(g, la, x, y);
        } else if (co == 1) {
            BmHinh.la(g, la, x, y);
        } else {
            BmHinh.laBan(g, la, x, y, gocNac(goc));
        }
    }

    // ------------------------------------------------------------------ hieu ung

    private static void hieu(Graphics g, BmHieu h, BmVan v, BmCho c, long t) {
        int p = BmHinh.phan(t, h.t0, h.dai), ms = (int) (t - h.t0);
        hn n = h.ghe >= 0 ? KhungBan.nguoi(h.ghe) : null;
        switch (h.loai) {
            case BmHieu.BUI:
                bui(g, h, p);
                break;
            case BmHieu.HOA:
                hoaKhep(g, h, c, p);
                break;
            case BmHieu.DAO:
                if (ms > h.dai - 190) {                              // quay xong: thu nho lai roi bien mat
                    BmHinh.phong(g, BmBang.DAO, h.x, h.y, nac((h.dai - ms) * 1024 / 190));
                } else if (ms < 150) {
                    BmHinh.phong(g, BmBang.DAO, h.x, h.y, nac(BmHinh.bat(ms * 1024 / 150)));
                } else {
                    BmHinh.dao(g, h.so * (BmHinh.giua(BmHinh.phan(ms, 150, h.dai - 340)) * 24 / 1024), h.x, h.y);
                }
                break;
            case BmHieu.THEM: {                                      // anh sang chuyen luot: luot tu nguoi truoc sang nguoi sau
                hn b = KhungBan.nguoi(h.so);
                if (n != null && b != null) {
                    for (int i = 5; i >= 0; i--) {
                        int q = BmHinh.phan(ms - i * 22, 0, h.dai - 110);
                        if (q > 0 && q < 1024) {
                            int s = BmHinh.giua(q), cong = 4 * (s * (1024 - s) >> 10);
                            int x = n.aw + BmHinh.chia((b.aw - n.aw) * s), y = n.ax - 6 + BmHinh.chia((b.ax - n.ax) * s);
                            x += (c.cx - (n.aw + b.aw) / 2) * -cong / 4096;       // vong ra ngoai mep ban
                            y += (c.cy - (n.ax + b.ax) / 2) * -cong / 4096;
                            BmHinh.ve(g, BmBang.DOM + h.mau * 3 + (i == 0 ? 2 : i < 3 ? 1 : 0), x, y);
                        }
                    }
                }
                break;
            }
            case BmHieu.KHOA:
                if (n != null) {
                    int roi = BmHinh.phan(ms, 0, 260), y = n.ax - 26 - (1024 - BmHinh.bat(roi)) * 60 / 1024;
                    int x = n.aw + (ms > 330 && ms < 520 ? VeBan.sin((ms - 330) * 6) * 3 / 1024 : 0);
                    int gon = BmHinh.giua(BmHinh.phan(ms, 560, 200)), q = 256 - 96 * gon / 1024 / 16 * 16;      // khoa xong thi thu nho xuong nguc: khong che mat nguoi choi
                    if (ms > h.dai - 160) {
                        q = nac((h.dai - ms) * 640 / 160);
                    }
                    BmHinh.phong(g, BmBang.KHOA + (ms < 280 ? 0 : ms < 330 ? 1 : 2), x, y + 13 * gon / 1024, q);
                }
                break;
            case BmHieu.CONG: {
                int bay = BmHinh.phan(ms, 0, 380), s = BmHinh.giua(bay);
                int xx = n == null ? c.cx : n.aw, yy = n == null ? c.cy : n.ax - 30;
                int x = h.x + BmHinh.chia((xx - h.x) * s), y = h.y + BmHinh.chia((yy - h.y) * s) - 26 * 4 * (s * (1024 - s) >> 10) / 1024;
                int q = ms < 380 ? 256 : ms < 580 ? 256 + VeBan.sin((ms - 380) * 180 / 200) / 16 / 16 * 16 : ms > h.dai - 160 ? nac((h.dai - ms) * 1024 / 160) : 256;
                BmHinh.cong(g, h.so, x, y, q);
                break;
            }
            case BmHieu.HO:
                if (n != null) {                                     // bung to roi thu ve dung cho cua nhan "HO!"
                    int k = choCua(h.ghe), x = c.hqx[k], y = c.hqy[k];
                    int q = ms < 260 ? BmHinh.bat(BmHinh.phan(ms, 0, 260)) * 3 / 2 : ms < 900 ? 1536 : 1536 - (ms - 900) * 640 / (h.dai - 900);
                    int cao = 1 + (c.hd ? 15 * q / 1024 : 15);       // luon nam gon duoi mep tren man
                    if (y < cao) {
                        y = cao;
                    }
                    for (int i = 0; i < 8 && ms < 620; i++) {
                        int r = 14 + BmHinh.ra(BmHinh.phan(ms, 60, 560)) * 34 / 1024, a = i * 45 + 20;
                        BmHinh.ve(g, BmBang.SAO + (ms < 350 ? 2 : 1), x + VeBan.cos(a) * r / 1024 * 5 / 4, y + VeBan.sin(a) * r / 1024);
                    }
                    BmHinh.phong(g, BmBang.NHO, x, y, nac(q));
                }
                break;
            case BmHieu.QUEN:
                if (n != null) {
                    boolean canh = h.ghe == v.toi && c.ban == 3;
                    the(g, h.chu, KhungBan.giua(canh ? c.hqx[2] + 4 : n.aw, main.a.L.a(h.chu) / 2 + 12), canh ? c.hqy[2] : n.ax - 62 < 14 ? 14 : n.ax - 62, 0xDB3A3A);
                }
                break;
            case BmHieu.CHU:
                the(g, h.chu, c.cx, c.cy - c.vy - 12 - (p > 800 ? (p - 800) / 30 : 0), h.mau);
                break;
            default:
        }
    }

    /** the chu nho bo tron, luon nam gon trong man */
    static void the(Graphics g, String s, int x, int y, int mau) {
        int w = main.a.L.a(s) + 18;
        x = KhungBan.giua(x, w / 2 + 2);
        VeBan.nut(g, x - w / 2, y - 9, w, 18, mau, s, true);
    }

    private static void bui(Graphics g, BmHieu h, int p) {
        int s = BmHinh.ra(p);
        for (int i = 0; i < 12; i++) {
            int a = i * 30 + h.so, r = 24 + (18 + (i * 7) % 17) * s / 1024;
            int x = h.x + VeBan.cos(a) * r / 1024, y = h.y + VeBan.sin(a) * r / 1024 * 5 / 4 + p * p / 1024 * 8 / 1024;
            if (i % 3 == 0) {
                BmHinh.ve(g, BmBang.SAO + (p < 450 ? 2 : p < 750 ? 1 : 0), x, y);
            } else if (p < 850) {
                BmHinh.ve(g, BmBang.CHAM + (p < 500 ? 0 : 1), x, y);
            }
        }
        if (p < 350) {
            BmHinh.ve(g, BmBang.DOM + h.mau * 3 + 2, h.x, h.y);
        }
    }

    // ------------------------------------------------------------------ nut HO, chon mau

    private static void nutHo(Graphics g, BmVan v, BmCho c, long t) {
        if (!hienHo(v, t)) {
            return;
        }
        int q = nac(BmHinh.bat(BmHinh.phan(t, v.hoTu, 260)));
        if (q == 256) {
            q = 256 + nhip(t, 620) * 32 / 1024 / 8 * 8;
        }
        if (t > v.hoTu + 120) {
            BmHinh.phong(g, BmBang.DOM + 14, c.hoX, c.hoY, c.hoR < 25 ? 800 : 1152);      // quang sang phia sau, 1 co duy nhat cho nhe
        }
        boolean giu = VeBan.giu(c.hoX - c.hoR, c.hoY - c.hoR, 2 * c.hoR, 2 * c.hoR);
        BmHinh.phong(g, BmBang.NUTH + (c.hoR < 25 ? 1 : 0), c.hoX, c.hoY + (giu ? 2 : 0), giu ? 240 : q);
        if (v.nutHo == 2) {                                         // vong den dem gio
            int tong = v.giayHo * 1000, n = 20;
            int con = (int) (v.hoHet - t);
            int sang = con <= 0 ? 0 : con * n / tong + 1;
            for (int i = 0; i < n; i++) {
                int a = i * 360 / n - 90, r = c.hoR + 6;
                BmHinh.ve(g, BmBang.CHAM + (i >= n - sang ? 0 : 1), c.hoX + VeBan.cos(a) * r / 1024, c.hoY + VeBan.sin(a) * r / 1024);
            }
        }
    }

    /** tam cua canh hoa chon mau k (0 tren, 1 phai, 2 duoi, 3 trai) */
    static int canhX(BmCho c, int k) {
        return c.cx + (k == 1 ? 46 : k == 3 ? -46 : 0);
    }

    static int canhY(BmCho c, int k) {
        return c.cy + (k == 2 ? 38 : k == 0 ? -38 : 0);
    }

    /** la Doi mau bay tu tay vao giua hoa: vi tri luc t */
    static int hoaX(BmVan v, BmCho c, BmLaTay l, long t) {
        return l.x1 + BmHinh.chia((c.cx - l.x1) * BmHinh.ra(BmHinh.phan(t, v.mauMo, 230)));
    }

    static int hoaY(BmVan v, BmCho c, BmLaTay l, long t) {
        return l.y1 + BmHinh.chia((c.cy - l.y1) * BmHinh.ra(BmHinh.phan(t, v.mauMo, 230)));
    }

    /** la Doi mau o giua, 4 canh hoa no ra quanh no */
    private static void hoaChon(Graphics g, BmVan v, BmCho c, long t) {
        BmLaTay l = v.timTay(v.laMau);
        if (l != null) {
            int x = hoaX(v, c, l, t), y = hoaY(v, c, l, t);
            BmHinh.ve(g, BmBang.QUANG + 1, x, y);
            BmHinh.la(g, l.la, x, y);
        }
        for (int k = 0; k < 4; k++) {
            int p = BmHinh.phan(t, v.mauMo + 90 + k * 45, 240);
            if (p <= 0) {
                continue;
            }
            int s = BmHinh.bat(p);
            int x = c.cx + (canhX(c, k) - c.cx) * s / 1024, y = c.cy + (canhY(c, k) - c.cy) * s / 1024;
            boolean giu = VeBan.giu(canhX(c, k) - 26, canhY(c, k) - 26, 52, 52);
            BmHinh.phong(g, BmBang.CANH + k, x, y, giu ? 232 : p < 1024 ? nac(s) : 256 + nhip(t + 1200 - k * 300, 1200) * 16 / 1024 / 8 * 8);
        }
        the(g, "Ch\u1ecdn m\u00e0u", c.hoaChuX, c.hoaChu, 0x3A2A86);
    }

    /** hoa khep: canh da chon chui vao chong bai, cac canh kia thu nho */
    private static void hoaKhep(Graphics g, BmHieu h, BmCho c, int p) {
        for (int k = 0; k < 4; k++) {
            int s = BmHinh.giua(p), x = canhX(c, k), y = canhY(c, k);
            if (k == h.so) {
                BmHinh.phong(g, BmBang.CANH + k, x + BmHinh.chia((c.boX - x) * s), y + BmHinh.chia((c.boY - y) * s), nac(1100 - s * 7 / 10));
            } else if (p < 700 && c.hd) {
                s = 1024 - p * 1024 / 700;
                BmHinh.phong(g, BmBang.CANH + k, c.cx + (x - c.cx) * s / 1024, c.cy + (y - c.cy) * s / 1024, nac(s));
            }
        }
    }
}
