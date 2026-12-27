/** Chien Truong Sinh Ton - bo cuc nut theo co man. Man ngang: can tron noi + cum ban ben phai ; man doc: canh 3D o tren, bang phim ao o duoi. */
final class CtBo {
    /** ban kinh cham cua nut tron nho: 34 diem = 44 diem that o may nho nhat (360 x 640: 1 diem = 1,33) */
    static final int CHAM = 17;
    final int w, h, leT, leP, leD;
    /** nho: man rat be ; hep: man ngang ma hep (320x240) ; be: dung bo hinh nut nho */
    final boolean doc, cham, nho, hep, be;
    /** may tinh bang ngang (360 x 270): hai nut loa mic + nut chat nam duoi o dong doi */
    final boolean bang;
    /** man ngang: dong "Còn / Bo" khong lan sang trai qua day */
    final int trX;
    /** vung ve canh 3D */
    final int vx, vy, vw, vh;
    /** can tron luc nghi / phim 4 huong: tam, buoc */
    final int cX, cY, pX, pY, pC;
    /** tam nut: ban, chieu, lan, ngam */
    final int bX, bY, sX, sY, lX, lY, nX, nY;
    /** 2 o sung: x o dau, y, rong 1 o, cao, cach ; nut Doi (khau duoi dat) nam canh: x, rong (cung hang, cung cao) */
    final int gX, gY, gW, gH, gC, eX, eW;
    /** nut Cuu dong doi (giu): tam, canh hinh ; hai nut mic, loa (trong tran): goc trai tren, canh ; o dong doi: goc, rong */
    final int uX, uY, kU, mcX, mcY, mcC, dgX, dgY, dgW;
    /** thanh mau */
    final int mX, mY, mW;
    /** ban do nho: goc trai tren, canh */
    final int dX, dY, dC;
    /** nut X, loa, ban do (tam) */
    final int xX, xY, aX, aY, tX, tY, cach;
    /** ti le nut (phan tram) ; canh hinh nut ban, chieu, lan / ngam, phim (man be dung bo hinh nho *_n) */
    final int co, kB, kC, kL, kP;
    /** app ban 75: tam nut Nhay, nut Chay nhanh, canh hinh (48 / 36) */
    final int jX, jY, rX, rY, kN;

    CtBo(int w, int h, int leT, int leP, int leD, boolean cham) {
        this.w = w;
        this.h = h;
        this.leT = leT;
        this.leP = leP;
        this.leD = leD;
        this.cham = cham;
        doc = h > w;
        nho = Math.min(w, h) < 230 || doc && h < 400;
        gC = 3;
        hep = !doc && w < 420;
        be = nho || hep || doc && h <= 520;
        kB = be ? 56 : 76;
        kC = be ? 42 : 56;
        kL = be ? 36 : 48;
        kP = be ? 40 : 54;
        if (doc) {
            int bang = !cham ? 0 : nho ? 128 : h > 520 ? 216 : 176;
            vx = 0;
            vy = 0;
            vw = w;
            vh = h - bang - (cham ? leD / 2 : 0);
            co = nho ? 74 : h > 520 ? 100 : 86;
            pC = nho ? 29 : h > 520 ? 48 : 36;
            gW = w < 200 ? 52 : nho ? 66 : Math.min(84, (w - 100) / 2);
            gH = nho ? 20 : 28;
            gX = w < 200 ? 4 : 8;
            gY = cham ? vh + 5 : vh - gH - 4;
            eX = gX + 2 * gW + gC + 6;
            eW = w - eX - gX;
            int y0 = gY + gH + 4, giua = (y0 + h - leD) / 2;
            pX = nho ? 10 + pC * 3 / 2 : 8 + pC * 3 / 2;
            pY = cham ? giua : h;
            if (w < 200) {                                          // 176 x 220: cum nut dich sat le phai, khong de len phim mui ten
                bX = w - 27;
                bY = giua - 2;
                sX = w - 55;
                sY = giua + 30;
                lX = w - 56;
                lY = giua - 32;
                nX = bX;
                nY = giua - 42;
            } else if (be) {
                bX = w - (nho ? 34 : 38);
                bY = giua + 8;
                sX = bX - (nho ? 52 : 56);
                sY = giua + (nho ? 24 : 38);
                lX = bX - (nho ? 47 : 48);
                lY = giua - (nho ? 21 : 36);
                nX = bX + 3;
                nY = giua - (nho ? 36 : 42);
            } else {
                bX = w - 44;
                bY = giua + 18;
                sX = w - 113;
                sY = giua + 60;
                lX = w - (CtVe3.co() ? 95 : 105);
                lY = giua - (CtVe3.co() ? 57 : 52);
                nX = w - 40;
                nY = giua - 50;
            }
            cX = pX;
            cY = pY;
            jX = w < 200 ? 0 : pX + pC;                             // hai goc trong cua cum phim: tren phai = Nhay, duoi trai = Chay nhanh
            jY = pY - pC;
            rX = w < 200 ? 0 : pX - pC;
            rY = pY + pC;
            kN = 36;
            mW = Math.min(160, w - 90);
            mX = cham && w < 200 ? w - mW - 6 : (w - mW) / 2;
            mY = cham ? vh - 13 : gY - 12;
            dC = nho ? 56 : 74;
            dX = 5;
            dY = nho ? 5 : 26;
        } else {
            vx = vy = 0;
            vw = w;
            vh = h;
            co = hep ? 74 : h < 230 ? 84 : 100;
            pC = 0;
            bX = w - leP - 50 * co / 100;
            bY = h - 54 * co / 100 - leD / 2;
            sX = bX - 72 * co / 100;
            int o1 = hep ? 48 : w < 500 ? 58 : w < 580 ? 64 : 72, o2 = hep ? 60 : w < 580 ? 68 : 76, con = sX - kC / 2 - 7 - (leT + 124);      // cho giua can tron va nut chieu
            if (!hep && cham && 2 * o1 + 9 + o2 > con) {            // may tai tho to: thu hai o sung + nut Doi cho vua
                o2 = 62;
                o1 = Math.max(52, Math.min(o1, (con - 9 - o2) / 2));
            }
            gW = o1;
            gH = hep ? 20 : 28;
            eW = o2;
            gX = hep ? leT + 74 : cham ? Math.max(leT + 124, Math.min((w - 2 * gW - gC) / 2, sX - kC / 2 - 7 - eW - 6 - 2 * gW - gC)) : (w - 2 * gW - gC) / 2;
            gY = hep ? 26 : h - gH - 4 - leD / 2;
            eX = gX + 2 * gW + gC + 6;
            mW = hep ? 100 : 2 * gW + gC;
            mX = hep ? (w - mW) / 2 : gX;
            mY = hep ? h - 12 : gY - 11;
            cX = leT + 66;
            cY = h - 62 - leD / 2;
            pX = pY = 0;
            sY = h - 31 * co / 100 - leD / 2;
            lX = bX - 60 * co / 100;
            lY = bY - 42 * co / 100;
            nX = bX + 6;
            nY = bY - 66 * co / 100;
            jX = lX + 16 * co / 100;
            jY = lY - 46 * co / 100;
            kN = kL;
            int xa = 46 * co / 100 + kN / 2 + 4;                    // sat vien can tron, cheo len ben phai: khong de len nhan vat, khong cham ban do nho va o dong doi
            rX = cX + xa * 52 / 100;
            rY = cY - xa * 85 / 100;
            dC = h < 230 || hep ? 60 : 78;
            dX = leT + 5;
            dY = 5;
        }
        xX = w - Math.max(4, leP) - 13;
        xY = doc && !nho ? 40 : 17;
        cach = nho || hep ? 29 : 33;
        aX = xX - cach;
        aY = xY;
        tX = aX - cach;
        tY = aY;
        kU = be ? 42 : 56;
        uX = doc ? w - Math.max(leP, 4) - kU / 2 - 6 : hep ? lX : sX - kC / 2 - kU / 2 - 10;
        uY = doc ? (cham ? vh : gY) - kU / 2 - (cham && w < 200 ? 12 : 22) : hep ? lY - kL / 2 - kU / 2 - 18 : gY - kU / 2 - 14;      // chua cho chu "Cứu" duoi nut
        mcC = 28;
        bang = hep && CtLoa.rong(mcC) > 0;
        mcX = doc || bang ? dX : dX + dC + 9;
        mcY = doc ? dY + dC + 6 : bang ? dY + dC + 37 : dY;
        trX = hep || CtLoa.rong(mcC) == 0 ? dX + dC + 9 : mcX + CtLoa.rong(mcC) + 7;
        dgX = dX;
        dgY = dY + dC + (doc && CtLoa.rong(mcC) > 0 ? 40 : 6);
        dgW = Math.max(dC, 70);
    }

    // ---- hai nut mic, loa va nut chat dung canh nhau. k = 0 sanh, 1 khu cho (goc trai tren) ; 2 trong tran (canh / duoi ban do nho)
    int micX(int k) {
        return k < 2 ? leT + 6 : mcX;
    }

    int micY(int k) {
        return k < 2 ? doc && !nho ? 26 : 6 : mcY;
    }

    int chatX(int k) {
        int r = CtLoa.rong(mcC);
        return k == 2 && doc && w < 200 ? -99 : k == 2 && !doc && !bang ? (CtVe3.co() ? tX : xX) - cach : micX(k) + (r > 0 ? r + 8 : 0) + 14;
    }

    int chatY(int k) {
        return k < 2 ? micY(k) + 14 : bang ? mcY + 14 : !doc ? tY : CtLoa.rong(mcC) > 0 ? mcY + 14 : dgY + 45;
    }

    boolean la(int w1, int h1, boolean cham1) {
        return w1 == w && h1 == h && cham1 == cham;
    }

    static boolean trong(int x, int y, int tx, int ty, int r) {
        int a = x - tx, b = y - ty;
        return a * a + b * b <= r * r;
    }
}
