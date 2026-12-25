import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 72, chay lai lan nua cung duoc.
 *  fj.a (khung "Xem thong tin"): hn.a(Graphics, x, y, boolean) -> KeyTap.veNguoiHoSo(...): nguoi mac do cao (canh 5S) khong bi cat ngang o mep tren.
 *  fz (ruong do), e (dang mac): fx.a(ld) ngay sau chu loai -> KeyTap.tenRuong / tenMac: khong lap chu loai ("ao Ao ...").
 *  dp.a (cua so co luoi mon, trang KHONG co nguoi thu do): khung chu rong c + 5 -> c - 15 (o ? 80 : 0 -> o ? 80 : 20): ten dai ("Hao quang Lac Hong Trong Dong SSSSS") chay chu trong khung, khong tran ra ngoai vien (man 320x240, 240x320, 176x220). */
public class PatchHoSo72 implements Opcodes {
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int n1 = 0, co = 0; String G = "Ljavax/microedition/lcdui/Graphics;", T = "(Lld;)Ljava/lang/String;", H = cn.name.equals("fz") ? "tenRuong" : "tenMac";
        if (cn.name.equals("dp")) { for (MethodNode m : cn.methods) if (m.name.equals("a") && m.desc.equals("(" + G + ")V")) for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext()) {
            if (n.getOpcode() != BIPUSH || ((IntInsnNode) n).operand != 80 || n.getNext().getOpcode() != GOTO) continue;
            AbstractInsnNode k = n.getNext().getNext(); while (k.getOpcode() < 0) k = k.getNext();                    // nhanh "khong co nguoi": iconst_0
            if (k.getOpcode() == BIPUSH && ((IntInsnNode) k).operand == 20) co++; else if (k.getOpcode() == ICONST_0) { m.instructions.set(k, new IntInsnNode(BIPUSH, 20)); n1++; }
        } } else for (MethodNode m : cn.methods) for (AbstractInsnNode n = m.instructions.getFirst(), t; n != null; n = t) {
            t = n.getNext(); if (!(n instanceof MethodInsnNode)) continue; MethodInsnNode k = (MethodInsnNode) n;
            if (k.owner.equals("KeyTap") && (k.name.equals("veNguoiHoSo") || k.name.equals("tenRuong") || k.name.equals("tenMac"))) co++;
            else if (cn.name.equals("fj") && m.name.equals("a") && m.desc.equals("(" + G + "II)V") && k.getOpcode() == INVOKEVIRTUAL && k.owner.equals("hn") && k.desc.equals("(" + G + "IIZ)V")) { m.instructions.set(n, new MethodInsnNode(INVOKESTATIC, "KeyTap", "veNguoiHoSo", "(Lhn;" + G + "IIZ)V", false)); n1++; }
            else if ((cn.name.equals("fz") || cn.name.equals("e")) && k.getOpcode() == INVOKESTATIC && k.owner.equals("fx") && k.name.equals("a") && k.desc.equals(T)) { m.instructions.set(n, new MethodInsnNode(INVOKESTATIC, "KeyTap", H, T, false)); n1++; }
        }
        if (n1 + co != 1) throw new RuntimeException("khong va duoc " + cn.name + ": " + n1 + " " + co);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK " + n1);
    }
}
