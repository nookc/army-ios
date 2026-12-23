import java.nio.file.*; import java.util.*; import org.objectweb.asm.*; import org.objectweb.asm.tree.*;
/** ban 69: go.a(II)V - "ai.h < 100" truoc dong Thuoc bo (az.e == 6) -> KhoO.khoe(ai) < 100. Dung: PatchThuoc69 go.class ra.class */
public class PatchThuoc69 {
    public static void main(String[] a) throws Exception {
        ClassNode c = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(c, 0); int n = 0;
        for (MethodNode m : c.methods) {
            if (!m.name.equals("a") || !m.desc.equals("(II)V")) continue;
            for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) {
                if (!(i instanceof FieldInsnNode)) continue; FieldInsnNode f = (FieldInsnNode) i; AbstractInsnNode k = i.getNext();
                if (f.getOpcode() == Opcodes.GETFIELD && f.owner.equals("ai") && f.name.equals("h") && f.desc.equals("I") && k instanceof IntInsnNode && ((IntInsnNode) k).operand == 100) {
                    MethodInsnNode g = new MethodInsnNode(Opcodes.INVOKESTATIC, "KhoO", "khoe", "(Lai;)I", false); m.instructions.set(i, g); i = g; n++;
                }
            }
        }
        if (n != 1) throw new RuntimeException("khong dung cho: " + n);
        ClassWriter w = new ClassWriter(0); c.accept(w); Files.write(Paths.get(a[1]), w.toByteArray()); System.out.println("va go: " + n);
    }
}
