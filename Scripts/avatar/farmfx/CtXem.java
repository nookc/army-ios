/**
 * Chien Truong Sinh Ton - sanh cua app (may ve 3D): xoay, nghieng, phong to nhan vat bang ngon tay ; "ngam ky" = bang nut lui het, nhan vat ra giua man.
 * Tay chi dat DICH, moi khung nhip() dua hinh toi dich bang lo xo tat dan: toa do cham la diem logic (1 diem = 3 - 4 diem anh that), di thang theo tay thi xoay cham
 * se giat tung nac. Cham, phim va ve deu nam tren luong su kien nen khong can khoa ; khong cap phat gi trong khung hinh. May Java (CtVe2) khong dung toi lop nay.
 */
final class CtXem {
    /** ngon di qua ngan nay diem moi la keo ; nhac tay roi dat lai trong ngan nay ms la cham dup */
    private static final int NGUONG = 5, DUP = 300;
    /** khong ai dung toi ngan nay ms thi nhan vat tu quay ve dang dau ; dang ngam ky thi de lau hon (dang xem canh sau lung) */
    private static final int CHO_VE = 6000, CHO_VE_KY = 14000;
    /** ngam ky: chum lai toi da (thay rong ra quanh nguoi) */
    private static final float XA_NHAT = .78f;
    /** may nhin ngua tu -5 toi 25 do quanh nhan vat ; giua khoang dau + vai, nguoi cao (m) */
    private static final float E0 = -.087f, E1 = .436f, DAU = .97f;
    static final float CAO = 1.45f;
    /** da tung xoay nhan vat (tu luc mo app): thoi ve hai mui ten goi y */
    static boolean biet;

    // ---- moi thu 3 so: dang o, van toc, dich
    /** goc xoay them (rad) cua minh, cua dong doi ; duong = mat truoc chay sang phai man */
    private final float[][] goc = {new float[3], new float[3]};
    /** may ngua them (rad) ; phong ; diem nhin cao them, sang ngang luc phong to (m) ; 0 thuong .. 1 ngam ky ; diem nhin lech ve nguoi nao (-1 minh, 1 dong doi) */
    private final float[] ngua = new float[3], phong = {1, 0, 1}, them = new float[3], sang = new float[3], ky = new float[3], ben = new float[3];
    /** nguoi kia dung ne ra khi mot nguoi dang duoc ngam ; hai cho dung cach giua bao nhieu */
    private final float[][] ne = {new float[3], new float[3]};
    /** cach ; bo canh dang phai lay vua khung: nua be ngang, dinh cao so voi chan (m, 0 = khong deo) */
    private final float[] cach = new float[3], rong = new float[3], dinh = new float[3];
    /** 0 theo tay, 1 buong tay: truot theo da toi dich xa hon, 2 dang tu ve dang dau */
    private final int[] kieu = new int[2];
    private final float[] veTu = new float[2], veV = new float[2];
    private final long[] veT = new long[2];
    /** duoc lam tro bao nhieu (vay tay, nhun nhay, ngoanh nhin canh: nv_dang.h) : 1 thoai mai, 0 dung yen cho nguoi choi xoay, soi gan. Tho, toc, canh van dong */
    private final float[] tro = {1, 1};
    boolean mo;
    /** dang ngam / dang keo nguoi nao */
    private int ai;
    private int giuPhim;

    // ---- ngon tay
    private final boolean[] co = new boolean[2], di = new boolean[2];
    private final int[] x = new int[2], y = new int[2], x0 = new int[2], y0 = new int[2];
    private boolean tren, chum, haiNgon, doc, lanHai;
    private int tichX, tichY;
    private float cachTay, phong0, them0, sang0, xTay, yTay;
    private long nhanT, chamT, chamCho;
    /** da ve may khung tu luc cham lan dau: khung hinh khung lai lau thi cham lan hai toi tre, van tinh la cham dup */
    private int khungCho;
    /** vai moc gan nhat cua goc dich + gio, de biet luc buong tay ngon dang di nhanh bao nhieu */
    private static final int MOC = 8;
    private final float[] mocG = new float[MOC];
    private final long[] mocT = new long[MOC];
    private int mocN;
    private float chamCao, chamNgang;

    // ---- bo cuc khung nay (khung() tinh, CtVe3.sanh dung): diem man / met, cao diem nhin so voi chan, cho cua diem nhin tren man, goc may, xa
    float s = 100, cao, ngang, mx, my, e, xa;
    private float s0 = 100, toMax = 2.2f, e0;

    /** ve lai tu dau, khong chuyen dong (vua vao sanh) */
    void lai() {
        for (int i = 0; i < 2; i++) {
            goc[i][0] = goc[i][1] = goc[i][2] = 0;
            ne[i][0] = ne[i][1] = ne[i][2] = 0;
            kieu[i] = 0;
        }
        ngua[0] = ngua[1] = ngua[2] = them[0] = them[1] = them[2] = sang[0] = sang[1] = sang[2] = ky[0] = ky[1] = ky[2] = ben[0] = ben[1] = ben[2] = 0;
        phong[0] = phong[2] = 1;
        phong[1] = 0;
        cach[1] = 0;
        cach[0] = cach[2];
        mo = false;
        ai = giuPhim = 0;
        tha();
    }

    /** nguoi i vua hien ra: dang dung nghieng, toi gio luc thi quay lai nhin nguoi choi */
    void chao(int i, long luc) {
        veTu[i] = goc[i][0] = goc[i][2] = i == 0 ? -.95f : .95f;
        goc[i][1] = veV[i] = 0;
        veT[i] = luc;
        kieu[i] = 2;
    }

    /** bo het ngon tay, phim dang giu: khong tinh la cham, khong quay theo da */
    void tha() {
        co[0] = co[1] = chum = haiNgon = false;
        giuPhim = 0;
        chamCho = 0;
    }

    void bat(int n) {
        mo = true;
        ai = n;
        ky[2] = 1;
        xaRa();
        chamCho = 0;
    }

    /** thoi ngam: bang nut truot vao, may va nhan vat tu ve dang dau */
    void tat() {
        if (!mo) {
            return;
        }
        mo = false;
        ky[2] = ngua[2] = 0;
        xaRa();
        giuPhim = 0;
        chamCho = 0;
        chamT = -99999;
    }

    /** 0 = bang nut dang hien du, 1 = da lui het */
    float an() {
        return ky[0] < .002f ? 0 : ky[0] > .996f ? 1 : ky[0];
    }

    float goc(int i) {
        return goc[i][0];
    }

    float tro(int i) {
        return tro[i];
    }

    /** cho dung cua nguoi i tren hang ngang (m, duong = ben phai man) */
    float cho(int i) {
        return i == 0 ? -cach[0] - ne[0][0] : cach[0] + ne[1][0];
    }

    /** may nhin vao nguoi dung o dau tren hang ngang do (chua ke ngang: dang nhin lech ra canh) */
    float giua() {
        return cach[0] * ben[0];
    }

    // ------------------------------------------------------------------ tay

    private static float kep(float v, float a, float c) {
        return v < a ? a : v > c ? c : v;
    }

    /** ngon k dat xuong canh ; n: dang tren (hoac gan) nguoi nao, tr: dung tren nguoi do, cao, lech: cham vao cho cao, lech sang phai bao nhieu met */
    void nhan(int k, int px, int py, int n, boolean tr, float cao, float lech, long nay) {
        x[k] = x0[k] = px;
        y[k] = y0[k] = py;
        co[k] = true;
        di[k] = false;
        chamT = nay;
        if (co[1 - k]) {                                            // ngon thu hai: chum / xoe
            chum = haiNgon = true;
            di[0] = di[1] = true;
            cachTay = Math.max(24, xaTay());
            phong0 = phong[2];
            them0 = them[2];
            sang0 = sang[2];
            xTay = (x[0] + x[1]) * .5f;
            yTay = (y[0] + y[1]) * .5f;
            chamCho = 0;
            return;
        }
        haiNgon = doc = false;
        tichX = tichY = mocN = 0;
        tren = tr;
        chamCao = cao;
        chamNgang = lech;
        nhanT = nay;
        lanHai = chamCho != 0 && (nay - chamCho < DUP || khungCho < 3) && tr && (mo || n == ai);
        chamCho = lanHai ? 0 : chamCho;
        if (!mo) {
            ai = n;
        }
        float[] c = goc[ai];
        if (kieu[ai] != 0) {                                        // dang quay ma dat tay vao: giu lai em
            c[2] = c[0] + c[1] * .05f;
            kieu[ai] = 0;
        }
    }

    private float xaTay() {
        float a = x[0] - x[1], b = y[0] - y[1];
        return (float) Math.sqrt(a * a + b * b);
    }

    void keo(int k, int px, int py, long nay) {
        if (!co[k]) {
            return;
        }
        float a = px - x[k], b = py - y[k];
        x[k] = px;
        y[k] = py;
        chamT = nay;
        if (chum) {
            float m = mo ? XA_NHAT : 1;
            phong[2] = kep(phong0 * xaTay() / cachTay, m * .94f, toMax * 1.05f);
            if (phong[2] > 1.05f) {                                 // hai ngon cung truot: xem len dau, xuong giay, ra dau canh
                them[2] = kep(them0 + ((y[0] + y[1]) * .5f - yTay) / s, .20f - DAU, Math.max(.75f, dinh[2] - DAU - .3f));
                sang[2] = kep(sang0 - ((x[0] + x[1]) * .5f - xTay) / s, -Math.max(.6f, rong[2]), Math.max(.6f, rong[2]));
            }
            return;
        }
        if (!di[k]) {
            float p = px - x0[k], q = py - y0[k], l = (float) Math.sqrt(p * p + q * q);
            if (l < NGUONG) {
                return;
            }
            di[k] = true;                                           // chi tinh phan vuot nguong: khong giat luc bat dau
            a = p * (l - NGUONG) / l;
            b = q * (l - NGUONG) / l;
        }
        goc[ai][2] += a / (s * .45f);                               // 0,45 m = mat ngoai cua toc, vai: hinh chay dung theo ngon tay
        mocG[mocN % MOC] = goc[ai][2];
        mocT[mocN++ % MOC] = nay;
        biet |= Math.abs(goc[ai][2]) > .35f;
        tichX += Math.abs((int) a);
        tichY += (int) b;
        if (!doc) {                                                 // vuot ngang hoi cheo khong lam nghieng may
            int t = Math.abs(tichY);
            if (t < 12 || t * 2 < tichX) {
                return;
            }
            doc = true;
            b = tichY > 0 ? t - 11 : 11 - t;
        }
        ngua[2] = kep(ngua[2] + b / (s * 1.15f), E0 - e0, E1 - e0);
    }

    /** nhac ngon k */
    void nha(int k, long nay) {
        if (!co[k]) {
            return;
        }
        co[k] = false;
        chamT = nay;
        if (chum) {
            chum = false;
            phong[2] = kep(phong[2], mo ? XA_NHAT : 1, toMax);
            if (phong[2] < 1.12f) {
                float p = Math.min(1, phong[2]);
                xaRa();
                phong[2] = p;
            }
            return;
        }
        if (di[k] || haiNgon) {
            goc[ai][2] += kep(nhanhTay(nay), -14, 14) * .27f;
            kieu[ai] = 1;
            return;
        }
        if (nay - nhanT > 600) {                                    // giu lau: khong phai cham
            return;
        }
        if (!tren) {
            return;
        }
        if (lanHai) {                                               // cham dup: gan / xa ; cham vao giay, vao canh thi nhin gan cho do
            lanHai = false;
            if (phong[2] > 1.1f) {
                xaRa();
            } else {
                phong[2] = toMax;
                boolean xa = Math.abs(chamNgang) > .5f && rong[2] > .6f;      // cham vao canh (khong deo canh thi luon nhin nguoi)
                them[2] = chamCao < .62f || chamCao > 1.35f || xa ? kep(chamCao, .28f, Math.max(1.2f, dinh[2] - .4f)) - DAU : 0;
                sang[2] = xa ? kep(chamNgang, -rong[2] * .55f, rong[2] * .55f) : 0;
            }
            return;
        }
        chamCho = nay;
        khungCho = 0;
    }

    /** rad / giay cua ngon tay trong ~0,1 giay cuoi ; dung tay roi moi nhac thi 0 */
    private float nhanhTay(long nay) {
        if (mocN < 2 || nay - mocT[(mocN - 1) % MOC] > 70) {
            return 0;
        }
        int c = (mocN - 1) % MOC, d = c;
        for (int i = Math.max(0, mocN - MOC); i < mocN; i++) {
            if (nay - mocT[i % MOC] <= 110) {
                d = i % MOC;
                break;
            }
        }
        long t = mocT[c] - mocT[d];
        return t < 12 ? 0 : (mocG[c] - mocG[d]) * 1000 / t;
    }

    private void xaRa() {
        phong[2] = 1;
        them[2] = sang[2] = 0;
    }

    // ------------------------------------------------------------------ phim cung

    /** 2 = gan them, 8 = xa ra ; dang ngam thi 4 6 xoay, 5 = thoi ngam. true = da dung phim nay, noi goi khoi lam gi nua */
    boolean phim(int n, boolean on, long nay) {
        int ngang = n == -3 || n == '4' ? -1 : n == -4 || n == '6' ? 1 : 0;
        if (!on) {
            if (ngang != 0 && ngang == giuPhim) {
                giuPhim = 0;
                chamT = nay;
                return true;
            }
            return false;
        }
        boolean len = n == -1 || n == '2', xuong = n == -2 || n == '8';
        if (len) {
            if (!mo) {
                bat(ai);
            } else {
                boolean xa = phong[2] < .95f;
                xaRa();
                phong[2] = xa ? 1 : toMax;
            }
        } else if (!mo) {
            return false;
        } else if (ngang != 0) {
            giuPhim = ngang;
            biet = true;
        } else if (xuong) {
            boolean gan = phong[2] > 1.1f;
            xaRa();
            phong[2] = gan ? 1 : XA_NHAT;
        } else {
            tat();
            return n == -5 || n == '5';                             // phim khac: ve sanh thuong roi lam viec cu cua no
        }
        chamT = nay;
        return true;
    }

    // ------------------------------------------------------------------ moi khung

    /** lo xo tat dan toi han: c[0] toi c[2] trong khoang 2 x lau (giay), khong vot qua, nhanh cham bao nhieu khung / giay cung nhu nhau */
    private static void theo(float[] c, float lau, float dt) {
        float w = 2 / lau, p = w * dt, f = 1 / (1 + p + .48f * p * p + .235f * p * p * p), d = c[0] - c[2], q = (c[1] + w * d) * dt;
        c[1] = (c[1] - w * q) * f;
        c[0] = c[2] + (d + q) * f;
    }

    /** banCo: cho ben phai co dong doi dang dung (ve duoc) ; hai: sanh dang o che do hai nguoi ; canhR, canhC: bo canh cua hai nguoi (CtVe3) */
    void nhip(long nay, float dt, boolean hai, boolean banCo, float rongHai, float[] canhR, float[] canhC) {
        if (chamCho != 0 && ++khungCho > 2 && Math.abs(nay - chamCho) >= DUP) {      // cham 1 cai: ngam ky / thoi ngam
            chamCho = 0;
            if (mo) {
                tat();
            } else {
                bat(ai);
            }
            CtAm.keu(CtAm.NUT, 50);
        }
        if (ai == 1 && !banCo) {                                    // dong doi vua roi di
            tat();
            ai = 0;
            xaRa();
        }
        boolean tay = co[0] || co[1] || giuPhim != 0;
        if (tay) {
            chamT = nay;
        }
        boolean nghi = nay - chamT > (mo ? CHO_VE_KY : CHO_VE) || nay < chamT - 1000;
        for (int i = 0; i < 2; i++) {
            xoay(i, nay, dt, nghi);
            boolean yen = kieu[i] == 2 || i == ai && (tay || phong[2] > 1.25f || nay - chamT < 2500 && nay >= chamT);
            tro[i] += ((yen ? 0 : 1) - tro[i]) * dt * 7 / (1 + dt * 7);
        }
        if (nghi) {
            ngua[2] = 0;
        }
        theo(ngua, nghi || !tay ? .45f : .09f, dt);
        theo(phong, chum ? .07f : .19f, dt);
        theo(them, chum ? .07f : .19f, dt);
        theo(sang, chum ? .07f : .19f, dt);
        theo(ky, .20f, dt);
        cach[2] = hai ? rongHai : 0;
        theo(cach, .16f, dt);
        boolean ca = banCo && !mo;                                  // sanh thuong co dong doi: vua ca hai bo canh
        rong[2] = ca ? Math.max(canhR[0], canhR[1]) : canhR[ai];
        dinh[2] = ca ? Math.max(canhC[0], canhC[1]) : canhC[ai];
        theo(rong, .45f, dt);
        theo(dinh, .45f, dt);
        ben[2] = !hai || !mo && phong[2] < 1.1f ? 0 : ai == 0 ? -1 : 1;
        theo(ben, .20f, dt);
        for (int i = 0; i < 2; i++) {
            ne[i][2] = mo && hai && i != ai ? 1.7f : 0;
            theo(ne[i], .22f, dt);
        }
    }

    private void xoay(int i, long nay, float dt, boolean nghi) {
        float[] c = goc[i];
        boolean giu = i == ai && (co[0] || co[1] || giuPhim != 0);
        if (i == ai && giuPhim != 0) {
            c[2] += giuPhim * 2.3f * dt;
            kieu[i] = 1;
            theo(c, .16f, dt);
        } else if (kieu[i] == 2) {                                  // tu ve dang dau: em luc bat dau lan luc dung
            float ms = 1300 + 520 * Math.abs(veTu[i]), u = kep((nay - veT[i]) / ms, 0, 1), v = 1 - u, cu = c[0];
            c[0] = c[2] = veTu[i] * (1 - u * u * u * (u * (u * 6 - 15) + 10)) + veV[i] * ms * .001f * u * v * v * v;      // so hang sau: dang quay do da thi noi tiep da do, khong khung lai
            c[1] = (c[0] - cu) / dt;
            if (u >= 1) {
                kieu[i] = 0;
            }
        } else {
            theo(c, kieu[i] == 1 ? .36f : .05f, dt);
        }
        if (nghi && !giu && kieu[i] != 2) {
            float g = c[0] - 6.2831853f * (float) Math.floor(c[0] / 6.2831853f + .5f);      // duong ngan nhat
            if (Math.abs(g) > .004f) {
                c[0] = c[2] = veTu[i] = g;
                veV[i] = kep(c[1], -6, 6);
                veT[i] = nay;
                kieu[i] = 2;
            }
        }
    }

    // ------------------------------------------------------------------ bo cuc

    private static float tron(float a, float b, float k) {
        return a + (b - a) * k;
    }

    /**
     * Man w x h diem ; giuaX, khuW: giua va be ngang phan trong ben trai bang nut, chan: hang diem dat ban chan luc thuong. Tinh s, cao, mx, my, e, xa.
     * Luc phong 1: ca nguoi va bo canh (canh to thi may lui ra, nguoi nho di co chung muc) ; phong toi da: dau va vai day man, diem nhin len dan theo dau nen dau
     * khong bao gio ra khoi man.
     */
    void khung(int w, int h, boolean docM, int giuaX, int khuW, int chan) {
        float k = ky[0], sG = docM ? w * (h < 400 ? .33f : .39f) : Math.max(w * .2f, Math.min(h * .36f, khuW * .46f)), sB = docM ? w * .47f : Math.min(h * .53f, w * .30f), chanB = docM ? h * (.68f + .08f * kep(dinh[0] - 1.5f, 0, 1)) : h * .945f;      // man doc: canh cao thi dung thap xuong, ca bo nam giua man
        float c = Math.max(CAO, dinh[0]) + .10f, sA = Math.max(sG * (docM ? .80f : .64f), Math.min(sG, chan * (docM ? .57f : 1) / c));
        sB = Math.max(sB * (docM ? .70f : .56f), Math.min(sB, Math.min(chanB / c, (w * .5f - 6) / Math.max(.5f, rong[0] * .92f))));
        s0 = tron(sA, sB, k);
        toMax = Math.max(1.3f, (docM ? Math.min(w, h * .8f) : h / 1.09f) / s0);
        float t = phong[0], g = kep((1 - 1 / Math.max(1, t)) / (1 - 1 / toMax), 0, 1), nua = .72f;
        s = s0 * t;
        cao = tron(nua, DAU + them[0], g);
        ngang = sang[0] * g;
        mx = tron(giuaX, w * .5f, k);
        my = tron(tron(chan, chanB, k) - nua * s0 * Math.min(1, t), docM ? tron(chan * .60f, h * .5f, k) : h * .515f, g);
        e0 = tron(docM ? .19f : .15f, .07f, g);
        e = kep(e0 + ngua[0], E0, E1);
        xa = 4.7f * (float) Math.sqrt(sG / s);                       // lui may that chu khong mo rong ong kinh: canh xoe ve phia may khong bi phinh to
    }

    /** dinh dau cach chan bao nhieu diem man luc nay */
    float caoMan() {
        return CAO * s;
    }

    /** do dam cua hai mui ten goi y 0..1: chi luc sanh dang yen, chua ai xoay lan nao */
    private float goiY;

    float goiY(float dt, boolean duoc) {
        goiY = kep(goiY + (duoc && !biet && !mo && !co[0] && phong[0] < 1.05f ? dt * 1.2f : -dt * 2.2f), 0, 1);
        return goiY;
    }
}
