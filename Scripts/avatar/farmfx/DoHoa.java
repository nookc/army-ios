import javax.microedition.rms.RecordStore;

/**
 * Lan 61 - ban DOC (app native apk / ipa man doc): chon do hoa "HD" (may ve net cao, nhu tu lan 42) hay "Thuong" (nhu cu).
 * Dat o man Cai dat cua game, dong 3 (ban goc: "Ket noi: GPRS / Wifi" - khong con y nghia tren app). Chi doi dong nay khi chay trong
 * app native (System.getProperty("j2n.app") khac null) va man DOC; jar J2ME va ban ngang giu nguyen dong goc.
 * Luu: kho RMS "avthuong" CO = Thuong, KHONG co = HD. Vo app (App.m / MainActivity) xem tep rms_61767468756f6e67.db trong thu muc du
 * lieu luc khoi dong de bat / tat may ve net cao -> doi xong phai thoat game mo lai.
 * Goi tu TocDo.caiDat / TocDo.doi (PatchFarmFx da noi 2 ham do vao man Cai dat dm).
 */
public final class DoHoa {

    static final String KHO = "avthuong";
    static boolean co, thuong;

    private DoHoa() {
    }

    static boolean tonTai() {
        try {
            String[] ds = RecordStore.listRecordStores();
            for (int i = 0; ds != null && i < ds.length; i++) {
                if (KHO.equals(ds[i])) {
                    return true;
                }
            }
        } catch (Throwable t) {
        }
        return false;
    }

    public static void caiDat(dm d) {
        co = false;
        try {
            if (System.getProperty("j2n.app") == null || main.a.a.getWidth() >= main.a.a.getHeight()) {
                return;
            }
        } catch (Throwable t) {
            return;
        }
        if (d.l == null || d.l.length <= 3 || d.b == null || d.b.length <= 3) {
            return;
        }
        co = true;
        thuong = tonTai();
        d.l[3] = true;
        d.b[3] = thuong ? 1 : 0;
        kf.eG[3] = new String[]{"HD", "Thường", "Đồ họa"};
    }

    /** dau dm.e(int): dong 3 -> doi HD <-> Thuong. true = da xu ly */
    public static boolean doi(dm d, int n) {
        if (!co || d.g != 3) {
            return false;
        }
        thuong = !thuong;
        try {
            if (thuong) {
                RecordStore r = RecordStore.openRecordStore(KHO, true);
                if (r.getNumRecords() == 0) {
                    r.addRecord(new byte[]{1}, 0, 1);
                }
                r.closeRecordStore();
            } else {
                RecordStore.deleteRecordStore(KHO);
            }
        } catch (Throwable t) {
            System.out.println("[DoHoa] luu loi: " + t);
        }
        d.b[3] = thuong ? 1 : 0;
        try {
            main.a.b("Đã chọn đồ họa " + (thuong ? "Thường (như cũ)" : "HD")
                    + ". Thoát hẳn game rồi mở lại để áp dụng.");
        } catch (Throwable t) {
        }
        return true;
    }
}
