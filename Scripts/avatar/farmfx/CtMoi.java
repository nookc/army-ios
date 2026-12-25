/** Chien Truong Sinh Ton - duoc ban moi vao doi luc dang o cho khac trong game: hop Co / Khong cua game. Co: vao sanh cung doi ; Khong: bao cho nguoi moi biet */
final class CtMoi implements ii {
    private final int uid;
    private final boolean vao;

    CtMoi(int uid, boolean vao) {
        this.uid = uid;
        this.vao = vao;
    }

    public void a() {
        CtGame.doi(vao ? CtGame.V_NHAN : CtGame.V_TU_CHOI, uid);
    }
}
