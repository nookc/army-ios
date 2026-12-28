import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 79 (quan tri 28/12 23:48, 29/12 00:01): THANH TICH LUONG trong man Mo hop va man tu chon do cua tung moc.
 *  - Moi hop mo bang luong day thanh len ; toi vien ngoc nao thi duoc chon 1 mon cua moc do, chon xong thanh ve 0. May chu (HopVipMoc) giu so, app chi ve.
 *  - Moi doan giua 2 vien ngoc: nua dau di nhanh, cang gan vien ngoc cang cham, thieu 1 luong cung chua cham (con khe toi) ; so that ghi ngay tren thanh.
 *  - Doan dang chay duoc noi rong ra (gan nua thanh), cac vien xa thu nho nam khit lai ; qua vien nao thi thanh truot sang doan ke tiep.
 *  - Dai nang luong chay lien tuc, moi doan 1 mau theo vien ngoc ; may Java ve co goc, khong phong, khong quang sang.
 */
final class MhMoc {
    /** 1..6 theo vien ngoc: mau chu, nen toi, tia sang */
    static final int[] CHU = {0, 0x8CC4FF, 0xCFA8FF, 0xFFB868, 0xFF8A86, 0xFFE06A, 0xFFA0EA}, TOI = {0, 0x0C1A33, 0x1A1036, 0x2C180A, 0x300A12, 0x2B2206, 0x260C2C}, TIA = {0, 0x3A7CE8, 0x8C52F0, 0xEE8E2C, 0xEC3E4C, 0xF4C638, 0xEE5AD0};
    private static final int O = MoHop.O, T_LEN = 1500, T_VE0 = 800;

    private final MoHop m;
    /** so moc ; 0 = admin chua dat moc nao, khong ve gi */
    int n;
    private int[] id = new int[0], ngoc = id;
    private long[] can = new long[0], du = can;
    private int[][] item, sl, han;
    private boolean[][] co;
    private long tich, no;
    /** so dang ve tren thanh, chay tu 'tu' toi 'tich' ke tu luc thanh duoc nhin thay */
    private long ve, tu, veLuc;
    private boolean cho, coSo;
    /** man chon: moc dang xem, mon dang chon */
    int xem, chon = -1;
    private int cuon, cuonMax, cuon0;
    boolean hoi, dang;
    private long dangLuc;
    int nhanMon, nhanSl, nhanHan, nhanNgoc;
    private long nhanCan;
    /** tam dau thanh, tam vien cuoi, truc ngang ; be rong 1 doan thu nho va phan noi them cua doan dang chay ; doan dang chay (1/256, truot dan) */
    private int xa, xb, cy, nhoW, themW, doan = -1;
    private long doanLuc;
    /** duong kinh vien to (2 dau doan dang chay) va vien xa */
    private int cn, cnNho;
    final int[] rThanh = new int[4];
    private final int[] rLuoi = new int[4], rNhan = new int[4], rCo = new int[4], rKhong = new int[4];

    MhMoc(MoHop m) {
        this.m = m;
    }

    // ------------------------------------------------------------------ so lieu

    /** duoi goi S_MAN ; true = vua nhan do cua moc (nhanMon...) */
    boolean doc(DataInputStream d) throws Exception {
        if (d.available() < 17) {
            n = 0;
            return false;
        }
        long a = d.readLong(), b = d.readLong();
        int k = d.readByte(), cu = xem < n ? id[xem] : -1, mon = chon >= 0 && xem < n && chon < item[xem].length ? item[xem][chon] : -1;
        int[] i1 = new int[k], i2 = new int[k];
        long[] c = new long[k];
        int[][] it = new int[k][], s = new int[k][], h = new int[k][];
        boolean[][] q = new boolean[k][];
        for (int i = 0; i < k; i++) {
            i1[i] = d.readInt();
            c[i] = d.readLong();
            i2[i] = d.readByte();
            int z = d.readShort();
            it[i] = new int[z];
            s[i] = new int[z];
            h[i] = new int[z];
            q[i] = new boolean[z];
            for (int j = 0; j < z; j++) {
                it[i][j] = d.readInt();
                s[i][j] = d.readInt();
                h[i][j] = d.readShort();
                q[i][j] = d.readByte() == 1;
            }
        }
        boolean nhan = d.readByte() == 1;
        if (nhan) {
            nhanMon = d.readInt();
            nhanSl = d.readInt();
            nhanHan = d.readShort();
            nhanNgoc = d.readByte();
        }
        if (k != n) {
            du = new long[k];
        }
        n = 0;                                      // luong ve khong doc mang dang doi do
        id = i1;
        ngoc = i2;
        can = c;
        item = it;
        sl = s;
        han = h;
        co = q;
        xem = 0;
        for (int i = 0; i < k; i++) {
            if (i1[i] == cu) {
                xem = i;
            }
        }
        chon = -1;
        for (int j = 0; k > 0 && j < it[xem].length; j++) {
            if (it[xem][j] == mon && !q[xem][j]) {
                chon = j;
            }
        }
        if (!coSo) {                                // vua vao man: hien thang so dang co, khong chay tu 0 len
            coSo = true;
            ve = tu = tich = a;
        }
        dat(a, b);
        n = k;
        if (chon < 0 && k > 0) {
            chonDau();
        }
        return nhan;
    }

    /** duoi goi S_KQ, S_NHIEU */
    void docTich(DataInputStream d) throws Exception {
        if (d.available() >= 16) {
            dat(d.readLong(), d.readLong());
        }
    }

    private void dat(long a, long b) {
        no = b;
        if (a != tich) {
            tu = ve;
            tich = a;
            cho = true;
        }
    }

    private boolean toi(int i) {
        return tich >= can[i];
    }

    /** moc cao nhat da du (theo so dang ve), -1 = chua */
    private int cao(long v) {
        int k = -1;
        for (int i = 0; i < n; i++) {
            if (v >= can[i]) {
                k = i;
            }
        }
        return k;
    }

    /** con phai mo them bao nhieu luong nua moi toi moc i: tinh ca phan duoc tra lai chua tru */
    private long con(int i, long v) {
        return can[i] - v + no;
    }

    void nhip(long nay, boolean thay) {
        if (dang && nay - dangLuc > 9000) {
            dang = false;
            m.bao("Mạng chậm quá, xem lại Rương đồ rồi chọn tiếp nhé.");
            MoHop.gui(MoHop.C_LAI, null);
        }
        if (!thay || ve == tich && !cho) {
            return;
        }
        if (cho) {
            cho = false;
            veLuc = nay;
        }
        long t = nay - veLuc, T = tich < tu ? T_VE0 : T_LEN, cu = ve, u = 4096 - Math.min(4096, t * 4096 / T);
        ve = t >= T ? tich : tu + (tich - tu) * (4096 - (u * u >> 12) * u / 4096) / 4096;
        for (int i = 0; i < n; i++) {
            if (cu < can[i] && ve >= can[i]) {
                du[i] = nay;
                MhAm.keu(3);
            }
        }
    }

    // ------------------------------------------------------------------ thanh

    /** chieu cao dai thanh o dau man ; 0 = khong co moc */
    int cao(boolean ngang) {
        int L = main.a.L.a();
        return n == 0 ? 0 : MoHop.hd() ? (ngang ? 34 + L : 38 + 2 * L) : ngang ? 23 + L : 22 + 2 * L;
    }

    /** doan j (0..n-1) dang duoc noi bao nhieu phan (0..256) */
    private int noi(int j) {
        int d = j * 256 - doan;
        return Math.max(0, 256 - (d < 0 ? -d : d));
    }

    /** tam vien thu i (0 = dau thanh) */
    private int x(int i) {
        int t = 0;
        for (int j = 0; j < i; j++) {
            t += noi(j);
        }
        return i == n ? xb : xa + nhoW * i + themW * t / 256;
    }

    /** duong kinh vien thu i: 2 dau doan dang chay to, cac vien khac nho */
    private int co(int i) {
        return cnNho + (cn - cnNho) * Math.max(i > 0 ? noi(i - 1) : 0, i < n ? noi(i) : 0) / 256;
    }

    /** so luong v dung o dau tren thanh (1/256 diem) */
    private int choDung(long v) {
        int i = cao(v) + 1;
        if (i >= n) {
            return x(n) * 256;
        }
        long a = i == 0 ? 0 : can[i - 1], f = 4096 - (v - a) * 4096 / (can[i] - a), p = Math.min(4096 - f * f / 4096, 3960);
        int x0 = x(i) + co(i) / 2 - 3, x1 = x(i + 1) - co(i + 1) / 2 + 2;
        return x0 * 256 + (int) ((x1 - x0) * 256L * p / 4096);
    }

    /** o (sx, sy, w, h) cua hinh, tam (x, y), phong q / 256 */
    private static void o(Graphics g, String ten, int sx, int sy, int w, int h, int q, int x, int y) {
        Image im = VeBan.anh(ten);
        if (im == null) {
            return;
        }
        if (q == 256) {
            g.drawRegion(im, sx, sy, w, h, 0, x, y, 3);
        } else if (MoHop.hd()) {
            g.setStrokeStyle(0x47000000 | q & 0xFFFF);
            g.drawRegion(im, sx, sy, w, h, 0, x, y, 3);
        } else {
            Image k = OAnh.javaPhong(im, new int[]{sx, sy, w, h}, q);
            if (k != null) {
                g.drawImage(k, x, y, 3);
            }
        }
    }

    private static void oMo(Graphics g, String ten, int sx, int sy, int w, int h, int q, int x, int y, int mau) {
        g.setStrokeStyle(0x49000000 | mau);
        o(g, ten, sx, sy, w, h, q, x, y);
        g.setStrokeStyle(0x49000000);
    }

    /** ve thanh vao dai [x0, x1] x [y, y + cao] ; sang = dang o man chon (khoanh vien dang xem) */
    void ve(Graphics g, int x0, int x1, int y, long nay, boolean ngang, boolean sang) {
        if (n == 0) {
            return;
        }
        boolean hd = MoHop.hd();
        int L = main.a.L.a(), tin = ngang ? hd ? 106 : 74 : 0, k = cao(ve), cao = cao(ngang), W = x1 - x0;
        MoHop.dat(rThanh, x0, y, W, cao);
        cn = hd ? 36 : 24;
        xa = x0 + tin + (hd ? 22 : 14);
        xb = x1 - (hd ? 23 : 15);
        nhoW = n == 1 ? 0 : Math.min((xb - xa) / n, (xb - xa) * 52 / 100 / (n - 1));
        themW = xb - xa - nhoW * n;
        cnNho = Math.max(14, Math.min(cn, nhoW - 1));
        int dich = Math.min(n - 1, k + 1) * 256;                 // doan dang chay: truot dan toi, khong nhay
        if (doan < 0) {
            doan = dich;
        } else if (doan != dich) {
            int bn = (int) Math.max(1, Math.min(120, nay - doanLuc)), d = dich - doan, b = d * bn / 170;
            doan = Math.abs(d) < 5 ? dich : doan + (b == 0 ? d > 0 ? 1 : -1 : b);
        }
        doanLuc = nay;
        cy = y + (ngang ? hd ? 19 : 13 : L + (hd ? 22 : 14));
        CtHinh.mo(g, x0, y, W, cao, 0x5A05070C);
        // chu: da tich bao nhieu, con bao nhieu
        String s1 = VeBan.so(ve), s2 = k + 1 < n ? "còn " + VeBan.so(con(k + 1, ve)) : "đủ mốc cao nhất";
        int m2 = k + 1 < n ? CHU[ngoc[k + 1]] : 0x9FF0C0;
        if (ngang) {
            int c = x0 + tin / 2 + 2;
            MoHop.chuTo(g, s1, c, cy - L - 1, 0xFFDC5A, hd ? 330 : 256, tin - 4);
            MoHop.chu(g, CtHinh.gon(k + 1 < n ? s2 : "đủ mốc", 0, tin), c, cy + 3, 2, m2);
        } else {
            MoHop.chu(g, "Đã tích " + s1 + " lượng", x0 + 6, y + 2, 0, 0xFFDC5A);
            MoHop.chu(g, s2, x1 - 6, y + 2, 1, m2);
        }
        // ray
        Image ray = VeBan.anh("mh_ray"), dong = VeBan.anh("mh_dong");
        if (ray != null) {
            g.setClip(xa, cy - 10, xb - xa, 20);
            for (int x = xa; x < xb; x += 24) {
                g.drawImage(ray, x, cy - 10, 0);
            }
        }
        // dong nang luong: moi doan mau cua vien ngoc o cuoi doan
        int den = choDung(ve), troi = (int) (nay % 3200 * 64 * 256 / 3200);
        for (int i = 0; dong != null && ve > 0 && i < n; i++) {
            int a = x(i), b = Math.min((den + 128) >> 8, x(i + 1)), h = (ngoc[i] - 1) * 12;
            if (b <= a) {
                break;
            }
            g.setClip(a, cy - 6, b - a, 12);
            if (hd) {
                g.setStrokeStyle(0x53000000 | cy & 0xFFFFFF);
                g.setStrokeStyle(0x51000000 | 257);
            }
            for (int x256 = a * 256 + troi - 64 * 256; x256 < b * 256; x256 += 64 * 256) {
                int x = x256 >> 8;
                if (hd) {
                    g.setStrokeStyle(0x52000000 | x - (x256 & 255) & 0xFFFFFF);
                }
                g.drawRegion(dong, 0, h, 64, 12, 0, x, cy - 6, 0);
            }
            if (hd) {
                MoHop.thoi(g);
            }
        }
        g.setClip(0, 0, m.getWidth(), m.getHeight());
        int hx = den >> 8;
        if (ve > 0 && k + 1 < n) {                             // dau dong chay: chop sang + tan lua bay nguoc lai
            int mau = ngoc[k + 1];
            if (hd) {
                int nh = VeBan.sin((int) (nay / 3 % 360));
                MoHop.hinhMo(g, "mh_sang", 130 + nh * 22 / 1024, hx, cy, MoHop.pha(TIA[mau], 0xFFFFFF, 90));
                MoHop.hinhMo(g, "mh_hat", 470 + nh * 60 / 1024, hx, cy, 0xFFFFFF);
                for (int i = 0; i < 7; i++) {
                    int q = (int) ((nay + i * 211) % 900), z = i * 137 % 90;
                    MoHop.hinhMo(g, "mh_hat", (900 - q) * 170 / 900 + 24, hx - q * (14 + z / 5) / 900, cy + VeBan.sin((q / 2 + i * 71) % 360) * (3 + i % 3 * 2) / 1024 - q * (i % 3 - 1) * 5 / 900, MoHop.pha(CHU[mau], 0xFFFFFF, 110));
                }
            } else {
                g.setColor(0xFFFFFF);
                g.fillRect(hx - 1, cy - 6, 2, 12);
            }
        }
        o(g, "mh_dau", 0, 0, 36, 36, co(0) * 256 / 36 + (hd && ve > 0 ? VeBan.sin((int) (nay / 6 % 360)) * 5 / 1024 : 0), xa, cy);
        for (int i = 0; i < n; i++) {
            int x = x(i + 1), mau = ngoc[i], cv = co(i + 1), q = cv * 256 / 36;
            boolean on = ve >= can[i];
            long t = nay - du[i];
            if (hd) {
                if (on) {                                           // vien da toi: tho, quang sang theo mau da, sao lap lanh
                    int nh = VeBan.sin((int) ((nay / 5 + i * 70) % 360));
                    MoHop.hinhMo(g, "mh_sang", (235 + nh * 45 / 1024) * cv / 36, x, cy, TIA[mau]);
                    q += (i == k ? 12 : 5) * (1024 + nh) / 1024;
                    if (t >= 0 && t < 520) {
                        q += (int) (VeBan.sin((int) (t * 180 / 520)) * 90 / 1024);
                    }
                }
                if (sang && i == xem) {
                    oMo(g, "mh_vong", 0, 0, 64, 64, 172 * cv / 36, x, cy, 0xFFFFFF);
                }
            } else if (sang && i == xem) {
                g.setColor(0xFFFFFF);
                g.drawArc(x - cv / 2 - 1, cy - cv / 2 - 1, cv + 1, cv + 1, 0, 360);
            }
            o(g, "mh_ngoc", on ? 36 : 0, (mau - 1) * 36, 36, 36, q, x, cy);
            if (hd && on) {
                for (int j = 0; j < 3; j++) {
                    int f = (int) ((nay + j * 640 + i * 230) / 80 % 24);
                    if (f < 5) {
                        int b = (j * 137 + i * 90 + (int) ((nay + j * 640 + i * 230) / 1920) * 77) % 360;
                        MoHop.khung(g, "mh_sao", f, 16, x + VeBan.cos(b) * 13 / 1024 - 8, cy + VeBan.sin(b) * 13 / 1024 - 8);
                    }
                }
                if (t >= 0 && t < 760) {                              // vua cham vien ngoc: vong sang no ra
                    int f = (int) (t * 4 / 760);
                    oMo(g, "mh_vong", 0, f * 64, 64, 64, 120 + (int) (t * 330 / 760), x, cy, CHU[mau]);
                }
            }
        }
        // so luong cua tung moc: vien sap toi, vien cuoi truoc ; cho nao chat thi thoi
        int yc = cy + (hd ? 14 : 11), c0 = 0;
        int[] tr = new int[n + 1], ph = new int[n + 1];
        for (int v = 0; v < n + 3; v++) {
            int i = v == 0 ? k : v == 1 ? k + 1 : v == 2 ? n - 1 : v - 3;
            if (i < 0 || i >= n || v >= 3 && (i == k || i == k + 1 || i == n - 1) || v == 2 && (i == k || i == k + 1)) {
                continue;
            }
            boolean nut = i == k;                                     // vien cao nhat da toi: nhac bam vao chon
            String s = nut ? "Chọn" : VeBan.gon(can[i]);
            int w = main.a.L.a(s) + (nut ? 12 : 2), xc = Math.max(x0 + w / 2 + 1, Math.min(x(i + 1), x1 - w / 2 - 2));
            boolean chat = false;
            for (int j = 0; j < c0; j++) {
                chat |= xc - w / 2 < ph[j] + 3 && xc + w / 2 > tr[j] - 3;
            }
            if (chat) {
                continue;
            }
            tr[c0] = xc - w / 2;
            ph[c0++] = xc + w / 2;
            if (nut) {
                int h = Math.min(L + 1, 15), yn = yc + 1 - (hd ? Math.abs(VeBan.sin((int) (nay / 4 % 360))) * 2 / 1024 : 0);
                VeBan.nut(g, xc - w / 2, yn, w, h, 0x2A9A5E, null, true);
                MoHop.chu(g, s, xc, yn + h / 2 - L / 2, 2, 0);
            } else {
                MoHop.chu(g, s, xc, yc, 2, ve >= can[i] || sang && i == xem ? CHU[ngoc[i]] : 0x9AA6B8);
            }
        }
    }

    /** vien ngoc gan diem x nhat */
    private int nutTai(int x) {
        int k = 0;
        for (int i = 1; i < n; i++) {
            if (Math.abs(x(i + 1) - x) < Math.abs(x(k + 1) - x)) {
                k = i;
            }
        }
        return k;
    }

    // ------------------------------------------------------------------ man chon do

    /** cham vao thanh: mo man chon o vien vua cham ; cham vao dau thanh thi mo moc cao nhat da du hoac moc sap toi */
    void mo(int x) {
        int k = cao(tich);
        doi(x < xa + cn / 2 ? k >= 0 ? k : 0 : nutTai(x));
        hoi = dang = false;
    }

    private void doi(int i) {
        if (i != xem || chon < 0) {
            xem = Math.max(0, Math.min(n - 1, i));
            chonDau();
        }
    }

    private void chonDau() {
        cuon = 0;
        chon = -1;
        for (int j = item[xem].length - 1; j >= 0; j--) {
            if (!co[xem][j]) {
                chon = j;
            }
        }
        if (chon < 0 && item[xem].length > 0) {
            chon = 0;
        }
    }

    private String tenChon() {
        return MoHop.tenMon(item[xem][chon], sl[xem][chon], han[xem][chon]);
    }

    private boolean chonDuoc() {
        return n > 0 && chon >= 0 && chon < item[xem].length && !co[xem][chon] && toi(xem);
    }

    void veMan(Graphics g, int W, int H, int leT, int leP, int leD, boolean ngang, long nay) {
        if (n == 0) {
            return;
        }
        boolean hd = MoHop.hd();
        int L = main.a.L.a(), mau = ngoc[xem], y0 = 28 + cao(ngang), y1 = H - leD, x0 = leT, x1 = W - leP;
        int wl = ngang ? (x1 - x0) * 42 / 100 : x1 - x0, cx = x0 + wl / 2, bw = Math.min(ngang ? 180 : 230, wl - 16), s, yMon, yTen;
        MoHop.dat(rNhan, cx - bw / 2, y1 - 38, bw, 32);
        String tieu = "Mốc " + VeBan.so(can[xem]) + " lượng";
        if (ngang) {
            yTen = y1 - 40 - L - 4;
            s = Math.min(150, yTen - y0 - 8);
            yMon = y0 + 4 + s / 2;
            int xl = x0 + wl + 4, yl = y0 + L * 3 / 2 + 3;
            MoHop.dat(rLuoi, xl, yl, x1 - xl - 6, y1 - 6 - yl);
        } else {
            s = Math.min(170, (y1 - y0) * (hd ? 34 : 28) / 100);
            yMon = y0 + L * 3 / 2 + 4 + s / 2;
            yTen = yMon + s / 2 + 2;
            int yl = yTen + L * 3 / 2 + 2;
            MoHop.dat(rLuoi, x0 + 6, yl, x1 - x0 - 12, y1 - 44 - yl);
        }
        // san khau cua mon dang chon: tia sang mau vien ngoc
        if (hd) {
            int k = VeBan.sin((int) (nay / 14 % 360));
            MoHop.hinhMo(g, "mh_tia1", MoHop.vua(s * 256 / 74, 160), cx, yMon, MoHop.pha(TOI[mau], TIA[mau], 120 + k * 40 / 1024));
            MoHop.hinhMo(g, "mh_sang", MoHop.vua(s * 256 / 44, 64), cx, yMon, MoHop.pha(TOI[mau], TIA[mau], 215));
        }
        if (hd && !dang && chonDuoc()) {                          // du moc: nut nhan toa sang theo nhip
            MoHop.hinhMo(g, "mh_sang", MoHop.vua((bw + 20) * 4, 64), cx, rNhan[1] + 16, MoHop.pha(0x201404, 0xC98A1C, 150 + VeBan.sin((int) (nay / 4 % 360)) * 100 / 1024));
        }
        if (chon >= 0 && chon < item[xem].length) {
            int t = item[xem][chon], nang = hd ? VeBan.sin((int) (nay / 9 % 360)) * 3 / 1024 : 0;
            OAnh.phong = 4;
            boolean duoc = MoHop.veMon(g, t, cx, yMon + nang, s * 86 / 100, s * 86 / 100, true);
            OAnh.phong = OAnh.PHONG_MAX;
            if (!duoc) {
                MoHop.chu(g, "...", cx, yMon - 6, 2, 0);
            }
            for (int i = 0; hd && i < 8; i++) {
                int k = (int) ((nay + i * 397) / 90 % 14), b = i * 1447 + (int) ((nay + i * 397) / 1260) * 811, r = s * (42 + (b >> 3) % 24) / 100;
                if (k < 5) {
                    MoHop.khung(g, "mh_sao", k, 16, cx + (r * VeBan.cos(b) >> 10) - 8, yMon + (r * VeBan.sin(b) >> 10) - 8);
                }
            }
            MoHop.chuTo(g, tenChon(), cx, yTen, 0, hd ? 300 : 256, wl - 14);
        }
        MoHop.chuTo(g, tieu, ngang ? rLuoi[0] + rLuoi[2] / 2 : W / 2, y0 + 2, CHU[mau], hd ? 340 : 256, ngang ? rLuoi[2] : W - 20);
        veLuoi(g, W, H);
        // nut nhan
        String c;
        int m2 = 0x54606E;
        if (dang) {
            c = "đang nhận...";
        } else if (!toi(xem)) {
            c = "Còn " + VeBan.so(con(xem, tich)) + " lượng";
        } else if (chon < 0) {
            c = "Chọn 1 món";
        } else if (co[xem][chon]) {
            c = "Bạn đã có món này";
        } else {
            c = "Nhận món này";
            m2 = 0xE09A1E;
        }
        VeBan.nut(g, rNhan[0], rNhan[1], rNhan[2], rNhan[3], m2, CtHinh.gon(c, 0, bw - 8), true);
        if (hoi) {
            veHoi(g, W, H, nay);
        }
    }

    private void veLuoi(Graphics g, int W, int H) {
        int x0 = rLuoi[0], y0 = rLuoi[1], w = rLuoi[2], h = rLuoi[3], k = item[xem].length, cot = Math.max(1, (w - 6) / (O + 4)), le = (w - cot * (O + 4) + 4) / 2, cao = (k + cot - 1) / cot * (O + 4), mau = Math.min(5, ngoc[xem]);
        CtHinh.mo(g, x0, y0, w, h, 0x66000000);
        cuonMax = Math.max(0, cao + 6 - h);
        cuon = Math.max(0, Math.min(cuon, cuonMax));
        g.setClip(x0, y0, w, h);
        for (int i = 0; i < k; i++) {
            int x = x0 + le + i % cot * (O + 4), y = y0 + 4 - cuon + i / cot * (O + 4);
            if (y + O <= y0 || y >= y0 + h) {
                continue;
            }
            MoHop.khung(g, "mh_o", mau - 1, O, x, y);
            MoHop.veMon(g, item[xem][i], x + O / 2, y + O / 2 - 2, O - 8, O - 12, false);
            if (sl[xem][i] > 1) {
                MoHop.chu(g, "x" + VeBan.gon(sl[xem][i]), x + O - 3, y + O - 6 - main.a.L.a(), 1, 0);
            }
            if (co[xem][i]) {
                CtHinh.mo(g, x + 1, y + 1, O - 2, O - 2, 0x9E0B1018);
                MoHop.chu(g, "đã có", x + O / 2, y + O / 2 - main.a.L.a() / 2 - 1, 2, 0xFFE27A);
            }
            if (i == chon) {
                g.setColor(0xFFFFFF);
                g.drawRect(x, y, O - 1, O - 1);
                g.drawRect(x + 1, y + 1, O - 3, O - 3);
            }
        }
        g.setClip(0, 0, W, H);
        if (cuonMax > 0) {
            int bh = Math.max(16, h * h / (h + cuonMax));
            g.setColor(0x7C8AA0);
            g.fillRect(x0 + w - 3, y0 + (h - bh) * cuon / cuonMax, 2, bh);
        }
    }

    /** hoi lai truoc khi nhan: thanh ve 0 la khong lay lai duoc */
    private void veHoi(Graphics g, int W, int H, long nay) {
        int L = main.a.L.a(), w = Math.min(W - 28, 290);
        String[] d = MoHop.xuong("Nhận " + tenChon() + "?", w - 24);
        int h = (d.length + 1) * (L + 3) + 56, x = W / 2 - w / 2, y = H / 2 - h / 2;
        CtHinh.mo(g, 0, 0, W, H, 0xA0000000);
        g.setColor(0x141A26);
        g.fillRoundRect(x + 1, y + 1, w - 2, h - 2, 20, 20);
        VeBan.khung(g, x, y, w, h, 10);
        for (int i = 0; i < d.length; i++) {
            MoHop.chu(g, d[i], W / 2, y + 10 + i * (L + 3), 2, CHU[ngoc[xem]]);
        }
        MoHop.chu(g, "Nhận xong thanh tích về 0.", W / 2, y + 12 + d.length * (L + 3), 2, 0);
        int b = (w - 30) / 2, yb = y + h - 38;
        MoHop.dat(rKhong, x + 10, yb, b, 30);
        MoHop.dat(rCo, x + w - 10 - b, yb, b, 30);
        VeBan.nut(g, rKhong[0], rKhong[1], b, 30, 0x3A475A, "Để sau", true);
        VeBan.nut(g, rCo[0], rCo[1], b, 30, 0xE09A1E, "Nhận", true);
    }

    // ------------------------------------------------------------------ cham, phim

    private void bamNhan() {
        if (!dang && chonDuoc()) {
            hoi = true;
        }
    }

    private void gui() {
        hoi = false;
        if (dang || !chonDuoc()) {
            return;
        }
        try {
            ByteArrayOutputStream bo = new ByteArrayOutputStream();
            DataOutputStream d = new DataOutputStream(bo);
            d.writeByte(1);
            d.writeInt(id[xem]);
            d.writeLong(can[xem]);
            d.writeInt(item[xem][chon]);
            nhanCan = can[xem];
            dang = true;
            dangLuc = System.currentTimeMillis();
            MoHop.gui(MoHop.C_LAI, bo.toByteArray());
        } catch (Throwable t) {
            dang = false;
        }
    }

    String tieuNhan() {
        return "Quà mốc " + VeBan.so(nhanCan) + " lượng";
    }

    void nhan(int x, int y) {
        cuon0 = cuon;
    }

    boolean trongLuoi(int x, int y) {
        return !hoi && MoHop.trong(rLuoi, x, y);
    }

    void keo(int dy) {
        cuon = Math.max(0, Math.min(cuonMax, cuon0 + dy));
    }

    void tha(int x, int y, int px, int py) {
        if (n == 0) {
            return;
        }
        if (hoi) {
            if (MoHop.trong(rCo, x, y) && MoHop.trong(rCo, px, py)) {
                gui();
            } else if (MoHop.trong(rKhong, x, y)) {
                hoi = false;
            }
        } else if (MoHop.trong(rThanh, x, y)) {
            if (x >= xa + cn / 2) {
                doi(nutTai(x));
            }
        } else if (MoHop.trong(rNhan, x, y) && MoHop.trong(rNhan, px, py)) {
            bamNhan();
        } else if (MoHop.trong(rLuoi, x, y)) {
            int k = item[xem].length, w = rLuoi[2], cot = Math.max(1, (w - 6) / (O + 4)), le = (w - cot * (O + 4) + 4) / 2, a = x - rLuoi[0] - le, b = y - rLuoi[1] - 4 + cuon;
            if (a >= 0 && b >= 0 && a / (O + 4) < cot && b / (O + 4) * cot + a / (O + 4) < k) {
                chon = b / (O + 4) * cot + a / (O + 4);
            }
        }
    }

    void sang(int d) {
        if (!hoi && n > 0) {
            doi(Math.max(0, Math.min(n - 1, xem + d)));
        }
    }

    /** may Java: 5 = nhan, trai / phai = doi moc, len / xuong = doi mon ; true = dong man chon */
    boolean phim(boolean ok, boolean lui, int ngang, int doc) {
        if (hoi) {
            if (ok) {
                gui();
            } else if (lui) {
                hoi = false;
            }
            return false;
        }
        if (lui) {
            return true;
        }
        if (ok) {
            bamNhan();
        } else if (ngang != 0) {
            sang(ngang);
        } else if (doc != 0 && n > 0 && item[xem].length > 0) {
            chon = (chon + doc + item[xem].length) % item[xem].length;
            int cot = Math.max(1, (rLuoi[2] - 6) / (O + 4)), y = chon / cot * (O + 4);
            cuon = Math.max(y + O + 8 - rLuoi[3], Math.min(cuon, y));
        }
        return false;
    }
}
