/**
 * To 3 Cay (ban 68): trang thai 1 canh. Vong lap game tao ban moi (chep), sua xong moi gan vao BaCayBan.canh -> luong ve luon thay 1 canh tron ven.
 * Moi chuyen dong = moc thoi gian (…Luc) + dong ho luc ve. Chi so mang = ghe cua may chu.
 */
final class T3Canh {
    /** ghe chia bai (van nay, van truoc), ga moi nguoi bo dau van, ghe cua minh */
    int nut, nutCu = -1, ga = 1, minh;
    /** chip moi nguoi co luc dau van = muc cuoc */
    int von = 1;
    /** 3 la cua minh */
    int[] la = {-1, -1, -1};
    /** luc bat dau chia bai, so nguoi, thu tu chia tung ghe (-1 = khong choi) */
    long chiaLuc;
    int soNguoi;
    int[] thu = {-1, -1, -1, -1};
    /** ai ngoi ghe nay luc bat dau van: ma, ten (roi ban roi co nguoi khac / may vao ngoi thi the ten van la nguoi cu) */
    int[] ma = {-1, -1, -1, -1};
    String[] nguoi = {"", "", "", ""};

    /** hu da gom: so moi, so cu, luc doi */
    int hu, huCu;
    long huLuc;
    int[] co = new int[4], viec = new int[4], con = new int[4], cuoc = new int[4], cuocCu = new int[4];
    long[] viecLuc = new long[4], cuocLuc = new long[4];
    int[] viecSo = new int[4];
    /** luc vao van: nguoi truot tu cho ngoi o phong cho toi cho choi */
    long vaoLuc;

    int luot = -1, msDay = 1000, luotSo, can, tu, den, x2, nua, ca, buoc = 1;
    long han, luotLuc;

    /** ten bai cua minh (hien sau khi nan xong la thu ba) */
    String ten = "";

    /** bai da lat luc so: [ghe * 3 + la] ; -1 = chua lat ; chip an hu */
    int[] lat = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, thang = new int[4];
    long[] latLuc = new long[4];
    String[] tenLat = {"", "", "", ""};
    /** luc lam sang bai thang + nguoi thang ; 0 = chua */
    long soLuc;
    /** ghe an hu ma khong phai lat bai */
    int an = -1;
    /** hang chu tren ruy bang: ten bai cua nguoi thang (T3Ve.ruy) */
    int loaiThang;
    /** ket qua: -1 chua co ; tien doi tung ghe */
    int ket = -1;
    int[] doi = new int[4];
    long ketLuc;

    T3Canh chep() {
        T3Canh m = new T3Canh();
        m.nut = nut;
        m.nutCu = nutCu;
        m.ga = ga;
        m.von = von;
        m.minh = minh;
        m.la = la;
        m.chiaLuc = chiaLuc;
        m.soNguoi = soNguoi;
        m.thu = thu;
        m.ma = ma;
        m.nguoi = nguoi;
        m.hu = hu;
        m.huCu = huCu;
        m.huLuc = huLuc;
        m.co = c(co);
        m.viec = c(viec);
        m.con = c(con);
        m.cuoc = c(cuoc);
        m.cuocCu = c(cuocCu);
        m.viecLuc = c(viecLuc);
        m.cuocLuc = c(cuocLuc);
        m.viecSo = c(viecSo);
        m.vaoLuc = vaoLuc;
        m.luot = luot;
        m.msDay = msDay;
        m.luotSo = luotSo;
        m.can = can;
        m.tu = tu;
        m.den = den;
        m.x2 = x2;
        m.nua = nua;
        m.ca = ca;
        m.buoc = buoc;
        m.han = han;
        m.luotLuc = luotLuc;
        m.ten = ten;
        m.lat = c(lat);
        m.thang = c(thang);
        m.latLuc = c(latLuc);
        m.tenLat = new String[]{tenLat[0], tenLat[1], tenLat[2], tenLat[3]};
        m.soLuc = soLuc;
        m.an = an;
        m.loaiThang = loaiThang;
        m.ket = ket;
        m.doi = c(doi);
        m.ketLuc = ketLuc;
        return m;
    }

    private static int[] c(int[] a) {
        int[] b = new int[a.length];
        System.arraycopy(a, 0, b, 0, a.length);
        return b;
    }

    private static long[] c(long[] a) {
        long[] b = new long[a.length];
        System.arraycopy(a, 0, b, 0, a.length);
        return b;
    }

    /** ghe i con tranh hu */
    boolean trong(int i) {
        return (co[i] & 2) != 0;
    }

    boolean choi(int i) {
        return (co[i] & 1) != 0;
    }

    /** ghe i da lat bai */
    boolean lat(int i) {
        return lat[i * 3] >= 0;
    }

    boolean tatTay(int i) {
        return (co[i] & 4) != 0;
    }

    /** ghe i thang van nay (da biet) */
    boolean thang(int i) {
        return thang[i] > 0 || an == i;
    }
}
