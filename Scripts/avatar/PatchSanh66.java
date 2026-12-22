import org.objectweb.asm.*; import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 66 - sanh OnGame (jy.l): bam nua duoi bieu tuong / dong ten thi game chon nham o hang DUOI (bam "Bau Cua" lai mo "Ban Ca").
 *  Game goc tinh hang = (y - (g - h / 2)) / i voi h = be NGANG o (100) trong khi hang cao i = 58 -> tu 8 diem duoi tam bieu tuong da sang hang 2
 *  (truoc lan 73 sanh chi co 1 hang nen khong lo ra). Doi "h / 2" thanh SanhGame.nua() = nua bieu tuong + 4.
 *  Danh sach ban (jp.g): vung cham dung o main.a.n - 4 (tren hang phim mem goc) nen ban HD thay nua duoi cua hang ban cuoi ma bam khong an:
 *  "main.a.n" -> SanhGame.day() = day man hinh that (ban HD ve nut rieng le, nut duoc xet truoc danh sach).
 *  java PatchSanh66 THU_MUC_LOP_GOC THU_MUC_RA */
public class PatchSanh66 {
  public static void main(String[] a) throws Exception {
    ClassNode c = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0], "jy.class"))).accept(c, 0); int so = 0;
    for (MethodNode m : c.methods) { if (!m.name.equals("l") || !m.desc.equals("()V")) continue;
      for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) {
        if (!(i instanceof FieldInsnNode) || !((FieldInsnNode) i).name.equals("h") || !((FieldInsnNode) i).owner.equals("jy")) continue;
        AbstractInsnNode h2 = i.getNext(), ch = h2 == null ? null : h2.getNext(); if (ch == null || h2.getOpcode() != Opcodes.ICONST_2 || ch.getOpcode() != Opcodes.IDIV) continue;
        AbstractInsnNode t = i.getPrevious(), g = t == null ? null : t.getPrevious();        // aload_0 ; getfield g (hang) hay f (cot)
        if (!(g instanceof FieldInsnNode) || !((FieldInsnNode) g).name.equals("g")) continue;
        MethodInsnNode n = new MethodInsnNode(Opcodes.INVOKESTATIC, "SanhGame", "nua", "()I", false); m.instructions.insert(ch, n);
        m.instructions.remove(t); m.instructions.remove(i); m.instructions.remove(h2); m.instructions.remove(ch); so++; i = n; } }
    if (so != 1) throw new RuntimeException("jy.l: " + so + " cho");
    PatchNoiKhung.ghi(c, Paths.get(a[1])); System.out.println("jy.l: 1 cho");
    ClassNode d = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0], "jp.class"))).accept(d, 0); so = 0;
    for (MethodNode m : d.methods) { if (!m.name.equals("g") || !m.desc.equals("()V")) continue;
      for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == Opcodes.GETSTATIC && ((FieldInsnNode) i).owner.equals("main/a") && ((FieldInsnNode) i).name.equals("n")) {
        MethodInsnNode n = new MethodInsnNode(Opcodes.INVOKESTATIC, "SanhGame", "day", "()I", false); m.instructions.set(i, n); i = n; so++; } }
    if (so != 1) throw new RuntimeException("jp.g: " + so + " cho");
    PatchNoiKhung.ghi(d, Paths.get(a[1])); System.out.println("jp.g: 1 cho");
  }
}
