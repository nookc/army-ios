import javax.microedition.lcdui.Graphics;

/**
 * Ban 32 (quan tri gui anh phong cho Bau cua cua ban thuong, khoanh goc trai tren: "Hien nut ban phim ao o day", "ca tin nhan, ca ki
 * hieu thoat phong gi nua"). Trong phong cho / ban choi OnGame (lop kx) ban thuong ve phim mem kieu rieng (jy.b) nen KHONG ve cum bieu
 * tuong goc tren nhu o cac khu: nguoi choi khong thay nut bat / tat ban phim ao (vung cham 50 x 50 o goc van chay, chi khong co hinh),
 * khong co bong chat, muon roi ban phai mo Menu.
 *
 * Ban thuong (ban HD co cum nut rieng trong HdUi.vePhimHd - them nut "Roi ban" o do):
 *  - ve(g): cuoi kx.a(Graphics). Ve hinh ban phim ao (hj.ap, cho cu 25, 25), bong chat (hj.aq, 75, 25), ki hieu ROI BAN tu ve (125, 25)
 *    va hinh thu + so thu chua doc o goc phai tren (nhu gw.a(Graphics)). Chi ve khi khong co bang / hop noi nao dang mo.
 *  - cham(): dau kx.l(). Cham bong chat = mo o chat cua ban (chat()), cham ki hieu roi ban = muc "Roi ban" cua Menu (gy.d(5, -1);
 *    dang choi thi game van hoi lai nhu khi chon trong Menu), cham hinh thu = muc "Tin nhan" cua Menu (gy.d(4, -1)). Vung ban phim
 *    ao de gy.l() cua game goc xu ly nhu cu.
 * May khong co cam ung (hj.ap == null) khong ve gi.
 */
public final class NutPhong {

    private NutPhong() {
    }

    static boolean hien() {
        return !HdUi.hd() && hj.ap != null && main.a.r instanceof kx && main.a.t == null && main.a.v == null && main.a.A == null
                && !im.c && main.a.Z == 0;
    }

    public static void ve(Graphics g) {
        try {
            if (!hien()) {
                return;
            }
            int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight(), mau = g.getColor();
            g.setClip(0, 0, main.a.m, 52);
            if (main.a.m()) {
                g.drawImage(hj.ap, 25, 25, 3);
            }
            if (hj.aq != null) {
                g.drawImage(hj.aq, 75, 25, 3);
            }
            veRoi(g, 125, 25);
            if (hj.as > 0 && hj.ao != null) {
                g.drawImage(hj.ao, main.a.m - 8 * gy.Y - 2, 2, 17);
                main.a.L.a(g, String.valueOf(hj.as), main.a.m - 16 * gy.Y - 4, 1 + 6 * gy.Y - gy.ag / 2, 1);
            }
            g.setColor(mau);
            g.setClip(cx, cy, cw, ch);
        } catch (Throwable t) {
        }
    }

    /** ki hieu roi ban: canh cua mo + mui ten di ra (tu ve, 19 x 18 diem quanh tam x, y) */
    static void veRoi(Graphics g, int x, int y) {
        // khung cua (vien sam, long sang)
        g.setColor(0x12384F);
        g.fillRect(x - 9, y - 9, 12, 18);
        g.setColor(0xD9F3FF);
        g.fillRect(x - 8, y - 8, 10, 16);
        g.setColor(0x7CC4EA);
        g.fillRect(x - 8, y - 8, 3, 16);
        // mui ten di ra ben phai (vien sam, than trang)
        g.setColor(0x12384F);
        g.fillRect(x - 3, y - 3, 9, 6);
        g.fillTriangle(x + 4, y - 7, x + 11, y, x + 4, y + 7);
        g.setColor(0xFFFFFF);
        g.fillRect(x - 2, y - 1, 8, 2);
        g.fillTriangle(x + 5, y - 4, x + 9, y, x + 5, y + 4);
    }

    /** mo o chat cua phong (nhu bong chat o cac khu): bat ban phim ao o che do go chu, o chat gui cho ca ban */
    static void chat() {
        try {
            if (!dm.d) {
                dm.d = true;
                dm.b().b[4] = 1;
                main.a.a.b();
            }
            if (main.a.z != null) {
                main.a.z.a = true;
            }
            im.d().d = (cq) main.a.r;
            im.c = true;
        } catch (Throwable t) {
        }
    }

    public static boolean cham() {
        try {
            if (!main.a.f || !hien()) {
                return false;
            }
            if (main.a.a(100, 0, 50, 50)) {
                main.a.f = false;
                main.a.g = false;
                main.a.r.d(5, -1);              // nhu chon "Roi ban" trong Menu (bang menu noi le goi gy.d(lenh, -1))
                return true;
            }
            if (main.a.a(50, 0, 50, 50)) {
                main.a.f = false;
                main.a.g = false;
                chat();
                return true;
            }
            if (hj.as > 0 && main.a.a(main.a.m - 50, 0, 50, 40)) {
                main.a.f = false;
                main.a.g = false;
                main.a.r.d(4, -1);              // nhu chon "Tin nhan" trong Menu: mo man thu / su kien
                return true;
            }
            return false;
        } catch (Throwable t) {
            return false;
        }
    }
}
