/* nv_cvl.h - chat lieu va anh sang cua canh (GLSL, chen vao nv_canh.h) */
/* than dac. md: do trong, 1 = cat theo do trong hinh (bac xa), giay, do bi ban ; lo: vong tam ngam ; cl: xem cnh_chat ; tA hinh mau ; tN hinh go: doc / 1,6 , khuat, cach mep ngoai.
 * vB: xa goc 0..1, do mong, so rieng cua manh, khuat ; vG: do manh hinh go, do tron nhan. Chat lieu doan tung diem anh: vang kim theo mau ; long (co soi) thi vet sang mem chay doc than long ; mat tron day = da quy, pha le ; mat tron mong = vay mang cho nang xuyen qua.
 * May yeu (NHE): khung tiep tuyen lay thang tu phap tuyen (canh dung thang nen truc u ~ ngang, truc v ~ dung), bo vet sang doc long, dom sang chi con mot luy thua ; van giu du khuat, dam goc, sang dau long, vien */
static const char G3_CA_F[] = "in vec3 vW;in vec3 vN;in vec2 vU;in vec4 vB;in vec2 vG;out vec4 o;uniform sampler2D tA;uniform sampler2D tN;uniform vec4 md;uniform vec4 lo;uniform vec4 cl;\n"
"void main(){float mk=smoothstep(0.,1.,(distance(gl_FragCoord.xy,lo.xy)-lo.w)*lo.z);if(md.x>1.5){if(mk<.5)discard;o=vec4(1.);return;}vec4 t=texture(tA,vU,-.7);float al=md.x*mix(.20,1.,mk);if(md.y>.5){al=clamp((t.a-.5)/max(fwidth(t.a),.001)+.5,0.,1.);if(al<.05)discard;}\n"
" vec4 g=texture(tN,vU*vec2(.5,1.));vec3 c=t.rgb,v=vW-C.xyz;float d=length(v);v/=d;vec3 n=normalize(vN);vec2 s=(g.rg-.50196)*3.2*vG.x;float h=dot(c,vec3(.3,.59,.11)),mx=max(c.r,max(c.g,c.b))+.02,sa=1.-min(c.r,min(c.g,c.b))/mx,kv=c.g/mx;vec3 cs=c/mx;\n"
"\n#ifdef NHE\n s.x*=dFdx(vU.x)<0.?-1.:1.;vec3 m=normalize(n+vec3(n.z*s.x,s.y,-n.x*s.x));\n#else\n"
" vec3 sx=dFdx(vW),sy=dFdy(vW),r1=cross(sy,n),r2=cross(n,sx),T,B;vec2 ux=dFdx(vU),uy=dFdy(vU),y=(vU-cl.yz)*vec2(cl.w,1.);float dt=dot(sx,r1),sg=dt<0.?-1.:1.;T=(r1*ux.x+r2*uy.x)*sg;B=(r1*ux.y+r2*uy.y)*sg;T*=inversesqrt(max(dot(T,T),1e-24));B*=inversesqrt(max(dot(B,B),1e-24));\n"
" vec3 m=normalize(normalize(abs(dt)*n-sg*(dFdx(h)*r1+dFdy(h)*r2)*(.0045*vG.x))+T*s.x-B*s.y);\n#endif\n"
" float gn=dot(n,N.xyz),nl=dot(m,N.xyz),sh=bong(vW,gn>0.?n:-n,d),ao=mix(1.,g.b,vG.x)*vB.w,b=smoothstep(.44,.82,h),u=m.y*.5+.5,vi=clamp(2.-2.*g.a,0.,1.),xa=smoothstep(.02,.75,vB.x),A=ao*ao,cap=smoothstep(.01,.14,cl.x);vec3 K_=normalize(N.xyz*.5-v+vec3(0.,.25,0.));float ky=dot(m,K_);\n"
/* vang kim: vang am, it xanh lam */
" float kl=smoothstep(.46,.62,kv)*smoothstep(1.,.88,kv)*smoothstep(.72,.45,c.b/mx)*smoothstep(.24,.44,c.r)*step(c.g,c.r);\n"
/* than: goc canh va chan long lop duoi toi, dam mau ; dau long sang ; nang */
" vec3 e=(mix(vec3(.80,.77,.86),vec3(1.02,1.04,1.10),u)+.85*(ky-.80))*mix(.30,1.,A)*mix(.66,1.12,xa)+vec3(.36,.31,.21)*smoothstep(-.12,.92,nl)*sh*(.25+.75*A);\n"
" vec3 q=c*mix(cs,vec3(1.),mix(.42,1.,A)*mix(.72,1.,xa))*mix(e,max(e*1.06,vec3(.84,.83,.88)),b);\n"
/* nang xuyen cho mong ; dau long phat sang tu trong, canh cap cao (nhieu quang) ro hon */
" q+=c*cs*vec3(1.,.93,.80)*vB.y*max(-gn,0.)*sh*.55+cs*sa*sqrt(mx)*(.05+mix(.12,.30,cap)*xa*vB.y)*A;\n"
"\n#ifdef NHE\n float k4=ky*ky;k4*=k4;q=mix(q,q*mix(cs*.92,vec3(1.38,1.28,1.10),smoothstep(.35,.75,u)),kl*.8);q+=(c+.05)*k4*k4*k4*.24*A;\n#else\n"
/* long: vet sang mem doc than long, moi long bat sang mot luc khac nhau ; vang kim soi troi / dat ; da quy, pha le: dom sang gon */
" vec3 S=normalize(T*y.x+B*y.y+n*.001);float da=dot(mix(n,m,.5)-K_,cross(S,n)),th=dot(S,K_)+(vB.z-.5)*.36;q+=(c*1.1+.06)*exp2(-da*da*60.-th*th*7.)*(1.-kl)*.60*A;\n"
" q=mix(q,q*mix(cs*.92,vec3(1.38,1.28,1.10),smoothstep(-.25,.45,reflect(v,m).y)),kl*.8);q+=mix(c,vec3(1.),.35)*pow(max(dot(m,normalize(N.xyz-v)),0.),50.)*sh*A*mix(.20,.9,max(kl,vG.y*(1.-vB.y)));\n#endif\n"
/* mang mong (canh buom, tien, doi): sang loc qua mang, anh ngu sac rat nhe khi nhin cheo */
"\n#ifndef NHE\n {float mg=smoothstep(.93,.99,vB.y)*vG.x,fr=1.-abs(dot(m,v));q+=mg*c*(c*(.10+.34*max(-nl,0.)*sh)+.50*fr*fr*(.5+.5*cos(6.2832*(vec3(0.,.33,.67)+fr*1.3+h*.5))));}\n#endif\n"
/* mat nghieng va mep ngoai bat sang nhe: tach canh khoi co, troi */
" float r=1.-abs(dot(m,v));q+=(c*.8+.05)*(r*r*.6+vi*vi*.35)*(.3+.5*u)*mix(.5,1.,A);\n"
/* song sang cham tu goc ra dau canh */
" float f_=fract(vB.x*.9-md.z*.21+vB.z*.05),w=smoothstep(0.,.07,f_)*smoothstep(.28,.07,f_)*smoothstep(.12,.70,length(s)+b*.35+vi*.3);q+=(c*.8+cs*sa*.2)*w*mix(.20,.52,cap);\n"
" float mq=max(q.r,max(q.g,q.b)),z=max(mq-.80,0.);q*=(min(mq,.80)+.20*z/(z+.17))/max(mq,.001);q=mix(q,vec3(1.,.16,.10),md.w*.5);if(d>12.)q=mix(q,ton(mS.rgb),1.-exp(-pow(d*mS.w,1.4)));o=vec4(q*(md.y>.5?1.:al),al);}\n";
/* phan sang mem (quang, tia, set, hat ve kem): nhin nghieng thi nhat dan nen khong bao gio thanh to giay */
static const char G3_CAS_F[] = "in vec3 vW;in vec3 vN;in vec2 vU;in vec4 vB;in vec2 vG;out vec4 o;uniform sampler2D tA;uniform sampler2D tN;uniform vec4 md;uniform vec4 lo;uniform vec4 cl;\n"
/* quang chay cham nhu lua: hinh lay lech di mot chut theo gio */
"void main(){\n#ifdef NHE\n vec4 t=texture(tN,vU*vec2(.5,1.)+vec2(.5,0.));\n#else\n vec2 y=vU+vec2(sin(vU.y*37.+md.z*1.9),cos(vU.x*31.-md.z*1.5+vU.y*9.))*.0020;vec4 t=texture(tN,y*vec2(.5,1.)+vec2(.5,0.)),s=texture(tA,y,-.7);float w0=smoothstep(.30,.62,s.a)*(1.-smoothstep(0.,.06,texture(tN,y*vec2(.5,1.),2.2).a))*smoothstep(.25,.55,max(s.r,max(s.g,s.b))-md.y);t=mix(t,vec4(s.rgb*s.a,s.a),w0);\n#endif\n"
" if(t.a<.006)discard;vec3 v=vW-C.xyz;float d=length(v),n=abs(dot(normalize(vN),v/d)),a=md.x*vB.w*smoothstep(.04,.40,n)*mix(.12,1.,smoothstep(0.,1.,(distance(gl_FragCoord.xy,lo.xy)-lo.w)*lo.z)),b=max(t.r,max(t.g,t.b));\n"
/* hat lap lanh nhap nhay, tia set chop lien hoi, quang tho nhe ; song sang tu long chay tiep ra quang */
" float r=vU.x*19.+3.*sin(vU.y*13.+vU.x*7.),l=.93+.07*sin(md.z*2.7+r),f_=fract(vB.x*.9-md.z*.21);l*=mix(1.,1.04+.14*sin(md.z*23.+r)+.12*sin(md.z*37.1-r*1.7+vU.y*11.),smoothstep(.70,.95,b))*(1.+.30*smoothstep(0.,.10,f_)*smoothstep(.40,.10,f_));\n"
" float w=smoothstep(.72,.97,min(t.r,min(t.g,t.b)));vec3 c=t.rgb*l*(1.06+.30*w);if(d>12.)c=mix(c,ton(mS.rgb)*t.a,1.-exp(-pow(d*mS.w,1.4)));o=vec4(c*a,t.a*a*mix(.72,.97,smoothstep(.45,.85,t.a))*(1.-.7*w));}\n";
/* luong phu, sau khi dung xong luoi va hinh: xem hinh de biet chat lieu, ghi san vao cho con trong cua dinh va hinh go nen chuong trinh ve khong phai doc them hinh nao.
 *   hinh go kenh a: cach mep NGOAI cua than (1 = sau trong than, .5 = ngay mep) ; dinh p[3]: 1 = mat tron nhan (da quy, pha le, vay mang), 0 = long co soi ; b[0] cua vat giua lung: coi nhu giua canh ; c[3] (mong): dau long tu do mong hon goc long
 *   cl: x quang ve quanh canh nhieu hay it (canh cap cao .1 tro len) ; y z: cho goc canh trong hinh (u v) ; w: rong / cao cua hinh */
static void cnh_chat(nvcanh *g) {
    int w = g->gW / 2, h = g->gH, n = w * h; if (!g->q || w < 8 || h < 8) return; float *xa = (float *)malloc((size_t)n * 20), *v = xa + n, *r = v + n, *t = r + n, *m = t + n; uint8_t *mk = (uint8_t *)malloc((size_t)n); if (!xa || !mk) { free(xa); free(mk); return; } const float k = g->g[2] > 1 ? w / g->g[2] : 4; double qs = 0, dt = 0; int st = (int)(.5f * k + .5f); if (st < 1) st = 1;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int p = j * w + i, X = i * g->W / w + g->W / (2 * w), Y = j * g->H / h + g->H / (2 * h); const uint8_t *a = g->go + ((size_t)j * g->gW + i) * 4, *q = a + (size_t)w * 4, *c = g->q + ((size_t)(Y < g->H ? Y : g->H - 1) * g->W + (X < g->W ? X : g->W - 1)) * 4; int mx = c[0] > c[1] ? c[0] : c[1]; if (c[2] > mx) mx = c[2]; mk[p] = a[3] > 127 ? 2 : 0; v[p] = (c[0] * .3f + c[1] * .59f + c[2] * .11f + mx) * (.5f / 255); if (mk[p]) dt++; else { int l = q[0] > q[1] ? q[0] : q[1]; if (q[2] > l) l = q[2]; qs += l * (1 / 255.0f); } }
    cnh_xa(mk, 2, xa, w, h, k); if (dt < 1) dt = 1; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int p = j * w + i; r[p] = 0; m[p] = mk[p] != 0; if (!mk[p] || j < st || i < st || j >= h - st || i >= w - st) continue; float a = 0; int c = 0; for (int e = 0; e < 4; e++) { int q = p + (e < 2 ? e ? st : -st : e == 2 ? st * w : -st * w); if (mk[q]) { a += v[q]; c++; } } r[p] = c ? nv_kep(fabsf(v[p] - a / c) / (v[p] + .10f), 0, .16f) : .16f; }
    nv_mo1(r, r, t, w, h, 1.6f * k); nv_mo1(m, m, t, w, h, 1.6f * k); for (int i = 0; i < n; i++) r[i] = 1 - nv_em(.026f, .062f, r[i] / (m[i] + .02f));
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { uint8_t *a = g->go + ((size_t)j * g->gW + i) * 4; if (a[3]) a[3] = (uint8_t)(128 + 127 * nv_em(0, 2.4f, xa[j * w + i])); }
    for (int i = 0; i < g->nv; i++) { cndinh *d = g->v + i; int x = (int)(d->uv[0] * (float)w / 65536), y = (int)(d->uv[1] * (float)h / 65536); d->p[3] = (int16_t)(1000 * r[y * w + x]); if (d->c[0] > 2) d->b[0] = 150; if (i < g->nv && d->b[1] > 40) { int a = d->c[3] + d->b[1] / 3; d->c[3] = (uint8_t)(a > 255 ? 255 : a); } }
    g->cl[0] = nv_kep((float)(qs / dt), 0, 4); g->cl[1] = -g->g[0] / g->g[2]; g->cl[2] = (g->g[1] - .5f * (g->goc[0][1] + g->goc[1][1])) / g->g[3]; g->cl[3] = g->g[2] / g->g[3]; free(xa); free(mk);
}
