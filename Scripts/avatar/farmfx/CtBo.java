/** Chien Truong Sinh Ton - bo cuc nut theo co man. Man ngang: can tron noi + cum ban ben phai ; man doc: canh 3D o tren, bang phim ao o duoi. */
final class CtBo {
    final int w, h, leT, leP, leD;
    /** nho: man rat be ; hep: man ngang ma hep (320x240) ; be: dung bo hinh nut nho */
    final boolean doc, cham, nho, hep, be;
    /** vung ve canh 3D */
    final int vx, vy, vw, vh;
    /** can tron luc nghi / phim 4 huong: tam, buoc */
    final int cX, cY, pX, pY, pC;
    /** tam nut: ban, chieu, lan, ngam */
    final int bX, bY, sX, sY, lX, lY, nX, nY;
    /** o sung: x o dau, y, rong 1 o, cao, cach */
    final int gX, gY, gW, gH, gC;
    /** thanh mau */
    final int mX, mY, mW;
    /** ban do nho: goc trai tren, canh */
    final int dX, dY, dC;
    /** nut X, loa, ban do (tam) */
    final int xX, xY, aX, aY, tX, tY;
    /** ti le nut (phan tram) ; canh hinh nut ban, chieu, lan / ngam, phim (man be dung bo hinh nho *_n) */
    final int co, kB, kC, kL, kP;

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
            gW = Math.min(54, (w - 24) / 4);
            gH = nho ? 20 : 26;
            gX = (w - 4 * gW - 3 * gC) / 2;
            gY = cham ? vh + 5 : vh - gH - 4;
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
                bY = giua + (nho ? 4 : 8);
                sX = bX - (nho ? 52 : 56);
                sY = giua + (nho ? 24 : 38);
                lX = bX - (nho ? 47 : 48);
                lY = giua - (nho ? 21 : 36);
                nX = bX + 3;
                nY = giua - 42;
            } else {
                bX = w - 44;
                bY = giua + 18;
                sX = w - 113;
                sY = giua + 60;
                lX = w - 105;
                lY = giua - 52;
                nX = w - 40;
                nY = giua - 50;
            }
            cX = pX;
            cY = pY;
            mW = Math.min(160, w - 90);
            mX = (w - mW) / 2;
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
            gW = hep ? 44 : w < 560 ? 48 : 56;
            gH = hep ? 20 : 26;
            gX = hep ? leT + 74 : (w - 4 * gW - 3 * gC) / 2 - (w < 520 && cham ? 8 : 0);
            gY = hep ? 26 : h - gH - 4 - leD / 2;
            mW = hep ? 100 : 4 * gW + 3 * gC;
            mX = hep ? (w - mW) / 2 : gX;
            mY = hep ? h - 12 : gY - 11;
            cX = leT + 66;
            cY = h - 62 - leD / 2;
            pX = pY = 0;
            bX = w - leP - 50 * co / 100;
            bY = h - 54 * co / 100 - leD / 2;
            sX = bX - 72 * co / 100;
            sY = h - 31 * co / 100 - leD / 2;
            lX = bX - 60 * co / 100;
            lY = bY - 42 * co / 100;
            nX = bX + 6;
            nY = bY - 66 * co / 100;
            dC = h < 230 || hep ? 60 : 78;
            dX = leT + 5;
            dY = 5;
        }
        xX = w - Math.max(4, leP) - 13;
        xY = doc && !nho ? 40 : 17;
        aX = xX - 29;
        aY = xY;
        tX = aX - 29;
        tY = aY;
    }

    boolean la(int w1, int h1, boolean cham1) {
        return w1 == w && h1 == h && cham1 == cham;
    }

    static boolean trong(int x, int y, int tx, int ty, int r) {
        int a = x - tx, b = y - ty;
        return a * a + b * b <= r * r;
    }
}
