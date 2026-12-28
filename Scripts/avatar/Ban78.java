import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
/** Ban 78: TpMo.tin() ";ban=" 77 -> 78 ; ae, ea, o, p (ban do thanh pho): them khu Chien truong sinh ton (BanDoTp) */
public class Ban78 implements Opcodes {
    static final String G = "Ljavax/microedition/lcdui/Graphics;", I = "Ljavax/microedition/lcdui/Image;";
    static MethodInsnNode tinh(String ten, String kieu) { return new MethodInsnNode(INVOKESTATIC, "BanDoTp", ten, kieu, false); }
    static boolean goi(AbstractInsnNode n, String lop, String ten, String kieu) { return n instanceof MethodInsnNode && ((MethodInsnNode) n).owner.equals(lop) && ((MethodInsnNode) n).name.equals(ten) && ((MethodInsnNode) n).desc.equals(kieu); }
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0, can = 1;
        for (MethodNode m : cn.methods) {
            InsnList L = m.instructions; String k = cn.name + "." + m.name + m.desc;
            if (k.equals("TpMo.tin()Ljava/lang/String;")) {
                for (AbstractInsnNode n = L.getFirst(); n != null; n = n.getNext())
                    if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode q = n.getNext(); while (q != null && !(q instanceof IntInsnNode)) q = q.getNext();
                        if (q != null && ((IntInsnNode) q).operand == 77) { ((IntInsnNode) q).operand = 78; so++; } }
            } else if (k.equals("ae.t()V")) {
                String d = "(Lht;[BLjava/util/Vector;BILby;)V";
                for (AbstractInsnNode n : L.toArray()) if (goi(n, "ea", "a", d)) { L.set(n, tinh("mo", "(Lea;" + d.substring(1))); so++; }
            } else if (k.equals("p.a()V")) {
                InsnList t = new InsnList(); LabelNode l = new LabelNode(); t.add(tinh("vao", "()Z")); t.add(new JumpInsnNode(IFEQ, l)); t.add(new InsnNode(RETURN)); t.add(l); L.insert(t); so++;
            } else if (k.equals("o.a()V")) {
                for (AbstractInsnNode n : L.toArray()) if (n.getOpcode() == PUTFIELD && ((FieldInsnNode) n).owner.equals("ea") && ((FieldInsnNode) n).name.equals("e")) { L.set(n, tinh("oMoi", "(Lea;I)V")); so++; }
            } else if (k.equals("fx.b(S)Lf;")) {                         // hinh 16 bit: xem trong kho cua may truoc roi moi hoi may chu
                for (AbstractInsnNode n : L.toArray()) if (goi(n, "cx", "c", "(S)V")) { L.set(n, new MethodInsnNode(INVOKESTATIC, "KhoAnh", "hep", "(Lcx;S)V", false)); so++; }
            } else if (cn.name.equals("ce")) {                           // tin -98: fx.i.put("" + ma, new f(aw.a(b))) -> KhoAnh.nhanHep(ma, b)
                for (AbstractInsnNode n : L.toArray()) {
                    if (n.getOpcode() != GETSTATIC || !((FieldInsnNode) n).owner.equals("fx") || !((FieldInsnNode) n).name.equals("i")) continue;
                    AbstractInsnNode q = n; int ma = -1, b = -1; boolean giai = false; java.util.List<AbstractInsnNode> bo = new java.util.ArrayList<>();
                    for (; q != null && !goi(q, "java/util/Hashtable", "put", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;"); q = q.getNext()) { bo.add(q); if (q.getOpcode() == ILOAD) ma = ((VarInsnNode) q).var; if (q.getOpcode() == ALOAD) b = ((VarInsnNode) q).var; giai |= goi(q, "aw", "a", "([B)" + I); if (q instanceof LabelNode && q != n) { } if (q instanceof JumpInsnNode) throw new RuntimeException("ce: co nhay trong doan -98"); }
                    if (q == null || !giai || ma < 0 || b < 0) continue; bo.add(q); AbstractInsnNode p = q.getNext(); while (p.getOpcode() < 0) p = p.getNext(); if (p.getOpcode() != POP) throw new RuntimeException("ce: thieu pop"); bo.add(p);
                    InsnList t = new InsnList(); t.add(new VarInsnNode(ILOAD, ma)); t.add(new VarInsnNode(ALOAD, b)); t.add(new MethodInsnNode(INVOKESTATIC, "KhoAnh", "nhanHep", "(S[B)V", false)); L.insertBefore(n, t);
                    for (AbstractInsnNode x : bo) if (x.getOpcode() >= 0) L.remove(x); so++;
                }
            } else if (k.equals("ea.b(" + G + ")V")) {
                can = 3; int ve = 0; boolean lat = false;
                for (AbstractInsnNode n : L.toArray()) {
                    if (!lat && n.getOpcode() == IF_ICMPLT) { lat = true; InsnList t = new InsnList(); t.add(new VarInsnNode(ALOAD, 0)); t.add(new VarInsnNode(ALOAD, 1)); t.add(tinh("nen", "(Lea;" + G + ")V")); L.insert(n, t); so++; }
                    if (goi(n, "ht", "a", "(IIIII" + G + ")V")) { L.set(n, tinh("ghim", "(Lht;IIIII" + G + ")V")); so++; }
                    if ((goi(n, "javax/microedition/lcdui/Graphics", "drawImage", "(" + I + "III)V") || goi(n, "H2", "drawImage", "(" + G + I + "III)V")) && ve++ == 1) { L.set(n, tinh("dau", "(" + G + I + "III)V")); so++; }
                }
            }
            m.maxStack += 2;
        }
        if (so != can) throw new RuntimeException("khong va duoc " + cn.name + ": " + so);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK phien ban " + (cn.version & 0xffff));
    }
}
