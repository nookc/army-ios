/* nv_to.h - phan GPU cua nguoi 3D: chuong trinh ve, dua luoi + tam hinh len, ve, bong. Mau trong tam hinh la mau that cua mon do (chi con dam nhat mem) ; khoi, chat lieu (nv_vl.h), anh sang do chuong trinh ve lo, tinh theo anh sang that (binh phuong mau) roi moi khai can.
 * aP.w: phan (3 bit: 0 than, 1 dau, 2 toc, 3 mu, 4 do cam) + huong soi (bat dien 6 + 6 bit, chi dinh co soi) ; aN.w = tr: >= 0 tron uv phu, < 0 long / tua (nv_soi) ; toc tr < .5: tam soi chung ; lac: toc tre theo chuyen dong ; md: -, nhin ky, lech mip, 1 / dai cua NVL_OMAU
 * 2 lenh ve moi nguoi: luot dau (kin, mot mat), luot sau (soi: hai mat, mep theo do dac). KHONG con net vien den: no lam nguoi giong do choi re, vien sang o ria (troi, nang sau lung) tach nguoi khoi nen thay cho no */
static const char G3_NV_V[] = "layout(location=0)in vec4 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aB;layout(location=3)in vec4 aU;uniform vec4 X[60];uniform vec4 lac;uniform sampler2D tBong;out vec3 vW;out vec3 vN;out vec4 vU;out vec3 vA;flat out int vP;\n"
"\n#ifdef SOI\nout vec3 vT;\n#else\nout vec3 vR;out vec3 vM;\n#endif\n"
"void main(){int m=int(aP.w),pt=m&7;vec4 p=vec4(aP.xyz*(1./256.),1.);vec3 n=aN.xyz;int a=int(aB.x+.5)*3,b=int(aB.y+.5)*3;float w=aB.z*(1./255.);vU=aU;vP=pt;\n"
"\n#ifndef SOI\n vR=p.xyz*.25;vM=n;\n#endif\n"
" if(pt==2){float k=clamp((-1.-p.y)/13.,0.,1.);k*=k;p.xyz+=lac.xyz*k*(1.+.25*sin(lac.w+p.x*.5+p.z*.4));}\n"
" vec4 r0=X[a]*w+X[b]*(1.-w),r1=X[a+1]*w+X[b+1]*(1.-w),r2=X[a+2]*w+X[b+2]*(1.-w);vec3 W=vec3(dot(r0,p),dot(r1,p),dot(r2,p)),q=normalize(vec3(dot(r0.xyz,n),dot(r1.xyz,n),dot(r2.xyz,n)));vN=q;\n"
"\n#ifdef SOI\n vec2 e=vec2(float(m>>3&63),float(m>>9&63))*(2./63.)-1.;n=vec3(e,1.-abs(e.x)-abs(e.y));if(n.z<0.)n.xy=(1.-abs(n.yx))*vec2(n.x<0.?-1.:1.,n.y<0.?-1.:1.);vT=vec3(dot(r0.xyz,n),dot(r1.xyz,n),dot(r2.xyz,n));\n#endif\n"
/* khuat sang: phan ve san trong luoi x bong mem cua cai dau to len vai, nguc, tay (dau la 1 qua cau: xuong 19) */
" float ao=aB.w*(1./255.);if(pt==0||pt==4){vec3 h=vec3(X[57].w,X[58].w,X[59].w)-W;float l=dot(h,h);ao*=1.-min(max(dot(q,h),0.)*inversesqrt(l)*.105/l,.5);}\n"
" vA=vec3(ao,aN.w,textureLod(tBong,W.xz/640.,1.).r);vW=W;gl_Position=VP*vec4(W,1.);}\n";
/* phan chung cua hai luot: troi soi vao vat bong (m = do nham), anh sang nen, khai can + suong */
#define G3_NVC "uniform vec4 md;uniform vec4 mu;\n" \
"vec3 nen(float u,float ao,vec3 c){return mix(vec3(.55,.52,.50),vec3(.69,.715,.76),u)*mix(.80,1.,vA.z)*(ao+(1.-ao)*.45*c);}\n" \
"vec3 ria(vec3 c,float r,float u,vec3 v,float s){r*=r;return(c*.70+.03)*r*r*(vec3(.36,.43,.55)*u+vec3(1.5,1.18,.72)*pow(max(dot(v,N.xyz),0.),3.)*s);}\n" \
"vec4 xong(vec3 e,float d,float al){vec3 z=max(e-.78,0.);e=sqrt(max(e-z+.24*(1.-exp(-z*4.2)),0.));e=mix(e,vec3(1.,.16,.10),mu.a*.5);return vec4(mix(e,ton(mS.rgb),1.-exp(-pow(d*mS.w,1.4))),al);}\n"
/* moi chat 2 hang (thu tu VL_*): sang lan qua ranh toi, phan xa goc, mu bong (log2) khi bong = 0, them khi bong = 1 ; van noi bao nhieu, van dam nhat bao nhieu, long to sang o ria, soi troi dat. Dua len 1 lan bang uniform: bang hang so trong chuong trinh bi vai may chep lai moi diem anh */
static const float NV_VLB[20][4] = {{.60f, .045f, 8, 2}, {0, 0, 0, .30f}, {.42f, .030f, 3.6f, 2.6f}, {.25f, 1, .16f, 0}, {.24f, .022f, 2.5f, 3}, {.60f, 1, .34f, 0}, {.30f, .014f, 2, 2}, {1, 1, .50f, 0}, {.50f, .022f, 2.5f, 2}, {.9f, 1.1f, .9f, 0},
    {.18f, .024f, 3, 2.5f}, {.60f, 1, .24f, 0}, {.10f, .042f, 4.4f, 3}, {.50f, 1, .10f, .10f}, {.20f, .075f, 3.6f, 2.8f}, {.35f, 1, .50f, .14f}, {.03f, .90f, 4.6f, 3.6f}, {.13f, 1, 0, 1}, {.30f, .080f, 8, 2.5f}, {.90f, 1, 0, .55f}};
static const char G3_NV_F[] = "in vec3 vW;in vec3 vN;in vec4 vU;in vec3 vA;flat in int vP;in vec3 vR;in vec3 vM;out vec4 o;uniform sampler2D tA;uniform mediump sampler2DArray tN;\n" G3_NVC
"uniform vec4 vl[20];\n"          /* bang chat lieu (NV_VLB) */
"vec3 troi(vec3 r,float m){float y=r.y,h=.05+.45*m;vec3 k=mix(vec3(.13,.11,.095),mix(vec3(.88,.92,.98),vec3(.34,.47,.74),clamp(y*1.3,0.,1.)),smoothstep(-h,h,y));return k+vec3(1.,.95,.86)*smoothstep(.62-.4*m,.86,.5+.5*sin(r.x*2.7+r.z*1.9+.8))*smoothstep(-.05,.5,y)*(.75-.45*m);}\n"
"void main(){vec4 t=mix(texture(tA,vU.xy,md.z),texture(tA,vU.zw,md.z),smoothstep(.30,.70,vA.y));vec3 v=vW-C.xyz;float d=length(v);v/=d;float q=t.a*10.2;int m=min(int(q),9);float b=clamp((q-float(m)-.08)*1.25,0.,1.);\n"
"\n#ifdef TCU\n if(vP==2){m=7;b=.35;}\n#endif\n"      /* toc kieu cu (chua co toa do soi): coi nhu lua */
" vec4 A=vl[m*2],B=vl[m*2+1];vec3 n=normalize(vN),g=n,c=t.rgb*t.rgb;float ao=vA.x,tb=1.;\n"
/* nhin ky: duong toi mong cua hinh (duong may, mui chi) lom nhe ; van cua chat lieu chieu tu 3 phia cua cho dung thang, doc cua van doi sang the gioi bang dao ham (dung cho moi khop xuong) */
"\n#ifndef NHE\n if(md.y>.5){bool e=vA.y<.5;vec2 u=e?vU.xy:vU.zw,x=dFdx(vU.xy),y=dFdy(vU.xy),z=dFdx(vU.zw),w=dFdy(vU.zw);if(!e){x=z;y=w;}vec2 r=1.5/vec2(textureSize(tA,0));const vec3 L=vec3(.3,.59,.11);float h=dot(t.rgb,L);\n"
"  if(m!=0)n=noi(n,vW,u,vec2(h-dot(textureGrad(tA,u+vec2(r.x,0.),x*1.5,y*1.5).rgb,L),h-dot(textureGrad(tA,u+vec2(0.,r.y),x*1.5,y*1.5).rgb,L))*(m==8?.5:.26));\n"
"  if(m>0){vec3 k=vM*vM;k*=k;k/=k.x+k.y+k.z;vec3 px=dFdx(vR),py=dFdy(vR),G=vec3(0.);vec2 a=vec2(0.);float l=float(m);\n"
"   if(k.z>.04){vec4 f=textureGrad(tN,vec3(vR.xy,l),px.xy,py.xy);G.xy+=(f.rg*2.-1.)*k.z;a+=(f.ba-.5)*k.z;}\n"
"   if(k.x>.04){vec4 f=textureGrad(tN,vec3(vR.zy,l),px.zy,py.zy);G.zy+=(f.rg*2.-1.)*k.x;a+=(f.ba-.5)*k.x;}\n"
"   if(k.y>.04){vec4 f=textureGrad(tN,vec3(vR.xz,l),px.xz,py.xz);G.xz+=(f.rg*2.-1.)*k.y;a+=(f.ba-.5)*k.y;}\n"
"   float E=dot(px,px),F=dot(px,py),H=dot(py,py),I=6.2*B.x/max(E*H-F*F,1e-14),i=dot(G,px),j=dot(G,py);n=normalize(n+(dFdx(vW)*(i*H-j*F)+dFdy(vW)*(j*E-i*F))*I);c*=1.+a.x*2.*B.y;tb=1.+a.y;}}\n#endif\n"
" float nl=dot(n,N.xyz),s=mix(1.,bong(vW+N.xyz*.10,normalize(mix(g,N.xyz,.8)),d),smoothstep(-.12,.12,dot(g,N.xyz))),u=n.y*.5+.5,nv=clamp(-dot(n,v),0.,1.),fr=1.-nv;\n"
/* sang: nang lan qua ranh toi (da: do lan xa nhat = hong len o ranh toi) + troi dat ; trong bong mau dam them chut, khong xam */
" vec3 w=A.x*(m==1?vec3(1.,.48,.30):vec3(1.)),D=smoothstep(-w,vec3(1.),vec3(nl))*s,cb=c*mix(vec3(1.),c/(max(max(c.r,c.g),c.b)+.02),.22*(1.-D.g)*(m==1?.3:1.)),am=nen(u,ao,c)*(m==1?vec3(1.20,1.10,1.05):vec3(1.)),e=cb*(D*vec3(.630,.600,.555)*mix(.60,1.,ao)+am);\n"
/* bong cua nang */
" float ex=exp2(A.z+A.w*b);bool kl=m==8;vec3 F=kl?c*1.15+.04:vec3(A.y*(.40+1.2*b));e*=kl?.22:1.;e+=F*pow(max(dot(n,normalize(N.xyz-v)),0.),ex)*(ex+8.)*.092*max(nl,0.)*s*ao*tb*vec3(1.04,1.,.93);\n"
/* soi troi dat: kim loai, da quy, mat uot, da bong */
" if(B.w>0.){float f=fr*fr;f*=f*fr;vec3 k=troi(reflect(v,n),kl?.55-.5*b:.35-.35*b);e+=k*B.w*mix(.35,1.,ao)*tb*(kl?c*(.95+.35*b)+.04*f:vec3(.05+.95*f)*(.5+.5*b));if(m==9){vec3 r=refract(v,n,.75);e+=c*(.35+.9*pow(max(dot(r,-N.xyz),0.),6.)+.5*max(r.y,0.))*(.6+.4*s);}}\n"
" e+=c*fr*fr*fr*B.z*(u*.55+D.g*.45)*ao+ria(c,fr,u,v,s)*ao;o=xong(e,d,1.);}\n";
/* luot soi: toc, long, tua */
static const char G3_NVT_F[] = "in vec3 vW;in vec3 vN;in vec4 vU;in vec3 vA;in vec3 vT;flat in int vP;out vec4 o;uniform sampler2D tA;uniform sampler2D tS;uniform mediump sampler2DArray tN;\n" G3_NVC
"void main(){vec3 n=normalize(vN),c;if(!gl_FrontFacing)n=-n;float al,se,h,tn,sx,sy,xl=0.;\n"
/* long, tua: soi tu tam van, so soi theo be rong that cua dai ; ngon va mep thua dan ; xa (tum chi con vai diem anh): bot dam nhat, khoi lam tam */
" if(vA.y<-.01){float w=-vA.y*8.,x=vU.z*32.,k=floor(x),y=vU.w;x=clamp((x-k-.02)/.96,0.,1.);vec4 g=texture(tN,vec3(x*w*.27+k*.37,y*.45+k*.61,10.));al=g.a-smoothstep(.22,1.,y)*1.02-smoothstep(.45,1.,abs(x*2.-1.))*.75+.55;c=texture(tA,vU.xy,md.z).rgb;xl=smoothstep(.10,.40,fwidth(y));c*=c*(1.+(g.b-.5)*mix(1.7,.3,xl))*mix(mix(.86,1.05,smoothstep(0.,.6,y)),.98,xl);se=g.a;tn=g.b;h=g.r*2.-1.;sx=dFdx(vU.z);sy=dFdy(vU.z);}\n"
/* toc: tam soi chung ; mau: 3 muc toi / goc / sang trong tam hinh cua nguoi */
" else{vec4 g=texture(tS,vU.xy,-.4);al=g.a;se=g.g;tn=g.r;h=g.b*2.-1.;sx=dFdx(vU.x);sy=dFdy(vU.x);float r=g.r*2.,i=r<1.?0.:1.;vec2 k=vec2(0.,md.w);vec3 a=textureLod(tA,vU.zw+k*i,0.).rgb,b=textureLod(tA,vU.zw+k*(i+1.),0.).rgb;c=mix(a,b,r-i);c*=c;}\n"
"\n#ifdef A2C\n al=clamp((al-.5)/max(fwidth(al),.0001)+.5,0.,1.);if(al<.03)discard;\n#else\n if(al<.5)discard;\n#endif\n"
" vec3 v=vW-C.xyz;float d=length(v);v/=d;vec3 g=n;\n"
" vec3 T=vT-n*dot(vT,n);float l=dot(T,T);T=l>1e-6?T*inversesqrt(l):vec3(0.,-1.,0.);\n"
/* tung soi tron: nghieng phap tuyen sang suon trai / phai cua soi (chieu ngang tang cua toa do soi) */
"\n#ifndef NHE\n if(md.y>.5){vec3 S=cross(n,T);S*=sign(sx*dot(S,dFdx(vW))+sy*dot(S,dFdy(vW)));n=normalize(n+S*h*.55);}\n#endif\n"
" float ao=mix(vA.x,.92,xl),nl=dot(n,N.xyz),s=mix(1.,bong(vW+N.xyz*.10,normalize(mix(g,N.xyz,.8)),d),smoothstep(-.25,.15,dot(g,N.xyz))),u=n.y*.5+.5,fr=1.-clamp(-dot(n,v),0.,1.),D=smoothstep(-.38,1.,nl)*s;\n"
" vec3 e=c*mix(vec3(1.),c/(max(max(c.r,c.g),c.b)+.02),.25*(1.-D))*(D*vec3(.630,.600,.555)*mix(.60,1.,ao)+nen(u,ao,c));\n"
/* hai vet sang (huong soi x huong nua duong): vet dau trang mong, vet sau mang mau toc rong hon ; vet troi: vong sang quanh dinh dau luon thay du nang o phia nao */
" float z=(se-.5)*.42;vec3 H=normalize(N.xyz-v),K=normalize(vec3(0.,1.,0.)-v*.8);vec3 T1=normalize(T-n*(.06+z)),T2=normalize(T+n*(.14-z));float a1=dot(T1,H),a2=dot(T2,H),a3=dot(T1,K);a1=max(1.-a1*a1,0.);a2=max(1.-a2*a2,0.);a3=max(1.-a3*a3,0.);float k=smoothstep(-.25,.55,nl)*s;\n"
" e+=(vec3(1.,.97,.92)*(.05+.62*c)*pow(a1,70.)*(.45+.8*tn)*k*.62+c*pow(a2,14.)*k*.40+(c*.8+.05)*pow(a3,34.)*(.45+.8*tn)*smoothstep(.1,.8,u)*.42)*ao;\n"
" e+=c*pow(max(dot(v,N.xyz),0.),4.)*(.25+.75*fr)*s*.55+ria(c,fr,u,v,s)*ao;o=xong(e,d,al);}\n";
static const char G3_NVB_V[] = "layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aB;uniform vec4 X[60];uniform mat4 B;void main(){vec4 p=vec4(aP*(1./256.),1.);int a=int(aB.x+.5)*3,b=int(aB.y+.5)*3;float w=aB.z*(1./255.);vec4 r0=X[a]*w+X[b]*(1.-w),r1=X[a+1]*w+X[b+1]*(1.-w),r2=X[a+2]*w+X[b+2]*(1.-w);vec3 W=vec3(dot(r0,p),dot(r1,p),dot(r2,p));gl_Position=B*vec4(W,1.);gl_Position.xyz=gl_Position.xyz*2.-1.;}\n";
static const char G3_NVB_F[] = "void main(){}\n";
typedef struct { int co, vay, canh, cam; GLuint vao[NV_BAC], vb[NV_BAC], ib[NV_BAC]; int nt[NV_BAC], to[NV_BAC]; GLuint tex; int tw, th; float lech; int hat; float mahat[3]; GLuint tcanh; float gcanh[5]; float hatx[16][2], hatm[16][3]; int nhat; GLuint thq; float ghq[3]; } nvgpu;     /* tex: tam hinh chung ; gcanh: x0 y1 rong cao (d) va khop */
#define NV_CHO 24
static nvgpu g3_nv[NV_CHO]; static struct { GLuint vao, vb, ib; int nt, to; } g3_nv3[NV_CHO];          /* g3_nv3: luoi rat gon (bac NV_BAC) */
static uint16_t nv_bat_dien(const float *n) { float l = 1 / (fabsf(n[0]) + fabsf(n[1]) + fabsf(n[2]) + 1e-9f), x = n[0] * l, y = n[1] * l; if (n[2] < 0) { float a = (1 - fabsf(y)) * (x < 0 ? -1 : 1), b = (1 - fabsf(x)) * (y < 0 ? -1 : 1); x = a; y = b; } return (uint16_t)((int)((x * .5f + .5f) * 63 + .5f) | (int)((y * .5f + .5f) * 63 + .5f) << 6); }
/* dinh ve o luot soi: toc co toa do tam soi (tr < .5, khi nv_toc.h da co nvt_tam_soi) hay long, tua (tr < 0) */
#ifdef NVT_CO_TAM
#define NV_LASOI(ph, tr) ((tr) < 0 || (ph) == PH_TOC && (tr) < .5f)
#else
#define NV_LASOI(ph, tr) ((tr) < 0)
#endif
/* huong soi cua tung dinh (tu goc ra ngon) = doc cua toa do doc theo dai, cong theo canh tam giac, dinh trung cho cua dai lien nhau dung chung -> muot, khong gay theo tam giac ; nen bat dien 6 + 6 bit vao v->ph */
static void nv_huong_soi(const nvluoi *L, nvdinh *v) {
    int co = 0; for (int i = 0; i < L->nv && !co; i++) co = NV_LASOI(L->v[i].ph, L->v[i].tr); if (!co) return; float (*S)[3] = (float (*)[3])calloc((size_t)L->nv, 12); if (!S) return;
    for (int i = 0; i + 2 < L->nt; i += 3) for (int e = 0; e < 3; e++) { int p = L->t[i + e], q = L->t[i + (e + 1) % 3]; const nvdt *a = L->v + p, *b = L->v + q; if (!NV_LASOI(a->ph, a->tr) || !NV_LASOI(b->ph, b->tr)) continue; int k = a->tr < 0 ? 3 : 1; float d[3], l = 1e-6f, y = b->u[k] - a->u[k]; for (int c = 0; c < 3; c++) { d[c] = b->p[c] - a->p[c]; l += d[c] * d[c]; } y /= sqrtf(l); for (int c = 0; c < 3; c++) { S[p][c] += d[c] * y; S[q][c] += d[c] * y; } }
    for (int i = 0; i < L->nv; i++) { const float *s = S[i], xuong[3] = {0, -1, 0}; if (NV_LASOI(L->v[i].ph, L->v[i].tr)) v[i].ph = (int16_t)(v[i].ph & 7 | nv_bat_dien(s[0] * s[0] + s[1] * s[1] + s[2] * s[2] > 1e-9f ? s : xuong) << 3); } free(S);
}
/* xep tam giac soi xuong cuoi day chi so (thu tu trong moi phan giu nguyen) ; tra cho bat dau */
static int nv_xep_soi(const nvdinh *v, uint16_t *t, int nt) { uint16_t *z = (uint16_t *)malloc((size_t)nt * 2 + 2); int a = 0, b = 0; if (!z) return nt; for (int i = 0; i + 2 < nt; i += 3) { const nvdinh *q = v + t[i]; if (NV_LASOI(q->ph & 7, q->n[3] / 127.0f)) { memcpy(z + b, t + i, 6); b += 3; } else { if (a != i) memmove(t + a, t + i, 6); a += 3; } } memcpy(t + a, z, (size_t)b * 2); free(z); return a; }
/* bang bam nho: dai dien cua khoa k (dinh dau tien co khoa do) */
static int nv_tim_khoa(int32_t *b, int m, const int64_t *k, int i) { uint32_t h = (uint32_t)(k[i] ^ k[i] >> 31) * 2654435761u; h ^= h >> 15; int q = (int)(h & (uint32_t)(m - 1)); while (b[q] >= 0 && k[b[q]] != k[i]) q = (q + 1) & (m - 1); if (b[q] < 0) b[q] = i; return b[q]; }
/* luoi rat gon cho nguoi xa: gom dinh cua bac 2 theo o vuong (o to theo phan). Cho cua dinh: trung binh cac dinh cung o va cung 1 be mat lien (dinh trung cho o duong noi hinh tinh la lien) -> khong ho, hai lon toc chong nhau
 * khong bi ep vao mot ; hinh: moi manh hinh, moi vung tam hinh 1 dinh rieng -> khong bi keo qua mep, vong khep kin khong bi gop */
static void nv_gom(nvtho *T) {
    const nvdinh *v = (const nvdinh *)T->gv[NV_BAC - 1].v; const uint16_t *t = (const uint16_t *)T->gv[NV_BAC - 1].t; int n = T->gv[NV_BAC - 1].nv, nt = T->gv[NV_BAC - 1].nt, m = 1; if (n < 60 || nt < 90) return; static const float O[5] = {1.9f, 3.0f, 3.2f, 2.7f, 1.7f}; while (m < n * 2) m <<= 1;
    int32_t *hinh = (int32_t *)malloc((size_t)n * 20), *mat = hinh + n, *o = mat + n, *d = o + n, *moi = d + n, *b = (int32_t *)malloc((size_t)m * 4); float (*S)[7] = (float (*)[7])calloc((size_t)n, 28), *g = (float *)malloc((size_t)n * 4); int64_t *k = (int64_t *)malloc((size_t)n * 8); nvdinh *w = (nvdinh *)malloc((size_t)n * sizeof(nvdinh)); uint16_t *x = (uint16_t *)malloc((size_t)nt * 2); int nv = 0, nx = 0;
    if (hinh && b && S && g && k && w && x) {
        /* hinh: manh hinh lien ; mat: be mat lien */ for (int l = 0; l < 2; l++) { int32_t *c = l ? mat : hinh; for (int i = 0; i < n; i++) c[i] = i; if (l) { memset(b, 255, (size_t)m * 4); for (int i = 0; i < n; i++) { k[i] = (int64_t)(uint16_t)v[i].p[0] | (int64_t)(uint16_t)v[i].p[1] << 16 | (int64_t)(uint16_t)v[i].p[2] << 32; int p = nv_tim_khoa(b, m, k, i), q = i; NV_GOC(p); NV_GOC(q); if (p != q) c[q] = p; } } for (int i = 0; i < nt; i += 3) for (int e = 1; e < 3; e++) { int p = t[i], q = t[i + e]; NV_GOC(p); NV_GOC(q); if (p != q) c[q] = p; } }
        memset(b, 255, (size_t)m * 4); for (int i = 0; i < n; i++) { int32_t *c = mat; int ph = v[i].ph & 7, p = i; NV_GOC(p); float f = 1 / (O[ph > 4 ? 4 : ph] * 256); k[i] = (int64_t)(int)floorf(v[i].p[0] * f + 100.5f) | (int64_t)(int)floorf(v[i].p[1] * f + 100.5f) << 8 | (int64_t)(int)floorf(v[i].p[2] * f + 100.5f) << 16 | (int64_t)v[i].b[0] << 24 | (int64_t)p << 32; o[i] = nv_tim_khoa(b, m, k, i); }
        memset(b, 255, (size_t)m * 4); for (int i = 0; i < n; i++) { int32_t *c = hinh; int p = i, z = v[i].n[3] > 63 ? 2 : 0; NV_GOC(p); k[i] = (int64_t)o[i] << 36 | (int64_t)p << 16 | (v[i].uv[z] >> 12) << 8 | (v[i].uv[z + 1] >> 12) << 4 | z; d[i] = nv_tim_khoa(b, m, k, i); }
        for (int i = 0; i < n; i++) { float *s = S[o[i]]; for (int e = 0; e < 3; e++) s[e] += v[i].p[e]; s[3]++; s = S[d[i]]; for (int e = 0; e < 3; e++) s[4 + e] += v[i].n[e]; g[i] = 1e9f; moi[i] = -1; }
        for (int l = 0; l < 2; l++) for (int i = 0; i < n; i++) { const float *s = S[o[i]]; float r = 0; for (int e = 0; e < 3; e++) { float q = v[i].p[e] - s[e] / s[3]; r += q * q; } if (!l) { if (r < g[d[i]]) g[d[i]] = r; continue; } if (moi[d[i]] >= 0 || r > g[d[i]]) continue;          /* dinh gan giua o nhat dai dien ca o (hinh, xuong) */
            nvdinh *z = w + nv; *z = v[i]; const float *q = S[d[i]] + 4; float dai = 127 / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + 1e-6f); for (int e = 0; e < 3; e++) { z->p[e] = (int16_t)lrintf(s[e] / s[3]); z->n[e] = (int8_t)lrintf(q[e] * dai); } moi[d[i]] = nv++; }
        for (int i = 0; i < nt; i += 3) { int A = t[i], B = t[i + 1], C = t[i + 2]; if (o[A] == o[B] || o[B] == o[C] || o[A] == o[C]) continue; x[nx++] = (uint16_t)moi[d[A]]; x[nx++] = (uint16_t)moi[d[B]]; x[nx++] = (uint16_t)moi[d[C]]; } }
    free(hinh); free(b); free(S); free(g); free(k); if (nx < 60) { free(w); free(x); return; } T->gv[NV_BAC].v = w; T->gv[NV_BAC].t = x; T->gv[NV_BAC].nv = nv; T->gv[NV_BAC].nt = nx;
}
/* luong phu, viec cuoi: nen luoi thanh dang gui GPU (24 byte / dinh), gom luoi rat gon, cat tam hinh cho vua phan da dung, thu nho san 4 tang (va nen ETC2 neu T->nen) -> luong ve chi viec dua len tung khuc */
static void nv_san(nvtho *T) {
    { int H = (T->at.y + T->at.hang + 31) & ~31; if (H < 32) H = 32; if (H < T->at.H) T->at.H = H; } float ku = 65535.0f / T->at.W, kv = 65535.0f / (T->at.H ? T->at.H : 1);
    for (int c = 0; c < NV_BAC; c++) { nvluoi *L = &T->L[c]; if (!L->nt || c < T->tu) continue; nvdinh *v = (nvdinh *)malloc((size_t)L->nv * sizeof(nvdinh)); if (!v) continue;
        for (int i = 0; i < L->nv; i++) { const nvdt *a = L->v + i; nvdinh *b = v + i; for (int q = 0; q < 3; q++) { b->p[q] = (int16_t)lrintf(nv_kep(a->p[q], -127, 127) * 256); b->n[q] = (int8_t)lrintf(nv_kep(a->n[q], -1, 1) * 127); } b->ph = a->ph; b->n[3] = (int8_t)lrintf(nv_kep(a->tr, -1, 1) * 127); b->b[0] = a->b0; b->b[1] = a->b1; b->b[2] = (uint8_t)lrintf(nv_kep(a->w, 0, 1) * 255); b->b[3] = (uint8_t)lrintf(nv_kep(a->ao, 0, 1) * 255); int o = a->tr < 0 ? 2 : NV_LASOI(a->ph, a->tr) ? 0 : 9;          /* hai so nay la toa do soi 0..1, khong phai diem anh cua tam hinh */ for (int q = 0; q < 4; q++) b->uv[q] = (uint16_t)lrintf(nv_kep(a->u[q] * (q >> 1 == o >> 1 ? 65535.0f : q & 1 ? kv : ku), 0, 65535)); }
        nv_huong_soi(L, v); T->gv[c].v = v; T->gv[c].nv = L->nv; T->gv[c].nt = L->nt; T->gv[c].t = L->t; T->gv[c].to = nv_xep_soi(v, L->t, L->nt); L->t = 0; free(L->v); L->v = 0; }
    nv_gom(T); if (T->gv[NV_BAC].nt) T->gv[NV_BAC].to = nv_xep_soi((const nvdinh *)T->gv[NV_BAC].v, (uint16_t *)T->gv[NV_BAC].t, T->gv[NV_BAC].nt); nvh_lam(&T->hinh, T->at.p, T->at.W, T->at.H, NV_MUC, T->nen); if (T->hinh.nen) T->at.p = 0;
}
/* ================================================================ dua len GPU tung khuc (moi khung mot it: 19 nguoi cung hien ra dau tran van khong khung hinh nao bi giat) */
typedef struct { GLuint vao[NV_BAC + 1], vb[NV_BAC + 1], ib[NV_BAC + 1]; int c, dang; } nvlen;          /* c: luoi ke tiep ; dang = 1: da co mon tren GPU */
static void nv_len_luoi(const nvtho *T, int c, nvlen *U) {
    int nv = T->gv[c].nv, nt = T->gv[c].nt, S = sizeof(nvdinh); if (!nt) return; glGenVertexArrays(1, &U->vao[c]); glBindVertexArray(U->vao[c]); glGenBuffers(1, &U->vb[c]); glBindBuffer(GL_ARRAY_BUFFER, U->vb[c]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)nv * S, T->gv[c].v, GL_STATIC_DRAW); glGenBuffers(1, &U->ib[c]); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, U->ib[c]); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)nt * 2, T->gv[c].t, GL_STATIC_DRAW);
    for (GLuint q = 0; q < 4; q++) glEnableVertexAttribArray(q); glVertexAttribPointer(0, 4, GL_SHORT, 0, S, (void *)0); glVertexAttribPointer(1, 4, GL_BYTE, 1, S, (void *)8); glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, 0, S, (void *)12); glVertexAttribPointer(3, 4, GL_UNSIGNED_SHORT, 1, S, (void *)16); glBindVertexArray(0);
}
/* bo phan than cua 1 cho (giu canh, hao quang) */
static void nv_bo_than(nvgpu *g) { int cho = (int)(g - g3_nv); for (int i = 0; i < NV_BAC; i++) if (g->vao[i]) { glDeleteVertexArrays(1, &g->vao[i]); glDeleteBuffers(1, &g->vb[i]); glDeleteBuffers(1, &g->ib[i]); g->vao[i] = g->vb[i] = g->ib[i] = 0; g->nt[i] = 0; } if (g3_nv3[cho].vao) { glDeleteVertexArrays(1, &g3_nv3[cho].vao); glDeleteBuffers(1, &g3_nv3[cho].vb); glDeleteBuffers(1, &g3_nv3[cho].ib); } memset(&g3_nv3[cho], 0, sizeof g3_nv3[cho]); if (g->tex) glDeleteTextures(1, &g->tex); g->tex = 0; }
static void nv_bo_gpu(nvgpu *g) { nv_bo_than(g); if (g->tcanh) glDeleteTextures(1, &g->tcanh); if (g->thq) glDeleteTextures(1, &g->thq); memset(g, 0, sizeof *g); }
static void nv_len_bo(nvlen *U) { for (int c = 0; c <= NV_BAC; c++) if (U->vao[c]) { glDeleteVertexArrays(1, &U->vao[c]); glDeleteBuffers(1, &U->vb[c]); glDeleteBuffers(1, &U->ib[c]); } memset(U, 0, sizeof *U); }
/* 1 khuc toi da khoang han byte ; 1 = du ca, da thay than cu bang than moi */
static int nv_len_buoc(int cho, nvtho *T, nvlen *U, int han) {
    if (!T->hinh.p[0] && !T->gv[NV_BAC - 1].v) nv_san(T); int con = han; U->dang = 1; while (U->c <= NV_BAC) { int c = U->c, n = T->gv[c].nv * (int)sizeof(nvdinh) + T->gv[c].nt * 2; if (n > con && con < han) return 0; nv_len_luoi(T, c, U); U->c++; con -= n; }
    if (T->hinh.p[0] && !nvh_len(&T->hinh, &con, cho ? 4 : 8)) return 0;
    nvgpu *g = &g3_nv[cho]; nv_bo_than(g); for (int c = 0; c < NV_BAC; c++) { g->vao[c] = U->vao[c]; g->vb[c] = U->vb[c]; g->ib[c] = U->ib[c]; g->nt[c] = U->vao[c] ? T->gv[c].nt : 0; g->to[c] = U->vao[c] ? T->gv[c].to : 0; } g3_nv3[cho].vao = U->vao[NV_BAC]; g3_nv3[cho].vb = U->vb[NV_BAC]; g3_nv3[cho].ib = U->ib[NV_BAC]; g3_nv3[cho].nt = U->vao[NV_BAC] ? T->gv[NV_BAC].nt : 0; g3_nv3[cho].to = U->vao[NV_BAC] ? T->gv[NV_BAC].to : 0;
    g->tex = T->hinh.tex; T->hinh.tex = 0; g->tw = T->hinh.w; g->th = T->hinh.h; g->lech = T->D.lech; g->vay = T->vay; g->cam = T->cam; g->hat = T->hat; memcpy(g->mahat, T->mahat, 12); g->co = 1; memset(U, 0, sizeof *U);
#if defined(__linux__) && !defined(__ANDROID__)
    if (getenv("J2N_G3LOG")) fprintf(stderr, "[nv] cho %d: %d + %d + %d + %d tam giac, hinh %d x %d%s, %.0f diem / d\n", cho, g->nt[0] / 3, g->nt[1] / 3, g->nt[2] / 3, g3_nv3[cho].nt / 3, g->tw, g->th, T->hinh.nen ? " etc2" : "", T->K);
#endif
    return 1;
}
static void nv_len_gpu(int cho, nvtho *T) { nvlen U; memset(&U, 0, sizeof U); nv_bo_gpu(&g3_nv[cho]); while (!nv_len_buoc(cho, T, &U, 1 << 30)) {} }          /* cong cu cc/: dua len 1 lan */
#ifndef NVT_CO_TAM
static uint8_t *nvt_tam_soi(int *w, int *h) { *w = *h = 4; uint8_t *p = (uint8_t *)malloc(64); if (p) memset(p, 128, 64); return p; }          /* nv_toc.h chua co tam soi */
#endif
/* tam soi toc: tung tang thu nho nang do dac len sao cho phan con thay (>= .5) van bang tang 0: toc o xa khong bi mong, trui di */
static GLuint nv_len_soi(void) {
    int w = 0, h = 0, m = 1; uint8_t *p = nvt_tam_soi(&w, &h); GLuint g; if (!p) return 0; while ((w >> m) > 3 && (h >> m) > 3) m++; float co = 0; for (int i = 0; i < w * h; i++) co += p[i * 4 + 3] > 127; co /= (float)(w * h); glGenTextures(1, &g); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, g); glTexStorage2D(GL_TEXTURE_2D, m, GL_RGBA8, w, h); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); uint8_t *a = p, *b = 0;
    for (int l = 0; l < m; l++) { int W = w >> l, H = h >> l; glTexSubImage2D(GL_TEXTURE_2D, l, 0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, a); if (l + 1 == m || !(b = (uint8_t *)malloc((size_t)(W / 2) * (H / 2) * 4 + 4))) break; nvh_nho(a, W, H, b); free(a); a = b; int n = (W / 2) * (H / 2), hs[256] = {0}, t = 255, s = 0; for (int i = 0; i < n; i++) hs[a[i * 4 + 3]]++; while (t > 1 && s + hs[t] < co * n) s += hs[t--]; float k = nv_kep(127.5f / t, .7f, 2.2f); for (int i = 0; i < n; i++) { float v = a[i * 4 + 3] * k; a[i * 4 + 3] = (uint8_t)(v > 255 ? 255 : v); } } free(a);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, m - 1); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, m > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4); return g;
}
static GLuint nv_len_van(void) {          /* tam van cua cac chat lieu */
    uint8_t *p = nvl_tam(); GLuint g; if (!p) return 0; int m = 1; while (NVL_C >> m) m++; glGenTextures(1, &g); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, g); glTexStorage3D(GL_TEXTURE_2D_ARRAY, m, GL_RGBA8, NVL_C, NVL_C, VL_LOP); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, 0, NVL_C, NVL_C, VL_LOP, GL_RGBA, GL_UNSIGNED_BYTE, p); free(p); glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT); glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4); return g;
}
static g3ct nv_ctsoi; static GLuint nv_tvan, nv_tsoi;          /* chuong trinh luot soi ; hai tam chung */
static void nv_to_het(void) { if (nv_tvan) glDeleteTextures(1, &nv_tvan); if (nv_tsoi) glDeleteTextures(1, &nv_tsoi); if (nv_ctsoi.id) glDeleteProgram(nv_ctsoi.id); nv_tvan = nv_tsoi = 0; memset(&nv_ctsoi, 0, sizeof nv_ctsoi); }          /* tra 2 tam chung va chuong trinh luot soi (g3_don_het) */
static int nv_dung_ct(void) {          /* ten moi (nguoi2): chuong trinh "nguoi" cu co the nam san trong goi do hoa thi khong hop voi ma chat lieu nua */
    static char vs[sizeof G3_NV_V + 32]; snprintf(vs, sizeof vs, "#define SOI 1\n%s", G3_NV_V); const char *cu =
#ifdef NVT_CO_TAM
        "";
#else
        "#define TCU 1\n";
#endif
    const char *f[] = {G3_CHUNG_F, cu, G3_NV_F}, *t[] = {G3_CHUNG_F, G3_NVT_F}, *b[] = {G3_NVB_F}; const char *u[] = {"X", "md", "lac", "mu", "vl", 0}, *ub[] = {"X", "B", 0}; if (!g3_tao(CT_NGUOI, "nguois2", vs, t, 2, u)) return 0; nv_ctsoi = g3_ct[CT_NGUOI];
    nv_tvan = nv_len_van(); nv_tsoi = nv_len_soi(); if (!g3_tao(CT_NGUOI, "nguoi2", G3_NV_V, f, 3, u)) return 0; glUseProgram(g3_ct[CT_NGUOI].id); glUniform4fv(g3_ct[CT_NGUOI].u[4], 20, NV_VLB[0]); return g3_tao(CT_BNG, "bongnguoi", G3_NVB_V, b, 1, ub);
}
/* ---- ve 1 nguoi: X = 20 xuong x 3 hang (the gioi) da gom doi don vi. luot: 0 phan kin, 1 phan soi, -1 ca hai (bong) */
static void nv_lenh(const nvgpu *g, int i, int luot) { int ho = i >= NV_BAC, c = (int)(g - g3_nv), n = ho ? g3_nv3[c].nt : g->nt[i], o = ho ? g3_nv3[c].to : g->to[i], a = luot == 1 ? o : 0, b = luot == 0 ? o : n; if (b <= a) return; glBindVertexArray(ho ? g3_nv3[c].vao : g->vao[i]); glDrawElements(GL_TRIANGLES, b - a, GL_UNSIGNED_SHORT, (void *)((size_t)a * 2)); G.dem[0]++; G.dem[1] += (b - a) / 3; }
/* bac muon ve khong co (may yeu khong dung bac 0, nguoi qua it dinh khong co bac cuoi): lay bac gan nhat co that */
static int nv_bac_co(const nvgpu *g, int b) { int c = (int)(g - g3_nv); if (b >= NV_BAC) { if (g3_nv3[c].nt) return NV_BAC; b = NV_BAC - 1; } for (int i = b; i < NV_BAC; i++) if (g->nt[i]) return i; for (int i = b - 1; i >= 0; i--) if (g->nt[i]) return i; return -1; }
static int nv_co_soi(const nvgpu *g, int b) { int c = (int)(g - g3_nv); b = nv_bac_co(g, b); return b >= NV_BAC ? g3_nv3[c].nt > g3_nv3[c].to : b >= 0 && g->nt[b] > g->to[b]; }
/* bac: 0 gan (min nhat), 1 vua, 2 xa, 3 rat xa ; soi = 1: luot soi (toc, long: hai mat, mep theo do dac) ; ky = 1: nhin gan */
static void nv_ve(const nvgpu *g, const float *X, const float *lac, const float *mu, int bac, int soi, int ky) {
    const g3ct *c = soi ? &nv_ctsoi : &g3_ct[CT_NGUOI]; if ((bac = nv_bac_co(g, bac)) < 0) return; glUseProgram(c->id); glUniform4fv(c->u[0], 60, X); float md[4] = {0, (float)ky, ky ? -.7f : -.5f, (float)NVL_OMAU / (g->th > 0 ? g->th : 1)}; glUniform4fv(c->u[1], 1, md); glUniform4fv(c->u[2], 1, lac); glUniform4fv(c->u[3], 1, mu); g3_gan(3, GL_TEXTURE_2D, g->tex); g3_gan(4, GL_TEXTURE_2D_ARRAY, nv_tvan);
    if (soi) { g3_gan(5, GL_TEXTURE_2D, nv_tsoi); glDisable(GL_CULL_FACE); if (G.a2c) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE); } nv_lenh(g, bac, soi); if (soi) { glEnable(GL_CULL_FACE); if (G.a2c) glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE); } glBindVertexArray(0);
}
/* bong do cua nguoi: minh luoi vua, nguoi khac (bac 2) luoi rat gon - tren ban do bong 1,5 cm / diem nhin nhu nhau */
static void nv_ve_bong(const nvgpu *g, const float *X, const float *S, int bac) { const g3ct *c = &g3_ct[CT_BNG]; if ((bac = nv_bac_co(g, bac > 1 ? NV_BAC : bac)) < 0) return; glUseProgram(c->id); glUniform4fv(c->u[0], 60, X); glUniformMatrix4fv(c->u[1], 1, 0, S); nv_lenh(g, bac, -1); glBindVertexArray(0); }
