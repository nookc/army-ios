import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/**
 * Ban 71: ruong do - fz.a() ghi chu cua mon DUNG 1 LAN luc chon mon. Mang cham, chon mon khi may chu chua gui xong du lieu cua mon do thi khung ghi
 * "tron / Cap do: 0" (mon tam, g = -1) va giu mai toi khi chon mon khac. Them: mon con tam -> thoat, khung sau ghi lai (dung nhu jx.a() cua cua hang).
 */
public class PatchRuong71 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        for (MethodNode m : cn.methods) {
            if (!cn.name.equals("fz") || !m.name.equals("a") || !m.desc.equals("()V")) continue;
            LabelNode ra = null;
            for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext()) {
                if (n instanceof FieldInsnNode && ra == null && n.getOpcode() == GETSTATIC && ((FieldInsnNode) n).owner.equals("dp") && ((FieldInsnNode) n).name.equals("n") && n.getNext() instanceof JumpInsnNode && n.getNext().getOpcode() == IFEQ)
                    ra = ((JumpInsnNode) n.getNext()).label;                                   // cho thoat cua ham
                if (ra != null && so == 0 && n instanceof VarInsnNode && n.getOpcode() == ASTORE && ((VarInsnNode) n).var == 1) {
                    InsnList t = new InsnList();
                    t.add(new VarInsnNode(ALOAD, 1)); t.add(new FieldInsnNode(GETFIELD, "ld", "g", "S")); t.add(new InsnNode(ICONST_M1)); t.add(new JumpInsnNode(IF_ICMPEQ, ra));
                    m.instructions.insert(n, t); so++;
                }
            }
        }
        if (so != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK");
    }
}
