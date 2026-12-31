package j2n;

import javax.microedition.lcdui.Canvas;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban 91 (quan tri 31/12: "tu bay gio co update gi moi thi chi can up len sever, mo game se auto tai full"): man hinh dau tien cua app. Hoi may chu game co goi cap nhat cho ban app nay khong,
 * co thi tai (thanh tien do), cat trong may, nap vao app roi moi chay game: khong phai cai app moi, khong phai thoat ra vo lai. Khong co gi moi thi chi mat 1 lan hoi (0,1 - 0,3 giay, van la hinh AVATAR nhu cu).
 * May chu khong tra loi, mang yeu, goi hong: vao game bang ban dang co. Dut giua chung thi lan sau tai tiep phan con lai.
 * Goi va chu ky: runtime/capnhat.c ; may chay phan ma moi: runtime/vm.c.
 */
public final class CapNhat extends Canvas implements Runnable {
    private static final int LENH = 118, CONG = 14444;
    /** doi may chu tra loi toi da ngan nay roi vao game, phan tai (neu co) lam tiep o duoi, lan sau mo app thi dung */
    private static final int DOI_MS = 3500;

    static native int nen();

    static native String ma();

    static native int so();

    static native int trongMay(int[] a);

    /** goi gan nhat bi loai o may nay (0 = khong co) - bao cho may chu biet de khong nhac tai lai goi do */
    static int hongSo;

    static native int mo(int so, int tong);

    static native int ghi(byte[] b, int n);

    static native int xong();

    static native int apDung();

    static native void bo();

    static native void on();

    private final String game;
    private final long dau = System.currentTimeMillis();
    /** 0 dang hoi, 1 dang tai, 2 mang yeu dang thu lai, 3 xong */
    private volatile int buoc;
    private volatile int da, tong;
    private volatile boolean vao;
    private long taiT, xongT;
    private Image logo, thanh, day, so, tim, nut;
    private final Image[] chu = new Image[4];
    private boolean nap;
    private int nx, ny, nw, nh;

    private CapNhat(String game) {
        this.game = game;
    }

    /** tra false = nen tang khong co phan nay, vao game luon */
    static boolean bat(String game) {
        try {
            if (nen() == 0) {
                return false;
            }
            CapNhat c = new CapNhat(game);
            Ui.setCurrent(c);
            new Thread(c).start();
            c.nhip();
            return true;
        } catch (Throwable e) {
            System.out.println("[capnhat] " + e);
            return false;
        }
    }

    /** ve lai deu dan, het gio doi thi vao game */
    private void nhip() {
        new Thread(new Runnable() {
            public void run() {
                while (!vao) {
                    repaint();
                    try {
                        Thread.sleep(33);
                    } catch (InterruptedException e) {
                    }
                    if (buoc == 0 && System.currentTimeMillis() - dau > DOI_MS) {
                        vaoGame();
                    }
                }
            }
        }).start();
    }

    private void vaoGame() {
        synchronized (this) {
            if (vao) {
                return;
            }
            vao = true;
        }
        Ui.callSerially(new Runnable() {
            public void run() {
                try {
                    apDung();
                } catch (Throwable e) {
                    System.out.println("[capnhat] " + e);
                }
                Boot.vaoGame(game);
                new Thread(new Runnable() {
                    public void run() {
                        try {
                            Thread.sleep(2600);
                        } catch (InterruptedException e) {
                        }
                        if (Boot.vaoDuoc && Ui.loiVe < 6) {     // game da chay va ve duoc: goi nay dung duoc. Khong thi 3 lan mo app nhu vay la bo goi
                            on();
                        }
                    }
                }).start();
            }
        });
    }

    // ------------------------------------------------------------------ hoi va tai

    public void run() {
        try {
            for (int lan = 0; lan < 6; lan++) {
                int k = lam();
                if (k != 2) {
                    break;
                }
                if (tong == 0) {                            // chua hoi duoc may chu: thu lai 1 lan thoi
                    if (lan > 0) {
                        break;
                    }
                    Thread.sleep(400);
                    continue;
                }
                buoc = 2;
                Thread.sleep(1200);
            }
        } catch (Throwable e) {
            System.out.println("[capnhat] " + e);
        }
        buoc = 3;
        xongT = System.currentTimeMillis();
        if (tong > 0 && !vao) {
            try {
                Thread.sleep(350);                          // cho thanh day het roi moi doi man
            } catch (InterruptedException e) {
            }
        }
        vaoGame();
    }

    private static void i4(byte[] b, int o, int v) {
        b[o] = (byte) (v >> 24);
        b[o + 1] = (byte) (v >> 16);
        b[o + 2] = (byte) (v >> 8);
        b[o + 3] = (byte) v;
    }

    private static int i4(byte[] b, int o) {
        return (b[o] & 255) << 24 | (b[o + 1] & 255) << 16 | (b[o + 2] & 255) << 8 | b[o + 3] & 255;
    }

    private static boolean guiHet(int fd, byte[] b) {
        int o = 0;
        while (o < b.length) {
            int n = Net.write(fd, b, o, b.length - o);
            if (n <= 0) {
                return false;
            }
            o += n;
        }
        return true;
    }

    private static boolean docHet(int fd, byte[] b, int n) {
        int o = 0;
        while (o < n) {
            int k = Net.read(fd, b, o, n - o);
            if (k <= 0) {
                return false;
            }
            o += k;
        }
        return true;
    }

    /** 0 khong co gi moi, 1 da tai xong, 2 dut giua chung */
    private int lam() {
        int[] a = new int[1];
        int co = trongMay(a);
        hongSo = a[0];
        int fd = Net.connect("127.0.0.1", CONG);
        if (fd < 0) {
            return 2;
        }
        try {
            Net.timeout(fd, 12000);
            byte[] g = new byte[3 + 1 + 16 + 4 + 4 + 1];
            g[0] = LENH;
            g[2] = (byte) (g.length - 3);
            g[3] = 1;
            String m = ma();
            for (int i = 0; i < 16; i++) {
                g[4 + i] = (byte) m.charAt(i);
            }
            i4(g, 20, co);
            i4(g, 24, a[0]);
            g[28] = (byte) nen();
            byte[] r = new byte[16];
            if (!guiHet(fd, g) || !docHet(fd, r, 11) || r[0] != LENH) {
                return 2;
            }
            int s = i4(r, 3), t = i4(r, 7);                 // goi may chu dang phat, dai bao nhieu ; -1 = khong co y kien, 0 = dung ban goc
            if (s == -1 || s == co || s != 0 && s == a[0]) {
                return 0;
            }
            if (s == 0) {
                if (co != 0) {
                    bo();
                }
                return 0;
            }
            int o = mo(s, t);
            if (o < 0) {
                return 0;
            }
            da = o;
            tong = t;
            if (taiT == 0) {
                taiT = System.currentTimeMillis();
            }
            buoc = 1;
            if (o < t) {
                byte[] h = new byte[3 + 9];
                h[0] = LENH;
                h[2] = 9;
                h[3] = 2;
                i4(h, 4, s);
                i4(h, 8, o);
                if (!guiHet(fd, h)) {
                    return 2;
                }
                byte[] b = new byte[32768];
                while (da < t) {
                    int n = Net.read(fd, b, 0, Math.min(b.length, t - da));
                    if (n <= 0) {
                        return 2;
                    }
                    if (ghi(b, n) < 0) {
                        return 0;
                    }
                    da += n;
                }
            }
            return xong() == 1 ? 1 : 2;
        } finally {
            Net.close(fd);
        }
    }

    // ------------------------------------------------------------------ ve

    private static Image hinh(String t) {
        try {
            return Image.createImage(t);
        } catch (Throwable e) {
            return null;
        }
    }

    /** be ngang tung chu trong hang so cn_so.png (o 12 x 16) */
    private static final byte[] RS = {8, 5, 7, 7, 8, 7, 7, 6, 7, 7, 10, 3, 5, 10, 8, 8};

    private static int veSo(Graphics g, Image so, String s, int x, int y) {        // g = null: chi do be ngang
        int x0 = x;
        for (int i = 0; i < s.length(); i++) {
            int k = "0123456789%,/MKB".indexOf(s.charAt(i));
            if (k >= 0 && g != null) {
                g.drawRegion(so, k * 12, 0, 12, 16, 0, x - 1, y, 0);
            }
            x += k < 0 ? 3 : RS[k];
        }
        return x - x0;
    }

    private static String mb(int b) {
        int v = b / 104858;
        return v / 10 + "," + v % 10;
    }

    protected void paint(Graphics g) {
        int w = Disp.width(), h = Disp.height();
        long nay = System.currentTimeMillis();
        for (int i = 0; i < 16; i++) {                          // nen giong het man AVATAR luc mo app
            int y0 = h * i / 16, y1 = h * (i + 1) / 16;
            g.setColor(7 - i / 12, 10 + i * 8 / 15, 23 + i * 4 / 15);
            g.fillRect(0, y0, w, y1 - y0);
        }
        if (logo == null) {
            logo = hinh("/normal/lg.png");
        }
        boolean hien = tong > 0 || buoc == 0 && nay - dau > 1200;
        if (hien && !nap) {
            nap = true;
            thanh = hinh("/n4/cn_thanh.png");
            day = hinh("/n4/cn_day.png");
            so = hinh("/n4/cn_so.png");
            tim = hinh("/n4/cn_tim.png");
            for (int i = 0; i < 4; i++) {
                chu[i] = hinh("/n4/cn_chu" + i + ".png");
            }
        }
        int cy = h / 2;
        if (logo != null) {
            g.drawImage(logo, w / 2, cy, Graphics.HCENTER | Graphics.VCENTER);
        }
        if (!hien) {
            return;
        }
        if (tim != null) {                                      // trai tim nho bay len
            for (int i = 0; i < 9; i++) {
                int ck = 5200 + i * 370;
                long t = (nay + i * 1931L) % ck;
                int y = h - (int) (t * (h + 40) / ck) + 20, x = w * (i * 2 + 1) / 18 + (int) (Math.sin((t + i * 700) / 620.0) * 9);
                g.drawImage(tim, x, y, Graphics.HCENTER | Graphics.VCENTER);
            }
        }
        int b = tong > 0 ? buoc == 3 ? 2 : buoc == 2 ? 3 : 1 : 0, y = Math.min(h - 52, cy + 44);
        if (chu[b] != null) {
            g.drawImage(chu[b], w / 2, y, Graphics.HCENTER | Graphics.TOP);
        }
        if (thanh == null || day == null || so == null) {
            return;
        }
        int bw = thanh.getWidth(), bh = thanh.getHeight(), x = (w - bw) / 2, v = bw - 8;
        y += 20;
        g.drawImage(thanh, x, y, 0);
        if (tong > 0) {
            int p = (int) ((long) da * v / tong);
            if (p > 0) {
                g.drawRegion(day, 0, 0, p, day.getHeight(), 0, x + 4, y + (bh - day.getHeight()) / 2, 0);
            }
            String s = (int) ((long) da * 100 / tong) + "%";
            veSo(g, so, s, tong > 200000 ? x + 4 : w / 2 - veSo(null, so, s, 0, 0) / 2, y + bh + 3);
            if (tong > 200000) {
                s = mb(da) + "/" + mb(tong) + " MB";
                veSo(g, so, s, x + bw - 4 - veSo(null, so, s, 0, 0), y + bh + 3);
            }
        } else {                                                // chua biet dai bao nhieu: vach chay qua lai
            int q = (int) (nay / 6 % (v + 60)) - 60, a = Math.max(0, q), e = Math.min(v, q + 60);
            if (e > a) {
                g.drawRegion(day, a, 0, e - a, day.getHeight(), 0, x + 4 + a, y + (bh - day.getHeight()) / 2, 0);
            }
        }
        if (tong > 0 && nay - taiT > 20000 && buoc != 3) {     // mang cham: cho vao game truoc, phan con lai tai lan sau
            if (nut == null) {
                nut = hinh("/n4/cn_nut.png");
            }
            if (nut != null) {
                nw = nut.getWidth();
                nh = nut.getHeight();
                nx = (w - nw) / 2;
                ny = Math.min(h - nh - 4, y + bh + 26);
                g.drawImage(nut, nx, ny, 0);
            }
        }
    }

    protected void pointerPressed(int x, int y) {
        if (nw > 0 && x >= nx - 8 && x < nx + nw + 8 && y >= ny - 8 && y < ny + nh + 8) {
            vaoGame();
        }
    }

    protected void keyPressed(int k) {
        if (nw > 0) {
            vaoGame();
        }
    }
}
