import java.io.DataInputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;

/**
 * Lan 67 (app ban 22) - theo dung mo ta cua nguoi choi:
 *  1) Khung "Nâng cấp": luc may chu dang tu nang, NGAY TRONG KHUNG (duoi luoi mon, tren dong mo ta) co 1 dong chu
 *     "Lần N: xịt..." kem nut "Hủy"; bam vao la huy, khong nang nua.
 *  2) Vong quay so: luc "Tự quay" co 1 o o giua, ngay tren hang phim mem, ghi dang quay luot may kem nut "Hủy".
 *     May chu bao ra mon vinh vien thi tu dung. Toc do quay do may chu dat (qsToc 1..3).
 *  3) MENU: dung gan 1 NPC thi dau menu co muc "Thêm NPC"; khong dung gan thi khong co.
 * May chu gui qua lenh 119 (kenh rieng cua app, DauTruong.tin chuyen cac lenh con >= 40 sang day).
 */
public final class TuDong implements ii {

    /** may chu -> app */
    static final int S_CAI_DAT = 40, S_DUNG_QUAY = 41, S_NANG = 42, S_NPC_GAN = 44, S_TEN_QUAY = 46;
    /** app -> may chu */
    static final int C_HUY_NANG = 43, C_THEM_NPC = 45, C_LUAT = 98;      // ban 67: C_LUAT = hoi bang Luat choi cua tro moi [loai tro]

    /** toc do vong quay: 1 = nhu lan 63, 2 = nhanh, 3 = rat nhanh */
    public static int qsToc = 3;

    static boolean ncChay;
    static String ncChu = "";
    static long ncLuc;
    /** o nut "Hủy" trong khung nang cap (toa do man hinh), ncW = 0: khung dang khong ve */
    static int ncX, ncY, ncW, ncH;
    static long ncVe;

    static boolean npcGan;
    static String npcTen = "";

    /** o "dang tu quay" (toa do man hinh) */
    static int qX, qY, qW, qH;
    static long qVe;
    public static int qLuot;
    /** ten mon dang quay (may chu gui) */
    static String qTen = "";

    private final int viec;

    private TuDong(int viec) {
        this.viec = viec;
    }

    /** ii: bam muc menu */
    public void a() {
        if (viec == 1) {
            gui(C_THEM_NPC);
        }
    }

    static void gui(int sub) {
        try {
            jr m = new jr((byte) 119);
            m.c().writeByte(sub);
            kt.a().a(m);
        } catch (Throwable t) {
            System.out.println("[TuDong] gui loi: " + t);
        }
    }

    /** DauTruong.tin: lenh con >= 40 */
    public static void tin(int sub, DataInputStream d) {
        if (sub == CtLoa.L_TIENG || sub == CtLoa.L_TT) {        // ban 72: loa mic cua Chien Truong Sinh Ton
            try {
                CtLoa.tin(sub, d);
            } catch (Throwable t) {
            }
            return;
        }
        if (AnhRong.tin(sub, d)) {              // ban 63: hinh lon tu ve (truoc ban 67 cho nay do PatchAnhRong chen vao tep lop)
            return;
        }
        try {
            if (sub >= MoHop.S_MAN && sub <= MoHop.S_LOI || sub == MoHop.S_NHIEU) {          // ban 76: man Mo hop
                MoHop.tin(sub, d);
            } else if (sub == RuongHoi.S_RUONG) {                      // ban 76: the "Rương clan" trong cua so Ruong do
                RuongHoi.tin(d);
            } else if (sub == MhTren.S_XEM) {                          // ban 76: dai nho quay tren dau nguoi dang mo hop
                MhTren.tin(d);
            } else if (sub >= CtGame.C_VAO && sub <= CtGame.S_CUOI) {       // ban 72: Chien Truong Sinh Ton (100..113 ; 108, 109 da xet o tren)
                CtGame.tin(sub, d);
            } else if (sub == S_CAI_DAT) {
                int t = d.readByte();
                qsToc = t < 1 ? 1 : t > 3 ? 3 : t;
                if (d.available() > 0) {                    // ban 38 (may chu lan 116): hieu ung vao khu, hao quang chuyen dong
                    VaoKhu.che = d.readByte();
                }
                if (d.available() > 0) {
                    HaoQuang.bat = d.readByte() != 0;
                }
                if (d.available() > 0) {
                    HdUi.canhNoi = d.readByte() != 0;       // ban 48
                }
                if (d.available() > 1) {
                    HdUi.canhCuoiKieu = d.readByte();
                    HdUi.canhCuoiLui = d.readByte();
                }
            } else if (sub == S_DUNG_QUAY) {
                HdDi.dungTuQuay();
            } else if (sub == S_NANG) {
                ncChay = d.readByte() != 0;
                ncChu = d.readUTF();
                ncLuc = System.currentTimeMillis();
            } else if (sub == S_TEN_QUAY) {
                d.readByte();
                String t = d.readUTF();
                qTen = t.length() > 18 ? t.substring(0, 17).trim() + "..." : t;
            } else if (sub == TaiXiuGame.S_TRANG_THAI || sub == TaiXiuGame.S_BAO || sub == TaiXiuGame.S_CHAT || sub == TaiXiuGame.S_NGUOI) {     // lan 73: ban Tai xiu
                TaiXiuGame.tin(sub, d);
            } else if (sub == SanhGame.S_SANH) {            // lan 73: o Ban ca / Tai xiu trong sanh OnGame
                SanhGame.mo = d.readByte() & 0xff;
            } else if (sub == TenIcon.S_ICON2) {            // ban 26: bieu tuong thu hai truoc ten (danh hieu ben trai logo hoi)
                TenIcon.tin(d);
            } else if (sub == S_NPC_GAN) {
                npcGan = d.readByte() != 0;
                npcTen = d.readUTF();
            } else if (sub == OAnh.S_O_CO) {               // ban 62: co hinh mon trong o ruong (quan tri chinh)
                OAnh.tin(d);
            } else if (sub == XuongThu.S_THU) {             // ban 46: co thu dang cat (nut Goi thu)
                XuongThu.tin(d);
            } else if (sub == TocDo.S_TOC_DO) {            // ban 38: Tien ich > Tốc độ game chon thang
                TocDo.tuMayChu(d.readByte());
            }
        } catch (Throwable t) {
            System.out.println("[TuDong] tin loi: " + t);
        }
    }

    // ---------------------------------------------------------------- MENU goc: "Thêm NPC" khi dung gan NPC

    /** ae.A(): v = cac muc MENU (chua co "Thoát"), ic = bieu tuong tung muc. Tra ve mang bieu tuong moi. */
    public static short[] menuGoc(Vector v, short[] ic) {
        try {
            if (!npcGan || v == null) {
                return ic;
            }
            v.insertElementAt(new by("Thêm NPC", new TuDong(1)), 0);
            if (ic == null) {
                return null;
            }
            short[] m = new short[ic.length + 1];
            m[0] = 2;                               // trai tim hong (bieu tuong cua "Chức năng")
            System.arraycopy(ic, 0, m, 1, ic.length);
            return m;
        } catch (Throwable t) {
            System.out.println("[TuDong] menu loi: " + t);
            return ic;
        }
    }

    // ---------------------------------------------------------------- ve

    private static void khung(Graphics g, int x, int y, int w, int h, int nen, int vien) {
        g.setColor(vien);
        g.fillRoundRect(x, y, w, h, 8, 8);
        g.setColor(nen);
        g.fillRoundRect(x + 1, y + 1, w - 2, h - 2, 7, 7);
    }

    /** ve 1 dong chu trong o rong "rong"; chu dai hon o thi chay ngang (chay het lai quay lai tu dau) */
    private static void chuChay(Graphics g, String chu, int x, int y, int rong, int cao, int y0) {
        g.setClip(x - 1, y0, rong + 2, cao);
        int tw = main.a.K.a(chu);
        if (tw <= rong) {
            main.a.K.a(g, chu, x, y, 0);
            return;
        }
        int vong = tw + 30;
        int lech = (int) ((System.currentTimeMillis() / 35) % vong);
        main.a.K.a(g, chu, x - lech, y, 0);
        main.a.K.a(g, chu, x - lech + vong, y, 0);
    }

    /**
     * KeyTap.vePreview (dp.a(Graphics), luc ve nhan vat xem truoc cua khung cua hang / nang cap): (x, y) = chan nhan vat xem truoc,
     * s = ti le ve. May chu dang tu nang thi ve dong chu + nut "Hủy" ngay tren o xem truoc: duoi luoi mon, tren dong mo ta.
     */
    public static void veNang(Graphics g, int x, int y, int s) {
        try {
            if (!ncChay) {
                ncW = 0;
                return;
            }
            if (System.currentTimeMillis() - ncLuc > 15000) {
                ncChay = false;                     // qua 15 giay khong co tin moi (mat ket noi...): tu an
                ncW = 0;
                return;
            }
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            int cao = main.a.L.a() + 6;
            int w = HdUi.soCot() * dp.e;           // rong bang luoi mon: 5 cot (doc) / 8 cot (ngang HD)
            if (w < 120 * s) {
                w = 150 * s;
            }
            int x0 = x - 29 * s, y0 = y - 45 * s - cao;
            int wn = main.a.L.a("Hủy") + 14;
            g.setClip(x0, y0, w, cao);
            boolean hd = HdUi.hd();
            khung(g, x0, y0, w, cao, hd ? 0xFFF3C4 : 0xF4F0B8, hd ? 0xD9902A : 0x8A7A2A);
            khung(g, x0 + w - wn - 2, y0 + 2, wn, cao - 4, 0xD8402F, 0x7A1E14);
            main.a.L.a(g, "Hủy", x0 + w - wn / 2 - 2, y0 + 3, 2);
            chuChay(g, ncChu, x0 + 5, y0 + 3, w - wn - 10, cao, y0);
            g.setClip(cx, cy, cw, ch);
            ncX = x0 + g.getTranslateX();
            ncY = y0 + g.getTranslateY();
            ncW = w;
            ncH = cao;
            ncVe = System.currentTimeMillis();
        } catch (Throwable t) {
            ncW = 0;
        }
    }

    /** cuoi hw.a(Graphics) (man vong quay): dang "Tự quay" thi ve o "Đang tự quay: lượt N" + nut "Hủy" o giua, tren hang phim mem */
    public static void veQuay(Graphics g) {
        try {
            if (!HdDi.dangTuQuay()) {
                qW = 0;
                return;
            }
            int tx = g.getTranslateX(), ty = g.getTranslateY();
            g.translate(-tx, -ty);
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            int W = main.a.m, H = main.a.n;
            String chu = (qTen.length() > 0 ? "Đang quay " + qTen : "Đang tự quay") + ": lượt " + qLuot;
            int cao = main.a.L.a() + 8;
            int wn = main.a.L.a("Hủy") + 16;
            int w = main.a.L.a(chu) + wn + 22;
            if (w > W - 8) {
                w = W - 8;
            }
            int x0 = (W - w) / 2, y0 = H - 30 - cao - 4;
            g.setClip(0, 0, W, H);
            boolean hd = HdUi.hd();
            khung(g, x0, y0, w, cao, hd ? 0xFFF3C4 : 0xF4F0B8, hd ? 0xD9902A : 0x8A7A2A);
            khung(g, x0 + w - wn - 3, y0 + 3, wn, cao - 6, 0xD8402F, 0x7A1E14);
            main.a.L.a(g, "Hủy", x0 + w - wn / 2 - 3, y0 + 4, 2);
            chuChay(g, chu, x0 + 7, y0 + 4, w - wn - 14, cao, y0);
            g.setClip(cx, cy, cw, ch);
            g.translate(tx, ty);
            qX = x0;
            qY = y0;
            qW = w;
            qH = cao;
            qVe = System.currentTimeMillis();
        } catch (Throwable t) {
            qW = 0;
        }
    }

    /** KeyTap.g: cham man hinh. true = cham trung o "Hủy" (da xu ly, khong tinh la cham man choi) */
    public static boolean cham(int x, int y) {
        long now = System.currentTimeMillis();
        if (qW > 0 && now - qVe < 600 && HdDi.dangTuQuay() && x >= qX - 4 && x < qX + qW + 4 && y >= qY - 6 && y < qY + qH + 6) {
            HdDi.dungTuQuay();
            return true;
        }
        if (ncW > 0 && ncChay && now - ncVe < 600 && x >= ncX - 4 && x < ncX + ncW + 4 && y >= ncY - 6 && y < ncY + ncH + 6) {
            gui(C_HUY_NANG);
            ncChu = "Đang hủy...";
            return true;
        }
        return false;
    }
}
