package vn.army250.thuan;

import android.Manifest;
import android.content.pm.PackageManager;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioRecord;
import android.media.AudioTrack;
import android.media.MediaRecorder;
import android.media.audiofx.AcousticEchoCanceler;
import android.media.audiofx.NoiseSuppressor;
import android.os.Build;
import android.util.Log;

/** v8h-87: thoai nhom trong ban Bau Cua - AudioRecord (micro) / AudioTrack luong (loa), PCM 16-bit mono */
final class Thoai {
    private Thoai() {
    }

    private static volatile boolean micChay, loaChay;
    private static Thread micLuong, loaLuong;

    /** 1 = dang thu, 0 = khong co micro, -1 = dang xin quyen */
    static synchronized int micStart(final int rate) {
        final MainActivity a = Native.act;
        if (Build.VERSION.SDK_INT >= 23 && a != null
                && a.checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) {
            a.runOnUiThread(new Runnable() {
                public void run() {
                    try {
                        a.requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, 87);
                    } catch (Throwable e) {
                        Log.w("Army250", "[mic] xin quyen loi " + e);
                    }
                }
            });
            return -1;
        }
        if (micChay) {
            return 1;
        }
        int min = AudioRecord.getMinBufferSize(rate, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT);
        if (min <= 0) {
            return 0;
        }
        final AudioRecord r;
        try {
            int nguon = Build.VERSION.SDK_INT >= 11 ? MediaRecorder.AudioSource.VOICE_COMMUNICATION : MediaRecorder.AudioSource.MIC;
            AudioRecord t = new AudioRecord(nguon, rate, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, Math.max(min, rate));
            if (t.getState() != AudioRecord.STATE_INITIALIZED) {
                t.release();
                t = new AudioRecord(MediaRecorder.AudioSource.MIC, rate, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT,
                        Math.max(min, rate));
                if (t.getState() != AudioRecord.STATE_INITIALIZED) {
                    t.release();
                    return 0;
                }
            }
            r = t;
            try {
                if (AcousticEchoCanceler.isAvailable()) {
                    AcousticEchoCanceler ec = AcousticEchoCanceler.create(r.getAudioSessionId());
                    if (ec != null) {
                        ec.setEnabled(true);
                    }
                }
                if (NoiseSuppressor.isAvailable()) {
                    NoiseSuppressor ns = NoiseSuppressor.create(r.getAudioSessionId());
                    if (ns != null) {
                        ns.setEnabled(true);
                    }
                }
            } catch (Throwable e) {
            }
            r.startRecording();
        } catch (Throwable e) {
            Log.w("Army250", "[mic] mo loi " + e);
            return 0;
        }
        micChay = true;
        micLuong = new Thread(new Runnable() {
            public void run() {
                short[] b = new short[160];
                try {
                    while (micChay) {
                        int n = r.read(b, 0, b.length);
                        if (n > 0) {
                            Native.micPush(b, n);
                        } else if (n < 0) {
                            break;
                        }
                    }
                } catch (Throwable e) {
                    Log.w("Army250", "[mic] doc loi " + e);
                }
                try {
                    r.stop();
                } catch (Throwable e) {
                }
                r.release();
            }
        }, "Army250-Mic");
        micLuong.setDaemon(true);
        micLuong.start();
        Log.i("Army250", "[mic] mo " + rate + " Hz");
        return 1;
    }

    static synchronized void micStop() {
        micChay = false;
        micLuong = null;
    }

    static synchronized int pcmStart(final int rate) {
        if (loaChay) {
            return 1;
        }
        final AudioTrack t;
        try {
            int min = AudioTrack.getMinBufferSize(rate, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
            if (min <= 0) {
                min = rate / 5;
            }
            t = new AudioTrack(AudioManager.STREAM_MUSIC, rate, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT,
                    Math.max(min, rate / 5 * 2), AudioTrack.MODE_STREAM);
            if (t.getState() == AudioTrack.STATE_UNINITIALIZED) {
                t.release();
                return 0;
            }
            t.play();
        } catch (Throwable e) {
            Log.w("Army250", "[loa] mo loi " + e);
            return 0;
        }
        loaChay = true;
        loaLuong = new Thread(new Runnable() {
            public void run() {
                short[] b = new short[rate / 50];
                try {
                    while (loaChay) {
                        Native.pcmPull(b, b.length);
                        t.write(b, 0, b.length);
                    }
                } catch (Throwable e) {
                    Log.w("Army250", "[loa] ghi loi " + e);
                }
                try {
                    t.stop();
                } catch (Throwable e) {
                }
                t.release();
            }
        }, "Army250-Loa");
        loaLuong.setDaemon(true);
        loaLuong.setPriority(Thread.MAX_PRIORITY);
        loaLuong.start();
        Log.i("Army250", "[loa] mo " + rate + " Hz");
        return 1;
    }

    static synchronized void pcmStop() {
        loaChay = false;
        loaLuong = null;
    }
}
