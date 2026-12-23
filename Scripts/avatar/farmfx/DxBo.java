/**
 * Dua Xe - BO CUC man hinh (tinh lai khi doi co man, bat / tat ban phim ao). Moi may thay CUNG mot quang duong: 60 met truoc nhip chay trai deu theo
 * be ngang man hinh ; hinh ve giu nguyen co.
 */
final class DxBo {
    /** cao 1 lan duong (diem), le tren / duoi cua mat duong */
    static final int LAN = 22, LE_TREN = 6, LE_DUOI = 8;
    /** met nhin thay truoc mui xe */
    static final int TRUOC = 60;
    /** cach lai bang tay cham (ban 69): khong cham hoac dang mo ban phim ao cua game ; 2 mui ten + vuot (man nho) ; can tron (man ngang) ; phim 4 huong (man doc) */
    static final int L_PHIM = 0, L_NHO = 1, L_CAN = 2, L_DOC = 3;

    final int w, h;
    final boolean hd, doc, cham;
    final int lai;
    /** mat duong: dinh, day (5 lan) ; mui xe minh dung o cot nao ; be ngang phan truoc mui */
    final int tren, duoi, mui, truoc;
    /** nut: x, y, canh (tron) */
    final int nLenX, nLenY, nXuongX, nXuongY, nMuiTen, nNhayX, nNhayY, nNitroX, nNitroY, nTron;
    /** can tron luc nghi (tam) ; phim 4 huong: tam, cach nhau */
    final int cX, cY, pX, pY, pC;
    /** thanh nitro + toc do: x, y */
    final int hX, hY;
    /** le trong tranh tai tho / goc bo tron */
    final int trai, phai;
    /** thanh dua, bang so */
    final int tX, tY, tW;
    final boolean coPhim;

    /** cho = phong cho (vach xuat phat): khong co nut, duong nam thap hon */
    final boolean cho;
    /** phong cho man doc: moi nguoi 1 hang cao hang diem */
    final int hang;

    DxBo(boolean cho) {
        this.cho = cho;
        hd = VeBan.hd();
        w = main.a.m;
        coPhim = phimAo();
        int q = main.a.q;
        h = hd ? q : q - main.a.T;                              // ban thuong: thanh phim mem o day (20 diem, sau khi bat / tat ban phim ao: 35)
        cham = main.a.H && !coPhim;
        doc = h > w;
        lai = !cham ? L_PHIM : doc ? h > 420 ? L_DOC : L_NHO : w >= 400 && h >= 200 ? L_CAN : L_NHO;
        int t = 4, p = 4;
        if (hd) {
            HdUi.docLe();
            t = HdUi.gocT;
            p = HdUi.gocP;
        }
        trai = t;
        phai = p;
        int nang = hd ? HdUi.nang() : 0, duong = 5 * LAN;
        int day;
        pC = 48;
        if (lai == L_DOC) {
            nMuiTen = 50;
            nTron = 62;
            day = h - (duong + LE_DUOI + 44 + 3 * pC + 14 + nang);      // man doc thap (dien thoai 16:9): duong nhich len nhuong cho cum phim
            day = day > h * 36 / 100 ? h * 36 / 100 : day < 104 ? 104 : day;
        } else if (doc && cham) {
            day = h * 36 / 100;
            if (day < 96) {
                day = 96;
            }
            nMuiTen = 38;
            nTron = 42;
        } else {
            int nut = !cham ? 14 : lai == L_CAN ? 54 : hd ? 48 : 38;
            day = h - nut - LE_DUOI - duong;
            if (doc && day > h * 45 / 100) {
                day = h * 45 / 100;
            }
            if (day < (h < 190 ? 48 : 60)) {
                day = h < 190 ? 48 : 60;
            }
            nMuiTen = hd ? 44 : 34;
            nTron = lai == L_CAN ? 62 : hd ? 46 : 36;
        }
        int hg = LAN;
        if (cho) {
            if (doc) {
                int n = (h - (hd ? 196 : 92) - 2) / LAN;
                n = n > 12 ? 12 : n < 8 ? 8 : n;
                duong = n * LAN;
                hg = duong / 5;
                day = h - duong - 12 - (h > 420 ? 60 : 0);
            } else {
                day = h - duong - LE_DUOI - (h > 230 ? 14 : 6);
            }
        }
        hang = hg;
        tren = day;
        duoi = day + duong;
        mui = w * (lai == L_CAN ? 30 : lai == L_DOC ? 35 : w < 320 ? 34 : doc ? 34 : 27) / 100;      // xe con tut lai duoc 6 met: chua cho sau duoi xe ; can tron: xe dung ra khoi ngon cai trai
        truoc = w - mui;
        if (lai == L_DOC) {
            int y0 = duoi + LE_DUOI + 42, y1 = h - nang - 4, c = (y0 + y1) / 2;
            c = c > y1 - 3 * pC / 2 - 4 ? y1 - 3 * pC / 2 - 4 : c;
            pX = trai + 3 * pC / 2 + 4;
            pY = c;
            nLenX = nLenY = nXuongX = nXuongY = 0;
            int tr = pX + 3 * pC / 2 + 4;                                    // het cum phim
            nNhayX = w - phai - 2 - nTron;
            nNhayY = c + 4;
            nNitroX = nNhayX - 40 < tr ? tr : nNhayX - 40;
            nNitroY = c - nTron - 4;
        } else {
            pX = pY = 0;
            int y = h - nMuiTen - 2 - nang / 2;
            nLenX = trai + (hd && !cho ? 14 : 0);
            nLenY = y;
            nXuongX = nLenX + nMuiTen + 7;
            nXuongY = y;
            int yt = h - nTron - (lai == L_CAN ? 0 : 1) - nang / 2;
            nNhayX = w - phai - nTron;
            nNhayY = yt;
            nNitroX = nNhayX - nTron - (lai == L_CAN ? 4 : 10);
            nNitroY = yt;
        }
        cX = trai + 58;
        cY = h - 53 - nang / 2;
        hX = w / 2 - 62;
        boolean giua = !cham || lai == L_CAN || !doc && w - 2 * (nXuongX + nMuiTen) >= 140;
        hY = lai == L_DOC ? duoi + LE_DUOI + 18 : doc && cham ? duoi + 12 : giua ? h - 21 : duoi + 11;
        if (w >= 320 && !doc) {
            tX = trai + 114;
            tW = w - phai - 76 - tX;
            tY = 9;
        } else {
            tX = trai + 6;
            tW = w - (doc ? phai + trai + 12 : 88);                 // man ngang rat thap (240 + ban phim ao): giua cum nut va bang so
            tY = doc ? 54 : 37;
        }
    }

    boolean con() {
        return w == main.a.m && (hd ? main.a.q : main.a.q - main.a.T) == h && coPhim == phimAo();
    }

    /** ban phim ao dang CHIEM CHO tren man? App HD go chat bang ban phim dien thoai: main.a.z van co nhung nam ngoai man -> bo cuc giu nguyen, duong khong nhay */
    private static boolean phimAo() {
        return main.a.z != null && main.a.z.c < 30000;
    }

    /** quang duong (1/65536 met) -> diem * 256 tren duong dua */
    int cot(long x) {
        return (int) (x * truoc * 256 / ((long) TRUOC * DxMoPhong.M));
    }

    /**
     * cho x (1/65536 met) tren man hinh, diem * 256, khi duong da cuon 'cuon' diem (so NGUYEN: moi thu tren duong nhich cung 1 nhip voi mat duong,
     * khong rung qua lai 1 diem so voi vach ke)
     */
    int ngang(long x, int cuon) {
        return (mui - cuon << 8) + cot(x);
    }

    /** chieu dai (1/65536 met) -> diem */
    int dai(int d) {
        return (int) ((long) d * truoc / ((long) TRUOC * DxMoPhong.M));
    }

    /** nhin hoi cheo: lan duoi (gan nguoi xem) lech sang phai -> hang vat can, vach dich nam xien, xe dung ngang hang khong che nhau. Diem * 256 */
    int xien(int y) {
        return (y - 2 * DxMoPhong.LAN) * (w > 600 ? 600 : w) / 240;
    }

    /** 1/1024 lan -> diem * 256: duong chan banh xe */
    int doc(int y) {
        return (tren + LAN - 5 << 8) + y * LAN / 4;
    }
}
