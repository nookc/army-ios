import java.util.Vector;

/**
 * Lan 61 - MENU (F1) trong nong trai cua minh co them muc "Cham soc nhanh" o dau: bam la app gui chat "cs" trong nong trai (lenh 77),
 * may chu (avatar.Farm.ChamSocNhanh, tu lan 60) mo bang Cham soc nhanh / Cay trong / Vat nuoi / Auto nong trai.
 * PatchFarmFx.chamSoc: go.a(int, int) cho dung menu (case 7) goi ChamSoc.them(vector) truoc khi mo menu.
 * Muc menu mang hanh dong rieng (by(String, ii)): by(String, int) gui id ve man hinh hien tai (main.a.r), khong toi go.a(int, int).
 */
public final class ChamSoc implements ii {

    public ChamSoc() {
    }

    public static void them(Vector v) {
        try {
            v.insertElementAt(new by("Ch\u0103m s\u00f3c nhanh", new ChamSoc()), 0);
        } catch (Throwable t) {
            System.out.println("[ChamSoc] them loi: " + t);
        }
    }

    /** ii: bam muc menu */
    public void a() {
        mo();
    }

    public static void mo() {
        try {
            jr m = new jr((byte) 77);       // CHAT_FARM
            m.c().writeUTF("cs");
            kt.a().a(m);
        } catch (Throwable t) {
            System.out.println("[ChamSoc] gui loi: " + t);
        }
    }
}
