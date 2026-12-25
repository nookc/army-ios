import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 66: TpMo.tin() ";ban=" 71 -> 72 */
public class Ban72 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        for (MethodNode m : cn.methods)
            if (cn.name.equals("TpMo") && m.name.equals("tin") && m.desc.equals("()Ljava/lang/String;"))
                for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
                    if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode k = n.getNext(); while (k != null && !(k instanceof IntInsnNode)) k = k.getNext();
                        if (k != null && ((IntInsnNode) k).operand == 71) { ((IntInsnNode) k).operand = 72; so++; } }
        if (so != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK");
    }
}
