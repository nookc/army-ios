import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/** Chien Truong Sinh Ton - moi thu ve de len canh trong tran: tam ngam, ten, so sat thuong, ban do, thanh mau, o sung, nut, tin, bang ket qua */
final class CtHud {
    private CtHud() {
    }

    static String gio(int s) {
        return s / 60 + ":" + (s % 60 < 10 ? "0" : "") + s % 60;
    }

    static void ve(Graphics g, CtGame o, CtTran t, CtBo b, long nay) {
        g.setClip(0, 0, b.w, b.h);
        boolean song = t.conSong(), guc = song && t.dangGuc(), choMinh = song && !t.cho;
        int gx = b.vx + b.vw / 2, gy = t.phang ? b.vy + b.vh / 2 : Math.max(b.vy + 16, b.vy + b.vh * t.tamY() / 1000 - (song ? t.ngamCao(b.vw) : 0));
        g.setClip(b.vx, b.vy, b.vw, b.vh);
        ten(g, t, b, nay);
        if (!t.cho) {
            so(g, t, nay);
        }
        if (choMinh && !guc && t.t.tt != CtTran.T_DU && !t.phang) {
            CtHinh.giua(g, "tam", (t.sung & 3) + (t.muc != null ? 4 : 0), 48, gx, gy);
        }
        long d = nay - t.trungDichT;
        if (d >= 0 && d < 170 && !t.phang) {
            CtHinh.giua(g, "tam", t.haCrit ? 9 : 8, 48, gx, gy);
        }
        d = nay - t.dauT;
        if (d >= 0 && d < 800 && t.huongDau < 50 && t.t.tt != CtTran.T_CHET && !t.phang) {
            float a = CtNv.goc(t.huongDau - t.yaw);
            CtHinh.giua(g, "huong", (int) (a / .3926991f + 32.5f) & 15, 176, gx, b.vy + b.vh * t.tamY() / 1000);
        }
        if (choMinh) {
            timDongDoi(g, t, b, nay);
        }
        g.setClip(0, 0, b.w, b.h);
        if (b.doc && b.cham) {                                       // man doc: nen bang phim
            g.setColor(0x141A1F);
            g.fillRect(0, b.vh, b.w, b.h - b.vh);
            g.setColor(0x2B343B);
            g.fillRect(0, b.vh, b.w, 1);
        }
        if (t.cho) {
            khuCho(g, t, b, nay);
        } else {
            banDo(g, t, b, nay);
            dongTren(g, t, b, nay);
            haGuc(g, t, b, nay);
            nhanT = nhanD = 0;
            if (t.doi2) {
                oDongDoi(g, t, b, nay);
            }
        }
        if (song) {
            if (!t.cho) {
                mau(g, t, b, nay);
                oSung(g, o, t, b, nay);
            }
            if (b.cham) {
                nut(g, o, t, b, nay);
            }
        }
        if (!t.cho && t.doi2 && t.kq == null && t.dongDoi() != null) {      // sau can dieu khien: cau dai 3 dong khong bi vong tron che
            nhanTin(g, t, b, t.dongDoi(), nay);
        }
        CtHinh.giua(g, "nho", 0, 28, b.xX, b.xY);
        if (CtVe3.co()) {
            CtHinh.giua(g, "nho", CtAm.bat ? 1 : 2, 28, b.aX, b.aY);
        }
        if (t.cho && b.cham) {
            CtHinh.giua(g, "nho", 6, 28, b.tX, b.tY);
        }
        if (!t.phang && !t.cho) {
            CtHinh.giua(g, "nho", 3, 28, CtVe3.co() ? b.tX : b.aX, b.tY);
        }
        if (o.coChat(t) && b.cham) {
            CtHinh.giua(g, "nhom", 0, 28, b.chatX(t.cho ? 1 : 2), b.chatY(t.cho ? 1 : 2));
        }
        if (!t.cho) {
            thanhBoss(g, t, b, nay);
        }
        tin(g, t, b, nay);
        if (choMinh) {
            cuu(g, t, b, nay);
        }
        if (!song && t.kq == null) {
            chet(g, o, t, b, nay);
        }
        if (t.kq == null && nay - t.nhanLuc > 2500) {
            thanh(g, "Mạng yếu, đang nối lại" + "...".substring(0, (int) (nay / 350 % 4)), b.w / 2, b.doc && !b.nho ? b.dgY + 32 : b.vh / 2 - 60, 0);
        }
        if (!b.cham && song && !o.banDoTo && (t.cho || t.t.tt == CtTran.T_DU)) {     // may chi co phim: luc cho, luc nhay du chi cach bam
            thanh(g, "2 4 6 8 đi, 5 đấm / bắn, 9 lăn", b.w / 2, b.vh * 66 / 100, 1);
            thanh(g, t.cho ? "0 nhắn, phím phải rời" : "7 chiêu, sao đổi súng, # nhặt / cứu", b.w / 2, b.vh * 66 / 100 + 20, 1);
        }
        if (o.banDoTo) {
            banDoTo(g, t, b, nay);
        }
        if (t.kq != null && nay - t.kqT > 1700) {
            if (o.xemTiep) {
                xem(g, t, b, nay);
            } else {
                ketQua(g, o, t, b, nay);
            }
        }
        if (o.hoiThoat) {
            hoi(g, o, t, b);
        }
        if (nay - o.baoT < 3500 && o.bao != null && nay >= o.baoT) {
            thanh(g, o.bao, b.w / 2, b.vh / 3, 0);
        }
    }

    /** khu cho -> tren troi: man toi nhanh roi sang lai. Ve SAU CUNG: app de GPU phu ca man, khoi ve lai lop nut */
    static void chop(Graphics g, CtTran t, CtBo b, long nay) {
        long d = nay - t.nhayLuc;
        if (d > -300 && d < 420) {                                   // d < 0: goi tin toi giua luc dang ve khung nay
            CtHinh.mo(g, 0, 0, b.w, b.h, (int) (250 * (420 - Math.max(d, 0)) / 420) << 24 | 0x0A1016);
        }
    }

    /** khu cho: bao nhieu nguoi, con may giay ; dem nguoc nhay du bang so to */
    private static void khuCho(Graphics g, CtTran t, CtBo b, long nay) {
        int s = t.choGiay(nay), gx = b.vw / 2, y = b.doc ? b.nho ? 4 : 8 : 6;
        boolean hep = b.w < 300 && !b.nho || b.hep;
        if (b.doc && !b.nho) {
            y = 62;
        }
        String k2 = b.w < 200 ? "" : t.doi2 ? "Đội 2" : "Đơn", a = "Đang chờ " + t.coNg + "/" + t.can, c = t.demNhay > 0 ? "" : gio(s);
        int wk2 = k2.length() > 0 ? CtHinh.rong(k2, 0) + 14 : 0, wa = CtHinh.rong(a, 0), wc = CtHinh.rong(c, 0), w = wk2 + wa + (wc > 0 ? wc + 14 : 0) + 22;
        if (b.doc && b.nho && CtVe3.co()) {                          // may tinh bang doc: duoi hang nut
            y = 40;
        }
        int x0 = !b.cham || b.w < 200 || y > 34 ? gx - w / 2 : Math.max(gx - w / 2, b.chatX(1) + 20);
        CtHinh.mo(g, x0, y, w, 20, 0x98101820);
        CtHinh.chu(g, k2, x0 + 11, y + 3, 0, 4);
        CtHinh.chu(g, a, x0 + 11 + wk2, y + 3, 0, 0);
        if (wc > 0) {
            CtHinh.chu(g, c, x0 + w - 11, y + 3, 1, 3);
        }
        if (t.demNhay > 0) {
            int yy = b.vy + b.vh * (hep ? 30 : 27) / 100;
            String k = "Nhảy dù sau";
            int wk = CtHinh.rong(k, 0) + 34;
            CtHinh.mo(g, gx - wk / 2, yy - 13, wk, 26, 0xA0101820);
            CtHinh.chu(g, k, gx - wk / 2 + 8, yy - 6, 0, 0);
            CtHinh.so(g, t.demNhay, 1, gx + wk / 2 - 14, yy);
        }
    }

    /** o dong doi o goc trai: ten, mau, dang guc / cho hoi sinh / bi loai */
    private static void oDongDoi(Graphics g, CtTran t, CtBo b, long nay) {
        CtNv v = t.dongDoi();
        if (v == null) {
            return;
        }
        int x = b.dgX, y = b.dgY, w = b.dgW, l = CtLoa.veBieuTuong(g, v.id, x + 3, y + 2);
        boolean guc = v.tt == CtTran.T_GUC, chet = v.tt == CtTran.T_CHET || v.biLoai;
        CtHinh.mo(g, x - 2, y, w + 4, 25, 0x98101820);
        if (l > 0) {
            CtLoa.veBieuTuong(g, v.id, x + 3, y + 2);
        }
        CtHinh.chu(g, CtHinh.gon(v.ten, 1, w - 8 - l), x + 3 + l, y + 2, 0, guc || chet ? 3 : 4);
        if (chet) {
            CtHinh.chu(g, v.biLoai ? "Bị loại" : "Chờ nhảy dù lại", x + 3, y + 12, 0, 1);
            return;
        }
        int h = Math.max(0, Math.min(w - 4, guc ? v.hp * (w - 4) / 1000 : (int) (v.hpHien * (w - 4))));
        g.setColor(0x0C1216);
        g.fillRect(x + 1, y + 16, w - 2, 5);
        g.setColor(guc ? nay / 220 % 2 == 0 ? 0xF0402C : 0xB82A1C : 0x5CB85A);
        g.fillRect(x + 2, y + 17, h, 3);
    }

    /** cac cau nhan dang hien trong tran: mep tren, mep duoi, mep phai (nhanD = 0: khong co cau nao). Mui ten tim dong doi ve truoc nen dung so cua khung truoc */
    static int nhanT, nhanD, nhanP;

    /**
     * Cau vua nhan cua dong doi va cua minh: dong doi o sau lung hay o xa van doc duoc, nguoi gui cung thay cau cua minh. Khong de len nguoi minh:
     * man ngang nam duoi o dong doi, ben trai nguoi minh ; man doc nam sat tren thanh mau, duoi chan nguoi minh, chua nut Cuu.
     */
    private static void nhanTin(Graphics g, CtTran t, CtBo b, CtNv v, long nay) {
        nhanT = nhanD = nhanP = 0;
        if (b.cham && b.w < 200) {                                   // 176 x 220 cham: canh chi cao 92 diem, het cho
            return;
        }
        CtNv m = t.t, cu = v.noiT < m.noiT ? v : m, moi = cu == v ? m : v;
        int x = b.dgX - 2, w = (b.doc ? (b.cham ? b.X0[CtBo.CUU] - b.kU / 2 - 6 : b.vw - 6) : Math.min(230, b.vw / 2 - (t.phang ? 22 : b.hep ? 62 : 100))) - x - 12;
        int y = b.bang ? b.mcY + b.mcC + 4 : b.dgY + 28, con = b.doc ? 5 : Math.max(3, ((b.cham ? b.Y0[CtBo.CAN] - 46 * b.co / 100 : b.h - 50) - y) / 13);
        String[] s2 = dongNhan(moi, m, b.doc, w, Math.min(3, con), nay), s1 = dongNhan(cu, m, b.doc, w, Math.min(3, con - s2.length), nay);
        if (s1.length + s2.length == 0) {
            return;
        }
        if (b.doc) {
            y = b.mY - 6 - (t.dangGuc() ? 24 : 0) - (s1.length > 0 ? s1.length * 12 + 5 : 0) - (s2.length > 0 ? s2.length * 12 + 5 : 0) + 2;
        }
        nhanT = y;
        y = oNhan(g, s1, x, y, cu == m);
        nhanD = oNhan(g, s2, x, y, moi == m);
    }

    /** cau cua nguoi nay ngat thanh cac dong rong toi da w (khong qua n dong) ; khong co cau nao vua nhan thi mang rong */
    private static String[] dongNhan(CtNv v, CtNv minh, boolean ten, int w, int n, long nay) {
        long d = nay - v.noiT;
        if (v.noi == null || d < 0 || d > 5200 || n <= 0) {
            return new String[0];
        }
        String s = v == minh ? "Bạn: " + v.noi : ten ? v.ten + ": " + v.noi : v.noi;
        String[] r = new String[n];
        int k = 0;
        while (k < n - 1 && CtHinh.rong(s, 1) > w) {
            int e = s.length();
            while (e > 1 && CtHinh.rong(s.substring(0, e), 1) > w) {
                int c = s.lastIndexOf(' ', e - 1);
                e = c > 3 ? c : e - 1;
            }
            r[k++] = s.substring(0, e);
            s = s.substring(e).trim();
        }
        r[k++] = CtHinh.gon(s, 1, w);
        String[] a = new String[k];
        System.arraycopy(r, 0, a, 0, k);
        return a;
    }

    private static int oNhan(Graphics g, String[] s, int x, int y, boolean minh) {
        if (s.length == 0) {
            return y;
        }
        int w = 0, h = s.length * 12 + 3;
        for (int i = 0; i < s.length; i++) {
            w = Math.max(w, CtHinh.rong(s[i], 1) + 12);
        }
        CtHinh.mo(g, x, y, w, h, 0xB0101820);
        g.setColor(minh ? 0xAEB9C0 : 0x7BE495);
        g.fillRect(x, y, 2, h);
        for (int i = 0; i < s.length; i++) {
            CtHinh.chu(g, s[i], x + 7, y + 2 + i * 12, 0, 1);
        }
        nhanP = Math.max(nhanP, x + w);
        return y + h + 2;
    }

    /** dong doi dang o ngoai man (hoac khuat): mui ten + khoang cach o mep man ; trong man thi ten da co o tren dau */
    private static void timDongDoi(Graphics g, CtTran t, CtBo b, long nay) {
        CtNv v = t.dongDoi();
        if (v == null || !v.co || !v.song()) {
            return;
        }
        float dx = v.x - t.x, dz = v.z - t.z, q = (float) Math.sqrt(dx * dx + dz * dz);
        boolean trong = v.sx > b.vx + 14 && v.sx < b.vx + b.vw - 14 && v.sy > b.vy + (b.doc && !t.phang ? 104 : 34) && v.sy < b.vy + b.vh - (b.doc ? 26 : 46);
        if (trong || q < 3) {
            return;
        }
        float h = (float) CtNv.at2(dx, dz) - (t.phang ? 0 : t.cyaw), si = (float) Math.sin(h), co = (float) Math.cos(h);
        int rx = b.vw / 2 - (b.doc ? 26 : 74), ry = b.vh / 2 - (b.doc ? co > 0 ? 84 : 40 : 58), px = b.vx + b.vw / 2 + (int) (si * rx), py = Math.min(b.vy + b.vh / 2 - (int) (co * ry), Math.min(b.doc ? b.vy + b.vh - 38 : b.h - 74, b.mY - (t.dangGuc() ? 50 : 24)));      // khong de len thanh mau, dong "Bạn bị gục"
        int le = b.doc && b.chatX(2) > 0 ? b.chatX(2) + 28 : b.dgX + b.dgW + 16;      // cot trai: ban do, nut loa mic, chat, o dong doi
        if (px < le && py < (b.doc ? Math.max(b.chatY(2) + 28, b.dgY + 40) : b.dgY + 40)) {
            px = le;
        }
        if (nhanD > 0 && b.doc) {                                    // dang co cau nhan o do (cho cua khung truoc)
            py = Math.min(py, nhanT - 24);
        } else if (nhanD > 0 && px < nhanP + 14 && py > nhanT - 24 && py < nhanD + 10) {
            px = nhanP + 14;
        }
        int minh = t.t.sx;
        if (!t.phang && minh > -9000 && py > b.vy + b.vh / 2 && px > minh - 32 && px < minh + 32) {      // dong doi o ngay sau lung: mui ten nam canh nguoi minh, khong de len mat
            px = px < minh ? minh - 32 : minh + 32;
        }
        CtHinh.giua(g, "tenb", (int) (h / .3926991f + 32.5f) & 15, 20, px, py);
        boolean guc = v.tt == CtTran.T_GUC;
        if (guc && nay / 300 % 2 == 0) {
            CtHinh.giua(g, "dau2", 2, 16, px, py - 15);
        }
        CtHinh.chu(g, (int) q + "m", px, py + 9, 2, guc ? 3 : 4);
    }

    /** dang duoc cuu / dang cuu: vach chay ; nut Cuu */
    private static void cuu(Graphics g, CtTran t, CtBo b, long nay) {
        boolean duoc = t.cuuDuoc();
        String n = b.be ? "_n" : "";
        if (duoc && b.cham) {
            boolean on = t.giuCuu;
            CtHinh.nut(g, "cuu" + n, on ? 1 : 0, b.kU, b.uX, b.uY, b.CO[CtBo.CUU], b.MO[CtBo.CUU]);
            CtHinh.chu(g, "Cứu", b.uX, b.uY + b.cao(CtBo.CUU) / 2 - 3, 2, 0);
        } else if (duoc && !t.giuCuu) {
            thanh(g, "Giữ # để cứu", b.w / 2, b.vh * 60 / 100, 0);
        }
        CtNv v = t.cuuMs > 0 ? t.nv(t.cuuAi) : null;
        long d = nay - t.cuuT;
        if (v == null || d < 0 || d > t.cuuMs + 600 || v.tt != CtTran.T_GUC) {
            return;
        }
        int w = Math.min(150, b.vw - 60), x = b.vw / 2 - w / 2, y = yTin(b), p = (int) (Math.min(d, t.cuuMs) * w / t.cuuMs);
        CtHinh.mo(g, x - 4, y, w + 8, 30, 0xA8101820);
        CtHinh.chu(g, v == t.t ? "Đồng đội đang cứu bạn" : "Đang cứu " + CtHinh.gon(v.ten, 0, w - 60), b.vw / 2, y + 3, 2, 0);
        g.setColor(0x0C1216);
        g.fillRect(x, y + 20, w, 5);
        g.setColor(0x7BE495);
        g.fillRect(x, y + 20, p, 5);
    }

    /** thanh chu nen mo, giua tai x */
    static void thanh(Graphics g, String s, int x, int y, int f) {
        int w = CtHinh.rong(s, f) + 20;
        CtHinh.mo(g, x - w / 2, y, w, 18, 0x90101820);
        CtHinh.chu(g, s, x, y + 2, 2, f);
    }

    /** ten da ve khung nay (x giua, y, nua rong): nguoi gan ve truoc, ten xa de len thi bo ten, chi giu thanh mau */
    private static final int[] tX = new int[24], tY = new int[24], tR = new int[24];
    private static CtNv[] gan = new CtNv[40];

    private static void ten(Graphics g, CtTran t, CtBo b, long nay) {
        int tren = b.vy + (b.doc ? 96 : 62), n = 0, m = t.ng.length + t.bo.length, daVe = 0;
        if (gan.length < m) {
            gan = new CtNv[m];
        }
        for (int i = 0; i < m; i++) {
            CtNv v = i < t.ng.length ? t.ng[i] : t.bo[i - t.ng.length];
            int k = n++;
            while (k > 0 && gan[k - 1].xa > v.xa) {
                gan[k] = gan[k - 1];
                k--;
            }
            gan[k] = v;
        }
        for (int i = 0; i < m; i++) {
            CtNv v = gan[i];
            boolean ban = t.cungDoi(v);
            if (v == t.t && t.cho && v.sx > -9000) {
                bong(g, v, v.sx, v.sy - 6, b, nay);
            }
            if (v.vang || v.sx < -9000 || v == t.t || !v.song() || v.xa > (v.boss ? 75 : ban ? 400 : 46)) {
                continue;
            }
            if (nay - v.thayT > 230 || nay < v.thayT) {             // vai lan moi giay: co bi nui, nha che khong
                v.thayT = nay + (i * 37 & 63);
                float ex = v.x - t.cx, ey = v.y + v.cao() * .8f - t.cy, ez = v.z - t.cz, l = (float) Math.sqrt(ex * ex + ey * ey + ez * ez);
                v.thay = t.phang || l < 3 || t.map.tia(t.cx, t.cy, t.cz, ex / l, ey / l, ez / l, l) > l - (v.boss ? 3 : 1.2f);
            }
            if (!v.thay && !ban || v.sy < -20 || v.sy > b.vy + b.vh + 20 || v.boss && !t.phang && v.sy < tren) {     // boss sat mep tren: da co thanh mau lon
                continue;
            }
            boolean guc = v.tt == CtTran.T_GUC;
            int w = v.boss ? 54 : 34, x = v.sx - w / 2, y = v.sy - 8, p = guc ? v.hp * w / 1000 : (int) (v.hpHien * w);
            if (!t.cho) {
                CtHinh.mo(g, x - 1, y - 1, w + 2, 5, 0xA0000000);
                g.setColor(v.boss ? 0xE8622A : ban && !guc ? 0x5CC46A : 0xE24A3A);
                g.fillRect(x, y, p < 0 ? 0 : p > w ? w : p, 3);
            }
            boolean de = !t.phang && !t.cho && v.sy < tren && (b.doc || Math.abs(v.sx - b.vw / 2) < 135);      // sat mep tren: ten nam duoi dong "Còn / Bo" va thanh mau boss, chu de nhau
            if (v.xa < (v.boss ? 60 : ban ? 400 : t.cho ? 34 : 30) && !de) {
                String s = ban && v.xa > 12 ? v.ten + "  " + (int) v.xa + "m" : v.ten;
                int f = ban ? guc ? 3 : 4 : 1, wt = CtHinh.rong(s, f), l = CtLoa.dangNoi(v.id) ? CtLoa.veBieuTuong(g, v.id, v.sx - wt / 2 - 14, y - 14) : 0;
                boolean che = false;
                for (int k = 0; k < daVe; k++) {
                    int a = v.sx - tX[k], c = y - tY[k], r = wt / 2 + tR[k] + 2;
                    che |= a < r && a > -r && c < 11 && c > -11;
                }
                if (!che || ban) {
                    CtHinh.chu(g, s, v.sx, y - 14, 2, f);
                    if (daVe < tX.length) {
                        tX[daVe] = v.sx;
                        tY[daVe] = y;
                        tR[daVe++] = wt / 2;
                    }
                }
                if (guc) {
                    CtHinh.giua(g, "dau2", 2, 16, v.sx, y - 23);
                }
                if (l >= 0 && t.cho) {                               // trong tran: cau nhan co cho rieng (nhanTin), bong tren dau de len thanh mau boss, can dieu khien
                    bong(g, v, v.sx, y - 16, b, nay);
                }
            }
        }
    }

    /** cau vua chat: bong nho tren dau, duoi (x y) */
    static void bong(Graphics g, CtNv v, int x, int y, CtBo b, long nay) {
        long d = nay - v.noiT;
        if (v.noi == null || d < 0 || d > 5200) {
            return;
        }
        int m = Math.min(168, b.vw - 20);
        String s = v.noi, s2 = null;
        if (CtHinh.rong(s, 1) > m) {                                 // qua dai: cat thanh 2 dong o khoang trang gan giua
            int k = s.length() / 2, c = -1;
            for (int i = 0; i < s.length(); i++) {
                if (s.charAt(i) == ' ' && (c < 0 || Math.abs(i - k) < Math.abs(c - k))) {
                    c = i;
                }
            }
            c = c < 0 ? k : c;
            s2 = CtHinh.gon(s.substring(c).trim(), 1, m);
            s = CtHinh.gon(s.substring(0, c).trim(), 1, m);
        }
        int w = Math.max(CtHinh.rong(s, 1), CtHinh.rong(s2, 1)) + 12, h = s2 == null ? 15 : 27, x0 = Math.max(b.vx + Math.max(3, b.leT), Math.min(b.vx + b.vw - w - Math.max(3, b.leP), x - w / 2)), y0 = Math.max(b.vy + 3, y - h - 3);
        CtHinh.mo(g, x0, y0, w, h, 0xC8101820);
        g.setColor(0x7F8C94);
        g.fillRect(x - 2, y0 + h, 4, 2);
        CtHinh.chu(g, s, x0 + w / 2, y0 + 2, 2, 1);
        CtHinh.chu(g, s2, x0 + w / 2, y0 + 14, 2, 1);
    }

    private static void so(Graphics g, CtTran t, long nay) {
        for (int i = 0; i < CtTran.NS; i++) {
            long d = nay - t.sT[i];
            if (t.sT[i] == 0 || d < 0 || d > 850 || t.sPx[i] < -9000) {
                continue;
            }
            int nay_ = d < 90 ? (int) (90 - d) / 12 : 0;
            int k = t.sK[i] & 15;
            if (k == 2 && !t.phang) {
                continue;                                            // sat thuong minh nhan: ghi canh thanh mau
            }
            CtHinh.so(g, t.sV[i], k, t.sPx[i], t.sPy[i] - nay_);
        }
    }

    /** ban do 256 diem = 640 m, bac (+z) o tren */
    private static int bx(float x) {
        return (int) (x * .4f);
    }

    private static int bz(float z) {
        return (int) ((640 - z) * .4f);
    }

    private static void vong(Graphics g, float x, float z, float r, int ox, int oy, int mau) {
        int q = (int) (r * .4f);
        if (q > 1) {
            g.setColor(mau);
            g.drawArc(ox + bx(x) - q, oy + bz(z) - q, 2 * q, 2 * q, 0, 360);
        }
    }

    private static void banDo(Graphics g, CtTran t, CtBo b, long nay) {
        CtNv m = t.nhinAi();
        int c = b.dC, x = b.dX, y = b.dY, ox = x + c / 2 - bx(m.x), oy = y + c / 2 - bz(m.z);
        CtHinh.mo(g, x - 2, y - 2, c + 4, c + 4, 0xB0101820);
        g.setClip(x, y, c, c);
        g.setColor(0x24505F);
        g.fillRect(x, y, c, c);
        Image im = CtHinh.a("bando");
        if (im != null) {
            g.drawImage(im, ox, oy, 0);
        }
        vong(g, t.bx, t.bz, t.br, ox, oy, 0x58A8FF);
        vong(g, t.bx, t.bz, t.br + 2.5f, ox, oy, 0x2F6FD0);
        if (t.pha < 5) {
            vong(g, t.tx, t.tz, t.tr, ox, oy, 0xFFFFFF);
        }
        for (int i = 0; i < t.nS; i++) {                             // sung o gan
            float a = t.sGX[i] - m.x, e = t.sGZ[i] - m.z;
            if (a * a + e * e < CtTran.THAY_SUNG * CtTran.THAY_SUNG) {
                CtHinh.giua(g, "dau2", 1, 16, ox + bx(t.sGX[i]), oy + bz(t.sGZ[i]));
            }
        }
        for (int i = 0; i < t.bo.length; i++) {
            CtNv v = t.bo[i];
            float a = v.x - m.x, e = v.z - m.z;
            if (v.song() && v.co && a * a + e * e < 95 * 95) {
                CtHinh.giua(g, "dau", 1, 16, ox + bx(v.x), oy + bz(v.z));
            }
        }
        for (int i = 0; i < t.ng.length; i++) {
            CtNv v = t.ng[i];
            float a = v.x - m.x, e = v.z - m.z;
            if (v != m && v.song() && v.co && !t.cungDoi(v) && v.sung != CtTran.DAM && nay - v.banT < 1600 && a * a + e * e < 100 * 100) {
                CtHinh.giua(g, "dau", 0, 16, ox + bx(v.x), oy + bz(v.z));
            }
        }
        CtNv k = t.dongDoi();
        if (k != null && k != m && k.co && k.song()) {               // dong doi: o ngoai khung thi nam o mep
            int kx = Math.max(x + 5, Math.min(x + c - 5, ox + bx(k.x))), ky = Math.max(y + 5, Math.min(y + c - 5, oy + bz(k.z)));
            CtHinh.giua(g, "dau2", k.tt == CtTran.T_GUC ? 2 : 0, 16, kx, ky);
        }
        CtHinh.giua(g, "ten", (int) (m.yaw / .3926991f + 32.5f) & 15, 20, x + c / 2, y + c / 2);
        // ngoai vong trang: mui ten chi huong chay
        float ax = t.tx - t.x, az = t.tz - t.z, l = (float) Math.sqrt(ax * ax + az * az);
        if (l > t.tr && t.pha < 5 && t.conSong() && nay / 400 % 2 == 0) {
            int q = c / 2 - 8;
            CtHinh.giua(g, "ten", (int) (CtNv.at2(ax, az) / .3926991f + 32.5f) & 15, 20, x + c / 2 + (int) (ax / l * q), y + c / 2 - (int) (az / l * q));
        }
        g.setClip(0, 0, b.w, b.h);
    }

    private static void dongTren(Graphics g, CtTran t, CtBo b, long nay) {
        int s = t.conGiay(nay);
        String a = t.doi2 ? "Còn " + t.conDoi + " đội" : "Còn " + t.con, c = t.pha >= 5 ? "Vòng cuối" : t.thu ? "Bo thu " + gio(s) : "Bo sau " + gio(s), e = "Hạ " + t.ha;
        if (b.doc && b.nho || b.hep && b.w < 350) {                  // man be, may gap: chi con ten + gio
            c = t.pha >= 5 ? "Vòng cuối" : (t.thu ? "Thu " : "Bo ") + gio(s);
            e = "";
        }
        int wa = CtHinh.rong(a, 0), wc = CtHinh.rong(c, 0), we = CtHinh.rong(e, 0), w = wa + wc + (e.length() == 0 ? 28 : we + 40), x, y = 5;
        if (b.doc) {
            y = b.nho ? 4 : 5;
            x = b.nho ? b.dX + b.dC + 6 : (b.w - w) / 2;
        } else {
            x = b.hep ? b.trX : Math.max(b.trX, b.vw / 2 - w / 2);
        }
        if (b.w < 200) {                                             // 176 x 220: 2 dong, khong chui duoi nut X
            CtHinh.mo(g, x, y, Math.max(wa, wc) + 10, 32, 0x90101820);
            CtHinh.chu(g, a, x + 5, y + 2, 0, 0);
            CtHinh.chu(g, c, x + 5, y + 16, 0, t.thu ? 3 : 0);
        } else {
            CtHinh.mo(g, x, y, w, 18, 0x90101820);
            CtHinh.chu(g, a, x + 8, y + 2, 0, 0);
            CtHinh.chu(g, c, x + 20 + wa, y + 2, 0, t.thu ? 3 : 0);
            CtHinh.chu(g, e, x + 32 + wa + wc, y + 2, 0, 0);
        }
        long d = nay - t.khuT;
        if (d >= 0 && d < 2600 && t.khu.length() > 0) {
            int wk = CtHinh.rong(t.khu, 0) + 12, xk = Math.max(b.leT + 2, b.dX + b.dC / 2 - wk / 2), yk = b.dY + b.dC - 18;      // ten khu nam trong ban do nho, khong de len o dong doi
            CtHinh.mo(g, xk, yk, wk, 17, 0xA0101820);
            CtHinh.chu(g, t.khu, xk + wk / 2, yk + 2, 2, 0);
        }
    }

    private static void haGuc(Graphics g, CtTran t, CtBo b, long nay) {
        int x = b.w - Math.max(4, b.leP) - 2, y = b.doc && b.nho ? 52 : b.doc ? 84 : b.xY + (b.hep ? 58 : 20), n = b.doc || b.hep ? 2 : b.h < 230 ? 3 : 4;
        if (!b.doc && !b.hep && bossGan(t, nay) != null) {           // nhuong hang cho ten + thanh mau boss
            y = 62;
            n = 2;
        }
        if ((b.nho || b.hep || b.doc && b.vh < 260) && nay - t.tinT < 3200 && nay >= t.tinT) {  // man be: nhuong cho cho tin lon
            return;
        }
        for (int i = 0; i < n; i++) {
            if (t.dP[i] == null || nay - t.dL[i] > 5200) {
                break;
            }
            int f = (t.dK[i] & 3) != 0 ? 2 : 1, m = (Math.min(b.w - 30, y >= 62 && !b.doc && !b.hep ? 200 : 260) - 44) / 2;
            String p = CtHinh.gon(t.dP[i], f, m), q = CtHinh.gon(t.dT[i], f, m), s;
            if ((t.dK[i] & 16) != 0) {
                s = q.length() == 0 ? p + " bị gục" : q + " làm gục " + p;
            } else if ((t.dK[i] & 32) != 0) {
                s = q + " cứu " + p;
            } else {
                s = q.length() == 0 ? p + (t.dS[i] == 101 ? " chết ngoài bo" : t.dS[i] == 102 ? " đã rời trận" : " chết") : "Bo".equals(t.dT[i]) ? p + " chết ngoài bo" : q + " hạ " + p;
            }
            int w = CtHinh.rong(s, f) + 8;
            CtHinh.mo(g, x - w, y, w, 14, (t.dK[i] & 3) != 0 ? 0xA04A2A10 : 0x70101820);
            CtHinh.chu(g, s, x - 4, y + 1, 1, f);
            y += 15;
        }
    }

    private static void mau(Graphics g, CtTran t, CtBo b, long nay) {
        if (t.dangGuc()) {                                           // guc: con bao nhieu giay, bi ban thi ngan lai
            int w = b.mW, x = b.mX, y = b.mY, h = Math.max(0, Math.min(w, t.t.hp * w / 1000)), s = (t.t.hp * t.gucGiay + 999) / 1000;
            CtHinh.mo(g, x - 2, y - 2, w + 4, 11, 0xA0101820);
            g.setColor(nay / 260 % 2 == 0 ? 0xF0402C : 0xC43220);
            g.fillRect(x, y, h, 7);
            if (t.cuuMs == 0) {
                thanh(g, "Bạn bị gục, còn " + s + " giây", x + w / 2, y - 26, 0);
            }
            return;
        }
        int w = b.mW, x = b.mX, y = b.mY, p = (int) (t.t.hpHien * w), h = t.t.hp * w / Math.max(1, t.mauMax);
        CtHinh.mo(g, x - 2, y - 2, w + 4, 11, 0xA0101820);
        if (p > h) {
            g.setColor(0xF4E6C8);
            g.fillRect(x + h, y, Math.min(w, p) - h, 7);
        }
        g.setColor(t.t.hp * 4 < t.mauMax ? nay / 220 % 2 == 0 ? 0xF0402C : 0xB82A1C : nay < t.manhDen ? 0xF2A53A : 0x5CB85A);
        g.fillRect(x, y, Math.max(0, Math.min(w, h)), 7);
        CtHinh.chu(g, String.valueOf(t.t.hp), x + w / 2, y - 3, 2, 1);
        if (nay < t.manhDen) {
            CtHinh.chu(g, "Mạnh hơn " + (t.manhDen - nay) / 1000 + "s", x + w / 2, y - 18, 2, 2);
        }
        for (int i = 0; i < CtTran.NS; i++) {                        // sat thuong vua nhan
            long d = nay - t.sT[i];
            if (t.sT[i] != 0 && (t.sK[i] & 15) == 2 && d >= 0 && d < 700 && !t.phang) {
                CtHinh.so(g, t.sV[i], 2, x + w + 22, y - 2 - (int) d / 40);
                break;
            }
        }
    }

    /** mau argb nhat bot theo do ro m (phan tram) */
    static int lo(int argb, int m) {
        return m >= 100 ? argb : (argb >>> 24) * m / 100 << 24 | argb & 0xFFFFFF;
    }

    /** hai khau dang mang ; canh do la nut Doi khi dung canh mot khau khac */
    private static void oSung(Graphics g, CtGame o, CtTran t, CtBo b, long nay) {
        for (int k = 0; k < 2; k++) {
            int x = b.gX + k * (b.gW + b.gC), y = b.gY, s = t.tay[k];
            boolean on = k == t.cam && s >= 0;
            CtHinh.mo(g, x, y, b.gW, b.gH, lo(on ? 0xC0453216 : 0x80101820, b.MO[CtBo.SUNG]));
            g.setColor(on ? 0xFFB23E : 0x46525A);
            g.drawRect(x, y, b.gW - 1, b.gH - 1);
            if (s < 0) {
                CtHinh.chu(g, CtHinh.gon(t.tay[1 - k] < 0 && k == 0 ? "Tay không" : "Trống", 1, b.gW - 3), x + b.gW / 2, y + b.gH / 2 - 6, 2, 1);
                continue;
            }
            boolean chat = b.gW < 62;
            g.setClip(x + 1, y + 1, b.gW - 2, b.gH - 2);
            CtHinh.nut(g, "sung", s, 26, x + (chat ? b.gW / 2 : 30 * b.CO[CtBo.SUNG] / 100), y + b.gH / 2 - 1, b.CO[CtBo.SUNG], b.MO[CtBo.SUNG]);
            g.setClip(0, 0, b.w, b.h);
            CtHinh.chu(g, "Lv" + t.cap[s], x + b.gW - 3, y + b.gH - 11, 1, on ? 2 : 1);
        }
        int k = t.sungDoi;
        if (k >= 0 && k < t.nS) {
            int x = b.eX, y = b.eY, l = t.sL[k], w = b.eW, h = b.eH;
            CtHinh.mo(g, x, y, w, h, lo(0xE0B8701C, b.MO[CtBo.DOI]));
            g.setColor(0xFFD890);
            g.drawRect(x, y, w - 1, h - 1);
            String s = b.cham ? "Đổi" : "# Đổi";
            CtHinh.chu(g, s, x + w / 2, y + (h < 30 ? 0 : 3), 2, 0);
            CtHinh.chu(g, CtHinh.gon(CtTran.TEN_SUNG[l], 1, w - 4), x + w / 2, y + h - (h < 30 ? 11 : 13), 2, 1);
        }
    }

    static void nut(Graphics g, CtGame o, CtTran t, CtBo b, long nay) {
        boolean du = t.t.tt == CtTran.T_DU;
        String n = b.be ? "_n" : "";
        // ---- di chuyen
        if (b.doc) {
            for (int k = 0; k < 4; k++) {
                boolean on = k == 0 ? t.canY > .3f || t.tuChay : k == 1 ? t.canY < -.3f : k == 2 ? t.canX < -.3f : t.canX > .3f;
                CtHinh.nut(g, "phim" + n, k + (on ? 4 : 0), b.kP, b.pX + (k == 2 ? -b.pC : k == 3 ? b.pC : 0), b.pY + (k == 0 ? -b.pC : k == 1 ? b.pC : 0), b.CO[CtBo.CAN], b.MO[CtBo.CAN]);
            }
        } else {
            boolean on = o.dangCan();
            int x = on ? o.canTX : b.cX, y = on ? o.canTY : b.cY, c = b.CO[CtBo.CAN], m = b.MO[CtBo.CAN];
            CtHinh.nut(g, "can", on ? 1 : 0, 104, x, y, c, m);
            CtHinh.nut(g, "num", on || t.tuChay ? 1 : 0, 50, x + (on ? o.canNX : 0), y + (on ? o.canNY : t.tuChay ? -30 * c / 100 : 0), c, m);
        }
        if (du || t.dangGuc()) {
            return;
        }
        if (!t.phang && b.jX > 0) {
            String k = b.kN < 48 ? "nho3_n" : "nho3";
            CtHinh.nut(g, k, t.nhanh ? 1 : 0, b.kN, b.rX, b.rY, b.CO[CtBo.CHAY], b.MO[CtBo.CHAY]);
            if (!b.hep || !t.cuuDuoc()) {
                CtHinh.nut(g, k, nay - t.nhayT < 200 && nay >= t.nhayT ? 3 : 2, b.kN, b.jX, b.jY, b.CO[CtBo.NHAY], b.MO[CtBo.NHAY]);
            }
        }
        boolean tay = t.sung == CtTran.DAM;
        CtHinh.nut(g, (tay ? "dam" : "nut") + n, t.ban ? 1 : 0, b.kB, b.bX, b.bY, b.CO[CtBo.BAN], b.MO[CtBo.BAN]);
        int h = t.hoiChieu(nay), cc = b.CO[CtBo.CHIEU], cm = b.MO[CtBo.CHIEU];
        if (tay) {
            h = 0;                                                   // tay khong: khong co chieu, khong ngam xa
        } else if (h == 0) {
            CtHinh.nut(g, "chieu" + n, t.sung + (nay - o.chieuBam < 160 ? 4 : 0), b.kC, b.sX, b.sY, cc, cm);
        } else {
            CtHinh.nut(g, "chieu" + n, 8 + t.sung, b.kC, b.sX, b.sY, cc, cm);
            int c = b.kC * cc / 100, sh = c * (1000 - h) / 1000;
            if (sh > 0) {                                            // phan da hoi: hinh sang, tu duoi len
                g.setClip(b.sX - c / 2 - 1, b.sY - c / 2 + c - sh, c + 2, sh + 1);
                CtHinh.nut(g, "chieu" + n, t.sung, b.kC, b.sX, b.sY, cc, cm);
                g.setClip(0, 0, b.w, b.h);
            }
            CtHinh.so(g, (h * t.chieuGiay + 999) / 1000, 0, b.sX, b.sY);
        }
        CtHinh.nut(g, "nho2" + n, nay - t.lanT < 180 ? 1 : t.dangLan(nay) ? 2 : 0, b.kL, b.lX, b.lY, b.CO[CtBo.LAN], b.MO[CtBo.LAN]);
        if (!t.phang && !tay) {
            CtHinh.nut(g, "nho2" + n, t.ngam ? 4 : 3, b.kL, b.nX, b.nY, b.CO[CtBo.NGAM], b.MO[CtBo.NGAM]);
        }
    }

    /** boss dang ngam / vua ngam / o gan: hien thanh mau lon */
    static CtNv bossGan(CtTran t, long nay) {
        CtNv v = t.muc != null && t.muc.boss ? t.muc : t.mucGan != null && t.mucGan.boss && nay - t.mucGanT < 6000 ? t.mucGan : null;
        if (v == null) {
            float gan = 34 * 34;
            for (int i = 0; i < t.bo.length; i++) {
                float a = t.bo[i].x - t.t.x, c = t.bo[i].z - t.t.z;
                if (t.bo[i].song() && t.bo[i].co && a * a + c * c < gan) {
                    gan = a * a + c * c;
                    v = t.bo[i];
                }
            }
        }
        return t.kq != null ? null : v;
    }

    private static void thanhBoss(Graphics g, CtTran t, CtBo b, long nay) {
        CtNv v = bossGan(t, nay);
        if (v == null) {
            return;
        }
        int w = b.doc ? Math.min(150, b.w - 100) : Math.min(210, b.w * 36 / 100), x = b.doc ? b.nho ? b.dX + b.dC + 24 : b.dX + b.dC + 26 : b.vw / 2 - w / 2 + 12, y = b.doc ? b.w < 200 ? 52 : b.nho ? 38 : 72 : b.hep ? 66 : 46;
        if (b.doc && x + w > b.w - 6) {
            w = b.w - 6 - x;
        }
        CtHinh.mo(g, x - 2, y, w + 4, 8, 0xB0101820);
        int p = (int) (v.hpHien * w), h = v.hp * w / 1000;
        if (p > h) {
            g.setColor(0xF4E6C8);
            g.fillRect(x + h, y + 2, Math.min(w, p) - h, 4);
        }
        g.setColor(0xD8452A);
        g.fillRect(x, y + 2, Math.max(0, Math.min(w, h)), 4);
        CtHinh.giua(g, "boss", v.loai - 2, 28, x - 14, y + 2);
        CtHinh.chu(g, v.ten, x + 4, y - 14, 0, 0);
        if (b.w >= 200) {
            CtHinh.chu(g, v.hp / 10 + "%", x + w, y - 14, 1, 0);
        }
    }

    /** hang cua dong tin lon va vach cuu: man ngang tren dau nhan vat ; man doc duoi chan (tren dau da co ban do, nut loa mic, o dong doi) */
    private static int yTin(CtBo b) {
        int y = b.nho ? b.mY - 42 : b.vh - 82;
        return b.doc ? b.w < 200 ? 62 : nhanD > 0 ? Math.min(y, nhanT - 38) : y : b.hep ? 76 : b.h * 25 / 100;
    }

    private static void tin(Graphics g, CtTran t, CtBo b, long nay) {
        long d = nay - t.tinT;
        int gx = b.vw / 2, y = yTin(b) - (b.doc && b.nho && t.dangGuc() ? 26 : 0);
        if (!b.doc && t.conSong() && t.t.tt == CtTran.T_DU) {        // dang treo du (man ngang): khong che nguoi minh - giua tan du va dau ; may Java man nho thi tren tan du
            y = !t.phang ? b.h * 39 / 100 : b.hep ? 48 : y;
        }
        if (d >= 0 && d < 3200 && t.cuuMs == 0) {
            int w = Math.max(CtHinh.rong(t.tin, 0), CtHinh.rong(t.tin2, 1)) + 26, h = t.tin2.length() > 0 ? 34 : 20, m = d < 200 ? (int) d * w / 200 : w;
            CtHinh.mo(g, gx - m / 2, y, m, h, 0xA0101820);
            if (d >= 160) {
                g.setColor(t.tinMau);
                g.fillRect(gx - w / 2, y, 3, h);
                CtHinh.chu(g, t.tin, gx + 2, y + 3, 2, 0);
                if (t.tin2.length() > 0) {
                    CtHinh.chu(g, t.tin2, gx + 2, y + 19, 2, 1);
                }
            }
        }
        d = nay - t.haT;
        if (d >= 0 && d < 1900) {
            int yy = b.vy + b.vh / 2 + (b.doc ? 46 : 38), len = d < 130 ? (int) (130 - d) / 9 : 0;
            CtHinh.giua(g, "dau", 1, 16, gx - CtHinh.rong(t.haChu + t.vuaHa, 3) / 2 - 11, yy + 7 - len);
            CtHinh.chu(g, t.haChu + t.vuaHa, gx, yy - len, 2, 3);
        }
        float a = t.t.x - t.bx, c = t.t.z - t.bz;
        if (t.conSong() && !t.cho && a * a + c * c > t.br * t.br && nay / 450 % 2 == 0) {
            thanh(g, "Đang ở ngoài bo", gx, b.doc ? b.vh * 20 / 100 : b.h * 17 / 100, 3);
        }
    }

    private static void chet(Graphics g, CtGame o, CtTran t, CtBo b, long nay) {
        long d = nay - t.chetT;
        if (d <= 2600) {
            o.r1[2] = 0;                                             // o cua man truoc (nut Tim tran, hop Roi tran) con nam trong r1
        }
        if (d < 500) {
            return;
        }
        if (t.choDongDoi() && d > 2600) {                            // doi 2: minh bi loai, dong doi con danh -> xem dong doi
            CtNv v = t.dongDoi();
            int y = b.vh - 44, gx = b.vw / 2;
            thanh(g, "Đang xem " + CtHinh.gon(v.ten, 0, b.vw - 150), gx, y - 22, 0);
            nutChu(g, o.r1, gx - 52, y, 104, 30, b.cham ? "Về sảnh" : "Phím phải: về sảnh", false, o.bam(o.r1));
            return;
        }
        int gx = b.vw / 2, y = b.vh * 64 / 100, s = (int) ((t.hoiLuc - nay + 999) / 1000);
        CtHinh.mo(g, gx - 95, y, 190, 40, 0xA8101820);
        CtHinh.chu(g, t.biAi.length() == 0 ? "Bạn đã gục" : "Bo".equals(t.biAi) ? "Bạn chết ngoài bo" : t.biAi + " đã hạ bạn", gx, y + 4, 2, 0);
        CtHinh.chu(g, t.hoiLuc == 0 ? "Bị loại" : s > 0 ? "Nhảy dù lại sau " + s + " giây" : "Đang nhảy dù...", gx, y + 22, 2, t.hoiLuc == 0 ? 3 : 1);
    }

    static final int[] rTo = new int[3];

    private static void banDoTo(Graphics g, CtTran t, CtBo b, long nay) {
        int c = Math.min(256, Math.min(b.w, b.h) - 8), x = (b.w - c) / 2, y = (Math.max(c + 8, b.doc ? b.vh : b.h) - c) / 2, lech = (256 - c) / 2, ox = x - lech, oy = y - lech;
        rTo[0] = x;
        rTo[1] = y;
        rTo[2] = c;
        CtHinh.mo(g, 0, 0, b.w, Math.max(c + 8, b.doc ? b.vh : b.h), 0x90080C10);
        g.setClip(x, y, c, c);
        Image im = CtHinh.a("bando");
        if (im != null) {
            g.drawImage(im, ox, oy, 0);
        }
        vong(g, t.bx, t.bz, t.br, ox, oy, 0x58A8FF);
        vong(g, t.bx, t.bz, t.br + 2.5f, ox, oy, 0x2F6FD0);
        if (t.pha < 5) {
            vong(g, t.tx, t.tz, t.tr, ox, oy, 0xFFFFFF);
        }
        for (int i = 0; i < t.bo.length; i++) {                      // boss: chi biet dang o quanh dau (o 40 m)
            CtNv v = t.bo[i];
            if (v.co && v.song()) {
                CtHinh.giua(g, "bossn", v.loai - 2, 18, ox + bx((int) (v.x / 40) * 40 + 20), oy + bz((int) (v.z / 40) * 40 + 20));
            }
        }
        CtNv k = t.dongDoi();
        if (k != null && k.co && k.song()) {
            CtHinh.giua(g, "dau2", k.tt == CtTran.T_GUC ? 2 : 0, 16, ox + bx(k.x), oy + bz(k.z));
        }
        for (int i = 0; i < CtTran.KHU.length; i++) {
            CtHinh.chu(g, CtTran.KHU[i], ox + bx(CtTran.KHU_O[i][0]), oy + bz(CtTran.KHU_O[i][1]) + 9, 2, 1);
        }
        CtHinh.giua(g, "ten", (int) (t.t.yaw / .3926991f + 32.5f) & 15, 20, ox + bx(t.t.x), oy + bz(t.t.z));
        g.setClip(0, 0, b.w, b.h);
        g.setColor(0xD8D2C0);
        g.drawRect(x - 1, y - 1, c + 1, c + 1);
    }

    /** nut chu trong bang: ghi lai o cham vao r */
    static void nutChu(Graphics g, int[] r, int x, int y, int w, int h, String s, boolean chinh, boolean bam) {
        r[0] = x;
        r[1] = y;
        r[2] = w;
        r[3] = h;
        bam = CtGame.inst != null && CtGame.inst.bam(r);             // r3..r7 bi xoa dau khung: chi xet duoc sau khi ghi o
        CtHinh.mo(g, x, y, w, h, bam ? 0xF0FFD07A : chinh ? 0xF0E8962A : 0xB02A3640);
        g.setColor(chinh ? 0xFFD890 : 0x7F8C94);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, s, x + w / 2, y + h / 2 - 7, 2, 0);
    }

    private static void hoi(Graphics g, CtGame o, CtTran t, CtBo b) {
        int w = Math.min(230, b.w - 20), h = b.cham ? 110 : 78, x = (b.w - w) / 2, y = (b.h - h) / 2;
        CtHinh.mo(g, 0, 0, b.w, b.h, 0x80080C10);
        CtHinh.mo(g, x, y, w, h, 0xF0182026);
        g.setColor(0x4A5862);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, "Rời trận này?", x + w / 2, y + (b.cham ? 12 : 8), 2, 0);
        if (!b.cham) {
            CtHinh.chu(g, "Phím trái: rời,  5: chơi tiếp" + (o.coChat(t) ? ",  0: nhắn" : ""), x + w / 2, y + 25, 2, 1);
        }
        nutChu(g, o.r1, x + 12, y + 42, w / 2 - 18, 26, "Rời trận", false, o.bam(o.r1));
        nutChu(g, o.r2, x + w / 2 + 6, y + 42, w / 2 - 18, 26, "Chơi tiếp", true, o.bam(o.r2));
        if (b.cham) {
            nutChu(g, o.r3, x + 12, y + 74, w - 24, 26, "Chỉnh nút", false, o.bam(o.r3));
        }
    }

    private static void xem(Graphics g, CtTran t, CtBo b, long nay) {
        CtNv v = t.xem >= 0 && t.xem < t.ng.length ? t.ng[t.xem] : null;
        int y = b.vh - 40, gx = b.vw / 2;
        if (v == null || v.biLoai) {
            t.doiXem(1);
            return;
        }
        String s = "Đang xem " + CtHinh.gon(v.ten, 0, b.vw - 88 - CtHinh.rong("Đang xem ", 0));
        thanh(g, s, gx, y, 0);
        int w = CtHinh.rong(s, 0) / 2 + 28;
        CtHinh.giua(g, "nho", 4, 28, gx - w, y + 9);
        CtHinh.giua(g, "nho", 5, 28, gx + w, y + 9);
    }

    private static void ketQua(Graphics g, CtGame o, CtTran t, CtBo b, long nay) {
        int[] k = t.kq;
        boolean top = k[0] == 1, hai = t.kqBan != null, thuong = k[6] > 0 || k[7] > 0;
        long d = nay - t.kqT - 1700;
        int w = Math.min(hai ? 330 : 300, b.w - 16), h = Math.min(b.h - 6, (top ? 84 : 52) + (hai ? 3 * 17 + 6 + 2 * 17 : 5 * 17) + (thuong ? 18 : 0) + 46), x = (b.w - w) / 2, y = (b.h - h) / 2 + (d < 220 ? (int) (220 - d) / 8 : 0);
        CtHinh.mo(g, 0, 0, b.w, b.h, top ? 0x60180E02 : 0x90080C10);
        CtHinh.mo(g, x, y, w, h, 0xD8141C22);
        g.setColor(top ? 0xE8A63A : 0x5A6872);
        g.drawRect(x, y, w - 1, h - 1);
        int yy = y + 8;
        if (top) {
            CtHinh.goc(g, "top", 0, 84, x + w / 2 - 110, yy - 6);
            yy += 78;
        } else {
            CtHinh.chu(g, "Hạng", x + w / 2 - 40, yy + 16, 1, 0);
            CtHinh.so(g, k[0], 1, x + w / 2 - 14, yy + 23);
            CtHinh.chu(g, "trên " + k[1] + (t.doi2 ? " đội" : " người"), x + w / 2 + 10, yy + 16, 0, 0);
            yy += 46;
        }
        if (hai) {                                                   // doi 2: hai nguoi hai dong
            String[] c = {b.w < 200 ? "Hạ" : "Hạ gục", "Boss", "Sát thương"};
            int[] cx = {x + w - (b.w < 200 ? 106 : b.nho ? 119 : 128), x + w - (b.nho ? 81 : 84), x + w - 14};
            for (int i = 0; i < 3; i++) {
                CtHinh.chu(g, b.nho && i == 2 ? "S.thương" : c[i], cx[i], yy, i == 2 ? 1 : 2, 1);
            }
            yy += 15;
            for (int n = 0; n < 2; n++) {
                int[] v = n == 0 ? new int[]{k[2], k[3], k[4]} : t.kqBan;
                CtHinh.mo(g, x + 6, yy - 1, w - 12, 17, n == 0 ? 0x90704A16 : 0x50405060);
                CtHinh.chu(g, CtHinh.gon(n == 0 ? t.t.ten : t.kqTen, 0, cx[0] - x - 34), x + 12, yy, 0, n == 0 ? 0 : 4);
                for (int i = 0; i < 3; i++) {
                    CtHinh.chu(g, i == 2 ? CtGame.so(v[2]) : String.valueOf(v[i]), cx[i], yy, i == 2 ? 1 : 2, 0);
                }
                yy += 18;
            }
            yy += 6;
        }
        String[] c = {"Hạ gục", "Boss hạ được", "Sát thương", "Thời gian", "Top 1 đã có"};
        String[] v = {String.valueOf(k[2]), String.valueOf(k[3]), CtGame.so(k[4]), gio(k[5] / 1000), k[8] + (k[9] > 0 ? " (hạng " + k[9] + ")" : "")};
        for (int i = hai ? 3 : 0; i < 5; i++) {
            CtHinh.chu(g, c[i], x + 22, yy, 0, 1);
            CtHinh.chu(g, v[i], x + w - 22, yy - 1, 1, 0);
            yy += 17;
        }
        if (thuong) {
            CtHinh.chu(g, "Thưởng " + (k[6] > 0 ? CtGame.so(k[6]) + " xu " : "") + (k[7] > 0 ? CtGame.so(k[7]) + " lượng" : ""), x + w / 2, yy + 1, 2, 3);
        }
        boolean con = !t.het && !top, moi = !o.coDoi;                // dang co doi: ve sanh roi cung vao tran moi
        int n = (con ? 1 : 0) + (moi ? 2 : 1), bw = (w - 16 - (n - 1) * 6) / n, by = y + h - 36, bx = x + 8;
        if (moi) {
            nutChu(g, o.r1, bx, by, bw, 28, b.cham ? "Trận mới" : "5 Trận mới", true, o.bam(o.r1));
            bx += bw + 6;
        } else {
            o.r1[2] = 0;
        }
        nutChu(g, o.r2, bx, by, bw, 28, "Về sảnh", !moi, o.bam(o.r2));
        if (con) {
            nutChu(g, o.r3, bx + bw + 6, by, bw, 28, b.cham ? "Xem tiếp" : "6 Xem tiếp", false, o.bam(o.r3));
        } else {
            o.r3[2] = 0;
        }
    }
}
