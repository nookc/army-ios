package j2n;

/**
 * v8h-88: The gioi 3D - lop ve 3D bang GPU (WebView + Three.js, trang native/web3d) de len khung game.
 * Nen tang cai dat plat_web_* (Android WebView, iOS WKWebView); khong co thi co() = false (app ve ban khoi don gian).
 */
public final class Web {
    private Web() {
    }

    /** nen tang co lop ve 3D */
    public static native boolean co();

    /** mo (tai lai) trang trong goi app, vd "web3d/index.html"; trang gui {"t":"san"} khi san sang */
    public static native boolean mo(String trang);

    /** an lop 3D */
    public static native void dong();

    /** gui 1 tin JSON cho trang (TG.nhan) */
    public static native void gui(String json);

    /** lay 1 tin trang gui len (null = het) */
    public static native String nhan();
}
