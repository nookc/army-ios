import java.io.DataInputStream;
import javax.microedition.lcdui.Graphics;

/**
 * DUA XE (ban 67, lan 277) - ban 5 ghe, 10 ban = 10 truong dua (so ban = canh). Phong cho = vach xuat phat (DxCho), trong van = DxVe, het van = DxBuc.
 * Trang thai cuoc dua: DxDua (mo phong chay tren may, may chu chay lai). Lop nay lo goi tin, phim, cham, doi song.
 */
public final class XeBan extends KhungBan {
    private static final by NHAY = new by("Nh\u1ea3y", NUT_GIUA), NITRO = new by("Nitro", NUT_PHAI);

    /** cuoc dua dang chay / vua xong (null = phong cho) */
    private volatile DxDua dua;
    private DxBo bo;
    // ---- phim / cham
    static final int K_KHONG = 0, K_LEN = 1, K_XUONG = 2, K_NHAY = 3, K_NITRO = 4, K_KEO = 5, K_CAN = 6, K_PHIM = 7;
    /** ngon 1, ngon 2 (vi tri 1, 2) dang giu gi ; moi ngon tu nhich tu nha, ngon nao cham truoc cung duoc */
    final int[] vai = new int[3];
    private final int[] keoY = new int[3];
    private final boolean[] keoDau = new boolean[3];
    /** can tron man ngang / phim 4 huong man doc */
    final DxCan can = new DxCan();
    private boolean pLen, pXuong, pTrai, pPhai, pNhay, pNitro, cheMan;
    private long phimLuc;
    /** luc bam gan nhat cua tung nut (ve nut lun xuong) */
    final long[] bamLuc = new long[6];
    private long veVao;

    XeBan() {
        super(2);
    }

    DxBo boCuc() {
        boolean cho = dua == null || !kx.j && !kx.k;
        DxBo b = bo;
        if (b == null || !b.con() || b.cho != cho) {
            b = new DxBo(cho);
            bo = b;
        }
        return b;
    }

    DxDua cuoc() {
        return dua;
    }

    // ------------------------------------------------------------------ doi song

    void xoaVan() {
        dua = null;
        boNgon();
        pLen = pXuong = pTrai = pPhai = pNhay = pNitro = false;
    }

    public void a() {
        super.a();
        DxHinh.canh(kx.q);
    }

    private boolean giuHinh;

    /** roi ban: bo hinh khoi bo nho (bam "Tiep tuc" thi giu, choi van nua) */
    public void a_() {
        super.a_();
        if (!giuHinh) {
            DxHinh.dong();
        }
    }

    public void g() {
        giuHinh = true;
        try {
            super.g();
        } finally {
            giuHinh = false;
        }
    }

    public void e() {
        super.e();
        bo = null;
        if (kx.m != null && kx.m.size() >= kx.H && main.a.r == this) {
            f();
        }
    }

    /** cho dung cua nhan vat (bong chat, tien bay): phong cho = trong xe o vach xuat phat ; dang dua = theo xe (nhip) */
    public void f() {
        if (kx.m == null || kx.m.size() < kx.H) {
            return;
        }
        Cam.datNgang(0);
        Cam.datDoc(0);
        Cam.dich(-Cam.x(), 0);
        DxBo b = boCuc();
        for (int i = 0; i < kx.H; i++) {
            hn h = (hn) kx.m.elementAt(i);
            if (h == null || h.w == -1) {
                continue;
            }
            h.h = 0;
            h.b((byte) 0);
            h.f(h.H);
            h.K = h.t = 0;
            if (!kx.j) {
                h.a(DxCho.oX(b, i) - 34, DxCho.oY(b, i) - 10);
            }
        }
    }

    void batDau(DataInputStream d) throws Exception {
        DxDua x = new DxDua(d, mucCuoc, kx.q);
        x.baoNhan();
        dua = x;
        boolean hd = VeBan.hd();
        this.ad = hd ? null : NHAY;
        this.ae = hd ? null : NITRO;
        System.out.println("[DUAXE] bat dau: " + x.met + " m, hat " + x.hat + ", " + x.soXe + " xe");
    }

    void tin(int muc, DataInputStream d) throws Exception {
        DxDua x = dua;
        if (x == null || d.readUnsignedByte() != x.van) {
            return;
        }
        if (muc == 1) {
            x.trangThai(d);
        } else if (muc == 2) {
            x.veDich(d);
        } else if (muc == 3) {
            x.roiCuoc(d);
        }
    }

    void ketThuc(DataInputStream d) throws Exception {
        DxDua x = dua;
        boNgon();
        if (x != null) {
            x.ketQua(d);
            choBuc(x, false);
        }
    }

    /** tien bay + bong chat: dung cho dung tren buc / ben buc */
    private void choBuc(DxDua x, boolean vong) {
        DxBo b = boCuc();
        for (int i = 0; i < x.kqN; i++) {
            DxXe c = x.xe[x.kqGhe[i]];
            hn h = c == null ? null : kx.h(c.id);
            if (h != null) {
                int y = DxBuc.y(b, x, i);
                h.a(DxBuc.x(b, x, i) + (i == 0 ? 0 : (i & 1) == 1 ? -12 : 12), y);      // tach ngang them: so tien bay cua 3 bac dung sat nhau khong de len nhau
                if (vong && y < 0) {
                    h.O = null;                             // hang 4, 5 khong co cho dung (man 320x240): bong tien khong nguoi noi, dung hien o goc man (tien da co trong bang). Chi bo o vong lap game: luong ve khong dang doc
                }
            }
        }
    }

    public void n() {
        super.n();
        if (!kx.j && main.a.r == this) {
            f();
        }
    }

    /** ban phim mem giua / phai (phim OK, phim mem phai): da an ngay luc bam (xemPhim) thi bo qua lenh tre cua game goc */
    public void a(int n, int e) {
        if (n == NUT_GIUA || n == NUT_PHAI) {
            if (System.currentTimeMillis() - phimLuc > 450 && dangChoi()) {
                lai(n == NUT_GIUA ? K_NHAY : K_NITRO, true);
            }
            return;
        }
        super.a(n, e);
    }

    // ------------------------------------------------------------------ nhip

    void nhip() {
        DxDua x = dua;
        if (x == null) {
            return;
        }
        VeBan.dong(400);
        // luong mang doi van dung luc vong lap game dang dat nut phong cho -> nut "Bat dau" ket lai giua cuoc: moi nhip dat lai cho dung
        boolean kin = VeBan.hd() || main.a.A != null;                   // dang mo bang luat: "Dong" cua bang nam dung cho "Nitro", hai chu de len nhau
        by giua = kx.l ? kx.C : kin ? null : NHAY, phai = kx.l || kin ? null : NITRO;
        if (this.ad != giua || this.ae != phai) {
            this.ad = giua;
            this.ae = phai;
        }
        long nay = System.currentTimeMillis();
        capNhat(x, nay);
        x.nhipTim(nay);
        if (x.kqN == 0) {                                               // bong chat di theo xe
            DxBo b = boCuc();
            for (int i = 0; i < 5; i++) {
                hn h = x.xe[i] == null ? null : kx.h(x.xe[i].id);
                if (h != null) {
                    int px = (DxVe.px[i] >> 8) - 34, m = b.w - b.phai - 34, y = (DxVe.py[i] - DxVe.pz[i] >> 8) - 6;
                    int tr = b.trai + (y < 109 ? 106 : 34);             // xe o lan tren cung, man thap: bong chat ne sang phai nut MENU + chat o goc trai
                    h.a(px < tr ? tr : px > m ? m : px, y);
                }
            }
        } else {
            choBuc(x, true);
        }
    }

    /** quen het ngon tay dang giu (het van, mo menu, xoay may): khong gui lenh */
    private void boNgon() {
        vai[1] = vai[2] = 0;
        can.nha();
    }

    /** nut k dang bi giu, hoac vua cham xong (ve nut lun xuong) */
    boolean dangBam(int k, long nay) {
        return vai[1] == k || vai[2] == k || nay - bamLuc[k] < 130;
    }

    private int laiCu = -1;

    /** goi tu nhip() va tu luc ve: phim dang giu -> lenh ; dua xe toi luc nay */
    void capNhat(DxDua x, long nay) {
        int kieu = boCuc().lai;
        boolean doiKieu = kieu != laiCu;                                // xoay may / bat ban phim ao giua cuoc: can, phim cu khong con tren man
        laiCu = kieu;
        if (!dangChoi() || doiKieu) {
            if (vai[1] != 0 || vai[2] != 0 || can.giu || x.giuTay != 0 || x.gaTay != 0 || x.tayCan != 0 && x.tayCan != THA) {
                boNgon();
                pLen = pXuong = pTrai = pPhai = false;
                tha(x);
            }
            if (!dangChoi()) {
                pNhay = main.a.d[5];
                pNitro = phimNitro(x);
                cheMan = true;
                x.tien(nay);
                return;
            }
        }
        boolean l = main.a.d[2], xu = main.a.d[8], tr = main.a.d[4], ph = main.a.d[6], nh = main.a.d[5], ni = phimNitro(x);
        boolean l1 = main.a.a(2), x1 = main.a.a(8);                     // co "vua bam": phim bam roi nha gon trong 1 vong lap (may cham) van doi 1 lan
        if (cheMan) {
            cheMan = false;                                             // phim da dung cho menu / hop thoai
        } else if (l1 && !l && !pLen) {
            lai(K_LEN, false);
        } else if (x1 && !xu && !pXuong) {
            lai(K_XUONG, false);
        }
        if (l != pLen) {
            pLen = l;
            if (l) {
                lai(K_LEN, true);
            } else if (x.giuTay < 0) {
                lai(xu ? K_XUONG : K_KHONG, true);
            }
        }
        if (xu != pXuong) {
            pXuong = xu;
            if (xu) {
                lai(K_XUONG, true);
            } else if (x.giuTay > 0) {
                lai(l ? K_LEN : K_KHONG, true);
            }
        }
        if (tr != pTrai || ph != pPhai) {                               // 4 / 6 (< >): tut lai / nhich toi
            pTrai = tr;
            pPhai = ph;
            x.lai(tr == ph ? DxMoPhong.THOI : tr ? DxMoPhong.LUI : DxMoPhong.TIEN);
        }
        if (nh != pNhay) {
            pNhay = nh;
            if (nh) {
                phimLuc = nay;
                lai(K_NHAY, true);
            }
        }
        if (ni != pNitro) {
            pNitro = ni;
            if (ni) {
                phimLuc = nay;
                lai(K_NITRO, true);
            }
        }
        x.tien(nay);
    }

    /** nitro: phim mem phai (F2) ; may chu cu chua co tien / lui thi phim 6 cung la nitro nhu truoc */
    private static boolean phimNitro(DxDua x) {
        return main.a.d[13] || !x.moiLai && main.a.d[6];
    }

    /** ma cua can dang o giua */
    private static final int THA = DxMoPhong.CAN + 17 + 8;
    /** khung nay ban phim ao da ve theo kieu dua xe (KeyTap.nhan khoi ghi F1, F2, OK len) */
    static boolean daVePhim;

    /** khong con tay nao giu: xe chay thang, tu vao giua lan */
    private static void tha(DxDua x) {
        if (x.tayCan != 0) {
            x.can(THA);
        } else {
            if (x.giuTay != 0) {
                x.lai(DxMoPhong.NHA);
            }
            if (x.gaTay != 0) {
                x.lai(DxMoPhong.THOI);
            }
        }
    }

    /** nut -> lenh mo phong ; giu = true: nut huong duoc giu, false: vuot 1 lan */
    private void lai(int k, boolean giu) {
        DxDua x = dua;
        if (x == null) {
            return;
        }
        if (k > 0 && k < 6) {
            bamLuc[k] = System.currentTimeMillis();
        }
        switch (k) {
            case K_LEN:
                x.lai(giu ? DxMoPhong.GIU_LEN : DxMoPhong.LEN);
                break;
            case K_XUONG:
                x.lai(giu ? DxMoPhong.GIU_XUONG : DxMoPhong.XUONG);
                break;
            case K_NHAY:
                x.lai(DxMoPhong.NHAY);
                break;
            case K_NITRO:
                x.lai(DxMoPhong.NITRO);
                break;
            default:
                x.lai(DxMoPhong.NHA);
        }
    }

    void dieuKhien() {
    }

    // ------------------------------------------------------------------ cham (luong su kien, ngay lap tuc)

    /** cho nay la gi: nut gan nhat trong tam ; con lai theo cach lai (DxBo.lai) */
    private int vung(DxBo b, int x, int y) {
        if (!b.cham) {
            return K_KHONG;
        }
        if (b.lai == DxBo.L_NHO) {
            if (trong(x, y, b.nLenX, b.nLenY, b.nMuiTen, 5)) {
                return K_LEN;
            }
            if (trong(x, y, b.nXuongX, b.nXuongY, b.nMuiTen, 5)) {
                return K_XUONG;
            }
        }
        int dn = xa(x, y, b.nNhayX, b.nNhayY, b.nTron), di = xa(x, y, b.nNitroX, b.nNitroY, b.nTron), r = b.nTron / 2 + (b.lai >= DxBo.L_CAN ? 12 : 16);
        if (dn <= di && dn < r * r) {
            return K_NHAY;
        }
        if (di < r * r) {
            return K_NITRO;
        }
        if (b.lai == DxBo.L_CAN) {                                      // nua trai: dat ngon o dau can hien o do ; nua phai ngoai nut: nhay
            return x < b.w / 2 ? K_CAN : K_NHAY;
        }
        if (b.lai == DxBo.L_DOC && y >= b.duoi + 6) {                   // duoi mat duong: cum phim ben trai, ben phai nut nao gan hon
            return x < b.pX + 3 * b.pC / 2 + 8 ? K_PHIM : dn <= di ? K_NHAY : K_NITRO;
        }
        return x < b.w / 2 ? K_KEO : K_NHAY;
    }

    private static boolean trong(int px, int py, int x, int y, int c, int le) {
        return px >= x - le && px < x + c + le && py >= y - le && py < y + c + le;
    }

    private static int xa(int px, int py, int x, int y, int c) {
        int dx = px - x - c / 2, dy = py - y - c / 2;
        return dx * dx + dy * dy;
    }

    boolean cham1(int loai, int x, int y) {
        return cham(1, loai, x, y);
    }

    /** ngon thu hai (app): 0 nhan, 1 keo, 2 nha */
    boolean cham2(int loai, int x, int y) {
        return cham(2, loai, x, y);
    }

    private boolean cham(int f, int loai, int x, int y) {
        DxDua d = dua;
        if (d == null || !dangChoi() || !kx.j || kx.l || d.kqN > 0) {
            if (loai == 2) {
                vai[f] = 0;
            }
            return false;
        }
        DxBo b = boCuc();
        if (loai == 0) {
            if (vai[f] != 0) {
                nha(d, f);                                              // lo mat lan nha truoc
            }
            if (x < (b.doc && b.hd ? 128 : 110) && y < 50 || main.a.z != null && (main.a.G ? x >= main.a.m : y >= main.a.n)) {
                return false;                                           // goc MENU, chat, ban phim ao ; o cua ban phim ao cua game
            }
            if (!b.hd && y >= b.h) {                                    // thanh phim mem: giua = nhay, phai = nitro, trai = menu
                int k = x < b.w / 3 ? 0 : x < b.w * 2 / 3 ? K_NHAY : K_NITRO;
                if (k == 0) {
                    return false;
                }
                vai[f] = k;
                lai(k, true);
                return true;
            }
            int k = vung(b, x, y);
            if (k == K_KHONG) {
                return false;
            }
            if ((k == K_CAN || k == K_PHIM) && can.giu) {               // ngon kia dang giu can: ngon nay cham nua trai khong tinh
                return true;
            }
            vai[f] = k;
            if (k == K_KEO) {
                keoY[f] = y;
                keoDau[f] = true;
            } else if (k == K_CAN) {
                can.dat(b, x, y);
                d.can(can.ma());
            } else if (k == K_PHIM) {
                can.datPhim(b, x, y);
                phim(d, 0, 0);
            } else {
                lai(k, true);
            }
            return true;
        }
        int k = vai[f];
        if (k == 0) {
            return false;
        }
        if (loai == 2) {
            nha(d, f);
            return true;
        }
        if (k == K_CAN) {
            can.keo(x, y);
            d.can(can.ma());
        } else if (k == K_PHIM) {
            int y0 = can.y, g0 = can.g;
            can.keo(x, y);
            phim(d, y0, g0);
        } else if (k == K_KEO) {
            int nac = keoDau[f] ? 11 : 22;
            while (y - keoY[f] >= nac) {
                lai(K_XUONG, false);
                keoY[f] += nac;
                keoDau[f] = false;
                nac = 22;
            }
            while (keoY[f] - y >= nac) {
                lai(K_LEN, false);
                keoY[f] -= nac;
                keoDau[f] = false;
                nac = 22;
            }
        } else if (k == K_LEN || k == K_XUONG) {                        // truot tu mui ten nay sang mui ten kia
            int m = trong(x, y, b.nLenX, b.nLenY, b.nMuiTen, 2) ? K_LEN : trong(x, y, b.nXuongX, b.nXuongY, b.nMuiTen, 2) ? K_XUONG : k;
            if (m != k) {
                vai[f] = m;
                lai(m, true);
            }
        }
        return true;
    }

    /** phim 4 huong doi tu (y0, g0) sang (can.y, can.g): cham vao phim len / xuong la doi lan ngay, giu thi di tiep */
    private void phim(DxDua d, int y0, int g0) {
        if (can.y != y0) {
            d.lai(can.y < 0 ? DxMoPhong.GIU_LEN : can.y > 0 ? DxMoPhong.GIU_XUONG : DxMoPhong.NHA);
        }
        if (can.g != g0) {
            d.lai(DxMoPhong.THOI + can.g);
        }
    }

    private void nha(DxDua d, int f) {
        int k = vai[f], kia = vai[3 - f];
        vai[f] = 0;
        if (k == K_CAN) {
            can.nha();
            d.can(THA);
        } else if (k == K_PHIM) {
            int y0 = can.y, g0 = can.g;
            can.nha();
            phim(d, y0, g0);
        } else if (k == K_LEN || k == K_XUONG) {
            lai(kia == K_LEN || kia == K_XUONG ? kia : K_KHONG, true);
        }
    }

    // ------------------------------------------------------------------ ve

    public void b(Graphics g) {
        main.a.c(g);
        g.setClip(0, 0, main.a.m, main.a.q);
        DxBo b = boCuc();
        long nay = System.currentTimeMillis();
        DxKieu.truoc();
        DxDua x = dua;
        if (x == null || !kx.j && !kx.k) {
            DxCho.ve(g, b, this, nay);
        } else {
            if (main.a.r == this) {
                capNhat(x, nay);
            }
            DxVe.ve(g, b, x, this, nay);
        }
        main.a.c(g);
        kx.d(g);
        main.a.c(g);
    }

    /**
     * KbHook.paint (dau b.a(Graphics)): dang dua ma nguoi choi mo ban phim ao cua game thi ve lai cac o cho dung viec: 4 mui ten to, NHAY (o OK), NITRO (o F2).
     * Cho cham, phim gui di y nguyen. true = da ve, bo qua cach ve goc.
     */
    static boolean vePhimAo(b p, Graphics g) {
        daVePhim = false;
        try {
            if (!(main.a.r instanceof XeBan) || !dangChoi() || p.u == null || p.f < 50 || p.g < 50 || p.l <= 0) {
                return false;
            }
            XeBan x = (XeBan) main.a.r;
            DxDua d = x.dua;
            if (d == null || d.toi == null || d.kqN > 0 || DxHinh.phim == null || DxHinh.chieu == null) {
                return false;
            }
            int tx = g.getTranslateX(), ty = g.getTranslateY(), cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
            g.translate(-tx, -ty);
            int y = main.a.G || main.a.n > p.c ? p.c : main.a.n;        // ca khe ho giua thanh phim mem va ban phim
            int xt = main.a.G && main.a.m < p.b ? main.a.m : p.b;
            g.setClip(xt, y, p.b + p.d + 1 - xt, p.c + p.e + 1 - y);
            g.setColor(0x101D38);
            g.fillRect(xt, y, p.b + p.d + 1 - xt, p.c + p.e + 1 - y);
            long nay = System.currentTimeMillis();
            for (int i = 0; i < p.u.length; i++) {
                int k = p.u[i], x0 = p.b + i % p.l * p.f, y0 = p.c + i / p.l * p.g, xm = x0 + p.f / 2, ym = y0 + p.g / 2;
                boolean bam = i == 2 ? p.v == 2 : KbHook.giu(k);
                g.setColor(bam ? 0x24457F : 0x182A4E);
                g.fillRect(x0 + 1, y0 + 1, p.f - 2, p.g - 2);
                if (i == 2 || k == -6) {
                    main.a.L.a(g, i == 2 ? "CHAT" : "MENU", xm, ym - 8, 2);
                } else if (k <= -1 && k >= -4) {
                    DxCan.vePhim(g, -1 - k, xm, ym, bam);
                } else {
                    DxHud.chieu(g, xm, ym, k == -7, bam, k == -7 ? d.toi.mp : null, nay);
                }
            }
            g.translate(tx, ty);
            g.setClip(cx, cy, cw, ch);
            return daVePhim = true;
        } catch (Throwable e) {
            return false;
        }
    }

    /** ve nen goc cua kx voi vung cat = 0 (DxMuc nghe muc cuoc) */
    void nenGoc(Graphics g) {
        main.a.c(g);
        g.setClip(0, 0, 0, 0);
        g.clipRect(0, 0, 0, 0);
        super.b(g);
    }

    void veBan(Graphics g) {
    }

    void veVan(Graphics g) {
    }
}
