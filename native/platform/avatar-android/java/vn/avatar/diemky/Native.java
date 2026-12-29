package vn.avatar.diemky;

import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.net.Uri;
import android.os.Vibrator;

/** Cau noi JNI: Java -> runtime C (libavatar.so: client Avatar dich san sang ma may) va C -> Java (goi tu luong game) */
final class Native {
    static {
        System.loadLibrary("avatar");
    }

    private Native() {
    }

    // ma su kien (platform.h)
    static final int KEY_PRESS = 1;
    static final int KEY_RELEASE = 2;
    static final int POINTER_PRESS = 3;
    static final int POINTER_DRAG = 4;
    static final int POINTER_RELEASE = 5;
    static final int GC = 13;
    /** ban 69: ngon tay thu hai keo, a = -((2 << 24) + (y << 12 | x)) */
    static final int POINTER2_DRAG = 14;

    /** ban 78: ma rieng cua may (ANDROID_ID): kho hinh tai ve ma hoa gan voi may nay ; goi truoc start */
    static native void datMay(String ma);

    static native boolean start(Object assets, String dataDir, int w, int h);

    static native void post(int type, int a, int b);

    static native void textDone(boolean ok, String text);

    static native int copyFrame(Bitmap bmp, int last);

    static native int frames();

    /** v8h-31: 1 nhip quet man hinh (Choreographer frameTimeNanos) */
    static native void vsync(long frameTimeNanos);

    static native String gcStats();

    /** kich thuoc khung moi nhat: (rong << 16) | cao, 0 = chua co (ban ban ca ve gap doi -> khung lon hon) */
    static native int frameSize();

    /** may chu thay cho 127.0.0.1 cua client: "host" hoac "host:cong" */
    static native void setServer(String spec);

    /** dia chi may chu ma hoa trong APK (assets/server.dat): giai ma + kiem tra o ma may, true = hop le */
    static native boolean setServerEnc(byte[] d);

    /** Canvas ve phong to (ten lop cach nhau dau phay, so lan) - goi truoc start */
    static native void setHd(String names, int scale);

    /** Avatar 250 HD: may ve net cao, k = 2..4 diem anh that cho 1 diem game (0 = tat) - goi truoc start */
    static native void setHdK(int k);

    /** Avatar 250 HD: xin bo anh x2 cua may chu - goi truoc start */
    static native void setHdAnh(boolean on);

    /** Avatar 250 HD: han muc bo nho kho anh net cao (MB) - goi truoc start */
    static native void setHdKho(int mb);

    /** Avatar 250 HD: le an toan cua man hinh (diem game): trai, phai, duoi + le cho vat o goc trai / phai - goi truoc start */
    static native void setHdLe(int l, int r, int b, int gl, int gr);

    /** Avatar 250 HD: chep khung nguyen byte (kenh R / B dao, ve bang bo loc mau) - nhanh cho khung net cao */
    static native int copyFrameRaw(Bitmap bmp, int last);

    /** tron am thanh (LoaGame): lay n khung 16 bit 2 kenh -> so tieng dang keu ; duong ra dang chay (1) / da tat han (0) ; so khung da im lien tiep ; con tieng can phat khong */
    static native int tronLay(short[] b, int n, int hz);

    static native void tronDang(int mo);

    static native int tronIm();

    static native int tronCan();

    /** ban 85: do nong cua may 0 (mat) .. 3 (rat nong), cho muc net cua chien truong 3D */
    static native void nong(int muc);

    /** ban 72 - loa mic: kha nang cua may (1 phat, 2 co micro) - goi truoc start ; lay mau de phat ; dua mau vua thu ; bao trang thai micro */
    static native void loaMic(int co);

    static native void loaLay(short[] b, int n);

    static native void micDua(short[] b, int n);

    static native void micTt(int tt);

    /** ban 75: mat ve GL (SurfaceView) vua co / vua mat (null) - ma may ve canh 3D cua Chien Truong Sinh Ton len do */
    static native void glMat(Object surface);

    /** chi co trong ma may x86_64 (may ao cua CI): tu kiem thu canh 3D voi du lieu trong thu muc nay */
    static native void g3TuThu(String dir);

    /** goi tu C (luong game): mo / dong mat ve GL */
    static void gl(boolean bat) {
        MainActivity.batGl(bat);
    }

    /** ban 75: doi khung logic luc game dang chay (app man doc xoay ngang khi vao Chien Truong Sinh Ton) */
    static native void datCo(int w, int h);

    /** goi tu C (luong game): Chien Truong Sinh Ton mo / dong o app man doc -> xoay ngang / tra ve ; true = co lam */
    static boolean xoay(boolean ngang) {
        try {
            return MainActivity.xoay(ngang);
        } catch (Throwable e) {
            return false;
        }
    }

    /** activity dang hien (cap nhat o onCreate) */
    static volatile MainActivity act;

    // ------------------------------------------------------------------ goi tu C (luong game)
    static void showTextBox(String title, String text, int max, int cons) {
        MainActivity.requestTextBox(title, text, max, cons);
    }

    /** game vao / ra o go chu (KbHook trong client) -> bat / tat ban phim dien thoai */
    static void wantKeyboard(int show, int areaBottom) {
        MainActivity.wantKeyboard(show, areaBottom);   // 0 tat, 1 o chu, 2 o mat khau
    }

    static int soundCreate(byte[] data, String type) {
        return Sound.create(data, type);
    }

    /**
     * v8h-31: phat / dung / am luong chay tren luong am thanh rieng (theo dung thu tu goi): truoc day luong game goi thang
     * AudioTrack (stop + reloadStaticData + play: 1-10+ ms moi tieng ban / no) -> khung hinh bi tre
     */
    private static final java.util.concurrent.ExecutorService AM = java.util.concurrent.Executors.newSingleThreadExecutor(
            new java.util.concurrent.ThreadFactory() {
                public Thread newThread(Runnable r) {
                    Thread t = new Thread(r, "Avatar-AmThanh");
                    t.setDaemon(true);
                    return t;
                }
            });

    private static void am(Runnable r) {
        try {
            AM.execute(r);
        } catch (Throwable e) {
            r.run();
        }
    }

    /** goi tu C: co tieng moi ma duong ra loa dang nghi */
    static void loaGame() {
        LoaGame.day();
    }

    static void soundStart(final int h, final int loops) {
        am(new Runnable() {
            public void run() {
                Sound.start(h, loops);
            }
        });
    }

    static void soundStop(final int h) {
        am(new Runnable() {
            public void run() {
                Sound.stop(h);
            }
        });
    }

    static void soundClose(final int h) {
        am(new Runnable() {
            public void run() {
                Sound.close(h);
            }
        });
    }

    /** app ra nen / vao lai: dung / phat tiep (cung luong am thanh - dung thu tu voi lenh phat dang cho) */
    static void soundPauseAll(final boolean pause) {
        LoaGame.nen(pause);
        am(new Runnable() {
            public void run() {
                Sound.pauseAll(pause);
            }
        });
    }

    static void soundVolume(final int h, final int level) {
        am(new Runnable() {
            public void run() {
                Sound.volume(h, level);
            }
        });
    }

    /** ban 72: loa mic cua Chien Truong Sinh Ton (goi tu luong game) */
    static void loa(boolean bat) {
        LoaMic.loa(bat);
    }

    static void mic(boolean bat) {
        LoaMic.mic(bat);
    }

    static boolean openUrl(String url) {
        final MainActivity a = act;
        if (a == null || url == null) {
            return false;
        }
        try {
            Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            a.startActivity(i);
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    static boolean sms(String number, String text) {
        final MainActivity a = act;
        if (a == null) {
            return false;
        }
        try {
            Intent i = new Intent(Intent.ACTION_SENDTO, Uri.parse("smsto:" + (number == null ? "" : number)));
            i.putExtra("sms_body", text == null ? "" : text);
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            a.startActivity(i);
            return true;
        } catch (Throwable e) {
            return false;
        }
    }

    static void vibrate(int ms) {
        final MainActivity a = act;
        if (a == null) {
            return;
        }
        try {
            Vibrator v = (Vibrator) a.getSystemService(Context.VIBRATOR_SERVICE);
            if (v != null) {
                v.vibrate(Math.max(10, Math.min(ms, 2000)));
            }
        } catch (Throwable e) {
        }
    }

    static void exitApp() {
        final MainActivity a = act;
        if (a != null) {
            a.finish();
        }
        System.exit(0);
    }
}
