# am79.py : tieng tu tong hop cho man Mo hop (app 79) -> ra/mh_N.wav, 22050 Hz, 16 bit, 1 kenh. To, ro tren loa dien thoai (nang luong nam o 700 - 5000 Hz), khong lay tieng cua tro khac
#  0 the qua vach  1 bat nap  2 mon thuong  3 cam / do  4 vang  5 thanh tich day len  6 cham vien ngoc  7 nen hoi hop cua vong quay (het dung luc lo mon)  8 dung vach
import numpy as np, wave, sys
R=22050; rd=np.random.default_rng(79); O='/tmp/t308/am/ra/'
T=lambda s: np.arange(int(R*s))/R
def mo(s): return np.zeros(int(R*s))
def dat(d,x,s,k=1.):
    i=int(round(R*s)); n=min(len(x),len(d)-i)
    if n>0: d[i:i+n]+=k*x[:n]
def loc(x,a,b,q=4):                     # giu dai tan a..b, bo mem 2 dau
    F=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/R); F*=1/np.sqrt(1+(a/np.maximum(f,1e-3))**(2*q))/np.sqrt(1+(f/b)**(2*q)); return np.fft.irfft(F,len(x))
def chuong(f,s,tat=4.,sang=1.):         # go chuong: 6 boi am, cao tat nhanh
    x=T(s); y=0
    for i,(m,a) in enumerate(((1,1.),(2.0,.55),(3.01,.42),(4.16,.26),(5.43,.18),(6.8,.12))):
        if f*m<9500: y=y+a*(sang if i else 1)*np.sin(2*np.pi*f*m*x+i*1.7)*np.exp(-x*tat*(1+.6*i))
    return y*np.minimum(1,x*900)
def ken(f,s,sang=7.,vao=.018,ra=.12):   # hoi ken dong: rang cua cong boi am, sang dan luc vao
    x=T(s); y=0; mo_=np.minimum(1,x/.09)
    for h in range(1,int(9000/f)+1):
        y=y+np.sin(2*np.pi*f*h*x*(1+.0012*np.sin(2*np.pi*5.2*x))+h*h*.7)/h*np.exp(-(h-1)/(1.2+sang*mo_))
    return y*np.minimum(1,x/vao)*np.minimum(1,(s-x)/ra)
def gio(s,a,b,mu=1.5):                  # gio quet tan so a -> b (ghep cac doan loc san, khong dung mach loc de khong bi no nhu ban cu)
    n=int(R*s); y=np.zeros(n); m=512; w=np.hanning(2*m)
    z=rd.normal(0,1,n+2*m)
    for i in range(0,n+m,m):
        c=a*(b/a)**(i/n); u=loc(z[i:i+2*m]*1.,c*.7,c*1.5,3) if len(z[i:i+2*m])==2*m else None
        if u is None: break
        j=i-m; p=u*w; a0=max(0,-j); e=min(2*m,n-j)
        if e>a0: y[j+a0:j+e]+=p[a0:e]
    return y/np.abs(y).max()*np.linspace(0,1,n)**mu
def lap(d,a,b,n,k):                     # hat sang lap lanh
    for i in range(n): dat(d,chuong(2093*2**(rd.choice((0,2,4,7,9,12))/12),.4,10,.6),a+rd.random()*(b-a),k*(.5+.5*rd.random()))
def ep(x,muc=.30,ti=5.,win=.012):       # nen: nang cho nho, ghim cho to -> nghe to deu
    L=max(1,int(R*win)); e=np.sqrt(np.convolve(x**2,np.ones(L)/L,'same'))+1e-9; g=np.where(e>muc,(muc/e)**(1-1/ti),1.)
    G=int(R*.02); g=np.convolve(np.pad(g,(G,G),'edge'),np.hanning(2*G+1)/np.hanning(2*G+1).sum(),'same')[G:-G]; return x*g
def ghi(k,x,dinh=.96,keo=1.5,nen=True,duoi=.02):
    x=x-x.mean(); x=loc(x,170,10000,2); x=x/np.abs(x).max(); x=ep(x) if nen else x; x=x/np.abs(x).max(); x=np.tanh(x*keo)/np.tanh(keo)*dinh; f=int(R*duoi); x[-f:]*=np.linspace(1,0,f)
    w=wave.open(O+'mh_%d.wav'%k,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); return x
def tach(p=1.,s=.12):                   # the qua vach: go go + kim loai, nghe ro tren loa nho
    x=T(s); y=sum(a*np.sin(2*np.pi*f*p*x+i)*np.exp(-x*d) for i,(f,a,d) in enumerate(((1240,1.,58),(1905,.75,76),(2880,.6,104),(4310,.4,150),(330,.55,46))))
    return y*np.minimum(1,x*4000)+.95*loc(rd.normal(0,1,len(x)),1500,9000)*np.exp(-x*520)
def dam(f,s,tat=9.):                    # cu dam co boi am de loa nho van nghe duoc
    x=T(s); g=f*(1+1.2*np.exp(-x*38)); ph=2*np.pi*np.cumsum(g)/R; return sum(np.sin(ph*h)*a for h,a in ((1,1.),(2,.8),(3,.6),(5,.45),(8,.28)))*np.exp(-x*tat)*np.minimum(1,x*800)
C=dict(C4=261.63,G4=392.,C5=523.25,D5=587.33,E5=659.25,G5=783.99,A5=880.,C6=1046.5,D6=1174.66,E6=1318.5,G6=1568.,A6=1760.,C7=2093.)
A={}
A[0]=ghi(0,tach(),keo=1.9,nen=False)
d=mo(1.15); dat(d,tach(.62,.2),0,1.); dat(d,tach(.8,.2),.075,1.); dat(d,dam(120,.4,10),.10,1.3); dat(d,gio(.62,600,5200,1.2),.14,.75)
for i,n in enumerate(('C5','E5','G5','C6','E6','G6','C7')): dat(d,chuong(C[n],.6,6),.40+.055*i,.55)
A[1]=ghi(1,d)
d=mo(1.0); [dat(d,chuong(C[n],.85,5.),s,k) for n,s,k in (('G5',0,.9),('C6',.08,1.),('E6',.16,1.))]; dat(d,tach(1.1),0,.6); lap(d,.2,.55,4,.16); A[2]=ghi(2,d)
d=mo(1.9); dat(d,dam(150,.45,8),0,1.1); dat(d,loc(rd.normal(0,1,int(R*.7)),2500,9000)*np.exp(-T(.7)*7),0,.5)
for i,n in enumerate(('C5','E5','G5','C6','E6','G6')): dat(d,chuong(C[n],1.2,4.),.065*i,.8)
for n in ('C5','G5','C6','E6'): dat(d,ken(C[n],1.0,5.,.03,.5),.40,.42)
lap(d,.5,1.4,14,.22); A[3]=ghi(3,d,keo=1.8)
d=mo(3.5); no=loc(rd.normal(0,1,int(R*2.6)),3000,10000)*np.exp(-T(2.6)*2.1)
for s,k in ((0,.75),(.51,1.)): dat(d,no,s,.55*k); dat(d,dam(110,.7,6),s,1.3*k)
for s,l in ((0,.13),(.17,.12),(.34,.13)): [dat(d,ken(C[n],l,6.,.012,.03),s,.7) for n in ('G4','C5','E5')]
for n,k in (('C4',.6),('G4',.7),('C5',.9),('E5',.8),('G5',.7),('C6',.5)): dat(d,ken(C[n],2.3,7.,.02,1.3),.51,k)
for i,n in enumerate(('C5','E5','G5','C6','E6','G6','C7','G6','C7')): dat(d,chuong(C[n],1.3,3.2),.55+.09*i,.75)
for i,n in enumerate(('E6','G6','C7')): dat(d,chuong(C[n],1.5,2.6),1.62+.11*i,.8)
lap(d,.9,3.0,34,.26); A[4]=ghi(4,d,keo=2.)
d=mo(1.45); t0=0
for i,n in enumerate(('C5','D5','E5','G5','A5','C6','D6','E6','G6','A6','C7')): dat(d,chuong(C[n],.35,9),t0,.45+.05*i); t0+=.145-.007*i
dat(d,gio(1.2,700,6000,1.6),.05,.55); A[5]=ghi(5,d,dinh=.8)
d=mo(1.9)
for i,n in enumerate(('G5','C6','E6','G6')): dat(d,chuong(C[n],.5,8),.028*i,.6)
for n,k in (('C6',1.),('G6',.8),('E6',.7),('C7',.6)): dat(d,chuong(C[n],1.7,2.5),.12,k)
dat(d,dam(160,.4,9),.11,.8); dat(d,loc(rd.normal(0,1,int(R*.9)),3500,10000)*np.exp(-T(.9)*6),.12,.4); lap(d,.2,1.3,20,.25); A[6]=ghi(6,d,keo=1.8)
# nen hoi hop: 4,0 s len toi luc dung + 0,84 s hut ve luc lo mon
S=4.84; x=T(S); u=x/S; d=mo(S)
ph=2*np.pi*np.cumsum(196*2**(1.0*u**1.4))/R; bed=0
for m,k in ((1,.8),(1.5,.6),(2.006,.8),(2.994,.55),(4.01,.4)):
    for h in range(1,9): bed=bed+k*np.sin(ph*m*h+h*h)/h*np.exp(-(h-1)/(1.+5*u))*(196*m*h*2<9500)
run=2*np.pi*np.cumsum(5+11*u**1.5)/R; dat(d,bed*(.62+.38*np.sin(run))*(.07+.93*u**1.6),0,.52); dat(d,gio(S,500,5200,2.2),0,.62)
for s in (1.35,1.60,2.30,2.54,3.10,3.32): dat(d,dam(95,.35,11),s,.55+.13*s)
c=x>4.0; d[c]*=1+1.1*((x[c]-4.0)/.84)**1.5
A[7]=ghi(7,d,dinh=.8,keo=1.4)
d=mo(.5); dat(d,tach(.72,.25),0,1.); dat(d,dam(140,.35,12),0,.9); dat(d,chuong(C['C6'],.45,8),.01,.5); A[8]=ghi(8,d,keo=1.8)
G={}
for k in sorted(A):
    y=A[k]; F=np.fft.rfft(y); f=np.fft.rfftfreq(len(y),1/R); F2=np.abs(F)**2; F[f<500]=0; e=np.fft.irfft(F,len(y)); L=min(len(e),int(.05*R)); z=np.convolve(e**2,np.ones(L)/L,'valid')
    print(k,'%.2fs dinh %.2f RMS %.1f dB, 50ms to nhat (>500 Hz) %.1f dB, duoi 500 Hz %.0f%%, trong tam %.0f Hz'%(len(y)/R,np.abs(y).max(),10*np.log10((y**2).mean()),10*np.log10(z.max()),100*F2[f<500].sum()/F2.sum(),(f*F2).sum()/F2.sum()))
