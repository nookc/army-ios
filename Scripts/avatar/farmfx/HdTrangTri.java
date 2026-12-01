import java.util.Vector;

import javax.microedition.lcdui.Image;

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
        if (ten.equals("cay_den")) {
            return 8;
        }
        if (ten.equals("cay_thong") || ten.equals("cong_tim")) {
            return 5;
        }
        if (ten.equals("dai_phun") || ten.equals("bi_to") || ten.equals("chu_love") || ten.equals("khung_anh") || ten.equals("qua_cau")) {
            return 3;
        }
        return 0;
    }

    /** vat tu ve nao la nguon sang ban dem (HdVat.den) */
    static int denCua(String ten) {
        if (ten.equals("cay_den")) {
            return 1;
        }
        if (ten.equals("den_long") || ten.equals("cay_thong") || ten.equals("cong_tim") || ten.equals("chu_love") || ten.equals("cong_bong")
                || ten.equals("cong_hoa") || ten.equals("khung_anh")) {
            return 3;
        }
        if (ten.equals("nen") || ten.equals("bi_ngo") || ten.equals("bi_to") || ten.equals("bi_chong") || ten.equals("bu_nhin_bi")
                || ten.equals("vac_thuoc") || ten.equals("qua_cau")) {
            return 2;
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

    static final boolean DUMP_O = false;        // khao sat: in luoi loai o + ma o cua ban do (dat vat trang tri khong vuong duong)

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
                boolean ve = loai == -2 || (cd >= 1 && cd <= 5 && (loai == -1 || loai == cd));
                if (v[i] != map || !ve) {
                    continue;
                }
                Image im = lay(v[i + 2]);
                if (im == null) {
                    continue;
                }
                String ten = TEN[v[i + 2]];
                boolean phang = ten.equals("la_thu") || ten.equals("mang_tuyet");
                HdVat o = new HdVat(v[i + 3], v[i + 4], im, lapLanh(ten), phang);
                o.khongBong = phang || ten.equals("mang_nhen") || ten.equals("den_long") || ten.equals("co_day");
                o.den = denCua(ten);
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
        } catch (Throwable e) {
        }
    }
}
