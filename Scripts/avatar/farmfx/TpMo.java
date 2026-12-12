import java.io.DataInputStream;
import javax.microedition.rms.RecordStore;
import main.GameMidlet;

/**
 * Thanh pho dang mo (danh sach "Chon T. Pho" luc dang nhap). May chu quan ly thanh pho nao dang mo (trang quan tri),
 * gui cho app o lenh 119 muc con 10; app luu lai (RMS "avatarTpMo") va chi hien thanh pho dang mo. App bao thanh pho da
 * chon cho may chu o chuoi thu 3 cua lenh -17: "tp=5;ban=21;hd=1" (ma = vi tri trong danh sach goc cua app).
 *
 * PatchFarmFx: cx.b() "getstatic ae.j" -> tin(); dau ez.a(), ez.e(), main.a.c() -> nap(); DauTruong.tin muc con 10 -> nhan().
 * Chi ap dung cho danh sach tieng Viet (GameMidlet.a[0]).
 */
public final class TpMo {
    /** so ban giao (may chu: Session.banApp) */
    public static final int BAN = 58;      // ban 58: ban ca ve lai (nen bien nhieu chi tiet, 10 sung moi + canh vo, nut tron THOAT / AUTO / CHAT, tru - sung - cong). Truoc: BAN = 57;      // ban 57: cho ngoi thu cuoi theo vi tri quan tri chinh (dy cua mon), hao quang duoi chan nhan theo dy >= -31. Truoc: BAN = 56;      // ban 56: nut X cua bang do / shop / ruong nam gon trong khung, goc tren phai. Truoc: BAN = 55;      // ban 55: ban doc bat ban phim ao - bang do van 8 cot, so hang theo chieu cao man con lai. Truoc: BAN = 54;      // ban 54: Menu xoay luon to xanh o dang chon (truoc day nha tay la mat mau). Truoc: BAN = 53;      // ban 53: bang do / ruong / shop rong hon - ban ngang luoi Ruong do hien du 3 hang, ban doc net cao 8 cot + cao them 3 hang. Truoc: BAN = 52;      // ban 52: hop qua Giang sinh chuyen ve khu su kien (ban do 0), ben phai cay thong Noel. Truoc: BAN = 51;      // ban 51: Giang sinh - rung xa giu anh goc + tuyet phu dan o chan, nong trai khong phu tuyet cay trong, them hop qua canh cay thong. Truoc: BAN = 50;      // ban 50: ban doc - nut Xuong thu ra goc phai duoi hang nut. Truoc: BAN = 49;      // ban 49: ban dem canh 3D tu toa sang. Truoc: BAN = 48;      // ban 48: canh 3D ve kieu khoi noi (sang nhu trong menu), an nut Xuong thu khi mo menu. Truoc: BAN = 47;      // ban 47: canh nguoi cuoi nhin ngang nhat quan (khong con manh ve nguyen anh). Truoc: BAN = 46;      // ban 46: nut Xuong thu / Goi thu (XuongThu). Truoc: BAN = 45;      // ban 45 (quan tri 09/12): nguoi cuoi ve nguyen canh khong cat, canh 3D nhun theo nhip vo + sao roi. Truoc: BAN = 44;      // ban 44 (so 43 da dung cho ban huy; quan tri 08/12 21:22 'bam vo ruong do no hien 2 nguoi'): menu bieu tuong khong ve lai nguoi dang cuoi thu. Truoc: BAN = 42;      // ban 42 (quan tri 08/12 17:22 'xe rach xong van chua muot', 17:23 'canh bi loe qua'): hinh thu cuoi chua tai xong thi an ca nguoi cuoi (ThuMuot.anNguoi - het canh nguoi ngoi lo lung roi thu moi hien), 100 canh 3D ve nguyen ban 0x4855 (khong chong them khoi noi / quang sang cua may ve HD); ban 41 (quan tri 08/12 15:28 'nhin ngang on nha, lam thu di', 15:37 'phai nhan vat cua game va ve lai kieu day'): nguoi dang cuoi thu ve THAN NGOI NHIN NGANG (NgoiNgang: khuon ve bang code to theo mau ao / quan / giay / da cua do dang mac, dau giu hinh game goc; khong ve lop truoc cua thu de len chan); ban 40 (quan tri gui anh mau + huong dan chinh tu the thu cuoi): diem ngoi rieng tung thu di dat (ThuMuot.YEN_DAT), nguoi cuoi ha 1 diem vao yen (NANG 32), lop than truoc cua thu di dat ve lai (che cho tiep xuc), canh nguoi dang cuoi kieu nhin ngang - 2 canh moc sau lung xoe ve phia duoi thu, nam sau than thu (HdUi.veCanhNghieng); lop sau thu ve truoc mon than dau tien (canh / hao quang sau thu); ban 39: 20 thu cuoi bay (dai anh B0 31400 / khung muot MUOT3 -25960, co lop truoc, nhip theo toc do game) + 100 canh 3D (dai F -26600..-26001), canh nguoi dang cuoi vo cung nhip thu (ThuMuot.khungCanh), hao quang vong / hoa duoi chan ve o mat dat khi cuoi (vongDat); thu cuoi that chay theo TOC DO GAME (chan buoc khop quang duong di that, dung yen tho theo Toc do game - ThuMuot.khungCuoi / SAI), nguoi cuoi ngoi dang chan tren yen (khung dung / dong tac, than duoi mat yen khong ve - HdUi.vePhan cat o ThuMuot.CAT; bo lop truoc che chan cua thu di dat - truoc day dung sau yen) va theo mat yen nhun / xo tung khung di (YEN_X / YEN_Y), lop sau thu ve truoc mon lop 4 tro len (ThuMuot.veSauCho tu HdUi.vePhan) -> canh de len thu nhu cu, hao quang nam sau thu; ban 38: hieu ung xe rach khong gian luc nhan vat xuat hien trong khu (VaoKhu, HdUi.kieu 12 / hd3d.c hd_khe; may chu bat cho nguoi cuoi thu cuoi that / moi nguoi / tat), hao quang chuyen dong (HaoQuang: phap phong + sang + dai sang quet o may HD, sao lap lanh moi ban), vao Dau Truong tu San bay dung dau san (DauTruong.capNhat kiem 3 giay dau, truoc day dung (3, 4) sat Trong tai - Tu danh khong chay), Tien ich > Toc do game chon thang (TocDo.tuMayChu, kenh 119 muc 59 / 60); ban 37: 10 CHU DE MOI 7..16 (Tet, Nam moi 2027 - phao hoa, Keo ngot, Hoa anh dao, Trung thu, Mua he bien, Mua thu, Thieu nhi, Dai duong - nuoc bien + tia nang (th_nuoc 1 mang do dam, vector hoa), Rung than tien) phu kin ban do: vat to giua Cong vien, vat tu dat khap cac khu (HdTrangTri.boVat), nen rai chi tiet (th_tet_nen), cay doi mau / ra hoa / ket tim (hd_post); nang cap chu de 2..6 len kieu phu kin (cay tinh yeu, banh kem khong lo, thap hoa, mam cung co hon...), chu de 5 bao xuong may ve (chuDeVe); ban 36: THU CUOI THAT (ThuMuot.cuoiTruoc / cuoiSau: nguoi ngoi tren lung thu, thu di duoi dat + vay canh 12 khung muot, lop truoc che chan nguoi; anh thu 3D ve nguyen ban 0x4855 - khong khoi noi / bong do, nguoi cuoi khong do bong), chu de Giang sinh phu kin ban do (o gach / duong dat / mai nha / vat trang tri phu tuyet, dom tuyet), vat giua quang truong Cong vien theo chu de (cay thong to / bi khong lo / dau lau), chu de may chu bao 0..31 (0x4F), anh mutable nhuom theo chu de (0x4E); ban 35: Kho hang co nut "Ban" cho o nong san dac biet (PatchFarmFx.nutBanDacBiet: Khoai tay / Bap... tu may chu lan 103, qua khe, mon nau) - truoc day ban HD khong ban duoc cac o nay; ban 34: Bau cua ket thuc van doc them 5 so tien that (may chu lan 99) -> nguoi tren 2,1 ty xu bong bong hien dung so thang / thua (truoc day hien 0), bong bong song bai kep trong man hinh va ve tren o cuoc (BauCuaFx); ban 33: bo han di cheo tren ban phim ao (KeyTap.diCheo = 0), bo ki hieu roi ban / nut Roi ban, o chon cua luoi do to xanh, cham sau ten lui xa, doi kich thuoc man trong phong OnGame thi xep lai nguoi ngoi (NutPhong.xepLai); ban 32: bien MUA rieng cua chuong ga vit (ChuongGa), o dang chon cua menu bieu tuong to mau thay vien do, phong OnGame co nut ban phim ao / chat / roi ban (NutPhong, HD: nut Roi ban), Bau cua dung o so chip may chu cho (6) + ta nhieu o trong 1 luot; ban 31: bo 4 dau tam giac di cheo tren ban phim; ban 30: ban ca v7 doi canh nen (S_CANH); ban 29: vit tren ho cong vien boi qua lai (VitBoi); ban 28: Bau cua ve nguoi ngoi truoc, 6 o sau (canh to khong che o); ban 27: ban ca v6 (12 loai moi 32..43, thanh "da ban / can"); ban 26: bieu tuong thu hai truoc ten (lan 73 = 23: o Ban ca / Tai xiu trong sanh OnGame; lan 67 = 22)
    /** mo san khi chua tung noi may chu: Dieu Ky (5), Mong Mo (6) */
    static final int[] MAC_DINH = {5, 6};

    static String[][] gA, gB;
    static int[][] gC;
    static int soTp;
    static byte[] mo;
    static int[][] maTheo;
    static boolean xong;
    static int chon = -1;

    private TpMo() {
    }

    public static synchronized void nap() {
        if (xong) {
            return;
        }
        xong = true;
        try {
            gA = GameMidlet.a[0];
            gB = GameMidlet.b[0];
            gC = GameMidlet.c[0];
            soTp = 0;
            for (int r = 0; r < gA.length; r++) {
                soTp += gA[r].length - 1;
            }
            mo = new byte[soTp];
            byte[] luu = doc();
            if (luu != null && luu.length == soTp) {
                System.arraycopy(luu, 0, mo, 0, soTp);
            } else {
                for (int i = 0; i < MAC_DINH.length; i++) {
                    if (MAC_DINH[i] < soTp) {
                        mo[MAC_DINH[i]] = 1;
                    }
                }
            }
            apDung();
        } catch (Throwable t) {
            gA = null;
        }
    }

    /** dung lai GameMidlet.a/b/c[0] chi gom thanh pho dang mo (xu so khong con thanh pho nao thi bo luon) */
    static void apDung() {
        if (gA == null) {
            return;
        }
        boolean co = false;
        for (int i = 0; i < soTp; i++) {
            co |= mo[i] != 0;
        }
        int nr = 0, id = 0;
        int[] dem = new int[gA.length];
        for (int r = 0; r < gA.length; r++) {
            for (int j = 1; j < gA[r].length; j++, id++) {
                if (!co || mo[id] != 0) {
                    dem[r]++;
                }
            }
            if (dem[r] > 0) {
                nr++;
            }
        }
        String[][] a = new String[nr][];
        String[][] b = new String[nr][];
        int[][] c = new int[nr][];
        int[][] ma = new int[nr][];
        int k = 0;
        id = 0;
        for (int r = 0; r < gA.length; r++) {
            if (dem[r] == 0) {
                id += gA[r].length - 1;
                continue;
            }
            a[k] = new String[dem[r] + 1];
            b[k] = new String[dem[r]];
            c[k] = new int[dem[r]];
            ma[k] = new int[dem[r]];
            a[k][0] = gA[r][0];
            int n = 0;
            for (int j = 1; j < gA[r].length; j++, id++) {
                if (!co || mo[id] != 0) {
                    a[k][n + 1] = gA[r][j];
                    b[k][n] = gB[r][Math.min(j - 1, gB[r].length - 1)];
                    c[k][n] = gC[r][Math.min(j - 1, gC[r].length - 1)];
                    ma[k][n] = id;
                    n++;
                }
            }
            k++;
        }
        GameMidlet.a[0] = a;
        GameMidlet.b[0] = b;
        GameMidlet.c[0] = c;
        maTheo = ma;
        // giu cho dang chon (noi lai sau khi rot mang dung lai thanh pho cu neu con mo); khong con thi ve thanh pho dau
        try {
            if (ez.a != null) {
                int r0 = 0, n0 = -1;
                for (int r = 0; r < ma.length; r++) {
                    for (int n = 0; n < ma[r].length; n++) {
                        if (ma[r][n] == chon) {
                            r0 = r;
                            n0 = n;
                        }
                    }
                }
                ez e = ez.a;
                hj h = e;
                if (n0 >= 0) {
                    e.b = r0;
                    h.ar = n0 + 1;
                } else {
                    if (e.b >= ma.length) {
                        e.b = 0;
                    }
                    if (h.ar - 1 >= ma[e.b].length) {
                        h.ar = h.ar > 0 ? 1 : 0;
                    }
                }
                if (main.a.r == e) {
                    e.e();
                }
            }
        } catch (Throwable t) {
        }
    }

    /**
     * Muc trong MENU do may chu dat (Chuc nang, Hoi nhom...): app goc gui vi tri muc (0, 1, 2...) bang lenh -61, trung voi so
     * 1..4 cua tam bien Bang xep hang. Muc tu thu 2 tro di gui 100 + vi tri de may chu phan biet duoc.
     */
    public static int maLenh(int viTri) {
        return viTri >= 1 ? 100 + viTri : viTri;
    }

    /** Truong dua pet: 9 muc cuoc (ban goc 100..50.000); o cuoi -1 = "So khac" (may chu mo o nhap so xu) */
    public static int[] chipDua(int[] goc) {
        return new int[] { 1000, 5000, 10000, 50000, 100000, 500000, 1000000, 5000000, -1 };
    }

    /** chu tren nut muc cuoc */
    public static String nhanChip(int v) {
        if (v == -1) {
            return "Khac";
        }
        if (v >= 1000000 && v % 1000000 == 0) {
            return (v / 1000000) + "tr";
        }
        if (v >= 1000 && v % 1000 == 0) {
            return (v / 1000) + "k";
        }
        return String.valueOf(v);
    }

    /** chuoi thu 3 cua lenh -17 */
    public static String tin() {
        return "tp=" + ma() + ";ban=" + BAN + ";hd=" + (HdUi.hd() ? 1 : 0);
    }

    /** chuoi phien ban trong lenh dang nhap: dang nhap lai tren ket noi cu (khong gui lai -17) van bao dung thanh pho moi chon */
    public static String dangNhap() {
        return "2.5.8;tp=" + ma();
    }

    /** ma thanh pho dang chon tren man "Chon T. Pho" (-1 = khong ro) */
    static int ma() {
        int id = -1;
        try {
            nap();
            if (dm.b().b[4] == 0 && maTheo != null) {
                ez e = ez.b();
                hj h = e;
                int r = e.b, n = h.ar - 1;
                if (n < 0) {
                    n = 0;
                }
                if (r >= 0 && r < maTheo.length && n < maTheo[r].length) {
                    id = maTheo[r][n];
                }
            }
        } catch (Throwable t) {
        }
        chon = id;
        return id;
    }

    /** lenh 119 muc con 10: [so thanh pho][co mo x so] */
    public static void nhan(DataInputStream d) {
        try {
            nap();
            int n = d.readByte();
            byte[] m = new byte[n];
            for (int i = 0; i < n; i++) {
                m[i] = d.readByte();
            }
            if (gA == null || n != soTp) {
                return;
            }
            boolean khac = false, co = false;
            for (int i = 0; i < n; i++) {
                khac |= (m[i] != 0) != (mo[i] != 0);
                co |= m[i] != 0;
            }
            if (!khac || !co) {
                return;
            }
            mo = m;
            ghi(m);
            apDung();
        } catch (Throwable t) {
        }
    }

    static byte[] doc() {
        try {
            RecordStore rs = RecordStore.openRecordStore("avatarTpMo", true);
            byte[] b = rs.getNumRecords() > 0 ? rs.getRecord(1) : null;
            rs.closeRecordStore();
            return b;
        } catch (Throwable t) {
            return null;
        }
    }

    static void ghi(byte[] b) {
        try {
            RecordStore rs = RecordStore.openRecordStore("avatarTpMo", true);
            if (rs.getNumRecords() > 0) {
                rs.setRecord(1, b, 0, b.length);
            } else {
                rs.addRecord(b, 0, b.length);
            }
            rs.closeRecordStore();
        } catch (Throwable t) {
        }
    }
}
