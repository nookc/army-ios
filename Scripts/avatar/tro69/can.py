# can.py (lan 279) : can tron kieu MOBA (vanh, num, mui sang), phim 4 huong man doc, nut chieu Nhay / Nitro, nac nitro
from hieu import *
def bong_mem(v,f,mo_=2.2,a=.42,dy=1.2):                       # bong toi mem quanh hinh f() (nen tuyet trang van thay ro vien)
    b=V(v.w,v.h); b.luu(); b.c.translate(0,dy); f(b); b.to('000814',a); b.tra(); m=mo(b.mang(),mo_*S); return m
def mui(v,x,y,goc,co,m='ffffff',a=1,w=2.6):                   # dau chevron huong len, xoay goc do
    v.luu(); v.c.translate(x,y); v.c.rotate(math.radians(goc)); v.p(('M',-co,co*.52),('L',0,-co*.52),('L',co,co*.52)).net(m,w,a); v.tra()
def vanh():
    q=[]
    for on in (0,1):
        v=V(92,92); R=42; f=lambda t: t.el(46,46,R); m=bong_mem(v,f,1.9,.40); k=1.0 if on else .80
        v.el(46,46,R).to(V.rg(46,46,R,(0,hx('16305e',.20*k)),(.62,hx('16305e',.40*k)),(1,hx('2f5aa8',.66*k))))
        v.el(46,46,R-1).net('ffffff',2.0,.92*k); v.el(46,46,R-2.9).net('0c1c3c',1.0,.42*k); v.el(46,46,23).net('ffffff',1.0,.26*k)
        for g in range(4): mui(v,46+33.4*math.sin(math.radians(g*90)),46-33.4*math.cos(math.radians(g*90)),g*90,5.2,'ffffff',.80*k,2.5)
        a=v.mang(); r=np.hypot(*np.meshgrid(np.arange(92*S)/S-46+.06,np.arange(92*S)/S-46+.06)); m*=np.clip((r-R)*2,0,1)[...,None]; q.append(de(m,a))      # bong chi nam NGOAI vanh, giua vanh trong
    return xep(q)
def num():
    q=[]
    for on in (0,1):
        v=V(46,46); R=18.6; f=lambda t: t.el(23,23,R); m=bong_mem(v,f,1.5,.45,1.4); al=1 if on else .86
        if on: quang(v,23,23,22.6,'8fd0ff',.55)
        v.el(23,23,R).to(V.lg(0,23-R,0,23+R,(0,hx('d6efff' if on else 'c0dcf6',al)),(.45,hx('5aa8f4' if on else '4a8ede',al)),(1,hx('1d59c4' if on else '1c4ea6',al))))
        v.luu(); v.el(23,23,R).c.clip(); v.el(23,11.4,14.6,9).to('ffffff',.36); v.tra()
        v.el(23,23,R-.6).net('ffffff',1.9,.96*al); v.el(23,23,R-2.3).net('0f3c86',.8,.40)
        for g in range(4): v.el(23+7.4*math.sin(math.radians(g*90)),23-7.4*math.cos(math.radians(g*90)),1.35).to('ffffff',.72)
        q.append(de(m,v.mang()))
    return xep(q)
def huong():                                                  # mui sang tren vanh: len, xuong, trai, phai
    q=[]
    for g in (0,180,270,90): v=V(24,24); quang(v,12,12,12,'ffd84a',.75); mui(v,12,12,g,5.6,'7a4a00',.55,4.6); mui(v,12,12,g,5.4,'fff2b0',1,3.0); q.append(v.mang())
    return xep(q)
def phim():                                                   # 4 phim (len, xuong, trai, phai) x (thuong, bam)
    q=[]
    for bam in (0,1):
        for g in (0,180,270,90):
            v=V(56,56); d=1.0 if bam else 0; f=lambda t: t.rr(3+d,3+d,50-2*d,50-2*d,14); m=bong_mem(v,f,1.5,.34)
            if bam: quang(v,28,28,28,'8fd0ff',.42)
            f(v); v.to(V.lg(0,3,0,53,(0,hx('7fb4ee' if bam else '55719f',.94 if bam else .74)),(1,hx('2467cc' if bam else '1c3568',.96 if bam else .74)))); v.luu(); f(v); v.c.clip(); v.el(28,8,27,15).to('ffffff',.12 if bam else .20); v.tra(); f(v); v.net('ffffff',1.9,.92); v.rr(5.1+d,5.1+d,45.8-2*d,45.8-2*d,12).net('0c1c3c',.8,.42)
            v.luu(); v.c.translate(28,28); v.c.rotate(math.radians(g)); a=lambda: v.da([(0,-15.5),(15.5,2.6),(7,2.6),(7,13.6),(-7,13.6),(-7,2.6),(-15.5,2.6)],2.6); s=1 if g==0 else -1 if g==180 else 0
            v.c.save(); v.c.rotate(math.radians(-g)); v.c.translate(0,1.1); v.c.rotate(math.radians(g)); a(); v.to('000814',.36); v.c.restore(); a(); v.to(V.lg(0,-15*s,0,14*s,(0,'ffffff'),(1,'d3e4ff')) if s else V.lg(-15,0,15,0,(0,'f2f7ff'),(1,'ffffff'))); v.tra(); b=v.mang()
            r=de(m,b) if bam else de(m*(b[...,3:4]<.02),b); q.append(r)
    return xep(q)
def chieu():                                                  # nut chieu 68 x 68: nhay, nhay bam, nitro, nitro bam, nitro het binh
    q=[]
    def nen_(v,R,m,bam,mo2=False):
        d=1.2 if bam else 0; f=lambda t: t.el(34,34,R-d); b=bong_mem(v,f,1.7,.40)
        if bam: quang(v,34,34,33.6,sang(m,.45),.5)
        f(v); v.to(V.lg(0,34-R,0,34+R,(0,hx(sang(m,.34),.90 if bam else .72)),(1,hx(sang(m,-.30),.95 if bam else .76)))); v.luu(); f(v); v.c.clip(); v.el(34,34-R*.72,R*.98,R*.62).to('ffffff',.10 if bam else .20); v.tra(); f(v); v.net('ffffff',2.1,.92 if not mo2 else .55); v.el(34,34,R-2.6-d).net(sang(m,-.62),.9,.5); return b
    for bam in (0,1):
        v=V(68,68); b=nen_(v,30.4,'1f9a4a',bam); v.luu(); v.c.translate(34,34); v.c.scale(1.24,1.24); v.c.translate(-26,-26); v.p(('M',11.6,24.4),('Q',22,3.4,36,17.4)).net('0a3a18',5,.45); v.p(('M',11.6,24),('Q',22,3,36,17)).net('ffffff',3.1); v.da([(40,23),(30.2,18.8),(39,11.2)],.6).to('ffffff'); v.tra(); chu8(v,'NHẢY',34,49.4,16.2,'ffffff','d8ffe0','0a3a18',1.2); a=v.mang(); q.append(de(b if bam else b*(a[...,3:4]<.02),a))
    for k in (0,1,2):
        m='e8641a' if k<2 else '6a7486'; v=V(68,68); b=nen_(v,27.4,m,k==1,k==2); v.luu(); v.c.translate(34,34); v.c.scale(1.16,1.16); v.c.translate(-26,-26.6); f=lambda: v.p(('M',26,5.6),('C',31,11,35.6,14,33.6,21.4),('C',32,26,29,27.4,26,27.4),('C',21.6,27.4,18,24.4,18.4,19.6),('C',18.6,16.4,20.6,15.4,21.4,12.6),('C',23,14,23.4,15.4,23.6,16.6),('C',26.4,13.4,26.6,9.6,26,5.6),'Z'); f(); v.to(V.lg(0,5,0,27,(0,'fff8c8'),(.6,'ffe05a'),(1,'ffb01f')) if k<2 else V.lg(0,5,0,27,(0,'e8edf4'),(1,'a8b2c0'))); f(); v.net('8a2a06' if k<2 else '3a4250',.9); v.tra(); chu8(v,'NITRO',34,48.6,13.4,'ffffff' if k<2 else 'dfe5ee','fff0c0' if k<2 else 'b8c0cc','5a1e04' if k<2 else '2c3340',1.1); a=v.mang(); q.append(de(b if k==1 else b*(a[...,3:4]<.02),a))
    return xep(q)
def nac():                                                    # 3 nac binh nitro quanh nut nitro: khung k = k + 1 nac sang (cac nac con lai mo)
    q=[]
    for n in range(4):
        v=V(68,68)
        for i in range(3):
            a0=-90-54+i*36+3.4-0; a0=math.radians(-90-56+i*37.4+2.6); a1=a0+math.radians(32); c=v.c
            c.new_path(); c.arc(34,34,31.2,a0,a1); v.net('0a1430',5.6,.70); c.new_path(); c.arc(34,34,31.2,a0,a1); v.net('48d0ff' if i<n else '5a6a86',3.6,1 if i<n else .85)
            if i<n: c.new_path(); c.arc(34,34,31.9,a0,a1); v.net('d8f8ff',1.1,.9)
        q.append(v.mang())
    return xep(q)
def do_():                                                    # den phanh do (xe dang tut lai / phanh)
    v=V(26,26); quang(v,13,13,13,'ff2a1a',.95); v.el(13,13,2.7,3.4).to(V.rg(13,12.4,3.6,(0,'fff0d8'),(.45,'ff7a5a'),(1,'ff2418'))); return v
def lam():
    L('do',do_(),a1=16,a4=4)
    L('vanh',vanh(),a1=12,a4=4); L('num',num(),a1=16,a4=4); L('huong',huong(),a1=12,a4=4); L('phim',phim(),a1=16,a4=4); L('chieu',chieu(),a1=16,a4=4); L('nac',nac(),a1=16,a4=4)
if __name__=='__main__':
    lam(); ds=['vanh','num','huong','phim','chieu','nac']; ims=[Image.open(tep(t,'@4x')).convert('RGBA') for t in ds]
    for k,nen__ in enumerate(((226,236,248),(70,124,44))):
        B=Image.new('RGBA',(1720,820),nen__+(255,)); x=8
        for im,n in zip(ims,(2,2,4,8,5,4)):
            h=im.height//n; y=8
            for i in range(n):
                if y+h>820: y=8; x+=im.width+6
                B.alpha_composite(im.crop((0,i*h,im.width,(i+1)*h)),(x,y)); y+=h+4
            x+=im.width+8
        B.convert('RGB').save('/tmp/t279/can%d.jpg'%k,quality=88); print(x,[(t,i.size) for t,i in zip(ds,ims)])
