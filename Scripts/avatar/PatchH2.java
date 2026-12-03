import org.objectweb.asm.ClassReader;
import org.objectweb.asm.ClassWriter;
import org.objectweb.asm.Opcodes;
import org.objectweb.asm.tree.AbstractInsnNode;
import org.objectweb.asm.tree.ClassNode;
import org.objectweb.asm.tree.InsnList;
import org.objectweb.asm.tree.MethodInsnNode;
import org.objectweb.asm.tree.MethodNode;
import org.objectweb.asm.tree.VarInsnNode;

import java.io.ByteArrayOutputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

/**
 * JAR NET CAO cho ban J2ME (chay SAU buildjar NONATIVE=1, TRUOC PatchSv / DoiMayChu):
 *   java PatchH2 vao.jar ra.jar
 * Doi moi loi goi ve / anh / kich thuoc man hinh cua javax.microedition.lcdui trong moi lop (tru H2, H2C, FishGame* va GoChu - o go
 * chat / chu phong to ma ban ban ca goi bang toa do that; thanh go cua GoChu chi ve tren app, jar J2ME dung hop nhap cua may)
 * sang ham tinh cung ten cua H2 (xem H2.java), chia doi toa do cham o lop Canvas chinh, them tep danh dau "/h2.cfg".
 * Loi goi lcdui nao CHUA co ham thay ma dung toa do -> dung build (khong de sot lenh ve sai ty le).
 */
public class PatchH2 {
    static final String P = "javax/microedition/lcdui/";
    static final String G = "L" + P + "Graphics;", I = "L" + P + "Image;", F = "L" + P + "Font;", D = "L" + P + "Displayable;";

    public static void main(String[] a) throws Exception {
        ZipFile z = new ZipFile(a[0]);
        Map<String, String> cha = new HashMap<String, String>();
        List<String> ten = new ArrayList<String>();
        for (Enumeration<? extends ZipEntry> e = z.entries(); e.hasMoreElements();) {
            ZipEntry ze = e.nextElement();
            ten.add(ze.getName());
            if (ze.getName().endsWith(".class")) {
                ClassReader cr = new ClassReader(doc(z.getInputStream(ze)));
                cha.put(cr.getClassName(), cr.getSuperName());
            }
        }
        // ham cua Graphics / Image / Font duoc thay (ten + mo ta goc); con lai phai nam trong danh sach "khong can doi"
        Set<String> gThay = new HashSet<String>(java.util.Arrays.asList(
                "drawImage(" + I + "III)V", "drawRegion(" + I + "IIIIIIII)V", "drawString(Ljava/lang/String;III)V", "fillRect(IIII)V",
                "drawRect(IIII)V", "drawLine(IIII)V", "fillRoundRect(IIIIII)V", "drawRoundRect(IIIIII)V", "fillArc(IIIIII)V",
                "drawArc(IIIIII)V", "fillTriangle(IIIIII)V", "drawRGB([IIIIIIIZ)V", "setClip(IIII)V", "clipRect(IIII)V",
                "translate(II)V", "getClipX()I", "getClipY()I", "getClipWidth()I", "getClipHeight()I", "getTranslateX()I",
                "getTranslateY()I"));
        Set<String> gGiu = new HashSet<String>(java.util.Arrays.asList("setColor(I)V", "setColor(III)V", "getColor()I",
                "setFont(" + F + ")V", "getFont()" + F, "setStrokeStyle(I)V", "getStrokeStyle()I"));
        Set<String> iThay = new HashSet<String>(java.util.Arrays.asList("getWidth()I", "getHeight()I", "getRGB([IIIIIII)V",
                "createImage(II)" + I, "createImage(Ljava/lang/String;)" + I, "createImage([BII)" + I,
                "createImage(" + I + "IIIII)" + I, "createRGBImage([IIIZ)" + I));
        Set<String> iGiu = new HashSet<String>(java.util.Arrays.asList("getGraphics()" + G, "isMutable()Z"));
        Set<String> fThay = new HashSet<String>(java.util.Arrays.asList("getHeight()I", "stringWidth(Ljava/lang/String;)I", "getFont(III)" + F));
        TreeMap<String, Integer> dem = new TreeMap<String, Integer>();
        ZipOutputStream zo = new ZipOutputStream(new FileOutputStream(a[1]));
        zo.setLevel(9);
        int cham = 0;
        for (String n : ten) {
            byte[] d = doc(z.getInputStream(z.getEntry(n)));
            if (n.equals("h2.cfg")) {
                continue;
            }
            boolean lop = n.endsWith(".class");
            String tl = lop ? n.substring(0, n.length() - 6) : "";
            if (lop && !tl.equals("H2") && !tl.equals("H2C") && !tl.equals("FishGame") && !tl.startsWith("FishGame$") && !tl.equals("GoChu")) {
                ClassNode cn = new ClassNode();
                new ClassReader(d).accept(cn, 0);
                boolean doi = false;
                boolean laCanvas = laCon(cha, cn.name, P + "Canvas");
                for (MethodNode mn : cn.methods) {
                    if (laCanvas && mn.desc.equals("(II)V") && (mn.name.equals("pointerPressed") || mn.name.equals("pointerReleased")
                            || mn.name.equals("pointerDragged") || mn.name.equals("sizeChanged")) && mn.instructions.size() > 0) {
                        InsnList il = new InsnList();
                        for (int i = 1; i <= 2; i++) {
                            il.add(new VarInsnNode(Opcodes.ILOAD, i));
                            il.add(new MethodInsnNode(Opcodes.INVOKESTATIC, "H2", "d", "(I)I", false));
                            il.add(new VarInsnNode(Opcodes.ISTORE, i));
                        }
                        mn.instructions.insert(il);
                        doi = true;
                        cham++;
                        dem.merge("CHAM " + cn.name + "." + mn.name, 1, Integer::sum);
                    }
                    for (AbstractInsnNode in : mn.instructions.toArray()) {
                        if (!(in instanceof MethodInsnNode)) {
                            continue;
                        }
                        MethodInsnNode m = (MethodInsnNode) in;
                        String goc = goc(cha, m.owner);
                        if (goc == null || !goc.startsWith(P)) {
                            continue;
                        }
                        String k = m.name + m.desc, lp = goc.substring(P.length());
                        boolean tinh = m.getOpcode() == Opcodes.INVOKESTATIC;
                        String moi = null;
                        if (lp.equals("Graphics")) {
                            if (gThay.contains(k)) {
                                moi = "(" + G + m.desc.substring(1);
                            } else if (!gGiu.contains(k)) {
                                throw new RuntimeException("Graphics chua co ham thay: " + k + " trong " + cn.name + "." + mn.name);
                            }
                        } else if (lp.equals("Image")) {
                            if (iThay.contains(k)) {
                                moi = tinh ? m.desc : "(" + I + m.desc.substring(1);
                            } else if (!iGiu.contains(k)) {
                                throw new RuntimeException("Image chua co ham thay: " + k + " trong " + cn.name + "." + mn.name);
                            }
                        } else if (lp.equals("Font")) {
                            if (fThay.contains(k)) {
                                moi = tinh ? m.desc : "(" + F + m.desc.substring(1);
                            }
                        } else if ((lp.equals("Canvas") || lp.equals("Displayable")) && (k.equals("getWidth()I") || k.equals("getHeight()I"))
                                && m.getOpcode() != Opcodes.INVOKESPECIAL) {
                            moi = "(" + D + ")I";
                        } else if (lp.startsWith("game/")) {
                            throw new RuntimeException("lcdui.game chua ho tro: " + m.owner + "." + k + " trong " + cn.name);
                        }
                        if (moi != null) {
                            mn.instructions.set(in, new MethodInsnNode(Opcodes.INVOKESTATIC, "H2", m.name, moi, false));
                            doi = true;
                            dem.merge(lp + "." + m.name, 1, Integer::sum);
                        }
                    }
                }
                if (doi) {
                    ClassWriter cw = new ClassWriter(0);
                    cn.accept(cw);
                    d = cw.toByteArray();
                }
            }
            ghi(zo, n, d);
        }
        ghi(zo, "h2.cfg", "1\n".getBytes("UTF-8"));
        zo.close();
        int tong = 0;
        for (Map.Entry<String, Integer> e : dem.entrySet()) {
            tong += e.getValue();
            System.out.println("  " + e.getValue() + "\t" + e.getKey());
        }
        if (cham < 3 || !ten.contains("H2.class") || !ten.contains("H2C.class")) {
            throw new RuntimeException("PatchH2: thieu H2 / H2C hoac khong tim thay ham cham cua Canvas (" + cham + ")");
        }
        System.out.println("PatchH2: " + tong + " cho");
    }

    static String goc(Map<String, String> cha, String o) {
        int n = 0;
        while (o != null && !o.startsWith("javax/") && !o.startsWith("java/") && n++ < 50) {
            o = cha.get(o);
        }
        return o;
    }

    static boolean laCon(Map<String, String> cha, String o, String dich) {
        int n = 0;
        while (o != null && n++ < 50) {
            if (o.equals(dich)) {
                return true;
            }
            String c = cha.get(o);
            if (c == null) {
                return false;
            }
            o = c;
        }
        return false;
    }

    static byte[] doc(InputStream in) throws Exception {
        ByteArrayOutputStream bo = new ByteArrayOutputStream();
        byte[] b = new byte[65536];
        int n;
        while ((n = in.read(b)) > 0) {
            bo.write(b, 0, n);
        }
        in.close();
        return bo.toByteArray();
    }

    static void ghi(ZipOutputStream zo, String n, byte[] d) throws Exception {
        ZipEntry ze = new ZipEntry(n);
        zo.putNextEntry(ze);
        zo.write(d);
        zo.closeEntry();
    }
}
