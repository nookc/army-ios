/**
 * Poker: xep cho tren man hinh (tinh lai khi doi co man). Cho 0 tren, 1 trai, 2 minh, 3 phai (nhu kx.x). Don vi = diem.
 * 3 kieu: NGANG (rong), DOC (cao du cho moi thu 1 cot), THAP (gan vuong: may 240 x 320, ban doc dang bat ban phim ao).
 * Khong chong nhau o moi co 220..600 x 220..648 (thu: nhap/xepcho). Co that: iPhone ban thuong rong 225 / 234 / 235, iPad HD 360 x 270 va 270 x 360,
 * ban phim ao dang bat lay mat 1/3 (cao, hoac rong o man 320 x 240 -> 213).
 */
final class PkCho {
    static final int NGANG = 0, DOC = 1, THAP = 2;
    /** co la bai: 0 nho (nguoi khac lat), 1 vua, 2 to (bai chung), 3 la cua minh */
    static final int[] LR = {30, 36, 42, 54}, LC = {40, 48, 56, 72};
    /** la up nho cua nguoi khac ; 2 la lech nhau UB ; the ten */
    static final int UR = 20, UC = 27, UB = 9, TR = 66, TC = 25;
    /** ban bo goc */
    static final int BO = 64;

    final int W, H, kieu;
    final boolean hd;
    /** mep trai / phai dung duoc */
    final int tr, ph;
    int bx, by, bw, bh;
    /** bai chung: co, goc la dau, buoc */
    int co, cx, cy, cb;
    /** hu: tam ngang, tam doc cua dong chu ; ruy bang ten bai thang: tam ngang, dinh, rong nhat ; hoa van chim tren ni (0 = khong co cho) */
    int hx, hy, rx, ry, rw = 176, ex, ey;
    /** cho dung (chan), the ten (goc), la up (goc), la lat (goc), cuoc (tam chong chip), chu canh chip: 0 ben phai, 1 ben trai */
    final int[] px = new int[4], py = new int[4], tx = new int[4], ty = new int[4], ux = new int[4], uy = new int[4], lx = new int[4], ly = new int[4],
            qx = new int[4], qy = new int[4], qn = {0, 0, 0, 1};
    /** bai lat nhac len toi da (khong ra khoi man) ; dong tien thang / thua bay len: tam ngang, dinh luc dung lai */
    final int[] ln = new int[4], fx = new int[4], fy = new int[4];
    /** cho cho dong tien do rong bao nhieu (khong du thi viet gon "+60tr") ; 2 la cua minh nhac len bao nhieu khi thang */
    final int[] fw = {999, 999, 999, 999};
    /** nhan ten bai tren 2 la da lat: chu rong nhat (2 nguoi hai ben khong de len nhau) ; ha xuong bao nhieu (so le) */
    final int[] nr = {86, 86, 86, 86}, nd = new int[4];
    int nc = 5;
    /** 2 la lat cua nguoi khac cach nhau ; nho = may cam ung nho dang bat ban phim ao (bot chip dat cuoc) */
    int lb = LR[0] + 2;
    boolean nho;
    /** 2 la cua minh: co, goc, buoc ngang ; dong "Ban co" (tam ngang, dinh) */
    int cm = 3, mx, my, mb, bcx, bcy;
    /** 3 nut: 0 bo, 1 theo, 2 to ; xep chong khi man hep */
    final int[] nx = new int[3], ny = new int[3], nw = new int[3];
    int nh;
    boolean cot;
    /** o tick "Xem / Bo" luc chua toi luot: o cho cua nut BO (khong o cho nut Theo: bam doi nut Theo la dinh vao, van sau tu bo bai) */
    int ox, oy, ow;
    /** khung chon muc to: 4 nut nhanh, thanh truot */
    int gx, gy, gw, gh;
    final int[] vx = new int[4], vy = new int[4], vw = new int[4];
    int vh, sx, sy, sw;

    PkCho(int w, int h, boolean hd, int leT, int leP, int nang) {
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
        nr[0] = nho && !hd ? 52 : 86;
        if (nho && ly[3] + LC[0] + 18 <= my) {                  // man rat nho ma con cho: 2 nhan hai ben so le nhau, du chu "Thu K-7 kem A"
            nd[3] = 14;
        } else if (lx[3] - lx[1] < 90) {
            nr[1] = nr[3] = lx[3] - lx[1] - 4;
        } else if (cot && kieu == NGANG) {                      // nhan nam ngang voi the ten: 2 nhan chia nhau khoang giua 2 the
            int k = (tx[3] - tx[1] - TR) / 2 - 14;
            nr[1] = nr[3] = k < 86 ? k : 86;
        }
        if (kieu == DOC && !hd && W < 346) {
            nd[0] = -8;                                         // khong de len goc la bai lat cua nguoi ngoi phai
        }
        for (int i = 0; i < 4; i++) {
            ln[i] = ly[i] < 2 ? 0 : ly[i] > 6 ? 5 : ly[i] - 1;
            // tien thang / thua: cho 0 tren the ten ; hai ben tren dau (man gan vuong: duoi the ten) ; minh: canh dau / tren 2 la / cho cua 3 nut
            boolean duoi = kieu == THAP && (i & 1) == 1;
            fx[i] = i == 0 || duoi ? tx[i] + TR / 2 : px[i];
            fy[i] = i == 0 ? ty[0] - 16 : duoi ? ty[i] + TC + 3 : py[i] - (cot ? 54 : 62);
            if (i == 2 && kieu == DOC) {
                fy[2] = my - 22;
                if (fy[2] < ry + 26) {                          // man thap: ngang voi ruy bang -> xuong duoi the ten (cho cua khung to, luc nay trong)
                    fx[2] = tx[2] + TR / 2;
                    fy[2] = ty[2] + TC + 6;
                }
            } else if (i == 2 && cot) {                         // cho cua 3 nut (luc nay khong con nut) ; ban thap: tren ruy bang
                fx[2] = nx[1] + nw[1] / 2;
                fy[2] = my + (lunRuy ? 3 : nho ? 8 : 24);
                fw[2] = nw[1] + 8;
            } else if (nho && i == 0) {                         // tren the ten, khong cham 2 la da lat ben phai
                fw[0] = hd ? 999 : 2 * (lx[0] - fx[0]);
            } else if (nho || i != 0 && kieu == DOC && !hd && W < 346) {        // ngay tren the ten: cho khac la bai da lat
                fx[i] = tx[i] + TR / 2;
                fy[i] = ty[i] + 12;
                fw[i] = TR + (nho ? 6 : 14);
            } else if (cot && kieu == NGANG && i != 0) {        // hai ben ngang voi bai chung: khong duoc de len bai
                fw[i] = cx - 4;
            }
            if (fy[i] < 1) {
                fy[i] = 1;
            }
        }
    }

    /** ban thap: ruy bang o cho cua 3 nut */
    private boolean lunRuy;

    private int giua() {
        return (tr + ph) / 2;
    }

    private void baiChung(int dinh, int c, int khe) {
        co = c;
        cb = LR[c] + khe;
        cx = giua() - (cb * 4 + LR[c]) / 2;
        cy = dinh;
    }

    /** nguoi ngoi tren: x = tam nguoi ; the ten ben phai, bai ben trai */
    private void tren(int x) {
        px[0] = x;
        py[0] = by + 7;                                         // nguoi that cao ~34 diem: thanh ban che tu dau goi tro xuong
        tx[0] = x + 21;
        ty[0] = by - TC - 2;
        ux[0] = x - 23 - UR - UB;
        uy[0] = by - UC;
        lx[0] = x - 23 - 2 * LR[0] - 2;
        ly[0] = by - LC[0] + 3;
        if (ly[0] < 2) {
            ly[0] = 2;
        }
        if (ty[0] < 12) {                                       // cho cho nhan "To 400k" tren the
            ty[0] = 14;
        }
    }

    /** ban thuong man doc: goc trai tren la hinh ban phim + chat (100 x 50, ve de len bai) -> bai cua nguoi ngoi tren sang ben phai the ten ; lat thi nam tren mep ban */
    private void trenPhai(int x) {
        tren(x < ph - 119 ? x : ph - 119);
        ux[0] = tx[0] + TR + 3;
        uy[0] = by - UC;
        lx[0] = ph - 2 * LR[0] - 2;
        ly[0] = by - 1;
    }

    /** man ngang: 360..600 x 240..270 (HD), 320 x 220 */
    private void ngang() {
        boolean hep = ph - tr < 440, lun = H < 235, det = H < 214;      // det: 320 x 240 cam ung (thanh phim mem cao 35)
        int c = giua();
        hx = c;
        by = det ? 30 : lun ? 34 : 46 + (H - 244) / 7;
        if (hep) {
            cm = lun ? 2 : 3;
            my = H - 4 - LC[cm];
            bh = my + 10 - by;
            bx = tr + 18;
            bw = 2 * (c - bx);
            int k = ph - tr >= 5 * LR[2] + 8 + 2 * 44 && !lun ? 2 : 1;
            if (det) {
                hx = c + 36;                                    // tranh nhan ten bai cua nguoi ngoi tren
            }
            hy = by + (det ? 15 : 17);
            baiChung(hy + (det ? 12 : lun ? 14 : 20), k, 2);
            rx = hx;
            ry = hy - (lun ? 15 : 14);
            tren(hd ? c : c + 28);
            int day = cy + LC[k], yp = day + (det ? 3 : lun ? 6 : 10);
            for (int i = 1; i < 4; i += 2) {
                boolean t = i == 1;
                px[i] = t ? tr + 18 : ph - 18;
                py[i] = yp;
                tx[i] = t ? tr : ph - TR;
                ty[i] = yp + 2;
                ux[i] = t ? tr + TR + 3 : ph - TR - 3 - UR - UB;
                uy[i] = day + 2;
                lx[i] = t ? tr + TR + 3 : ph - TR - 3 - 2 * LR[0] - 2;
                ly[i] = day + 2;
                qx[i] = t ? ux[i] + UR + UB + 9 : ux[i] - 9;
                qy[i] = uy[i] + 16;
            }
            qx[0] = hx + 60;
            qy[0] = hy + 4;
            datMinh();
            mb = LR[cm] - 12;
            mx = tr + TR + 5;
            bcx = mx + (mb + LR[cm]) / 2;
            bcy = H - 4 - 14;                                   // dong "Ban co" de len chan 2 la (man thap)
            qx[2] = bcx - 12;
            qy[2] = my - 4;
            int x0 = mx + mb + LR[cm] + 8;
            cotNut(x0, my, ph - x0, H - 3 - my);
            if (lun) {                                          // ban thap: ruy bang xuong cho 3 nut (luc so bai khong con nut)
                lunRuy = true;
                nc = 1;                                         // ngay tren 2 la la ten bai cua nguoi ngoi trai: khong nhac len de vao
                rx = (x0 + ph) / 2;
                ry = my + 24;                                   // phia tren con 1 dong cho tien thang / thua cua minh
                rw = ph - x0 < 176 ? ph - x0 : 176;
            }
            int g0 = ux[1] + UR + UB + 3, g1 = ux[3] - 3;
            khungTo(g0, day + 2, g1 - g0, my - 2 - day - 2, 1);
            return;
        }
        my = H - 4 - LC[3];
        bh = my + 12 - by;
        bcy = my - 17;
        bx = tr + 62;
        bw = 2 * (c - bx);
        int thua = bcy - 15 - (by + 9 + 16) - LC[2];
        hy = by + 9 + 8 + (thua > 4 ? thua * 2 / 5 : 0);
        baiChung(bcy - 15 - LC[2] - (thua > 4 ? thua / 4 : 0), 2, 4);
        tren(c);
        qx[0] = c + 66;
        qy[0] = hy + 4;
        ben(1, tr + TR / 2, cy + LC[2] - 18);
        ben(3, ph - TR / 2, cy + LC[2] - 18);
        rx = hx;
        ry = cy + LC[2] + 3;
        px[2] = tr + 22;
        py[2] = H - 9;
        tx[2] = tr + 42;
        ty[2] = H - TC - 6;
        mb = LR[3] + 3;
        mx = tx[2] + TR + 7;
        bcx = mx + (mb + LR[3]) / 2;
        qx[2] = bcx - 14;
        qy[2] = bcy - 3;
        int x0 = mx + mb + LR[3] + 9, x1 = ph - 1;
        if (x1 - x0 > 262) {
            x0 = x1 - 262;
        }
        hangNut(x0, H - 37, x1 - x0, 33);
        int gt = ty[3] + TC + 4;
        khungTo(x0, gt, x1 - x0, H - 41 - gt, 1);
    }

    /** ghe hai ben man rong / cao: chan (x, y), the ten duoi chan, la up + chip ve phia giua ban */
    private void ben(int i, int x, int y) {
        boolean t = i == 1;
        px[i] = x;
        py[i] = y;
        tx[i] = x - TR / 2;
        ty[i] = y + 2;
        ux[i] = t ? x + 18 : x - 18 - UR - UB;
        uy[i] = y - 40;
        lx[i] = t ? x + 18 : x - 18 - 2 * LR[0] - 2;
        ly[i] = y - LC[0] - 3;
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
        hx = c;
        my = yn - 64 - LC[3];
        by = cao + 46 + thua / 12;
        bcy = my - 17;
        bh = my + 14 - by;
        bx = tr < 8 ? tr + 3 : tr - 4;
        bw = 2 * (c - bx);
        if (hd || W >= 346) {
            tren(hd ? c : c + 12);
        } else {
            trenPhai(c + 12);
            if (hx > lx[0] - 72) {                              // hu tranh 2 la da lat cua nguoi ngoi tren
                hx = lx[0] - 72;
            }
        }
        hy = by + 21 + thua / 10;
        qx[0] = c + 66;
        qy[0] = by + 25 + thua / 14;
        int yp = by + 32 + 44 + thua * 3 / 10;
        ben(1, tr + TR / 2 - 2, yp);
        ben(3, ph - TR / 2 + 2, yp);
        baiChung(yp + TC + 8 + thua * 15 / 100, ph - tr >= 5 * LR[2] + 8 ? 2 : 1, ph - tr > 280 ? 5 : 3);
        rx = c;
        ry = cy + LC[co] + 8;
        px[2] = tr + TR / 2 - 2;
        py[2] = my + LC[3] - TC - 2;
        tx[2] = px[2] - TR / 2;
        ty[2] = py[2] + 2;
        mb = LR[3] + 3;
        mx = c - (mb + LR[3]) / 2 + 18;
        if (mx < tx[2] + TR + 5) {
            mx = tx[2] + TR + 5;
        }
        bcx = mx + (mb + LR[3]) / 2;
        qx[2] = bcx - 14;
        qy[2] = bcy - 4 - thua / 20;
        int trong = qy[2] - 14 - (cy + LC[co]);
        if (trong > 40) {
            ex = c;
            ey = cy + LC[co] + trong / 2;
        }
        hangNut(tr, yn, ph - tr, 36);
        khungTo(tr, my + LC[3] + 4, ph - tr, yn - 4 - (my + LC[3] + 4), 1);
    }

    /** gan vuong: 240 x 300, 270 x 320..460 */
    private void thap() {
        int c = giua();
        int cao = hd ? 30 : 0, khe = hd ? 39 : 42, chan = 46;
        cm = !hd && (H < 292 || W < 240) ? 2 : 3;
        my = H - 4 - LC[cm];
        by = cao + 48;
        int thieu = by + khe + LC[1] + chan + TC + 4 - my;      // ban phim ao dang bat: thieu may diem thi ep lai cho the ten khong cham 3 nut
        if (thieu > 0) {
            khe -= thieu < 8 ? thieu : 8;
            thieu -= 8;
        }
        if (thieu > 0) {
            chan -= thieu < 4 ? thieu : 4;
            thieu -= 4;
        }
        if (thieu > 0 && !hd) {
            cm = 1;
            my = H - 4 - LC[1];
        }
        bh = my + 10 - by;
        bx = tr < 8 ? tr + 2 : tr - 5;
        bw = 2 * (c - bx);
        bcy = H - 4 - 14;
        int thua = my - 14 - 4 - TC - chan - (by + 42);         // du cho bai chung
        if (thua < 0) {
            thua = 0;
        }
        int k = thua >= LC[2] && ph - tr >= 5 * LR[2] + 8 ? 2 : 1;
        thua -= LC[k];
        if (thua < 0) {
            thua = 0;
        }
        if (hd) {
            tren(c + 4);
            hx = c - 4;
        } else {
            trenPhai(118);
            hx = c - 30;
        }
        hy = by + 19;
        qx[0] = hx + (hd ? 64 : 72);
        qy[0] = hy + 4;
        baiChung(by + khe + thua / 3, k, 3);
        rx = hx;
        ry = hy - 14;
        int day = cy + LC[k], yp = day + chan;
        for (int i = 1; i < 4; i += 2) {
            boolean t = i == 1;
            px[i] = t ? tr + 18 : ph - 18;
            py[i] = yp;
            tx[i] = t ? tr : ph - TR;
            ty[i] = yp + 2;
            ux[i] = t ? tr + 34 : ph - 34 - UR - UB;
            uy[i] = yp - UC - 2;
            lx[i] = t ? tr + 34 : ph - 34 - 2 * LR[0] - 2;
            ly[i] = yp - LC[0] - 1;
            qx[i] = t ? tr + TR + 8 : ph - TR - 8;
            qy[i] = yp + (!t && W < 240 ? 25 : 12);             // man rat hep: 2 so tien hai ben so le nhau
        }
        datMinh();
        mb = cm < 3 ? LR[cm] - 12 : ph - tr > 240 ? 40 : 34;
        mx = tr + TR + 4;
        bcx = mx + (mb + LR[cm]) / 2;
        qx[2] = c - 12;
        qy[2] = my - 4;
        int x0 = mx + mb + LR[cm] + 6;
        cotNut(x0, my, ph - x0, H - 3 - my);
        khungTo(tr + TR + 2, day + 3, ph - tr - 2 * TR - 4, 72, 2);
    }

    /** minh o goc trai duoi, canh 2 la bai (HD: nhac len cho nhan 12+ cua game o goc) */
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
        cm = H < 200 ? 1 : 2;
        my = H - 3 - LC[cm];
        by = hd ? 72 : 44;                                      // HD: chua hang MENU, chat, ban phim
        bh = my + 6 - by;
        bx = tr + 2;
        bw = 2 * (c - bx);
        lb = 13;
        int rl = LR[0] + lb;
        int k = hep || H - by < 158 ? 0 : 1;
        baiChung(by + 3, k, 2);
        if (hd) {
            tren(c + 4);
            lx[0] = px[0] - 23 - rl;
            ly[0] -= 5;                                         // nhan ten bai khong cham bai chung
        } else {
            tren(hep ? 102 : 111);
            ux[0] = ph - UR - UB;
            uy[0] = by - UC - (hep ? 2 : 0);
            lx[0] = ph - rl;                                    // PokerBan ve sau the ten: hep thi de len duoi the ten cua chinh nguoi do
            ly[0] = 3;
        }
        int day = cy + LC[k];
        hx = c;
        hy = day + 35;
        rx = c;
        ry = day - 6;
        for (int i = 1; i < 4; i += 2) {
            boolean t = i == 1;
            px[i] = t ? tr + 13 : ph - 13;
            py[i] = day + 1;
            tx[i] = t ? tr : ph - TR;
            ty[i] = day + 2;
            ux[i] = t ? tr + TR + 2 : ph - TR - 2 - UR - UB;
            uy[i] = day + 2;
            lx[i] = t ? tr + TR + 1 : ph - TR - 1 - rl;
            ly[i] = day + 1;
            qx[i] = t ? c - 30 : c + 30;
            qy[i] = day + 26;
        }
        qx[0] = c + 50;
        qy[0] = by + 6;
        datMinh();
        mb = LR[cm] - (hep ? 18 : 8);
        mx = tr + TR + 4;
        bcx = mx + (mb + LR[cm]) / 2;
        bcy = H - 3 - 14;
        qx[2] = tr + 44;
        qy[2] = H - 32;
        int x0 = mx + mb + LR[cm] + 5;
        cotNut(x0, my, ph - x0, H - 3 - my);
        int cao = my - 4 - day < 54 ? my - 4 - day : 54;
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
        ox = x;
        oy = ny[0];
        ow = w;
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
