/** 1 goi rieng cua Bai Mau da doc xong (luong mang tao, vong lap game dien lai theo thu tu) */
final class BmTin {
    /** muc goi 101: 1 danh, 2 rut, 3 luot, 4 ho, 5 roi ; 51 = het van */
    final int muc;
    /** luc nhan (ms) */
    final long luc;
    /** cac so trong goi, theo dung thu tu ghi o BaiMau.java */
    int[] a;
    /** danh sach la kem theo */
    int[] la;
    /** goi 51: bai con lai tung ghe */
    int[][] bai;

    BmTin(int muc) {
        this.muc = muc;
        this.luc = System.currentTimeMillis();
    }
}
