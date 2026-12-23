import org.objectweb.asm.*; import org.objectweb.asm.tree.*; import java.nio.file.*;
/** Va de app nhan tro moi (ae.i 4, 5, 6): 1 + 2 bat buoc, 3 + 4 cho dep: java PatchTro67 THU_MUC_LOP_GOC THU_MUC_RA */
public class PatchTro67 implements Opcodes {
  public static void main(String[] a) throws Exception { Path v = Paths.get(a[0]), r = Paths.get(a[1]); Files.createDirectories(r);
    // 1) ae.m(): "cx.a().b(n)" -> "cx.a().b(KhungBan.maTro(n, ae.i))"
    ClassNode c = doc(v, "ae"); int so = 0;
    for (MethodNode m : c.methods) if (m.name.equals("m") && m.desc.equals("()V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext())
      if (i.getOpcode() == INVOKEVIRTUAL && ((MethodInsnNode) i).owner.equals("cx") && ((MethodInsnNode) i).name.equals("b") && ((MethodInsnNode) i).desc.equals("(I)V")) {
        m.instructions.insertBefore(i, new FieldInsnNode(GETSTATIC, "ae", "i", "B")); m.instructions.insertBefore(i, new MethodInsnNode(INVOKESTATIC, "KhungBan", "maTro", "(II)I", false)); so++; }
    if (so != 1) throw new RuntimeException("ae.m: " + so); ghi(c, r); System.out.println("ae.m: 1 cho");
    // 2) kn.a(jr), lenh 61: nhanh default cua switch {3, 7, 21, 22} (return) -> if (KhungBan.moTro(by)) goto duoi chung (Xin cho + xin danh sach phong)
    c = doc(v, "kn"); so = 0;
    for (MethodNode m : c.methods) if (m.name.equals("a") && m.desc.equals("(Ljr;)V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i instanceof LookupSwitchInsnNode && ((LookupSwitchInsnNode) i).keys.equals(java.util.Arrays.asList(3, 7, 21, 22))) {
        LookupSwitchInsnNode s = (LookupSwitchInsnNode) i; AbstractInsnNode st = i.getPrevious(); if (st.getOpcode() != ISTORE) throw new RuntimeException("kn: khong thay istore"); int bien = ((VarInsnNode) st).var;
        AbstractInsnNode go = ((LabelNode) s.labels.get(0)); while (go.getOpcode() != GOTO) go = go.getNext(); LabelNode duoi = ((JumpInsnNode) go).label;
        InsnList l = new InsnList(); l.add(new VarInsnNode(ILOAD, bien)); l.add(new MethodInsnNode(INVOKESTATIC, "KhungBan", "moTro", "(I)Z", false)); l.add(new JumpInsnNode(IFNE, duoi)); m.instructions.insert(s.dflt, l); so++; }
    if (so != 1) throw new RuntimeException("kn.a: " + so); System.out.println("kn.a(jr) lenh 61: 1 cho");
    // 3) (tuy chon) kn.a(jr), lenh 7: chu muc cuoc cua danh sach ban "main.a.b(int)" -> "KhungBan.gonTien(int)" (20.000.000 -> 20tr): o ban rong 80 diem khong de len so ban
    so = 0; for (MethodNode m : c.methods) if (m.name.equals("a") && m.desc.equals("(Ljr;)V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == INVOKESTATIC && ((MethodInsnNode) i).owner.equals("main/a") && ((MethodInsnNode) i).name.equals("b") && ((MethodInsnNode) i).desc.equals("(I)Ljava/lang/String;")) { ((MethodInsnNode) i).owner = "KhungBan"; ((MethodInsnNode) i).name = "gonTien"; so++; }
    if (so != 1) throw new RuntimeException("kn.a lenh 7: " + so); System.out.println("kn.a(jr) lenh 7: 1 cho");
    // 4) (nen lam) kn.a(jr), lenh 52: chu tien bay "kx.c(int, int)" -> "KhungBan.bayTien(int, int)": khong bi cat o ghe sat mep, khong loi o ghe thu 5 luc cho
    so = 0; for (MethodNode m : c.methods) if (m.name.equals("a") && m.desc.equals("(Ljr;)V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == INVOKESTATIC && ((MethodInsnNode) i).owner.equals("kx") && ((MethodInsnNode) i).name.equals("c") && ((MethodInsnNode) i).desc.equals("(II)V")) { ((MethodInsnNode) i).owner = "KhungBan"; ((MethodInsnNode) i).name = "bayTien"; so++; }
    if (so != 1) throw new RuntimeException("kn.a lenh 52: " + so); ghi(c, r); System.out.println("kn.a(jr) lenh 52: 1 cho");
    // 5) gw.b(): lung la bai to 0xF802D8 roi xoa mau 0xFF00DD (chi khop tren man 16 bit) -> app con 4 cham hong o goc la bai up. Dung chung 1 mau 0xFF00FF
    c = doc(v, "gw"); so = 0;
    for (MethodNode m : c.methods) if (m.name.equals("b") && m.desc.equals("()V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i instanceof LdcInsnNode && (Integer.valueOf(-523560).equals(((LdcInsnNode) i).cst) || Integer.valueOf(-65315).equals(((LdcInsnNode) i).cst))) { ((LdcInsnNode) i).cst = Integer.valueOf(0xFFFF00FF); so++; }
    if (so != 2) throw new RuntimeException("gw.b: " + so); ghi(c, r); System.out.println("gw.b: 2 cho");
    // 6) kx.b / kx.e (phong cho): "String.valueOf(muc cuoc)" + "xu" -> KhungBan.tienPhong: 20000000XU -> 20.000.000 xu (moi tro)
    c = doc(v, "kx"); so = 0;
    for (MethodNode m : c.methods) if ((m.name.equals("b") || m.name.equals("e")) && m.desc.equals("(Ljavax/microedition/lcdui/Graphics;)V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == INVOKESTATIC && ((MethodInsnNode) i).owner.equals("java/lang/String") && ((MethodInsnNode) i).name.equals("valueOf") && ((MethodInsnNode) i).desc.equals("(I)Ljava/lang/String;")) { ((MethodInsnNode) i).owner = "KhungBan"; ((MethodInsnNode) i).name = "tienPhong"; so++; }
    if (so != 2) throw new RuntimeException("kx: " + so); ghi(c, r); System.out.println("kx: 2 cho");
    // 7) dh.b(String, int) (xuong dong moi noi): cau ket thuc bang tu 1 chu ("... ban oi a") ma tu do roi xuong dong moi thi mat luon ("if (n3 == n2 - 1) break") -> them dong cuoi truoc khi thoat
    c = doc(v, "dh"); so = 0;
    for (MethodNode m : c.methods) if (m.name.equals("b") && m.desc.equals("(Ljava/lang/String;I)Ljava/util/Vector;")) {
      AbstractInsnNode cuoi = null; for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == IF_ICMPEQ) cuoi = i;      // lenh nhay cuoi cung: n3 == n2 - 1 -> thoat
      AbstractInsnNode d = cuoi; int[] ma = {ISUB, ICONST_1, ILOAD, ILOAD}; int n3 = -1; for (int k = 0; k < 4; k++) { do d = d.getPrevious(); while (d.getOpcode() < 0); if (d.getOpcode() != ma[k]) throw new RuntimeException("dh.b: khong khop"); n3 = k == 3 ? ((VarInsnNode) d).var : -1; }
      if (n3 != 6) throw new RuntimeException("dh.b: bien " + n3); LabelNode ra = ((JumpInsnNode) cuoi).label, moi = new LabelNode(); ((JumpInsnNode) cuoi).label = moi;
      InsnList l = new InsnList(); l.add(moi); AbstractInsnNode q = d; while (q != null && !(q instanceof FrameNode)) q = q.getPrevious();                                  // khung ngan xep (may Java: StackMap) giong cho ngay truoc lenh so sanh
      if (q != null) { FrameNode g = (FrameNode) q; l.add(new FrameNode(F_NEW, g.local.size(), g.local.toArray(), g.stack == null ? 0 : g.stack.size(), g.stack == null ? new Object[0] : g.stack.toArray())); }
      l.add(new VarInsnNode(ALOAD, 1)); l.add(new VarInsnNode(ILOAD, 6)); l.add(new MethodInsnNode(INVOKEVIRTUAL, "java/lang/String", "charAt", "(I)C", false)); l.add(new IntInsnNode(BIPUSH, 32)); l.add(new JumpInsnNode(IF_ICMPEQ, ra));
      l.add(new VarInsnNode(ALOAD, 3)); l.add(new VarInsnNode(ALOAD, 1)); l.add(new VarInsnNode(ILOAD, 6)); l.add(new MethodInsnNode(INVOKEVIRTUAL, "java/lang/String", "substring", "(I)Ljava/lang/String;", false)); l.add(new MethodInsnNode(INVOKEVIRTUAL, "java/util/Vector", "addElement", "(Ljava/lang/Object;)V", false)); l.add(new JumpInsnNode(GOTO, ra));
      m.instructions.insert(m.instructions.getLast(), l); so++; }
    if (so != 1) throw new RuntimeException("dh: " + so); ghi(c, r); System.out.println("dh: 1 cho");
    // 8) jy.a(): khoang cach 2 hang bieu tuong o sanh: khung vang cua o dang chon de len ten tro o hang tren -> SanhGame.hang(i)
    c = doc(v, "jy"); so = 0;
    for (MethodNode m : c.methods) if (m.name.equals("a") && m.desc.equals("()V")) for (AbstractInsnNode i = m.instructions.getFirst(); i != null; i = i.getNext()) if (i.getOpcode() == PUTFIELD && ((FieldInsnNode) i).owner.equals("jy") && ((FieldInsnNode) i).name.equals("i") && ((FieldInsnNode) i).desc.equals("I")) { m.instructions.insertBefore(i, new MethodInsnNode(INVOKESTATIC, "SanhGame", "hang", "(I)I", false)); so++; }
      else if (i.getOpcode() == PUTFIELD && ((FieldInsnNode) i).owner.equals("jy") && ((FieldInsnNode) i).name.equals("j") && ((FieldInsnNode) i).desc.equals("I")) { m.instructions.insertBefore(i, new MethodInsnNode(INVOKESTATIC, "SanhGame", "cot", "(I)I", false)); so++; }
      else if (i.getOpcode() == PUTFIELD && ((FieldInsnNode) i).owner.equals("jy") && ((FieldInsnNode) i).name.equals("g") && ((FieldInsnNode) i).desc.equals("I")) { m.instructions.insertBefore(i, new MethodInsnNode(INVOKESTATIC, "SanhGame", "hangDau", "(I)I", false)); so++; }   // ban 68: 9 - 10 tro = 3 hang tren man hep
    if (so != 3) throw new RuntimeException("jy: " + so); ghi(c, r); System.out.println("jy: 3 cho"); }
  static ClassNode doc(Path v, String n) throws Exception { ClassNode c = new ClassNode(); new ClassReader(Files.readAllBytes(v.resolve(n + ".class"))).accept(c, 0); return c; }
  static void ghi(ClassNode c, Path r) throws Exception { ClassWriter w = new ClassWriter(ClassWriter.COMPUTE_MAXS); c.accept(w); Files.write(r.resolve(c.name + ".class"), w.toByteArray()); }
}
