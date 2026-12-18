import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.io.*;
import java.util.*;
import java.util.zip.*;

/**
 * Va SAU CUNG tren jar da va (Bundled/Avatar258.jar): ban 63 - ma hinh rong.
 *  1) them AnhRong.class (ha phien ban lop ve 47)
 *  2) moi cho "p.c[i] ... ThuMuot.anh(S, gr) ; fx.b(S)" -> AnhRong.lay(p, i, gr)
 *  3) TuDong.tin(int, DataInputStream): dau ham "if (AnhRong.tin(sub, d)) return;"
 *  4) TpMo.tin(): ";ban=" 62 -> 63
 * Dung: java -cp asm.jar:asm-tree.jar:. PatchAnhRong vao.jar ra.jar AnhRong.class
 */
public class PatchAnhRong implements Opcodes {
    static int soLay, soTin, soBan;

    public static void main(String[] a) throws Exception {
        ZipInputStream zin = new ZipInputStream(new FileInputStream(a[0]));
        ZipOutputStream zo = new ZipOutputStream(new FileOutputStream(a[1]));
        ZipEntry e;
        byte[] buf = new byte[1 << 16];
        while ((e = zin.getNextEntry()) != null) {
            ByteArrayOutputStream bo = new ByteArrayOutputStream();
            int r;
            while ((r = zin.read(buf)) > 0) bo.write(buf, 0, r);
            byte[] data = bo.toByteArray();
            String name = e.getName();
            if (name.equals("AnhRong.class")) continue;
            if (name.endsWith(".class")) data = va(data, name);
            ZipEntry ne = new ZipEntry(name);
            zo.putNextEntry(ne);
            zo.write(data);
            zo.closeEntry();
        }
        ClassNode cn = new ClassNode();
        new ClassReader(java.nio.file.Files.readAllBytes(new File(a[2]).toPath())).accept(cn, ClassReader.SKIP_FRAMES | ClassReader.SKIP_DEBUG);
        cn.version = 47;
        ClassWriter cw = new ClassWriter(0);
        cn.accept(cw);
        zo.putNextEntry(new ZipEntry("AnhRong.class"));
        zo.write(cw.toByteArray());
        zo.closeEntry();
        zo.close();
        System.out.println("AnhRong.lay: " + soLay + " cho ; TuDong.tin: " + soTin + " ; ban 63: " + soBan);
        if (soLay < 3 || soTin != 1 || soBan != 1) throw new IllegalStateException("va thieu");
    }

    static boolean don(AbstractInsnNode n) {       // lenh "don gian" duoc phep nam giua (khong nhay, khong goi ham)
        int t = n.getType();
        if (t == AbstractInsnNode.LABEL || t == AbstractInsnNode.LINE || t == AbstractInsnNode.FRAME) return true;
        int o = n.getOpcode();
        return t == AbstractInsnNode.VAR_INSN || t == AbstractInsnNode.FIELD_INSN || t == AbstractInsnNode.INT_INSN
                || (t == AbstractInsnNode.INSN && (o == AALOAD || o == BALOAD || o == IALOAD || o == ACONST_NULL || (o >= ICONST_M1 && o <= ICONST_5)
                || o == IADD || o == ISUB));
    }

    static byte[] va(byte[] data, String name) {
        ClassNode cn = new ClassNode();
        new ClassReader(data).accept(cn, 0);
        boolean doi = false;
        for (MethodNode m : cn.methods) {
            for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext()) {
                if (!(n instanceof MethodInsnNode)) continue;
                MethodInsnNode anh = (MethodInsnNode) n;
                if (!(anh.owner.equals("ThuMuot") && anh.name.equals("anh") && anh.desc.equals("(SLgr;)S"))) continue;
                AbstractInsnNode sau = anh.getNext();
                while (sau != null && sau.getOpcode() < 0) sau = sau.getNext();
                if (!(sau instanceof MethodInsnNode) || !((MethodInsnNode) sau).owner.equals("fx") || !((MethodInsnNode) sau).name.equals("b")
                        || !((MethodInsnNode) sau).desc.equals("(S)Lf;")) continue;
                // lui: [tham so gr: 1 lenh] <- SALOAD <- [chi so] <- GETFIELD fa.c
                AbstractInsnNode p = anh.getPrevious();
                while (p != null && p.getOpcode() < 0) p = p.getPrevious();
                if (p == null || !(p.getOpcode() == ALOAD || p.getOpcode() == ACONST_NULL)) continue;
                AbstractInsnNode sa = p.getPrevious();
                while (sa != null && sa.getOpcode() < 0) sa = sa.getPrevious();
                if (sa == null || sa.getOpcode() != SALOAD) continue;
                AbstractInsnNode gf = sa.getPrevious();
                boolean ok = true;
                int dem = 0;
                while (gf != null && !(gf instanceof FieldInsnNode && gf.getOpcode() == GETFIELD && ((FieldInsnNode) gf).owner.equals("fa")
                        && ((FieldInsnNode) gf).name.equals("c") && ((FieldInsnNode) gf).desc.equals("[S"))) {
                    if (!don(gf) || ++dem > 12) { ok = false; break; }
                    gf = gf.getPrevious();
                }
                if (!ok || gf == null) continue;
                m.instructions.remove(gf);
                m.instructions.remove(sa);
                m.instructions.set(anh, new MethodInsnNode(INVOKESTATIC, "AnhRong", "lay", "(Lfa;ILgr;)Lf;", false));
                AbstractInsnNode moi = sau.getPrevious();
                m.instructions.remove(sau);
                n = moi;
                soLay++;
                doi = true;
                System.out.println("  lay: " + name + " " + m.name + m.desc);
            }
            if (cn.name.equals("TuDong") && m.name.equals("tin") && m.desc.equals("(ILjava/io/DataInputStream;)V")) {
                InsnList l = new InsnList();
                LabelNode tiep = new LabelNode();
                l.add(new VarInsnNode(ILOAD, 0));
                l.add(new VarInsnNode(ALOAD, 1));
                l.add(new MethodInsnNode(INVOKESTATIC, "AnhRong", "tin", "(ILjava/io/DataInputStream;)Z", false));
                l.add(new JumpInsnNode(IFEQ, tiep));
                l.add(new InsnNode(RETURN));
                l.add(tiep);
                m.instructions.insert(l);
                soTin++;
                doi = true;
            }
            if (cn.name.equals("TpMo") && m.name.equals("tin") && m.desc.equals("()Ljava/lang/String;")) {
                for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext()) {
                    if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) {
                        AbstractInsnNode k = n.getNext();
                        while (k != null && !(k instanceof IntInsnNode)) k = k.getNext();
                        if (k != null && ((IntInsnNode) k).operand == 62) {
                            ((IntInsnNode) k).operand = 63;
                            soBan++;
                            doi = true;
                        }
                    }
                }
            }
        }
        if (!doi) return data;
        ClassWriter cw = new ClassWriter(0);
        cn.accept(cw);
        return cw.toByteArray();
    }
}
