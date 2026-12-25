import java.io.DataInputStream;

/** To 3 Cay: 1 goi tin da doc xong (luong mang doc, vong lap game lam theo thu tu). Mo ta tung goi: dau lop BaCay cua may chu */
final class T3Tin {
    static final int DI = 1, SO = 4, AN = 5, ROI = 6, LUOT = 7, KET = 51;

    int loai;
    /** luc nhan (ms) */
    long nhan;
    int ghe = -1, viec, them, hu, traLai;
    /** nguoi so bai / ket qua: ghe, 3 la [thu tu * 3 + la], ten bai, chip an / tien doi */
    int k;
    int[] lg = new int[T3Canh.GHE], la = new int[T3Canh.GHE * 3], tien = new int[T3Canh.GHE];
    String[] lt = new String[T3Canh.GHE];

    /** trang thai chung (tt = false: goi khong kem) */
    boolean tt;
    int chip;
    int[] co = new int[T3Canh.GHE], tv = new int[T3Canh.GHE], con = new int[T3Canh.GHE], cuoc = new int[T3Canh.GHE];
    int luot = -1, msDay, msCon, luotSo, can, tu, den, x2, nua, ca, buoc;

    /** ghe la: nem loi -> KhungBan.a(jr) bo ca goi, luong mang van chay */
    static int ghe(DataInputStream d) throws Exception {
        int g = d.readByte();
        if (g < 0 || g >= T3Canh.GHE) {
            throw new Exception("ghe " + g);
        }
        return g;
    }

    static int la(DataInputStream d) throws Exception {
        int c = d.readByte();
        if (c < 0 || c > 51) {
            throw new Exception("la " + c);
        }
        return c;
    }

    /** goi 101 sau byte muc */
    static T3Tin doc(int muc, DataInputStream d) throws Exception {
        T3Tin t = new T3Tin();
        t.loai = muc;
        t.nhan = PkGio.nay();
        switch (muc) {
            case DI:
                t.ghe = ghe(d);
                t.viec = d.readByte();
                t.them = d.readInt();
                break;
            case SO:
                t.hu = d.readInt();
                t.k = so(d);
                for (int i = 0; i < t.k; i++) {
                    t.lg[i] = ghe(d);
                    for (int j = 0; j < 3; j++) {
                        t.la[i * 3 + j] = la(d);
                    }
                    t.lt[i] = d.readUTF();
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
        if (k < 0 || k > T3Canh.GHE) {
            throw new Exception("so " + k);
        }
        return k;
    }

    void trangThai(DataInputStream d) throws Exception {
        chip = d.readInt();
        for (int i = 0; i < T3Canh.GHE; i++) {
            co[i] = d.readByte();
            tv[i] = d.readByte();
            con[i] = d.readInt();
            cuoc[i] = d.readInt();
        }
        luot = d.readByte();
        if (luot >= T3Canh.GHE) {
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
    static T3Tin ket(DataInputStream d) throws Exception {
        T3Tin t = new T3Tin();
        t.loai = KET;
        t.nhan = PkGio.nay();
        t.viec = d.readByte();
        t.hu = d.readInt();
        t.k = so(d);
        for (int i = 0; i < t.k; i++) {
            t.lg[i] = ghe(d);
            d.readByte();
            t.tien[i] = d.readInt();
        }
        return t;
    }
}
