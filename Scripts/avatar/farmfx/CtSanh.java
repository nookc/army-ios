import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Chien Truong Sinh Ton - sanh cho: ten, thanh tich, nut Tim tran, bang xep hang */
final class CtSanh {
    private CtSanh() {
    }

    /** ten che do, x = giua */
    static void tieuDe(Graphics g, boolean hep, int x, int y) {
        if (hep) {
            CtHinh.goc(g, "tieude_n", 0, 77, x - 102, y);
        } else {
            CtHinh.goc(g, "tieude", 0, 98, x - 130, y);
        }
    }

    // ---- cho cua cot nut (cho CtVe2 biet dung nguoi o dau)
    private static boolean nho(CtBo b) {
        return b.nho || b.h < 230;
    }

    private static int rong(CtBo b) {
        return b.doc ? b.w - 20 : Math.min(290, Math.max(190, b.w * 46 / 100));
    }

    /** cao cua ca cot nut */
    private static int cao(CtBo b, boolean doiBat) {
        return nho(b) ? (doiBat ? 26 : 0) + 88 : (doiBat ? 35 : 0) + 112;
    }

    private static int dinhDoc(CtBo b, boolean doiBat) {
        return b.h - b.leD - cao(b, doiBat) - (b.cham ? 8 : 22);
    }

    /** be ngang phan con trong cho nguoi dung */
    static int khuW(CtBo b) {
        return b.doc ? b.w : b.w - Math.max(b.leP, 6) - rong(b) - b.leT;
    }

    static int giuaX(CtBo b) {
        return b.doc ? b.w / 2 : b.leT + khuW(b) / 2;
    }

    /** chan hai nguoi (ban may Java) ; man 176 x 220 choi don: 0 */
    static int chanY(CtBo b, boolean hai, boolean doiBat) {
        if (!b.doc) {
            return b.h * 62 / 100;
        }
        int y = dinhDoc(b, doiBat) - 34;
        return boTieuDe(b, hai, doiBat) || y - 58 > duoiTieuDe(b) ? y : 0;
    }

    /** chan hai nguoi (may ve 3D): ngay tren cot nut (man doc), sat day man (man ngang) ; chua 24 diem cho ten */
    static int chan3(CtBo b, boolean doiBat) {
        return b.doc ? dinhDoc(b, doiBat) - 34 : b.h - 38;
    }

    /** man be: khong du cho ca ten khu lan hai nguoi -> bo ten khu */
    private static boolean boTieuDe(CtBo b, boolean hai, boolean doiBat) {
        return b.doc ? hai && dinhDoc(b, doiBat) - 92 < duoiTieuDe(b) : cao(b, doiBat) + 85 + (b.cham ? 0 : 14) > b.h;
    }

    private static int duoiTieuDe(CtBo b) {
        return b.nho ? 80 : b.w < 264 ? 131 : 152;
    }

    static void ve(Graphics g, CtGame o, CtBo b, CtNv toi, CtNv ban, long nay, float dt) {
        int w = rong(b), x = b.doc ? 10 : b.w - Math.max(b.leP, 6) - w;
        if (o.hangMo || o.banMo) {
            if (o.hangMo) {
                hang(g, o, b, nay);
            } else {
                banBe(g, o, b, nay);
            }
            if (o.coMoi()) {
                loiMoi(g, o, b);
            }
            return;
        }
        boolean hai = o.kieu == 1 || o.coDoi, bo = boTieuDe(b, hai, o.doiBat);
        float an = o.xem.an();                                       // app: dang ngam ky nhan vat -> tung mon truot ra khoi man (chu khong lam mo dan duoc)
        if (CtVe3.co() && b.cham) {
            muiTen(g, o, o.xem.goiY(dt, !o.coMoi()), nay);
        }
        hai(g, o, b, toi, ban, hai, an > .02f, nay);
        if (an < 1) {
            int lx = b.doc ? 0 : (int) (an * (b.w - x + 10)), ly = b.doc ? (int) (an * (b.h - dinhDoc(b, o.doiBat) + 10)) : 0;
            bang(g, o, b, hai, bo, x, w, lx, ly, nay);
            int len = -(int) (an * 60);
            g.translate(0, len);
            if (CtVe3.co()) {
                CtHinh.giua(g, "nho", CtAm.bat ? 1 : 2, 28, b.aX, b.aY);
            }
            if (b.cham) {
                CtHinh.giua(g, "nho", 6, 28, b.tX, b.tY);
            }
            if (o.coDoi && b.cham) {
                CtHinh.giua(g, "nhom", 0, 28, b.chatX(0), b.chatY(0));
            }
            g.translate(0, -len);
        } else if (!b.cham) {
            CtHinh.chu(g, "4 6 xoay, 2 8 gần xa, 5 xong", b.w / 2, b.h - 14, 2, 1);
        }
        if (nay - o.baoT < 3500 && o.bao != null && nay >= o.baoT) {
            CtHud.thanh(g, o.bao, b.doc || an > .5f ? b.w / 2 : Math.max(CtHinh.rong(o.bao, 0) / 2 + 16, (x - b.leT) / 2 + b.leT), b.h / 3, 0);
        }
        CtHinh.giua(g, "nho", 0, 28, b.xX, b.xY);
        if (o.coMoi()) {
            loiMoi(g, o, b);
        }
    }

    private static final String[] BAN_TT = {"Đồng đội đang vào...", "", "Đồng đội chưa sẵn sàng", "Đồng đội đang trong trận", "Đồng đội mất mạng"}, TK = {"Trận", "Top 1", "Hạ gục", "Boss", "Hạng"}, tkChu = new String[5];
    private static int[] tkCu;

    /** ten che do + cot nut + thanh tich, lech (lx, ly) diem luc dang truot ra / vao */
    private static void bang(Graphics g, CtGame o, CtBo b, boolean hai, boolean bo, int x, int w, int lx, int ly, long nay) {
        boolean nho = nho(b);
        int cCon = nho ? 22 : 28, cTo = nho ? 28 : 36, cHang = nho ? 22 : 28, cSo = nho ? 30 : 34, khe = nho ? 4 : 7, cao = cao(b, o.doiBat), y;
        g.translate(lx, ly);
        if (b.doc) {
            if (!bo) {                                               // man doc: ten che do lui len tren, bang nut lui xuong duoi
                g.translate(0, -2 * ly);
                tieuDe(g, b.w < 264, b.w / 2 - (b.nho ? 12 : 0), b.nho ? 2 : 54);
                g.translate(0, 2 * ly);
            }
            y = dinhDoc(b, o.doiBat);
            CtHinh.mo(g, 0, y - 8, b.w, b.h - y + 8, 0x90101820);
        } else {
            boolean tn = b.hep || b.h < 262;
            int ct = bo ? 0 : tn ? 77 : 98;
            y = Math.max(2, (b.h - ct - khe - cao - (b.cham ? 0 : 14)) / 2);
            if (bo) {
                y = Math.max(y, 34);                                 // chua cho nut X
            } else {
                tieuDe(g, tn, tn ? Math.min(x + w / 2, b.w - b.leP - 104) : Math.min(x + w / 2, b.w - 132), y);
                y += ct + khe;
            }
        }
        if (o.doiBat) {                                              // Don | Doi 2
            int n = w / 2;
            nutNua(g, o.r4, x, y, n, cCon, "Đơn", !hai, o.bam(o.r4));
            nutNua(g, o.r5, x + n, y, w - n, cCon, "Đội 2", hai, o.bam(o.r5));
            y += cCon + khe;
        }
        boolean tim = nay - o.timT < 3000, duoi = o.coDoi && !o.laChu;
        String chu = o.bat == 0 ? "Đang tạm đóng" : tim ? "Đang vào khu chờ..." : duoi ? o.toiSan ? "Bỏ sẵn sàng" : "Sẵn sàng" : o.coDoi && o.banTT != 1 ? BAN_TT[o.banTT < 0 || o.banTT > 4 ? 0 : o.banTT] : "Tìm trận";
        CtHud.nutChu(g, o.r1, x, y, w, cTo, chu, o.bat != 0 && !tim && (duoi ? !o.toiSan : !o.coDoi || o.banTT == 1), o.bam(o.r1));
        if (tim) {                                                   // vach chay
            int q = (int) (nay / 6 % (w + 60)) - 60;
            g.setClip(x + 1, y + 1, w - 2, cTo - 2);
            g.setColor(0xFFB23E);
            g.fillRect(x + q, y + cTo - 3, 60, 2);
            g.setClip(0, 0, b.w, b.h);
        }
        y += cTo + khe;
        if (o.coDoi) {
            int n = (w - 6) / 2;
            CtHud.nutChu(g, o.r2, x, y, n, cHang, b.w < 200 ? "Xếp hạng" : "Bảng xếp hạng", false, o.bam(o.r2));
            CtHud.nutChu(g, o.r6, x + n + 6, y, w - n - 6, cHang, "Rời đội", false, o.bam(o.r6));
        } else {
            CtHud.nutChu(g, o.r2, x, y, w, cHang, "Bảng xếp hạng", false, o.bam(o.r2));
        }
        y += cHang + khe;
        int[] k = o.tk;
        if (k != tkCu) {                                             // so chi doi khi may chu gui lai: khung hinh nao cung doi ra chu la rac
            for (int i = 0; i < 5; i++) {
                tkChu[i] = i < 4 ? CtGame.so(k[i]) : k[4] > 0 ? String.valueOf(k[4]) : "-";
            }
            tkCu = k;
        }
        int m = 5, bw = w / m;
        if (!b.doc) {
            CtHinh.mo(g, x, y, w, cSo, 0x90101820);
        }
        for (int i = 0; i < m; i++) {
            CtHinh.chu(g, tkChu[i], x + bw * i + bw / 2, y + 2, 2, i == 1 ? 3 : 0);
            CtHinh.chu(g, i == 2 && b.w < 200 ? "Hạ" : TK[i], x + bw * i + bw / 2, y + (nho ? 16 : 19), 2, 1);
        }
        if (!b.cham) {
            String s = o.moiUid >= 0 ? "5 vào đội, phím phải: để sau" : duoi ? "5 sẵn sàng, # rời đội" : hai ? o.coDoi ? "5 tìm trận, # rời đội" : "5 tìm trận, 4 6 đơn / đội, # mời bạn" : CtVe3.co() ? "5 tìm trận, 4 6 đơn / đội, 2 ngắm, 0 xếp hạng" : "5 tìm trận, 4 6 đơn / đội, 0 xếp hạng";
            CtHinh.chu(g, s, b.w / 2, b.h - 14, 2, 1);
        }
        g.translate(-lx, -ly);
        g.setClip(0, 0, b.w, b.h);
    }

    /** nut nua trai / nua phai cua cap Don | Doi 2 */
    private static void nutNua(Graphics g, int[] r, int x, int y, int w, int h, String s, boolean on, boolean bam) {
        r[0] = x;
        r[1] = y;
        r[2] = w;
        r[3] = h;
        bam = CtGame.inst != null && CtGame.inst.bam(r);
        CtHinh.mo(g, x, y, w, h, on ? 0xD0453216 : bam ? 0xC0404C54 : 0x90101820);
        g.setColor(on ? 0xFFB23E : 0x5A6872);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, s, x + w / 2, y + h / 2 - 7, 2, on ? 2 : 0);
    }

    /** hai cho dung o sanh: ten, san sang ; cho trong thi nut cong de moi ban */
    private static void hai(Graphics g, CtGame o, CtBo b, CtNv toi, CtNv ban, boolean hai, boolean ngam, long nay) {
        int[] X = o.cho(0), Y = o.cho(1);
        if (X[0] > -9000 && toi != null) {
            int y = Math.min(b.h - 20, Y[0] + 5);
            if (hai && !ngam) {
                ten(g, b, toi.ten, X[0], b.hep && o.coDoi ? y - 19 : y, !o.coDoi ? 0 : o.laChu ? 1 : o.toiSan ? 1 : 2, o.coDoi && !o.laChu ? 1 : 0);
            }
            CtHud.bong(g, toi, X[0], Y[0] - o.caoNguoi() - (o.coDoi && ban != null && ban.noi != null && nay - ban.noiT < 5200 ? 30 : 0), b, nay);
        }
        if (!hai || X[1] < -9000) {
            return;
        }
        int y = Math.min(b.h - 20, Y[1] + 5);
        if (o.coDoi) {
            if (!ngam) {
                ten(g, b, ban == null ? "" : ban.ten, X[1], y, o.banTT == 1 ? 1 : 2, o.laChu ? 1 : 0);
            }
            if (ban != null) {
                CtHud.bong(g, ban, X[1], Y[1] - o.caoNguoi(), b, nay);
            }
            return;
        }
        if (ngam) {
            return;
        }
        int c = b.nho || b.hep || b.h < 230 ? 40 : 64, yy = Y[1] - o.caoNguoi() * 55 / 100;
        o.r3[0] = X[1] - c / 2 - 4;
        o.r3[1] = yy - c / 2 - 4;
        o.r3[2] = o.r3[3] = c + 8;
        CtHinh.giua(g, c == 40 ? "them_n" : "them", o.bam(o.r3) ? 1 : 0, c, X[1], yy);
        CtHinh.chu(g, "Mời bạn", X[1], yy + c / 2 + 3, 2, 0);
    }

    /** hai mui ten cong hai ben chan: nhan vat xoay duoc. Hinh tu tinh 1 lan (net x4, ben trai tren, ben phai duoi), co MR x MC diem luc 1 m = 128 diem */
    private static Image mui;
    private static final int MR = 56, MC = 40, MX = 35, MY = 12;

    private static void muiTen(Graphics g, CtGame o, float dam, long nay) {
        int[] X = o.cho(0), Y = o.cho(1);
        if (dam <= 0 || X[0] < -9000) {
            if (CtXem.biet) {
                mui = null;
            }
            return;
        }
        if (mui == null) {
            mui = hinhMui();
        }
        int q = Math.max(8, Math.min(200, (int) (o.xem.s * .5f))), a = (int) (dam * (205 + 45 * Math.sin(nay * .0034))) / 14 * 14;
        for (int i = 0; i < 2 && a > 0; i++) {
            g.setStrokeStyle(0x47000000 | Math.min(254, a) << 16 | q);
            g.drawRegion(mui, 0, i * MC * 4, MR * 4, MC * 4, 0, X[0] + (i == 0 ? -(MX + MR) * q / 64 : MX * q / 64), Y[0] + 2 - MY * q / 64, 0);
        }
    }

    /** lam san hinh luc man nap con che */
    static void napMui() {
        if (mui == null && !CtXem.biet) {
            mui = hinhMui();
        }
    }

    /** cung elip 84 x 26 diem quanh chan, thuon dan ve duoi, dau mui ten chu V ; trang nga, vien toi mo de doc duoc tren co lan tren cat */
    private static Image hinhMui() {
        int w = MR * 4, h = MC * 4, n = 30;
        float[] d = new float[w * h];
        for (int i = 0; i < d.length; i++) {
            d[i] = 99;
        }
        float px = 0, py = 0;
        for (int i = 0; i <= n; i++) {
            double t = 1.15 - 1.36 * i / n;
            float x = (84 * (float) Math.cos(t) - MX) * 4, y = (26 * (float) Math.sin(t) + MY) * 4;
            if (i > 0) {
                net(d, w, h, px, py, x, y, .5f + 3.4f * i / n);
            }
            px = x;
            py = y;
        }
        net(d, w, h, px, py, px + 26, py + 20, 3.8f);
        net(d, w, h, px, py, px - 11, py + 31, 3.8f);
        int[] p = new int[w * h * 2];
        for (int i = 0; i < d.length; i++) {
            float a = Math.max(0, Math.min(1, .5f - d[i])), v = Math.max(0, 1 - Math.max(0, d[i]) / 9), t = .42f * v * v * (1 - a), r = (a + t) * Math.min(1, (i % w) / 70f);      // duoi mui ten mo dan
            if (r > .004f) {
                int c = (int) (255 * a / (a + t)), m = (int) (255 * r) << 24 | c << 16 | c * 248 / 255 << 8 | c * 228 / 255;
                p[w * h + i] = m;
                p[i / w * w + w - 1 - i % w] = m;                   // ban trai = soi guong
            }
        }
        return Image.createRGBImage(p, w, h * 2, true);
    }

    /** khoang cach toi doan (ax ay)-(bx by) day 2 r, ghi vao d neu gan hon */
    private static void net(float[] d, int w, int h, float ax, float ay, float bx, float by, float r) {
        float ux = bx - ax, uy = by - ay, l = Math.max(1e-4f, ux * ux + uy * uy);
        for (int y = Math.max(0, (int) (Math.min(ay, by) - 14)); y < h && y < Math.max(ay, by) + 14; y++) {
            for (int x = Math.max(0, (int) (Math.min(ax, bx) - 14)); x < w && x < Math.max(ax, bx) + 14; x++) {
                float vx = x + .5f - ax, vy = y + .5f - ay, t = Math.max(0, Math.min(1, (vx * ux + vy * uy) / l));
                vx -= ux * t;
                vy -= uy * t;
                float k = (float) Math.sqrt(vx * vx + vy * vy) - r;
                if (k < d[y * w + x]) {
                    d[y * w + x] = k;
                }
            }
        }
    }

    /** ten duoi chan + dau tich xanh (tt 1) / cham cam (2) / khong (0) */
    private static void ten(Graphics g, CtBo b, String s, int x, int y, int tt, int id) {
        s = CtHinh.gon(s, 0, 92);
        int w = CtHinh.rong(s, 0) + (tt == 0 ? 14 : 30), l = CtLoa.dangNoi(id) ? 14 : 0, x0 = Math.max(b.leT + 2 + l, x - w / 2);
        CtHinh.mo(g, x0 - l, y, w + l, 18, 0x98101820);
        if (l > 0) {
            CtLoa.veBieuTuong(g, id, x0 - l + 4, y + 3);
        }
        CtHinh.chu(g, s, x0 + 7, y + 2, 0, tt == 1 ? 4 : 0);
        if (tt != 0) {
            CtHinh.giua(g, "dau2", tt == 1 ? 3 : 4, 16, x0 + w - 11, y + 9);
        }
    }

    private static void loiMoi(Graphics g, CtGame o, CtBo b) {
        int w = Math.min(240, b.w - 20), h = 84, x = (b.w - w) / 2, y = (b.h - h) / 2;
        CtHinh.mo(g, 0, 0, b.w, b.h, 0x80080C10);
        CtHinh.mo(g, x, y, w, h, 0xF0182026);
        g.setColor(0xE8A63A);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, CtHinh.gon(o.moiTen, 0, w - 20), x + w / 2, y + 9, 2, 2);
        CtHinh.chu(g, "mời bạn vào đội", x + w / 2, y + 26, 2, 0);
        CtHud.nutChu(g, o.m1, x + 10, y + h - 38, w / 2 - 14, 28, "Vào đội", true, o.bam(o.m1));
        CtHud.nutChu(g, o.m2, x + w / 2 + 4, y + h - 38, w / 2 - 14, 28, "Để sau", false, o.bam(o.m2));
    }

    /** bang ban be: dong dau tien nam o banY, cao banH, moi dong BAN_CAO */
    static final int BAN_CAO = 34;
    static int banY, banH;

    private static void banBe(Graphics g, CtGame o, CtBo b, long nay) {
        int w = Math.min(340, b.w - 12), h = b.h - (b.doc ? 70 : 10) - b.leD, x = (b.w - w) / 2, y = b.doc ? 44 : 5, n = o.bId.length;
        CtHinh.mo(g, 0, 0, b.w, b.h, 0x70080C10);
        CtHinh.mo(g, x, y, w, h, 0xE0141C22);
        g.setColor(0x5A6872);
        g.drawRect(x, y, w - 1, h - 1);
        int bw = (w - 60) * 60 / 100;
        CtHud.nutChu(g, o.r1, x + 6, y + 6, bw, 28, b.cham ? "Nhập tên" : "0 Nhập tên", true, o.bam(o.r1));
        CtHud.nutChu(g, o.r2, x + 12 + bw, y + 6, w - 60 - bw, 28, "Làm mới", false, o.bam(o.r2));
        CtHinh.giua(g, "nho", 0, 28, x + w - 20, y + 20);
        o.hX = x + w - 20;
        o.hY = y + 20;
        CtHinh.chu(g, "Bạn bè đang online", x + 12, y + 39, 0, 1);
        banY = y + 54;
        banH = h - 60;
        o.banMax = Math.max(0, n * BAN_CAO - banH);
        o.banCuon = o.banCuon < 0 ? 0 : o.banCuon > o.banMax ? o.banMax : o.banCuon;
        g.setClip(x + 2, banY, w - 4, banH);
        String[] tt = {"Mời", "App cũ", "Trong trận", "Có đội"};
        for (int i = 0; i < n; i++) {
            int yy = banY + i * BAN_CAO - o.banCuon;
            if (yy < banY - BAN_CAO || yy > banY + banH) {
                continue;
            }
            boolean chon = !b.cham && i == o.banChon, duoc = o.bTT[i] == 0, da = duoc && nay - o.bMoi[i] < 6000 && o.bMoi[i] > 0;
            CtHinh.mo(g, x + 6, yy + 1, w - 12, BAN_CAO - 3, chon ? 0xA0704A16 : 0x50405060);
            CtHinh.chu(g, CtHinh.gon(o.bTen[i], 0, w - 110), x + 14, yy + 8, 0, 0);
            if (duoc && !da) {
                CtHinh.mo(g, x + w - 74, yy + 4, 62, BAN_CAO - 9, 0xF0E8962A);
                CtHinh.chu(g, tt[0], x + w - 43, yy + 9, 2, 0);
            } else {
                CtHinh.chu(g, da ? "Đã mời" : tt[o.bTT[i] & 3], x + w - 43, yy + 10, 2, da ? 2 : 1);
            }
        }
        g.setClip(0, 0, b.w, b.h);
        if (n == 0) {
            CtHinh.chu(g, o.banCo ? "Chưa có bạn nào online" : "Đang tải...", x + w / 2, banY + 24, 2, 0);
        }
        if (nay - o.baoT < 3500 && o.bao != null && nay >= o.baoT) {
            CtHud.thanh(g, o.bao, b.w / 2, y + h - 26, 0);
        }
    }

    private static void hang(Graphics g, CtGame o, CtBo b, long nay) {
        int w = Math.min(340, b.w - 12), h = b.h - (b.doc ? 70 : 10) - b.leD, x = (b.w - w) / 2, y = b.doc ? 44 : 5, n = o.hangTen.length;
        CtHinh.mo(g, 0, 0, b.w, b.h, 0x70080C10);
        CtHinh.mo(g, x, y, w, h, 0xE0141C22);
        g.setColor(0x5A6872);
        g.drawRect(x, y, w - 1, h - 1);
        int bw = (w - 60) / 2;
        CtHud.nutChu(g, o.r1, x + 6, y + 6, bw, 24, "Tổng", o.hangKieu == 0, o.bam(o.r1));
        CtHud.nutChu(g, o.r2, x + 12 + bw, y + 6, bw, 24, "Tuần này", o.hangKieu == 1, o.bam(o.r2));
        o.r3[2] = 0;
        CtHinh.giua(g, "nho", 0, 28, x + w - 20, y + 18);
        o.hX = x + w - 20;
        o.hY = y + 18;
        CtHinh.chu(g, "Top 1", x + w - 78, y + 34, 1, 1);
        CtHinh.chu(g, "Hạ gục", x + w - 14, y + 34, 1, 1);
        int y0 = y + 50, cao = h - 50 - 28, dong = 19;
        o.hangMax = Math.max(0, n * dong - cao);
        o.hangCuon = o.hangCuon < 0 ? 0 : o.hangCuon > o.hangMax ? o.hangMax : o.hangCuon;
        g.setClip(x + 2, y0, w - 4, cao);
        for (int i = 0; i < n; i++) {
            int yy = y0 + i * dong - o.hangCuon;
            if (yy < y0 - dong || yy > y0 + cao) {
                continue;
            }
            boolean toi = o.hangId[i] == o.toiId();
            if (toi || i % 2 == 0) {
                CtHinh.mo(g, x + 6, yy, w - 12, dong - 1, toi ? 0xA0704A16 : 0x50405060);
            }
            CtHinh.chu(g, String.valueOf(i + 1), x + 28, yy + 1, 1, i < 3 ? 3 : 1);
            CtHinh.chu(g, CtHinh.gon(o.hangTen[i], 0, w - 128 - CtHinh.rong(String.valueOf(o.hangA[i]), 0)), x + 38, yy + 1, 0, 0);
            CtHinh.chu(g, String.valueOf(o.hangA[i]), x + w - 82, yy + 1, 1, 3);
            CtHinh.chu(g, String.valueOf(o.hangB[i]), x + w - 18, yy + 1, 1, 0);
        }
        g.setClip(0, 0, b.w, b.h);
        if (n == 0) {
            CtHinh.chu(g, o.hangCo ? "Chưa có ai" : "Đang tải...", x + w / 2, y0 + 20, 2, 0);
        }
        if (o.hangCo) {
            int[] k = o.hangToi;
            CtHinh.chu(g, "Bạn: " + (k[0] > 0 ? "hạng " + k[0] + ", " : "") + k[1] + " lần Top 1, " + k[2] + " hạ gục", x + w / 2, y + h - 21, 2, 2);
        }
    }
}
