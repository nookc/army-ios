
import java.io.DataInputStream;
import java.io.InputStream;

/**
 * Chien Truong Sinh Ton: ban do dung CHUNG cho may chu va app (cung 1 tep nguon, chi khac dong package). Do cao dat, vat can (cay, da, nha...),
 * day nguoi ra khoi vat can, ban tia tim cho cham dau tien. Don vi met, dao 640 x 640. Chi dung API CLDC 1.1.
 */
public final class BanDo3D {
    public static final float S = 640f;
    static final int N = 257, O = 40;
    /** cac hinh can cua tung loai vat (thu tu ten_vat.py): moi hinh 6 so: 0 tron / 1 hop, ox, oz, hx (ban kinh), hz, cao */
    private static final float[][] CAN = {
        {0, 0, 0, .32f, 0, 6}, {0, 0, 0, .30f, 0, 5.5f}, {0, 0, 0, .55f, 0, 10}, {0, 0, 0, .30f, 0, 8}, {0, 0, 0, .24f, 0, 7}, {0, 0, 0, .30f, 0, 3.4f}, {}, {0, 0, 0, .62f, 0, .7f}, {0, 0, 0, 1.75f, 0, 2.0f}, {0, -.39f, -.13f, 3.3f, 0, 5.2f, 0, 2.86f, -.21f, 1.73f, 0, 5.2f},
        {1, 0, 0, 3.75f, 4.55f, 5}, {1, 0, 0, 4.3f, 4.0f, 7.2f}, {1, 0, 0, 2.05f, 2.35f, 3}, {1, -8, 0, .2f, 12, 5.4f, 1, 8, 0, .2f, 12, 5.4f, 1, -5.6f, 12, 2.4f, .2f, 5.4f, 1, 5.6f, 12, 2.4f, .2f, 5.4f, 1, -5.6f, -12, 2.4f, .2f, 5.4f, 1, 5.6f, -12, 2.4f, .2f, 5.4f, 1, -5.6f, -6.2f, .8f, 1.6f, 1.6f, 1, -5.6f, -6.2f, .75f, .75f, 3.1f, 1, 5.2f, 7, .9f, 1.7f, 1.6f, 1, 4, 7, .75f, .75f, 1.6f},
        {0, -1.25f, -1.25f, .16f, 0, 7, 0, 1.25f, -1.25f, .16f, 0, 7, 0, -1.25f, 1.25f, .16f, 0, 7, 0, 1.25f, 1.25f, .16f, 0, 7}, {1, 0, 0, 3.1f, 1.28f, 2.65f}, {1, 0, 0, .63f, .63f, 1.24f}, {0, 0, 0, .33f, 0, .92f}, {1, 0, 0, 1.55f, .30f, .92f}, {1, 0, 0, 1.55f, .12f, 1.1f}, {1, 0, 0, 2.05f, .26f, 1.95f},
        {1, 0, 0, 1.15f, 3.1f, 2.4f}, {0, 0, 0, .72f, 0, 3.6f}, {1, -2.2f, 0, .78f, .78f, 5, 1, 2.2f, 0, .78f, .78f, 5}, {1, 0, 0, 17, 17, 1.75f, 1, 0, 0, 15.2f, 15.2f, 3.5f, 1, 0, 0, 13.5f, 13.5f, 5.25f, 1, 0, 0, 11.8f, 11.8f, 7, 1, 0, 0, 10, 10, 8.75f, 1, 0, 0, 8.3f, 8.3f, 10.5f, 1, 0, 0, 6.6f, 6.6f, 12.2f, 1, 0, 0, 4.8f, 4.8f, 14, 1, 0, 0, 3.1f, 3.1f, 15.7f},
        {1, 0, 0, .46f, .14f, 1.2f}, {1, -4.3f, -6, .32f, 2.5f, 5.7f, 1, -4.3f, -1.5f, .32f, 2, 5, 1, -4.3f, 2.5f, .32f, 2, 3.1f, 1, -4.3f, 6.5f, .32f, 2, 1.7f, 1, 4.3f, -6.5f, .32f, 2, 5.6f, 1, 4.3f, -2.75f, .32f, 1.75f, 4.3f, 1, 4.3f, 1, .32f, 2, 2.1f, 1, 4.3f, 5.75f, .32f, 2.75f, 3.7f, 1, -2.95f, -8.2f, 1.65f, .35f, 5.6f, 1, 2.95f, -8.2f, 1.65f, .35f, 5.6f, 1, 0, 8.2f, 4.6f, .35f, 3}, {}, {1, 0, 0, 1.0f, 3.0f, 1.0f}, {1, 0, 0, 1.5f, 1.8f, 1.8f}, {0, 0, 0, 1.2f, 0, 2.4f}, {0, 0, 0, .6f, 0, 2}, {0, 0, 0, .10f, 0, 4.5f}, {}};
    static final int CAU = 27;
    public boolean ok;
    /** true = tia() bo qua than cay (may nhin: than cay chan giua da khong ve) */
    public boolean boCay;
    private final short[] h = new short[N * N];
    int nv;
    private byte[] loai;
    private float[] vx, vz, vy, co, si, tl;
    /** da nho, vua, to: ban kinh + cao cua hinh goc (canh.bin) - tren suon doc may ve ha da xuong cho day khong ho, vat can phai ha theo */
    private static final float[] DA_R = {.8466f, 2.1284f, 4.7326f}, DA_CAO = {.7150f, 2.1196f, 5.0949f};
    private final int[] o0 = new int[O * O + 1];
    private int[] ov;
    /** ket qua cua day() va tia() */
    public float kx, kz;

    public BanDo3D(InputStream in) {
        try {
            DataInputStream d = new DataInputStream(in);
            if (d.readInt() != 0x44334d31) {
                return;
            }
            byte[] b = new byte[N * N * 2];
            d.readFully(b);
            for (int i = 0; i < h.length; i++) {
                h[i] = (short) ((b[i * 2] & 255) << 8 | b[i * 2 + 1] & 255);
            }
            nv = d.readInt();
            loai = new byte[nv];
            vx = new float[nv];
            vz = new float[nv];
            co = new float[nv];
            si = new float[nv];
            tl = new float[nv];
            int[] dem = new int[O * O + 1];
            for (int i = 0; i < nv; i++) {
                loai[i] = d.readByte();
                double g = (d.readByte() & 255) * (6.283185307 / 256);
                co[i] = (float) Math.cos(g);
                si[i] = (float) Math.sin(g);
                tl[i] = (d.readByte() & 255) * .01f;
                vx[i] = d.readUnsignedShort() * .01f;
                vz[i] = d.readUnsignedShort() * .01f;
                dem[oCua(vx[i], vz[i]) + 1]++;
            }
            for (int i = 0; i < O * O; i++) {
                dem[i + 1] += dem[i];
            }
            System.arraycopy(dem, 0, o0, 0, dem.length);
            ov = new int[nv];
            for (int i = 0; i < nv; i++) {
                ov[dem[oCua(vx[i], vz[i])]++] = i;
            }
            vy = new float[nv];
            for (int i = 0; i < nv; i++) {
                float y = dat(vx[i], vz[i]);
                int l = loai[i] - 7;
                if (l >= 0 && l < 3) {
                    float r = DA_R[l] * .62f * tl[i], th = y, m = DA_CAO[l] * .5f * tl[i];
                    for (int k = 0; k < 8; k++) {
                        th = Math.min(th, dat(vx[i] + (float) Math.cos(k * .7853982) * r, vz[i] + (float) Math.sin(k * .7853982) * r));
                    }
                    y -= Math.min(m, y - th);
                }
                vy[i] = y;
            }
            ok = true;
        } catch (Throwable e) {
            ok = false;
        }
    }

    /** so vat tren dao (0 = chua doc duoc ban do) */
    public int soVat() {
        return ok ? nv : 0;
    }

    /** vat thu i -> o = {x, z, cos huong, sin huong, ti le} ; tra ve loai (thu tu cua CAN) */
    public int vat(int i, float[] o) {
        o[0] = vx[i];
        o[1] = vz[i];
        o[2] = co[i];
        o[3] = si[i];
        o[4] = tl[i];
        return loai[i];
    }

    private static int oCua(float x, float z) {
        int i = (int) (x / 16), j = (int) (z / 16);
        i = i < 0 ? 0 : i >= O ? O - 1 : i;
        j = j < 0 ? 0 : j >= O ? O - 1 : j;
        return j * O + i;
    }

    /** do cao mat dat (khong tinh cau) */
    public float dat(float x, float z) {
        float fx = x * .4f, fz = z * .4f;
        fx = fx < 0 ? 0 : fx > N - 1.001f ? N - 1.001f : fx;
        fz = fz < 0 ? 0 : fz > N - 1.001f ? N - 1.001f : fz;
        int i = (int) fx, j = (int) fz, p = j * N + i;
        float a = fx - i, b = fz - j;
        return ((h[p] * (1 - a) + h[p + 1] * a) * (1 - b) + (h[p + N] * (1 - a) + h[p + N + 1] * a) * b) * .01f;
    }

    /** do cao cho dung: mat dat hoac mat cau */
    public float cao(float x, float z) {
        float y = dat(x, z);
        if (y < 1.4f) {
            for (int j = (int) (z / 16) - 1; j <= (int) (z / 16) + 1; j++) {
                for (int i = (int) (x / 16) - 1; i <= (int) (x / 16) + 1; i++) {
                    if (i < 0 || j < 0 || i >= O || j >= O) {
                        continue;
                    }
                    for (int k = o0[j * O + i]; k < o0[j * O + i + 1]; k++) {
                        int v = ov[k];
                        if (loai[v] == CAU) {
                            float dx = x - vx[v], dz = z - vz[v], u = dx * co[v] - dz * si[v], w = dx * si[v] + dz * co[v];
                            if (u > -2.1f && u < 2.1f && w > -13.4f && w < 13.4f) {      // mat cau, hai dau co van doc xuong bo
                                float a = w < 0 ? -w : w, c = a < 9.2f ? 1.18f : 1.18f - (a - 9.2f) * .42f;
                                return y > c ? y : c;
                            }
                        }
                    }
                }
            }
        }
        return y;
    }

    /** nhu cao(), nhung nguoi dang boi duoi gam cau (chan o do cao y) thi tinh mat dat o duoi, khong nhac len mat cau */
    public float san(float x, float z, float y) {
        float c = cao(x, z);
        if (c > y + .95f) {
            float d = dat(x, z);
            return d < c - 1.6f ? d : c;
        }
        return c;
    }

    /** vat co noc phang: nhay len, dung len duoc (da nho, container, thung go, phuy, bao cat, bac kim tu thap) */
    private static final long NOC = 1L << 7 | 1L << 15 | 1L << 16 | 1L << 17 | 1L << 18 | 1L << 24;

    /** mat dung duoc duoi chan nguoi dang o do cao y: mat dat, mat cau, hoac noc vat phang khong cao hon chan qua .55 m */
    public float mat(float x, float z, float y) {
        float g = san(x, z, y);
        int i0 = (int) ((x - 21) / 16), i1 = (int) ((x + 21) / 16), j0 = (int) ((z - 21) / 16), j1 = (int) ((z + 21) / 16);
        for (int j = j0 < 0 ? 0 : j0; j <= j1 && j < O; j++) {
            for (int i = i0 < 0 ? 0 : i0; i <= i1 && i < O; i++) {
                for (int k = o0[j * O + i]; k < o0[j * O + i + 1]; k++) {
                    int v = ov[k];
                    if ((NOC >> loai[v] & 1) == 0) {
                        continue;
                    }
                    float[] c = CAN[loai[v]];
                    float dx = x - vx[v], dz = z - vz[v], s = tl[v], u = dx * co[v] - dz * si[v], w = dx * si[v] + dz * co[v];
                    for (int q = 0; q < c.length; q += 6) {
                        float d = vy[v] + c[q + 5] * s, a = u - c[q + 1] * s, b = w - c[q + 2] * s;
                        if (d <= g || d > y + .55f) {
                            continue;
                        }
                        if (c[q] == 0) {
                            float r = c[q + 3] * s + .10f;
                            if (a * a + b * b < r * r) {
                                g = d;
                            }
                        } else if (a > -c[q + 3] * s - .10f && a < c[q + 3] * s + .10f && b > -c[q + 4] * s - .10f && b < c[q + 4] * s + .10f) {
                            g = d;
                        }
                    }
                }
            }
        }
        return g;
    }

    /** day hinh tron ban kinh r tai (x, z), chan o do cao y, ra khoi moi vat can cao hon chan qua .5 m ; ket qua kx, kz. true = co cham */
    public boolean day(float x, float y, float z, float r) {
        boolean co_ = false;
        for (int lap = 0; lap < 2; lap++) {
            int i0 = (int) ((x - 21) / 16), i1 = (int) ((x + 21) / 16), j0 = (int) ((z - 21) / 16), j1 = (int) ((z + 21) / 16);
            for (int j = j0 < 0 ? 0 : j0; j <= j1 && j < O; j++) {
                for (int i = i0 < 0 ? 0 : i0; i <= i1 && i < O; i++) {
                    for (int k = o0[j * O + i]; k < o0[j * O + i + 1]; k++) {
                        int v = ov[k];
                        float[] c = CAN[loai[v]];
                        if (c.length == 0) {
                            continue;
                        }
                        float dx = x - vx[v], dz = z - vz[v], s = tl[v];
                        if (dx * dx + dz * dz > 900) {
                            continue;
                        }
                        for (int q = 0; q < c.length; q += 6) {
                            if (y > vy[v] + c[q + 5] * s - .5f) {
                                continue;
                            }
                            float cx = vx[v] + (c[q + 1] * co[v] + c[q + 2] * si[v]) * s, cz = vz[v] + (-c[q + 1] * si[v] + c[q + 2] * co[v]) * s;
                            dx = x - cx;
                            dz = z - cz;
                            if (c[q] == 0) {
                                float R = c[q + 3] * s + r, d2 = dx * dx + dz * dz;
                                if (d2 < R * R) {
                                    float d = (float) Math.sqrt(d2);
                                    if (d < .001f) {
                                        dx = 1;
                                        d = 1;
                                    }
                                    x = cx + dx / d * R;
                                    z = cz + dz / d * R;
                                    co_ = true;
                                }
                            } else {
                                float u = dx * co[v] - dz * si[v], w = dx * si[v] + dz * co[v], hx = c[q + 3] * s + r, hz = c[q + 4] * s + r;
                                if (u > -hx && u < hx && w > -hz && w < hz) {
                                    float a = hx - (u < 0 ? -u : u), b = hz - (w < 0 ? -w : w);
                                    if (a < b) {
                                        u = u < 0 ? -hx : hx;
                                    } else {
                                        w = w < 0 ? -hz : hz;
                                    }
                                    x = cx + u * co[v] + w * si[v];
                                    z = cz - u * si[v] + w * co[v];
                                    co_ = true;
                                }
                            }
                        }
                    }
                }
            }
        }
        x = x < 3 ? 3 : x > S - 3 ? S - 3 : x;
        z = z < 3 ? 3 : z > S - 3 ? S - 3 : z;
        kx = x;
        kz = z;
        return co_;
    }

    /** nuoc sau: khong loi qua duoc */
    public boolean sau(float x, float z) {
        return cao(x, z) < -.75f;
    }

    /** ban tia tu (x y z) theo huong don vi (dx dy dz): khoang cach toi cho cham dat / vat can dau tien, toi da m */
    public float tia(float x, float y, float z, float dx, float dy, float dz, float m) {
        float buoc = 1.2f, t = 0;
        while (t < m) {                             // mat dat
            float n = t + buoc > m ? m : t + buoc;
            if (y + dy * n < dat(x + dx * n, z + dz * n)) {
                float a = t, b = n;
                for (int i = 0; i < 6; i++) {
                    float c = (a + b) / 2;
                    if (y + dy * c < dat(x + dx * c, z + dz * c)) {
                        b = c;
                    } else {
                        a = c;
                    }
                }
                m = b;
                break;
            }
            t = n;
            buoc = t > 30 ? 2.5f : 1.2f;
        }
        float dn = (float) Math.sqrt(dx * dx + dz * dz);
        if (dn < .02f) {
            return m;
        }
        int truocO = -1;
        for (float s = 0; s < m + 16; s += 8) {     // vat can: cac o 16 m doc tia (va o ke ben)
            float px = x + dx * s, pz = z + dz * s;
            int o = oCua(px, pz);
            if (o == truocO) {
                continue;
            }
            truocO = o;
            int ci = o % O, cj = o / O;
            for (int j = cj - 1; j <= cj + 1; j++) {
                for (int i = ci - 1; i <= ci + 1; i++) {
                    if (i < 0 || j < 0 || i >= O || j >= O) {
                        continue;
                    }
                    for (int k = o0[j * O + i]; k < o0[j * O + i + 1]; k++) {
                        m = chamVat(ov[k], x, y, z, dx, dy, dz, m);
                    }
                }
            }
        }
        return m;
    }

    private float chamVat(int v, float x, float y, float z, float dx, float dy, float dz, float m) {
        float[] c = CAN[loai[v]];
        if (c.length == 0 || boCay && loai[v] <= 5) {
            return m;
        }
        float s = tl[v], ex = vx[v] - x, ez = vz[v] - z, doc = ex * dx + ez * dz, ngang = ex * dz - ez * dx;
        if (doc < -26 || doc > m + 26 || ngang > 26 || ngang < -26) {
            return m;
        }
        float nen = vy[v];
        for (int q = 0; q < c.length; q += 6) {
            float cx = vx[v] + (c[q + 1] * co[v] + c[q + 2] * si[v]) * s, cz = vz[v] + (-c[q + 1] * si[v] + c[q + 2] * co[v]) * s, t = -1;
            ex = x - cx;
            ez = z - cz;
            if (c[q] == 0) {
                float R = c[q + 3] * s, A = dx * dx + dz * dz, B = ex * dx + ez * dz, C = ex * ex + ez * ez - R * R, D = B * B - A * C;
                if (D < 0 || A < 1e-6f) {
                    continue;
                }
                t = (-B - (float) Math.sqrt(D)) / A;
            } else {
                float u = ex * co[v] - ez * si[v], w = ex * si[v] + ez * co[v], du = dx * co[v] - dz * si[v], dw = dx * si[v] + dz * co[v], hx = c[q + 3] * s, hz = c[q + 4] * s, a = -1e9f, b = 1e9f;
                if (du > -1e-6f && du < 1e-6f) {
                    if (u < -hx || u > hx) {
                        continue;
                    }
                } else {
                    float p = (-hx - u) / du, r = (hx - u) / du;
                    a = p < r ? p : r;
                    b = p < r ? r : p;
                }
                if (dw > -1e-6f && dw < 1e-6f) {
                    if (w < -hz || w > hz) {
                        continue;
                    }
                } else {
                    float p = (-hz - w) / dw, r = (hz - w) / dw, e = p < r ? p : r, f = p < r ? r : p;
                    a = e > a ? e : a;
                    b = f < b ? f : b;
                }
                if (a > b) {
                    continue;
                }
                t = a;
                float noc = nen + c[q + 5] * s, n = dy < 0 ? (noc - y) / dy : -1;
                if (n >= 0 && n >= a && n <= b) {                   // tu tren cao ban xuong trung mat noc (ke ca noc dang dung)
                    m = n < m ? n : m;
                    continue;
                }
            }
            if (t < 0 || t >= m) {
                continue;
            }
            float yy = y + dy * t;
            if (yy < nen + c[q + 5] * s && yy > nen - 2) {
                m = t;
            }
        }
        return m;
    }
}
