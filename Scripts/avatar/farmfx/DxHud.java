import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Dua Xe - bang so tren man: thanh dua, thu hang, gio, toc do, nitro, quy thuong, nut, den xuat phat, dong bao */
final class DxHud {
    private DxHud() {
    }

    static void ve(Graphics g, DxBo b, DxDua d, XeBan ban, long nay) {
        if (d.kqN > 0) {
            int t = (int) (nay - d.kqLuc);
            if (t > 340) {
                DxBuc.ve(g, b, d, nay);
            }
            if (t < 680) {                                          // man keo khep lai roi mo ra
                int q = t < 340 ? t * (b.h / 2 + 2) / 340 : (680 - t) * (b.h / 2 + 2) / 340;
                g.setColor(0x10131C);
                g.fillRect(0, 0, b.w, q);
                g.fillRect(0, b.h - q, b.w, q + 24);
                g.setColor(0xFFC62E);
                g.fillRect(0, q, b.w, 2);
                g.fillRect(0, b.h - q - 2, b.w, 2);
            }
            return;
        }
        DxMoPhong m = d.toi.mp;
        int hien = (int) (nay - d.goc);                             // thanh dua truot xuong khi xuat phat (dem nguoc: nhuong cho cong xuat phat)
        if (hien > 0) {
            thanhDua(g, b, d, nay, hien < 260 ? (260 - hien) / 5 : 0);
        }
        // ---- thu hang + gio + quy
        int w = 78, x = b.w - b.phai - w, y = b.doc && b.hd ? 32 : 3;
        if (b.doc && !b.hd) {
            x = b.w - 74;
            w = 72;
        }
        VeBan.khung(g, x, y, w, 46, 7);
        int h = d.hangToi(nay);
        DxHinh.khung(g, DxHinh.hang, h - 1, 26, x + 4, y + 2, false);
        main.a.L.a(g, "/" + d.soXe, x + 24, y + 11, 0);
        int ms = m.veUs != 0 ? m.veUs / 1000 : nay < d.goc ? 0 : (int) (nay - d.goc);
        main.a.M.a(g, gio(ms, false), x + w - 5, y + 5, 1);
        main.a.Q.a(g, VeBan.gon((long) d.muc * d.soXe) + " xu", x + w / 2, y + 33, 2);
        // ---- toc do + nitro
        int nx = b.hX, ny = b.hY;
        nitro(g, m, nx, ny, nay);
        int kmh = (int) ((long) (m.v + m.vl) * DxMoPhong.GIAY * 36 / 10 / DxMoPhong.M);
        String s = String.valueOf(kmh);
        if (b.h > 200) {
            VeBan.khung(g, b.w / 2 - 35, ny - 17, 72, 17, 7);
            main.a.L.a(g, s, b.w / 2 + 2, ny - 16, 1);
            main.a.M.a(g, "km/h", b.w / 2 + 5, ny - 15, 0);
        }
        if (KhungBan.dangChoi()) {                                   // dang mo menu / hop thoai / bang luat / o chat: nhuong cho nut Chon / Dong / Chat
            nut(g, b, ban, nay);
        }
        den(g, b, d, nay);
        // ---- dong bao
        int yb = !b.doc ? 34 : b.hd ? 92 : b.h > 420 ? 72 : b.tren - 32;
        long im = nay - Math.max(d.nhanLuc, d.goc);
        if (im > 1200 && nay > d.goc) {
            pill(g, b, "M\u1ea1ng y\u1ebfu, \u0111ang n\u1ed1i l\u1ea1i" + "...".substring(0, (int) (nay / 350 % 4)), yb, (int) im - 1200);
        } else if (d.toi.hang > 0 && d.toi.veUs > 0 && nay - d.toi.vuiToi < -3400 && DxHinh.veHang != null) {        // minh vua ve dich: chu to bat len
            int t2 = 6000 - (int) (d.toi.vuiToi - nay), dy = t2 < 130 ? (130 - t2) / 3 : t2 < 230 ? (t2 - 130) * (230 - t2) / 420 : 0;
            DxHinh.khung(g, DxHinh.veHang, d.toi.hang - 1, 46, b.w / 2 - 66, (b.doc && b.h > 420 ? b.tren - 134 : Math.max(26, b.tren - 50)) - dy, false);     // tren canh nen: khong che xe dang lan qua vach
        } else if (d.bao != null && nay - d.baoLuc < 2600 && nay > d.goc) {
            pill(g, b, d.bao, yb, (int) (nay - d.baoLuc));
        } else if (m.veUs != 0 || d.hanMs != 0) {                    // co nguoi ve roi: ai con chay phai thay minh con bao nhieu giay (het gio la xep theo quang duong)
            int con = d.hanMs == 0 ? d.giayCho * 1000 : d.hanMs - (int) (nay - d.goc), giay = con <= 0 ? 0 : (con + 999) / 1000;
            pill(g, b, m.veUs != 0 && (d.hanMs == 0 || m.veUs / 1000 <= d.hanMs)
                    ? "V\u1ec1 \u0111\u00edch " + gio(m.veUs / 1000, true) + " - ch\u1edd m\u1ecdi ng\u01b0\u1eddi " + giay + "s"
                    : giay > 0 ? "C\u00f2n " + giay + "s \u0111\u1ec3 v\u1ec1 \u0111\u00edch" : "H\u1ebft gi\u1edd!", yb, 500);
        }
    }

    static void pill(Graphics g, DxBo b, String s, int y, int t) {
        int w = main.a.L.a(s) + 26, x = (b.w - w) / 2, dy = t < 180 ? (180 - t) / 12 : 0, m = b.w - b.phai - 82 - w;
        if (!b.doc && x > m) {                                      // man ngang hep: khong de len bang thu hang goc phai
            x = m < 2 ? 2 : m;
        }
        VeBan.khung(g, x, y - dy, w, 20, 10);
        main.a.L.a(g, s, x + w / 2, y + 2 - dy, 2);
    }

    /** chu vua o rong w: dai qua thi bot chu cuoi, them ".." */
    static String vua(cs f, String s, int w) {
        if (s == null || f.a(s) <= w) {
            return s;
        }
        int n = s.length() - 1;
        while (n > 1 && f.a(s.substring(0, n) + "..") > w) {
            n--;
        }
        return s.substring(0, n) + "..";
    }

    /** 1:05 hoac 1:05.32 */
    static String gio(int ms, boolean le) {
        int s = ms / 1000, p = s / 60, l = ms / 10 % 100;
        s %= 60;
        return p + ":" + (s < 10 ? "0" : "") + s + (le ? "." + (l < 10 ? "0" : "") + l : "");
    }

    /** cong xuat phat / dich dang o ngay sau thanh dua (man thap, man doc nho): thanh lui len tren cho thay chu tren cong. Tra ve so diem phai lui */
    private static int neCong(DxBo b, DxDua d, int x0, int x1, int y) {
        int r = 0;
        if (b.tren > 72 && y + 8 > b.tren - 71 && y - 8 < b.tren - 46) {
            for (int k = 0; k < 2; k++) {
                int c = (b.ngang(k == 0 ? 0 : (long) d.duong.dai, DxVe.cuon) + b.xien(-600) >> 8) + DxVe.CONG;          // giua tam bien cua cong
                r = Math.max(r, 2 * Math.min(x1 + 66 - c, c + (k == 0 ? 52 : 26) - x0));
            }
        }
        return Math.min(r, y + 22);
    }

    private static void thanhDua(Graphics g, DxBo b, DxDua d, long nay, int len) {
        int x = b.tX, w = b.tW - (b.doc ? 74 : 8), y = b.tY + 5;
        if (b.doc && b.hd) {
            x = b.trai + 2;
            w = b.w - b.phai - 90 - x;
            y = 46;
        } else if (b.doc) {
            x = 8;
            w = b.w - 16;
            y = 54;
        }
        y -= Math.max(len, neCong(b, d, x, x + w, y));
        if (y < -14) {
            return;
        }
        g.setColor(0x10182A);
        g.fillRoundRect(x - 2, y - 2, w + 4, 8, 8, 8);
        g.setColor(0xFFFFFF);
        g.drawRoundRect(x - 2, y - 2, w + 3, 7, 8, 8);
        long dai = d.duong.dai;
        int p = (int) (Math.min(d.toi.mp.x, dai) * w / dai);
        g.setColor(DxVe.MAU_XE[d.toi.ghe]);
        g.fillRoundRect(x, y, p < 4 ? 4 : p, 4, 4, 4);
        for (int i = 0; i < 4; i++) {                               // co o dich
            g.setColor((i & 1) == 0 ? 0xFFFFFF : 0x20242E);
            g.fillRect(x + w - 4, y - 5 + i * 3, 3, 3);
            g.setColor((i & 1) == 0 ? 0x20242E : 0xFFFFFF);
            g.fillRect(x + w - 1, y - 5 + i * 3, 3, 3);
        }
        for (int i = 0; i < 5; i++) {
            DxXe q = d.xe[i];
            if (q != null && !q.toi && DxHinh.cham != null) {
                if (q.roi && nay - q.roiLuc > 1500) {
                    continue;
                }
                DxHinh.khung(g, DxHinh.cham, i, 12, x + (int) (Math.min(q.mp.x, dai) * w / dai) - 6, y - 4, false);
            }
        }
        DxHinh.khung(g, DxHinh.chamL, d.toi.ghe, 22, x + p - 9, y - 17, false);
    }

    private static void nitro(Graphics g, DxMoPhong m, int x, int y, long nay) {
        Image t = DxHinh.thanh;
        if (t == null) {
            return;
        }
        if (m.nitroT > 0 && DxHinh.quang != null && (nay / 90 & 1) == 0) {
            DxHinh.anh(g, DxHinh.quang, x + 20, y + 9, 3);
        }
        DxHinh.khung(g, t, 0, 18, x, y, false);
        int n = m.nitro + (m.nitroT > 0 ? (m.nitroT > DxMoPhong.NITRO_DAI ? DxMoPhong.NITRO_DAI : m.nitroT) * 1000 / DxMoPhong.NITRO_DAI : 0);
        n = n > 3000 ? 3000 : n;
        int r = 5 + n / 1000 * 39 + n % 1000 * 36 / 1000;
        if (n > 0) {
            DxHinh.vung(g, t, 0, 18, r > 124 ? 124 : r, 18, 0, x, y, 0);
        }
    }

    static void nut(Graphics g, DxBo b, XeBan ban, long nay) {
        if (b.lai >= DxBo.L_CAN) {
            DxDua d = ban.cuoc();
            ban.can.ve(g, b, nay);
            chieu(g, b.nNhayX + b.nTron / 2, b.nNhayY + b.nTron / 2, false, ban.dangBam(XeBan.K_NHAY, nay), null, nay);
            chieu(g, b.nNitroX + b.nTron / 2, b.nNitroY + b.nTron / 2, true, ban.dangBam(XeBan.K_NITRO, nay), d == null || d.toi == null ? null : d.toi.mp, nay);
            return;
        }
        if (!b.cham || DxHinh.nut == null) {
            return;
        }
        mot(g, b, 0, b.nLenX, b.nLenY, b.nMuiTen, ban, XeBan.K_LEN, nay);
        mot(g, b, 1, b.nXuongX, b.nXuongY, b.nMuiTen, ban, XeBan.K_XUONG, nay);
        mot(g, b, 2, b.nNhayX, b.nNhayY, b.nTron, ban, XeBan.K_NHAY, nay);
        DxDua d = ban.cuoc();
        if (d != null && d.toi != null && d.toi.mp.nitro >= DxMoPhong.NITRO_1 && DxHinh.quang != null) {         // con binh: nut nitro phap phong sang
            int k = VeBan.sin((int) (nay / 3 % 360)) * 3 / 1024;
            DxHinh.anh(g, DxHinh.quang, b.nNitroX + b.nTron / 2 - k, b.nNitroY + b.nTron / 2, 3);
            DxHinh.anh(g, DxHinh.quang, b.nNitroX + b.nTron / 2 + k, b.nNitroY + b.nTron / 2 - k, 3);
        }
        mot(g, b, 3, b.nNitroX, b.nNitroY, b.nTron, ban, XeBan.K_NITRO, nay);
    }

    /** nut chieu (tam x, y): nhay, hoac nitro kem 3 nac binh ; het binh thi xam */
    static void chieu(Graphics g, int x, int y, boolean nitro, boolean bam, DxMoPhong m, long nay) {
        int binh = m == null ? 0 : m.nitro / DxMoPhong.NITRO_1;
        if (nitro && binh > 0 && DxHinh.quang != null) {             // con binh: phap phong sang
            int k = VeBan.sin((int) (nay / 3 % 360)) * 3 / 1024;
            DxHinh.anh(g, DxHinh.quang, x - k, y, 3);
            DxHinh.anh(g, DxHinh.quang, x + k, y - k, 3);
        }
        DxHinh.khung(g, DxHinh.chieu, !nitro ? bam ? 1 : 0 : binh == 0 && !bam ? 4 : bam ? 3 : 2, 68, x - 34, y - 34, false);
        if (nitro) {
            DxHinh.khung(g, DxHinh.nac, binh > 3 ? 3 : binh, 68, x - 34, y - 34, false);
        }
    }

    private static void mot(Graphics g, DxBo b, int k, int x, int y, int c, XeBan ban, int ma, long nay) {
        boolean bam = ban.dangBam(ma, nay);
        DxHinh.khung(g, DxHinh.nut, k + (bam ? 4 : 0), 52, x + c / 2 - 26, y + c / 2 - 26, false);
    }

    /** den xuat phat 3-2-1-DI! + huong dan */
    private static void den(Graphics g, DxBo b, DxDua d, long nay) {
        long t = d.goc - nay;
        if (t < -900) {
            return;
        }
        int k = t > 3000 ? 0 : t > 2000 ? 1 : t > 1000 ? 2 : t > 0 ? 3 : 4, yd = !b.doc ? 22 : b.tren > 180 ? b.tren - 122 : b.tren - 42;
        int mui4 = b.mui + (b.xien(4 * DxMoPhong.LAN) >> 8), xc = Math.max(b.w / 2, mui4 + 100), xd = b.w / 2;
        if (!b.doc && b.tren > 72) {
            xd = Math.max(xd, b.mui + DxVe.CONG + (b.xien(-600) >> 8) + 116);
        }
        if (k > 0 || b.tren > 180 || !b.doc) {
            DxHinh.khung(g, DxHinh.den, k, 34, xd - 46, yd, false);
        }
        if (k > 0 && DxHinh.soTo != null) {
            int q = (int) (k == 4 ? -t : 1000 - t % 1000), dy = q < 160 ? (160 - q) / 8 : 0;
            DxHinh.khung(g, DxHinh.soTo, k - 1, 54, xc - 38, b.tren + 26 - dy, false);
        } else if (k == 0) {
            String s = DxHinh.TEN[DxHinh.so()] + "  " + d.met + " m";
            boolean ao = b.coPhim, moi = d.moiLai;                    // ao = dang mo ban phim ao cua game (DxPhimAo ve mui ten, NHAY, NITRO len do)
            String[] c = b.cham || ao ? new String[]{b.lai == DxBo.L_CAN ? moi ? "C\u1ea7n tr\u00f2n: l\u00e1i, ti\u1ebfn, l\u00f9i" : "C\u1ea7n tr\u00f2n: \u0111\u1ed5i l\u00e0n"
                    : b.lai == DxBo.L_NHO || !moi ? "M\u0169i t\u00ean / vu\u1ed1t: \u0111\u1ed5i l\u00e0n" : "M\u0169i t\u00ean: \u0111\u1ed5i l\u00e0n, ti\u1ebfn, l\u00f9i", "Nh\u1ea3y: qua v\u1eadt th\u1ea5p",
                    "Nitro: b\u1ee9t t\u1ed1c", "Nitro"}
                    : new String[]{moi ? "2 / 8: \u0111\u1ed5i l\u00e0n, 4 / 6: l\u00f9i, ti\u1ebfn" : "2 / 8: \u0111\u1ed5i l\u00e0n", "5: nh\u1ea3y qua v\u1eadt th\u1ea5p",
                    moi ? "Ph\u00edm ph\u1ea3i: nitro b\u1ee9t t\u1ed1c" : "6: nitro b\u1ee9t t\u1ed1c", moi ? "Nitro" : "6"};
            c[3] = b.w >= 480 ? "B\u1ea5m " + c[3] + " \u0111\u00fang l\u00fac \u0111\u00e8n xanh: \u0111\u1ec1 pa!"                       // dai ngan theo be ngang: khong che ten o vach xuat phat
                    : "\u0110\u00e8n xanh" + (b.w < 320 ? ": b\u1ea5m " + c[3] + "!" : " b\u1ea5m " + c[3] + ": \u0111\u1ec1 pa");
            int w = main.a.L.a(s);
            for (int i = 0; i < 4; i++) {
                w = Math.max(w, main.a.M.a(c[i]));
            }
            w += 22;
            int x = Math.max(xc - w / 2, mui4 + 70), y = b.tren + 20;
            x = x + w > b.w - b.phai - 2 ? b.w - b.phai - 2 - w : x;
            VeBan.khung(g, x, y, w, 85, 9);
            main.a.L.a(g, s, x + w / 2, y + 5, 2);
            for (int i = 0; i < 4; i++) {
                main.a.M.a(g, c[i], x + w / 2, y + 22 + i * 15, 2);
            }
        }
    }
}
