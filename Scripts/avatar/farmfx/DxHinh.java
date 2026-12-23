import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Dua Xe - kho hinh: phan chung nap 1 lan, phan rieng cua truong dua (canh) chi giu 1 bo trong bo nho */
final class DxHinh {
    static final int SO_CANH = 10;
    static final String[] TEN = {"Ph\u1ed1 \u0110\u00eam", "B\u00e3i Bi\u1ec3n", "Sa M\u1ea1c", "N\u00fai Tuy\u1ebft", "R\u1eebng Xanh", "N\u00fai L\u1eeda",
            "X\u1ee9 K\u1eb9o", "C\u1ed1 \u0110\u00f4", "\u0110\u1ed3ng Qu\u00ea", "V\u0169 Tr\u1ee5"};
    /** ten hinh tung loai vat (thu tu nhu DxMoPhong.NON ..) */
    private static final String[] VAT = {"non", "thung", "rao", "go", "da", "tuong", "dau", "bun", "binh", "binhcao", "mui", "khien", "qua", "xecham"};

    static int canh = -1;
    static Image xa, gan, duong, dat, troi, tan;
    /** vat ven duong phia tren, cay co phia truoc (duoi) */
    static Image[] ven = new Image[0], truoc = new Image[0];
    static final Image[] vat = new Image[14];
    // chung
    static final Image[] xe = new Image[5], banh = new Image[5];
    /** truong dua toi: den pha + anh sang gam xe (null o truong sang) */
    static Image pha, gam;
    static Image veHang, truot, bong, quang, bui, no, sao, soTo, nut, bao, cong, cong2, vach, buc, giay, khoi, vet, den, thanh, hang, cham, chamL, banhNho;
    /** ban 69: lua ong xa 3 muc, banh boc chay, vet chay tren duong, tan lua, anh lua hat xuong duong, qua cau lua (DxLua) */
    static final Image[] luaOng = new Image[3];
    static Image luaBanh, luaVet, luaTan, luaHat, luaBung;
    /** ban 69: can tron (vanh, num, mui sang tren vanh), phim 4 huong, nut chieu nhay / nitro, nac binh nitro */
    static Image vanh, num, huong, phim, chieu, nac, phanh;
    private static boolean coChung;

    private DxHinh() {
    }

    static Image a(String ten) {
        return VeBan.anh("dx_" + ten);
    }

    /** luc bo hinh gan nhat (roi ban) */
    private static long dongLuc;

    /** so canh de tra bang mau / ten: luon trong khoang, ke ca khi hinh vua bi bo */
    static int so() {
        int c = canh;
        return c < 0 || c >= SO_CANH ? 0 : c;
    }

    /** goi tu luong ve: vua roi ban xong thi KHONG nap lai (khung ve tre se giu ca bo hinh trong bo nho o man khac) */
    static void canhVe(int the) {
        long d = System.currentTimeMillis() - dongLuc;
        if (canh < 0 && d >= 0 && d < 700) {
            return;
        }
        canh(the);
    }

    static synchronized void canh(int the) {
        int c = the < 0 ? 0 : the % SO_CANH;
        chung();
        if (c == canh) {
            return;
        }
        if (canh >= 0) {
            VeBan.boAnh("dx_w" + canh);
        }
        String p = "w" + c + "_";
        xa = a(p + "xa");
        gan = a(p + "gan");
        duong = a(p + "duong");
        dat = a(p + "dat");
        troi = a(p + "troi");
        tan = a(p + "tan");
        ven = loat(p + "ven");
        truoc = loat(p + "truoc");
        for (int i = 0; i < VAT.length; i++) {
            Image m = a(p + VAT[i]);
            vat[i] = m != null ? m : a(VAT[i]);
        }
        if (vat[9] == null) {
            vat[9] = vat[8];
        }
        bui = a(p + "bui");
        if (bui == null) {
            bui = a("khoi");
        }
        boolean dem = c == 0 || c == 5 || c == 9;
        pha = dem ? a("pha") : null;
        gam = dem ? a("gam") : null;
        canh = c;
    }

    private static Image[] loat(String dau) {
        Image[] t = new Image[8];
        int n = 0;
        while (n < 8 && (t[n] = a(dau + n)) != null) {
            n++;
        }
        Image[] r = new Image[n];
        System.arraycopy(t, 0, r, 0, n);
        return r;
    }

    private static void chung() {
        if (coChung) {
            return;
        }
        for (int i = 0; i < 5; i++) {
            xe[i] = a("xe" + i);
            banh[i] = a("banh" + i);
        }
        bong = a("bong");
        for (int i = 0; i < 3; i++) {
            luaOng[i] = a("lua" + (i + 1));
        }
        luaBanh = a("luabanh");
        luaVet = a("vetlua");
        luaTan = a("tanlua");
        luaHat = a("hat");
        luaBung = a("bung");
        quang = a("quang");
        no = a("no");
        sao = a("sao");
        soTo = a("so");
        veHang = a("ve");
        nut = a("nut");
        bao = a("bao");
        cong = a("cong");
        vach = a("vach");
        buc = a("buc");
        giay = a("giay");
        khoi = a("khoi");
        vet = a("vet");
        truot = a("truot");
        den = a("den");
        thanh = a("thanh");
        cong2 = a("cong2");
        hang = a("hang");
        cham = a("cham");
        chamL = a("chaml");
        banhNho = a("banh4t");
        vanh = a("vanh");
        num = a("num");
        huong = a("huong");
        phim = a("phim");
        chieu = a("chieu");
        nac = a("nac");
        phanh = a("do");
        coChung = true;
    }

    /** roi ban: tra bo nho */
    static synchronized void dong() {
        dongLuc = System.currentTimeMillis();
        VeBan.boAnh("dx_");
        canh = -1;
        coChung = false;
        xa = gan = duong = dat = troi = tan = null;
        ven = truoc = new Image[0];
        for (int i = 0; i < 14; i++) {
            vat[i] = null;
        }
        for (int i = 0; i < 5; i++) {
            xe[i] = banh[i] = null;
        }
        pha = gam = veHang = truot = bong = quang = bui = no = sao = soTo = nut = bao = cong = cong2 = vach = buc = giay = khoi = vet = den = thanh = hang = cham = chamL = banhNho = null;
        vanh = num = huong = phim = chieu = nac = phanh = null;
        DxKieu.dong();
        luaBanh = luaVet = luaTan = luaHat = luaBung = luaOng[0] = luaOng[1] = luaOng[2] = null;
    }

    // Luong vong lap game co the bo hinh (dong(), luc roi ban) GIUA chung 1 khung dang ve o luong ve: moi cho ve di qua 2 ham nay - hinh truyen vao 1 lan
    // roi moi soat null, khong doc lai bien static sau khi soat
    static void anh(Graphics g, Image im, int x, int y, int neo) {
        if (im != null) {
            g.drawImage(im, x, y, neo);
        }
    }

    static void vung(Graphics g, Image im, int sx, int sy, int w, int h, int bien, int x, int y, int neo) {
        if (im != null) {
            g.drawRegion(im, sx, sy, w, h, bien, x, y, neo);
        }
    }

    /** 1 khung cua dai hinh xep DOC (khung cao h) ; lat = quay mat sang trai */
    static void khung(Graphics g, Image im, int k, int h, int x, int y, boolean lat) {
        if (im == null) {
            return;
        }
        int w = im.getWidth(), n = im.getHeight() / h;
        if (n <= 0) {
            return;
        }
        k = k < 0 ? 0 : k >= n ? n - 1 : k;
        g.drawRegion(im, 0, k * h, w, h, lat ? 2 : 0, x, y, 0);
    }

    /** cot dau tien khi lap hinh rong w, da cuon 'lech' diem ; phu ca 8 diem le trai (man hinh rung) */
    static int dauLap(int lech, int w) {
        int x = -((lech % w + w) % w);
        return x > -8 ? x - w : x;
    }

    /** lap hinh theo chieu ngang phu kin man hinh rong x1 */
    static void lap(Graphics g, Image im, int lech, int y, int x1) {
        if (im == null) {
            return;
        }
        int w = im.getWidth();
        for (int x = dauLap(lech, w); x < x1 + 8; x += w) {
            g.drawImage(im, x, y, 0);
        }
    }

    // App HD: ve lech tung diem anh THAT (1/2 .. 1/4 diem) -> lop nen troi cham van luot min, khong giat tung diem. May HD phong anh 257/256 quanh diem
    // (0x52, 0x53) -> anh cach diem do a don vi bi day them a/256 diem ; chia lat 64 diem de cho noi khong lech. J2ME khong co: ve theo diem nguyen
    /** -1 chua biet ; 1: may ve tu 3 diem anh that / diem tro len (man net) - it hon thi buoc 1 diem da min, khoi ton suc ve */
    private static int coLe = -1;

    private static boolean le(Graphics g, int y) {
        if (coLe < 0) {
            String s = null;
            try {
                s = System.getProperty("j2n.hdk");
            } catch (Throwable e) {
            }
            coLe = s != null && s.length() == 1 && s.charAt(0) >= '3' && s.charAt(0) <= '9' ? 1 : 0;
        }
        if (coLe == 0 || !VeBan.hd()) {
            return false;
        }
        try {
            g.setStrokeStyle(0x53000000 | y & 0xFFFFFF);
            g.setStrokeStyle(0x51000000 | 257);
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    /** ve hinh tai x256 / 256 */
    static void min(Graphics g, Image im, int x256, int y) {
        if (im == null) {
            return;
        }
        int x = x256 >> 8;
        if (!le(g, y)) {
            g.drawImage(im, x, y, 0);
            return;
        }
        g.setStrokeStyle(0x52000000 | x - (x256 & 255) & 0xFFFFFF);
        g.drawImage(im, x, y, 0);
        g.setStrokeStyle(0x51000000);
    }

    /** nhu lap(), do cuon = lech256 / 256 diem */
    static void lapMin(Graphics g, Image im, int lech256, int y, int x1) {
        if (im == null) {
            return;
        }
        if (!le(g, y)) {
            lap(g, im, lech256 >> 8, y, x1);
            return;
        }
        int w = im.getWidth(), h = im.getHeight(), x = dauLap(lech256 >> 8, w), r = 0;
        if ((lech256 & 255) != 0) {
            x--;
            r = 256 - (lech256 & 255);
        }
        for (; x < x1 + 8; x += w) {
            for (int c = 0; c < w; c += 64) {
                int l = w - c < 64 ? w - c : 64;
                if (x + c + l > -8 && x + c < x1 + 8) {
                    g.setStrokeStyle(0x52000000 | x + c - r & 0xFFFFFF);
                    g.drawRegion(im, c, 0, l, h, 0, x + c, y, 0);
                }
            }
        }
        g.setStrokeStyle(0x51000000);
    }
}
