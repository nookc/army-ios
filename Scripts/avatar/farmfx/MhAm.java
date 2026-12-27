import java.io.InputStream;
import javax.microedition.media.Manager;
import javax.microedition.media.Player;

/** Mo hop - am thanh tu tong hop (/tro/mh_N.wav, chi app): 0 the qua vach, 1 bat nap, 2 mon thuong, 3 cam / do, 4 vang */
final class MhAm {
    private static final int SO = 5;
    private static final int[] TAY = {4, 1, 1, 1, 1};
    static boolean bat = true;
    private static final Player[][] p = new Player[SO][];
    private static final int[] ke = new int[SO];
    private static long luc;

    private MhAm() {
    }

    static boolean co() {
        return VeBan.hd() && p[0] != null;
    }

    static void nap() {
        if (!VeBan.hd()) {
            return;
        }
        for (int k = 0; k < SO; k++) {
            try {
                Player[] q = new Player[TAY[k]];
                for (int i = 0; i < q.length; i++) {
                    InputStream in = CtHinh.tep("/tro/mh_" + k + ".wav");
                    if (in == null) {
                        return;
                    }
                    q[i] = Manager.createPlayer(in, "audio/x-wav");
                    q[i].realize();
                    q[i].prefetch();
                }
                p[k] = q;
            } catch (Throwable e) {
                return;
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

    static void keu(int k) {
        Player[] q = p[k];
        long nay = System.currentTimeMillis();
        if (!bat || q == null || k == 0 && nay - luc < 45 && nay >= luc) {
            return;
        }
        if (k == 0) {
            luc = nay;
        }
        try {
            Player x = q[ke[k]++ % q.length];
            x.stop();
            x.start();
        } catch (Throwable e) {
        }
    }
}
