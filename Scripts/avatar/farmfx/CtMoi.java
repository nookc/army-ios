/** Chien Truong Sinh Ton - duoc ban moi vao doi luc dang o cho khac trong game: hop Co / Khong cua game, bam Co thi vao sanh cung doi */
final class CtMoi implements ii {
    private final int uid;

    CtMoi(int uid) {
        this.uid = uid;
    }

    public void a() {
        CtGame.doi(CtGame.V_NHAN, uid);
    }
}
