import cv2, numpy as np, cairocffi as cairo, math
a=cv2.imread('ct4/nho.png',-1)[:672]; b=cv2.imread('ct/nho.png',-1)[:168]
F=np.stack([a[i*112:(i+1)*112] for i in range(6)]).astype(int); lum=F[...,:3].sum(-1)
k=lum.argmin(0); nen=np.take_along_axis(F,k[None,...,None],0)[0].astype(np.uint8)
# banh rang: 8 rang bo tron, lo tron giua
S=112; sf=cairo.ImageSurface(cairo.FORMAT_ARGB32,S,S); c=cairo.Context(sf); c.translate(56,56)
R,r,n=27.5,20.5,8
c.set_line_join(cairo.LINE_JOIN_ROUND)
pts=[]
for i in range(n):
    t=2*math.pi*i/n; w1=.215; w2=.33
    for d,q in ((-w2,r),(-w1,R),(w1,R),(w2,r)): pts.append((q*math.cos(t+d),q*math.sin(t+d)))
c.move_to(*pts[0])
for p in pts[1:]: c.line_to(*p)
c.close_path(); c.set_source_rgba(250/255,245/255,230/255,1); c.fill_preserve(); c.set_line_width(4); c.stroke()
c.set_operator(cairo.OPERATOR_DEST_OUT); c.arc(0,0,9.5,0,2*math.pi); c.set_source_rgba(0,0,0,1); c.fill()
g=np.frombuffer(bytes(sf.get_data()),np.uint8).reshape(S,S,4).astype(float)
al=g[...,3:]/255; o=nen.astype(float); A=o[...,3:]/255; ra=al+A*(1-al); rgb=np.where(ra>0,(g[...,:3]+o[...,:3]*A*(1-al))/np.maximum(ra,1e-6),0)
m=np.dstack([np.clip(rgb,0,255),ra*255]).round().astype(np.uint8)
def nho(x):   # 112 -> 28 nhan do trong
    f=x.astype(float); f[...,:3]*=f[...,3:]/255; f=f.reshape(28,4,28,4,4).mean((1,3)); al=f[...,3:]; f[...,:3]=np.where(al>0,f[...,:3]*255/np.maximum(al,1e-6),0); return np.clip(f.round(),0,255).astype(np.uint8)
mb=nho(m)
cv2.imwrite('ct4/nho.png',np.vstack([a,m])); cv2.imwrite('ct/nho.png',np.vstack([b,mb]))
bg=np.full((112,336,3),(90,120,60),np.uint8)
for i,f in enumerate((nen,m,cv2.resize(mb,(112,112),interpolation=cv2.INTER_NEAREST))):
    f=f.astype(float); al=f[...,3:]/255; bg[:,i*112:(i+1)*112]=(bg[:,i*112:(i+1)*112]*(1-al)+f[...,:3]*al).astype(np.uint8)
cv2.imwrite('x.png',cv2.resize(bg,None,fx=2,fy=2,interpolation=cv2.INTER_NEAREST))
