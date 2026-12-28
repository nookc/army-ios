# moc.py : hinh thanh tich luong cua man Mo hop (ban 79) -> /tmp/t308/moc/anh/<ten>.png + @4x.png. Tu thiet ke
import cairocffi as C, numpy as np, cv2, math, os, sys
sys.path.insert(0,'/tmp/t300/ve'); import hop as K
A='/tmp/t308/moc/anh/'; hx,lum=K.hx,K.lum; os.makedirs(A,exist_ok=True)
MAU={1:'2f8df0',2:'9a4ff0',3:'ff9326',4:'f0364a',5:'ffc928',6:'ff5fd2'}
VANG=hx('dfa43c'); THEP=hx('6d7688')
def mat(w,h): s=C.ImageSurface(C.FORMAT_ARGB32,w,h); c=C.Context(s); c.set_antialias(C.ANTIALIAS_BEST); return s,c
def lay(s): w,h=s.get_width(),s.get_height(); return np.frombuffer(bytes(s.get_data()),np.uint8).reshape(h,s.get_stride()//4,4)[:,:w].astype(np.float32)
def tach(p): a=p[...,3:]; q=p.copy(); q[...,:3]=np.where(a>0,q[...,:3]*255/np.maximum(a,1e-3),0); return np.clip(q+.5,0,255).astype(np.uint8)
def ra(p,t): h,w=p.shape[:2]; assert w%4==0==h%4,(t,w,h); cv2.imwrite(A+t+'@4x.png',tach(p)); cv2.imwrite(A+t+'.png',tach(cv2.resize(p,(w//4,h//4),interpolation=cv2.INTER_AREA)))
def hat(p,k,s=1,seed=1):                    # hat vat lieu, giu do trong
    r=np.random.default_rng(seed); h,w=p.shape[:2]; z=r.normal(0,1,(h,w)).astype(np.float32); n=cv2.GaussianBlur(np.tile(z,(3,3)),(0,0),s)[h:2*h,w:2*w]; n/=n.std()+1e-6; p[...,:3]=np.clip(p[...,:3]*(1+k*n[...,None]),0,p[...,3:]); return p
def len_(p,q): a=q[...,3:]/255; return q+p*(1-a)           # q de len p (deu da nhan do trong)
def quang(p,s,k,m=None):                    # quang sang quanh hinh
    q=cv2.GaussianBlur(p,(0,0),s)*k
    if m is not None: b=q[...,3:]; q=np.concatenate([b*np.array(m[::-1],np.float32),b],-1)
    return np.clip(len_(q,p),0,255)

# ---- thanh ray: 24 x 20 lap ngang. vien vang tren duoi co hat cuom, long mang toi
def ray():
    w,h=96,80; s,c=mat(w*3,h)
    c.rectangle(0,2,w*3,76); K.to(c,(.05,.035,.02))
    for y0,l in ((4,1),(60,-1)):
        c.rectangle(0,y0,w*3,16); K.to(c,K.kimloai(0,y0,10,16,VANG)); c.rectangle(0,y0+(14 if l>0 else 0),w*3,2.2); K.to(c,lum(VANG,.28)); c.rectangle(0,y0+(1 if l>0 else 13),w*3,1.8); K.to(c,lum(VANG,1.8)+(.75,))
        for i in range(-1,19):              # hoa van khac: canh la + hat
            x=i*24+12; c.new_path(); c.move_to(x-9,y0+8); c.curve_to(x-5,y0+3,x+1,y0+3,x+4,y0+8); c.curve_to(x+1,y0+13,x-5,y0+13,x-9,y0+8); c.close_path(); K.to(c,K.lg(0,y0+3,0,y0+13,(0,lum(VANG,.42)),(1,lum(VANG,1.5)))); K.dinh(c,x+10,y0+7.6,3.1,lum(VANG,1.25))
    c.rectangle(0,20,w*3,40); K.to(c,K.lg(0,20,0,60,(0,(.015,.02,.045)),(.35,(.045,.06,.11)),(.8,(.09,.12,.20)),(1,(.17,.21,.32))))
    c.rectangle(0,20,w*3,10); K.to(c,K.lg(0,20,0,30,(0,(0,0,0,.75)),(1,(0,0,0,0)))); c.rectangle(0,57,w*3,1.6); K.to(c,(.62,.72,.95,.30))
    for i in range(12): c.rectangle(i*24+11,50,2,7); K.to(c,(.6,.7,.95,.13))
    p=lay(s)[:,w:2*w].copy(); return hat(p,.045,.9,3)
ra(ray(),'mh_ray')

# ---- dong nang luong: 6 hang 64 x 12, lap ngang, soi sang uon luon, giua sang mep toi
def dong(m,seed):
    w,h=256,48; yy,xx=np.mgrid[0:h,0:w].astype(np.float32); X=xx/w*2*np.pi; Y=(yy-(h-1)/2)/(h/2); r=np.random.default_rng(seed)
    wx=.55*np.sin(X*1+2.1*Y+r.random()*6)+.35*np.sin(2*X-1.7*Y+r.random()*6); wy=.20*np.sin(2*X+r.random()*6)+.12*np.sin(5*X+1.2+r.random()*6)
    n=np.zeros((h,w),np.float32); e=n.copy()
    for k,a,ky in ((1,.8,1.6),(2,.9,2.4),(3,.8,3.4),(5,.55,4.6),(8,.35,6.0)): n+=a*np.sin(k*X+ky*(Y+wy)+2.0*wx+r.random()*6.28)
    n/=1.7; g=1-np.abs(n); e=np.clip(g,0,1)**5
    n2=sum(a*np.sin(k*X+ky*(Y-wy)-1.6*wx+q) for k,a,ky,q in ((2,.8,2.8,1.),(4,.8,4.4,2.),(7,.5,6.5,3.))); e2=np.clip(1-np.abs(n2/1.2),0,1)**9
    v=np.clip(1-Y*Y,0,1); M=np.array(hx(m),np.float32); D=np.array(lum(hx(m),.30),np.float32); L=np.array(lum(hx(m),1.55),np.float32)
    if m==MAU[6]:                           # cau vong: doi sac theo chieu ngang
        t=(xx/w)[...,None]; pal=np.array([hx('ff4fa8'),hx('ff9a3c'),hx('ffe25a'),hx('54f0a0'),hx('48b8ff'),hx('a56bff'),hx('ff4fa8')],np.float32); q=np.clip(t*6,0,5.999); i=q.astype(int)[...,0]; f=q-i[...,None]; M=pal[i]*(1-f)+pal[np.minimum(i+1,6)]*f; D=M*.32; L=M+(1-M)*.55
    b=(.18+.62*v**.8+.22*np.clip(n,-1,1)*v)[...,None]; q=D*(1-b)+M*b; q=q+(L-q)*np.clip(e*.95*v+.05,0,1)[...,None]; q=q+(1-q)*np.clip(e2*.85*v**1.2+ (e*e2)*.5,0,.92)[...,None]
    sang=np.exp(-((yy-9)/3.2)**2)[...,None]*.42; q=q+(1-q)*sang; q*=(1-.55*np.exp(-((yy-(h-2))/4.5)**2)-.25*np.exp(-(yy/2.2)**2))[...,None]
    p=np.empty((h,w,4),np.float32); p[...,:3]=np.clip(q,0,1)[...,::-1]*255; p[...,3]=255; return p
ra(np.vstack([dong(MAU[k],40+k) for k in range(1,7)]),'mh_dong')

# ---- vien ngoc 6 dang: dia vang chau giu, sang / tat
def da(kieu,r):                             # duong bao vien da
    P=[]
    if kieu==1: P=[(r*math.cos(a),r*math.sin(a)) for a in (math.pi/12+i*math.pi/6 for i in range(12))]                         # tron nhieu mat
    if kieu==2: P=[(r*1.02*math.cos(a),r*1.02*math.sin(a)) for a in (math.pi/6+i*math.pi/3-math.pi/2*0 for i in range(6))]; P=[(x*.95,y*1.06) for x,y in P]; P=[(x*math.cos(math.pi/6)-y*math.sin(math.pi/6),x*math.sin(math.pi/6)+y*math.cos(math.pi/6)) for x,y in P]   # luc giac
    if kieu==3:                                                                                                                # giot
        for i in range(14): a=-math.pi/2+i*2*math.pi/14; k=1+.34*max(0,math.cos(a+math.pi/2))**5; P.append((r*.86*math.cos(a)*(1-.16*max(0,-math.sin(a))),r*.92*math.sin(a)*k+r*.10))
    if kieu==4:                                                                                                                # tim
        for i in range(18): t=i*2*math.pi/18; P.append((r*.066*16*math.sin(t)**3,-r*.064*(13*math.cos(t)-5*math.cos(2*t)-2*math.cos(3*t)-math.cos(4*t))-r*.02))
    if kieu==5:                                                                                                                # sao 5 canh
        for i in range(10): a=-math.pi/2+i*math.pi/5; q=r*1.10 if i%2==0 else r*.62; P.append((q*math.cos(a),q*math.sin(a)+r*.05))
    if kieu==6: P=[(-r*.62,-r*.72),(-r*.20,-r*.80),(r*.20,-r*.80),(r*.62,-r*.72),(r*1.02,-r*.22),(r*.55,r*.36),(0,r*.98),(-r*.55,r*.36),(-r*1.02,-r*.22)]   # kim cuong
    return P
def vien(k,bat):
    w=144; x=y=72; s,c=mat(w,w); m=hx(MAU[k]); V=VANG if bat else THEP; g=lum
    # dia: bong do, vanh kim loai 2 tang, rang cua nho
    c.arc(x,y+3,62,0,7); K.to(c,K.rg(x,y+3,66,(.80,(0,0,0,.55)),(1,(0,0,0,0))))
    for i in range(24): a=i*math.pi/12; c.new_path(); c.arc(x+56*math.cos(a),y+56*math.sin(a),6.2,0,7); K.to(c,K.rg(x+56*math.cos(a),y+56*math.sin(a),6.5,(0,g(V,1.55)),(.55,V),(1,g(V,.34)),fx=x+54*math.cos(a)-2,fy=y+54*math.sin(a)-2.6))
    c.arc(x,y,55,0,7); K.to(c,K.lg(28,18,112,126,(0,g(V,1.75)),(.25,g(V,1.15)),(.5,g(V,.62)),(.72,g(V,.95)),(1,g(V,.40))),True); K.net(c,g(V,.24),2.4)
    c.arc(x,y,45.5,0,7); K.to(c,K.lg(36,30,106,114,(0,g(V,.36)),(.5,g(V,.8)),(1,g(V,1.65))),True); K.net(c,g(V,.22),1.6)
    for i in range(16):                       # net khac tren vanh
        a=i*math.pi/8+.2; c.move_to(x+47.5*math.cos(a-.07),y+47.5*math.sin(a-.07)); c.line_to(x+53*math.cos(a),y+53*math.sin(a)); c.line_to(x+47.5*math.cos(a+.07),y+47.5*math.sin(a+.07)); K.net(c,g(V,.36),1.5)
    c.arc(x,y,42,0,7); K.to(c,K.rg(x,y+8,44,(0,g(m,.50) if bat else (.10,.11,.15)),(.7,g(m,.22) if bat else (.05,.055,.08)),(1,(.01,.01,.02))),True); K.net(c,(0,0,0,.8),2)
    if bat: c.arc(x,y,40,0,7); K.to(c,K.rg(x,y,40,(0,g(m,1.6)+(.75,)),(.6,g(m,1.1)+(.25,)),(1,m+(0,))))
    d0=lay(s); s,c=mat(w,w)
    # vien da: mat ngoai chieu sang theo huong, mat ban o giua, chop trang
    r=35.5; P=[(x+a,y+b) for a,b in da(k,r)]; cx=sum(p[0] for p in P)/len(P); cy=sum(p[1] for p in P)/len(P); Q=[(cx+(a-cx)*.54,cy+(b-cy)*.54-1.2) for a,b in P]; n=len(P); rd=np.random.default_rng(k*7)
    M=m if bat else tuple(.62*(.30*m[0]+.59*m[1]+.11*m[2])*.55+.38*v*.42 for v in m)
    for i in range(n):
        j=(i+1)%n; A_,B_=P[i],P[j]; nx,ny=(A_[0]+B_[0])/2-cx,(A_[1]+B_[1])/2-cy; l=math.hypot(nx,ny) or 1; q=(-nx*.45-ny*.85)/l; e=.50+.62*max(0,q)+.20*max(0,-q)*(rd.random())+.16*rd.random()
        mm=M
        if k==6 and bat: t=i/n; mm=[hx(z) for z in ('ff6fb4','ffb35a','fff07a','6cf7b4','66c8ff','b98bff','ff7ee0','ff9ad0','8ad8ff')][i%9]
        c.new_path(); [c.line_to(*p) for p in (A_,B_,Q[j],Q[i])]; c.close_path(); K.to(c,K.lg(*A_,*Q[i],(0,g(mm,e*.85 if e<1 else 1+(e-1)*1.1)),(1,g(mm,min(1.7,e*1.25)))),True); K.net(c,g(mm,.55 if not bat else 1.45)+(.55,),1.1)
        if i%2==0: z=((A_[0]+B_[0])/2,(A_[1]+B_[1])/2); c.new_path(); [c.line_to(*p) for p in (z,Q[j],Q[i])]; c.close_path(); K.to(c,(1,1,1,.20*max(0,q)+.05) if q>-.1 else (0,0,0,.14))
    c.new_path(); [c.line_to(*p) for p in Q]; c.close_path(); mt=hx('f6f2ff') if k==6 and bat else M; K.to(c,K.lg(cx-14,cy-18,cx+12,cy+18,(0,g(mt,1.78 if bat else 1.35)),(.42,g(mt,1.22)),(.62,g(mt,.92)),(1,g(mt,1.35))),True); K.net(c,(1,1,1,.55 if bat else .22),1.2)
    c.new_path(); [c.line_to(*p) for p in P]; c.close_path(); K.net(c,g(M,.22),2.2)
    c.save(); c.translate(cx-9,cy-11); c.rotate(-.55); c.scale(1,.42); c.arc(0,0,8.5,0,7); c.restore(); K.to(c,(1,1,1,.92 if bat else .35))
    if bat: K.sao(c,cx+15,cy-15,9,.18,4); K.to(c,(1,1,1,.95))
    d1=lay(s)
    if bat: d1=quang(d1,5,.85,lum(m,1.35))
    s,c=mat(w,w)                              # chau giu
    for a in ((-.78,.78,2.36,-2.36) if k in (1,6) else (-1.05,1.05,2.1,-2.1) if k==2 else (.0,2.2,-2.2) if k==3 else (.35,2.8,-2.6,-.55) if k==4 else (.94,2.2,-.3-.33,-2.5)):
        X,Y=x+41*math.cos(a),y+41*math.sin(a); c.save(); c.translate(X,Y); c.rotate(a); c.new_path(); c.move_to(8,-6.5); c.curve_to(0,-7,-9,-4,-11,0); c.curve_to(-9,4,0,7,8,6.5); c.close_path(); c.restore(); K.to(c,K.rg(X,Y,11,(0,g(V,1.75)),(.5,V),(1,g(V,.36)),fx=X-3,fy=Y-4),True); K.net(c,g(V,.22),1.4)
    p=len_(len_(d0,d1),lay(s)); p=hat(p,.035,.8,k)
    if bat: p=quang(p,6,.55,lum(m,1.2))
    return p
ra(np.vstack([np.hstack([vien(k,False),vien(k,True)]) for k in range(1,7)]),'mh_ngoc')

# ---- dau thanh: dia vang + tinh the luong
def dau():
    w=144; x=y=72; s,c=mat(w,w); V=VANG; g=lum; m=hx('3fd4ff')
    c.arc(x,y+3,60,0,7); K.to(c,K.rg(x,y+3,64,(.80,(0,0,0,.55)),(1,(0,0,0,0))))
    P=[]
    for i in range(16): a=i*math.pi/8; q=61 if i%2==0 else 54; P.append((x+q*math.cos(a),y+q*math.sin(a)))
    c.new_path(); [c.line_to(*p) for p in P]; c.close_path(); K.to(c,K.lg(26,16,114,128,(0,g(V,1.8)),(.3,g(V,1.1)),(.55,g(V,.58)),(.78,V),(1,g(V,.38))),True); K.net(c,g(V,.22),2.4)
    c.arc(x,y,46,0,7); K.to(c,K.lg(36,30,106,114,(0,g(V,.36)),(.5,g(V,.8)),(1,g(V,1.7))),True); K.net(c,g(V,.2),1.6); c.arc(x,y,41,0,7); K.to(c,K.rg(x,y+6,42,(0,(.42,.16,.08)),(.65,(.20,.05,.05)),(1,(.05,.01,.02))))
    d0=lay(s); s,c=mat(w,w)
    d1=np.zeros((w,w,4),np.float32); q=cv2.imread('/tmp/t300/anh/mh_luong@4x.png',-1).astype(np.float32); q[...,:3]*=q[...,3:]/255; ys,xs=np.where(q[...,3]>20); q=q[ys.min():ys.max()+1,xs.min():xs.max()+1]; k=76/max(q.shape[:2]); q=cv2.resize(q,None,fx=k,fy=k,interpolation=cv2.INTER_AREA); h_,w_=q.shape[:2]; y0,x0=74-h_//2,72-w_//2; d1[y0:y0+h_,x0:x0+w_]=q
    d1=quang(d1,5,.75,lum(VANG,1.25)); p=len_(d0,d1); return quang(hat(p,.03,.8,9),6,.4,lum(V,1.3))
ra(dau(),'mh_dau')

# ---- vong sang no ra khi du moc 64 x 64 (trang, app nhuom mau)
yy,xx=np.mgrid[0:256,0:256].astype(np.float32); r=np.hypot(xx-127.5,yy-127.5); a=np.exp(-((r-104)/6.0)**2)*250+np.exp(-((r-98)/16.0)**2)*90*(r<112); ra(np.vstack([np.repeat(np.clip(a*k,0,255)[...,None],4,-1) for k in (1,.72,.42,.18)]),'mh_vong')
# ---- hat sang bay 8 x 8 (trang)
yy,xx=np.mgrid[0:32,0:32].astype(np.float32); r=np.hypot(xx-15.5,yy-15.5)/15.5; ra(np.repeat((np.clip(1-r,0,1)**1.6*255)[...,None],4,-1),'mh_hat')
# ---- xem thu
def tren(p,nen=(34,26,20)): a=p[...,3:]/255; return (p[...,:3]+np.array(nen,np.float32)*(1-a)).clip(0,255).astype(np.uint8)
def doc(t): q=cv2.imread(A+t+'@4x.png',-1).astype(np.float32); q[...,:3]*=q[...,3:]/255; return q
if __name__=='__main__':
    N=doc('mh_ngoc'); R=doc('mh_ray'); D=doc('mh_dong'); E=doc('mh_dau'); cv=np.zeros((640,1760,4),np.float32)
    def dan(p,x,y): h,w=p.shape[:2]; cv[y:y+h,x:x+w]=len_(cv[y:y+h,x:x+w],p)
    for k in range(6): dan(N[k*144:k*144+144,:144],20+k*170,10); dan(N[k*144:k*144+144,144:],20+k*170,160)
    dan(E,1080,10); y=330
    for i in range(17): dan(R,60+i*96,y)
    X=[60+80]+[60+80+280*(i+1) for i in range(5)]
    for i in range(3):
        for x in range(X[i],X[i+1] if i<2 else X[i]+190,256): l=min(256,(X[i+1] if i<2 else X[i]+190)-x); dan(D[i*48:i*48+48,:l],x,y+16)
    dan(E,X[0]-72,y-32)
    for i in range(5): dan(N[i*144:i*144+144,144:] if i<2 else N[i*144:i*144+144,:144],X[i+1]-72,y-32)
    for k in range(6): dan(D[k*48:k*48+48],20+k*280,520)
    cv2.imwrite('/tmp/t308/moc/xem/moc.png',tren(cv))
