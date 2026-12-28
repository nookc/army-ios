# khu.py : hinh khu "Chien truong sinh ton" tren ban do thanh pho (tu ve): doanh trai, du tha thung, co bay, ghim nho, tranh trong ghim lon
import cairocffi as C, numpy as np, cv2, math, random
N=8; OUT='/tmp/t307/nutc/'
VIEN=(.17,.11,.07)
def mat(w,h):
    s=C.ImageSurface(C.FORMAT_ARGB32,w*N,h*N); c=C.Context(s); c.scale(N,N); c.set_line_join(C.LINE_JOIN_ROUND); c.set_line_cap(C.LINE_CAP_ROUND); return s,c
def h(x): x=x.lstrip('#'); return tuple(int(x[i:i+2],16)/255 for i in (0,2,4))
def to(c,mau,vien=.8,v=VIEN):
    c.set_source_rgb(*h(mau)) if isinstance(mau,str) else c.set_source(mau)
    if vien: c.fill_preserve(); c.set_source_rgb(*v); c.set_line_width(vien); c.stroke()
    else: c.fill()
def dg(x0,y0,x1,y1,*m):
    g=C.LinearGradient(x0,y0,x1,y1)
    for i,k in enumerate(m): g.add_color_stop_rgb(i/(len(m)-1),*h(k))
    return g
def da(c,p):
    c.move_to(*p[0]); [c.line_to(*q) for q in p[1:]]; c.close_path()
def tron(c,x,y,rx,ry): c.save(); c.translate(x,y); c.scale(rx,ry); c.new_sub_path(); c.arc(0,0,1,0,2*math.pi); c.restore()
def luu(s,ten,W,H):
    a=np.frombuffer(bytes(s.get_data()),np.uint8).reshape(H*N,W*N,4).astype(np.float32)
    for k,d in ((4,'ct4/'),(1,'ct/')):
        q=N//k; b=a.reshape(H*k,q,W*k,q,4).mean((1,3)); al=b[...,3:]; r=np.where(al>0,b[...,:3]*255/np.maximum(al,1e-6),0); o=np.dstack([np.clip(r,0,255),al]).round().astype(np.uint8)
        cv2.imwrite(OUT+d+ten+'.png',o)
    return a
R=random.Random(4)
# ---------------------------------------------------------------- doanh trai 84 x 62, tam ho = (42, 44)
W,H=84,62; s,c=mat(W,H); cx,cy=42,44
def nen(rx,ry,lech):
    p=[]
    for i in range(44):
        t=2*math.pi*i/44; k=1+.055*math.sin(3*t+lech)+.045*math.sin(7*t+1.3*lech)+.02*R.uniform(-1,1); p.append((cx+rx*k*math.cos(t),cy+ry*k*math.sin(t)))
    c.move_to((p[0][0]+p[-1][0])/2,(p[0][1]+p[-1][1])/2)
    for i in range(44):
        a=p[i]; b=p[(i+1)%44]; m=((a[0]+b[0])/2,(a[1]+b[1])/2); c.curve_to(*a,*a,*m)
    c.close_path()
nen(39.5,16.8,.4); c.set_source_rgba(.33,.42,.16,.55); c.fill()          # co chay xem quanh bai dat
nen(37.5,15.4,.4); to(c,dg(0,28,0,60,'#e2c188','#cda267','#b48650'),.7,(.45,.30,.15))
c.save(); nen(37.2,15.1,.4); c.clip()
for x,y,rx,ry in ((30,51,6,2.2),(57,47,5,1.9),(44,38,4,1.4)):              # ho dan
    tron(c,x,y+.5,rx+1.6,ry+.9); c.set_source_rgba(.93,.80,.58,.8); c.fill(); tron(c,x,y,rx,ry); c.set_source(dg(0,y-ry,0,y+ry,'#6d4a2a','#a37844')); c.fill()
c.set_line_width(.9)
for d in (0,2.6):                                                          # vet banh xe
    c.set_source_rgba(.52,.35,.18,.45); c.set_dash([1.5,1.1]); c.move_to(8,53+d); c.curve_to(26,45+d,48,54+d,78,42+d); c.stroke()
c.set_dash([])
for i in range(46): x,y=R.uniform(6,78),R.uniform(31,59); c.rectangle(x,y,.7,.5); c.set_source_rgba(.45,.30,.15,.35); c.fill()
c.restore()
def bong(x,y,rx,ry): tron(c,x,y,rx,ry); c.set_source_rgba(.20,.12,.05,.28); c.fill()
def co(truoc):
    for i in range(44):
        t=2*math.pi*(i+.3*math.sin(i*2.7))/44; x,y=cx+38*math.cos(t),cy+15.8*math.sin(t)
        if (y>cy)!=bool(truoc) or 16<x<60 and y>50: continue
        c.set_source_rgb(*h(['#4f9a35','#3f842c','#6bb246'][i%3])); c.set_line_width(.7)
        for k in (-1,0,1): c.move_to(x+k*.6,y); c.line_to(x+k*1.3,y-2.2-(i*7%5)*.2); c.stroke()
co(0)
# rao day thep sau
for x in (14,22,30,38,46,54): 
    c.move_to(x,33.5); c.line_to(x,29.2); c.set_source_rgb(*h('#6b4a2c')); c.set_line_width(1.1); c.stroke()
c.set_line_width(.35); c.set_source_rgb(.36,.33,.30)
for y in (30.2,31.8): c.move_to(13,y); c.line_to(55,y); c.stroke()
# leu
bong(20,43.8,12.5,2.4)
da(c,[(9.5,43),(19,28.5),(31,31.5),(33,44)]); to(c,dg(10,0,33,0,'#7c8d45','#64753a','#56662f'),.8)
da(c,[(9.5,43),(19,28.5),(25.5,44.6)]); to(c,dg(0,28,0,45,'#9aab5b','#73843f'),.8)
da(c,[(14.6,43.7),(18.6,34),(21.6,44.2)]); to(c,'#2c2a1c',.6)
for x,y in ((26,35),(29,39),(27.5,41.8),(23.5,32.4)): tron(c,x,y,1.7,1.1); c.set_source_rgba(.25,.32,.12,.6); c.fill()
c.move_to(19,28.5); c.line_to(19,26.6); c.set_source_rgb(*VIEN); c.set_line_width(.9); c.stroke()
# choi canh
bong(62,45.6,9.5,2.1)
c.set_line_width(1.9); c.set_source_rgb(*VIEN)
for a,b in (((56.5,45.6),(58,25)),((67.5,45.6),(66,25)),((60,43),(60.6,25)),((64,43),(63.4,25))): c.move_to(*a); c.line_to(*b); c.stroke()
c.set_line_width(1.05); c.set_source_rgb(*h('#a8743f'))
for a,b in (((56.5,45.4),(58,25)),((67.5,45.4),(66,25)),((60,42.8),(60.6,25)),((64,42.8),(63.4,25))): c.move_to(*a); c.line_to(*b); c.stroke()
c.set_line_width(.9); c.set_source_rgb(*h('#8a5c30'))
for a,b in (((57,40),(67,34)),((67,40),(57.4,34)),((57.3,33.6),(66.5,28.4)),((66.6,33.6),(57.6,28.4))): c.move_to(*a); c.line_to(*b); c.stroke()
c.rectangle(54.6,17.6,14.8,7.6); to(c,dg(0,17,0,25,'#c98f52','#9a6534'),.8)
c.set_line_width(.5); c.set_source_rgb(.34,.20,.10)
for x in (57.6,60.6,63.6,66.6): c.move_to(x,18); c.line_to(x,24.8); c.stroke()
c.rectangle(55.8,12.4,12.4,5.4); to(c,'#33261a',.6); c.rectangle(57.4,13.6,3.4,2.2); c.set_source_rgba(1,.83,.40,.95); c.fill()
da(c,[(52.8,13.2),(62,6.6),(71.2,13.2)]); to(c,dg(53,0,71,0,'#7f9346','#5d6e35'),.8)
c.move_to(62,6.8); c.line_to(62,1.2); c.set_source_rgb(*VIEN); c.set_line_width(1); c.stroke()
# thung go, thung phuy
def thung(x,y,a):
    c.rectangle(x,y,a,a*.86); to(c,dg(0,y,0,y+a,'#d39a55','#a66f38'),.7); c.set_line_width(.55); c.set_source_rgb(.36,.22,.10); c.move_to(x+.6,y+.6); c.line_to(x+a-.6,y+a*.86-.6); c.move_to(x+a-.6,y+.6); c.line_to(x+.6,y+a*.86-.6); c.stroke()
bong(74,47.6,5,1.3); thung(70.2,41.4,6.6); thung(72,36.6,5.2)
def phuy(x,y,m1,m2):
    c.rectangle(x,y,4.6,6.4); to(c,dg(x,0,x+4.6,0,m1,m2),.7); tron(c,x+2.3,y,2.3,.9); to(c,m1,.6); c.set_line_width(.5); c.set_source_rgba(.1,.05,.02,.5); c.move_to(x,y+3.2); c.line_to(x+4.6,y+3.2); c.stroke()
bong(38.5,47.4,5,1.2); phuy(34.4,40.6,'#d2573a','#a23a26'); phuy(39.4,41.6,'#5d7d93','#3f5a6d')
# tuong bao cat phia truoc
def bao(x,y): 
    c.save(); c.translate(x,y); c.new_path(); c.move_to(-3,-1.1); c.curve_to(-3.3,-2.2,3.3,-2.2,3,-1.1); c.curve_to(3.5,1.5,-3.5,1.5,-3,-1.1); c.close_path(); to(c,dg(0,-2,0,1.4,'#ead3a2','#bd9c63'),.6,(.36,.24,.12)); c.restore()
for i in range(8): bao(17+i*5.6,55.2+1.5*math.sin(math.pi*i/7))
for i in range(6): bao(22.8+i*5.6,52.4+1.6*math.sin(math.pi*(i+.5)/6))
co(1)
A=luu(s,'tp_dao',W,H)
# ---------------------------------------------------------------- co 4 khung 13 x 9
s,c=mat(13,36)
for k in range(4):
    p=k*math.pi/2; o=k*9; y=lambda x: o+3.9+.95*math.sin(p-x*.62)*min(1,x/3)
    c.move_to(.7,o+1.3)
    for x in np.linspace(.7,11.8,14): c.line_to(x,y(x)-2.6+.12*x)
    for x in np.linspace(11.8,.7,14): c.line_to(x,y(x)+2.6-.12*x)
    c.close_path(); to(c,dg(0,o,0,o+8,'#f0503a','#c42a22'),.7)
    c.set_source_rgb(1,.86,.35); tron(c,5,y(5),1.2,1.2); c.fill()
B=luu(s,'tp_co',13,36)
# ---------------------------------------------------------------- du tha thung 24 x 32 (day thung = day hinh)
s,c=mat(24,32)
def du(c,x,y,r,ma=('#f4463a','#fff6ea')):
    n=6; g=lambda i:(x-r+2*r*i/n); d=y+r*.10
    for i in range(n):
        a,b=g(i),g(i+1); m=(a+b)/2; c.move_to(x,y-r*.86); 
        c.curve_to(x+(a-x)*.62,y-r*.86,a,y-r*.52,a,d); c.curve_to(a+(b-a)*.25,d-r*.13,b-(b-a)*.25,d-r*.13,b,d); c.curve_to(b,y-r*.52,x+(b-x)*.62,y-r*.86,x,y-r*.86); c.close_path(); to(c,ma[i%2],.45)
    c.save(); c.move_to(x-r,d); c.curve_to(x-r,y-r*.95,x+r,y-r*.95,x+r,d); c.set_line_width(.8); c.set_source_rgb(*VIEN); c.stroke(); c.restore()
    return [(g(i),d) for i in (0,1,2,3,4,5,6)]
q=du(c,12,10.5,11)
c.set_line_width(.35); c.set_source_rgb(.25,.20,.16)
for a in q: c.move_to(*a); c.line_to(12+(a[0]-12)*.22,23.6); c.stroke()
c.rectangle(8.2,23.4,7.6,7.4); to(c,dg(0,23,0,31,'#d9a05a','#a26b36'),.8); c.rectangle(11.1,23.8,1.8,6.6); c.set_source_rgb(*h('#8fae4a')); c.fill(); c.rectangle(8.6,26.2,6.8,1.6); c.set_source_rgb(*h('#8fae4a')); c.fill()
D=luu(s,'tp_du',24,32)
# ---------------------------------------------------------------- no nho 6 khung 18 x 18 (chan = day khung)
s,c=mat(18,108)
def cum(o,ds):
    for x,y,r,m,al in ds: tron(c,x,o+y,r,r); c.set_source_rgba(*h(m),al); c.fill()
cum(0,[(9,14,2.6,'#fff7c8',1),(9,14,1.4,'#ffffff',1)])
for k in range(8): a=k*math.pi/4+.2; c.move_to(9+3*math.cos(a),14+3*math.sin(a)*.8); c.line_to(9+5.2*math.cos(a),14+4.4*math.sin(a)*.8); c.set_source_rgb(1,.80,.25); c.set_line_width(.9); c.stroke()
cum(18,[(6.4,12.6,3.6,'#f0601e',1),(11.8,12.8,3.5,'#f0601e',1),(9,9.8,4.1,'#f7801f',1),(9,13,3.9,'#ffb52e',1),(9,12.4,2.3,'#fff0a8',1)])
cum(36,[(5.4,11.4,3.4,'#7a5a48',.85),(12.8,11.2,3.4,'#7a5a48',.85),(9,7.6,4.1,'#8d6a55',.9),(9,12,3.8,'#f07a22',.95),(9,12.8,2.2,'#ffc94a',1)])
cum(54,[(5.2,10,3.3,'#8a7467',.62),(13,9.6,3.2,'#8a7467',.62),(9,6,4,'#9c8678',.66),(9,11,3.2,'#a8938a',.6)])
cum(72,[(5.4,8.4,3,'#a39389',.38),(12.8,7.8,2.9,'#a39389',.38),(9,4.8,3.4,'#b1a299',.40)])
cum(90,[(6,6.6,2.4,'#b5a89f',.18),(12.4,6,2.3,'#b5a89f',.18),(9,3.8,2.5,'#c0b4ab',.20)])
luu(s,'tp_no',18,108)
# ---------------------------------------------------------------- ghim nho 18 x 22 (mui = day giua)
s,c=mat(18,22)
c.move_to(4,1); c.line_to(14,1); c.curve_to(16,1,17,2.2,17,4); c.line_to(17,13); c.curve_to(17,15,16,16,14,16); c.line_to(12,16); c.line_to(9,21); c.line_to(6,16); c.line_to(4,16); c.curve_to(2,16,1,15,1,13); c.line_to(1,4); c.curve_to(1,2.2,2,1,4,1); c.close_path(); to(c,dg(0,0,0,21,'#ffb13d','#f0641e'),1.1)
c.set_source_rgb(1,1,1); c.set_line_width(1.35); tron(c,9,8.5,4.1,4.1); c.stroke()
for a,b in (((9,2.6),(9,5.9)),((9,11.1),(9,14.4)),((3.1,8.5),(6.4,8.5)),((11.6,8.5),(14.9,8.5))): c.move_to(*a); c.line_to(*b); c.stroke()
tron(c,9,8.5,1.1,1.1); c.fill()
E=luu(s,'tp_dau',18,22)
# ---------------------------------------------------------------- tranh trong ghim lon 40 x 40
s,c=mat(40,40); c.save(); c.move_to(6,1); c.line_to(34,1); c.curve_to(38,1,39,2,39,6); c.line_to(39,33); c.curve_to(39,37,38,38,34,38); c.line_to(6,38); c.curve_to(2,38,1,37,1,33); c.line_to(1,6); c.curve_to(1,2,2,1,6,1); c.close_path(); c.clip()
c.rectangle(0,0,40,40); c.set_source(dg(0,0,0,30,'#ff7a3a','#ffb457','#ffe39a')); c.fill()
g=C.RadialGradient(27,22,1,27,22,15); g.add_color_stop_rgba(0,1,1,.85,1); g.add_color_stop_rgba(.35,1,.95,.6,.9); g.add_color_stop_rgba(1,1,.85,.4,0); c.set_source(g); c.paint()
da(c,[(0,29),(6,20),(11,25),(17,16.5),(24,25),(30,21),(40,29),(40,40),(0,40)]); to(c,'#c2542e',0)
da(c,[(0,31),(7,27),(14,30),(24,27.5),(33,30.5),(40,28),(40,40),(0,40)]); to(c,'#4b3a2b',0)
for x,y,k in ((3.5,31,1.1),(8,32.5,.8),(35.5,31.5,1.2),(31.5,33,.8)):
    for j in range(3): da(c,[(x-3*k+j*.5,y-j*2.1*k),(x,y-4*k-j*2.1*k),(x+3*k-j*.5,y-j*2.1*k)]); to(c,'#2c2419',0)
q=du(c,16,12.5,10.5,('#ef3b30','#fff3e2')); c.set_line_width(.4); c.set_source_rgb(.22,.14,.10)
for a in q: c.move_to(*a); c.line_to(16,23.4); c.stroke()
tron(c,16,24.2,1.7,1.7); to(c,'#2c2018',0); c.set_source_rgb(*h('#2c2018')); c.set_line_width(2.3); c.move_to(16,26.2); c.line_to(16,30.4); c.stroke(); c.set_line_width(1.2)
for a,b in (((16,26.4),(13.2,23.6)),((16,26.4),(18.8,23.6)),((16,30.2),(14.3,33.8)),((16,30.2),(17.9,33.4))): c.move_to(*a); c.line_to(*b); c.stroke()
c.restore()
F=luu(s,'tp_ghim',40,40)
# ---------------------------------------------------------------- xem thu tren nen ban do that
a=cv2.imread('/tmp/t289/nat/ra/p1/v0.png'); b=a[250:760,40:560].copy(); K=5
def dan(ten,x,y,neo=33,khung=None):
    p=cv2.imread(OUT+'ct4/'+ten+'.png',-1)
    if khung: p=p[khung[0]*khung[1]*4:(khung[0]+1)*khung[1]*4]
    p=cv2.resize(p,(p.shape[1]*K//4,p.shape[0]*K//4),interpolation=cv2.INTER_CUBIC).astype(float); X,Y=int(x*K-40-p.shape[1]/2),int(y*K-250-p.shape[0]); al=p[...,3:]/255
    y0,x0=max(0,-Y),max(0,-X); h1,w1=min(p.shape[0],b.shape[0]-Y),min(p.shape[1],b.shape[1]-X); b[Y+y0:Y+h1,X+x0:X+w1]=(b[Y+y0:Y+h1,X+x0:X+w1]*(1-al[y0:h1,x0:w1])+p[y0:h1,x0:w1,:3]*al[y0:h1,x0:w1]).round().clip(0,255).astype(np.uint8)
X,Y=56,96
dan('tp_dao',X,Y+18); dan('tp_co',X+26.5,Y-33.6,khung=(1,9)); dan('tp_du',X-3,Y-6); dan('tp_no',X+16,Y+6,khung=(1,18)); dan('tp_no',X-12,Y+11,khung=(2,18))
q=[b.copy()]; dan('tp_dau',X,Y+2); q.append(b)
f=np.full((160*3,160*3,3),255,np.uint8); p=cv2.resize(cv2.imread(OUT+'ct4/tp_ghim.png',-1),(480,480),interpolation=cv2.INTER_CUBIC).astype(float); al=p[...,3:]/255; f=(f*(1-al)+p[...,:3]*al).astype(np.uint8); f=cv2.copyMakeBorder(f,15,15,15,15,cv2.BORDER_CONSTANT,value=(90,160,90))
cv2.imwrite(OUT+'x.jpg',np.hstack(q+[f]))
