# xe_mon.py : 10 sieu xe x 5 cap -> (1) hinh mon do mac (z 70, ve de len nguoi: khoang nguoi ngoi de trong) vong dung + vong di ; (2) hinh chay trong Dua Xe (4x)
#   python3 xe_mon.py RA [k ...]     RA/hd/item/<ma>.png (2x), RA/medium/item/<ma>.png (1x), RA/mon.json (dx, dy, ds khung)
import sys, os, json
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from lua_xe import *; import lua_xe
from xe3 import *
import cv2; from concurrent.futures import ProcessPoolExecutor
GOC_MON,GOC_DUA=130000,132000            # ma hinh: mon = 130000 + k*100 + cap: 0,10,20,36,60 (dung) ; dua = 132000 + k*16
W0,H0=156,88; OX,OY=74,34                # khung ve lon (diem), goc khung xe 68 x 44 ; mat dat = OY + 40.4
VACH=np.array([0,10,20,38,62])
def mauso(c): c=c.lstrip('#'); return np.array([int(c[i:i+2],16) for i in (0,2,4)],float)/255
def doimau(m,cl):                        # doi mau lua theo do nong (giong DxMau trong app)
    a=m[...,3:4]; r=np.where(a>1e-4,m[...,:3]/np.maximum(a,1e-4),0); g=r[...,1]*255; xanh=(r[...,2]>r[...,0]+.095); t=np.clip(g-10,0,None); d,gi,s=[mauso(c) for c in cl]; tr=np.ones(3)
    c=np.where((t<100)[...,None],d+(gi-d)*np.clip(t/100,0,1)[...,None],np.where((t<205)[...,None],gi+(s-gi)*np.clip((t-100)/105,0,1)[...,None],s+(tr-s)*np.clip((t-205)/41,0,1)[...,None]))
    c=np.where(xanh[...,None],r,c); return np.concatenate([c*a,a],-1).astype(np.float32)
def dat(B,m,x,y,mo_=1.0):                # chong mang m (nhan alpha, 4x) len B tai (x, y) diem
    X,Y=int(round(x*4)),int(round(y*4)); x0,y0=max(0,X),max(0,Y); x1,y1=min(B.shape[1],X+m.shape[1]),min(B.shape[0],Y+m.shape[0])
    if x1<=x0 or y1<=y0: return
    q=m[y0-Y:y1-Y,x0-X:x1-X]*mo_; B[y0:y1,x0:x1]=q+B[y0:y1,x0:x1]*(1-q[...,3:4])
def lop(k,l,bd=False): v=V(W,H); sieu(v,l,k,bd); return nho(v.mang(),2)
def dai_sang(n,k,cl,rx,ry,cx,cy,day,do_dai,lech=0):          # dai sang muot bay vong quanh xe: tra ve (phan sau xe, phan truoc xe)
    A=np.zeros((H0*4,W0*4,4),np.float32); B=A.copy(); d,g,s=[mauso(c) if isinstance(c,str) else c for c in cl]; N=170; tr=np.ones(3)
    for j in reversed(range(N)):
        u=j/N; a=2*math.pi*(k/n+lech)-u*do_dai; x,y=(cx+math.cos(a)*rx)*4,(cy+math.sin(a)*ry)*4; L=A if math.sin(a)<0 else B; r=(1-u)**.75
        for (R,al,c) in ((2.3*day*r+.4,.05,g),(1.15*day*r+.22,.17,s),(.55*day*r+.1,.5,tr)):
            q=R*4; x0,y0,x1,y1=int(x-q-1),int(y-q-1),int(x+q+2),int(y+q+2)
            if x0<0 or y0<0 or x1>=W0*4 or y1>=H0*4: continue
            X,Y=np.meshgrid(np.arange(x0,x1)+.5-x,np.arange(y0,y1)+.5-y); e=np.clip(1-np.sqrt(X*X+Y*Y)/q,0,1); e=(e*e*(3-2*e)*al*(1-u)**.6)[...,None].astype(np.float32); L[y0:y1,x0:x1]=np.concatenate([c*e,e],-1)+L[y0:y1,x0:x1]*(1-e)
    return A,B
def co_lua(m,fx,fy): return cv2.resize(m,(max(2,int(m.shape[1]*fx)),max(2,int(m.shape[0]*fy))),interpolation=cv2.INTER_AREA)
def dat_lua(B,m,mx,my,a=1.0):                                    # m: khung lua, mieng ong o mep phai (cach 1 diem), giua theo chieu cao
    dat(B,m,mx-m.shape[1]/4+5*(m.shape[1]/4)/61.,my-m.shape[0]/8,a)
def tia_set(seed,x0,y0,x1,y1,mau,r0=1.0):
    v=V(W0,H0,4); r=random.Random(seed); P_=[(x0,y0)]; n=7
    for i in range(1,n): t=i/n; P_.append((x0+(x1-x0)*t+r.uniform(-2.6,2.6),y0+(y1-y0)*t+r.uniform(-3.2,3.2)))
    P_.append((x1,y1))
    for (w,m,a) in ((3.0*r0,mau,.22),(1.3*r0,mau,.85),(.5*r0,'ffffff',1)): v.dong(*P_[0],w,m,a,*P_[1:])
    return v.mang()
def mot_xe(k,RA):
    ten,kieu,m,p,neon,den,hoa,canhg,lua,mam=BO[k]; ma,ki,ph=mam; n_nan={'5doi':5,'6':6,'10':10,'5canh':5}[ki]; ne=mauso(neon); ra=[]
    sau=lop(k,'sau',True); truoc=lop(k,'truoc'); Xf,Yf=np.meshgrid((np.arange(272)+.5)/4,(np.arange(176)+.5)/4)
    khoet=1-em(19.2,20.8,Xf)*(1-em(43.4,45.4,Xf))*(1-em(22.6,24.2,Yf)); sau=sau*khoet[...,None].astype(np.float32)                                   # khoang nguoi ngoi: de trong
    nguoi_=1-em(OX+16,OX+20,np.arange(W0*4)/4)*(1-em(OX+44,OX+48,np.arange(W0*4)/4)); nguoi2=(1-(1-nguoi_)[None,:]*(1-em(OY+20,OY+24,np.arange(H0*4)/4))[:,None])[...,None].astype(np.float32)   # hieu ung khong de len mat nguoi
    banh_dung=nho(banh2(7.45,ma,ki,ph,12),2)
    def banh_di(i,n): return nho(banh2(7.45,ma,ki,ph,360/n_nan*((i*2+.5)/n)%360,1),2)
    L1=ngon(44,20,40,34,2.2,4.8,12,8,4,1.2,43); L2=ngon(66,28,61,54,2.8,7.0,12,11,5,2,21); L3=nitro(112,44,106,98,3.9,11.0,16,15,7,4,3,34); LB=banh(N=16)
    t1=[doimau(q,lua) for q in L1]; t2=[doimau(q,lua) for q in L2]; t3=[doimau(q,lua) for q in L3]; tb=[doimau(q,lua) for q in LB]
    def xe_(nhun,wh):                                                                                                                              # than + banh, chua co hieu ung
        A=np.zeros((H0*4,W0*4,4),np.float32); dat(A,sau,OX,OY+nhun)
        for (bx,by) in (B1,B2): dat(A,wh,OX+bx-wh.shape[1]/8,OY+by-wh.shape[0]/8)
        dat(A,truoc,OX,OY+nhun); return A
    mat=(xe_(0,banh_dung)[...,3]); vien=ND.gaussian_filter(mat,9)*1.5; vien2=ND.gaussian_filter(mat,20)*1.7
    X,Y=np.meshgrid((np.arange(W0*4)+.5)/4,(np.arange(H0*4)+.5)/4); dx_=X-OX; dat_y=OY+40.4
    r=random.Random(100+k); sao=[(r.uniform(-4,70),r.uniform(2,40),r.random(),r.uniform(1.3,2.6)) for _ in range(26)]
    for cap in range(1,6):
        nd=[4,4,6,8,16][cap-1]; nb=[6,6,12,16,16][cap-1]; vong={}
        for di,n in ((0,nd),(1,nb)):
            fr=[]
            for i in range(n):
                t=i/n; tp=2*math.pi*t; B=np.zeros((H0*4,W0*4,4),np.float32); nhun=(-.25 if di and i%2 else 0) if di else (.18*math.sin(tp*(2 if n>4 else 1)))
                nh=.5+.5*math.sin(tp)
                if cap>=2:                                                                                                                        # den gam + anh sang xuong duong
                    e=np.clip(1-np.sqrt(((dx_-34)/40)**2+((Y-dat_y-.6)/5.2)**2),0,1)**1.1*[0,.62,.75,.85,.95][cap-1]*(.78+.22*nh); B=B+np.concatenate([e[...,None]*ne,e[...,None]],-1).astype(np.float32)*(1-B[...,3:4])
                if cap>=4:                                                                                                                        # hao quang om theo dang xe
                    q=np.clip(vien2*(.34 if cap==4 else .46)*(.75+.25*nh),0,.8)[...,None]*nguoi2; B=np.concatenate([q*mauso(lua[1]),q],-1).astype(np.float32)+B*(1-q)
                if cap>=3:
                    q=np.clip(vien*(.42+.10*cap-.3)*(.70+.30*math.sin(tp+1.2)),0,.9)[...,None]*nguoi2; B=np.concatenate([q*ne,q],-1).astype(np.float32)+B*(1-q)
                truoc_=[]
                if cap>=4:                                                                                                                        # dai sang bay vong
                    for j in range(1 if cap==4 else 2): a_,b_=dai_sang(n,i,(lua[0],lua[1] if j==0 else neon,lua[2]),43,8.5+j*2,OX+34,OY+31-j*1.5,1.15,2.5,j*.5); dat(B,a_*nguoi2,0,0); truoc_.append(b_)
                mx,my=OX+2,OY+29.6
                if di:                                                                                                                            # lua ong xa: tren ban do ngan hon trong Dua Xe
                    if cap==1: dat_lua(B,co_lua(L1[(i*2)%12],.62,.9),mx,my)
                    elif cap==2: dat_lua(B,co_lua(L2[(i*2)%12],.58,.85),mx,my)
                    elif cap==3: dat_lua(B,co_lua(t2[i%12],.72,.95),mx,my)
                    elif cap==4: dat_lua(B,co_lua(t3[i%16],.52,.78),mx,my)
                    else: dat_lua(B,co_lua(t3[i%16],.64,.92),mx,my)
                elif cap>=3:                                                                                                                      # dung yen: no may, ong xa phut lua ngan
                    if cap==3 and i%3!=2: dat_lua(B,co_lua(t1[(i*5)%12],.36+.10*(i%3),.72),mx,my)
                    elif cap==4: dat_lua(B,co_lua(t1[(i*3)%12],.46+.16*math.sin(tp*2),.86),mx,my)
                    elif cap==5: dat_lua(B,co_lua(t2[int(i*12/16)%12],.46+.07*math.sin(tp*2),.80),mx,my)
                wh=banh_di(i,n) if di else banh_dung; C_=xe_(nhun,wh)
                if cap>=3:                                                                                                                        # vet sang luot tren than
                    u=(t*1.0)%1; g=np.exp(-((dx_+ (Y-OY)*.55-(-20+u*150))/3.6)**2)*[0,0,.55,.65,.75][cap-1]; a=C_[...,3]; C_[...,:3]=np.clip(C_[...,:3]+(g*a)[...,None]*np.where(C_[...,3:4]>0,1,0),0,a[...,None])
                B=C_+B*(1-C_[...,3:4])
                if (cap>=4 and di) or cap==5: s=tb[i%16]; dat(B,s,OX+B1[0]-39,OY+B1[1]-20); (cap==5 and di) and dat(B,s,OX+B2[0]-39,OY+B2[1]-20,.92)
                for b_ in truoc_: dat(B,b_*nguoi2,0,0)
                if cap==5 and i%4<2: s=tia_set(k*50+i//4*7+di,*[(OX+2,OY+30,OX+20,OY+22),(OX+66,OY+31,OX+46,OY+23),(OX+20,OY+36,OX+46,OY+35),(OX+4,OY+20,OX-8,OY+34)][(i//4)%4],lua[1],.9 if i%4==0 else .6); dat(B,s*nguoi2,0,0)
                if cap>=3:                                                                                                                        # sao lap lanh
                    v=V(W0,H0,4)
                    for (sx,sy,ph_,co) in sao[:[0,0,7,14,24][cap-1]]:
                        q=math.sin(math.pi*((t+ph_)%1))**3
                        if q>.05: x,y=OX+sx,OY+sy; c_=co*q; [v.p(('M',x-c_*c1,y-c_*s1),('Q',x,y,x+c_*s1*.24,y-c_*c1*.24),('Q',x,y,x+c_*c1,y+c_*s1),('Q',x,y,x-c_*s1*.24,y+c_*c1*.24),'Z').to('ffffff' if co>1.9 else lua[2],.95) for (c1,s1) in ((1,0),(0,1))]
                    s=v.mang(); dat(B,s*nguoi2,0,0)
                fr.append(np.clip(B,0,1))
            vong[di]=fr
        tat=vong[0]+vong[1]; al=np.max(np.stack([f[...,3] for f in tat]),0); ys,xs=np.where(al>.05); x0,x1=(xs.min()-2)//8*2,-(-(xs.max()+3)//8)*2; y0,y1=(ys.min()-2)//8*2,-(-(ys.max()+3)//8)*2; x0,y0=max(0,x0),max(0,y0)          # chan 2 diem
        ids=[]
        for di in (0,1):
            for i,f in enumerate(vong[di]):
                mid=GOC_MON+k*100+int(VACH[cap-1])+i+(nd if di else 0); c=f[y0*4:y1*4,x0*4:x1*4]; ghi_mon(RA,mid,c); ids.append(mid)
        ra.append(dict(k=k,cap=cap,ten=ten,dung=ids[:nd],di=ids[nd:],dx=int(round(x0-(OX+29.5))),dy=int(round(y0-(dat_y)+3)),w=int(x1-x0),h=int(y1-y0)))
    # (2) hinh chay trong Dua Xe
    for l,ten_ in ((0,'sau'),(1,'truoc')):
        v=V(W,H); sieu(v,ten_,k); m8=v.mang()
        for g_ in range(5): q=m8 if GOC[g_]==0 else xoay(m8,GOC[g_],34,34); ghi_dua(RA,GOC_DUA+k*16+l*5+g_,nho(q,2))
    ghi_dua(RA,GOC_DUA+k*16+10,np.concatenate([nho(banh2(7.45,ma,ki,ph,q*360/n_nan/4),2) for q in range(4)]+[nho(banh2(7.45,ma,ki,ph,q*360/n_nan/3,1),2) for q in range(2)],0))
    return ra
def ghi_png(im,tep_,mau=256,hat=.6):
    import imagequant; q=imagequant.quantize_pil_image(im,dithering_level=hat,max_colors=mau,min_quality=0,max_quality=100); q.save(tep_)
def cat_mo(m,k0=.045): a=m[...,3:4]; a2=np.clip((a-k0)/(1-k0),0,1); return m*np.where(a>1e-4,a2/np.maximum(a,1e-4),0)
def ghi_mon(RA,mid,m4):
    m4=cat_mo(m4); ghi_png(gon(pil(m4),3,4),'%s/hd4/item/%d.png'%(RA,mid)); ghi_png(gon(pil(nho(m4,2)),3,4),'%s/hd/item/%d.png'%(RA,mid)); ghi_png(gon(pil(net_(nho(m4,4),.35)),6,16),'%s/medium/item/%d.png'%(RA,mid),128,.3)
def ghi_dua(RA,mid,m4): m4=cat_mo(m4,.03); ghi_png(gon(pil(m4),3,4),'%s/hd4/item/%d.png'%(RA,mid)); ghi_png(gon(pil(nho(m4,2)),3,4),'%s/hd/item/%d.png'%(RA,mid)); ghi_png(gon(pil(net_(nho(m4,4),.5)),6,32),'%s/medium/item/%d.png'%(RA,mid),200,.2)
if __name__=='__main__':
    RA=sys.argv[1]; ks=[int(a) for a in sys.argv[2:]] or list(range(10)); [os.makedirs(RA+'/%s/item'%q,exist_ok=True) for q in ('hd4','hd','medium')]
    with ProcessPoolExecutor(2) as ex: R=[x for r in ex.map(mot_xe,ks,[RA]*len(ks)) for x in r]
    old=json.load(open(RA+'/mon.json')) if os.path.exists(RA+'/mon.json') else []; old=[o for o in old if o['k'] not in ks]; R=sorted(old+R,key=lambda o:(o['k'],o['cap'])); json.dump(R,open(RA+'/mon.json','w'),ensure_ascii=False)
    for r in R: print(r['k'],r['cap'],r['ten'],r['dx'],r['dy'],r['w'],r['h'],len(r['dung']),len(r['di']))
    s=[os.path.getsize(RA+'/hd/item/'+f) for f in os.listdir(RA+'/hd/item')]; print(len(s),'hinh hd',sum(s)//1024,'KB, lon nhat',max(s))
