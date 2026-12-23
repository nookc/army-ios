import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Vector;
import javax.microedition.lcdui.Canvas;

/**
 * Ban 66 (quan tri 23/12 02:19: "toi uu game cho no muot hon nhe, xem thu co cho nao lag lag"): NOI KHUNG.
 * Vong lap game goc: 1 nhip logic = 1 khung hinh = 50 ms -> moi may deu chi thay 20 khung / giay, nhan vat + ban do nhay 4 diem (16 diem man hinh)
 * moi nhip nen nhin "giat" du may khoe. O day logic GIU NGUYEN 50 ms / nhip (toc do game, goi tin khong doi), con man hinh ve them 1..2 khung XEN GIUA
 * 2 nhip: camera, moi nhan vat / thu / vat di dong va danh sach dang cuon duoc dat o vi tri noi suy theo THOI GIAN giua nhip truoc va nhip nay ->
 * di chuyen lien mach 40..60 khung / giay (canh, hao quang, thu cuoi von chay theo dong ho nen cung min hon).
 *  - Chi app may (System.getProperty("j2n.app")), toc do x1. x2..x10: TocDo da tu ve toi 60 khung / giay.
 *  - Theo suc may: ve 1 khung <= 9 ms -> moi nhip quet man hinh; <= 16 ms -> them 1 khung / nhip; nang hon -> nhu cu (20 khung / giay).
 *  - Dung yen, khong ai di: them 1 khung / nhip; lau khong cham man hinh (treo may): bot khung cho mat may, do ton pin.
 *  - May chu tat / bat duoc (kenh 119 muc AnhRong.S_KHUNG): cheDo 0 tat, 1 toi da 40, 2 toi da 60.
 *  - Bo dem hoat hinh tang trong luc VE cua game goc (PatchNoiKhung): khung xen giua (phu = true) khong tang -> toc do hoat hinh y nhu cu.
 */
public final class NoiKhung {
    /** dang ve khung xen giua 2 nhip logic: cac bo dem tang trong luc ve phai dung yen */
    public static boolean phu;
    /** 0 tat, 1 toi da ~40 khung / giay, 2 toi da ~60 khung / giay (may chu dat) */
    static int cheDo = 2;
    /** lan cuoi nguoi choi cham / bam (KeyTap) */
    static long chamLuc;
    /** ban 67: man choi tu ve chuyen dong (KhungBan) xin ve du khung xen giua toi luc nay (ms) - VeBan.dong() */
    static long dongDen;

    private static final int NHIP = 50;
    private static final int XA_VAT = 24, XA_CAM = 64, XA_CUON = 160;       // nhay xa hon = dich chuyen tuc thoi: khong noi suy
    private static final int TREO = 90000;

    private static int coMay = -1;
    private static boolean bat;                     // nhip nay co ve khung xen giua
    private static long lich;                       // thoi diem (ms) cua nhip logic vua chay, theo lich deu 50 ms
    private static int nhip;                        // so nhip da ghi vi tri
    private static final Hashtable cu = new Hashtable();            // js -> int[] {x, y, nhip}
    private static js[] ds = new js[48];            // vat di chuyen trong nhip nay
    private static int[] dx = new int[48], dy = new int[48], gx0 = new int[48], gy0 = new int[48], dx1 = new int[48], dy1 = new int[48];
    private static int n;
    private static int banDo = -99, camX, camY, camDx, camDy, cuonX, cuonY, cuonDx, cuonDy;
    private static boolean daDat;                   // vi tri dang la vi tri noi suy
    private static int camOx, camOy, camSx, camSy, cuonGx, cuonGy, cuonSx, cuonSy;
    private static int buocCu;
    private static int chiPhi = 64;                 // thoi gian ve + day 1 khung (1/16 ms), trung binh truot

    private NoiKhung() {
    }

    /** main.a.keyPressed / pointerPressed / pointerDragged (PatchNoiKhung): nguoi choi dang cam may */
    public static void cham() {
        chamLuc = System.currentTimeMillis();
    }

    private static boolean may() {
        if (coMay < 0) {
            int v = 0;
            try {
                v = System.getProperty("j2n.app") != null ? 1 : 0;
                String s = System.getProperty("j2n.env:J2N_KHUNG");         // ban thu Linux: ep che do 0 / 1 / 2
                if (s != null && s.length() > 0) {
                    v = 1;
                    cheDo = s.charAt(0) - '0';
                }
            } catch (Throwable e) {
            }
            coMay = v;
        }
        return coMay == 1;
    }

    /** cuoi phan logic cua 1 nhip (TocDo.ve, truoc khi xin ve): ghi vi tri moi, dat vi tri bat dau cua doan noi suy */
    static void sauLogic() {
        traLai();
        bat = false;
        try {
            if (!may() || cheDo <= 0 || TocDo.x > 1 || main.a.J != -1 || main.a.E || main.a.r == null || ir.m == null) {
                nhip += 2;                          // quen vi tri cu: nhip sau khong noi suy tu cho nay
                banDo = -99;
                return;
            }
            long nay = System.currentTimeMillis();
            long han = lich + NHIP;
            lich = nay >= han - 14 && nay <= han + 14 ? han : nay;
            ghi();
            bat = true;
            if (buocCu != 0) {                      // nhip truoc khong ve xen (may cham / dung yen): ve luon vi tri that, khong tre 1 nhip
                dat((int) ((nay - lich) * 1000L / NHIP));
            }
        } catch (Throwable e) {
            n = 0;
            bat = false;
        }
    }

    private static void ghi() {
        nhip++;
        int x = Cam.x(), y = Cam.y();
        boolean moi = banDo != ir.a;                // vua doi ban do
        camDx = moi ? 0 : gan(x - camX, XA_CAM);
        camDy = moi ? 0 : gan(y - camY, XA_CAM);
        camX = x;
        camY = y;
        banDo = ir.a;
        cuonDx = gan(ho.i - cuonX, XA_CUON);
        cuonDy = gan(ho.k - cuonY, XA_CUON);
        cuonX = ho.i;
        cuonY = ho.k;
        n = 0;
        ghi(ir.m);
        ghi(ir.n);
        if ((nhip & 63) == 0 && cu.size() > 0) {    // don vat da roi khoi ban do
            Vector bo = new Vector();
            Enumeration e = cu.keys();
            while (e.hasMoreElements()) {
                Object k = e.nextElement();
                if (((int[]) cu.get(k))[2] != nhip) {
                    bo.addElement(k);
                }
            }
            for (int i = 0; i < bo.size(); i++) {
                cu.remove(bo.elementAt(i));
            }
        }
    }

    private static int gan(int d, int xa) {
        return d > xa || d < -xa ? 0 : d;
    }

    private static void ghi(Vector v) {
        if (v == null) {
            return;
        }
        int so = v.size();
        for (int i = 0; i < so; i++) {
            Object o;
            try {
                o = v.elementAt(i);
            } catch (Throwable e) {
                return;                             // luong mang vua bot 1 vat
            }
            if (!(o instanceof js)) {
                continue;
            }
            js p = (js) o;
            int x = p.aw, y = p.ax;
            int[] c = (int[]) cu.get(p);
            if (c == null) {
                cu.put(p, new int[] { x, y, nhip });
                continue;
            }
            int a = c[2] == nhip - 1 ? x - c[0] : 0, b = c[2] == nhip - 1 ? y - c[1] : 0;
            c[0] = x;
            c[1] = y;
            c[2] = nhip;
            if ((a == 0 && b == 0) || a > XA_VAT || a < -XA_VAT || b > XA_VAT || b < -XA_VAT) {
                continue;
            }
            if (n >= ds.length) {
                int l = n * 2;
                js[] d2 = new js[l];
                System.arraycopy(ds, 0, d2, 0, n);
                ds = d2;
                dx = rong(dx, l);
                dy = rong(dy, l);
                gx0 = rong(gx0, l);
                gy0 = rong(gy0, l);
                dx1 = rong(dx1, l);
                dy1 = rong(dy1, l);
            }
            ds[n] = p;
            dx[n] = a;
            dy[n] = b;
            n++;
        }
    }

    private static int[] rong(int[] a, int l) {
        int[] b = new int[l];
        System.arraycopy(a, 0, b, 0, a.length);
        return b;
    }

    /** phan lui lai (so voi vi tri that) o thoi diem t phan nghin cua nhip: d * (1 - t) */
    private static int lui(int d, int t) {
        int v = d * (1000 - t);
        return v >= 0 ? (v + 500) / 1000 : -((500 - v) / 1000);
    }

    /** dat camera + vat di dong + danh sach cuon o vi tri noi suy t (0 = nhip truoc, 1000 = nhip nay) */
    private static void dat(int t) {
        if (t < 0) {
            t = 0;
        }
        if (t >= 1000) {
            return;                                 // vi tri that
        }
        daDat = true;
        camOx = -lui(camDx, t);
        camOy = -lui(camDy, t);
        if (camOx != 0 || camOy != 0) {
            Cam.dich(camOx, camOy);
        }
        camSx = Cam.x();
        camSy = Cam.y();
        cuonGx = ho.i;
        cuonGy = ho.k;
        ho.i -= lui(cuonDx, t);
        ho.k -= lui(cuonDy, t);
        cuonSx = ho.i;
        cuonSy = ho.k;
        for (int i = 0; i < n; i++) {
            js p = ds[i];
            gx0[i] = p.aw;
            gy0[i] = p.ax;
            p.aw -= lui(dx[i], t);
            p.ax -= lui(dy[i], t);
            dx1[i] = p.aw;
            dy1[i] = p.ax;
        }
    }

    /** tra vi tri that (luong mang vua dat vi tri moi trong luc ve thi giu vi tri moi do) */
    static void traLai() {
        if (!daDat) {
            return;
        }
        daDat = false;
        try {
            if ((camOx != 0 || camOy != 0) && Cam.x() == camSx && Cam.y() == camSy) {
                Cam.dich(-camOx, -camOy);
            }
            if (ho.i == cuonSx) {
                ho.i = cuonGx;
            }
            if (ho.k == cuonSy) {
                ho.k = cuonGy;
            }
            for (int i = 0; i < n; i++) {
                js p = ds[i];
                if (p.aw == dx1[i]) {
                    p.aw = gx0[i];
                }
                if (p.ax == dy1[i]) {
                    p.ax = gy0[i];
                }
            }
        } catch (Throwable e) {
        }
    }

    /** ms giua 2 khung ; 0 = khong ve khung xen giua o nhip nay */
    private static int buoc(long nay) {
        boolean dong = n > 0 || camDx != 0 || camDy != 0 || cuonDx != 0 || cuonDy != 0 || nay < dongDen;
        boolean treo = nay - chamLuc > TREO && nay >= chamLuc;
        if (chiPhi > 16 * 16 || (treo && !dong)) {
            return 0;
        }
        if (dong && !treo && cheDo >= 2 && chiPhi <= 9 * 16) {
            return 17;
        }
        return 25;
    }

    /** thay lenh ngu cuoi vong lap (TocDo.ngu) o toc do x1 ; ms = thoi gian con lai cua nhip */
    static void ngu(long ms) throws InterruptedException {
        if (!bat) {
            Thread.sleep(ms);
            return;
        }
        Canvas c = main.a.a;
        try {
            long nay = System.currentTimeMillis();
            tinhPhi(ms > 1 ? NHIP - ms : NHIP);     // vong logic + ve khung dau nhip (gan dung)
            int b = c == null ? 0 : buoc(nay);
            buocCu = b;
            long han = lich + NHIP;
            if (b == 0) {
                traLai();
                Thread.sleep(ms);
                return;
            }
            long veTu = nay - (ms > 1 ? NHIP - ms : 0);         // luc bat dau khung truoc
            while (bat) {
                nay = System.currentTimeMillis();
                long con = han - nay;
                if (con <= 2) {
                    if (con <= 0) {
                        Thread.sleep(1);
                    }
                    break;
                }
                long doi = veTu + b - nay;
                if (doi < 1) {
                    doi = 1;
                }
                if (doi > con) {
                    doi = con;
                }
                Thread.sleep(doi);                  // app: doi dung nhip quet man hinh
                nay = System.currentTimeMillis();
                if (nay >= han - 5 || main.a.E) {
                    break;                          // toi han nhip logic ke tiep
                }
                veTu = nay;
                traLai();
                dat((int) ((nay - lich) * 1000L / NHIP));
                phu = true;
                try {
                    c.repaint();
                    c.serviceRepaints();
                } finally {
                    phu = false;
                }
                tinhPhi(System.currentTimeMillis() - nay);
            }
        } finally {
            traLai();
        }
    }

    private static void tinhPhi(long d) {
        int v = d < 0 ? 0 : d > 100 ? 100 : (int) d;
        chiPhi += (v * 16 - chiPhi) / 8;
    }

    /** kenh 119 muc S_KHUNG: 1 byte che do */
    static void tin(java.io.DataInputStream d) {
        try {
            int v = d.readByte();
            if (v >= 0 && v <= 2) {
                cheDo = v;
            }
        } catch (Throwable e) {
        }
    }

    /** ban thu: chuoi trang thai */
    static String noi() {
        return "khung " + (bat ? 1 : 0) + " phi " + chiPhi / 16 + "ms vat " + n;
    }
}
