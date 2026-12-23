import javax.microedition.lcdui.Graphics;

/** Dua Xe - PHONG CHO = vach xuat phat cua truong dua: moi nguoi ngoi san trong xe minh, cho trong la o vach trong */
final class DxCho {
    private static int muc;
    private static long mucLuc;

    private DxCho() {
    }

    /** mui xe cua ghe i o o xuat phat: man ngang xep cheo (thay ro ca 5 nguoi), man doc moi nguoi 1 hang */
    static int oX(DxBo b, int i) {
        if (b.doc) {
            return b.w * 14 / 100 + 66;
        }
        int dau = b.trai + 84, cuoi = b.w - b.phai - (b.w > 420 ? 96 : 40);
        return dau + (cuoi - dau) * i / 4;
    }

    static int oY(DxBo b, int i) {
        return b.doc ? b.tren + (2 * i + 1) * (b.duoi - b.tren) / 10 + 17 : b.tren + i * DxBo.LAN + 17;
    }

    static void ve(Graphics g, DxBo b, XeBan ban, long nay) {
        DxHinh.canhVe(kx.q);
        if (nay - mucLuc > 500 || nay < mucLuc) {               // truoc khi ve gi: nen goc cua kx bi de len ngay sau do
            mucLuc = nay;
            muc = DxMuc.lay(g);
        }
        DxVe.nen(g, b, 0, nay);
        DxVe.ven(g, b, 40);
        int xv = b.doc ? b.w - 22 : b.w - b.phai - (b.w > 420 ? 66 : 26);
        if (b.doc && DxHinh.vach != null) {
            for (int y = b.tren; y < b.duoi; y += 110) {
                DxHinh.vung(g, DxHinh.vach, 0, 0, 18, b.duoi - y < 110 ? b.duoi - y : 110, 0, xv, y, 0);
            }
        } else {
            DxVe.vach(g, b, xv);
        }
        if (DxHinh.cong2 != null && b.w >= 420 && !b.doc) {
            DxHinh.anh(g, DxHinh.cong2, xv - 18, b.tren + 2, 33);
        }
        int w = b.doc ? 70 : 66;
        for (int i = 0; i < 5; i++) {
            int x = oX(b, i), y = oY(b, i);
            hn h = KhungBan.nguoi(i);
            g.setColor(0xFFFFFF);                               // o vach son trang
            g.drawLine(x - w + 2, y - 15, x + 3, y - 15);
            g.drawLine(x - w - 2, y + 3, x - 1, y + 3);
            g.drawLine(x + 3, y - 15, x - 1, y + 3);
            g.drawLine(x + 4, y - 15, x, y + 3);
            if (h == null) {
                main.a.L.a(g, "Tr\u1ed1ng", x - w / 2 + 2, y - 14, 2);
            }
        }
        for (int i = 0; i < 5; i++) {
            if (KhungBan.nguoi(i) != null) {
                DxXeVe.den(g, i, oX(b, i) - DxXeVe.MUI, oY(b, i), 0, nay);
                DxKieu q = DxKieu.cua(KhungBan.nguoi(i).e);
                if (q != null) {
                    q.den(g, oX(b, i) - DxXeVe.MUI, oY(b, i), nay);
                }
            }
        }
        for (int i = 0; i < 5; i++) {
            hn h = KhungBan.nguoi(i);
            if (h == null) {
                continue;
            }
            int x = oX(b, i), y = oY(b, i), p = (int) (nay + i * 170);
            DxHinh.khung(g, DxHinh.bong, 0, 12, x - DxXeVe.MUI + 1, y - 7, false);
            if (DxHinh.khoi != null && p / 90 % 9 < 6) {        // khoi xa no may
                DxHinh.khung(g, DxHinh.khoi, p / 90 % 9, 22, x - 78 - p / 90 % 9 * 2, y - 17 - p / 90 % 9, false);
            }
            DxXeVe.veThan(g, i, h.e, (p / 130) % 31 == 0 && h.S == 4 ? 606 : h.S, x - DxXeVe.MUI, y - DxXeVe.DAT, 2, 0, nay, true, (p * 7 + i * 1300) / 7 % 3400 < 190 ? 1 : 0, 2);        // no may tai cho, thinh thoang ne po
        }
        for (int i = 0; i < 5; i++) {                           // ten, tien, chu ban / san sang: tren cung, khong bi xe khac che
            hn h = KhungBan.nguoi(i);
            if (h == null) {
                continue;
            }
            int x = oX(b, i), y = oY(b, i);
            String t = main.a.b(h.c());
            if (b.doc) {
                h.a(g, x + 12 + h.aG / 2, y - 24 + 42);
                main.a.Q.a(g, t, x + 12, y - 13, 0);
                kx.a(g, x + 30, y - 32, 3, h);
            } else {
                int cx = x - DxXeVe.MUI + DxXeVe.NX + 1;
                h.a(g, cx, y - 18);
                main.a.Q.a(g, t, x - 34, y + 5, 2);
                kx.a(g, cx, y - 68, 3, h);
            }
        }
        bang(g, b, nay);
    }

    /** bien ten truong dua: ten, phong - ban, muc cuoc, thuong */
    private static void bang(Graphics g, DxBo b, long nay) {
        int n = 0;
        for (int i = 0; i < 5; i++) {
            n += KhungBan.nguoi(i) != null ? 1 : 0;
        }
        String s1 = DxHinh.TEN[DxHinh.so()], s2 = "Ph\u00f2ng " + kx.p + " - B\u00e0n " + kx.q, s3 = muc <= 0 ? "" : "C\u01b0\u1ee3c " + VeBan.gon(muc) + " xu"
                + (n > 1 ? " - \u0102n " + VeBan.gon((long) muc * n) : "");
        int w = main.a.L.a(s1) + 30, w2 = main.a.M.a(s2) + 20, w3 = main.a.M.a(s3) + 20;
        w = w > w2 ? w : w2;
        w = w > w3 ? w : w3;
        int x = b.doc || b.w < 420 ? (b.w - w) / 2 : b.w - b.phai - w - 2, y = b.doc ? b.hd ? 36 : b.w < 300 ? 6 : 44 : 5;
        if (b.doc && !b.hd && b.w < 300) {
            x = b.w - w - 4;
        } else if (!b.doc && b.w < 420) {
            x = b.w - w - 4;
        }
        if (!b.doc && b.w >= 420 && b.tren < 124) {             // man thap: bien len giua, nhuong cho cong xuat phat
            x = (b.w - w) / 2;
        }
        VeBan.khung(g, x, y, w, 50, 8);
        main.a.L.a(g, s1, x + w / 2, y + 3, 2);
        main.a.M.a(g, s2, x + w / 2, y + 19, 2);
        main.a.M.a(g, s3, x + w / 2, y + 33, 2);
    }
}
