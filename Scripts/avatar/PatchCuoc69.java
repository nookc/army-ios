import java.nio.file.*; import java.util.*; import org.objectweb.asm.*; import org.objectweb.asm.tree.*;
/** ban 69: kx (phong cho moi tro choi) - o "So tien cuoc": Integer.parseInt(String) -> KhoO.soTien(String). Dung: PatchCuoc69 kx.class ra.class */
public class PatchCuoc69 {
    public static void main(String[] a) throws Exception {
        ClassNode c = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(c, 0); int n = 0;
        for (MethodNode m : c.methods) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext())
            if (i instanceof MethodInsnNode && ((MethodInsnNode) i).owner.equals("java/lang/Integer") && ((MethodInsnNode) i).name.equals("parseInt")) {
                MethodInsnNode g = new MethodInsnNode(Opcodes.INVOKESTATIC, "KhoO", "soTien", "(Ljava/lang/String;)I", false); m.instructions.set(i, g); i = g; n++;
            }
        if (n != 1) throw new RuntimeException("khong dung cho: " + n);
        ClassWriter w = new ClassWriter(0); c.accept(w); Files.write(Paths.get(a[1]), w.toByteArray()); System.out.println("va kx: " + n);
    }
}
