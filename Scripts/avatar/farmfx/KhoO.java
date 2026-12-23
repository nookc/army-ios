/**
 * Kho hang nong trai: o nao dung la o dang chon (dp.j trong tab dp.g) thi o do hien thong tin.
 * App goc so chi so cua o (vi tri trong go.f / go.e) voi o dang chon tru go.f.size(): danh sach thay doi khi kho
 * dang mo (vua ban, tu dong thu hoach them nong san moi...) la lech mot o -> chon Qua Khe lai hien "Tinh dau huong duong".
 * PatchFarmFx doi phep so do (j.a(), ko.a()) thanh KhoO.chon(this).
 */
public final class KhoO {

    private KhoO() {
    }

    /**
     * Ban 69 (quan tri 23/12: "tien len phong cuoi khong chinh cuoc duoc"): o Dat tien cuoc truoc day chi doc duoc so tron ; go "5.000.000", "5tr", "500k" thi app im lang
     * bo qua -> tuong nut hong. Nay hieu dau cham / phay / cach, k, nghin, ngan, tr, trieu, m, ty, b va "2tr5", "1,5tr". Khong doc duoc: bao cach go, tra -1.
     */
    public static int soTien(String s) {
        long v = 0, le = 0, muc = 1;
        int soLe = -1, chu = 0;
        boolean co = false, sauDonVi = false;
        String t = s == null ? "" : s.trim().toLowerCase();
        for (int i = 0; i < t.length() && v < 100000000000L; i++) {
            char c = t.charAt(i);
            if (c >= '0' && c <= '9') {
                if (sauDonVi) {                                     // 2tr5 = 2,5 trieu
                    if (chu < 3) {
                        le = le * 10 + (c - '0');
                        chu++;
                    }
                } else {
                    v = v * 10 + (c - '0');
                    co = true;
                    if (soLe >= 0) {
                        soLe++;
                    }
                }
            } else if (c == '.' || c == ',') {
                soLe = 0;                                           // vi tri dau cuoi cung: chi la dau thap phan khi co don vi va it hon 3 so theo sau
            } else if (c == ' ' || c == '_' || c == 'x' || c == 'u' && sauDonVi) {
                continue;
            } else if (!sauDonVi && co) {
                String d = t.substring(i);
                muc = d.startsWith("tr") || d.charAt(0) == 'm' ? 1000000L : d.startsWith("t") || d.charAt(0) == 'b' ? 1000000000L : d.charAt(0) == 'k' || d.startsWith("ng") ? 1000L : 0;
                if (muc == 0) {
                    co = c == 'u' || c == 'd' || c == '\u0111';
                    muc = 1;
                    break;
                }
                sauDonVi = true;
                for (; i + 1 < t.length() && !(t.charAt(i + 1) >= '0' && t.charAt(i + 1) <= '9'); i++) {
                }
            }
        }
        long r = v * muc;
        if (muc > 1 && soLe > 0 && soLe < 3) {
            r /= soLe == 1 ? 10 : 100;
        }
        if (sauDonVi && chu > 0) {
            r += le * muc / (chu == 1 ? 10 : chu == 2 ? 100 : 1000);
        }
        if (!co) {
            main.a.b("Nh\u1eadp s\u1ed1 ti\u1ec1n, v\u00ed d\u1ee5 5000000 ho\u1eb7c 5tr, 500k.");
            return -1;
        }
        return r > 2000000000L ? 2000000000 : (int) r;
    }

    /**
     * Ban 69 (quan tri 23/12: "cho ca ga vit bo uong thuoc bo"): bang chon mon cho 1 con vat chi hien Thuoc bo khi suc khoe duoi 100. Con CHUA LON dang khoe van dung
     * duoc thuoc bo (lon nhanh them) nen coi nhu 99 -> dong Thuoc bo luon hien ; con da lon va khoe 100% thi nhu cu (khong can). PatchThuoc69 doi go.a(II).
     */
    public static int khoe(ai a) {
        try {
            if (a.h >= 100 && a.g <= gb.c(a.k).d * 60) {
                return 99;
            }
        } catch (Throwable t) {
        }
        return a.h;
    }

    public static boolean chon(Object o) {
        try {
            java.util.Vector v = dp.b().h[dp.g];
            return v != null && dp.j >= 0 && dp.j < v.size() && v.elementAt(dp.j) == o;
        } catch (Throwable t) {
            return false;
        }
    }
}
