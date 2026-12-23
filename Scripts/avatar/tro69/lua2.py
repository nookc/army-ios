# lua2.py : lua duoi xe ban 69 (chay, tien, nitro), vet lua tren mat duong, tan lua, sang hat, ong xa. Nhieu tuan hoan nen vong lap khong giat.
import sys, os, numpy as np, math
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from lib import *
Q=4                                                  # diem anh / diem
rng=np.random.RandomState(11); PM=np.concatenate([rng.permutation(256)]*2); GR=rng.normal(size=(256,3)); GR/=np.linalg.norm(GR,axis=1,keepdims=True)
def nhieu(x,y,z,px,py,pz,h=0):
    """nhieu gradient 3 chieu, tuan hoan px, py, pz (so nguyen) ; ra khoang -1..1"""
    xi=np.floor(x).astype(int); yi=np.floor(y).astype(int); zi=np.floor(z).astype(int); xf=x-xi; yf=y-yi; zf=z-zi
    f=lambda t:t*t*t*(t*(t*6-15)+10); u,v,w=f(xf),f(yf),f(zf); r=0
    for i in (0,1):
        for j in (0,1):
            for k in (0,1):
                a=PM[PM[PM[(xi+i)%px+h&255]+(yi+j)%py&255]+(zi+k)%pz&255]; g=GR[a]
                r=r+(u if i else 1-u)*(v if j else 1-v)*(w if k else 1-w)*(g[...,0]*(xf-i)+g[...,1]*(yf-j)+g[...,2]*(zf-k))
    return r*1.55
def fbm(x,y,z,px,py,pz,n=3,h=0,g=.52):
    r=0; a=1; t=0
    for i in range(n): r=r+a*nhieu(x*2**i,y*2**i,z*(i+1),px*2**i,py*2**i,pz*(i+1),h+37*i); t+=a; a*=g
    return r/t
def em(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def bang(T,cot):
    """bang mau: cot = [(T, (r,g,b), alpha)] ; ra RGBA thang (chua nhan alpha)"""
    ts=[c[0] for c in cot]; rgb=np.stack([np.interp(T,ts,[c[1][i]/255 for c in cot]) for i in range(3)],-1); a=np.interp(T,ts,[c[2] for c in cot]); return rgb,a
CAM=[(0,(150,14,0),0),(.05,(178,20,0),.10),(.14,(214,40,4),.42),(.26,(246,78,10),.78),(.40,(255,124,20),.94),(.56,(255,178,44),1),(.74,(255,224,110),1),(.90,(255,248,206),1),(1,(255,255,246),1)]
def lua(W,H,rx,Lg,R0,RM,N=16,o=16,cuon=6,so=.62,duoi=1.0,cao_=0.0,xanh=0,h=0,phun=1.0,quang_=.30,bang_=CAM,tach=.30):
    """W x H diem ; goc lua o (rx, H/2), dai Lg diem ve ben trai. R0 ban kinh o mieng ong, RM lon nhat ; o = co 1 o nhieu ; cuon = so o troi qua trong 1 vong"""
    w,h_=W*Q,H*Q; X,Y=np.meshgrid((np.arange(w)+.5)/Q,(np.arange(h_)+.5)/Q); q=[]
    s=(rx-X)/Lg; sc=np.clip(s,0,1.2)
    for k in range(N):
        t=k/N; tp=2*math.pi
        # duong tim luon song chay ve sau, cang xa cang vay
        yc=H/2-cao_*sc**1.5+ (RM*.34)*sc**1.15*np.sin(tp*(sc*1.25-t*2)+h)+(RM*.20)*sc**1.3*np.sin(tp*(sc*2.7-t*3)+1.7+h)
        r=(R0+(RM-R0)*em(0,.30,sc))*np.clip(1-sc,0,1)**.72*(1+.10*np.sin(tp*(sc*2.1-t*2)+.6))
        gx=(rx-X)/o-t*cuon; gy=(Y-H/2)/(o*.62)+40; gz=np.full_like(X,t*3)
        wx=fbm(gx*.9+11,gy*.9,gz,6 if cuon==6 else cuon,64,3,2,h); wy=fbm(gx*.9+3,gy*.9+9,gz,6 if cuon==6 else cuon,64,3,2,h+90) if False else nhieu(gx,gy+17,gz,cuon,64,3,h+90)
        n=fbm(gx,gy+wy*.55,gz,cuon,64,3,4,h+7)
        d=np.abs(Y-yc-wy*RM*.42*em(.05,.7,sc))/np.maximum(r,.05)
        f=1-d                                                           # 1 o giua, 0 o mep
        amp=.18+.95*em(.02,.85,sc)
        T=f+n*amp*so*1.55-tach*em(.45,1.05,sc)
        T=T*em(-.012,.02,s)                                               # cat o mieng ong
        nong=(1-.62*em(.10,1.0,sc)**.9*duoi)                              # nguoi dan
        T=np.clip(T,0,1.4)*nong*phun
        T=np.where(s<0,0,T); T=np.clip(T,0,1)
        rgb,a=bang(T,bang_)
        if xanh:                                                          # loi xanh trang nitro + hat kim cuong (song xung kich)
            L2=xanh/Lg; e=np.clip(sc/L2,0,1); rr=R0*1.02*(1-e)**.55*(1+.12*np.sin(tp*(sc*6-t*4))); dd=np.abs(Y-H/2-(yc-H/2)*.5)/np.maximum(rr,.05)
            c=np.clip(1.15-dd,0,1)*np.where(e<1,1,0)*em(-.012,.015,s); hat=.5+.5*np.cos(tp*(e*3.0)); c1=em(0,.5,c); c2=em(.35,.95,c)*(.45+.55*hat)
            hao=np.exp(-(((Y-H/2)/(R0*1.5))**2))*np.exp(-(np.maximum(s,0)/(L2*.9))**2)*em(-.012,.015,s)*.55
            mau1=np.array([70,150,255])/255; mau2=np.array([205,240,255])/255
            rgb=rgb*(1-(hao*.75)[...,None])+mau1*(hao*.75)[...,None]; a=np.maximum(a,hao*.9)
            rgb=rgb*(1-(c1*.92)[...,None])+mau1*1.05*(c1*.92)[...,None]; rgb=rgb*(1-c2[...,None])+mau2*c2[...,None]; a=np.maximum(a,c1)
        m=np.concatenate([np.clip(rgb,0,1)*a[...,None],a[...,None]],-1).astype(np.float32)
        if quang_:                                                        # hao quang mem om quanh lua
            b=ND.gaussian_filter(a*np.clip(1.2-sc*.5,0,1),RM*.42*Q); b=np.clip(b*quang_,0,1)
            mep=np.minimum(np.minimum(X,W-X)/3.0,np.minimum(Y,H-Y)/2.6); b*=np.clip(mep,0,1)
            g=np.concatenate([np.stack([b*1.0,b*.42,b*.06],-1),b[...,None]],-1); m=m+g*(1-m[...,3:4])
        q.append(np.clip(m,0,1))
    return q
def xemthu(q,ten,ms=35,nen=(58,60,72),z=2,lan=3):
    """phim xem thu: q khung RGBA nhan alpha"""
    import cv2; h,w=q[0].shape[:2]; f=cv2.VideoWriter(ten,cv2.VideoWriter_fourcc(*'mp4v'),1000/ms,(w*z//2*2//1,h*z))
    for _ in range(lan):
        for m in q: b=np.array(nen)/255; im=(m[...,:3]+b*(1-m[...,3:4]))*255; im=cv2.resize(im.clip(0,255).astype(np.uint8)[...,::-1],(w*z//2*2//1,h*z),interpolation=cv2.INTER_CUBIC); f.write(im)
    f.release()
def bang_xem(ds,ten,cot=4,nen=(58,60,72)):
    h=max(m.shape[0] for m in ds); w=max(m.shape[1] for m in ds); n=len(ds); r=-(-n//cot); B=Image.new('RGBA',(cot*(w+8),r*(h+8)),nen+(255,))
    for i,m in enumerate(ds): B.alpha_composite(pil(m),((i%cot)*(w+8)+4,(i//cot)*(h+8)+4))
    B.convert('RGB').save(ten); print(ten,B.size)
if __name__=='__main__':
    import time; t0=time.time()
    L=lua(100,36,95,90,4.2,9.6,N=16,o=15,cuon=6,cao_=2,xanh=34,h=3)
    M=lua(60,22,56,50,2.9,5.6,N=12,o=11,cuon=5,cao_=1.2,h=21)
    S_=lua(40,16,37,31,2.3,3.9,N=12,o=8.5,cuon=4,cao_=.7,h=43)
    print('ve',round(time.time()-t0,1),'s'); bang_xem(L[:8],'/tmp/t279/lua/l.png',2); bang_xem(M[:8],'/tmp/t279/lua/m.png',4); bang_xem(S_[:8],'/tmp/t279/lua/s.png',4)
    np.save('/tmp/t279/lua/l.npy',np.array(L,np.float16)); np.save('/tmp/t279/lua/m.npy',np.array(M,np.float16)); np.save('/tmp/t279/lua/s.npy',np.array(S_,np.float16))
