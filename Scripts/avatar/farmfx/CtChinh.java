import javax.microedition.lcdui.Graphics;
import javax.microedition.rms.RecordStore;

/** Chien Truong Sinh Ton, app ban 78 - man Chinh nut: keo tung nut toi cho minh thich, co va do ro rieng tung nut ; nho tren may, man ngang va man doc nho rieng */
final class CtChinh {
    private static final String KHO = "ctnut";
    private static final String[] TEN = {"Cần di chuyển", "Nút chạy nhanh", "Nút bắn", "Nút chiêu", "Nút lăn", "Nút ngắm", "Nút nhảy", "Nút cứu", "Ô súng", "Nút đổi súng"};
    /** co nho nhat, lon nhat (phan tram) cua tung nut ; do ro nho nhat */
    private static final int[] NHO = {60, 50, 50, 50, 50, 50, 50, 50, 80, 85}, TO = {150, 200, 200, 200, 200, 200, 200, 200, 150, 150};
    private static final int RO = 20;
    /** 7 byte 1 nut: 1 = da chinh, x, y (phan 10000 cua man), co, do ro */
    private static final int DAI = 7;

    static boolean mo;
    private static final byte[][] LUU = new byte[2][];
    private static boolean daDoc;
    private static CtBo b;
    private static boolean phang;
    private static int chon = -1;
    private static int[] cu;

    /** ngon dang dung (-1 khong) ; viec: 1 keo nut, 2 thanh co, 3 thanh ro, 4 nut chu o ; lech ngon - tam nut */
    private static int ngon = -1, viec, o, lx, ly, nx, ny;
    private static boolean daKeo;

    /** bang chinh: goc, be ngang, cao ; hai thanh: dau, dai ; hang */
    private static int bx, by, bw, tx, tw;
    private static final int BH = 118, HC = 24, HR = 50, HN = 84;

    private CtChinh() {
    }

    private static int kep(int v, int a, int c) {
        return v < a ? a : v > c ? c : v;
    }

    // ------------------------------------------------------------------ nho tren may

    private static byte[] doc(int k) {
        if (!daDoc) {
            daDoc = true;
            try {
                RecordStore r = RecordStore.openRecordStore(KHO, true);
                for (int i = 0; i < 2 && i < r.getNumRecords(); i++) {
                    LUU[i] = r.getRecord(i + 1);
                }
                r.closeRecordStore();
            } catch (Throwable e) {
            }
        }
        byte[] d = LUU[k];
        return d != null && d.length == 1 + CtBo.N * DAI && d[0] == 1 ? d : null;
    }

    private static int so(byte[] d, int p) {
        return (d[p] & 255) << 8 | d[p + 1] & 255;
    }

    /** CtBo vua xep xong: dat nut theo cach nguoi choi da luu */
    static void ap(CtBo c) {
        byte[] d = doc(c.doc ? 1 : 0);
        if (d == null) {
            return;
        }
        for (int i = 0, p = 1; i < CtBo.N; i++, p += DAI) {
            if (d[p] == 0 || c.W0[i] == 0) {
                continue;
            }
            c.CO[i] = kep(d[p + 5] & 255, NHO[i], TO[i]);
            c.MO[i] = kep(d[p + 6] & 255, RO, 100);
            c.X[i] = (so(d, p + 1) * c.w + 5000) / 10000;
            c.Y[i] = (so(d, p + 3) * c.h + 5000) / 10000;
            c.giuTrong(i);
        }
        c.dat();
    }

    private static void ghi() {
        byte[] d = new byte[1 + CtBo.N * DAI];
        d[0] = 1;
        for (int i = 0, p = 1; i < CtBo.N; i++, p += DAI) {
            if (b.W0[i] == 0 || b.X[i] == b.X0[i] && b.Y[i] == b.Y0[i] && b.CO[i] == 100 && b.MO[i] == 100) {
                continue;                                           // de nguyen: ban sau doi cho mac dinh thi nut nay di theo
            }
            int x = b.X[i] * 10000 / b.w, y = b.Y[i] * 10000 / b.h;
            d[p] = 1;
            d[p + 1] = (byte) (x >> 8);
            d[p + 2] = (byte) x;
            d[p + 3] = (byte) (y >> 8);
            d[p + 4] = (byte) y;
            d[p + 5] = (byte) b.CO[i];
            d[p + 6] = (byte) b.MO[i];
        }
        doc(0);
        LUU[b.doc ? 1 : 0] = d;
        try {
            RecordStore r = RecordStore.openRecordStore(KHO, true);
            for (int i = 0; i < 2; i++) {
                byte[] v = LUU[i] == null ? new byte[]{0} : LUU[i];
                if (i < r.getNumRecords()) {
                    r.setRecord(i + 1, v, 0, v.length);
                } else {
                    r.addRecord(v, 0, v.length);
                }
            }
            r.closeRecordStore();
        } catch (Throwable e) {
        }
    }

    // ------------------------------------------------------------------ mo, dong

    static void bat(CtBo c, boolean p) {
        if (c == null || !c.cham) {
            return;
        }
        b = c;
        phang = p;
        ngon = chon = -1;
        cu = new int[CtBo.N * 4];
        for (int i = 0; i < CtBo.N; i++) {
            cu[i * 4] = c.X[i];
            cu[i * 4 + 1] = c.Y[i];
            cu[i * 4 + 2] = c.CO[i];
            cu[i * 4 + 3] = c.MO[i];
        }
        xep();
        mo = true;
    }

    static void xong(boolean luu) {
        if (!mo) {
            return;
        }
        mo = false;
        if (luu) {
            ghi();
            return;
        }
        for (int i = 0; i < CtBo.N; i++) {
            b.X[i] = cu[i * 4];
            b.Y[i] = cu[i * 4 + 1];
            b.CO[i] = cu[i * 4 + 2];
            b.MO[i] = cu[i * 4 + 3];
        }
        b.dat();
    }

    private static void macDinh() {
        for (int i = 0; i < CtBo.N; i++) {
            b.X[i] = b.X0[i];
            b.Y[i] = b.Y0[i];
            b.CO[i] = b.MO[i] = 100;
        }
        chon = -1;
        b.dat();
        xep();
    }

    private static boolean co(int i) {
        return b.W0[i] > 0 && !(phang && (i == CtBo.CHAY || i == CtBo.NHAY || i == CtBo.NGAM));
    }

    /** bang chinh nam tren, giua hay duoi: cho nao de len it nut nhat */
    private static void xep() {
        bw = Math.min(250, b.w - 12);
        bx = (b.w - bw) / 2;
        tx = bx + 84;
        tw = bw - 84 - 74;
        int[] c = {6, (b.h - BH) / 2, b.h - BH - 6};
        int it = 1 << 20;
        for (int k = 0; k < 3; k++) {
            int v = k;
            for (int i = 0; i < CtBo.N; i++) {
                int a = b.rong(i) / 2, d = b.cao(i) / 2, n = Math.min(b.X[i] + a, bx + bw) - Math.max(b.X[i] - a, bx), e = Math.min(b.Y[i] + d, c[k] + BH) - Math.max(b.Y[i] - d, c[k]);
                if (co(i) && n > 0 && e > 0) {
                    v += n * e * (i == chon ? 8 : 1);
                }
            }
            if (v < it) {
                it = v;
                by = c[k];
            }
        }
    }

    // ------------------------------------------------------------------ ve

    private static void nut(Graphics g, int i) {
        int x = b.X[i], y = b.Y[i], c = b.CO[i], m = b.MO[i];
        String n = b.be ? "_n" : "";
        switch (i) {
            case CtBo.CAN:
                if (b.doc) {
                    for (int k = 0; k < 4; k++) {
                        CtHinh.nut(g, "phim" + n, k, b.kP, x + (k == 2 ? -b.pC : k == 3 ? b.pC : 0), y + (k == 0 ? -b.pC : k == 1 ? b.pC : 0), c, m);
                    }
                } else {
                    CtHinh.nut(g, "can", 0, 104, x, y, c, m);
                    CtHinh.nut(g, "num", 0, 50, x, y, c, m);
                }
                break;
            case CtBo.CHAY:
            case CtBo.NHAY:
                CtHinh.nut(g, b.kN < 48 ? "nho3_n" : "nho3", i == CtBo.CHAY ? 0 : 2, b.kN, x, y, c, m);
                break;
            case CtBo.BAN:
                CtHinh.nut(g, "nut" + n, 0, b.kB, x, y, c, m);
                break;
            case CtBo.CHIEU:
                CtHinh.nut(g, "chieu" + n, 0, b.kC, x, y, c, m);
                break;
            case CtBo.LAN:
            case CtBo.NGAM:
                CtHinh.nut(g, "nho2" + n, i == CtBo.LAN ? 0 : 3, b.kL, x, y, c, m);
                break;
            case CtBo.CUU:
                CtHinh.nut(g, "cuu" + n, 0, b.kU, x, y, c, m);
                CtHinh.chu(g, "Cứu", x, y + b.cao(i) / 2 - 3, 2, 0);
                break;
            case CtBo.SUNG:
                for (int k = 0; k < 2; k++) {
                    int a = b.gX + k * (b.gW + b.gC);
                    CtHinh.mo(g, a, b.gY, b.gW, b.gH, CtHud.lo(k == 0 ? 0xC0453216 : 0x80101820, m));
                    g.setColor(k == 0 ? 0xFFB23E : 0x46525A);
                    g.drawRect(a, b.gY, b.gW - 1, b.gH - 1);
                    CtHinh.nut(g, "sung", k, 26, a + b.gW / 2, b.gY + b.gH / 2, c, m);
                }
                if (b.cao(i) > b.gH) {
                    g.setColor(0x5CB85A);
                    g.fillRect(b.mX, b.mY, b.mW, 7);
                }
                break;
            default:
                CtHinh.mo(g, b.eX, b.eY, b.eW, b.eH, CtHud.lo(0xE0B8701C, m));
                g.setColor(0xFFD890);
                g.drawRect(b.eX, b.eY, b.eW - 1, b.eH - 1);
                CtHinh.chu(g, "Đổi", x, y - 7, 2, 0);
                break;
        }
    }

    private static void vien(Graphics g, int i, int mau) {
        int a = b.rong(i) / 2 + 3, c = b.cao(i) / 2 + 3;
        g.setColor(mau);
        if (i == CtBo.SUNG || i == CtBo.DOI || i == CtBo.CAN && b.doc) {
            g.drawRect(b.X[i] - a, b.Y[i] - c, 2 * a, 2 * c);
        } else {
            g.drawArc(b.X[i] - a, b.Y[i] - c, 2 * a, 2 * c, 0, 360);
        }
    }

    static void ve(Graphics g, CtBo c, boolean p) {
        if (c != b) {
            mo = false;
            return;
        }
        g.setClip(0, 0, b.w, b.h);
        CtHinh.mo(g, 0, 0, b.w, b.h, 0x980A0E12);
        // cho co san: ban do nho, nut goc phai, de biet ma tranh
        CtHinh.mo(g, b.dX, b.dY, b.dC, b.dC, 0x38FFFFFF);
        CtHinh.nut(g, "nho", 0, 28, b.xX, b.xY, 100, 35);
        if (!phang) {
            CtHinh.nut(g, "nho", 1, 28, b.aX, b.aY, 100, 35);
            CtHinh.nut(g, "nho", 3, 28, b.tX, b.tY, 100, 35);
        }
        for (int i = 0; i < CtBo.N; i++) {
            if (co(i) && i != chon) {
                nut(g, i);
            }
        }
        if (chon >= 0) {
            nut(g, chon);
            vien(g, chon, 0xFFB23E);
        }
        if (ngon < 0 || viec != 1 || !daKeo) {
            bang(g);
        }
    }

    private static void bang(Graphics g) {
        CtHinh.mo(g, bx, by, bw, BH, 0xF0182026);
        g.setColor(0x4A5862);
        g.drawRect(bx, by, bw - 1, BH - 1);
        CtHinh.chu(g, chon < 0 ? "Chạm vào nút cần chỉnh" : TEN[chon], bx + bw / 2, by + 6, 2, chon < 0 ? 0 : 2);
        thanh(g, "Cỡ nút", by + HC, chon < 0 ? -1 : b.CO[chon], chon < 0 ? 0 : NHO[chon], chon < 0 ? 100 : TO[chon], 2);
        thanh(g, "Độ rõ", by + HR, chon < 0 ? -1 : b.MO[chon], RO, 100, 3);
        String[] s = {"Mặc định", "Hủy", "Lưu"};
        for (int i = 0; i < 3; i++) {
            chu(g, i, s[i], i == 2);
        }
    }

    private static int nutX(int i) {
        return bx + 8 + i * ((bw - 16 + 6) / 3);
    }

    private static int nutW() {
        return (bw - 16 + 6) / 3 - 6;
    }

    private static void chu(Graphics g, int i, String s, boolean chinh) {
        int x = nutX(i), w = nutW(), y = by + HN, h = 27;
        boolean bam = ngon >= 0 && viec == 4 && o == i;
        CtHinh.mo(g, x, y, w, h, bam ? 0xF0FFD07A : chinh ? 0xF0E8962A : 0xB02A3640);
        g.setColor(chinh ? 0xFFD890 : 0x7F8C94);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, s, x + w / 2, y + h / 2 - 7, 2, 0);
    }

    private static void thanh(Graphics g, String s, int y, int v, int a, int c, int ma) {
        boolean co = v >= 0;
        int gy = y + 12;
        CtHinh.chu(g, s, bx + 9, y + 5, 0, co ? 0 : 1);
        for (int i = 0; i < 2; i++) {                                // nut - va +
            int x = i == 0 ? tx - 28 : tx + tw + 6;
            boolean bam = ngon >= 0 && viec == 4 && o == (ma == 2 ? 10 : 12) + i;
            CtHinh.mo(g, x, y + 1, 22, 22, bam ? 0xF0FFD07A : 0xB02A3640);
            g.setColor(0x7F8C94);
            g.drawRect(x, y + 1, 21, 21);
            g.setColor(co ? 0xFFFFFF : 0x6A7780);
            g.fillRect(x + 6, gy - 1, 10, 2);
            if (i == 1) {
                g.fillRect(x + 10, gy - 5, 2, 10);
            }
        }
        g.setColor(0x0C1216);
        g.fillRect(tx, gy - 2, tw, 5);
        if (co) {
            int d = (tw - 1) * (v - a) / (c - a);
            g.setColor(0xE8962A);
            g.fillRect(tx, gy - 2, d + 1, 5);
            g.setColor(0xFFFFFF);
            g.fillArc(tx + d - 6, gy - 6, 13, 13, 0, 360);
            CtHinh.chu(g, v + "%", bx + bw - 8, y + 5, 1, 0);
        }
    }

    // ------------------------------------------------------------------ ngon tay

    static void nhan(CtBo c, int k, int x, int y) {
        if (c != b || ngon >= 0) {
            return;
        }
        nx = x;
        ny = y;
        daKeo = false;
        if (VeBan.trong(x, y, bx, by, bw, BH)) {
            viec = 0;
            ngon = k;
            int d = y - by;
            if (d >= HN - 3) {
                for (int i = 0; i < 3; i++) {
                    if (x >= nutX(i) - 3 && x < nutX(i) + nutW() + 3) {
                        viec = 4;
                        o = i;
                    }
                }
            } else if (d >= HC - 1 && chon >= 0) {
                int h = d < HR - 1 ? 0 : 1;
                if (x < tx - 5) {
                    viec = x >= tx - 34 ? 4 : 0;
                    o = 10 + 2 * h;
                } else if (x >= tx + tw + 3) {
                    viec = x < tx + tw + 34 ? 4 : 0;
                    o = 11 + 2 * h;
                } else {
                    viec = 2 + h;
                    keoThanh(x);
                }
            }
            return;
        }
        int r = -1, gan = 1 << 30;
        for (int i = 0; i < CtBo.N; i++) {                           // nut duoi ngon tay ; nut to nam duoi nut nho thi lay nut gan tam hon
            int a = Math.max(18, b.rong(i) / 2 + 4), e = Math.max(18, b.cao(i) / 2 + 4), p = Math.abs(x - b.X[i]) * 1000 / a, q = Math.abs(y - b.Y[i]) * 1000 / e, d = Math.max(p, q);
            if (co(i) && d <= 1000 && d < gan) {
                gan = d;
                r = i;
            }
        }
        chon = r;
        if (r >= 0) {
            ngon = k;
            viec = 1;
            lx = x - b.X[r];
            ly = y - b.Y[r];
        } else {
            xep();
        }
    }

    private static void keoThanh(int x) {
        int a = viec == 2 ? NHO[chon] : RO, c = viec == 2 ? TO[chon] : 100, v = a + (kep(x - tx, 0, tw - 1) * (c - a) + (tw - 1) / 2) / (tw - 1);
        dat(viec == 2, viec == 2 && v > 96 && v < 104 ? 100 : v);
    }

    private static void dat(boolean co, int v) {
        if (co) {
            b.CO[chon] = kep(v, NHO[chon], TO[chon]);
            b.giuTrong(chon);
        } else {
            b.MO[chon] = kep(v, RO, 100);
        }
        b.dat();
    }

    static void keo(int k, int x, int y) {
        if (k != ngon) {
            return;
        }
        if (viec == 1) {
            daKeo |= Math.abs(x - nx) + Math.abs(y - ny) > 5;
            if (daKeo) {
                b.X[chon] = x - lx;
                b.Y[chon] = y - ly;
                b.giuTrong(chon);
                b.dat();
            }
        } else if (viec == 2 || viec == 3) {
            keoThanh(x);
        }
    }

    /** 1 = vua luu, 2 = vua huy ; 0 con dang chinh */
    static int nha(int k, int x, int y) {
        if (k != ngon) {
            return 0;
        }
        ngon = -1;
        if (viec == 1) {
            xep();
        } else if (viec == 4) {
            if (o >= 10) {
                boolean co = o < 12;
                int v = co ? b.CO[chon] : b.MO[chon];
                dat(co, (o & 1) == 0 ? (v - 1) / 5 * 5 : v / 5 * 5 + 5);
            } else if (VeBan.trong(x, y, nutX(o) - 4, by + HN - 5, nutW() + 8, 37)) {
                if (o == 0) {
                    macDinh();
                } else {
                    xong(o == 2);
                    return o == 2 ? 1 : 2;
                }
            }
        }
        return 0;
    }
}
