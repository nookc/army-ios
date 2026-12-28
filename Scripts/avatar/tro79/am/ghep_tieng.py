# ghep_tieng.py THU_MUC_AM RA.wav GIAY [LUOT] : dung nhat ky am thanh cua ban chay thu -> duong tieng cua doan phim (LUOT = lan "quay" thu may, mac dinh cuoi)
import sys,wave,numpy as np
D,O,S=sys.argv[1],sys.argv[2],float(sys.argv[3]); L=[l.split() for l in open(D+'/log')]; q=[i for i,l in enumerate(L) if l[1]=='quay']; i0=q[int(sys.argv[4])-1] if len(sys.argv)>4 else q[-1]; t0=int(L[i0][0]); R=22050
m=np.zeros(int(S*R)+1); ev=[(int(a)-t0,b,int(c)) for a,b,c in L if b!='quay']
def doc(h):
    w=wave.open('%s/%d.wav'%(D,h)); r=w.getframerate(); n=w.getnframes(); b=w.readframes(n); x=np.frombuffer(b,'<i2')/32768. if w.getsampwidth()==2 else (np.frombuffer(b,np.uint8)-128.)/128
    x=x.reshape(-1,w.getnchannels()).mean(1); return x if r==R else np.interp(np.arange(0,len(x),r/R),np.arange(len(x)),x)
k=0
for i,(t,b,h) in enumerate(ev):
    if b!='phat': continue
    x=doc(h); d=next((u for u,c,g in ev[i+1:] if g==h),None)
    if d is not None: x=x[:max(0,int((d-t)*R/1000))]
    j=int(t*R/1000); a=max(0,-j); e=min(len(x),len(m)-j)
    if e>a: m[j+a:j+e]+=x[a:e]; k+=1
m=np.tanh(m*1.02); w=wave.open(O,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((m*32000).astype('<i2').tobytes()); w.close(); print(k,'tieng', 'RMS %.1f dB'%(10*np.log10((m**2).mean()+1e-9)))
