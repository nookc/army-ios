import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 61 (quan tri 13/12: "item be voi no k xin, cho no duoc nhu cai nay thi xin hon", "cai thien do hoa ben HD cho ro net hon"): hinh mon
 * trong o luoi (Ruong do, Dang mac, cua hang, danh sach qua) ve TO KIN O va NET:
 *  - lay hinh co nhieu chi tiet nhat cua mon: hinh ve that cua mon (khung dau cua do co hinh dong: canh, thu, ao, toc... - ban x2 cua may chu)
 *    hoac bieu tuong, cat sat phan co hinh (bo vien trong suot);
 *  - phong / thu cho vua o (chua le 3 diem moi ben), phong to toi da gap 3;
 *  - may ve cua app (Android / iPhone / ban thu): ve phong bang lenh 0x47 - lay mau min tu diem anh that (Graphics.drawRegion0 / gfx.c
 *    ve_phong), khong vo hat ; JAR (J2ME Loader): tu thu / phong o Java (diem logic), nho ket qua.
 * Khong ve duoc (hinh chua tai xong, mon goc chi co bieu tuong o bang anh cu) -> tra false, ve nhu cu.
 */
public final class OAnh {

    private OAnh() {
    }

    /** 1 = may ve hieu lenh phong 0x47 ; 0 = khong (J2ME) ; -1 = chua thu */
    static int coPhong = -1;
    /** Image -> {x, y, w, h} phan co hinh (diem logic) */
    private static final Hashtable HOP = new Hashtable();
    private static final Hashtable NHO = new Hashtable();
    static boolean bat = true;
    static final int LE = 1, PHONG_MAX = 4;          // quan tri 14/12 01:17 (anh mau canh kin o): hinh sat mep o

    private static boolean thuPhong(Graphics g) {
        if (coPhong >= 0) {
            return coPhong == 1;
        }
        try {
            int st = g.getStrokeStyle();
            g.setStrokeStyle(0x47000100);
            if (g.getStrokeStyle() != st) {                 // may J2ME luu bua gia tri la
                g.setStrokeStyle(Graphics.SOLID);
                coPhong = 0;
            } else {
                coPhong = 1;
            }
        } catch (Throwable e) {
            coPhong = 0;
        }
        return coPhong == 1;
    }

    private static f anh(short id) {
        try {
            f a = fx.b(id);
            if (a != null && a.d != -1 && a.a != null && a.b > 0 && a.c > 0) {
                return a;
            }
        } catch (Throwable e) {
        }
        return null;
    }

    /** phan co hinh cua anh (alpha > 24), diem logic ; null = trong suot het */
    static int[] hop(Image im) {
        Object c = HOP.get(im);
        if (c != null) {
            int[] r = (int[]) c;
            return r[2] > 0 ? r : null;
        }
        int[] r = new int[4];
        try {
            int w = im.getWidth(), h = im.getHeight();
            int[] px = new int[w * h];
            im.getRGB(px, 0, w, 0, 0, w, h);
            int x0 = w, y0 = h, x1 = -1, y1 = -1;
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    if ((px[y * w + x] >>> 24) > 110) {          // bo bong mo duoi chan / quang sang nhat ngoai mep
                        if (x < x0) x0 = x;
                        if (x > x1) x1 = x;
                        if (y < y0) y0 = y;
                        if (y > y1) y1 = y;
                    }
                }
            }
            if (x1 >= x0) {
                x0 = x0 > 0 ? x0 - 1 : 0;                       // chua 1 diem cho vien mem
                y0 = y0 > 0 ? y0 - 1 : 0;
                x1 = x1 < w - 1 ? x1 + 1 : x1;
                y1 = y1 < h - 1 ? y1 + 1 : y1;
                r[0] = x0;
                r[1] = y0;
                r[2] = x1 - x0 + 1;
                r[3] = y1 - y0 + 1;
            }
        } catch (Throwable e) {
        }
        if (HOP.size() > 600) {
            HOP.clear();
        }
        HOP.put(im, r);
        return r[2] > 0 ? r : null;
    }

    /** ve mon vao o luoi, tam (cx, cy). true = da ve */
    public static boolean ve(ld p, Graphics g, int cx, int cy) {
        if (!bat || p == null || p.g == -1 || g == null) {
            return false;
        }
        try {
            f chon = null;
            int[] hc = null;
            int dienTich = 0;
            if (p instanceof fa) {
                short[] c = ((fa) p).c;
                if (c != null && c.length > 0) {
                    f a = anh(c[0]);
                    int[] h = a == null ? null : hop(a.a);
                    if (h != null) {
                        chon = a;
                        hc = h;
                        dienTich = h[2] * h[3];
                    }
                }
            }
            if (p.g >= 2000) {
                f a = anh(p.h);
                int[] h = a == null ? null : hop(a.a);
                // bieu tuong rieng ve ky hon hinh dong (vd the, hop qua, bieu tuong thu cuoi): dung khi hinh dong qua nho
                if (h != null && (chon == null || h[2] * h[3] * 3 > dienTich * 2)) {
                    chon = a;
                    hc = h;
                }
            }
            if (chon == null) {
                return false;
            }
            int o = dp.e - 2 * LE * gy.Y;
            if (o < 6) {
                return false;
            }
            int q = o * 256 / (hc[2] > hc[3] ? hc[2] : hc[3]);
            if (q > PHONG_MAX * 256) {
                q = PHONG_MAX * 256;
            }
            if (q >= 248 && q <= 264) {
                g.drawRegion(chon.a, hc[0], hc[1], hc[2], hc[3], 0, cx, cy, 3);
                return true;
            }
            if (thuPhong(g)) {
                g.setStrokeStyle(0x47000000 | (q & 0xFFFF));
                g.drawRegion(chon.a, hc[0], hc[1], hc[2], hc[3], 0, cx, cy, 3);
                return true;
            }
            Image n = javaPhong(chon.a, hc, q);
            if (n == null) {
                return false;
            }
            g.drawImage(n, cx, cy, 3);
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    /** ban J2ME: phong / thu o Java theo diem logic (thu = trung binh o, phong = song tuyen), nho ket qua */
    static Image javaPhong(Image im, int[] hc, int q) {
        String k = im.hashCode() + ":" + hc[0] + ":" + hc[1] + ":" + q;
        Object c = NHO.get(k);
        if (c != null) {
            return (Image) c;
        }
        try {
            int w = hc[2], h = hc[3];
            int nw = Math.max(1, (w * q + 128) / 256), nh = Math.max(1, (h * q + 128) / 256);
            int[] src = new int[w * h];
            im.getRGB(src, 0, w, hc[0], hc[1], w, h);
            int[] dst = new int[nw * nh];
            for (int y = 0; y < nh; y++) {
                for (int x = 0; x < nw; x++) {
                    int sa = 0, sr = 0, sg = 0, sb = 0, n = 0;
                    if (nw <= w) {
                        int x0 = x * w / nw, x1 = Math.max(x0 + 1, (x + 1) * w / nw);
                        int y0 = y * h / nh, y1 = Math.max(y0 + 1, (y + 1) * h / nh);
                        for (int yy = y0; yy < y1 && yy < h; yy++) {
                            for (int xx = x0; xx < x1 && xx < w; xx++) {
                                int pp = src[yy * w + xx];
                                int a = pp >>> 24;
                                sa += a;
                                sr += ((pp >> 16) & 255) * a;
                                sg += ((pp >> 8) & 255) * a;
                                sb += (pp & 255) * a;
                                n++;
                            }
                        }
                    } else {
                        int fx0 = ((x * 2 + 1) * w * 128 / nw) - 128, fy0 = ((y * 2 + 1) * h * 128 / nh) - 128;   // tam diem dich, phan 256
                        int ix = fx0 >> 8, iy = fy0 >> 8, dx = fx0 & 255, dy = fy0 & 255;
                        for (int j = 0; j < 2; j++) {
                            int yy = iy + j < 0 ? 0 : iy + j >= h ? h - 1 : iy + j;
                            int wy = j == 0 ? 256 - dy : dy;
                            for (int i = 0; i < 2; i++) {
                                int xx = ix + i < 0 ? 0 : ix + i >= w ? w - 1 : ix + i;
                                int wt = (i == 0 ? 256 - dx : dx) * wy >> 8;
                                int pp = src[yy * w + xx];
                                int a = (pp >>> 24) * wt;
                                sa += a;
                                sr += ((pp >> 16) & 255) * a;
                                sg += ((pp >> 8) & 255) * a;
                                sb += (pp & 255) * a;
                                n += wt;
                            }
                        }
                    }
                    if (sa == 0 || n == 0 || sa / n < 96) {
                        dst[y * nw + x] = 0;
                    } else {
                        dst[y * nw + x] = 0xFF000000 | ((sr / sa) << 16) | ((sg / sa) << 8) | (sb / sa);
                    }
                }
            }
            Image kq = Image.createRGBImage(dst, nw, nh, true);
            if (NHO.size() > 120) {
                NHO.clear();
            }
            NHO.put(k, kq);
            return kq;
        } catch (Throwable t) {
            return null;
        }
    }

    /** id.a(Graphics, int, int) (o cua hang): ld.b(g, x, y, 0, neo) */
    public static void veB(ld p, Graphics g, int x, int y, int n3, int neo) {
        if (p != null && ve(p, g, x, y)) {
            return;
        }
        if (p != null) {
            p.b(g, x, y, n3, neo);
        }
    }
}
