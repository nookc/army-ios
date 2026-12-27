/* g3_shader.h - chuong trinh ve (GLSL ES 3.00) cua chien truong moi */
#define G3_DAU "#version 300 es\nprecision highp float;precision highp int;precision highp sampler2DShadow;precision mediump sampler2D;\n"
#define G3_KHUNG "layout(std140) uniform Kh{mat4 VP;mat4 S0;mat4 S1;vec4 C;vec4 N;vec4 mN;vec4 mT;vec4 mD;vec4 mS;vec4 P;vec4 Q;};\n"   /* C: may nhin, giay ; N: huong nang, xa bong 1 ; mN: mau nang, dam bong ; mT/mD: sang troi / dat ; mS: suong, dam ; P: rong cao man, gio, a2c ; Q: tam nguoi choi xyz, xa bong 2 */
static const char G3_CHUNG_F[] =
"uniform sampler2DShadow B0;uniform sampler2DShadow B1;uniform sampler2D tBong;\n"
"float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}\n"
"float bong(vec3 W,vec3 n,float d){\n"
" float nl=dot(n,N.xyz);if(nl<=0.)return 0.;float e=sqrt(1.-min(nl*nl,1.));\n"
" float a=ign(gl_FragCoord.xy)*6.2832;vec2 r=vec2(cos(a),sin(a));\n"
" if(d<N.w){vec4 s=S0*vec4(W+n*(.02+.045*e),1.);vec3 q=s.xyz;float t=1.35/BM;float v=0.;\n"
"\n#ifdef NHE\n  v=texture(B0,q);\n#else\n"
"  v+=texture(B0,vec3(q.xy+r*t,q.z));v+=texture(B0,vec3(q.xy-r*t,q.z));v+=texture(B0,vec3(q.xy+vec2(-r.y,r.x)*t*.6,q.z));v+=texture(B0,vec3(q.xy-vec2(-r.y,r.x)*t*.6,q.z));v*=.25;\n#endif\n"
"  float k=smoothstep(N.w*.86,N.w,d);vec4 h=S0*vec4(W,1.);vec2 z=abs(h.xy-.5);k=max(k,smoothstep(.44,.495,max(z.x,z.y)));if(k<=0.)return v;vec4 g=S1*vec4(W+n*(.06+.16*e),1.);return mix(v,texture(B1,g.xyz),k);}\n"
" float xa=texture(tBong,W.xz/640.).r;vec4 g=S1*vec4(W+n*(.06+.16*e),1.);vec2 y=abs(g.xy-.5);float ma=max(y.x,y.y);if(ma>.495)return xa;\n"
"\n#ifdef NHE\n float v=texture(B1,g.xyz);\n#else\n float t=1.1/BM;float v=.5*(texture(B1,vec3(g.xy+r*t,g.z))+texture(B1,vec3(g.xy-r*t,g.z)));\n#endif\n return mix(v,xa,smoothstep(.42,.49,ma));}\n"
"vec3 suong(vec3 c,vec3 W){vec3 v=W-C.xyz;float d=length(v);v/=d;float h=exp(-max(C.y+v.y*d*.5,0.)*.010);float f=1.-exp(-pow(d*mS.w,1.4)*h);float s=max(dot(v,N.xyz),0.);vec3 m=mix(mS.rgb,mN.rgb*.62,.42*pow(s,6.));return mix(c,m,f);}\n"
"vec3 ton(vec3 c){c*=P.w;c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);c=pow(clamp(c,0.,1.),vec3(1./2.2));\n"
" c=max(c-.015,0.)*1.025;float l=dot(c,vec3(.30,.59,.11));c=clamp(mix(vec3(l),c,1.16),0.,1.);return mix(c,c*c*(3.-2.*c),.24);}\n"        /* mau dam va trong hon: bot lop suong xam, tang do tuoi, sang toi ro */
"vec3 sang(vec3 n,float s,float ao){float u=n.y*.5+.5;return mN.rgb*(max(dot(n,N.xyz),0.)*s)+(mix(mD.rgb,mT.rgb,u)+mN.rgb*.10*(1.-u))*ao;}\n"
/* khung tiep tuyen tu dao ham (khong can luu trong dinh) */
"vec3 noi(vec3 n,vec3 W,vec2 u,vec2 t){vec3 a=dFdx(W),b=dFdy(W);vec2 c=dFdx(u),d=dFdy(u);vec3 e=cross(b,n),f=cross(n,a);vec3 T=e*c.x+f*d.x,B=e*c.y+f*d.y;float k=inversesqrt(max(max(dot(T,T),dot(B,B)),1e-20));return normalize(n+(T*t.x+B*t.y)*k);}\n";
/* ---- dat */
static const char G3_DAT_V[] = "layout(location=0)in vec2 aX;layout(location=1)in float aH;layout(location=2)in vec2 aN;out vec3 vW;out vec3 vN;\n"
"void main(){vW=vec3(aX.x,aH,aX.y);vN=vec3(aN.x,sqrt(max(1.-dot(aN,aN),0.)),aN.y);gl_Position=VP*vec4(vW,1.);}\n";
static const char G3_DAT_F[] = "in vec3 vW;in vec3 vN;out vec4 o;uniform sampler2D tA;uniform sampler2D a1;uniform sampler2D a2;uniform sampler2D a3;uniform sampler2D a4;uniform sampler2D n0;uniform sampler2D n1;uniform sampler2D n2;uniform sampler2D n3;uniform sampler2D n4;uniform sampler2D tS;uniform sampler2D tM;uniform vec4 tb[5];uniform vec4 dang[5];\n"
/* 5 chat dat, moi chat 1 hinh mau + 1 hinh go (viet thang tung lop, khong vong lap, khong mang) */
"#ifdef NHE\n#define LOP(ww,cc,ee,TA,TB,GG) {cc=texture(TA,g*GG.x);ww+=cc.a*.38*min(1.,ww*6.);mx=max(mx,ww);}\n#else\n"
"#define LOP(ww,cc,ee,TA,TB,GG) if(ww>.012){vec2 u=g*GG.x,ux=dx*GG.x,uy=dy*GG.x;cc=textureGrad(TA,u,ux,uy);vec4 f=textureGrad(TB,u,ux,uy);ee=vec2(f.g,f.a)*2.-1.;ww+=cc.a*.38*min(1.,ww*6.);mx=max(mx,ww);}else ww=0.;\n#endif\n"
"#define GOP(ww,cc,ee,TT,GG) {float k=max(0.,ww-mx+.16);c+=cc.rgb*k;m+=TT.rgb*k;t+=ee*(k*GG.y);ca+=cc.a*k;ts+=k;}\n"
"void main(){vec2 g=vW.xz;float d=distance(vW,C.xyz);vec2 dx=dFdx(g),dy=dFdy(g);vec3 wx=dFdx(vW),wy=dFdy(vW);vec4 s=texture(tS,g/640.);vec3 n=normalize(vN);\n"
" float w0=s.r,w1=s.g,w2=s.b,w3=s.a,w4=max(0.,1.-s.r-s.g-s.b-s.a);float doc=(1.-smoothstep(.62,.80,n.y));w4=max(w4,doc*(1.-w3*.25));vec4 M=texture(tM,g/640.,doc*3.);float mx=0.;\n"
" vec4 c0=vec4(0.),c1=vec4(0.),c2=vec4(0.),c3=vec4(0.),c4=vec4(0.);vec2 e0=vec2(0.),e1=vec2(0.),e2=vec2(0.),e3=vec2(0.),e4=vec2(0.);\n"
" LOP(w0,c0,e0,tA,n0,dang[0]) LOP(w1,c1,e1,a1,n1,dang[1]) LOP(w2,c2,e2,a2,n2,dang[2]) LOP(w3,c3,e3,a3,n3,dang[3])\n"
"\n#ifdef NHE\n if(w4>.012){float k=dang[4].x;vec3 q=abs(n);vec2 u=vW.xz,ux=wx.xz,uy=wy.xz;if(q.x>q.y*1.2&&q.x>q.z){u=vW.zy;ux=wx.zy;uy=wy.zy;}else if(q.z>q.y*1.2){u=vW.xy;ux=wx.xy;uy=wy.xy;}c4=textureGrad(a4,u*k,ux*k,uy*k);w4+=c4.a*.38*min(1.,w4*6.);mx=max(mx,w4);}else w4=0.;\n#else\n"
" if(w4>.012){float k=dang[4].x;vec3 q=abs(n);q*=q;q*=q;q/=q.x+q.y+q.z;vec3 pp=vW*k,px=wx*k,py=wy*k;if(q.y>.04){c4+=textureGrad(a4,pp.xz,px.xz,py.xz)*q.y;vec4 f=textureGrad(n4,pp.xz,px.xz,py.xz);e4+=(vec2(f.g,f.a)*2.-1.)*q.y;}\n"
"  if(q.x>.04){vec2 l=vec2(1.,-1.);c4+=textureGrad(a4,pp.zy*l,px.zy*l,py.zy*l)*q.x;vec4 f=textureGrad(n4,pp.zy*l,px.zy*l,py.zy*l);e4.y+=(f.g*2.-1.)*q.x*sign(n.x);}\n"
"  if(q.z>.04){vec2 l=vec2(1.,-1.);c4+=textureGrad(a4,pp.xy*l,px.xy*l,py.xy*l)*q.z;vec4 f=textureGrad(n4,pp.xy*l,px.xy*l,py.xy*l);e4.x+=(f.g*2.-1.)*q.z;}w4+=c4.a*.38*min(1.,w4*6.);mx=max(mx,w4);}else w4=0.;\n#endif\n"
" vec3 c=vec3(0.),m=vec3(0.);vec2 t=vec2(0.);float ts=0.,ca=0.;GOP(w0,c0,e0,tb[0],dang[0]) GOP(w1,c1,e1,tb[1],dang[1]) GOP(w2,c2,e2,tb[2],dang[2]) GOP(w3,c3,e3,tb[3],dang[3]) GOP(w4,c4,e4,tb[4],dang[4]) c/=ts;m/=ts;t/=ts;ca/=ts;\n"
" vec3 r=clamp(M.rgb/max(m,vec3(.004)),vec3(.35),vec3(2.4));c*=mix(vec3(1.),r,.80);\n"
" float xa=smoothstep(10.,120.,d);n=normalize(n+vec3(t.x,0.,t.y)*(1.-xa*.75));float ao=mix(.55+.45*smoothstep(.12,.62,ca),1.,xa);\n"
" float uot=(1.-smoothstep(.02,.55,vW.y))*step(-3.,vW.y);c*=1.-.45*uot;float sh=bong(vW,normalize(vN),d);vec3 L=sang(n,sh,ao);vec3 e=c*L;\n"
"\n#ifndef NHE\n vec3 V=normalize(C.xyz-vW),H=normalize(V+N.xyz);float gl=mix(18.,90.,uot),sp=pow(max(dot(n,H),0.),gl)*(gl+8.)*.0398;e+=mN.rgb*sp*sh*mix(.012,.05,uot)*max(dot(n,N.xyz),0.);\n#endif\n"
/* dung nham: mang da nguoi den troi cham, khe nut do ruc */
" if(M.a>.02){float z=smoothstep(.10,.62,M.a),h=textureGrad(a4,g*.052+vec2(C.w*.0032,C.w*.0021),dx*.052,dy*.052).a*.62+textureGrad(a4,g*.137-vec2(C.w*.0045,0.),dx*.137,dy*.137).a*.38,q=1.-smoothstep(.36,.62,h);e=mix(e,e*.16+vec3(.012,.007,.006),z);e+=z*(vec3(4.4,1.15,.13)*q*q*q*(.88+.12*sin(C.w*1.3+g.x*.3+g.y*.2))+vec3(1.05,.10,.008)*q+vec3(.045,.005,.001));}\n"
" o=vec4(ton(suong(e,vW)),1.);}\n";
/* ---- vat dung yen (nhieu ban sao) */
#define G3_VAT_VAO "layout(location=0)in vec4 aP;layout(location=1)in vec2 aU;layout(location=2)in vec4 aN;layout(location=3)in vec4 aC;layout(location=4)in vec4 iA;layout(location=5)in vec4 iB;\n"
#define G3_GIO "vec3 gio(vec3 W,vec3 g,float k){float a=C.w*1.35+g.x*.11+g.z*.09;float m=P.z*(.55+.45*sin(C.w*.37+g.x*.013+g.z*.017));vec3 r=vec3(.82,0.,.57)*(sin(a)*.5+.35+.28*sin(a*2.3+W.y*.35))*m;float l=sin(C.w*4.1+W.x*1.9+W.y*1.3+W.z*2.3)*.5+sin(C.w*6.7+W.x*3.1+W.z*2.7)*.3;return r*k*k*.16+vec3(l,l*.55,-l*.8)*k*.022*m;}\n"
static const char G3_VAT_V[] = G3_VAT_VAO G3_GIO "out vec3 vW;out vec3 vN;out vec2 vU;out vec4 vC;flat out float vS;\n"
"void main(){vec3 p=aP.xyz*(iA.w/400.);vec3 W=vec3(p.x*iB.x+p.z*iB.y,p.y,-p.x*iB.y+p.z*iB.x)+iA.xyz;if(aP.w>0.)W+=gio(W,iA.xyz,aP.w*(1./1000.)*iA.w);vW=W;vec3 n=aN.xyz;vN=vec3(n.x*iB.x+n.z*iB.y,n.y,-n.x*iB.y+n.z*iB.x);vU=aU*(1./1024.);vC=vec4(aC.rgb*2.*iB.z,aC.a);vS=iB.w;gl_Position=VP*vec4(W,1.);}\n";
static const char G3_VAT_F[] = "in vec3 vW;in vec3 vN;in vec2 vU;in vec4 vC;flat in float vS;out vec4 o;uniform sampler2D tA;uniform sampler2D tN;uniform vec4 nh;\n"      /* nh: do bong, mu, dam noi, - */
/* MO: than cay gan. Than nam dung giua may nhin va nguoi choi thi thua dan, van thay minh */
"void main(){\n#ifdef MO\n vec3 q_=vec3(Q.x,Q.y+.8,Q.z)-C.xyz,l_=vW-C.xyz;float z_=dot(l_,q_)/max(dot(q_,q_),.01);if(z_>0.&&z_<.93){float m_=smoothstep(.30,.85,length(l_-q_*z_));if(m_<.99&&m_<=ign(gl_FragCoord.xy))discard;}\n#endif\n"
" vec4 a=texture(tA,vU);vec3 n=normalize(vN);if(!gl_FrontFacing)n=-n;float d=distance(vW,C.xyz);\n#ifdef NHE\n vec3 m=n;\n#else\n vec4 f=texture(tN,vU);vec2 t=vec2(f.g,f.a)*2.-1.;vec3 m=noi(n,vW,vU,t*nh.z);\n#endif\n vec3 c=a.rgb*vC.rgb;if(nh.w>.5){int k=int(vS*7.99);c*=k==0?vec3(.16,.34,.50):k==1?vec3(.55,.17,.10):k==2?vec3(.20,.38,.24):k==3?vec3(.72,.44,.12):k==4?vec3(.24,.42,.44):k==5?vec3(.62,.60,.56):k==6?vec3(.42,.22,.15):vec3(.30,.33,.38);}float sh=bong(vW,n,d);float ao=vC.a;\n"
" vec3 e=c*sang(m,sh,ao);\n#ifndef NHE\n vec3 V=normalize(C.xyz-vW),H=normalize(V+N.xyz);float fr=.04+.96*pow(1.-max(dot(V,H),0.),5.);float sp=pow(max(dot(m,H),0.),nh.y)*(nh.y+8.)*.0398;e+=mN.rgb*sp*sh*nh.x*fr*20.*max(dot(m,N.xyz),0.);vec3 R=reflect(-V,m);e+=mix(mD.rgb,mT.rgb,R.y*.5+.5)*nh.x*(.04+.5*pow(1.-max(dot(V,m),0.),5.))*ao;\n#endif\n"
" o=vec4(ton(suong(e,vW)),1.);}\n";
/* ---- la cay: 2 mat, nang loc qua la */
static const char G3_LA_F[] = "in vec3 vW;in vec3 vN;in vec2 vU;in vec4 vC;flat in float vS;out vec4 o;uniform sampler2D tA;uniform sampler2D tN;uniform vec4 nh;\n"
"void main(){vec4 a=texture(tA,vU);float al=a.a;\n#ifdef A2C\n al=clamp((al-.42)/max(fwidth(al),.0001)+.5,0.,1.);if(al<.02)discard;\n#else\n if(al<.42)discard;\n#endif\n"
/* la nam giua may nhin va nguoi choi (hoac sat may nhin) thi thua dan roi mat han: dung sau cay van thay minh va thay duong */
" float d=distance(vW,C.xyz);vec3 q=vec3(Q.x,Q.y+.9,Q.z)-C.xyz,l=vW-C.xyz;float z=dot(l,q)/max(dot(q,q),.01),mo=smoothstep(.9,2.4,d);if(z<1.05)mo=min(mo,smoothstep(.75,1.7,length(l-q*max(z,0.))));if(mo<.99&&mo<=ign(gl_FragCoord.xy))discard;\n"
" vec3 n=normalize(vN);\n#ifdef NHE\n vec3 m=n;\n#else\n vec4 f=texture(tN,vU);vec2 t=vec2(f.g,f.a)*2.-1.;vec3 m=noi(n,vW,vU,t*nh.z);\n#endif\n vec3 c=a.rgb*vC.rgb;c=mix(c,c*vec3(1.18,1.02,.62),vS*.55);\n"
" float s=bong(vW,normalize(mix(n,N.xyz,.55)),d);float nl=dot(m,N.xyz);float ao=vC.a;float w=clamp(nl*.72+.28,0.,1.);vec3 V=normalize(C.xyz-vW);float u=n.y*.5+.5;\n"
" vec3 e=c*(mN.rgb*w*s*mix(.55,1.,ao)+(mix(mD.rgb,mT.rgb,u)+mN.rgb*.09)*ao);float tr=pow(max(dot(-V,N.xyz),0.),3.)*.9+.30*max(-nl,0.);e+=c*vec3(1.05,1.25,.45)*mN.rgb*tr*s*ao*.75;\n"
" vec3 H=normalize(V+N.xyz);e+=mN.rgb*s*ao*pow(max(dot(m,H),0.),22.)*.035;o=vec4(ton(suong(e,vW)),al);}\n";
static const char G3_BONG_V[] = G3_VAT_VAO G3_GIO "out vec2 vU;uniform mat4 B;\nvoid main(){vec3 p=aP.xyz*(iA.w/400.);vec3 W=vec3(p.x*iB.x+p.z*iB.y,p.y,-p.x*iB.y+p.z*iB.x)+iA.xyz;if(aP.w>0.)W+=gio(W,iA.xyz,aP.w*(1./1000.)*iA.w);vU=aU*(1./1024.);gl_Position=B*vec4(W,1.);gl_Position.xyz=gl_Position.xyz*2.-1.;}\n";
static const char G3_BONG_F[] = "in vec2 vU;uniform sampler2D tA;uniform float lo;void main(){if(lo>0.&&texture(tA,vU).a<.42)discard;}\n";
/* ---- co */
static const char G3_CO_V[] = "layout(location=0)in vec4 aP;layout(location=4)in vec4 iA;layout(location=5)in vec4 iB;layout(location=3)in vec4 iC;out vec3 vW;out vec3 vN;out vec4 vC;\n"
"void main(){float h=aP.y;float c=iB.x,s=iB.y;vec2 q=vec2(aP.x*c+aP.z*s,-aP.x*s+aP.z*c)*iA.w;vec3 W=vec3(q.x,h*iA.w*iB.z,q.y)+iA.xyz;float d=distance(iA.xyz,C.xyz);\n"
" float a=C.w*1.9+iA.x*.45+iA.z*.38;float g=P.z*(.35+.65*(.5+.5*sin(a*.31)))*h*h;W.xz+=vec2(.82,.57)*(sin(a)*.5+.42+.22*sin(a*2.7+aP.w*3.))*g*.26*iA.w;\n"
" vec2 e=W.xz-Q.xz;float r=length(e);float day=(1.-smoothstep(.18,.75,r))*h*step(abs(iA.y-Q.y),1.2);W.xz+=normalize(e+.0001)*day*.34;W.y-=day*.22*iA.w;\n"
" float mo=1.-smoothstep(iB.w*.72,iB.w,d);W.y=mix(iA.y-.05,W.y,mo);vW=W;vN=normalize(vec3((aP.w-.5)*c*.7,1.,-(aP.w-.5)*s*.7));vC=vec4(iC.rgb*2.*mix(.46,1.06,h),h);gl_Position=VP*vec4(W,1.);}\n";
static const char G3_CO_F[] = "in vec3 vW;in vec3 vN;in vec4 vC;out vec4 o;void main(){vec3 n=normalize(vN);float d=distance(vW,C.xyz);float s=bong(vW,n,d);vec3 V=normalize(C.xyz-vW);float ao=.35+.65*vC.a;vec3 c=vC.rgb*vC.rgb;\n"
" vec3 e=c*(mN.rgb*(.30+.70*max(dot(n,N.xyz),0.))*s+(mix(mD.rgb,mT.rgb,.85)+mN.rgb*.06)*ao);e+=c*vec3(1.1,1.2,.5)*mN.rgb*pow(max(dot(-V,N.xyz),0.),4.)*s*vC.a*.6;o=vec4(ton(suong(e,vW)),1.);}\n";
/* ---- nuoc */
static const char G3_NUOC_V[] = "layout(location=0)in vec2 aX;out vec3 vW;void main(){float r=length(aX);vec2 x=aX*(1.+r*r*18.);vW=vec3(x.x*60.+floor(C.x/4.)*4.,0.,x.y*60.+floor(C.z/4.)*4.);gl_Position=VP*vec4(vW,1.);}\n";
static const char G3_NUOC_F[] = "in vec3 vW;out vec4 o;uniform sampler2D tN;uniform sampler2D tH;uniform sampler2D tT;\n"
"vec3 troi(vec3 r);float tl=0.;\n"
"void main(){vec2 g=vW.xz;float d=distance(vW,C.xyz);tl=clamp(1.5+log2(max(d,1.)/12.),1.5,6.);float y=-1.;if(g.x>0.&&g.y>0.&&g.x<640.&&g.y<640.){y=texture(tH,g/640.).r;if(y>.35)discard;vec2 k=min(g,640.-g);y=mix(-12.,y,smoothstep(0.,18.,min(k.x,k.y)));}else y=-12.;float s=max(-y,0.);\n"
" vec2 a=vec2(texture(tN,g*.055+C.w*vec2(.011,.017)).ga)*2.-1.,b=vec2(texture(tN,g*.13+C.w*vec2(-.021,.013)).ga)*2.-1.,c=\n#ifdef NHE\n a*.6;\n#else\n vec2(texture(tN,g*.021+C.w*vec2(.004,-.006)).ga)*2.-1.;\n#endif\n float xa=1./(1.+d*.012);vec3 n=normalize(vec3((a+b*.8)*.16*xa+c*.10,1.).xzy);\n"
" vec3 V=normalize(C.xyz-vW);float f=.02+.98*pow(1.-max(dot(n,V),0.),5.);vec3 R=reflect(-V,n);R.y=abs(R.y);vec3 p=troi(R);float sh=1.;\n"
" vec3 q=mix(vec3(.10,.36,.36),vec3(.012,.085,.125),1.-exp(-s*.55))*(mT.rgb*.85+mN.rgb*.42);float sp=pow(max(dot(normalize(V+N.xyz),n),0.),420.)*22.;vec3 e=mix(q,p,f)+mN.rgb*sp*sh;\n"
" float w=.5+.5*sin(C.w*.9-s*7.+a.x*5.+b.y*3.);float bt=(1.-smoothstep(.0,.42,s))*smoothstep(.0,.05,s+.02)*(.35+.65*w)*smoothstep(-.35,.5,a.x+b.y+.25*w)+(1.-smoothstep(.0,.07,s))*.65;e=mix(e,(mT.rgb+mN.rgb*.8)*.78,clamp(bt,0.,1.)*.85);\n"
" float al=clamp(1.-exp(-s*2.4)+f*.6+bt,0.,1.);o=vec4(ton(suong(e,vW)),al);}\n";
/* ---- troi */
static const char G3_TROI_V[] = "out vec2 v;void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.;v=p;gl_Position=vec4(p,1.,1.);}\n";
static const char G3_TROI_H[] = "vec3 troi(vec3 r){float h=max(r.y,0.);vec3 z=vec3(.105,.255,.62),c=vec3(.50,.68,.90);vec3 k=mix(c,z,1.-exp(-h*3.2));k=mix(mS.rgb,k,smoothstep(-.02,.16,r.y));float s=max(dot(r,N.xyz),0.);k+=mN.rgb*(.10*pow(s,8.)+.30*pow(s,90.));\n"
" vec2 u=vec2(atan(r.x,r.z)*.15915494,1.-asin(clamp(r.y,0.,1.))*.63661977);vec4 m=textureLod(tT,vec2(u.x,u.y),tl);float a=m.a*smoothstep(.015,.10,r.y);vec3 g=mix(mT.rgb*.62+.10,mN.rgb*.62+mT.rgb*.35,m.r);g+=mN.rgb*.35*pow(s,10.)*(1.-m.r);return mix(k,mix(g,mS.rgb,(1.-smoothstep(.03,.22,r.y))*.75),a);}\n";
static const char G3_TROI_F[] = "in vec2 v;out vec4 o;uniform vec3 tia[3];uniform sampler2D tT;const float tl=0.;vec3 troi(vec3 r);void main(){vec3 r=normalize(tia[0]+tia[1]*v.x+tia[2]*v.y);vec3 c=troi(r);float s=dot(r,N.xyz);c+=mN.rgb*5.*smoothstep(.99955,.99985,s);o=vec4(ton(c),1.);}\n";
