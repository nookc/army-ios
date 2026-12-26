/**
 * To 3 Cay (ban 68): xep cho tren man hinh (tinh lai khi doi co man, doi so nguoi). Don vi = diem.
 * Tu 4 nguoi tro xuong: cho 0 tren, 1 trai, 2 minh, 3 phai. Cung y voi PkCho (Poker): 3 kieu NGANG (rong), DOC (cao), THAP (gan vuong) + may nho dang bat
 * ban phim ao (nho). Khac: khong co bai chung, giua ban la dong chip cua hu ; moi nguoi 3 la.
 * Ban 72, 5 - 7 nguoi (dong()): 3 phai duoi, 4 phai tren, 5 tren phai, 6 tren trai, 0 trai tren, 1 trai duoi (nhu KhungBan.ghe7 / xepGhe). Man ngang: moi ben 2
 * nguoi, hang tren 2 ; man dung: 3 hang x 2 cot. 6 nguoi: khong co cho 6, cho 5 ra giua ; 5 nguoi: khong co cho 0, 4.
 */
final class T3Cho {
    static final int NGANG = 0, DOC = 1, THAP = 2;
    /** co la bai: 0 nho, 1 vua, 2, 3 la cua minh (cung hinh voi Poker) */
    static final int[] LR = PkCho.LR, LC = PkCho.LC;
    /** la up nho cua nguoi khac, cach nhau UB ; the ten ; bo goc ban */
    static final int UR = 20, UC = 27, UB = 7, TR = 66, TC = 25, BO = 64;
    /** rong 3 la up */
    static final int UW = UR + 2 * UB;
    /** thay toan than ke ca mu / tu dau toi chan ; nguoi that cao 34 diem */
    private static final int VT = 46, VN = 36;

    /** so nguoi trong van: tu 5 nguoi thi xep kieu 7 cho */
    final int so;
    /** rong the ten (hep: 50..66) ; 3 la up cach nhau */
    int rt = TR, ub = UB;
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
    final int[] px = new int[7], py = new int[7], tx = new int[7], ty = new int[7], ux = new int[7], uy = new int[7], lx = new int[7], ly = new int[7],
            qx = new int[7], qy = new int[7], qn = {0, 0, 0, 1, 1, 0, 1};
    /** cat hinh nguoi tu y nay tro xuong (dung sau mep ban / sau the ten) ; thu tu ve nguoi: sau ra truoc */
    final int[] cat = new int[7];
    int[] sau = {0, 1, 2, 3};
    /** nhan viec vua lam (Theo, To...): tam, dinh ; nhan ten bai da lat: tam, dinh ; tenThe = nhan do nam de len dong ten cua the */
    final int[] vnx = new int[7], vny = new int[7], tnx = new int[7], tny = new int[7];
    boolean tenThe;
    /** vnx la: 0 tam, 1 mep trai, 2 mep phai cua nhan ; ten bai dai hon 3 la: 0 thua deu hai ben, 1 / 2 thua ve phia trai / phai (phia nguoi, khong lan vao giua ban) */
    final int[] vn = new int[7], tn = new int[7];
    /** man rat nho: bai lat nam tren dong ten cua the, khong ghi ten bai */
    boolean baiThe;
    /** dong chu cua hu luc mo khung to ; luc so bai (truot xuong giua 2 the ten, nhuong cho bai lat) ; 0 = khong doi */
    int hyMo, hySo;
    /** bai lat nhac len toi da ; dong tien thang / thua bay len: tam ngang, dinh, rong bao nhieu */
    final int[] ln = new int[7], fx = new int[7], fy = new int[7];
    final int[] fw = {999, 999, 999, 999, 999, 999, 999};
    /** fx la: 0 tam, 1 mep trai, 2 mep phai cua dong tien */
    final int[] fn = new int[7];
    /** nhan ten bai tren 3 la da lat: chu rong nhat ; ha xuong bao nhieu */
    final int[] nr = {92, 92, 92, 92, 92, 92, 92}, nd = new int[4];
    int nc = 5;
    /** bai lat cua nguoi khac: co (-1 = la nho bang la up: PkVe.laNho), buoc */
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
        this(w, h, hd, leT, leP, nang, 4, 14);
    }

    /** so = so nguoi trong van ; goc = mep trai cum nut goc tren (HdUi.gocT) */
    T3Cho(int w, int h, boolean hd, int leT, int leP, int nang, int so, int goc) {
        W = w;
        this.so = so;
        this.hd = hd;
        tr = hd ? leT : 3;
        ph = w - (hd ? leP : 3);
        H = h - nang;
        nho = w < 300 && H < (hd ? 304 : w < 240 ? 285 : 253);
        kieu = nho ? THAP : w * 5 >= H * 6 ? NGANG : H >= (hd ? 460 : 430) ? DOC : THAP;
        if (so > 4) {
            if (nho && W >= 230 && H < 200) {
                bep7();
            } else if (kieu == NGANG && !nho) {
                ngang7(hd ? goc + 84 : 102);
            } else {
                doc7(goc + 114);
            }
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
        if (so > 4) {
            return;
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
            cat[i] = i == 0 ? by : 9999;                        // nguoi ngoi tren dung SAU ban
            vnx[i] = tx[i] + TR / 2;
            vny[i] = ty[i] - 11;
            tnx[i] = lx[i] + lw() / 2;
            tny[i] = ly[i] + LC[cl] - 11 + nd[i];
        }
    }

    // ------------------------------------------------------------------ 5 - 7 nguoi

    /** cao la lat cua nguoi khac */
    int lc() {
        return cl < 0 ? UC : LC[cl];
    }

    /** rong 3 la up cua nguoi khac */
    int uw() {
        return UR + 2 * ub;
    }

    /**
     * 1 ghe kieu dung: nguoi o mep NGOAI cua the ten (chan ngay tren the), bai o phia trong ngay canh nguoi -> bai up nam gon trong be ngang the ten.
     * t = ben trai man ; x, y = goc the ten ; v = nguoi thay duoc bao nhieu diem tren the (duoi VN: chan chim sau the, bai lat de len mep tren the)
     */
    private void dung(int i, boolean t, int x, int y, int v) {
        int che = v >= VN ? 0 : VN - v, ha = v >= UC + 2 ? 0 : UC + 2 - v;
        px[i] = t ? x + 14 : x + rt - 14;
        py[i] = y - 2 + che;
        cat[i] = che > 0 ? y + 2 : 9999;
        tx[i] = x;
        ty[i] = y;
        ux[i] = t ? px[i] + 14 : px[i] - 14 - uw();
        uy[i] = y - 2 - UC + ha;
        lx[i] = t ? px[i] + 14 : px[i] - 14 - lw();
        ly[i] = y - 2 - lc() + ha;
        qx[i] = t ? x + rt + 8 : x - 8;
        qy[i] = y + 14;
        qn[i] = t ? 0 : 1;
        fn[i] = t ? 1 : 2;
        fx[i] = t ? x + rt + 1 : x - 1;
        fy[i] = y - 1;
        vn[i] = che < 8 ? 0 : t ? 1 : 2;                        // chi thay nua nguoi: nhan sang phia bai, khong che mat
        vnx[i] = che < 8 ? x + rt / 2 : t ? px[i] + 9 : px[i] - 9;
        vny[i] = y - 11;
    }

    /** ghe hang tren cua man ngang: nguoi dung sau mep ban, the ten ben phai, bai nam tren ban ngay duoi ; x = mep trai cua khoi rong 28 + rt */
    private void tren7(int i, int x, int dinh, boolean canh) {
        int giua = x + (28 + rt) / 2;
        px[i] = x + 13;
        py[i] = by + 7;
        cat[i] = by;
        tx[i] = x + 28;
        ty[i] = dinh;
        ux[i] = giua - uw() / 2;
        uy[i] = dinh + TC + 3;
        lx[i] = giua - lw() / 2;
        ly[i] = uy[i];
        qn[i] = i == 6 ? 1 : 0;                                 // chip ben canh bai up, phia ngoai ; khong du cho: ngay duoi bai
        qx[i] = i == 6 ? giua - (canh ? uw() / 2 : 0) - 10 : giua + (canh ? uw() / 2 : 0) + 10;
        qy[i] = uy[i] + (canh ? 20 : UC + 13);
        fx[i] = tx[i] + rt / 2;
        fy[i] = dinh - 16 < 1 ? 1 : dinh - 16;
        vnx[i] = tx[i] + rt / 2;
        vny[i] = dinh - 11;
    }

    /** phan chung cuoi cung cua 2 kieu: nhan ten bai, nhac bai, thu tu ve nguoi */
    private void xong7() {
        tenThe = cl < 0;
        int n = 0;
        int[] s = new int[7];
        for (int i = 0; i < 7; i++) {
            if (i != 2) {
                tnx[i] = tenThe ? tx[i] + rt / 2 : lx[i] + lw() / 2;
                tn[i] = tenThe ? 0 : fn[i];
                tny[i] = tenThe ? ty[i] - 1 : ly[i] + lc() - 11;
                if (tenThe && nr[i] > 0) {
                    nr[i] = baiThe ? 0 : rt - 10;
                }
            }
            ln[i] = 3;
            if (!coCho(i)) {
                continue;
            }
            int j = n++;
            while (j > 0 && py[s[j - 1]] > py[i]) {
                s[j] = s[j - 1];
                j--;
            }
            s[j] = i;
        }
        sau = new int[n];
        System.arraycopy(s, 0, sau, 0, n);
        if (cat[2] == 0) {
            cat[2] = 9999;
        }
        vnx[2] = tx[2] + rt / 2;
        vny[2] = cat[2] < 9999 ? ty[2] - 1 : ty[2] - 11;        // chi thay nua nguoi: nhan de len dong ten (ten minh minh biet)
        if (hy + 9 > gy && hx + 50 > gx && hx - 50 < gx + gw) {                         // ban rat thap: luc mo khung to thi so cua hu len tren khung (chip hang tren luc do khong ve)
            hyMo = gy - 10;
        }
    }

    /** van co 'so' nguoi thi cho k co nguoi ngoi khong (KhungBan.xepGhe) */
    boolean coCho(int k) {
        return so > 6 || (so == 6 ? k != 6 : so == 5 ? k != 0 && k != 4 : k < 4);
    }

    /** dau minh con thay duoc tu y tro xuong (dang duoi la the ten cua cho 1): thieu cho thi chan chim sau the ten cua minh */
    private void lunMinh(int y) {
        int che = y + VN - 2 - py[2];
        if (che > 0) {
            py[2] += che > 16 ? 16 : che;
            cat[2] = ty[2] + 2;
        }
    }

    /** man ngang, 5 - 7 nguoi. goc = het cum nut goc tren trai. Man dai ma rat thap (do hoa thuong 487 x 190 .. 507 x 214): cho 0, 4 len hang tren cung, moi ben con 1 */
    private void ngang7(int goc) {
        int u = ph - tr, c = giua();
        boolean hep = u < 440, lun = H < 235, det = H < 214, dai = !hd && !hep && H < 228;
        int n = so == 5 || dai ? 1 : 2;
        by = det ? 30 : lun ? 34 : 46 + (H - 244) / 7;
        cm = lun && (hep || dai) ? 2 : 3;
        my = H - 4 - LC[cm];
        bh = my + 12 - by;
        bx = tr + (hep ? 26 : 62);
        bw = 2 * (c - bx);
        bcy = my - (lun ? 15 : 17);
        rt = !hd ? 50 : u < 370 ? 58 : u < 410 ? 62 : TR;
        ub = hd ? UB : 4;
        cl = !hd || u < 410 ? -1 : 0;
        lb = !hd ? 14 : cl < 0 ? 17 : 16;
        // cot trai: tu 'dinh' xuong toi dau minh, chia cho n nguoi. to = the ten cho 3 thap nhat ma khung chon muc to con du cho o duoi no
        int dinh = hd ? 30 : 50, to = H - 41 - 48 - TC - 4, v = VT, b1, b0;
        boolean chat = false;                                   // khung to khong nam duoi cho 3 duoc
        if (hep) {
            datMinh();
            int day = ty[2] - n * (TC + 2) - dinh;
            v = day / (n + 1);
            int du = v > VT ? v - VT : 0;
            v -= du;
            b1 = dinh + n * (v + du) + (n - 1) * (TC + 2);
            b0 = b1 - v - du - TC - 2;
        } else {
            px[2] = tr + 22;
            py[2] = H - 9;
            tx[2] = tr + 42;
            ty[2] = H - TC - 6;
            int day = my - 16;                                  // the ten cho 1 cao hon 3 la cua minh: chip, tien khong cham bai
            chat = dai || n == 2 && to < dinh + 2 * 41 + TC + 2;
            if (!chat && day > to) {
                day = to;
            }
            v = (day - dinh - (n - 1) * (TC + 2)) / n;
            v = v > VT ? VT : v;
            b1 = day;
            b0 = b1 - TC - 2 - v - (day - dinh - n * v - (n - 1) * (TC + 2)) / 2;
        }
        if (n == 1) {
            int g = dai ? (dinh + v + b1) / 2 : (by + my) / 2;
            b1 = g < b1 ? g : b1;
        }
        int p1 = hep && b1 > my - 3 - TC ? my - 3 - TC : b1, p0 = b0 - (b1 - p1);      // cot nut o goc phai duoi cao hon minh mot chut
        dung(1, true, tr, b1, v);
        dung(3, false, ph - rt, p1, v);
        if (n == 2) {
            dung(0, true, tr, b0, v);
            dung(4, false, ph - rt, p0, v);
            if (hep && !lun) {                                  // chip cua 2 cho nay thap xuong: chip cua hang tren nam ngang the ten
                qy[0] = qy[4] = b0 + 31;
            }
        }
        if (hep) {
            lunMinh(b1 + TC);
        }
        // hang tren
        int k = 28 + rt, yt = by - TC - 2 < 12 ? 12 : by - TC - 2;
        if (dai && so > 5) {
            int[] hang = so == 6 ? new int[]{0, 5, 4} : new int[]{0, 6, 5, 4};
            for (int i = 0; i < hang.length; i++) {
                int j = hang[i];
                tren7(j, goc + (ph - k - goc) * i / (hang.length - 1), yt, true);
                qn[j] = 1;
                qx[j] = ux[j] - 10;
            }
        } else if (so == 6) {
            tren7(5, c - k / 2 < goc ? goc : c - k / 2, yt, true);
        } else {
            int d = u * 16 / 100, m = ph - 32 - lw() - c - k / 2;
            d = d < m ? d : m;
            m = cl < 0 ? d : u / 2 - rt - 93;                   // nhan ten bai cua hang tren khong cham dong tien cua cho 0, 4
            d = d < m ? d : m;
            d = d > k / 2 + 2 ? d : k / 2 + 2;
            int lech = c - d - k / 2 < goc ? goc - (c - d - k / 2) : 0;
            tren7(6, c - d - k / 2 + lech, yt, !hep);
            tren7(5, c + d - k / 2 + lech, yt, !hep);
        }
        int duoi = yt + TC + 3 + UC + 3;                        // duoi bai up cua hang tren
        if (lun && hep) {
            if (n == 2) {                                       // ben phai nhan "Theo, To..", tren dong "Ban co"
                qx[1] = tr + 28 + uw() + 30;
                qx[3] = ph - 28 - uw() - 30;
                qy[1] = b1 + (det ? 3 : 6);
                qy[3] = p1 + (det ? 3 : 6);
                qy[0] = b0 + 16;
                qy[4] = p0 + (det ? 26 : 18);
            } else {
                qx[1] -= 2;
                qx[3] += 2;
            }
            if (so != 6) {
                qn[5] = 1;                                      // so ben trai chip, khong cham the ten cho 4
                qx[6] += det ? 20 : 0;
                lx[5] -= 8;
            }
        }
        if (hep) {
            int tren = my - 4 - (lun ? 48 : 54);                // dinh khung chon muc to
            hu(c, duoi + (lun ? 13 : 0), tren - 1);
            if (lun && hy < duoi + 23) {
                hy = duoi + 23;
            }
            vong = 0;
            hw = u - 2 * (28 + lw()) - 8;
            rw = 112;
            mx = tr + rt + 5;
            mb = (ph - mx - LR[cm] - 8 - 112) / 2;
            mb = mb > 34 ? 34 : mb < 25 ? 25 : mb;
            bcx = mx + mb + LR[cm] / 2;
            qx[2] = bcx - 6 + (lun ? 32 : 0);
            qy[2] = bcy - 3;
            int x0 = mx + 2 * mb + LR[cm] + 8;
            cotNut(x0, my, ph - x0, H - 3 - my);
            if (lun) {                                          // ban thap: ruy bang xuong cho 3 nut
                lunRuy = true;
                nc = 1;
                rx = (x0 + ph) / 2;
                ry = my + 24;
                rw = ph - x0 < 176 ? ph - x0 : 176;
            } else if (ry < yt + TC + 3 + lc() + 4) {
                ry = yt + TC + 3 + lc() + 4;                    // duoi bai da lat cua hang tren
            }
            int g0 = tr + rt + (lun ? 31 : 5), g1 = ph - rt - (lun ? 31 : 5);        // man thap: chua cho nhan (Theo, To..) cua 2 nguoi hai ben
            khungTo(g0, tren, g1 - g0, lun ? 48 : 54, 1);
            fx[2] = nx[1] + nw[1] / 2;
            fy[2] = my + (lunRuy ? 3 : 24);
            fw[2] = nw[1] + 8;
        } else {
            hu(c, duoi, bcy - 2);
            hw = u - 2 * (28 + lw()) - 60 > 200 ? 200 : u - 2 * (28 + lw()) - 60;
            int r = yt + TC + 3 + lc() + 6;
            ry = ry < r ? r : ry;
            mx = tx[2] + rt + 7;
            mb = (ph - 1 - 204 - 9 - mx - LR[3]) / 2;
            mb = mb > LR[3] + 3 ? LR[3] + 3 : mb < 27 ? 27 : mb;
            if (chat && mb > 30) {
                mb = 30;
            }
            bcx = mx + mb + LR[3] / 2;
            qx[2] = mx + 14;
            qy[2] = bcy - 3;
            int x0 = mx + 2 * mb + LR[3] + 9, x1 = ph - 1;
            if (x1 - x0 > 262) {
                x0 = x1 - 262;
            }
            hangNut(x0, H - 37, x1 - x0, 33);
            int gt = ty[3] + TC + 4;
            gt = gt < H - 41 - 60 ? H - 41 - 60 : gt;
            if (!chat) {
                khungTo(x0, gt, x1 - x0, H - 41 - gt, 1);
            } else {                                            // man thap: khung nam giua 3 la cua minh va the ten cho 3
                int g1 = ph - rt - 5, g0 = mx + 2 * mb + LR[3] + 4;
                khungTo(g0 < g1 - 204 ? g1 - 204 : g0, H - 41 - 52, g1 - (g0 < g1 - 204 ? g1 - 204 : g0), 52, 1);
            }
            fx[2] = tx[2] + rt / 2;                             // tren the ten cua minh, canh nguoi
            fy[2] = ty[2] - 18;
            fw[2] = 2 * (mx - 3 - fx[2]);
        }
        int f = (lunRuy ? c : rx - rw / 2) - tr - rt - 3;       // dong tien hai ben: tu the ten toi ruy bang
        fw[0] = fw[1] = fw[3] = fw[4] = f;
        fw[5] = fw[6] = rt + 20;
        if (lun) {                                              // sat mep tren: tien thang / thua de len dong tien cua the
            for (int i = 0; i < 7; i++) {
                if (i != 2 && fn[i] == 0) {
                    fy[i] = yt + 10;
                    fw[i] = rt + 6;
                }
            }
        }
        xong7();
    }

    /** man dung, 5 - 7 nguoi: 3 hang x 2 cot (5 nguoi: 2 hang ; 6 nguoi: hang tren 1 nguoi o giua). goc = het cum nut goc tren trai */
    private void doc7(int goc) {
        int u = ph - tr, c = giua(), n = so == 5 ? 2 : 3, yn = 0;
        boolean cao = kieu == DOC;
        if (cao) {                                              // duoi: hang nut, khung chon muc to, 3 la + the ten cua minh
            int thua = H - ((hd ? 34 : 0) + 426), nhac = !hd ? 0 : thua > 40 ? 14 : 4 + thua / 4;
            yn = H - 42 - nhac;
            my = yn - 64 - LC[3];
        } else {
            cm = nho ? H < 200 || W < 221 ? 1 : 2 : !hd && (H < 292 || W < 240) ? 2 : 3;
            my = H - (nho ? 3 : 4) - LC[cm];
        }
        rt = !cao && hd && u < 330 ? 60 : u >= 246 ? TR : u >= 230 ? 58 : 50;
        ub = u >= 230 ? UB : u >= 200 ? 3 : 4;
        // hang: the ten cuoi cung cach 3 la cua minh 28 (cho cho "Ban co", ruy bang) ; man rat thap: sat nhau
        int trai = tr, dinh = hd ? 31 : 2, day = nho ? my - 3 : my - 28, v = (day - dinh) / n - TC - 2;
        boolean hop = false;                                    // goc tren trai co cum nut: cho 6 lui sang phai, sat cho 5
        if (!hd && W >= 200 || hd && v < 34) {
            hop = true;
            trai = hd ? goc : 102;
            dinh = hd ? 3 : 2;
            v = (day - dinh) / n - TC - 2;
        }
        if (nho && hd) {                                        // dau minh ngay duoi the ten cho 1
            day -= 6;
            v -= 2;
        }
        int buoc = (day - dinh) / n, d = v > VT ? v - VT : 0;
        v -= d;
        cl = v >= 40 && u >= 240 ? 0 : -1;
        lb = cl == 0 ? u >= 330 ? 16 : 14 : u < 240 ? 14 : 17;
        int[] y = new int[3];
        for (int i = 0; i < n; i++) {                           // du chieu cao: hang tren cung khong sat mep
            y[i] = day - (n - 1 - i) * buoc - TC - (i < n - 1 ? d / 3 : 0);
        }
        by = y[0] + 10;
        bh = my + (cao ? 14 : 10) - by;
        bx = tr < 8 ? tr + (cao ? 3 : 2) : tr - (cao ? 4 : 5);
        bw = 2 * (c - bx);
        int h0 = y[0] + 19, h1 = y[1] - 2;                      // hu: tu duoi chip cua hang tren toi chan bai cua hang giua
        dung(1, true, tr, y[n - 1], v);
        dung(3, false, ph - rt, y[n - 1], v);
        if (n == 3) {
            dung(0, true, tr, y[1], v);
            dung(4, false, ph - rt, y[1], v);
        }
        if (so == 6) {
            dung(5, true, (hop ? (trai + ph) / 2 : c) - rt / 2, y[0], v);
            if (hop) {                                          // chip, tien: ben trai the, duoi cum nut
                qn[5] = 1;
                qx[5] = tx[5] - 9;
                qy[5] = y[0] + 14 > (hd ? 42 : 63) ? y[0] + 14 : hd ? 42 : 63;
                fn[5] = 2;
                fx[5] = tx[5] - 1;
                fy[5] = y[0] - 1 > (hd ? 28 : 49) ? y[0] - 1 : hd ? 28 : 49;
            }
        } else {
            dung(6, true, trai, y[0], v);
            dung(5, false, ph - rt, y[0], v);
            if (hop && ph - rt - (trai + rt) < 106) {           // 2 cho tren sat nhau
                fn[5] = fn[6] = 0;                              // dong tien nam ngay tren dong tien cua the
                fx[6] = tx[6] + rt / 2;
                fx[5] = tx[5] + rt / 2;
                fy[5] = fy[6] = y[0] + 10;
                qn[6] = 1;                                      // chip cho 6: ben trai the, duoi cum nut ; cho 5: duoi the, phia trong
                qx[6] = trai - 9;
                qy[6] = (y[0] + 14 > (hd ? 42 : 63) ? y[0] + 14 : hd ? 42 : 63);
                qx[5] = ph - rt - 13;
                qy[5] = y[0] + TC + 14;
                h0 = y[0] + TC + 17;
                if (lx[5] < lx[6] + lw() + 3) {                 // 2 bo bai lat khong dung canh nhau duoc: bai cho 6 xuong duoi the ten
                    lx[6] = tr + 28 + lw() + 3;
                    ly[6] = y[0] + TC + 3;
                    nr[6] = lw() - 12;
                    if (v < UC + 2) {                           // qua chat: bai lat nam ngay tren dong ten cua the
                        for (int i = 5; i < 7; i++) {
                            lx[i] = tx[i] + (rt - lw()) / 2;
                            ly[i] = y[0] - 12;
                            nr[i] = 0;
                        }
                    }
                }
            }
        }
        hw = 2 * (c - tr - rt) - 4;
        if (nho) {                                              // khong ve chip dat cuoc: so cua hu nam giua 2 the ten cua hang giua
            hu(c, y[1], y[1] + TC);
            hy = y[1] + 13;
        } else if (h1 - lc() - 2 - h0 >= 52) {                  // man cao: hu nam han tren bai lat cua hang giua
            hu(c, h0, h1 - lc() - 2);
        } else {
            hu(c, h0, h1);
            hySo = y[1] + 13;
        }
        rw = u - 2 < 176 ? u - 2 : 176;
        if (nho) {
            ry = y[1] - 28;                                     // (chi khi moi nguoi bo het: luc do khong con bai nao o day)
        } else if (n == 3 && y[2] - 2 - lc() - (y[1] + TC) >= 42) {
            ry = (y[2] - 2 - lc() + y[1] + TC) / 2 - 13;        // giua hang 2 va bai lat cua hang 3
        } else {
            ry = my - 27;
            nc = 1;                                             // ngay tren 3 la cua minh la ruy bang
        }
        vong = 0;
        if (cao) {
            bcy = my - 17;
            px[2] = tr + TR / 2 - 2;
            py[2] = my + LC[3] - TC - 2;
            tx[2] = px[2] - TR / 2;
            ty[2] = py[2] + 2;
            mx = tx[2] + rt + 5;
            mb = (ph + 3 - mx - LR[3]) / 2;
            if (mb > LR[3] + 3) {
                mb = LR[3] + 3;
                int g = c - (2 * mb + LR[3]) / 2 + 18;
                mx = g > mx ? g : mx;
            }
            bcx = mx + mb + LR[3] / 2;
            hangNut(tr, yn, ph - tr, 36);
            khungTo(tr, my + LC[3] + 4, ph - tr, yn - 4 - (my + LC[3] + 4), 1);
            fx[2] = tx[2] + rt / 2;
            fy[2] = ty[2] + TC + 2;
        } else {
            datMinh();
            mx = tr + rt + 4;
            mb = (ph - mx - LR[cm] - 6 - (nho ? 46 : 58)) / 2;
            mb = mb > 34 ? 34 : mb < 15 ? 15 : mb;
            bcx = mx + mb + LR[cm] / 2;
            bcy = nho ? H - 3 - 14 : my - 15;
            int x0 = mx + 2 * mb + LR[cm] + 6;
            cotNut(x0, my, ph - x0, H - 3 - my);
            nc = nho ? 1 : nc;
            khungTo(tr + rt + 5, my - 4 - 72, u - 2 * rt - 10, 72, 2);
            fx[2] = nx[1] + nw[1] / 2;
            fy[2] = my + (nho ? 8 : 24);
            fw[2] = nw[1] + 8 > 2 * (W - fx[2]) ? 2 * (W - fx[2]) : nw[1] + 8;
            lunMinh(y[n - 1] + TC);
        }
        qx[2] = bcx - 14;
        qy[2] = nho ? H - 32 : bcy - 3;
        if (cao && n == 3) {
            int g = y[2] + TC + 4, t = qy[2] - 14 - g;
            if (t >= 60) {
                ex = c;
                ey = g + t / 2;
            }
        }
        for (int i = 0; i < 7; i++) {
            if (i != 2 && fn[i] != 0) {
                fw[i] = c - tr - rt - 1;
                if (nho) {                                      // rat chat: tien thang / thua de len dong tien cua the
                    fn[i] = 0;
                    fx[i] = tx[i] + rt / 2;
                    fy[i] = ty[i] + 10;
                }
            }
            if (i != 2 && fn[i] == 0) {
                fw[i] = rt + 6;
            }
        }
        xong7();
    }

    /** DANG BAT ban phim ao, chi con 240 x 179 .. 240 x 199: hang tren 2 nguoi (canh hinh ban phim + chat), hang duoi 4 nguoi: 1, 0, 4, 3 */
    private void bep7() {
        int c = giua();
        cot = true;
        nc = 1;
        cm = 1;
        rt = (ph - tr - 6) / 4;
        ub = 4;
        cl = -1;
        lb = 14;
        my = H - 3 - LC[1];
        int y1 = my - 3 - TC, v = y1 - 72, y0;                  // so cua hu nam duoi hinh ban phim + chat (50), tren hang duoi
        v = v > VT ? VT : v;
        y0 = y1 - v - 2 - TC;
        int v0 = y0 - 2 > VT ? VT : y0 - 2;
        dung(1, true, tr, y1, v);
        dung(0, true, tr + rt + 2, y1, v);
        dung(4, false, ph - 2 * rt - 2, y1, v);
        dung(3, false, ph - rt, y1, v);
        if (so == 6) {
            dung(5, true, (102 + ph - rt) / 2, y0, v0);
        } else {
            dung(6, true, 104, y0, v0);
            dung(5, false, ph - rt, y0, v0);
        }
        by = y0 + 10;
        bh = my + 6 - by;
        bx = tr + 2;
        bw = 2 * (c - bx);
        dong = false;
        hx = 52;
        hy = 61;
        hw = 94;
        rx = c;
        ry = y1 - 26;
        rw = 176;
        datMinh();
        mx = tr + TR + 4;
        mb = (ph - mx - LR[1] - 5 - 58) / 2;
        mb = mb > 26 ? 26 : mb < 16 ? 16 : mb;
        bcx = mx + mb + LR[1] / 2;
        bcy = H - 3 - 14;
        qx[2] = tr + 44;
        qy[2] = H - 32;
        int x0 = mx + 2 * mb + LR[1] + 5;
        cotNut(x0, my, ph - x0, H - 3 - my);
        khungTo(tr + 20, my - 2 - 54, ph - tr - 40, 54, 1);
        fx[2] = nx[1] + nw[1] / 2;
        fy[2] = my + 8;
        fw[2] = nw[1] + 8;
        for (int i = 0; i < 7; i++) {
            if (i != 2) {                                       // bai lat: de len dong ten cua the (khong con cho nao khac), khong che mat
                lx[i] = tx[i] + (rt - lw()) / 2;
                ly[i] = ty[i] - 13;
                vn[i] = 0;
                vnx[i] = tx[i] + rt / 2;
                fn[i] = 0;
                fx[i] = tx[i] + rt / 2;
                fy[i] = ty[i] + 10;
                fw[i] = rt + 2;
            }
        }
        lunMinh(y1 + TC);
        baiThe = true;
        xong7();
    }

    private int giua() {
        return (tr + ph) / 2;
    }

    /** rong 3 la lat cua nguoi khac */
    int lw() {
        return (cl < 0 ? UR : LR[cl]) + 2 * lb;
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

    /** nut nguoi chia bai: goc duoi phia NGOAI cua the ten (phia trong la cho cua chip) */
    int dx(int k) {
        return so > 4 && (k < 2 || (k == 6 || k == 5 && so == 6) && kieu != NGANG) ? tx[k] < 4 ? 0 : tx[k] - 4 : tx[k] + rt - 11;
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
