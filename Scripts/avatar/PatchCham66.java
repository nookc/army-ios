import org.objectweb.asm.*; import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 66 - HANG DOI CHAM (quan tri 23/12: "xem thu co cho nao lag lag hay loi j fix luon"): main/a.
 *  Game goc: luong su kien dat thang co "vua cham" (g) / "vua nha" (f), con vong lap XOA 2 co do o cuoi moi nhip 50 ms -> cu cham roi dung luc nhip dang chay la MAT
 *  (bam khong an, phai bam lai); cham nhanh hon 1 nhip (nhan + nha trong cung 50 ms) thi danh sach chon nham mon dang chon truoc do.
 *  Nay: pointerPressed / pointerDragged / pointerReleased chi XEP su kien (KeyTap.xep); dau moi nhip KeyTap.dauNhip() moi dua vao game, nhan va nha khong bao gio chung 1 nhip.
 *  Phan than cu cua 3 ham (dat co, KbHook...) chuyen sang nhipBam / nhipKeo / nhipNha.
 *  java PatchCham66 THU_MUC_LOP_GOC THU_MUC_RA */
public class PatchCham66 {
  static MethodNode tach(ClassNode c, String ham, String moi, int loai) {
    MethodNode m = null; for (MethodNode x : c.methods) if (x.name.equals(ham) && x.desc.equals("(II)V")) m = x;
    AbstractInsnNode dau = null;
    for (AbstractInsnNode i = m.instructions.getFirst(); i != null && dau == null; i = i.getNext()) {
      if (loai == 0 && i instanceof MethodInsnNode && ((MethodInsnNode) i).owner.equals("KeyTap") && ((MethodInsnNode) i).name.equals("g")) dau = lui(lui(i));
      if (loai == 1 && i.getOpcode() == Opcodes.PUTSTATIC && ((FieldInsnNode) i).name.equals("h")) dau = lui(i);
      if (loai == 2 && i.getOpcode() == Opcodes.PUTSTATIC && ((FieldInsnNode) i).name.equals("e")) dau = lui(i);
    }
    if (dau == null) throw new RuntimeException(ham);
    MethodNode n = new MethodNode(Opcodes.ACC_PUBLIC | Opcodes.ACC_FINAL, moi, "(II)V", null, null);
    for (AbstractInsnNode i = dau; i != null; ) { AbstractInsnNode k = i.getNext(); m.instructions.remove(i); if (!(i instanceof LineNumberNode) && !(i instanceof FrameNode)) n.instructions.add(i); i = k; }
    m.localVariables = null; n.maxLocals = 3; n.maxStack = 4;
    m.instructions.add(new InsnNode(Opcodes.ICONST_0 + loai)); m.instructions.add(new VarInsnNode(Opcodes.ILOAD, 1)); m.instructions.add(new VarInsnNode(Opcodes.ILOAD, 2));
    m.instructions.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "KeyTap", "xep", "(III)V", false)); m.instructions.add(new InsnNode(Opcodes.RETURN));
    return n;
  }
  static AbstractInsnNode lui(AbstractInsnNode i) { do i = i.getPrevious(); while (i.getOpcode() < 0); return i; }
  public static void main(String[] a) throws Exception {
    ClassNode c = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0], "main/a.class"))).accept(c, 0);
    MethodNode b = tach(c, "pointerPressed", "nhipBam", 0), k = tach(c, "pointerDragged", "nhipKeo", 1), t = tach(c, "pointerReleased", "nhipNha", 2);
    int so = 0;
    for (MethodNode m : c.methods) { if (!m.name.equals("run") || !m.desc.equals("()V")) continue;
      for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == Opcodes.SIPUSH && ((IntInsnNode) i).operand == 10000) {
        AbstractInsnNode p = lui(lui(lui(lui(lui(i)))));                                     // getstatic l ; iconst_1 ; iadd ; dup ; putstatic l ; sipush 10000
        if (p.getOpcode() != Opcodes.GETSTATIC || !((FieldInsnNode) p).name.equals("l")) throw new RuntimeException("run");
        m.instructions.insertBefore(p, new MethodInsnNode(Opcodes.INVOKESTATIC, "KeyTap", "dauNhip", "()V", false)); so++; } }
    if (so != 1) throw new RuntimeException("run: " + so);
    c.methods.add(b); c.methods.add(k); c.methods.add(t);
    PatchNoiKhung.ghi(c, Paths.get(a[1])); System.out.println("main/a: hang doi cham");
  }
}
