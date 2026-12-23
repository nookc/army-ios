/**
 * To 3 Cay (ban 68): xep cho tren man hinh (tinh lai khi doi co man). Cho 0 tren, 1 trai, 2 minh, 3 phai (nhu kx.x). Don vi = diem.
 * Cung y voi PkCho (Poker): 3 kieu NGANG (rong), DOC (cao), THAP (gan vuong) + may nho dang bat ban phim ao (nho). Khac: khong co bai chung,
 * giua ban la dong chip cua hu ; moi nguoi 3 la.
 */
final class T3Cho {
    static final int NGANG = 0, DOC = 1, THAP = 2;
    /** co la bai: 0 nho, 1 vua, 2, 3 la cua minh (cung hinh voi Poker) */
    static final int[] LR = PkCho.LR, LC = PkCho.LC;
    /** la up nho cua nguoi khac, cach nhau UB ; the ten ; bo goc ban */
    static final int UR = 20, UC = 27, UB = 7, TR = 66, TC = 25, BO = 64;
    /** rong 3 la up */
    static final int UW = UR + 2 * UB;

    final int W, H, kieu;
    final boolean hd;
    /** mep trai / phai dung duoc */
    final int tr, ph;
    int bx, by, bw, bh;
    /** hu: tam ngang, dong chu cua tam nen ; hw = tam nen rong nhat ; dong = ve dong chip lon tren tam nen (khong thi 1 chong canh ben) */
    int hx, hy, hw = 200;
    boolean dong = true;
    /** ruy bang ten bai thang: tam ngang, dinh, rong nhat ; vong elip quanh hu, hoa van 3 la: tam (0 = khong co cho) */
    int rx, ry, rw = 176, vx0, vy0, vong, ex, ey;
    /** cho dung (chan), the ten (goc), la up (goc), la lat (goc), cuoc (tam chong chip), chu canh chip: 0 ben phai, 1 ben trai */
    final int[] px = new int[4], py = new int[4], tx = new int[4], ty = new int[4], ux = new int[4], uy = new int[4], lx = new int[4], ly = new int[4],
            qx = new int[4], qy = new int[4], qn = {0, 0, 0, 1};
    /** bai lat nhac len toi da ; dong tien thang / thua bay len: tam ngang, dinh, rong bao nhieu */
    final int[] ln = new int[4], fx = new int[4], fy = new int[4];
    final int[] fw = {999, 999, 999, 999};
    /** nhan ten bai tren 3 la da lat: chu rong nhat ; ha xuong bao nhieu */
    final int[] nr = {92, 92, 92, 92}, nd = new int[4];
    int nc = 5;
    /** bai lat cua nguoi khac: co, buoc */
    int cl, lb = 16;
    boolean nho;
    /** 3 la cua minh: co, goc, buoc ngang ; dong "Ban co" (tam ngang, dinh) */
    int cm = 3, mx, my, mb, bcx, bcy;
    /** 3 nut: 0 bo, 1 theo, 2 to ; xep chong khi man hep */
    final int[] nx = new int[3], ny = new int[3], nw = new int[3];
    int nh;
    boolean cot;
    /** o tick "Xem / Bo" luc chua toi luot: o cho cua nut BO, cao oh ; od = cot nut hep: cao 2 nut, o vuong nam tren chu */
    int ox, oy, ow, oh;
    boolean od;
    /** khung chon muc to: 4 nut nhanh, thanh truot */
    int gx, gy, gw, gh;
    final int[] vx = new int[4], vy = new int[4], vw = new int[4];
    int vh, sx, sy, sw;
    /** ban thap: ruy bang o cho cua 3 nut */
    private boolean lunRuy;

    T3Cho(int w, int h, boolean hd, int leT, int leP, int nang) {
        W = w;
        this.hd = hd;
        tr = hd ? leT : 3;
        ph = w - (hd ? leP : 3);
        H = h - nang;
        nho = w < 300 && H < (hd ? 304 : w < 240 ? 285 : 253);
        kieu = nho ? THAP : w * 5 >= H * 6 ? NGANG : H >= (hd ? 460 : 430) ? DOC : THAP;
        if (nho) {
            nho();
        } else if (kieu == NGANG) {
            ngang();
        } else if (kieu == DOC) {
            doc();
        } else {
            thap();
        }
        // thanh ban lap lai moi 8 diem (2 mui chi): lam tron cho mui chi noi lien
        int du = (bw - 2 * BO) % 8;
        bw -= du;
        bx += du / 2;
        du = (bh - 2 * BO) % 8;
        bh += du == 0 ? 0 : 8 - du;
        if (bh < 2 * BO) {
            bh = 2 * BO;
        }
        int giua = lx[3] - lx[1];                               // 2 nhan hai ben khong de len nhau
        if (giua > 0 && giua - 6 < nr[1]) {
            nr[1] = nr[3] = giua - 6;
        }
        for (int i = 0; i < 4; i++) {
            ln[i] = ly[i] < 2 || i == 0 && ly[0] >= ty[0] + TC ? 0 : ly[i] > 6 ? 5 : ly[i] - 1;      // bai lat nam ngay duoi the ten (trenPhai): nhac len thi chui xuong duoi the
            fx[i] = i == 0 ? tx[0] + TR / 2 : px[i];
            fy[i] = i == 0 ? ty[0] - 16 : i == 2 ? py[2] - (cot ? 54 : 62) : ly[i] - ln[i] - 17;      // hai ben: tren bai lat (luc da nhac len), khong de len so cua la bai
            if (i == 2 && kieu == DOC) {
                fy[2] = my - 22;
                if (fy[2] < ry + 26) {                          // man thap: ngang voi ruy bang -> xuong duoi the ten
                    fx[2] = tx[2] + TR / 2;
                    fy[2] = ty[2] + TC + 6;
                }
            } else if (i == 2 && cot) {                         // cho cua 3 nut (luc nay khong con nut) ; ban thap: tren ruy bang
                fx[2] = nx[1] + nw[1] / 2;
                fy[2] = my + (lunRuy ? 3 : nho ? 8 : 24);
                fw[2] = nw[1] + 8;
            } else if (nho || (i & 1) == 1 && !hd && (kieu != NGANG || ly[1] - ln[1] < 57)) {   // ngay tren the ten: cho khac la bai da lat / hinh ban phim + chat goc tren trai
                fx[i] = tx[i] + TR / 2;
                fy[i] = i == 0 ? fy[0] : ty[i] + 12;
                fw[i] = TR + (nho ? 6 : 14);
                if (i == 0 && !hd) {                            // bai lat cua nguoi ngoi tren o ngay ben phai the ten
                    fx[0] = lx[0] - 23;
                    fw[0] = 42;
                }
            }
            if (fy[i] < 1) {
                fy[i] = 1;
            }
        }
    }

    private int giua() {
        return (tr + ph) / 2;
    }

    /** rong 3 la lat cua nguoi khac */
    int lw() {
        return LR[cl] + 2 * lb;
    }

    /** hu o giua vung (y0, y1): dong chip 34 + tam nen 19 */
    private void hu(int x, int y0, int y1) {
        hx = x;
        rx = x;
        int cao = y1 - y0;
        dong = cao >= 50;
        int g = (y0 + y1) / 2;
        hy = dong ? g + 17 : g + 1;
        ry = g - 13;
        int cx = bw - 52;                                       // vong elip quanh hu: chi ve khi nam gon trong ban
        vong = cao >= 92 && cx >= 200 ? 1 : cao >= 74 && cx >= 152 ? 2 : 0;
        vx0 = x;
        vy0 = g;
    }

    /** nguoi ngoi tren: x = tam nguoi ; the ten ben phai, bai ben trai */
    private void tren(int x) {
        px[0] = x;
        py[0] = by + 7;                                         // thanh ban che tu dau goi tro xuong
        tx[0] = x + 21;
        ty[0] = by - TC - 2;
        ux[0] = x - 23 - UW;
        uy[0] = by - UC;
        lx[0] = x - 23 - lw();
        ly[0] = by - LC[cl] + 3;
        if (ly[0] < 2) {
            ly[0] = 2;
        }
        if (ty[0] < 12) {                                       // cho cho nhan "To 400k" tren the
            ty[0] = 14;
        }
    }

    /** ban thuong man doc: goc trai tren la hinh ban phim + chat (100 x 50, ve de len bai) -> bai cua nguoi ngoi tren sang ben phai the ten ; lat thi nam tren mep ban */
    private void trenPhai(int x) {
        tren(x < ph - 121 ? x : ph - 121);
        ux[0] = ph - UW;
        uy[0] = by - UC;
        lx[0] = ph - lw();
        ly[0] = by - 1;
    }

    /** man ngang: 360..600 x 240..270 (HD), 320 x 205..220 */
    private void ngang() {
        boolean hep = ph - tr < 440, lun = H < 235, det = H < 214;
        int c = giua();
        by = det ? 30 : lun ? 34 : 46 + (H - 244) / 7;
        cm = hep && lun ? 2 : 3;
        my = H - 4 - LC[cm];
        bh = my + 12 - by;
        bx = tr + (hep ? 26 : 62);
        bw = 2 * (c - bx);
        bcy = my - (lun ? 15 : 17);
        cl = hep || by < 48 ? 0 : 1;
        lb = cl == 1 ? 19 : 16;
        int thua = bcy - 15 - (by + 25) - 56, y = bcy - 33 - (thua > 4 ? thua / 4 : 0);
        if (hep) {
            int d = H - 73 - (hd ? 17 : 0);                     // the ten cua ghe trai khong cham dau minh
            y = y < d ? y : d;
        }
        tren(hep && !hd ? c + 28 : c);
        ben(1, tr + TR / 2, y);
        ben(3, ph - TR / 2, y);
        if (hep) {
            hu(c, by + 9, my - 5 - (lun ? 48 : 54));            // tren khung chon muc to
            vong = 0;
        } else {
            hu(c, by + 24, by + bh - 30);                       // giua ban, trong duong chi chim
        }
        qx[0] = px[0] + 47;
        qy[0] = by + 27;
        if (hep) {
            hw = lx[3] - lx[1] - lw() - 6;
            rw = 112;
            datMinh();
            mx = tr + TR + 5;
            mb = (ph - mx - LR[cm] - 8 - 112) / 2;              // cot nut rong it nhat 112
            mb = mb > 34 ? 34 : mb < 25 ? 25 : mb;
            bcx = mx + mb + LR[cm] / 2;
            qx[2] = bcx - 12;
            qy[2] = bcy - 3;
            int x0 = mx + 2 * mb + LR[cm] + 8;
            cotNut(x0, my, ph - x0, H - 3 - my);
            if (lun) {                                          // ban thap: ruy bang xuong cho 3 nut (luc so bai khong con nut)
                lunRuy = true;
                nc = 1;
                rx = (x0 + ph) / 2;
                ry = my + 24;
                rw = ph - x0 < 176 ? ph - x0 : 176;
            } else if (ry < y - 4) {
                ry = y + 1;                                     // duoi 2 bo bai da lat hai ben
            }
            int g0 = tx[1] + TR + 5, g1 = tx[3] - 5;            // giua 2 the ten
            khungTo(g0, my - 4 - (lun ? 48 : 54), g1 - g0, lun ? 48 : 54, 1);
            return;
        }
        px[2] = tr + 22;
        py[2] = H - 9;
        tx[2] = tr + 42;
        ty[2] = H - TC - 6;
        mx = tx[2] + TR + 7;
        mb = (ph - 1 - 204 - 9 - mx - LR[3]) / 2;               // 3 nut can it nhat 204
        mb = mb > LR[3] + 3 ? LR[3] + 3 : mb < 27 ? 27 : mb;
        bcx = mx + mb + LR[3] / 2;
        qx[2] = mx + 14;                                        // chip minh to: ben trai, khong cham tam nen cua hu
        qy[2] = bcy - 1;
        int x0 = mx + 2 * mb + LR[3] + 9, x1 = ph - 1;
        if (x1 - x0 > 262) {
            x0 = x1 - 262;
        }
        hangNut(x0, H - 37, x1 - x0, 33);
        int gt = ty[3] + TC + 4;
        khungTo(x0, gt, x1 - x0, H - 41 - gt, 1);
    }

    /** ghe hai ben: chan (x, y), the ten duoi chan, la up + chip ve phia giua ban */
    private void ben(int i, int x, int y) {
        boolean t = i == 1;
        px[i] = x;
        py[i] = y;
        tx[i] = x - TR / 2;
        ty[i] = y + 2;
        ux[i] = t ? x + 18 : x - 18 - UW;
        uy[i] = y - 40;
        lx[i] = t ? x + 18 : x - 18 - lw();
        ly[i] = y - LC[cl] - 3;
        qx[i] = t ? x + TR / 2 + 9 : x - TR / 2 - 9;
        qy[i] = y + 5;
    }

    /** man doc cao: 270 x 460..648 (HD), 360 x 620 */
    private void doc() {
        int c = giua();
        int cao = hd ? 34 : 0;                                  // hang MENU, chat, ban phim
        int thua = H - (cao + 426), nhac = !hd ? 0 : thua > 40 ? 14 : 4 + thua / 4;
        int yn = H - 42 - nhac;                                 // hang nut (HD: chua cho nhan 12+ o goc duoi)
        thua -= nhac;
        my = yn - 64 - LC[3];
        by = cao + 46 + thua / 12;
        bcy = my - 17;
        bh = my + 14 - by;
        bx = tr < 8 ? tr + 3 : tr - 4;
        bw = 2 * (c - bx);
        boolean rong = ph - tr >= 330;
        cl = rong ? 1 : 0;
        lb = rong ? 19 : 16;
        if (hd || W >= 346) {
            tren(hd ? c : c + 12);
        } else {
            trenPhai(c + 12);
        }
        qx[0] = hd || W >= 346 ? c + 40 : c - 20;
        qy[0] = by + 27 + thua / 14;
        int yp = by + 76 + thua * 3 / 10;
        ben(1, tr + TR / 2 - 2, yp);
        ben(3, ph - TR / 2 + 2, yp);
        int d = yp + 4 + thua / 20;                             // hu ngay duoi 2 bo bai da lat, giua 2 the ten
        hu(c, d, bcy - 2 < d + 104 ? bcy - 2 : d + 104);
        hw = tx[3] - tx[1] - TR - 6 > 130 ? 200 : tx[3] - tx[1] - TR - 6;
        int trong = bcy - 6 - (vy0 + 44);
        if (trong >= 60) {
            ex = c;
            ey = vy0 + 44 + trong / 2;
        }
        px[2] = tr + TR / 2 - 2;
        py[2] = my + LC[3] - TC - 2;
        tx[2] = px[2] - TR / 2;
        ty[2] = py[2] + 2;
        mx = tx[2] + TR + 5;
        mb = (ph + 3 - mx - LR[3]) / 2;
        if (mb > LR[3] + 3) {
            mb = LR[3] + 3;
            int giua = c - (2 * mb + LR[3]) / 2 + 18;
            mx = giua > mx ? giua : mx;
        }
        bcx = mx + mb + LR[3] / 2;
        qx[2] = bcx - 14;
        qy[2] = bcy - 4 - (ex > 0 ? 0 : thua / 20);
        hangNut(tr, yn, ph - tr, 36);
        khungTo(tr, my + LC[3] + 4, ph - tr, yn - 4 - (my + LC[3] + 4), 1);
    }

    /** gan vuong: 240 x 285..430, 270 x 310..460, 360 x 393 */
    private void thap() {
        int c = giua();
        int cao = hd ? 30 : 0;
        cm = !hd && (H < 292 || W < 240) ? 2 : 3;
        my = H - 4 - LC[cm];
        by = cao + 48;
        bh = my + 10 - by;
        bx = tr < 8 ? tr + 2 : tr - 5;
        bw = 2 * (c - bx);
        bcy = my - 15;
        if (hd) {
            tren(c + 4);
        } else {
            trenPhai(118);
        }
        datMinh();
        // the ten 2 ben phai o tren dau minh ; dau 2 nguoi do duoi bai lat cua nguoi ngoi tren (ban thuong)
        int d = py[2] - 44 - 27, y = by + 78 + (H - cao - 300) / 3;
        if (y < by + 115) {                                     // du cho cho hu o giua ban va bai 2 ben
            y = by + 115;
        }
        if (!hd && y < ly[0] + LC[0] + 46) {
            y = ly[0] + LC[0] + 46;
        }
        if (y > d) {
            y = d;
        }
        for (int i = 1; i < 4; i += 2) {
            ben(i, i == 1 ? tr + 18 : ph - 18, y);
            tx[i] = i == 1 ? tr : ph - TR;
            qx[i] = i == 1 ? tr + TR + 8 : ph - TR - 8;
            qy[i] = y + (i == 3 && W < 240 ? 25 : 12);          // man rat hep: 2 so tien hai ben so le nhau
        }
        hu(c, by + 9, ly[1] - 1);                               // tren khung chon muc to
        vong = 0;
        hw = 200;
        if (bcy - y >= 76) {                                    // giua ban con trong: hoa van 3 la
            ex = c;
            ey = (y + bcy) / 2 + 1;
        }
        if (!hd && ry < ly[0] + LC[0] + 4) {                    // duoi nhan ten bai cua nguoi ngoi tren
            ry = ly[0] + LC[0] + 4;
        }
        qx[0] = px[0] + (hd ? 36 : -30);
        qy[0] = by + (hd ? 23 : 19);
        mx = tr + TR + 4;
        mb = (ph - mx - LR[cm] - 6 - 58) / 2;                   // cot nut rong it nhat 58
        mb = mb > 34 ? 34 : mb < 20 ? 20 : mb;
        bcx = mx + mb + LR[cm] / 2;
        qx[2] = c - 12;
        qy[2] = bcy - 3;
        int x0 = mx + 2 * mb + LR[cm] + 6;
        cotNut(x0, my, ph - x0, H - 3 - my);
        rw = 126;
        khungTo(tr + TR + 2, my - 4 - 72, ph - tr - 2 * TR - 4, 72, 2);
    }

    /** minh o goc trai duoi, canh 3 la bai (HD: nhac len cho nhan 12+ cua game o goc) */
    private void datMinh() {
        int nhac = hd ? 17 : 0;
        px[2] = tr + 18;
        py[2] = H - TC - 4 - nhac;
        tx[2] = tr;
        ty[2] = H - TC - 2 - nhac;
    }

    /** DANG BAT ban phim ao tren man nho: con 240 x 179, 213 x 205 (may 320 x 240), 250 x 252, iPad HD doc 270 x 240. Chat, chi giu cho choi duoc */
    private void nho() {
        int c = giua();
        boolean hep = W < 236;                                  // 320 x 240 nam ngang: ban phim ao an mat ben phai
        cot = true;
        nc = 1;
        cm = H < 200 || W < 221 ? 1 : 2;                        // rat hep: bai co 1 cho cot nut du rong ("Theo 17tr")
        my = H - 3 - LC[cm];
        by = hd ? 72 : 44;                                      // HD: chua hang MENU, chat, ban phim
        bh = my + 6 - by;
        bx = tr + 2;
        bw = 2 * (c - bx);
        lb = 14;
        if (hd) {
            tren(c + 4);
            ly[0] -= 5;
        } else {
            tren(hep ? 102 : 111);
            ux[0] = ph - UW;
            uy[0] = by - UC - (hep ? 2 : 0);
            lx[0] = ph - lw();                                  // ve sau the ten: hep thi de len duoi the ten cua chinh nguoi do
            ly[0] = 3;
        }
        int day = my - 4 - TC - 26;
        if (day < by + 40) {
            day = by + 40;
        }
        for (int i = 1; i < 4; i += 2) {
            boolean t = i == 1;
            px[i] = t ? tr + 13 : ph - 13;
            py[i] = day + 1;
            tx[i] = t ? tr : ph - TR;
            ty[i] = day + 2;
            ux[i] = t ? tr + 28 : ph - 28 - UW;
            uy[i] = day - 28;
            lx[i] = t ? c - 2 - lw() : c + 2;                   // bai lat: giua ban (luc nay hu da chia xong)
            ly[i] = by + 5;
            qx[i] = t ? c - 30 : c + 30;
            qy[i] = day + 26;
        }
        hu(c, by + 5, day + 4);
        dong = false;
        hy = day - 6;
        vong = 0;
        hw = lx[3] - lx[1] + lw() - 60;
        rx = c;
        ry = day - 6;
        rw = 112;
        qx[0] = c + 50;
        qy[0] = by + 6;
        datMinh();
        mx = tr + TR + 4;
        mb = (ph - mx - LR[cm] - 5 - 58) / 2;
        mb = mb > 26 ? 26 : mb < 16 ? 16 : mb;
        bcx = mx + mb + LR[cm] / 2;
        bcy = H - 3 - 14;
        qx[2] = tr + 44;
        qy[2] = H - 32;
        int x0 = mx + 2 * mb + LR[cm] + 5;
        cotNut(x0, my, ph - x0, H - 3 - my);
        int cao = my - 4 - by < 54 ? my - 4 - by : 54;
        khungTo(tr + 20, my - 2 - cao, ph - tr - 40, cao, 1);
    }

    private void hangNut(int x, int y, int w, int h) {
        nh = h;
        int k = 6, a = (w - 2 * k) * 28 / 100;
        nx[0] = x;
        nw[0] = a;
        nx[1] = x + a + k;
        nw[1] = w - 2 * a - 2 * k;
        nx[2] = x + w - a;
        nw[2] = a;
        ny[0] = ny[1] = ny[2] = y;
        ox = x;
        oy = y;
        ow = a < 96 ? 96 : a;
        oh = h;
    }

    /** theo o tren cung, to o giua, bo o duoi */
    private void cotNut(int x, int y, int w, int h) {
        cot = true;
        nh = (h - 6) / 3;
        for (int i = 0; i < 3; i++) {
            nx[i] = x;
            nw[i] = w;
        }
        ny[1] = y;
        ny[2] = y + nh + 3;
        ny[0] = y + 2 * nh + 6;
        od = w < 70;                                            // o vuong + "Xem / Bo" can 66
        ox = x;
        oy = od ? ny[2] : ny[0];
        ow = w;
        oh = od ? 2 * nh + 3 : nh;
    }

    /** khung chon muc to (ke ca so tien noi len tren mep khung) che chip cuoc cua cho k ? */
    boolean che(int k) {
        int l = qn[k] == 0 ? qx[k] - 8 : qx[k] - 44;
        return l < gx + gw && l + 52 > gx && qy[k] + 2 > gy - 4 && qy[k] - 14 < gy + gh;
    }

    /** khung chon muc to: tren la so tien + thanh truot, duoi la 4 nut nhanh (1 hang x 4 hoac 2 hang x 2) */
    private void khungTo(int x, int y, int w, int h, int hang) {
        gx = x;
        gy = y;
        gw = w;
        gh = h;
        vh = h < 50 ? 16 : 18;
        int le = h < 50 ? 4 : 5, k = 3, n = 4 / hang, a = (w - 2 * le - (n - 1) * k) / n;
        for (int i = 0; i < 4; i++) {
            vx[i] = x + le + i % n * (a + k);
            vw[i] = a;
            vy[i] = y + h - le - (hang - i / n) * vh - (hang - 1 - i / n) * k;
        }
        sx = x + le + 7;
        sw = w - 2 * le - 14;
        sy = vy[0] - 10;
    }
}
