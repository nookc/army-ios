import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 73: hn.a(Graphics, II) - lan goi fx.a(g, this.aa, x, y, 3) (bieu tuong SAU ten) -> them ALOAD 0, goi TenIcon.sau(g, aa, x, y, 3, this) cho sao dong */
public class PatchTen73 implements Opcodes {
    public static void main(String[] a) throws Exception {
        final String D = "(Ljavax/microedition/lcdui/Graphics;IIII)V"; ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        if (!cn.name.equals("hn")) throw new RuntimeException("khong phai hn");
        for (MethodNode m : cn.methods) {
            if (!m.name.equals("a") || !m.desc.equals("(Ljavax/microedition/lcdui/Graphics;II)V")) continue;
            for (AbstractInsnNode n : m.instructions.toArray()) {
                if (!(n instanceof MethodInsnNode)) continue;
                MethodInsnNode i = (MethodInsnNode) n;
                if (i.owner.equals("TenIcon") && i.name.equals("sau")) { System.out.println("hn da va"); return; }
                if (i.getOpcode() == INVOKESTATIC && i.owner.equals("fx") && i.name.equals("a") && i.desc.equals(D)) {
                    m.instructions.insertBefore(n, new VarInsnNode(ALOAD, 0)); m.instructions.set(n, new MethodInsnNode(INVOKESTATIC, "TenIcon", "sau", "(Ljavax/microedition/lcdui/Graphics;IIIILhn;)V", false)); so++; }
            }
            m.maxStack = Math.max(m.maxStack, 7);
        }
        if (so != 1) throw new RuntimeException("khong va duoc hn: " + so);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println("hn OK");
    }
}
