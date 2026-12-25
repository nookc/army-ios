import java.io.DataInputStream;
import java.util.Vector;
import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Chien Truong Sinh Ton tren MAY JAVA (jar, khong co may ve 3D): nhin tu tren xuong 53 do, bac o tren. Nen dao, cay, nha, boss, sung la hinh dung san tu chinh mo hinh
 * 3D cua app (8 diem / met, chieu doc x 0,8 ; do cao x 0,6) ; nguoi choi la nhan vat that cua game.
 */
final class CtVe2 {
    /** khung hinh nguoi nam (bi guc) */
    private static final int KHUNG_GUC = 5;
    private static final int O = 256, NGANG = 20, DOC = 16, NHO = 24, DAI = 640 * 8, CAO = DAI * 8 / 10;
    private Image vat, sung, no40, no64;
    private final Image[] boss = new Image[6];
    private static final int[][] BO = {{92, 104, 82}, {120, 110, 86}, {128, 116, 90}, {132, 104, 66}, {120, 112, 88}, {176, 150, 96}};
    private short[] vX, vY, vW, vH, aX, aY;
    private byte[] vL;
    private boolean[] cayTo;
    private int[] pX, pY;
    private int soVat;
    // o nen da giai nen
    private final Image[] o = new Image[NHO];
    private final int[] oK = new int[NHO];
    private final long[] oT = new long[NHO];
    private int camX, camY, x0, y0, W, H;
    private BanDo3D map;

    void nap() {
        vat = CtHinh.a("v");
        sung = CtHinh.a("sg");
        try {
            no40 = Image.createImage("/dt/no40.png");
            no64 = Image.createImage("/dt/no64.png");
        } catch (Throwable e) {
        }
        for (int i = 0; i < NHO; i++) {
            oK[i] = -1;
        }
        try {
            DauTruong.nap();
            DataInputStream d = new DataInputStream(CtHinh.tep("/ct/vat2.bin"));
            int n = d.readShort();
            vX = new short[n];
            vY = new short[n];
            vW = new short[n];
            vH = new short[n];
            aX = new short[n];
            aY = new short[n];
            cayTo = new boolean[n];
            for (int i = 0; i < n; i++) {
                vX[i] = d.readShort();
                vY[i] = d.readShort();
                vW[i] = d.readShort();
                vH[i] = d.readShort();
                aX[i] = d.readShort();
                aY[i] = d.readShort();
                cayTo[i] = d.readShort() != 0;
            }
            soVat = d.readUnsignedShort();
            vL = new byte[soVat];
            pX = new int[soVat];
            pY = new int[soVat];
            for (int i = 0; i < soVat; i++) {
                vL[i] = d.readByte();
                pX[i] = d.readUnsignedShort() * 8 / 100;
                pY[i] = (64000 - d.readUnsignedShort()) * 64 / 1000;
            }
            d.close();
        } catch (Throwable e) {
            System.out.println("[Ct2] nap: " + e);
            soVat = 0;
        }
    }

    // ------------------------------------------------------------------ toa do

    private int mx(float x) {
        return x0 + (int) (x * 8) - camX;
    }

    private int my(float z, float cao) {
        return y0 + (int) ((640 - z) * 6.4f - cao * 4.8f) - camY;
    }

    private float cao(float x, float y, float z) {
        float h = y - map.cao(x, z);
        return h < 0 ? 0 : h;
    }

    // ------------------------------------------------------------------ nen

    private Image nen(int k, long nay) {
        int cu = 0;
        for (int i = 0; i < NHO; i++) {
            if (oK[i] == k) {
                oT[i] = nay;
                return o[i];
            }
            if (oT[i] < oT[cu]) {
                cu = i;
            }
        }
        Image m = null;
        o[cu] = null;
        try {
            m = Image.createImage("/ct/n/" + k + ".png");
        } catch (Throwable e) {
        }
        o[cu] = m;
        oK[cu] = k;
        oT[cu] = nay;
        return m;
    }

    private void veNen(Graphics g, long nay) {
        for (int j = camY / O; j <= (camY + H - 1) / O && j < DOC; j++) {
            for (int i = camX / O; i <= (camX + W - 1) / O && i < NGANG; i++) {
                Image m = nen(j * NGANG + i, nay);
                int x = x0 + i * O - camX, y = y0 + j * O - camY;
                if (m != null) {
                    g.drawImage(m, x, y, 0);
                } else {
                    g.setColor(0x24505F);
                    g.fillRect(x, y, O, O);
                }
            }
        }
    }

    // ------------------------------------------------------------------ 1 khung

    private final CtNv[] ds = new CtNv[40];
    private final int[] dy = new int[40];

    void ve(Graphics g, CtTran t, int x, int y, int w, int h, long nay, float dt) {
        map = t.map;
        x0 = x;
        y0 = y;
        W = w;
        H = h;
        g.setClip(x, y, w, h);
        synchronized (t) {
            CtNv m = t.t;
            if (!t.conSong() && t.xem >= 0 && t.xem < t.ng.length && t.ng[t.xem].co) {
                m = t.ng[t.xem];
            }
            t.nhinX = w / 16f + 1.5f;
            t.nhinTren = h * .58f / 6.4f + 1.5f;
            t.nhinDuoi = h * .42f / 6.4f + 1.5f;
            float hm = m.tt == CtTran.T_DU ? cao(m.x, m.y, m.z) : 0;
            camX = (int) (m.x * 8) - w / 2;
            camY = (int) ((640 - m.z) * 6.4f - Math.max(Math.min(hm, 20) * 4.8f, Math.min(hm, 60) * 4.8f - h * .58f + 104)) - h * 58 / 100;      // man thap: van thay nguoi + du
            camX = camX < 0 ? 0 : camX > DAI - w ? DAI - w : camX;
            camY = camY < 0 ? 0 : camY > CAO - h ? CAO - h : camY;
            veNen(g, nay);
            if (!t.cho) {
                bo(g, t);
            }
            for (int i = 0; i < t.hu.length; i++) {                  // sat dat: vong canh bao, song
                CtHu e = t.hu[i];
                if (e.on && nay >= e.bd && (e.loai == 4 || e.loai == 5)) {
                    matDat(g, e, nay);
                }
            }
            if (t.muc != null && t.conSong()) {
                g.setColor(0xFF4A32);
                int r = t.muc.boss ? 30 : 15, sx = mx(t.muc.x), sy = my(t.muc.z, 0);
                g.drawArc(sx - r, sy - r * 4 / 5, 2 * r, r * 8 / 5, 0, 360);
                g.drawArc(sx - r + 1, sy - r * 4 / 5 + 1, 2 * r - 2, r * 8 / 5 - 2, 0, 360);
            }
            for (int i = 0; i < t.nS; i++) {                         // sung duoi dat
                sungDat(g, t, i, nay);
            }
            // ---- nguoi, boss: xep theo hang (tren -> duoi) xen voi cay, nha
            int n = 0;
            for (int i = 0; i < t.ng.length + t.bo.length; i++) {
                CtNv v = i < t.ng.length ? t.ng[i] : t.bo[i - t.ng.length];
                v.sx = -9999;
                if (v.vang || v != t.t && !v.co || v.biLoai && nay - v.ttT > 4000 || v.tt == CtTran.T_CHET && nay - v.ttT > 4000) {
                    continue;
                }
                int a = mx(v.x), b = my(v.z, 0);
                if (a < x - 120 || a > x + w + 120 || b < y - 120 || b > y + h + (v.tt == CtTran.T_DU ? 460 : 160)) {      // dang treo du: chan bong o xa phia duoi man, nguoi van o giua man
                    continue;
                }
                int k = n++;
                while (k > 0 && dy[k - 1] > b) {
                    dy[k] = dy[k - 1];
                    ds[k] = ds[k - 1];
                    k--;
                }
                dy[k] = b;
                ds[k] = v;
            }
            int i = 0, j = 0, duoi = camY + h + 300, tx = mx(m.x), ty = my(m.z, 0);
            boolean mc = m.song() && m.tt != CtTran.T_DU;
            int lo = 0, hi = soVat;
            while (lo < hi) {                                        // vat dau tien co chan duoi mep tren man
                int c = lo + hi >> 1;
                if (pY[c] < camY - 4) {
                    lo = c + 1;
                } else {
                    hi = c;
                }
            }
            i = lo;
            while (i < soVat && pY[i] < duoi || j < n) {
                boolean cay = i < soVat && pY[i] < duoi && (j >= n || y0 + pY[i] - camY <= dy[j]);
                if (cay) {
                    int k = vL[i] & 255, a = x0 + pX[i] - camX - aX[k], b = y0 + pY[i] - camY - aY[k];
                    if (vat != null && a < x + w && a + vW[k] > x && b < y + h && b + vH[k] > y
                            && !(cayTo[k] && mc && y0 + pY[i] - camY > ty && tx > a + vW[k] / 7 && tx < a + vW[k] * 6 / 7 && ty - 22 > b && ty - 40 < b + vH[k])) {      // tan cay che nhan vat minh: khong ve
                        g.drawRegion(vat, vX[k], vY[k], vW[k], vH[k], 0, a, b, 0);
                    }
                    i++;
                } else {
                    CtNv v = ds[j++];
                    if (v.boss) {
                        veBoss(g, v, nay);
                    } else {
                        nguoi(g, t, v, nay);
                    }
                    float a = v.x - t.t.x, b = v.z - t.t.z;
                    v.xa = (float) Math.sqrt(a * a + b * b);
                    v.moi = false;
                }
            }
            for (int k = 0; k < t.hu.length; k++) {
                CtHu e = t.hu[k];
                if (e.on && nay >= e.bd) {
                    if (nay - e.bd >= e.dai) {
                        e.on = false;
                    } else if (e.loai != 4 && e.loai != 5) {
                        hieu(g, t, e, nay);
                    }
                }
            }
            for (int k = 0; k < CtTran.NS; k++) {
                if (t.sT[k] != 0) {
                    t.sPx[k] = mx(t.sX[k]);
                    t.sPy[k] = my(t.sZ[k], 0) - ((t.sK[k] >> 4) >= CtTran.BOSS0 ? 62 : 46) - (int) (nay - t.sT[k]) / 28;
                }
            }
            if (t.muc != null && t.conSong()) {                      // dich o ngoai man: cham do o mep man
                int a = mx(t.muc.x), b = my(t.muc.z, 0);
                if (a < x || a > x + w || b < y || b > y + h) {
                    CtHinh.giua(g, "dau", 0, 16, Math.max(x + 8, Math.min(x + w - 8, a)), Math.max(y + 8, Math.min(y + h - 8, b)));
                }
            }
        }
        g.setClip(x, y, w, h);
    }

    private void bo(Graphics g, CtTran t) {
        int r = (int) (t.br * 8), cx = mx(t.bx), cy = my(t.bz, 0);
        if (r < 8) {
            return;
        }
        for (int i = -2; i < 3; i++) {
            g.setColor(i == 0 ? 0xBFE4FF : i == -1 || i == 1 ? 0x62B0FF : 0x2F6FD0);
            g.drawArc(cx - r - i, cy - r * 4 / 5 - i, 2 * r + 2 * i, r * 8 / 5 + 2 * i, 0, 360);
        }
    }

    private void bong(Graphics g, int x, int y, int r) {
        Image im = CtHinh.a(r < 20 ? "bo" : "bo2");
        if (im != null) {
            g.drawImage(im, x, y, 3);
        }
    }

    // ------------------------------------------------------------------ nguoi choi

    static void than(Graphics g, Vector mac, int khung, int x, int y, int huong) {
        CtNv.xep(mac);
        for (int i = 0; i < mac.size(); i++) {
            ld p = fx.a(((hx) mac.elementAt(i)).a);
            if (p != null && (p.j == 5 || p.j >= 10 && p.j <= 60)) {
                HdUi.vePhanAn(p, g, khung, x, y, huong);
            }
        }
    }

    /** khau duoi dat: bong, vet sang mo cung mau tia, hinh sung ; khau doi duoc thi hien ten */
    private void sungDat(Graphics g, CtTran t, int i, long nay) {
        int a = mx(t.sGX[i]), b = my(t.sGZ[i], 0), l = t.sL[i] & 3, id = t.sId[i];
        if (sung == null || a < x0 - 30 || a > x0 + W + 30 || b < y0 - 30 || b > y0 + H + 30) {
            return;
        }
        bong(g, a, b + 2, 12);
        DauTruong.sang(g, SANG[l], (nay / 90 + id * 5) % 16 < 8 ? 4 : 3, a, b - 2);
        g.drawRegion(sung, (id * 5 + 3 & 15) * 52, l * 48, 52, 48, 0, a - 26, b - 27, 0);
        if (i == t.sungDoi) {
            CtHinh.chu(g, CtTran.TEN_SUNG[l], a, b - 32, 2, 2);
        }
    }

    private void veSung(Graphics g, CtNv v, int x, int y, long nay) {
        if (sung != null && v.sung != CtTran.DAM) {
            int k = (int) (v.yaw / .3926991f + 32.5f) & 15, lui = nay - v.banT < 90 && nay >= v.banT ? 2 : 0;
            int a = (int) (Math.sin(v.yaw) * (7 - lui) + Math.cos(v.yaw) * 9), b = (int) (Math.cos(v.yaw) * (6 - lui));
            g.drawRegion(sung, k * 52, (v.sung & 3) * 48, 52, 48, 0, x + a - 26, y - 13 - b - 24, 0);
        }
    }

    private static final int[] MAU_DU = {0xB8322A, 0x2F62A8, 0xD67A22, 0x3F7D46, 0xC79A2C, 0x5C4590};

    private void nguoi(Graphics g, CtTran t, CtNv v, long nay) {
        int sx = mx(v.x), sy = my(v.z, 0), len = 0;
        if (v.tt == CtTran.T_CHET) {
            CtHinh.giua(g, "dau", 1, 16, sx, sy - 6 - (int) Math.min(18, (nay - v.ttT) / 60));
            return;
        }
        java.util.Vector mac = v == t.t ? v.mac : CtVe3.doVe(v, nay);
        if (mac == null) {                                           // vua vao, hinh do chua tai du: khoan ve (khong thi chi thay cai dau)
            v.sx = -9999;
            return;
        }
        v.sx = sx;
        boolean du = v.tt == CtTran.T_DU;
        if (du) {
            len = (int) (Math.min(60, cao(v.x, v.y, v.z)) * 4.8f);
        }
        bong(g, sx, sy, 12);
        sy -= len;
        boolean guc = v.tt == CtTran.T_GUC;
        v.sy = sy - (guc ? 26 : 46);
        float qx = v.x - v.dx, qz = v.z - v.dz;                      // dx, dz: cho khung truoc -> co dang di khong
        boolean di = qx * qx + qz * qz > .0004f;
        v.dx = v.x;
        v.dz = v.z;
        if (di) {
            v.hinhT = nay;
        }
        int huong = Math.sin(v.yaw) < 0 ? 2 : 0;
        if (guc) {                                                   // guc: nam sap, nhich theo buoc bo
            if (mac != null) {
                than(g, mac, KHUNG_GUC, sx, sy + (nay - v.hinhT < 160 ? (int) (nay / 180 & 1) : 0), huong);
            }
            if (v == t.t || t.cungDoi(v)) {
                CtHinh.giua(g, "dau2", 2, 16, sx, sy - 32 - (int) (nay / 260 & 1));
            }
            return;
        }
        long dam = nay - v.banT;
        boolean dangDam = v.sung == CtTran.DAM && dam >= 0 && dam < 240;
        if (dangDam) {                                               // dam: nguoi chom toi roi lui
            int q = (int) (dam < 90 ? dam * 6 / 90 : (240 - dam) * 6 / 150);
            sx += (int) (Math.sin(v.yaw) * q);
            sy -= (int) (Math.cos(v.yaw) * q * .8);
        }
        int khung = du ? 0 : dangDam ? 7 : nay - v.hinhT < 160 ? 1 + (int) ((nay / 120 + v.id) & 1) : 0;
        CtNv cuu = du ? null : t.dangCuuAi(v, nay);
        if (cuu != null) {                                           // dang cuu: quay ve nguoi nam, cui xuong, hai tay an tung nhip, cat sung
            int nhip = (int) (nay / 210 & 1);
            huong = cuu.x < v.x ? 2 : 0;
            khung = nhip == 0 ? 7 : 0;
            sy += 2 + nhip;
        }
        if (v.tt == CtTran.T_LAN && nay - v.ttT < 500) {
            int k = (int) (nay - v.ttT);
            sy -= (k < 250 ? k : 500 - k) / 16;
            huong = (k / 125 & 1) == 0 ? huong : 2 - huong;
        }
        boolean sau = Math.cos(v.yaw) > .35;                         // quay len tren: sung nam sau lung nguoi
        if (!du && sau && cuu == null) {
            veSung(g, v, sx, sy, nay);
        }
        if (du) {
            int m = MAU_DU[v.id % MAU_DU.length];                     // tan du soc nhu ban app, day cham vao hai vai
            g.setColor(0xE8E0D0);
            for (int i = -2; i < 3; i++) {
                if (i != 0) {
                    g.drawLine(sx + i * 12 + (i < 0 ? -1 : 1), sy - 65, sx + (i < 0 ? -7 : 7), sy - 18);
                }
            }
            g.setColor(m);
            g.fillArc(sx - 26, sy - 86, 52, 44, 0, 180);
            g.setColor(0xE9DFC6);
            g.fillArc(sx - 17, sy - 86, 34, 44, 0, 180);
            g.setColor(m);
            g.fillArc(sx - 7, sy - 86, 14, 44, 0, 180);
        }
        if (mac != null) {
            than(g, mac, khung, sx, sy, huong);
        }
        if (!du && !sau && cuu == null) {
            veSung(g, v, sx, sy, nay);
        }
        if (dangDam && dam < 150) {                                  // nam dam: ba net gio ngan theo huong dam
            float si = (float) Math.sin(v.yaw), co = (float) Math.cos(v.yaw);
            int px = sx + (int) (si * 17), py = sy - 15 - (int) (co * 12);
            g.setColor(0xFFF2D8);
            for (int i = -1; i < 2; i++) {
                int ax = px + (int) (co * i * 4), ay = py + (int) (si * i * 3), q = i == 0 ? 7 : 4;
                g.drawLine(ax, ay, ax + (int) (si * q), ay - (int) (co * q * .8f));
            }
        }
        if (v == t.t) {
            CtHinh.giua(g, "dau", 2, 16, sx, sy - 52);
        } else if (t.cungDoi(v)) {
            CtHinh.giua(g, "dau2", 0, 16, sx, sy - 52);
        }
    }

    private void veBoss(Graphics g, CtNv v, long nay) {
        int l = v.loai - 2, sx = mx(v.x), sy = my(v.z, 0), len = l == 5 ? (int) (cao(v.x, v.y, v.z) * 4.8f) : 0;
        int[] q = BO[l];
        if (boss[l] == null) {
            boss[l] = CtHinh.a("b" + v.loai);
        }
        if (v.tt == CtTran.T_CHET && nay - v.ttT > 900) {
            CtHinh.giua(g, "dau", 1, 16, sx, sy - 10);
            return;
        }
        bong(g, sx, sy, 30);
        sy -= len;
        v.sx = sx;
        v.sy = sy - q[2] + 6;
        float qx = v.x - v.dx, qz = v.z - v.dz;
        boolean di = qx * qx + qz * qz > .0002f;
        v.dx = v.x;
        v.dz = v.z;
        int k = (int) (v.yaw / .7853982f + 16.5f) & 7, c = v.tt >= 10 ? 2 : di || l == 5 ? (int) (nay / (l == 5 ? 260 : 190) & 1) : 0;
        if (boss[l] != null) {
            int rung = nay - v.trungT < 90 && nay >= v.trungT ? (int) (nay / 20 & 1) * 2 - 1 : 0;
            g.drawRegion(boss[l], c * q[0], k * q[1], q[0], q[1], 0, sx - q[0] / 2 + rung, sy - q[2], 0);
        }
    }

    // ------------------------------------------------------------------ hieu ung

    private static final int[] SANG = {0, 0, 5, 3};
    private static final int[] MAU = {0x9FE8FF, 0x5FE8FF, 0xCFC8FF, 0xFF9A3C};

    private void matDat(Graphics g, CtHu e, long nay) {
        int s = (int) (nay - e.bd), x = mx(e.x), y = my(e.z, 0), r = (int) (e.r * 8);
        if (s >= e.dai) {
            e.on = false;
            return;
        }
        if (x + r < x0 || x - r > x0 + W || y + r < y0 || y - r > y0 + H) {
            return;
        }
        if (e.loai == 4) {
            int q = r * s / Math.max(1, e.dai);
            g.setColor(e.kieu == 1 ? 0xFFB020 : 0xFF3A20);
            for (int i = 0; i < 2; i++) {
                g.drawArc(x - r + i, y - r * 4 / 5 + i, 2 * r - 2 * i, r * 8 / 5 - 2 * i, 0, 360);
            }
            g.drawArc(x - q, y - q * 4 / 5, 2 * q, q * 8 / 5, 0, 360);
        } else {
            int q = r * (40 + 60 * s / e.dai) / 100;
            g.setColor(0xF0D9A8);
            g.drawArc(x - q, y - q * 4 / 5, 2 * q, q * 8 / 5, 0, 360);
            g.setColor(0xB89A6A);
            g.drawArc(x - q + 2, y - q * 4 / 5 + 2, 2 * q - 4, q * 8 / 5 - 4, 0, 360);
        }
    }

    private static int nh(int s, int k) {                            // ngau nhien theo hat, 0..255
        int v = s * 1103515245 + k * 12345 + 7919;
        v ^= v >>> 13;
        return v * 1274126177 >>> 16 & 255;
    }

    private void tia(Graphics g, int ax, int ay, int bx, int by, int mau, int day, boolean gay, int s) {
        int n = gay ? 6 : 1, px = ax, py = ay;
        for (int i = 1; i <= n; i++) {
            int qx = ax + (bx - ax) * i / n, qy = ay + (by - ay) * i / n;
            if (i < n) {
                qx += (nh(s, i) - 128) / 14;
                qy += (nh(s, i + 9) - 128) / 14;
            }
            g.setColor(mau);
            for (int d = -day; d <= day; d++) {
                g.drawLine(px + d, py, qx + d, qy);
                g.drawLine(px, py + d, qx, qy + d);
            }
            g.setColor(0xFFFFFF);
            g.drawLine(px, py, qx, qy);
            px = qx;
            py = qy;
        }
    }

    private void no(Graphics g, int x, int y, int mau, int s, int dai, boolean to) {
        Image im = to ? no64 : no40;
        int c = to ? 64 : 40, k = s * 7 / dai;
        if (im != null && k >= 0 && k < 7) {
            g.drawRegion(im, k * c, (mau & 3) * c, c, c, 0, x - c / 2, y - c / 2, 0);
        }
    }

    private void hieu(Graphics g, CtTran t, CtHu e, long nay) {
        int s = (int) (nay - e.bd);
        CtNv ai = e.cho >= 0 ? t.nv(e.cho) : null;
        int ax, ay;
        if (ai != null && (e.loai == 1 || e.loai == 3 || e.loai == 8 && (e.kieu == 1 || e.kieu == 3))) {        // dau nong
            float d = ai.boss ? 1.6f : 1.5f;
            ax = mx(ai.x + (float) Math.sin(ai.yaw) * d);
            ay = my(ai.z + (float) Math.cos(ai.yaw) * d, ai.boss ? 3 : 0) - (ai.boss ? 20 : 13);
        } else {
            ax = mx(e.x);
            ay = my(e.z, cao(e.x, e.y, e.z)) - 4;
        }
        if (e.loai == 1 || e.loai == 8 && (e.kieu == 1 || e.kieu == 3)) {
            int bx = mx(e.x2), by = my(e.z2, cao(e.x2, e.y2, e.z2)) - 6, k = e.kieu & 3;
            if (e.loai == 8) {
                if (k == 1) {
                    tia(g, ax, ay, bx, by, 0x35C8FF, s > e.dai - 250 ? 2 : 5, false, 0);
                    DauTruong.sang(g, 0, 5, bx, by);
                } else {
                    for (int i = 0; i < 14; i++) {
                        int q = s * 1000 / 950 - i * 26;
                        if (q > 0 && q < 1000) {
                            DauTruong.sang(g, i < 3 ? 2 : 3, i < 5 ? 5 : 4, ax + (bx - ax) * q / 1000 + (nh(i, s / 60) - 128) / 16, ay + (by - ay) * q / 1000 + (nh(i + 5, s / 60) - 128) / 20);
                        }
                    }
                }
                return;
            }
            if (k == 1) {
                if (s < 150) {
                    tia(g, ax, ay, bx, by, MAU[1], s < 70 ? 1 : 0, false, 0);
                }
            } else if (k == 2) {
                if (s < 190) {
                    tia(g, ax, ay, bx, by, 0x8C7CFF, 1, true, e.seed + s / 45);
                }
            } else {
                int bay = Math.max(1, e.dai - 140);
                for (int i = 0; i < 4; i++) {
                    int q = (s - i * 22) * 1000 / bay;
                    if (q >= 0 && q <= 1000) {
                        DauTruong.sang(g, SANG[k], k == 0 ? 2 - i / 2 : 3 - i / 2, ax + (bx - ax) * q / 1000, ay + (by - ay) * q / 1000);
                    }
                }
            }
        } else if (e.loai == 2) {
            boolean to = e.r > 1.5f;
            if (e.kieu == 4 || e.kieu == 6) {
                if (to) {
                    no(g, ax, ay, 3, s, 480, true);
                } else if (s < 260) {
                    g.setColor(0x8A7350);
                    for (int i = 0; i < 5; i++) {
                        g.fillRect(ax + (nh(e.seed, i) - 128) * s / 5200, ay - (nh(e.seed, i + 7) >> 1) * s / 5200, 2, 2);
                    }
                }
            } else {
                no(g, ax, ay, e.kieu & 3, s, to ? 520 : 330, to);
            }
        } else if (e.loai == 3) {
            DauTruong.sang(g, SANG[e.kieu & 3], 2, ax, ay);
        } else if (e.loai == 6) {
            float k = s / (float) e.dai, wx = e.x + (e.x2 - e.x) * k, wz = e.z + (e.z2 - e.z) * k, wy = e.y + (e.y2 - e.y) * k + e.h * 4 * k * (1 - k);
            int px = mx(wx), py = my(wz, cao(wx, wy, wz));
            if (e.kieu == 1) {
                g.setColor(0x5C5650);
                g.fillArc(px - 7, py - 7, 14, 14, 0, 360);
                g.setColor(0x8F877C);
                g.fillArc(px - 5, py - 6, 8, 7, 0, 360);
            } else {
                DauTruong.sang(g, e.kieu == 0 ? 7 : 3, 4, px, py);
                DauTruong.sang(g, 4, 1, px, py);
            }
        } else if (e.loai == 7) {
            CtNv b = t.nv(e.cho);
            if (b == null || !b.song()) {
                return;
            }
            float sx = (float) Math.sin(b.yaw), sz = (float) Math.cos(b.yaw), h0 = b.loai == 7 ? cao(b.x, b.y, b.z) : 1;
            for (int i = 0; i < 12; i++) {
                int q = (s / 3 + i * 83) % 1000;
                float l = 2.5f + e.r * 1.5f * q / 1000f, ng = (nh(i, e.seed) - 128) / 128f * q / 1000f * 3;
                DauTruong.sang(g, b.loai == 7 ? q < 300 ? 2 : 3 : 7, 2 + q * 3 / 1000, mx(b.x + sx * l + sz * ng), my(b.z + sz * l - sx * ng, h0 * (1 - q / 1000f)));
            }
        } else if (e.loai == 8) {
            if (e.kieu == 0) {
                for (int i = 0; i < 12; i++) {
                    int q = s - i * 90;
                    if (q > 0 && q < 700) {
                        int px = mx(e.x) + (nh(e.seed, i) - 128) * 36 / 128, py = my(e.z, 0) + (nh(e.seed, i + 20) - 128) * 28 / 128;
                        if (q < 360) {
                            DauTruong.sang(g, 0, 3, px, py - (360 - q) / 4);
                        } else {
                            no(g, px, py, 0, q - 360, 340, false);
                        }
                    }
                }
            } else {
                for (int i = 0; i < 5; i++) {
                    int q = s - i * 230;
                    if (q > 0 && q < 420) {
                        int px = mx(e.x) + (i == 0 ? 0 : (nh(e.seed, i) - 128) * 34 / 128), py = my(e.z, 0) + (i == 0 ? 0 : (nh(e.seed, i + 20) - 128) * 26 / 128);
                        if (q < 200) {
                            tia(g, px + 14, y0, px, py, 0x8C7CFF, 2, true, e.seed + i + q / 50);
                        }
                        no(g, px, py - 8, 2, q, 420, true);
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------------ sanh

    /** cho dung cua hai nguoi o sanh (chan) ; -9999 = khong ve */
    final int[] sanhX = new int[2], sanhY = new int[2];

    void sanh(Graphics g, CtNv toi, boolean hai, CtNv ban, CtBo b, boolean doiBat, long nay) {
        x0 = y0 = 0;
        W = b.w;
        H = b.h;
        int k = (int) (nay / 60 % 1800);
        k = k < 900 ? k : 1800 - k;
        camX = 1900 + k - W / 2;
        camY = 780 - H / 2;
        camX = camX < 0 ? 0 : camX > DAI - W ? DAI - W : camX;
        camY = camY < 0 ? 0 : camY > CAO - H ? CAO - H : camY;
        veNen(g, nay);
        for (int i = 0; i < soVat; i++) {
            int v = vL[i] & 255, a = pX[i] - camX - aX[v], c = pY[i] - camY - aY[v];
            if (vat != null && a < W && a + vW[v] > 0 && c < H && c + vH[v] > 0) {
                g.drawRegion(vat, vX[v], vY[v], vW[v], vH[v], 0, a, c, 0);
            }
        }
        int cx = CtSanh.giuaX(b), y = CtSanh.chanY(b, hai, doiBat), c = hai ? Math.min(48, CtSanh.khuW(b) / 4) : 0;
        sanhX[0] = sanhX[1] = -9999;
        sanhY[0] = sanhY[1] = y;
        if (y < 46) {                                                // man 176 x 220 choi don: khong du cho dung nguoi
            return;
        }
        for (int i = 0; i < (hai ? 2 : 1); i++) {
            CtNv v = i == 0 ? toi : ban;
            int x = cx + (i == 0 ? -c : c);
            sanhX[i] = x;
            CtHinh.mo(g, x - 30, y - 58, 60, 64, 0x70101820);
            java.util.Vector mac = v == null ? null : i == 0 ? v.mac : CtVe3.doVe(v, nay);
            if (mac != null) {
                than(g, mac, 0, x, y, i == 0 ? 0 : 2);
            }
        }
    }
}
