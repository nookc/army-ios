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
        boolean song = t.conSong();
        int gx = b.vx + b.vw / 2, gy = t.phang ? b.vy + b.vh / 2 : Math.max(b.vy + 16, b.vy + b.vh * t.tamY() / 1000 - (song ? t.ngamCao(b.vw) : 0));
        g.setClip(b.vx, b.vy, b.vw, b.vh);
        ten(g, t, b, nay);
        so(g, t, nay);
        if (song && t.t.tt != CtTran.T_DU && !t.phang) {
            CtHinh.giua(g, "tam", t.sung + (t.muc != null ? 4 : 0), 48, gx, gy);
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
        g.setClip(0, 0, b.w, b.h);
        if (b.doc && b.cham) {                                       // man doc: nen bang phim
            g.setColor(0x141A1F);
            g.fillRect(0, b.vh, b.w, b.h - b.vh);
            g.setColor(0x2B343B);
            g.fillRect(0, b.vh, b.w, 1);
        }
        banDo(g, t, b, nay);
        dongTren(g, t, b, nay);
        haGuc(g, t, b, nay);
        if (song) {
            mau(g, t, b, nay);
            oSung(g, t, b, nay);
            if (b.cham) {
                nut(g, o, t, b, nay);
            }
        }
        CtHinh.giua(g, "nho", 0, 28, b.xX, b.xY);
        if (CtVe3.co()) {
            CtHinh.giua(g, "nho", CtAm.bat ? 1 : 2, 28, b.aX, b.aY);
        }
        if (!t.phang) {
            CtHinh.giua(g, "nho", 3, 28, CtVe3.co() ? b.tX : b.aX, b.tY);
        }
        thanhBoss(g, t, b, nay);
        tin(g, t, b, nay);
        if (!song && t.kq == null) {
            chet(g, t, b, nay);
        }
        if (t.kq == null && nay - t.nhanLuc > 2500) {
            thanh(g, "Mạng yếu, đang nối lại" + "...".substring(0, (int) (nay / 350 % 4)), b.w / 2, b.vh / 2 - 60, 0);
        }
        if (!b.cham && song && t.t.tt == CtTran.T_DU && !o.banDoTo) {     // may chi co phim: luc nhay du chi cach bam
            thanh(g, "2 4 6 8 đi, 5 bắn, 7 chiêu, 9 lăn", b.w / 2, b.vh * 66 / 100, 1);
            thanh(g, "sao đổi súng, 0 bản đồ, phím phải rời", b.w / 2, b.vh * 66 / 100 + 20, 1);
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
            hoi(g, o, b);
        }
    }

    /** thanh chu nen mo, giua tai x */
    static void thanh(Graphics g, String s, int x, int y, int f) {
        int w = CtHinh.rong(s, f) + 20;
        CtHinh.mo(g, x - w / 2, y, w, 18, 0x90101820);
        CtHinh.chu(g, s, x, y + 2, 2, f);
    }

    private static void ten(Graphics g, CtTran t, CtBo b, long nay) {
        for (int i = 0; i < t.ng.length + t.bo.length; i++) {
            CtNv v = i < t.ng.length ? t.ng[i] : t.bo[i - t.ng.length];
            if (v.sx < -9000 || v == t.t || !v.song() || v.xa > (v.boss ? 75 : 46)) {
                continue;
            }
            if (nay - v.thayT > 230 || nay < v.thayT) {             // vai lan moi giay: co bi nui, nha che khong
                v.thayT = nay + (i * 37 & 63);
                float ex = v.x - t.cx, ey = v.y + v.cao() * .8f - t.cy, ez = v.z - t.cz, l = (float) Math.sqrt(ex * ex + ey * ey + ez * ez);
                v.thay = t.phang || l < 3 || t.map.tia(t.cx, t.cy, t.cz, ex / l, ey / l, ez / l, l) > l - (v.boss ? 3 : 1.2f);
            }
            if (!v.thay || v.sy < -20 || v.sy > b.vy + b.vh + 20 || v.boss && !t.phang && v.sy < b.vy + (b.doc ? 96 : 62)) {     // boss sat mep tren: da co thanh mau lon
                continue;
            }
            int w = v.boss ? 54 : 34, x = v.sx - w / 2, y = v.sy - 8, p = (int) (v.hpHien * w);
            CtHinh.mo(g, x - 1, y - 1, w + 2, 5, 0xA0000000);
            g.setColor(v.boss ? 0xE8622A : 0xE24A3A);
            g.fillRect(x, y, p < 0 ? 0 : p > w ? w : p, 3);
            boolean de = !t.phang && v.sy < b.vy + (b.doc ? 96 : 62) && (b.doc || Math.abs(v.sx - b.vw / 2) < 135);      // sat mep tren: ten nam duoi dong "Còn / Bo" va thanh mau boss, chu de nhau
            if (v.xa < (v.boss ? 60 : 30) && !de) {
                CtHinh.chu(g, v.ten, v.sx, y - 14, 2, 1);
            }
        }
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
            if (v != m && v.song() && v.co && nay - v.banT < 1600 && a * a + e * e < 100 * 100) {
                CtHinh.giua(g, "dau", 0, 16, ox + bx(v.x), oy + bz(v.z));
            }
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
        String a = "Còn " + t.con, c = t.pha >= 5 ? "Vòng cuối" : t.thu ? "Bo thu " + gio(s) : "Bo sau " + gio(s), e = "Hạ " + t.ha;
        if (b.doc && b.nho) {                                        // man be: chi con ten + gio
            c = t.pha >= 5 ? "Vòng cuối" : (t.thu ? "Thu " : "Bo ") + gio(s);
            e = "";
        }
        int wa = CtHinh.rong(a, 0), wc = CtHinh.rong(c, 0), we = CtHinh.rong(e, 0), w = wa + wc + (e.length() == 0 ? 28 : we + 40), x, y = 5;
        if (b.doc) {
            y = b.nho ? 4 : 5;
            x = b.nho ? b.dX + b.dC + 6 : (b.w - w) / 2;
        } else {
            x = b.hep ? b.dX + b.dC + 9 : b.vw / 2 - w / 2;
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
            CtHinh.chu(g, t.khu, Math.max(b.dX + b.dC / 2, CtHinh.rong(t.khu, 0) / 2 + 3), b.dY + b.dC + 5, 2, 0);
        }
    }

    private static void haGuc(Graphics g, CtTran t, CtBo b, long nay) {
        int x = b.w - Math.max(4, b.leP) - 2, y = b.doc && b.nho ? 52 : b.doc ? 84 : b.xY + (b.hep ? 58 : 20), n = b.doc || b.hep ? 2 : b.doc || b.h < 230 ? 3 : 4;
        if ((b.nho || b.hep || b.doc && b.vh < 260) && nay - t.tinT < 3200 && nay >= t.tinT) {  // man be: nhuong cho cho tin lon
            return;
        }
        for (int i = 0; i < n; i++) {
            if (t.dP[i] == null || nay - t.dL[i] > 5200) {
                break;
            }
            int f = (t.dK[i] & 3) != 0 ? 2 : 1, m = (Math.min(b.w - 30, 260) - 30) / 2;
            String p = CtHinh.gon(t.dP[i], f, m), s = t.dT[i].length() == 0 ? p + (t.dS[i] == 101 ? " chết ngoài bo" : " đã rời trận") : "Bo".equals(t.dT[i]) ? p + " chết ngoài bo" : CtHinh.gon(t.dT[i], f, m) + " hạ " + p;
            int w = CtHinh.rong(s, f) + 8;
            CtHinh.mo(g, x - w, y, w, 14, (t.dK[i] & 3) != 0 ? 0xA04A2A10 : 0x70101820);
            CtHinh.chu(g, s, x - 4, y + 1, 1, f);
            y += 15;
        }
    }

    private static void mau(Graphics g, CtTran t, CtBo b, long nay) {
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

    private static void oSung(Graphics g, CtTran t, CtBo b, long nay) {
        for (int k = 0; k < 4; k++) {
            int x = b.gX + k * (b.gW + b.gC), y = b.gY;
            boolean on = k == t.sung;
            CtHinh.mo(g, x, y, b.gW, b.gH, on ? 0xC0453216 : 0x80101820);
            if (on) {
                g.setColor(0xFFB23E);
                g.drawRect(x, y, b.gW - 1, b.gH - 1);
            }
            g.setClip(x, y, b.gW, b.gH);
            CtHinh.giua(g, "sung", k, 26, x + b.gW / 2, y + b.gH / 2 - 1);
            g.setClip(0, 0, b.w, b.h);
            CtHinh.chu(g, "Lv" + t.cap[k], x + b.gW - 3, y + b.gH - 11, 1, on ? 2 : 1);
        }
    }

    static void nut(Graphics g, CtGame o, CtTran t, CtBo b, long nay) {
        boolean du = t.t.tt == CtTran.T_DU;
        String n = b.be ? "_n" : "";
        // ---- di chuyen
        if (b.doc) {
            for (int k = 0; k < 4; k++) {
                boolean on = k == 0 ? t.canY > .3f : k == 1 ? t.canY < -.3f : k == 2 ? t.canX < -.3f : t.canX > .3f;
                CtHinh.giua(g, "phim" + n, k + (on ? 4 : 0), b.kP, b.pX + (k == 2 ? -b.pC : k == 3 ? b.pC : 0), b.pY + (k == 0 ? -b.pC : k == 1 ? b.pC : 0));
            }
        } else {
            boolean on = o.dangCan();
            int x = on ? o.canTX : b.cX, y = on ? o.canTY : b.cY;
            CtHinh.giua(g, "can", on ? 1 : 0, 104, x, y);
            CtHinh.giua(g, "num", on ? 1 : 0, 50, x + (on ? o.canNX : 0), y + (on ? o.canNY : 0));
        }
        if (du) {
            return;
        }
        CtHinh.giua(g, "nut" + n, t.ban ? 1 : 0, b.kB, b.bX, b.bY);
        int h = t.hoiChieu(nay);
        if (h == 0) {
            CtHinh.giua(g, "chieu" + n, t.sung + (nay - o.chieuBam < 160 ? 4 : 0), b.kC, b.sX, b.sY);
        } else {
            CtHinh.giua(g, "chieu" + n, 8 + t.sung, b.kC, b.sX, b.sY);
            int sh = b.kC * (1000 - h) / 1000;
            CtHinh.phan(g, "chieu" + n, t.sung, b.kC, b.kC - sh, sh, b.sX, b.sY);
            CtHinh.so(g, (h * t.chieuGiay + 999) / 1000, 0, b.sX, b.sY);
        }
        CtHinh.giua(g, "nho2" + n, nay - t.lanT < 180 ? 1 : t.dangLan(nay) ? 2 : 0, b.kL, b.lX, b.lY);
        if (!t.phang) {
            CtHinh.giua(g, "nho2" + n, t.ngam ? 4 : 3, b.kL, b.nX, b.nY);
        }
    }

    private static void thanhBoss(Graphics g, CtTran t, CtBo b, long nay) {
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
        if (v == null || t.kq != null) {
            return;
        }
        int w = b.doc ? Math.min(150, b.w - 100) : Math.min(210, b.w * 36 / 100), x = b.doc ? b.nho ? b.dX + b.dC + 24 : b.dX + b.dC + 26 : b.vw / 2 - w / 2 + 12, y = b.doc ? b.nho ? 38 : 72 : b.hep ? 66 : 42;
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
        CtHinh.chu(g, v.hp / 10 + "%", x + w, y - 13, 1, 1);
    }

    private static void tin(Graphics g, CtTran t, CtBo b, long nay) {
        long d = nay - t.tinT;
        int gx = b.vw / 2, y = b.doc ? b.nho ? 48 : b.vh * 38 / 100 : b.hep ? 76 : b.h * 25 / 100;
        if (d >= 0 && d < 3200) {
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
            CtHinh.giua(g, "dau", 1, 16, gx - CtHinh.rong("Hạ " + t.vuaHa, 3) / 2 - 11, yy + 7 - len);
            CtHinh.chu(g, "Hạ " + t.vuaHa, gx, yy - len, 2, 3);
        }
        float a = t.t.x - t.bx, c = t.t.z - t.bz;
        if (t.conSong() && a * a + c * c > t.br * t.br && nay / 450 % 2 == 0) {
            thanh(g, "Đang ở ngoài bo", gx, b.doc ? b.vh * 20 / 100 : b.h * 17 / 100, 3);
        }
    }

    private static void chet(Graphics g, CtTran t, CtBo b, long nay) {
        long d = nay - t.chetT;
        if (d < 500) {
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
        CtHinh.mo(g, x, y, w, h, bam ? 0xF0FFD07A : chinh ? 0xF0E8962A : 0xB02A3640);
        g.setColor(chinh ? 0xFFD890 : 0x7F8C94);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, s, x + w / 2, y + h / 2 - 7, 2, 0);
    }

    private static void hoi(Graphics g, CtGame o, CtBo b) {
        int w = Math.min(230, b.w - 20), h = 78, x = (b.w - w) / 2, y = (b.h - h) / 2;
        CtHinh.mo(g, 0, 0, b.w, b.h, 0x80080C10);
        CtHinh.mo(g, x, y, w, h, 0xF0182026);
        g.setColor(0x4A5862);
        g.drawRect(x, y, w - 1, h - 1);
        CtHinh.chu(g, "Rời trận này?", x + w / 2, y + (b.cham ? 12 : 8), 2, 0);
        if (!b.cham) {
            CtHinh.chu(g, "Phím trái: rời,  5: chơi tiếp", x + w / 2, y + 25, 2, 1);
        }
        nutChu(g, o.r1, x + 12, y + h - 36, w / 2 - 18, 26, "Rời trận", false, o.bam(o.r1));
        nutChu(g, o.r2, x + w / 2 + 6, y + h - 36, w / 2 - 18, 26, "Chơi tiếp", true, o.bam(o.r2));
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
        boolean top = k[0] == 1;
        long d = nay - t.kqT - 1700;
        int w = Math.min(300, b.w - 16), h = Math.min(b.h - 6, (top ? 84 : 52) + 5 * 17 + (k[6] > 0 || k[7] > 0 ? 18 : 0) + 46), x = (b.w - w) / 2, y = (b.h - h) / 2 + (d < 220 ? (int) (220 - d) / 8 : 0);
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
            CtHinh.chu(g, "trên " + k[1] + " người", x + w / 2 + 10, yy + 16, 0, 0);
            yy += 46;
        }
        String[] c = {"Hạ gục", "Boss hạ được", "Sát thương", "Thời gian", "Top 1 đã có"};
        String[] v = {String.valueOf(k[2]), String.valueOf(k[3]), CtGame.so(k[4]), gio(k[5] / 1000), k[8] + (k[9] > 0 ? " (hạng " + k[9] + ")" : "")};
        for (int i = 0; i < 5; i++) {
            CtHinh.chu(g, c[i], x + 22, yy, 0, 1);
            CtHinh.chu(g, v[i], x + w - 22, yy - 1, 1, 0);
            yy += 17;
        }
        if (k[6] > 0 || k[7] > 0) {
            CtHinh.chu(g, "Thưởng " + (k[6] > 0 ? CtGame.so(k[6]) + " xu " : "") + (k[7] > 0 ? CtGame.so(k[7]) + " lượng" : ""), x + w / 2, yy + 1, 2, 3);
        }
        boolean con = !t.het && !top;
        int n = con ? 3 : 2, bw = (w - 16 - (n - 1) * 6) / n, by = y + h - 36;
        nutChu(g, o.r1, x + 8, by, bw, 28, b.cham ? "Trận mới" : "5 Trận mới", true, o.bam(o.r1));
        nutChu(g, o.r2, x + 8 + bw + 6, by, bw, 28, "Về sảnh", false, o.bam(o.r2));
        if (con) {
            nutChu(g, o.r3, x + 8 + 2 * (bw + 6), by, bw, 28, b.cham ? "Xem tiếp" : "6 Xem tiếp", false, o.bam(o.r3));
        } else {
            o.r3[2] = 0;
        }
    }
}
