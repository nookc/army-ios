/* g3_shader.h - chuong trinh ve (GLSL ES 3.00) cua chien truong moi */
#define G3_DAU "#version 300 es\nprecision highp float;precision highp int;precision highp sampler2DShadow;precision mediump sampler2D;\n"
#define G3_KHUNG "layout(std140) uniform Kh{mat4 VP;mat4 S0;mat4 S1;vec4 C;vec4 N;vec4 mN;vec4 mT;vec4 mD;vec4 mS;vec4 P;vec4 Q;vec4 Tn;vec4 Td;};\n"   /* C: may nhin, giay ; N: huong nang, xa bong 1 ; mN: mau nang, dam bong ; mT/mD: sang troi / dat ; mS: suong, dam ; P: rong cao man, gio, a2c ; Q: tam nguoi choi xyz, xa bong 2 ; Tn: do net: lech muc thu nho cua hinh (<= 0), 2 ^ lech, 1 / tam cua lop chi tiet gan (> 100 = tat), tan ban kinh vong tam ngam (la trong vong mo bot) ; Td: ban do bong tiep dat: tam x z, 1 / canh, dam */
static const char G3_CHUNG_F[] =
/* LT: doc hinh voi muc thu nho lech theo Tn.x ; may yeu doc thuong (nhu cu, khong ton them bang thong) */
"\n#ifdef NHE\n#define LT(t,u,k) texture(t,u)\n#else\n#define LT(t,u,k) texture(t,u,Tn.x*k)\n#endif\n"
"uniform sampler2DShadow B0;uniform sampler2DShadow B1;uniform sampler2D tBong;\n"
"float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}\n"
"float bong(vec3 W,vec3 n,float d){\n"
/* gm: mat vua khuat nang thi tat dan (hinh noi cua thung, vach khong bi cat ngang thanh 1 vach thang) */
" float nl=dot(n,N.xyz);if(nl<=0.)return 0.;float e=sqrt(1.-min(nl*nl,1.)),gm=smoothstep(0.,.13,nl);\n"
/* mep bong: 4 cho doc co dinh, moi cho phan cung da loc 2 x 2 -> deu, min (mat nam xien voi nang thi loc rong hon, khoi rang cua). Truoc kia xoay theo nhieu tung diem: mep bong tren tuong bi gach ram */
"\n#ifdef NHE\n#define LB .02+.045*e\n#else\n#define LB .013+.032*e\n#endif\n"
" if(d<N.w){vec4 s=S0*vec4(W+n*(LB),1.);vec3 q=s.xyz;float v=0.;\n"
"\n#ifdef NHE\n  v=texture(B0,q);\n#else\n"
"  float t=(1.+1.3*e*e*e*e)/BM;v+=texture(B0,vec3(q.xy+vec2(.95,.35)*t,q.z));v+=texture(B0,vec3(q.xy+vec2(-.35,.95)*t,q.z));v+=texture(B0,vec3(q.xy+vec2(-.95,-.35)*t,q.z));v+=texture(B0,vec3(q.xy+vec2(.35,-.95)*t,q.z));v*=.25;\n#endif\n"
"  v*=gm;float k=smoothstep(N.w*.86,N.w,d);vec4 h=S0*vec4(W,1.);vec2 z=abs(h.xy-.5);k=max(k,smoothstep(.44,.495,max(z.x,z.y)));if(k<=0.)return v;vec4 g=S1*vec4(W+n*(.06+.16*e),1.);return mix(v,texture(B1,g.xyz)*gm,k);}\n"
" float xa=texture(tBong,W.xz/640.).r*gm;vec4 g=S1*vec4(W+n*(.06+.16*e),1.);vec2 y=abs(g.xy-.5);float ma=max(y.x,y.y);if(ma>.495)return xa;\n"
"\n#ifdef NHE\n float v=texture(B1,g.xyz);\n#else\n const vec2 t=vec2(.6,.35)/BM;float v=.5*(texture(B1,vec3(g.xy+t,g.z))+texture(B1,vec3(g.xy-t,g.z)));\n#endif\n return mix(v*gm,xa,smoothstep(.42,.49,ma));}\n"
"vec3 suong(vec3 c,vec3 W){vec3 v=W-C.xyz;float d=length(v);v/=d;float h=exp(-max(C.y+v.y*d*.5,0.)*.010);float f=1.-exp(-pow(d*mS.w,1.4)*h);float s=max(dot(v,N.xyz),0.);vec3 m=mix(mS.rgb,mN.rgb*.62,.42*pow(s,6.));return mix(c,m,f);}\n"
"vec3 ton(vec3 c){c*=P.w;c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);c=pow(clamp(c,0.,1.),vec3(1./2.2));\n"
" c=max(c-.015,0.)*1.025;float l=dot(c,vec3(.30,.59,.11));c=clamp(mix(vec3(l),c,1.16),0.,1.);return mix(c,c*c*(3.-2.*c),.24);}\n"        /* mau dam va trong hon: bot lop suong xam, tang do tuoi, sang toi ro */
"vec3 sang(vec3 n,float s,float ao){float u=n.y*.5+.5;return mN.rgb*(max(dot(n,N.xyz),0.)*s)+(mix(mD.rgb,mT.rgb,u)+mN.rgb*.10*(1.-u))*ao;}\n"
/* khung tiep tuyen tu dao ham (khong can luu trong dinh) */
"vec3 noi(vec3 n,vec3 W,vec2 u,vec2 t){vec3 a=dFdx(W),b=dFdy(W);vec2 c=dFdx(u),d=dFdy(u);vec3 e=cross(b,n),f=cross(n,a);vec3 T=e*c.x+f*d.x,B=e*c.y+f*d.y;float k=inversesqrt(max(max(dot(T,T),dot(B,B)),1e-20));return normalize(n+(T*t.x+B*t.y)*k);}\n";
/* ---- dat */
static const char G3_DAT_V[] = "layout(location=0)in vec2 aX;layout(location=1)in float aH;layout(location=2)in vec2 aN;out vec3 vW;out vec3 vN;\n"
"void main(){vW=vec3(aX.x,aH,aX.y);vN=vec3(aN.x,sqrt(max(1.-dot(aN,aN),0.)),aN.y);gl_Position=VP*vec4(vW,1.);}\n";
static const char G3_DAT_F[] = "in vec3 vW;in vec3 vN;out vec4 o;uniform sampler2D tA;uniform sampler2D a1;uniform sampler2D a2;uniform sampler2D a3;uniform sampler2D a4;uniform sampler2D n0;uniform sampler2D n1;uniform sampler2D n2;uniform sampler2D n3;uniform sampler2D n4;uniform sampler2D tS;uniform sampler2D tM;uniform sampler2D tD;uniform vec4 tb[5];uniform vec4 dang[5];\n"
/* 5 chat dat, moi chat 1 hinh mau + 1 hinh go (viet thang tung lop, khong vong lap, khong mang) */
"#ifdef NHE\n#define LOP(ww,cc,ee,TA,TB,GG) {cc=texture(TA,g*GG.x);ww+=cc.a*.38*min(1.,ww*6.);mx=max(mx,ww);}\n#else\n"
"#define LOP(ww,cc,ee,TA,TB,GG) if(ww>.012){vec2 u=g*GG.x,ux=dx*GG.x,uy=dy*GG.x;cc=textureGrad(TA,u,ux,uy);vec4 f=textureGrad(TB,u,ux,uy);ee=vec2(f.g,f.a)*2.-1.;ww+=cc.a*.38*min(1.,ww*6.);mx=max(mx,ww);}else ww=0.;\n#endif\n"
"#define GOP(ww,cc,ee,TT,GG) {float k=max(0.,ww-mx+.16);c+=cc.rgb*k;m+=TT.rgb*k;t+=ee*(k*GG.y);ca+=cc.a*k;ts+=k;}\n"
"void main(){vec2 g=vW.xz;float d=distance(vW,C.xyz);vec2 dx=dFdx(g)*Tn.y,dy=dFdy(g)*Tn.y;vec3 wx=dFdx(vW)*Tn.y,wy=dFdy(vW)*Tn.y;vec4 s=texture(tS,g/640.);vec3 n=normalize(vN);\n"
" float w0=s.r,w1=s.g,w2=s.b,w3=s.a,w4=max(0.,1.-s.r-s.g-s.b-s.a);float doc=(1.-smoothstep(.62,.80,n.y));w4=max(w4,doc*(1.-w3*.25));vec4 M=texture(tM,g/640.,doc*3.);float mx=0.;\n"
" vec4 c0=vec4(0.),c1=vec4(0.),c2=vec4(0.),c3=vec4(0.),c4=vec4(0.);vec2 e0=vec2(0.),e1=vec2(0.),e2=vec2(0.),e3=vec2(0.),e4=vec2(0.);\n"
" LOP(w0,c0,e0,tA,n0,dang[0]) LOP(w1,c1,e1,a1,n1,dang[1]) LOP(w2,c2,e2,a2,n2,dang[2]) LOP(w3,c3,e3,a3,n3,dang[3])\n"
"\n#ifdef NHE\n if(w4>.012){float k=dang[4].x;vec3 q=abs(n);vec2 u=vW.xz,ux=wx.xz,uy=wy.xz;if(q.x>q.y*1.2&&q.x>q.z){u=vW.zy;ux=wx.zy;uy=wy.zy;}else if(q.z>q.y*1.2){u=vW.xy;ux=wx.xy;uy=wy.xy;}c4=textureGrad(a4,u*k,ux*k,uy*k);w4+=c4.a*.38*min(1.,w4*6.);mx=max(mx,w4);}else w4=0.;\n#else\n"
" if(w4>.012){float k=dang[4].x;vec3 q=abs(n);q*=q;q*=q;q/=q.x+q.y+q.z;vec3 pp=vW*k,px=wx*k,py=wy*k;if(q.y>.04){c4+=textureGrad(a4,pp.xz,px.xz,py.xz)*q.y;vec4 f=textureGrad(n4,pp.xz,px.xz,py.xz);e4+=(vec2(f.g,f.a)*2.-1.)*q.y;}\n"
"  if(q.x>.04){vec2 l=vec2(1.,-1.);c4+=textureGrad(a4,pp.zy*l,px.zy*l,py.zy*l)*q.x;vec4 f=textureGrad(n4,pp.zy*l,px.zy*l,py.zy*l);e4.y+=(f.g*2.-1.)*q.x*sign(n.x);}\n"
"  if(q.z>.04){vec2 l=vec2(1.,-1.);c4+=textureGrad(a4,pp.xy*l,px.xy*l,py.xy*l)*q.z;vec4 f=textureGrad(n4,pp.xy*l,px.xy*l,py.xy*l);e4.x+=(f.g*2.-1.)*q.z;}w4+=c4.a*.38*min(1.,w4*6.);mx=max(mx,w4);}else w4=0.;\n#endif\n"
" vec3 c=vec3(0.),m=vec3(0.);vec2 t=vec2(0.);float ts=0.,ca=0.;GOP(w0,c0,e0,tb[0],dang[0]) GOP(w1,c1,e1,tb[1],dang[1]) GOP(w2,c2,e2,tb[2],dang[2]) GOP(w3,c3,e3,tb[3],dang[3]) GOP(w4,c4,e4,tb[4],dang[4]) c/=ts;m/=ts;t/=ts;ca/=ts;\n"
/* dat gan (< 9 m): phu them chinh chat dang nam tren cung o co nho hon ~5 lan, xoay lech: nhin xuong chan van ro tung soi co, hat cat, soi. Chi 2 lan doc, chi cho gan */
"\n#ifndef NHE\n#define CT(TA,TB,ii,KK,uu,xx,yy) {vec2 u=uu*(dang[ii].x*KK),ux=xx*(dang[ii].x*KK),uy=yy*(dang[ii].x*KK);ct=textureGrad(TA,u,ux,uy);cf=textureGrad(TB,u,ux,uy);cl=dot(tb[ii].rgb,vec3(.3,.59,.11));}\n"
" float gan=1.-smoothstep(.22,1.,d*Tn.z);if(gan>0.){const mat2 X=mat2(.8,.6,-.6,.8);vec2 h=X*g,hx=X*dx,hy=X*dy;vec4 ct,cf;float cl;if(w0>=mx)CT(tA,n0,0,4.7,h,hx,hy) else if(w1>=mx)CT(a1,n1,1,3.9,h,hx,hy) else if(w2>=mx)CT(a2,n2,2,4.3,h,hx,hy) else if(w3>=mx)CT(a3,n3,3,5.3,h,hx,hy)\n"
"  else{vec3 q=abs(n);if(q.y>.55)CT(a4,n4,4,5.1,vW.xz,wx.xz,wy.xz) else if(q.x>q.z)CT(a4,n4,4,5.1,vW.zy,wx.zy,wy.zy) else CT(a4,n4,4,5.1,vW.xy,wx.xy,wy.xy)}\n"
"  c*=mix(1.,clamp(dot(ct.rgb,vec3(.3,.59,.11))/cl,.5,1.7),.62*gan);t+=(vec2(cf.g,cf.a)*2.-1.)*.5*gan;ca=mix(ca,ct.a,.30*gan);}\n#endif\n"
" vec3 r=clamp(M.rgb/max(m,vec3(.004)),vec3(.35),vec3(2.4));c*=mix(vec3(1.),r,.80);\n"
" float xa=smoothstep(10.,120.,d);n=normalize(n+vec3(t.x,0.,t.y)*(1.-xa*.75));float ao=mix(.55+.45*smoothstep(.12,.62,ca),1.,xa);\n"
" float uot=(1.-smoothstep(.02,.55,vW.y))*step(-3.,vW.y);c*=1.-.45*uot;float sh=bong(vW,normalize(vN),d);\n"
/* bong tiep dat quanh chan vat (g3net.h) + duoi chan minh ; ngay duoi vat thi tat han nang (hat sang lot qua khe) */
"\n#ifndef NHE\n vec2 zt=(g-Td.xy)*Td.z;float tx=texture(tD,zt+.5).r*Td.w*(1.-smoothstep(.40,.49,max(abs(zt.x),abs(zt.y))));tx=max(tx,.60*(1.-smoothstep(.06,.52,length(g-Q.xz)))*(1.-smoothstep(.15,.9,abs(vW.y-Q.y))));ao*=1.-.60*tx;sh*=1.-smoothstep(.50,.92,tx);\n#endif\n vec3 L=sang(n,sh,ao);vec3 e=c*L;\n"
"\n#ifndef NHE\n vec3 V=normalize(C.xyz-vW),H=normalize(V+N.xyz);float gl=mix(18.,90.,uot),sp=pow(max(dot(n,H),0.),gl)*(gl+8.)*.0398;e+=mN.rgb*sp*sh*mix(.012,.05,uot)*max(dot(n,N.xyz),0.);\n#endif\n"
/* dung nham: mang da nguoi den troi cham, khe nut do ruc */
" if(M.a>.02){float z=smoothstep(.10,.62,M.a),h=textureGrad(a4,g*.052+vec2(C.w*.0032,C.w*.0021),dx*.052,dy*.052).a*.62+textureGrad(a4,g*.137-vec2(C.w*.0045,0.),dx*.137,dy*.137).a*.38,q=1.-smoothstep(.36,.62,h);e=mix(e,e*.16+vec3(.012,.007,.006),z);e+=z*(vec3(4.4,1.15,.13)*q*q*q*(.88+.12*sin(C.w*1.3+g.x*.3+g.y*.2))+vec3(1.05,.10,.008)*q+vec3(.045,.005,.001));}\n"
" o=vec4(ton(suong(e,vW)),1.);}\n";
/* che: vat manh (than cay, la, cot, boss) nam giua may nhin va nguoi choi. Tia nhin qua diem W ma di sat than nguoi (truc dung tu ong chan toi dinh dau) thi con mot nua, cach than ~nua met la nguyen: thay minh ma van thay vat,
 * min theo ca cho dung lan thoi gian, khong bao gio mat han. Ve nhieu luot (g3_ve_giua): mo = 1 phan dac (nhu moi vat), 2 phan che than nguoi, 3 la sat may nhin ; hai luot sau hoa mau that len canh da ve xong - khong cham luoi, may ve nao cung nhu nhau */
static const char G3_CHE_F[] = "uniform float mo;void phan(float k){if(mo<1.5?k<.996:k>=.996)discard;}float che(vec3 W){vec3 l=W-C.xyz;vec2 q=Q.xz-C.xz;float a=max(dot(l.xz,l.xz),1e-4),s=dot(l.xz,q)/a,n=abs(l.x*q.y-l.z*q.x)/sqrt(a),y=C.y+l.y*s-Q.y,v=max(max(.15-y,y-1.5),0.);return mix(1.,mix(.5,1.,smoothstep(.34,.85,sqrt(n*n+v*v))),smoothstep(1.02,1.18,s));}\n"
/* la gan hon nguoi minh (it nhat 2,5 m truoc may luc ngam bang mat) nam trong vong mem quanh tam ngam: con 30 % ; Tn.w: tan cua ban kinh vong */
"float tam(vec3 W){vec3 l=W-C.xyz,D=vec3(VP[0].w,VP[1].w,VP[2].w);float w=max(dot(l,D),.05),L=max(dot(Q.xyz-C.xyz,D),2.5);return mix(1.,.30,(1.-smoothstep(.45,1.,length(l-D*w)/(w*max(Tn.w,1e-3))))*(1.-smoothstep(.78,1.,w/L)));}\n";
/* ---- vat dung yen (nhieu ban sao) */
#define G3_VAT_VAO "layout(location=0)in vec4 aP;layout(location=1)in vec2 aU;layout(location=2)in vec4 aN;layout(location=3)in vec4 aC;layout(location=4)in vec4 iA;layout(location=5)in vec4 iB;\n"
#define G3_GIO "vec3 gio(vec3 W,vec3 g,float k){float a=C.w*1.35+g.x*.11+g.z*.09;float m=P.z*(.55+.45*sin(C.w*.37+g.x*.013+g.z*.017));vec3 r=vec3(.82,0.,.57)*(sin(a)*.5+.35+.28*sin(a*2.3+W.y*.35))*m;float l=sin(C.w*4.1+W.x*1.9+W.y*1.3+W.z*2.3)*.5+sin(C.w*6.7+W.x*3.1+W.z*2.7)*.3;return r*k*k*.16+vec3(l,l*.55,-l*.8)*k*.022*m;}\n"
static const char G3_VAT_V[] = G3_VAT_VAO G3_GIO "out vec3 vW;out vec3 vN;out vec2 vU;out vec4 vC;flat out float vS;\n"
"void main(){vec3 p=aP.xyz*(iA.w/400.);vec3 W=vec3(p.x*iB.x+p.z*iB.y,p.y,-p.x*iB.y+p.z*iB.x)+iA.xyz;if(aP.w>0.)W+=gio(W,iA.xyz,aP.w*(1./1000.)*iA.w);vW=W;vec3 n=aN.xyz;vN=vec3(n.x*iB.x+n.z*iB.y,n.y,-n.x*iB.y+n.z*iB.x);vU=aU*(1./1024.);vC=vec4(aC.rgb*2.*iB.z,aC.a);vS=iB.w;gl_Position=VP*vec4(W,1.);}\n";
static const char G3_VAT_F[] = "in vec3 vW;in vec3 vN;in vec2 vU;in vec4 vC;flat in float vS;out vec4 o;uniform sampler2D tA;uniform sampler2D tN;uniform sampler2D tC;uniform vec4 nh;uniform vec4 vi;\n"      /* nh: do bong, mu, dam noi, - ; vi: uv -> o hat min, dam sang toi, dam go, dam soi tho (g3net.h) */
"void main(){\n"
"\n#ifdef MO\n float ke=che(vW);phan(ke);\n#else\n const float ke=1.;\n#endif\n vec4 a=LT(tA,vU,1.);vec3 n=normalize(vN);if(!gl_FrontFacing)n=-n;float d=distance(vW,C.xyz);\n#ifdef NHE\n vec3 m=n;\n#else\n vec4 f=texture(tN,vU,Tn.x);vec2 t=(vec2(f.g,f.a)*2.-1.)*nh.z;\n"
/* dung gan (< 9 m): phu hat min 2 co, co that tren mat vat: hinh to het do net thi van con van nho, bat nang nhu mat that */
" float gan=1.-smoothstep(.30,1.,d*Tn.z);if(gan>0.&&vi.y>0.){vec2 q=vU*vi.x;vec4 h=texture(tC,q)-.5,k=(texture(tC,q*vec2(3.3,3.7)+.31)-.5)*(1.-smoothstep(1.4,3.6,d));vec4 z=h+k*.75;a.rgb*=1.+(z.r*vi.y+z.b*vi.w)*2.*gan;t+=z.ga*vi.z*2.*gan;}\n"
" vec3 m=noi(n,vW,vU,t);\n#endif\n vec3 c=a.rgb*vC.rgb;if(nh.w>.5){int k=int(vS*7.99);c*=k==0?vec3(.16,.34,.50):k==1?vec3(.55,.17,.10):k==2?vec3(.20,.38,.24):k==3?vec3(.72,.44,.12):k==4?vec3(.24,.42,.44):k==5?vec3(.62,.60,.56):k==6?vec3(.42,.22,.15):vec3(.30,.33,.38);}float sh=bong(vW,n,d);float ao=vC.a;\n"
" vec3 e=c*sang(m,sh,ao);\n#ifndef NHE\n vec3 V=normalize(C.xyz-vW),H=normalize(V+N.xyz);float fr=.04+.96*pow(1.-max(dot(V,H),0.),5.);float sp=pow(max(dot(m,H),0.),nh.y)*(nh.y+8.)*.0398;e+=mN.rgb*sp*sh*nh.x*fr*20.*max(dot(m,N.xyz),0.);vec3 R=reflect(-V,m);e+=mix(mD.rgb,mT.rgb,R.y*.5+.5)*nh.x*(.04+.5*pow(1.-max(dot(V,m),0.),5.))*ao;\n#endif\n"
" o=vec4(ton(suong(e,vW)),ke);}\n";
/* ---- la cay: 2 mat, nang loc qua la */
static const char G3_LA_F[] = "in vec3 vW;in vec3 vN;in vec2 vU;in vec4 vC;flat in float vS;out vec4 o;uniform sampler2D tA;uniform sampler2D tN;uniform vec4 nh;\n"
"void main(){float d=distance(vW,C.xyz);vec4 a=LT(tA,vU,.5);float al=a.a;\n#ifdef A2C\n al=clamp((al-.42)/max(fwidth(al),.0001)+.5,0.,1.);if(al<.02)discard;\n#else\n if(al<.42)discard;\n#endif\n"
"\n#ifdef MO\n float ke=min(che(vW),tam(vW)),ga=mix(.6,1.,smoothstep(.5,1.3,d));if(mo>2.5){if(ga>=.996)discard;ke=min(ke,ga)*smoothstep(.14,.36,d);}else{if(ga<.996)discard;phan(ke);}if(mo>1.5){if(al<.5)discard;al=ke;}\n#endif\n"        /* la sat may nhin duoi 1,3 m trong dan toi 60 % */
" vec3 n=normalize(vN);\n#ifdef NHE\n vec3 m=n;\n#else\n vec4 f=texture(tN,vU);vec2 t=vec2(f.g,f.a)*2.-1.;vec3 m=noi(n,vW,vU,t*nh.z);\n#endif\n vec3 c=a.rgb*vC.rgb;c=mix(c,c*vec3(1.18,1.02,.62),vS*.55);\n"
" float s=bong(vW,normalize(mix(n,N.xyz,.55)),d);float nl=dot(m,N.xyz);float ao=vC.a;float w=clamp(nl*.72+.28,0.,1.);vec3 V=normalize(C.xyz-vW);float u=n.y*.5+.5;\n"
" vec3 e=c*(mN.rgb*w*s*mix(.55,1.,ao)+(mix(mD.rgb,mT.rgb,u)+mN.rgb*.09)*ao);float tr=pow(max(dot(-V,N.xyz),0.),3.)*.9+.30*max(-nl,0.);e+=c*vec3(1.05,1.25,.45)*mN.rgb*tr*s*ao*.75;\n"
" vec3 H=normalize(V+N.xyz);e+=mN.rgb*s*ao*pow(max(dot(m,H),0.),22.)*.035;o=vec4(ton(suong(e,vW)),al);}\n";
static const char G3_BONG_V[] = G3_VAT_VAO G3_GIO "out vec2 vU;uniform mat4 B;\nvoid main(){vec3 p=aP.xyz*(iA.w/400.);vec3 W=vec3(p.x*iB.x+p.z*iB.y,p.y,-p.x*iB.y+p.z*iB.x)+iA.xyz;if(aP.w>0.)W+=gio(W,iA.xyz,aP.w*(1./1000.)*iA.w);vU=aU*(1./1024.);gl_Position=B*vec4(W,1.);gl_Position.xyz=gl_Position.xyz*2.-1.;}\n";
static const char G3_BONG_F[] = "in vec2 vU;uniform sampler2D tA;uniform float lo;void main(){if(lo>0.&&texture(tA,vU).a<.42)discard;}\n";
/* ---- co (g3co.h) */
static const char G3_CO_V[] = "layout(location=0)in vec4 aP;layout(location=1)in vec4 aT;layout(location=4)in vec4 iA;layout(location=5)in vec4 iB;layout(location=3)in vec4 iC;out vec3 vW;out vec3 vN;out vec4 vC;out vec2 vS;uniform sampler2D tD;\n"
/* ngon sat may nhin (< 3 m) manh lai cho khoi thanh dai bang to ; aP: duong giua ngon, w = 4 x so ngon + (0 mep trai, 1 dau ngon, 2 mep phai) ; aT: vec to nua be ngang, u (0 goc..1 ngon), dang ; iB: cos sin, cao / 2, tam xa / 128 */
"void main(){float b=floor(aP.w*.25),s=(aP.w-b*4.)*.5,u=aT.z,d=distance(iA.xyz,C.xyz),q=fract(iC.a*31.7+b*.618034),z=fract(q*7.31+b*.37);float lo=b>8.5?1.-smoothstep(4.6,6.6,d):b>4.5?1.-smoothstep(13.5,17.,d):1.;\n"
" float cao=iB.z*2.,h=aP.y*(.66+.68*q)*(.25+.75*lo);vec2 r=iB.xy,k=aP.xz*(.75+.25*lo)+aT.xy*((s*2.-1.)*(1.+d*.085)*mix(.52,1.,smoothstep(.5,3.4,d))*(.8+.5*z)*lo),l=vec2(k.x*r.x+k.y*r.y,-k.x*r.y+k.y*r.x)*iA.w;vec3 W=vec3(l.x,h*iA.w*cao,l.y)+iA.xyz;\n"
" float a=C.w*1.9+iA.x*.45+iA.z*.38,g=P.z*(.35+.65*(.5+.5*sin(a*.31)))*u*u;W.xz+=vec2(.82,.57)*(sin(a)*.5+.42+.22*sin(a*2.7+b*1.9))*g*.26*iA.w*(cao*2.8);\n"
" vec2 e=W.xz-Q.xz;float re=length(e);float day=(1.-smoothstep(.18,.75,re))*u*step(abs(iA.y-Q.y),1.2);W.xz+=normalize(e+.0001)*day*.34;W.y-=day*.22*iA.w;\n"
" float mo=1.-smoothstep(iB.w*128.*.74,iB.w*128.,d);W.y=mix(iA.y-.05,W.y,mo);vW=W;vec2 t=normalize(aT.xy+1e-5);vN=vec3(t.x*r.x+t.y*r.y,1.,-t.x*r.y+t.y*r.x);\n"
/* mau: goc toi, ngon sang ; ngon nay vang, ngon kia xanh, dau ngon kho nhe ; sat chan vat thi toi (bong tiep dat) */
" vec3 m=iC.rgb*2.;m*=.88+.26*z;m=mix(m,m*vec3(1.10,1.02,.84),step(.82,q));m*=mix(vec3(1.),vec3(.84,1.04,.86),step(q,.55)*.9);float ao=1.;\n#ifndef NHE\n vec2 zt=(W.xz-Td.xy)*Td.z;ao-=.62*textureLod(tD,zt+.5,0.).r*Td.w*(1.-smoothstep(.40,.49,max(abs(zt.x),abs(zt.y))))*(1.-u*.6);\n#endif\n"
" m*=mix(.48,1.10,u)*ao;m=mix(m,m*vec3(1.12,1.03,.84),smoothstep(.70,1.,u)*.6);if(aT.w>1.5)m=mix(m,m*vec3(1.14,.98,.74),smoothstep(.45,.7,u));vC=vec4(m,u);vS=vec2(s,1.-smoothstep(4.,12.,d));gl_Position=VP*vec4(W,1.);}\n";
static const char G3_CO_F[] = "in vec3 vW;in vec3 vN;in vec4 vC;in vec2 vS;out vec4 o;void main(){float gap=smoothstep(.40,.60,vS.x)*2.-1.;vec3 n=normalize(vec3(vN.xz*gap*(.30+.45*vS.y),1.).xzy);float d=distance(vW,C.xyz);\n"          /* gap: ngon la gap doi theo song giua, moi nua bat nang 1 kieu */
" float s=bong(vW,vec3(0.,1.,0.),d);vec3 V=normalize(C.xyz-vW);float ao=.35+.65*vC.a;vec3 c=vC.rgb*vC.rgb*(1.-.20*vS.y*(1.-abs(gap)));\n"
" vec3 e=c*(mN.rgb*(.30+.70*max(dot(n,N.xyz),0.))*s+(mix(mD.rgb,mT.rgb,.85)+mN.rgb*.06)*ao);e+=c*vec3(1.1,1.2,.5)*mN.rgb*pow(max(dot(-V,N.xyz),0.),4.)*s*vC.a*.6;o=vec4(ton(suong(e,vW)),1.);}\n";
/* ---- nuoc */
static const char G3_NUOC_V[] = "layout(location=0)in vec2 aX;out vec3 vW;void main(){float r=length(aX);vec2 x=aX*(1.+r*r*18.);vW=vec3(x.x*60.+floor(C.x/4.)*4.,0.,x.y*60.+floor(C.z/4.)*4.);gl_Position=VP*vec4(vW,1.);}\n";
static const char G3_NUOC_F[] = "in vec3 vW;out vec4 o;uniform sampler2D tN;uniform sampler2D tH;uniform sampler2D tT;\n"
"vec3 troi(vec3 r);float tl=0.;\n"
"void main(){vec2 g=vW.xz;float d=distance(vW,C.xyz);tl=clamp(5.+log2(max(d,1.)/20.),5.,7.);float y=-1.;if(g.x>0.&&g.y>0.&&g.x<640.&&g.y<640.){y=texture(tH,g/640.).r;if(y>.35)discard;vec2 k=min(g,640.-g);y=mix(-12.,y,smoothstep(0.,18.,min(k.x,k.y)));}else y=-12.;float s=max(-y,0.);\n"
" vec2 a=vec2(texture(tN,g*.055+C.w*vec2(.011,.017)).ga)*2.-1.,b=vec2(texture(tN,g*.13+C.w*vec2(-.021,.013)).ga)*2.-1.,c=\n#ifdef NHE\n a*.6;\n#else\n vec2(texture(tN,g*.021+C.w*vec2(.004,-.006)).ga)*2.-1.;\n#endif\n float xa=1./(1.+d*.012);\n"
/* nhin la mat nuoc thi song det bot (song sau che song truoc): may soi tren song thi nhoe (tl), khong thi mat nuoc thanh tung mang trang duc co vien. Gan thi them song lan tan nho cho thay ro mat nuoc */
" vec3 V=normalize(C.xyz-vW);float ng=smoothstep(.0,.42,V.y);\n#ifdef NHE\n vec2 sl=((a+b*1.5)*.17*xa+c*.06)*mix(.36,.95,ng);\n#else\n vec2 sl=((a+b*.8)*.16*xa+c*.10)*mix(.30,.72,ng);\n#endif\n"
"\n#ifndef NHE\n if(d<30.)sl+=((vec2(texture(tN,g*.37+C.w*vec2(.040,-.031)).ga)*2.-1.)*.075+(vec2(texture(tN,g.yx*.97+C.w*vec2(-.061,.052)).ga)*2.-1.)*.050*(1.-smoothstep(4.,14.,d)))*(1.-smoothstep(8.,30.,d))*mix(.45,1.,ng);\n#endif\n vec3 n=normalize(vec3(sl,1.).xzy);\n"
" float f=.02+.98*pow(1.-max(dot(n,V),0.),5.);vec3 R=reflect(-V,n);R.y=max(R.y,0.)*.98+.02;vec3 p=troi(R);float sh=1.;\n"
" vec3 q=mix(vec3(.10,.36,.36),vec3(.012,.085,.125),1.-exp(-s*.55))*(mT.rgb*.85+mN.rgb*.42)*(1.+(dot(n,N.xyz)-N.y)*1.5);float sp=pow(max(dot(normalize(V+N.xyz),n),0.),420.)*22.;vec3 e=mix(q,p,f)+mN.rgb*sp*sh;\n"
" float w=.5+.5*sin(C.w*.9-s*7.+a.x*5.+b.y*3.);float bt=(1.-smoothstep(.0,.42,s))*smoothstep(.0,.05,s+.02)*(.35+.65*w)*smoothstep(-.35,.5,a.x+b.y+.25*w)+(1.-smoothstep(.0,.07,s))*.65;e=mix(e,(mT.rgb+mN.rgb*.8)*.78,clamp(bt,0.,1.)*.85);\n"
" float al=clamp(1.-exp(-s*2.4)+f*.6+bt,0.,1.);o=vec4(ton(suong(e,vW)),al);}\n";
/* ---- troi */
static const char G3_TROI_V[] = "out vec2 v;void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.;v=p;gl_Position=vec4(p,1.,1.);}\n";
static const char G3_TROI_H[] = "vec3 troi(vec3 r){float h=max(r.y,0.);vec3 z=vec3(.105,.255,.62),c=vec3(.50,.68,.90);vec3 k=mix(c,z,1.-exp(-h*3.2));k=mix(mS.rgb,k,smoothstep(-.02,.16,r.y));float s=max(dot(r,N.xyz),0.);k+=mN.rgb*(.10*pow(s,8.)+.30*pow(s,90.));\n"
" vec2 u=vec2(atan(r.x,r.z)*.15915494,1.-asin(clamp(r.y,0.,1.))*.63661977);\n"
/* may tren troi: 1 diem cua hinh may to bang ~7 diem man hinh. Lam lech cho doc theo nhieu cua hinh song nuoc (2 co) va day xa khoi ban nhoe: mep may tua ra soi nho, bung may co khoi. Nuoc soi may (tl lon) doc 1 lan nhu cu */
"\n#ifdef NHE\n vec4 m=textureLod(tT,u,tl);\n#else\n vec4 m;if(tl<.5&&Tn.z<9.){vec2 q=vec2(u.x*4.,u.y),k=textureLod(tN,q*5.,0.).ga-.5,h=textureLod(tN,q*19.+.3,0.).ga-.5,e=(k*.0060+h*.0030)*vec2(.25,1.);m=textureLod(tT,u+e,0.);vec4 b=textureLod(tT,u+e*2.,3.);m.a=clamp(m.a+(m.a-b.a)*.8,0.,1.);m.r=clamp(m.r+(m.r-b.r)*.5+(k.y*.12+h.y*.04)*m.a,0.,1.);}else m=textureLod(tT,u,tl);\n#endif\n"
" float a=m.a*smoothstep(.015,.10,r.y);vec3 g=mix(mT.rgb*.62+.10,mN.rgb*.62+mT.rgb*.35,m.r);g+=mN.rgb*.35*pow(s,10.)*(1.-m.r);return mix(k,mix(g,mS.rgb,(1.-smoothstep(.03,.22,r.y))*.75),a);}\n";
static const char G3_TROI_F[] = "in vec2 v;out vec4 o;uniform vec3 tia[3];uniform sampler2D tT;uniform sampler2D tN;const float tl=0.;vec3 troi(vec3 r);void main(){vec3 r=normalize(tia[0]+tia[1]*v.x+tia[2]*v.y);vec3 c=troi(r);float s=dot(r,N.xyz);c+=mN.rgb*5.*smoothstep(.99955,.99985,s);o=vec4(ton(c),1.);}\n";
/* ---- bong tiep dat (g3net.h): dong dau chan cua tung vat len ban do quanh nguoi choi */
static const char G3_TD_V[] = "layout(location=4)in vec4 iA;layout(location=5)in vec4 iB;uniform vec4 kh;out vec2 v;void main(){int i=gl_VertexID;vec2 k=vec2(i==1||i==2||i==4?1.:-1.,i==2||i==4||i==5?1.:-1.),p=k*iA.z;p=vec2(p.x*iA.w+p.y*iB.x,-p.x*iB.x+p.y*iA.w)+iA.xy;v=(iB.yz+(k*.5+.5)*.984+.008)*.125;gl_Position=vec4((p-kh.xy)*kh.z,0.,1.);}\n";
static const char G3_TD_F[] = "in vec2 v;out vec4 o;uniform sampler2D tA;void main(){o=vec4(texture(tA,v).r);}\n";
