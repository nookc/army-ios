import java.io.DataInputStream;
import java.util.Hashtable;

/**
 * Ban 66 (quan tri 23/12: "ve lai may con nay cho no uyen chuyen va dep hon ... can thi build app moi mien sao oke la dc"): THU BAY MUOT.
 * Truoc day moi thu bay chi co 12 khung dung yen / vong 1,25 giay (104 ms / khung - giat) va yen dung im. May chu (lan 276+) gui qua kenh 119 muc
 * AnhRong.S_THU cho tung mon thu bay: vong dung 24 khung (1,5 giay) + do NHUN cua yen tung khung (diem anh HD, duong = xuong) -> nguoi cuoi nhap nho
 * theo thu ; vong bay 12 khung. Ma hinh >= 100000 la ma rong (AnhRong.hinh), con lai la ma 16 bit (fx.b).
 * Mon khong co trong bang / may chu cu: ThuMuot ve 48 khung nhu truoc.
 */
public final class ThuBay {
    private static final Hashtable bang = new Hashtable();          // Integer ma mon -> ThuBay
    /** 1 vong = VONG phan (ThuMuot giu pha cua tung nguoi theo don vi nay) */
    static final int VONG = 12000;

    private int[] dung, bay;
    private byte[] nhun, nhunBay;
    int msDung, msBay;
    private boolean duDung, duBay;
    private long xemDung, xemBay;
    /** ban 87: khung nao da co hinh (luc xem lan cuoi) - dang tai thi ve khung da co gan nhat */
    private boolean[] coDung, coBay;

    private ThuBay() {
    }

    static ThuBay cua(int maMon) {
        return bang.isEmpty() ? null : (ThuBay) bang.get(new Integer(maMon));
    }

    /** byte 1 = xoa bang cu, short n, n x (short ma mon, short ms vong dung, byte so khung dung, so x int ma hinh, so x byte nhun, short ms vong bay, byte so khung bay, so x int ma hinh, so x byte nhun) */
    static void tin(DataInputStream d) {
        try {
            if (d.readByte() != 0) {
                bang.clear();
            }
            int n = d.readShort();
            for (int i = 0; i < n; i++) {
                int id = d.readShort();
                ThuBay t = new ThuBay();
                t.msDung = d.readShort();
                t.dung = new int[d.readByte() & 0xFF];
                for (int k = 0; k < t.dung.length; k++) {
                    t.dung[k] = d.readInt();
                }
                t.nhun = new byte[t.dung.length];
                for (int k = 0; k < t.nhun.length; k++) {
                    t.nhun[k] = d.readByte();
                }
                t.msBay = d.readShort();
                t.bay = new int[d.readByte() & 0xFF];
                for (int k = 0; k < t.bay.length; k++) {
                    t.bay[k] = d.readInt();
                }
                t.nhunBay = new byte[t.bay.length];
                for (int k = 0; k < t.nhunBay.length; k++) {
                    t.nhunBay[k] = d.readByte();
                }
                if (t.dung.length > 0 && t.bay.length > 0 && t.msDung > 0 && t.msBay > 0) {
                    bang.put(new Integer(id), t);
                }
            }
        } catch (Throwable e) {
        }
    }

    /** da tai du moi khung cua vong nay chua (chua: xin tai, 0,4 giay xem lai 1 lan) */
    private boolean du(boolean di) {
        if (di ? duBay : duDung) {
            return true;
        }
        long nay = System.currentTimeMillis(), xem = di ? xemBay : xemDung;
        if (nay - xem < 400 && nay >= xem) {
            return false;
        }
        int[] ds = di ? bay : dung;
        boolean ok = true;
        boolean[] co = new boolean[ds.length];
        for (int i = 0; i < ds.length; i++) {
            co[i] = AnhRong.co(AnhRong.anhMa(ds[i]));
            if (!co[i]) {
                ok = false;                                     // van goi het cac khung de app xin tai ca loat
            }
        }
        if (di) {
            xemBay = nay;
            duBay = ok;
            coBay = co;
        } else {
            xemDung = nay;
            duDung = ok;
            coDung = co;
        }
        return ok;
    }

    /**
     * ma hinh cua khung o pha nay ; 0 = chua tai du (ThuMuot ve 4 anh goc trong luc cho). Vong can ve chua co (dang tai / vua bi don khoi bo nho)
     * ma vong kia da co: dung tam vong kia. Ban 87: ca 2 vong con dang tai thi ve khung DA CO gan nhat, tai toi dau cu dong toi do - truoc day phai du ca 24
     * khung moi hien, trong luc cho thi ve hinh goc kieu cu (to hon, khac han) roi moi nhay sang hinh that.
     */
    int hinh(boolean di, int pha) {
        for (int lan = 0; lan < 2; lan++) {
            boolean v = lan == 0 ? di : !di;
            if (lan == 0 ? !du(v) : !(v ? duBay : duDung)) {
                continue;
            }
            int[] ds = v ? bay : dung;
            int ma = ds[pha * ds.length / VONG];
            if (AnhRong.co(AnhRong.anhMa(ma))) {
                vuaDung = !v;
                khung = -1;
                return ma;
            }
            if (v) {                                            // khung bi don khoi bo nho: tai lai
                duBay = false;
                xemBay = 0;
            } else {
                duDung = false;
                xemDung = 0;
            }
        }
        for (int lan = 0; lan < 2; lan++) {
            boolean v = lan == 0 ? di : !di;
            int[] ds = v ? bay : dung;
            boolean[] co = v ? coBay : coDung;
            for (int k = 0, g = pha * ds.length / VONG; co != null && k < ds.length; k++) {
                int i = g - k < 0 ? g - k + ds.length : g - k;
                if (co[i]) {
                    if (AnhRong.co(AnhRong.anhMa(ds[i]))) {
                        vuaDung = !v;
                        khung = i;
                        return ds[i];
                    }
                    co[i] = false;
                }
            }
        }
        return 0;
    }

    private boolean vuaDung;
    private int khung = -1;             // ban 87: khung dang ve tam trong luc tai ; -1 = theo pha

    /** do nhun cua yen o pha nay (diem anh HD = nua don vi game, duong = xuong) ; goi sau hinh() */
    int nhun(int pha) {
        byte[] b = vuaDung ? nhun : nhunBay;
        return b[khung >= 0 && khung < b.length ? khung : pha * b.length / VONG];
    }
}
