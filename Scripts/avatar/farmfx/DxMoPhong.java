import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.IOException;

/**
 * DUA XE - MO PHONG 1 CHIEC XE. May chu (DuaXeMoPhong) va app (DxMoPhong) dung CHUNG mot ma nguon: ban may chu duoc SINH TU DONG tu ban app
 * (nhap/chep_mp.sh), khong sua tay - hai ben phai ra cung ket qua tung diem.
 * Chi so nguyen, buoc co dinh 20 ms, khong dong ho, khong ngau nhien (tru hat giong cua duong dua). Xe nay khong biet gi ve xe khac.
 *
 * Don vi: quang duong x = 1/65536 met (MUI xe), ngang y = 1/1024 lan (lan 0 tren cung .. 4 duoi cung), toc do = don vi / buoc.
 * Thu tu 1 buoc: lenh(...) cac lenh co so buoc == buoc, roi buoc().
 *
 * Hai cach lai (ban 69, lan 279):
 *  - THEO LAN (phim, phim ao man doc, may lai, app 67 / 68): lenh 1..5, moi lan bam doi dung 1 lan ; 8 / 9 / 10 = lui / thoi / tien.
 *  - CAN TRON (man ngang): lenh 128 + (tien lui + 1) * 17 + (ngang + 8), ngang -8..8 -> xe luot tu do, nhanh cham theo do nghieng cua can. Can ve giua thi xe vao dung giua
 *    lan 'lan': gat (nghieng tu GAT tro len) = lan ke tiep ve phia do, gat ngan den may cung duoc dung 1 lan nhu bam phim ; day nhe thi vao lan gan nhat.
 * Tien / lui: xe nhich toi truoc / tut lai trong khung -LUI .. TIEN quanh nhip chay (lech), nhip chay khong doi ; giu lui o mep sau = phanh.
 * Khong co lenh moi thi xe chay y het ban 67 tung diem: app cu van dua chung duoc.
 */
public final class DxMoPhong {
    static final int M = 65536, LAN = 1024, SO_LAN = 5;
    /** ms moi buoc, so buoc moi giay */
    static final int MS = 20, GIAY = 50;
    /** toc do luc xuat phat: thuong 40 m/s, nitro +45 %, mui ten +60 %, ca hai +75 % (ve toi dich tat ca +8 %) */
    static final int V0 = 52429, V_NITRO = 76022, V_DAY = 83886, V_CA_HAI = 91750,
            V_TIEN = 22000, V_LUI = 20000, V_MAX = V_CA_HAI + V_CA_HAI / 12 + 1 + V_TIEN;
    /** xe duoc nhich toi truoc / tut lai bao xa so voi nhip chay */
    static final int TIEN_XA = 12 * M, LUI_XA = 6 * M;
    /** can tron: do nghieng 0..8 -> toc do ngang (1/1024 lan moi buoc): nhe tay thi cham, het co thi 7,3 lan / giay */
    private static final int[] NGANG = {0, 13, 28, 46, 66, 88, 110, 131, 150};
    /** nghieng tu may tro len la gat doi lan ; con cach tam lan duoi LE_GAT thi coi nhu dang o lan do ; di lo qua tam lan VUOT thi nham lan sau nua */
    private static final int GAT = 3, LE_GAT = 360, VUOT = 300;
    /** xe dai bao nhieu (phan tinh va cham), nua be rong va cham (1/1024 lan): vat can de tinh, do tot rong rai */
    static final int XE_DAI = 7 * M / 2, NUA_XAU = 540, NUA_TOT = 700;

    // loai vat
    static final int NON = 0, THUNG = 1, RAO = 2, GO = 3, DA = 4, TUONG = 5, DAU = 6, BUN = 7, BINH = 8, BINH_CAO = 9, MUI_TEN = 10, KHIEN = 11,
            QUA = 12, XE = 13;
    /** dai cua tung loai (1/16 met) */
    private static final int[] DAI16 = {20, 28, 20, 28, 48, 80, 80, 160, 26, 26, 96, 26, 48, 96};

    // lenh cua nguoi lai
    static final int LEN = 1, XUONG = 2, GIU_LEN = 3, GIU_XUONG = 4, NHA = 5, NHAY = 6, NITRO = 7, LUI = 8, THOI = 9, TIEN = 10, CAN = 128,
            CAN_MAX = CAN + 50;

    // viec vua xay ra (de ve hieu ung)
    static final int V_NHE = 1, V_THAP = 2, V_CAO = 3, V_DAU = 4, V_BUN = 5, V_BINH = 6, V_DAY_ = 7, V_KHIEN = 8, V_DO = 9, V_NHAY = 10, V_DAT = 11,
            V_NITRO_ = 12, V_DE_PA = 13, V_DICH = 14, V_HET = 15;

    /** nhay: so buoc tren khong, nghi giua 2 lan ; 1 binh nitro chay bao lau ; toi da may binh */
    static final int NHAY_DAI = 30, NHAY_NGHI = 8, NITRO_DAI = 65, NITRO_1 = 1000, NITRO_MAX = 3000;

    // ---- duong dua (dung chung cho moi xe, khong doi sau khi tao)
    int hat, dai, soVat;
    /** vat can xep theo dau vat: vi tri dau, dai, lan, loai, tham so */
    int[] oX, oD, oL, oK, oP;
    /** doan co xe chay cham: dau, cuoi, lan, toc do, khoang cach giua 2 xe, pha */
    int soDoan;
    int[] tA, tB, tL, tV, tG, tP;

    // ---- trang thai xe
    int tick, x, v, y, vy, lan;
    /** huong dang giu (-1, 0, 1), giu bao lau, doi lan cho san luc dang choang / truot */
    int giu, giuT, choLan;
    /** dang lai bang can tron ; do nghieng ngang -8..8 ; -1 lui, 0, 1 tien */
    boolean can;
    int canY, ga;
    /** dang o truoc / sau nhip chay bao xa (x da gom phan nay), dang nhich nhanh bao nhieu moi buoc */
    int lech, vl;
    int nhay, nghi, choNhay;
    int nitro, nitroT, day, choang, truot, bat, khien, trongBun;
    /** vat dau tien chua di qua han + 32 bit "da dung / da an" cua vat dau .. dau + 31 */
    int dau, mat;
    /** ve dich: micro giay ke tu luc xuat phat, 0 = chua ve */
    int veUs;
    boolean dePa;
    /** app doan truoc xe nguoi khac: nguoi ta se ne -> khong tinh dam vat can (may chu khong bao gio bat) */
    boolean maQua;

    // ---- viec vua xay ra: vong 8 o
    int evN;
    final int[] evK = new int[8], evI = new int[8], evT = new int[8];
    // thong ke (khong nam trong trang thai so sanh)
    int demNhe, demNang, demBinh, demDay;

    private DxMoPhong() {
    }

    /** xe moi o vach xuat phat cua duong dua d, lan bat dau */
    DxMoPhong(DxMoPhong d, int lanDau) {
        duongCua(d);
        lan = lanDau < 0 ? 0 : lanDau >= SO_LAN ? SO_LAN - 1 : lanDau;
        y = lan * LAN;
        nitro = NITRO_1;
    }

    private void duongCua(DxMoPhong d) {
        hat = d.hat;
        dai = d.dai;
        soVat = d.soVat;
        oX = d.oX;
        oD = d.oD;
        oL = d.oL;
        oK = d.oK;
        oP = d.oP;
        soDoan = d.soDoan;
        tA = d.tA;
        tB = d.tB;
        tL = d.tL;
        tV = d.tV;
        tG = d.tG;
        tP = d.tP;
    }

    // ------------------------------------------------------------------ lai xe

    /** can nghieng tung nay la gat doi lan (khong phai day nhe) */
    static boolean laGat(int n) {
        return n >= GAT || n <= -GAT;
    }

    static boolean hopLe(int a) {
        return a >= LEN && a <= TIEN || a >= CAN && a <= CAN_MAX;
    }

    void lenh(int a) {
        if (veUs != 0) {
            return;
        }
        if (a >= CAN) {
            if (a > CAN_MAX) {
                return;
            }
            int c = a - CAN, n = c % 17 - 8;
            if (n <= -GAT && canY > -GAT) {         // vua gat len / xuong: nham lan ke tiep
                lan = (y - LE_GAT) / LAN;
            } else if (n >= GAT && canY < GAT) {
                lan = (y + LE_GAT + LAN - 1) / LAN;
                if (lan >= SO_LAN) {
                    lan = SO_LAN - 1;
                }
            }
            can = true;
            giu = giuT = choLan = 0;
            canY = n;
            ga = c / 17 - 1;
            return;
        }
        if (a >= LEN && a <= NHA) {
            can = false;
            canY = 0;
        }
        switch (a) {
            case LUI:
            case THOI:
            case TIEN:
                ga = a - THOI;
                return;
            case GIU_LEN:
                giu = -1;
                giuT = 0;
                doiLan(-1);
                return;
            case GIU_XUONG:
                giu = 1;
                giuT = 0;
                doiLan(1);
                return;
            case LEN:
                giu = 0;
                doiLan(-1);
                return;
            case XUONG:
                giu = 0;
                doiLan(1);
                return;
            case NHA:
                giu = 0;
                return;
            case NHAY:
                choNhay = 9;                    // bam som mot chut (chua cham dat / dang choang) van an
                return;
            case NITRO:
                if (tick <= 8 && !dePa) {       // de pa chuan: bam dung luc den xanh -> 1 doan nitro khong mat binh
                    dePa = true;
                    nitroT += 40;
                    viec(V_DE_PA, -1);
                } else if (nitro >= NITRO_1 && nitroT <= NITRO_DAI && choang == 0) {
                    nitro -= NITRO_1;
                    nitroT += NITRO_DAI;
                    viec(V_NITRO_, -1);
                }
                return;
            default:
        }
    }

    private void doiLan(int d) {
        if (choang > 0 || truot > 0) {
            choLan = d;                         // het choang / truot thi doi
            return;
        }
        int l = lan + d;
        if (l >= 0 && l < SO_LAN) {
            lan = l;
        }
    }

    private void viec(int k, int i) {
        int o = evN & 7;
        evK[o] = k;
        evI[o] = i;
        evT[o] = tick;
        evN++;
    }

    /** da tut lai het co ma van keo lui: ham bot nhip chay */
    boolean dangPhanh() {
        return ga < 0 && choang == 0 && truot == 0 && lech <= M / 2 - LUI_XA && veUs == 0;
    }

    /** di 1 buoc 20 ms */
    void buoc() {
        tick++;
        if (veUs != 0) {                        // da ve dich: tu cham lai roi dung
            int d = lan * LAN - y;
            y += d >> 3;
            vy = 0;
            v -= (v >> 6) + 60;
            if (v < 0) {
                v = 0;
            }
            vl -= vl / 6;
            if (vl > -7 && vl < 7) {
                vl = 0;
            }
            lech += vl;
            x += v + vl;
            if (nhay > 0 && ++nhay > NHAY_DAI) {
                nhay = 0;
            }
            if (nitroT > 0) {
                nitroT--;
            }
            return;
        }
        // ---- dem gio
        if (choang > 0) {
            choang--;
        }
        if (truot > 0) {
            truot--;
        }
        if (bat > 0) {
            bat--;
        }
        if (nghi > 0) {
            nghi--;
        }
        boolean tuDo = choang == 0 && truot == 0;
        // ---- ngang
        if (tuDo) {
            if (choLan != 0) {
                int l = lan + choLan;
                if (l >= 0 && l < SO_LAN) {
                    lan = l;
                }
                choLan = 0;
                giuT = 0;
            }
            if (giu != 0) {
                giuT++;
                int l = lan + giu, con = (lan * LAN - y) * giu;
                if (giuT >= 10 && con < 620 && l >= 0 && l < SO_LAN) {
                    lan = l;                    // giu: di tiep lan nua, khong khung lai
                }
            }
        }
        int d = lan * LAN - y;
        if (can && (canY != 0 || !tuDo)) {
            int vt = canY < 0 ? -NGANG[-canY] : NGANG[canY];
            vt = choang > 0 ? 0 : truot > 0 ? vy - vy / 8 : nhay > 0 ? vt * 5 / 6 : vt;     // choang: dung yen ; truot dau: troi theo da ; tren khong: be lai yeu hon
            int g = vt - vy;
            vy += g > 75 ? 75 : g < -75 ? -75 : g;
            y += vy;
            if (y <= 0 || y >= (SO_LAN - 1) * LAN) {                                        // mep duong
                y = y <= 0 ? 0 : (SO_LAN - 1) * LAN;
                vy = 0;
            }
            if (canY > -GAT && canY < GAT) {
                lan = (y + LAN / 2) / LAN;
            } else if (canY < 0 && lan > 0 && y < lan * LAN - VUOT) {
                lan--;
            } else if (canY > 0 && lan < SO_LAN - 1 && y > lan * LAN + VUOT) {
                lan++;
            }
        } else if (d >= -10 && d <= 10 && vy >= -30 && vy <= 30) {
            y = lan * LAN;
            vy = 0;
        } else {
            int s = d / 4, max = nhay > 0 ? 112 : 135;
            if (s == 0) {
                s = d > 0 ? 1 : -1;
            }
            s = s > max ? max : s < -max ? -max : s;
            int g = s - vy;
            vy += g > 55 ? 55 : g < -55 ? -55 : g;
            y += vy;
        }
        // ---- nhay
        if (choNhay > 0) {
            choNhay--;
            if (nhay == 0 && nghi == 0 && tuDo) {
                nhay = 1;
                choNhay = 0;
                viec(V_NHAY, -1);
            }
        }
        if (nhay > 0 && ++nhay > NHAY_DAI) {
            nhay = 0;
            nghi = NHAY_NGHI;
            viec(V_DAT, -1);
        }
        boolean khong = nhay >= 4 && nhay <= NHAY_DAI - 2;
        // ---- doc
        int vm = V0;
        boolean manh = false;
        if (nitroT > 0) {
            nitroT--;
            vm = V_NITRO;
            manh = true;
        }
        if (day > 0) {
            day--;
            vm = manh ? V_CA_HAI : V_DAY;
            manh = true;
        }
        vm += (int) ((long) vm * x / dai) / 12;     // cang ve dich cang nhanh: +8 %
        if (choang > 0) {
            vm = 0;
        }
        if (trongBun != 0 && !khong) {
            vm = vm * 2 / 5;
        }
        trongBun = 0;
        boolean phanh = dangPhanh();
        if (phanh) {
            vm = vm * 11 / 20;
        }
        if (v < vm) {
            v += manh ? (vm - v) / 14 + 1 : (vm - v) * 3 / 128 + 1;
        } else if (choang > 0) {
            v -= v / 12;
        } else if (phanh) {
            v -= (v - vm) / 16;
        } else if (vm < V0) {
            v -= (v - vm) / 7;                  // trong bun: ham nhanh
        } else {
            v -= (v - vm) / 60;                 // het nitro: con tron them mot doan
        }
        // ---- nhich toi / tut lai
        if (ga != 0 || vl != 0) {
            int g = (!tuDo || ga == 0 ? 0 : ga > 0 ? V_TIEN : -V_LUI) - vl;
            vl += g > 4400 ? 4400 : g < -4400 ? -4400 : g;
            if (lech + vl > TIEN_XA) {
                vl = TIEN_XA - lech;
            } else if (lech + vl < -LUI_XA) {
                vl = -LUI_XA - lech;
            }
            if (vl < v / 4 - v) {               // vua choang xong, xe con bo: tut lai cham thoi, khong chay lui
                vl = v / 4 - v;
            }
            lech += vl;
        }
        int xt = x, vt = v + vl;
        x += vt;
        // ---- vach dich
        if (x >= dai) {
            int le = vt <= 0 ? 0 : (int) ((long) (dai - xt) * 20000 / vt);
            veUs = (tick - 1) * 20000 + (le < 0 ? 0 : le > 20000 ? 20000 : le);
            if (veUs == 0) {
                veUs = 1;
            }
            giu = 0;
            choang = truot = 0;
            viec(V_DICH, -1);
            return;
        }
        // ---- vat tren duong
        int duoi = x - XE_DAI;
        while (dau < soVat && oX[dau] + oD[dau] < duoi) {
            dau++;
            mat >>>= 1;
        }
        for (int i = dau; i < soVat && oX[i] <= x; i++) {
            int o = i - dau;
            if (o > 31) {
                break;
            }
            if (((mat >>> o) & 1) != 0 || oX[i] + oD[i] < duoi) {
                continue;
            }
            int k = oK[i], ly = (k == QUA ? yQua(i, tick) : oL[i] * LAN) - y;
            if (ly < 0) {
                ly = -ly;
            }
            boolean tot = k >= BINH && k <= KHIEN;
            if (ly > (tot ? NUA_TOT : NUA_XAU)) {
                continue;
            }
            switch (k) {
                case BINH:
                case BINH_CAO:
                    if (k == BINH ? khong && nhay > 7 && nhay < NHAY_DAI - 5 : !khong) {
                        break;                  // binh duoi dat: nhay qua thi khong lay duoc ; binh treo cao: phai nhay
                    }
                    mat |= 1 << o;
                    nitro += NITRO_1;
                    if (nitro > NITRO_MAX) {
                        nitro = NITRO_MAX;
                    }
                    demBinh++;
                    viec(V_BINH, i);
                    break;
                case MUI_TEN:
                    if (!khong) {
                        mat |= 1 << o;
                        day = 30;
                        demDay++;
                        viec(V_DAY_, i);
                    }
                    break;
                case KHIEN:
                    if (!khong) {
                        mat |= 1 << o;
                        khien = 1;
                        viec(V_KHIEN, i);
                    }
                    break;
                case BUN:
                    if (!khong) {
                        trongBun = 1;
                        if (((mat >>> o) & 1) == 0 && v > V0 / 2 && (tick & 7) == 0) {
                            viec(V_BUN, i);
                        }
                    }
                    break;
                case DAU:
                    if (!khong) {
                        mat |= 1 << o;
                        if (bat == 0) {
                            truot = 28;
                            viec(V_DAU, i);
                        }
                    }
                    break;
                default:
                    if ((k == RAO || k == GO) && khong) {
                        break;
                    }
                    if ((k == NON || k == THUNG) && khong) {
                        break;
                    }
                    if (maQua) {
                        break;
                    }
                    if (bat > 0) {
                        if (k <= GO) {
                            mat |= 1 << o;      // vua bi choang xong: vat thap van day bay, khong mat them toc do
                        }
                        break;
                    }
                    mat |= 1 << o;
                    trung(k, i);
            }
        }
        // ---- xe chay cham
        if (bat == 0 && !maQua) {
            for (int j = 0; j < soDoan; j++) {
                if (x < tA[j] || duoi > tB[j] + 16 * M) {
                    continue;
                }
                int ly = 0, n = soXe(j);
                for (int k = 0; k < n; k++) {
                    int xx = xXe(j, k, tick);
                    if (xx > x || xx + 6 * M < duoi) {
                        continue;
                    }
                    ly = yXe(j, xx) - y;
                    if (ly < 0) {
                        ly = -ly;
                    }
                    if (ly <= NUA_XAU) {
                        trung(XE, -1 - j * 16 - k);
                        if (choang == 0) {
                            bat = 60;                   // khien do: di xuyen het chiec xe dai, khong mat toc do
                        } else if (v > tV[j] / 2) {
                            v = tV[j] / 2;
                        }
                        return;
                    }
                }
            }
        }
    }

    private void trung(int k, int i) {
        if (khien > 0) {
            khien = 0;
            bat = 34;
            viec(V_DO, i);
            return;
        }
        if (k == NON || k == THUNG) {
            v = v * 70 / 100;
            demNhe++;
            viec(V_NHE, i);
            return;
        }
        boolean thap = k == RAO || k == GO;
        nitroT = 0;
        day = 0;
        v = v * (thap ? 22 : 8) / 100;
        vl = 0;
        choang = thap ? 24 : 38;
        bat = choang + 26;
        truot = 0;
        choNhay = 0;
        if (nhay > 0 && nhay < NHAY_DAI / 2) {
            nhay = NHAY_DAI - nhay;             // dang bay len ma dam: roi xuong luon tu do cao do, khong bay tiep qua dau vat trong luc choang
        }
        demNang++;
        viec(thap ? V_THAP : V_CAO, i);
    }

    // ------------------------------------------------------------------ vat di dong: vi tri la ham cua so buoc

    /** con vat / qua cau qua duong: di len xuong giua lan 0 va lan 4 ; oP = pha (0..255) | toc do << 8 (1/1024 lan moi buoc) */
    int yQua(int i, int t) {
        int s = oP[i] >> 8, chu = 8 * LAN, p = (int) (((long) t * s + (oP[i] & 255) * (chu / 256)) % chu);
        return p < 4 * LAN ? p : chu - p;
    }

    /** +1 dang di xuong, -1 dang di len */
    int huongQua(int i, int t) {
        int s = oP[i] >> 8, chu = 8 * LAN, p = (int) (((long) t * s + (oP[i] & 255) * (chu / 256)) % chu);
        return p < 4 * LAN ? 1 : -1;
    }

    int soXe(int j) {
        return (tB[j] - tA[j]) / tG[j];
    }

    /** dau (duoi xe tai) cua xe thu k trong doan j */
    int xXe(int j, int k, int t) {
        int vong = soXe(j) * tG[j];
        return tA[j] + (int) (((long) tV[j] * t + tP[j] + (long) k * tG[j]) % vong);
    }

    /** ngang cua xe cham o cho xx: vao tu le duong o dau doan, ra le duong o cuoi doan (lan 0 = le tren, lan 4 = le duoi) */
    int yXe(int j, int xx) {
        int vao = 14 * M, a = xx - tA[j], b = tA[j] + soXe(j) * tG[j] - 6 * M - xx, r = a < b ? a : b, le = tL[j] == 0 ? -1 : 1;
        int goc = tL[j] * LAN;
        if (r >= vao) {
            return goc;
        }
        if (r < 0) {
            r = 0;
        }
        return goc + le * (int) ((long) (vao - r) * 1100 / vao);
    }

    // ------------------------------------------------------------------ trang thai <-> goi tin

    /** 36 byte: du de chay tiep y het */
    void ghi(DataOutputStream o) throws IOException {
        o.writeShort(tick);
        o.writeInt(x);
        o.writeInt(v);
        o.writeShort(y);
        o.writeShort(vy);
        o.writeByte(lan | (giu + 1) << 3 | (choLan + 1) << 5);
        o.writeByte(giuT > 100 ? 100 : giuT);
        o.writeByte(nhay);
        o.writeByte(nghi | choNhay << 4);
        o.writeShort(nitro);
        o.writeByte(nitroT);
        o.writeByte(day);
        o.writeByte(choang);
        o.writeByte(truot);
        o.writeByte(bat);
        o.writeByte(khien | trongBun << 1 | (dePa ? 4 : 0));
        o.writeShort(dau);
        o.writeInt(mat);
        o.writeInt(veUs);
    }

    /** 7 byte them cho app 69 (goi 101 muc 1: xep SAU het moi xe, app cu khong doc toi) */
    void ghiThem(DataOutputStream o) throws IOException {
        o.writeByte(maLai());
        o.writeInt(lech);
        o.writeShort(vl);
    }

    void docThem(DataInputStream d) throws IOException {
        int a = d.readUnsignedByte();
        can = a >= CAN;
        canY = can ? (a - CAN) % 17 - 8 : 0;
        ga = can ? (a - CAN) / 17 - 1 : a - 1;
        lech = d.readInt();
        vl = d.readShort();
    }

    /** cach lai dang giu, gon trong 1 byte: 0..2 theo lan (lui, thoi, tien) ; 128.. can tron (nhu ma lenh) */
    int maLai() {
        return can ? CAN + (ga + 1) * 17 + canY + 8 : ga + 1;
    }

    void doc(DataInputStream d) throws IOException {
        tick = d.readUnsignedShort();
        x = d.readInt();
        v = d.readInt();
        y = d.readShort();
        vy = d.readShort();
        int a = d.readUnsignedByte();
        lan = a & 7;
        giu = (a >> 3 & 3) - 1;
        choLan = (a >> 5 & 3) - 1;
        giuT = d.readUnsignedByte();
        nhay = d.readUnsignedByte();
        a = d.readUnsignedByte();
        nghi = a & 15;
        choNhay = a >> 4;
        nitro = d.readShort();
        nitroT = d.readUnsignedByte();
        day = d.readUnsignedByte();
        choang = d.readUnsignedByte();
        truot = d.readUnsignedByte();
        bat = d.readUnsignedByte();
        a = d.readUnsignedByte();
        khien = a & 1;
        trongBun = a >> 1 & 1;
        dePa = (a & 4) != 0;
        dau = d.readUnsignedShort();
        mat = d.readInt();
        veUs = d.readInt();
    }

    /** chep trang thai (khong chep duong dua, viec, thong ke) */
    void chep(DxMoPhong o) {
        tick = o.tick;
        x = o.x;
        v = o.v;
        y = o.y;
        vy = o.vy;
        lan = o.lan;
        giu = o.giu;
        giuT = o.giuT;
        choLan = o.choLan;
        can = o.can;
        canY = o.canY;
        ga = o.ga;
        lech = o.lech;
        vl = o.vl;
        nhay = o.nhay;
        nghi = o.nghi;
        choNhay = o.choNhay;
        nitro = o.nitro;
        nitroT = o.nitroT;
        day = o.day;
        choang = o.choang;
        truot = o.truot;
        bat = o.bat;
        khien = o.khien;
        trongBun = o.trongBun;
        dePa = o.dePa;
        dau = o.dau;
        mat = o.mat;
        veUs = o.veUs;
    }

    /** ma gon cua trang thai: hai ben so nhau */
    int ma() {
        int h = tick;
        h = h * 31 + x;
        h = h * 31 + v;
        h = h * 31 + y;
        h = h * 31 + vy;
        h = h * 31 + (lan | (giu + 1) << 3 | (choLan + 1) << 5);
        h = h * 31 + (giuT > 100 ? 100 : giuT);
        h = h * 31 + (nhay | nghi << 8 | choNhay << 16);
        h = h * 31 + (nitro | nitroT << 16);
        h = h * 31 + (day | choang << 8 | truot << 16 | bat << 24);
        h = h * 31 + (khien | trongBun << 1 | (dePa ? 4 : 0));
        h = h * 31 + dau;
        h = h * 31 + mat;
        h = h * 31 + (maLai() | vl << 8);
        h = h * 31 + lech;
        return h * 31 + veUs;
    }

    // ------------------------------------------------------------------ duong dua

    private int rd, phanNhe;

    private int ng(int n) {
        rd = rd * 1103515245 + 12345;
        return n <= 1 ? 0 : ((rd >>> 16) & 0x7FFF) % n;
    }

    /** tao duong dua: hat giong, dai (met), mat do vat can 1..5. Cung hat = cung duong, moi may */
    static DxMoPhong duong(int hat, int dai, int matDo) {
        DxMoPhong d = new DxMoPhong();
        d.hat = hat;
        d.dai = dai * M;
        d.rd = hat ^ 0x5bd1e995;
        for (int i = 0; i < 4; i++) {
            d.ng(7);
        }
        d.sinh(dai, matDo < 1 ? 1 : matDo > 5 ? 5 : matDo);
        return d;
    }

    /** them 1 vat: x met * 16 */
    private void dat(int x16, int lan, int loai, int dai16, int p) {
        if (lan < 0 || lan >= SO_LAN || soVat >= oX.length || x16 * (M / 16) > dai - 34 * M) {
            return;
        }
        int xx = x16 * (M / 16), i = soVat++;
        while (i > 0 && oX[i - 1] > xx) {       // chen dung cho (gan nhu da xep san)
            oX[i] = oX[i - 1];
            oD[i] = oD[i - 1];
            oL[i] = oL[i - 1];
            oK[i] = oK[i - 1];
            oP[i] = oP[i - 1];
            i--;
        }
        oX[i] = xx;
        oD[i] = (dai16 > 0 ? dai16 : DAI16[loai]) * (M / 16);
        oL[i] = lan;
        oK[i] = loai;
        oP[i] = p;
    }

    private void dat(int x16, int lan, int loai) {
        dat(x16, lan, loai, 0, ng(256));
    }

    /** 1 vat bat ky: phanCao % vat cao (khong nhay qua duoc), phanNhe % vat nhe, con lai vat thap nang */
    private int nang(int phanCao) {
        int r = ng(100);
        return r < phanCao ? (ng(3) == 0 ? TUONG : DA) : r >= 100 - phanNhe ? ng(2) == 0 ? NON : THUNG : ng(2) == 0 ? RAO : GO;
    }

    /** lan ke tiep de qua: cach lan cu khong qua k lan, khong nam trong vung cam */
    private int lanMoi(int cu, int k, int cam) {
        for (int t = 0; t < 12; t++) {
            int l = cu + ng(2 * k + 1) - k;
            if (l >= 0 && l < SO_LAN && (cam >> l & 1) == 0 && (l != cu || ng(3) == 0)) {
                return l;
            }
        }
        if ((cam >> cu & 1) == 0) {
            return cu;
        }
        return cu == 0 ? 1 : cu - 1;
    }

    /** 1 hang chan: lan mo de trong, cac lan khac co vat theo ty le lap (0..100) */
    private void hang(int x16, int mo, int lap, int phanCao, int cam) {
        for (int l = 0; l < SO_LAN; l++) {
            if (l != mo && (cam >> l & 1) == 0 && ng(100) < lap) {
                dat(x16 + ng(20), l, nang(phanCao));
            }
        }
    }

    private void sinh(int met, int matDo) {
        int cho = met * 5 / 2 + 64;
        oX = new int[cho];
        oD = new int[cho];
        oL = new int[cho];
        oK = new int[cho];
        oP = new int[cho];
        tA = new int[6];
        tB = new int[6];
        tL = new int[6];
        tV = new int[6];
        tG = new int[6];
        tP = new int[6];
        int[] HE = {145, 120, 100, 87, 76};
        int he = HE[matDo - 1], het = (met - 40) * 16, x = 76 * 16, mo = 2, truoc = -1, binh = 58 * 16, nghiSau = 5;
        int khien1 = met * 16 * (26 + ng(14)) / 100, khien2 = met * 16 * (62 + ng(16)) / 100;
        int xe1 = met >= 900 ? met * 16 * (22 + ng(12)) / 100 : het, xe2 = met >= 900 ? met * 16 * (56 + ng(12)) / 100 : het, camToi = 0, cam = 0;
        dat(40 * 16, 1 + ng(3), MUI_TEN);
        while (x < het) {
            int p = (int) ((long) x * 100 / (met * 16));                            // da di bao nhieu phan tram
            int gapT = (61 - 22 * p / 100) * he / 100;                              // so buoc giua 2 hang o toc do thuong
            int gap = gapT * 64 / 5;                                                // -> 1/16 met (40 m/s = 0,8 m moi buoc)
            int kMax = (gapT - 19) / 8;
            kMax = kMax < 1 ? 1 : kMax > 4 ? 4 : kMax;
            int lap = 50 + 36 * p / 100 + (matDo - 3) * 5, phanCao = 24 + 20 * p / 100;
            phanNhe = 46 - 20 * p / 100;
            if (x >= camToi) {
                cam = 0;
            }
            if (x > xe1 && soDoan < 5) {                                            // mo 1 doan co xe chay cham o lan ngoai
                int l = ng(2) * 4, dd = 150 + ng(50), g = 44 + ng(14);
                doanXe(x + 8 * 16, dd, l, g);
                cam |= 1 << l;
                if (p > 60 && ng(100) < 45 && soDoan < 5) {
                    doanXe(x + 14 * 16, dd, 4 - l, g + 6);
                    cam |= 1 << (4 - l);
                }
                camToi = x + (dd + 20) * 16;
                xe1 = xe2;
                xe2 = het;
                if ((cam >> mo & 1) != 0) {
                    mo = mo == 0 ? 1 : 3;
                }
                x += gap;
                continue;
            }
            if (--nghiSau <= 0) {                                                   // quang tho: thuong
                nghiSau = 4 + ng(3);
                int l = lanMoi(mo, 2, cam);
                if (ng(100) < 55) {
                    dat(x, l, MUI_TEN);
                } else {
                    dat(x, l, BINH);
                    binh = x + 150 * 16;
                }
                mo = l;
                x += gap * 9 / 10;
                truoc = -1;
                continue;
            }
            int k = kieu(p, truoc, cam), xh = x, cu = mo;
            truoc = k;
            switch (k) {
                case 1: {                                                           // ngoan ngoeo: 2..3 hang mo so le
                    int n = 2 + ng(2);
                    for (int i = 0; i < n; i++) {
                        mo = lanMoi(mo, kMax, cam);
                        hang(x, mo, lap + 12, phanCao, cam);
                        x += i < n - 1 ? gap * 19 / 20 : 0;
                    }
                    break;
                }
                case 2: {                                                           // rao thap kin duong: phai nhay
                    mo = lanMoi(mo, kMax, cam);
                    int t = ng(2) == 0 ? RAO : GO, cao = p > 25 ? 1 + ng(p > 60 ? 3 : 2) : 0;
                    for (int l = 0; l < SO_LAN; l++) {
                        if ((cam >> l & 1) == 0) {
                            dat(x, l, l != mo && cao > 0 && ng(2) == 0 ? DA : t);
                        }
                    }
                    if (ng(100) < 45) {
                        dat(x - 4, mo, BINH_CAO);
                        binh = x + 130 * 16;
                    }
                    x += 5 * 16;
                    break;
                }
                case 3: {                                                           // bac thang cheo
                    boolean xuoi = mo >= 2;
                    int buoc = 9 * 16 + 40;
                    for (int i = 0; i < SO_LAN - 1; i++) {
                        int l = xuoi ? i : SO_LAN - 1 - i;
                        if ((cam >> l & 1) == 0) {
                            dat(x + i * buoc, l, nang(60));
                        }
                    }
                    mo = xuoi ? 4 : 0;
                    x += 3 * buoc;
                    break;
                }
                case 4: {                                                           // bai bun / vung nuoc
                    mo = lanMoi(mo, kMax, cam);
                    int d = 130 + ng(90);
                    for (int l = 0; l < SO_LAN; l++) {
                        if (l != mo && (cam >> l & 1) == 0 && ng(100) < 78) {
                            dat(x + ng(24), l, BUN, d, ng(256));
                        }
                    }
                    if (ng(100) < 40 + p / 3) {
                        dat(x + d / 2, mo, ng(2) == 0 ? RAO : NON);                 // lan kho co 1 vat thap: nhay hoac chiu bun
                    }
                    x += d;
                    break;
                }
                case 5: {                                                           // dau tron roi toi hang chan
                    dat(x, mo, DAU);
                    if (ng(2) == 0) {
                        int l = mo + (ng(2) == 0 ? 1 : -1);
                        if (l >= 0 && l < SO_LAN && (cam >> l & 1) == 0) {
                            dat(x + ng(30), l, DAU);
                        }
                    }
                    x += gap;
                    int l = mo;
                    mo = lanMoi(mo, kMax, cam);
                    hang(x, mo, lap, phanCao, cam);
                    if (l != mo) {
                        dat(x + 4, l, nang(70));
                    }
                    break;
                }
                case 6: {                                                           // mui ten tang toc, ngay sau la hang chan
                    int l = lanMoi(mo, 2, cam);
                    dat(x, l, MUI_TEN);
                    x += gap * 5 / 4 + 6 * 16;
                    mo = lanMoi(l, kMax, cam);
                    hang(x, mo, lap, phanCao, cam);
                    break;
                }
                case 7: {                                                           // vat chay ngang duong
                    dat(x + 40, 2, QUA, 0, ng(256) | (24 + ng(16) + p / 8) << 8);
                    x += 60;
                    break;
                }
                case 8: {                                                           // rai rac: khong kin, nhieu duong
                    int n = 3 + ng(3);
                    for (int i = 0; i < n; i++) {
                        int l = ng(SO_LAN);
                        if (l != mo && (cam >> l & 1) == 0) {
                            dat(x + i * 5 * 16 + ng(30), l, nang(phanCao));
                        }
                    }
                    x += (n - 1) * 5 * 16;
                    break;
                }
                default: {                                                          // 1 hang mo
                    mo = lanMoi(mo, kMax, cam);
                    hang(x, mo, lap, phanCao, cam);
                }
            }
            if (x > khien1 && k != 7) {
                dat(x + gap / 2, lanMoi(mo, 1, cam), KHIEN);
                khien1 = khien2;
                khien2 = het + 99999;
            } else if (x > binh) {                                                  // binh nitro: hay nam lech khoi loi di an toan
                int l = lanMoi(mo, ng(100) < 60 ? 2 : 1, cam);
                dat(x + gap / 2 + 8, l, BINH);
                binh = x + (170 + ng(60)) * 16;
            }
            x += gap;
        }
        for (int i = 0; i < 2; i++) {
            dat(het - (4 + 90 * i) * 16 / 4, 1 + ng(3), MUI_TEN);
        }
        gon();
    }

    /** kieu hang ke tiep theo chang duong, khong lap lai 2 lan lien */
    private int kieu(int p, int truoc, int cam) {
        for (int t = 0; t < 8; t++) {
            int r = ng(120), k;
            if (r < 34) {
                k = 0;
            } else if (r < 50) {
                k = 1;
            } else if (r < 64) {
                k = 2;
            } else if (r < 73) {
                k = 3;
            } else if (r < 84) {
                k = 4;
            } else if (r < 93) {
                k = 5;
            } else if (r < 101) {
                k = 6;
            } else if (r < 108) {
                k = 7;
            } else {
                k = 8;
            }
            if (k == truoc && k != 0) {
                continue;
            }
            if ((k == 1 || k == 5) && p < 8 || k == 3 && (p < 14 || cam != 0) || k == 7 && (p < 18 || cam != 0)) {
                continue;
            }
            return k;
        }
        return 0;
    }

    private void doanXe(int x16, int met, int l, int g) {
        int j = soDoan++;
        tA[j] = x16 * (M / 16);
        tG[j] = g * M;
        tB[j] = tA[j] + met / g * tG[j];
        tL[j] = l;
        tV[j] = (10 + ng(4)) * M / GIAY;
        tP[j] = ng(g) * M;
    }

    private void gon() {
        oX = cat(oX);
        oD = cat(oD);
        oL = cat(oL);
        oK = cat(oK);
        oP = cat(oP);
    }

    private int[] cat(int[] a) {
        int[] b = new int[soVat];
        System.arraycopy(a, 0, b, 0, soVat);
        return b;
    }
}
