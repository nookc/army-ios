import java.io.InputStream;
import javax.microedition.media.Manager;
import javax.microedition.media.Player;
import javax.microedition.media.control.VolumeControl;

/** Chien Truong Sinh Ton - am thanh (tu tong hop, tep /ct/am/N.wav). Moi tieng co vai "tay phat" de keu chong len nhau ; tat duoc bang nut loa. */
final class CtAm {
    static final int BAN0 = 0, TRUNG = 4, NO = 5, DAP = 6, HA = 7, DAU = 8, CHET = 9, GAM = 10, COI = 11, THUONG = 12, THANG = 13, CHAM = 14, LAN = 15, CHIEU0 = 16, MAY = 20, LUA = 21, PHUN = 22, CHEM = 23, NUT = 24, NHAT = 25, DAM = 26, SO = 27;
    private static final int[] TAY = {3, 3, 2, 3, 3, 3, 2, 2, 2, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1, 1, 2};
    static boolean bat = true;
    private static final Player[][] p = new Player[SO][];
    private static final int[] ke = new int[SO];
    private static final long[] luc = new long[SO];
    // tieng hen gio
    private static final int H = 16;
    private static final int[] hK = new int[H];
    private static final long[] hT = new long[H];
    private static final float[] hX = new float[H], hZ = new float[H];
    private static int hN;
    private static boolean loi;

    private CtAm() {
    }

    /** nap san (luong phu, luc dang tai dao) */
    static void nap() {
        if (loi || !CtVe3.co()) {
            return;
        }
        // Android chi cho moi app 40 tay phat (truoc Android 9: 14), xin qua la hong: luot dau moi tieng 1 tay, luot sau them tay cho tieng hay keu chong ; het cho thi dung so da xin duoc
        int tong = 0;
        for (int luot = 0; luot < 3; luot++) {
            for (int k = 0; k < SO && tong < 34; k++) {
                Player[] cu = p[k];
                int co = cu == null ? 0 : cu.length;
                if (co != luot || TAY[k] <= luot) {
                    continue;
                }
                try {
                    InputStream in = CtHinh.tep("/ct/am/" + k + ".wav");
                    if (in == null) {
                        loi = true;
                        return;
                    }
                    Player x = Manager.createPlayer(in, "audio/x-wav");
                    x.realize();
                    x.prefetch();
                    Player[] q = new Player[co + 1];
                    if (co > 0) {
                        System.arraycopy(cu, 0, q, 0, co);
                    }
                    q[co] = x;
                    p[k] = q;
                    tong++;
                } catch (Throwable e) {
                    return;                                         // het tay phat cua may: khong danh dau loi, lan sau vao van co tieng
                }
            }
        }
    }

    static void dong() {
        for (int k = 0; k < SO; k++) {
            Player[] q = p[k];
            p[k] = null;
            for (int i = 0; q != null && i < q.length; i++) {
                try {
                    q[i].close();
                } catch (Throwable e) {
                }
            }
        }
    }

    static void keu(int k, int to) {
        if (!bat || to < 4) {
            return;
        }
        Player[] q = p[k];
        long nay = System.currentTimeMillis();
        if (q == null || nay - luc[k] < (k == TRUNG ? 70 : 35) && nay >= luc[k]) {
            return;
        }
        luc[k] = nay;
        try {
            Player x = q[ke[k]++ % q.length];
            x.stop();
            VolumeControl v = (VolumeControl) x.getControl("VolumeControl");
            if (v != null) {
                v.setLevel(to > 100 ? 100 : to);
            }
            x.start();
        } catch (Throwable e) {
        }
    }

    /** tieng o xa: nho dan theo khoang cach, qua xa met thi thoi */
    static void xa(int k, float ax, float az, CtTran t, float xa) {
        float a = ax - t.x, b = az - t.z, q = (float) Math.sqrt(a * a + b * b);
        if (q < xa) {
            float v = 1 - q / xa;
            keu(k, (int) (90 * v * v));
        }
    }

    static void den(int k, float ax, float az, CtTran t, long nao) {
        int i = hN++ % H;
        hK[i] = k;
        hX[i] = ax;
        hZ[i] = az;
        hT[i] = nao;
    }

    /** goi moi khung: tieng hen gio toi luc thi keu */
    static void nhip(CtTran t, long nay) {
        for (int i = 0; i < H; i++) {
            if (hT[i] != 0 && nay >= hT[i]) {
                hT[i] = 0;
                xa(hK[i], hX[i], hZ[i], t, 90);
            }
        }
    }
}
