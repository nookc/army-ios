import javax.microedition.lcdui.Graphics;

/** Chien Truong Sinh Ton - sanh cho: ten, thanh tich, nut Tim tran, bang xep hang */
final class CtSanh {
    private CtSanh() {
    }

    /** ten che do, x = giua */
    static void tieuDe(Graphics g, boolean hep, int x, int y) {
        if (hep) {
            CtHinh.goc(g, "tieude_n", 0, 77, x - 102, y);
        } else {
            CtHinh.goc(g, "tieude", 0, 98, x - 130, y);
        }
    }

    static void ve(Graphics g, CtGame o, CtBo b, long nay) {
        int w = b.doc ? b.w - 20 : Math.min(290, Math.max(190, b.w * 48 / 100)), x = b.doc ? 10 : b.w - Math.max(b.leP, 6) - w, y;
        if (o.hangMo) {
            hang(g, o, b, nay);
            return;
        }
        if (b.doc) {
            tieuDe(g, b.w < 264, b.w / 2 - (b.nho ? 12 : 0), b.nho ? 2 : 54);
            y = b.h - b.leD - (b.nho ? 122 : 150);
            CtHinh.mo(g, 0, y - 8, b.w, b.h - y + 8, 0x90101820);
        } else {
            y = Math.max(4, b.h / 2 - 126);
            tieuDe(g, b.hep, b.hep ? b.w - b.leP - 136 : Math.min(x + w / 2, b.w - 132), y);
            y += b.hep ? 84 : 104;
        }
        int[] k = o.tk;
        String[] c = {"Trận", "Top 1", "Hạ gục", "Boss", "Hạng"};
        int m = 5, bw = w / m;
        if (!b.doc) {
            CtHinh.mo(g, x, y - 4, w, 38, 0x90101820);
        }
        for (int i = 0; i < m; i++) {
            CtHinh.chu(g, i == 4 ? k[4] > 0 ? String.valueOf(k[4]) : "-" : CtGame.so(k[i]), x + bw * i + bw / 2, y, 2, i == 1 ? 3 : 0);
            CtHinh.chu(g, c[i], x + bw * i + bw / 2, y + 17, 2, 1);
        }
        y += 42;
        boolean tim = o.toiTim;
        CtHud.nutChu(g, o.r1, x, y, w, 34, o.bat == 0 ? "Đang tạm đóng" : tim ? "Đang tìm trận " + o.dang + "/" + o.can + "   " + CtHud.gio(Math.max(0, o.conGiay - (int) ((nay - o.sanhT) / 1000))) : "Tìm trận", !tim && o.bat != 0, o.bam(o.r1));
        if (tim) {                                                  // vach chay: dang tim
            int q = (int) (nay / 6 % (w + 60)) - 60;
            g.setClip(x + 1, y + 1, w - 2, 32);
            g.setColor(0xFFB23E);
            g.fillRect(x + q, y + 31, 60, 2);
            g.setClip(0, 0, b.w, b.h);
        }
        y += 40;
        int h = b.nho ? 24 : 28;
        CtHud.nutChu(g, o.r2, x, y, w, h, tim ? "Hủy" : "Bảng xếp hạng", false, o.bam(o.r2));
        if (!b.doc) {
            y += h + 7;
            if (o.choi > 0) {
                CtHinh.chu(g, o.choi + " người đang trong trận", x + w / 2, y, 2, 1);
            }
        }
        if (!b.cham) {
            CtHinh.chu(g, tim ? "5: hủy tìm" : "5 tìm trận, 0 xếp hạng, phím phải: thoát", b.w / 2, b.h - 15, 2, 1);
        }
        if (nay - o.baoT < 3500 && o.bao != null) {
            CtHud.thanh(g, o.bao, b.w / 2, b.h / 3, 0);
        }
        CtHinh.giua(g, "nho", 0, 28, b.xX, b.xY);
        if (CtVe3.co()) {
            CtHinh.giua(g, "nho", CtAm.bat ? 1 : 2, 28, b.aX, b.aY);
        }
    }

    private static void hang(Graphics g, CtGame o, CtBo b, long nay) {
        int w = Math.min(340, b.w - 12), h = b.h - (b.doc ? 70 : 10) - b.leD, x = (b.w - w) / 2, y = b.doc ? 44 : 5, n = o.hangTen.length;
        CtHinh.mo(g, 0, 0, b.w, b.h, 0x70080C10);
        CtHinh.mo(g, x, y, w, h, 0xE0141C22);
        g.setColor(0x5A6872);
        g.drawRect(x, y, w - 1, h - 1);
        int bw = (w - 60) / 2;
        CtHud.nutChu(g, o.r1, x + 6, y + 6, bw, 24, "Tổng", o.hangKieu == 0, o.bam(o.r1));
        CtHud.nutChu(g, o.r2, x + 12 + bw, y + 6, bw, 24, "Tuần này", o.hangKieu == 1, o.bam(o.r2));
        o.r3[2] = 0;
        CtHinh.giua(g, "nho", 0, 28, x + w - 20, y + 18);
        o.hX = x + w - 20;
        o.hY = y + 18;
        CtHinh.chu(g, "Top 1", x + w - 78, y + 34, 1, 1);
        CtHinh.chu(g, "Hạ gục", x + w - 14, y + 34, 1, 1);
        int y0 = y + 50, cao = h - 50 - 28, dong = 19;
        o.hangMax = Math.max(0, n * dong - cao);
        o.hangCuon = o.hangCuon < 0 ? 0 : o.hangCuon > o.hangMax ? o.hangMax : o.hangCuon;
        g.setClip(x + 2, y0, w - 4, cao);
        for (int i = 0; i < n; i++) {
            int yy = y0 + i * dong - o.hangCuon;
            if (yy < y0 - dong || yy > y0 + cao) {
                continue;
            }
            boolean toi = o.hangId[i] == o.toiId();
            if (toi || i % 2 == 0) {
                CtHinh.mo(g, x + 6, yy, w - 12, dong - 1, toi ? 0xA0704A16 : 0x50405060);
            }
            CtHinh.chu(g, String.valueOf(i + 1), x + 28, yy + 1, 1, i < 3 ? 3 : 1);
            CtHinh.chu(g, CtHinh.gon(o.hangTen[i], 0, w - 128 - CtHinh.rong(String.valueOf(o.hangA[i]), 0)), x + 38, yy + 1, 0, 0);
            CtHinh.chu(g, String.valueOf(o.hangA[i]), x + w - 82, yy + 1, 1, 3);
            CtHinh.chu(g, String.valueOf(o.hangB[i]), x + w - 18, yy + 1, 1, 0);
        }
        g.setClip(0, 0, b.w, b.h);
        if (n == 0) {
            CtHinh.chu(g, o.hangCo ? "Chưa có ai" : "Đang tải...", x + w / 2, y0 + 20, 2, 0);
        }
        CtHinh.chu(g, "Bạn: " + (o.tk[4] > 0 ? "hạng " + o.tk[4] + ", " : "") + o.tk[1] + " lần Top 1, " + o.tk[2] + " hạ gục", x + w / 2, y + h - 21, 2, 2);
    }
}
