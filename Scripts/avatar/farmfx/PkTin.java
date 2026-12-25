import java.io.DataInputStream;

/** Poker: 1 goi tin da doc xong (luong mang doc, vong lap game lam theo thu tu). Mo ta tung goi: dau lop Poker cua may chu */
final class PkTin {
    /** so ghe cua ban (ban 72: 7) ; so ghe trong goi la byte 0..6 */
    static final int N = 7;
    static final int DI = 1, MO = 2, LAT = 3, SO = 4, AN = 5, ROI = 6, LUOT = 7, KET = 51;

    int loai;
    /** luc nhan (ms) */
    long nhan;
    int ghe = -1, viec, them, hu, traLai;
    /** la chung moi mo */
    int[] la = new int[0];
    /** bai cua minh (null = khong gui kem) */
    String ten;
    int chinh;
    /** nguoi lat bai / so bai / ket qua: ghe, 2 la, ten bai, phan tram hoac 5 la, chip an / tien doi */
    int k;
    int[] lg = new int[N], la1 = new int[N], la2 = new int[N], so = new int[N], tien = new int[N];
    String[] lt = new String[N];

    /** trang thai chung (tt = false: goi khong kem) */
    boolean tt;
    int chip;
    int[] co = new int[N], tv = new int[N], con = new int[N], cuoc = new int[N];
    int luot = -1, msDay, msCon, luotSo, can, tu, den, x2, nua, ca, buoc;

    static int ghe(DataInputStream d) throws Exception {
        int g = d.readByte();
        if (g < 0 || g >= N) {
            throw new Exception("ghe " + g);
        }
        return g;
    }

    private static int la(DataInputStream d) throws Exception {
        int c = d.readByte();
        if (c < 0 || c > 51) {
            throw new Exception("la " + c);
        }
        return c;
    }

    /** goi 101 sau byte muc */
    static PkTin doc(int muc, DataInputStream d) throws Exception {
        PkTin t = new PkTin();
        t.loai = muc;
        t.nhan = PkGio.nay();
        switch (muc) {
            case DI:
                t.ghe = ghe(d);
                t.viec = d.readByte();
                t.them = d.readInt();
                break;
            case MO: {
                int n = d.readByte();
                if (n < 1 || n > 5) {
                    throw new Exception("mo " + n);
                }
                t.la = new int[n];
                for (int i = 0; i < n; i++) {
                    t.la[i] = la(d);
                }
                t.ten = d.readUTF();
                t.chinh = d.readByte();
                t.lat(d);
                break;
            }
            case LAT:
                t.lat(d);
                break;
            case SO:
                t.hu = d.readInt();
                t.k = so(d);
                for (int i = 0; i < t.k; i++) {
                    t.lg[i] = ghe(d);
                    t.la1[i] = la(d);
                    t.la2[i] = la(d);
                    t.lt[i] = d.readUTF();
                    t.so[i] = d.readByte();
                    t.tien[i] = d.readInt();
                }
                break;
            case AN:
                t.ghe = ghe(d);
                t.hu = d.readInt();
                t.traLai = d.readInt();
                break;
            case ROI:
                t.ghe = ghe(d);
                t.them = d.readInt();
                break;
            case LUOT:
                break;
            default:
                throw new Exception("muc " + muc);
        }
        t.trangThai(d);
        return t;
    }

    private static int so(DataInputStream d) throws Exception {
        int k = d.readByte();
        if (k < 0 || k > N) {
            throw new Exception("so " + k);
        }
        return k;
    }

    private void lat(DataInputStream d) throws Exception {
        k = so(d);
        for (int i = 0; i < k; i++) {
            lg[i] = ghe(d);
            la1[i] = la(d);
            la2[i] = la(d);
            lt[i] = d.readUTF();
            so[i] = d.readByte();
        }
    }

    void trangThai(DataInputStream d) throws Exception {
        chip = d.readInt();
        for (int i = 0; i < N; i++) {
            co[i] = d.readByte();
            tv[i] = d.readByte();
            con[i] = d.readInt();
            cuoc[i] = d.readInt();
        }
        luot = d.readByte();
        if (luot >= N) {
            throw new Exception("luot " + luot);
        }
        msDay = d.readInt();
        msCon = d.readInt();
        luotSo = d.readInt();
        can = d.readInt();
        tu = d.readInt();
        den = d.readInt();
        x2 = d.readInt();
        nua = d.readInt();
        ca = d.readInt();
        buoc = d.readInt();
        if (msDay < 1000) {
            msDay = 1000;
        }
        if (buoc < 1) {
            buoc = 1;
        }
        tt = true;
    }

    /** goi 51 */
    static PkTin ket(DataInputStream d) throws Exception {
        PkTin t = new PkTin();
        t.loai = KET;
        t.nhan = PkGio.nay();
        t.viec = d.readByte();
        t.hu = d.readInt();
        t.k = so(d);
        for (int i = 0; i < t.k; i++) {
            t.lg[i] = ghe(d);
            t.so[i] = d.readByte();
            t.tien[i] = d.readInt();
        }
        return t;
    }
}
