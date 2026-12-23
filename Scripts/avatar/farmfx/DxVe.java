import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Dua Xe - ve 1 khung hinh cua cuoc dua. Chi doc trang thai ; moi chuyen dong tinh tu dong ho nen ve xen giua bao nhieu khung cung khop */
final class DxVe {
    static final int[] TROI = {0x0D0B2E, 0x1F8FE0, 0xF08A3A, 0x4A8FD8, 0x173F24, 0x1C0A1C, 0xFF9ED2, 0x5A3A7A, 0x4FB4EE, 0x080420};
    static final int[] DAT = {0x1C1838, 0xCFA55E, 0xB97A30, 0xAAC4E2, 0x2F6420, 0x160C14, 0x6CC060, 0x566432, 0x4C8426, 0x0E0830};
    /** so khung cua vat chay ngang duong, theo canh */
    private static final int[] KHUNG_QUA = {4, 2, 4, 4, 2, 4, 4, 4, 2, 3};
    /** so khung cua xe chay cham, theo canh: 2 lac da buoc di, 7 xich lo co nguoi dap, 9 tau phut lua */
    private static final int[] KHUNG_XE = {1, 1, 4, 1, 1, 1, 1, 4, 1, 3};
    /** tam banh xe cham (diem, tinh tu duoi xe): ve banh dang quay de len banh dung yen trong hinh */
    private static final int[][] BANH_XE = {{15, 50}, {14, 29, 56}, {}, {14, 29, 56}, {12, 28, 55}, {14, 29, 56}, {14, 29, 56}, {}, {12, 30, 53}, {}};
    private static final int[] MAU_VO = {0xFF7A1A, 0xC98A45, 0xF5402F, 0xA8713C, 0x8F96A3, 0xC3C9D2};
    static final int[] MAU_XE = {0xE8252F, 0x2F7BEA, 0xFFC81F, 0x39A84A, 0x9B3FE0};

    // vi tri hien cua 5 xe (chi luong ve dung): mui xe x, duong chan y, do cao z (1/256 diem), nghieng 0..4
    static final int[] px = new int[5], py = new int[5], pz = new int[5], ng = new int[5];
    static long camX;
    /** mui xe minh (camX = nhip chay: xe minh nhich len / tut lai quanh do) */
    private static long muiX;
    static int buoc, le;
    /** duong da cuon may diem (nguyen) ; * 256: cho lop nen xa luot min */
    static int cuon, cuon256;
    /** may quay dang lui lai bao nhieu (diem * 256) va luc tinh: loc theo dong ho nen dung sung lai cung khong giat 10 diem trong 1 khung */
    private static int nhich;
    private static long nhichLuc;

    private DxVe() {
    }

    static int bam(int a, int b) {
        int h = a * 0x9E3779B1 ^ b * 0x85EBCA6B;
        h ^= h >>> 15;
        h *= 0xC2B2AE35;
        return (h ^ h >>> 13) & 0x7FFFFFFF;
    }

    /** tinh vi tri moi thu cho luc nay */
    private static void chup(DxBo b, DxDua d, long nay) {
        synchronized (d) {
            d.tien(nay);
            buoc = d.buoc(nay);
            le = d.le(nay);
            DxMoPhong m = d.toi.mp;
            // may quay lui lai mot chut khi xe minh chay nhanh (nitro: chua cho cho duoi lua), nhich len khi cham: CA duong, vat can, xe khac cung doi -> cho va cham
            // tren man luon dung cho that
            int lua = m.nitroT > 0 || m.day > 0 ? b.w >= 400 ? 24 : b.w >= 320 || b.doc && b.w >= 260 ? 16 : 8 : 0;
            int dich0 = (int) ((long) m.v * 12 * 256 / DxMoPhong.V0) - 12 * 256 + lua * 256;
            muiX = d.toi.hienX(buoc, le, nay);
            camX = muiX - d.toi.hienLech(buoc, le, nay);
            if (m.veUs != 0) {                          // ve dich roi: may quay dung lai o vach dich cho thay moi nguoi ve
                long dich = d.duong.dai + 9L * DxMoPhong.M;
                if (camX > dich) {
                    camX = dich;
                }
                dich0 = 0;
            }
            int lui = b.w < 320 ? -3 * 256 : -10 * 256;
            dich0 = dich0 < lui ? lui : dich0 > (lua + 5) * 256 ? (lua + 5) * 256 : dich0;
            long dt = nay - nhichLuc;
            nhichLuc = nay;
            nhich = dt < 0 || dt > 600 ? dich0 : nhich + (int) ((dich0 - nhich) * dt / (dt + 150));
            cuon256 = b.cot(camX) - nhich;
            cuon = cuon256 >> 8;
            for (int i = 0; i < 5; i++) {
                DxXe x = d.xe[i];
                if (x != null) {
                    int y = x.hienY(buoc, le, nay);
                    px[i] = (b.mui << 8) + b.cot(x.hienX(buoc, le, nay)) - cuon256 + b.xien(y);
                    py[i] = b.doc(y);
                    pz[i] = x.hienZ(buoc, le, nay);
                    int v = x.mp.vy, u = x.mp.vl;
                    ng[i] = v < -88 ? 0 : v < -30 ? 1 : v > 88 ? 4 : v > 30 ? 3 : x.mp.choang > 0 || u < -5000 || x.mp.dangPhanh() ? 3
                            : x.mp.nitroT > 0 || x.mp.day > 0 || u > 5000 ? 1 : 2;
                }
            }
            DxLua.nhip(b, d, nay);
        }
    }

    static void ve(Graphics g, DxBo b, DxDua d, XeBan ban, long nay) {
        if (d.toi == null) {
            return;
        }
        DxHinh.canhVe(d.the);
        chup(b, d, nay);
        int rx = 0, ry = 0;
        long rung = nay - d.rungLuc;
        if (rung >= 0 && rung < 380) {
            int a = (int) (380 - rung) * d.rungCo / 380;
            rx = VeBan.sin((int) (rung * 9 % 360)) * a / 1024;
            ry = VeBan.cos((int) (rung * 13 % 360)) * a / 1024;
            g.translate(rx, ry);
        }
        nen(g, b, cuon256, nay);
        ven(g, b, cuon);
        moc(g, b, d);
        phang(g, b, d, nay);
        // xe theo dung chieu sau (lan duoi de len lan tren) nen thay ro mat moi nguoi ; vat can CON O TRUOC mui xe minh ve sau cung: khong xe nao che duoc
        int t = d.toi.ghe;
        DxXeVe.xepTen(b, d, nay);
        DxXeVe.sang(g, b, d, nay);
        for (int l = 0; l < 5; l++) {
            vat(g, b, d, l, false, nay);
            for (int k = 0; k < 6; k++) {
                int i = k < 5 ? k : t;
                if (d.xe[i] != null && d.xe[i].toi == (k == 5) && lan(i, b) == l) {
                    if (k == 5) {
                        DxXeVe.ten(g, d, true);
                    }
                    DxHieu.bui(g, b, d.xe[i], nay);
                    DxXeVe.ve(g, b, d.xe[i], px[i], py[i], pz[i], ng[i], nay);
                }
            }
        }
        for (int l = 0; l < 5; l++) {
            vat(g, b, d, l, true, nay);
        }
        DxHieu.ve(g, b, d, nay);
        truoc(g, b, cuon);
        if (rx != 0 || ry != 0) {
            g.translate(-rx, -ry);
        }
        DxXeVe.ten(g, d, false);
        DxHud.ve(g, b, d, ban, nay);
    }

    private static int lan(int i, DxBo b) {
        int l = (py[i] - b.doc(0) + DxBo.LAN * 128) / (DxBo.LAN * 256);
        return l < 0 ? 0 : l > 4 ? 4 : l;
    }

    // ------------------------------------------------------------------ canh nen

    /** c256 = duong da cuon bao nhieu diem * 256 */
    static void nen(Graphics g, DxBo b, int c256, long nay) {
        int c = DxHinh.so(), w = b.w, cuon = c256 >> 8;
        Image m = DxHinh.xa;
        int ho = m == null ? b.tren : b.tren - 2 - m.getHeight();           // phan troi phia tren hinh nen xa (man doc) ; +- 8 diem cho luc rung
        if (ho > -8) {
            g.setColor(TROI[c]);
            g.fillRect(-8, -8, w + 16, ho + 12);
            if (m != null && (c == 0 || c == 9)) {      // troi dem, man doc: 24 hang tren cung cua hinh xa chi co sao tren nen phang -> xep tiep len tren, khoi co vach ngang noi het sao
                int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
                for (int k = 1; ho - k * 24 > -32; k++) {
                    g.setClip(-8, ho - k * 24, w + 16, 24);
                    DxHinh.lapMin(g, m, c256 / 16 + (20 + k * 113) * 256, ho - k * 24, w);
                }
                g.setClip(cx, cy, cw, ch);
            }
        }
        if (m != null) {
            DxHinh.lapMin(g, m, c256 / 16 + 20 * 256, b.tren - 2 - m.getHeight(), w);
        }
        m = DxHinh.troi;
        if (m != null) {
            int y = b.tren > 130 ? b.tren - 78 : b.tren * 36 / 100;
            DxHinh.min(g, m, w * 70 * 256 / 100 - c256 / 90 - m.getWidth() * 128, y - m.getHeight() / 2);
        }
        m = DxHinh.gan;
        if (m != null) {
            int y = b.tren + 2 - m.getHeight(), lech = c256 / 10 * 3 + 60 * 256;
            DxHinh.lapMin(g, m, lech, y, w);
            for (int k = 0; DxHinh.tan != null && y - 28 - k * 28 > -44 && y > 0; k++) {
                DxHinh.lapMin(g, DxHinh.tan, lech + k * 61 * 256, y - 28 - k * 28, w);       // rung, man doc: vom la phu kin phia tren
            }
        }
        int y = b.duoi + 20;
        m = DxHinh.dat;
        if (m == null) {
            g.setColor(DAT[c]);
            g.fillRect(-8, y, w + 16, b.h - y + 24);
        } else {                                        // co, dat phia duoi: man doc xep nhieu hang, hang chan lat nguoc cho lien mach ; canh co co (rung, co do, dong que) xep xuoi so le: nam, ngon co khong moc nguoc
            int hm = m.getHeight(), wm = m.getWidth();
            boolean co = c == 4 || c == 7 || c == 8;
            for (int k = 0; y < b.h + 8; k++, y += hm) {
                for (int x = DxHinh.dauLap(co ? cuon + k * 47 : cuon, wm); x < w + 8; x += wm) {
                    if (co || (k & 1) == 0) {
                        DxHinh.anh(g, m, x, y, 0);
                    } else {
                        DxHinh.vung(g, m, 0, 0, wm, hm, 1, x, y, 0);
                    }
                }
            }
        }
        m = DxHinh.duong;
        if (m == null) {
            return;
        }
        if (b.duoi - b.tren == 5 * DxBo.LAN) {
            DxHinh.lap(g, m, cuon, b.tren - 14, w);
            return;
        }
        // phong cho man doc: duong rong hon 5 lan -> mep tren + than lap lai + mep duoi, noi nhau dung vach lan
        int hm = m.getHeight(), Y = b.tren - 14, con = b.duoi - b.tren + hm - 110;
        doan(g, m, 0, 102, Y, w);
        Y += 102;
        con -= 102;
        while (con > hm - 36) {
            doan(g, m, 36, 66, Y, w);
            Y += 66;
            con -= 66;
        }
        doan(g, m, hm - con, con, Y, w);
    }

    private static void doan(Graphics g, Image m, int tu, int cao, int y, int w) {
        for (int x = 0; x < w; x += m.getWidth()) {
            DxHinh.vung(g, m, 0, tu, m.getWidth(), cao, 0, x, y, 0);
        }
    }

    /** cay coi, nha cua sat le duong phia tren: luot qua cung toc do mat duong */
    static void ven(Graphics g, DxBo b, int cuon) {
        Image[] v = DxHinh.ven;
        if (v.length == 0) {
            return;
        }
        int buoc = 88, tu = (cuon - 70) / buoc - 1, den = (cuon + b.w) / buoc + 1;
        for (int i = tu; i <= den; i++) {
            if (i % 7 != 3) {
                DxHinh.anh(g, v[loaiVen(i, v.length)], i * buoc + (bam(i, 11) >> 8) % 40 - cuon, b.tren - 3, 36);
            }
        }
    }

    /** hinh ven duong o cho i: hai cho ke nhau khong bao gio cung mot hinh (cho le chon khac ca hai cho chan ben canh) */
    private static int loaiVen(int i, int n) {
        int k = bam(i >> 1, 11) % n;
        if ((i & 1) == 0 || n < 3) {
            return (k + (i & 1)) % n;
        }
        int q = bam((i >> 1) + 1, 11) % n, r = bam(i, 29) % n;
        while (r == k || r == q) {
            r = (r + 1) % n;
        }
        return r;
    }

    /** bui cay, hang rao phia truoc (duoi mat duong), luot nhanh hon mot chut */
    static void truoc(Graphics g, DxBo b, int cuon) {
        Image[] v = DxHinh.truoc;
        if (v.length == 0) {
            return;
        }
        int c = cuon * 9 / 8, buoc = 132, day = b.duoi + 36;
        if (day > b.h + 10) {
            day = b.h + 10;
        }
        for (int i = (c - 80) / buoc - 1; i <= (c + b.w) / buoc + 1; i++) {
            int h = bam(i, 23);
            if (h % 5 != 0) {
                DxHinh.anh(g, v[(h >> 4) % v.length], i * buoc + (h >> 9) % 60 - c, day, 36);
            }
        }
    }

    /** tam cong cach dau tren cua vach */
    static final int CONG = 61;

    /** vach + cong xuat phat, vach + cong dich */
    static void moc(Graphics g, DxBo b, DxDua d) {
        for (int k = 0; k < 2; k++) {
            int x = b.ngang(k == 0 ? 0 : (long) d.duong.dai, cuon) >> 8;
            if (x < -110 || x > b.w + 110) {
                continue;
            }
            vach(g, b, x);
            Image m = k == 0 ? DxHinh.cong2 : DxHinh.cong;
            if (m != null && b.tren > 72) {             // chan trai cua cong dung o dau tren cua vach
                DxHinh.anh(g, m, x + CONG + (b.xien(-600) >> 8), b.tren + 2, 33);
            }
        }
    }

    /** vach ke o co, xien theo huong nhin */
    static void vach(Graphics g, DxBo b, int x) {
        if (DxHinh.vach == null) {
            return;
        }
        for (int j = 0; j < 22; j++) {
            DxHinh.vung(g, DxHinh.vach, 0, j * 5, 18, 5, 0, x + (b.xien(j * 5 * DxMoPhong.LAN / DxBo.LAN - 400) >> 8), b.tren + j * 5, 0);
        }
    }

    // ------------------------------------------------------------------ vat tren duong

    /** vat nam bep: vung bun, dau, mui ten + bong cac vat */
    private static void phang(Graphics g, DxBo b, DxDua d, long nay) {
        DxMoPhong m = d.duong;
        long tu = camX - 40L * DxMoPhong.M, den = camX + 66L * DxMoPhong.M;
        for (int i = 0; i < m.soVat && m.oX[i] < den; i++) {
            int k = m.oK[i];
            if (m.oX[i] < tu || k != DxMoPhong.DAU && k != DxMoPhong.BUN && k != DxMoPhong.MUI_TEN) {
                continue;
            }
            Image im = DxHinh.vat[k];
            int x = b.ngang(m.oX[i], cuon) + b.xien(m.oL[i] * DxMoPhong.LAN) >> 8, y = b.tren + m.oL[i] * DxBo.LAN;
            if (im == null) {
                continue;
            }
            if (k == DxMoPhong.MUI_TEN) {
                DxHinh.khung(g, im, (int) (nay / 90 % 4), 19, x, y + 2, false);
            } else if (k == DxMoPhong.DAU) {
                DxHinh.anh(g, im, x, y + 4, 0);
            } else {
                int that = b.dai(m.oD[i]) + 6 - 32, giua = that < 7 ? 0 : (that + 7) / 14 * 14;      // vien bun theo nhip 14 diem: noi khong lech
                x -= (giua - that) / 2;
                int a = x + 16;
                DxHinh.vung(g, im, 0, 0, 16, 19, 0, x, y + 2, 0);
                while (giua > 0) {
                    int q = giua > 28 ? 28 : giua;
                    DxHinh.vung(g, im, 16, 0, q, 19, 0, a, y + 2, 0);
                    a += q;
                    giua -= q;
                }
                DxHinh.vung(g, im, im.getWidth() - 16, 0, 16, 19, 0, a, y + 2, 0);
            }
        }
    }

    /** vat dung o lan l ; phiaTruoc: chi vat con o truoc mui xe minh (ve de len xe nguoi khac) */
    private static void vat(Graphics g, DxBo b, DxDua d, int l, boolean phiaTruoc, long nay) {
        DxMoPhong m = d.duong;
        long tu = camX - 30L * DxMoPhong.M, den = camX + 66L * DxMoPhong.M, mui = muiX - DxMoPhong.M;
        int t = buoc < 0 ? 0 : buoc;
        for (int i = 0; i < m.soVat && m.oX[i] < den; i++) {
            int k = m.oK[i];
            if (m.oX[i] < tu || m.oX[i] > mui != phiaTruoc || k == DxMoPhong.DAU || k == DxMoPhong.BUN || k == DxMoPhong.MUI_TEN) {
                continue;
            }
            int y = m.oL[i] * DxMoPhong.LAN;
            if (k == DxMoPhong.QUA) {
                y = m.yQua(i, t);
                y += (m.yQua(i, t + 1) - y) * le / DxMoPhong.MS;
            }
            if ((y + 512) / DxMoPhong.LAN != l) {
                continue;
            }
            if (d.daMat[i] != 0 && k != DxMoPhong.QUA) {
                continue;                               // da bi dam bay / da an: DxHieu ve manh vo
            }
            Image im = DxHinh.vat[k];
            if (im == null) {
                continue;
            }
            int x = b.ngang(m.oX[i], cuon) + b.xien(y) >> 8, yy = b.doc(y) >> 8;
            if (k == DxMoPhong.BINH || k == DxMoPhong.BINH_CAO) {
                int nhun = VeBan.sin((int) (nay / 3 + i * 70) % 360) * 2 / 1024, cao = k == DxMoPhong.BINH_CAO ? 22 : 1;
                if (cao > 1) {
                    DxHinh.khung(g, DxHinh.bong, 6, 12, x - 22, yy - 5, false);
                }
                if (im.getWidth() > 30) {                   // binh treo cao: co canh vo (3 khung qua lai) - khong nham voi binh nam duoi dat cua lan ben tren
                    int f = (int) (nay / 85 + i) & 3;
                    DxHinh.khung(g, im, f == 3 ? 1 : f, 32, x - 14, yy - 31 - cao - nhun, false);
                } else {
                    DxHinh.khung(g, im, (int) (nay / 260 + i) & 1, 30, x - 4, yy - 29 - cao - nhun, false);
                }
            } else if (k == DxMoPhong.KHIEN) {
                DxHinh.anh(g, im, x - 4, yy - VeBan.sin((int) (nay / 4 % 360)) * 2 / 1024, 36);
            } else if (k == DxMoPhong.QUA) {
                int n = KHUNG_QUA[DxHinh.so()], h = im.getHeight() / n;
                int f = (int) (nay / 110 % n);
                if (n == 4 && m.huongQua(i, t) < 0) {
                    f = 3 - f;
                }
                DxHinh.khung(g, im, f, h, x - 2, yy - h + 2, false);
            } else {
                DxHinh.anh(g, im, x - 1, yy + 2, 36);
            }
        }
        Image im = DxHinh.vat[DxMoPhong.XE];
        if (im == null) {
            return;
        }
        int c = DxHinh.so(), n = im.getHeight() > 90 ? KHUNG_XE[c] : 1, cao = im.getHeight() / n;
        for (int j = 0; j < m.soDoan; j++) {
            if (m.tL[j] != l || m.tA[j] > den || m.tB[j] < tu) {
                continue;
            }
            for (int k = 0; k < m.soXe(j); k++) {
                long xx = m.xXe(j, k, t) + (long) m.tV[j] * le / DxMoPhong.MS;
                if (xx < tu || xx > den || xx > mui != phiaTruoc) {
                    continue;
                }
                int y = m.yXe(j, (int) xx), nhun = n == 4 ? 0 : (int) (nay / 130 + k & 1);
                int x = b.ngang(xx, cuon) + b.xien(y) >> 8, yy = (b.doc(y) >> 8) + 2 - nhun;
                DxHinh.khung(g, im, (int) ((nay / 110 + k * 3) % n), cao, x, yy - cao, false);
                for (int q = 0; q < BANH_XE[c].length; q++) {
                    DxHinh.khung(g, DxHinh.banh[0], 4 + (int) (nay / 40 + k & 1), 17, x + BANH_XE[c][q] - 8, yy - 18, false);
                }
            }
            for (int k = 0; k < m.soXe(j); k++) {               // tre vao / ra duong o le: lan trong dam bui (2 dau doan, cung 1 nhip)
                long vong = (long) m.soXe(j) * m.tG[j], u = m.xXe(j, k, t) - m.tA[j] + (long) m.tV[j] * le / DxMoPhong.MS;
                int pha = (int) (u < vong / 2 ? u : u - vong) + 3 * DxMoPhong.M;
                if (pha < 0 || pha > 8 * DxMoPhong.M) {
                    continue;
                }
                damBui(g, b, m.tA[j], m.yXe(j, m.tA[j]), pha, phiaTruoc == (m.tA[j] > mui));
                damBui(g, b, m.tA[j] + vong, m.yXe(j, m.tA[j]), pha, phiaTruoc == (m.tA[j] + vong > mui));
            }
        }
    }

    private static final int[] BUI_X = {4, 16, 30, 44, 12, 27, 40, 52}, BUI_Y = {9, 14, 10, 13, 24, 28, 25, 20};

    /** dam bui to phu kin 1 chiec xe tai: pha 0 .. 8 met */
    private static void damBui(Graphics g, DxBo b, long x, int y, int pha, boolean ve) {
        int X = b.ngang(x, cuon) + b.xien(y) >> 8, Y = b.doc(y) >> 8;
        if (!ve || DxHinh.bui == null || X < -70 || X > b.w + 20) {
            return;
        }
        for (int i = 0; i < 8; i++) {
            int f = (pha / (DxMoPhong.M / 16) - i % 3 * 7) * 6 / 114;
            if (f >= 0 && f < 6) {
                DxHinh.khung(g, DxHinh.bui, f, 22, X + BUI_X[i] - 11, Y - BUI_Y[i] - 11 - f, false);
            }
        }
    }

    static int mauVo(int loai) {
        return loai >= 0 && loai < MAU_VO.length ? MAU_VO[loai] : 0x9AA3AF;
    }
}
