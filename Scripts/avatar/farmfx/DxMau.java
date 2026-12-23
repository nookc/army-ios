import java.io.InputStream;
import javax.microedition.lcdui.Image;

/**
 * Dua Xe - doi mau 1 hinh lua: hinh la PNG bang mau nen chi can sua khuc PLTE (vai tram byte) roi nap lai, khong dung toi diem anh. App HD: lay thang ban net cao
 * (hdx/<crc>.png, da co dau apHd) ; may Java: ban thuong. Khong doi duoc (khong phai PNG bang mau, thieu tep) -> null, noi goi dung hinh thuong.
 */
final class DxMau {
    private static int[] bang;

    private DxMau() {
    }

    private static byte[] doc(String ten) {
        try {
            InputStream in = "".getClass().getResourceAsStream(ten);
            if (in == null) {
                return null;
            }
            java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream();
            byte[] b = new byte[4096];
            int n;
            while ((n = in.read(b)) > 0) {
                o.write(b, 0, n);
            }
            in.close();
            return o.toByteArray();
        } catch (Throwable e) {
            return null;
        }
    }

    private static int crc(byte[] b, int off, int len) {
        if (bang == null) {
            int[] t = new int[256];
            for (int n = 0; n < 256; n++) {
                int c = n;
                for (int k = 0; k < 8; k++) {
                    c = (c & 1) != 0 ? 0xEDB88320 ^ c >>> 1 : c >>> 1;
                }
                t[n] = c;
            }
            bang = t;
        }
        int c = -1;
        for (int i = off; i < off + len; i++) {
            c = bang[(c ^ b[i]) & 0xFF] ^ c >>> 8;
        }
        return ~c;
    }

    private static int so(byte[] b, int p) {
        return (b[p] & 0xFF) << 24 | (b[p + 1] & 0xFF) << 16 | (b[p + 2] & 0xFF) << 8 | b[p + 3] & 0xFF;
    }

    /** byte cua dx_<ten>: ban net cao neu may dang ve net cao (net: 4x ; khong thi ban 2x "dx_<ten>h", nhe bang 1/4) */
    private static byte[] lay(String ten, boolean net) {
        boolean hd = VeBan.hd();
        if (hd && !net) {
            byte[] h = doc("/tro/dx_" + ten + "h.png");
            if (h != null) {
                return h;
            }
        }
        byte[] b = doc("/tro/dx_" + ten + ".png");
        if (b == null || !hd) {
            return b;
        }
        String h = Integer.toHexString(crc(b, 0, b.length));
        while (h.length() < 8) {
            h = "0" + h;
        }
        byte[] c = doc("/hdx/" + h + ".png");
        return c != null ? c : b;
    }

    private static int tron(int a, int b, int t) {
        int r = 0;
        for (int s = 0; s <= 16; s += 8) {
            int x = a >> s & 255, y = b >> s & 255;
            r |= x + (y - x) * t / 256 << s;
        }
        return r;
    }

    /** kieu 0: lua (mau cam theo do nong -> toi, giua, sang, trang ; phan xanh cua tia nitro giu nguyen) ; kieu 1: ca hinh ve 1 mau, giu do sang */
    private static Image lam(byte[] b, int[] mau, int kieu) {
        if (b == null) {
            return null;
        }
        try {
            int p = 8;
            while (p + 12 <= b.length) {
                int n = so(b, p);
                if (b[p + 4] == 'P' && b[p + 5] == 'L' && b[p + 6] == 'T' && b[p + 7] == 'E') {
                    for (int i = p + 8; i + 2 < p + 8 + n; i += 3) {
                        int r = b[i] & 255, g = b[i + 1] & 255, l = b[i + 2] & 255, c;
                        if (kieu == 1) {
                            c = mau[0];
                        } else if (l > r + 24) {
                            continue;
                        } else {
                            int t = g < 10 ? 0 : g - 10;
                            c = t < 100 ? tron(mau[0], mau[1], t * 256 / 100) : t < 205 ? tron(mau[1], mau[2], (t - 100) * 256 / 105) : tron(mau[2], 0xFFFFFF, (t - 205) * 256 / 41);
                        }
                        b[i] = (byte) (c >> 16);
                        b[i + 1] = (byte) (c >> 8);
                        b[i + 2] = (byte) c;
                    }
                    int c = crc(b, p + 4, n + 4);
                    for (int k = 0; k < 4; k++) {
                        b[p + 8 + n + k] = (byte) (c >>> 24 - 8 * k);
                    }
                    return Image.createImage(b, 0, b.length);
                }
                p += 12 + n;
            }
        } catch (Throwable e) {
        }
        return null;
    }

    /** lua != null: doi mau lua theo do nong ; null: ca hinh ve 1 mau (hinh goc xam, chi khac do trong) */
    static Image anh(String ten, int mot, int[] lua, boolean net) {
        return lua != null ? lam(lay(ten, net), lua, 0) : lam(lay(ten, net), new int[]{mot}, 1);
    }
}
