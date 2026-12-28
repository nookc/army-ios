import java.io.ByteArrayInputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;
import javax.microedition.rms.RecordStore;

/**
 * Ban 79, 80 - NEN GACH cua ban do ngoai troi do may chu chon (kenh 119 muc 117). May chu bao "khu nay dung kieu K, ban V, goi dai N byte" ; app hoi goi
 * theo tung khoi, giu lai trong may (RMS) de lan sau khoi tai. App (j2n.app): may ve C (runtime/nengach.c, ngrong.c) lam het: gach nam yen, rong, phuong,
 * ca, chim, tran phap... boi / bay / xoay ben duoi mat gach, hat bay, vung sang duoi chan. May Java: goi nho x1, con vat la day khung hinh ve san, cat theo
 * tung o gach (drawRegion). Goi chua ve toi hoac loi gi thi ve nen cu cua game.
 * Ban 80: nen dung yen (quan tri dat tren web, hoac nguoi choi tu tat o man Cai dat, kho RMS "avnendung"): hinh van con, xep can vao tung khoang trong cua loi di, khong gi chuyen dong.
 */
public final class NenGach {
    static final int S_NEN = 117;
    private static final int MA = 0x4E470000, KHOI = 48000, O = 24;
    private static int app = -1;
    /** may chu dat: kieu (0 = nen cu), so hieu ban, do dai goi ; goi chung (cot den, voi nuoc, thung rac) */
    private static int kieu, ban, dai, cBan, cDai;
    /** dang tai: [0] goi nen, [1] goi chung */
    private static final int[] tKieu = new int[2], tBan = new int[2], tCo = new int[2], tHoi = new int[2];
    private static final byte[][] tDl = new byte[2][];
    private static final boolean[][] tDa = new boolean[2][];
    private static final long[] tLuc = new long[2];
    /** goi da du, cho luong ve lay */
    private static byte[] xong, xongC;
    private static int xongK, xongB;
    /** da vao may ve */
    private static int coK, coB;
    private static Image[] vat;
    /** ban 80: quan tri dat nen khu nay dung yen ; nguoi choi tu tat nen dong tren may minh */
    private static boolean svDung, tat, daDocTat;
    private static final String KHO_TAT = "avnendung";

    private NenGach() {
    }

    /** nguoi choi dang tat nen dong? */
    static boolean daTat() {
        if (!daDocTat) {
            daDocTat = true;
            try {
                String[] ds = RecordStore.listRecordStores();
                for (int i = 0; ds != null && i < ds.length; i++) {
                    tat |= KHO_TAT.equals(ds[i]);
                }
            } catch (Throwable t) {
            }
        }
        return tat;
    }

    /** bat / tat nen dong tren may nay, nho cho lan sau */
    static void doiTat() {
        tat = !daTat();
        try {
            if (tat) {
                RecordStore r = RecordStore.openRecordStore(KHO_TAT, true);
                if (r.getNumRecords() == 0) {
                    r.addRecord(new byte[]{1}, 0, 1);
                }
                r.closeRecordStore();
            } else {
                RecordStore.deleteRecordStore(KHO_TAT);
            }
        } catch (Throwable t) {
        }
        baoTat();
    }

    /** bao may chu may nay dang bat hay tat nen dong (de MENU > Tien ich ghi dung) */
    private static void baoTat() {
        try {
            jr m = new jr((byte) 119);
            DataOutputStream o = m.c();
            o.writeByte(S_NEN);
            o.writeShort(-1);
            o.writeByte(tat ? 1 : 0);
            kt.a().a(m);
        } catch (Throwable t) {
        }
    }

    private static boolean dung() {
        return svDung || daTat();
    }

    private static boolean app() {
        if (app < 0) {
            app = System.getProperty("j2n.app") != null ? 1 : 0;
        }
        return app == 1;
    }

    // ------------------------------------------------------------------ mang

    static void tin(DataInputStream d) {
        try {
            int l = d.readByte();
            if (l == 0) {
                int[] x = new int[8];                               // {ban, dai} goi app, goi may Java : goi chung roi goi kieu nen
                int k = 0, m = app() ? 0 : 2;
                for (int i = 0; i < 8; i++) {
                    if (i == 4) {
                        k = d.readShort();
                    }
                    x[i] = d.readInt();
                }
                cBan = x[m];
                cDai = x[m + 1];
                ban = x[m + 4];
                dai = x[m + 5];
                kieu = k;
                boolean y = false;
                try {
                    y = d.readByte() == 1;                          // may chu lan 309 tro di: 1 = khu nay de nen dung yen
                } catch (Throwable e) {
                }
                svDung = y;
                tim();
            } else if (l == 1) {
                int k = d.readShort() % 1000, b = d.readInt(), dau = d.readInt(), n = d.readInt(), i = k == 0 ? 1 : 0;
                if (tDl[i] == null || tKieu[i] != k || tBan[i] != b || dau < 0 || n <= 0 || dau + n > tCo[i] || dau % KHOI != 0) {
                    return;
                }
                d.readFully(tDl[i], dau, n);
                tDa[i][dau / KHOI] = true;
                tLuc[i] = System.currentTimeMillis();
                hoiTiep(i);
            } else if (l == 2) {                                    // MENU > Tien ich > Nen dong: 0 hoi, 1 bat, 2 tat
                int v = d.readByte();
                if (v == 1 && daTat() || v == 2 && !daTat()) {
                    doiTat();
                } else {
                    daTat();
                    baoTat();
                }
            }
        } catch (Throwable e) {
        }
    }

    /** can goi nao ma chua co: tim trong may truoc, khong co thi hoi may chu */
    private static void tim() {
        if (kieu <= 0) {
            return;
        }
        if (vat == null && xongC == null && cDai > 0 && !dangTai(1, 0, cBan)) {
            byte[] b = doc(0, cBan, cDai);
            if (b != null) {
                xongC = b;
            } else {
                batDau(1, 0, cBan, cDai);
            }
        }
        if (coK == kieu && coB == ban || xong != null && xongK == kieu && xongB == ban || dangTai(0, kieu, ban)) {
            return;
        }
        byte[] b = doc(kieu, ban, dai);
        if (b != null) {
            xongK = kieu;
            xongB = ban;
            xong = b;
        } else {
            batDau(0, kieu, ban, dai);
        }
    }

    private static boolean dangTai(int i, int k, int b) {
        return tDl[i] != null && tKieu[i] == k && tBan[i] == b && System.currentTimeMillis() - tLuc[i] < 12000L;
    }

    private static void batDau(int i, int k, int b, int co) {
        tDl[i] = null;
        if (co <= 0 || co > 3000000) {
            return;
        }
        try {
            tDa[i] = new boolean[(co + KHOI - 1) / KHOI];
            tKieu[i] = k;
            tBan[i] = b;
            tCo[i] = co;
            tHoi[i] = 0;
            tLuc[i] = System.currentTimeMillis();
            tDl[i] = new byte[co];
            hoi(i);
            hoi(i);
        } catch (Throwable e) {
            tDl[i] = null;
        }
    }

    private static void hoi(int i) {
        if (tHoi[i] >= tDa[i].length) {
            return;
        }
        hoi(tKieu[i], tBan[i], tHoi[i]++ * KHOI);
    }

    private static void hoi(int k, int b, int dau) {
        try {
            jr m = new jr((byte) 119);
            DataOutputStream o = m.c();
            o.writeByte(S_NEN);
            o.writeShort(app() ? k : k + 1000);
            o.writeInt(b);
            o.writeInt(dau);
            kt.a().a(m);
        } catch (Throwable e) {
        }
    }

    private static void hoiTiep(int i) {
        if (tHoi[i] < tDa[i].length) {
            hoi(i);
            return;
        }
        for (int j = 0; j < tDa[i].length; j++) {
            if (!tDa[i][j]) {
                return;
            }
        }
        byte[] b = tDl[i];
        tDl[i] = null;
        ghi(tKieu[i], tBan[i], b);
        if (i == 1) {
            xongC = b;
        } else {
            xongK = tKieu[i];
            xongB = tBan[i];
            xong = b;
        }
    }

    /** moi 1 giay (luong ve): mat goi giua chung thi hoi lai nhung khoi con thieu */
    private static long xemLuc;

    private static void xemLai(long nay) {
        if (nay - xemLuc < 1000L && nay >= xemLuc) {
            return;
        }
        xemLuc = nay;
        for (int i = 0; i < 2; i++) {
            if (tDl[i] != null && nay - tLuc[i] > 6000L) {
                tLuc[i] = nay;
                int n = 0;
                for (int j = 0; j < tDa[i].length && n < 2; j++) {
                    if (!tDa[i][j]) {
                        hoi(tKieu[i], tBan[i], j * KHOI);
                        n++;
                    }
                }
            }
        }
        if (coK != kieu || coB != ban || vat == null) {
            tim();
        }
    }

    // ------------------------------------------------------------------ giu trong may (chi app): kho "ng<kieu>": ban ghi 1 = ban + do dai, sau do la tung khoi

    private static byte[] doc(int k, int b, int co) {
        if (!app()) {
            return null;
        }
        RecordStore r = null;
        try {
            r = RecordStore.openRecordStore("ng" + k, false);
            byte[] h = r.getRecord(1);
            if (h.length != 8 || so(h, 0) != b || so(h, 4) != co || r.getNumRecords() != 1 + (co + KHOI - 1) / KHOI) {
                return null;
            }
            byte[] o = new byte[co];
            for (int i = 0, p = 0; p < co; i++) {
                byte[] x = r.getRecord(2 + i);
                System.arraycopy(x, 0, o, p, x.length);
                p += x.length;
            }
            return o;
        } catch (Throwable e) {
            return null;
        } finally {
            dong(r);
        }
    }

    private static void ghi(int k, int b, byte[] o) {
        if (!app()) {
            return;
        }
        RecordStore r = null;
        try {
            try {
                RecordStore.deleteRecordStore("ng" + k);
            } catch (Throwable e) {
            }
            r = RecordStore.openRecordStore("ng" + k, true);
            r.addRecord(new byte[] {(byte) (b >> 24), (byte) (b >> 16), (byte) (b >> 8), (byte) b, (byte) (o.length >> 24), (byte) (o.length >> 16), (byte) (o.length >> 8), (byte) o.length}, 0, 8);
            for (int p = 0; p < o.length; p += KHOI) {
                r.addRecord(o, p, Math.min(KHOI, o.length - p));
            }
        } catch (Throwable e) {
        } finally {
            dong(r);
        }
    }

    private static void dong(RecordStore r) {
        try {
            if (r != null) {
                r.closeRecordStore();
            }
        } catch (Throwable e) {
        }
    }

    private static int so(byte[] b, int i) {
        return (b[i] & 255) << 24 | (b[i + 1] & 255) << 16 | (b[i + 2] & 255) << 8 | b[i + 3] & 255;
    }

    // ------------------------------------------------------------------ dua goi vao may ve

    /** goi dang nap: vi tri dau phan tham so, bang phan {loai, rong, cao, dau, dai}... */
    private static byte[] nap;
    private static int napBuoc, napTs;
    private static int[] napP;
    private static boolean coTron, coSen, tronM, senM;

    private static int[] bang(byte[] b, int p) {
        int n = b[p++] & 255, q = p + n * 9;
        int[] r = new int[n * 5];
        for (int i = 0; i < n; i++, p += 9) {
            r[i * 5] = b[p] & 255;
            r[i * 5 + 1] = (b[p + 1] & 255) << 8 | b[p + 2] & 255;
            r[i * 5 + 2] = (b[p + 3] & 255) << 8 | b[p + 4] & 255;
            r[i * 5 + 3] = q;
            r[i * 5 + 4] = so(b, p + 5);
            q += r[i * 5 + 4];
        }
        return r;
    }

    private static int[] goi(byte[] b, int dau, int n, int them) {
        int[] a = new int[5 + (n + 3) / 4 + them];
        for (int i = 0; i < n; i++) {
            a[5 + (i >> 2)] |= (b[dau + i] & 255) << ((i & 3) << 3);
        }
        a[4] = n;
        return a;
    }

    private static void lenh(Graphics g, int[] a) {
        g.drawRGB(a, MA, 0, 0, 0, 1, 1, false);
    }

    /** moi khung lam 1 viec nho */
    private static void napTiep(Graphics g) {
        if (xongC != null) {
            byte[] b = xongC;
            xongC = null;
            try {
                int[] p = bang(b, 3);
                Image[] v = new Image[p.length / 5];
                for (int i = 0; i < v.length; i++) {
                    v[i] = Image.createImage(b, p[i * 5 + 3], p[i * 5 + 4]);
                }
                vat = v;
            } catch (Throwable e) {
                vat = new Image[0];
            }
            return;
        }
        if (nap == null) {
            byte[] b = xong;
            if (b == null) {
                return;
            }
            xong = null;
            if (xongK != kieu || xongB != ban || b.length < 40 || b[0] != 'N' || b[1] != 'G' || b[2] != 1) {
                return;
            }
            nap = b;
            napBuoc = -1;
            napTs = 3;
            int so = 3 + 31;                                        // 31 byte tham so roi toi so mau theo pha
            so += 1 + (b[so] & 255) * 3;
            napP = bang(b, so);
            tronM = senM = false;
            if (!app()) {
                jTs = null;
                for (int i = 0; i < jAnh.length; i++) {
                    jAnh[i] = null;
                }
            }
            if (app()) {
                lenh(g, new int[] {9, 0, 0, 0, 0});
            }
        }
        try {
            if (++napBuoc < napP.length / 5) {
                int i = napBuoc * 5, l = napP[i], w = napP[i + 1], h = napP[i + 2];
                if (l == 2 || l == 15 && nap[napP[i + 3] + 1] > 0) {     // 2 (may Java) = dia tron ; 15 = tham so hinh song, byte 1 = so lop dia tron
                    tronM = true;
                } else if (l == 6) {
                    senM = true;
                }
                if (!app()) {
                    if (l == 21) {
                        jTs = new byte[napP[i + 4]];
                        System.arraycopy(nap, napP[i + 3], jTs, 0, jTs.length);
                    } else if (l < jAnh.length) {
                        jAnh[l] = Image.createImage(nap, napP[i + 3], napP[i + 4]);
                    }
                    return;
                }
                int[] a;
                if (l < 3 || l == 13 || l == 15) {                  // 13 = JPEG do sang cua tap hinh, 15 = tham so (ngrong.c)
                    a = goi(nap, napP[i + 3], napP[i + 4], 0);
                } else {
                    Image im = Image.createImage(nap, napP[i + 3], napP[i + 4]);
                    a = new int[5 + w * h];
                    im.getRGB(a, 5, w, 0, 0, w, h);
                    a[4] = w * h;
                }
                a[0] = 1;
                a[1] = l;
                a[2] = w;
                a[3] = h;
                lenh(g, a);
                if (a[4] == 0) {
                    throw new RuntimeException("phan " + l);
                }
                return;
            }
            if (app()) {
                int[] a = goi(nap, napTs, Math.max(40, 32 + (nap[napTs + 31] & 255) * 3), 0);
                a[0] = 10;
                lenh(g, a);
                if (a[4] == 0) {
                    throw new RuntimeException("tham so");
                }
                int c = xongK > 0 && xongK < TONE.length ? TONE[xongK] : 0x60485A34;
                lenh(g, new int[] {7, c >> 16 & 255, c >> 8 & 255, c & 255, c >>> 24});
            } else {
                jDung();
            }
            coTron = tronM;
            coSen = senM;
            coK = xongK;
            coB = xongB;
        } catch (Throwable e) {
            System.out.println("[nen] nap: " + e);
            loiK = xongK;
            loiB = xongB;
            coK = xongK;                                            // goi hong: khoi tai di tai lai, ve nen cu
            coB = xongB;
        }
        nap = null;
        napP = null;
        xepMap = null;
    }

    private static int loiK, loiB;
    /** co canh nen gach nga dan sang tone nay (do dam << 24 | mau) cho hop kieu nen: 1 den vang .. 4 dung nham (chay sem), 3, 10 bang tuyet (phu suong), 17 keo hong... */
    private static final int[] TONE = {0, 0x8A4A5A26, 0x70409A6A, 0xB4D6EEF6, 0xB84A3420, 0x96805A24, 0x8C5A5A9A, 0x705A6A40, 0x6CC4E0A0, 0x7C8C8034, 0xBCE4F2FA, 0x78B4A030, 0x7440907C, 0x8C2E7A76, 0x70586E3A,
        0x708C7A30, 0x7438805A, 0x84E8A4C0, 0x708C8A3A, 0x74488E84, 0x806A5A48, 0x86F2B8C8, 0x90583A6E, 0x7CE88AA6, 0xB8E4EEF4, 0x7A3A4A7A, 0x7CA8C890};

    // ------------------------------------------------------------------ xep hinh chim theo ban do

    private static short[] xepMap;
    private static int xepA, soHinh, chanDau, lanS;
    /** khoang trong tren loi di giua cac vong tron, bien quang cao: cap {mep trai, be ngang}, cho hinh nen dung yen */
    private static int[] trong;
    private static int soTrong;
    /** tam loi di tai tung cot, 1/16 diem */
    private static int[] lan;
    /** lenh dau khung gui xuong may ve: 11 so dau, cot gach, hinh, chan, gon */
    private static int[] kh;
    private static final int CHAN = 24, GON = 32;

    /** quan tri 28/12: moi loi di ngoai troi deu doi (ca duong dat trong vuon, quanh ho, khu ngoai o) ; nong trai (24, 25), nha tu, sanh, cua hang, trong nha giu nguyen */
    private static boolean ngoai() {
        int a = ir.a;
        return a >= 0 && a <= 17 || a >= 21 && a <= 23 || a >= 26 && a < 56;
    }

    /** -1 khong phai gach, 0 gach giua, 1 mep duoi co bo via, 2-4 mep duoi co cot den / voi nuoc / thung rac */
    private static int loai(int m) {
        if (ir.y < 0) {                                             // bo o chung cua game
            if (!ngoai()) {
                return -1;
            }
            if (m >= 48 && m <= 50 || ir.a == 17 && (m >= 51 && m <= 55 || m >= 111 && m <= 117 && m != 113)) {
                return 0;                                           // duong dat ; bai dat khu ngoai o
            }
            return m == 0 || m == 1 || m == 2 || m == 98 ? 0 : m == 3 ? 1 : m == 26 ? 2 : m == 27 ? 3 : m == 30 ? 4 : -1;
        }
        // bo o rieng may chu gui (tilemap/N.png): 1, 2 = Hawaii, bai bien, Ai Cap ; 5 = Vuong quoc bong dem (duong da 4 - 6, xung quanh la dat)
        return ir.y != 1 && ir.y != 2 && ir.y != 5 ? -1 : m == 4 || m == 5 || m == 6 ? 0 : m == 3 && ir.y != 5 ? 1 : -1;
    }

    /** o co cua bo gach chung (ke ca co co ghe, cot den, thung rac, hang rao, goc cay): chu de phu tuyet / do / vang thi may ve van biet day la co de lam mep mem */
    private static boolean laCo(int m) {
        return m >= 4 && m <= 6 || m == 11 || m >= 22 && m <= 24 || m == 29 || m == 31 || m >= 38 && m <= 41 || m == 59 || m == 97 || m == 110;
    }

    /** mat nen nhin thay cua cot c quanh k hang gach tu r0: y dau << 16 | y cuoi (co ru vao 6 diem mep tren, hang bo via con thay 18 diem) ; -1 = cot nay khong du k hang */
    private static int mep(short[] d, int e, int f, int c, int r0, int k) {
        for (int r = r0; r < r0 + k; r++) {
            if (!nen(d[r * e + c])) {
                return -1;
            }
        }
        int a = r0, b = r0 + k;
        while (a > 0 && nen(d[(a - 1) * e + c])) {
            a--;
        }
        while (b < f && nen(d[b * e + c])) {
            b++;
        }
        return a * O + (a > 0 ? 6 : 0) << 16 | b * O + (b == f ? 0 : loai(d[b * e + c]) > 0 ? 18 : -3);
    }

    /** cot c nam sau vat to dung giua loi di (bien quang cao): khong dat vong tron o do, bi che nua nhin lech */
    private static boolean bien(int c, int y0, int y1) {
        Vector l = ir.l;
        for (int i = l == null ? -1 : l.size() - 1; i >= 0; i--) {
            Object o = l.elementAt(i);
            if (o instanceof cc && !(o instanceof HdVat && ((HdVat) o).phang)) {
                cc t = (cc) o;
                int w = t.f == 835 ? 120 : t.g;                     // 835 = bien quang cao co ghe ; vat khac: be ngang chi biet khi hinh da tai
                if (w >= 60 && t.ax > y0 && t.ax <= y1 && (c + 1) * O > t.aw - w / 2 && c * O < t.aw + w / 2) {
                    return true;
                }
            }
        }
        return false;
    }

    /** mep tren cua phan lon cac cot (loi vao an len tren chi vai cot, khong tinh) */
    private static int mepTren(short[] d, int e, int f, int r0, int k) {
        int[] dem = new int[f + 1];
        int m = 0;
        for (int c = 0; c < e; c++) {
            int z = mep(d, e, f, c, r0, k);
            if (z >= 0) {
                int h = (z >> 16) / O;
                dem[h]++;
                m = dem[h] > dem[m] ? h : m;
            }
        }
        return m * O + (m > 0 ? 6 : 0);
    }

    /** nga 3: tam (diem) tung loi re len cong, tang dan, -1 = het. Cum cot co gach an len qua mep tren chung: cao tu 2 hang hoac rong tu 3 o (cong Hawaii), khong qua 12 o */
    private static int[] cong(boolean[][] v, int e, int top) {
        int[] o = new int[24];
        int n = 0;
        for (int c = 0; c < e; c++) {
            int s = c, m = 0, a = 0, b = 0;
            for (; c < e; c++) {
                int u = 0;
                while (u < top && v[top - 1 - u][c]) {
                    u++;
                }
                if (u == 0) {
                    break;
                }
                if (u > m) {
                    m = u;
                    a = c;
                }
                if (u == m) {
                    b = c;
                }
            }
            if ((m > 1 || c - s > 2) && c - s <= 12 && n < 23) {
                int x = (a + b + 1) * O / 2;
                Vector l = ir.l;
                for (int i = l == null ? -1 : l.size() - 1; i >= 0; i--) {      // co mui ten VAO trong loi re thi lay dung truc mui ten
                    if (l.elementAt(i) instanceof hz) {
                        cc t = (cc) l.elementAt(i);
                        if (t.ax <= top * O && t.aw > s * O && t.aw < c * O) {
                            x = t.aw;
                        }
                    }
                }
                o[n++] = x;
            }
        }
        o[n] = -1;
        return o;
    }

    /** vong tron rai deu (cach nhau 12 o) vao giua n o gach tu diem k0 ; nga3: phan con lai ben canh cong, hep qua thi de trong */
    private static int rai(int[] x, int sx, int k0, int n, boolean nga3) {
        if (nga3 && n < 7) {
            return sx;
        }
        int m = Math.max(1, (n + 7) / 12), h = k0 + (n - (m - 1) * 12 - 5) * O / 2;
        for (int i = 0; i < m && sx < x.length - 4; i++) {
            x[sx++] = h + i * 12 * O;
            x[sx++] = 1;
        }
        return sx;
    }

    /** o gach, ke ca o co bien quang cao dung tren gach */
    private static boolean nen(int m) {
        return loai(m) == 0 || ir.y < 0 && m == 152;
    }

    private static void xep() {
        short[] d = ir.d;
        int e = ir.e, f = ir.f;
        xepMap = d;
        xepA = ir.a;
        boolean[][] v = new boolean[f][e];
        int[] cot = new int[e], coc = new int[e], via = new int[e];                   // via: o gach co bo via o mep duoi (duoi nua la duong, khong phai co)
        int hd = f, hc = -1;
        for (int r = 0; r < f && r < 31; r++) {
            for (int c = 0; c < e; c++) {
                int l = loai(d[r * e + c]);
                if (l < 0 && ir.y < 0 && laCo(d[r * e + c])) {
                    coc[c] |= 1 << r;
                }
                if (l >= 0) {
                    cot[c] |= 1 << r;
                    if (l != 0) {
                        via[c] |= 1 << r;
                    }
                    if (l == 0) {
                        v[r][c] = true;
                        hd = Math.min(hd, r);
                        hc = Math.max(hc, r);
                    }
                }
            }
        }
        int tot = 0, r0 = -1;
        for (int r = 0; r + 3 <= f; r++) {                          // dai 3 hang gach dai nhat
            int n = 0, dai = 0;
            for (int c = 0; c < e; c++) {
                n = v[r][c] && v[r + 1][c] && v[r + 2][c] ? n + 1 : 0;
                dai = Math.max(dai, n);
            }
            if (dai > tot) {
                tot = dai;
                r0 = r;
            }
        }
        int[] h = new int[24 * 3];
        int so = 0, c0 = 0;
        boolean coC0 = false;
        if (tot >= 5) {
            int tren = mepTren(d, e, f, r0, 3);
            int[] tam = ir.y < 0 && ir.a == 13 ? new int[]{384, -1} : cong(v, e, tren / O);           // ho cau ca: nga 3 bi bien quang cao che, dat thang cua hang do cau
            for (int c = 0; c < e;) {
                int s = c;
                while (c < e && v[r0][c] && v[r0 + 1][c] && v[r0 + 2][c] && !bien(c, r0 * O + 24, r0 * O + 132)) {
                    c++;
                }
                int n = c - s;
                c++;
                if (n < 5) {
                    continue;
                }
                int[] x = new int[64];                              // tung cap: x dau (diem), loai
                int sx = 0, k0 = s * O, k1 = (s + n) * O;
                if (coTron) {                                       // nga 3 re len cong: vong tron nam dung tam nga 3 (quan tri 29/12 02:42), con lai rai deu hai ben
                    boolean co = false;
                    for (int i = 0; tam[i] >= 0 && sx < 48; i++) {
                        if (tam[i] - 60 >= k0 - 12 && tam[i] + 60 <= k1 + 12) {
                            sx = rai(x, sx, k0, (tam[i] - 84 - k0) / O, true);
                            x[sx++] = tam[i] - 60;
                            x[sx++] = 1;
                            k0 = tam[i] + 84;
                            co = true;
                        }
                    }
                    sx = rai(x, sx, k0, (k1 - k0) / O, co);
                } else if (coSen) {
                    int m = Math.max(1, (n + 9) / 14);
                    for (int i = 0; i < m && sx < 60; i++) {
                        x[sx++] = k0 + (n - (m - 1) * 14 - 5) * O / 2 + i * 14 * O;
                        x[sx++] = 2 + (i & 1);
                    }
                }
                if (sx == 0) {
                    continue;
                }
                if (!coC0) {
                    coC0 = true;
                    c0 = s;
                }
                // can giua ca hai chieu: ngang theo doan gach, doc theo mat nen nhin thay o dung cho do (quan tri 29/12 01:47)
                for (int i = 0; i < sx && so < 24; i += 2) {
                    int hx = x[i], tr = tren, t2 = 0, du = f * O, d2 = f * O;
                    for (int q = (hx + 14) / O; q <= (hx + 105) / O && q < e; q++) {
                        int z = mep(d, e, f, q, r0, 3);
                        if (z >= 0) {
                            int b = z & 0xFFFF;
                            z >>= 16;
                            t2 = z > tr ? tr : Math.max(t2, z);     // bo qua 1 cot vuong (goc vuon hoa, thung rac): lay mep thu nhi
                            tr = Math.max(tr, z);
                            d2 = b < du ? du : Math.min(d2, b);
                            du = Math.min(du, b);
                        }
                    }
                    tr = Math.max(tren, t2);
                    du = d2 < f * O ? d2 : du;
                    h[so * 3] = hx;
                    h[so * 3 + 1] = (tr + du) / 2 - 36;
                    h[so * 3 + 2] = x[i + 1];
                    so++;
                }
            }
        }
        soHinh = so;
        lanS = 0;                                                   // loi di chinh cho con vat boi duoi nen: dai 3 hang, khong co thi 2 hang, 1 hang (con vat nho lai theo)
        int yd = 0, yc = 0;
        int[] tg = new int[80];
        int st = 0;
        lan = new int[e];                                           // moi cot 1 tam: con vat boi dung giua mat nen, toi cho co be co thi luon len
        for (int k = 3; k > 0 && lanS == 0; k--) {
            int dai = 0, r1 = 0, s1 = 0;
            for (int r = 0; r + k <= f; r++) {
                int n = 0;
                for (int c = 0; c < e; c++) {
                    boolean du = true;
                    for (int i = r; i < r + k; i++) {
                        du &= v[i][c];
                    }
                    n = du ? n + 1 : 0;
                    if (n > dai) {
                        dai = n;
                        r1 = r;
                    }
                }
            }
            if (dai < (k == 1 ? 6 : 5)) {
                continue;
            }
            lanS = k == 3 ? 100 : k == 2 ? 72 : 46;
            yd = mepTren(d, e, f, r1, k);
            for (int c = 0; c < e; c++) {
                int z = mep(d, e, f, c, r1, k);
                lan[c] = z < 0 ? -1 : Math.max(yd, z >> 16) + (z & 0xFFFF) >> 1;
                if (z >= 0) {
                    yc = Math.max(yc, z & 0xFFFF);
                }
            }
            for (int c = 0; c < e; c++) {                          // khoang trong: doan loi di khong vuong bien quang cao, tru cho cac vong tron / bui sen
                int p = c;
                while (c < e && lan[c] >= 0 && !bien(c, r1 * O + 24, r1 * O + 132)) {
                    c++;
                }
                int tr = p * O, ph = c * O;
                for (int i = 0; i < so && c > p; i++) {
                    int hx = h[i * 3];
                    if (hx + 114 <= tr || hx + 6 >= ph) {
                        continue;
                    }
                    if (hx + 6 - tr >= 48 && st < 78) {
                        tg[st++] = tr;
                        tg[st++] = hx + 6 - tr;
                    }
                    tr = Math.max(tr, hx + 114);
                }
                if (ph - tr >= 48 && st < 78) {
                    tg[st++] = tr;
                    tg[st++] = ph - tr;
                }
            }
            for (int c = 0; c < e; c++) {                          // cot vuong vat: lay cot gan nhat
                for (int q = 1; q < e && lan[c] < 0; q++) {
                    int t = c - q >= 0 && lan[c - q] >= 0 ? lan[c - q] : c + q < e ? lan[c + q] : -1;
                    if (t >= 0) {
                        lan[c] = t | 1 << 20;
                    }
                }
            }
            for (int c = 0; c < e; c++) {
                lan[c] = (lan[c] & 0xFFFFF) * 16;
            }
            for (int l = 0; l < 2; l++) {
                int[] m = new int[e];
                for (int c = 0; c < e; c++) {
                    int t = 0;
                    for (int q = -4; q <= 4; q++) {
                        t += lan[Math.max(0, Math.min(e - 1, c + q))];
                    }
                    m[c] = t / 9;
                }
                lan = m;
            }
        }
        trong = tg;
        soTrong = app() ? Math.min(28, st / 2) : 0;
        int sh = so + soTrong;
        int[] a = new int[11 + 4 * e + sh * 3 + CHAN * 2 + GON * 3];          // 2e so cuoi: tam loi di tung cot (1/16 diem), cot co
        a[0] = 2;
        a[2] = c0 * O;
        a[3] = Math.max(0, r0) * O;
        a[4] = lanS > 0 ? yd : hc < 0 ? 0 : hd * O;
        a[5] = lanS > 0 ? yc : (hc + 1) * O;
        a[6] = e * O;
        a[7] = e;
        a[8] = sh;
        System.arraycopy(cot, 0, a, 11, e);
        System.arraycopy(via, 0, a, 11 + e, e);
        System.arraycopy(h, 0, a, 11 + 2 * e, so * 3);
        for (int i = 0, q = 11 + 2 * e + so * 3; i < soTrong; i++, q += 3) {
            a[q] = tg[i * 2];
            a[q + 1] = tg[i * 2 + 1];
            a[q + 2] = 4;
        }
        if (!app()) {
            soTrong = st / 2;
        }
        System.arraycopy(lan, 0, a, a.length - 2 * e, e);
        System.arraycopy(coc, 0, a, a.length - e, e);
        chanDau = 11 + 2 * e + sh * 3;
        kh = a;
        gonN = 0;
    }

    // ------------------------------------------------------------------ moi khung

    private static boolean ve;
    private static final int[] gonX = new int[GON], gonY = new int[GON];
    private static final long[] gonT = new long[GON];
    private static int gonN;
    private static final Object[] ai = new Object[CHAN];
    private static final int[] aiX = new int[CHAN], aiY = new int[CHAN];
    private static final int[] oA = new int[8];

    /** HdUi.nenTg goi truoc khi ve nen */
    static void dauKhung(Graphics g) {
        ve = false;
        try {
            if (kieu <= 0 || ir.b == null || ir.d == null || ir.i != O || gy.Y != 1) {
                return;
            }
            long nay = System.currentTimeMillis();
            xemLai(nay);
            napTiep(g);
            if (coK == 0 || coK == loiK && coB == loiB || coK != kieu && nap == null && xong == null && tDl[0] == null) {
                return;
            }
            if (xepMap != ir.d || xepA != ir.a || kh == null) {
                xep();
            }
            if (!app()) {
                ve = jNen != null;
                jT = nay;
                return;
            }
            int cx = Cam.x(), rong = main.a.m, nc = 0, p = chanDau;
            Vector m = ir.m;
            for (int i = 0, n = m == null ? 0 : m.size(); i < n; i++) {
                Object o = m.elementAt(i);
                if (!(o instanceof hn)) {
                    continue;
                }
                js j = (js) o;
                int x = j.aw, y = j.ax;
                if (x < cx - 30 || x > cx + rong + 30) {
                    continue;
                }
                int k = -1, trong = -1;
                for (int q = 0; q < CHAN; q++) {
                    if (ai[q] == o) {
                        k = q;
                        break;
                    }
                    if (trong < 0 && ai[q] == null) {
                        trong = q;
                    }
                }
                if (k < 0) {
                    k = trong >= 0 ? trong : i % CHAN;
                    ai[k] = o;
                    aiX[k] = x;
                    aiY[k] = y;
                }
                int dx = x - aiX[k], dy = y - aiY[k];
                if (dx > 9 || dx < -9 || dy > 6 || dy < -6) {       // buoc di: tha 1 vong gon
                    aiX[k] = x;
                    aiY[k] = y;
                    if (dx < 60 && dx > -60) {
                        gonX[gonN] = x;
                        gonY[gonN] = y;
                        gonT[gonN] = nay;
                        gonN = (gonN + 1) % GON;
                    }
                }
                if (nc < CHAN) {
                    kh[p + nc * 2] = x;
                    kh[p + nc * 2 + 1] = y;
                    nc++;
                }
            }
            if ((++dem & 127) == 0) {                               // nguoi da di khoi khu
                for (int q = 0; q < CHAN; q++) {
                    if (ai[q] != null && (m == null || !m.contains(ai[q]))) {
                        ai[q] = null;
                    }
                }
            }
            p += nc * 2;
            int nr = 0;
            for (int i = 0; i < GON; i++) {
                long t = nay - gonT[i];
                if (gonT[i] == 0 || t < 0 || t >= 900L) {
                    continue;
                }
                kh[p] = gonX[i];
                kh[p + 1] = gonY[i];
                kh[p + 2] = (int) (t * 255 / 900);
                p += 3;
                nr++;
            }
            kh[0] = 2;
            kh[1] = (ir.j == 1 ? 1 : 0) | (ir.y >= 0 ? 2 : 0) | 4 | (dung() ? 8 : 0) | lanS << 8;          // 2: canh nen la cat / dat ; 8: dung yen
            int giu = kh[4];
            kh[9] = nc;
            kh[10] = nr;
            int dx = -cx - g.getTranslateX();                       // luc nay man chua doi goc theo camera: doi tam de may ve biet dung doan ban do dang nhin thay
            g.translate(dx, 0);
            lenh(g, kh);
            g.translate(-dx, 0);
            ve = kh[4] != 0;
            kh[4] = giu;
        } catch (Throwable e) {
            ve = false;
        }
    }

    private static int dem;

    /** LandFx.oDat goi cho tung o nen ; true = da ve xong o nay */
    static boolean o(ht h, int cot, int hang, int x, int y, Graphics g) {
        if (!ve || h != ir.c) {
            return false;
        }
        int l = loai(cot * h.c + hang);
        if (l < 0) {
            return false;
        }
        try {
            if (app()) {
                int[] a = oA;
                a[0] = 3;
                a[1] = x;
                a[2] = y;
                a[3] = l == 0 ? 0 : l == 1 ? 1 : 3;                 // 3: mep duoi co vat dung tren -> ve ngay ; con lai may ve gom lai chia cho nhieu nhan
                a[4] = 0;
                g.drawRGB(a, MA, 0, x, y, 1, 1, false);
                if (a[4] == 0) {
                    return false;
                }
            } else {
                jO(x, y, l == 0 ? 0 : 1, g);
                jMep(x, y, l == 0 ? 0 : 1, g);
            }
            if (l >= 2) {
                Image[] v = vat;
                if (v == null || v.length < 3) {
                    return false;
                }
                g.drawImage(v[l - 2], x, y, 0);
            }
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    /** HdUi.nenTg goi ngay sau khi ve nen, truoc khi ve cay coi va nguoi: hat bay */
    static void cuoiNen(Graphics g) {
        if (!ve) {
            return;
        }
        try {
            if (app()) {
                oA[0] = 4;
                lenh(g, oA);
            } else {
                if (dung()) {
                    jYen(g);
                } else {
                    jBoi(g);
                    jHat(g);
                }
            }
        } catch (Throwable e) {
        }
    }

    // ------------------------------------------------------------------ may Java

    /** 0 nen, 2 dia tron 120 x 72, 6 - 7 la sen, 20 day khung con vat (xep doc) */
    private static final Image[] jAnh = new Image[21];
    /** so khung, be ngang (2), cao (2), goc x (2), goc y (2), toc do, khoang cach (2), chu ky ms (2), co (bit 0: di nguoc xen ke) */
    private static byte[] jTs;
    private static Image jNen;
    private static int jMau, jToi, jHatMau;
    private static long jT;

    private static void jDung() {
        int[] p = new int[96 * 96];
        jAnh[0].getRGB(p, 0, 96, 0, 0, 96, 96);
        int r = 0, gg = 0, b = 0;
        for (int i = 0; i < p.length; i += 7) {
            r += p[i] >> 16 & 255;
            gg += p[i] >> 8 & 255;
            b += p[i] & 255;
        }
        int n = (p.length + 6) / 7;
        r /= n;
        gg /= n;
        b /= n;
        jToi = r * 6 / 10 << 16 | gg * 6 / 10 << 8 | b * 6 / 10;
        jMau = Math.min(255, r * 14 / 10 + 12) << 16 | Math.min(255, gg * 14 / 10 + 12) << 8 | Math.min(255, b * 14 / 10 + 12);
        jHatMau = (nap[napTs + 24] & 255) << 16 | (nap[napTs + 25] & 255) << 8 | nap[napTs + 26] & 255;
        jNen = jAnh[0];
    }

    private static int j2(int i) {
        return jTs[i] << 8 | jTs[i + 1] & 255;
    }

    /** tam loi di tai x (diem ban do) */
    private static int lan(int x) {
        int t = Math.max(0, Math.min((lan.length - 1) * O * 16 - 1, x * 16 - O * 8)), c = t / (O * 16), q = t % (O * 16);
        return c + 1 >= lan.length ? lan[lan.length - 1] / 16 : (lan[c] + (lan[c + 1] - lan[c]) * q / (O * 16)) / 16;
    }

    /** con vat boi / bay duoi nen: khung hinh ve san, chi hien tren o gach */
    private static void jBoi(Graphics g) {
        Image m = jAnh[20];
        if (m == null || jTs == null || jTs.length < 16 || lanS == 0) {
            return;
        }
        int[] a = kh;
        int nf = jTs[0], fw = j2(1), fh = j2(3), ax = j2(5), ay = j2(7), v = jTs[9] & 255, cach = j2(10), ck = j2(12), cx = Cam.x(), rong = main.a.m, D = a[6] + 400, n = Math.max(1, (D + cach / 2) / cach);
        for (int i = 0; i < n; i++) {
            boolean lui = (jTs[14] & 1) != 0 && (i & 1) == 1;
            int x = (int) ((jT % 36000000L * v / 1000 + i * D / n) % D) - 70, k = (int) ((jT + i * 370) % ck) * nf / ck;
            x = lui ? a[6] - x - (fw - ax) : x - ax;
            if (x > cx + rong || x + fw < cx) {
                continue;
            }
            jCon(g, m, lui, x, lan(x + fw / 2) + (int) ((jT / 700 + i * 3) % 8 < 4 ? 0 : 1) - ay, k, fw, fh);
        }
    }

    /** 1 khung hinh con vat, chi hien tren o gach */
    private static void jCon(Graphics g, Image m, boolean lui, int x, int y, int k, int fw, int fh) {
        int[] a = kh;
        int e = a[7], cx = Cam.x(), rong = main.a.m;
        for (int c = Math.max(0, x / O); c < e && c * O < x + fw; c++) {
            if (c * O > cx + rong || c * O + O < cx) {
                continue;
            }
            for (int r = Math.max(0, y / O); r < 31 && r * O < y + fh; r++) {
                if ((a[11 + c] >> r & 1) == 0) {
                    continue;
                }
                int x0 = Math.max(x, c * O), y0 = Math.max(y, r * O), x1 = Math.min(x + fw, c * O + O), y1 = Math.min(y + fh, r * O + ((a[11 + e + c] >> r & 1) != 0 ? 18 : O));
                if (x1 > x0 && y1 > y0) {
                    g.drawRegion(m, lui ? x + fw - x1 : x0 - x, y0 - y + k * fh, x1 - x0, y1 - y0, lui ? 2 : 0, x0, y0, 0);
                }
            }
        }
    }

    /** ban 80: nen dung yen - moi khoang trong xep can 1 hoac vai con, deu ngoanh ve giua ban do */
    private static void jYen(Graphics g) {
        Image m = jAnh[20];
        if (m == null || jTs == null || jTs.length < 16 || lanS == 0 || trong == null) {
            return;
        }
        int nf = jTs[0], fw = j2(1), fh = j2(3), ay = j2(7), cx = Cam.x(), rong = main.a.m;
        for (int i = 0; i < soTrong; i++) {
            int l = trong[i * 2], w = trong[i * 2 + 1], n = Math.min(4, (w - 20 + 60) / (fw + 60));
            if (n < 1 && fw <= w + 24) {
                n = 1;                                              // rong hon khoang trong vai diem (le trong suot cua khung hinh) van dat
            }
            for (int j = 0; j < n; j++) {
                int x = l + (w - n * fw) * (j + 1) / (n + 1) + j * fw;
                if (x <= cx + rong && x + fw >= cx) {
                    jCon(g, m, l + w / 2 > kh[6] / 2 + 30, x, lan(x + fw / 2) - ay, (i + j) * 2 % Math.max(1, nf), fw, fh);
                }
            }
        }
    }

    /** may Java: mep co ru len o gach (0 tren, 1 trai, 2 phai, 3 duoi), cat tu chinh o co cua bo gach dang dung */
    private static Image[] jCo;
    private static ht jCoT;
    private static int jCoY;

    private static void jDungCo() {
        jCoT = ir.c;
        jCoY = ir.y;
        jCo = new Image[4];
        try {
            int ma = ir.y < 0 ? 4 : 1, day = 7;                     // o co ; o cat / dat cua bo o rieng
            Image t = Image.createImage(O, O);
            ir.c.b(ma / ir.c.c, ma % ir.c.c, 0, 0, t.getGraphics());
            int[] p = new int[O * O], cao = {3, 5, 4, 2, 3, 6, 4, 3, 5, 2, 4, 6, 3, 2, 5, 4, 3, 6, 2, 4, 5, 3, 2, 4};
            t.getRGB(p, 0, O, 0, 0, O, O);
            for (int h = 0; h < 4; h++) {
                boolean ngang = h == 0 || h == 3;
                int w = ngang ? O : day, hh = ngang ? day : O;
                int[] q = new int[w * hh];
                for (int i = 0; i < O; i++) {
                    int c = ir.y < 0 ? cao[(i + h * 5) % O] : 2 + cao[(i / 3 + h * 5) % O] / 3;
                    if (!ngang) {
                        c = (c + 1) / 2 + 1;
                    }
                    for (int j = 0; j < c && j < day; j++) {
                        int v = p[(j * 3 + 2) % O * O + i], m = j == c - 1 ? 160 : j == c - 2 ? 215 : 256;
                        v = 0xFF000000 | (v >> 16 & 255) * m >> 8 << 16 | (v >> 8 & 255) * m >> 8 << 8 | (v & 255) * m >> 8;
                        q[h == 0 ? j * w + i : h == 3 ? (hh - 1 - j) * w + i : h == 1 ? i * w + j : i * w + w - 1 - j] = v;
                    }
                }
                jCo[h] = Image.createRGBImage(q, w, hh, true);
            }
        } catch (Throwable e) {
        }
    }

    private static boolean jLaCo(int c, int r) {
        int[] a = kh;
        int e = a[7];
        if (c < 0 || c >= e || r < 0 || r >= ir.f) {
            return false;
        }
        return ir.y < 0 ? (a[a.length - e + c] >> r & 1) != 0 : (a[11 + c] >> r & 1) == 0;
    }

    private static void jMep(int x, int y, int bo, Graphics g) {
        if (jCo == null || jCoT != ir.c || jCoY != ir.y) {
            jDungCo();
        }
        int c = x / O, r = y / O;
        for (int h = bo == 1 ? 2 : 3; h >= 0; h--) {
            if (jCo[h] != null && jLaCo(h == 1 ? c - 1 : h == 2 ? c + 1 : c, h == 0 ? r - 1 : h == 3 ? r + 1 : r)) {
                g.drawImage(jCo[h], h == 2 ? x + O - 7 : x, h == 3 ? y + O - 7 : y, 0);
            }
        }
    }

    private static void jO(int x, int y, int bo, Graphics g) {
        int[] a = kh;
        int e = a[7], n = a[8], q = 11 + 2 * e;
        g.drawRegion(jNen, ((x - a[2]) % 96 + 96) % 96, ((y - a[3]) % 96 + 96) % 96, O, O, 0, x, y, 0);
        for (int i = 0; i < n; i++, q += 3) {
            if (a[q + 2] == 1) {
                cat(jAnh[2], 0, a[q], a[q + 1], 120, x, y, g);
            }
        }
        if (bo == 1) {
            g.setColor(jMau);
            g.fillRect(x, y + 18, O, 1);
            g.setColor(jToi);
            g.fillRect(x, y + 19, O, 4);
            g.setColor(0x181818);
            g.fillRect(x, y + 23, O, 1);
            return;
        }
        q = 11 + 2 * e;
        for (int i = 0; i < n; i++, q += 3) {
            if (a[q + 2] >= 2) {
                cat(jAnh[4 + a[q + 2]], 0, a[q], a[q + 1], 120, x, y, g);
            }
        }
    }

    /** ve phan cua hinh (dat tai hx, hy) nam trong o (x, y) */
    private static void cat(Image im, int lat, int hx, int hy, int w, int x, int y, Graphics g) {
        if (im == null) {
            return;
        }
        int h = im.getHeight(), x0 = Math.max(x, hx), y0 = Math.max(y, hy), x1 = Math.min(x + O, hx + w), y1 = Math.min(y + O, hy + h);
        if (x1 <= x0 || y1 <= y0) {
            return;
        }
        g.drawRegion(im, lat == 2 ? hx + w - x1 : x0 - hx, y0 - hy, x1 - x0, y1 - y0, lat, x0, y0, 0);
    }

    private static void jHat(Graphics g) {
        int[] a = kh;
        int cx = Cam.x(), e = a[7];
        g.setColor(jHatMau);
        for (int c = cx / 40; c * 40 < cx + main.a.m; c++) {
            int h = (c * 7919 + 13) & 0x7FFF, dai = 2400 + h % 1700;
            long t = jT + h * 37;
            int v = (int) (t / dai % 997), f = (int) (t % dai), s = (h * 31 + v * 7867) & 0x7FFF, x = c * 40 + s % 40, y = a[4] + 6 + s / 40 % Math.max(1, a[5] - a[4] - 8);
            int o = x / O;
            if (o < 0 || o >= e || (a[11 + o] >> y / O & 1) == 0 || f * 10 / dai % 4 == 3) {
                continue;
            }
            g.fillRect(x + (f / 300 & 1), y - f * 20 / dai, (s & 3) == 0 ? 2 : 1, (s & 3) == 0 ? 2 : 1);
        }
    }
}
