import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 80: TpMo.tin() ";ban=" 79 -> 80 ; dm.h (so hang man Cai dat) mo ra cho TocDo them hang "Nen dong", dm.a(g): ve man phia sau qua TocDo.sau */
public class Ban80 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        if (cn.name.equals("dm")) for (FieldNode f : cn.fields) if (f.name.equals("h") && f.desc.equals("I")) { f.access = f.access & ~(ACC_PRIVATE | ACC_PROTECTED) | ACC_PUBLIC; so++; }
        if (cn.name.equals("dm")) for (MethodNode m : cn.methods) if (m.name.equals("a") && m.desc.equals("(Ljavax/microedition/lcdui/Graphics;)V")) for (AbstractInsnNode n : m.instructions.toArray())
            if (n instanceof MethodInsnNode && n.getOpcode() == INVOKEVIRTUAL && ((MethodInsnNode) n).owner.equals("hj") && ((MethodInsnNode) n).name.equals("b")) { m.instructions.set(n, new MethodInsnNode(INVOKESTATIC, "TocDo", "sau", "(Lhj;Ljavax/microedition/lcdui/Graphics;)V", false)); so++; }
        if (cn.name.equals("TpMo")) for (MethodNode m : cn.methods) for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
            if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode q = n.getNext(); while (q != null && !(q instanceof IntInsnNode)) q = q.getNext(); if (q != null && ((IntInsnNode) q).operand == 79) { ((IntInsnNode) q).operand = 80; so++; } }
        if (so != (cn.name.equals("dm") ? 2 : 1)) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK phien ban " + (cn.version & 0xffff));
    }
}
