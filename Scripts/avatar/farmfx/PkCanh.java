/**
 * Poker: trang thai 1 canh. Vong lap game tao ban moi (chep), sua xong moi gan vao PokerBan.canh -> luong ve luon thay 1 canh tron ven.
 * Moi chuyen dong = moc thoi gian (…Luc) + dong ho luc ve. Chi so mang = ghe cua may chu.
 */
final class PkCanh {
    int nut, nutCu = -1, nho, lon, muNho, muLon = 2, minh;
    int la1 = -1, la2 = -1;
    /** luc bat dau chia bai, so nguoi, thu tu chia tung ghe (-1 = khong choi) */
    long chiaLuc;
    int soNguoi;
    int[] thu = {-1, -1, -1, -1, -1, -1, -1};
    /** ai ngoi ghe nay luc bat dau van: ma, ten (roi ban roi co nguoi khac / may vao ngoi thi the ten van la nguoi cu) */
    int[] ma = {-1, -1, -1, -1, -1, -1, -1};
    String[] nguoi = {"", "", "", "", "", "", ""};
    /** ghe -> cho tren man (-1 = khong choi van nay), cho -> ghe (-1 = trong) ; chot luc bat dau van. dung: kieu xep (PkCho.dung) */
    int[] cho = new int[PkTin.N], o = new int[PkTin.N];
    int dung;

    /** hu da gom: so moi, so cu, luc doi */
    int hu, huCu;
    long huLuc;
    int[] co = new int[7], viec = new int[7], con = new int[7], cuoc = new int[7], cuocCu = new int[7];
    long[] viecLuc = new long[7], cuocLuc = new long[7];
    int[] viecSo = new int[7];
    /** nuoc cuoi cung cua vong: may chu xoa ngay khi mo la moi -> giu nhan lai toi luc nhanHet cho kip doc */
    int[] nhanCu = new int[7];
    long[] nhanLuc = new long[7], nhanHet = new long[7];
    /** luc vao van: nguoi truot tu cho ngoi o phong cho toi cho choi */
    long vaoLuc;

    int luot = -1, msDay = 1000, luotSo, can, tu, den, x2, nua, ca, buoc = 1;
    long han, luotLuc;

    int soChung;
    int[] chung = new int[5];
    long[] chungLuc = new long[5];
    /** ten bai cua minh: moi (hien tu luc tenLuc), cu */
    String ten = "", tenCu = "";
    int chinh;
    long tenLuc;

    /** bai nguoi khac da lat */
    int[] lat1 = {-1, -1, -1, -1, -1, -1, -1}, lat2 = {-1, -1, -1, -1, -1, -1, -1}, pt = {-1, -1, -1, -1, -1, -1, -1}, nam = new int[7], thang = new int[7];
    long[] latLuc = new long[7];
    /** co hoi thang truoc khi la moi mo ra : hien toi luc ptLuc */
    int[] ptCu = {-1, -1, -1, -1, -1, -1, -1};
    long ptLuc;
    String[] tenLat = {"", "", "", "", "", "", ""};
    /** luc lam sang 5 la + nguoi thang ; 0 = chua */
    long soLuc;
    /** ghe an hu ma khong phai lat bai */
    int an = -1;
    /** loai bai cua nguoi thang (chu tren ruy bang) */
    int loaiThang;
    /** ket qua: -1 chua co ; tien doi tung ghe */
    int ket = -1;
    int[] doi = new int[7];
    long ketLuc;

    PkCanh chep() {
        PkCanh m = new PkCanh();
        m.nut = nut;
        m.nutCu = nutCu;
        m.nho = nho;
        m.lon = lon;
        m.muNho = muNho;
        m.muLon = muLon;
        m.minh = minh;
        m.la1 = la1;
        m.la2 = la2;
        m.chiaLuc = chiaLuc;
        m.soNguoi = soNguoi;
        m.thu = thu;
        m.ma = ma;
        m.nguoi = nguoi;
        m.cho = cho;
        m.o = o;
        m.dung = dung;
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
        m.nhanCu = c(nhanCu);
        m.nhanLuc = c(nhanLuc);
        m.nhanHet = c(nhanHet);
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
        m.soChung = soChung;
        m.chung = c(chung);
        m.chungLuc = c(chungLuc);
        m.ten = ten;
        m.tenCu = tenCu;
        m.chinh = chinh;
        m.tenLuc = tenLuc;
        m.lat1 = c(lat1);
        m.lat2 = c(lat2);
        m.pt = c(pt);
        m.ptCu = c(ptCu);
        m.ptLuc = ptLuc;
        m.nam = c(nam);
        m.thang = c(thang);
        m.latLuc = c(latLuc);
        m.tenLat = new String[tenLat.length];
        System.arraycopy(tenLat, 0, m.tenLat, 0, tenLat.length);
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

    boolean tatTay(int i) {
        return (co[i] & 4) != 0;
    }

    /** ghe i thang van nay (da biet) */
    boolean thang(int i) {
        return thang[i] > 0 || an == i;
    }
}
