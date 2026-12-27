import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 77: TpMo.tin() ";ban=" 76 -> 77 ; gr.b() dau ham: if (ThuDi.nhip(this)) return ; ir.d(Graphics) dau ham: ThuDi.dauKhung() */
public class Ban77 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        for (MethodNode m : cn.methods) {
            if (cn.name.equals("gr") && m.name.equals("b") && m.desc.equals("()V")) {
                InsnList l = new InsnList(); LabelNode t = new LabelNode(); l.add(new VarInsnNode(ALOAD, 0)); l.add(new MethodInsnNode(INVOKESTATIC, "ThuDi", "nhip", "(Lgr;)Z", false)); l.add(new JumpInsnNode(IFEQ, t)); l.add(new InsnNode(RETURN)); l.add(t);
                if (m.instructions.getFirst() != null) l.add(new FrameNode(F_SAME, 0, null, 0, null)); m.instructions.insert(l); m.maxStack = Math.max(m.maxStack, 2); so++;
            } else if (cn.name.equals("ir") && m.name.equals("d") && m.desc.equals("(Ljavax/microedition/lcdui/Graphics;)V")) {
                m.instructions.insert(new MethodInsnNode(INVOKESTATIC, "ThuDi", "dauKhung", "()V", false)); so++;
            } else if (cn.name.equals("TpMo") && m.name.equals("tin") && m.desc.equals("()Ljava/lang/String;")) {
                for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
                    if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode k = n.getNext(); while (k != null && !(k instanceof IntInsnNode)) k = k.getNext();
                        if (k != null && ((IntInsnNode) k).operand == 76) { ((IntInsnNode) k).operand = 77; so++; } }
            }
        }
        if (so != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        boolean cu = (cn.version & 0xffff) < 50;                      // jar may Java: lop phien ban 47 - 48, khong co bang khung
        if (cu) for (MethodNode m : cn.methods) for (AbstractInsnNode n = m.instructions.getFirst(); n != null; ) { AbstractInsnNode k = n.getNext(); if (n instanceof FrameNode) m.instructions.remove(n); n = k; }
        ClassWriter cw = new ClassWriter(cu ? 0 : ClassWriter.COMPUTE_FRAMES) { protected String getCommonSuperClass(String x, String y) { return "java/lang/Object"; } };
        cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK phien ban " + (cn.version & 0xffff));
    }
}
