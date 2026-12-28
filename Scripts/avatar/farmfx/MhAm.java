import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import javax.microedition.media.Manager;
import javax.microedition.media.Player;
import javax.microedition.rms.RecordStore;

/**
 * Mo hop - am thanh tu tong hop (/tro/mh_N.wav, chi app). Ban 79 (quan tri 29/12 01:08 "âm thanh khi quay hộp, đang nghe rất nhỏ hoặc không nghe gì"): lam lai het tieng, to va ro tren loa dien thoai.
 *  - Tieng vong quay tron san thanh 1 ban dung theo lich the qua vach (chuan / phat): khong rot nhip luc the chay nhanh, 14 the cuoi cao dan, nen hoi hop len dan toi luc lo mon.
 *  - Loai "audio/x-wav;to": iPhone nghe duoc ca khi gat nut im lang, chi trong luc man Mo hop dang mo (App.m am_to) ; nut loa tren man de tat, nho cho lan sau.
 */
final class MhAm {
    static final int THE = 0, NAP = 1, THUONG = 2, XIN = 3, VANG = 4, DAY = 5, NGOC = 6;
    private static final int NEN = 7, DUNG = 8, SO = 9, R = 22050;
    private static final String KHO = "mhloa", LOAI = "audio/x-wav;to";
    static boolean bat = true;
    private static final Player[][] p = new Player[SO][];
    private static final short[][] goc = new short[SO][];
    private static final int[] ke = new int[SO];
    private static long luc;
    private static volatile Player quay;
    private static volatile boolean mo;
    private static boolean dangQuay;

    private MhAm() {
    }

    static boolean co() {
        return p[THE] != null;
    }

    static void nap() {
        try {
            if (System.getProperty("j2n.app") == null) {
                return;
            }
        } catch (Throwable e) {
            return;
        }
        mo = true;
        try {
            RecordStore r = RecordStore.openRecordStore(KHO, true);
            if (r.getNumRecords() > 0) {
                bat = r.getRecord(1)[0] != 0;
            }
            r.closeRecordStore();
        } catch (Throwable e) {
        }
        for (int k = 0; k < SO; k++) {
            try {
                InputStream in = CtHinh.tep("/tro/mh_" + k + ".wav");
                if (in == null) {
                    continue;
                }
                byte[] d = doc(in);
                if (k == THE || k >= NEN) {
                    short[] s = new short[d.length - 44 >> 1];
                    for (int i = 0; i < s.length; i++) {
                        s[i] = (short) (d[44 + i * 2] & 255 | d[45 + i * 2] << 8);
                    }
                    goc[k] = s;
                }
                if (k < NEN) {
                    Player[] q = new Player[k == THE ? 3 : 1];
                    for (int i = 0; i < q.length; i++) {
                        q[i] = tao(d);
                    }
                    p[k] = q;
                }
            } catch (Throwable e) {
            }
        }
    }

    private static byte[] doc(InputStream in) throws Exception {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        byte[] b = new byte[4096];
        int n;
        while ((n = in.read(b, 0, b.length)) > 0) {
            o.write(b, 0, n);
        }
        return o.toByteArray();
    }

    private static Player tao(byte[] d) throws Exception {
        Player x = Manager.createPlayer(new ByteArrayInputStream(d), LOAI);
        x.realize();
        x.prefetch();
        return x;
    }

    private static void bo(Player x) {
        if (x != null) {
            try {
                x.close();
            } catch (Throwable e) {
            }
        }
    }

    static void dong() {
        mo = false;
        for (int k = 0; k < SO; k++) {
            Player[] q = p[k];
            p[k] = null;
            goc[k] = null;
            for (int i = 0; q != null && i < q.length; i++) {
                bo(q[i]);
            }
        }
        boQuay();
    }

    private static synchronized void boQuay() {
        Player x = quay;
        quay = null;
        dangQuay = false;
        bo(x);
    }

    private static synchronized void giuQuay(Player x) {
        Player cu = quay;
        quay = mo ? x : null;
        bo(cu);
        if (!mo) {
            bo(x);
        }
    }

    /** nut loa tren man: tat / bat, nho cho lan sau */
    static void doi() {
        bat = !bat;
        if (!bat) {
            for (int k = 0; k < SO; k++) {
                for (int i = 0; p[k] != null && i < p[k].length; i++) {
                    try {
                        p[k][i].stop();
                    } catch (Throwable e) {
                    }
                }
            }
            boQuay();
        }
        try {
            RecordStore r = RecordStore.openRecordStore(KHO, true);
            byte[] b = {(byte) (bat ? 1 : 0)};
            if (r.getNumRecords() > 0) {
                r.setRecord(1, b, 0, 1);
            } else {
                r.addRecord(b, 0, 1);
            }
            r.closeRecordStore();
        } catch (Throwable e) {
        }
    }

    static void keu(int k) {
        Player[] q = p[k];
        long nay = System.currentTimeMillis();
        if (!bat || q == null || k == THE && nay - luc < 45 && nay >= luc) {
            return;
        }
        if (k == THE) {
            luc = nay;
        }
        try {
            Player x = q[ke[k]++ % q.length];
            x.stop();
            x.start();
        } catch (Throwable e) {
        }
    }

    // ------------------------------------------------------------------ vong quay

    /** cong mau s vao m tu mau i, doc nhanh buoc / 65536 lan, to / 256 */
    private static void tron(int[] m, short[] s, int i, int buoc, int to) {
        int n = s.length - 1;
        for (long v = 0; i < m.length; i++, v += buoc) {
            int k = (int) (v >> 16);
            if (k >= n) {
                return;
            }
            int f = (int) (v & 65535) >> 1;
            m[i] += (s[k] + ((s[k + 1] - s[k]) * f >> 15)) * to >> 8;
        }
    }

    /** tron san tieng ca vong: n the qua vach luc t[] (ms ke tu luc day the chay), dung han luc 'dung', lo mon luc 'het' */
    static void chuan(int[] t, int n, int dung, int het) {
        boQuay();
        short[] a = goc[THE], b = goc[NEN], c = goc[DUNG];
        if (!bat || a == null || b == null || c == null) {
            return;
        }
        try {
            int cuoi = (int) (het * (long) R / 1000), L = cuoi + R / 25, i0 = Math.max(0, cuoi - b.length), j0 = Math.max(0, b.length - cuoi), to = dung < 3500 ? 170 : 256;
            int[] m = new int[L];
            for (int i = 0; j0 + i < b.length && i0 + i < L; i++) {          // nen: het dung luc lo mon ; vong ngan thi bo doan dau
                m[i0 + i] += b[j0 + i] * (i < 2000 ? i * to / 2000 : to) >> 8;
            }
            for (int i = 0; i < n; i++) {                                    // the thua dan thi go manh dan, 14 the cuoi cao dan
                int cach = i == 0 ? 30 : t[i] - t[i - 1], con = n - i;
                tron(m, a, (int) (t[i] * (long) R / 1000), con < 14 ? 65536 + (14 - con) * 1500 : 61000, Math.min(256, 120 + cach * 136 / 180));
            }
            tron(m, c, (int) (dung * (long) R / 1000), 65536, 240);
            byte[] w = new byte[44 + L * 2];
            dau(w, L * 2);
            for (int i = 0; i < L; i++) {                                    // chan dinh mem
                int v = m[i], u = v < 0 ? -v : v;
                if (u > 21000) {
                    u = 21000 + (int) ((u - 21000) * 11500L / (u - 9500));
                }
                if (L - i < 300) {
                    u = u * (L - i) / 300;
                }
                v = v < 0 ? -u : u;
                w[44 + i * 2] = (byte) v;
                w[45 + i * 2] = (byte) (v >> 8);
            }
            giuQuay(tao(w));
        } catch (Throwable e) {
        }
    }

    private static void so(byte[] w, int i, int v, int n) {
        for (int k = 0; k < n; k++) {
            w[i + k] = (byte) (v >> 8 * k);
        }
    }

    private static void dau(byte[] w, int n) {
        String s = "RIFF....WAVEfmt ";
        for (int i = 0; i < 16; i++) {
            w[i] = (byte) s.charAt(i);
        }
        so(w, 4, 36 + n, 4);
        so(w, 16, 16, 4);
        so(w, 20, 1, 2);
        so(w, 22, 1, 2);
        so(w, 24, R, 4);
        so(w, 28, R * 2, 4);
        so(w, 32, 2, 2);
        so(w, 34, 16, 2);
        w[36] = 'd';
        w[37] = 'a';
        w[38] = 't';
        w[39] = 'a';
        so(w, 40, n, 4);
    }

    /** day the bat dau chay */
    static synchronized void phat() {
        dangQuay = false;
        Player x = quay;
        if (!bat || x == null) {
            return;
        }
        try {
            x.stop();
            x.start();
            dangQuay = true;
        } catch (Throwable e) {
        }
    }

    /** lo mon (het vong hoac bam Bo qua): tat tieng vong quay */
    static synchronized void im() {
        Player x = quay;
        if (dangQuay && x != null) {
            try {
                x.stop();
            } catch (Throwable e) {
            }
        }
        dangQuay = false;
    }

    /** the vua qua vach: ban tron san khong co (het tay phat, vua bat loa giua chung) thi go tung tieng */
    static void the() {
        if (!dangQuay) {
            keu(THE);
        }
    }
}
