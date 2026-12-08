import sys
L=open('/tmp/t119/khuon.txt').read().split('\n'); w,h,hx,hy=[int(v) for v in L[0].split()]; M=L[1]; A=L[2]
assert len(M)==w*h==len(A)
jm=' +\n'.join('            "%s"'%M[i*w:(i+1)*w].replace('\\','\\\\') for i in range(h))
ja=' +\n'.join('            "%s"'%A[i*w:(i+1)*w] for i in range(h))
s=open('/tmp/t119/NgoiNgang.tpl.java').read()
for k,v in (('@W@',w),('@H@',h),('@HX@',hx),('@HY@',hy),('@M@',jm),('@A@',ja)): s=s.replace(k,str(v))
if len(sys.argv)>1:   # ban thu: doc tham so tu moi truong
    s=s.replace("""    static void dau() {
        nGom = 0;""","""    static void dau() {
        try {   // THU_TAM
            String v = System.getProperty("j2n.env:NN");
            if (v != null) { HONG = Integer.parseInt(v.substring(0, 2)); LUI = Integer.parseInt(v.substring(2, 4)) - 50; HA = Integer.parseInt(v.substring(4, 6)) - 50; BAT = v.charAt(6) == '1'; }
        } catch (Throwable e) { }
        nGom = 0;""")
if len(sys.argv)>1:
    x="        g.drawRegion(im, 0, 0, w, h, trai ? gx.J : 0, left, hongY - hy, 0);"
    assert s.count(x)==1
    s=s.replace(x, x+'\n        if ((dem2++ & 127) == 0) System.out.println("THU_TAM ve " + w + "x" + h + " tai " + left + "," + (hongY - hy) + " x,y " + x + "," + y + " ao " + Integer.toHexString(cAo) + " quan " + Integer.toHexString(cQuan) + " da " + Integer.toHexString(da) + " giay " + Integer.toHexString(cGiay) + " hd " + hdCo + " clip " + g.getClipX() + "," + g.getClipY() + "," + g.getClipWidth() + "," + g.getClipHeight() + " tr " + g.getTranslateX() + "," + g.getTranslateY());')
    s=s.replace("    private static int hdCo = -1;","    private static int hdCo = -1;\n    static int dem2;   // THU_TAM")
open('/home/claude/army-ios/Scripts/avatar/farmfx/NgoiNgang.java','w').write(s)
