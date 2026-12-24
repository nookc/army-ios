import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/**
 * Ban 71: khung "Xem thong tin" (fj.a): nguoi dang cuoi thu bi con thu de kin + cat ngang, canh cao bi cat ngang o mep tren.
 * 37 -> KeyTap.yNguoi() (2 cho), 40 -> KeyTap.yChu(), gr.a(Graphics, x, y, huong) -> KeyTap.veThuHoSo(...).
 */
public class PatchHoSo71 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int n37 = 0, n40 = 0, nThu = 0;
        String G = "Ljavax/microedition/lcdui/Graphics;";
        for (MethodNode m : cn.methods) {
            if (!cn.name.equals("fj") || !m.name.equals("a") || !m.desc.equals("(" + G + "II)V")) continue;
            for (AbstractInsnNode n = m.instructions.getFirst(), t; n != null; n = t) {
                t = n.getNext();
                if (n instanceof IntInsnNode && n.getOpcode() == BIPUSH && ((IntInsnNode) n).operand == 37) { m.instructions.set(n, new MethodInsnNode(INVOKESTATIC, "KeyTap", "yNguoi", "()I", false)); n37++; }
                else if (n instanceof IntInsnNode && n.getOpcode() == BIPUSH && ((IntInsnNode) n).operand == 40) { m.instructions.set(n, new MethodInsnNode(INVOKESTATIC, "KeyTap", "yChu", "()I", false)); n40++; }
                else if (n instanceof MethodInsnNode && n.getOpcode() == INVOKEVIRTUAL && ((MethodInsnNode) n).owner.equals("gr") && ((MethodInsnNode) n).desc.equals("(" + G + "III)V")) { m.instructions.set(n, new MethodInsnNode(INVOKESTATIC, "KeyTap", "veThuHoSo", "(Lgr;" + G + "III)V", false)); nThu++; }
            }
        }
        if (n37 != 2 || n40 != 1 || nThu != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + n37 + " " + n40 + " " + nThu);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK");
    }
}
