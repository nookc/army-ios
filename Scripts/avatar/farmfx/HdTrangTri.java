import java.util.Vector;

import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;
import javax.microedition.rms.RecordStore;

/**
 * Ban "Avatar 250 HD": vat trang tri / cho chup anh do app tu ve (anh x4 trong jar: hdx/p_<ten>.png), dat theo ban do va
 * theo chu de quan tri chon (HdUi.chuDe). Moi vat la 1 HdVat (vat the ban do) chen vao ir.l dung thu tu chieu sau.
 * Bang HdViTri.VT: {ma ban do, chu de (-1 = vat chung: co khi quan tri bat chu de 1..5, 1..4 = chi chu de do), so anh, x, y}
 * Quan tri tat chu de (0) -> chi con vat loai -2 (cong nong trai moi - thay han cong cu), con lai nhu game goc.
 * (x, y = diem CHAN GIUA cua vat, don vi ban do: 1 o = 24).
 * capNhat() duoc goi moi khung (HdUi.nenTg): ban do / chu de doi, hoac game nap lai ban do (xoa ir.l) thi dat lai.
 */
public final class HdTrangTri {
    private HdTrangTri() {
    }

    static final String[] TEN = HdViTri.TEN;

    /** so dom lap lanh ve them tren vat (theo ten), 0 = khong */
    static int lapLanh(String ten) {
        if (ten.startsWith("day_") || ten.startsWith("cong_") && ten.charAt(5) <= '9') {
            return 2;                                       // app 74: day giang, cong chao
        }
        if (ten.equals("cay_den")) {
            return 8;
        }
        if (ten.equals("cay_thong_to") || ten.equals("cay_bang") || ten.equals("mai_to") || ten.equals("bang_2027")) {
            return 9;                                       // ban 35: cay thong to giua Cong vien; ban 36: cay thong bang
        }
        if (ten.equals("pha_le") || ten.equals("den_sao") || ten.equals("gian_phao") || ten.equals("keo_mut_cao") || ten.equals("hoa_pha_le") || ten.equals("nam_sang")
                || ten.equals("den_tien") || ten.equals("nen_tim") || ten.equals("lo_hoa_vang")) {
            return 2;
        }
        if (ten.equals("cay_thong") || ten.equals("cong_tim") || ten.equals("den_ong_sao_to") || ten.equals("nha_nam") || ten.equals("lau_dai_bien")
                || ten.equals("cay_tinh_yeu") || ten.equals("banh_kem_to") || ten.equals("thap_hoa")) {
            return 5;
        }
        if (ten.equals("den_tang")) {
            return 6;                                       // app 86: Pho den long
        }
        if (ten.equals("nha_keo") || ten.equals("vong_quay_ngua") || ten.equals("dai_phun") || ten.equals("bi_to") || ten.equals("chu_love") || ten.equals("khung_anh") || ten.equals("qua_cau")) {
            return 3;
        }
        return 0;
    }

    /** vat tu ve nao la nguon sang ban dem (HdVat.den) */
    static int denCua(String ten) {
        if (ten.startsWith("day_") || ten.startsWith("cong_") && ten.charAt(5) <= '9') {
            return 3;
        }
        if (ten.equals("cay_den")) {
            return 1;
        }
        if (ten.equals("den_long") || ten.equals("cay_thong") || ten.equals("cay_thong_to") || ten.equals("cay_bang") || ten.equals("cong_tim") || ten.equals("chu_love") || ten.equals("cong_bong")
                || ten.equals("mai_to") || ten.equals("den_long_tet") || ten.equals("den_long_nho") || ten.equals("bang_tet")
                || ten.equals("bang_2027") || ten.equals("den_sao") || ten.equals("nha_keo") || ten.equals("den_da") || ten.equals("den_giay")
                || ten.equals("den_ong_sao_to") || ten.equals("den_ca_chep") || ten.equals("den_sao_nho") || ten.equals("mam_banh")
                || ten.equals("nha_nam") || ten.equals("nam_sang") || ten.equals("den_tien") || ten.equals("dom_dom_lo") || ten.equals("lau_dai_bien")
                || ten.equals("cong_hoa") || ten.equals("khung_anh") || ten.equals("cay_tinh_yeu") || ten.equals("banh_kem_to") || ten.equals("nen_tim")
                || ten.equals("den_long_trang") || ten.equals("xe_bong_ngo") || ten.equals("den_tang") || ten.equals("cot_den_mau") || ten.equals("den_sen_to")
                || ten.equals("den_sen") || ten.equals("den_sen_vang") || ten.equals("den_xanh") || ten.equals("den_tim") || ten.equals("xich_du_den")) {
            return 3;
        }
        if (ten.equals("nen") || ten.equals("bi_ngo") || ten.equals("bi_to") || ten.equals("bi_khong_lo") || ten.equals("dau_lau_to") || ten.equals("bi_chong") || ten.equals("bu_nhin_bi")
                || ten.equals("vac_thuoc") || ten.equals("qua_cau") || ten.equals("lo_hoa_vang") || ten.equals("mam_cung") || ten.equals("bat_huong")) {
            return 2;
        }
        return 0;
    }

    /** app 74: vat nao dua theo gio (HdVat.lay): 4 cay, hoa, chum bong; 5 day giang; 6 mon treo tren cot den */
    static int layCua(String ten) {
        if (ten.startsWith("day_")) {
            return 5;
        }
        if (ten.startsWith("tr_")) {
            return 6;
        }
        String[] c = {"mai_to", "dao_chau", "chau_quat", "anh_dao_to", "chau_anh_dao", "cay_phong_to", "cay_tinh_yeu", "cay_bang", "cay_thong", "cay_thong_to", "thong_tuyet",
                "huong_duong", "rong_bien", "chau_tulip", "hoa_pha_le", "bong_tim", "chum_bong", "dua_bien_to", "khi_cau", "cay_keo_bong", "keo_bong_gon", "tu_cau", "tu_cau_hong"};
        for (int i = 0; i < c.length; i++) {
            if (c[i].equals(ten)) {
                return 4;
            }
        }
        return 0;
    }

    private static Image[] kheAnh = new Image[5];
    private static boolean[] kheThu = new boolean[5];

    /** cay khe nong trai ve lai (bac 0 cay non .. 4 co thu ngan nam), null neu khong co anh */
    static Image khe(int bac) {
        if (bac < 0 || bac > 4) {
            bac = 0;
        }
        if (!kheThu[bac]) {
            kheThu[bac] = true;
            try {
                kheAnh[bac] = Image.createImage("/hdx/p_khe_" + bac + ".png");
            } catch (Throwable e) {
            }
        }
        return kheAnh[bac];
    }

    static Image sao;       // dom lap lanh
    private static boolean saoThu;

    static Image sao() {
        if (!saoThu) {
            saoThu = true;
            try {
                sao = Image.createImage("/hdx/p_lap_lanh.png");
            } catch (Throwable e) {
            }
        }
        return sao;
    }

    private static Image[] anh = new Image[TEN.length];
    private static boolean[] thu = new boolean[TEN.length];
    private static Vector dang = new Vector();      // cac HdVat dang nam trong ir.l
    private static int mapDang = -999, cdDang = -999;
    private static Object manDang;

    static Image lay(int i) {
        if (i < 0 || i >= TEN.length) {
            return null;
        }
        if (!thu[i]) {
            thu[i] = true;
            try {
                anh[i] = Image.createImage("/hdx/p_" + TEN[i] + ".png");
            } catch (Throwable e) {
                anh[i] = null;
            }
        }
        return anh[i];
    }

    private static void go() {
        try {
            Vector l = ir.l;
            if (l != null) {
                for (int i = 0; i < dang.size(); i++) {
                    l.removeElement(dang.elementAt(i));
                }
            }
        } catch (Throwable e) {
        }
        dang.removeAllElements();
    }

    static final boolean DUMP_O = false;            // khao sat: in luoi loai o + ma o cua ban do (dat vat trang tri khong vuong duong)

    private static void dumpO() {
        try {
            short[] t = ir.g, d = ir.d;
            int E = ir.e, F = ir.f;
            System.out.println("[o] map " + ir.a + " E " + E + " F " + F + " i " + ir.i + " g " + (t == null ? -1 : t.length) + " d " + (d == null ? -1 : d.length));
            for (int y = 0; y < F; y++) {
                StringBuffer sb = new StringBuffer("[o] L ");
                for (int x = 0; x < E; x++) {
                    sb.append(t != null && y * E + x < t.length ? t[y * E + x] : -1).append(' ');
                }
                System.out.println(sb.toString());
                sb = new StringBuffer("[o] M ");
                for (int x = 0; x < E; x++) {
                    sb.append(d != null && y * E + x < d.length ? d[y * E + x] : -1).append(' ');
                }
                System.out.println(sb.toString());
            }
        } catch (Throwable e) {
            System.out.println("[o] loi " + e);
        }
    }

    // ================================================================ ban 36: TU DAT VAT TRANG TRI THEO BO CUC MOI BAN DO
    // Quan tri (05/12, gui anh Noel cua game khac: "full map j j luon ... tuong tu cac chu de khac cung trang tri theo bo cuc cho dep"):
    // moi ban do thanh pho tu tim cho dat vat theo luoi o cua chinh no - KHONG dat tren loi di (san gach / duong dat / nuoc), chi tren
    // o CO dang trong: o co sat loi di -> vat nho (keo gay, pha le...), bai co rong / hang dau sat bui cay -> vat vua (nguoi tuyet, chim
    // canh cut...). Tranh cua ra / bien KHU (o di dac biet), vat the cua ban do (cay, ghe, cot den, nha) va vat da dat tay (HdViTri).
    // Ban do doi xung trai - phai thi dat doi xung. Vi tri tinh tu luoi o nen ban do nao cung co, khong can vi tri viet tay.

    /** loai o theo VI TRI trong bang o thanh pho (anh 7 cot x 18 hang; ma o M = cot * 18 + hang) - giong TH_O_TP cua may ve:
     *  P san gach / duong nhua, W nuoc, D duong dat / cat, G co / bui, O vat dung (ghe, rao, chan den, thung rac), I trong nha / khac */
    static final String LOAI_O = "PWDDIIG" + "PWDDIIG" + "POOIIIG" + "POOIIID" + "GOOIIID" + "GOOOIOD" + "GOIIIPD" + "POGOIGD" + "POIIIPD"
            + "GOIIIOD" + "GOIIIWI" + "GOIIIWI" + "GODIIID" + "WGDIIID" + "WGDIIID" + "WODIIID" + "WDDIIII" + "WDDIIGI";

    /** chi so o trong anh (hang * 7 + cot) tu ma o M; -1 neu khong phai o cua bang thanh pho */
    static int viTriAnh(int m) {
        if (m < 0 || m >= 126) {
            return -1;
        }
        return (m % 18) * 7 + m / 18;
    }

    /** o co trong (dat vat duoc): co tron, co hoa nho, co co cay non */
    static boolean oCo(int m) {
        int v = viTriAnh(m);
        return v == 28 || v == 35 || v == 20;
    }

    /** o loi di / mat nuoc: san gach, duong, dat, nuoc, da lot loi di (ke ben -> o co la "ven duong") */
    static boolean oDuong(int m) {
        int v = viTriAnh(m);
        if (v < 0) {
            return false;
        }
        if (v == 42 || v == 51) {
            return true;                                // da lot loi di tren co
        }
        char c = LOAI_O.charAt(v);
        return c == 'P' || c == 'D' || c == 'W';
    }

    /** ban do thanh pho dung bang o thanh pho, ngoai troi (18 - 20 la trong nha, 25 nong trai rieng) */
    static boolean banDoTuDat(int map) {
        return map >= 0 && map <= 24 && (map < 18 || map > 20);
    }

    /** vat tu dat theo chu de: {to (giua ban do), vua (bai co / hang dau), nho (ven duong)} - ten anh hdx/p_<ten>.png */
    static String[][] boVat(int cd) {
        switch (cd) {
            case 7:                                 // ban 37: Tet
                return new String[][]{{"mai_to"}, {"chau_quat", "dao_chau", "den_long_tet", "banh_chung", "dao_chau", "chau_quat"},
                        {"cuc_vang", "den_long_nho", "hop_mut", "cuc_vang", "den_long_nho"}};
            case 8:                                 // ban 37: Nam moi 2027 - phao hoa
                return new String[][]{{"bang_2027"}, {"chum_bong", "den_sao", "gian_phao", "hop_qua_vang", "chum_bong", "den_sao"},
                        {"mu_tiec", "keo_no", "hop_qua_vang", "mu_tiec", "keo_no"}};
            case 9:                                 // ban 37: Keo ngot
                return new String[][]{{"nha_keo"}, {"keo_mut_cao", "cupcake_to", "cay_keo_bong", "kem_que", "keo_mut_cao", "cupcake_to"},
                        {"keo_gay2", "keo_deo", "banh_quy", "keo_gay2", "keo_deo"}};
            case 10:                                // ban 37: Hoa anh dao
                return new String[][]{{"anh_dao_to"}, {"chau_anh_dao", "den_da", "o_giay", "chau_anh_dao", "den_da"},
                        {"den_giay", "chau_anh_dao", "den_giay"}};
            case 11:                                // ban 37: Trung thu
                return new String[][]{{"den_ong_sao_to"}, {"den_ca_chep", "tho_ngoc", "mam_banh", "den_ca_chep", "tho_ngoc"},
                        {"den_sao_nho", "banh_tt", "den_sao_nho"}};
            case 12:                                // ban 37: Mua he bien
                return new String[][]{{"dua_bien_to"}, {"du_bien", "lau_cat", "phao_boi", "van_luot", "du_bien", "lau_cat"},
                        {"bong_bien", "xo_cat", "dua_nuoc", "bong_bien"}};
            case 13:                                // ban 37: Mua thu
                return new String[][]{{"cay_phong_to"}, {"dong_la", "xe_bi_ngo", "gio_tao", "bu_nhin", "dong_la", "xe_bi_ngo"},
                        {"nam_thu", "qua_thong", "nam_thu", "gio_tao"}};
            case 14:                                // ban 37: Thieu nhi
                return new String[][]{{"vong_quay_ngua"}, {"chong_chong", "ngua_bap_benh", "gau_bong", "chong_chong", "ngua_bap_benh"},
                        {"khoi_go", "bong_da", "khoi_go", "bong_da"}};
            case 15:                                // ban 37: Dai duong
                return new String[][]{{"lau_dai_bien"}, {"san_ho", "rong_bien", "ruong_bau", "san_ho", "rong_bien", "sao_bien_da"},
                        {"vo_so", "ngoc_trai", "vo_so", "sao_bien_da"}};
            case 17:                                // ban 86: Pho den long
                return new String[][]{{"den_tang"}, {"tu_cau", "cot_den_mau", "hd_rao", "den_sen_to", "tu_cau_hong", "xich_du_den"},
                        {"den_xanh", "den_sen", "den_tim", "den_sen_vang"}};
            case 16:                                // ban 37: Rung than tien
                return new String[][]{{"nha_nam"}, {"nam_sang", "den_tien", "hoa_pha_le", "nam_sang", "den_tien"},
                        {"dom_dom_lo", "hoa_pha_le", "dom_dom_lo"}};
            case 2:                                 // ban 37: nang cap Tinh nhan len kieu phu kin ban do
                return new String[][]{{"cay_tinh_yeu"}, {"gau_tim", "bong_tim", "hom_thu_tinh", "ghe_tim", "bo_hoa", "bong_tim"},
                        {"hop_socola", "nen_tim", "bo_hoa", "hop_socola", "nen_tim"}};
            case 3:                                 // ban 37: nang cap Vui nhon
                return new String[][]{{"banh_kem_to"}, {"sao_vui", "hop_lo_xo", "xe_bong_ngo", "chum_bong", "banh_kem", "sao_vui"},
                        {"keo_bong_gon", "mu_tiec", "keo_no", "keo_bong_gon", "bong_tim"}};
            case 4:                                 // ban 37: nang cap Halloween
                return new String[][]{{"bi_khong_lo"}, {"bu_nhin_bi", "vac_thuoc", "bia_mo", "cay_ma", "bu_nhin_bi", "vac_thuoc"},
                        {"bi_chong", "nen", "bi_chong", "nen"}};
            case 5:                                 // ban 37: nang cap Cong vien hoa
                return new String[][]{{"thap_hoa"}, {"chau_hoa", "huong_duong", "xe_hoa", "chau_tulip", "dai_phun", "huong_duong"},
                        {"chau_tulip", "binh_tuoi", "chau_hoa", "chau_tulip"}};
            case 6:                                 // ban 37: nang cap Co hon
                return new String[][]{{"dau_lau_to"}, {"cay_ma", "mam_cung", "bia_mo", "den_long_trang", "cay_ma", "lo_hoa_vang"},
                        {"nen", "bat_huong", "nen", "bia_mo"}};
            case 1:
                return new String[][]{{"cay_bang"}, {"nguoi_tuyet2", "canh_cut", "hop_qua", "gau_noel", "thong_tuyet", "nguoi_tuyet", "canh_cut", "xe_tuyet"},
                        {"keo_gay", "pha_le", "keo_mut", "qua_nho", "tat_noel", "keo_mut2", "pha_le"}};
            default:
                return null;
        }
    }

    private static int[] chiSoTen;

    static int soAnh(String ten) {
        for (int i = 0; i < TEN.length; i++) {
            if (TEN[i].equals(ten)) {
                return i;
            }
        }
        return -1;
    }

    /** dat vat tu dong cho ban do map (chu de cd) vao danh sach l; 'bi' = o da co vat dat tay (de tranh) */
    static void tuDat(int map, int cd, Vector l, Vector daDat) {
        String[][] bo = boVat(cd);
        if (bo == null || !banDoTuDat(map)) {
            return;
        }
        short[] M = ir.d, L = ir.g;
        int E = ir.e, F = ir.f, T = ir.i > 0 ? ir.i : 24;
        if (M == null || L == null || E <= 2 || F <= 2 || M.length < E * F || L.length < E * F) {
            return;
        }
        int n = E * F;
        boolean[] chan = new boolean[n];       // o khong dat duoc / qua gan thu khac
        // 1) o di dac biet (cua ra, bien KHU, cho dung NPC...): ma luoi khac 80 (di duoc), 79 (ghe), 88 (chan) -> chan ban kinh 2
        for (int y = 0; y < F; y++) {
            for (int x = 0; x < E; x++) {
                int c = L[y * E + x];
                if (c != 80 && c != 79 && c != 88) {
                    chanVung(chan, E, F, x, y, 2);
                }
            }
        }
        // 2) vat the cua ban do (cay, cot den, nha, quay hang) + vat da dat tay
        for (int i = 0; i < l.size(); i++) {
            Object v = l.elementAt(i);
            if (!(v instanceof cc)) {
                continue;
            }
            cc o = (cc) v;
            int rong = o.g > 0 ? o.g : 24, cao = o.aA;
            int x0 = (o.aw - rong / 2) / T, x1 = (o.aw + rong / 2) / T, fy = (o.ax - 1) / T;
            int tren = cao > 48 ? 2 : 1;
            boolean tay = v instanceof HdVat;
            for (int y = fy - tren; y <= fy + 1; y++) {
                for (int x = x0 - (tay ? 1 : 0); x <= x1 + (tay ? 1 : 0); x++) {
                    if (x >= 0 && x < E && y >= 0 && y < F) {
                        chan[y * E + x] = true;
                    }
                }
            }
        }
        // 3) phan loai o co trong
        boolean[] co = new boolean[n];
        boolean[] venDuong = new boolean[n];
        for (int y = 1; y < F - 1; y++) {
            for (int x = 1; x < E - 1; x++) {
                int k = y * E + x;
                if (!oCo(M[k]) || L[k] != 80) {
                    continue;
                }
                co[k] = true;
                venDuong[k] = oDuong(M[k - 1]) || oDuong(M[k + 1]) || oDuong(M[k - E]) || oDuong(M[k + E]);
            }
        }
        // doi xung trai - phai?
        int giong = 0, tong = 0;
        for (int y = 0; y < F; y++) {
            for (int x = 0; x < E / 2; x++) {
                tong++;
                if (viTriAnh(M[y * E + x]) >= 0 && LOAI_O.charAt(Math.max(0, viTriAnh(M[y * E + x])))
                        == LOAI_O.charAt(Math.max(0, viTriAnh(M[y * E + E - 1 - x])))) {
                    giong++;
                }
            }
        }
        boolean doiXung = tong > 0 && giong * 100 >= tong * 86;
        int xMax = doiXung ? (E + 1) / 2 : E;
        Vector chon = new Vector();             // int[] {x, y, vai tro, so anh}
        int[] dem = new int[3];
        int nVua = Math.max(1, E / (doiXung ? 9 : 5)), nNho = Math.max(1, E / (doiXung ? 6 : 3));
        // 4) VAT VUA: bai co rong (it nhat 4 o co trong quanh) hoac hang dau sat bui cay; cach nhau >= 4 o
        for (int y = 1; y < F - 1 && dem[1] < nVua; y++) {
            for (int x = 1; x < xMax && dem[1] < nVua; x++) {
                int k = y * E + x;
                if (!co[k] || chan[k]) {
                    continue;
                }
                int quanh = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        int kk = (y + dy) * E + x + dx;
                        if ((dx != 0 || dy != 0) && co[kk]) {
                            quanh++;
                        }
                    }
                }
                boolean hangDau = !co[k - E] && !oDuong(M[k - E]);
                if ((quanh >= 4 || hangDau) && !venDuong[k] && xa(chon, x, y, 4)) {
                    chon.addElement(new int[]{x, y, 1, dem[1]++});
                }
            }
        }
        // 5) VAT NHO: o co sat loi di; cach moi vat >= 3 o
        for (int x = 1; x < xMax && dem[2] < nNho; x++) {
            for (int y = 1; y < F - 1 && dem[2] < nNho; y++) {
                int k = y * E + x;
                if (co[k] && venDuong[k] && !chan[k] && xa(chon, x, y, 3)) {
                    chon.addElement(new int[]{x, y, 2, dem[2]++});
                }
            }
        }
        // 6) tao vat (doi xung: them ban guong)
        for (int i = 0; i < chon.size(); i++) {
            int[] c = (int[]) chon.elementAt(i);
            String[] ds = bo[c[2]];
            String ten = ds[(c[3] + map * 3) % ds.length];
            themVat(l, daDat, ten, c[0] * T + T / 2, c[1] * T + T - 3);
            if (doiXung && c[0] != E - 1 - c[0]) {
                themVat(l, daDat, ten, (E - 1 - c[0]) * T + T / 2, c[1] * T + T - 3);
            }
        }
    }

    private static void chanVung(boolean[] chan, int E, int F, int x, int y, int r) {
        for (int yy = y - r; yy <= y + r; yy++) {
            for (int xx = x - r; xx <= x + r; xx++) {
                if (xx >= 0 && xx < E && yy >= 0 && yy < F) {
                    chan[yy * E + xx] = true;
                }
            }
        }
    }

    private static boolean xa(Vector chon, int x, int y, int d) {
        for (int i = 0; i < chon.size(); i++) {
            int[] c = (int[]) chon.elementAt(i);
            if (Math.abs(c[0] - x) < d && Math.abs(c[1] - y) < d) {
                return false;
            }
        }
        return true;
    }

    private static void themVat(Vector l, Vector daDat, String ten, int x, int y) {
        int so = soAnh(ten);
        Image im = lay(so);
        if (im == null) {
            return;
        }
        HdVat o = new HdVat(x, y, im, lapLanh(ten), false);
        o.den = denCua(ten);
        o.lay = layCua(ten);
        chen(l, o);
        daDat.addElement(o);
    }

    /** chen vat vao danh sach ban do dung thu tu chieu sau */
    private static void chen(Vector l, HdVat o) {
        int k = 0, n = l.size();
        while (k < n && ((js) l.elementAt(k)).ax <= o.ax) {
            k++;
        }
        l.insertElementAt(o, k);
    }

    /** 1 nhip day giang (cot nay toi cot kia), diem ban do */
    static final int NHIP = 88;

    /**
     * app 74 (quan tri 27/12 "lam lai all trang tri map cho dep ... chon chu de HD nhung chua dep lam"): moi khu ngoai troi deu co day den / co / hoa
     * giang ngang sat hang cay phia sau (cot dung sau bai co, khong vuong duong di), Cong vien co cong chao o cho ra khu khac phia sau, cot den
     * duong nao cung treo 1 mon theo chu de.
     */
    static void giangDay(int map, int cd, Vector l, Vector daDat) {
        short[] L = ir.g;
        int E = ir.e, T = ir.i > 0 ? ir.i : 24;
        if (cd < 1 || cd > 17 || !banDoTuDat(map) || L == null || E < 8 || L.length < E) {
            return;
        }
        // cot den duong: treo mon trang tri giua than cot
        int soTr = soAnh("tr_" + cd);
        Image tr = lay(soTr);
        int n0 = l.size();
        boolean nhaSat = false;                         // khu nha o: nha dung sat hang cay -> day giang lui ra sau nha
        for (int i = 0; i < n0; i++) {
            Object v = l.elementAt(i);
            if (!(v instanceof cc) || v instanceof HdVat) {
                continue;
            }
            cc o = (cc) v;
            if (o.f >= 800 && o.ax <= 26 && o.g >= 50) {
                nhaSat = true;
            }
        }
        if (tr != null) {
            Vector cot = new Vector();
            for (int i = 0; i < n0; i++) {
                Object v = l.elementAt(i);
                if (v instanceof cc && !(v instanceof HdVat) && HdUi.laDen(((cc) v).f)) {
                    cot.addElement(v);
                }
            }
            for (int i = 0; i < cot.size(); i++) {
                cc c = (cc) cot.elementAt(i);
                HdVat o = new HdVat(c.aw, c.ax, tr, 0, false);
                o.veY = c.ax - 12;
                o.khongBong = true;
                o.lay = 6;
                chen(l, o);
                daDat.addElement(o);
            }
        }
        // cong chao: o loi ra o mep tren ban do (hang o 0 co ma cua ra khac 88 chan / 80 di duoc / 79 ghe)
        int y = nhaSat ? 19 : 25, rong = E * T, a = 4;
        String cong = "cong_" + cd, day = "day_" + cd;
        for (int x = 0; x <= E; x++) {
            int c = x < E ? L[x] : 0, x1 = x;
            boolean cua = x < E && c != 88 && c != 80 && c != 79 && !nhaSat;
            if (cua) {
                while (x1 + 1 < E && L[x1 + 1] == c) {
                    x1++;
                }
                int tam = (x + x1 + 1) * T / 2;
                giang(l, daDat, day, a, tam - 46, y);
                themVat(l, daDat, cong, tam, y);
                a = tam + 46;
                x = x1;
            } else if (x == E) {
                giang(l, daDat, day, a, rong - 4, y);
            }
        }
    }

    /** app 74: canh hoa, xac phao, la phong, vo so, keo... rai tren loi di (vat phang: ai cung di de len), cho ngau nhien nhung co dinh theo ban do */
    static void raiDat(int map, int cd, Vector l, Vector daDat) {
        short[] M = ir.d;
        int E = ir.e, F = ir.f, T = ir.i > 0 ? ir.i : 24;
        if (cd < 1 || cd > 17 || M == null || E < 8 || F < 4 || M.length < E * F || !(banDoTuDat(map) || map == 25)) {
            return;
        }
        int h = 1103515245 * (map * 31 + cd) + 12345, x = 40;
        for (int i = 0; x < E * T - 30; i++) {
            h = h * 1103515245 + 12345;
            int r = (h >> 8) & 0xFFFF, y0 = T * 3 + 10, cao = F * T - T - 8 - y0;
            int y = y0 + (cao > 0 ? (i & 1) * cao / 2 + r % (cao / 2 + 1) : 0);
            int o = (y - 12) / T * E + x / T;
            if (o >= 0 && o < M.length && oDuong(M[o])) {
                Image im = lay(soAnh("rai_" + cd + "_" + ((r >> 9) & 1)));
                if (im != null) {
                    HdVat v = new HdVat(x, y, im, 0, true);
                    chen(l, v);
                    daDat.addElement(v);
                }
            }
            x += 46 + (r >> 3) % 44;
        }
    }

    private static void giang(Vector l, Vector daDat, String ten, int a, int b, int y) {
        int k = (b - a) / NHIP;
        int x = a + (b - a - k * NHIP) / 2 + NHIP / 2;
        for (int i = 0; i < k; i++) {
            themVat(l, daDat, ten, x + i * NHIP, y);
        }
    }

    // ================================================================ app 74: MAN DAU GAME (chon choi / chon thanh pho) trang tri theo chu de dang bat
    private static Vector dau = new Vector();
    private static int dauCd = -1, dauI;

    private static boolean manDau() {
        Object m = main.a.r;
        return ir.a == 25 && m != null && !(m instanceof ae || m instanceof go);
    }

    /** dau luot ve vat cua man dau game */
    static void dauBat() {
        dauI = -1;
        try {
            if (!manDau()) {
                return;
            }
            int cd = HdUi.chuDe;
            if (cd != dauCd) {
                dauCd = cd;
                dau.removeAllElements();
                if (cd >= 1 && cd <= 17) {
                    String to = boVat(cd)[0][0];
                    giang(dau, new Vector(), "day_" + cd, 4, 648, 17);
                    themVat(dau, new Vector(), to, 90, 66);
                    themVat(dau, new Vector(), to, 575, 66);
                    int[] v = HdViTri.VT;
                    for (int i = 0; i + 4 < v.length; i += 5) {
                        if (v[i] == 25 && v[i + 1] == cd && v[i + 3] > 140 && v[i + 3] < 520) {
                            themVat(dau, new Vector(), TEN[v[i + 2]], v[i + 3], v[i + 4]);
                        }
                    }
                }
            }
            dauI = 0;
        } catch (Throwable e) {
        }
    }

    /** ve cac vat dung sau duong chan y (vat cua game ve xen giua cho dung truoc / sau) */
    static void dauVe(Graphics g, int y) {
        if (dauI < 0) {
            return;
        }
        while (dauI < dau.size()) {
            HdVat o = (HdVat) dau.elementAt(dauI);
            if (o.ax > y) {
                return;
            }
            dauI++;
            o.a(g);
        }
    }

    // chu de lan truoc nho lai trong may (RMS "avhdcd") -> man dau game co trang tri ngay khi mo app, truoc ca khi vao khu
    private static boolean nhoDoc;
    private static int nhoCd;

    static void nho() {
        try {
            if (!nhoDoc) {
                nhoDoc = true;
                RecordStore rs = RecordStore.openRecordStore("avhdcd", true);
                byte[] b = rs.getNumRecords() > 0 ? rs.getRecord(1) : null;
                rs.closeRecordStore();
                nhoCd = b != null && b.length > 0 ? b[0] : 0;
                if (HdUi.chuDe == 0) {
                    HdUi.chuDe = nhoCd;
                }
            } else if (HdUi.chuDe != nhoCd) {
                nhoCd = HdUi.chuDe;
                byte[] b = {(byte) nhoCd};
                RecordStore rs = RecordStore.openRecordStore("avhdcd", true);
                if (rs.getNumRecords() > 0) {
                    rs.setRecord(1, b, 0, 1);
                } else {
                    rs.addRecord(b, 0, 1);
                }
                rs.closeRecordStore();
            }
        } catch (Throwable e) {
        }
    }

    public static void capNhat() {
        try {
            Vector l = ir.l;
            // chi cac man khu (ae) va nong trai (go): cac man khac co cho ep kieu thang phan tu ban do
            Object man = main.a.r;
            if (l == null || !(man instanceof ae || man instanceof go)) {
                return;
            }
            int map = ir.a, cd = HdUi.chuDe;
            boolean con = dang.size() == 0 || l.contains(dang.elementAt(0));
            if (map == mapDang && cd == cdDang && man == manDang && con) {
                return;
            }
            go();
            if (DUMP_O) {
                dumpO();
            }
            mapDang = map;
            cdDang = cd;
            manDang = man;
            int[] v = HdViTri.VT;
            for (int i = 0; i + 4 < v.length; i += 5) {
                // chu de 0 (quan tri tat): KHONG ve vat trang tri nao - canh nhu game goc. 1..4 = vat chung (-1) + vat cua
                // chu de do; 5 = "cong vien hoa": chi vat chung (dai phun, cong hoa, chau hoa, bong bay...)
                // -2 = vat LUON co (cong nong trai: anh goc da bi an nen khong ve la mat cong), ke ca chu de 0 / may chu cu
                int loai = v[i + 1];
                // ban 35: chu de 6 = Co hon (troi do tham, dau lau to giua Cong vien): CHI vat cua chu de 6 (khong bay vat chung vui tuoi
                // nhu khinh khi cau, chau hoa, xich du)
                // ban 36: -3 = vat chung chu de 2..5 (chau hoa, huong duong, rom bi, bu nhin: khong hop Giang sinh phu tuyet); chu de 7.. (moi)
                // chi vat cua chinh no
                boolean ve = loai == -2 || (cd >= 1 && loai == cd) || (loai == -1 && cd >= 1 && cd <= 5) || (loai == -3 && cd >= 2 && cd <= 5);
                if (v[i] != map || !ve) {
                    continue;
                }
                Image im = lay(v[i + 2]);
                if (im == null) {
                    continue;
                }
                String ten = TEN[v[i + 2]];
                boolean phang = ten.equals("la_thu") || ten.equals("mang_tuyet") || ten.equals("canh_hoa_dong");
                HdVat o = new HdVat(v[i + 3], v[i + 4], im, lapLanh(ten), phang);
                o.khongBong = phang || ten.equals("mang_nhen") || ten.equals("den_long") || ten.equals("co_day");
                o.den = denCua(ten);
                o.lay = o.khongBong ? 0 : layCua(ten);
                if (ten.equals("nen")) {
                    try {
                        o.im2 = Image.createImage("/hdx/p_nen_2.png");      // lua nen chap chon (2 khung)
                    } catch (Throwable e) {
                    }
                }
                int k = 0, n = l.size();
                while (k < n && ((js) l.elementAt(k)).ax <= o.ax) {
                    k++;
                }
                l.insertElementAt(o, k);
                dang.addElement(o);
            }
            if (cd >= 1) {
                tuDat(map, cd, l, dang);            // ban 36: them vat theo bo cuc ban do
                giangDay(map, cd, l, dang);         // app 74: day den / co / hoa giang sau bai co, mon treo cot den
                if (map == 25 && man instanceof ae) {   // duong truoc nong trai: day giang sau hang rao, chua cho cong NONG TRAI
                    giang(l, dang, "day_" + cd, 56, 150, 15);
                    giang(l, dang, "day_" + cd, 262, 640, 15);
                }
                raiDat(map, cd, l, dang);
            }
        } catch (Throwable e) {
        }
    }
}
