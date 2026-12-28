import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.util.Vector;

/**
 * Chien Truong Sinh Ton - 1 TRAN o phia app: danh sach nguoi, boss, bo, hieu ung ; minh di chuyen, ngam, ban ngay tren may (khong doi mang), may chu kiem va
 * quyet dinh trung dan. Luong mang goi tin(), luong ve goi buoc() roi doc: ca hai deu synchronized (this).
 */
final class CtTran {
    static final int T_THUONG = 0, T_LAN = 1, T_CHET = 2, T_DU = 3, T_GUC = 4, B_DAP = 10, B_NEM = 11, B_DAM = 12, B_PHUN = 13, BOSS0 = 40;
    /** "sung" so 4 = tay khong (dam) */
    static final int DAM = 4;
    static final float[] CAO = {4.2f, 4.4f, 4.6f, 2.8f, 4.8f, 3.5f}, TO = {1.3f, 1.2f, 1.7f, 2.0f, 1.6f, 2.4f}, TAM = {70, 120, 80, 27, 2.3f};
    /** khu cho (bai co lang bien): tam x z, ban kinh - trung DaoBoss.CHO_X.. ; cuu dong doi trong tam nay ; thay sung tren ban do nho */
    static final float CHO_X = 298, CHO_Z = 585, CHO_R = 26, TAM_CUU = 2.5f, TAM_DOI = 2.4f, THAY_SUNG = 45;
    static final String[] TEN_BOSS = {"Xác ướp khổng lồ", "Vua xương", "Người đá", "Nhện chúa", "Rô-bốt chiến", "Rồng lửa"};
    static final String[] TEN_SUNG = {"Bong bóng", "Laser", "Sấm sét", "Rồng lửa"}, TEN_CHIEU = {"Mưa bong bóng", "Pháo laser", "Lôi thần giáng", "Rồng lửa thiêu"};
    static final String[] KHU = {"Núi Lửa", "Núi Đá", "Căn Cứ Bỏ Hoang", "Sa Mạc Cổ", "Rừng Già", "Nghĩa Địa", "Làng Biển"};
    static final int[][] KHU_O = {{470, 150, 84}, {170, 165, 86}, {434, 440, 74}, {140, 455, 84}, {318, 300, 84}, {548, 318, 62}, {292, 560, 62}};

    final int so, toi, mauMax, chieuGiay, gucGiay, can;
    final int[] cap = new int[4], cd = new int[5];
    final CtNv[] ng;
    CtNv[] bo = new CtNv[0];
    final CtNv t;                       // minh
    /** doi 2 nguoi ; dang o khu cho: co bao nhieu nguoi, con bao nhieu giay, dem nguoc nhay du (0 = chua) */
    final boolean doi2;
    volatile boolean cho;
    int coNg, demNhay;
    private long choDen;
    long nhayLuc = -99999;
    final BanDo3D map;
    // ---- gio
    private long lech;
    /** goi vi tri toi dong deu khong (ms) ; dang noi suy lui bao nhieu ms (120 mang tot .. 300 mang chap chon) */
    private float runMang = 20, lui130 = 130;
    private boolean coLech;
    /** chet bao nhieu giay thi nhay du lai (quan tri chinh) */
    private int hoiGiay = 5;
    long nhanLuc;
    // ---- bo
    float bx = 320, bz = 320, br = 350, tx = 320, tz = 320, tr = 215;
    int pha, con, conDoi;
    boolean thu, cuoi, het;
    private long conDen;
    // ---- minh
    float x, y, z, vx, vy, vz, duY = 74, yaw, pitch, yawD, pitchD;
    /** can di: phai, toi (-1..1) ; ngon keo nhin (diem, cong don) ; dang bop co, dang ngam */
    float canX, canY;
    int keoX, keoY;
    boolean ban, ngam;
    /** app ban 75: nut Chay nhanh dang bat ; dang o tren khong (nhay, roi khoi mai) ; luc nhay, luc cham dat gan nhat */
    boolean nhanh, khong;
    /** ban 78: bam Chay nhanh luc khong day can = tu chay thang toi truoc (keo man hinh de doi huong) ; bam lai, day can, ngam, bi guc thi thoi */
    boolean tuChay;
    /** vua vao lai giua tran: cho anh chup dau tien moi biet minh dang dung tren noc hay duoi dat */
    private boolean choY;
    private long choYT;
    long nhayT = -99999, chamT = -99999;
    /** do cao cua chan so voi mat dung (may ve chon dang nhay) */
    float tren;
    /** 0..1: dang dung yen xoay may nhin quanh nguoi (nhin duoc mat): may lui vao giua, gan lai */
    private float quanh, than;
    /** hai khau dang mang (-1 = trong), dang cam khau nao ; sung = loai dang cam (4 = tay khong) */
    final int[] tay = {-1, -1};
    int cam, sung = DAM;
    final long[] banT = {-9999, -9999, -9999, -9999, -9999};
    // ---- sung nam tren dat
    int nS;
    int[] sId = new int[200];
    byte[] sL = new byte[200];
    float[] sGX = new float[200], sGY = new float[200], sGZ = new float[200];
    /** du 2 khau, dung canh 1 khau khac loai: vi tri trong sId, -1 = khong co */
    int sungDoi = -1;
    // ---- guc, cuu: dang giu nut Cuu ; ai dang cuu ai, tu luc nao, het bao nhieu ms (0 = khong)
    boolean giuCuu;
    int cuuAi = -1, cuuMs;
    long cuuT, dayT = -99999;
    /** luc duoc ban phat ke: dung chung cho 4 sung (doi sung khong ban nhanh hon, cung luat voi may chu) */
    private long banKe;
    long chieuT = -99999, lanT = -99999, chetT, hoiLuc, manhDen, dauT = -99999, trungDichT = -99999, haT = -99999, guiT, xacNhan;
    boolean haCrit;
    private float lanX, lanZ;
    /** nguoi ha minh, nguoi minh vua ha ; so nguoi / boss ha duoc */
    String biAi = "", vuaHa = "", haChu = "Hạ ";
    int ha, haBoss;
    float huongDau;                     // huong (goc the gioi) cua don vua trung minh
    // ---- may nhin
    float cx, cy, cz, cyaw, cpitch, cfov, wn, lui = 4.7f;
    /** goc ngam len / xuong (may nhin chi nguoc theo mot phan, tam ngam di len tren man: nhan vat luon o trong man) */
    float npitch;
    private float ycs, rung, rungLuc;
    /** dung suon doc: cui them bao nhieu, mo rong truong nhin bao nhieu (da lam muot) */
    private float docMem, moRong;
    float giat;
    // ---- dich trong tam ngam + diem ngam
    CtNv muc, mucGan;
    /** dich o trong tam ngam nhung nong sung bi vat can che */
    boolean chan;
    long mucGanT = -99999;
    float ngX, ngY, ngZ;
    boolean doc_;                       // man doc: truong nhin hep
    /** may Java (jar): nhin tu tren xuong, bac o tren ; mat = huong nguoi quay ve (3D: = yaw) */
    boolean phang;
    /** ban may Java: tam nhin thay tren man (met) - chi tu ngam dich dang nhin thay */
    float nhinX = 40, nhinTren = 40, nhinDuoi = 40;
    float mat;
    /** nguoi dang xem (khi bi loai) */
    int xem = -1;
    // ---- hieu ung, so bay, tin
    final CtHu[] hu = new CtHu[110];
    private int huK, hat = 7;
    static final int NS = 24;
    final float[] sX = new float[NS], sY = new float[NS], sZ = new float[NS];
    final int[] sV = new int[NS], sK = new int[NS], sPx = new int[NS], sPy = new int[NS];
    final long[] sT = new long[NS];
    private int sN;
    /** dong ha guc: chu trai, sung, chu phai, kieu (1 = co minh) */
    final String[] dT = new String[5], dP = new String[5];
    final int[] dS = new int[5], dK = new int[5];
    final long[] dL = new long[5];
    /** bang chu lon giua man */
    String tin = "", tin2 = "";
    int tinMau;
    long tinT = -99999, khuT = -99999;
    String khu = "";
    // ---- ket qua
    int[] kq;                           // hang, tong (nguoi / doi), ha, boss, dame, ms, xu, luong, top1, hangTong
    /** doi 2: ten + {ha, boss, dame} cua dong doi */
    String kqTen;
    int[] kqBan;
    long kqT;

    CtTran(DataInputStream d, BanDo3D map) throws java.io.IOException {
        this.map = map;
        long nay = System.currentTimeMillis();
        so = d.readInt();
        int co = d.readByte();
        cho = (co & 1) != 0;
        doi2 = (co & 2) != 0;
        toi = d.readByte();
        mauMax = d.readInt();
        lech = nay - d.readInt();
        coLech = true;
        d.readInt();                                                // tran dai bao lau, het hoi sinh tu luc nao: may chu tu bao
        d.readInt();
        for (int k = 0; k < 4; k++) {
            cap[k] = d.readByte();
            cd[k] = d.readShort();
        }
        cd[DAM] = d.readShort();
        chieuGiay = d.readShort();
        hoiGiay = d.readByte();
        gucGiay = d.readByte();
        d.readByte();
        can = d.readByte();
        ng = new CtNv[can];
        for (int i = 0; i < can; i++) {
            ng[i] = new CtNv(i, i == toi ? 100 : 101);
            ng[i].vang = true;
            ng[i].max = ng[i].hp = mauMax;
        }
        for (int i = d.readByte(); i > 0; i--) {
            docNguoi(d, d.readByte(), nay);
        }
        t = ng[toi];
        tay[0] = d.readByte();
        tay[1] = d.readByte();
        cam = d.readByte() & 1;
        manhDen = nay + d.readByte() * 1000L;
        chonTay();
        for (int i = 0; i < hu.length; i++) {
            hu[i] = new CtHu();
        }
        x = t.x;
        z = t.z;
        if (cho) {
            duY = 0;
            y = ycs = map.cao(x, z);
            yaw = yawD = (float) CtNv.at2(CHO_X - x, CHO_Z - z);
            pitch = pitchD = -.12f;
            t.tt = T_THUONG;
        } else {
            if ((co & 4) != 0 && t.tt != T_DU) {                    // vao lai giua tran: dang dung / dang guc o dau thi o do
                duY = 0;
                choY = true;
                choYT = nay;
            } else {
                t.tt = T_DU;
            }
            t.ttT = nay;
            y = ycs = map.cao(x, z) + duY;
            yaw = yawD = (float) CtNv.at2(320 - x, 320 - z);
            pitch = pitchD = duY > 0 ? -.30f : -.10f;
            docTran(d);
            if (t.tt == T_DU) {                                     // vao thang tran vua mo: cung bao nhu luc khu cho nhay
                baoNhay(nay);
            }
        }
        ha = t.ha;
        nhanLuc = nay;
    }

    /** 1 nguoi: ma, ten, doi, do dang mac, cho dung, trang thai */
    private CtNv docNguoi(DataInputStream d, int id, long nay) throws java.io.IOException {
        CtNv n = ng[id];
        String s = d.readUTF();
        int doi = d.readByte();
        Vector m = new Vector();
        for (int k = d.readByte(); k > 0; k--) {
            m.addElement(new hx(d.readShort()));
        }
        n.thayNguoi(s, m, doi);
        n.x = d.readUnsignedShort() * .01f;
        n.z = d.readUnsignedShort() * .01f;
        n.y = map.cao(n.x, n.z);
        n.tt = d.readByte();
        n.ttT = nay;
        n.biLoai = d.readByte() != 0;
        n.ha = d.readByte();
        n.hp = mauMax;
        n.hpHien = 1;
        CtLoa.ten(n.id, s);
        return n;
    }

    /** phan chi co trong tran: boss, sung tren dat */
    private void docTran(DataInputStream d) throws java.io.IOException {
        d.readInt();
        CtNv[] b = new CtNv[d.readByte()];
        for (int i = 0; i < b.length; i++) {
            int id = d.readByte();
            b[i] = new CtNv(id, d.readByte());
            b[i].max = d.readInt();
            b[i].hp = 1000;
            b[i].ten = TEN_BOSS[b[i].loai - 2];
        }
        bo = b;
        nS = 0;
        for (int n = d.readShort(); n > 0; n--) {
            themSung(d);
        }
    }

    private void themSung(DataInputStream d) throws java.io.IOException {
        int id = d.readShort(), l = d.readByte();
        float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f;
        matSung(id);
        if (nS == sId.length) {
            int n = nS * 2;
            int[] a = new int[n];
            byte[] b = new byte[n];
            float[] c = new float[n], e = new float[n], f = new float[n];
            System.arraycopy(sId, 0, a, 0, nS);
            System.arraycopy(sL, 0, b, 0, nS);
            System.arraycopy(sGX, 0, c, 0, nS);
            System.arraycopy(sGY, 0, e, 0, nS);
            System.arraycopy(sGZ, 0, f, 0, nS);
            sId = a;
            sL = b;
            sGX = c;
            sGY = e;
            sGZ = f;
        }
        sId[nS] = id;
        sL[nS] = (byte) (l & 3);
        sGX[nS] = ax;
        sGZ[nS] = az;
        sGY[nS++] = map.cao(ax, az);
    }

    private void matSung(int id) {
        for (int i = 0; i < nS; i++) {
            if (sId[i] == id) {
                nS--;
                sId[i] = sId[nS];
                sL[i] = sL[nS];
                sGX[i] = sGX[nS];
                sGY[i] = sGY[nS];
                sGZ[i] = sGZ[nS];
                sungDoi = -1;
                return;
            }
        }
    }

    /** cam khau o o dang chon ; o do trong thi cam khau kia ; het ca hai: tay khong */
    private void chonTay() {
        if (tay[cam] < 0 && tay[1 - cam] >= 0) {
            cam = 1 - cam;
        }
        sung = tay[cam] < 0 ? DAM : tay[cam];
    }

    /** doi sang o kia (cham o sung, phim sao) ; o trong thi thoi */
    void doiTay(int o) {
        if (tay[o] >= 0 && o != cam) {
            cam = o;
            chonTay();
            CtAm.keu(CtAm.NUT, 50);
        }
    }

    /** dong doi (don, khu cho: null) */
    CtNv dongDoi() {
        if (doi2 && !cho) {
            for (int i = 0; i < ng.length; i++) {
                if (ng[i] != t && ng[i].doi == t.doi && !ng[i].vang) {
                    return ng[i];
                }
            }
        }
        return null;
    }

    boolean cungDoi(CtNv v) {
        return doi2 && !cho && !v.boss && v != t && v.doi == t.doi;
    }

    boolean dangGuc() {
        return t.tt == T_GUC;
    }

    /** dang dung canh dong doi bi guc: hien nut Cuu */
    boolean cuuDuoc() {
        CtNv b = dongDoi();
        if (b == null || b.tt != T_GUC || !b.co || t.tt != T_THUONG || !conSong()) {
            return false;
        }
        float a = b.x - x, c = b.z - z, e = b.y - y;
        return a * a + c * c < TAM_CUU * TAM_CUU && e < 2.2f && e > -2.2f;
    }

    /** nguoi ma v dang quy cuu (null = khong cuu ai): may ve cho v cui xuong, quay mat ve nguoi do */
    CtNv dangCuuAi(CtNv v, long nay) {
        if (v.cuuAi < 0 || v.tt != T_THUONG || nay > v.cuuDen || v == t && !giuCuu) {
            return null;
        }
        CtNv k = nv(v.cuuAi);
        return k == null || k.tt != T_GUC ? null : k;
    }

    /** dang giu nut Cuu va dang o canh: dung yen, khong ban */
    boolean dangCuu() {
        return giuCuu && cuuDuoc();
    }

    /** het tran cua minh ma dong doi con danh: xem dong doi, chua co bang ket qua */
    boolean choDongDoi() {
        CtNv b = t.biLoai && kq == null ? dongDoi() : null;
        return b != null && !b.biLoai;
    }

    /** het dem nguoc o khu cho: ca tran nhay du, mang boss + sung toi */
    synchronized void nhay(DataInputStream d) throws java.io.IOException {
        long nay = System.currentTimeMillis();
        cho = false;
        nhayLuc = nay;
        tay[0] = tay[1] = -1;
        cam = 0;
        sung = DAM;
        ngam = ban = giuCuu = false;
        for (int i = d.readByte(); i > 0; i--) {
            CtNv v = ng[d.readByte()];
            v.doi = d.readByte();
            float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f, h = d.readShort() * .01f;
            v.xoaAnh();
            v.co = v == t;
            v.hp = mauMax;
            v.hpHien = 1;
            v.ha = 0;
            v.noi = null;
            v.x = ax;
            v.z = az;
            v.dat(T_DU, nay);
            v.ttT = nay;
            if (v == t) {
                nhayToi(ax, az, h, nay);
                yaw = yawD = (float) CtNv.at2(320 - x, 320 - z);
            }
        }
        docTran(d);
        for (int i = 0; i < hu.length; i++) {
            hu[i].on = false;
        }
        nhanLuc = nay;
        baoNhay(nay);
        CtAm.keu(CtAm.COI, 70);
    }

    synchronized void chat(int id, String s) {
        CtNv v = nv(id);
        if (v != null) {
            v.noi = s;
            v.noiT = System.currentTimeMillis();
            CtAm.keu(CtAm.NUT, 40);
        }
    }

    // ------------------------------------------------------------------ tin tu may chu (luong mang)

    long gio(long nay) {
        return nay - lech;
    }

    int conGiay(long nay) {
        return (int) Math.max(0, (conDen - nay + 999) / 1000);
    }

    synchronized void anh(DataInputStream d) throws java.io.IOException {
        long nay = System.currentTimeMillis(), g = d.readInt(), l = nay - g;
        nhanLuc = nay;
        if (!coLech || l < lech || l - lech > 1500) {
            lech = l;
            coLech = true;
        } else {
            lech += (l - lech) / 60;                        // tre mang tang dan: theo tu tu
        }
        float e = Math.min(400, Math.max(0, l - lech));     // goi nay toi tre hon goi nhanh nhat bao nhieu: mang chap chon thi noi suy lui them mot chut cho nguoi khac di khong khung
        runMang = e > runMang ? runMang + (e - runMang) * .5f : runMang + (e - runMang) * .015f;
        boolean oCho = d.readByte() != 0;
        if (oCho) {
            coNg = d.readByte();
            d.readByte();
            choDen = nay + d.readShort() * 1000L;
            demNhay = d.readByte();
            anhNguoi(d, nay, g);
            return;
        }
        bx = d.readUnsignedShort() * .01f;
        bz = d.readUnsignedShort() * .01f;
        br = d.readUnsignedShort() * .01f;
        tx = d.readUnsignedShort() * .01f;
        tz = d.readUnsignedShort() * .01f;
        tr = d.readUnsignedShort() * .01f;
        int p = d.readByte();
        pha = p & 63;
        thu = (p & 64) != 0;
        conDen = nay + d.readShort() * 1000L;
        con = d.readByte();
        conDoi = d.readByte();
        anhNguoi(d, nay, g);
    }

    int choGiay(long nay) {
        return (int) Math.max(0, (choDen - nay + 999) / 1000);
    }

    private void anhNguoi(DataInputStream d, long nay, long g) throws java.io.IOException {
        int n = d.readByte();
        for (int i = 0; i < n; i++) {
            int id = d.readByte();
            float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f, ay = d.readShort() * .01f, aw = d.readByte() / 40.7437f;
            int b1 = d.readByte(), b2 = d.readByte(), hp = d.readUnsignedShort();
            CtNv v = nv(id);
            if (v == null || v.vang) {
                continue;
            }
            v.hp = hp;
            if (v.boss) {
                v.dat(b2, nay);
                v.anh(g, ax, ay, az, aw, 0);
                continue;
            }
            int tt = b2 & 15;
            if (id != toi) {
                v.sung = (b2 >> 4 & 7) == 0 ? DAM : (b2 >> 4 & 7) - 1;
                if (tt != v.tt) {
                    if (v.tt == T_CHET) {
                        v.xoaAnh();
                    }
                    v.dat(tt, nay);
                }
                v.anh(g, ax, ay, az, aw, b1 / 80f);
                continue;
            }
            if (choY) {
                choY = false;
                if (!phang && ay > y + .3f) {
                    y = ycs = ay;
                }
            }
            if (tt == T_DU && v.tt == T_DU) {                 // minh dang du: may chu giu do cao
                float h = ay - map.cao(ax, az);
                duY += (h - duY) * (Math.abs(h - duY) > 6 ? 1 : .12f);
            }
            if (tt == T_CHET || v.tt == T_CHET || v.tt == T_DU && tt != T_DU || tt == T_DU && v.tt != T_DU || (tt == T_GUC) != (v.tt == T_GUC)) {
                if (tt != v.tt) {
                    if (v.tt == T_DU && tt == T_THUONG) {
                        pitchD = Math.max(pitchD, -.10f);
                        float g0 = Math.max(map.cao(x, z), -.95f);
                        if (y > g0 + 4) {                           // vao lai giua tran: dang dung duoi dat, khong roi tu tren troi xuong
                            y = ycs = g0;
                            vy = 0;
                        }
                    }
                    if (tt == T_CHET && hoiLuc == 0) {              // vao lai dung luc dang cho nhay du lai
                        chetT = nay;
                        hoiLuc = nay + hoiGiay * 1000;
                    }
                    if (v.tt == T_CHET && tt == T_DU) {
                        nhayToi(ax, az, ay - map.cao(ax, az), nay);
                    }
                    if (tt == T_GUC) {
                        ngam = ban = giuCuu = false;
                    }
                    v.dat(tt, nay);
                }
            }
        }
    }

    CtNv nv(int id) {
        return id >= BOSS0 && id < BOSS0 + bo.length ? bo[id - BOSS0] : id >= 0 && id < ng.length ? ng[id] : null;
    }

    private void nhayToi(float ax, float az, float h, long nay) {
        x = ax;
        z = az;
        vx = vz = vy = tren = 0;
        khong = false;
        duY = h;
        y = ycs = map.cao(x, z) + duY;
        t.moi = true;
        t.dat(T_DU, nay);
        pitchD = -.30f;
        ngam = false;
    }

    synchronized void suKien(DataInputStream d) throws java.io.IOException {
        int n = d.readShort();
        long nay = System.currentTimeMillis();
        for (int i = 0; i < n; i++) {
            switch (d.readByte()) {
                case 1:
                    skBan(d, nay);
                    break;
                case 2:
                    skTrung(d, nay);
                    break;
                case 3:
                    skChet(d, nay);
                    break;
                case 4: {
                    CtNv v = nv(d.readByte());
                    float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f;
                    int ms = d.readShort();
                    if (v == null) {
                        break;
                    }
                    v.xoaAnh();
                    v.hp = mauMax;
                    v.hpHien = 1;
                    v.dat(T_DU, nay);
                    if (v == t) {
                        nhayToi(ax, az, ms * .0062f, nay);
                    }
                    break;
                }
                case 5:
                    skDon(d, nay);
                    break;
                case 6: {
                    CtNv b = nv(d.readByte());
                    int k = d.readByte();
                    float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f;
                    int nem = d.readShort(), bay = d.readShort();
                    if (b == null) {
                        break;
                    }
                    float a = (float) CtNv.at2(ax - b.x, az - b.z), f = b.loai == 7 ? 4.2f : 1.4f;
                    CtHu h = them(6, k, nay + nem, bay);
                    h.x = b.x + (float) Math.sin(a) * f;
                    h.z = b.z + (float) Math.cos(a) * f;
                    h.y = b.y + (b.loai == 7 ? 1.2f : b.cao() * .95f);
                    h.x2 = ax;
                    h.z2 = az;
                    h.y2 = map.cao(ax, az) + .3f;
                    h.r = k == 1 ? .75f : k == 3 ? .7f : .5f;
                    h.h = b.loai == 7 ? 0 : 2.4f;
                    h = them(2, k == 1 ? 4 : k == 3 ? 3 : 6, nay + nem + bay, 1300);
                    h.x = ax;
                    h.z = az;
                    h.y = map.cao(ax, az) + .3f;
                    h.r = 3;
                    CtAm.den(k == 1 ? CtAm.DAP : CtAm.NO, ax, az, this, nay + nem + bay);
                    rung(ax, az, 26, .16f, nay + nem + bay);
                    break;
                }
                case 7:
                    skChieu(d, nay);
                    break;
                case 8: {
                    int ma = d.readByte();
                    String s = d.readUTF();
                    int doiTop = d.readByte();
                    if (ma == 1) {
                        bao("Bo đang thu nhỏ!", "Chạy vào vòng trắng", 0x9FD0FF, nay);
                        CtAm.keu(CtAm.COI, 80);
                    } else if (ma == 2) {
                        bao("Vòng bo mới", "Xem vòng trắng trên bản đồ", 0xFFFFFF, nay);
                    } else if (ma == 3) {
                        cuoi = true;
                        bao("Vòng cuối", "Từ giờ ai bị hạ là bị loại", 0xFF8A6A, nay);
                        CtAm.keu(CtAm.COI, 100);
                    } else if (ma == 9) {
                        het = true;
                        if (doiTop != t.doi) {
                            bao(s + " giành Top 1", "", 0xFFD75E, nay);
                        }
                    }
                    break;
                }
                case 9: {
                    CtNv b = nv(d.readByte());
                    float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f;
                    if (b != null) {
                        b.xoaAnh();
                        b.hp = 1000;
                        b.hpHien = 1;
                        b.dat(0, nay);
                        String k = tenKhu(ax, az);
                        bao(b.ten + " xuất hiện", k.length() > 0 ? k : "", 0xFFB45E, nay);
                        CtAm.keu(CtAm.GAM, 45);
                    }
                    break;
                }
                case 13: {                                           // co nguoi vao: khu cho, hoac vao thay nguoi ao giua tran
                    int id = d.readByte();
                    if (id == toi) {
                        boQuaNguoi(d);
                        break;
                    }
                    CtNv v = docNguoi(d, id, nay);
                    if (cungDoi(v)) {
                        bao(v.ten + " vào đội bạn", "", 0x8BF06A, nay);
                    }
                    break;
                }
                case 14: {
                    CtNv v = nv(d.readByte());
                    if (v != null && v != t) {
                        v.thayNguoi(null, null, v.doi);
                    }
                    break;
                }
                case 15:
                    skGuc(d, nay);
                    break;
                case 16: {
                    CtNv b = nv(d.readByte()), v = nv(d.readByte());
                    int ms = d.readShort();
                    if (b != null && v != null) {
                        b.cuuAi = ms > 0 ? v.id : -1;
                        b.cuuBd = nay;
                        b.cuuDen = nay + ms + 700;
                    }
                    if (b != null && v != null && (v == t || cungDoi(v))) {
                        cuuMs = ms;
                        cuuT = nay;
                        cuuAi = ms > 0 ? v.id : -1;
                    }
                    break;
                }
                case 17: {
                    CtNv v = nv(d.readByte()), b = nv(d.readByte());
                    int hp = d.readShort();
                    if (v == null) {
                        break;
                    }
                    v.hp = hp;
                    v.dat(T_THUONG, nay);
                    if (b != null) {
                        b.cuuAi = -1;
                    }
                    if (v == t || cungDoi(v)) {
                        cuuMs = 0;
                        cuuAi = -1;
                        giuCuu = false;
                        dayT = nay;
                        CtAm.keu(CtAm.THUONG, 80);
                    }
                    ghiHa(b == null ? "" : b.ten, v.ten, 0, (v == t || b == t ? 1 : 0) | 32, nay);
                    break;
                }
                case 18: {
                    CtNv v = nv(d.readByte());
                    int a0 = d.readByte(), a1 = d.readByte(), c = d.readByte();
                    if (v == t) {
                        boolean them = a0 >= 0 && a0 != tay[0] || a1 >= 0 && a1 != tay[1];
                        if (them) {
                            CtAm.keu(CtAm.NHAT, 85);
                        }
                        tay[0] = a0;
                        tay[1] = a1;
                        if (tay[cam] < 0) {
                            cam = c & 1;
                        }
                        chonTay();
                    }
                    break;
                }
                case 19:
                    themSung(d);
                    break;
                case 20: {
                    int id = d.readShort();
                    d.readByte();
                    matSung(id);
                    break;
                }
                case 11: {
                    CtNv v = nv(d.readByte());
                    int s = d.readByte();
                    d.readShort();
                    if (v == t) {
                        manhDen = nay + s * 1000L;
                        bao("Hạ boss: hồi máu, mạnh hơn " + s + " giây", "", 0x8BF06A, nay);
                        CtAm.keu(CtAm.THUONG, 90);
                    }
                    break;
                }
                case 12: {
                    CtNv v = nv(d.readByte());
                    float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f;
                    if (v == t) {
                        x = ax;
                        z = az;
                        if (t.tt != T_DU) {
                            y = ycs = phang ? map.cao(x, z) : map.mat(x, z, y);
                        }
                    }
                    break;
                }
                default:
                    return;                                         // su kien la (may chu moi hon): bo phan con lai cua goi
            }
        }
    }

    /** goi co minh trong do (may chu gui chung cho ca khu cho): bo qua dung so byte */
    private void boQuaNguoi(DataInputStream d) throws java.io.IOException {
        d.readUTF();
        d.readByte();
        for (int k = d.readByte(); k > 0; k--) {
            d.readShort();
        }
        d.readInt();
        d.readByte();
        d.readByte();
        d.readByte();
    }

    private void skGuc(DataInputStream d, long nay) throws java.io.IOException {
        CtNv v = nv(d.readByte());
        int ai = d.readByte();
        d.readByte();
        CtNv a = nv(ai);
        if (v == null) {
            return;
        }
        v.hp = 1000;
        v.dat(T_GUC, nay);
        ghiHa(a == null ? "" : a.ten, v.ten, 0, (ai == toi ? 1 : 0) | (v == t ? 2 : 0) | 16, nay);
        if (ai == toi) {
            haChu = "Làm gục ";
            vuaHa = v.ten;
            haT = nay;
            CtAm.keu(CtAm.HA, 80);
        }
        if (v == t) {
            biAi = a == null ? "" : a.ten;
            ngam = ban = giuCuu = false;
            CtAm.keu(CtAm.CHET, 80);
        } else if (cungDoi(v)) {
            bao(v.ten + " bị gục", "Tới gần rồi giữ nút Cứu", 0xFF8A6A, nay);
            CtAm.keu(CtAm.DAU, 90);
        }
    }

    private void skBan(DataInputStream d, long nay) throws java.io.IOException {
        int ai = d.readByte(), g = d.readByte() & 7, dich = d.readByte();
        float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f, ay = d.readShort() * .01f;
        CtNv v = nv(ai);
        if (v == null || v == t) {
            return;                                                 // phat ban cua minh da ve luc bam
        }
        CtNv p = nv(dich);
        if (g == DAM) {                                             // dam: dong tac + bui o cho trung
            v.banT = nay;
            v.sung = DAM;
            if (p != null) {
                chamDam(p == t ? x : ax, ay, p == t ? z : az, nay);
            }
            CtAm.xa(CtAm.DAM, v.x, v.z, this, 30);
            return;
        }
        if (p != null) {                                            // trung: dan bay dung toi nguoi dang ve tren man nay
            ax = p == t ? x : p.x;
            az = p == t ? z : p.z;
            if (p == t) {
                ay = y + .8f;
            }
        }
        v.banT = nay;
        if (!v.boss) {
            v.sung = g;
        }
        phat(ai, v.boss ? 3 : g, v.x, v.y + 1, v.z, ax, ay, az, p != null ? g : 4, nay);
        CtAm.xa(v.boss ? CtAm.MAY : CtAm.BAN0 + g, v.x, v.z, this, 70);
    }

    private void chamDam(float ax, float ay, float az, long nay) {
        CtHu h = them(2, 4, nay + 130, 420);
        h.x = ax;
        h.y = ay;
        h.z = az;
        h.r = .34f;
    }

    /** ve 1 phat ban: tia + loe nong + cham noi trung (sau khi dan bay toi) */
    private void phat(int ai, int g, float ax, float ay, float az, float bx1, float by, float bz1, int kieuNo, long nay) {
        CtHu h = them(1, g, nay, g == 1 ? 170 : g == 2 ? 210 : 1700);
        h.cho = ai;
        h.x = ax;
        h.y = ay;
        h.z = az;
        h.x2 = bx1;
        h.y2 = by;
        h.z2 = bz1;
        float l = (float) Math.sqrt((ax - bx1) * (ax - bx1) + (ay - by) * (ay - by) + (az - bz1) * (az - bz1));
        int bay = g == 0 ? (int) (l * 21.7f) : g == 3 ? (int) (l * 26.3f) : 0;
        if (g == 0 || g == 3) {
            h.dai = bay + 140;
        }
        int hs = h.seed;
        h = them(3, g, nay, 90);
        h.cho = ai;
        h.seed = hs;
        h = them(2, kieuNo, nay + bay, kieuNo == 4 ? 700 : 900);
        h.x = bx1;
        h.y = by;
        h.z = bz1;
        h.r = kieuNo == 4 ? .55f : g == 3 ? .95f : .75f;
    }

    private void skTrung(DataInputStream d, long nay) throws java.io.IOException {
        CtNv v = nv(d.readByte());
        int ai = d.readByte(), dm = d.readInt(), hp = d.readUnsignedShort();
        boolean crit = d.readByte() != 0;
        if (v == null) {
            return;
        }
        v.hp = hp;
        v.trungT = nay;
        if (ai == toi) {
            trungDichT = nay;
            haCrit = crit;
            mucGan = v;
            mucGanT = nay;
            soBay(v, dm, crit ? 1 : 0, nay);
            CtAm.keu(CtAm.TRUNG, crit ? 80 : 55);
        }
        if (v == t) {
            dauT = nay;
            CtNv a = nv(ai);
            if (a != null) {
                huongDau = (float) CtNv.at2(a.x - x, a.z - z);
            } else {
                huongDau = 99;
            }
            soBay(v, dm, 2, nay);
            rung = Math.max(rung, dm > 120 ? .10f : .035f);
            CtAm.keu(CtAm.DAU, ai < 0 ? 40 : 75);
        }
    }

    private void soBay(CtNv v, int dm, int kieu, long nay) {
        if (dm <= 0) {
            return;
        }
        int o = -1;
        for (int i = 0; i < NS; i++) {                              // sung ban nhanh: don cac so cua cung 1 dich trong 0,22 giay thanh 1 so
            if (sK[i] == (kieu | v.id << 4) && nay - sT[i] < 220) {
                o = i;
            }
        }
        if (o >= 0) {
            sV[o] += dm;
            return;
        }
        o = sN++ % NS;
        sV[o] = dm;
        sK[o] = kieu | v.id << 4;
        sT[o] = nay;
        hat = hat * 1103515245 + 12345;
        float r = (hat >> 16 & 255) / 255f - .5f;
        sX[o] = (v == t ? x : v.x) + r * (v.boss ? 2.2f : .7f);
        sY[o] = (v == t ? y : v.y) + (v.boss ? v.cao() * .8f : 1.6f);
        sZ[o] = (v == t ? z : v.z) + r * .4f;
    }

    private void skChet(DataInputStream d, long nay) throws java.io.IOException {
        CtNv v = nv(d.readByte());
        int ai = d.readByte(), g = d.readByte();
        boolean han = d.readByte() != 0;
        CtNv a = nv(ai);
        if (v == null) {
            return;
        }
        v.hp = 0;
        v.dat(T_CHET, nay);
        String ta = a == null ? g == 101 ? "Bo" : "" : a.ten;
        ghiHa(ta, v.ten, g, (ai == toi ? 1 : 0) | (v == t ? 2 : 0) | (han ? 4 : 0) | (v.boss ? 8 : 0), nay);
        if (a != null && !a.boss && a != v && !v.boss) {
            a.ha++;
        }
        if (ai == toi && v != t) {
            haChu = "Hạ ";
            vuaHa = v.ten;
            haT = nay;
            if (v.boss) {
                haBoss++;
            } else {
                ha++;
            }
            CtAm.keu(CtAm.HA, 100);
        }
        if (v == t) {
            biAi = ta;
            chetT = nay;
            hoiLuc = han ? 0 : nay + hoiGiay * 1000;
            ngam = ban = giuCuu = false;
            cuuMs = 0;
            CtAm.keu(CtAm.CHET, 100);
        }
        if (v.boss) {
            CtHu h = them(2, 4, nay + 700, 1300);
            h.x = v.x;
            h.y = v.y + .4f;
            h.z = v.z;
            h.r = 3.2f;
            CtAm.xa(CtAm.GAM, v.x, v.z, this, 160);
        }
        if (han) {
            v.biLoai = !v.boss;
            if (v == t && choDongDoi()) {                          // bi loai truoc: xem dong doi danh tiep
                xem = dongDoi().id;
            }
        }
    }

    /** them 1 dong vao danh sach ai ha ai. kieu: 1 minh ha, 2 minh bi, 4 bi loai, 8 boss, 16 guc, 32 cuu day */
    private void ghiHa(String a, String b, int g, int kieu, long nay) {
        for (int i = 4; i > 0; i--) {
            dT[i] = dT[i - 1];
            dP[i] = dP[i - 1];
            dS[i] = dS[i - 1];
            dK[i] = dK[i - 1];
            dL[i] = dL[i - 1];
        }
        dT[0] = a;
        dP[0] = b;
        dS[0] = g;
        dK[0] = kieu;
        dL[0] = nay;
    }

    private void skDon(DataInputStream d, long nay) throws java.io.IOException {
        CtNv b = nv(d.readByte());
        int k = d.readByte();
        float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f, r = d.readUnsignedShort() * .01f;
        int ms = d.readUnsignedShort(), them = d.readByte();
        if (b == null) {
            return;
        }
        if (k == B_PHUN) {
            CtHu h = them(7, b.loai == 7 ? 3 : 5, nay + 420, 1850);
            h.cho = b.id;
            h.r = b.loai == 7 ? 15 : 8;
            h.x = ax;
            h.z = az;
            h.y = map.cao(ax, az);
            CtAm.xa(b.loai == 7 ? CtAm.LUA : CtAm.PHUN, b.x, b.z, this, 90);
            return;
        }
        if (r <= 0) {
            return;                                                 // sung may cua ro-bot: tung vien di theo lenh ban
        }
        float ay = map.cao(ax, az);
        CtHu h = them(4, k == B_NEM ? 1 : 0, nay, ms);
        h.x = ax;
        h.z = az;
        h.y = ay;
        h.r = r;
        long luc = nay + ms;
        if (them == 4) {                                            // ten lua tu tren troi
            h = them(6, 4, luc - 650, 650);
            h.x = ax + 3;
            h.y = ay + 34;
            h.z = az + 2;
            h.x2 = ax;
            h.y2 = ay + .2f;
            h.z2 = az;
            h.r = .5f;
            no(ax, ay, az, 3, 3.2f, luc);
            CtAm.den(CtAm.NO, ax, az, this, luc);
            rung(ax, az, 24, .14f, luc);
        } else if (k == B_DAP || k == B_DAM) {
            h = them(5, b.loai == 5 ? 2 : 0, luc, 720);
            h.x = ax;
            h.z = az;
            h.y = ay;
            h.r = r * 1.25f;
            no(ax, ay, az, 4, r * .55f, luc);
            CtAm.den(CtAm.DAP, ax, az, this, luc);
            rung(ax, az, 30, k == B_DAM ? .22f : .17f, luc);
        } else if (b.loai == 3) {
            no(ax, ay + .8f, az, 6, 1.6f, luc);
            CtAm.den(CtAm.CHEM, ax, az, this, luc);
        }
    }

    private void no(float ax, float ay, float az, int kieu, float r, long luc) {
        CtHu h = them(2, kieu, luc, 1300);
        h.x = ax;
        h.y = ay + .3f;
        h.z = az;
        h.r = r;
    }

    private void skChieu(DataInputStream d, long nay) throws java.io.IOException {
        int ai = d.readByte(), g = d.readByte() & 3, dich = d.readByte();
        float ax = d.readUnsignedShort() * .01f, az = d.readUnsignedShort() * .01f, ay = d.readShort() * .01f;
        CtNv v = nv(ai);
        if (v == null || v == t) {
            return;
        }
        v.banT = nay;
        v.sung = g;
        veChieu(ai, g, v.x, v.y, v.z, ax, ay, az, nay);
        CtAm.xa(CtAm.CHIEU0 + g, ax, az, this, 130);
    }

    private void veChieu(int ai, int g, float x0, float y0, float z0, float ax, float ay, float az, long nay) {
        CtHu h = them(8, g, nay, g == 1 ? 1450 : 2100);
        h.cho = ai;
        if (g == 0 || g == 2) {
            h.x = ax;
            h.y = map.cao(ax, az);
            h.z = az;
            h.r = 5;
        } else {
            h.x = x0;
            h.y = y0 + 1;
            h.z = z0;
            h.r = g == 1 ? .55f : 3.2f;
        }
        h.x2 = ax;
        h.y2 = ay;
        h.z2 = az;
        rung(ax, az, 40, .10f, nay + 450);
    }

    synchronized void ketQua(DataInputStream d) throws java.io.IOException {
        int[] a = new int[10];
        for (int i = 0; i < 4; i++) {
            a[i] = d.readUnsignedByte();
        }
        for (int i = 4; i < 10; i++) {
            a[i] = d.readInt();
        }
        if (d.readByte() != 0) {                                    // doi 2: thanh tich cua dong doi
            kqTen = d.readUTF();
            kqBan = new int[]{d.readByte(), d.readByte(), d.readInt()};
        }
        kq = a;
        kqT = System.currentTimeMillis();
        if (a[0] == 1) {
            CtAm.keu(CtAm.THANG, 100);
        } else {
            t.biLoai = true;
        }
    }

    // ------------------------------------------------------------------ hieu ung

    private CtHu them(int loai, int kieu, long bd, int dai) {
        CtHu h = hu[huK++ % hu.length];
        for (int i = 0; i < 6 && h.on && (h.loai == 4 || h.loai == 6 || h.loai == 8); i++) {      // dung de len canh bao, dan boss, chieu
            h = hu[huK++ % hu.length];
        }
        hat = hat * 1103515245 + 12345;
        h.loai = loai;
        h.kieu = kieu;
        h.bd = bd;
        h.dai = dai;
        h.cho = -1;
        h.seed = hat >>> 8 | 1;
        h.x = h.y = h.z = h.x2 = h.y2 = h.z2 = h.h = 0;
        h.r = 1;
        h.on = true;
        return h;
    }

    private void baoNhay(long nay) {
        bao("Nhảy dù", doi2 ? "Tìm súng dưới đất, đi cùng đồng đội" : "Tìm súng dưới đất", 0xFFD75E, nay);
    }

    private void bao(String a, String b, int mau, long nay) {
        tin = a;
        tin2 = b;
        tinMau = mau;
        tinT = nay;
    }

    private long rungDen;
    private float rungCho;

    private void rung(float ax, float az, float xa, float manh, long luc) {
        float q = (float) Math.sqrt((ax - x) * (ax - x) + (az - z) * (az - z));
        if (q < xa) {
            rungDen = luc;
            rungCho = manh * (1 - q / xa);
        }
    }

    // ------------------------------------------------------------------ moi khung hinh (luong ve)

    private static float gan(float a, float b, float k) {
        return a + (b - a) * (k > 1 ? 1 : k);
    }

    /** tam ngam o may phan nghin chieu cao vung ve (luc nhin ngang) */
    int tamY() {
        return doc_ || phang ? 500 : 440;
    }

    /** tam ngam dang cao hon cho do bao nhieu diem, vung ve rong w */
    int ngamCao(int w) {
        float d = npitch - cpitch;
        return d < .001f ? 0 : (int) (w / 2 / Math.tan(cfov / 2) * Math.tan(d));
    }

    /** nguoi dang nhin theo: minh, hoac nguoi dang xem khi da bi loai */
    CtNv nhinAi() {
        return !conSong() && xem >= 0 && xem < ng.length && ng[xem].co ? ng[xem] : t;
    }

    boolean conSong() {
        return t.song() && kq == null;
    }

    synchronized void buoc(long nay, float dt) {
        float can = Math.max(120, Math.min(300, 95 + runMang * 1.15f));
        lui130 += Math.max(-1.2f, Math.min(1.2f, can - lui130));
        long ts = gio(nay) - (long) lui130;
        for (int i = 0; i < ng.length; i++) {
            CtNv v = ng[i];
            if (v != t) {
                v.noi(ts);
            }
            v.hpHien = gan(v.hpHien, v.hp / (float) mauMax, dt * 9);
        }
        for (int i = 0; i < bo.length; i++) {
            bo[i].noi(ts);
            bo[i].hpHien = gan(bo[i].hpHien, bo[i].hp / 1000f, dt * 7);
        }
        if (phang) {
            yaw = yawD = 0;
            pitch = pitchD = 0;
            keoX = keoY = 0;
        }
        // ---- goc nhin
        float nh = (doc_ ? .0082f : .0062f) * (ngam ? .5f : 1) * (muc != null ? .66f : 1);
        yawD = yawD + keoX * nh;
        pitchD -= keoY * nh * .82f;
        keoX = keoY = 0;
        if (muc != null && ban && conSong() && !phang) {             // dang bop co ma tam o tren dich: tay ngam nuong theo nhe
            float ex = muc.x - cx, ez = muc.z - cz, l = (float) Math.sqrt(ex * ex + ez * ez), a = CtNv.goc((float) CtNv.at2(ex, ez) - yawD), b = (float) CtNv.at2(muc.y + muc.cao() * .55f - cy, l) - pitchD;
            yawD += (a > .06f ? .06f : a < -.06f ? -.06f : a) * Math.min(1, dt * 3.2f);
            pitchD += (b > .06f ? .06f : b < -.06f ? -.06f : b) * Math.min(1, dt * 2.4f);
        }
        pitchD = pitchD < -1.05f ? -1.05f : pitchD > .72f ? .72f : pitchD;
        float k = Math.min(1, dt * 30);
        yaw = CtNv.goc(yaw + CtNv.goc(yawD - yaw) * k);
        yawD = CtNv.goc(yawD);
        pitch += (pitchD - pitch) * k;
        choY &= nay - choYT < 2500;
        if (conSong() && !choY) {
            if (dt > .055f) {                                       // may cham (duoi 18 khung / giay): chia 2 buoc, khong lot qua tuong mong
                di(nay, dt / 2);
                di(nay, dt / 2);
            } else {
                di(nay, dt);
            }
        } else if (t.tt == T_CHET) {
            float g = Math.max(phang ? map.cao(x, z) : map.mat(x, z, y), -.95f);
            y = y > g ? Math.max(g, y - 6 * dt) : g;
        }
        ycs = gan(ycs, y, dt * 13);
        t.x = x;
        t.y = y;
        t.z = z;
        t.sung = sung;
        if (phang) {
            ngamPhang(nay, dt);
        } else {
            if (ngam || ban || nay - banT[sung] < 1300 && nay >= banT[sung]) {      // than nguoi quay ve dau (giong cach quay cua may ve): ngam, ban thi theo may nhin, dang chay thi theo huong chay, dung yen thi giu nguyen
                than = yaw;
            } else if (vx * vx + vz * vz > .3f) {
                than = (float) CtNv.at2(vx, vz);
            }
            mat = yaw;
            nhin(nay, dt);
            ngamDich();
        }
        t.yaw = mat;
        t.doc = pitch;
        if (ban && conSong() && t.tt != T_DU && t.tt != T_GUC && !dangCuu()) {
            banDi(nay);
        }
        if (giuCuu && !cuuDuoc()) {
            giuCuu = false;
        }
        timDoi();
        if (nay - guiT >= 95 || nay < guiT) {
            guiT = nay;
            if (conSong() && !choY) {
                guiCho();
            }
        }
        // ---- ten khu vuc
        String kh = tenKhu(x, z);
        if (!kh.equals(khu)) {
            khu = kh;
            if (kh.length() > 0 && t.tt != T_DU && !cho) {
                khuT = nay;
            }
        }
        if (giat > 0) {
            giat = Math.max(0, giat - dt * 7);
        }
    }

    /** du hai khau ma dung canh mot khau khac loai: hien nut Doi */
    private void timDoi() {
        int k = -1;
        if (tay[0] >= 0 && tay[1] >= 0 && conSong() && t.tt != T_DU && t.tt != T_GUC && !cho) {
            float gan = TAM_DOI * TAM_DOI;
            for (int i = 0; i < nS; i++) {
                float a = sGX[i] - x, c = sGZ[i] - z, q = a * a + c * c;
                if (q < gan && sL[i] != tay[0] && sL[i] != tay[1] && sGY[i] - y < 2.2f && sGY[i] - y > -2.2f) {
                    gan = q;
                    k = i;
                }
            }
        }
        sungDoi = k;
    }

    /** bam nut Doi: bo khau dang cam, lay khau duoi dat */
    synchronized void doiSung() {
        int k = sungDoi;
        if (k >= 0 && k < nS) {
            int id = sId[k];
            CtGame.gui(CtGame.C_NHAT, new byte[]{(byte) (id >> 8), (byte) id});
            sungDoi = -1;
        }
    }

    static String tenKhu(float x, float z) {
        for (int i = 0; i < KHU.length; i++) {
            float a = x - KHU_O[i][0], b = z - KHU_O[i][1];
            if (a * a + b * b < KHU_O[i][2] * KHU_O[i][2]) {
                return KHU[i];
            }
        }
        return "";
    }

    private void di(long nay, float dt) {
        boolean du = t.tt == T_DU;
        if (tuChay && (ngam || du || t.tt == T_GUC || dangCuu())) {
            tuChay = false;
        }
        float fx = (float) Math.sin(yaw), fz = (float) Math.cos(yaw), rx = fz, rz = -fx, a = tuChay ? 0 : canX, b = tuChay ? 1 : canY, m = (float) Math.sqrt(a * a + b * b);
        if (m > 1) {
            a /= m;
            b /= m;
            m = 1;
        }
        float day_ = map.dat(x, z);
        boolean boi = !du && map.san(x, z, y) < -.80f, guc = t.tt == T_GUC;
        boolean thu = ngam || ban || nay - banT[sung] < 500 && nay >= banT[sung];           // dang ngam, ban: mat huong ve dich, di cham lai
        float toc = guc ? 1.25f : dangCuu() ? 0 : du ? 8 : boi ? 3 : ngam ? 3.2f : phang ? m > .93f && !thu ? 6.8f : 5.3f : thu ? 5.3f : nhanh && m > .5f ? TOC_NHANH / m : m > .93f ? 6 : 5.3f;
        if (b < -.3f && !phang && thu) {
            toc *= .85f;
        }
        float mx = (rx * a + fx * b) * toc, mz = (rz * a + fz * b) * toc;
        long l = nay - lanT;
        if (l >= 0 && l < 500 && !du && !guc) {
            float q = 9.4f - 5 * l / 500f;
            vx = lanX * q;
            vz = lanZ * q;
            t.dat(T_LAN, nay);
        } else {
            if (t.tt == T_LAN) {
                t.dat(T_THUONG, nay);
            }
            float bam = du ? 2.6f : khong ? 3.2f : 12;              // tren khong: chi be lai duoc mot it
            vx = gan(vx, mx, dt * bam);
            vz = gan(vz, mz, dt * bam);
        }
        float nx = x + vx * dt, nz = z + vz * dt;
        if (!du) {
            float d2 = (float) Math.sqrt((nx - x) * (nx - x) + (nz - z) * (nz - z));
            if (d2 > .0005f && !boi) {                              // suon qua doc: truot ngang theo suon, khong leo thang len
                float gx = (map.dat(x + .6f, z) - map.dat(x - .6f, z)) / 1.2f, gz = (map.dat(x, z + .6f) - map.dat(x, z - .6f)) / 1.2f, g2 = (float) Math.sqrt(gx * gx + gz * gz);
                if (g2 > ((x - 470) * (x - 470) + (z - 150) * (z - 150) < 1156 ? 3f : 1.15f) && day_ > 0) {      // long mieng nui lua doc kin bon phia: cho leo ra
                    float len = (vx * gx + vz * gz) / g2;
                    if (len > 0) {
                        nx -= gx / g2 * len * dt;
                        nz -= gz / g2 * len * dt;
                    }
                }
            }
        }
        map.day(nx, y, nz, .42f);                                   // dang du: truot khoi mai nha, da, kim tu thap tu tren cao, khong bay xuyen vao trong
        float px = map.kx - nx, pz = map.kz - nz, pq = (float) Math.sqrt(px * px + pz * pz), pm = (14 + (float) Math.sqrt(vx * vx + vz * vz)) * dt;
        if (pq > pm) {                                              // bi day ra tu tu, khong hat 2 - 4 m trong 1 khung (di tu tren doc xuong qua dinh da)
            px *= pm / pq;
            pz *= pm / pq;
        }
        nx += px;
        nz += pz;
        if (cho) {                                                  // khu cho: toi mep thi truot theo mep
            float ax = nx - CHO_X, az = nz - CHO_Z, q = (float) Math.sqrt(ax * ax + az * az);
            if (q > CHO_R - .4f) {
                nx = CHO_X + ax * (CHO_R - .4f) / q;
                nz = CHO_Z + az * (CHO_R - .4f) / q;
            }
        }
        x = nx < 4 ? 4 : nx > 636 ? 636 : nx;
        z = nz < 4 ? 4 : nz > 636 ? 636 : nz;
        float g = Math.max(phang || du ? map.cao(x, z) : map.mat(x, z, y), -.95f);
        if (du) {
            khong = false;
            tren = duY;
            duY = Math.max(0, duY - 6.2f * dt);
            y = g + duY;
            if (duY <= 0 && nay - t.ttT > 2000) {
                t.dat(T_THUONG, nay);
                pitchD = Math.max(pitchD, -.10f);
                CtAm.keu(CtAm.CHAM, 60);
            }
        } else if (khong || vy > 0 || y > g + .4f) {
            khong = true;
            y = Math.max(y + vy * dt - 9 * dt * dt, Math.max(map.san(x, z, y), -.95f));       // nhay cao nhu nhau o moi so khung / giay ; len doc chan khong chui xuong dat
            vy -= 18 * dt;
            if (y <= g && vy <= 0) {                                 // cham dat
                if (vy < -4) {
                    CtAm.keu(CtAm.CHAM, vy < -9 ? 60 : 30);
                }
                y = Math.max(y, g - .25f);
                vy = 0;
                khong = false;
                chamT = nay;
            }
            tren = Math.max(0, y - g);
        } else {
            y = gan(y, g, dt * 16);
            vy = 0;
            tren = 0;
        }
    }

    boolean dangLan(long nay) {
        return nay >= lanT && nay - lanT < 1150;                    // may chinh gio lui lai: khong khoa nut lan
    }

    static final float TOC_NHANH = 7.6f, NHAY = 6.85f;

    /** nut Nhay: bat len ~1,3 m, qua duoc hang rao, bao cat, leo duoc len thung, phuy, noc container */
    synchronized void nhayLen(long nay) {
        if (phang || !conSong() || t.tt == T_DU || t.tt == T_GUC || khong || dangCuu() || nay >= lanT && nay - lanT < 480 || nay >= chamT && nay - chamT < 90 || map.san(x, z, y) < -.80f) {
            return;
        }
        vy = NHAY;
        khong = true;
        nhayT = nay;
        guiT = 0;
        CtAm.keu(CtAm.LAN, 26);
    }

    /** nut Chay nhanh: dang day can thi bat / tat chay nhanh theo huong can ; khong day can thi tu chay thang toi truoc, bam lai thi dung */
    void doiChay(long nay) {
        if (tuChay) {
            tuChay = nhanh = false;
        } else if (canX * canX + canY * canY < .02f) {
            tuChay = nhanh = true;
        } else {
            nhanh = !nhanh;
        }
        if (nhanh) {
            ngam = false;
        }
        CtAm.keu(CtAm.NUT, 45);
    }

    /** nut lan: lan theo huong can dang day, khong day thi lan toi truoc */
    synchronized void lan(long nay) {
        if (!conSong() || t.tt == T_DU || t.tt == T_GUC || dangLan(nay) || dangCuu() || khong) {
            return;
        }
        float h = phang && canX * canX + canY * canY < .04f ? mat : yaw, fx = (float) Math.sin(h), fz = (float) Math.cos(h), a = canX, b = canY, m = (float) Math.sqrt(a * a + b * b);
        if (m < .2f) {
            a = 0;
            b = m = 1;
        }
        lanX = (fz * a + fx * b) / m;
        lanZ = (-fx * a + fz * b) / m;
        lanT = nay;
        guiT = 0;
        CtAm.keu(CtAm.LAN, 55);
    }

    private void nhin(long nay, float dt) {
        boolean du = t.tt == T_DU && conSong();
        CtNv v = t;
        float vx1 = x, vy1 = ycs, vz1 = z;
        if (!conSong() && xem >= 0 && xem < ng.length && ng[xem].co) {                   // bi loai: xem nguoi khac choi
            v = ng[xem];
            vx1 = v.x;
            vy1 = v.y;
            vz1 = v.z;
            yawD = yawD + CtNv.goc(v.yaw - yawD) * Math.min(1, dt * 3);
            pitchD = gan(pitchD, -.16f, dt * 3);
        }
        wn = gan(wn, ngam && conSong() ? 1 : 0, dt * 10);
        boolean chet = v.tt == T_CHET, guc = v.tt == T_GUC;
        // ngam xa: may nhin lao vao mat minh (nguoi, canh tu mo di) cho khong gi che ; tha ra thi lui lai
        float l = chet ? 5.4f : (doc_ ? 5.0f : 6.4f) * (1 - wn) + .35f * wn, phai = chet ? 0 : (doc_ ? .72f : 1.25f) * (1 - wn), len = chet ? 1.2f : guc ? 1.45f : (doc_ ? 1.92f : 1.80f) - .35f * wn, p = pitch + giat * .012f;
        if (du) {                                                   // dang treo du: lui xa, nang tam nhin cho thay ca tan du lan nguoi ; sap cham dat thi keo dan ve cho cu, khong giat
            float k = Math.min(1, duY / 10);
            k = k * k * (3 - 2 * k);
            l += ((doc_ ? 8.6f : 9.8f) - l) * k;
            len += ((doc_ ? 2.2f : 2.6f) - len) * k;
            phai *= 1 - k;
        }
        if (!phang) {                                               // dung yen, xoay may nhin ra truoc mat nguoi minh: dua nguoi vao giua man, lai gan cho ro
            float k = 0;
            if (conSong() && !du && !guc && !ngam && !ban && nay - banT[sung] > 700 && canX * canX + canY * canY < .02f && vx * vx + vz * vz < 1) {
                k = (Math.abs(CtNv.goc(yaw - than)) - .75f) / .9f;
                k = k < 0 ? 0 : k > 1 ? 1 : k;
                k = k * k * (3 - 2 * k);
            }
            quanh = gan(quanh, k, dt * 4.5f);
            l += ((doc_ ? 4.6f : 4.4f) - l) * quanh;
            phai *= 1 - quanh;
            len += ((doc_ ? 1.75f : 1.45f) - len) * quanh;
        }
        if (chet) {
            yawD += dt * .22f;
            p = Math.min(p, -.60f);                                 // nhin tu tren cao: da, bui canh ben khong che mat nguoi dang nam
        }
        npitch = p;
        float lp = p > 0 ? Math.max(p * (doc_ ? .70f : .50f), p - (float) CtNv.at2(Math.tan(cfov / 2) * (doc_ ? .95f : .31f), 1)) : p, sy = (float) Math.sin(yaw), cw = (float) Math.cos(yaw), cp = (float) Math.cos(lp), sp = (float) Math.sin(lp), px = vx1, py = vy1 + len, pz = vz1;       // ngam len cao: may nhin chi nguoc theo mot phan
        float dx = -sy * cp, dy = -sp, dz = -cw * cp, q = l;
        map.boCay = true;
        for (int k = 0; k < 4 && (k == 0 || q < 2.7f); k++) {       // lung sat tuong, vach: may toi gan thi vai lech thu lai theo, nhan vat van trong man
            float ph = k == 0 ? phai : Math.min(phai, Math.max(0, (q - .35f) * .52f));
            px = vx1;
            pz = vz1;
            if (ph > 0) {
                float r = Math.max(0, Math.min(ph, map.tia(px, py, pz, cw, 0, -sy, ph + .4f) - .4f));
                px += cw * r;
                pz -= sy * r;
            }
            q = Math.max(.35f, Math.min(l, map.tia(px, py, pz, dx, dy, dz, l + .45f) - .45f));
        }
        map.boCay = false;
        if (!du && q < 2 && wn < .1f) {                             // sau lung chi la suon dat (khong phai tuong, da): giu khoang cach, may nhin nhich len khoi mat dat, dau nguoi minh khong choan het man
            float s = 0;
            while (s < 2 && !map.day(px + dx * (s + .5f), py - .7f, pz + dz * (s + .5f), .3f)) {
                s += .5f;
            }
            if (s > q) {
                q = s;
            }
        }
        lui = q < lui ? q : gan(lui, q, dt * 5);
        cx = px + dx * lui;
        cy = py + dy * lui;
        cz = pz + dz * lui;
        float san = Math.max(map.dat(cx, cz) + .35f, .25f);         // khong chui xuong duoi mat nuoc (nuoc o y = 0)
        if (cy < san) {
            cy = san;
        }
        float bu = 0, noi = 0;
        if (!du && lui > .6f) {                                     // suon doc: dat sau lung day may len cao hon nguoi -> cui them ; chua du thi mo rong truong nhin mot chut, sao cho ca nguoi minh lan tam ngam con trong man
            float ex = vx1 - cx, ez = vz1 - cz, duoi = (float) CtNv.at2(vy1 + .72f - cy, Math.max(.3f, (float) Math.sqrt(ex * ex + ez * ez))), kt = doc_ ? .95f : .31f, kd = doc_ ? .86f : .34f, nen = doc_ ? .92f : 1.33f, ta = 0;
            for (noi = 0; noi < (doc_ ? .20f : .30f); noi += .04f) {
                ta = (float) Math.tan((nen + noi) / 2);
                if (lp - duoi <= (float) CtNv.at2(ta * kd, 1) || npitch - duoi <= (float) (CtNv.at2(ta * kt, 1) + CtNv.at2(ta * kd, 1))) {
                    break;
                }
            }
            float thap = duoi + (float) CtNv.at2(ta * kd, 1), toi = npitch - (float) CtNv.at2(ta * kt, 1), manh = Math.min(1, (lui - .6f) * 2.5f) * (1 - wn);
            bu = (Math.max(Math.min(lp, thap), Math.min(lp, toi)) - lp) * manh;
            noi *= manh;
        }
        docMem = gan(docMem, bu, dt * 6);
        moRong = gan(moRong, noi, dt * 2.5f);
        lp += docMem;
        if (rungDen != 0 && nay >= rungDen) {
            rung = Math.max(rung, rungCho);
            rungDen = 0;
        }
        rungLuc += dt;
        cyaw = yaw;
        cpitch = lp;
        if (rung > .002f) {
            cy += (float) Math.sin(rungLuc * 61) * rung;
            cyaw += (float) Math.sin(rungLuc * 47) * rung * .05f;
            cpitch += (float) Math.sin(rungLuc * 53 + 1) * rung * .05f;
            rung -= rung * Math.min(1, dt * 7);
        }
        float rong = doc_ ? .92f : 1.33f, zom = doc_ ? .56f : .80f;
        cfov = rong + moRong + (zom - rong) * wn + (t.tt == T_THUONG && conSong() ? Math.min(.05f, Math.max(0, (float) Math.sqrt(vx * vx + vz * vz) - 5.4f) * .035f) : 0);
    }

    /** dich nam trong tam ngam (co noi rong nhe cho tay cham) + diem dan se toi */
    private void ngamDich() {
        float cp = (float) Math.cos(npitch), dx = (float) Math.sin(cyaw) * cp, dy = (float) Math.sin(npitch), dz = (float) Math.cos(cyaw) * cp, h2 = dx * dx + dz * dz, tam = TAM[sung] + lui;
        CtNv g = null;
        float gt = 1e9f, gl = 1e9f;
        if (sung == DAM) {                                          // tay khong: ke gan nhat ngay truoc mat, khong can ngam
            chan = false;
            muc = ganDam();
            float s = map.tia(cx, cy, cz, dx, dy, dz, 12);
            ngX = muc != null ? muc.x : cx + dx * s;
            ngY = muc != null ? muc.y + Math.min(1, muc.cao() * .6f) : cy + dy * s;
            ngZ = muc != null ? muc.z : cz + dz * s;
            return;
        }
        if (h2 > .01f && conSong() && t.tt != T_GUC) {
            for (int i = 0; i < ng.length + bo.length; i++) {
                CtNv v = i < ng.length ? ng[i] : bo[i - ng.length];
                if (v == t || !v.co || !v.song() || v.tt == T_DU || cungDoi(v)) {
                    continue;
                }
                float ex = v.x - cx, ez = v.z - cz, s = (ex * dx + ez * dz) / h2;
                if (s < lui + .3f || s > tam + 4) {
                    continue;
                }
                float lech = Math.abs(ex * dz - ez * dx) / (float) Math.sqrt(h2), yy = cy + dy * s, to = v.boss ? TO[v.loai - 2] : .42f, noi = .20f + s * (doc_ ? .013f : .010f);
                if (lech > to + noi || yy < v.y - noi || yy > v.y + v.cao() + noi) {
                    continue;
                }
                float dem = Math.max(0, lech - to) * 3 + s * .02f;
                if (dem < gl && map.tia(cx, cy, cz, dx, dy, dz, s) > s - to - .8f) {
                    gl = dem;
                    gt = s;
                    g = v;
                }
            }
        }
        muc = g;
        chan = false;
        if (g != null) {                                            // tam ngam thay dich nhung nong sung bi cay, tuong, bo dat chan (cung phep thu voi may chu): dan no o vat chan
            float ax = g.x - x, ay = g.y + (g.loai == 7 ? 1.5f : 0) + g.cao() * .55f - y - 1.1f, az = g.z - z, l = (float) Math.sqrt(ax * ax + ay * ay + az * az);
            if (l > 2) {
                float q = map.tia(x, y + 1.1f, z, ax / l, ay / l, az / l, l);
                if (q <= l - .8f - (g.boss ? TO[g.loai - 2] : .45f)) {
                    chan = true;
                    muc = null;
                    ngX = x + ax / l * q;
                    ngY = y + 1.1f + ay / l * q;
                    ngZ = z + az / l * q;
                    return;
                }
            }
        }
        if (g != null) {
            float yy = cy + dy * gt;
            ngX = g.x + (cx + dx * gt - g.x) * .4f;
            ngZ = g.z + (cz + dz * gt - g.z) * .4f;
            ngY = Math.max(g.y + g.cao() * .18f, Math.min(g.y + g.cao() * .88f, yy));
        } else {
            float s = map.tia(cx, cy, cz, dx, dy, dz, tam);
            ngX = cx + dx * s;
            ngY = cy + dy * s;
            ngZ = cz + dz * s;
        }
    }

    /** ke gan nhat truoc mat trong tam dam (khong tinh dong doi) */
    private CtNv ganDam() {
        CtNv g = null;
        float gan = 1e9f, h = phang ? mat : yaw;
        for (int i = 0; conSong() && t.tt != T_GUC && i < ng.length + bo.length; i++) {
            CtNv v = i < ng.length ? ng[i] : bo[i - ng.length];
            if (v == t || !v.co || !v.song() || v.tt == T_DU || cungDoi(v)) {
                continue;
            }
            float ex = v.x - x, ez = v.z - z, q = (float) Math.sqrt(ex * ex + ez * ez) - (v.boss ? TO[v.loai - 2] : 0), a = Math.abs(CtNv.goc((float) CtNv.at2(ex, ez) - h)), e = v.y - y;
            if (q < TAM[DAM] + (v.boss ? .4f : .2f) && (q < .8f || a < 1.15f || phang) && e < 6 && e > (v.boss ? -6 : -1.9f) && (v.boss || e < 1.9f) && q + a < gan) {
                gan = q + a;
                g = v;
            }
        }
        return g;
    }

    /** may Java: tu chon dich gan nhat thay duoc trong tam sung (uu tien dich dang ban va dich truoc mat), khong co thi ban thang truoc mat */
    private void ngamPhang(long nay, float dt) {
        cx = x;
        cy = y + 1.1f;
        cz = z;
        CtNv g = null;
        float gl = 1e9f, tam = TAM[sung];
        if (sung == DAM) {
            g = ganDam();
        }
        for (int i = 0; sung != DAM && conSong() && t.tt != T_GUC && i < ng.length + bo.length; i++) {
            CtNv v = i < ng.length ? ng[i] : bo[i - ng.length];
            if (v == t || !v.co || !v.song() || v.tt == T_DU || cungDoi(v)) {
                continue;
            }
            float ex = v.x - x, ez = v.z - z, l = (float) Math.sqrt(ex * ex + ez * ez);
            if (l > tam || l < .1f || ex > nhinX || ex < -nhinX || ez > nhinTren || ez < -nhinDuoi) {
                continue;
            }
            float dem = l + Math.abs(CtNv.goc((float) CtNv.at2(ex, ez) - mat)) * 7 - (v == muc ? 6 : 0);
            if (dem < gl) {
                float ey = v.y + v.cao() * .55f - cy, m = (float) Math.sqrt(l * l + ey * ey);
                if (l < 3 || map.tia(x, cy, z, ex / m, ey / m, ez / m, m) > m - (v.boss ? TO[v.loai - 2] : .45f) - .7f) {
                    gl = dem;
                    g = v;
                }
            }
        }
        muc = g;
        float h = mat;
        if (g != null && (ban || nay - banT[sung] < 700)) {
            h = (float) CtNv.at2(g.x - x, g.z - z);
        } else if (vx * vx + vz * vz > .6f) {
            h = (float) CtNv.at2(vx, vz);
        }
        mat = CtNv.goc(mat + CtNv.goc(h - mat) * Math.min(1, dt * 14));
        if (g != null) {
            ngX = g.x;
            ngY = g.y + g.cao() * .55f;
            ngZ = g.z;
        } else {
            float sx = (float) Math.sin(mat), sz = (float) Math.cos(mat), l = map.tia(x, cy, z, sx, 0, sz, tam);
            ngX = x + sx * l;
            ngY = cy;
            ngZ = z + sz * l;
        }
    }

    private void banDi(long nay) {
        int g = sung;
        if (nay < banKe && banKe - nay < 3000 || nay - lanT < 420 && nay >= lanT) {
            return;
        }
        if (g == DAM) {
            dam(nay);
            return;
        }
        if (cho) {
            return;
        }
        banT[g] = nay;
        banKe = nay + cd[g];
        t.banT = nay;
        float ox = x, oy = y + 1.1f, oz = z, ax = ngX - ox, ay = ngY - oy, az = ngZ - oz, l = (float) Math.sqrt(ax * ax + az * az);
        float bx1 = ngX, by1 = ngY, bz1 = ngZ;
        int kieu = muc != null ? g : 4;
        float q = (float) Math.sqrt(l * l + ay * ay);
        if (q > TAM[g]) {                                           // qua tam sung: dan tan giua troi
            bx1 = ox + ax / q * TAM[g];
            by1 = oy + ay / q * TAM[g];
            bz1 = oz + az / q * TAM[g];
            kieu = g;
        }
        phat(toi, g, ox, oy, oz, bx1, by1, bz1, kieu, nay);
        giat = Math.min(1.6f, giat + (g == 2 ? .9f : g == 1 ? .4f : .25f));
        int gy = (int) (CtNv.at2(ax, az) * 10000), gd = (int) (CtNv.at2(ay, Math.max(.05f, l)) * 10000);
        try {
            ByteArrayOutputStream bo1 = new ByteArrayOutputStream(8);
            DataOutputStream o = new DataOutputStream(bo1);
            o.writeByte(g);
            o.writeByte(muc == null ? -1 : muc.id);
            o.writeShort(gy);
            o.writeShort(gd);
            CtGame.gui(CtGame.C_BAN, bo1.toByteArray());
        } catch (Throwable e) {
        }
        CtAm.keu(CtAm.BAN0 + g, 70);
    }

    /** dam: dong tac ngay tren may, trung hay khong may chu tinh (khu cho: cho vui, khong ai mat mau) */
    private void dam(long nay) {
        banT[DAM] = nay;
        banKe = nay + cd[DAM];
        t.banT = nay;
        float h = muc != null ? (float) CtNv.at2(muc.x - x, muc.z - z) : phang ? mat : yaw;
        if (phang) {
            mat = h;
        }
        int gy = (int) (h * 10000);
        CtGame.gui(CtGame.C_BAN, new byte[]{(byte) DAM, (byte) (muc == null ? -1 : muc.id), (byte) (gy >> 8), (byte) gy, 0, 0});
        if (muc != null) {
            float l = Math.max(.1f, (float) Math.sqrt((muc.x - x) * (muc.x - x) + (muc.z - z) * (muc.z - z))), q = Math.max(.6f, l - (muc.boss ? TO[muc.loai - 2] * .8f : .25f));
            chamDam(x + (muc.x - x) * q / l, muc.y + Math.min(1.1f, muc.cao() * .6f), z + (muc.z - z) * q / l, nay);
        }
        CtAm.keu(CtAm.DAM, 60);
    }

    /** con bao nhieu phan nghin hoi chieu (0 = xong) */
    int hoiChieu(long nay) {
        long c = chieuGiay * 1000L, d = nay - chieuT;
        return d >= c || d < 0 ? 0 : (int) ((c - d) * 1000 / c);
    }

    synchronized void chieu(long nay) {
        if (!conSong() || t.tt == T_DU || t.tt == T_GUC || sung == DAM || cho || dangCuu() || hoiChieu(nay) > 0) {
            return;
        }
        chieuT = nay;
        t.banT = nay;
        float ax = ngX - x, az = ngZ - z, l = (float) Math.sqrt(ax * ax + az * az), bx1 = ngX, bz1 = ngZ;
        float xa = phang && muc == null ? 11 : 55;                  // may Java, khong co dich: dat trong man
        if (l > xa) {
            bx1 = x + ax * xa / l;
            bz1 = z + az * xa / l;
        }
        float by = muc != null ? ngY : map.cao(bx1, bz1) + .8f;
        veChieu(toi, sung, x, y, z, bx1, by, bz1, nay);
        try {
            ByteArrayOutputStream bo1 = new ByteArrayOutputStream(8);
            DataOutputStream o = new DataOutputStream(bo1);
            o.writeByte(sung);
            o.writeByte(muc == null ? -1 : muc.id);
            o.writeShort((int) (bx1 * 100));
            o.writeShort((int) (bz1 * 100));
            CtGame.gui(CtGame.C_CHIEU, bo1.toByteArray());
        } catch (Throwable e) {
        }
        CtAm.keu(CtAm.CHIEU0 + sung, 100);
    }

    private void guiCho() {
        try {
            ByteArrayOutputStream b = new ByteArrayOutputStream(12);
            DataOutputStream o = new DataOutputStream(b);
            o.writeShort((int) (x * 100));
            o.writeShort((int) (z * 100));
            o.writeShort((int) (y * 100));
            o.writeByte((int) (mat * 40.7437f));
            o.writeByte((int) (pitch * 80));
            o.writeByte((t.tt == T_LAN ? 1 : 0) | cam << 4 | (dangCuu() ? 32 : 0));
            CtGame.gui(CtGame.C_DI, b.toByteArray());
        } catch (Throwable e) {
        }
    }

    /** xem nguoi con song ke tiep (luc bi loai) */
    void doiXem(int buoc) {
        for (int i = 1; i <= ng.length; i++) {
            int k = ((xem < 0 ? toi : xem) + i * buoc + ng.length * 4) % ng.length;
            if (k != toi && !ng[k].biLoai && !ng[k].vang && ng[k].co) {
                xem = k;
                return;
            }
        }
    }
}
