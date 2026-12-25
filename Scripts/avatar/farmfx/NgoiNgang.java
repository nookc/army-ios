import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 41 (quan tri 08/12 15:28, sau khi xem demo: "nhin ngang on nha, lam thu di"): nguoi DANG CUOI thu ve than kieu NGOI NHIN NGANG.
 * Game goc chi co hinh nhin cheo phia truoc -> giu nguyen DAU cua nhan vat (mat, mat, toc, mu ... lop >= 30), con THAN (quan lop 10 + ao
 * lop 20) thay bang 1 KHUON ngoi nhin ngang (hinh ve moi bang code: than nghieng, tay cam cuong, chan vat qua suon thu) TO THEO MAU ao /
 * quan / giay / da cua chinh nhan vat (mau lay tu hinh mon do dang mac: ve thu ra bo dem roi dem mau nhieu nhat).
 * Khong lay duoc mau (hinh chua tai xong ...) -> ve nhu ban 40 (than goc cat o mat yen). Dung chung cho HD (x2) va man thuong / J2ME (x1).
 */
public final class NgoiNgang {
    /** tat / bat ca kieu nay (false = y nhu ban 40) */
    public static boolean BAT = true;
    /** khuon (than + chan cao ~14 don vi nhu than nhan vat goc): W x H diem anh net cao (K = 3 diem / don vi game, W va H chia het cho 6), hong tai (HX, HY) (chia het cho 3). Moi ky tu = 40 + vung * 15 + do sang (0..14); ' ' = trong.
     *  vung: 0 ao, 1 quan, 2 da, 3 giay. KHUON_A: do duc 0..9. Sinh boi hd/mk_khuon_ngoi.py (ve bang code). */
    static final int K = 3, W = 42, H = 54, HX = 12, HY = 30;
    /** hong (mat yen) cao hon diem neo chan HONG don vi; than lui ve sau lung LUI don vi so voi tam dau; ca nguoi ha HA don vi vao yen */
    static int HONG = 8, LUI = 1;
    public static int HA = 0;
    private static final String KHUON_M =
            "                                          " +
            "        +++++++++++++                     " +
            "     ++++++++++++++++++                   " +
            "    +++++,-++++++++,++++                  " +
            "   +++-01/,+,.00/-++--+++                 " +
            "  +++-///,+-111111/++.-+++                " +
            "  ++-....+,11111111/+,.-++                " +
            "  ++/...-+/111111111,+-.,++               " +
            " ++,/...,+0110011111/+,.-++               " +
            " ++-.../,+11/../11111,+--++               " +
            " ++....0-+00..../1111/+,.++               " +
            " ++....0.+.0.....01111,+.++I              " +
            "+++/...10++0/..../1111/+,++II  IIIIII     " +
            "++,/../11.+,0/..../1111,+++IIIIIIIIIIII   " +
            "++,.../111,+.0.....0111/+++IIIIIIJLLKII   " +
            "++,...01110++0/..../0/.KIIIIIIIIIIJKMLII  " +
            "++,...01111.+,1/...KJIIIIIIJJJLNNMJIKMJI  " +
            "++-...011111,+.0/.JIKMMMNNOOOOOOOOOKJMKI  " +
            "++-...1111110++/0-ILOOOOOOOOOOOOOOOMIKJI  " +
            "++-../1111111/+,0JJOOOOOOOOOOOOOOOOOIJII  " +
            "++-../11111111.++JKOOOOOOOOOOOOOOOONIIII  " +
            "++-../111111111/+IKOOOOOOOOOOOOOOOOLIII   " +
            "++-../11111111110KINOOOOOOOOONNOOOMII     " +
            "++-../1111110.../0JJMOONMLKJJIJKKJIII     " +
            "++-../1111/;::::::;IIIIIIIIIIIIIIII       " +
            "++-../111<::<=>=;::::IIJ,++               " +
            "++,../11<:;?@@@@@?><::::::+               " +
            "++,...1/:;?@@@@@@@@@@><;::::::            " +
            "++,---/;:?@@@@@@@@@@@@@@?=;:::::          " +
            "++-:::::;@@@@@@@@@@@@@@@@@@?=;:::         " +
            "++/:::::=@@@@@@@@@@@@@@@@@@@@@<::         " +
            "++0:::::=@@@@@@@@@@@@@@@@@@@@@@;::        " +
            "++./...:<@@@>=>>???@@@@@@@@@@@@>::        " +
            " ++,..0:;@@?=======>>>??@@@@@@@@::        " +
            " ++++-+::=@>=============>>?@@@@::        " +
            "  ++++++::>?>===============?@@?::        " +
            "     +++:::<????>>>=========?@@=::        " +
            "         ::::;;<=>?@???>>>>>@@@<::        " +
            "           :::::::::;=@@@@@@@@@:::        " +
            "             ::::::::<@@@@@@@@?::         " +
            "                  :::<@@@@@@@@>::         " +
            "                   ::=@@@@@@@@=::         " +
            "                  :::>^]]^^^^@<:::        " +
            "                  ::\\]\\[\\^^^^^]<:::       " +
            "                 ::<][[[\\^^^^^^^\\:::      " +
            "                 ::[\\[[[]^^^^^^^^\\::      " +
            "                 ::[\\[[\\^^^^^^^^^^;:      " +
            "                 ::=```````aaaaaaa<:      " +
            "                  ::bbbbbbbbbbbbba;:      " +
            "                  ::==\\\\^@?>=====<::      " +
            "                   ::::::::::::::::       " +
            "                     ::::::::::::         " +
            "                                          " +
            "                                          ";
    private static final String KHUON_A =
            "000000000000000000000000000000000000000000" +
            "000000001356788887641000000000000000000000" +
            "000001489999999999999610000000000000000000" +
            "000038999999999999999993000000000000000000" +
            "000399999999999999999999400000000000000000" +
            "001899999999999999999999920000000000000000" +
            "005999999999999999999999970000000000000000" +
            "008999999999999999999999992000000000000000" +
            "029999999999999999999999994000000000000000" +
            "059999999999999999999999995000000000000000" +
            "079999999999999999999999997000000000000000" +
            "089999999999999999999999999100000000000000" +
            "199999999999999999999999999710012343100000" +
            "299999999999999999999999999998999999961000" +
            "399999999999999999999999999999999999997000" +
            "499999999999999999999999999999999999999400" +
            "599999999999999999999999999999999999999700" +
            "599999999999999999999999999999999999999800" +
            "699999999999999999999999999999999999999800" +
            "799999999999999999999999999999999999999500" +
            "799999999999999999999999999999999999998100" +
            "799999999999999999999999999999999999982000" +
            "799999999999999999999999999999999999700000" +
            "699999999999999999999999999999999998100000" +
            "699999999999999999999999999988999740000000" +
            "599999999999999999999999996000000000000000" +
            "599999999999999999999999996000000000000000" +
            "599999999999999999999999999852000000000000" +
            "599999999999999999999999999999610000000000" +
            "699999999999999999999999999999971000000000" +
            "699999999999999999999999999999996000000000" +
            "599999999999999999999999999999999200000000" +
            "399999999999999999999999999999999500000000" +
            "089999999999999999999999999999999700000000" +
            "018999999999999999999999999999999700000000" +
            "001589999999999999999999999999999600000000" +
            "000001335999999999999999999999999500000000" +
            "000000000289999999999999999999999300000000" +
            "000000000004799999999999999999999100000000" +
            "000000000000012456999999999999998000000000" +
            "000000000000000000189999999999997000000000" +
            "000000000000000000089999999999998000000000" +
            "000000000000000000399999999999999400000000" +
            "000000000000000000799999999999999930000000" +
            "000000000000000001999999999999999991000000" +
            "000000000000000003999999999999999996000000" +
            "000000000000000003999999999999999998000000" +
            "000000000000000002999999999999999999000000" +
            "000000000000000000899999999999999997000000" +
            "000000000000000000499999999999999993000000" +
            "000000000000000000048999999999999830000000" +
            "000000000000000000000346676543221000000000" +
            "000000000000000000000000000000000000000000" +
            "000000000000000000000000000000000000000000";

    private static final int DA_MD = 0xFFDAB8;
    private static final int N_GOM = 4;
    private static final ld[] gP = new ld[N_GOM];
    private static final int[] gA = new int[N_GOM], gX = new int[N_GOM], gY = new int[N_GOM], gD = new int[N_GOM];
    private static int nGom;
    private static boolean daVe;
    private static final Hashtable mauMon = new Hashtable();        // ld -> int[] {mau chinh, mau phan duoi} | Long (luc thu hong)
    private static final Hashtable anh = new Hashtable();           // Long (4 mau) -> Image
    private static Image bo;
    private static Graphics boG;
    private static int[] boPx;
    private static int boS;
    private static final int BW = 72, BH = 84;
    private static final int[] dem = new int[4096];

    private NgoiNgang() {
    }

    /** dau luot ve 1 nguoi cuoi (ThuMuot.cuoiTruoc) */
    static void dau() {
        nGom = 0;
        daVe = false;
    }

    /** mon than (lop 10..29) cua nguoi dang cuoi: gom lai, chua ve */
    static void gom(ld p, int a, int x, int y, int d) {
        if (nGom < N_GOM) {
            gP[nGom] = p;
            gA[nGom] = a;
            gX[nGom] = x;
            gY[nGom] = y;
            gD[nGom] = d;
            nGom++;
        }
    }

    /** truoc mon DAU dau tien (lop >= 30; ke = mon do) hoac cuoi luot ve (ke = null): ve than nhin ngang 1 lan */
    static void xa(Graphics g, ld ke) {
        if (nGom == 0) {
            return;
        }
        int n = nGom;
        nGom = 0;
        boolean ok = false;
        try {
            ok = veKhuon(g, n, ke);
        } catch (Throwable e) {
            ok = false;
        }
        if (ok) {
            daVe = true;
        } else {
            for (int i = 0; i < n; i++) {
                HdUi.veCat(gP[i], g, gA[i], gX[i], gY[i], gD[i]);
            }
        }
        for (int i = 0; i < n; i++) {
            gP[i] = null;
        }
    }

    /** ThuMuot.cuoiSau: than da ve kieu nhin ngang -> khong ve lop truoc cua thu (chan nguoi vat ra ngoai suon thu) */
    static boolean daVe() {
        boolean v = daVe;
        daVe = false;
        return v;
    }

    private static boolean veKhuon(Graphics g, int n, ld ke) {
        int s = js.ay <= 0 ? 1 : js.ay;
        ld ao = null, quan = null;
        int x = gX[0], y = gY[0], d = gD[0];
        for (int i = 0; i < n; i++) {
            if (gP[i].j >= 20) {
                ao = gP[i];
            } else {
                quan = gP[i];
            }
        }
        int da = DA_MD;
        if (ke != null && ke.j == 30) {
            int[] m = mau(ke, s, -1);
            if (m != null) {
                da = m[0];
            }
        }
        int[] mq = quan == null ? null : mau(quan, s, da);
        int[] ma = ao == null ? null : mau(ao, s, da);
        if ((quan != null && mq == null) || (ao != null && ma == null)) {
            return false;                           // hinh chua tai xong: ve kieu cu, luot sau thu lai
        }
        int cAo = ma != null ? ma[0] : da;
        int cQuan = mq != null ? mq[0] : (ma != null ? ma[1] : da);
        int cGiay = mq != null ? mq[1] : cQuan;
        Image im = to(g, cAo, cQuan, da, cGiay, s);
        if (im == null) {
            return false;
        }
        boolean trai = d == gx.J;
        int w = im.getWidth(), h = im.getHeight();
        int hx = HX * w / W, hy = HY * h / H;
        int hongX = x + (trai ? LUI : -LUI) * s;
        int hongY = y - HONG * s;
        int left = trai ? hongX - (w - hx) : hongX - hx;
        g.drawRegion(im, 0, 0, w, h, trai ? gx.J : 0, left, hongY - hy, 0);
        return true;
    }

    private static int sang(int c, int sh) {
        int t = sh * 255 / 14;
        if (t <= 160) {
            return c * (t + 24) / 184;
        }
        return c + (255 - c) * (t - 160) * 6 / 950;
    }

    private static int hdCo = -1;

    /** ban app (may ve j2n): setStrokeStyle(0x4846) = anh createRGBImage ke tiep la anh net cao he so 3. J2ME that: loi / luu gia tri la */
    private static boolean netCao(Graphics g) {
        if (hdCo == 0) {
            return false;
        }
        try {
            int st = g.getStrokeStyle();
            g.setStrokeStyle(0x4846);
            if (g.getStrokeStyle() != st) {
                g.setStrokeStyle(Graphics.SOLID);
                hdCo = 0;
                return false;
            }
            hdCo = 1;
            return true;
        } catch (Throwable e) {
            hdCo = 0;
            return false;
        }
    }

    /** anh khuon da to 4 mau (luu theo mau lam tron 5 bit / kenh). Ban app: anh net cao x3; J2ME: thu ve s (1 / 2) diem / don vi */
    private static Image to(Graphics g, int cAo, int cQuan, int cDa, int cGiay, int s) {
        long kk = ((long) nen(cAo) << 45) | ((long) nen(cQuan) << 30) | ((long) nen(cDa) << 15) | nen(cGiay);
        Long key = new Long(kk);
        Object o = anh.get(key);
        if (o instanceof Image) {
            return (Image) o;
        }
        if (anh.size() > 48) {
            anh.clear();
        }
        int[] mau = { cAo, cQuan, cDa, cGiay };
        int[] px = new int[W * H];
        for (int i = 0; i < px.length; i++) {
            char ch = KHUON_M.charAt(i);
            if (ch == ' ') {
                continue;
            }
            int v = ch - 40;
            int c = mau[v / 15], sh = v % 15;
            int al = (KHUON_A.charAt(i) - '0') * 255 / 9;
            px[i] = (al << 24) | (sang((c >> 16) & 255, sh) << 16) | (sang((c >> 8) & 255, sh) << 8) | sang(c & 255, sh);
        }
        Image im;
        if (netCao(g)) {
            im = Image.createRGBImage(px, W, H, true);
        } else {
            int k = s >= 2 ? 2 : 1;                 // thu nho K -> k diem / don vi: trung binh theo dien tich (luoi con 2 x 2 moi diem dich)
            int w2 = W * k / K, h2 = H * k / K;
            int[] nho = new int[w2 * h2];
            for (int yy = 0; yy < h2; yy++) {
                for (int xx = 0; xx < w2; xx++) {
                    int a = 0, r = 0, gg = 0, b = 0, n = 0;
                    for (int qy = 0; qy < K; qy++) {
                        int sy = (yy * K * K + qy * K + K / 2) / (k * K);
                        for (int qx = 0; qx < K; qx++) {
                            int sx = (xx * K * K + qx * K + K / 2) / (k * K);
                            int p = px[(sy >= H ? H - 1 : sy) * W + (sx >= W ? W - 1 : sx)];
                            int pa = p >>> 24;
                            a += pa;
                            r += ((p >> 16) & 255) * pa;
                            gg += ((p >> 8) & 255) * pa;
                            b += (p & 255) * pa;
                            n++;
                        }
                    }
                    if (a > 0) {
                        nho[yy * w2 + xx] = ((a / n >= 128 ? 255 : 0) << 24) | ((r / a) << 16) | ((gg / a) << 8) | (b / a);
                    }
                }
            }
            im = Image.createRGBImage(nho, w2, h2, true);
        }
        anh.put(key, im);
        return im;
    }

    private static int nen(int c) {
        return (((c >> 19) & 31) << 10) | (((c >> 11) & 31) << 5) | ((c >> 3) & 31);
    }

    /**
     * mau cua 1 mon do: ve thu khung dung ra bo dem nen hong tim roi dem mau nhieu nhat (bo net vien toi, bo mau da neu biet da).
     * tra {mau ca mon / nua tren, mau 22 phan tram duoi cung (giay)} ; null = chua co hinh (thu lai sau 0,4 giay).
     */
    private static int[] mau(ld p, int s, int da) {
        Object o = mauMon.get(p);
        long nay = System.currentTimeMillis();
        if (o instanceof int[]) {
            return (int[]) o;
        }
        if (o instanceof Long && nay - ((Long) o).longValue() < 400 && nay >= ((Long) o).longValue()) {
            return null;
        }
        if (mauMon.size() > 400) {
            mauMon.clear();
        }
        int[] kq = null;
        try {
            kq = doMau(p, s, da);
        } catch (Throwable e) {
            kq = null;
        }
        if (kq == null) {
            mauMon.put(p, new Long(nay));
        } else {
            mauMon.put(p, kq);
        }
        return kq;
    }

    private static int[] doMau(ld p, int s, int da) {
        int w = BW * s, h = BH * s;
        if (bo == null || boS != s) {
            bo = Image.createImage(w, h);
            boG = bo.getGraphics();
            boPx = new int[w * h];
            boS = s;
        }
        boG.setClip(0, 0, w, h);
        boG.setColor(0xFF00FF);
        boG.fillRect(0, 0, w, h);
        p.a(boG, 0, (BW / 2) * s, (BH - 8) * s, 0);
        bo.getRGB(boPx, 0, w, 0, 0, w, h);
        // ban 72: ve lan 2 tren nen xanh la; diem khac nhau giua 2 nen = diem mo (lua, tan sang, vien mem) -> bo, khong de mau nen hong tim lot vao mau than
        boG.setColor(0x00FF00);
        boG.fillRect(0, 0, w, h);
        p.a(boG, 0, (BW / 2) * s, (BH - 8) * s, 0);
        int[] px2 = new int[w * h];
        bo.getRGB(px2, 0, w, 0, 0, w, h);
        for (int i = 0; i < px2.length; i++) {
            int c = boPx[i], e = px2[i], dr = ((c >> 16) & 255) - ((e >> 16) & 255), dg = ((c >> 8) & 255) - ((e >> 8) & 255), db = (c & 255) - (e & 255);
            if ((dr < 0 ? -dr : dr) + (dg < 0 ? -dg : dg) + (db < 0 ? -db : db) > 36) {
                boPx[i] = 0xFF00FF;
            }
        }
        int y0 = -1, y1 = -1;
        for (int i = 0; i < boPx.length; i++) {
            if (!nenBo(boPx[i])) {
                if (y0 < 0) {
                    y0 = i / w;
                }
                y1 = i / w;
            }
        }
        if (y0 < 0) {
            return null;
        }
        int cao = y1 - y0 + 1;
        boolean quan = p.j < 20;
        int c1 = quan ? nhieu(w, y0, y0 + cao * 62 / 100 + 1, da) : nhieu(w, y0, y1 + 1, da);
        if (c1 < 0) {
            c1 = nhieu(w, y0, y1 + 1, -1);
        }
        if (c1 < 0) {
            return null;
        }
        int duoi = cao * 22 / 100 < 2 ? 2 : cao * 22 / 100;
        int c2 = nhieu(w, y1 + 1 - duoi < y0 ? y0 : y1 + 1 - duoi, y1 + 1, da);
        if (c2 < 0) {
            c2 = c1;
        }
        return new int[] { c1, c2 };
    }

    private static boolean nenBo(int c) {
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        return r > 225 && g < 30 && b > 225;
    }

    /** mau nhieu nhat trong cac hang [ya, yb) cua bo dem (o 4 bit / kenh); bo diem toi (vien) tru khi gan nhu toan toi; -1 = khong co */
    private static int nhieu(int w, int ya, int yb, int da) {
        for (int luot = 0; luot < 2; luot++) {
            for (int i = 0; i < dem.length; i++) {
                dem[i] = 0;
            }
            int tong = 0, giu = 0;
            for (int i = ya * w; i < yb * w; i++) {
                int c = boPx[i];
                if (nenBo(c)) {
                    continue;
                }
                int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
                tong++;
                if (luot == 0) {
                    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
                    if (mx < 72) {
                        continue;
                    }
                    if (da >= 0) {
                        int dr = r - ((da >> 16) & 255), dg = g - ((da >> 8) & 255), db = b - (da & 255);
                        if ((dr < 0 ? -dr : dr) + (dg < 0 ? -dg : dg) + (db < 0 ? -db : db) < 70) {
                            continue;
                        }
                    }
                }
                giu++;
                dem[((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4)]++;
            }
            if (tong == 0) {
                return -1;
            }
            if (giu * 8 >= tong) {
                break;                              // du diem sang: dung luot nay; khong thi dem lai ca diem toi / mau da
            }
        }
        int tot = 0;
        for (int i = 1; i < dem.length; i++) {
            if (dem[i] > dem[tot]) {
                tot = i;
            }
        }
        if (dem[tot] == 0) {
            return -1;
        }
        long sr = 0, sg = 0, sb = 0;
        int n = 0;
        for (int i = ya * w; i < yb * w; i++) {
            int c = boPx[i];
            int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
            if ((((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4)) == tot && !nenBo(c)) {
                sr += r;
                sg += g;
                sb += b;
                n++;
            }
        }
        if (n == 0) {
            return -1;
        }
        return (int) (((sr / n) << 16) | ((sg / n) << 8) | (sb / n));
    }
}
