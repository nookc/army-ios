/**
 * Poker: xep cho tren man hinh (tinh lai khi doi co man). Don vi = diem.
 * Van tu 4 nguoi tro xuong: cho 0 tren, 1 trai, 2 minh, 3 phai. Van 5 - 7 nguoi (ban 72, bay = true): cho 2 minh, di vong tu tay phai minh 3 phai duoi, 4 phai tren,
 * 5 tren phai, 6 tren trai, 0 trai tren, 1 trai duoi (KhungBan.xepGhe) - xem phan "7 cho" cuoi lop.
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
    /** van 5 - 7 nguoi: kieu xep 7 cho ; dung = cac cho co nguoi ngoi (bit 0, 1, 3..6), 0 = van tu 4 nguoi tro xuong ; so cho. Man 176 diem: luc nao cung kieu nay */
    final boolean bay;
    final int dung, so;
    private final int ng;
    /** mep trai / phai dung duoc */
    final int tr, ph;
    int bx, by, bw, bh;
    /** bai chung: co, goc la dau, buoc */
    int co, cx, cy, cb;
    /** hu: tam ngang, tam doc cua dong chu ; ruy bang ten bai thang: tam ngang, dinh, rong nhat ; hoa van chim tren ni (0 = khong co cho) */
    int hx, hy, rx, ry, rw = 176, ex, ey;
    /** cho dung (chan), the ten (goc), la up (goc), la lat (goc), cuoc (tam chong chip), chu canh chip: 0 ben phai, 1 ben trai */
    final int[] px = new int[7], py = new int[7], tx = new int[7], ty = new int[7], ux = new int[7], uy = new int[7], lx = new int[7], ly = new int[7],
            qx = new int[7], qy = new int[7], qn = {0, 0, 0, 1, 1, 1, 0};
    /** rong the ten ; nguoi bi cat ngang o hang nay (mep ban, mep the ten) */
    final int[] tw = {TR, TR, TR, TR, TR, TR, TR}, cat = new int[7];
    /** nhan "Theo", "To 400k": diem neo, dinh, neo (0 = mep trai, 1 = mep phai, 2 = giua), rong nhat (7 cho) */
    final int[] nhX = new int[7], nhY = new int[7], nhN = {2, 2, 2, 2, 2, 2, 2}, nhR = {999, 999, 999, 999, 999, 999, 999};
    /** 7 cho: ngoi nua phai man (bang ten lat guong, nhin sang trai) */
    final boolean[] phai = {false, false, false, true, false, false, false};
    /** thu tu ve nguoi: nguoi hang duoi truoc, hang tren sau (canh cua nguoi duoi khong che mat nguoi tren) */
    int[] thu = {0, 1, 2, 3};
    /** 7 cho, man chat: bai nguoi khac lat ngay tai cho bang la nho (20 x 27), ten bai ghi vao dong ten cua the ten */
    boolean laNho;
    /** man rat nho: bang ten sat hang tren, la nho da lat de len dong ten cua bang ten (ve sau bang ten) */
    boolean laDe;
    /** la chung thuoc bo thang nhac len bao nhieu (ruy bang nam ngay tren hang bai thi it thoi) */
    int nang = 5;
    /** ve chong chip dat cuoc cua nguoi khac / cua minh (false: khong co cho, so tien nam trong nhan "Theo 200", "To 400") ; 1 chong cao nhat may chip */
    boolean chip = true, chip2 = true;
    int chong = 5;
    /** 7 cho: hu rong nhat bao nhieu (0 = khong gioi han) */
    int hw;
    /** bai lat nhac len toi da (khong ra khoi man) ; dong tien thang / thua bay len: tam ngang, dinh luc dung lai */
    final int[] ln = new int[7], fx = new int[7], fy = new int[7];
    /** cho cho dong tien do rong bao nhieu (khong du thi viet gon "+60tr") ; 2 la cua minh nhac len bao nhieu khi thang */
    final int[] fw = {999, 999, 999, 999, 999, 999, 999};
    /** nhan ten bai tren 2 la da lat: chu rong nhat (2 nguoi hai ben khong de len nhau) ; ha xuong bao nhieu (so le) */
    final int[] nr = {86, 86, 86, 86, 86, 86, 86}, nd = new int[7];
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
        this(w, h, hd, leT, leP, nang, 0);
    }

    /** dung = cac cho co nguoi trong van 5 - 7 nguoi (bit 0, 1, 3..6) ; 0 = van tu 4 nguoi tro xuong */
    PkCho(int w, int h, boolean hd, int leT, int leP, int nang, int dung) {
        W = w;
        this.hd = hd;
        this.dung = dung;
        bay = dung != 0 || w < 200 && !hd;
        ng = dung != 0 ? dung : 11;
        so = bay ? 7 : 4;
        tr = hd ? leT : 3;
        ph = w - (hd ? leP : 3);
        H = h - nang;
        nho = w < 300 && H < (hd ? 304 : w < 240 ? 285 : 253);
        kieu = nho ? THAP : w * 5 >= H * 6 ? NGANG : H >= (hd ? 460 : 430) ? DOC : THAP;
        if (bay) {
            bayCho();
        } else if (nho) {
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
        if (bay) {
            tienMinh();
            return;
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
            cat[i] = i == 0 ? by : 9999;
            nhX[i] = tx[i] + TR / 2;
            nhY[i] = ty[i] - 11;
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

    /** 7 cho: dong tien thang / thua cua minh (nguoi khac: ghi ngay trong the ten) */
    private void tienMinh() {
        if (fx[2] > 0) {
            return;
        }
        fx[2] = px[2];
        fy[2] = py[2] - (cot ? 54 : 62);
        if (kieu == DOC) {
            fy[2] = my - 22;
        } else if (cot) {                                       // cho cua 3 nut (luc nay khong con nut)
            fx[2] = nx[1] + nw[1] / 2;
            fy[2] = my + (H < 235 ? 8 : 24);
            fw[2] = nw[1] + 8;
        }
    }

    /** ban thap: ruy bang o cho cua 3 nut */
    private boolean lunRuy;

    private int giua() {
        return (tr + ph) / 2;
    }

    private void baiChung(int dinh, int c, int khe) {
        if (c < 0) {                                            // man rat nho: la nho 20 x 27 ; khe = buoc
            co = c;
            cb = khe;
            cx = giua() - (cb * 4 + UR) / 2;
            cy = dinh;
            return;
        }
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
        int x0 = minhNgang(), gt = ty[3] + TC + 4;
        khungTo(x0, gt, ph - 1 - x0, H - 41 - gt, 1);
    }

    /** minh goc trai duoi + hang nut goc phai duoi, man ngang rong ; tra ve mep trai cua hang nut */
    private int minhNgang() {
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
        return x0;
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

    /** khung chon muc to dang mo co de len cho dat cuoc cua cho k khong */
    boolean cheCuoc(int k) {
        if (!bay) {
            return k == 2 && kieu == THAP;
        }
        return cat(qn[k] == 0 ? qx[k] - 8 : qx[k] - 45, qy[k] - 13, 53, 15);
    }

    boolean cheNhan(int k) {
        return cat(nhN[k] == 0 ? nhX[k] : nhN[k] == 1 ? nhX[k] - 52 : nhX[k] - 26, nhY[k], 52, 13);
    }

    private boolean cat(int x, int y, int w, int h) {
        return x < gx + gw && x + w > gx && y < gy + gh && y + h > gy;
    }

    // ------------------------------------------------------------------ 7 cho (van 5 - 7 nguoi, ban 72)

    private boolean co(int cho) {
        return (ng >> cho & 1) != 0;
    }

    private static int be(int a, int b) {
        return a < b ? a : b;
    }

    /**
     * 1 nguoi khac: dung SAU bang ten, phia NGOAI ; 2 la up nam tren bang ten, phia TRONG (cho 3, 4, 5 o nua phai man: lat guong).
     * (x, y) = goc bang ten rong w ; v = tu day hang tren toi bang ten con bao nhieu diem: thieu 44 thi chan chim sau bang ten.
     */
    private void ghe(int i, int x, int y, int w, int v, boolean phai) {
        int p = w >= 62 ? 16 : 14, la = v < UC ? v : UC;
        this.phai[i] = phai;
        tx[i] = x;
        ty[i] = y;
        tw[i] = w;
        px[i] = phai ? x + w - p : x + p;
        py[i] = y - 2 + (v >= 44 ? 0 : v >= 30 ? 44 - v : 14);
        cat[i] = y + TC - 3;
        ux[i] = phai ? x + 2 : x + w - 2 - UR - UB;
        uy[i] = ly[i] = y - la;
        lx[i] = phai ? x - 2 : x + w + 2 - UR - lb;
        ln[i] = v - la < 3 ? v - la : 3;
        nhN[i] = qn[i] = phai ? 1 : 0;
        nhX[i] = phai ? ux[i] + UR + UB + 1 : ux[i] - 1;
        nhY[i] = y - 12;
        qx[i] = phai ? x - 10 : x + w + 10;                     // tien dat: canh bang ten, phia trong ban
        qy[i] = y + 18;
    }

    /** 2 cho cung 1 ben ; van 5 nguoi chi co 1 thi ngoi giua */
    private void ben2(int tren, int duoi, int x, int y0, int y1, int w, int v) {
        if (!co(tren) || !co(duoi)) {
            v += (y1 - y0) / 2;
            y0 = y1 = (y0 + y1) / 2;
        }
        ghe(tren, x, y0, w, v, tren == 4);
        ghe(duoi, x, y1, w, v, tren == 4);
    }

    /** hang tren: cho 6 trai, 5 phai ; van 6 nguoi chi co cho 5 thi ngoi giua (tam c) */
    private void tren2(int x6, int x5, int c, int y, int w, int v) {
        boolean hai = co(5) && co(6);
        ghe(6, hai ? x6 : c - w / 2, y, w, v, false);
        ghe(5, hai ? x5 : c - w / 2, y, w, v, hai);
    }

    /** so bai lat ra 2 la 30 x 40 o phia trong bang ten, day thap hon dinh bang ten 'ha' diem */
    private void laTo(int i, int khe, int ha) {
        lx[i] = phai[i] ? tx[i] - khe - lb - LR[0] : tx[i] + tw[i] + khe;
        ly[i] = ty[i] + ha - LC[0];
        ln[i] = 5;
    }

    private void bayCho() {
        thu = new int[]{2, 1, 3, 0, 4, 6, 5};
        lb = 16;                                                // la nho chong mep van thay du so va chat cua la duoi
        cat[2] = 9999;
        nhN[2] = 2;
        boolean be = nho || W < 200;
        nho = false;
        if (W < 200) {
            bay176();
        } else if (be) {
            bayBe();
        } else if (kieu == NGANG) {
            if (ph - tr >= 440) {
                bayNgang();
            } else {
                bayHep();
            }
        } else if (kieu == DOC) {
            bayDoc();
        } else {
            bayThap();
        }
        nhX[2] = tx[2] + tw[2] / 2;
        nhY[2] = ty[2] - 11;
    }

    /** man ngang rong (HD 480..600 x 236..270): moi ben 2 nguoi, hang tren 2 nguoi ; nua duoi (bai minh, nut, khung to) y nhu ban 4 nguoi */
    private void bayNgang() {
        int c = giua();
        my = H - 4 - LC[3];
        bcy = my - 17;
        by = 58 + (H - 240) / 6;
        bh = my + 12 - by;
        bx = tr + 62;
        bw = 2 * (c - bx);
        int k = ph - tr >= 470 && bcy - 2 - LC[2] >= by + 28 ? 2 : 1, thua = bcy - 2 - LC[k] - by - 29;
        if (thua < 0) {
            thua = 0;
        }
        hx = rx = c;
        hy = by + 17 + thua / 4;
        baiChung(by + 29 + thua / 2, k, 4);
        ry = cy + LC[k] + 3;
        if (ry + 28 > my) {                                     // man thap: ruy bang o cho cua hu
            ry = cy - 29;
            nang = 2;
        }
        int x0 = minhNgang();
        qx[2] = tx[2] + 22;                                     // tien minh dat: tren bang ten cua minh (cho cu nay la bai chung)
        qy[2] = ty[2] - 14;
        lb = ph - tr >= 560 ? 32 : 24;
        int y1 = H - 126, y0 = y1 - be(69, y1 - 57), gt = H - 98 > cy + LC[k] + 2 ? H - 98 : cy + LC[k] + 2;      // duoi cho 3 con du cho khung chon muc to
        ben2(0, 1, tr, y0, y1, TR, y1 - y0 - TC);
        ben2(4, 3, ph - TR, y0, y1, TR, y1 - y0 - TC);
        for (int i = 0; i < 5; i += i == 1 ? 2 : 1) {
            int ha = by + 2 + LC[0] - ty[i];                    // man thap: hang tren cua 2 ben ngang voi bang ten cho 5, 6 -> bai lat ra nam duoi mep ban
            laTo(i, 5, ha > 26 && ty[i] == y0 ? ha : 26);
        }
        for (int i = 1; i < 4; i += 2) {                        // ... va khong cham bai lat cua nguoi hang duoi
            int j = i == 1 ? 0 : 4, h = ly[j] + LC[0] + 3;
            if (co(j) && ly[i] < h) {
                ly[i] = h;
                ln[i] = 2;
            }
        }
        int x6 = c - 104 - TR, t = by - TC - 2, q6;
        if (x6 < tr + 88) {                                     // canh nut chat
            x6 = tr + 88;
        }
        q6 = y0 - 27 < by + 6 && x6 + 14 < tr + 131 ? tr + 131 : x6 + 14;      // tien dat cua cho 0 / 4 ngang voi cho nay: nhich vao
        tren2(x6, 2 * c - x6 - TR, c, t, TR, t);
        boolean hai = co(5) && co(6);
        for (int i = 5; i < 7; i++) {
            laTo(i, 3, TC - 1);
            qx[i] = hai ? i == 5 ? 2 * c - q6 : q6 : c - TR / 2 - 12;
            qy[i] = hai ? by + 20 : by + 7;
            qn[i] = hai ? 6 - i : 1;
        }
        hw = hai ? 2 * (c - q6 - 48) : 2 * (c - tr - TR - 60);
        khungTo(x0, gt, ph - 1 - x0, H - 41 - gt, 1);
    }

    /** man ngang hep: iPad HD 360 x 270 (toi 440), may 320 x 240. Bai nguoi khac la nho, ten bai ghi vao bang ten */
    private void bayHep() {
        int c = giua(), d0 = hd ? 29 : 38;                      // duoi hang MENU / hinh ban phim + chat
        boolean lun = H < 235, det = H < 214;
        laNho = true;
        chip = hd;
        cm = det ? 1 : lun ? 2 : 3;
        my = H - 4 - LC[cm];
        datMinh();
        py[2] += 8;
        cat[2] = ty[2] + TC - 3;
        chong = 1;
        mb = LR[cm] - 12;
        mx = tr + TR + 5;
        bcx = mx + (mb + LR[cm]) / 2;
        bcy = H - 4 - 14;
        qx[2] = bcx - 12;
        qy[2] = my - 4;
        nc = lun ? 1 : 5;
        int x0 = mx + mb + LR[cm] + 8;
        cotNut(x0, my, ph - x0, H - 3 - my);
        int k = det ? 0 : 1, w = be(TR, (ph - tr - 4 * (LR[k] + 2) - LR[k] - (hd ? 28 : 8)) / 2), t = hd ? 28 : 22, day = t + TC, g = hd ? 14 : 0;
        by = day + 2;
        bh = my + 10 - by;
        bx = tr + 18;
        bw = 2 * (c - bx);
        // hang tren ; 2 ben: moi nguoi 1 bang ten (HD: them 1 dong tien dat ben duoi)
        int x6 = hd ? c - 34 - w : 92;
        if (hd && x6 < tr + 88) {
            x6 = tr + 88;
        }
        tren2(x6, hd ? 2 * c - x6 - w : ph - w - 8 - w, c < 92 + w / 2 ? 92 + w / 2 : c, t, w, t);
        int d1 = be(my - 2, py[2] - 45), v = (d1 - d0 - 2 * (TC + g) - 1) / 2, y0 = d0 + v, y1 = y0 + TC + g + v + 1;
        ben2(0, 1, tr, y0, y1, w, v);
        ben2(4, 3, ph - w, y0, y1, w, v);
        for (int i = 0; i < 7; i++) {
            if (i != 2) {
                qx[i] = nhN[i] == 1 ? tx[i] + w - 10 : tx[i] + 10;
                qy[i] = ty[i] + TC + 13;
            }
        }
        hx = rx = c;
        hy = day + (hd ? 24 : 13);
        hw = ph - tr - 2 * w - 8 - (hd ? 0 : 56);
        baiChung(hy + 12, k, 2);
        ry = cy - 29 < day ? day : cy - 29;
        nang = 1;
        rw = be(176, ph - tr - 2 * w - 8);
        for (int i = 0; i < 5; i += i == 1 ? 2 : 1) {
            if (nhY[i] + 7 < cy + LC[k] && nhY[i] + 13 > cy) {  // ngang voi bai chung: nhan day ra phia ngoai, khong de len la bai
                int m = phai[i] ? cx + 4 * cb + LR[k] + 4 : cx - 4, e = phai[i] ? ph - w - 6 : tr + w + 6;
                nhN[i] = phai[i] ? 0 : 1;
                nhX[i] = phai[i] ? m > e ? m : e : be(m, e);
            }
        }
        if (!hd) {
            nhR[5] = nhR[6] = c + 4 - nhX[6];
        }
        int kt = cy + LC[k] + 3, cao = be(60, my - 2 - kt);
        khungTo(tr + w + 3, my - 2 - cao, ph - tr - 2 * w - 6, cao, 1);
    }

    /** man dung cao (HD 270 x 460..648, 360 x 620): moi ben 3 nguoi, bai chung giua hang 2 va hang 3 ; tu bai minh tro xuong y nhu ban 4 nguoi */
    private void bayDoc() {
        int c = giua(), cao = hd ? 34 : 0, thua = H - (cao + 426), nhac = !hd ? 0 : thua > 40 ? 14 : 4 + thua / 4, yn = H - 42 - nhac, d0 = hd ? 30 : 40;
        my = yn - 64 - LC[3];
        bcy = my - 17;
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
        qx[2] = (mx + mb + LR[3] + ph) / 2;                     // tien minh dat: ben phai 2 la cua minh, so nam duoi chip
        qy[2] = my + 34;
        qn[2] = 2;
        hangNut(tr, yn, ph - tr, 36);
        khungTo(tr, my + LC[3] + 4, ph - tr, yn - 4 - (my + LC[3] + 4), 1);
        bx = tr < 8 ? tr + 3 : tr - 4;
        bw = 2 * (c - bx);
        hx = rx = c;
        int con = bcy - 2 - d0;
        if (con < 261) {
            baHang(d0, bcy - 2, TR);
            fx[2] = bcx;                                        // tien thang / thua cua minh: cho cua dong "Ban co" (goc trai sat bang ten cho 1)
            fy[2] = bcy - 3;
        } else {                                                // du cao: so bai lat ra la 30 x 40 o phia trong bang ten
            int e = con - 261, y0 = d0 + 30 + be(14, e / 5), y1 = y0 + 66 + be(16, e / 5), k = ph - tr >= 5 * LR[2] + 8 ? 2 : 1;
            baiChung(y1 + 30 + e / 10, k, ph - tr > 280 ? 5 : 3);
            int y2 = cy + LC[k] + 52 + e / 6;
            lb = ph - tr > 300 ? 32 : 17;
            hang(0, y0, y0 - d0);
            hang(1, y1, y1 - y0 - TC);
            hang(2, y2, 44);
            for (int i = 0; i < 7; i++) {
                if (i != 2) {
                    laTo(i, 3, TC);
                }
            }
            hy = (y0 + y1) / 2 + 3;
            hw = y1 - UC >= hy + 11 ? 2 * (c - tr - 34) : 2 * (c - tr - TR - 3);
            ry = cy + LC[k] + 4 + e / 20;
            by = y0 - 4;
            int trong = bcy - 6 - cy - LC[k];
            if (trong > 80) {
                ex = c;
                ey = cy + LC[k] + trong / 2;
            }
        }
        bh = my + 14 - by;
    }

    /** man dung: hang h (0 tren: cho 6, 5 ; 1 giua: 0, 4 ; 2 duoi: 1, 3) o y ; ben nao chi co 1 nguoi thi nguoi do ngoi hang giua */
    private void hang(int h, int y, int v) {
        int w = tw[0];
        if (h == 0) {
            tren2(tr, ph - w, giua(), y, w, v);
            return;
        }
        for (int j = 0; j < 2; j++) {
            int tren = j == 0 ? 0 : 4, duoi = j == 0 ? 1 : 3, x = j == 0 ? tr : ph - w;
            if (h == 1) {
                ghe(tren, x, y, w, v, j == 1);
            }
            if (h == 1 ? !co(tren) : co(tren)) {
                ghe(duoi, x, y, w, v, j == 1);
            }
        }
    }

    /** man rat nho (dang bat ban phim ao: 240 x 179, 213 x 205, HD 270 x 240..303): 5 la chung la la nho, nam o cot giua canh 2 hang nguoi */
    private void bayBe() {
        int c = giua(), w = hd ? 56 : 50, x6 = hd ? tr + 116 : 91;
        laNho = true;
        chip = false;
        cot = true;
        nc = 1;
        cm = H < 200 ? 1 : 2;
        my = H - 3 - LC[cm];
        datMinh();
        py[2] += 5;
        cat[2] = ty[2] + TC - 3;
        mb = LR[cm] - (W < 236 ? 18 : 8);
        mx = tr + TR + 4;
        bcx = mx + (mb + LR[cm]) / 2;
        bcy = H - 3 - 14;
        int x0 = mx + mb + LR[cm] + 5, d1 = be(my - 2, py[2] - 45), t = be(hd ? 28 : 26, d1 / 3 - TC), v = be(34, (d1 - t - 1 - 3 * TC) / 2);
        cotNut(x0, my, ph - x0, H - 3 - my);
        by = t + TC + 2;
        bh = my + 6 - by;
        bx = tr + 2;
        bw = 2 * (c - bx);
        tren2(x6, ph - w, x6 + w / 2 > c ? x6 + w / 2 : c, t, w, t);
        ben2(0, 1, tr, t + TC + 1 + v, d1 - TC, w, v);
        ben2(4, 3, ph - w, t + TC + 1 + v, d1 - TC, w, v);
        if (v < UC - 2) {
            deTen();
        }
        hx = rx = c;
        hw = rw = ph - tr - 2 * w - 4;
        hy = t + TC + 12;
        ry = hy - 12;
        baiChung(hy + 11, -1, be(25, (hw - 2 - UR) / 4));
        nang = 1;
        nhR[5] = nhR[6] = (nhX[5] - nhX[6]) / 2 - 1;
        int kt = cy + UC + 2, cao = be(54, my - 2 - kt);
        khungTo(tr + w + 3, my - 2 - cao, ph - tr - 2 * w - 6, cao, 1);
    }

    /** la nho da lat de len dong ten cua bang ten (cho lo ra tren bang ten qua thap) */
    private void deTen() {
        laDe = true;
        for (int i = 0; i < 7; i++) {
            ln[i] = 0;
        }
    }

    /** may 176 x 220 (moi so nguoi): trai 2 nguoi, giua 1, phai 3 ; bai chung la la nho nam giua 2 hang. Goc trai tren la hinh ban phim + chat (88 x 37) */
    private void bay176() {
        int w = 54, x6 = (W - w) / 2;
        laNho = true;
        chip = false;
        cot = true;
        nc = 1;
        cm = 1;
        my = H - 3 - LC[1];
        tw[2] = 50;
        px[2] = tr + 14;
        tx[2] = tr;
        ty[2] = H - TC - 2;
        py[2] = ty[2] + 5;
        cat[2] = ty[2] + TC - 3;
        mb = LR[1] - 14;
        mx = tr + 53;
        bcx = mx + (mb + LR[1]) / 2;
        bcy = H - 3 - 14;
        int x0 = mx + mb + LR[1] + 3, d1 = be(my - 2, py[2] - 37), v = (d1 - 37 - UC - 3 - 2 * TC) / 2, y1 = 37 + v, y2 = d1 - TC;
        cotNut(x0, my, ph - x0, H - 3 - my);
        by = y1 - 6;
        bh = my + 6 - by;
        bx = tr + 2;
        bw = 2 * (giua() - bx);
        boolean it = !co(5) && !co(6);                          // tu 4 nguoi tro xuong: nguoi ngoi doi dien (cho 0) o giua
        ghe(0, it ? x6 : tr, y1, w, v, false);
        ghe(6, x6, y1, w, v, false);
        ghe(1, tr, y2, w, v, false);
        ghe(5, ph - w, y1 - v - TC, w, y1 - v - TC, true);
        ghe(4, ph - w, y1, w, v, true);
        ghe(3, ph - w, y2, w, v, true);
        deTen();
        hx = rx = giua();
        hw = rw = ph - tr - 2 * w - 4;
        hy = y2 + 3;
        ry = y2 - 10;
        baiChung(y1 + TC + 2, -1, 23);
        nang = 1;
        nhR[0] = nhR[6] = it ? 60 : x6 + 24 - nhX[0];
        nhR[4] = nhX[4] - x6 - w - 1;
        khungTo(tr, my - 42, ph - tr, 40, 1);
    }

    /** man dung thap: 3 hang tu d0 toi d1, bang ten rong w, la nho lat tai cho ; tien dat + hu o cot giua */
    private void baHang(int d0, int d1, int w) {
        int con = d1 - d0 - 3 * TC - 6, k = ph - tr >= 5 * LR[2] + 8 && con - LC[2] >= 3 * UC + 12 ? 2 : 1, v = be(UC, (con - LC[k]) / 3), e = con - LC[k] - 3 * v;
        laNho = true;
        tw[0] = w;
        int y0 = d0 + v + e / 6, y1 = y0 + TC + v + e / 4;
        baiChung(y1 + TC + 3 + e / 6, k, 3);
        int y2 = cy + LC[k] + 3 + v + e / 6;
        hang(0, y0, v + e / 6);
        hang(1, y1, v + e / 4);
        hang(2, y2, v + e / 6);
        qy[5] = qy[6] = y0 + 16;
        chong = 3;
        hx = rx = giua();
        hy = y1 - 24;
        if (co(5) != co(6) && hy < y0 + TC + 11) {              // 1 nguoi ngoi giua hang tren: hu xuong duoi bang ten
            hy = y0 + TC + 11;
        }
        ry = hy - 14;
        hw = rw = 2 * (hx - tr - w - 2);
        if (hy + 11 > y1 - 12) {                                // ngang voi nhan "Theo" cua hang giua
            hw -= 40;
        }
        by = y0 - 4;
    }

    /** gan vuong: 240 x 285..412 (may), 270 x 304..459 (HD, iPad doc 270 x 360), 360 x 393 */
    private void bayThap() {
        int c = giua();
        laNho = true;
        chip = hd;
        chip2 = false;                                          // tien minh dat: ghi trong nhan ("Theo 200"), giua ban da kin
        cm = !hd && (H < 292 || W < 240) ? 2 : 3;
        my = H - 4 - LC[cm];
        bcy = H - 4 - 14;
        datMinh();
        py[2] += 5;
        cat[2] = ty[2] + TC - 3;
        mb = cm < 3 ? LR[cm] - 12 : ph - tr > 240 ? 40 : 34;
        mx = tr + TR + 4;
        bcx = mx + (mb + LR[cm]) / 2;
        qx[2] = c - 12;
        qy[2] = my - 4;
        int x0 = mx + mb + LR[cm] + 6, d1 = be(my - 2, py[2] - 45), w = 56;
        cotNut(x0, my, ph - x0, H - 3 - my);
        bx = tr < 8 ? tr + 2 : tr - 5;
        bw = 2 * (c - bx);
        if (hd) {
            baHang(29, d1, w);
        } else {                                                // goc trai tren la hinh ban phim + chat: hang tren ngoi ben phai hinh do
            int t = 26, con = d1 - t - TC - 1 - 2 * TC - 6, k = ph - tr >= 5 * LR[2] + 8 && con - LC[2] >= 2 * UC ? 2 : 1, v = be(34, (con - LC[k]) / 2), e = con - LC[k] - 2 * v;
            by = t + TC + 2;
            tren2(92, ph - w, c < 92 + w / 2 ? 92 + w / 2 : c, t, w, t);
            tw[0] = w;
            int y1 = t + TC + 1 + v + e / 4;
            baiChung(y1 + TC + 3 + e / 4, k, 3);
            hang(1, y1, v);
            hang(2, cy + LC[k] + 3 + v + e / 4, v);
            hx = rx = c;
            hy = y1 - 24 < by + 9 ? by + 9 : y1 - 24;
            ry = y1 - 38 < by - 1 ? by - 1 : y1 - 38;
            hw = rw = 2 * (c - tr - w - 2);
            nhR[5] = nhR[6] = (nhX[5] - nhX[6]) / 2 - 1;
        }
        bh = my + 10 - by;
        int kt = cy + LC[co] + 3, cao = be(72, my - 2 - kt);
        khungTo(tr + w + 3, my - 2 - cao, ph - tr - 2 * w - 6, cao, cao >= 72 ? 2 : 1);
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
