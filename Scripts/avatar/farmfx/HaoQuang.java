import javax.microedition.lcdui.Graphics;

/**
 * Ban 38 - "cac mon hao quang chuyen dong" (quan tri lan 112). Hao quang (mon lop 3) cua game goc chi la 1 anh dung yen moi tu
 * the. Nay:
 *  - may ve HD: anh hao quang phap phong (co gian quanh tam), sang len / diu xuong theo nhip, 1 dai sang quet cheo qua moi 2,4
 *    giay (gfx.c draw_img_lac lac 3) - truoc ban 38 chi mon KHONG co khung (lop ld thuong) moi phap phong, mon co khung (fa, gan
 *    nhu moi hao quang) dung yen;
 *  - moi ban (ca do hoa Thuong, jar): 3 dom sao lap lanh quanh vien hao quang, moi dom sang len roi tat, cho moi lan sang mot khac.
 * May chu bat / tat (lenh 119 muc 40, byte thu 3 - TuDong). HdUi.vePhan goi.
 */
public final class HaoQuang {

    /** may chu bat (mac dinh bat) */
    static boolean bat = true;
    private static final int[] MAU = {0xFFFFFF, 0xFFF1A6, 0xBDF3FF, 0xFFC9F2};

    private HaoQuang() {
    }

    /**
     * mon dang ve la hao quang co khung (fa).
     * Ban 65: hao quang co KHUNG DONG rieng (may chu gui danh sach khung - hao quang lua SSS) da tu chuyen dong -> ve nguyen ban, khong them phap
     * phong / dai sang quet / sao (dai sang quet lam hao quang den bac thanh xam, mau khac thi nhat di).
     */
    static boolean la(ld p) {
        return bat && p != null && p.j == 3 && p instanceof fa && !AnhRong.coDong(((fa) p).g);
    }

    /** sau khi ve anh hao quang (fa.a(g, khung, x, y, lat)): dom sao lap lanh trong khung anh */
    static void sao(ld p, Graphics g, int a, int x, int y, int d) {
        try {
            fa m = (fa) p;
            if (m.g < 2000 || m.c == null || a < 0 || a >= m.c.length || m.d == null || m.e == null) {
                return;
            }
            f anh = fx.b(m.c[a]);
            if (anh == null || anh.d == -1 || anh.a == null) {
                return;
            }
            int w = anh.b, h = anh.c, Y = gy.Y;
            if (w < 12 || h < 12) {
                return;
            }
            int left = x + m.d[a] * Y - (d == gx.J ? ((m.d[a] * Y << 1) + w) : 0);
            int top = y + m.e[a] * Y;
            int cx = left + w / 2, cy = top + h / 2, rx = w * 42 / 100, ry = h * 42 / 100;
            long nay = System.currentTimeMillis();
            int goc0 = (m.g * 7 + (x >> 2)) & 63;
            int mau = MAU[(m.g * 3) & 3];
            int cu = g.getColor();
            int s = Y <= 0 ? 1 : Y;
            for (int i = 0; i < 3; i++) {
                int doi = 1100 + i * 170;                                       // ms 1 doi sao
                long t = nay + i * 397L + (m.g & 0xff) * 13L + x * 7L;
                int tuoi = (int) (t % doi);
                int lan = (int) (t / doi);
                if (tuoi > doi * 7 / 10) {
                    continue;                                                   // nghi giua 2 lan sang
                }
                int goc = (goc0 + VaoKhu.bam(lan, i + m.g) % 64) & 63;
                int r = 820 + VaoKhu.bam(lan + 11, i) % 200;                    // gan vien (phan nghin ban kinh)
                int sx = cx + VaoKhu.COS[goc] * rx / 1024 * r / 1000;
                int sy = cy + VaoKhu.SIN[goc] * ry / 1024 * r / 1000;
                int nua = doi * 7 / 20;
                int co = 1 + 2 * (nua - Math.abs(tuoi - nua)) / nua;            // 1 .. 3 (to dan roi nho dan)
                g.setColor(mau);
                g.fillRect(sx - co * s, sy, (2 * co + 1) * s, s);
                g.fillRect(sx, sy - co * s, s, (2 * co + 1) * s);
                if (co >= 2) {
                    g.setColor(0xFFFFFF);
                    g.fillRect(sx - s / 2, sy - s / 2, s + 1, s + 1);
                }
            }
            g.setColor(cu);
        } catch (Throwable e) {
        }
    }
}
