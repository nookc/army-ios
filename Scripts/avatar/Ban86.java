import org.objectweb.asm.*;
import org.objectweb.asm.tree.*;
import java.nio.file.*;
import java.util.*;
/** Ban 86: TpMo ";ban=" 85 -> 86 ; cc: cay to (hinh 243) ve qua CayTo ; es, GameMidlet: bo ten, so may, duong dan cua hang cu */
public class Ban86 implements Opcodes {
    static final Map<String, String> CHU = new HashMap<>();
    static {
        CHU.put("19006610", "");                                                                       // dong "Hotline: ..." va nut goi tu an khi rong
        CHU.put("http://wap.teamobi.com/faqs.php?provider=", "https://avatar250new.com/?hoi=");
        CHU.put("http://wap.teamobi.com?info=checkupdate&game=8&version=2.5.8&provider=", "https://avatar250new.com/?tai=");
        CHU.put("http://teamobi.com/dieukhoan.htm", "https://avatar250new.com/");
        for (String s : new String[]{"http://teamobi.com/srvips/avatar2.txt", "http://teamobi.com/srvips/avatarinterd2.txt", "http://trochoididong.us/srvips/avatar_C.txt", "http://trochoididong.us/srvips/avatarinter_C.txt"}) CHU.put(s, "");   // danh sach may chu cua hang cu: khong tai nua
    }
    public static void main(String[] a) throws Exception {
        ClassNode cn = new ClassNode(); new ClassReader(Files.readAllBytes(Paths.get(a[0]))).accept(cn, 0); int so = 0, can;
        if (cn.name.equals("TpMo")) {
            can = 1;
            for (MethodNode m : cn.methods) for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
                if (n instanceof LdcInsnNode && ";ban=".equals(((LdcInsnNode) n).cst)) { AbstractInsnNode q = n.getNext(); while (q != null && !(q instanceof IntInsnNode)) q = q.getNext(); if (q != null && ((IntInsnNode) q).operand == 85) { ((IntInsnNode) q).operand = 86; so++; } }
        } else if (cn.name.equals("cc")) {
            can = 1;
            for (MethodNode m : cn.methods) for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
                if (n instanceof IntInsnNode && ((IntInsnNode) n).operand == 243) {
                    AbstractInsnNode x = tiep(n), y = tiep(x), k = tiep(y), g = tiep(k);
                    if (!(x instanceof VarInsnNode) || !(y instanceof VarInsnNode) || !(k instanceof IntInsnNode) || ((IntInsnNode) k).operand != 33 || !(g instanceof MethodInsnNode) || !"fx".equals(((MethodInsnNode) g).owner)) continue;
                    m.instructions.remove(k); m.instructions.set(g, new MethodInsnNode(INVOKESTATIC, "CayTo", "ve", "(Ljavax/microedition/lcdui/Graphics;II)V", false)); AbstractInsnNode t = x.getPrevious(); m.instructions.remove(n); n = t == null ? m.instructions.getFirst() : x; so++;
                }
        } else {
            can = cn.name.equals("es") ? 6 : 4;
            for (MethodNode m : cn.methods) for (AbstractInsnNode n = m.instructions.getFirst(); n != null; n = n.getNext())
                if (n instanceof LdcInsnNode && ((LdcInsnNode) n).cst instanceof String) { String s = (String) ((LdcInsnNode) n).cst; if (CHU.containsKey(s)) { ((LdcInsnNode) n).cst = CHU.get(s); so++; } else if (s.contains("tài khoản Team")) { ((LdcInsnNode) n).cst = s.replace("tài khoản Team", "tài khoản Avatar"); so++; } }
        }
        if (so != can && !(a.length > 2 && so == Integer.parseInt(a[2]))) throw new RuntimeException("khong va duoc " + cn.name + ": " + so + " / " + can);
        ClassWriter cw = new ClassWriter(0); cn.accept(cw); Files.write(Paths.get(a[1]), cw.toByteArray()); System.out.println(cn.name + " OK " + so + " cho, phien ban " + (cn.version & 0xffff));
    }
    static AbstractInsnNode tiep(AbstractInsnNode n) { do n = n.getNext(); while (n != null && n.getOpcode() < 0); return n; }
}
