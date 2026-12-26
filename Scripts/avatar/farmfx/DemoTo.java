import javax.microedition.lcdui.Graphics;

/**
 * Ban 74 (quan tri 26/12 17:07 gui anh khung Nang cap: "sao cho demo nay canh j no bi lech tren dau v ta"): KHUNG XEM THU TO cho cua hang / nang cap.
 * Canh, hao quang, toc moi rong 110 - 150 diem, cao 80 - 90 diem; khung xem thu goc chi 60 x 52 diem o goc trai cua so -> canh bi cat nua ben trai, ngon canh de len
 * luoi mon, dai chu "Lan N: xit..." che nua tren -> nhin nhu canh nam tren dau.
 *  - Man doc: nguoi xem thu dung giua khoang trong duoi 3 - 4 dong chu.
 *  - Man ngang: 1 bang rieng sat ben trai cua so (man 16:9 cho con hep: app HD thu ca nguoi lan canh vua bang).
 *  - Cho cu trong cua so ve hinh cua mon dang chon. Dai chu + nut Huy nam o goc duoi ben trai cua so, ngang nut Mua (TuDong.veNang).
 *  - Dang chon thu cung / thu cuoi: ve chinh con thu, chay du 4 tu the.
 *  - May nho khong du cho (cua so kin man hinh): ve nhu cu.
 */
public final class DemoTo {

    private DemoTo() {
    }

    /** khung hinh vua ve co dung khung to khong (TuDong.veNang doc de doi cho dai chu) */
    static boolean co;
    /** mep duoi cua so theo toa do dang dich (dat dai chu) */
    static int yDay;

    private static final int VIEN = 0x3F86C4, TRANG = 0xFFFFFF, NEN = 0xE4F4FD, NEN2 = 0xD3EBF9, SAN = 0xB4DBF2;
    /** cho can de thay tron canh to: ngang x doc (diem), tinh tu chan len */
    private static final int RONG = 122, CAO = 90;

    static boolean ve(hn c, Graphics g, int x, int y, boolean b) {
        co = false;
        if (c == null) {
            return false;
        }
        int s = gy.Y, tx = g.getTranslateX(), ty = g.getTranslateY();
        int trai = dp.q - 9 * s, day = dp.b + dp.d;                       // cua so tren man hinh
        int chu = dp.f * dp.e + (dp.B == null ? 0 : dp.B.size()) * dp.t;     // het dong chu mo ta
        int y0 = Math.max(y + 8 * s, chu + 6 * s), y1 = day - ty - 44 * s;
        int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
        ld l = mon();
        int q = Math.min(256, 256 * (y1 - y0 - 21 * s) / (CAO * s));
        if (q >= (thuDuoc() ? 170 : 245)) {
            int w = dp.c - 15 * s, x0 = -s;
            if (y1 - y0 > 190 * s) {
                y0 = y1 - 190 * s;
            }
            g.setClip(x0, y0, w, y1 - y0);
            o(g, x0, y0, w, y1 - y0, s, 0xBFE0F3, NEN2);
            hinh(c, l, g, x0 + w / 2, y1 - 18 * s, b, s, thuDuoc() ? q : 256);
        } else {
            int w = Math.min(152 * s, trai - 7 * s);
            q = 256;
            if (w < 96 * s) {
                q = 256 * (w - 8 * s) / (RONG * s);
                if (q < 140 || !thuDuoc()) {
                    return false;
                }
            }
            int h = Math.min(day - dp.b - 6 * s, (q < 256 ? 60 + CAO * q / 256 : 150) * s), x0 = trai - 3 * s - w - tx;
            y1 = day - 3 * s - ty;
            y0 = y1 - h;
            g.setClip(x0, y0, w, h);
            o(g, x0, y0, w, h, s, VIEN, TRANG);
            o(g, x0 + 3 * s, y0 + 3 * s, w - 6 * s, h - 6 * s, s, NEN2, NEN);
            g.setClip(x0 + 3 * s, y0 + 3 * s, w - 6 * s, h - 6 * s);
            hinh(c, l, g, x0 + w / 2, y1 - 26 * s, b, s, q);
        }
        g.setClip(cx, cy, cw, ch);
        g.setColor(0xE8F6FD);                                               // che tam giac + bau duc cua khung goc
        g.fillRect(x - 28 * s, y - 47 * s, 56 * s, 54 * s);
        if (l != null) {
            o(g, x - 24 * s, y - 45 * s, 48 * s, 48 * s, s, 0x86C6EC, 0xBFE4F8);
            KeyTap.veO(l, g, x, y - 21 * s, 3);
        }
        yDay = day - ty;
        co = true;
        return true;
    }

    private static void o(Graphics g, int x, int y, int w, int h, int s, int vien, int nen) {
        g.setColor(vien);
        g.fillRoundRect(x, y, w, h, 12 * s, 12 * s);
        g.setColor(nen);
        g.fillRoundRect(x + s, y + s, w - 2 * s, h - 2 * s, 11 * s, 11 * s);
    }

    /** nguoi mac thu mon dang chon, hoac chinh con thu dang chon ; q < 256: thu nho q / 256 quanh chan (bo ve HD) */
    private static void hinh(hn c, ld l, Graphics g, int x, int y, boolean b, int s, int q) {
        int r = 44 * q / 256 * s, r2 = 36 * q / 256 * s;
        g.setColor(SAN);
        g.fillArc(x - r, y - r / 4, 2 * r, r / 2, 0, 360);                  // san dung
        g.setColor(NEN);
        g.fillArc(x - r2, y - r2 * 2 / 9, 2 * r2, r2 * 4 / 9, 0, 360);
        try {
            if (q < 256) {
                g.setStrokeStyle(0x52000000 | x & 0xFFFFFF);
                g.setStrokeStyle(0x53000000 | y & 0xFFFFFF);
                g.setStrokeStyle(0x51000000 | q);
            }
            if (l instanceof fa && l.j == -1 && l.g != -1) {
                thu((fa) l, g, x, y);
            } else {
                c.a(g, x, y, b);
            }
        } finally {
            if (q < 256) {
                g.setStrokeStyle(0x51000000);
            }
        }
    }

    /** thu cung, thu cuoi: 4 nhip buoc (tu the 0, 1) roi 3 nhip dung (2, 3), nhanh cham nhu ngoai map (gr) */
    private static void thu(fa p, Graphics g, int x, int y) {
        int n = main.a.l / (9 - 3 * HdDi.capThu(p.a)) % 14, t = n < 8 ? n & 1 : 2 + (n & 1);
        g.drawImage(ir.r, x, y - 1, 3);
        p.a(g, t, x, y, 0);
    }

    private static int nho = -1;

    /** bo ve HD phong / thu quanh 1 diem duoc (man tu 2 diem anh / diem tro len) */
    private static boolean thuDuoc() {
        if (nho < 0) {
            String t = null;
            try {
                t = System.getProperty("j2n.hdk");
            } catch (Throwable e) {
            }
            nho = t != null && t.length() == 1 && t.charAt(0) >= '2' && t.charAt(0) <= '9' ? 1 : 0;
        }
        return nho == 1;
    }

    /** mon dang chon trong luoi cua hang ; null = khong ro (cho cu de trong) */
    private static ld mon() {
        try {
            Object m = dp.b().h[dp.g].elementAt(dp.j);
            if (m instanceof jx) {
                jx j = (jx) m;
                ld l = j.f;
                return l.g == -1 ? fx.a(j.g) : l;
            }
        } catch (Throwable e) {
        }
        return null;
    }
}
