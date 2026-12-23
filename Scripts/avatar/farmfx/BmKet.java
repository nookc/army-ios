import javax.microedition.lcdui.Graphics;

/** het van: bai con lai cua moi nguoi (la nho), diem, tien ; nguoi thang duoi chum sang + phao giay 4 mau */
final class BmKet {
    private BmKet() {
    }

    static void ve(Graphics g, BmVan v, BmCho c, long t) {
        int ms = (int) (t - v.hetLuc);
        if (ms < 0) {
            return;
        }
        for (int j = 0; j < 8; j++) {                                // 4 luot dau: bai cua moi nguoi ; 4 luot sau: the diem, tien (khong bi bai cua nguoi khac de len)
            int i = j & 3;
            hn h = KhungBan.nguoi(i);
            if (h == null || v.con[i] == null) {
                continue;
            }
            int k = BmVe.choCua(i), n = v.con[i].length;
            boolean tren = nho(c) && (k & 1) == 1 && i != v.thang;   // man nho: tien cua nguoi thua ngoi hai ben nam tren dau, cho phia duoi nhuong cho the diem
            if (i != v.toi && n > 0) {
                day(g, v.con[i], c, k, ms, j < 4 ? -1 : v.diem[i], tren ? h : null);
            }
            if (j > 3 && i != v.toi && ms > 2300 && v.tien[i] != 0) {         // truoc do chu tien bay cua khung chung con hien
                String s = chuTien(c, v.tien[i]);
                int x = h.aw, y = tren ? h.ax - 61 : h.ax + 14, r = main.a.L.a(s) + 16;
                if (k == 0 && (!c.doc || c.ban == 1)) {              // nguoi o tren: canh trai dau, khong de len chong bai, the diem
                    x -= 24 + r / 2;
                    y = h.ax - 22;
                } else if (c.ban == 3 && k != 0 && !tren && n > 0) { // man doc nho, thang ma con bai: bai nam ngay duoi chan -> tien canh the diem
                    int d = main.a.L.a(v.diem[i] + " \u0111i\u1ec3m") + 14;
                    x = k == 1 ? c.kqx[1] + 40 + d + r / 2 : c.kqx[3] + c.kqr[3] + 2 - d - r / 2;
                    y = c.kqy[k] + 27;
                }
                tien(g, s, v.tien[i], x, y, BmHinh.phan(ms, 2300, 220));
            }
        }
        hn thang = v.thang < 0 ? null : KhungBan.nguoi(v.thang);
        if (thang != null) {                                         // vuong mien nam tren moi thu
            int x = thang.aw, y = thang.ax - (c.ban == 2 ? 57 : 63);
            if (y < 11) {                                            // nguoi ngoi sat mep tren: tren dau het cho -> nam canh ten (ben phai, con bai thi ben trai), khong che ten
                int r = thang.aG / 2 + 24;
                x += v.con[v.thang] == null || v.con[v.thang].length == 0 ? r : -r;
                y = 15;
            }
            y -= VeBan.sin((int) (t / 4 % 360)) * 2 / 1024;
            BmHinh.ve(g, BmBang.MIEN, x, y - (1024 - BmHinh.bat(BmHinh.phan(ms, 250, 350))) * 24 / 1024);
        }
        if (v.thang >= 0 && ms > 200) {
            String ten = v.thang == v.toi ? "B\u1ea1n th\u1eafng!" : v.ten[v.thang & 3] + " th\u1eafng!";
            int y = c.thap && v.tay.length > 0 && v.tay[0].y1 < c.ty - 20 ? c.ty - 74 : c.rbY;      // man hep, bai 2 hang: ruy bang nam tren hang tren
            y -= (1024 - BmHinh.bat(BmHinh.phan(ms, 200, 300))) * 26 / 1024;
            ruy(g, ten, c.cx, y);
            if (ms > 450 && c.lyY > 0) {
                nho(g, v.lyDo == 0 ? "H\u1ebft b\u00e0i tr\u01b0\u1edbc" : v.lyDo == 1 ? "H\u1ebft gi\u1edd, \u00edt \u0111i\u1ec3m nh\u1ea5t" : v.lyDo == 2 ? "C\u00f2n l\u1ea1i m\u1ed9t m\u00ecnh"
                        : "Kh\u00f4ng ai \u0111i \u0111\u01b0\u1ee3c, \u00edt \u0111i\u1ec3m nh\u1ea5t", c.cx, c.lyY);
            }
        } else if (v.thang < 0) {
            nho(g, "V\u00e1n b\u1ecb h\u1ee7y, kh\u00f4ng ai m\u1ea5t ti\u1ec1n", c.cx, c.cy);
        }
    }

    /** diem va tien cua toi: de len mep duoi bai con lai, nhu cua nguoi khac (ve sau bai tren tay) */
    static void toi(Graphics g, BmVan v, BmCho c, long t) {
        int ms = (int) (t - v.hetLuc);
        if (v.con[v.toi] == null) {
            return;
        }
        boolean con = v.con[v.toi].length > 0;
        if (con && ms > 500) {
            String s = v.diem[v.toi] + " \u0111i\u1ec3m";
            int r = main.a.L.a(s) + 18;
            VeBan.nut(g, c.W / 2 - r - 2, c.ty + 9, r, 18, 0x3A2A86, s, true);
        }
        if (ms > 700 && v.tien[v.toi] != 0) {
            String s = chuTien(c, v.tien[v.toi]);
            int r = main.a.L.a(s) + 16;
            // het bai (thang): ngay canh nguoi minh
            tien(g, s, v.tien[v.toi], con ? c.W / 2 + 3 + r / 2 : c.ghe[2].a + 32 + r / 2, con ? c.ty + 9 : c.ghe[2].b - (c.ban == 3 ? 14 : 32), BmHinh.phan(ms, 700, 220));
        }
    }

    /** ruy bang do vien vang, chu giua */
    private static void ruy(Graphics g, String s, int x, int y) {
        int w = main.a.L.a(s), n = (w - 14) / 8 + 1;
        if (n < 4) {
            n = 4;
        }
        int x0 = x - 30 - n * 4;
        for (int i = 0; i < n; i++) {
            BmHinh.ve(g, BmBang.RUY + 1, x0 + 30 + i * 8, y);
        }
        BmHinh.ve(g, BmBang.RUY, x0, y);
        BmHinh.lat(g, BmBang.RUY, x0 + 60 + n * 8, y);
        main.a.L.a(g, s, x, y - 1 - main.a.L.a() / 2, 2);
    }

    private static void nho(Graphics g, String s, int x, int y) {
        int w = main.a.L.a(s) + 20;
        VeBan.nut(g, x - w / 2, y - 9, w, 18, 0x4A3A9A, s, true);
    }

    /** man nho (240 x 320, 320 x 240, dang mo ban phim ao) */
    private static boolean nho(BmCho c) {
        return c.ban != 0 && c.ban != 1;
    }

    private static int buoc(int n, int rong) {
        int b = n > 1 ? (rong - 26) / (n - 1) : 0;
        return b > 15 ? 15 : b;
    }

    /** day la nho cua nguoi o cho k, nhieu qua thi 2 hang (diem < 0) ; the diem de len mep duoi (diem >= 0). h = nguoi thua ngoi hai ben tren man nho (duoi chan con trong), khong thi null */
    private static void day(Graphics g, int[] la, BmCho c, int k, int ms, int diem, hn h) {
        int x = c.kqx[k], y = c.kqy[k], rong = c.kqr[k], n = la.length, hang = n > 1 && (rong - 26) / (n - 1) < 9 ? 2 : 1;
        int lui = c.ban == 3 && k == 1 ? 40 : 0;                     // man doc nho, nguoi ben trai: dau va ten toi nam ngay duoi -> the diem, hang 2 lui vao trong
        int m = hang == 1 ? n : lui > 0 ? (2 * n + 1) / 3 : (n + 1) / 2, b = buoc(m, rong), b2 = lui > 0 ? buoc(n - m, rong - lui) : b;
        int x0 = k == 3 ? x + rong - 26 - b * (m - 1) : x;
        for (int i = 0; i < n && diem < 0; i++) {
            int p = BmHinh.phan(ms, 60 + i * 35, 200);
            if (p > 0) {
                BmHinh.laNho(g, la[i], x0 + 13 + (i < m ? i * b : lui + (i - m) * b2), y + 18 + (i < m ? 0 : 22) + (1024 - BmHinh.ra(p)) * 10 / 1024);
            }
        }
        if (diem >= 0 && ms > 300) {
            String s = diem + " \u0111i\u1ec3m";
            int r = main.a.L.a(s) + 14, xx = k == 3 ? x + rong - r + 4 : x - 4 + lui, yy = y + 28 + (hang - 1) * 22;
            if (hang == 2 && k == 0 && nho(c)) {
                yy = y - 15;                                         // duoi hang 2 la bai cua nguoi ben phai
            } else if (hang == 2 && c.ban == 2 && h != null) {
                xx = KhungBan.giua(h.aw, r / 2 + 3) - r / 2;         // duoi hang 2 la ruy bang, so tien
                yy = h.ax + 13;
            }
            VeBan.nut(g, xx, yy, r, 16, 0x3A2A86, s, true);
        }
    }

    /** "+1.234.567" ; man nho: tu 1 trieu tro len viet gon "+20tr" cho vua (so dung da bay len luc het van va nam duoi chan) */
    private static String chuTien(BmCho c, int v) {
        long a = v < 0 ? -(long) v : v;
        return (v > 0 ? "+" : "-") + (nho(c) && a >= 1000000 ? VeBan.gon(a) : VeBan.so(a));
    }

    private static void tien(Graphics g, String s, int v, int x, int y, int p) {
        int w = main.a.L.a(s) + 16;
        VeBan.nut(g, KhungBan.giua(x, w / 2 + 3) - w / 2, y + (1024 - BmHinh.bat(p)) * 8 / 1024, w, 18, v > 0 ? 0x2FB14A : 0xDB4A42, s, true);
    }

    /** so ngau nhien co dinh cua manh thu i (0 .. n - 1), k = loai so */
    private static int bam(int i, int k, int n) {
        int h = (i * 31 + k + 7) * 0x9E3779B1;
        h ^= h >>> 15;
        h *= 0x85EBCA6B;
        h ^= h >>> 13;
        return (h & 0x7FFFFFFF) % n;
    }

    /** phao giay 4 mau: 1 nua tung len tu nguoi thang, 1 nua roi lung linh tu tren xuong ; vi tri tinh tu so thu tu + dong ho */
    static void phao(Graphics g, BmVan v, BmCho c, long t) {
        int ms = (int) (t - v.hetLuc);
        if (v.thang < 0 || ms < 100 || ms > 7000) {
            return;
        }
        hn h = KhungBan.nguoi(v.thang);
        int n = c.hd ? 90 : 44;
        for (int i = 0; i < n; i++) {
            int x, y, q = ms - 100, pha = bam(i, 5, 360);
            if (i % 5 < 2 && h != null && q < 2200) {                // tung tu nguoi thang: nhanh, cham dan, roi xuong
                int goc = 205 + bam(i, 1, 130), v0 = 70 + bam(i, 2, 120);
                q -= bam(i, 3, 260);
                if (q < 0) {
                    continue;
                }
                int s = BmHinh.ra(BmHinh.phan(q, 0, 1300));
                x = h.aw + VeBan.cos(goc) * v0 / 1024 * s / 1024;
                y = h.ax - 24 + VeBan.sin(goc) * v0 / 1024 * s / 1024 + q / 10 * q / 2200;
            } else {                                                // roi tu tren xuong
                q -= bam(i, 3, 3200);
                if (q < 0) {
                    continue;
                }
                x = bam(i, 1, c.W);
                y = -8 + q * (38 + bam(i, 2, 44)) / 1000;
            }
            x += VeBan.sin((q / 4 + pha) % 360) * (5 + i % 4) / 1024;
            if (y < c.H && x > -8 && x < c.W + 8) {
                BmHinh.ve(g, BmBang.PHAO + (i & 3) * 4 + ((q + pha * 3) / (70 + i % 5 * 12) & 3), x, y);
            }
        }
    }
}
