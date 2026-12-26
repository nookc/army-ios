import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** ban 74: go.a(II)V nhanh 2 (bam con vat): sau "new fd" (o Bán) loi goi go.a(Vector) -> ThuVat.mo(Vector). Dung: PatchThuVat74 go.class ra.class */
public class PatchThuVat74 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0;
        for (MethodNode m : cn.methods) {
            if (!m.name.equals("a") || !m.desc.equals("(II)V")) continue;
            boolean fd = false;
            for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext()) {
                if (n instanceof TypeInsnNode && n.getOpcode() == NEW && ((TypeInsnNode) n).desc.equals("fd")) fd = true;
                if (fd && n instanceof MethodInsnNode) { MethodInsnNode g = (MethodInsnNode) n; if (g.owner.equals("go") && g.name.equals("a") && g.desc.equals("(Ljava/util/Vector;)V")) { g.owner = "ThuVat"; g.name = "mo"; so++; fd = false; } }
            }
        }
        if (so != 1) throw new RuntimeException("go: khong thay cho va (" + so + ")");
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println("go OK");
    }
}
