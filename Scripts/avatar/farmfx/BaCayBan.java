import java.io.DataInputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban choi To 3 Cay (Lieng) - ban 68. Goi tin: dau lop avatar.play.songbai.BaCay. May chu quyet het, app chi ve va gui nuoc di.
 * Khung giong PokerBan (dong ho, hang doi goi, nut, khung to) ; khac: 3 la, khong bai chung, dong chip o giua, la thu ba "nan" (tu keo hoac tu mo).
 * Ban 72: 7 ghe. Ghe nao ngoi cho nao tren man chot luc bat dau van (T3Canh.cho = KhungBan.xepGhe) ; tu 5 nguoi thi T3Cho xep kieu 7 cho.
 * Luong mang doc goi -> hang doi 'cho' ; vong lap game (nhip) lam tung goi theo thu tu, cach nhau dung thoi gian hoat hinh -> doi 'canh' ;
 * luong ve chi doc 'canh' + 'bay'. Khong doi trang thai trong luc ve.
 */
public final class BaCayBan extends KhungBan {
    /** nuoc di gui may chu */
    private static final int BO = 1, THEO = 2, TO = 3;
    /** dong tien thang / thua treo tren dau bao lau roi roi vao the ten (ms) */
    private static final int TIEN_ROI = 2500;
    /** bam doi cua nguoi that cach nhau 100..500 ms: nut vua doi nghia tai cho ("To" -> gui to, "Dong" -> "Bo bai") thi chung nay ms sau moi nhan */
    private static final int BAM_DOI = 600;

    T3Canh canh;
    PkBay[] bay = new PkBay[0];
    /** goi tin dang cho lam */
    private final Vector cho = new Vector();
    private long ke;

    private T3Cho xep;
    private int xepR = -1, xepC = -1;
    /** nen + ban ghep san (theo cach xep nenX) */
    private Image nen;
    private T3Cho nenX;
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

    /** chia: 2 la cach nhau BUOC ms, 1 la bay BAY ms ; 2 la dau lat ngua ; la thu ba cho CHO_NAN ms cho nguoi choi tu keo, roi tu mo trong NAN ms.
     * Tong = BaCay.choChia(so nguoi) cua may chu tru ~100 ms */
    private static final int BUOC = 95, LAT2 = 710, CHO_NAN = 650, NAN = 850;
    /** la thu ba: luc bat dau tu mo, dang mo toi dau (0..1024) luc do ; luc mo xong (0 = chua) */
    private long nanLuc, nanXong;
    private int nanTu;
    /** ngon tay dang keo la thu ba ; luc cham xuong: da mo toi dau, cham o dau, keo bao xa thi mo het */
    private boolean keoLa;
    private int keoTu, keoY, keoDai = 64;
    /** ngon tay dang o dau: doc ngay luc cham (cham1) de la bai bam theo tung khung hinh, khong nhay theo nhip 50 ms */
    private int tayY;
    /** het van ma con dang nan: mo not that nhanh */
    private boolean nanVoi;

    BaCayBan() {
        super(3);
    }

    // ------------------------------------------------------------------ goi tin (luong mang)

    void batDau(DataInputStream d) throws Exception {
        T3Canh c = new T3Canh();
        long nay = PkGio.nay();
        c.nut = T3Tin.ghe(d);
        c.ga = d.readInt();
        for (int j = 0; j < 3; j++) {
            c.la[j] = T3Tin.la(d);
        }
        c.minh = kx.s < 0 || kx.s >= T3Canh.GHE ? 0 : kx.s;
        c.von = mucCuoc < 1 ? 1 : mucCuoc;
        c.nutCu = nutTruoc;
        nutTruoc = c.nut;
        c.ten = d.readUTF();
        T3Tin t = new T3Tin();
        t.nhan = nay;
        t.trangThai(d);
        c.chiaLuc = nay + 250;
        c.vaoLuc = nay;
        int k = 0;
        boolean[] choi = new boolean[T3Canh.GHE];
        for (int i = 1; i <= T3Canh.GHE; i++) {
            int g = (c.nut + i) % T3Canh.GHE;
            if ((t.co[g] & 1) != 0) {
                choi[g] = true;
                c.thu[g] = k++;
            }
        }
        c.soNguoi = k;
        c.cho = xepGhe(c.minh, choi);
        c.gheO = new int[T3Canh.GHE];
        for (int i = 0; i < T3Canh.GHE; i++) {
            c.gheO[i] = -1;
        }
        for (int i = 0; i < T3Canh.GHE; i++) {
            if (c.cho[i] >= 0) {
                c.gheO[c.cho[i]] = i;
            }
            hn h = nguoi(i);
            if (h != null) {
                c.ma[i] = h.w;
                c.nguoi[i] = h.x == null ? "" : h.x;
            }
        }
        gop(c, t, nay);
        c.huCu = 0;
        c.huLuc = nay + 330;
        synchronized (cho) {
            cho.removeAllElements();
        }
        PkBay[] ga = new PkBay[k];                      // ai cung bo ga vao hu
        k = 0;
        for (int i = 0; i < T3Canh.GHE && k < ga.length; i++) {
            if (c.choi(i)) {
                ga[k] = new PkBay(c.o(i), PkBay.HU, nay - 30 + k * 40, 420, 18, c.ga);
                k++;
            }
        }
        bay = ga;
        ke = nay + 300;
        mo = false;
        truoc = false;
        daGui = -1;
        keoLa = false;
        nanVoi = false;
        nanTu = 0;
        nanLuc = c.chiaLuc + c.soNguoi * 3L * BUOC + LAT2 + CHO_NAN;
        nanXong = 0;                                    // sau cung: vong lap game co the dang xem nanLuc cua van truoc
        canh = c;
    }

    void tin(int muc, DataInputStream d) throws Exception {
        if (!kx.j || canh == null) {
            return;                                 // goi cua van da xong
        }
        T3Tin t = T3Tin.doc(muc, d);
        synchronized (cho) {
            cho.addElement(t);
        }
    }

    void ketThuc(DataInputStream d) throws Exception {
        T3Tin t = T3Tin.ket(d);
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
        keoLa = false;
        hoi = true;                                     // goi 20 cung co the toi tre
        dangHoi = false;
        goiTruoc = 0;
        treToi = 0;
        chuGiua = null;
        chuPhai = null;
    }

    // ------------------------------------------------------------------ xep cho

    /** xep cho theo co man luc nay va so nguoi cua van (tinh lai khi doi) ; tu 4 nguoi tro xuong: chung 1 kieu */
    T3Cho xep(T3Canh c) {
        int w = main.a.m, h = main.a.q > main.a.n ? main.a.q : main.a.n, so = c == null || c.soNguoi < 5 ? 4 : c.soNguoi;
        boolean hd = VeBan.hd();
        if (!hd) {
            h = main.a.q - main.a.T;                // thanh phim mem duoi day (20 ; may cam ung 35)
        }
        T3Cho x = xep;
        if (x == null || xepR != w || xepC != h || x.hd != hd || x.so != so) {
            int l = 0, p = 0, n = 0, goc = 0;
            if (hd) {
                HdUi.docLe();
                l = HdUi.leT;
                p = HdUi.leP;
                n = HdUi.nang();
                goc = HdUi.gocT;
            }
            x = new T3Cho(w, h, hd, l, p, n, so, goc);
            xep = x;
            xepR = w;
            xepC = h;
        }
        return x;
    }

    /** cho dung (chan) cua tung cho trong van ; chi KhungBan.f() goi: bat dau van, doi co man */
    dr[] gheVan() {
        T3Canh c = canh;
        if (c == null) {
            return null;
        }
        T3Cho x = xep(c);
        dr[] g = new dr[T3Canh.GHE];
        for (int i = 0; i < g.length; i++) {
            g[i] = new dr(x.px[i], x.py[i], 0);
        }
        return g;
    }

    int choVan(int ghe) {
        T3Canh c = canh;
        return c == null ? super.choVan(ghe) : ghe >= 0 && ghe < c.cho.length ? c.cho[ghe] : -1;
    }

    /** nguoi ben phai man nhin sang trai ; con lai (ca minh) nhin sang phai. Van 6 nguoi: cho 5 o giua hang tren */
    byte quay(int k) {
        T3Canh c = canh;
        if (!kx.j || c == null) {
            return super.quay(k);
        }
        return (byte) (k == 3 || c.soNguoi > 4 && (k == 4 || k == 5 && c.soNguoi != 6) ? gx.J : 0);
    }

    /** toa do cua ma diem PkBay */
    private int diemX(T3Cho x, int ma) {
        return ma == PkBay.HU ? x.dong ? x.hx : x.hx - 30 : ma >= PkBay.CUOC ? x.qx[ma - PkBay.CUOC] : x.tx[ma] + x.rt / 2;
    }

    /** dong chu cua hu luc nay: luc so bai truot xuong ngang 2 the ten (T3Cho.hySo), luc mo khung to o man thap thi len tren khung */
    private int hy(T3Cho x, T3Canh c, long nay) {
        if (x.hySo != 0 && c.soLuc > 0 && c.an < 0) {
            return PkVe.giua(x.hy, x.hySo, PkVe.vao(PkVe.kep(nay - c.soTu, 380)));
        }
        return mo && x.hyMo != 0 && luotMinh(c) ? x.hyMo : x.hy;
    }

    private int diemY(T3Cho x, T3Canh c, int ma, long nay) {
        return ma == PkBay.HU ? hy(x, c, nay) + (x.dong ? -14 : 4) : ma >= PkBay.CUOC ? x.qy[ma - PkBay.CUOC] : x.ty[ma] + T3Cho.TC / 2;
    }

    // ------------------------------------------------------------------ nan la thu ba

    /** la thu ba dang mo toi dau: 0 (up) .. 1024 (mo het) */
    private int nan(long nay) {
        if (nanXong != 0) {
            return 1024;
        }
        if (keoLa) {
            return keoToi(tayY);
        }
        long d = nay - nanLuc;
        if (d <= 0) {
            return nanTu;
        }
        if (nanVoi) {
            return PkVe.giua(nanTu, 1024, PkVe.em(PkVe.kep(d, 240)));
        }
        // tu mo: nhanh luc dau, chan chu truoc khi lo so, roi bung ra ; da keo do thi mo not phan con lai
        int t = PkVe.kep(d, NAN * (1024 - nanTu) / 1024 + 1), p = t < 360 ? 590 * PkVe.em(t * 1024 / 360) / 1024 : t < 760 ? 590 + 90 * (t - 360) / 400 : 680 + 344 * PkVe.vao((t - 760) * 1024 / 264) / 1024;
        return nanTu + (1024 - nanTu) * p / 1024;
    }

    /** ngon tay o do cao y thi la bai mo toi dau (chua mo het: vong lap game moi chot) */
    private int keoToi(int y) {
        int p = keoTu + (keoY - y) * 1024 / keoDai;
        return p < 0 ? 0 : p > 1000 ? 1000 : p;
    }

    /** luong su kien, ngay luc cham: chi ghi cho ngon tay, khong nuot lan cham */
    boolean cham1(int loai, int x, int y) {
        tayY = y;
        return false;
    }

    /** 2 la dau da ngua, la thu ba dang cho nan */
    private boolean dangNan(T3Canh c, long nay) {
        return c != null && nanXong == 0 && !nanVoi && nay >= c.chiaLuc + c.soNguoi * 3L * BUOC + 300;
    }

    /** ngon tay keo la thu ba len (cham nhe = mo luon) ; true = da nhan lan cham nay */
    private boolean keoNan(T3Canh c, T3Cho x, long nay) {
        if (!dangNan(c, nay)) {
            keoLa = false;
            return false;
        }
        int h = T3Cho.LC[x.cm];
        if (main.a.e && VeBan.trong(main.a.j, main.a.k, x.mx + 2 * x.mb - 4, x.my - 6, T3Cho.LR[x.cm] + 8, h + 10)) {
            if (!keoLa) {
                keoTu = nan(nay);
                keoY = main.a.k;
                keoDai = h - 8;
                keoLa = true;
            }
            VeBan.dong(200);
            if (keoToi(main.a.i) >= 1000) {             // keo het la bai: xong luon, khoi doi buong tay
                nanXong = nay;
                keoLa = false;
            }
            return true;
        }
        if (keoLa) {                                    // buong tay: mo not tu cho vua buong
            nanTu = keoToi(main.a.i);
            nanLuc = nay;
            keoLa = false;
            if (main.a.f) {
                main.a.f = false;
                main.a.g = false;
            }
            return true;
        }
        return false;
    }

    // ------------------------------------------------------------------ nhip (vong lap game): lam cac goi dang cho

    void nhip() {
        T3Canh c = canh;
        if (c == null) {
            return;
        }
        long nay = PkGio.nay();
        if (nay - nhipTruoc > 150) {                    // may vua khung lai: lan cham thu hai cua bam doi toi luc nay moi duoc xem -> phan khung khong tinh
            doiNghia += nay - nhipTruoc - 150;          // chi phan du: may luc nao cung cham thi nut van mo ra sau 1 luc
        }
        nhipTruoc = nay;
        for (int lan = 0; lan < 20; lan++) {
            T3Tin t;
            synchronized (cho) {
                if (cho.size() == 0) {
                    break;
                }
                t = (T3Tin) cho.elementAt(0);
                boolean tre = nay - t.nhan > 2500 || cho.size() > 6;       // app vua o nen / mang don cuc: lam nhanh cho kip
                if (nay < ke && !tre) {
                    break;
                }
                cho.removeElementAt(0);
            }
            if (t.loai != T3Tin.LUOT) {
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
        if (nanXong == 0 && !keoLa && nay >= nanLuc && nan(nay) >= 1024) {
            nanXong = nay;
        }
        donBay(nay);
        tuDi(c, nay);
        phimMem(c);
        if (nay < ke + 600 || bay.length > 0 || c.luot >= 0 || nanXong == 0 || nay < nanXong + 2000) {
            VeBan.dong(120);
        }
    }

    /** chep trang thai may chu vao canh */
    private static void gop(T3Canh c, T3Tin t, long luc) {
        if (!t.tt) {
            return;
        }
        for (int i = 0; i < T3Canh.GHE; i++) {
            c.co[i] = t.co[i];
            if (c.viec[i] != t.tv[i]) {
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
        if (c.luotSo != t.luotSo || c.luot != t.luot) {     // nut hien luc dong ho bat dau chay (may chu doi chia bai xong)
            long l = t.nhan + t.msCon - t.msDay - 200;
            c.luotLuc = l > luc && l < luc + 5000 ? l : luc;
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
    private T3Canh lam(T3Canh cu, T3Tin t, long luc) {
        T3Canh c = cu.chep();
        int nghi = 100;
        switch (t.loai) {
            case T3Tin.DI: {
                int k = c.o(t.ghe);
                c.viecSo[t.ghe] = t.tv[t.ghe] == 0 ? 0 : t.cuoc[t.ghe];
                if (t.them > 0) {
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
            case T3Tin.SO: {
                int gomDai = gom(c, luc);
                gop(c, t, luc);
                long l = luc + gomDai;
                int moi = 0;
                for (int i = 0; i < t.k; i++) {
                    int g = t.lg[i];
                    if (g != c.minh && !c.lat(g)) {
                        c.latLuc[g] = l + moi++ * 300;
                    }
                    for (int j = 0; j < 3; j++) {
                        c.lat[g * 3 + j] = t.la[i * 3 + j];
                    }
                    c.tenLat[g] = t.lt[i];
                    c.thang[g] = t.tien[i];
                    if (t.tien[i] > 0) {
                        c.loaiThang = T3Ve.hang(t.lt[i]);
                    }
                    if (g == c.minh) {
                        c.ten = t.lt[i];
                    }
                }
                for (int i = 0; i < T3Canh.GHE; i++) {
                    c.cuoc[i] = 0;
                    c.cuocCu[i] = 0;
                }
                c.soTu = luc;
                c.soLuc = l + moi * 300 + 760;
                c.hu = t.hu;
                c.huCu = cu.hu;
                c.huLuc = luc + gomDai - 120;
                chia(c, c.soLuc + 500);
                nghi = (int) (c.soLuc - luc) + 900;
                moHet(luc);
                break;
            }
            case T3Tin.AN: {
                if (t.traLai > 0) {                 // chip khong ai theo tra ve truoc
                    int k = c.o(t.ghe);
                    them(new PkBay(PkBay.CUOC + k, k, luc, 320, 12, t.traLai));
                    c.cuoc[t.ghe] -= t.traLai;
                }
                int gomDai = gom(c, luc + 60);
                gop(c, t, luc);
                for (int i = 0; i < T3Canh.GHE; i++) {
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
                moHet(luc);
                break;
            }
            case T3Tin.ROI:
                gop(c, t, luc);
                c.viecLuc[t.ghe] = luc;
                break;
            case T3Tin.KET:
                c.ket = t.viec;
                c.ketLuc = luc;
                c.luot = -1;
                for (int i = 0; i < t.k; i++) {
                    c.doi[t.lg[i]] = t.tien[i];
                }
                nghi = 0;
                moHet(luc);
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

    /** het van ma la thu ba chua nan xong: mo not that nhanh, thoi khong nghe ngon tay nua */
    private void moHet(long luc) {
        if (nanXong == 0 && !nanVoi) {
            nanTu = nan(luc);
            nanLuc = Math.max(luc, nanLuc - CHO_NAN);       // dang chia bai thi cho 2 la dau lat xong da
            nanVoi = true;
            keoLa = false;
        }
    }

    /** chip truoc mat moi nguoi truot vao hu ; tra ve thoi gian (0 = khong co chip nao) */
    private int gom(T3Canh c, long luc) {
        int n = 0;
        for (int i = 0; i < T3Canh.GHE; i++) {
            if (c.cuoc[i] > 0) {
                them(new PkBay(PkBay.CUOC + c.o(i), PkBay.HU, luc + n * 50, 400, 10, c.cuoc[i]));
                n++;
                c.cuocCu[i] = 0;
            }
        }
        return n == 0 ? 0 : 400 + n * 50;
    }

    /** hu chay ve (nhung) nguoi thang tung chip mot */
    private void chia(T3Canh c, long luc) {
        int n = 0;
        for (int g = 0; g < T3Canh.GHE; g++) {
            if (c.thang[g] <= 0) {
                continue;
            }
            for (int i = 0; i < 9; i++) {
                PkBay b = new PkBay(PkBay.HU, c.o(g), luc + i * 55 + n * 25, 460, 24 + i % 3 * 6, -1 - (i * 2 + g) % 5);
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
    boolean luotMinh(T3Canh c) {
        return c != null && !kx.l && c.luot == c.minh && c.luot >= 0 && daGui != c.luotSo && PkGio.nay() >= c.luotLuc;
    }

    private static void goi(T3Canh c, int viec, int so) {
        jr m = VeBan.moi(viec);
        try {
            m.c().writeInt(c.luotSo);
            m.c().writeInt(so);
        } catch (Throwable e) {
        }
        VeBan.gui(m);
    }

    /** xin lai trang thai (goi LUOT, co so giay con lai that): "to 0 chip" luc nao cung khong hop le nen may chu chi gui lai, khong doi gi */
    private static void hoiLai(T3Canh c) {
        goi(c, TO, 0);
    }

    private void gui(T3Canh c, int viec, int so) {
        goi(c, viec, so);
        daGui = c.luotSo;
        guiLuc = PkGio.nay();
        mo = false;
        dangKeo = false;
    }

    /** dau tick "Xem / Bo" ; may chu khong tra loi thi mo lai nut */
    private void tuDi(T3Canh c, long nay) {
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

    /** goi 52 khong kem chu -> game goc tao bong trang rong: bo di */
    private static void boBong() {
        for (int i = 0; i < kx.H; i++) {
            hn h = nguoi(i);
            if (h != null && h.O != null && !PkVe.coChu(h)) {
                h.O = null;
            }
        }
    }

    /**
     * Neo bong chat theo cho ngoi ; tranh cum nut goc tren trai va, neu trai > 0, bai lat ben trai diem 'trai'. Doi diem neo chu khong dich luc ve
     * (PkVe.bong): KhungBan.a con ve moi bong 1 lan nua o diem neo -> thanh 2 bong lech nhau. Goi bao nhieu lan cung ra 1 cho.
     */
    private static void datBong(hn h, int trai) {
        fh o = h.O;
        if (o == null || o.d == null) {
            return;
        }
        int r = o.d.length == 1 ? main.a.N.a(o.d[0]) / 2 + 10 : 40, a = PkVe.giuaMan(h.aw, r + 3), b = h.ax - 45, day = VeBan.hd() ? 30 : 42;
        if (trai > 0 && a - r < trai && trai + 2 * r <= main.a.m) {
            a = trai + r;
        }
        if (b - o.c < day && a - r < (VeBan.hd() ? HdUi.gocT + 112 : 90)) {
            b = day + o.c;
        }
        o.a = a;
        o.b = b < o.c + 2 ? o.c + 2 : b;
    }

    /** moi nhip, ca luc cho (goi toi tre sau "Tiep tuc" cung khong con sot) */
    public void k() {
        boBong();
        super.k();
    }

    /** phim cung: doc truoc super.l() (gy.l() nuot phim 5 va phim mem) */
    public void l() {
        if (main.a.g) {
            nhan = PkGio.nay();
        }
        if (kx.j && !kx.l) {
            T3Canh c = canh;
            if (luotMinh(c)) {
                phim(c);
            } else if (c != null && main.a.a(5)) {
                if (dangNan(c, PkGio.nay()) && nanLuc > PkGio.nay()) {       // may phim: bam 5 = mo luon la thu ba
                    nanLuc = PkGio.nay();
                } else if (coTruoc(c) && PkGio.nay() > guiLuc + 700) {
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
    private void phimMem(T3Canh c) {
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

    private void phim(T3Canh c) {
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

    private int tangMuc(T3Canh c, int dau) {
        int b = mucTo / 10;
        if (b < c.ga) {
            b = c.ga;
        }
        b = b / c.buoc * c.buoc;
        return mucTo + dau * (b < 1 ? 1 : b);
    }

    private void moTo(T3Canh c) {
        mo = true;
        doiNghia = PkGio.nay();
        dat(c, c.tu);
    }

    /** dat muc to, kep trong khoang hop le, tinh lai vi tri nut truot (thang binh phuong: phan nho de chinh) */
    private void dat(T3Canh c, int v) {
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

    private void keo(T3Canh c, T3Cho x) {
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
    boolean coTruoc(T3Canh c) {
        return c != null && !kx.l && c.ket < 0 && c.soLuc == 0 && c.luot >= 0 && c.luot != c.minh && c.trong(c.minh) && !c.tatTay(c.minh) && nanXong != 0 && PkGio.nay() > nanXong + 200       // da thay bai minh
                && c.viec[c.minh] == 0;             // da xem / theo / to roi ma con den luot = co nguoi to them: tu quyet, khong tu bo
    }

    /** cham nut: ngon tay phai cham xuong SAU khi nut mang nghia hien tai (moi mo / dong khung, vua toi luot) ; som hon thi nuot */
    private boolean bam(T3Canh c, int x, int y, int w, int h) {
        return VeBan.bam(x, y, w, h) && nhan >= doiNghia && nhan >= c.luotLuc + 150;
    }

    void dieuKhien() {
        T3Canh c = canh;
        if (c == null || kx.l) {
            return;
        }
        T3Cho x = xep(c);
        if (keoNan(c, x, PkGio.nay())) {
            return;
        }
        if (coTruoc(c)) {
            if (VeBan.bam(x.ox, x.oy - 2, x.ow, x.oh + 4) && nhan > guiLuc + 700) {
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

    /** chu da doi san, chi luong ve dung: 7 nguoi thi moi khung hinh khong phai tao lai vai chuc chuoi. O 0..6 the ten, 7..13 cuoc ; ten va nhan viec theo ghe */
    private final int[] soNho = new int[2 * T3Canh.GHE], viecNho = new int[T3Canh.GHE], viecSoNho = new int[T3Canh.GHE];
    private final String[] chuNho = new String[2 * T3Canh.GHE], tenGoc = new String[T3Canh.GHE], tenNho = new String[T3Canh.GHE], nhanNho = new String[T3Canh.GHE];
    private int tenRong;

    private String gon(int o, int v) {
        String s = chuNho[o];
        if (s == null || soNho[o] != v) {
            s = VeBan.gon(v);
            soNho[o] = v;
            chuNho[o] = s;
        }
        return s;
    }

    /** ten nguoi ghe i cat cho vua the ten rong r */
    private String ten(cs f, String goc, int i, int r) {
        if (tenRong != r) {
            tenRong = r;
            for (int k = 0; k < tenGoc.length; k++) {
                tenGoc[k] = null;
            }
        }
        if (tenGoc[i] != goc) {
            tenNho[i] = PkVe.cat(f, goc, r - 8);
            tenGoc[i] = goc;
        }
        return tenNho[i];
    }

    void veBan(Graphics g) {
    }

    void veVan(Graphics g) {
    }

    public void b(Graphics g) {
        if (!kx.j) {
            super.b(g);
            boBong();
            if (!kx.j) {
                return;
            }                                       // van bat dau dung luc dang ve phong cho (luong mang): ve luon ban choi de len, khong de lo 1 khung nua no nua kia
        }
        main.a.c(g);
        g.setClip(0, 0, main.a.m, main.a.n + main.a.T);
        T3Canh c = canh;
        T3Cho x = xep(c);
        long nay = PkGio.nay();
        veNen(g, x);
        if (c == null) {
            for (int i = 0; i < kx.H; i++) {            // giua 2 van, luong mang dang dat van moi: chi vai ms
                hn h = nguoi(i);
                if (h != null) {
                    PkVe.nguoi(g, h, h.aw, h.ax);
                }
            }
        } else {
            veNguoi(g, x, c, nay);
        }
        if (c != null) {
            if (x.so > 4) {                             // tu 5 nguoi: bai up duoi the ten, bai lat + ten bai len tren cung
                for (int i = 0; i < T3Canh.GHE; i++) {
                    if (!c.lat(i)) {
                        veBaiKhac(g, x, c, i, nay);
                    }
                }
                veCuoc(g, x, c, nay);
                veHu(g, x, c, nay);
                for (int i = 0; i < T3Canh.GHE; i++) {
                    veThe(g, x, c, i, nay);
                }
                for (int i = 0; i < T3Canh.GHE; i++) {
                    if (c.lat(i)) {
                        veBaiKhac(g, x, c, i, nay);
                        veTenLat(g, x, c, i, nay);
                    }
                }
            } else {
                ve4(g, x, c, nay);
            }
            veTay(g, x, c, nay);
            veBay(g, x, c, nay);
            veRuy(g, x, c, nay);
            veTien(g, x, c, nay);
            veNut(g, x, c, nay);
        }
        boBong();                                   // ngay truoc khi KhungBan.a ve bong (kx.d): doi toi nhip sau thi 4 bong trang loe len 1-2 khung
        for (int i = 0; i < kx.H; i++) {
            hn h = nguoi(i);
            if (h != null && h.O != null) {             // nguoi ngoi tren da lat bai: bong ne sang phai 3 la
                if (c != null && c.cho[i] < 0) {        // vao ban giua van: chua co cho tren ban choi, bong chat o giua, duoi hang nut
                    h.aw = main.a.o;
                    h.ax = 96;
                }
                boolean lat = x.so < 5 && !x.cot && c != null && c.lat(i) && c.cho[i] == 0;
                datBong(h, lat ? x.lx[0] + x.lw() + 3 : 0);
            }
        }
        main.a.c(g);
    }

    /** tu 4 nguoi tro xuong: thu tu ve nhu ban 68 */
    private void ve4(Graphics g, T3Cho x, T3Canh c, long nay) {
        int de = -1;                                    // man rat nho: bai lat cua nguoi ngoi tren de len the ten cua chinh nguoi do -> ve sau the ten
        for (int k = 0; k < 4; k++) {
            int i = c.gheO[k];
            if (i < 0) {
                continue;
            }
            if (x.nho && k == 0 && c.choi(i) && c.lat(i)) {
                de = i;
            } else if (!x.nho || !c.lat(i)) {
                veBaiKhac(g, x, c, i, nay);
            }
        }
        veCuoc(g, x, c, nay);
        veHu(g, x, c, nay);
        for (int i = 0; i < T3Canh.GHE; i++) {
            if (i != de) {
                if (x.nho && c.lat(i)) {                // man rat nho: bai lat nam giua ban, de len cho cua hu
                    veBaiKhac(g, x, c, i, nay);
                }
                veTenLat(g, x, c, i, nay);
            }
        }
        for (int i = 0; i < T3Canh.GHE; i++) {
            veThe(g, x, c, i, nay);
        }
        if (de >= 0) {
            veBaiKhac(g, x, c, de, nay);
            veTenLat(g, x, c, de, nay);
        }
    }

    private void veNen(Graphics g, T3Cho x) {
        int w = main.a.m, h = main.a.q > main.a.n ? main.a.q : main.a.n;
        Image a = nen;
        if (a == null || nenX != x) {
            nen = null;
            a = nenHong ? null : T3Nen.lam(x, w, h);
            nenHong |= a == null;
            nen = a;
            nenX = x;
        }
        if (a != null) {
            g.drawImage(a, 0, 0, 0);
        } else {
            T3Nen.ve(g, x, w, h);
        }
    }

    /**
     * nguoi: ve tu sau ra truoc (T3Cho.sau) ; cho tren dung SAU ban, cho chat thi dung sau the ten: cat o T3Cho.cat (chan, thu cuoi, bong duoi dat khong hien
     * len mat ni). Hao quang nguoi thang sau lung, nguoi da bo toi di. Dau van: truot tu cho ngoi o phong cho toi cho choi.
     */
    private void veNguoi(Graphics g, T3Cho x, T3Canh c, long nay) {
        dr[] gc = ghe;
        for (int lan = 0; lan < x.sau.length; lan++) {
            int k = x.sau[lan], i = c.gheO[k];
            hn h = i < 0 ? null : nguoi(i);
            if (h == null || h.w != c.ma[i]) {
                continue;                               // nguoi da roi ; nguoi moi vao ghe do: hien o phong cho
            }
            int nx = x.px[k], ny = x.py[k], kc = kx.x != null && i < kx.x.length ? kx.x[i] : -1;
            int vao = gc == null || kc < 0 || kc >= gc.length ? 1024 : PkVe.kep(nay - c.vaoLuc, 420);
            if (vao < 1024) {
                nx = PkVe.giua(gc[kc].a, nx, PkVe.vao(vao));
                ny = PkVe.giua(gc[kc].b, ny, PkVe.vao(vao));
            }
            boolean thang = c.soLuc > 0 && nay > c.soLuc + 200 && c.thang(i), bo = !c.trong(i);
            g.setClip(0, 0, main.a.m, x.cat[k] < main.a.n ? x.cat[k] + ny - x.py[k] : main.a.n + main.a.T);      // dang truot vao cho: duong cat di theo nguoi, khong cat mat dau
            if (thang) {
                int f = VeBan.hd() ? (int) (nay / 85 % 8) : 0;
                PkVe.o(g, "pk_hao", f % 4, f / 4, 92, 92, x.px[k] - 46, x.py[k] - 70);
            }
            PkVe.nguoi(g, h, nx, ny);
            if (bo) {
                PkVe.hinh(g, "pk_toi", x.px[k] - 30, x.py[k] - 54);
            }
        }
        g.setClip(0, 0, main.a.m, main.a.n + main.a.T);
    }

    private void veHu(Graphics g, T3Cho x, T3Canh c, long nay) {
        int t = PkVe.kep(nay - c.huLuc, 380);
        int v = nay < c.huLuc ? c.huCu : PkVe.giua(c.huCu, c.hu, PkVe.em(t));
        int di = c.soLuc == 0 ? 0 : PkVe.kep(nay - c.soLuc - (c.an >= 0 ? 150 : 500), 500);      // chip dang chay ve nguoi thang (chia()): dong chip voi dan, khong bien mat 1 luc
        boolean tam = c.soLuc == 0 || nay < c.soLuc + 420;      // tam "Hu 600": nhuong cho dung luc ruy bang hien ra
        if (v <= 0 || di >= 1024 || !tam && !x.dong) {
            return;
        }
        if (x.nho && x.so < 5 && c.soLuc > 0 && c.an < 0) {
            return;                                 // ban phim ao dang bat: cho cua hu la bai da lat
        }
        // viet day du hay gon ("4tr"): xet theo so lon nhat, coi moi chu so deu rong nhu so 0 -> dang chay so khong doi qua doi lai
        String s = VeBan.so(c.hu > c.huCu ? c.hu : c.huCu);
        int du = x.dong ? 0 : 17, t0 = main.a.L.a("H\u0169") + 26, dai = s.length() > 13 ? 13 : s.length();
        s = PkVe.rongSo("0.000.000.000".substring(13 - dai), true) + t0 + du > x.hw ? VeBan.gon(v) : VeBan.so(v);
        int rong = PkVe.rongSo(s, true) + t0;
        int l = x.hx - (rong + du) / 2 + du, hy = hy(x, c, nay);
        // chip moi do vao: may chip tren cung nay len mot chut
        int nhun = t < 1024 && nay > c.huLuc ? VeBan.sin(t * 180 / 1024) * 3 / 1024 : 0;
        if (x.dong) {
            T3Ve.dong(g, x.hx, hy - 8, (T3Ve.soChip(v, (long) c.von * c.soNguoi) * (1024 - di) + 1023) / 1024, nhun);
            if (!tam) {
                return;
            }
        } else {
            T3Ve.chong(g, l - 6, hy + 7 - nhun, v, c.von * c.soNguoi);
        }
        PkVe.ba(g, VeBan.anh("pk_hu"), 0, 21, 26, 8, 26, l, hy - 10, rong);
        PkVe.chu(g, "H\u0169", l + 11, hy - 8, 0);
        PkVe.so(g, s, l + rong - 11, hy - 5, 1, true);
    }

    private void veCuoc(Graphics g, T3Cho x, T3Canh c, long nay) {
        for (int i = 0; i < T3Canh.GHE; i++) {
            int k = c.o(i), v = nay < c.cuocLuc[i] + 270 ? c.cuocCu[i] : c.cuoc[i];
            if (v > c.cuoc[i]) {
                v = c.cuoc[i];
            }
            if (v <= 0 || c.cho[i] < 0 || x.nho || mo && (k == 2 && x.cot || x.che(k))) {     // man hep: khung chon muc to de len cho nay (nhan "To 6tr" tren the van con)
                continue;
            }
            T3Ve.chong(g, x.qx[k], x.qy[k], v, c.von);
            PkVe.chu(g, gon(T3Canh.GHE + i, v), x.qn[k] == 0 ? x.qx[k] + 9 : x.qx[k] - 9, x.qy[k] - 13, x.qn[k]);
        }
    }

    /** cho tay nguoi chia (nguoi cam nut) */
    private int chiaX(T3Cho x, T3Canh c) {
        return x.tx[c.o(c.nut)] + x.rt / 2 - 10;
    }

    private int chiaY(T3Cho x, T3Canh c) {
        return x.ty[c.o(c.nut)] - 6;
    }

    /** 1 la dang lat (q) + luc so bai: bai thang nhac len, vien vang ; bai thua toi di */
    private static void veLa(Graphics g, int px, int py, int co, int la, int q, boolean so, boolean sang, long d, int thu, int nhac) {
        if (so && sang && d > 0) {
            py -= nhac * PkVe.nay(PkVe.kep(d - thu * 40, 300)) / 1024;
        }
        if (co < 0) {                               // la nho (T3Cho.cl = -1)
            PkVe.latNho(g, px, py, la, q);
            if (so && d > 0 && q >= 1024) {
                if (!sang) {
                    PkVe.moNho(g, px, py);
                } else if (d > 120 + thu * 40) {
                    PkVe.sangNho(g, px, py);
                }
            }
            return;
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
    private void veBaiKhac(Graphics g, T3Cho x, T3Canh c, int i, long nay) {
        if (i == c.minh || !c.choi(i) || c.thu[i] < 0 || c.cho[i] < 0) {
            return;
        }
        int k = c.cho[i];
        boolean ngua = c.lat(i) && nay >= c.latLuc[i];
        if (!c.trong(i) && !ngua) {
            int t = PkVe.kep(nay - c.viecLuc[i], 420);
            if (t >= 1024) {
                return;
            }
            int e = PkVe.vao(t), w = T3Cho.UR - (t > 512 ? T3Cho.UR * (t - 512) / 512 : 0);
            for (int j = 0; j < 3; j++) {
                PkVe.upHep(g, PkVe.giua(x.ux[k] + j * x.ub, x.hx - 14 + j * 5, e * 6 / 10), PkVe.giua(x.uy[k], x.hy - 20, e * 6 / 10), w);
            }
            return;
        }
        boolean so = c.soLuc > 0 && c.an < 0;
        for (int j = 0; j < 3; j++) {
            long d = nay - c.chiaLuc - (c.thu[i] + j * c.soNguoi) * (long) BUOC;
            if (d < 0) {
                continue;
            }
            if (ngua) {                             // la thu ba lat cham hon 1 nhip cho hoi hop
                int q = PkVe.vao(PkVe.kep(nay - c.latLuc[i] - (j == 2 ? 320 : j * 90), 340)), lx = x.lx[k] + j * x.lb, ly = x.ly[k];
                int e = PkVe.em(PkVe.kep(nay - c.latLuc[i], 220));
                veLa(g, PkVe.giua(x.ux[k] + j * x.ub, lx, e), PkVe.giua(x.uy[k], ly, e), x.cl, c.lat[i * 3 + j], q, so, c.thang[i] > 0, nay - c.soLuc, 5 + j, x.ln[k]);
            } else {
                int p = PkVe.kep(d, 340), e = PkVe.nay(p);
                PkVe.up(g, PkVe.giua(chiaX(x, c), x.ux[k] + j * x.ub, e), PkVe.giua(chiaY(x, c), x.uy[k] + (j == 1 ? 0 : 1), e) - VeBan.sin(p * 180 / 1024) * 8 / 1024, -1);
            }
        }
    }

    private static boolean hienTen(T3Cho x, T3Canh c, int i, int k, long nay) {
        return i != c.minh && c.choi(i) && c.lat(i) && x.nr[k] > 0 && nay > c.latLuc[i] + 660 && c.tenLat[i].length() > 0;
    }

    /** ten bai tren chan 3 la da lat (bai nho: de len dong ten cua the) */
    private void veTenLat(Graphics g, T3Cho x, T3Canh c, int i, long nay) {
        int k = c.o(i);
        if (hienTen(x, c, i, k, nay)) {
            String s = gonTen(c.tenLat[i], x.nr[k]);
            int du = x.tn[k] == 0 ? 0 : (main.a.L.a(s) + 14 - x.lw()) / 2;
            PkVe.nhan(g, c.soLuc > 0 && c.an < 0 && nay > c.soLuc && c.thang[i] > 0 ? 3 : 0, s, x.tnx[k] + (du <= 0 ? 0 : x.tn[k] == 1 ? -du : du), x.tny[k]);
        }
    }

    /** ten bai cho vua 'rong' diem: "9 diem, A ro" -> "9 diem" ; "Lieng 5-6-7 ro" -> "Lieng 5-6-7" -> "Lieng" */
    private static String gonTen(String s, int rong) {
        while (main.a.L.a(s) > rong) {
            int i = s.indexOf(',');
            if (i < 0) {
                i = s.lastIndexOf(' ');
            }
            if (i <= 0) {
                break;
            }
            s = s.substring(0, i);
        }
        return PkVe.cat(main.a.L, s, rong);
    }

    private void veThe(Graphics g, T3Cho x, T3Canh c, int i, long nay) {
        if (!c.choi(i)) {
            return;
        }
        int k = c.o(i), tx = x.tx[k], ty = x.ty[k], r = x.rt;
        boolean luot = c.luot == i && !kx.l, thang = c.soLuc > 0 && nay > c.soLuc && c.thang(i), bo = !c.trong(i);
        PkVe.the(g, tx, ty, r, thang ? 3 : luot ? 1 : bo ? 2 : 0);
        cs f = i == c.minh ? main.a.P : main.a.Q;
        if (x.so < 5 || !(x.baiThe && c.lat(i) && i != c.minh) && !(x.tenThe && hienTen(x, c, i, k, nay))) {     // man chat: cho nay la bai lat / ten bai
            f.a(g, ten(f, c.nguoi[i], i, r), tx + r / 2, ty + 3, 2);
        }
        String s;
        if (c.ket >= 0 && nay >= c.ketLuc + TIEN_ROI) {     // dong tien bay da roi vao the
            s = (c.doi[i] > 0 ? "+" : "") + VeBan.gon(c.doi[i]);
        } else {                                    // chip cua hu chay toi: so tang dan
            int v = c.con[i];
            int t = c.soLuc > 0 && c.thang[i] > 0 ? PkVe.em(PkVe.kep(nay - c.soLuc - (c.an >= 0 ? 500 : 850), 700)) : 0;
            if (t > 0) {                            // chi lam tron luc so dang chay (truoc do 800 -> 798: chua lat bai da lo ai thang)
                v = PkVe.giua(v, v + c.thang[i], t);
                int b = c.thang[i] / 200;
                if (b > 1 && t < 1024) {
                    v = v / b * b < c.con[i] ? c.con[i] : v / b * b;
                }
            }
            s = gon(i, v);
        }
        int nhun = c.ket >= 0 ? VeBan.sin(PkVe.kep(nay - c.ketLuc - TIEN_ROI, 260) * 180 / 1024) * 2 / 1024 : 0;
        PkVe.so(g, s, tx + r / 2, ty + 14 + nhun, 2, false);
        if (luot) {
            long con = c.han - nay;
            int ph = con >= c.msDay ? 1000 : con <= 0 ? 0 : (int) (con * 1000 / c.msDay);
            PkVe.vong(g, tx, ty, r, ph, con < 5000 ? 2 : ph < 500 ? 1 : 0, nay);
        }
        // nut nguoi chia bai goc phai duoi (van moi: truot tu nguoi chia truoc sang)
        if (i == c.nut) {
            int dx = x.dx(k), dy = ty + T3Cho.TC - 11, t = PkVe.kep(nay - c.chiaLuc + 250, 520);
            if (c.nutCu >= 0 && c.cho[c.nutCu] >= 0 && t < 1024) {
                int kc = c.cho[c.nutCu], e = PkVe.nay(t);
                dx = PkVe.giua(x.dx(kc), dx, e);
                dy = PkVe.giua(x.ty[kc] + T3Cho.TC - 11, dy, e) - VeBan.sin(t * 180 / 1024) * 14 / 1024;
            }
            PkVe.hinh(g, "pk_d", dx, dy);
        }
        long conLai = c.han - nay;
        if (luot && conLai < 5000 && conLai > 0 && nay >= c.luotLuc) {     // 5 giay cuoi: so dem nguoc, nay nhe moi giay
            PkVe.nhan(g, 4, String.valueOf(conLai / 1000 + 1), giuaNhan(x, k, 28), x.vny[k] + 5 - 5 * PkVe.nay(PkVe.kep(1000 - conLai % 1000, 220)) / 1024);
        } else {
            veNhan(g, x, c, i, k, nay);
        }
        if (thang) {
            PkVe.saoVan(g, tx + r / 2, ty + 8, 12, PkVe.kep(nay - c.soLuc - 700, 1300), 62, true, i + 3);
        }
    }

    private String nhan(int i, int viec, String dau, int so) {
        if (nhanNho[i] == null || viecNho[i] != viec || viecSoNho[i] != so) {
            nhanNho[i] = dau + VeBan.gon(so);
            viecNho[i] = viec;
            viecSoNho[i] = so;
        }
        return nhanNho[i];
    }

    /** tam ngang cua nhan viec vua lam, nhan rong w */
    private static int giuaNhan(T3Cho x, int k, int w) {
        return x.vn[k] == 1 ? x.vnx[k] + w / 2 : x.vn[k] == 2 ? x.vnx[k] - w / 2 : x.vnx[k];
    }

    /** nhan viec vua lam: hien ra nay nhe, "Tat tay" sang len tung nhip */
    private void veNhan(Graphics g, T3Cho x, T3Canh c, int i, int k, long nay) {
        int v = c.viec[i], mau;
        long tu = c.viecLuc[i];
        String s;
        if (v == 1) {
            s = "B\u1ecf";
            mau = 0;
        } else if (v == 2) {
            s = "Xem";
            mau = 1;
        } else if (v == 3) {
            s = x.nho ? nhan(i, v, "Theo ", c.viecSo[i]) : "Theo";      // man rat nho khong ve chip dat cuoc
            mau = 2;
        } else if (v == 4) {
            s = nhan(i, v, "T\u1ed1 ", c.viecSo[i]);
            mau = 3;
        } else if (v == 5) {
            s = "T\u1ea5t tay";
            mau = 4;
        } else if (v == 8) {
            s = "R\u1eddi b\u00e0n";
            mau = 0;
        } else {
            return;
        }
        boolean tren = x.so < 5 ? k == 0 : x.kieu == T3Cho.NGANG && x.fn[k] == 0 && k != 2;
        if (c.ket >= 0 && (v != 8 || tren && nay < c.ketLuc + TIEN_ROI) || c.soLuc > 0 && c.an < 0 && v > 1 && v < 8) {
            return;                                 // so bai: nhuong cho ten bai ; ghe tren: dong tien bay dung cho nhan nay
        }
        int rn = main.a.L.a(s) + 12, cx = giuaNhan(x, k, rn < 28 ? 28 : rn), y = x.vny[k];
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

    private void veTay(Graphics g, T3Cho x, T3Canh c, long nay) {
        boolean bo = !c.trong(c.minh), so = c.soLuc > 0 && c.an < 0 && !bo;
        int ha = bo ? 7 * PkVe.vao(PkVe.kep(nay - c.viecLuc[c.minh], 300)) / 1024 : 0, r = T3Cho.LR[x.cm], h = T3Cho.LC[x.cm], p3 = nan(nay);
        int hang = T3Ve.hang(c.ten), sang = 0;      // vua nan ra Sap / Lieng / Anh: 3 la nhun len lan luot, vien vang sang dan, giu roi tat dan
        long dn = nanXong == 0 || bo || c.soLuc > 0 || hang > 2 ? -1 : nay - nanXong;
        if (dn >= 0 && dn < 1900) {
            sang = dn < 270 ? 1 + (int) (dn * 5 / 270) : dn < 1400 ? 6 : 6 - (int) ((dn - 1400) * 6 / 500);
        }
        for (int j = 0; j < 3; j++) {
            long d = nay - c.chiaLuc - (c.thu[c.minh] + j * c.soNguoi) * (long) BUOC;
            if (d < 0) {
                continue;
            }
            int t = PkVe.kep(d, 400), p = PkVe.nay(t);
            int px = PkVe.giua(chiaX(x, c) + T3Cho.UR / 2 - r / 2, x.mx + j * x.mb, p), py = PkVe.giua(chiaY(x, c) + T3Cho.UC / 2 - h / 2, x.my + (j == 1 ? 0 : 1), p) - VeBan.sin(t * 180 / 1024) * 10 / 1024 + ha;
            if (t < 700) {
                PkVe.upBay(g, px + r / 2, py + h / 2, x.cm, t);
                continue;
            }
            if (j == 2 && p3 < 1024) {
                if (nanXong == 0 && p3 == 0 && dangNan(c, nay)) {      // cho nan: la bai nhip nhe
                    py -= (VeBan.sin((int) (nay / 2 % 360)) + 1024) * 2 / 2048;
                }
                T3Ve.nan(g, px, py, x.cm, c.la[2], p3);
                continue;
            }
            int q = j == 2 ? 1024 : PkVe.vao(PkVe.kep(nay - c.chiaLuc - c.soNguoi * 3L * BUOC - 260 - j * 110, 340));
            if (dn >= 0 && dn < 700) {
                py -= VeBan.sin(PkVe.kep(dn - j * 90, 340) * 180 / 1024) * 6 / 1024;
            }
            veLa(g, px, py, x.cm, c.la[j], q, so, c.thang[c.minh] > 0, nay - c.soLuc, 5 + j, x.nc);
            if (sang > 0) {
                T3Ve.hao(g, px, py, x.cm, sang - 1);
            }
            if (bo && q >= 1024) {
                PkVe.mo(g, px, py, x.cm);
            }
        }
        boolean ruy = c.soLuc > 0 && nay > c.soLuc + 380;       // nhuong cho cho ruy bang
        String s = nanXong != 0 && nay > nanXong + 40 ? c.ten : "";
        if (bo) {
            s = c.ket >= 0 || ruy ? "" : "\u0110\u00e3 b\u1ecf b\u00e0i";
        } else if (c.an >= 0 && ruy && (!x.cot || x.so > 4 && x.ry + 26 > x.bcy && x.ry < x.bcy + 14)) {
            s = "";
        } else if (s.length() == 0 && main.a.H && nanXong == 0 && dangNan(c, nay)) {
            s = "K\u00e9o l\u00e1 b\u00e0i l\u00ean \u0111\u1ec3 n\u1eb7n";
            if (main.a.L.a(s) > r + 2 * x.mb + 8) {
                s = "K\u00e9o l\u00ean \u0111\u1ec3 n\u1eb7n";
            }
            int lx = x.mx + 2 * x.mb + r / 2 - 8, n = (int) (nay % 700);
            if (!keoLa && p3 == 0) {                // mui ten nhac keo: chay len
                PkVe.hinh(g, "t3_keo", lx, x.my + h - 26 - 16 * PkVe.em(n * 1024 / 700) / 1024);
            }
        }
        if (s.length() > 0) {
            boolean nhac = nanXong == 0;
            int rong = r + 2 * x.mb + (x.so > 4 && x.nho ? -12 : 8), w = main.a.L.a(s);
            if (!bo && !so && !nhac && w + main.a.L.a("B\u1ea1n c\u00f3: ") <= rong) {
                s = "B\u1ea1n c\u00f3: " + s;
            }
            s = gonTen(s, rong);
            w = main.a.L.a(s) + 14;
            if (so) {                               // so bai: ten bai de len chan 3 la (nhu bai cua nguoi khac)
                PkVe.nhan(g, c.thang[c.minh] > 0 && nay > c.soLuc ? 3 : 0, s, x.bcx, x.my + h - 14);
            } else {
                int l = x.bcx - w / 2, len = nhac || bo ? 0 : 5 - 5 * PkVe.nay(PkVe.kep(nay - nanXong - 40, 260)) / 1024;
                if (mo && x.gx > x.bcx && l + w > x.gx - 2) {
                    l = x.gx - 2 - w;               // khung chon muc to dang mo ben canh
                }
                if (!mo || !x.cot) {
                    PkVe.kinh(g, l, x.bcy + len, w, 14, 7);
                    PkVe.chu(g, s, l + w / 2, x.bcy + len, 2);
                }
            }
        }
        if (nanXong != 0 && !bo && hang <= 3 && c.soLuc == 0) {      // bai dep (tu 9 diem): sao van quanh la bai
            PkVe.saoVan(g, x.bcx, x.my + h / 2, hang == 0 ? 26 : hang == 1 ? 18 : 10, PkVe.kep(nay - nanXong, hang == 0 ? 1300 : 900), hang == 0 ? 120 : 84, hang == 0, 5);
        }
    }

    private void veBay(Graphics g, T3Cho x, T3Canh c, long nay) {
        PkBay[] a = bay;
        for (int i = 0; i < a.length; i++) {
            PkBay b = a[i];
            long d = nay - b.t0;
            if (d < 0 || d >= b.dai) {
                continue;
            }
            int t = PkVe.kep(d, b.dai), p = PkVe.vao(t);
            int px = PkVe.giua(diemX(x, b.tu), diemX(x, b.den) + b.lx, p), py = PkVe.giua(diemY(x, c, b.tu, nay), diemY(x, c, b.den, nay) + b.ly, p) - VeBan.sin(t * 180 / 1024) * b.cao / 1024;
            if (b.so < 0) {
                PkVe.chip(g, px, py, -1 - b.so);
            } else {
                T3Ve.chong(g, px, py, b.so, c.von);
            }
        }
    }

    /** ruy bang ten bai cua nguoi thang o cho cua hu: no ra tu giua */
    private void veRuy(Graphics g, T3Cho x, T3Canh c, long nay) {
        if (c.soLuc == 0 || x.nho && c.an < 0) {    // man rat nho: ruy bang se che bai da lat, ten bai da co tren bai
            return;
        }
        long d = nay - c.soLuc - 420;
        if (d < 0) {
            return;
        }
        int k = c.an >= 0 ? T3Ve.THANG : c.loaiThang;
        String chu = null;
        if (c.an >= 0 && c.an != c.minh) {          // moi nguoi bo het, nguoi khac an hu: "Thang" tren may nguoi thua de hieu lam -> ghi ten
            chu = " th\u1eafng";
            chu = PkVe.cat(main.a.L, c.nguoi[c.an], (x.rw < 176 ? x.rw : 176) - 42 - main.a.L.a(chu)) + chu;
        }
        int day = chu != null ? main.a.L.a(chu) + 42 : k == 0 ? 126 : 112;
        int rong = (day < 112 ? 112 : day) * PkVe.nay(PkVe.kep(d, 420)) / 1024;
        if (rong > x.rw) {
            rong = x.rw;
        }
        if (rong > 56) {
            T3Ve.ruy(g, x.rx, x.ry, rong, k, chu, d);
            if (k <= 3) {                           // 9 diem tro len: phao sao
                PkVe.saoVan(g, x.rx, x.ry + 14, k == 0 ? 30 : k == 1 ? 22 : 12, PkVe.kep(d - 160, 1500), k == 0 ? 140 : 100, true, k);
            }
        }
    }

    /** tien thang / thua tung nguoi (du tung xu) bay len tren dau ; thay chu tien bay cua game (goi 52) */
    private void veTien(Graphics g, T3Cho x, T3Canh c, long nay) {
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
        for (int i = 0; i < T3Canh.GHE; i++) {
            int v = c.doi[i], k = c.o(i);
            if (v == 0 || !c.choi(i) || c.cho[i] < 0) {
                continue;
            }
            String s = (v > 0 ? "+" : "") + VeBan.so(v);
            boolean vang = v > 0 || !VeBan.hd();    // ban thuong: phong co vien toi cho ca hai
            if (PkVe.rongSo(s, vang) + 12 > x.fw[k]) {
                s = (v > 0 ? "+" : "") + VeBan.gon(v);
                vang &= x.so < 5 || PkVe.rongSo(s, true) + 10 <= x.fw[k];       // van khong du: so nho
            }
            int r = PkVe.rongSo(s, vang) / 2 + (x.so < 5 ? 6 : 5), fx = x.fn[k] == 1 ? x.fx[k] + r : x.fn[k] == 2 ? x.fx[k] - r : x.fx[k];
            if (k == 2 && x.kieu == T3Cho.NGANG && !x.cot && fx + r > x.mx - 3) {
                fx = x.mx - 3 - r;                  // khong de len 3 la cua minh
            }
            fx = PkVe.giua(PkVe.giuaMan(fx, r), x.tx[k] + x.rt / 2, roi);
            int fy = PkVe.giua(x.fy[k] + 18 - 14 * len / 1024, x.ty[k] + 13, roi);
            if (roi < 700) {
                PkVe.kinh(g, fx - r, fy - 2, 2 * r, 14, 7);
            }
            PkVe.so(g, s, fx, fy, 2, vang);
        }
    }

    // ------------------------------------------------------------------ nut

    private void nut(Graphics g, T3Cho x, int i, int mau, String chu, String so, boolean bat, int lun) {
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
        } else {                                    // cot nut hep ma so dai ("Theo 12.25tr"): chi ghi so
            String s = chu + " " + so;
            PkVe.chu(g, main.a.L.a(s) > w - 4 ? so : s, cx, y + h / 2 - 8, 2);
        }
    }

    private void veNut(Graphics g, T3Cho x, T3Canh c, long nay) {
        if (kx.l || VeBan.hd() && !dangChoi()) {            // HD: MENU / bang luat / o chat dang mo co nut rieng o day ("Dong", "Chat"...) -> tam cat nut cua minh
            return;
        }
        if (coTruoc(c)) {
            int w = main.a.L.a("Xem / B\u1ecf") + 18, y = x.oy, h = x.oh, bx = x.ox + (x.ow - w) / 2, giua = x.ox + x.ow / 2;
            VeBan.nut(g, x.ox, y, x.ow, h, truoc ? 0x2C88E2 : 0x3E6470, null, true);
            PkVe.o(g, "pk_tich", truoc ? 1 : 0, 0, 16, 16, x.od ? giua - 8 : bx - 2, x.od ? y + (h - 30) / 2 : y + h / 2 - 8);
            PkVe.chu(g, "Xem / B\u1ecf", x.od ? giua : bx + 16, x.od ? y + (h - 30) / 2 + 15 : y + h / 2 - 8, x.od ? 2 : 0);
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
    private void veTo(Graphics g, T3Cho x, T3Canh c, long nay) {
        PkVe.kinh(g, x.gx, x.gy, x.gw, x.gh, 8);
        int cho = x.vw[0] - 5;                      // chu phai nam gon trong vien nut
        String[] s = {"x2", main.a.L.a("1/2 h\u0169") > cho ? "1/2" : "1/2 h\u0169", "H\u0169", main.a.L.a("T\u1ea5t tay") > cho ? "H\u1ebft" : "T\u1ea5t tay"};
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
