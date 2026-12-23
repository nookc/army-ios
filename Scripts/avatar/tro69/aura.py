# aura.py RA : hao quang chay quanh pet tien hoa cap III, IV (app ban 69 ve sau / truoc pet). 10 mau x 3 co ; ma = 146000 + mau*300 + co*100 + {0..11 cap III sau, 20..35 cap IV sau, 40..55 cap IV truoc}
import sys, os, math, random, numpy as np, cv2
sys.path[:0]=['/tmp/t277/dx/nhap/ve','/tmp/t279/pet']
from lua2 import fbm, nhieu, em; from pet_ve import MAU, ghi, sao_, net
CO=[(56,62,13.5,13.5),(70,76,18.5,18),(92,88,27,22)]              # khung W x H (diem), ban kinh than ; tam than o giua khung (W/2, H/2 + 5)
Q=4; GOC=146000
def truong(c,N,o,cuon,cao,h):                                      # lua mem om than, ngon thon dai boc len ; tra ve (T, long, d)
    W,H,rx,ry=CO[c]; X,Y=np.meshgrid((np.arange(W*Q)+.5)/Q-W/2,(np.arange(H*Q)+.5)/Q-H/2-5); ra=[]; tp=2*math.pi
    for k in range(N):
        t=k/N; up=np.clip((-Y+ry*.35)/ry,0,2.6)                       # 0 o nua duoi, tang dan len tren
        gz=np.full_like(X,t*3); w=nhieu(X/(o*1.9)+7,Y/(o*2.6)+t*cuon/2+40,gz,64,cuon//2,3,h+50); x=X+w*(1.0+2.4*np.minimum(up,1.6))
        nl=nhieu(x/o+31,Y/(o*3.1)+t*cuon/2+64,gz,64,cuon//2,3,h); ns=nhieu(x/(o*.52)+11,Y/(o*1.7)+t*cuon+20,gz,64,cuon,3,h+9)      # van doc keo dai = ngon lua
        dinh=ry*(1.12+cao*np.clip(1-(np.abs(x)/(rx*1.18))**1.7,0,1)*(1+.42*nl+.18*ns)); R=np.where(Y<0,np.maximum(dinh,ry*.6),ry*1.10)
        d=np.sqrt((x/(rx*(1.20+.07*nl)))**2+(Y/R)**2); T=(1.32-d)*1.9+(nl*.34+ns*.20)*np.clip(.35+up*.75,0,1.3)
        ra.append((np.clip(T,0,1.4),em(.50,1.05,d)*.88+.12,d))
    return ra,X,Y
def to(T,long,mau,cap,X,Y,W,H):
    T_,C_,S_,P_=mau; ngoai=P_ if cap==4 else C_
    a=em(.02,.85,T)*(.74 if cap==4 else .56)*long; c=ngoai+(C_-ngoai)*em(.18,.60,T)[...,None]; vien=np.exp(-((T-.62)/.20)**2); c=c+(S_-c)*(vien*.55+em(.80,1.30,T)*.35)[...,None]          # duong sang chay doc ria trong
    mep=np.clip(np.minimum(np.minimum(X+W/2,W/2-X)/5.,np.minimum(Y+H/2+5,H/2-5-Y)/6.),0,1); mep=mep*mep*(3-2*mep); a=(a*mep).astype(np.float32); c=c.astype(np.float32)
    b=cv2.GaussianBlur(a,(0,0),9)*.62*mep; m=np.concatenate([c*a[...,None],a[...,None]],-1); g=np.concatenate([np.broadcast_to(C_,c.shape)*b[...,None],b[...,None]],-1); return (m+g*(1-m[...,3:4])).astype(np.float32)
def dai(c,k,N,mau,sau):                                              # 2 dai sang bay vong quanh than (nghieng) ; tra anh nhan alpha, chi nua sau / nua truoc
    W,H,rx,ry=CO[c]; L=np.zeros((H*Q,W*Q,4),np.float32); T_,C_,S_,P_=mau
    for j in range(2):
        n=150; pts=[]
        for i in range(n):
            u=i/n; a=2*math.pi*(k/N+j*.5)-u*2.5; ex,ey=math.cos(a)*rx*1.42,math.sin(a)*ry*.40; g=(-.34 if j==0 else .34); x=ex*math.cos(g)-ey*math.sin(g)*1.0; y=ex*math.sin(g)+ey*math.cos(g)+ (1.5 if j else -1.5); z=math.sin(a); pts.append((x,y,z,u))
        for (x,y,z,u) in reversed(pts):
            if (z<0)!=sau: continue
            m=min(1,abs(z)*5); r=(1-u)**.75; px,py=(x+W/2)*Q,(y+H/2+5)*Q; mc=C_ if j==0 else P_
            for (R,al,cc) in ((2.5*r+.5,.045,mc),(1.25*r+.25,.16,S_),(.62*r+.12,.5,np.ones(3,np.float32))):
                q=R*Q; x0,y0=int(px-q-1),int(py-q-1); x1,y1=int(px+q+2),int(py+q+2)
                if x0<0 or y0<0 or x1>=W*Q or y1>=H*Q: continue
                XX,YY=np.meshgrid(np.arange(x0,x1)+.5-px,np.arange(y0,y1)+.5-py); e=np.clip(1-np.sqrt(XX*XX+YY*YY)/q,0,1); e=(e*e*(3-2*e)*al*m*(1-u)**.6)[...,None].astype(np.float32); L[y0:y1,x0:x1]=np.concatenate([cc*e,e],-1)+L[y0:y1,x0:x1]*(1-e)
        x,y,z,u=pts[0]
        if (z<0)==sau: sao_(L,(x+W/2)*Q,(y+H/2+5)*Q,3.0*Q,S_,1.0)
    return L
def hat(L,c,k,N,mau,seed,n,truoc):                                    # tan lua / hat sang boc len
    W,H,rx,ry=CO[c]; r=random.Random(seed); T_,C_,S_,P_=mau
    for i in range(n):
        x0=r.uniform(-1.2,1.2)*rx; ph=r.random(); v=r.choice((1,1,2)); u=(k/N*v+ph)%1; y=ry*1.0-u*ry*3.1; x=x0*(1-.25*u)+math.sin(2*math.pi*(u*1.5+ph))*2.2; s=math.sin(math.pi*u)**.8; px,py=(x+W/2)*Q,(y+H/2+5)*Q
        if s<.08 or not(10<px<W*Q-10 and 10<py<H*Q-10): continue
        if i%3==0: sao_(L,px,py,(1.5+r.random()*1.4)*Q*(.55+.45*s),S_ if i%2 else P_,s)
        else:
            R=(.75+.6*r.random())*Q; x_,y_=int(px),int(py); d=int(R*2.6)+1; XX,YY=np.meshgrid(np.arange(x_-d,x_+d+1)+.5-px,np.arange(y_-d,y_+d+1)+.5-py); q=np.sqrt(XX*XX+YY*YY); a=(np.clip(1.25-q/R,0,1)+np.exp(-(q/(R*1.5))**2)*.45)*s; a=np.clip(a,0,1)[...,None].astype(np.float32); cc=C_+(np.ones(3)-C_)*np.clip(1.1-q/R,0,1)[...,None]; b=L[y_-d:y_+d+1,x_-d:x_+d+1]
            if b.shape[:2]==a.shape[:2]: L[y_-d:y_+d+1,x_-d:x_+d+1]=np.concatenate([cc*a,a],-1)+b*(1-a)
    return L
def lam(ma,A,RA):
    H,W=A.shape[0]//4,A.shape[1]//4; ghi(A,'%s/hd4/item/%d.png'%(RA,ma),128); ghi(cv2.resize(A,(W*2,H*2),interpolation=cv2.INTER_AREA),'%s/hd/item/%d.png'%(RA,ma),128); ghi(cv2.resize(A,(W,H),interpolation=cv2.INTER_AREA),'%s/medium/item/%d.png'%(RA,ma),64)
def mot_mau(a):
    m,RA=a
    for c in range(3):
        W,H=CO[c][:2]; z=np.load('/tmp/t279/aura/t%d.npz'%c); X,Y=z['X'],z['Y']; mau=MAU[m]; g=GOC+m*300+c*100
        for k in range(12): A=to(z['t3'][k],z['l3'][k],mau,3,X,Y,W,H); hat(A,c,k,12,mau,900+m*10+c,9+c*2,False); lam(g+k,A,RA)
        for k in range(16):
            A=to(z['t4'][k],z['l4'][k],mau,4,X,Y,W,H); hat(A,c,k,16,mau,500+m*10+c,12+c*3,False); b=dai(c,k,16,mau,True); A=b+A*(1-b[...,3:4]); lam(g+20+k,A,RA); f=dai(c,k,16,mau,False); hat(f,c,k,16,mau,700+m*10+c,4+c,True); lam(g+40+k,f,RA)
    return m
if __name__=='__main__':
    RA=sys.argv[1]; [os.makedirs(RA+'/%s/item'%q,exist_ok=True) for q in ('hd4','hd','medium')]
    for c in range(3):
        a,X,Y=truong(c,12,[5.2,6.6,8.6][c],4,.42,3+c); b,_,_=truong(c,16,[4.8,6.2,8.0][c],6,.62,17+c); np.savez('/tmp/t279/aura/t%d.npz'%c,X=X.astype(np.float32),Y=Y.astype(np.float32),t3=np.stack([q[0] for q in a]).astype(np.float32),l3=np.stack([q[1] for q in a]).astype(np.float32),t4=np.stack([q[0] for q in b]).astype(np.float32),l4=np.stack([q[1] for q in b]).astype(np.float32))
    ms=[int(x) for x in sys.argv[2:]] or list(range(10)); from multiprocessing import Pool
    with Pool(1) as p: print(list(p.imap(mot_mau,[(m,RA) for m in ms])))
