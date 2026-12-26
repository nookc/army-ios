import javax.microedition.lcdui.Graphics;
import javax.microedition.lcdui.Image;

/**
 * Ban "Avatar 250 HD": 1 vat trang tri / cho chup anh do app tu them vao ban do (xem HdTrangTri). La 1 "vat the ban do"
 * (cc) nam trong danh sach ir.l nen game tu sap theo chieu sau: nguoi dung truoc vat thi che vat, dung sau thi bi vat che.
 * Ma anh f = 30000 (khong co anh nao cua game mang ma nay; cac cho game xet cc.f chi tim ma am / ma < 800).
 */
final class HdVat extends cc {
    Image im, im2;  // im2 != null: 2 khung doi nhau (lua nen)
    int lac;        // so dom lap lanh ve them tren vat
    boolean khongBong;
    int den;        // nguon sang ban dem: 0 khong, 1 cot den cao, 2 den nho / nen sat dat, 3 den treo cao vua

    /** vat PHANG nam sat dat (mang tuyet, la rung): xep chieu sau theo MEP TREN cua anh -> ai dung tren no cung duoc ve de len */
    boolean phang;
    int veY;        // y ve (diem chan); vat phang: ax = veY - cao anh
    int lay;        // app 74: dua theo gio (may ve HD): 0 dung yen, 4 cay / chum bong, 5 day giang 2 cot, 6 mon treo

    HdVat(int x, int y, Image im, int lac, boolean phang) {
        this(x, phang && im != null ? y - im.getHeight() / (js.ay <= 0 ? 1 : js.ay) : y, im, lac);
        this.phang = phang;
        this.veY = y;
        if (phang) {
            this.khongBong = true;
        }
    }

    HdVat(int x, int y, Image im, int lac) {
        super(30000, x, y, im == null ? 0 : im.getWidth());
        this.veY = y;
        this.im = im;
        this.lac = lac;
        this.aA = (short) (im == null ? 0 : im.getHeight());
    }

    public void a(Graphics g) {
        try {
            if (im == null) {
                return;
            }
            int s = js.ay <= 0 ? 1 : js.ay;
            int x = aw * s, y = veY * s, w = im.getWidth();
            int cx = Cam.x();
            if (x + w / 2 < cx || x - w / 2 > cx + main.a.m) {
                return;
            }
            // ban 36: vat tu ve da co san mau / tuyet cua no -> ve o che do "vat the dong" (0x4850): may ve KHONG nhuom / phu tuyet theo
            // chu de (che do vat the tinh 0x4853 bien moi mau xanh la thanh tuyet: cay thong, khan nguoi tuyet...). Doi che do thi mat
            // duong chan (bong do) -> bao lai.
            g.setStrokeStyle(0x4850);
            if (khongBong || HdUi.bongTat) {
                g.setStrokeStyle(0x4854);       // la rung, mang nhen...: nam sat dat / treo cao -> khong do bong
            } else {
                g.setStrokeStyle(0x4A000000 | ((veY * s) & 0xFFFF));
            }
            long now = System.currentTimeMillis();
            Image ve = im2 != null && ((now / 260 + aw) & 1) == 1 ? im2 : im;
            if (lay != 0) {
                g.setStrokeStyle(0x4880 + lay);
            }
            g.drawImage(ve, x, y, Graphics.BOTTOM | Graphics.HCENTER);
            if (lay != 0) {
                g.setStrokeStyle(0x4880);
            }
            if (den != 0 && ir.j == 1) {
                HdUi.den(g, den, x, y);
            }
            if (lac > 0) {
                Image sao = HdTrangTri.sao();
                if (sao != null) {
                    int h = im.getHeight();
                    for (int i = 0; i < lac; i++) {
                        // moi dom doi cho sau ~0,5 giay, sang / tat lech pha nhau
                        int nhip = (int) ((now + i * 173) / 520);
                        int r = (nhip * 7919 + i * 104729 + aw * 31) & 0x7FFFFFFF;
                        if ((r & 3) == 0) {
                            continue;
                        }
                        int py = 4 + (r >> 4) % (h > 12 ? h - 10 : 2);
                        int nua = w / 2 * (py + h / 6) / (h + h / 6);       // hinh non: tren hep duoi rong (cay) - cung hop voi vat khac
                        if (nua < 3) {
                            nua = 3;
                        }
                        int px = (r >> 12) % (2 * nua) - nua;
                        g.drawImage(sao, x + px, y - h + py, Graphics.VCENTER | Graphics.HCENTER);
                    }
                }
            }
        } catch (Throwable e) {
        }
    }
}
