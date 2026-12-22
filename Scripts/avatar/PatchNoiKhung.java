import org.objectweb.asm.*; import org.objectweb.asm.tree.*;
import java.nio.file.*; import java.util.*;
/** Ban 66 - NOI KHUNG: (1) bo dem hoat hinh game goc tang trong luc VE chi tang o khung chinh cua nhip (NoiKhung.phu == false) ; (2) moi lan cham / bam phim: NoiKhung.cham().
 *  java PatchNoiKhung THU_MUC_LOP_GOC THU_MUC_RA */
public class PatchNoiKhung {
  // lop | ham | cac truong
  static final String[] DS = { "bb|a|bb.a", "cy|a|cy.p", "dm|b|dm.f", "dp|a|dp.M", "ea|b|kb.e", "ei|b|ei.C", "ek|e|hn.ag", "go|b|go.bc", "gw|b|gw.n", "hm|a|hm.i,hm.h", "ja|b|ja.aC", "kg|b|dr.b,kg.bd", "ba|a|dn.h,dn.i" };
  public static void main(String[] a) throws Exception {
    Path v = Paths.get(a[0]), r = Paths.get(a[1]); Files.createDirectories(r);
    for (String s : DS) { String[] p = s.split("\\|"); Set<String> tr = new HashSet<>(Arrays.asList(p[2].split(",")));
      ClassReader cr = new ClassReader(Files.readAllBytes(v.resolve(p[0] + ".class"))); ClassNode c = new ClassNode(); cr.accept(c, 0); int so = 0;
      for (MethodNode m : c.methods) { if (!m.name.equals(p[1]) || !m.desc.contains("Ljavax/microedition/lcdui/Graphics;")) continue;
        for (AbstractInsnNode i = m.instructions.getFirst(); i != null; ) { AbstractInsnNode ke = i.getNext();
          if ((i.getOpcode() == Opcodes.PUTFIELD || i.getOpcode() == Opcodes.PUTSTATIC) && tr.contains(((FieldInsnNode) i).owner + "." + ((FieldInsnNode) i).name)) {
            LabelNode bo = new LabelNode(), xong = new LabelNode();
            m.instructions.insertBefore(i, new FieldInsnNode(Opcodes.GETSTATIC, "NoiKhung", "phu", "Z")); m.instructions.insertBefore(i, new JumpInsnNode(Opcodes.IFNE, bo));
            InsnList l = new InsnList(); l.add(new JumpInsnNode(Opcodes.GOTO, xong)); l.add(bo); l.add(new InsnNode(i.getOpcode() == Opcodes.PUTFIELD ? Opcodes.POP2 : Opcodes.POP)); l.add(xong); m.instructions.insert(i, l); so++; }
          i = ke; } }
      if (so == 0) throw new RuntimeException("khong thay " + s);
      ghi(c, r); System.out.println(s + ": " + so + " cho"); }
    ClassNode c = new ClassNode(); new ClassReader(Files.readAllBytes(v.resolve("main/a.class"))).accept(c, 0); int so = 0;
    for (MethodNode m : c.methods) if ((m.name.equals("keyPressed") && m.desc.equals("(I)V")) || (m.name.equals("pointerPressed") && m.desc.equals("(II)V")) || (m.name.equals("pointerDragged") && m.desc.equals("(II)V"))) { m.instructions.insert(new MethodInsnNode(Opcodes.INVOKESTATIC, "NoiKhung", "cham", "()V", false)); so++; }
    if (so < 2) throw new RuntimeException("main/a: " + so); ghi(c, r); System.out.println("main/a: " + so + " cho");
  }
  static void ghi(ClassNode c, Path r) throws Exception { // cung dang ban: giu nguyen cach kiem kieu cu cua lop (khong co StackMapTable thi khong them)
    boolean cu = (c.version & 0xFFFF) < 50; ClassWriter w = new ClassWriter(cu ? ClassWriter.COMPUTE_MAXS : ClassWriter.COMPUTE_FRAMES) { protected String getCommonSuperClass(String x, String y) { return "java/lang/Object"; } };
    c.accept(w); Path f = r.resolve(c.name + ".class"); Files.createDirectories(f.getParent()); Files.write(f, w.toByteArray()); }
}
