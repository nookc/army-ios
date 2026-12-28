import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 79: TpMo.tin() ";ban=" 78 -> 79 */
public class Ban79 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        for (MethodNode m : cn.methods) for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
            if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode q = n.getNext(); while (q != null && !(q instanceof IntInsnNode)) q = q.getNext(); if (q != null && ((IntInsnNode) q).operand == 78) { ((IntInsnNode) q).operand = 79; so++; } }
        if (so != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK phien ban " + (cn.version & 0xffff));
    }
}
