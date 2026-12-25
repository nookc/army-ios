import java.io.DataInputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban choi Poker (Texas Hold'em) - ban 67. Goi tin: dau lop avatar.play.songbai.Poker. May chu quyet het, app chi ve va gui nuoc di.
 * Luong mang doc goi -> hang doi 'cho' ; vong lap game (nhip) lam tung goi theo thu tu, cach nhau dung thoi gian hoat hinh -> doi 'canh' ;
 * luong ve chi doc 'canh' + 'bay'. Khong doi trang thai trong luc ve.
 */
public final class PokerBan extends KhungBan {
    /** so ghe cua ban (ban 72: 4 -> 7) */
    private static final int N = PkTin.N;
    /** nuoc di gui may chu */
    private static final int BO = 1, THEO = 2, TO = 3;
    /** dong tien thang / thua treo tren dau bao lau roi roi vao the ten (ms) */
    private static final int TIEN_ROI = 2500;
    /** bam doi cua nguoi that cach nhau 100..500 ms: nut vua doi nghia tai cho ("To" -> gui to, "Dong" -> "Bo bai") thi chung nay ms sau moi nhan */
    private static final int BAM_DOI = 600;

    PkCanh canh;
    PkBay[] bay = new PkBay[0];
    /** goi tin dang cho lam */
    private final Vector cho = new Vector();
    private long ke;

    private PkCho xep;
    private int xepR = -1, xepC = -1;
    private dr[] gheChoi;
    /** nen + ban ghep san (theo cach xep nenX) */
    private Image nen;
    private PkCho nenX;
    private boolean nenHong;

    /** dang mo khung chon muc to ; muc dang chon ; vi tri nut truot 0..1000 */
    boolean mo;
    int mucTo, truot;
    private boolean dangKeo;
    /** da gui nuoc di cua luot nay (so luot) */
    private int daGui = -1;
    private long guiLuc;
    /** dau tick "Xem / Bo" cho luot sau */
    boolean truoc;
    /** luc ngon tay cham xuong ; luc cac nut doi nghia (mo / dong khung to): bam doi thi lan cham thu hai bo qua ; nhip truoc */
    private long nhan, doiNghia, nhipTruoc;
    /** giu phim 2 / 8: luc chay buoc ke tiep */
    private long giu;
    /** goi tin vua lam co the da bi giu lai tren duong (mat mang, app o nen): toi luot minh thi hoi lai dong ho ; dangHoi = cho tra loi */
    private boolean hoi, dangHoi;
    /** luc nhan goi truoc ; goi nhan truoc luc treToi la goi dang ngo */
    private long goiTruoc, treToi;
    /** chu dang hien o thanh phim mem (chi may KHONG cam ung) */
    private String chuGiua, chuPhai;
    /** ghe cam nut van truoc o ban nay (-1 = van dau) */
    private int nutTruoc = -1;
    /** cach xep cua van gan nhat (PkCanh.cho, o, dung): dung khi canh = null giua luc doi van */
    private int[] choCu = new int[N], oCu = {-1, -1, -1, -1, -1, -1, -1};
    private int dungCu;

    PokerBan() {
        super(0);
    }

    // ------------------------------------------------------------------ goi tin (luong mang)

    void batDau(DataInputStream d) throws Exception {
        PkCanh c = new PkCanh();
        long nay = PkGio.nay();
        c.nut = PkTin.ghe(d);
        c.nho = PkTin.ghe(d);
        c.lon = PkTin.ghe(d);
        c.muNho = d.readInt();
        c.muLon = d.readInt();
        c.la1 = d.readByte();
        c.la2 = d.readByte();
        if (c.la1 < 0 || c.la1 > 51 || c.la2 < 0 || c.la2 > 51) {
            throw new Exception("la");
        }
        c.minh = kx.s;
        c.nutCu = nutTruoc;
        nutTruoc = c.nut;
        c.ten = d.readUTF();
        c.chinh = d.readByte();
        PkTin t = new PkTin();
        t.nhan = nay;
        t.trangThai(d);
        c.chiaLuc = nay + 250;
        c.vaoLuc = nay;
        int k = 0;
        boolean[] choi = new boolean[N];
        for (int i = 1; i <= N; i++) {
            int g = (c.nut + i) % N;
            if ((t.co[g] & 1) != 0) {
                c.thu[g] = k++;
                choi[g] = true;
            }
        }
        c.soNguoi = k;
        c.cho = xepGhe(c.minh, choi);               // cho ngoi cua ca van: tu 4 nguoi tro xuong 4 cho, tu 5 nguoi 7 cho
        boolean bay7 = dong(choi);
        for (int i = 0; i < N; i++) {
            c.o[i] = -1;
        }
        for (int i = 0; i < N; i++) {
            if (c.cho[i] >= 0) {
                c.o[c.cho[i]] = i;
                if (bay7 && c.cho[i] != 2) {
                    c.dung |= 1 << c.cho[i];
                }
            }
        }
        choCu = c.cho;
        oCu = c.o;
        dungCu = c.dung;
        for (int i = 0; i < N; i++) {
            hn h = nguoi(i);
            if (h != null) {
                c.ma[i] = h.w;
                c.nguoi[i] = h.x == null ? "" : h.x;
            }
        }
        gop(c, t, nay);
        for (int i = 0; i < N; i++) {
            c.cuocCu[i] = 0;
        }
        synchronized (cho) {
            cho.removeAllElements();
        }
        PkBay[] mu = new PkBay[k];
        k = 0;
        for (int i = 0; i < N; i++) {
            if (c.cuoc[i] > 0 && c.cho[i] >= 0 && k < mu.length) {
                mu[k++] = new PkBay(c.cho[i], PkBay.CUOC + c.cho[i], nay - 30, 300, 14, c.cuoc[i]);
            }
        }
        bay = new PkBay[k];
        System.arraycopy(mu, 0, bay, 0, k);
        ke = nay + 300;
        mo = false;
        truoc = false;
        daGui = -1;
        canh = c;
    }

    void tin(int muc, DataInputStream d) throws Exception {
        if (!kx.j || canh == null) {
            return;                                 // goi cua van da xong
        }
        PkTin t = PkTin.doc(muc, d);
        synchronized (cho) {
            cho.addElement(t);
        }
    }

    void ketThuc(DataInputStream d) throws Exception {
        PkTin t = PkTin.ket(d);
        mo = false;
        truoc = false;
        if (canh != null) {
            synchronized (cho) {
                cho.addElement(t);
            }
        }
    }

    void xoaVan() {
        canh = null;
        bay = new PkBay[0];
        if (cho != null) {
            synchronized (cho) {
                cho.removeAllElements();
            }
        }
        mo = false;
        truoc = false;
        daGui = -1;
        dangKeo = false;
        hoi = true;                                     // goi 20 cung co the toi tre
        dangHoi = false;
        goiTruoc = 0;
        treToi = 0;
        chuGiua = null;
        chuPhai = null;
    }

    // ------------------------------------------------------------------ xep cho

    PkCho xep() {
        return xep(canh);
    }

    /** xep cho theo co man luc nay va so nguoi cua van (tinh lai khi doi) */
    private PkCho xep(PkCanh c) {
        int w = main.a.m, h = main.a.q > main.a.n ? main.a.q : main.a.n;
        boolean hd = VeBan.hd();
        if (!hd) {
            h = main.a.q - main.a.T;                // thanh phim mem duoi day (20 ; may cam ung 35)
        }
        int dung = c != null ? c.dung : dungCu;
        PkCho x = xep;
        if (x == null || xepR != w || xepC != h || x.hd != hd || x.dung != dung) {
            int l = 0, p = 0, n = 0;
            if (hd) {
                HdUi.docLe();
                l = HdUi.leT;
                p = HdUi.leP;
                n = HdUi.nang();
            }
            x = new PkCho(w, h, hd, l, p, n, dung);
            dr[] gh = new dr[x.so];
            for (int i = 0; i < x.so; i++) {
                gh[i] = new dr(x.px[i], x.py[i], 0);
            }
            gheChoi = gh;
            xep = x;
            xepR = w;
            xepC = h;
        }
        return x;
    }

    dr[] gheVan() {
        xep();
        return gheChoi;
    }

    /** minh ngoi goc trai duoi, nhin sang phai ; nguoi ngoi nua phai nhin sang trai */
    byte quay(int k) {
        return kx.j ? (byte) (xep().phai[k] ? gx.J : 0) : super.quay(k);
    }

    /** cho tren man cua ghe g trong van dang choi (-1 = khong choi van nay: khong ve) */
    int choVan(int g) {
        PkCanh c = canh;
        return c != null ? c.cho[g] : choCu[g];
    }

    /** toa do cua ma diem PkBay */
    private int diemX(PkCho x, int ma) {
        return ma == PkBay.HU ? x.hx - 30 : ma >= PkBay.CUOC ? x.qx[ma - PkBay.CUOC] : x.tx[ma] + x.tw[ma] / 2;
    }

    private int diemY(PkCho x, int ma) {
        return ma == PkBay.HU ? x.hy + 4 : ma >= PkBay.CUOC ? x.qy[ma - PkBay.CUOC] : x.ty[ma] + PkCho.TC / 2;
    }

    // ------------------------------------------------------------------ nhip (vong lap game): lam cac goi dang cho

    void nhip() {
        PkCanh c = canh;
        if (c == null) {
            return;
        }
        long nay = PkGio.nay();
        if (nay - nhipTruoc > 150) {                    // may vua khung lai: lan cham thu hai cua bam doi toi luc nay moi duoc xem -> phan khung khong tinh
            doiNghia += nay - nhipTruoc - 150;          // chi phan du: may luc nao cung cham thi nut van mo ra sau 1 luc
        }
        nhipTruoc = nay;
        for (int lan = 0; lan < 20; lan++) {
            PkTin t;
            synchronized (cho) {
                if (cho.size() == 0) {
                    break;
                }
                t = (PkTin) cho.elementAt(0);
                boolean tre = nay - t.nhan > 2500 || cho.size() > 6;       // app vua o nen / mang don cuc: lam nhanh cho kip
                if (nay < ke && !tre) {
                    break;
                }
                cho.removeElementAt(0);
            }
            if (t.loai != PkTin.LUOT) {
                if (t.nhan - goiTruoc > 2500) {         // im lang lau roi moi co goi: goi nay va may goi sat sau no co the da bi giu lai chung ay
                    treToi = t.nhan + 1500;
                }
                goiTruoc = t.nhan;
                hoi = t.nhan <= treToi;
                dangHoi = false;
            }
            long luc = ke > nay - 120 && ke <= nay ? ke : nay;
            c = lam(c, t, luc);
            canh = c;
        }
        if (hoi && luotMinh(c)) {
            hoi = false;
            dangHoi = true;
            hoiLai(c);
        }
        donBay(nay);
        tuDi(c, nay);
        phimMem(c);
        if (nay < ke + 600 || bay.length > 0 || c.luot >= 0) {
            VeBan.dong(120);
        }
    }

    /** chep trang thai may chu vao canh */
    private static void gop(PkCanh c, PkTin t, long luc) {
        if (!t.tt) {
            return;
        }
        for (int i = 0; i < N; i++) {
            c.co[i] = t.co[i];
            if (c.viec[i] != t.tv[i]) {
                if (t.tv[i] == 0) {
                    c.nhanCu[i] = c.viec[i];
                    c.nhanLuc[i] = c.viecLuc[i];
                    c.nhanHet[i] = c.viecLuc[i] + 1000;
                }
                c.viecLuc[i] = luc;
            }
            c.viec[i] = t.tv[i];
            c.con[i] = t.con[i];
            if (c.cuoc[i] != t.cuoc[i]) {
                c.cuocCu[i] = c.cuoc[i];
                c.cuocLuc[i] = luc;
            }
            c.cuoc[i] = t.cuoc[i];
        }
        if (c.hu != t.chip) {
            c.huCu = c.hu;
            c.hu = t.chip;
            c.huLuc = luc;
        }
        if (c.luotSo != t.luotSo || c.luot != t.luot) {     // nut hien luc dong ho bat dau chay (may chu doi chia / mo bai xong)
            long l = t.nhan + t.msCon - t.msDay - 200;
            c.luotLuc = l > luc && l < luc + 4000 ? l : luc;
        }
        c.luot = t.luot;
        c.msDay = t.msDay;
        c.han = t.nhan + t.msCon;
        c.luotSo = t.luotSo;
        c.can = t.can;
        c.tu = t.tu;
        c.den = t.den;
        c.x2 = t.x2;
        c.nua = t.nua;
        c.ca = t.ca;
        c.buoc = t.buoc;
    }

    /** lam 1 goi: tra ve canh moi, dat 'ke' = luc duoc lam goi ke tiep */
    private PkCanh lam(PkCanh cu, PkTin t, long luc) {
        PkCanh c = cu.chep();
        int nghi = 100;
        switch (t.loai) {
            case PkTin.DI: {
                int k = c.cho[t.ghe];
                c.viecSo[t.ghe] = t.tv[t.ghe] == 0 ? 0 : t.cuoc[t.ghe];
                if (t.them > 0 && k >= 0) {
                    them(new PkBay(k, PkBay.CUOC + k, luc, 300, 14, t.them));
                    nghi = 260;
                }
                gop(c, t, luc);
                if (c.viec[t.ghe] == 0) {
                    c.viec[t.ghe] = t.viec;
                }
                c.viecLuc[t.ghe] = luc;
                if (t.ghe == c.minh) {
                    mo = false;
                }
                break;
            }
            case PkTin.MO: {
                int gomDai = gom(c, luc);
                gop(c, t, luc);
                if (gomDai > 0) {
                    c.huLuc = luc + gomDai - 120;
                }
                long l = luc + gomDai;
                for (int i = 0; i < t.la.length && c.soChung < 5; i++) {
                    c.chung[c.soChung] = t.la[i];
                    c.chungLuc[c.soChung] = l + i * 150;
                    c.soChung++;
                }
                if (t.ten != null) {
                    c.tenCu = luc >= c.tenLuc ? c.ten : c.tenCu;
                    c.ten = t.ten;
                    c.chinh = t.chinh;
                    c.tenLuc = l + t.la.length * 150 + 440;
                }
                lat(c, t, luc, l + t.la.length * 150 + 440);
                nghi = gomDai + t.la.length * 150 + 420;
                break;
            }
            case PkTin.LAT: {                       // het nguoi di tiep: gom chip vao hu roi lat bai
                int gomDai = gom(c, luc);
                gop(c, t, luc);
                for (int i = 0; i < N; i++) {
                    c.hu += c.cuoc[i];
                    c.cuoc[i] = 0;
                    c.cuocCu[i] = 0;
                }
                if (gomDai > 0) {
                    c.huCu = cu.hu;
                    c.huLuc = luc + gomDai - 120;
                }
                lat(c, t, luc + gomDai * 2 / 3, 0);
                nghi = gomDai + 600;
                break;
            }
            case PkTin.SO: {
                int gomDai = gom(c, luc);
                gop(c, t, luc);
                long l = luc + gomDai;
                int moi = 0, cach = t.k > 4 ? 170 : 260;        // dong nguoi: lat nhanh hon cho kip ket qua
                for (int i = 0; i < t.k; i++) {
                    int g = t.lg[i];
                    if (g != c.minh && c.lat1[g] < 0) {
                        c.latLuc[g] = l + moi++ * cach;
                    }
                    c.lat1[g] = t.la1[i];
                    c.lat2[g] = t.la2[i];
                    c.tenLat[g] = t.lt[i];
                    c.nam[g] = t.so[i];
                    c.pt[g] = -1;
                    c.thang[g] = t.tien[i];
                    if (t.tien[i] > 0) {
                        c.loaiThang = loaiBai(t.lt[i]);
                    }
                    if (g == c.minh) {
                        c.ten = t.lt[i];
                        c.chinh = t.so[i];
                    }
                }
                c.soLuc = l + moi * cach + 420;
                c.hu = t.hu;
                c.huCu = cu.hu;
                c.huLuc = luc + gomDai - 120;
                chia(c, c.soLuc + 500);
                nghi = (int) (c.soLuc - luc) + 900;
                break;
            }
            case PkTin.AN: {
                if (t.traLai > 0 && c.cho[t.ghe] >= 0) {        // chip khong ai theo tra ve truoc
                    int k = c.cho[t.ghe];
                    them(new PkBay(PkBay.CUOC + k, k, luc, 320, 12, t.traLai));
                    c.cuoc[t.ghe] -= t.traLai;
                }
                int gomDai = gom(c, luc + 60);
                gop(c, t, luc);
                for (int i = 0; i < N; i++) {
                    c.cuoc[i] = 0;
                    c.cuocCu[i] = 0;
                }
                c.an = t.ghe;
                c.thang[t.ghe] = t.hu;
                c.hu = t.hu;
                c.huCu = cu.hu;
                c.huLuc = luc + gomDai - 60;
                c.soLuc = luc + gomDai + 80;
                chia(c, c.soLuc + 150);
                nghi = gomDai + 700;
                break;
            }
            case PkTin.ROI:
                gop(c, t, luc);
                c.viecLuc[t.ghe] = luc;
                c.pt[t.ghe] = c.ptCu[t.ghe] = -1;       // khong con co hoi thang nao
                c.tenLat[t.ghe] = "";
                break;
            case PkTin.KET:
                c.ket = t.viec;
                c.ketLuc = luc;
                c.luot = -1;
                for (int i = 0; i < t.k; i++) {
                    c.doi[t.lg[i]] = t.tien[i];
                }
                nghi = 0;
                break;
            default:
                gop(c, t, luc);
                if (dangHoi) {
                    dangHoi = false;                    // tra loi cua hoiLai(): nuoc minh vua gui (neu co) van con hieu luc
                } else {
                    daGui = -1;
                }
                nghi = 0;
        }
        ke = luc + nghi;
        return c;
    }

    private static final String[] LOAI = {"M\u1eadu", "\u0110\u00f4i", "Th\u00fa", "S\u00e1m", "S\u1ea3nh", "Th\u00f9ng (", "C\u00f9", "T\u1ee9", "Th\u00f9ng p"};

    /** ten bai may chu gui -> so thu tu chu tren ruy bang (0 Mau thau .. 8 Thung pha sanh) */
    private static int loaiBai(String s) {
        for (int i = 8; i >= 0; i--) {
            if (s.startsWith(LOAI[i])) {
                return i;
            }
        }
        return 9;
    }

    /** hien = luc duoc doi co hoi thang (sau khi la moi da lat ngua) */
    private static void lat(PkCanh c, PkTin t, long luc, long hien) {
        int moi = 0;
        c.ptLuc = hien;
        for (int i = 0; i < t.k; i++) {
            int g = t.lg[i];
            if (g != c.minh && c.lat1[g] < 0) {
                c.latLuc[g] = luc + moi++ * (t.k > 4 ? 150 : 220);
                c.ptLuc = c.latLuc[g] + 400;        // co hoi thang hien cung luc, khi nguoi cuoi da lat xong
            }
            c.lat1[g] = t.la1[i];
            c.lat2[g] = t.la2[i];
            c.tenLat[g] = t.lt[i];
            c.ptCu[g] = c.pt[g];
            c.pt[g] = t.so[i];
        }
    }

    /** chip truoc mat moi nguoi truot vao hu ; tra ve thoi gian (0 = khong co chip nao) */
    private int gom(PkCanh c, long luc) {
        int n = 0;
        for (int i = 0; i < N; i++) {
            if (c.cuoc[i] > 0 && c.cho[i] >= 0) {
                them(new PkBay(PkBay.CUOC + c.cho[i], PkBay.HU, luc + n * 50, 400, 10, c.cuoc[i]));
                n++;
                c.cuocCu[i] = 0;
            }
        }
        return n == 0 ? 0 : 400 + n * 50;
    }

    /** hu chay ve (nhung) nguoi thang tung chip mot */
    private void chia(PkCanh c, long luc) {
        int n = 0;
        for (int g = 0; g < N; g++) {
            if (c.thang[g] <= 0 || c.cho[g] < 0) {
                continue;
            }
            for (int i = 0; i < 9; i++) {
                PkBay b = new PkBay(PkBay.HU, c.cho[g], luc + i * 55 + n * 25, 460, 24 + i % 3 * 6, -1 - (i * 2 + g) % 5);
                b.lx = (i * 7 + g * 3) % 15 - 7;
                b.ly = (i * 5) % 9 - 4;
                them(b);
            }
            n++;
        }
    }

    private void them(PkBay b) {
        PkBay[] a = bay, m = new PkBay[a.length + 1];
        System.arraycopy(a, 0, m, 0, a.length);
        m[a.length] = b;
        bay = m;
    }

    private void donBay(long nay) {
        PkBay[] a = bay;
        int n = 0;
        for (int i = 0; i < a.length; i++) {
            if (nay < a[i].t0 + a[i].dai) {
                n++;
            }
        }
        if (n == a.length) {
            return;
        }
        PkBay[] m = new PkBay[n];
        n = 0;
        for (int i = 0; i < a.length; i++) {
            if (nay < a[i].t0 + a[i].dai) {
                m[n++] = a[i];
            }
        }
        bay = m;
    }

    // ------------------------------------------------------------------ dieu khien

    /** toi luot minh va chua gui nuoc nao */
    boolean luotMinh(PkCanh c) {
        return c != null && !kx.l && c.luot == c.minh && c.luot >= 0 && daGui != c.luotSo && PkGio.nay() >= c.luotLuc;
    }

    private static void goi(PkCanh c, int viec, int so) {
        jr m = VeBan.moi(viec);
        try {
            m.c().writeInt(c.luotSo);
            m.c().writeInt(so);
        } catch (Throwable e) {
        }
        VeBan.gui(m);
    }

    /** xin lai trang thai (goi LUOT, co so giay con lai that): "to 0 chip" luc nao cung khong hop le nen may chu chi gui lai, khong doi gi */
    private static void hoiLai(PkCanh c) {
        goi(c, TO, 0);
    }

    private void gui(PkCanh c, int viec, int so) {
        goi(c, viec, so);
        daGui = c.luotSo;
        guiLuc = PkGio.nay();
        mo = false;
        dangKeo = false;
    }

    /** dau tick "Xem / Bo" ; may chu khong tra loi thi mo lai nut */
    private void tuDi(PkCanh c, long nay) {
        if (daGui == c.luotSo && c.luot == c.minh && nay - guiLuc > 2500) {
            daGui = -1;
        }
        if (truoc && luotMinh(c) && nay - c.luotLuc > 200) {
            truoc = false;
            gui(c, c.can == 0 ? THEO : BO, 0);
        }
        if (truoc && (!c.trong(c.minh) || c.tatTay(c.minh))) {
            truoc = false;
        }
    }

    /** moi nhip, ca luc cho: goi 52 cua Poker khong kem chu -> bo bong trang rong (goi toi tre sau "Tiep tuc" cung khong con sot) */
    public void k() {
        for (int i = 0; i < kx.H; i++) {
            hn h = nguoi(i);
            if (h != null && h.O != null && !PkVe.coChu(h)) {
                h.O = null;
            }
        }
        super.k();
    }

    /** phim cung: doc truoc super.l() (gy.l() nuot phim 5 va phim mem) */
    public void l() {
        if (main.a.g) {
            nhan = PkGio.nay();
        }
        if (kx.j && !kx.l) {
            PkCanh c = canh;
            if (luotMinh(c)) {
                phim(c);
            } else if (c != null && main.a.a(5)) {
                if (coTruoc(c) && PkGio.nay() > guiLuc + 700) {
                    truoc = !truoc;
                }
            }
        }
        super.l();
    }

    /** nut mem cua may KHONG cam ung (phimMem) - phim da duoc doc o l(), day chi de phong */
    public void a(int n, int e) {
        if (n != NUT_GIUA && n != NUT_PHAI) {
            super.a(n, e);
        }
    }

    /** may khong cam ung: ghi o thanh phim mem phim giua / phim phai dang lam gi (truoc day phim phai bo bai ma khong ghi gi) */
    private void phimMem(PkCanh c) {
        if (main.a.H || VeBan.hd() || kx.l) {
            return;
        }
        String a = null, b = null;
        if (luotMinh(c)) {
            a = mo && c.den > 0 ? "T\u1ed1" : c.can == 0 ? "Xem" : "Theo";
            b = mo ? "\u0110\u00f3ng" : "B\u1ecf b\u00e0i";
        } else if (coTruoc(c)) {
            a = "Xem / B\u1ecf";
        }
        if (a != chuGiua || (a == null) != (this.ad == null)) {
            chuGiua = a;
            this.ad = a == null ? null : new by(a, NUT_GIUA);
        }
        if (b != chuPhai || (b == null) != (this.ae == null)) {
            chuPhai = b;
            this.ae = b == null ? null : new by(b, NUT_PHAI);
        }
    }

    private void phim(PkCanh c) {
        long nay = PkGio.nay();
        boolean moiToi = nay < c.luotLuc + 150, doi = nay < doiNghia + BAM_DOI;     // vua toi luot ; bam doi phim vua doi nghia: lan hai bo qua
        if (main.a.a(5)) {
            if (nay < c.luotLuc + 450) {            // phim nay vua la o tick "Xem / Bo"
                return;
            }
            if (mo && c.den > 0) {
                gui(c, TO, mucTo);
            } else {
                gui(c, THEO, 0);
            }
        } else if (main.a.a(13)) {
            if (mo) {
                dongTo();
            } else if (!moiToi && !doi) {
                gui(c, BO, 0);
            }
        } else if (c.den > 0) {
            int d = mo ? main.a.d[2] ? 1 : main.a.d[8] ? -1 : 0 : 0;        // giu phim: chay tiep
            if (d == 0) {
                giu = nay + 400;
            } else if (nay >= giu) {
                giu = nay + 70;
                dat(c, tangMuc(c, d));
            }
            if (main.a.a(6)) {
                if (!mo) {
                    moTo(c);
                } else if (!doi) {
                    gui(c, TO, mucTo);
                }
            } else if (main.a.a(2)) {
                if (mo) {
                    dat(c, tangMuc(c, 1));
                } else {
                    moTo(c);
                }
            } else if (main.a.a(8)) {
                if (mo) {
                    dat(c, tangMuc(c, -1));
                }
            } else if (main.a.a(4)) {
                dongTo();
            }
        }
    }

    private void dongTo() {
        mo = false;
        doiNghia = PkGio.nay();
    }

    private int tangMuc(PkCanh c, int dau) {
        int b = mucTo / 10;
        if (b < c.muLon) {
            b = c.muLon;
        }
        b = b / c.buoc * c.buoc;
        return mucTo + dau * (b < 1 ? 1 : b);
    }

    private void moTo(PkCanh c) {
        mo = true;
        doiNghia = PkGio.nay();
        dat(c, c.tu);
    }

    /** dat muc to, kep trong khoang hop le, tinh lai vi tri nut truot (thang binh phuong: phan nho de chinh) */
    private void dat(PkCanh c, int v) {
        if (v < c.tu) {
            v = c.tu;
        }
        if (v > c.den) {
            v = c.den;
        }
        mucTo = v;
        long r = c.den - c.tu;
        truot = r <= 0 ? 1000 : can2((long) (v - c.tu) * 1000000 / r);
    }

    private static int can2(long v) {
        long a = 0;
        for (int i = 10; i >= 0; i--) {
            long b = a + (1 << i);
            if (b * b <= v) {
                a = b;
            }
        }
        return (int) a;
    }

    private void keo(PkCanh c, PkCho x) {
        int p = (main.a.h - x.sx) * 1000 / x.sw;
        p = p < 0 ? 0 : p > 1000 ? 1000 : p;
        long r = c.den - c.tu, v = c.tu + r * p / 1000 * p / 1000;
        if (p < 985) {
            v = (v + c.buoc / 2) / c.buoc * c.buoc;
        } else {
            v = c.den;
        }
        mucTo = (int) (v < c.tu ? c.tu : v > c.den ? c.den : v);
        truot = p;
    }

    /** co hien o tick "Xem / Bo" khong */
    boolean coTruoc(PkCanh c) {
        return c != null && !kx.l && c.ket < 0 && c.soLuc == 0 && c.luot >= 0 && c.luot != c.minh && c.trong(c.minh) && !c.tatTay(c.minh) && c.lat1[c.minh] < 0
                && PkGio.nay() > c.chiaLuc + c.soNguoi * 190L + 700;                // da thay bai minh
    }

    /** cham nut: ngon tay phai cham xuong SAU khi nut mang nghia hien tai (moi mo / dong khung, vua toi luot) ; som hon thi nuot */
    private boolean bam(PkCanh c, int x, int y, int w, int h) {
        return VeBan.bam(x, y, w, h) && nhan >= doiNghia && nhan >= c.luotLuc + 150;
    }

    void dieuKhien() {
        PkCanh c = canh;
        if (c == null || kx.l) {
            return;
        }
        PkCho x = xep();
        if (coTruoc(c)) {
            if (VeBan.bam(x.ox, x.oy - 2, x.ow, x.nh + 4) && nhan > guiLuc + 700) {
                truoc = !truoc;
            }
            return;
        }
        if (!luotMinh(c)) {
            return;
        }
        if (mo && c.den > 0) {
            boolean trong = VeBan.trong(main.a.j, main.a.k, x.sx - 12, x.sy - 13, x.sw + 24, 24);
            if (main.a.e && trong) {
                keo(c, x);
                dangKeo = true;
                VeBan.dong(200);
                return;
            }
            if (main.a.f && dangKeo) {
                dangKeo = false;
                main.a.f = false;
                main.a.g = false;
                return;
            }
            int[] v = {c.x2, c.nua, c.ca, c.den};
            for (int i = 0; i < 4; i++) {
                if (bam(c, x.vx[i], x.vy[i] - 1, x.vw[i], x.vh + 3)) {
                    dat(c, v[i]);
                    return;
                }
            }
        }
        if (bam(c, x.nx[1], x.ny[1] - 1, x.nw[1], x.nh + 3)) {
            gui(c, THEO, 0);
        } else if (bam(c, x.nx[0], x.ny[0] - 1, x.nw[0], x.nh + 3)) {
            if (mo) {
                dongTo();
            } else if (nhan >= c.luotLuc + 450 && nhan >= doiNghia + BAM_DOI) {     // cho nay vua la o tick "Xem / Bo" hoac nut "Dong": bam nham luc no doi thi khong duoc thanh bo bai
                gui(c, BO, 0);
            }
        } else if (c.den > 0 && bam(c, x.nx[2], x.ny[2] - 1, x.nw[2], x.nh + 3)) {
            if (!mo) {
                moTo(c);
            } else if (nhan >= doiNghia + BAM_DOI) {
                gui(c, TO, mucTo);
            }
        }
    }

    // ------------------------------------------------------------------ ve

    void veBan(Graphics g) {
    }

    void veVan(Graphics g) {
    }

    public void b(Graphics g) {
        if (!kx.j) {
            super.b(g);
            return;
        }
        main.a.c(g);
        g.setClip(0, 0, main.a.m, main.a.n + main.a.T);
        PkCanh c = canh;                                // doc 1 lan: cach xep (PkCho) phai dung voi chinh canh nay
        PkCho x = xep(c);
        long nay = PkGio.nay();
        veNen(g, x);
        veNguoi(g, x, c, nay);
        if (c != null) {
            int de = -1;                                // man rat nho: bai lat cua nguoi ngoi tren de len the ten cua chinh nguoi do -> ve sau the ten
            for (int k = 0; k < x.so; k++) {            // theo cho ngoi, trai truoc phai sau: man rat hep bai 2 ben chong mep nhau van thay du goc tung la
                int i = c.o[k];
                if (i < 0) {
                    continue;
                }
                if (x.nho && k == 0 && c.choi(i) && c.lat1[i] >= 0) {
                    de = i;
                } else if (!x.laDe || c.lat1[i] < 0) {      // laDe: la da lat de len the ten -> ve sau the ten
                    veBaiKhac(g, x, c, i, nay);
                }
            }
            veCuoc(g, x, c, nay);
            veChung(g, x, c, nay);
            veHu(g, x, c, nay);
            for (int k = 0; k < x.so; k++) {
                if (c.o[k] >= 0 && c.o[k] != de) {
                    veTenLat(g, x, c, c.o[k], nay);
                }
            }
            for (int k = 0; k < x.so; k++) {
                if (c.o[k] >= 0) {
                    veThe(g, x, c, c.o[k], nay);
                }
            }
            if (de >= 0) {
                veBaiKhac(g, x, c, de, nay);
                veTenLat(g, x, c, de, nay);
            }
            for (int k = 0; x.laDe && k < x.so; k++) {
                if (c.o[k] >= 0 && c.lat1[c.o[k]] >= 0) {
                    veBaiKhac(g, x, c, c.o[k], nay);
                }
            }
            veTay(g, x, c, nay);
            veBay(g, x, c, nay);
            veRuy(g, x, c, nay);
            veTien(g, x, c, nay);
            veNut(g, x, c, nay);
        }
        for (int i = 0; i < kx.H; i++) {                // bong chat tren cung
            hn h = nguoi(i);
            if (h != null) {                            // nguoi ngoi tren da lat bai: bong ne sang phai 2 la
                boolean lat = !x.cot && !x.bay && c != null && c.lat1[i] >= 0 && c.cho[i] == 0;
                PkVe.bong(g, h, lat ? x.lx[0] + x.lb + PkCho.LR[0] + 3 : 0);
            }
        }
        main.a.c(g);
    }

    private void veNen(Graphics g, PkCho x) {
        int w = main.a.m, h = main.a.q > main.a.n ? main.a.q : main.a.n;
        Image a = nen;
        if (a == null || nenX != x) {
            nen = null;
            a = nenHong ? null : PkNen.lam(x, w, h);
            nenHong |= a == null;
            nen = a;
            nenX = x;
        }
        if (a != null) {
            g.drawImage(a, 0, 0, 0);
        } else {
            PkNen.ve(g, x, w, h);
        }
    }

    /**
     * nguoi: cho tren dung SAU ban (cat o mep ban: chan, thu cuoi, bong duoi dat khong hien len mat ni), 3 cho kia dung truoc ; van 5 - 7 nguoi: dung sau the ten.
     * Hao quang nguoi thang sau lung, nguoi da bo toi di. Dau van: truot tu cho ngoi o phong cho toi cho choi.
     */
    private void veNguoi(Graphics g, PkCho x, PkCanh c, long nay) {
        int[] o = c != null ? c.o : oCu, wt = kx.x;
        int day = main.a.n + main.a.T;
        for (int j = 0; j < x.thu.length; j++) {
            int k = x.thu[j], i = o[k];
            hn h = nguoi(i);
            if (h == null || c != null && h.w != c.ma[i]) {
                continue;                           // nguoi moi vao ghe cua nguoi vua roi: hien o phong cho
            }
            int nx = x.px[k], ny = x.py[k], w = wt != null && i < wt.length ? wt[i] : -1, vao = c == null || ghe == null || w < 0 || w >= ghe.length ? 1024 : PkVe.kep(nay - c.vaoLuc, 420);
            g.setClip(0, 0, main.a.m, vao < 1024 || x.cat[k] > day ? day : x.cat[k]);
            if (vao < 1024) {
                nx = PkVe.giua(ghe[w].a, nx, PkVe.vao(vao));
                ny = PkVe.giua(ghe[w].b, ny, PkVe.vao(vao));
            }
            if (c != null && c.soLuc > 0 && nay > c.soLuc + 200 && c.thang(i)) {
                int f = VeBan.hd() ? (int) (nay / 85 % 8) : 0;
                PkVe.o(g, "pk_hao", f % 4, f / 4, 92, 92, x.px[k] - 46, x.py[k] - 70);
            }
            PkVe.nguoi(g, h, nx, ny);
            if (c != null && !c.trong(i)) {
                PkVe.hinh(g, "pk_toi", x.px[k] - 30, x.py[k] - 54);
            }
        }
        g.setClip(0, 0, main.a.m, day);
    }

    private void veHu(Graphics g, PkCho x, PkCanh c, long nay) {
        int t = PkVe.kep(nay - c.huLuc, 380);
        int v = nay < c.huLuc ? c.huCu : PkVe.giua(c.huCu, c.hu, PkVe.em(t));
        if (v <= 0 || c.soLuc > 0 && nay > c.soLuc + 260) {
            return;                                 // chip da chay ve nguoi thang: cho nay la ruy bang
        }
        String s = VeBan.so(v);
        int n = PkVe.soChong(v, c.muLon), cr = n == 1 ? 8 : n == 2 ? 22 : 34;      // chip nam truoc dau trai cua tam nen
        int w = PkVe.rongSo(s, true), t0 = main.a.L.a("H\u0169"), rong = w + t0 + 26, l = x.hx - (rong + cr) / 2 + cr, hy = x.hy;
        if (x.bay) {                                // giua 2 cho dat cuoc: so dai qua thi viet gon, van dai thi bo chong chip
            if (rong + cr > x.hw) {
                s = PkVe.gon(v);
                rong += PkVe.rongSo(s, true) - w;
            }
            if (rong + cr > x.hw) {
                cr = 0;
            }
            if (rong > x.hw) {                      // man 176: bo ca chu "Hu"
                rong -= t0 + 4;
                t0 = 0;
            }
            l = x.hx - (rong + cr) / 2 + cr;
        } else if (x.nho) {
            for (int i = 0; i < N; i++) {
                if (i != c.minh && c.lat1[i] >= 0) {        // ban phim ao dang bat, bai da lat: hu xuong cho 3 nut
                    l = main.a.m - 4 - rong;
                    hy = x.my + 16;
                }
            }
        } else if (l > x.qx[0] - 12 - rong) {       // so dai: nhuong cho cho dat cuoc cua nguoi ngoi tren
            l = x.qx[0] - 12 - rong;
        }
        PkVe.ba(g, VeBan.anh("pk_hu"), 0, 21, 26, 8, 26, l, hy - 10, rong);
        if (t0 > 0) {
            PkVe.chu(g, "H\u0169", l + 11, hy - 8, 0);
        }
        PkVe.so(g, s, l + rong - 11, hy - 5, 1, true);
        // chip moi do vao: chong nay len mot chut
        int nay2 = t < 1024 && nay > c.huLuc ? VeBan.sin(t * 180 / 1024) * 2 / 1024 : 0;
        if (cr == 0) {
            return;
        }
        PkVe.dong(g, l + 9 - (n == 1 ? 8 : n == 2 ? 15 : 21), hy + 7 - nay2, v, c.muLon);
    }

    private void veCuoc(Graphics g, PkCho x, PkCanh c, long nay) {
        for (int k = 0; k < x.so; k++) {
            int i = c.o[k];
            if (i < 0) {
                continue;
            }
            int v = nay < c.cuocLuc[i] + 270 ? c.cuocCu[i] : c.cuoc[i];
            if (v > c.cuoc[i]) {
                v = c.cuoc[i];
            }
            if (v <= 0 || x.nho || !(k == 2 ? x.chip && x.chip2 : x.chip) || mo && x.cheCuoc(k)) {      // khung to dang mo de len cho nay
                continue;
            }
            PkVe.chong(g, x.qx[k], x.qy[k], v, c.muLon, x.chong);
            if (x.qn[k] == 2) {
                PkVe.chu(g, PkVe.gon(v), x.qx[k], x.qy[k] + 1, 2);
            } else {
                PkVe.chu(g, PkVe.gon(v), x.qn[k] == 0 ? x.qx[k] + 9 : x.qx[k] - 9, x.qy[k] - 13, x.qn[k]);
            }
        }
    }

    /** cho tay nguoi chia (nguoi cam nut) */
    private int chiaX(PkCho x, PkCanh c) {
        int k = c.cho[c.nut] < 0 ? 2 : c.cho[c.nut];
        return x.tx[k] + x.tw[k] / 2 - 10;
    }

    private int chiaY(PkCho x, PkCanh c) {
        return x.ty[c.cho[c.nut] < 0 ? 2 : c.cho[c.nut]] - 6;
    }

    private void veChung(Graphics g, PkCho x, PkCanh c, long nay) {
        int m = 0;
        boolean so = c.soLuc > 0 && c.an < 0;
        if (so) {
            for (int i = 0; i < N; i++) {
                if (c.thang[i] > 0) {
                    m |= c.nam[i] >> 2;
                }
            }
        }
        for (int lan = 0; lan < 2; lan++) {         // la nam im truoc, la dang bay / dang sang ve sau
            for (int i = 0; i < c.soChung; i++) {
                long d = nay - c.chungLuc[i];
                boolean sang = so && (m >> i & 1) != 0;
                if (d < 0 || (d < 620 || sang) != (lan == 1)) {
                    continue;
                }
                int p = PkVe.kep(d, 380), e = PkVe.nay(p), r = x.co < 0 ? PkCho.UR : PkCho.LR[x.co], h = x.co < 0 ? PkCho.UC : PkCho.LC[x.co];
                int px = PkVe.giua(chiaX(x, c) + PkCho.UR / 2 - r / 2, x.cx + i * x.cb, e), py = PkVe.giua(chiaY(x, c) + PkCho.UC / 2 - h / 2, x.cy, e) - VeBan.sin(p * 180 / 1024) * 10 / 1024;
                if (d < 230) {
                    PkVe.upBay(g, px + r / 2, py + h / 2, x.co, p);
                    continue;
                }
                int q = PkVe.vao(PkVe.kep(d - 230, 330));
                if (x.co < 0) {
                    veLaNho(g, px, py, c.chung[i], q, so, sang, nay - c.soLuc, i, x.nang, false);
                } else {
                    veLa(g, px, py, x.co, c.chung[i], q, so, sang, nay - c.soLuc, i, x.nang);
                }
            }
        }
    }

    /** 1 la dang lat (q) + luc so bai: la thuoc bo thang nhac len, vien vang ; la khac toi di */
    private static void veLa(Graphics g, int px, int py, int co, int la, int q, boolean so, boolean sang, long d, int thu, int nhac) {
        if (so && sang && d > 0) {
            py -= nhac * PkVe.nay(PkVe.kep(d - thu * 40, 300)) / 1024;
        }
        PkVe.lat(g, px, py, co, la, q);
        if (so && d > 0 && q >= 1024) {
            if (sang) {
                if (d > 120 + thu * 40) {
                    PkVe.sang(g, px, py, co);
                    PkVe.lapLanh(g, px, py, co, d, thu);
                }
            } else {
                PkVe.mo(g, px, py, co);
            }
        }
    }

    /** bai cua nguoi khac: chia, up, bo (truot ra giua roi nghieng mat), lat ngua */
    private void veBaiKhac(Graphics g, PkCho x, PkCanh c, int i, long nay) {
        if (i == c.minh || !c.choi(i) || c.thu[i] < 0) {
            return;
        }
        int k = c.cho[i];
        boolean ngua = c.lat1[i] >= 0 && nay >= c.latLuc[i];
        if (!c.trong(i) && !ngua) {
            int t = PkVe.kep(nay - c.viecLuc[i], 420);
            if (t >= 1024) {
                return;
            }
            int e = PkVe.vao(t), w = PkCho.UR - (t > 512 ? PkCho.UR * (t - 512) / 512 : 0);
            for (int j = 0; j < 2; j++) {
                PkVe.upHep(g, PkVe.giua(x.ux[k] + j * PkCho.UB, x.hx - 10 + j * 5, e * 6 / 10), PkVe.giua(x.uy[k], x.cy + 12, e * 6 / 10), w);
            }
            return;
        }
        boolean so = c.soLuc > 0 && c.an < 0;
        for (int j = 0; j < 2; j++) {
            long d = nay - c.chiaLuc - (c.thu[i] + j * c.soNguoi) * 95L;
            if (d < 0) {
                continue;
            }
            if (ngua) {
                int q = PkVe.vao(PkVe.kep(nay - c.latLuc[i] - j * 90, 340)), lx = x.lx[k] + j * x.lb, ly = x.ly[k];
                int e = PkVe.em(PkVe.kep(nay - c.latLuc[i], 220)), la = j == 0 ? c.lat1[i] : c.lat2[i];
                boolean sang = (c.nam[i] >> j & 1) != 0 && c.thang[i] > 0;
                if (x.laNho) {                          // man chat (5 - 7 nguoi): lat ngay tai cho bang la nho
                    veLaNho(g, PkVe.giua(x.ux[k] + j * PkCho.UB, lx, e), ly, la, q, so, sang, nay - c.soLuc, 5 + j, x.ln[k], !so && !c.trong(i));
                    continue;
                }
                veLa(g, PkVe.giua(x.ux[k] + j * PkCho.UB, lx, e), PkVe.giua(x.uy[k], ly, e), 0, la, q, so, sang, nay - c.soLuc, 5 + j, x.ln[k]);
                if (!so && !c.trong(i) && q >= 1024) {  // da roi ban luc bai dang mo
                    PkVe.mo(g, lx, ly, 0);
                }
            } else {
                int p = PkVe.kep(d, 340), e = PkVe.nay(p);
                PkVe.up(g, PkVe.giua(chiaX(x, c), x.ux[k] + j * PkCho.UB, e), PkVe.giua(chiaY(x, c), x.uy[k] + j, e) - VeBan.sin(p * 180 / 1024) * 8 / 1024, -1);
            }
        }
    }

    /** nhu veLa, la nho 20 x 27 */
    private static void veLaNho(Graphics g, int px, int py, int la, int q, boolean so, boolean sang, long d, int thu, int nhac, boolean mo) {
        if (so && sang && d > 0) {
            py -= nhac * PkVe.nay(PkVe.kep(d - thu * 40, 300)) / 1024;
        }
        PkVe.latNho(g, px, py, la, q);
        if (q >= 1024 && so && sang && d > 120 + thu * 40) {
            PkVe.sangNho(g, px, py);
        } else if (q >= 1024 && (mo || so && !sang && d > 0)) {
            PkVe.moNho(g, px, py);
        }
    }

    /** ten bai (so bai) / co hoi thang (dang mo not) tren chan 2 la da lat : ve sau bai chung de khong bi che. Van 5 - 7 nguoi: ten bai nam trong the ten (veThe) */
    private void veTenLat(Graphics g, PkCho x, PkCanh c, int i, long nay) {
        int k = c.cho[i];
        if (i != c.minh && c.choi(i) && c.lat1[i] >= 0 && nay > c.latLuc[i] + 380 && c.tenLat[i].length() > 0) {
            int ty = x.ly[k] + PkCho.LC[0] - 11 + (c.pt[i] >= 0 ? 0 : x.nd[k]), tx = x.lx[k] + (PkCho.LR[0] + x.lb) / 2;
            int pt = nay < c.ptLuc ? c.ptCu[i] : c.pt[i];
            if (x.bay) {
                if (c.pt[i] < 0) {
                    return;
                }
                if (x.laNho) {                      // la nho: co hoi thang nam o cho dat cuoc (luc nay trong) ; khong co cho do thi de len dong tien cua the ten
                    tx = x.chip ? x.qn[k] == 1 ? x.qx[k] - 9 : x.qx[k] + 9 : x.tx[k] + x.tw[k] / 2;
                    ty = x.chip ? x.qy[k] - 12 : x.ty[k] + PkCho.TC - 12;
                }
            }
            if (c.pt[i] >= 0) {
                if (pt >= 0 && c.soLuc == 0) {
                    PkVe.nhan(g, pt >= 50 ? 2 : pt >= 20 ? 3 : 0, pt + "%", tx, ty);
                }
            } else {
                String s = PkVe.gonTen(c.tenLat[i], x.nr[k]);
                if ((k & 1) != 0 && ty < x.ty[k] + PkCho.TC && ty + 13 > x.ty[k]) {     // ngang voi the ten cua nguoi do: nep vao trong, the ten ve sau khong che mat la kem
                    int r = main.a.L.a(s) / 2 + 8, l = x.tx[k] + (k == 1 ? PkCho.TR + r : -r);
                    tx = k == 1 ? (tx > l ? tx : l) : tx < l ? tx : l;
                }
                PkVe.nhan(g, c.soLuc > 0 && c.an < 0 && c.thang[i] > 0 ? 3 : 0, s, tx, ty);
            }
        }
    }

    private void veThe(Graphics g, PkCho x, PkCanh c, int i, long nay) {
        if (!c.choi(i)) {
            return;
        }
        int k = c.cho[i], tx = x.tx[k], ty = x.ty[k], tw = x.tw[k], cx = tx + tw / 2;
        boolean luot = c.luot == i && !kx.l, thang = c.soLuc > 0 && nay > c.soLuc && c.thang(i), bo = !c.trong(i), khac = x.bay && i != c.minh;
        PkVe.the(g, tx, ty, tw, thang ? 3 : luot ? 1 : bo ? 2 : 0);
        cs f = i == c.minh ? main.a.P : main.a.Q;
        if (khac && !x.laDe && c.soLuc > 0 && c.an < 0 && c.lat1[i] >= 0 && c.pt[i] < 0 && nay > c.latLuc[i] + 380 && c.tenLat[i].length() > 0) {
            PkVe.chu(g, tenGon(c, i, tw - 8), cx, ty - 1, 2);   // van 5 - 7 nguoi, so bai: ten bai nam o dong ten
        } else {
            f.a(g, tenNguoi(c, i, f, tw - 8), cx, ty + 3, 2);
        }
        String s;
        int doi = c.doi[i];
        if (c.ket >= 0 && nay >= c.ketLuc + (khac ? 0 : TIEN_ROI)) {       // dong tien bay da roi vao the ; nguoi khac o ban 5 - 7 nguoi: ghi thang vao the
            s = doi > 0 ? "+" + PkVe.gon(doi) : PkVe.gon(doi);
        } else {                                    // chip cua hu chay toi: so tang dan
            doi = 0;
            int v = c.con[i];
            int t = c.soLuc > 0 && c.thang[i] > 0 ? PkVe.em(PkVe.kep(nay - c.soLuc - (c.an >= 0 ? 500 : 850), 700)) : 0;
            if (t > 0) {                            // chi lam tron luc so dang chay (truoc do 800 -> 798: chua lat bai da lo ai thang)
                v = PkVe.giua(v, v + c.thang[i], t);
                int b = c.thang[i] / 200;
                if (b > 1 && t < 1024) {
                    v = v / b * b < c.con[i] ? c.con[i] : v / b * b;
                }
            }
            s = PkVe.gon(v);
        }
        int nhun = c.ket >= 0 ? VeBan.sin(PkVe.kep(nay - c.ketLuc - (khac ? 0 : TIEN_ROI), 260) * 180 / 1024) * 2 / 1024 : 0;
        PkVe.so(g, s, cx, ty + 14 + nhun, 2, khac && doi > 0 && VeBan.hd() && PkVe.rongSo(s, true) <= tw - 6);
        if (luot) {
            long con = c.han - nay;
            int ph = con >= c.msDay ? 1000 : con <= 0 ? 0 : (int) (con * 1000 / c.msDay);
            PkVe.vong(g, tx, ty, tw, ph, con < 5000 ? 2 : ph < 500 ? 1 : 0, nay);
        }
        // mu nho / lon goc trai duoi, nut chia bai goc phai duoi (van moi: truot tu nguoi chia truoc sang)
        if (c.soLuc == 0 && c.soChung == 0 && (i == c.nho || i == c.lon)) {
            boolean goc = k == 2 && x.cot && VeBan.hd();        // nhan 12+ cua game nam ngay duoi goc nay
            PkVe.o(g, "pk_mu", i == c.nho ? 0 : 1, 0, 18, 12, goc ? tx - 10 : tx < 5 ? 0 : tx - 5, ty + PkCho.TC - (goc ? 16 : 7));
        }
        if (i == c.nut) {
            int dx = tx + tw - 11, dy = ty + PkCho.TC - 11, t = PkVe.kep(nay - c.chiaLuc + 250, 520), kc = c.nutCu >= 0 ? c.cho[c.nutCu] : -1;
            if (kc >= 0 && t < 1024) {
                int e = PkVe.nay(t);
                dx = PkVe.giua(x.tx[kc] + x.tw[kc] - 11, dx, e);
                dy = PkVe.giua(x.ty[kc] + PkCho.TC - 11, dy, e) - VeBan.sin(t * 180 / 1024) * 14 / 1024;
            }
            PkVe.hinh(g, "pk_d", dx, dy);
        }
        long conLai = c.han - nay;
        if (luot && conLai < 5000 && conLai > 0 && nay >= c.luotLuc) {     // 5 giay cuoi: so dem nguoc, nay nhe moi giay
            PkVe.nhan(g, 4, String.valueOf(conLai / 1000 + 1), x.nhN[k] == 2 ? cx : x.nhN[k] == 0 ? x.nhX[k] + 16 : x.nhX[k] - 16, x.nhY[k] + 5 - 5 * PkVe.nay(PkVe.kep(1000 - conLai % 1000, 220)) / 1024);
        } else {
            veNhan(g, x, c, i, k, nay);
        }
        if (thang) {
            PkVe.saoVan(g, cx, ty + 8, 12, PkVe.kep(nay - c.soLuc - 700, 1300), 62, true, i + 3);
        }
    }

    /** ten nguoi / ten bai da cat cho vua the ten: cat 1 lan roi giu (khoi tao chuoi moi moi khung hinh) */
    private final String[] catTu = new String[2 * N], catRa = new String[2 * N];
    private final int[] catRong = new int[2 * N];

    private String tenNguoi(PkCanh c, int i, cs f, int rong) {
        String s = c.nguoi[i];
        if (catTu[i] != s || catRong[i] != rong) {
            catRa[i] = PkVe.cat(f, s, rong);
            catRong[i] = rong;
            catTu[i] = s;
        }
        return catRa[i];
    }

    private String tenGon(PkCanh c, int i, int rong) {
        String s = c.tenLat[i];
        int k = N + i;
        if (catTu[k] != s || catRong[k] != rong) {
            catRa[k] = PkVe.gonTen(s, rong);
            catRong[k] = rong;
            catTu[k] = s;
        }
        return catRa[k];
    }

    /** nhan viec vua lam: hien ra nay nhe, "Tat tay" sang len tung nhip */
    private void veNhan(Graphics g, PkCho x, PkCanh c, int i, int k, long nay) {
        int v = c.viec[i], mau;
        long tu = c.viecLuc[i];
        String s;
        if (v == 0 && nay < c.nhanHet[i]) {         // nuoc cuoi vong: con giu nhan
            v = c.nhanCu[i];
            tu = c.nhanLuc[i];
        }
        boolean coSo = x.nho || !(k == 2 ? x.chip && x.chip2 : x.chip);     // khong co cho ve chip dat cuoc: so tien nam trong nhan
        if (v == 1) {
            s = "B\u1ecf";
            mau = 0;
        } else if (v == 2) {
            s = "Xem";
            mau = 1;
        } else if (v == 3) {
            s = coSo ? "Theo " + PkVe.gon(c.viecSo[i]) : "Theo";
            mau = 2;
        } else if (v == 4) {
            s = "T\u1ed1 " + PkVe.gon(c.viecSo[i]);
            mau = 3;
        } else if ((v == 6 || v == 7) && x.bay && coSo && c.cuoc[i] > 0) {
            s = "M\u00f9 " + PkVe.gon(c.cuoc[i]);
            mau = 0;
        } else if (v == 5) {
            s = "T\u1ea5t tay";
            mau = 4;
        } else if (v == 8) {
            s = "R\u1eddi b\u00e0n";
            mau = 0;
        } else {
            return;
        }
        if (c.ket >= 0 && (v != 8 || !x.bay && k == 0 && nay < c.ketLuc + TIEN_ROI) || c.soLuc > 0 && c.an < 0 && v > 1 && v < 8) {
            return;                                 // so bai: nhuong cho ten bai ; ghe tren: dong tien bay dung cho nhan nay
        }
        if (x.bay && (i != c.minh && c.lat1[i] >= 0 && nay >= c.latLuc[i] || mo && x.cheNhan(k))) {
            return;                                 // cho nay la bai da lat / khung chon muc to
        }
        int cx = x.nhX[k], y = x.nhY[k];
        if (x.nhN[k] != 2) {
            int r = PkVe.rongNhan(s);
            if (r > x.nhR[k] && v >= 3 && v <= 5) {             // qua chat: chi con so tien (mau nhan van cho biet theo / to)
                s = v == 5 ? "H\u1ebft" : PkVe.gon(c.viecSo[i]);
                r = PkVe.rongNhan(s);
            }
            cx += x.nhN[k] == 0 ? r / 2 : -(r / 2);
        }
        long d = nay - tu;
        int t = PkVe.kep(d, 260), no = 8 - 8 * PkVe.nay(t) / 1024;
        if (v == 5 && d < 1000) {
            PkVe.saoVan(g, cx, y + 8, 14, PkVe.kep(d, 800), 54, false, i);
        }
        if (v == 5 && VeBan.hd() && c.soLuc == 0) {
            int p = VeBan.sin((int) (nay / 3 % 360));           // quang do vang tho quanh nhan
            int w = main.a.L.a(s) / 2 + 6 + (p > 0 ? 1 : 0);
            HdUi.kieu(g, 5, cx - w, y + no, 2 * w, 13, 6, p > 0 ? 0xFFB020 : 0xF03A20);
        }
        PkVe.nhan(g, mau, s, cx, y + no);
    }

    private void veTay(Graphics g, PkCho x, PkCanh c, long nay) {
        boolean bo = !c.trong(c.minh), so = c.soLuc > 0 && c.an < 0 && !bo;
        int ha = bo ? 7 * PkVe.vao(PkVe.kep(nay - c.viecLuc[c.minh], 300)) / 1024 : 0;
        for (int j = 0; j < 2; j++) {
            long d = nay - c.chiaLuc - (c.thu[c.minh] + j * c.soNguoi) * 95L;
            if (d < 0) {
                continue;
            }
            int t = PkVe.kep(d, 400), p = PkVe.nay(t), r = PkCho.LR[x.cm], h = PkCho.LC[x.cm];
            int px = PkVe.giua(chiaX(x, c) + PkCho.UR / 2 - r / 2, x.mx + j * x.mb, p), py = PkVe.giua(chiaY(x, c) + PkCho.UC / 2 - h / 2, x.my + (j == 0 ? 1 : 0), p) - VeBan.sin(t * 180 / 1024) * 10 / 1024 + ha;
            if (t < 700) {
                PkVe.upBay(g, px + r / 2, py + h / 2, x.cm, t);
                continue;
            }
            int la = j == 0 ? c.la1 : c.la2, q = PkVe.vao(PkVe.kep(nay - c.chiaLuc - c.soNguoi * 190L - 260 - j * 110, 340));
            veLa(g, px, py, x.cm, la, q, so, (c.nam[c.minh] >> j & 1) != 0 && c.thang[c.minh] > 0, nay - c.soLuc, 5 + j, x.nc);
            if (bo && q >= 1024) {
                PkVe.mo(g, px, py, x.cm);
            }
        }
        String s = nay > c.tenLuc || c.soLuc > 0 ? c.ten : c.tenCu;
        boolean ruy = c.soLuc > 0 && nay > c.soLuc + 380;       // nhuong cho cho ruy bang
        if (bo) {
            s = c.ket >= 0 || ruy ? "" : "\u0110\u00e3 b\u1ecf b\u00e0i";
        } else if (c.an >= 0 && ruy && !x.cot) {
            s = "";
        }
        int va = s.indexOf(" v\u00e0 ");
        if (x.cot && va > 0 && va < 3) {            // man hep: "A va K cung chat" -> "A-K cung chat"
            s = s.substring(0, va) + "-" + s.substring(va + 4);
        }
        if (s.length() > 0 && nay > c.chiaLuc + c.soNguoi * 190L + 700) {
            int rong = PkCho.LR[x.cm] + x.mb + 14, w = main.a.L.a(s), dau = main.a.L.a("B\u1ea1n c\u00f3: ");
            if (!bo && !so && w + dau + 12 <= rong + 40 && x.bcy < x.my) {
                s = "B\u1ea1n c\u00f3: " + s;
                w += dau;
            }
            s = PkVe.gonTen(s, x.cot || so ? rong : rong + 40);
            w = main.a.L.a(s) + 14;
            if (so) {                               // so bai: ten bai de len chan 2 la (nhu bai cua nguoi khac)
                PkVe.nhan(g, c.thang[c.minh] > 0 ? 3 : 0, s, x.bcx, x.my + PkCho.LC[x.cm] - 14);
            } else {
                int l = x.bcx - w / 2;
                if (mo && x.gx > x.bcx && l + w > x.gx - 2) {
                    l = x.gx - 2 - w;               // khung chon muc to dang mo ben canh
                }
                PkVe.kinh(g, l, x.bcy, w, 14, 7);
                PkVe.chu(g, s, l + w / 2, x.bcy, 2);
            }
        }
        int pt = nay < c.ptLuc ? c.ptCu[c.minh] : c.pt[c.minh];
        if (pt >= 0 && c.soLuc == 0) {
            PkVe.nhan(g, pt >= 50 ? 2 : pt >= 20 ? 3 : 0, pt + "%", x.mx + x.mb + PkCho.LR[x.cm] - 13, x.my + 2);
        }
    }

    private void veBay(Graphics g, PkCho x, PkCanh c, long nay) {
        PkBay[] a = bay;
        for (int i = 0; i < a.length; i++) {
            PkBay b = a[i];
            long d = nay - b.t0;
            if (d < 0 || d >= b.dai) {
                continue;
            }
            int t = PkVe.kep(d, b.dai), p = PkVe.vao(t);
            int px = PkVe.giua(diemX(x, b.tu), diemX(x, b.den) + b.lx, p), py = PkVe.giua(diemY(x, b.tu), diemY(x, b.den) + b.ly, p) - VeBan.sin(t * 180 / 1024) * b.cao / 1024;
            if (b.so < 0) {
                PkVe.chip(g, px, py, -1 - b.so);
            } else {
                PkVe.chong(g, px, py, b.so, c.muLon, 5);
            }
        }
    }

    /** chu cua hinh pk_ten (cho hep: viet bang phong game) */
    private static final String[] TEN_BAI = {"M\u1eadu th\u1ea7u", "\u0110\u00f4i", "Th\u00fa", "S\u00e1m c\u00f4", "S\u1ea3nh", "Th\u00f9ng", "C\u00f9 l\u0169", "T\u1ee9 qu\u00fd", "Th\u00f9ng ph\u00e1 s\u1ea3nh", "Th\u1eafng", "Chia h\u0169"};

    /** ruy bang ten bai cua nguoi thang o cho cua hu: no ra tu giua */
    private void veRuy(Graphics g, PkCho x, PkCanh c, long nay) {
        if (c.soLuc == 0 || x.nho && c.an < 0) {    // man rat nho: ruy bang se che bai da lat, ten bai da co tren bai
            return;
        }
        long d = nay - c.soLuc - 420;
        if (d < 0) {
            return;
        }
        int so = 0, k = 9;
        for (int i = 0; i < N; i++) {
            if (c.thang[i] > 0) {
                so++;
                k = c.an >= 0 ? 9 : c.loaiThang;
            }
        }
        if (so > 1) {
            k = 10;
        }
        String chu = null;
        if (c.an >= 0 && c.an != c.minh && k == 9) {    // moi nguoi bo het, nguoi khac an hu: "Thang" tren may nguoi thua de hieu lam -> ghi ten
            chu = " th\u1eafng";
            chu = PkVe.cat(main.a.L, c.nguoi[c.an], (x.rw < 176 ? x.rw : 176) - (x.bay && x.rw < 150 ? 14 : 42) - main.a.L.a(chu)) + chu;
        }
        if (x.bay && x.rw < 150 && (chu != null || k == 8 || x.rw < 106)) {        // cot giua hep: dai ruy bang khong du cho -> nhan cam
            PkVe.nhan(g, 3, chu != null ? chu : PkVe.cat(main.a.L, TEN_BAI[k], x.rw - 10), x.rx, x.ry + 14 - 6 * PkVe.nay(PkVe.kep(d, 420)) / 1024);
            return;
        }
        int day = chu != null ? main.a.L.a(chu) + 42 : k == 8 ? 176 : k == 0 || k == 7 || k == 10 ? 140 : 126;
        int rong = (day < 126 ? 126 : day) * PkVe.nay(PkVe.kep(d, 420)) / 1024;
        if (rong > x.rw) {
            rong = x.rw;
        }
        if (rong > 56) {
            PkVe.ruy(g, x.rx, x.ry, rong, k, chu, d);
            if (k >= 5 && k < 9) {                  // thung tro len: phao sao
                PkVe.saoVan(g, x.rx, x.ry + 14, 24, PkVe.kep(d - 160, 1500), 120, true, k);
            }
        }
    }

    /** tien thang / thua tung nguoi (du tung xu) bay len tren dau ; thay chu tien bay cua game (goi 52) von de len ten bai */
    private void veTien(Graphics g, PkCho x, PkCanh c, long nay) {
        // bo ngay truoc khi main.a ve chung (doi toi nhip sau thi chu loe len 1-2 khung) ; lam lai bao nhieu lan cung vay, vong lap game dang cho serviceRepaints
        if (c.soLuc > 0 && main.a.ac.size() > 0) {
            main.a.ac.removeAllElements();
        }
        long d = nay - c.ketLuc;
        if (c.ket < 0 || d >= TIEN_ROI) {
            return;
        }
        int len = PkVe.nay(PkVe.kep(d, 420)), roi = PkVe.kep(d - TIEN_ROI + 280, 280);
        roi = (int) ((long) roi * roi / 1024);
        for (int k = 0; k < x.so; k++) {
            int i = c.o[k], v = i < 0 ? 0 : c.doi[i];
            if (v == 0 || !c.choi(i) || x.bay && k != 2) {      // van 5 - 7 nguoi: tien cua nguoi khac ghi ngay trong the ten
                continue;
            }
            String s = (v > 0 ? "+" : "") + VeBan.so(v);
            boolean vang = v > 0 || !VeBan.hd();    // ban thuong: phong co vien toi cho ca hai
            if (PkVe.rongSo(s, vang) + 12 > x.fw[k]) {
                s = (v > 0 ? "+" : "") + VeBan.gon(v);
            }
            int r = PkVe.rongSo(s, vang) / 2 + 6, fx = x.fx[k];
            if (k == 2 && x.kieu == PkCho.NGANG && !x.cot && fx + r > x.mx - 3) {
                fx = x.mx - 3 - r;                  // khong de len 2 la cua minh
            }
            fx = PkVe.giua(PkVe.giuaMan(fx, r), x.tx[k] + x.tw[k] / 2, roi);
            int fy = PkVe.giua(x.fy[k] + 18 - 14 * len / 1024, x.ty[k] + 13, roi);
            if (roi < 700) {
                PkVe.kinh(g, fx - r, fy - 2, 2 * r, 14, 7);
            }
            PkVe.so(g, s, fx, fy, 2, vang);
        }
    }

    // ------------------------------------------------------------------ nut

    private void nut(Graphics g, PkCho x, int i, int mau, String chu, String so, boolean bat, int lun) {
        int y = x.ny[i] + lun, w = x.nw[i], h = x.nh;
        if (bat && VeBan.giu(x.nx[i], x.ny[i] - 1, w, h + 3)) {
            y++;
            mau = mau >> 1 & 0x7F7F7F | 0x202020;
        }
        VeBan.nut(g, x.nx[i], y, w, h, mau, null, bat);
        int cx = x.nx[i] + w / 2;
        if (so == null) {
            PkVe.chu(g, chu, cx, y + h / 2 - 8, 2);
        } else if (h >= 30) {
            PkVe.chu(g, chu, cx, y + h / 2 - 15, 2);
            PkVe.so(g, so, cx, y + h / 2 + 1, 2, i != 2 || !VeBan.hd());     // nut cam (HD): so trang cho ro
        } else {
            String t = chu + " " + so;
            PkVe.chu(g, w < 70 && main.a.L.a(t) > w - 4 ? so : t, cx, y + h / 2 - 8, 2);
        }
    }

    private void veNut(Graphics g, PkCho x, PkCanh c, long nay) {
        if (kx.l || VeBan.hd() && !dangChoi()) {            // HD: MENU / bang luat / o chat dang mo co nut rieng o day ("Dong", "Chat"...) -> tam cat nut cua minh
            return;
        }
        if (coTruoc(c)) {
            int w = main.a.L.a("Xem / B\u1ecf") + 18, y = x.oy, h = x.nh, bx = x.ox + (x.ow - w) / 2;
            VeBan.nut(g, x.ox, y, x.ow, h, truoc ? 0x2C88E2 : 0x3E6470, null, true);
            PkVe.o(g, "pk_tich", truoc ? 1 : 0, 0, 16, 16, bx - 2, y + h / 2 - 8);
            PkVe.chu(g, "Xem / B\u1ecf", bx + 16, y + h / 2 - 8, 0);
            return;
        }
        if (c.luot != c.minh || c.luot < 0 || nay < c.luotLuc) {
            return;
        }
        boolean bat = luotMinh(c), to = bat && c.den > 0;
        int lun = 46 - 46 * PkVe.nay(PkVe.kep(nay - c.luotLuc, 300)) / 1024;
        if (!x.cot) {                               // thanh thoi gian ngay tren hang nut
            long con = c.han - nay;
            int l = x.nx[0] + 3, w = x.nx[2] + x.nw[2] - 3 - l, ph = con >= c.msDay ? w : con <= 0 ? 0 : (int) (con * w / c.msDay), y = x.ny[0] - 4 + lun;
            int m = con < 5000 ? 0xFF3A2C : con * 2 < c.msDay ? 0xFFC22E : 0x3BE86A;
            if (!mo || !to) {
                g.setColor(0x06202A);
                g.fillRoundRect(l - 1, y - 1, w + 2, 4, 4, 4);
                g.setColor(m);
                g.fillRoundRect(l, y, ph < 2 ? 2 : ph, 2, 2, 2);
                PkVe.o(g, "pk_tia", (int) (nay / 60 % 3), 0, 15, 15, l + ph - 7, y - 6);
            }
        }
        nut(g, x, 0, mo ? 0x6E8294 : 0xD2433C, mo ? "\u0110\u00f3ng" : "B\u1ecf b\u00e0i", null, bat, lun);
        nut(g, x, 1, 0x2BA84E, c.can == 0 ? "Xem" : "Theo", c.can == 0 ? null : VeBan.gon(c.can), bat, lun);
        boolean tat = mo && to && mucTo >= c.den;    // het chip: noi ro la tat tay
        nut(g, x, 2, 0xF2921C, tat ? "T\u1ea5t tay" : "T\u1ed1", mo && to && (!tat || x.nh >= 30) ? VeBan.gon(mucTo) : null, to, lun);
        if (!main.a.H && !VeBan.hd() && to && !mo) {    // khong cam ung: phim phai mo khung to
            int mx = x.nx[2] + x.nw[2] - 12, my = x.ny[2] + x.nh / 2 + lun;
            g.setColor(0xFFFFFF);
            g.fillTriangle(mx, my - 4, mx, my + 4, mx + 6, my);
        }
        if (mo && to) {
            veTo(g, x, c, nay);
        }
    }

    /** khung chon muc to: so tien chay theo nut truot, thanh truot, 4 nut nhanh */
    private void veTo(Graphics g, PkCho x, PkCanh c, long nay) {
        PkVe.kinh(g, x.gx, x.gy, x.gw, x.gh, 8);
        boolean hep = x.vw[0] < 34;
        String[] s = {"x2", hep ? "1/2" : "1/2 h\u0169", "H\u0169", hep ? "H\u1ebft" : "T\u1ea5t tay"};
        int[] v = {c.x2, c.nua, c.ca, c.den};
        for (int i = 0; i < 4; i++) {
            VeBan.nut(g, x.vx[i], x.vy[i], x.vw[i], x.vh, v[i] == mucTo ? 0xE0872A : i == 3 ? 0xB8323A : 0x2C6FA8, null, true);
            PkVe.chu(g, s[i], x.vx[i] + x.vw[i] / 2, x.vy[i] + x.vh / 2 - 8, 2);
        }
        int kx0 = x.sx + x.sw * truot / 1000;
        g.setColor(0x020C10);
        g.fillRoundRect(x.sx - 3, x.sy - 3, x.sw + 6, 7, 7, 7);
        g.setColor(0x35505A);
        g.fillRoundRect(x.sx - 2, x.sy - 2, x.sw + 4, 5, 5, 5);
        g.setColor(0xF7B531);
        g.fillRoundRect(x.sx - 2, x.sy - 2, kx0 - x.sx + 4, 5, 5, 5);
        g.setColor(0xFFE28A);
        g.fillRect(x.sx, x.sy - 1, kx0 - x.sx, 1);
        PkVe.hinh(g, "pk_num", kx0 - 12, x.sy - 12);
        String t = VeBan.so(mucTo);
        int r = PkVe.rongSo(t, true) / 2 + 4, tx = kx0 < x.gx + r ? x.gx + r : kx0 > x.gx + x.gw - r ? x.gx + x.gw - r : kx0;
        if (x.sy - 23 < x.gy) {                     // khung thap: so tien nho len tren mep khung (len bai chung) -> co nen rieng
            PkVe.kinh(g, tx - r, x.sy - 24, 2 * r, 15, 6);
        }
        PkVe.so(g, t, tx, x.sy - 21, 2, true);
    }
}
