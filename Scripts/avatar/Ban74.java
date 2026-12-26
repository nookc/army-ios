import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 74: TpMo.tin() ";ban=" 73 -> 74 ; dp: q, t, B (cua so cua hang) thanh public cho DemoTo doc */
public class Ban74 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        if (cn.name.equals("dp")) {
            for (FieldNode f : cn.fields) if (f.name.equals("q") && f.desc.equals("I") || f.name.equals("t") && f.desc.equals("I") || f.name.equals("B") && f.desc.equals("Ljava/util/Vector;")) { f.access = f.access & ~(ACC_PRIVATE | ACC_PROTECTED) | ACC_PUBLIC; so++; }
            if (so != 3) throw new RuntimeException("dp: chi thay " + so + " truong");
        } else {
        for (MethodNode m : cn.methods)
            if (cn.name.equals("TpMo") && m.name.equals("tin") && m.desc.equals("()Ljava/lang/String;"))
                for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
                    if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode k = n.getNext(); while (k != null && !(k instanceof IntInsnNode)) k = k.getNext();
                        if (k != null && ((IntInsnNode) k).operand == 73) { ((IntInsnNode) k).operand = 74; so++; } }
        if (so != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        }
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK");
    }
}
