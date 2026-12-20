import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 64: (1) TpMo.tin() ";ban=" 63 -> 64 ; (2) ld.a(Graphics, int, int, int): dau ham "if (OAnh.veRong(this, g, x, y, neo)) return;" */
public class Ban64 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        for (MethodNode m : cn.methods) {
            if (cn.name.equals("TpMo") && m.name.equals("tin") && m.desc.equals("()Ljava/lang/String;"))
                for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
                    if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode k = n.getNext(); while (k != null && !(k instanceof IntInsnNode)) k = k.getNext();
                        if (k != null && ((IntInsnNode) k).operand == 63) { ((IntInsnNode) k).operand = 64; so++; } }
            if (cn.name.equals("ld") && m.name.equals("a") && m.desc.equals("(Ljavax/microedition/lcdui/Graphics;III)V")) {
                InsnList l = new InsnList(); LabelNode tiep = new LabelNode();
                l.add(new VarInsnNode(ALOAD, 0)); l.add(new VarInsnNode(ALOAD, 1)); l.add(new VarInsnNode(ILOAD, 2)); l.add(new VarInsnNode(ILOAD, 3)); l.add(new VarInsnNode(ILOAD, 4));
                l.add(new MethodInsnNode(INVOKESTATIC, "OAnh", "veRong", "(Lld;Ljavax/microedition/lcdui/Graphics;III)Z", false));
                l.add(new JumpInsnNode(IFEQ, tiep)); l.add(new InsnNode(RETURN)); l.add(tiep);
                m.instructions.insert(l); if (m.maxStack < 5) m.maxStack = 5; so++;
            }
        }
        if (so != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK");
    }
}
