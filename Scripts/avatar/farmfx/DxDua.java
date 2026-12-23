import java.io.DataInputStream;
import java.io.DataOutputStream;

/**
 * Dua Xe - 1 CUOC DUA o phia app. Xe minh chay NGAY tren may (khong doi mang) theo dong ho that; moi lenh kem so buoc gui len, may chu chay lai.
 * 3 luong cung goi: mang (tin), su kien cham (lai), vong lap / ve (tien) -> moi viec doi trang thai nam trong synchronized (this) va chi phu thuoc DONG HO:
 * goi tien(now) bao nhieu lan cung ra cung ket qua.
 */
final class DxDua {
    final int van, hat, met, vatCan, giayCho, nhatPt, nhiPt, dem, the;
    final int muc, soXe;
    /** gio may (ms) cua buoc 0 */
    long goc;
    final DxMoPhong duong;
    /** theo ghe ; null = khong dua */
    final DxXe[] xe = new DxXe[5];
    DxXe toi;
    /** vat da bi minh dung / an (theo so thu tu) : 0 chua, > 0: loai viec */
    final byte[] daMat;
    // ---- lenh da gui: de chay lai khi phai sua
    private static final int NHO = 256;
    private final int[] lT = new int[NHO], lM = new int[NHO], lH = new int[NHO];
    private int lN, daGui;
    private long guiLuc;
    // ---- ma trang thai tung buoc cua xe minh (dau buoc / sau lenh cuoi)
    private final int[] maD = new int[256], maC = new int[256], maT = new int[256];
    private int lech;
    int soSua;
    /** huong dang giu (tu phim / nut): -1, 0, 1 ; dang giu tien / lui (phim) ; can tron: ma lenh theo do nghieng luc nay, 0 = khong lai bang can */
    int giuTay, gaTay, tayCan;
    /** buoc cua lenh can gan nhat: doi do nghieng thua nhat 2 buoc 1 lenh (gat / dua ve giua thi an ngay) */
    private int canTick;
    /** may chu lan 279 tro len: hieu can tron va tien / lui (may chu cu: can tron thanh len / xuong theo lan) */
    final boolean moiLai;
    boolean dePaSom;
    long dePaLuc;
    /** buoc dua lon nhat may chu bao (de sua dong ho) */
    int buocMc;
    private int lechMin, lechDem, chamDem;
    /** luc nhan goi trang thai gan nhat (bao "mang yeu") */
    long nhanLuc;
    private long lechLuc;
    // ---- hieu ung
    static final int HU = 40;
    final int[] hK = new int[HU], hG = new int[HU], hY = new int[HU], hP = new int[HU];
    final long[] hX = new long[HU], hT = new long[HU];
    int hN;
    /** rung man hinh: luc bat dau, bien do (diem) */
    long rungLuc;
    int rungCo = 3;
    /** buoc dua cuoi cung (xe dau ve + thoi gian cho), 0 = chua biet */
    int hanMs;
    // ---- bao tin: "ten ve nhat!"
    String bao;
    long baoLuc;
    // ---- ket qua (goi 51): theo hang
    int kqN;
    int[] kqGhe, kqKieu, kqUs, kqMet, kqTien;
    long kqLuc;

    DxDua(DataInputStream d, int muc, int the) throws java.io.IOException {
        this.muc = muc;
        this.the = the;
        van = d.readUnsignedByte();
        hat = d.readInt();
        met = d.readShort();
        vatCan = d.readByte();
        dem = d.readByte();
        giayCho = d.readByte();
        nhatPt = d.readByte();
        nhiPt = d.readByte();
        soXe = d.readByte();
        duong = DxMoPhong.duong(hat, met, vatCan);
        daMat = new byte[duong.soVat];
        for (int i = 0; i < soXe; i++) {
            int g = d.readByte(), id = d.readInt();
            hn h = kx.h(id);
            DxXe x = new DxXe(duong, g, id, h != null && h == main.GameMidlet.i);
            if (h != null) {
                x.ten = h.x;
                x.mac = DxNguoi.chep(h);
                x.mat = h.S;
            } else {
                x.ten = "";
            }
            xe[g] = x;
            if (x.toi) {
                toi = x;
            }
        }
        moiLai = d.available() > 0 && d.readByte() > 0;
        for (int i = 0; i < 256; i++) {
            maT[i] = -1;
        }
        goc = System.currentTimeMillis() + dem * 1000L;
        guiLuc = goc - dem * 1000L;
    }

    /** buoc hien tai theo dong ho (am = dang dem nguoc) */
    int buoc(long nay) {
        long d = nay - goc;
        return (int) (d >= 0 ? d / DxMoPhong.MS : -((-d + DxMoPhong.MS - 1) / DxMoPhong.MS));
    }

    /** ms le trong buoc (0..19) */
    int le(long nay) {
        long d = nay - goc;
        return d < 0 ? 0 : (int) (d % DxMoPhong.MS);
    }

    // ------------------------------------------------------------------ lai

    /** nguoi choi bam (luong su kien): an ngay o buoc hien tai va gui len may chu luon */
    synchronized void lai(int lenh) {
        long nay = System.currentTimeMillis();
        if (toi == null || toi.roi || kqN > 0) {
            return;
        }
        if (lenh >= DxMoPhong.LUI && !moiLai) {
            return;
        }
        if (lenh == DxMoPhong.GIU_LEN) {
            giuTay = -1;
        } else if (lenh == DxMoPhong.GIU_XUONG) {
            giuTay = 1;
        } else if (lenh == DxMoPhong.NHA) {
            giuTay = 0;
        } else if (lenh >= DxMoPhong.LUI) {
            gaTay = lenh - DxMoPhong.THOI;
        }
        if (lenh <= DxMoPhong.NHA && tayCan != 0) {
            tayCan = 0;
        }
        if (nay < goc) {
            if (lenh == DxMoPhong.NITRO) {
                dePaSom = goc - nay <= 130;                 // bam som hon den xanh mot chut: tinh la dung luc
                dePaLuc = nay;
            }
            return;
        }
        tien(nay);
        if (toi.mp.veUs != 0) {
            return;
        }
        ap(lenh);
        gui(nay);
    }

    /** can tron vua nghieng khac di (luong su kien): ma = DxMoPhong.CAN + ... */
    synchronized void can(int ma) {
        if (!moiLai) {
            int y = (ma - DxMoPhong.CAN) % 17 - 8, g = y <= -3 ? -1 : y >= 3 ? 1 : 0;
            if (g != giuTay) {
                lai(g < 0 ? DxMoPhong.GIU_LEN : g > 0 ? DxMoPhong.GIU_XUONG : DxMoPhong.NHA);
            }
            return;
        }
        tayCan = ma;
        giuTay = gaTay = 0;
        long nay = System.currentTimeMillis();
        if (toi == null || toi.roi || kqN > 0 || nay < goc) {
            return;                                         // con dem nguoc: tien() ap o buoc 0
        }
        tien(nay);
        apCan(nay);
    }

    /** dua do nghieng cua can vao mo phong. Nghieng them / bot mot chut thi cach nhau 2 buoc ; gat, dao chieu, dua ve giua, tien / lui thi an ngay */
    private void apCan(long nay) {
        DxMoPhong m = toi.mp;
        int cu = m.maLai();
        if (tayCan == 0 || cu == tayCan || m.veUs != 0) {
            return;
        }
        if (cu >= DxMoPhong.CAN && m.tick - canTick < 2 && m.tick >= canTick) {
            int a = cu - DxMoPhong.CAN, c = tayCan - DxMoPhong.CAN, y0 = a % 17 - 8, y1 = c % 17 - 8, d = y1 - y0;
            if (a / 17 == c / 17 && (y0 < 0) == (y1 < 0) && (y0 > 0) == (y1 > 0) && DxMoPhong.laGat(y0) == DxMoPhong.laGat(y1) && d > -4 && d < 4) {
                return;                                     // de khung sau
            }
        }
        canTick = m.tick;
        ap(tayCan);
        if (nay - guiLuc >= 40 || nay < guiLuc) {
            gui(nay);                                       // it nhat 40 ms 1 goi: nhip sau gui chung
        }
    }

    private void ap(int lenh) {
        DxMoPhong m = toi.mp;
        m.lenh(lenh);
        lT[lN % NHO] = m.tick;
        lM[lN % NHO] = lenh;
        maC[m.tick & 255] = lH[lN % NHO] = m.ma();
        lN++;
    }

    /** chay moi thu toi luc nay */
    synchronized void tien(long nay) {
        int t = buoc(nay);
        if (t < 0) {
            return;
        }
        if (toi != null) {
            DxMoPhong m = toi.mp;
            if (m.tick == 0 && maT[0] != 0) {
                ghiMa(m);
                if (dePaSom) {
                    ap(DxMoPhong.NITRO);
                }
                if (giuTay != 0) {
                    ap(giuTay < 0 ? DxMoPhong.GIU_LEN : DxMoPhong.GIU_XUONG);
                }
                if (gaTay != 0) {
                    ap(DxMoPhong.THOI + gaTay);
                }
            }
            int n = 0;
            while (m.tick < t && n++ < 1500) {
                m.buoc();
                ghiMa(m);
                if (m.evN != toi.evXem) {
                    xemViec(toi);
                }
            }
            if (tayCan != 0) {
                apCan(nay);
            }
        }
        for (int g = 0; g < 5; g++) {
            DxXe x = xe[g];
            if (x == null || x.toi) {
                continue;
            }
            if (x.roi) {
                int n = 0;
                while (x.mp.tick < t && n++ < 200) {
                    x.mp.tick++;
                    x.mp.v -= x.mp.v / 40 + 40;
                    if (x.mp.v < 0) {
                        x.mp.v = 0;
                    }
                    x.mp.x += x.mp.v;
                }
                continue;
            }
            x.doan(t - DxXe.TRE);
            if (x.mp.evN != x.evXem) {
                xemViec(x);
            }
        }
    }

    private void ghiMa(DxMoPhong m) {
        int o = m.tick & 255, k = m.ma();
        maT[o] = m.tick;
        maD[o] = k;
        maC[o] = k;
    }

    // ------------------------------------------------------------------ gui len

    /** nhip tim: khong bam gi cung bao "da chay toi buoc T" */
    synchronized void nhipTim(long nay) {
        if (toi == null || toi.roi || kqN > 0 || nay < goc) {
            return;
        }
        if (nay - guiLuc >= (lN > daGui ? 40 : 170) || nay < guiLuc) {
            tien(nay);
            gui(nay);
        }
    }

    private void gui(long nay) {
        guiLuc = nay;
        int n = lN - daGui;
        if (n > 30) {
            n = 30;
        }
        jr m = VeBan.moi(1);
        try {
            DataOutputStream o = m.c();
            o.writeByte(van);
            o.writeShort(toi.mp.tick);
            o.writeByte(n);
            for (int i = 0; i < n; i++) {
                int k = (daGui + i) % NHO;
                o.writeShort(lT[k]);
                o.writeByte(lM[k]);
            }
        } catch (Throwable e) {
        }
        daGui += n;
        VeBan.gui(m);
    }

    /** vua nhan goi 20: bao lai ngay de may chu do do tre */
    void baoNhan() {
        jr m = VeBan.moi(0);
        try {
            m.c().writeByte(van);
        } catch (Throwable e) {
        }
        VeBan.gui(m);
    }

    // ------------------------------------------------------------------ nhan ve (luong mang)

    synchronized void trangThai(DataInputStream d) throws java.io.IOException {
        long nay = System.currentTimeMillis();
        int s = d.readShort(), n = d.readByte();
        if (s < 0 || s > 13000 || n < 0 || n > 5) {
            return;                                     // khong the la goi that (gioi han 4 phut = 12.000 buoc)
        }
        nhanLuc = nay;
        if (s > buocMc) {
            buocMc = s;
        }
        // Dong ho may bi chinh giua chung (hiem). Goi den TRE (mang nghen, vua cam lai day) cung lam t - s lon, nen chi tin do lech NHO NHAT trong 3 giay
        int t = buoc(nay), k = t - s;
        chamDem = k < -110 ? chamDem + 1 : 0;
        if (chamDem >= 3) {                             // cham hon may chu qua xa (3 goi lien): lenh nao cung bi bo -> duoi theo ngay
            goc += (long) (k + 10) * DxMoPhong.MS;
            t = buoc(nay);
            lechDem = chamDem = 0;
        }
        if (lechDem == 0) {
            lechMin = k;
            lechLuc = nay;
        }
        lechDem++;
        lechMin = k < lechMin ? k : lechMin;
        if (nay - lechLuc > 3000 && lechDem > 12) {
            if (lechMin > 60) {                         // suot 3 giay deu di truoc may chu hon 1,2 giay: dong ho may vua nhay toi
                goc += (long) (lechMin - 5) * DxMoPhong.MS;
            }
            lechDem = 0;
        }
        tien(nay);
        int le = le(nay);
        t = buoc(nay);
        DxMoPhong[] moi = new DxMoPhong[n];
        int[] ghe = new int[n];
        for (int i = 0; i < n; i++) {
            ghe[i] = d.readUnsignedByte();
            moi[i] = new DxMoPhong(duong, 0);
            moi[i].doc(d);
        }
        for (int i = 0; i < n && moiLai; i++) {
            moi[i].docThem(d);
        }
        for (int i = 0; i < n; i++) {
            int g = ghe[i];
            boolean roi = (g & 128) != 0;
            g &= 127;
            DxXe x = g < 5 ? xe[g] : null;
            DxMoPhong q = moi[i];
            if (x == null || q.tick > s + 20 || q.x < 0) {
                continue;
            }
            if (x.toi) {
                if (nay >= goc) {                       // con dem nguoc (goi 20 toi muon hon cac goi sau): chua co gi de so
                    kiem(q, le, nay);
                }
                continue;
            }
            if (roi || x.roi) {
                continue;
            }
            if (x.coThat && q.tick <= x.that.tick) {
                continue;
            }
            x.nho(t, le, nay);
            boolean dau = !x.coThat;
            viecXa(x, q);
            x.that.chep(q);
            x.coThat = true;
            x.mp.chep(q);
            x.doan(t - DxXe.TRE);
            if (dau) {
                x.evXem = x.mp.evN;
            }
            x.noi(t, le, nay);
        }
    }

    /** so trang thai that cua xe minh voi so da ghi o buoc do ; lech 2 lan lien thi sua */
    private void kiem(DxMoPhong q, int le, long nay) {
        int o = q.tick & 255;
        if (q.tick > toi.mp.tick) {
            if (q.tick > toi.mp.tick + 10) {
                lech++;
            }
        } else if (maT[o] == q.tick) {
            int k = q.ma();
            boolean khop = k == maD[o] || k == maC[o];
            for (int i = lN - 1; !khop && i >= 0 && i > lN - NHO && lT[i % NHO] >= q.tick; i--) {      // 2 lenh cung 1 buoc di 2 goi: may chu moi nhan goi dau
                khop = lT[i % NHO] == q.tick && lH[i % NHO] == k;
            }
            lech = khop ? 0 : lech + 1;
        } else {
            lech++;                             // qua cu (im lang > 5 giay)
        }
        if (lech < 2) {
            return;
        }
        lech = 0;
        soSua++;
        // sua: lay trang thai that, chay lai cac lenh sau buoc do
        int gio = buoc(nay);
        toi.nho(gio, le, nay);
        DxMoPhong m = toi.mp;
        int t = m.tick < q.tick ? q.tick : m.tick;
        t = t > gio + 5 ? gio < q.tick ? q.tick : gio : t;       // dong ho vua duoc chinh lui: khong giu xe o tuong lai
        m.chep(q);
        ghiMa(m);
        int i = lN - NHO < 0 ? 0 : lN - NHO;
        while (i < lN && lT[i % NHO] <= q.tick) {
            i++;
        }
        while (m.tick < t) {
            while (i < lN && lT[i % NHO] <= m.tick) {
                if (lT[i % NHO] == m.tick) {
                    m.lenh(lM[i % NHO]);
                    maC[m.tick & 255] = m.ma();
                }
                i++;
            }
            m.buoc();
            ghiMa(m);
        }
        while (i < lN) {
            if (lT[i % NHO] == m.tick) {
                m.lenh(lM[i % NHO]);
                maC[m.tick & 255] = m.ma();
            }
            i++;
        }
        toi.evXem = m.evN;                      // khong phat lai hieu ung
        toi.noi(gio, le, nay);
        if (m.veUs != 0) {
            return;
        }
        if (tayCan != 0) {                      // lenh bi bo tren duong: noi lai theo can / ngon tay dang giu
            if (m.maLai() != tayCan) {
                ap(tayCan);
                gui(nay);
            }
            return;
        }
        if (m.giu != giuTay || m.can) {
            ap(giuTay == 0 ? DxMoPhong.NHA : giuTay < 0 ? DxMoPhong.GIU_LEN : DxMoPhong.GIU_XUONG);
            gui(nay);
        }
        if (m.ga != gaTay && moiLai) {
            ap(DxMoPhong.THOI + gaTay);
            gui(nay);
        }
    }

    /** nguoi khac vua dung vat / choang (doan khong biet truoc): hieu ung cho xe ho */
    private void viecXa(DxXe x, DxMoPhong q) {
        if (!x.coThat) {
            return;
        }
        if (q.choang > 0 && x.that.choang == 0) {
            hieu(q.choang > 26 ? DxMoPhong.V_CAO : DxMoPhong.V_THAP, x, -1, System.currentTimeMillis());
            x.vui = 109;
            x.vuiToi = System.currentTimeMillis() + 1300;
        } else if (q.khien == 0 && x.that.khien == 1) {
            hieu(DxMoPhong.V_DO, x, -1, System.currentTimeMillis());
        }
    }

    void veDich(DataInputStream d) throws java.io.IOException {
        int g = d.readByte(), h = d.readByte(), us = d.readInt();
        DxXe x = g >= 0 && g < 5 ? xe[g] : null;
        if (x == null) {
            return;
        }
        x.hang = h;
        x.veUs = us;
        int han = us / 1000 + giayCho * 1000;
        hanMs = hanMs == 0 || han < hanMs ? han : hanMs;
        String[] th = {"nh\u1ea5t", "nh\u00ec", "ba", "t\u01b0", "n\u0103m"};
        bao = (x.toi ? "B\u1ea1n" : x.ten) + " v\u1ec1 " + (h >= 1 && h <= 5 ? th[h - 1] : "\u0111\u00edch") + "!";
        baoLuc = System.currentTimeMillis();
        x.vui = h == 1 ? 10 : 6;
        x.vuiToi = baoLuc + 6000;
    }

    void roiCuoc(DataInputStream d) throws java.io.IOException {
        int g = d.readByte();
        DxXe x = g >= 0 && g < 5 ? xe[g] : null;
        if (x == null || x.roi) {
            return;
        }
        x.roi = true;
        x.roiLuc = System.currentTimeMillis();
        bao = x.ten + " b\u1ecf cu\u1ed9c";
        baoLuc = x.roiLuc;
    }

    void ketQua(DataInputStream d) throws java.io.IOException {
        if (d.readUnsignedByte() != van) {
            return;
        }
        int n = d.readByte();
        int[] g = new int[n], k = new int[n], us = new int[n], m = new int[n], t = new int[n];
        for (int i = 0; i < n; i++) {
            g[i] = d.readByte();
            if (n > 5 || g[i] < 0 || g[i] > 4 || xe[g[i]] == null) {
                return;
            }
            d.readInt();
            int h = d.readByte();
            k[i] = d.readByte();
            us[i] = d.readInt();
            m[i] = d.readShort();
            t[i] = d.readInt();
            DxXe x = xe[g[i]];
            x.hang = h;
            x.vui = i == 0 ? 10 : i == 1 ? 6 : i == n - 1 ? 9 : 5;
            x.vuiToi = Long.MAX_VALUE;
        }
        kqGhe = g;
        kqKieu = k;
        kqUs = us;
        kqMet = m;
        kqTien = t;
        kqLuc = System.currentTimeMillis();
        kqN = n;
    }

    // ------------------------------------------------------------------ viec -> hieu ung

    private void xemViec(DxXe x) {
        DxMoPhong m = x.mp;
        if (m.evN - x.evXem > 8) {
            x.evXem = m.evN - 8;
        }
        while (x.evXem < m.evN) {
            int o = x.evXem++ & 7, k = m.evK[o], i = m.evI[o];
            long luc = goc + (long) m.evT[o] * DxMoPhong.MS;
            if (x.toi && i >= 0 && i < daMat.length && k != DxMoPhong.V_BUN && k != DxMoPhong.V_DAU && k != DxMoPhong.V_DAY_) {
                daMat[i] = (byte) k;
            }
            hieu(k, x, i, luc);
            if (x.toi && (k == DxMoPhong.V_THAP || k == DxMoPhong.V_CAO || k == DxMoPhong.V_NHE)) {
                rungLuc = luc;
                rungCo = k == DxMoPhong.V_CAO ? 5 : k == DxMoPhong.V_THAP ? 4 : 1;
            }
            if (k == DxMoPhong.V_THAP || k == DxMoPhong.V_CAO) {
                x.vui = 109;
                x.vuiToi = luc + 1200;
            } else if (k == DxMoPhong.V_NITRO_ || k == DxMoPhong.V_DE_PA || k == DxMoPhong.V_DAY_) {
                x.vui = 10;
                x.vuiToi = luc + 900;
            }
        }
    }

    /** ghi 1 hieu ung: loai, xe, cho xay ra, luc bat dau ; vat = so thu tu vat (-1 khong co) */
    void hieu(int k, DxXe x, int vat, long luc) {
        int o = hN % HU;
        hK[o] = k;
        hG[o] = x.ghe;
        hX[o] = x.mp.x;
        hY[o] = x.mp.y;
        hP[o] = vat;
        hT[o] = luc;
        hN++;
    }

    /** hang tam thoi cua minh theo quang duong dang hien (da ve dich: hang that) */
    synchronized int hangToi(long nay) {
        if (toi == null) {
            return 1;
        }
        if (toi.hang > 0) {
            return toi.hang;
        }
        int h = 1, le = le(nay), t = buoc(nay);
        for (int g = 0; g < 5; g++) {
            DxXe x = xe[g];
            int ve = x == null ? 0 : x.mp.veUs != 0 ? x.mp.veUs : x.veUs;
            if (x == null || x.toi || x.roi && ve == 0) {               // bo cuoc giua duong thi thoi ; ve dich roi moi roi ban thi van dung truoc
                continue;
            }
            if (toi.mp.veUs != 0 ? ve != 0 && ve < toi.mp.veUs : ve != 0 || x.hienX(t, le, nay) > toi.hienX(t, le, nay)) {
                h++;
            }
        }
        return h;
    }
}
