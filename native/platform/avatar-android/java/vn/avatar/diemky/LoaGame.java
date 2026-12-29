package vn.avatar.diemky;

import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.os.Build;
import android.os.Process;
import android.util.Log;

/**
 * Ban 84: mot duong ra loa duy nhat cho moi tieng cua game, mau do runtime tron san (amtron.c). Truoc day moi tieng la 1 AudioTrack rieng (stop + reloadStaticData + play:
 * 1 - 10 ms moi tieng, moi may chi cho 14 - 40 cai): dong nguoi ban nhau la ton CPU va tieng don lai cham dan. Luong nay chi song trong luc co tieng, im qua 8 giay thi tu nghi.
 */
final class LoaGame {
    private static final Object KHOA = new Object();
    private static int so;                                  // so cua luong dang dung ; doi so = luong cu tu thoat
    private static boolean chay, nen;

    private LoaGame() {
    }

    /** goi tu C (luong game): vua co tieng ma duong ra dang nghi */
    static void day() {
        synchronized (KHOA) {
            if (chay) {
                return;
            }
            if (nen) {
                Native.tronDang(0);
                return;
            }
            chay = true;
            final int toi = ++so;
            Thread t = new Thread("Avatar-LoaGame") {
                public void run() {
                    phat(toi);
                }
            };
            t.setDaemon(true);
            t.start();
        }
    }

    /** app ra nen / vao lai */
    static void nen(boolean x) {
        synchronized (KHOA) {
            nen = x;
            if (x) {
                so++;                                       // luong dang chay tu dung sau khuc nay
            } else if (!chay && Native.tronCan() != 0) {
                day();
            }
        }
    }

    private static boolean con(int toi) {
        synchronized (KHOA) {
            return toi == so;
        }
    }

    private static AudioTrack tao(int hz, int co) {
        AudioFormat f = new AudioFormat.Builder().setSampleRate(hz).setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).build();
        AudioAttributes a = new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build();
        if (Build.VERSION.SDK_INT >= 26) {
            return new AudioTrack.Builder().setAudioAttributes(a).setAudioFormat(f).setBufferSizeInBytes(co)
                    .setTransferMode(AudioTrack.MODE_STREAM).setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY).build();
        }
        return new AudioTrack(a, f, co, AudioTrack.MODE_STREAM, AudioManager.AUDIO_SESSION_ID_GENERATE);
    }

    private static void phat(int toi) {
        AudioTrack t = null;
        boolean hong = false;
        try {
            try {
                Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_AUDIO);
            } catch (Throwable e) {
            }
            int hz = AudioTrack.getNativeOutputSampleRate(AudioManager.STREAM_MUSIC);
            if (hz < 8000 || hz > 96000) {
                hz = 44100;
            }
            int khuc = hz / 100;                            // 10 ms
            int min = AudioTrack.getMinBufferSize(hz, AudioFormat.CHANNEL_OUT_STEREO, AudioFormat.ENCODING_PCM_16BIT);
            t = tao(hz, Math.max(min, khuc * 4 * 3));
            if (t.getState() != AudioTrack.STATE_INITIALIZED) {
                hong = true;
                Log.w("Avatar", "[am thanh] khong mo duoc duong ra loa");
                return;
            }
            short[] b = new short[khuc * 2];
            Native.tronDang(1);
            t.play();
            while (con(toi)) {
                Native.tronLay(b, khuc, hz);
                int n = t.write(b, 0, b.length);            // cho loa phat: tu giu nhip
                if (n < 0) {
                    hong = true;
                    Log.w("Avatar", "[am thanh] loa loi " + n);
                    break;
                }
                if (Native.tronIm() > hz * 8) {
                    break;
                }
            }
            t.pause();
            t.flush();
        } catch (Throwable e) {
            hong = true;
            Log.w("Avatar", "[am thanh] loa: " + e);
        } finally {
            if (t != null) {
                try {
                    t.release();
                } catch (Throwable e) {
                }
            }
            if (hong) {                                     // doi duong ra (rut tai nghe...), het duong phat: nua giay sau moi cho mo lai
                try {
                    Thread.sleep(500);
                } catch (InterruptedException e) {
                }
            }
            synchronized (KHOA) {
                chay = false;
                Native.tronDang(0);
                if (!nen && Native.tronCan() != 0) {        // vua co tieng moi dung luc dong, hoac nhac nen con do
                    day();
                }
            }
        }
    }
}
