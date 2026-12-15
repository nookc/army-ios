package j2n;

/**
 * v8h-87: thoai nhom (Bau Cua) - micro thu PCM 16-bit mono va loa phat luong PCM.
 * Nen tang cai dat plat_mic_* / plat_pcm_* (Android AudioRecord/AudioTrack, iOS AudioQueue, Windows waveIn/waveOut).
 */
public final class Thoai {
    private Thoai() {
    }

    /** mo micro: 1 = dang thu, 0 = khong co micro / loi, -1 = dang xin quyen (bam lai sau khi cho phep) */
    public static native int micMo(int rate);

    /** doc mau da thu (khong cho): so mau chep vao b, 0 = chua co */
    public static native int micDoc(short[] b);

    public static native void micDong();

    /** mo loa phat luong: 1 = ok */
    public static native int loaMo(int rate);

    /** day n mau vao hang doi phat (khong cho; day qua 1 giay thi bo mau cu) */
    public static native void loaGhi(short[] b, int n);

    /** so mau con trong hang doi chua phat */
    public static native int loaCon();

    public static native void loaDong();
}
