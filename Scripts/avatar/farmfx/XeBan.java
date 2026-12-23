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
    static final int K_KHONG = 0, K_LEN = 1, K_XUONG = 2, K_NHAY = 3, K_NITRO = 4, K_KEO = 5;
    /** ngon 1, ngon 2 dang giu gi */
    int ngon1, ngon2;
    private int keoY;
    private boolean keoDau;
    private boolean pLen, pXuong, pNhay, pNitro, cheMan;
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
        ngon1 = ngon2 = 0;
        pLen = pXuong = pNhay = pNitro = false;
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
        ngon1 = ngon2 = 0;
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

    /** goi tu nhip() va tu luc ve: phim dang giu -> lenh ; dua xe toi luc nay */
    void capNhat(DxDua x, long nay) {
        if (!dangChoi()) {
            if (ngon1 != 0 || ngon2 != 0 || x.giuTay != 0) {
                ngon1 = ngon2 = 0;
                pLen = pXuong = false;
                if (x.giuTay != 0) {
                    x.lai(DxMoPhong.NHA);
                }
            }
            pNhay = main.a.d[5];
            pNitro = main.a.d[6] || main.a.d[13];
            cheMan = true;
            x.tien(nay);
            return;
        }
        boolean l = main.a.d[2], xu = main.a.d[8], nh = main.a.d[5], ni = main.a.d[6] || main.a.d[13];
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

    /** vung cua ngon tay: nut gan nhat trong tam ; nua trai = keo len / xuong ; nua phai ngoai nut = nhay */
    private int vung(DxBo b, int x, int y) {
        if (!b.cham) {
            return K_KHONG;
        }
        if (trong(x, y, b.nLenX, b.nLenY, b.nMuiTen, 5)) {
            return K_LEN;
        }
        if (trong(x, y, b.nXuongX, b.nXuongY, b.nMuiTen, 5)) {
            return K_XUONG;
        }
        int dn = xa(x, y, b.nNhayX, b.nNhayY, b.nTron), di = xa(x, y, b.nNitroX, b.nNitroY, b.nTron), r = b.nTron / 2 + 16;
        if (dn <= di && dn < r * r) {
            return K_NHAY;
        }
        if (di < r * r) {
            return K_NITRO;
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
        DxDua d = dua;
        if (d == null || !dangChoi() || !kx.j || kx.l || d.kqN > 0) {
            if (loai == 2) {
                ngon1 = 0;
            }
            return false;
        }
        DxBo b = boCuc();
        if (loai == 0) {
            if (x < 110 && y < 50 || main.a.z != null && (main.a.G ? x >= main.a.m : y >= main.a.n)) {
                return false;
            }
            if (!b.hd && y >= b.h) {                                    // thanh phim mem: giua = nhay, phai = nitro, trai = menu
                int k = x < b.w / 3 ? 0 : x < b.w * 2 / 3 ? K_NHAY : K_NITRO;
                if (k == 0) {
                    return false;
                }
                ngon1 = k;
                lai(k, true);
                return true;
            }
            int k = vung(b, x, y);
            if (k == K_KHONG) {
                return false;
            }
            ngon1 = k;
            if (k == K_KEO) {
                keoY = y;
                keoDau = true;
            } else {
                lai(k, true);
            }
            return true;
        }
        if (ngon1 == 0) {
            return false;
        }
        if (loai == 1) {
            if (ngon1 == K_KEO) {
                int nac = keoDau ? 11 : 22;
                while (y - keoY >= nac) {
                    lai(K_XUONG, false);
                    keoY += nac;
                    keoDau = false;
                    nac = 22;
                }
                while (keoY - y >= nac) {
                    lai(K_LEN, false);
                    keoY -= nac;
                    keoDau = false;
                    nac = 22;
                }
            } else if (ngon1 == K_LEN || ngon1 == K_XUONG) {            // truot tu mui ten nay sang mui ten kia
                int k = trong(x, y, b.nLenX, b.nLenY, b.nMuiTen, 2) ? K_LEN : trong(x, y, b.nXuongX, b.nXuongY, b.nMuiTen, 2) ? K_XUONG : ngon1;
                if (k != ngon1) {
                    ngon1 = k;
                    lai(k, true);
                }
            }
            return true;
        }
        int k = ngon1;
        ngon1 = 0;
        if (k == K_LEN || k == K_XUONG) {
            thaHuong(ngon2);
        }
        return true;
    }

    private void thaHuong(int ngonKia) {
        if (ngonKia == K_LEN || ngonKia == K_XUONG) {
            lai(ngonKia, true);
        } else {
            lai(K_KHONG, true);
        }
    }

    boolean cham2(int x, int y, boolean nhan) {
        DxDua d = dua;
        if (!nhan) {
            int k = ngon2;
            ngon2 = 0;
            if (k == K_LEN || k == K_XUONG) {
                thaHuong(ngon1);
            }
            return k != 0;
        }
        if (d == null || !dangChoi() || !kx.j || kx.l || d.kqN > 0 || x < 110 && y < 50) {
            return false;
        }
        DxBo b = boCuc();
        int k = !b.hd && y >= b.h ? x < b.w / 3 ? 0 : x < b.w * 2 / 3 ? K_NHAY : K_NITRO : vung(b, x, y);
        if (k == K_KHONG || main.a.z != null && y >= main.a.n) {
            return false;
        }
        if (k == K_KEO) {                                               // ngon 2 khong bao keo: cham nua trai = len / xuong theo cho cham so voi xe
            k = y < b.tren + 55 ? K_LEN : K_XUONG;
        }
        ngon2 = k;
        lai(k, true);
        return true;
    }

    // ------------------------------------------------------------------ ve

    public void b(Graphics g) {
        main.a.c(g);
        g.setClip(0, 0, main.a.m, main.a.q);
        DxBo b = boCuc();
        long nay = System.currentTimeMillis();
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
