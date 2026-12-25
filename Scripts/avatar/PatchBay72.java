import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 72, chay lai lan nua cung duoc. jp.c(Graphics) (danh sach ban): ht.a(khung, x, y, lat, neo, Graphics) dau tien (hinh ban) -> KhungBan.veHinhBan(..., dl): ban 7 ghe. Java PatchBay72 VAO.class RA.class */
public class PatchBay72 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int n = 0, co = 0; String G = "Ljavax/microedition/lcdui/Graphics;";
        for (MethodNode m : cn.methods) if (m.name.equals("c") && m.desc.equals("(" + G + ")V")) for (AbstractInsnNode i = m.instructions.getFirst(), t; i != null; i = t) {
            t = i.getNext(); if (!(i instanceof MethodInsnNode)) continue; MethodInsnNode k = (MethodInsnNode) i;
            if (k.owner.equals("KhungBan")) co++;
            else if (k.owner.equals("ht") && k.name.equals("a") && k.desc.equals("(IIIII" + G + ")V") && n + co == 0) {
                AbstractInsnNode d = i; while (!(d instanceof FieldInsnNode && ((FieldInsnNode) d).owner.equals("dl") && ((FieldInsnNode) d).name.equals("b"))) d = d.getPrevious();
                int v = ((VarInsnNode) d.getPrevious()).var; m.instructions.insertBefore(i, new VarInsnNode(ALOAD, v)); m.instructions.set(i, new MethodInsnNode(INVOKESTATIC, "KhungBan", "veHinhBan", "(Lht;IIIII" + G + "Ldl;)V", false)); m.maxStack += 1; n++;
            }
        }
        if (n + co != 1) throw new RuntimeException("khong va duoc jp.c: " + n + " " + co);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println("jp OK " + n);
    }
}
