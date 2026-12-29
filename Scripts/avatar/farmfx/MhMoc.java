import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 79 (quan tri 28/12 23:48, 29/12 00:01): THANH TICH LUONG trong man Mo hop va man tu chon do cua tung moc.
 *  - Moi hop mo bang luong day thanh len ; toi vien ngoc nao thi duoc nhan thuong cua moc do. May chu (HopVipMoc) giu so, app chi ve.
 *  - Ban 82 (quan tri 29/12 14:02 VN "nhận r vẫn còn mốc đấy để đi dần về sau"): nhan xong thanh giu nguyen, vien da nhan co dau tich ; du het cac moc moi ve dau.
 *  - Moi doan giua 2 vien ngoc: nua dau di nhanh, cang gan vien ngoc cang cham, thieu 1 luong cung chua cham (con khe toi).
 *  - KHONG ghi so nao trong game (quan tri 29/12 01:05 VN "đừng ghi mốc bao nhiêu bao nhiêu lượng trên"): khong ghi moc bao nhieu, da tich bao nhieu, con thieu bao nhieu. Gan toi thi vien ngoc hung sang dan.
 *  - Moi moc 1 trong 2 kieu, admin dat tren web (29/12 01:46 "mốc kia là nhận rương... cho 2 lựa chọn"): RUONG = mo ra quay nhu mo hop, trung ngau nhien 1 mon ; TU CHON 1 mon.
 *  - Cac vien ngoc cach deu nhau, to bang nhau (quan tri 29/12 01:26 VN "cho nó kiểu chia đều tí" ; ban dau doan dang chay noi rong ra, bi che xau).
 *  - Dai nang luong chay lien tuc, moi doan 1 mau theo vien ngoc ; may Java ve co goc, khong phong, khong quang sang.
 */
final class MhMoc {
    /** 1..6 theo vien ngoc: mau chu, nen toi, tia sang */
    static final int[] CHU = {0, 0x8CC4FF, 0xCFA8FF, 0xFFB868, 0xFF8A86, 0xFFE06A, 0xFFA0EA}, TOI = {0, 0x0C1A33, 0x1A1036, 0x2C180A, 0x300A12, 0x2B2206, 0x260C2C}, TIA = {0, 0x3A7CE8, 0x8C52F0, 0xEE8E2C, 0xEC3E4C, 0xF4C638, 0xEE5AD0};
    private static final int O = MoHop.O, T_LEN = 1500, T_VE0 = 800;

    private final MoHop m;
    /** so moc ; 0 = admin chua dat moc nao, khong ve gi */
    int n;
    private int[] id = new int[0], ngoc = id, loai = id, kieu = id;
    /** tung moc: 0 = chua nhan, 1 = da nhan trong vong nay, 2 = da co het do cua moc ; giu = may chu biet dau nay (tu lan 311) */
    private int[] nh = id;
    private boolean giu;
    private String[] ten;
    private long[] can = new long[0], du = can;
    private int[][] item, sl, han;
    private boolean[][] co;
    private long tich;
    /** so dang ve tren thanh, chay tu 'tu' toi 'tich' ke tu luc thanh duoc nhin thay */
    private long ve, tu, veLuc;
    private boolean cho, coSo;
    /** man chon: moc dang xem, mon dang chon */
    int xem, chon = -1;
    private int cuon, cuonMax, cuon0;
    boolean hoi, dang;
    private long dangLuc;
    int nhanMon, nhanSl, nhanHan, nhanNgoc;
    /** vua mo ruong: luong bu (do da co), hinh, ten ruong ; the de xep day quay */
    int nhanBu, nhanKieu = 1;
    String nhanTen = "";
    int[][] nhanDay;
    private boolean nhanRuong;
    /** tam dau thanh, tam vien cuoi, truc ngang */
    private int xa, xb, cy;
    private long veTruoc;
    /** thanh dang ha xuong bao nhieu (1/256 diem): chua du moc nao thi nam giua dai, du roi thi nhich len nhuong cho nut Chon */
    private int nhich = -1;
    /** duong kinh cac vien */
    private int cn;
    final int[] rThanh = new int[4];
    private final int[] rLuoi = new int[4], rNhan = new int[4], rCo = new int[4], rKhong = new int[4];

    MhMoc(MoHop m) {
        this.m = m;
    }

    // ------------------------------------------------------------------ so lieu

    /** duoi goi S_MAN ; 1 = vua nhan do tu chon, 2 = vua mo ruong (nhanMon...) ; 0 = khong */
    int doc(DataInputStream d) throws Exception {
        if (d.available() < 17) {
            n = 0;
            return 0;
        }
        long a = d.readLong();
        d.readLong();                               // luong duoc tra lai chua tru: may chu tu tinh, app khong can
        int k = d.readByte(), cu = xem < n ? id[xem] : -1, mon = chon >= 0 && xem < n && chon < item[xem].length ? item[xem][chon] : -1;
        int[] i1 = new int[k], i2 = new int[k], i3 = new int[k], i4 = new int[k];
        String[] tr = new String[k];
        long[] c = new long[k];
        int[][] it = new int[k][], s = new int[k][], h = new int[k][];
        boolean[][] q = new boolean[k][];
        for (int i = 0; i < k; i++) {
            i1[i] = d.readInt();
            c[i] = d.readLong();
            i2[i] = d.readByte();
            i3[i] = d.readByte();
            i4[i] = d.readByte();
            tr[i] = d.readUTF();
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
        int nhan = d.readByte();
        if (nhan > 0) {
            nhanMon = d.readInt();
            nhanSl = d.readInt();
            nhanHan = d.readShort();
            nhanNgoc = d.readByte();
            nhanRuong = nhan == 2;
            nhanBu = 0;
        }
        if (nhan == 2) {
            int z = d.readInt(), m2 = Math.min(5, nhanNgoc);
            nhanBu = d.readInt();
            nhanDay = new int[][]{{nhanMon, m2, nhanSl}};
            for (int i = 0; i < k; i++) {
                if (i1[i] == z) {
                    nhanKieu = i4[i];
                    nhanTen = tr[i];
                    nhanDay = new int[it[i].length][];
                    for (int j = 0; j < it[i].length; j++) {
                        nhanDay[j] = new int[]{it[i][j], m2, s[i][j]};
                    }
                }
            }
        }
        int[] i5 = new int[k];
        boolean gi = d.available() > k && d.readByte() == k;
        for (int i = 0; gi && i < k; i++) {
            i5[i] = d.readByte();
        }
        if (k != n) {
            du = new long[k];
        }
        n = 0;                                      // luong ve khong doc mang dang doi do
        id = i1;
        ngoc = i2;
        loai = i3;
        kieu = i4;
        ten = tr;
        can = c;
        item = it;
        sl = s;
        han = h;
        co = q;
        nh = i5;
        giu = gi;
        xem = 0;
        for (int i = 0; i < k; i++) {
            if (i1[i] == cu) {
                xem = i;
            }
        }
        chon = -1;
        for (int j = 0; k > 0 && i3[xem] == 0 && j < it[xem].length; j++) {
            if (it[xem][j] == mon && !q[xem][j]) {
                chon = j;
            }
        }
        if (!coSo) {                                // vua vao man: hien thang so dang co, khong chay tu 0 len
            coSo = true;
            ve = tu = tich = a;
        }
        dat(a);
        n = k;
        if (chon < 0 && k > 0) {
            chonDau();
        }
        return nhan;
    }

    /** duoi goi S_KQ, S_NHIEU */
    void docTich(DataInputStream d) throws Exception {
        if (d.available() >= 16) {
            dat(d.readLong());
            d.readLong();
        }
    }

    private void dat(long a) {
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

    /** moc dau tien da du ma chua nhan (theo so luong v), -1 = khong co */
    private int canNhan(long v) {
        if (!giu) {
            return cao(v);
        }
        for (int i = 0; i < n; i++) {
            if (v >= can[i] && nh[i] == 0) {
                return i;
            }
        }
        return -1;
    }

    /** nhan moc dang xem la du het ca vong */
    private boolean cuoi() {
        boolean c = tich >= can[n - 1];
        for (int i = 0; i < n; i++) {
            c &= i == xem || nh[i] != 0;
        }
        return c;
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
            if (tich > tu && !m.dangTu()) {
                MhAm.keu(MhAm.DAY);
            }
        }
        long t = nay - veLuc, T = tich < tu ? T_VE0 : T_LEN, cu = ve, u = 4096 - Math.min(4096, t * 4096 / T);
        ve = t >= T ? tich : tu + (tich - tu) * (4096 - (u * u >> 12) * u / 4096) / 4096;
        for (int i = 0; i < n; i++) {
            if (cu < can[i] && ve >= can[i]) {
                du[i] = nay;
                MhAm.keu(MhAm.NGOC);
            }
        }
    }

    // ------------------------------------------------------------------ thanh

    /** chieu cao dai thanh o dau man ; 0 = khong co moc */
    int cao(boolean ngang) {
        int L = main.a.L.a();
        return n == 0 ? 0 : MoHop.hd() ? 35 + L : 25 + L;
    }

    /** tam vien thu i (0 = dau thanh): chia deu */
    private int x(int i) {
        return xa + (xb - xa) * i / n;
    }

    /** so luong v da di duoc bao nhieu phan cua doan dang chay (0..4096, tinh deu) */
    private int phan(long v) {
        int i = cao(v) + 1;
        long a = i == 0 ? 0 : i > n ? 0 : can[i - 1];
        return i >= n ? 0 : (int) ((v - a) * 4096 / (can[i] - a));
    }

    /** so luong v dung o dau tren thanh (1/256 diem) */
    private int choDung(long v) {
        int i = cao(v) + 1;
        if (i >= n) {
            return x(n) * 256;
        }
        long f = 4096 - phan(v), p = Math.min(4096 - f * f / 4096, 3960);
        int x0 = x(i) + cn / 2 - 3, x1 = x(i + 1) - cn / 2 + 2;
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
        int L = main.a.L.a(), k = cao(ve), nut = canNhan(ve), cao = cao(ngang), W = x1 - x0;
        MoHop.dat(rThanh, x0, y, W, cao);
        cn = Math.max(hd ? 17 : 13, Math.min(hd ? 36 : 24, (W - 40) / n * 62 / 100));       // man hep, nhieu moc: vien nho lai de con thay doan thanh o giua
        xa = x0 + cn / 2 + (hd ? 6 : 3);
        xb = x1 - cn / 2 - (hd ? 7 : 4);
        int ha = nut >= 0 ? 0 : (hd ? 5 : 6) * 256;
        nhich = nhich < 0 ? ha : nhich + (ha - nhich) * (int) Math.max(1, Math.min(150, nay - veTruoc)) / 150;
        veTruoc = nay;
        cy = y + (hd ? 19 : 13) + (nhich + 128 >> 8);
        CtHinh.mo(g, x0, y, W, cao, 0x5A05070C);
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
                int nhi = VeBan.sin((int) (nay / 3 % 360));
                MoHop.hinhMo(g, "mh_sang", 130 + nhi * 22 / 1024, hx, cy, MoHop.pha(TIA[mau], 0xFFFFFF, 90));
                MoHop.hinhMo(g, "mh_hat", 470 + nhi * 60 / 1024, hx, cy, 0xFFFFFF);
                for (int i = 0; i < 7; i++) {
                    int q = (int) ((nay + i * 211) % 900), z = i * 137 % 90;
                    MoHop.hinhMo(g, "mh_hat", (900 - q) * 170 / 900 + 24, hx - q * (14 + z / 5) / 900, cy + VeBan.sin((q / 2 + i * 71) % 360) * (3 + i % 3 * 2) / 1024 - q * (i % 3 - 1) * 5 / 900, MoHop.pha(CHU[mau], 0xFFFFFF, 110));
                }
            } else {
                g.setColor(0xFFFFFF);
                g.fillRect(hx - 1, cy - 6, 2, 12);
            }
        }
        o(g, "mh_dau", 0, 0, 36, 36, cn * 256 / 36 + (hd && ve > 0 ? VeBan.sin((int) (nay / 6 % 360)) * 5 / 1024 : 0), xa, cy);
        int gan = ve > 0 ? Math.max(0, phan(ve) - 2048) / 2 : 0;       // nua sau cua doan: 0..1024
        for (int i = 0; i < n; i++) {
            int x = x(i + 1), mau = ngoc[i], cv = cn, q = cv * 256 / 36;
            boolean on = ve >= can[i], da = on && nh[i] != 0;
            long t = nay - du[i];
            if (hd) {
                if (on && !da) {                                           // vien da toi: tho, quang sang theo mau da, sao lap lanh
                    int nhi = VeBan.sin((int) ((nay / 5 + i * 70) % 360));
                    MoHop.hinhMo(g, "mh_sang", (235 + nhi * 45 / 1024) * cv / 36, x, cy, TIA[mau]);
                    q += (i == nut ? 12 : 5) * (1024 + nhi) / 1024;
                    if (t >= 0 && t < 520) {
                        q += (int) (VeBan.sin((int) (t * 180 / 520)) * 90 / 1024);
                    }
                }
                if (i == k + 1 && gan > 0) {                        // sap toi: vien ngoc hung sang dan, tho nhanh dan
                    int nhi = VeBan.sin((int) (nay / (gan > 700 ? 2 : 4) % 360));
                    MoHop.hinhMo(g, "mh_sang", (190 + gan * 70 / 1024 + nhi * gan / 1024 * 46 / 1024) * cv / 36, x, cy, MoHop.pha(TOI[mau], TIA[mau], gan * 230 / 1024));
                    q += gan * (1024 + nhi) / 1024 * 7 / 1024;
                }
                if (sang && i == xem) {
                    oMo(g, "mh_vong", 0, 0, 64, 64, 172 * cv / 36, x, cy, 0xFFFFFF);
                }
            } else if (sang && i == xem) {
                g.setColor(0xFFFFFF);
                g.drawArc(x - cv / 2 - 1, cy - cv / 2 - 1, cv + 1, cv + 1, 0, 360);
            }
            o(g, "mh_ngoc", on ? 36 : 0, (mau - 1) * 36, 36, 36, q, x, cy);
            if (da) {
                dau(g, x + cv * 11 / 36, cy + cv * 11 / 36, Math.max(4, cv * 7 / 36));
            }
            if (hd && on && !da) {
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
        if (nut >= 0) {                                             // vien da toi ma chua nhan: nhac bam vao nhan
            String nha = loai[nut] == 1 ? "Mở" : "Chọn";
            int w = main.a.L.a(nha) + (loai[nut] == 1 ? 18 : 12), h = Math.min(L + 1, 15), xc = Math.max(x0 + w / 2 + 1, Math.min(x(nut + 1), x1 - w / 2 - 2));
            int yn = cy + (hd ? 15 : 12) - (hd ? Math.abs(VeBan.sin((int) (nay / 4 % 360))) * 2 / 1024 : 0);
            VeBan.nut(g, xc - w / 2, yn, w, h, 0x2A9A5E, null, true);
            MoHop.chu(g, nha, xc, yn + h / 2 - L / 2, 2, 0);
        }
    }

    /** dau tich xanh: moc da nhan */
    private static void dau(Graphics g, int x, int y, int r) {
        g.setColor(0x08240F);
        g.fillArc(x - r - 1, y - r - 1, 2 * r + 2, 2 * r + 2, 0, 360);
        g.setColor(0x27B35A);
        g.fillArc(x - r, y - r, 2 * r, 2 * r, 0, 360);
        g.setColor(0xFFFFFF);
        int a = Math.max(1, r / 2);
        for (int i = 0; i < 2; i++) {
            g.drawLine(x - a, y - 1 + i, x - a / 4, y + a - 1 - a / 4 + i);
            g.drawLine(x - a / 4, y + a - 1 - a / 4 + i, x + a, y - a + i);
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
        int k = canNhan(tich);
        doi(x < xa + cn / 2 ? k >= 0 ? k : giu ? Math.min(n - 1, cao(tich) + 1) : 0 : nutTai(x));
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
        if (ruong()) {                              // ruong: khong chon mon, san khau hien cai ruong
            return;
        }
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

    private boolean ruong() {
        return n > 0 && loai[xem] == 1;
    }

    private boolean chonDuoc() {
        return n > 0 && nh[xem] != 0 ? false : ruong() ? toi(xem) && item[xem].length > 0 : n > 0 && chon >= 0 && chon < item[xem].length && !co[xem][chon] && toi(xem);
    }

    void veMan(Graphics g, int W, int H, int leT, int leP, int leD, boolean ngang, long nay) {
        if (n == 0) {
            return;
        }
        boolean hd = MoHop.hd();
        int L = main.a.L.a(), mau = ngoc[xem], y0 = 28 + cao(ngang), y1 = H - leD, x0 = leT, x1 = W - leP;
        int wl = ngang ? (x1 - x0) * 42 / 100 : x1 - x0, cx = x0 + wl / 2, bw = Math.min(ngang ? 180 : 230, wl - 16), s, yMon, yTen;
        MoHop.dat(rNhan, cx - bw / 2, y1 - 38, bw, 32);
        boolean ru = ruong();
        String tieu = ru ? ngang || chon >= 0 ? "Trong rương có" : ten[xem] : toi(xem) && nh[xem] == 0 ? "Được chọn 1 món" : "Đồ của mốc này";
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
        if (ru && chon < 0) {                                      // cai ruong: nhun nhe, du moc thi rung doi mo
            int q = s * 256 / 118, nang = hd ? VeBan.sin((int) (nay / 9 % 360)) * 3 / 1024 : 0, u = (int) (nay % 2600), ru2 = toi(xem) && nh[xem] == 0 && !dang && u < 520 ? VeBan.sin(u * 5 % 360) * 2 / 1024 : 0;
            MoHop.hinhHop(g, "mh_than" + kieu[xem], q, cx + ru2, yMon + nang);
            MoHop.hinhHop(g, "mh_nap" + kieu[xem], q, cx + ru2, yMon + nang);
            MoHop.chuTo(g, ngang ? ten[xem] : "Trong rương có", cx, yTen, 0, hd ? 300 : 256, wl - 14);
        } else if (chon >= 0 && chon < item[xem].length) {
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
            c = ru ? "đang mở..." : "đang nhận...";
        } else if (!toi(xem)) {
            c = "Chưa đủ mốc";
        } else if (nh[xem] == 1) {
            c = "Đã nhận mốc này";
        } else if (nh[xem] == 2) {
            c = "Bạn đã có hết đồ này";
        } else if (ru) {
            c = "Mở rương";
            m2 = 0xE09A1E;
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

    /** hoi lai truoc khi nhan */
    private void veHoi(Graphics g, int W, int H, long nay) {
        int L = main.a.L.a(), w = Math.min(W - 28, 290);
        boolean ru = ruong();
        String[] d = MoHop.xuong(ru ? "Mở " + ten[xem] + "?" : "Nhận " + tenChon() + "?", w - 24);
        int h = (d.length + 1) * (L + 3) + 56, x = W / 2 - w / 2, y = H / 2 - h / 2;
        CtHinh.mo(g, 0, 0, W, H, 0xA0000000);
        g.setColor(0x141A26);
        g.fillRoundRect(x + 1, y + 1, w - 2, h - 2, 20, 20);
        VeBan.khung(g, x, y, w, h, 10);
        for (int i = 0; i < d.length; i++) {
            MoHop.chu(g, d[i], W / 2, y + 10 + i * (L + 3), 2, CHU[ngoc[xem]]);
        }
        MoHop.chu(g, giu && !cuoi() ? "Thanh tích vẫn giữ nguyên." : ru ? "Mở xong thanh tích về 0." : "Nhận xong thanh tích về 0.", W / 2, y + 12 + d.length * (L + 3), 2, 0);
        int b = (w - 30) / 2, yb = y + h - 38;
        MoHop.dat(rKhong, x + 10, yb, b, 30);
        MoHop.dat(rCo, x + w - 10 - b, yb, b, 30);
        VeBan.nut(g, rKhong[0], rKhong[1], b, 30, 0x3A475A, "Để sau", true);
        VeBan.nut(g, rCo[0], rCo[1], b, 30, 0xE09A1E, ru ? "Mở" : "Nhận", true);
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
            d.writeInt(ruong() ? -1 : item[xem][chon]);
            dang = true;
            dangLuc = System.currentTimeMillis();
            MoHop.gui(MoHop.C_LAI, bo.toByteArray());
        } catch (Throwable t) {
            dang = false;
        }
    }

    String tieuNhan() {
        return nhanRuong ? nhanTen : "Quà tích lượng";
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
                int c = b / (O + 4) * cot + a / (O + 4);
                chon = ruong() && c == chon ? -1 : c;               // ruong: cham mon de xem to, cham lai thi ve cai ruong
            } else if (ruong()) {
                chon = -1;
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
            chon = ruong() ? (chon + 1 + doc + item[xem].length + 1) % (item[xem].length + 1) - 1 : (chon + doc + item[xem].length) % item[xem].length;
            int cot = Math.max(1, (rLuoi[2] - 6) / (O + 4)), y = Math.max(0, chon) / cot * (O + 4);
            cuon = Math.max(y + O + 8 - rLuoi[3], Math.min(cuon, y));
        }
        return false;
    }
}
