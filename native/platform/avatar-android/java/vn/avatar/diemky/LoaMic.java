package vn.avatar.diemky;

import android.Manifest;
import android.content.Context;
import android.content.pm.PackageManager;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioRecord;
import android.media.AudioTrack;
import android.media.MediaRecorder;
import android.media.audiofx.AcousticEchoCanceler;
import android.media.audiofx.AudioEffect;
import android.media.audiofx.AutomaticGainControl;
import android.media.audiofx.NoiseSuppressor;
import android.os.Build;
import android.os.Process;
import android.util.Log;

/**
 * Loa mic (ban 72, Chien Truong Sinh Ton): thu va phat 16 kHz mono 16 bit cho runtime/tieng.c. Nen, dem, tron nam o ma may ; day chi noi voi micro va loa.
 * Rieng tu: micro chi mo trong luc nguoi choi bat mic trong tran. Ra khoi app, khoa man, co cuoc goi toi la tat ngay va phai tu bat lai.
 * Loa phat nhu tieng game (cung am luong), khong doi che do am thanh cua may nen tieng game khong bi nho di.
 */
final class LoaMic {
    private LoaMic() {
    }

    // trang thai bao ve ma may (platform.h J2N_MIC_*)
    private static final int THU = 2, CAM = -1, LOI = -2, NGAT = -3;
    static final int XIN_MIC = 7250;
    private static final int HZ = 16000, KHUNG = 320;                      // 20 ms

    private static final Object KHOA = new Object();
    private static boolean muonLoa, muonMic, nen, dangHoi;
    /** moi lan bat / tat tang 1: luong cu thay so khac thi tu dung */
    private static volatile int soLoa, soMic;
    private static Thread luongMic;

    /** goi truoc khi chay game: 1 = phat duoc, 2 = co micro */
    static int kha(Context c) {
        try {
            return c.getPackageManager().hasSystemFeature(PackageManager.FEATURE_MICROPHONE) ? 3 : 1;
        } catch (Throwable e) {
            return 1;
        }
    }

    // ------------------------------------------------------------------ loa (goi tu luong game)
    static void loa(boolean bat) {
        synchronized (KHOA) {
            muonLoa = bat;
            soLoa++;
            if (bat && !nen) {
                chayLoa(soLoa);
            }
        }
    }

    private static void chayLoa(final int so) {
        Thread t = new Thread("Avatar-Loa") {
            public void run() {
                phat(so);
            }
        };
        t.setDaemon(true);
        t.start();
    }

    /** luong tieng duoc chay truoc ; may nao khong cho thi thoi, tieng van chay */
    private static void uuTien() {
        try {
            Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_AUDIO);
        } catch (Throwable e) {
        }
    }

    private static AudioTrack taoLoa(int co) {
        AudioFormat f = new AudioFormat.Builder().setSampleRate(HZ).setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                .setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build();
        AudioAttributes a = new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
                .setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build();
        return new AudioTrack(a, f, co, AudioTrack.MODE_STREAM, AudioManager.AUDIO_SESSION_ID_GENERATE);
    }

    private static void phat(int so) {
        AudioTrack t = null;
        try {
            uuTien();
            int min = AudioTrack.getMinBufferSize(HZ, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
            t = taoLoa(Math.max(min, KHUNG * 2 * 3));
            if (t.getState() != AudioTrack.STATE_INITIALIZED) {
                Log.w("Avatar", "[loa mic] khong mo duoc loa");
                return;
            }
            short[] b = new short[KHUNG];
            t.play();
            while (so == soLoa) {
                Native.loaLay(b, KHUNG);
                int n = t.write(b, 0, KHUNG);                               // cho loa phat: tu giu nhip
                if (n < 0) {
                    Log.w("Avatar", "[loa mic] loa loi " + n);
                    break;
                }
            }
            t.pause();
            t.flush();
        } catch (Throwable e) {
            Log.w("Avatar", "[loa mic] loa: " + e);
        } finally {
            if (t != null) {
                try {
                    t.release();
                } catch (Throwable e) {
                }
            }
        }
        // may doi duong ra (rut tai nghe...) lam hong duong phat: mo lai sau nua giay neu van con can
        if (so == soLoa) {
            try {
                Thread.sleep(500);
            } catch (InterruptedException e) {
            }
            synchronized (KHOA) {
                if (so == soLoa && muonLoa && !nen) {
                    chayLoa(++soLoa);
                }
            }
        }
    }

    // ------------------------------------------------------------------ mic (goi tu luong game)
    static void mic(boolean bat) {
        final MainActivity a = Native.act;
        synchronized (KHOA) {
            muonMic = bat;
            soMic++;
            if (!bat) {
                return;                                                     // luong thu thay so khac, tu dong micro trong 20 ms
            }
            if (a == null) {
                muonMic = false;
                Native.micTt(LOI);
                return;
            }
            if (Build.VERSION.SDK_INT < 23 || a.checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) {
                chayMic(a, soMic);
                return;
            }
            dangHoi = true;
        }
        a.runOnUiThread(new Runnable() {
            public void run() {
                try {
                    a.requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, XIN_MIC);
                } catch (Throwable e) {
                    traLoi(false);
                }
            }
        });
    }

    /** MainActivity.onRequestPermissionsResult */
    static void traLoi(boolean cho) {
        synchronized (KHOA) {
            dangHoi = false;
            if (!muonMic) {
                return;                                                     // doi y trong luc hop hoi quyen con mo
            }
            MainActivity a = Native.act;
            if (cho && a != null) {
                chayMic(a, soMic);
            } else {
                muonMic = false;
                soMic++;
                Native.micTt(CAM);
            }
        }
    }

    private static void chayMic(final Context c, final int so) {
        final Thread cu = luongMic;
        Thread t = new Thread("Avatar-Mic") {
            public void run() {
                if (cu != null) {
                    try {
                        cu.join(800);                                       // tat roi bat lai ngay: cho lan truoc tra micro xong
                    } catch (InterruptedException e) {
                    }
                }
                int r = so == soMic ? thu(c.getApplicationContext(), so) : LOI;
                synchronized (KHOA) {
                    if (so == soMic) {                                      // tu dung (loi, cuoc goi), khong phai nguoi choi tat
                        muonMic = false;
                        soMic++;
                        Native.micTt(r);
                    }
                }
            }
        };
        t.setDaemon(true);
        luongMic = t;
        t.start();
    }

    private static AudioRecord taoMic() {
        int min = AudioRecord.getMinBufferSize(HZ, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT);
        // VOICE_COMMUNICATION: may tu chong vong, loc on, chinh do to ; may cu khong mo duoc thi dung micro thuong
        for (int nguon : new int[]{MediaRecorder.AudioSource.VOICE_COMMUNICATION, MediaRecorder.AudioSource.MIC}) {
            try {
                AudioRecord r = new AudioRecord(nguon, HZ, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, Math.max(min * 2, KHUNG * 2 * 6));
                if (r.getState() == AudioRecord.STATE_INITIALIZED) {
                    return r;
                }
                r.release();
            } catch (Throwable e) {
                Log.w("Avatar", "[loa mic] micro nguon " + nguon + ": " + e);
            }
        }
        return null;
    }

    private static AudioEffect batHieuUng(int loai, int phien) {
        AudioEffect e = null;
        try {
            if (loai == 0 && AcousticEchoCanceler.isAvailable()) {
                e = AcousticEchoCanceler.create(phien);
            } else if (loai == 1 && NoiseSuppressor.isAvailable()) {
                e = NoiseSuppressor.create(phien);
            } else if (loai == 2 && AutomaticGainControl.isAvailable()) {
                e = AutomaticGainControl.create(phien);
            }
            if (e != null && !e.getEnabled()) {
                e.setEnabled(true);
            }
        } catch (Throwable x) {
        }
        return e;
    }

    /** cuoc goi dien thoai / goi qua app khac dang do chuong hoac dang noi (hoi duoc ma khong can quyen dien thoai) */
    private static boolean dangGoi(AudioManager am) {
        try {
            return am != null && am.getMode() != AudioManager.MODE_NORMAL;
        } catch (Throwable e) {
            return false;
        }
    }

    /** thu toi khi bi tat ; tra ve ly do dung */
    private static int thu(Context c, int so) {
        AudioManager am = (AudioManager) c.getSystemService(Context.AUDIO_SERVICE);
        if (dangGoi(am)) {
            return NGAT;
        }
        AudioRecord r = null;
        AudioEffect[] hu = new AudioEffect[3];
        try {
            uuTien();
            r = taoMic();
            if (r == null || so != soMic) {
                return LOI;
            }
            for (int i = 0; i < hu.length; i++) {
                hu[i] = batHieuUng(i, r.getAudioSessionId());
            }
            r.startRecording();
            if (r.getRecordingState() != AudioRecord.RECORDSTATE_RECORDING) {
                return LOI;
            }
            synchronized (KHOA) {
                if (so != soMic) {
                    return LOI;
                }
                Native.micTt(THU);
            }
            Log.i("Avatar", "[loa mic] micro mo (chong vong " + (hu[0] != null) + ", loc on " + (hu[1] != null) + ")");
            short[] b = new short[KHUNG];
            int dem = 0;
            while (so == soMic) {
                int n = r.read(b, 0, KHUNG);
                if (n < 0) {
                    return LOI;
                }
                if (n > 0 && so == soMic) {
                    Native.micDua(b, n);
                }
                if (++dem % 20 == 0 && dangGoi(am)) {                       // 0,4 giay hoi 1 lan
                    return NGAT;
                }
            }
            return LOI;
        } catch (Throwable e) {
            Log.w("Avatar", "[loa mic] micro: " + e);
            return LOI;
        } finally {
            for (AudioEffect e : hu) {
                if (e != null) {
                    try {
                        e.release();
                    } catch (Throwable x) {
                    }
                }
            }
            if (r != null) {
                try {
                    r.stop();
                } catch (Throwable e) {
                }
                try {
                    r.release();
                } catch (Throwable e) {
                }
                Log.i("Avatar", "[loa mic] micro dong");
            }
        }
    }

    // ------------------------------------------------------------------ ra nen / vao lai (MainActivity.onPause / onResume)
    static void nen(boolean ra) {
        synchronized (KHOA) {
            nen = ra;
            if (ra) {
                soLoa++;                                                    // loa: dung, nho lai de mo tiep luc quay ve
                if (muonMic && !dangHoi) {                                  // hop hoi quyen micro cung lam man game tam dung: khong tinh la ra khoi app
                    muonMic = false;
                    soMic++;
                    Native.micTt(NGAT);
                }
            } else if (muonLoa) {
                chayLoa(++soLoa);
            }
        }
    }
}
