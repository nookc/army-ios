import main.GameMidlet;
import java.io.DataInputStream;
import java.util.Hashtable;
import javax.microedition.lcdui.Graphics;

/**
 * Ban 46 (quan tri 08/12 21:59: "khi ngoi tren thu, se co nut o phia tren thanh menu co nut xuong thu, bam nut do se thu hoi thu, thu tu chui
 * vo vet nut khong gian hoac chui ra khi duoc goi ngoi len lai. Hieu ung phai muot"):
 *  - NUT giua mep tren man choi: dang cuoi thu -> "Xuống thú"; da cat thu bang nut nay -> "Gọi thú". Bam -> kenh 119 lenh con C_THU
 *    (1 xuong / 2 goi); may chu cat / mac lai mon thu cuoi (lenh mac do san co nen moi nguoi trong khu deu thay) roi bao S_THU (co thu dang cat).
 *  - HIEU UNG o moi may (ThuMuot.cuoiTruoc goi theoDoi moi khung cho tung nguoi): nguoi vua MAT thu -> than thu lui ve khe nut khong gian
 *    sau lung va khuat dan sau khe, nguoi ha xuong dat em (DI ms); nguoi vua CO thu -> VaoKhu.lai: hieu ung xe rach khong gian san co.
 * Chi so nguyen (CLDC 1.0).
 */
public class XuongThu {
    static final int S_THU = 72, C_THU = 73;
    static final int DI = 720, HA = 280, XA = 44;
    private static boolean cat;                                 // may chu bao: co thu dang cat (bam nut de goi)
    private static boolean tay;                                 // ban 70: may chu bao 2 = dang cuoi thu kieu Hai Long (mon o lop cam tay, app khong tu biet)
    private static hn cuaAi;
    private static long choDen;                                 // da bam, cho may chu toi luc nay (chong bam doi)
    private static long thayLuc;                                // ban 71: khung gan nhat dang o man choi (khong co cua so nao che)
    private static int bx, by, bw, bh;
    private static long veLuc;
    private static final Object KHONG = new Object();
    private static final Hashtable thay = new Hashtable();      // hn -> KHONG | int[] {id anh lop sau, dx, huong}
    private static final Hashtable dangDi = new Hashtable();    // hn -> long[] {luc bat dau, id anh, dx, huong}
    private static int dich;
    private static hn veP;
    private static long[] veD;
    private static int veT;
    static long tgLuc;                                          // HdUi.trenTg: the gioi vua duoc ve

    static void gui(int viec) {
        try {
            jr m = new jr((byte) 119);
            m.c().writeByte(C_THU);
            m.c().writeByte(viec);
            kt.a().a(m);
        } catch (Throwable t) {
        }
    }

    /** TuDong.tin: S_THU */
    public static void tin(DataInputStream d) throws java.io.IOException {
        int v = d.readByte();
        cat = v == 1;
        tay = v == 2;
        long toi = System.currentTimeMillis() + 500;           // giu khoa bam them 0,5 giay sau khi may chu tra loi: bam doi nhanh khong thanh xuong roi len lai ngay
        if (choDen > toi) {
            choDen = toi;
        }
    }

    /** HdUi.phimMem (man the gioi): ve nut */
    public static void ve(Object o, Graphics g) {
        try {
            bw = 0;
            if (main.a.Z != 0 || main.a.r == cd.b()) {
                return;                                         // ban 48: dang mo menu bieu tuong / bang -> an nut (truoc de len menu)
            }
            hj man = main.a.r;
            if (man instanceof dp || man instanceof cy || man instanceof dm || man instanceof hc || man instanceof hk || man instanceof hw || man instanceof jd) {
                return;                                         // ban 67: cua so mo tren the gioi (shop, ruong do, nang cap ...) -> nut khong de len cua so
            }
            if (main.a.A != null || main.a.t != null || main.a.z != null && main.a.z.a) {
                return;                                         // ban 67: dang mo bang chu (Huong dan ...) / hop thoai / dang go chu -> nut khong de len bang
            }                                                   // ban 71: main.a.z la BAN PHIM AO, ban 67 - 70 cu bat phim ao la mat nut (quan tri: "hay bi mat") -> chi an luc go chu (z.a)
            if (System.currentTimeMillis() - tgLuc > 300) {
                return;                                         // khung nay khong ve the gioi (dang o man khac)
            }
            hn toi = GameMidlet.i;
            if (toi == null) {
                return;
            }
            long nay = System.currentTimeMillis();
            if (toi != cuaAi) {
                cuaAi = toi;
                cat = false;
                tay = false;
                gui(0);
            } else if (nay - thayLuc > 1500) {
                gui(0);                                         // ban 71: vua quay lai man choi (dong shop / ruong, ra khoi sanh, doi khu ...): hoi lai trang thai nut
            }
            thayLuc = nay;
            boolean cuoi = !toi.L && (tay || ThuMuot.thuCuoi(toi) != null);
            if (!cuoi && !cat) {
                return;
            }
            String chu = cuoi ? "Xuống thú" : "Gọi thú";
            int W = main.a.m;
            boolean cho = System.currentTimeMillis() < choDen;
            int mau = cho ? 0x6E8FB3 : cuoi ? 0x2E86E0 : 0x8F62FF;
            int w, h, x, y;
            if (HdUi.hd()) {
                w = main.a.L.a(chu) + 20;
                x = (W - w) / 2;
                if (HdUi.docPhim() || main.a.m < 400) {
                    // ban 50 (quan tri 09/12 05:41 gui anh ban doc: nut de len hang nut tren, "cho no ra 1 goc"): ban doc dat o GOC PHAI, duoi hang nut
                    x = W - w - 6;
                }
                y = (HdUi.docPhim() || main.a.m < 400) ? 38 : 22;                                         // ban 48 (quan tri 04:36 "nhich len tren"): sat duoi dong chu chay, tren thanh cong cu
                h = HdUi.nutThu(g, x, y, w, chu, mau);
            } else {
                chu = cuoi ? "xuong thu" : "goi thu";                       // ban 71: chu may Java khong co chu HOA (truoc hien "0uong thu")
                w = main.a.P.a(chu) + 12;
                h = 14;
                x = (W - w) / 2;
                if (x < 106 && W - w - 2 > x) {
                    x = Math.min(106, W - w - 2);               // vung cham bat / tat phim ao + chat cua game goc la x 0..100, y 0..50 (gy.l): nut khong nam de len
                }
                y = 2;
                int cu = g.getColor();
                g.setColor(mau);
                g.fillRoundRect(x, y, w, h, 6, 6);
                g.setColor(cu);
                main.a.P.a(g, chu, x + w / 2, y + 2, 2);
            }
            bx = x;
            by = y;
            bw = w;
            bh = h;
            veLuc = System.currentTimeMillis();
        } catch (Throwable e) {
            bw = 0;
        }
    }

    /** KeyTap.g: cham vao nut */
    public static boolean cham(int x, int y) {
        try {
            long nay = System.currentTimeMillis();
            if (bw <= 0 || nay - veLuc > 600 || x < bx - 4 || x >= bx + bw + 4 || y < by - 4 || y >= by + bh + 6) {
                return false;
            }
            if (nay < choDen) {
                return true;
            }
            hn toi = GameMidlet.i;
            boolean cuoi = toi != null && (tay || ThuMuot.thuCuoi(toi) != null);
            choDen = nay + 1500;
            gui(cuoi ? 1 : 2);
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    /** ThuMuot.cuoiTruoc: nguoi dang cuoi, lop sau cua thu la anh id (de ve lai luc thu chui vao khe) */
    static void nho(hn p, int id, int dx, int huong) {
        try {
            Object c = thay.get(p);
            if (c == KHONG) {
                VaoKhu.lai(p);                                  // vua goi thu: xe rach khong gian, thu + nguoi hien ra
            }
            if (c instanceof int[]) {
                int[] v = (int[]) c;
                v[0] = id;
                v[1] = dx;
                v[2] = huong;
            } else {
                if (thay.size() > 400) {
                    thay.clear();
                }
                thay.put(p, new int[]{id, dx, huong});
            }
            dangDi.remove(p);
        } catch (Throwable e) {
        }
    }

    /** ThuMuot.cuoiTruoc: nguoi KHONG cuoi thu (khung nay) */
    static void khongCuoi(hn p, Graphics g) {
        dich = 0;
        veP = null;
        try {
            Object c = thay.get(p);
            long nay = System.currentTimeMillis();
            if (c instanceof int[]) {
                int[] v = (int[]) c;
                if (dangDi.size() > 60) {
                    dangDi.clear();
                }
                dangDi.put(p, new long[]{nay, v[0], v[1], v[2]});
            }
            if (c != KHONG) {
                if (thay.size() > 400) {
                    thay.clear();
                }
                thay.put(p, KHONG);
            }
            long[] d = (long[]) dangDi.get(p);
            if (d == null || p.L) {
                return;
            }
            int t = (int) (nay - d[0]);
            if (t < 0 || t >= DI) {
                dangDi.remove(p);
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            veP = p;
            veD = d;
            veT = t;
            if (t < HA) {                                       // nguoi ha tu mat yen xuong dat (cham dan)
                int con = HA - t;
                dich = -(ThuMuot.NANG * s) * con / HA * con / HA;
                g.translate(0, dich);
            }
        } catch (Throwable e) {
        }
    }

    /** ThuMuot.cuoiSau: tra lai do ha */
    static void sau(Graphics g) {
        if (dich != 0) {
            g.translate(0, -dich);
            dich = 0;
        }
        if (veP == null) {
            return;
        }
        // ve SAU nguoi (de len canh): khe nut + than thu lui vao khe
        try {
            hn p = veP;
            long[] d = veD;
            int t = veT;
            int s = js.ay <= 0 ? 1 : js.ay;
            int huong = (int) d[3];
            int sau = huong == gx.J ? 1 : -1;                   // phia sau lung tren man hinh
            int lui = XA * t / DI * t / DI;                     // nhanh dan
            int X = (p.aw + sau * (XA - 6)) * s;                // khe nut
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            int cao = 46 * s, day = p.ax * s;
            // khe nut: mo ra 1/4 dau, khep lai 1/4 cuoi
            int mo = t < DI / 4 ? t * 4 * 1000 / DI : t > DI * 3 / 4 ? (DI - t) * 4 * 1000 / DI : 1000;
            int cu = g.getColor();
            int nua = cao * mo / 2000;
            int tam = day - 20 * s;
            g.setColor(VaoKhu.MAU);
            g.fillRect(X - 2 * s, tam - nua, 5 * s, 2 * nua);
            g.setColor(0xFFFFFF);
            g.fillRect(X - s / 2, tam - nua * 8 / 10, 2 * s, 2 * (nua * 8 / 10));
            // than thu lui ve khe, phan da qua khe thi khuat
            try {
                if (sau > 0) {
                    g.clipRect(cx, cy, X - cx, ch);
                } else {
                    g.clipRect(X + s, cy, cx + cw - X - s, ch);
                }
                ThuMuot.ve(g, (int) d[1], p.aw + sau * lui, p.ax, (int) d[2], huong, s);
            } finally {
                g.setClip(cx, cy, cw, ch);
            }
            // hat sang quanh khe
            g.setColor(VaoKhu.MAU2);
            for (int i = 0; i < 5; i++) {
                int a = (t / 30 + i * 13) & 63;
                int r = (6 + (i * 5 + t / 40) % 12) * s;
                g.fillRect(X + VaoKhu.COS[a] * r / 1024, tam + VaoKhu.SIN[a] * r * 2 / 1024, s, s);
            }
            g.setColor(cu);
        } catch (Throwable e) {
        }
        veP = null;
    }
}
