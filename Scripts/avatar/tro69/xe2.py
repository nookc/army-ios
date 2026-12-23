# xe2.py : 5 xe dua ban 69 ve lai (xe the thao mui tran, than thap, canh gio, den LED, mam the thao) - cung khung 68 x 44, cung 2 lop x 5 goc nghieng nhu xe.py
import sys, os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from lib import *
W,H,DAT=68,44,40
def P(*a): return lambda v: v.p(*a)
def D(pts,r=0): return lambda v: v.da(pts,r)
def toi(m,k):
    return tron(tron(m,'e07800',min(1,k*1.25)),'5a2400',max(0,k-.30)*1.05) if m in VANG else sang(m,-k)
VANG=('ffc51a',)
def son(v,f,m,y0,y1,vien=.85,net=.85,anh=1.0,duong=.60):
    """son xe bong: troi sang tren vai xe, vach chan troi toi o suon, hat sang duoi gam ; f(v) dung duong bao"""
    c=v.c; f(v); c.save(); c.clip(); d=duong
    v.mau(V.lg(0,y0,0,y1,(0,sang(m,.62*anh)),(.12,sang(m,.30*anh)),(.34,m),(d-.05,toi(m,.16)),(d,toi(m,.50)),(d+.09,toi(m,.40)),(.86,toi(m,.18)),(1,toi(m,.52)))); c.paint()
    c.translate(0,.95); f(v); v.net('ffffff',1.0,.62*anh); c.translate(0,-.95); c.translate(0,-1.0); f(v); v.net('000000',1.5,.22); c.restore()
    if vien: f(v); v.net(sang(m,-vien),net)
def den_(v,f,y0,y1,sg=.0):                                  # nhua den / than carbon
    c=v.c; f(v); c.save(); c.clip(); v.mau(V.lg(0,y0,0,y1,(0,sang('2b303b',.22+sg)),(.35,'20242e'),(1,'0b0d12'))); c.paint()
    for i in range(-20,60): v.dong(i*1.6,y0-2,.35,'ffffff',.045,(i*1.6+(y1-y0+4),y1+2))
    c.translate(0,.6); f(v); v.net('ffffff',.6,.30); c.restore(); f(v); v.net('07080b',.6,.95)
def hoc(v,f,y0,y1):                                         # hoc hut gio
    c=v.c; f(v); v.to(V.lg(0,y0,0,y1,(0,'05060a'),(.7,'151922'),(1,'2a303d'))); c.save(); f(v); c.clip(); c.translate(0,.7); f(v); v.net('000000',1.2,.6); c.restore(); f(v); v.net('0a0b10',.5,.9)
def led(v,pts,m='e8fbff',q='6fd8ff',r=.4,ng=2.4,a=.8):      # den LED: khoi sang + quang
    x=sum(p[0] for p in pts)/len(pts); y=sum(p[1] for p in pts)/len(pts); R=max(math.hypot(p[0]-x,p[1]-y) for p in pts)+ng
    v.el(x,y,R,R*.72).to(V.rg(x,y,R,(0,hx(q,.75*a)),(.45,hx(q,.28*a)),(1,hx(q,0)))) if False else None
    c=v.c; c.save(); c.translate(x,y); c.scale(1,.72); c.new_path(); c.arc(0,0,R,0,TP); v.mau(V.rg(0,0,R,(0,hx(q,.70*a)),(.5,hx(q,.24*a)),(1,hx(q,0)))); c.fill(); c.restore()
    v.da(pts,r).to(m); v.da(pts,r).net(q,.35,.9)
TP=2*math.pi
def chuso(v,x,y,s,co,m='ffffff',vien='14161d',nghieng=-.22,w=1.5):
    c=v.c; c.save(); c.translate(x,y); c.transform(C.Matrix(1,0,nghieng,1,0,0)); c.select_font_face('Baloo 2',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD); c.set_font_size(co); e=c.text_extents(s); c.move_to(-e[2]/2-e[0],-e[3]/2-e[1]); c.text_path(s); v.net(vien,w); c.new_path(); c.move_to(-e[2]/2-e[0],-e[3]/2-e[1]); c.text_path(s); v.to(m); c.restore()
def kinhgio(v,pts,a=.5,m='9fe4ff'):                         # kinh chan gio thap, am khoi
    v.da(pts,.9).to(V.lg(pts[0][0],pts[0][1],pts[2][0],pts[2][1],(0,hx('0c1622',.62)),(.5,hx('20405a',.46)),(1,hx(m,.40)))); v.dong(pts[0][0]-.4,pts[0][1]-.8,.55,'ffffff',.75,(pts[1][0]+.5,pts[1][1]+.8)); v.da(pts,.9).net('0d1118',.8,.95)
def ghe(v,x,y,m,h=15,w=7.4):
    f=lambda v_: v_.p(('M',x,y+h),('L',x-w*.62,y+h),('C',x-w*1.02,y+h*.55,x-w*1.12,y+h*.22,x-w*.92,y+1.4),('C',x-w*.7,y-.7,x-w*.18,y-.5,x-.4,y+1.4),'Z')
    son(v,f,'1d2129',y-1,y+h,.8,.7,.55); v.p(('M',x-w*.72,y+2.4),('C',x-w*.86,y+h*.35,x-w*.78,y+h*.6,x-w*.5,y+h)).net(m,1.0,.95); v.p(('M',x-w*.30,y+2.2),('C',x-w*.40,y+h*.35,x-w*.36,y+h*.6,x-w*.2,y+h)).net(m,.6,.8)
def volang(v,x,y,m='e8252f'):
    v.el(x,y,1.5,4.0,14).net('0d0f14',1.9); v.el(x,y,1.5,4.0,14).net('2f3542',.9); v.dong(x-.6,y-3.4,.9,m,1,(x+.6,y-3.7))
def canh(v,x0,y0,x1,y1,cao,m,tru,day=1.7,tam=5.2):           # canh gio sau: phien, tam chan hai ben, tru
    for (a,b) in tru: v.c.new_path(); v.c.move_to(*a); v.c.line_to(*b); v.net('0b0d12',2.0); v.c.new_path(); v.c.move_to(*a); v.c.line_to(*b); v.net('3d4452',1.0)
    f=lambda v_: v_.p(('M',x0,y0+.2),('C',x0+3,y0-day*.7,x1-4,y1-day*.7,x1,y1),('L',x1-.3,y1+day*.55),('C',x1-4,y1+day*.35,x0+3,y0+day*.75,x0+.4,y0+day),'Z'); den_(v,f,min(y0,y1)-1,max(y0,y1)+day,.2)
    g=lambda v_: v_.da([(x0-.8,y0-tam*.42),(x0+4.6,y0-tam*.30),(x0+5.2,y0+tam*.34),(x0+.6,y0+tam*.58)],.9); son(v,g,m,y0-tam*.42,y0+tam*.58,.8,.7,.9)
def vom(x,y,r,a0,a1,n=9,xuoi=True):                         # diem cung vom banh cho duong bao
    t=[a0+(a1-a0)*i/n for i in range(n+1)]; return [('L',x+math.cos(math.radians(q))*r,y+math.sin(math.radians(q))*r) for q in t]
def hocbanh(v,x,y,r): c=v.c; c.save(); c.rectangle(0,0,68,y+1.6); c.clip(); v.el(x,y,r).to(V.rg(x,y,r,(0,'000000'),(.8,'0a0b10'),(1,'171a22'))); c.restore()
def mep(v,x,y,r,a0=-188,a1=8,w=1.7):                        # mep trong vom banh: che khe giua lop va than
    v.c.new_path(); v.c.arc(x,y,r-w*.42,math.radians(a0),math.radians(a1)); v.c.set_line_cap(C.LINE_CAP_BUTT); v.net('07080c',w,.96); v.c.set_line_cap(C.LINE_CAP_ROUND)
def ongxa(v,x,y,r=1.55,dai=4.2,goc=0):                      # mieng ong xa ma kem, ho ve ben trai ; (x, y) = tam mieng
    c=v.c; c.save(); c.translate(x,y); c.rotate(math.radians(goc)); f=lambda: v.p(('M',0,-r),('L',dai,-r*.86),('L',dai,r*.86),('L',0,r),'Z'); f(); v.to(V.lg(0,-r,0,r,(0,'ffffff'),(.28,'d3dbe6'),(.55,'78839a'),(1,'2c3240'))); f(); v.net('0a0b10',.6,.95)
    v.el(0,0,r*.52,r).to('e9eef5'); v.el(0,0,r*.52,r).net('0a0b10',.4,.9); v.el(.06,0,r*.33,r*.72).to(V.rg(0,0,r,(0,'ffb24a'),(.5,'c8400c'),(1,'1a0c08'))); c.restore()
def songgo(v,pts,m,w,a=1): v.c.new_path(); v.c.move_to(*pts[0]); v.c.curve_to(*pts[1],*pts[2],*pts[3]); v.net(m,w,a)

def X0(v,lop):                              # DO: sieu xe dong co giua, muoi nhon, vay sau dau, canh gio
    m='ea1f2c'; b1,b2=(16.0,33.0),(52.0,33.0)
    if lop=='sau':
        hocbanh(v,*b1,8.6); hocbanh(v,*b2,8.0); v.rr(9,25,50,10,3).to('0c0d12')
        son(v,P(('M',5,28),('L',7,21.6),('C',11,18.8,16,18.6,20,19),('L',44,20.2),('C',52,20,58,23,61,28),'Z'),sang(m,-.28),18,29,.7,.7,.6)
        son(v,P(('M',26,22),('L',25.6,12.2),('C',25.2,9.6,22.4,9.0,20.4,10.4),('C',16.4,13.6,12.4,17.4,6.6,19.8),('L',8,23),'Z'),m,9.5,23); hoc(v,D([(22.6,11.4),(25.4,11.6),(25.8,16.2),(21.0,16.6)],.8),11,17)
        v.el(31.4,21.8,12.4,3.4).to('0d0f14'); v.el(31.4,21.8,12.4,3.4).net(sang(m,-.55),.7); ghe(v,24.8,9.8,'ffffff',14); kinhgio(v,[(45.6,20.6),(41.0,13.2),(42.6,12.8),(48.6,20.4)],.3); return
    than=P(('M',3.4,24.6),('C',4.6,21.4,9.4,19.6,15,19.8),('C',19.4,20,22.6,21.8,25,22.8),('L',41.4,23.6),('C',44.6,22.6,47.8,22.2,51.4,22.9),('C',57.6,24.2,62.4,27.6,65.4,32.0),('L',65.2,33.8),('L',61.4,35.4),*vom(*b2,8.3,14,-194,12),('L',44.0,36.0),('L',25.0,36.0),*vom(*b1,8.4,14,-194,12),('L',6.6,34.6),('L',3.2,31.0),'Z')
    canh(v,4.2,13.6,16.8,12.6,0,m,[((8.8,14.6),(10.4,20.4)),((12.6,14.0),(14.0,20.0))]); son(v,than,m,19.8,36,.86,.9)
    c=v.c; c.save(); than(v); c.clip()                                                # duong nep, soc trang
    v.p(('M',65,29.6),('C',56,25.4,48,25.6,41,27.6),('C',35,29.2,30,28.4,25,25.6),('L',25,24.4),('C',31,27,36,27.2,41,25.8),('C',48,23.8,57,23.8,65.4,28.4),'Z').to('ffffff',.92)
    v.p(('M',44,33.4),('C',40,31.2,34,31.4,31,33.8),('L',31,36),('L',44,36),'Z').to('000000',.34); c.restore()
    hoc(v,P(('M',24.6,28.6),('C',26.6,27.8,29.4,27.8,31.6,28.6),('L',29.0,33.6),('L',25.2,34.2),'Z'),27.8,34); v.p(('M',31.8,28.8),('L',29.2,33.8)).net('ffffff',.7,.8)
    den_(v,D([(24.6,34.6),(44.4,34.2),(44.8,36.8),(24.2,36.9)],.6),34,37); den_(v,D([(58.6,35.2),(66.6,33.6),(66.4,35.2),(59.6,36.9)],.5),33.4,37); den_(v,D([(3.0,30.6),(7.2,32.6),(7.4,36.2),(4.4,34.4)],.5),30,36.4)
    hoc(v,D([(59.8,31.6),(64.8,32.2),(61.6,34.4)],.5),31,34.6)
    for i in range(3): v.dong(43.2+i*1.7,25.6-i*.16,.95,'0a0b10',.95,(42.2+i*1.7,28.4-i*.10))
    led(v,[(56.0,26.0),(62.8,29.6),(61.4,30.3),(56.6,28.0)],r=.3); led(v,[(3.6,24.6),(6.8,23.4),(6.4,25.0),(3.6,26.4)],'ffd0c8','ff2a2a',.3,2.4,1.0)
    v.dong(3.7,28.6,.7,'ff4a3a',1,(5.6,28.0)); v.p(('M',9.6,21.9),('C',13,20.8,17,21,20.4,22.4)).net('ffffff',.9,.85); chuso(v,37.4,30.7,'1',9.4); mep(v,*b1,8.4); mep(v,*b2,8.3); ongxa(v,2.4,29.6,1.7,4.4,-2)
    kinhgio(v,[(48.0,22.4),(42.4,13.6),(44.4,13.2),(52.2,22.6)]); volang(v,39.6,18.8)
def X1(v,lop):                              # XANH DUONG: xe drift be ngang, vom rong bat oc, canh gio cao
    m='1f6fee'; b1,b2=(16.0,33.0),(53.0,33.0)
    if lop=='sau':
        hocbanh(v,*b1,8.7); hocbanh(v,*b2,8.7); v.rr(9,25,50,10,3).to('0c0d12')
        son(v,P(('M',6,28),('L',7.4,20.2),('L',20,19.4),('L',45,20.2),('L',58,22.2),('L',60,28),'Z'),sang(m,-.30),18.6,29,.7,.7,.6)
        v.el(31.4,21.6,12.4,3.4).to('0d0f14'); v.el(31.4,21.6,12.4,3.4).net(sang(m,-.55),.7); ghe(v,24.8,9.6,'ff3b30',14.4)
        c=v.c                                                                        # khung chong lat
        for (w,mm) in ((2.5,'0b0d12'),(1.6,'e6ebf2'),(.55,'ffffff')): c.new_path(); c.move_to(17.0,20.6); c.line_to(19.6,8.8); c.curve_to(20,7.4,21,7.2,22.4,7.4); c.line_to(25.2,7.9); c.line_to(26.6,20.8); v.net(mm,w)
        kinhgio(v,[(45.0,20.4),(40.6,12.2),(42.2,11.8),(47.4,20.0)],.3); return
    than=P(('M',4.0,24.8),('L',5.2,20.9),('L',17.6,20.0),('C',21,20.1,23,21.8,25.2,22.6),('L',41.6,23.1),('L',45.4,21.6),('L',57.4,23.2),('C',61.4,23.9,63.6,26.0,64.2,28.8),('L',64.9,34.4),('L',61.6,35.2),*vom(*b2,8.5,15,-195,12),('L',44.2,35.9),('L',24.6,35.9),*vom(*b1,8.5,15,-195,12),('L',6.2,34.8),('L',4.2,32.2),'Z')
    canh(v,4.6,9.2,18.2,8.4,0,m,[((8.4,10.4),(9.6,20.6)),((12.6,10.0),(13.8,20.2))],1.8,6.4); son(v,than,m,20,36,.88,.9)
    c=v.c; c.save(); than(v); c.clip()                                                # tem xeo trang - xanh ngoc
    for (x,w,mm,a) in ((44.6,3.6,'ffffff',1),(39.8,1.7,'37e6ff',1),(36.9,.8,'37e6ff',.9),(49.6,1.0,'37e6ff',.95)): v.da([(x,19),(x+w,19),(x+w-8.2,37),(x-8.2,37)]).to(mm,a)
    v.p(('M',4,24),('L',25,25.4),('L',40,25.6)).net('37e6ff',.55,.0); c.restore()
    for (x,y) in (b1,b2):                                                             # vom banh be ngang
        f=lambda v_,x=x,y=y: v_.p(('M',x-10.9,y+2.6),*vom(x,y,11.2,-194,14,12),*vom(x,y,8.4,14,-194,12),'Z'); son(v,f,sang(m,-.10),y-11.4,y+4,.88,.8,.9)
        for q in (-160,-125,-90,-55,-20): v.el(x+math.cos(math.radians(q))*9.85,y+math.sin(math.radians(q))*9.85,.52).to('dfe8f5'); 
    den_(v,D([(24.8,34.0),(43.6,34.0),(44.4,36.9),(24.0,36.9)],.6),34,37); den_(v,D([(59.4,34.9),(66.4,34.3),(66.4,35.7),(59.4,36.9)],.4),34,37)
    hoc(v,P(('M',60.6,29.4),('L',64.2,29.2),('L',64.7,33.4),('L',61.8,33.8),'Z'),29,34)
    for i in range(3): v.dong(61.3+i*.1,30.3+i*1.15,.45,'aeb9c9',.9,(64.3+i*.1,30.1+i*1.15))
    den_(v,D([(57.0,27.3),(62.6,27.9),(62.2,28.7),(57.6,28.5)],.3),27,29)
    led(v,[(56.8,23.9),(62.2,25.0),(63.0,26.7),(57.2,25.7)],r=.35); led(v,[(4.4,23.0),(7.6,22.2),(7.4,24.2),(4.2,25.0)],'ffd0c8','ff2a2a',.3,2.3,1.0)
    for i in range(3): v.dong(46.6+i*2.3,22.7+i*.25,.8,'0a0f1c',.85,(48.2+i*2.3,22.9+i*.25))
    chuso(v,30.6,29.6,'2',9.6); mep(v,*b1,8.5); mep(v,*b2,8.5); ongxa(v,2.3,33.0,2.1,5.2,-3); kinhgio(v,[(46.6,22.0),(41.8,12.4),(43.8,12.0),(50.4,21.8)]); volang(v,39.4,18.6,'37e6ff')
def X2(v,lop):                              # VANG: xe dua duong truong, hai vom banh cao, vay ca map sau dau
    m='ffc51a'; b1,b2=(15.0,33.0),(52.0,33.0)
    if lop=='sau':
        hocbanh(v,*b1,8.3); hocbanh(v,*b2,8.3); v.rr(9,25,50,10,3).to('0c0d12')
        den_(v,P(('M',25.6,21.6),('L',25.0,8.2),('C',24.6,6.6,22.6,6.4,21,7.0),('L',5.2,12.2),('L',6.6,20.4),'Z'),6.4,21,.1); v.p(('M',23.4,8.4),('L',7.0,13.7)).net(m,1.4,1); v.p(('M',23.8,10.8),('L',7.4,15.8)).net(m,.6,.9)
        son(v,P(('M',4.6,28),('C',5,21,10,18,16,18.2),('L',44,20.4),('C',54,18.6,61,22,62.6,28),'Z'),sang(m,-.26),18,29,.7,.7,.6)
        v.el(31.4,22.0,12.2,3.4).to('0d0f14'); v.el(31.4,22.0,12.2,3.4).net(sang(m,-.55),.7); ghe(v,24.8,10.2,'ffc51a',14); kinhgio(v,[(45.4,21.2),(40.6,13.4),(42.2,13.0),(48.2,20.8)],.3); return
    than=P(('M',2.6,27.4),('C',3.4,21.0,8.6,18.0,15.0,18.0),('C',20.6,18.1,23.4,21.0,26.2,23.6),('L',40.0,24.4),('C',42.6,22.4,46.4,19.4,52.0,19.4),('C',59.2,19.6,64.2,25.0,65.8,31.6),('L',65.8,33.6),('L',61.4,35.2),*vom(*b2,8.3,15,-195,12),('L',44.2,36.0),('L',24.2,36.0),*vom(*b1,8.3,15,-195,12),('L',6.4,35.0),('L',3.0,32.4),'Z')
    canh(v,3.4,13.4,13.6,12.2,0,m,[((6.8,14.8),(8.0,20.0)),((10.2,14.0),(11.4,19.0))],1.7,6.2); son(v,than,m,18,36,.80,.9,1.0,.64)
    c=v.c; c.save(); than(v); c.clip()                                                # nua duoi den, soc den vat mui
    v.p(('M',0,31.4),('C',10,30.4,20,30.8,27,31.6),('L',41,31.4),('C',46,30.4,56,30.8,67,33.2),('L',67,38),('L',0,38),'Z').to(V.lg(0,30,0,37,(0,'262b36'),(1,'0c0e13'))); v.p(('M',0,31.4),('C',10,30.4,20,30.8,27,31.6),('L',41,31.4),('C',46,30.4,56,30.8,67,33.2)).net('ffffff',.55,.65)
    v.p(('M',44.2,24.6),('C',47.4,21.6,51,20.8,55,21.4),('L',58.4,22.4),('C',53,22.4,49,23.8,46.2,27.2),'Z').to('14171f',.94); v.p(('M',7.2,22.6),('C',10,20.2,15,19.4,19.4,21.0),('L',22,23),('C',17,21.4,12,22,8.4,24.8),'Z').to('14171f',.94); c.restore()
    den_(v,D([(24.2,34.6),(44.2,34.6),(44.8,36.9),(23.6,36.9)],.6),34.4,37); den_(v,D([(59.0,35.0),(67.4,33.4),(67.4,34.8),(59.6,36.9)],.4),33.2,37)
    hoc(v,D([(27.4,26.6),(34.6,27.2),(32.4,29.8),(27.8,29.6)],.6),26.4,30)
    led(v,[(59.4,25.4),(61.6,26.8),(61.4,28.0),(59.2,26.8)],'ffffff','bfe8ff',.4,2.4); led(v,[(61.4,28.5),(63.2,30.2),(62.9,31.0),(61.2,29.6)],'ffffff','bfe8ff',.4,2.0); led(v,[(3.4,25.0),(5.8,22.9),(5.9,24.8),(3.6,27.0)],'ffd0c8','ff2a2a',.3,2.3,1.0)
    v.el(38.9,27.9,3.5).to('ffffff'); v.el(38.9,27.9,3.5).net('14171f',.7); chuso(v,38.8,28.0,'3',6.6,'14171f','ffffff',-.12,.01)
    for i in range(4): v.dong(20.6+i*1.5,22.3+i*.75,.6,'14171f',.0,(20+i*1.5,24.6))
    mep(v,*b1,8.3); mep(v,*b2,8.3); ongxa(v,1.7,29.2,1.6,3.6,-2); v.p(('M',5.2,23.4),('C',8,19.8,14,18.8,18.6,20.2)).net('ffffff',.8,.8); v.p(('M',46,22.6),('C',50,19.9,56,20.4,60.4,24.4)).net('ffffff',.8,.8)
    kinhgio(v,[(46.4,22.6),(41.4,13.8),(43.4,13.4),(51.0,20.2)]); volang(v,39.4,18.9,'ffc51a')
def X3(v,lop):                              # XANH LA: xe tang hinh, than gap manh sac canh, vien neon
    m='22a94a'; neon='b9ff4a'; b1,b2=(16.0,33.0),(52.0,33.0)
    if lop=='sau':
        hocbanh(v,*b1,8.8); hocbanh(v,*b2,8.4); v.rr(9,25,50,10,3).to('0c0d12')
        son(v,D([(5,28),(8,20.4),(16,17.6),(26,20.4),(45,20.8),(59,25),(61,28)],.3),sang(m,-.40),18,29,.7,.7,.45)
        for (pts,k) in (([(26,21.6),(25.4,10.6),(19.6,9.2),(5.4,18.4),(8,22)],-.12),([(25.4,10.6),(19.6,9.2),(13.6,16.2),(26,17)],.22)): son(v,D(pts,.3),sang(m,k) if k<0 else sang(m,k),9,22,.85,.6,.7)
        v.el(31.4,21.6,12.4,3.4).to('0d0f14'); v.el(31.4,21.6,12.4,3.4).net(sang(m,-.6),.7); ghe(v,24.8,9.8,neon,14); kinhgio(v,[(45.0,20.8),(40.4,13.0),(42.0,12.6),(48.0,20.6)],.3); return
    B=[(2.8,25.2),(5.4,21.4),(15.4,18.4),(25.4,22.6),(41.4,23.4),(46.6,21.4),(58.2,25.0),(66.0,31.6),(65.0,34.4),(61.4,35.4)]
    than=lambda v_: v_.p(('M',*B[0]),*[('L',*q) for q in B[1:]],*vom(*b2,8.4,14,-194,5),('L',44.0,36.0),('L',25.0,36.0),*vom(*b1,8.4,14,-194,5),('L',6.4,34.8),('L',2.6,30.4),'Z')
    den_(v,D([(3.4,12.6),(11.2,10.8),(17.4,12.8),(16.2,14.0),(6.0,14.8)],.4),10.6,15.4,.15); v.c.new_path()
    for (a,b) in (((9.2,14.6),(10.8,20.2)),((13.2,14.1),(14.4,19.2))): v.c.new_path(); v.c.move_to(*a); v.c.line_to(*b); v.net('0b0d12',2.0); v.c.new_path(); v.c.move_to(*a); v.c.line_to(*b); v.net('3d4452',.9)
    son(v,D([(2.4,10.4),(7.8,9.4),(9.0,14.2),(4.6,16.2)],.3),m,9.2,16.4,.85,.7,.8); son(v,than,m,18.4,36,.88,.9,.8)
    c=v.c; c.save(); than(v); c.clip()                                                # cac manh gap
    for (pts,mm,a) in (([(5.4,21.4),(15.4,18.4),(25.4,22.6),(14,24.4)],sang(m,.46),1),([(2.8,25.2),(5.4,21.4),(14,24.4),(7,27.6)],sang(m,.10),1),([(14,24.4),(25.4,22.6),(30,28.4),(24.6,31)],sang(m,-.34),1),([(25.4,22.6),(41.4,23.4),(43.6,27.4),(30,28.4)],sang(m,.14),1),([(30,28.4),(43.6,27.4),(44.4,37),(24.6,37),(24.6,31)],sang(m,-.52),1),([(41.4,23.4),(46.6,21.4),(58.2,25.0),(50,25.2),(43.6,27.4)],sang(m,.52),1),([(50,25.2),(58.2,25.0),(66,31.6),(60,30)],sang(m,.22),1),([(60,30),(66,31.6),(65,34.4),(60,36)],sang(m,-.40),1)): v.da(pts).to(mm,a); v.da(pts).net(sang(mm,.25),.35,.7)
    c.restore(); than(v); v.net(sang(m,-.88),.9)
    for pts in ([(4.0,26.8),(14.0,24.4),(25.0,22.9)],[(26.0,29.6),(30.0,28.4),(43.4,27.5),(50.0,25.3),(57.6,25.2)],[(26.0,34.0),(43.2,34.0)]):
        for (w,a,mm) in ((2.4,.28,neon),(1.0,.95,neon),(.4,1,'ffffff')): v.c.new_path(); v.c.move_to(*pts[0]); [v.c.line_to(*q) for q in pts[1:]]; v.net(mm,w,a)
    hoc(v,D([(24.8,29.6),(30.2,28.9),(28.6,33.2),(25.2,33.4)],.3),29,34); den_(v,D([(24.6,34.8),(44.2,34.8),(44.8,36.9),(24.0,36.9)],.4),34.6,37); den_(v,D([(58.8,35.2),(67.0,33.6),(66.4,35.2),(59.6,36.9)],.3),33.4,37)
    led(v,[(56.6,26.4),(63.4,30.4),(60.6,30.0),(56.4,27.8)],'f4ffd8',neon,.2,2.6); led(v,[(3.2,24.8),(6.4,22.6),(6.2,24.0),(3.3,26.4)],'ffd0c8','ff2a2a',.2,2.3,1.0)
    chuso(v,36.6,31.6,'4',8.4,'ffffff','0c1a10'); mep(v,*b1,8.4); mep(v,*b2,8.4); ongxa(v,1.7,28.6,1.5,4.2,-2); kinhgio(v,[(47.2,21.8),(42.0,13.2),(44.0,12.8),(52.6,22.9)],.5,neon); volang(v,39.4,18.7,neon)
def X4(v,lop):                              # TIM: xe keo muoi dai, may V8 lo co ong hut gio, ong xa sung, lua ve
    m='8a2be2'; b1,b2=(15.5,31.5),(55.0,34.0)
    if lop=='sau':
        hocbanh(v,*b1,10.2); hocbanh(v,*b2,7.0); v.rr(10,24,48,10,3).to('0c0d12')
        son(v,P(('M',7,28),('C',7,20,12,16.8,18,17),('L',42,19.0),('L',60,24.6),('L',62,29),'Z'),sang(m,-.30),17,29,.7,.7,.6)
        son(v,P(('M',26,22),('L',25.6,12.4),('C',25,9.8,22.4,9.2,20.2,10.4),('C',16.6,12.6,13,15.6,8.6,18.0),('L',10,22),'Z'),m,9.5,22)
        for i in range(4): v.p(('M',45.4+i*2.9,22.6),('C',45.2+i*2.9,17.4,43.6+i*2.9,14.8,41.8+i*2.9,13.2)).net('14161d',2.3); v.p(('M',45.4+i*2.9,22.6),('C',45.2+i*2.9,17.4,43.6+i*2.9,14.8,41.8+i*2.9,13.2)).net('aab4c3',1.1)
        v.el(31.0,21.4,12.2,3.4).to('0d0f14'); v.el(31.0,21.4,12.2,3.4).net(sang(m,-.55),.7); ghe(v,24.4,9.6,'ff4fd8',14.4); return
    than=P(('M',5.8,29.4),('C',5.0,22.6,8.4,17.8,15.0,17.6),('C',20.0,17.6,22.6,20.8,25.2,22.0),('L',40.4,22.8),('L',45.0,21.6),('L',58.6,25.4),('C',63.0,26.8,66.0,29.6,66.6,32.4),('L',62.6,33.4),*vom(*b2,7.4,-6,-178,10),('L',46.6,35.6),('L',26.4,35.6),*vom(*b1,10.0,24,-190,13),'Z')
    canh(v,3.8,12.6,16.0,11.0,0,m,[((7.6,14.0),(9.2,19.4)),((11.8,13.0),(13.2,17.8))],1.7,6.0); son(v,than,m,17.6,35.6,.86,.9)
    c=v.c; c.save(); than(v); c.clip()                                                # ngon lua ve suon
    for (mm,d,e) in (('ff2fb0',0,0),('ff8a1c',1.6,.5),('ffe03c',3.2,1.0)):
        v.p(('M',67,28.2+e),('C',60,25.8+e,54,25.2+e,49,26.0+e),('C',45,26.4+e,43+d,24.6+e,38+d*1.6,24.0+e),('C',41,26.2+e*.6,41.6,27.2,38+d*1.4,27.4),('C',34+d*1.6,27.6,32+d,26.0+e*.6,28+d*2.4,26.0+e*.6),('C',32,28.2,33,29.6,29.6+d*2.0,30.6),('C',36,32.2-e*.4,43,31.6-e*.6,48,29.8-e*.4),('C',54,29.2-e*.4,62,31.4-e*.5,67,32.4-e),'Z').to(mm,.97)
    c.restore(); than(v); v.net(sang(m,-.86),.9)
    f=lambda v_: v_.rr(45.4,15.4,11.8,6.8,1.1); f(v); v.to(V.lg(0,15.4,0,22.2,(0,'f0f4f9'),(.4,'9aa5b6'),(1,'3a414f'))); f(v); v.net('10131a',.8)       # may V8
    for i in range(4): v.rr(46.7+i*2.6,16.4,1.5,4.8,.5).to(V.lg(0,16.4,0,21.2,(0,'ffffff'),(1,'6a7484'))); v.rr(46.7+i*2.6,16.4,1.5,4.8,.5).net('10131a',.35,.8)
    f=lambda v_: v_.p(('M',46.4,15.4),('L',47.4,12.0),('L',55.4,12.0),('L',56.4,15.4),'Z'); f(v); v.to(V.lg(0,12,0,15.4,(0,'ff6be0'),(1,sang(m,-.2)))); f(v); v.net('10131a',.7)
    f=lambda v_: v_.p(('M',48.0,12.0),('L',47.6,8.4),('C',50,7.2,54.4,7.4,56.8,9.0),('L',54.8,12.0),'Z'); f(v); v.to(V.lg(0,7.6,0,12,(0,'ffffff'),(.4,'b9c3d1'),(1,'5a6474'))); f(v); v.net('10131a',.7); hoc(v,D([(54.6,8.9),(56.8,9.2),(55.4,11.4),(54.0,11.2)],.4),8.6,11.6)
    for i in range(4):                                                                # ong xa sung vuot ra sau
        q=(('M',47.4+i*2.6,23.4),('C',46.2+i*2.5,27.6,42.4+i*2.3,29.4,37.6+i*2.4,31.0+i*.35)); v.p(*q).net('10131a',2.5); v.p(*q).net(V.lg(36,0,58,0,(0,'8fb4ff'),(.3,'d9b0ff'),(.55,'ffe2b0'),(1,'eef3f9')),1.5); v.p(*q).net('ffffff',.45,.9)
    v.p(('M',46.6,32.8),('L',25.4,33.6)).net('10131a',3.4); v.p(('M',46.6,32.8),('L',25.4,33.6)).net(V.lg(0,31.6,0,34.8,(0,'ffffff'),(.45,'b6c1d1'),(1,'48515f')),2.4); v.el(25.0,33.6,.9,1.5).to('0a0b10')
    led(v,[(58.4,26.6),(63.8,29.2),(62.6,30.2),(58.4,28.4)],'ffffff','e6b8ff',.35,2.4); led(v,[(6.6,23.6),(9.0,21.4),(9.0,23.4),(6.6,25.8)],'ffd0c8','ff2a2a',.3,2.3,1.0)
    v.p(('M',9.4,21.4),('C',12,18.9,16.6,18.8,20.6,21.0)).net('ffffff',.9,.85); chuso(v,33.4,29.6,'5',8.2); mep(v,*b1,10.0,-186,20,1.9); mep(v,*b2,7.4,-176,-4,1.5); ongxa(v,3.9,28.8,1.6,4.0,-3)
    kinhgio(v,[(43.6,22.0),(39.8,13.4),(41.6,13.0),(47.0,21.4)],.5,'e6b8ff'); volang(v,38.4,18.6,'ff4fd8')
XE=[X0,X1,X2,X3,X4]
# (tam banh sau, tam banh truoc, R sau, R truoc, mau mam, kieu nan, mau phanh)
BANH=[((16.0,33.0),(52.0,33.0),7.45,7.45,'20242e','5doi','ffd21f'),((16.0,33.0),(53.0,33.0),7.45,7.45,'f4f7fb','6','ff3b30'),((15.0,33.0),(52.0,33.0),7.3,7.3,'2a2f3b','10','ffc51a'),((16.0,33.0),(52.0,33.0),7.45,7.45,'171b22','5canh','b9ff4a'),((15.5,31.5),(55.0,34.0),9.0,6.2,'e8edf4','5doi','ff4fd8')]
def banh2(R,mam,kieu,ph,goc=0,mo_=0):
    q_=math.ceil(2*R+3); v=V(q_,q_); c=q_/2; r=R*.735; x=v.c
    v.el(c,c,R).to(V.rg(c,c,R,(0,'0a0b0f'),(.76,'16181f'),(.90,'2b2f3a'),(.97,'14161c'),(1,'07080b'))); v.el(c,c,R*.90).net('ffffff',.35,.18)
    for i in range(18): a=math.radians(goc+i*20); v.dong(c+math.cos(a)*(R-.55),c+math.sin(a)*(R-.55),.55,'000000',.55,(c+math.cos(a)*(R+.05),c+math.sin(a)*(R+.05)))
    x.new_path(); x.arc(c,c,R*.845,math.radians(goc+200),math.radians(goc+262)); v.net(ph if ph!='ff3b30' else 'ffffff',.7,.95 if not mo_ else .35); x.new_path(); x.arc(c,c,R*.845,math.radians(goc+20),math.radians(goc+82)); v.net(ph if ph!='ff3b30' else 'ffffff',.7,.95 if not mo_ else .35)
    v.el(c,c,r+.35).to('050608'); v.el(c,c,r*.86).to(V.rg(c,c,r*.86,(0,'3b4150'),(.55,'8b95a6'),(.82,'b9c2d0'),(1,'4a5261')))                      # dia phanh
    for i in range(8): a=math.radians(goc+i*45); v.el(c+math.cos(a)*r*.62,c+math.sin(a)*r*.62,.28).to('2a2f3a',.8)
    x.new_path(); x.arc(c,c,r*.70,math.radians(-62),math.radians(-4)); v.net('101218',r*.34); x.new_path(); x.arc(c,c,r*.70,math.radians(-60),math.radians(-6)); v.net(ph,r*.24)                                     # cum phanh mau dung yen
    if mo_: v.el(c,c,r).to(V.rg(c,c,r,(0,hx(sang(mam,.35),.70)),(.30,hx(mam,.34)),(.72,hx(sang(mam,.10),.24)),(1,hx(sang(mam,.30),.55))))
    n={'5doi':5,'6':6,'10':10,'5canh':5}[kieu]
    for i in range(n):
        for q in range(4 if mo_ else 1):
            x.save(); x.translate(c,c); x.rotate(math.radians(goc+i*360/n+q*8)); al=[.92,.46,.26,.13][q] if mo_ else 1
            if kieu=='5doi': fs=[D([(-.55,-.5),(-1.75,-r+.1),(-.85,-r+.1),(-.05,-.8)],.2),D([(.55,-.5),(1.75,-r+.1),(.85,-r+.1),(.05,-.8)],.2)]
            elif kieu=='6': fs=[D([(-.95,-.6),(-1.25,-r+.1),(1.25,-r+.1),(.95,-.6)],.35)]
            elif kieu=='10': fs=[D([(-.42,-.8),(-.62,-r+.1),(.62,-r+.1),(.42,-.8)],.2)]
            else: fs=[D([(-1.05,-.6),(-2.2,-r+.1),(.7,-r+.1),(.9,-.8)],.25)]
            for f in fs: f(v); v.to(V.lg(0,-r,0,0,(0,sang(mam,.55)),(.5,sang(mam,.18)),(1,sang(mam,-.05))),al); (f(v),v.net('000000',.3,.55)) if not mo_ else None
            x.restore()
    v.el(c,c,r+.1).net(sang(mam,.62) if mam<'8' else 'ffffff',.62); v.el(c,c,r-.55).net('000000',.3,.5); v.el(c,c,1.25).to(V.rg(c-.4,c-.4,1.5,(0,'ffffff'),(1,sang(mam,.1)))); v.el(c,c,.62).to(ph); v.el(c,c,1.25).net('0a0b0f',.35,.9)
    x.new_path(); x.arc(c,c,R-.7,math.radians(205),math.radians(285)); v.net('ffffff',.75,.42); return v.mang()
GOC=[5.5,2.7,0,-2.7,-5.5]
def lam(chi=None):
    for i,f in enumerate(XE):
        if chi is not None and i not in chi: continue
        ks=[]
        for lop in ('sau','truoc'):
            v=V(W,H); v.c.save(); f(v,lop); v.c.restore(); m=v.mang(); ks.append([m if g==0 else xoay(m,g,34,34) for g in GOC])
        luu('xe%d'%i,xep(ks[0]+ks[1]),q1=.5)
        b1,b2,R1,R2,mam,k,ph=BANH[i]; n={'5doi':5,'6':6,'10':10,'5canh':5}[k]
        for ten,R in (('banh%d'%i,R1),)+((('banh%dt'%i,R2),) if i==4 else ()):
            luu(ten,xep([banh2(R,mam,k,ph,q*360/n/4) for q in range(4)]+[banh2(R,mam,k,ph,q*360/n/3,1) for q in range(2)]),q1=.5)
def bang(ten,nen=(120,126,140),z=3,ng=2,nguoi_=True,ds=range(5)):
    B=[]
    for i in ds:
        im=Image.open(tep('xe%d'%i,'@4x')).convert('RGBA'); b1,b2,R1,R2,*_=BANH[i]; T=Image.new('RGBA',(68*4+24,44*4+40),nen+(255,)); O=(12,36); T.alpha_composite(im.crop((0,ng*176,272,(ng+1)*176)),O)
        if nguoi_:
            from nv import nguoi
            NG=[[1,2,3,0,4],[23833,23832,23831,0,4],[1,20,21,0,4],[50,2,3,0,4],[1,2,3,0,4]]; p=nguoi(NG[i],14,W=60,H=60).resize((240,240),Image.LANCZOS); T.alpha_composite(p,(O[0]+int(29.5*4)-120,O[1]+int(30.5*4)-160+0)) if O[1]+int(30.5*4)-160>=0 else T.alpha_composite(p.crop((0,-(O[1]+int(30.5*4)-160),240,240)),(O[0]+int(29.5*4)-120,0))
        for (bx,by),t in ((b1,'banh%d'%i),(b2,'banh4t' if i==4 else 'banh%d'%i)): bi=Image.open(tep(t,'@4x')).convert('RGBA'); w=bi.width; T.alpha_composite(bi.crop((0,0,w,w)),(O[0]+int(round(bx*4-w/2)),O[1]+int(round(by*4-w/2))+4*(2-ng)*(1 if bx<34 else -1)))
        T.alpha_composite(im.crop((0,(5+ng)*176,272,(6+ng)*176)),O); B.append(T.resize((T.width*z//2,T.height*z//2),Image.LANCZOS))
    n=len(B); cot=min(3,n); R=Image.new('RGB',(cot*B[0].width,-(-n//cot)*B[0].height),nen); [R.paste(b.convert('RGB'),((i%cot)*b.width,(i//cot)*b.height)) for i,b in enumerate(B)]; R.save(ten); print(R.size)
if __name__=='__main__':
    if 'ghi' not in sys.argv: import lib; os.makedirs('/tmp/t279/lua/rx',exist_ok=True); lib.RA='/tmp/t279/lua/rx'
    lam(); bang('/tmp/t279/lua/xe5.png')
