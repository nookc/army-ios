import javax.microedition.lcdui.Graphics;

/**
 * Ban native (j2c): ban phim dien thoai thay ban phim T9 cua game + d-pad cam ung muot hon.
 * Duoc goi tu cac lop client da va bang PatchNative (main.a, b).
 */
public final class KbHook {
    /** dang xin ban phim he thong (game o che do go chu) */
    static boolean shown;
    /** luc mo ban phim dang o o chat (im.c) -> chat dong thi tu tat ban phim + ban phim ao */
    static boolean chat;
    /** phim dang giu tren ban phim ao (0 = khong). Luu rieng vi game TAO LAI ban phim ao (main.a.z = new b())
     *  moi lan doi khu vuc / man hinh: giu nut di chuyen di vao cua -> ban phim moi co v = -1 -> lan tha bi mat,
     *  main.a.d[] van "dang giu" -> sang khu moi nhan vat tu chay thang mot huong (vd ve nong trai chay thang len cay). */
    static int held;
    /** ban 26 - di cheo: phim huong thu hai ngon chinh dang giu (vung cheo cua DiCheo), 0 = khong */
    static int held2;
    /** ban 26 - ngon tay thu hai tren ban phim ao (app gui bang ma phim rieng, xem ngon2): 2 phim no dang giu + ma luc nhan */
    static int n2a, n2b;

    /**
     * ma phim app gui cho ngon thu hai: -(NGON2 + (y << 12 | x)), toa do theo man game nhu su kien cham. Ban 69: ngon thu hai KEO =
     * -(2 * NGON2 + (y << 12 | x)), chi co luot nhan (keyPressed), khong co luot nha di kem.
     */
    static final int NGON2 = 1 << 24;

    static boolean giu(int k) {
        return k != 0 && (k == held || k == held2 || k == n2a || k == n2b);
    }

    /**
     * Doi bo phim cua ngon chinh (ngon = 1) hoac ngon thu hai (ngon = 2) thanh (a, c) roi nhan / nha DUNG phan chenh lech:
     * phim ngon kia con giu thi khong nha, phim da duoc giu san thi khong nhan lai.
     */
    private static void dat(int ngon, int a, int c) {
        int o1 = ngon == 1 ? held : n2a, o2 = ngon == 1 ? held2 : n2b;
        if (o1 == a && o2 == c) {
            return;
        }
        boolean coA = giu(a), coC = giu(c);
        if (ngon == 1) {
            held = a;
            held2 = c;
        } else {
            n2a = a;
            n2b = c;
        }
        if (o1 != 0 && !giu(o1)) {
            main.a.a.keyReleased(o1);
        }
        if (o2 != 0 && o2 != o1 && !giu(o2)) {
            main.a.a.keyReleased(o2);
        }
        if (a != 0 && !coA) {
            main.a.a.keyPressed(a);
        }
        if (c != 0 && c != a && !coC) {
            main.a.a.keyPressed(c);
        }
    }

    /**
     * Dau main.a.keyPressed / keyReleased: ma phim cua NGON THU HAI (app gui khi co them mot ngon cham man hinh trong luc ngon
     * dau con giu). Ngon thu hai chi co tac dung tren ban phim ao o che do mui ten: giu them mot phim (len + trai = di cheo,
     * hoac vua di vua bam OK). Tra ve true = da xu ly, game khong xem ma nay la phim that.
     */
    public static boolean ngon2(int n, boolean nhan) {
        if (n > -NGON2) {
            return false;
        }
        try {
            if (!nhan && !(main.a.r instanceof KhungBan)) {
                dat(2, 0, 0);
                return true;
            }
            int m = -n - NGON2;
            boolean keo = m >= NGON2;
            int x = m & 0xFFF, y = (m >> 12) & 0xFFF;
            int s = j2n.Ui.scaleFor(main.a.a);       // cung he so voi su kien cham (Ui: x * s + s / 2)
            if (s > 1) {
                x = x * s + (s >> 1);
                y = y * s + (s >> 1);
            }
            if (main.a.r instanceof KhungBan && KhungBan.ngonHai(keo ? 1 : nhan ? 0 : 2, x, y)) {
                return true;            // ban 67: Dua Xe - ngon thu hai (nitro / nhay, ban 69: ca can tron) trong luc ngon dau dang giu
            }
            if (keo) {                  // ban 69: ngon thu hai truot tren ban phim ao tu mui ten nay sang mui ten kia
                b p = main.a.z;
                if (isDir(n2a) && p != null && !p.a && p.u != null && p.f > 0 && p.g > 0 && p.l > 0 && inPad(p, x, y)) {
                    int z = DiCheo.vung(p, x, y), v = z < 0 ? -1 : z & 0xFF;
                    if (v >= 0 && v < p.u.length && isDir(p.u[v])) {
                        dat(2, p.u[v], DiCheo.phim2(p, z));
                    }
                }
                return true;
            }
            if (!nhan) {
                dat(2, 0, 0);
                return true;
            }
            b p = main.a.z;
            if (p == null || p.a || p.u == null || p.f <= 0 || p.g <= 0 || p.l <= 0 || !inPad(p, x, y)) {
                return true;
            }
            int z = DiCheo.vung(p, x, y);
            if (z < 0 || (z & 0xFF) == 2) {
                return true;            // o "ABC" khong danh cho ngon thu hai
            }
            if (KeyTap.diCheo < 1 && isDir(held) && DiCheo.laHuong(DiCheo.phim1(p, z))) {
                return true;            // ban 33: di cheo dang tat - ngon thu hai bam them mot phim huong thi bo qua (bam OK / F1 / F2 van duoc)
            }
            dat(2, DiCheo.phim1(p, z), DiCheo.phim2(p, z));
        } catch (Throwable e) {
        }
        return true;
    }

    static int cellOf(b p, int key) {
        if (p == null || p.u == null) {
            return -1;
        }
        for (int i = 0; i < p.u.length; i++) {
            if (i != 2 && p.u[i] == key) {
                return i;
            }
        }
        return -1;
    }

    static boolean isDir(int k) {
        return k == -1 || k == -2 || k == -3 || k == -4;
    }

    static boolean inPad(b p, int x, int y) {
        return x >= p.b && y >= p.c && x < p.b + p.d && y < p.c + p.e;
    }

    private static boolean dangBat;
    /** ban doc: lan go chu nay co go vao 1 o chu cua form (khong phai o chat) + luc gan nhat con thay o do */
    private static boolean coO;
    private static long coOLuc;

    /** kieu ban phim dang xin: 1 chu thuong, 2 mat khau (o dx.H == 2) */
    static int kieu;
    /** o chu dang go luc xin ban phim (doi o -> bao lai de ban phim dien thoai xoa bo dem go: Telex khong ghep chu
     *  cua o truoc vao o sau) */
    static Object oCu;

    /**
     * Lan 63 - app native chay do hoa "Thuong" (khong bat may ve net cao): go xong o chu (o nhap so luong, o chat...) ma game goc de nguyen
     * che do go chu -> ban phim dien thoai dung mai, hoac dong roi thi vung ban phim ao bi to den. Nay xu ly nhu ban doc net cao: het o
     * chu / gui chat xong thi tra ban phim ao ve mui ten va dong ban phim dien thoai.
     */
    private static int laThuong = -1;
    private static int laNat = -1;

    /**
     * Dang chay trong app native (co lop j2n.*)? Ban jar J2ME cung mang lop nay (cac moc nhan / truot / tha cua ban phim ao nam san
     * trong jar goc) nhung KHONG co j2n.*: truoc ban 26 vao che do go chu tren ban phim ao cua game la goi j2n.Disp -> loi thieu
     * lop, luong game dung. Nay ban J2ME de game tu xu ly ban phim T9 nhu game goc.
     */
    static boolean nat() {
        if (laNat < 0) {
            try {
                laNat = System.getProperty("j2n.app") != null ? 1 : 0;
            } catch (Throwable t) {
                laNat = 0;
            }
        }
        return laNat == 1;
    }

    static boolean thuong() {
        if (laThuong < 0) {
            try {
                laThuong = System.getProperty("j2n.app") != null && System.getProperty("j2n.hdk") == null ? 1 : 0;
            } catch (Throwable t) {
                laThuong = 0;
            }
        }
        return laThuong == 1;
    }

    static int kieuO(dx o) {
        return o != null && o.H == 2 ? 2 : 1;
    }

    /** dau b.a() moi khung khi co ban phim ao. true = bo qua xu ly goc (go chu: ban phim dien thoai lo) */
    public static boolean tick(b p) {
        if (!nat()) {
            return false;               // ban jar J2ME: ban phim T9 cua game goc
        }
        if (n2a != 0 && p.a) {
            dat(2, 0, 0);               // sang che do go chu: nha phim cua ngon thu hai
        }
        if (HdUi.dongChat) {
            // cham ra ngoai o chat (HdUi.chamNgoaiChat): dong o chat nhu nut "Dong" -> im.a() tat che do go chu, sync() tra
            // ban phim dien thoai. Lam o vong lap game (khong lam tren luong su kien cham).
            HdUi.dongChat = false;
            if (p.a) {
                try {
                    im.d().a();
                    if (dm.d && main.a.z != null && main.a.z.a) {       // im.a() chi tat khi may cam ung (jy.b)
                        dm.d = false;
                        dm.b().b[4] = 0;
                        main.a.a.b();
                    }
                } catch (Throwable e) {
                }
                return true;
            }
        }
        if (p.a && ((HdUi.phimMuon == 1 && HdUi.docPhim()) || thuong())) {
            // ban doc, ban phim ao dang bat: go xong 1 o chu cua form (cham ra ngoai o / form dong) ma game goc de nguyen che
            // do go chu -> tra ban phim ao ve mui ten (khong bat nguoi choi tu bam "abc")
            dx o1 = KeyTap.oDangGo();
            long nay = System.currentTimeMillis();
            if (o1 != null && (im.a == null || o1 != im.a.b)) {
                coO = true;
                coOLuc = nay;
            } else if (coO && !im.c && nay - coOLuc > 800) {
                coO = false;
                p.a = false;
            }
        }
        if (p.a) {
            dx o = KeyTap.oDangGo();
            int k = kieuO(o);
            if (!shown) {
                shown = true;
                chat = im.c;
                dx.m = true; // go thang ky tu (khong T9)
                kieu = k;
                oCu = o;
                j2n.Disp.wantKeyboard(k, HdUi.vungPhim(o));   // 1 / 2: nen tang coi khac 0 la hien, 2 = o mat khau
            } else if (o != null && (o != oCu || k != kieu)) {
                // sang o chu khac (vd tai khoan -> mat khau): bao lai. Khung nao chua thay o nao (o == null) thi bo qua,
                // khong lam ban phim xoa bo dem giua chung (Telex dang ghep dau)
                kieu = k;
                oCu = o;
                j2n.Disp.wantKeyboard(k, HdUi.vungPhim(o));
            } else if (chat && !im.c) {
                // da gui / dong o chat: tat che do go chu nhu khi bam lai bong chat (ban phim ao + ban phim dien thoai)
                chat = false;
                if ((HdUi.phimMuon == 1 && HdUi.docPhim()) || thuong()) {
                    // ban doc, ban phim ao dang bat: chi tra ve mui ten (khong tat roi bat lai -> man choi khong bi xep lai)
                    p.a = false;
                    shown = false;
                    oCu = null;
                    j2n.Disp.wantKeyboard(0, 0);
                    return false;
                }
                dm.d = false;
                dm.b().b[4] = 0;
                main.a.a.b(); // -> sync() tat ban phim dien thoai
                return true;
            }
            // Bam bong chat roi moi go: luc bat ban phim o chat chua mo (im.c chi bat khi da co chu) -> truoc day "chat"
            // ghi false mai, gui xong ban phim van mo (tester: "chat xong ban phim khong tat"). Nay o chat mo luc nao
            // trong lan go nay cung nho, gui / dong o chat la tat ban phim.
            if (im.c) {
                chat = true;
            }
            return true;
        }
        coO = false;
        if (HdUi.phimMuon < 0 && HdUi.docPhim()) {
            HdUi.phimMuon = 1;           // ban phim ao dang hien o mui ten (bat tu lan choi truoc / khu cau ca tu bat): giu bat
        }
        if (shown) {
            shown = false;
            oCu = null;
            j2n.Disp.wantKeyboard(0, 0);
        }
        return false;
    }

    /** dau b.a(Graphics): o che do go chu khong ve ban phim T9 (to den vung do, nam duoi ban phim dien thoai) */
    public static boolean paint(b p, Graphics g) {
        if (!p.a && XeBan.vePhimAo(p, g)) {
            return true;                // ban 69: dang dua xe - ban phim ao ve mui ten to, NHAY, NITRO len dung o
        }
        if (!p.a || !nat()) {
            return false;
        }
        int tx = g.getTranslateX(), ty = g.getTranslateY();
        g.translate(-tx, -ty);
        int cx = g.getClipX(), cy = g.getClipY(), cw = g.getClipWidth(), ch = g.getClipHeight();
        g.setClip(0, 0, p.b + p.d + 8, p.c + p.e + 8);
        g.setColor(0);
        g.fillRect(0, main.a.n, p.b + p.d + 8, p.c + p.e + 8 - main.a.n);
        g.setClip(cx, cy, cw, ch);
        g.translate(tx, ty);
        return true;
    }

    /** cuoi main.a.b() (tao / xoa ban phim ao): het che do go chu thi tat ban phim dien thoai */
    public static void sync() {
        b p = main.a.z;
        if (held != 0 && p != null && !p.a && p.v < 0) {
            p.v = cellOf(p, held); // ban phim ao vua tao lai: van biet ngon tay dang giu o nao
        }
        if (!nat()) {
            return;
        }
        if (shown && (p == null || !p.a)) {
            shown = false;
            chat = false;
            oCu = null;
            j2n.Disp.wantKeyboard(0, 0);
        }
        HdUi.xepM = main.a.m;
        HdUi.xepN = main.a.n;
        if (HdUi.phimMuon == 1 && !dm.d && !DauTruong.anPhim && !dangBat && HdUi.docPhim()) {
            // ban doc net cao: nguoi choi dang de ban phim ao BAT ma game vua tu tat no (gui / dong chat, bam bong chat...) ->
            // bat lai ngay o che do mui ten. Ban phim ao chi tat han khi nguoi choi bam nut ban phim ao.
            dangBat = true;
            try {
                dm.d = true;
                dm.b().b[4] = 1;
                main.a.a.b();
            } catch (Throwable e) {
            }
            dangBat = false;
        }
    }

    /** ba.b() (hieu ung thoi tiet / hat): xoa phan tu 0 cua danh sach da rong -> truoc day nem loi MOI KHUNG
     *  (vong lap game bo do ca khung, in log lien tuc = giat). Rong thi bo qua, game tu tat hieu ung o dong sau. */
    public static void removeAt(java.util.Vector v, int i) {
        if (v != null && i >= 0 && i < v.size()) {
            v.removeElementAt(i);
        }
    }

    /** sau main.a.pointerDragged: truot ngon tren d-pad sang o huong khac -> doi huong ngay */
    public static void drag() {
        b p = main.a.z;
        if (held == 0 || !isDir(held) || p == null || p.a || p.u == null || p.f <= 0 || p.g <= 0 || p.l <= 0) {
            return;
        }
        if (!inPad(p, main.a.h, main.a.i)) {
            return;
        }
        int z = DiCheo.vung(p, main.a.h, main.a.i);
        int nv = z < 0 ? -1 : z & 0xFF;
        if (nv < 0 || nv >= p.u.length || !isDir(p.u[nv])) {
            return;
        }
        // ban 26: truot vao vung cheo (sat canh / goc chung voi o mui ten vuong goc) thi giu ca hai phim
        p.v = nv;
        dat(1, p.u[nv], DiCheo.phim2(p, z));
    }

    /** sau main.a.pointerPressed: nhan vao o d-pad -> nhan phim NGAY tren luong su kien.
     *  Truoc day ban phim ao chi xu ly co nhan/tha (main.a.e / f) 1 lan moi khung o dau vong lap; cham toi giua khung thi
     *  man ban do xu ly truoc (coi la cham ban do de di toi) va xoa co -> phim khong duoc nhan/nha, nhan vat tu chay. */
    public static void press() {
        if (HdUi.nuotCham) {
            main.a.e = false;            // lan cham nay chi de dong o chat (HdUi.chamNgoaiChat)
            return;
        }
        b p = main.a.z;
        if (p == null || p.a || p.u == null || p.f <= 0 || p.g <= 0 || p.l <= 0) {
            return;
        }
        if (!inPad(p, main.a.h, main.a.i)) {
            return;
        }
        int v = (main.a.i - p.c) / p.g * p.l + (main.a.h - p.b) / p.f;
        if (v < 0 || v >= p.u.length || v == 2) { // o "ABC" (giu de doi kieu go): de game tu xu ly
            return;
        }
        // (phim cu con giu - lo mat lan tha - duoc dat() nha truoc)
        p.v = v;
        main.a.e = false; // lan nhan nay thuoc ve d-pad, man ban do khong duoc coi la cham de di
        int z = isDir(p.u[v]) ? DiCheo.vung(p, main.a.h, main.a.i) : -1;
        dat(1, p.u[v], z >= 0 && (z & 0xFF) == v ? DiCheo.phim2(p, z) : 0);     // ban 26: cham ngay vung cheo = 2 phim
    }

    /** sau main.a.pointerReleased: nhan bat dau trong d-pad -> nha phim NGAY (tha o dau cung dung lai) */
    public static void release() {
        if (HdUi.nuotCham) {
            HdUi.nuotCham = false;
            main.a.f = false;            // lan tha cua cu cham dong o chat: khong tinh la bam vao man choi
            return;
        }
        b p = main.a.z;
        if (held != 0) {
            // nha DUNG phim da nhan, ke ca khi ban phim ao da bi tao lai / an giua chung (doi khu vuc, mo hop thoai...)
            if (p != null) {
                p.v = -1;
            }
            main.a.f = false; // lan tha thuoc ve d-pad
            dat(1, 0, 0);     // nha ca phim cheo (phim ngon thu hai con giu thi de nguyen)
            return;
        }
        if (p == null || p.a || p.u == null) {
            return;
        }
        if (!inPad(p, main.a.j, main.a.k)) {
            return;
        }
        if (p.v >= 0 && p.v < p.u.length && p.v != 2) {
            int k = p.u[p.v];
            p.v = -1;
            main.a.f = false; // lan tha thuoc ve d-pad
            main.a.a.keyReleased(k);
            return;
        }
        if (p.v >= 0 && p.f > 0 && p.g > 0 && p.l > 0 && !inPad(p, main.a.h, main.a.i)) {
            // o ABC: dua diem tha ve o dang nhan de game xu ly nhu cu
            main.a.h = p.b + (p.v % p.l) * p.f + p.f / 2;
            main.a.i = p.c + (p.v / p.l) * p.g + p.g / 2;
        }
    }
}
