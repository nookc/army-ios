import javax.microedition.lcdui.Graphics;

/**
 * Ban 32 (quan tri gui anh phong cho Bau cua cua ban thuong, khoanh goc trai tren: "Hien nut ban phim ao o day", "ca tin nhan, ca ki
 * hieu thoat phong gi nua"). Trong phong cho / ban choi OnGame (lop kx) ban thuong ve phim mem kieu rieng (jy.b) nen KHONG ve cum bieu
 * tuong goc tren nhu o cac khu: nguoi choi khong thay nut bat / tat ban phim ao (vung cham 50 x 50 o goc van chay, chi khong co hinh),
 * khong co bong chat, muon roi ban phai mo Menu.
 *
 * Ban thuong (ban HD co cum nut rieng trong HdUi.vePhimHd):
 *  - ve(g): cuoi kx.a(Graphics). Ve hinh ban phim ao (hj.ap, cho cu 25, 25), bong chat (hj.aq, 75, 25) va hinh thu + so thu chua doc
 *    o goc phai tren (nhu gw.a(Graphics)). Chi ve khi khong co bang / hop noi nao dang mo.
 *  - cham(): dau kx.l(). Cham bong chat = mo o chat cua ban (chat()), cham hinh thu = muc "Tin nhan" cua Menu (gy.d(4, -1)). Vung ban
 *    phim ao de gy.l() cua game goc xu ly nhu cu.
 *  - Ban 33 (quan tri: "bo nay di, k can dau"): BO ki hieu roi ban (canh cua) cua ban 32 - roi ban bang Menu nhu cu.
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
            if (hj.as > 0 && hj.ao != null) {
                g.drawImage(hj.ao, main.a.m - 8 * gy.Y - 2, 2, 17);
                main.a.L.a(g, String.valueOf(hj.as), main.a.m - 16 * gy.Y - 4, 1 + 6 * gy.Y - gy.ag / 2, 1);
            }
            g.setColor(mau);
            g.setClip(cx, cy, cw, ch);
        } catch (Throwable t) {
        }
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

    /**
     * Ban 33 (quan tri gui anh phong Bau cua sau khi bat ban phim ao: "Mat nv"): doi kich thuoc man hinh (bat / tat ban phim ao) thi
     * game goc chi tinh lai BANG vi tri ghe (kx.e()) ma khong dat lai nguoi dang ngoi -> nguoi ngoi ghe duoi nam ngoai man hinh.
     * HdUi.xepPhong (cho PatchFarmFx.xepPhong thay loi goi kx.e() trong main.a.b()) goi ham nay ngay sau kx.e(): xep lai nguoi theo
     * bang ghe moi (kx.f()).
     */
    public static void xepLai() {
        try {
            // ek.e() da tu goi f() (va ek.f() them nguoi vao ir.m -> goi lai se nhan doi): bo qua ek
            if (kx.i != null && main.a.r == kx.i && !(kx.i instanceof ek)) {
                kx.i.f();
            }
        } catch (Throwable t) {
        }
    }

    public static boolean cham() {
        try {
            if (!main.a.f || !hien()) {
                return false;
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
