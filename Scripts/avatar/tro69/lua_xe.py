# lua_xe.py : hinh lua duoi xe Dua Xe ban 69 -> dx_lua1 (chay), dx_lua2 (tien), dx_lua3 (nitro), dx_luabanh (banh sau boc chay), dx_vetlua (vet chay tren duong),
#             dx_tanlua (tan lua), dx_hat (sang hat xuong duong), dx_bung (phut lua luc bam nitro), dx_ong (ong xa). "ghi" = ghi vao kho hinh, khong co = chi ve bang xem
import sys, os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from lua2 import *
CAM2=[(0,(150,10,0),0),(.05,(176,16,0),.12),(.13,(210,36,2),.46),(.24,(244,74,8),.80),(.38,(255,118,16),.95),(.55,(255,166,34),1),(.72,(255,208,78),1),(.88,(255,238,160),1),(1,(255,251,226),1)]
TP=2*math.pi
def luoi(W,H): return np.meshgrid((np.arange(W*Q)+.5)/Q,(np.arange(H*Q)+.5)/Q)
def gop(rgb,a): return np.concatenate([np.clip(rgb,0,1)*a[...,None],a[...,None]],-1).astype(np.float32)
def hao(m,a,X,Y,W,H,ban,luong,mx=4.0,my=3.4):          # quang mem om quanh lua, tat dan truoc mep khung
    b=ND.gaussian_filter(a,ban*Q*.8)*luong; mep=np.clip(np.minimum(np.minimum(X,W-X)/mx,np.minimum(Y,H-Y)/my),0,1); b=np.clip(b*mep*mep*(3-2*mep),0,1)
    b=np.clip(b-.016,0,1); m=m+np.concatenate([np.stack([b,b*.56,b*.16],-1),b[...,None]],-1)*(1-m[...,3:4]); mep=np.clip(np.minimum(X/3.0,np.minimum(Y,H-Y)/1.6),0,1)[...,None]; return np.clip(m*mep,0,1).astype(np.float32)
def ngon(W,H,rx,Lg,R0,RM,N,o,cuon,cao_,h,gia=1.55,quang_=.25):
    """ngon lua ong xa (chay, tien): goc (rx, H/2), dai Lg ve ben trai"""
    X,Y=luoi(W,H); s=(rx-X)/Lg; sc=np.clip(s,0,1.3); q=[]
    for k in range(N):
        t=k/N; gx=(rx-X)/o-t*cuon; gz=np.full_like(X,t*3); gy0=(Y-H/2)/(o*.8)+40
        ux=nhieu(gx+5,gy0,gz,cuon,64,3,h+60); uy=nhieu(gx+2,gy0+9,gz,cuon,64,3,h+90)
        dy=Y-H/2+cao_*sc**1.4+uy*RM*(.12+.95*em(.05,.9,sc))+RM*.20*sc*np.sin(TP*(sc*1.2-t*2)+h)
        gy=dy/(o*.40)+40; g2=(rx-X+ux*o*.55)/(o*1.35)-t*cuon; n=nhieu(g2,gy,gz,cuon,64,3,h+7)*.60+nhieu(g2*2+3,gy*1.9,gz*2,cuon*2,128,6,h+17)*.28+nhieu(g2*4+1,gy*3.4,gz*2,cuon*4,256,6,h+27)*.14
        r=(R0+(RM-R0)*em(0,.26,sc)**.8)*(1-em(.30,1.12,sc)*.96); f=(r-np.abs(dy))/RM
        T=np.clip(f*gia+n*(.22+.95*em(0,.55,sc))-.16*em(.4,1.15,sc),0,1.5)*em(-.010,.012,s); T=np.clip(T*(1-.50*em(.08,1.0,sc)),0,1)
        rgb,a=bang(T,CAM); q.append(hao(gop(rgb,a),a*np.clip(1.15-sc*.55,0,1),X,Y,W,H,RM*.5,quang_))
    return q
def nitro(W,H,rx,Lg,R0,RM,N,o,cuon,cao_,h,xanh,day=1.0,gia=1.2,toi=.30,quang_=.25):
    """lua nitro: tia xanh trang co hat kim cuong o goc, lua cam nhieu luoi boc quanh va keo dai"""
    X,Y=luoi(W,H); s=(rx-X)/Lg; sc=np.clip(s,0,1.3); q=[]; tim=np.array([104,92,255])/255; lam=np.array([54,150,255])/255; tr=np.array([236,250,255])/255
    for k in range(N):
        t=k/N; gz=np.full_like(X,t*3); gx=(rx-X)/o-t*cuon; gy0=(Y-H/2)/(o*.8)+40
        ux=nhieu(gx+5,gy0,gz,cuon,64,3,h+60); uy=nhieu(gx+2,gy0+9,gz,cuon,64,3,h+90); dy=Y-H/2+cao_*sc**1.4+uy*RM*(.06+.90*em(.10,.95,sc))+RM*.20*sc*np.sin(TP*(sc*1.2-t*2)+h)
        gy=dy/(o*.36)+40; g2=(rx-X+ux*o*.55)/(o*1.5)-t*cuon; n1=nhieu(g2,gy,gz,cuon,64,3,h+7); n=n1*.56+nhieu(g2*2+3,gy*1.9,gz*2,cuon*2,128,6,h+17)*.32+nhieu(g2*4+1,gy*3.4,gz*2,cuon*4,256,6,h+27)*.17
        r=(R0*1.15+(RM-R0*1.15)*em(0,.30,sc)**.75)*(1-em(.42,1.10,sc)*.97); f=(r-np.abs(dy))/RM
        T=f*gia+n*(.26+1.02*em(.02,.60,sc))*day-.13*em(.5,1.1,sc)-toi*em(0,.35,1-np.abs(dy)/np.maximum(r,.1))*(.35+.65*np.abs(n1))*em(.18,.45,sc)
        mieng=em(-.008,.010,s); T=np.clip(T,0,1.4)*mieng; T=np.clip(T*(1-.42*em(.12,1.0,sc)),0,1); rgb,a=bang(T,CAM2)
        e=np.clip(sc*Lg/xanh,0,1); dyt=Y-H/2+uy*RM*.10*e+.5*np.sin(TP*(e*1.3-t*3))*e; rr=np.maximum(R0*1.06*(1-e**1.5)**.9*(1+.09*np.cos(TP*(e*3.6))),.02); c=np.clip(1-np.abs(dyt)/rr,0,1)*(e<1)*mieng; tat=1-em(.55,1.0,e)
        vo=np.exp(-(dyt/(R0*1.75))**2)*np.exp(-(e/.72)**3)*mieng; rgb=rgb*(1-(vo*.80)[...,None])+tim*(vo*.80)[...,None]; a=np.maximum(a,vo*.85)
        c1=em(0,.40,c)*(.25+.75*tat); rgb=rgb*(1-(c1*.90)[...,None])+lam*(c1*.90)[...,None]; hat=(.5+.5*np.cos(TP*e*3.6))**1.7; c2=em(.18,.85,c)*(.30+.70*hat)*(.2+.8*tat); rgb=rgb*(1-c2[...,None])+tr*c2[...,None]; a=np.maximum(a,c1)
        q.append(hao(gop(rgb,a),a*np.clip(1.15-sc*.55,0,1),X,Y,W,H,RM*.45,quang_))
    return q
def banh(W=52,H=32,cx=39,cy=20,R=8.6,N=12,h=5,o=9,cuon=4):
    """banh sau boc chay: lua om nua sau vanh lop, gio keo thanh nhieu luoi dai ve sau ; long mam de trong"""
    X,Y=luoi(W,H); q=[]; kc=np.hypot(X-cx,Y-cy); g=np.degrees(np.arctan2(cy-Y,cx-X))                 # 0 = phia sau, + = len tren, 180 = phia truoc
    for k in range(N):
        t=k/N; gz=np.full_like(X,t*3); gx=(cx-X)/o-t*cuon; gy=(Y-cy)/(o*.75)+40; ux=nhieu(gx+5,gy,gz,cuon,64,3,h+60); uy=nhieu(gx+2,gy+9,gz,cuon,64,3,h+90); xa=np.clip((cx-X)/36,0,1.2)
        om=1-em(62,118,np.abs(g+8)); vong=(1-np.abs(kc-R-.5)/2.9)*om                                    # vanh lua nua sau
        dy=Y-(cy-.8)+uy*5.0*em(.2,1,xa)+4.4*np.clip(xa-.18,0,2)**1.4; cao=(R+1.8)*(1-em(.20,1.02,xa)*.98); duoi=(cao-np.abs(dy))/(R+1.8)*em(.14,.30,xa)
        gy2=dy/(o*.40)+40; g2=(cx-X+ux*o*.5)/(o*1.45)-t*cuon; n1=nhieu(g2,gy2,gz,cuon,64,3,h+7); n=n1*.58+nhieu(g2*2+3,gy2*1.9,gz*2,cuon*2,128,6,h+17)*.34+nhieu(g2*4+1,gy2*3.4,gz*2,cuon*4,256,6,h+27)*.16
        T=np.maximum(vong*1.0,duoi*.92)+n*(.34+.80*em(.12,.6,xa))-.22*em(.0,.5,duoi)*(.4+.6*np.abs(n1))-.10*em(.5,1,xa); T=T*em(R*.80,R*1.02,kc)*(1-em(cy+R-.6,cy+R+1.6,Y))*(1-em(cx+1,cx+8,X))
        T=np.clip(T*(1-.42*em(.25,1,xa)),0,1); rgb,a=bang(T,CAM2); q.append(hao(gop(rgb,a),a,X,Y,W,H,2.2,.22,3,2.4))
    return q
def vet_chay(W=34,H=24,N=9,h=0,cao=13.5):
    """1 dom lua tren mat duong theo tuoi doi 0..N-1: bung len, liem ve sau theo gio, thap dan, con than hong"""
    X,Y=luoi(W,H); q=[]; dat=H-5.0; cao0=dat-Y
    for k in range(N):
        u=(k+.35)/N; len_=(em(0,.13,u)*.30+.70)*(1-em(.22,1.0,u))**.85; hh=cao*len_+1.2; gx=(X+cao0*.75)/7.0+u*1.2+20; gy=cao0/7.5-u*3.4+40; gz=np.full_like(X,u*2.2+.3)
        ux=nhieu(gx*.9+5,gy*.9,gz,64,64,64,h+60); n=nhieu(gx+ux*.5,gy,gz,64,64,64,h+7)*.62+nhieu(gx*2.1+3,gy*1.8,gz*2,64,64,64,h+17)*.34+nhieu(gx*4.2+1,gy*3.4,gz*2,64,64,64,h+27)*.18
        rong=np.exp(-(np.abs(X-W*.52+cao0*.42)/(W*.33))**3.2); nh=nhieu((X+cao0*.5)/6.0+7,np.full_like(X,3.3),gz*1.6,64,64,64,h+44)
        f=1-np.maximum(cao0,0)/(hh*(.70+.75*np.clip(nh+.35,0,1.1))+.01); T=(f*1.02+n*(.36+.55*np.clip(cao0/hh,0,1)))*rong*np.where(cao0<0,np.exp(-(cao0/1.7)**2),1)
        T=np.clip(T*(1.0-.52*u),0,1); T=np.where(cao0>hh*1.9,0,T); rgb,a=bang(T,CAM2)
        nen_=np.exp(-((Y-dat)/2.1)**2)*np.exp(-(np.abs(X-W*.52)/(W*.36))**4)*(1-em(.55,1.0,u))*.55                  # vet hong tren nhua duong
        m=gop(rgb,a); m=m+np.concatenate([np.stack([nen_,nen_*.40,nen_*.06],-1),nen_[...,None]],-1)*(1-m[...,3:4]); q.append(hao(m,a,X,Y,W,H,2.2,.18,3,2.4))
    return q
def tan():                                                                          # tan lua: 0-2 vet dai con nong, 3-5 dom nguoi dan
    q=[]; X,Y=luoi(12,6)
    for (dai,b,nong) in ((4.0,.95,1.0),(3.0,.85,.86),(2.2,.75,.70),(1.3,.72,.58),(1.0,.62,.42),(.8,.52,.28)):
        d=np.hypot(np.maximum(np.abs(X-6)-dai*.5*np.clip(1-(X-6)/12,0,2),0),Y-3); T=np.clip(1.15-d/b*.62,0,1)*nong; rgb,a=bang(np.clip(T,0,1),CAM2); hh=np.exp(-(d/(b*1.9))**2)*.42*nong
        m=gop(rgb,a); m=m+np.concatenate([np.stack([hh,hh*.42,hh*.06],-1),hh[...,None]],-1)*(1-m[...,3:4]); mep=np.clip(np.minimum(np.minimum(X,12-X)/1.2,np.minimum(Y,6-Y)/.9),0,1); q.append((m*mep[...,None]).astype(np.float32))
    return q
def hat():                                                                          # sang hat xuong mat duong: 3 muc (chay, tien, nitro), 132 x 26, goc o (110, 13)
    q=[]; X,Y=luoi(132,26)
    for (Lg,ry,a0) in ((34,5.2,.34),(54,7.2,.46),(96,10.2,.66)):
        dx=np.where(X<110,(110-X)/Lg,(X-110)/16); d=np.sqrt(dx*dx+((Y-13)/ry)**2); a=a0*np.clip(1-d,0,1)**1.35; q.append(np.concatenate([np.stack([a,a*(.58+.22*np.clip(1-d*1.6,0,1)),a*(.16+.24*np.clip(1-d*2,0,1))],-1),a[...,None]],-1).astype(np.float32))
    return q
def bung(W=60,N=7,h=9):                                                              # phut lua luc bam nitro: chop trang -> qua cau lua -> vong lua tan
    X,Y=luoi(W,W); c=W/2; d=np.hypot(X-c,(Y-c)*1.08); g=np.arctan2(Y-c,X-c); q=[]
    for k in range(N):
        u=k/(N-1); gz=np.full_like(X,u*1.8+.2); cs,sn=np.cos(g),np.sin(g); n=nhieu(cs*2.3+20,sn*2.3+20,d/7.5-u*2.6+30,64,64,64,h)*.6+nhieu(cs*4.6+20,sn*4.6+20,d/4.2-u*3.6+30,64,64,64,h+9)*.36+nhieu(X/3.2+9,Y/3.2+9,gz*3,64,64,64,h+19)*.2
        R=7+20*(1-(1-u)**2.2); dam=9.5*(1-u)**.7+2.2; T=(1-np.abs(d-R*.62)/dam)*(1.18-.85*u)+n*(.55+.5*u); loi=np.exp(-(d/(8.5+6*u))**2)*(1-em(.0,.55,u))*1.3; T=np.clip(np.maximum(T,loi)*(1-em(R+3,R+9,d)),0,1)*(1-.55*em(.55,1,u)); rgb,a=bang(T,CAM2); a=a*(1-em(.62,1.02,u)*.75)
        m=hao(gop(rgb,a),a,X,Y,W,W,4.5,.45*(1-u*.7),4,4); q.append(m)
    return q
def ong():                                                                          # ong xa ma kem 9 x 7, mieng ong ben trai
    v=V(10,7); f=lambda: v.p(('M',2.0,1.2),('L',10,1.7),('L',10,5.3),('L',2.0,5.8),'Z'); f(); v.to(V.lg(0,1.2,0,5.8,(0,'f4f7fb'),(.30,'c3ccd8'),(.55,'7f8a9b'),(1,'39404e'))); f(); v.net('1c212c',.7,.9); v.el(2.1,3.5,1.35,2.35).to('2a303c'); v.el(2.1,3.5,1.35,2.35).net('dfe6ee',.6,.95); v.el(2.2,3.5,.75,1.6).to('ff9a3a',.85); return v
def lam(ghi=True):
    d={'lua1':ngon(44,20,40,34,2.2,4.8,12,8,4,1.2,43),'lua2':ngon(66,28,61,54,2.8,7.0,12,11,5,2,21),'lua3':nitro(112,44,106,98,3.9,11.0,16,15,7,4,3,34),'luabanh':banh(),'vetlua':vet_chay(h=0)+vet_chay(h=50,cao=11.5)+vet_chay(h=120,cao=15),'tanlua':tan(),'hat':hat(),'bung':bung()}
    if ghi:
        for t,q in d.items(): luu_nho(t,q)
        L_=ong(); luu('ong',L_.mang(),a4=6,a1=24)
    return d
MUC={'lua1':(3,16),'lua2':(3,16),'lua3':(4,18),'luabanh':(3,16),'vetlua':(4,18),'tanlua':(3,12),'hat':(1,8),'bung':(4,18)}
def luu_nho(ten,q):
    """ghi @4x (bang 256 mau co do trong) va 1x"""
    import imagequant; m=np.concatenate(q,0); a=m[...,3:4]; k0=.05 if ten!='hat' else .004; a2=np.clip((a-k0)/(1-k0),0,1); m=m*np.where(a>1e-4,a2/np.maximum(a,1e-4),0); im=pil(m); ba=MUC[ten][0]        # phan mo nhat bo han: nen sang khong hien vet ban
    if ten!='hat': im=imagequant.quantize_pil_image(gon(im,3,ba),dithering_level=.6,max_colors=256,min_quality=0,max_quality=100)
    im.save(tep(ten,'@4x'),optimize=True); m1=nho(m,4); m1=np.where(m1[...,3:4]<.05,0,m1); i1=gon(pil(m1),6,MUC[ten][1]); i1=imagequant.quantize_pil_image(i1,dithering_level=.3,max_colors=64 if ten!='lua3' else 80,min_quality=0,max_quality=100); i1.save(tep(ten),optimize=True)
    print('%-8s %3d khung %s  4x %d KB, 1x %.1f KB'%(ten,len(q),im.size,os.path.getsize(tep(ten,'@4x'))//1024,os.path.getsize(tep(ten))/1024))
if __name__=='__main__':
    if 'ghi' not in sys.argv: os.environ['RA_DX']='/tmp/t279/lua/ra'; import lib; os.makedirs('/tmp/t279/lua/ra',exist_ok=True); lib.RA='/tmp/t279/lua/ra'
    d=lam(True)
    for t,(cot) in (('luabanh',6),('vetlua',9),('tanlua',6),('hat',1),('bung',7)): bang_xem(d[t],'/tmp/t279/lua/x_%s.png'%t,cot)
