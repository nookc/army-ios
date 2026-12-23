import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** To 3 Cay: phan ve rieng (la bai dang nan, dong chip cua hu, chong chip cuoc, ruy bang). La bai, the ten, nhan, so... dung chung PkVe. Khong doi trang thai gi */
final class T3Ve {
    private T3Ve() {
    }

    /** la bai co 'co' dang nan: mat up cuon dan tu mep duoi len, lo dan mat bai ; p 0 (con up) .. 1024 (mo het) */
    static void nan(Graphics g, int x, int y, int co, int la, int p) {
        if (p <= 0) {
            PkVe.up(g, x, y, co);
            return;
        }
        PkVe.la(g, x, y, co, la);
        if (p >= 1024) {
            return;
        }
        int w = T3Cho.LR[co], h = T3Cho.LC[co], con = h - (h + 6) * p / 1024;       // con = phan con up
        if (con > 0) {
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            g.clipRect(x - 2, y - 2, w + 6, con + 2);
            PkVe.up(g, x, y, co);
            g.setClip(cx, cy, cw, ch);
        }
        Image a = VeBan.anh("t3_cuon");
        if (a != null) {
            int k = p * 5 / 1024;                   // cuon cang nhieu ong cang day: 4 co, moi co 1 hang cao 19
            PkVe.ba(g, a, (k > 3 ? 3 : k) * 19, 19, 5, 8, 5, x - 1, y + con - 9, w + 2);
        } else {
            g.setColor(0xE8E4F2);
            g.fillRoundRect(x - 1, y + con - 4, w + 2, 6, 6, 6);
        }
    }

    /** hao quang vang quanh la bai cua minh luc nan ra bai dep ; muc m 0 (mo) .. 5 (sang) */
    static void hao(Graphics g, int x, int y, int co, int m) {
        Image a = co == 3 ? VeBan.anh("t3_sang") : null;
        if (a != null) {
            g.drawRegion(a, m * 72, 0, 72, 90, 0, x - 9, y - 9, 0);
        } else if (m > 2) {
            PkVe.sang(g, x, y, co);
        }
    }

    // ------------------------------------------------------------------ chip

    /** 9 chong cua dong chip o hu: lech so voi tam (day) ; thu tu ve tu sau ra truoc */
    private static final int[] DX = {0, -14, 14, -27, 27, -7, 7, -20, 20}, DY = {0, -1, -1, -4, -4, -7, -7, -9, -9}, SAU = {7, 8, 5, 6, 3, 4, 1, 2, 0};
    /** chip thu i nam o chong nao: day dan tu giua ra, cao dan len -> hu lon thi dong chip lon len ma chip cu khong doi cho */
    private static final int[] XEP = {0, 1, 2, 5, 6, 0, 1, 2, 3, 4, 0, 5, 6, 7, 8, 1, 2, 0, 3, 4, 5, 6, 7, 8, 1, 2, 0, 5, 6, 0};

    /** hu co 'hu' chip tren tong so chip cua ca ban 'tong' -> ve may chip (4..30) */
    static int soChip(int hu, long tong) {
        if (hu <= 0) {
            return 0;
        }
        long r = tong <= 0 ? 0 : (long) hu * 10000 / tong;
        int n = 3 + 27 * PkNen.can((int) (r > 10000 ? 10000 : r)) / 100;
        return n > XEP.length ? XEP.length : n;
    }

    /** dong n chip, day o (x, y) ; nay = chip tren cung nay len may diem (chip moi vua roi vao) */
    static void dong(Graphics g, int x, int y, int n, int nay) {
        for (int s = 0; s < SAU.length; s++) {
            int c = SAU[s], cao = 0;
            for (int i = 0; i < n && i < XEP.length; i++) {
                if (XEP[i] == c) {
                    PkVe.chip(g, x + DX[c], y + DY[c] - cao * 3 - (i >= n - 3 ? nay : 0), PkVe.bam(i * 7 + 3, i, 5));
                    cao++;
                }
            }
        }
    }

    /** chong chip cho so tien v tren so chip ban dau 'von' cua 1 nguoi: 1..6 chip, to dan thi cao dan */
    static void chong(Graphics g, int x, int y, int v, int von) {
        if (v <= 0) {
            return;
        }
        int n = von <= 0 ? 1 : 1 + (int) (((long) v * 5 + von - 1) / von);
        if (n > 6) {
            n = 6;
        }
        for (int i = 0; i < n; i++) {
            PkVe.chip(g, x, y - i * 3, i == 5 ? 4 : i % 4);
        }
    }

    // ------------------------------------------------------------------ ruy bang

    /** hang chu trong t3_ten: 0 Sap, 1 Lieng, 2 Anh, 3..12 = 9..0 diem, 13 Thang */
    static final int THANG = 13;

    static int hang(String ten) {
        if (ten.startsWith("S\u00e1p")) {
            return 0;
        }
        if (ten.startsWith("Li\u00eang")) {
            return 1;
        }
        if (ten.startsWith("\u1ea2nh")) {
            return 2;
        }
        int d = ten.length() > 0 ? ten.charAt(0) - '0' : -1;
        return d >= 0 && d <= 9 ? 12 - d : THANG;
    }

    /** dai ruy bang rong w (tam x, dinh y) + chu hang k, hoac 'chu' neu khac null ; vach sang quet qua moi 2.6 giay, d = ms tu luc hien */
    static void ruy(Graphics g, int x, int y, int w, int k, String chu, long d) {
        Image a = VeBan.anh("pk_ruy"), t = VeBan.anh("t3_ten");
        if (a == null || t == null) {
            return;
        }
        int l = x - w / 2, r = x + w / 2;
        for (int i = l + 26; i < r - 26; i += 8) {
            g.drawRegion(a, 26, 0, r - 26 - i < 8 ? r - 26 - i : 8, 28, 0, i, y, 0);
        }
        g.drawRegion(a, 0, 0, 26, 28, 0, l, y, 0);
        g.drawRegion(a, 0, 0, 26, 28, 2, r - 26, y, 0);
        int c = w - 36 < 140 ? w - 36 : 140, cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
        if (c > 0 && chu != null) {                 // dai dang no ra: chu bi cat theo dai
            g.clipRect(x - c / 2, y, c, 24);
            PkVe.chu(g, chu, x, y + 4, 2);
            g.setClip(cx, cy, cw, ch);
        } else if (c > 0) {
            g.drawRegion(t, 70 - c / 2, k * 21, c, 21, 0, x - c / 2, y + 2, 0);
        }
        Image q = VeBan.anh("pk_loe");
        int s = (int) ((d + 2000) % 2600);
        if (q != null && d > 500 && s < 700) {
            g.clipRect(l + 8, y, r - l - 16, 20);
            g.drawImage(q, l - 34 + (w + 34) * s / 700, y - 28, 0);
            g.setClip(cx, cy, cw, ch);
        }
    }
}
