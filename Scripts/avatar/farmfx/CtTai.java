import java.io.DataInputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Chien Truong Sinh Ton, app ban 75: canh ve bang GPU (runtime/g3app.c). Goi ban do ~34 MB may chu gui 1 lan (kenh 119, lenh con 114, tung khoi 48 KB nen rieng),
 * luu trong may, dut giua chung lan sau tai tiep. May khong co OpenGL ES 3, may chu khong co goi, nap hong: ve kieu cu nhu ban 74.
 * Ban 78 (quan tri 28/12: "admin up do hoa len web, nguoi choi vao sanh tu tai, khoi up lai app"): may chu doi goi thi app xin bang ma tung khoi (lenh con 2), khoi nao giong goi dang co thi chep lai,
 * chi tai phan khac. Goi moi con co the mang tep thay cho hinh / luoi / tieng trong app (runtime/g3app.c). Tai khong duoc thi choi bang goi cu.
 */
final class CtTai {
    static final int LENH = 114;
    private static final int MA = 0x43543344, KHOI = 49152;
    private static final int HOI = 0, TAI = 1, NAP = 2, XONG = 3, SO = 4, CU = -1;
    /** may nay ve bang GPU duoc khong: 0 chua hoi, 1 duoc, 2 khong ; nap hong 1 lan thi thoi toi luc mo lai app */
    private static int gpu;
    private int buoc = HOI;
    private long hoiT = -99999, vaoT, dauT, tocT;
    private int ma, co, so, nen, cua = 16;
    private int[] can;                                              // so thu tu cac khoi con thieu
    private long[] xinT;                                            // khoi thu i xin luc nao (0 = chua, -1 = da ve toi)
    private int canKe, conThieu, dangXin, nhan, nhanTruoc, tran = 3;
    private float toc;                                              // byte / giay
    /** goi vua nhan (luong mang) cho luong ve ghi vao may */
    private final Vector ve = new Vector();
    private int phan, loi, treo;
    private long coT;                                               // luc nhan khoi gan nhat
    private boolean goiCu;
    /** may chu doi goi do hoa: maCu = goi dang co trong may (0 = khong), bang ma khoi goi moi, da so toi khoi nao */
    private int maCu, soKe, thieu0;
    private boolean daSo;
    private int[] dauM, bang;
    private long soT;
    /** goi co mang tep rieng (dung xong thi nap lai ban do va tieng) */
    private int coTep;
    private static boolean tepTruoc;
    /** chu bao loi (het cho trong) */
    String bao;
    private long baoT;

    private static int lenh(Graphics g, int[] a) {
        g.drawRGB(a, MA, 0, 0, 0, 1, 1, false);
        return a[0];
    }

    /** may nay ve canh bang GPU duoc khong */
    static boolean duoc(Graphics g) {
        if (gpu == 0) {
            int[] a = new int[8];
            a[0] = 5;
            gpu = lenh(g, a) == 1 ? 1 : 2;
        }
        return gpu == 1;
    }

    /** dang ve bang GPU (da nap xong) */
    boolean xong() {
        return buoc == XONG;
    }

    /** thoi, ve kieu cu */
    boolean cu() {
        return buoc == CU;
    }

    /** luong mang: tin 114 tu may chu */
    void tin(DataInputStream d) throws java.io.IOException {
        int k = d.readByte();
        if (k == 0) {                                               // ma goi, co that, so khoi, tong byte nen, cua so xin toi da
            int m = d.readInt(), c = d.readInt(), s = d.readUnsignedShort(), n = d.readInt(), w = d.readByte();
            ve.addElement(new int[]{m, c, s, n, w});
        } else if (k == 1) {                                        // 1 khoi
            int m = d.readInt(), i = d.readUnsignedShort(), that = d.readUnsignedShort(), n = d.available();
            byte[] b = new byte[n];
            d.readFully(b);
            int[] a = new int[7 + (n + 3) / 4];
            a[0] = 7;
            a[1] = i;
            a[4] = m;
            a[5] = n;
            a[6] = that;
            for (int j = 0; j < n; j++) {
                a[7 + (j >> 2)] |= (b[j] & 255) << (j & 3) * 8;
            }
            ve.addElement(a);
        } else if (k == 2) {                                        // ma tung khoi cua goi dang dung
            int m = d.readInt(), n = d.readUnsignedShort();
            int[] a = new int[6 + n];
            a[0] = 12;
            a[2] = m;
            a[3] = n;
            for (int i = 0; i < n; i++) {
                a[6 + i] = d.readInt();
            }
            ve.addElement(a);
        }
    }

    /** moi khung 1 lan o luong ve. Tra true = xong buoc nay (xong() hoac cu()) */
    boolean nhip(Graphics g, long nay) {
        if (vaoT == 0) {
            vaoT = nay;
        }
        if (buoc == XONG || buoc == CU) {
            return bao == null || nay - baoT > 2600;
        }
        if (buoc == HOI) {
            if (!duoc(g)) {
                buoc = CU;
                return true;
            }
            if (nay - vaoT > 9000) {                                // may chu cu, khong biet lenh nay
                thoi();
                return buoc == CU;
            }
            if (nay - hoiT > 2500) {
                hoiT = nay;
                CtGame.gui(LENH, new byte[]{0});
            }
        }
        int han = 0;
        while (ve.size() > 0 && han++ < 10) {
            int[] a = (int[]) ve.elementAt(0);
            ve.removeElementAt(0);
            if (a.length == 5) {
                if (buoc == HOI || (buoc == TAI || buoc == SO) && a[0] != ma) {      // dang tai do ma quan tri vua doi goi khac: tai goi moi luon
                    daSo &= a[0] == ma;
                    dau(g, a, nay);
                }
            } else if (a[0] == 12) {
                if (buoc == SO && a[2] == ma && a[3] == so) {
                    a[4] = co;
                    bang = a;
                    soKe = 0;
                }
            } else if (buoc == TAI) {
                khoi(g, a, nay);
            }
        }
        if (buoc == SO) {
            so(g, nay);
        }
        if (buoc == TAI) {
            KhoAnh.nhip(nay, false);
            xin(nay);
        } else if (buoc == NAP) {
            nap(g);
        }
        return buoc == XONG || buoc == CU && bao == null;
    }

    /** khong tai duoc nua: co goi cu trong may thi choi bang goi cu, khong thi ve kieu cu */
    private void thoi() {
        if (maCu != 0) {
            ma = maCu;
            maCu = 0;
            buoc = NAP;
        } else {
            buoc = CU;
        }
    }

    /** chep cac khoi khong doi tu goi cu sang, xong thi hoi lai con thieu khoi nao de tai */
    private void so(Graphics g, long nay) {
        if (bang == null) {
            if (nay - soT > 5000) {                                 // may chu khong tra bang: tai ca goi
                daSo = true;
                dau(g, dauM, nay);
            }
            return;
        }
        bang[0] = 12;
        bang[1] = 1;
        bang[3] = so;                                               // may ve ghi de o nay
        bang[5] = soKe;
        int r = lenh(g, bang);
        if (r < 0 || r >= so) {
            bang = null;
            daSo = true;
            dau(g, dauM, nay);
        } else {
            soKe = r;
        }
    }

    private void dau(Graphics g, int[] t, long nay) {
        dauM = t;
        ma = t[0];
        co = t[1];
        so = t[2];
        nen = t[3];
        cua = Math.max(2, Math.min(40, t[4]));
        if (ma == 0 || so <= 0) {
            buoc = CU;
            return;
        }
        int[] q = new int[6];
        q[0] = 12;
        q[2] = ma;
        maCu = lenh(g, q) == 1 ? q[1] : 0;
        int[] a = new int[5 + (so + 31) / 32];
        a[0] = 5;
        a[2] = ma;
        a[3] = so;
        a[4] = co;
        if (lenh(g, a) != 1) {
            buoc = CU;
            return;
        }
        if (a[1] == ma) {
            maCu = 0;
            coTep = a[2];
            buoc = NAP;
            return;
        }
        if (t[4] <= 0) {                                            // may chu dang tat phan tai ban do
            thoi();
            return;
        }
        if (a[2] < 0) {
            het(nay);
            return;
        }
        can = new int[so];
        xinT = new long[so];
        conThieu = 0;
        for (int i = 0; i < so; i++) {
            if ((a[4 + (i >> 5)] >>> (i & 31) & 1) == 0) {
                can[conThieu++] = i;
            } else {
                xinT[i] = -1;
            }
        }
        phan = thieu0 = conThieu;
        canKe = 0;
        if (maCu != 0 && !daSo && conThieu * 4 > so * 3) {          // co goi cu, goi moi chua co may: so tung khoi truoc
            bang = null;
            soKe = 0;
            soT = nay;
            buoc = SO;
            CtGame.gui(LENH, new byte[]{2});
            return;
        }
        buoc = TAI;
        dauT = tocT = coT = nay;
        dangXin = 0;
    }

    /** da co ban do: lan dau thi tai not hinh nhan vat (KhoAnh) roi moi vao sanh ; tra true = xong, khong can, hoac nguoi choi bam Vao luon (phan con lai tai tiep o sanh) */
    private boolean boHinh, dangHinh;
    private long hinhT;
    private final int[] rVao = {-1, 0, 0, 0};

    boolean hinh(long nay) {
        if (boHinh) {
            return true;
        }
        KhoAnh.nhip(nay, true);
        if (hinhT == 0) {
            hinhT = nay;
        }
        int p = KhoAnh.phan();
        if (p < 0 || !KhoAnh.nhieu() || p == 0 && nay - hinhT > 8000) {
            boHinh = true;
            dangHinh = false;
            return true;
        }
        dangHinh = true;
        return false;
    }

    /** cham vao nut Vao luon */
    boolean cham(int x, int y) {
        if (dangHinh && rVao[0] >= 0 && x >= rVao[0] - 6 && x < rVao[0] + rVao[2] + 6 && y >= rVao[1] - 6 && y < rVao[1] + rVao[3] + 6) {
            boHinh = true;
            dangHinh = false;
            return true;
        }
        return false;
    }

    /** het cho trong: bao roi choi kieu cu */
    private void het(long nay) {
        bao = "Máy hết chỗ trống, cần thêm " + (co / 1048576 + 5) + " MB";
        baoT = nay;
        thoi();
    }

    private void khoi(Graphics g, int[] a, long nay) {
        int i = a[1], n = a[5];
        if (a[4] != ma || i >= so || xinT[i] < 0) {
            return;
        }
        a[2] = so;
        a[3] = co;
        int r = lenh(g, a);
        nhan += n;
        coT = nay;
        treo = 0;
        if (xinT[i] > 0) {
            dangXin--;
        }
        if (r < 0) {
            xinT[i] = 0;
            canKe = 0;                                              // xin lai khoi nay
            if (r == -1) {
                het(nay);
            } else if (++loi > 40) {
                thoi();
            }
            return;
        }
        xinT[i] = -1;
        phan--;
        if (r == 2) {
            buoc = HOI;
            dau(g, dauM, nay);                                      // goi da nam trong may: doc muc luc roi dung
        } else if (phan <= 0) {                                     // du khoi ma goi khong dung ma kiem tra: tai lai tu dau
            if (++loi > 41) {
                thoi();
                return;
            }
            buoc = HOI;
            daSo = true;
            loi += 20;
            hoiT = -99999;
            vaoT = nay;
        }
    }

    /** xin them khoi: so khoi dang xin vua bang ~1 giay duong truyen, khoi lam nghen cac tin khac cua game */
    private void xin(long nay) {
        if (nay - coT > 40000) {                                    // 40 giay khong ve khoi nao: hoi lai tu dau (giu phan da tai), 2 lan van khong co thi ve kieu cu
            if (++treo > 2) {
                thoi();
            } else {
                buoc = HOI;
                hoiT = -99999;
                vaoT = nay;
            }
            return;
        }
        if (nay - tocT >= 500) {
            float v = (nhan - nhanTruoc) * 1000f / (nay - tocT);
            toc = toc == 0 ? v : toc * .6f + v * .4f;
            tocT = nay;
            nhanTruoc = nhan;
            int m = (int) (toc * 1.1f * so / Math.max(1, nen)) + 2;
            tran = Math.max(3, Math.min(cua, Math.min(m, tran + 3)));
            for (int j = 0; j < so; j++) {                          // khoi di lac: xin lai
                if (xinT[j] > 0 && nay - xinT[j] > 15000) {
                    xinT[j] = 0;
                    dangXin--;
                    canKe = 0;
                }
            }
        }
        if (dangXin * 4 > tran * 3) {
            return;
        }
        int n = 0;
        byte[] b = new byte[2 + 2 * 40];
        b[0] = 1;
        while (canKe < conThieu && dangXin < tran && n < 40) {
            int i = can[canKe++];
            if (xinT[i] != 0) {
                continue;
            }
            xinT[i] = nay;
            dangXin++;
            b[2 + n * 2] = (byte) (i >> 8);
            b[3 + n * 2] = (byte) i;
            n++;
        }
        if (n > 0) {
            b[1] = (byte) n;
            byte[] c = new byte[2 + 2 * n];
            System.arraycopy(b, 0, c, 0, c.length);
            CtGame.gui(LENH, c);
        }
    }

    private int napP;

    private void nap(Graphics g) {
        int[] a = new int[8];
        a[0] = 6;
        a[1] = ma;
        int r = lenh(g, a);
        if (r >= 995 && r < 1000 && !goiCu) {                       // may ve con can do cao dat, boss, sung, hinh hieu ung trong goi cua app
            goiCu = CtVe3.nap(g, "/ct/canh.bin") && CtVe3.nap(g, "/ct/nv.bin");
            if (!goiCu) {
                r = -1;
            }
        }
        if (r < 0) {
            gpu = 2;
            a[0] = 4;
            lenh(g, a);
            buoc = CU;
        } else if (r >= 1000) {
            buoc = XONG;
            if (coTep > 0 || tepTruoc) {                            // goi truoc co tep rieng ma goi nay khong: cung phai nap lai de ve hinh san trong app
                CtGame.napLai();
            }
            tepTruoc = coTep > 0;
        } else {
            napP = r;
        }
    }

    // ------------------------------------------------------------------ man tai

    private static Image nenA;
    private static boolean nenD, nenHong;

    /** hinh nen cua man vao: canh chien truong, phu kin man, cat bot hai mep */
    static void nen(Graphics g, int w, int h) {
        boolean doc = h > w;
        if ((nenA == null || nenD != doc) && !nenHong) {
            try {
                nenD = doc;
                nenA = Image.createImage(doc ? "/ct/taid.png" : "/ct/tai.png");
            } catch (Throwable e) {
                nenA = null;
                nenHong = true;
            }
        }
        g.setColor(0x101820);
        g.fillRect(0, 0, w, h);
        if (nenA != null) {
            int a = nenA.getWidth(), b = nenA.getHeight();
            g.drawImage(nenA, (w - a) / 2, h > b ? 0 : (h - b) / 2, 0);
        }
    }

    static void don() {
        nenA = null;
    }

    private static String mb(long b) {
        int v = (int) (b * 10 / 1048576);
        return v / 10 + "," + v % 10;
    }

    /** thanh tien do o day man */
    void ve(Graphics g, int w, int h, long nay) {
        int bw = Math.min(360, w - 36), x = (w - bw) / 2, y = h - (h < 260 ? 34 : 52), p = 0;
        String s = "Đang vào chiến trường...", c = "";
        rVao[0] = -1;
        if (bao != null) {
            s = bao;
        } else if (dangHinh) {
            p = Math.max(0, KhoAnh.phan());
            s = "Đang tải hình nhân vật " + p / 10 + "%";
            c = p > 0 ? KhoAnh.chu() : "";
            if (nay - hinhT > 1500) {
                rVao[2] = 104;
                rVao[3] = 30;
                rVao[0] = (w - rVao[2]) / 2;
                rVao[1] = y - 66;
                CtHud.nutChu(g, rVao, rVao[0], rVao[1], rVao[2], rVao[3], "Vào luôn", false, false);
            }
        } else if (buoc == SO) {
            p = soKe * 1000 / Math.max(1, so);
            s = "Có đồ họa mới, đang kiểm tra...";
        } else if (buoc == TAI && maCu != 0) {
            p = (thieu0 - phan) * 1000 / Math.max(1, thieu0);
            s = "Đang tải cập nhật đồ họa " + p / 10 + "%";
            long ca = (long) nen * thieu0 / so, da = (long) nen * (thieu0 - phan) / so;
            c = ca < 1048576 ? da / 1024 + " / " + (ca + 1023) / 1024 + " KB" : mb(da) + " / " + mb(ca) + " MB";
        } else if (buoc == TAI) {
            p = (so - phan) * 1000 / so;
            s = "Đang tải bản đồ " + p / 10 + "%";
            c = mb((long) nen * (so - phan) / so) + " / " + mb(nen) + " MB";
        } else if (buoc == NAP || buoc == XONG) {
            p = buoc == XONG ? 1000 : napP;
            s = "Đang dựng bản đồ " + p / 10 + "%";
        }
        CtHinh.mo(g, x - 10, y - 24, bw + 20, 42, 0xA0101820);
        CtHinh.chu(g, s, x, y - 19, 0, 0);
        if (c.length() > 0 && bw > 220) {
            CtHinh.chu(g, c, x + bw, y - 19, 1, 0);
        }
        g.setColor(0x26313A);
        g.fillRect(x, y, bw, 8);
        if (buoc == HOI || (buoc == TAI || dangHinh) && p == 0) {                 // chua co so lieu: vach chay qua lai
            int q = (int) (nay / 5 % (bw + 80)) - 80, a = Math.max(0, q), e = Math.min(bw, q + 80);
            g.setColor(0xFFB23E);
            g.fillRect(x + a, y, e - a, 8);
        } else {
            g.setColor(0xFFB23E);
            g.fillRect(x, y, bw * p / 1000, 8);
            g.setColor(0xFFD98A);
            g.fillRect(x, y, bw * p / 1000, 2);
        }
    }

    boolean dangTai() {
        return buoc == TAI;
    }
}
