import org.objectweb.asm.*; import org.objectweb.asm.tree.*; import java.nio.file.*;
/** Ban 70 (quan tri 24/12: "thieu hieu ung khi chon o", "loi che khi vo game r ra game bi che") - java PatchSanh70 jy.class jp.class THU_MUC_RA
 *  jy.g(): be cao man lay ca phan nam duoi ban phim ao -> SanhGame.cao() ; jy.a() cuoi ham + jy.k() dau ham: SanhGame.xep(this, ..) ; jy.b(Graphics): logo -> SanhGame.logo
 *  jp.c(Graphics): khung o ban dang chon ve LUON (truoc chi ve tren may khong cam ung) bang SanhGame.veChonBan ; jp.g() dau ham: SanhGame.xepBan(this) */
public class PatchSanh70 implements Opcodes {
  public static void main(String[] a) throws Exception { Path r = Paths.get(a[2]);
    ClassNode c = doc(a[0]); int so = 0; String[] mo = {"f", "g", "h", "i", "j", "k"};
    for (FieldNode f : c.fields) for (String n : mo) if (f.name.equals(n) && f.desc.equals("I")) { f.access = f.access & ~ACC_PRIVATE | ACC_PUBLIC; so++; }
    for (FieldNode f : c.fields) if (f.name.equals("q") && f.desc.equals("I") || f.name.equals("l") && f.desc.equals("Lht;")) { f.access = f.access & ~ACC_PRIVATE | ACC_PUBLIC; so++; }
    if (so != 8) throw new RuntimeException("jy: truong " + so); so = 0;
    for (MethodNode m : c.methods) {
      if (m.name.equals("g") && m.desc.equals("()V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i instanceof MethodInsnNode && ((MethodInsnNode) i).name.equals("getHeight")) {          // ban may Java: H2.getHeight(Displayable)
          AbstractInsnNode t = i.getPrevious(); if (t.getOpcode() != GETSTATIC || !((FieldInsnNode) t).owner.equals("main/a")) throw new RuntimeException("jy.g"); m.instructions.remove(t);
          MethodInsnNode n = new MethodInsnNode(INVOKESTATIC, "SanhGame", "cao", "()I", false); m.instructions.set(i, n); i = n; so += 1; }
      if (m.name.equals("a") && m.desc.equals("()V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == RETURN) { goi(m, i, true); so += 10; }
      if (m.name.equals("k") && m.desc.equals("()V")) { goi(m, m.instructions.getFirst(), false); so += 100; }
      if (m.name.equals("b") && m.desc.equals("(Ljavax/microedition/lcdui/Graphics;)V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i instanceof MethodInsnNode && ((MethodInsnNode) i).name.equals("a") && ((MethodInsnNode) i).desc.equals("(Ljavax/microedition/lcdui/Graphics;II)V")) {
          MethodInsnNode k = (MethodInsnNode) i, n = new MethodInsnNode(INVOKESTATIC, "SanhGame", "logo", "(L" + k.owner + ";Ljavax/microedition/lcdui/Graphics;II)V", false); m.instructions.set(i, n); i = n; so += 1000; } }
    if (so != 1111) throw new RuntimeException("jy: " + so); ghi(c, r); System.out.println("jy: 4 cho");
    c = doc(a[1]); so = 0; String[] mp = {"o", "p", "q", "r"};
    for (FieldNode f : c.fields) for (String n : mp) if (f.name.equals(n) && (f.access & ACC_STATIC) == 0) { f.access = f.access & ~ACC_PRIVATE | ACC_PUBLIC; so++; }
    if (so != 4) throw new RuntimeException("jp: truong " + so); so = 0;
    for (MethodNode m : c.methods) {
      if (m.name.equals("g") && m.desc.equals("()V")) { InsnList l = new InsnList(); l.add(new VarInsnNode(ALOAD, 0)); l.add(new MethodInsnNode(INVOKESTATIC, "SanhGame", "xepBan", "(Ljp;)V", false)); m.instructions.insert(l); so += 1; }
      if (m.name.equals("c") && m.desc.equals("(Ljavax/microedition/lcdui/Graphics;)V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) {
        if (i.getOpcode() == GETSTATIC && ((FieldInsnNode) i).owner.equals("main/a") && ((FieldInsnNode) i).name.equals("H")) { InsnNode n = new InsnNode(ICONST_0); m.instructions.set(i, n); i = n; so += 10; }
        else if (i.getOpcode() == GETSTATIC && ((FieldInsnNode) i).owner.equals("jp") && ((FieldInsnNode) i).name.equals("i")) { AbstractInsnNode k = i; while (!(k instanceof MethodInsnNode)) k = k.getNext(); if (!((MethodInsnNode) k).name.equals("drawImage")) throw new RuntimeException("jp.c");
          m.instructions.insertBefore(k, new VarInsnNode(ALOAD, 0)); m.instructions.insertBefore(k, new FieldInsnNode(GETFIELD, "jp", "r", "S"));
          MethodInsnNode n = new MethodInsnNode(INVOKESTATIC, "SanhGame", "veChonBan", "(Ljavax/microedition/lcdui/Graphics;Ljavax/microedition/lcdui/Image;IIII)V", false); m.instructions.set(k, n); i = n; so += 100; } } }
    if (so != 111) throw new RuntimeException("jp: " + so); so = 0;
    // cao 1 hang ban khac be ngang o ban (man ngang): jp.c: ho.i / r, main.a.n / r, n / o * r, y + r / 3 ; jp.g: lan thu 2, 4, 6, 8 dung r
    for (MethodNode m : c.methods) { boolean g = m.name.equals("g") && m.desc.equals("()V"), v = m.name.equals("c") && m.desc.equals("(Ljavax/microedition/lcdui/Graphics;)V"); if (!g && !v) continue; int k = 0;
      for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == GETFIELD && ((FieldInsnNode) i).owner.equals("jp") && ((FieldInsnNode) i).name.equals("r")) {
        AbstractInsnNode s1 = i.getNext(), s2 = s1.getNext(); boolean doi = g ? k % 2 == 1 : k < 4 && k != 2 || s1.getOpcode() == ICONST_3 && s2.getOpcode() == IDIV; k++;
        if (doi) { MethodInsnNode n = new MethodInsnNode(INVOKESTATIC, "SanhGame", "caoHang", "(Ljp;)I", false); m.instructions.set(i, n); i = n; so += g ? 1 : 10; } }
      else if (g && i.getOpcode() == BIPUSH && ((IntInsnNode) i).operand == 10) { MethodInsnNode n = new MethodInsnNode(INVOKESTATIC, "SanhGame", "dem", "()I", false); m.instructions.set(i, n); i = n; so += 1000; } }
    if (so != 1000 + 4 + 70) throw new RuntimeException("jp hang: " + so); ghi(c, r); System.out.println("jp: 3 cho"); }
  static void goi(MethodNode m, AbstractInsnNode truoc, boolean luon) { InsnList l = new InsnList(); l.add(new VarInsnNode(ALOAD, 0)); l.add(new InsnNode(luon ? ICONST_1 : ICONST_0)); l.add(new MethodInsnNode(INVOKESTATIC, "SanhGame", "xep", "(Ljy;Z)V", false)); m.instructions.insertBefore(truoc, l); }
  static ClassNode doc(String f) throws Exception { ClassNode c = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(f))).accept(c, 0); return c; }
  static void ghi(ClassNode c, Path r) throws Exception { ClassWriter w = new ClassWriter(ClassWriter.COMPUTE_MAXS); c.accept(w); Files.write(r.resolve(c.name + ".class"), w.toByteArray()); }
}
