/* nv_clve.h - tang 3 cua canh long that (nv_clt.h): tam hinh long dung bang phep tinh, chuong trinh ve, dua len GPU, ve dac / nhin xuyen / bong. Chen vao nv_canh.h.
 * Tam hinh 512 x 512 dung 1 lan luc mo tran, chung cho moi nguoi (1,4 MB ke ca tang thu nho): cot 0 long bay nhon, cot 1 long canh dau tron (128 x 512), con lai 4 o 128 x 256: long phu, long to, phien bang, long phu kieu 2.
 *   R soi long (.625 = giu nguyen mau) ; G cach mep 0..1 (nhuom mau vien) ; B do doc cua soi (.5 = phang) ; A phu (.5 = dung mep, doc thoai 6 diem de phong to van net) */
#define CLT_CO 512
#define CLT_TANG 6
#define CLT_LE .90f          /* long rong nhat chiem .90 o hinh: chua le cho tang thu nho khoi lan sang o ben */
static const short CLT_O[6][4] = {{0, 0, 128, 512}, {128, 0, 128, 512}, {256, 0, 128, 256}, {384, 0, 128, 256}, {256, 256, 128, 256}, {384, 256, 128, 256}};
/* cg: cuong ro hay mo (long phu, long to: gan nhu khong thay cuong, khong thi giong la cay) ; k: soi xien (soi di ra mep thi cung di len dau bao nhieu) ; f: so soi doc long ; td, mu: tu dau bat dau thon, 1 = nhon .. 0 = tron ; g0: het cuong tran ; tr, ph: be rong la trai / phai ; ranh, sau: so khe moi ben, sau toi dau ; xo: mep so ; mem: mep mem (long to) */
static const struct { float k, f, td, mu, g0, tr, ph; int ranh; float sau, xo, mem, cg; } CLT_KIEU[6] = {
    {.115f, 118, .50f, 1, .13f, .84f, 1, 5, .42f, .045f, 0, 1}, {.120f, 112, .74f, .25f, .12f, .92f, 1, 4, .45f, .040f, 0, .9f}, {.270f, 82, .46f, .10f, .20f, 1, .97f, 3, .55f, .075f, .22f, .42f}, {.330f, 60, .30f, .05f, .10f, 1, 1, 7, .25f, .17f, .75f, .15f}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {.250f, 78, .52f, .22f, .20f, .96f, 1, 4, .45f, .070f, .18f, .5f}};
static inline float clt_bam(int x) { uint32_t h = (uint32_t)x * 0x9E3779B1u; h ^= h >> 15; h *= 0x85EBCA77u; h ^= h >> 13; return (float)(h & 0xffff) * (1 / 65535.0f); }
static inline float clt_on(float x, int hat) { int i = (int)floorf(x); float f = x - i, a = clt_bam(i * 7 + hat * 1009), b = clt_bam(i * 7 + 7 + hat * 1009); f = f * f * (3 - 2 * f); return a + (b - a) * f; }          /* on 1 chieu 0..1 */
/* nua be rong (0..1) cua long theo v ; d: do doc */
static float clt_rong(int l, float v) { float g0 = CLT_KIEU[l].g0, td = CLT_KIEU[l].td, w = .075f + .925f * nv_em(.02f, g0 * 1.9f, v); if (v > td) { float x = (v - td) / (1 - td), m = CLT_KIEU[l].mu, tron = sqrtf(nv_kep(1 - x * x, 0, 1)), nhon = powf(nv_kep(1 - x, 0, 1), .78f) * (1 + .62f * x); w *= tron + (nhon - tron) * m; } return w; }
static void clt_1o(uint8_t *o, int l, int hat) {          /* ve 1 o hinh */
    const int X0 = CLT_O[l][0], Y0 = CLT_O[l][1], W = CLT_O[l][2], H = CLT_O[l][3]; const float hw = W * .5f * CLT_LE, k = CLT_KIEU[l].k, f = CLT_KIEU[l].f, xo = CLT_KIEU[l].xo, mem = CLT_KIEU[l].mem, ro = CLT_KIEU[l].cg;
    float kh[2][8][3]; for (int e = 0; e < 2; e++) for (int i = 0; i < CLT_KIEU[l].ranh; i++) { float a = clt_bam(hat * 31 + e * 97 + i * 13), b = clt_bam(hat * 37 + e * 89 + i * 17); kh[e][i][0] = .20f + (.72f) * (i + .15f + .7f * a) / CLT_KIEU[l].ranh; kh[e][i][1] = CLT_KIEU[l].sau + (.92f - CLT_KIEU[l].sau) * b; kh[e][i][2] = (.6f + 1.1f * clt_bam(hat * 41 + e * 83 + i * 19)) * (mem > .5f ? 2.2f : 1); }
    for (int y = 0; y < H; y++) { float v = (y + .5f) / H, w0 = clt_rong(l, v), dw = (clt_rong(l, v + .004f) - clt_rong(l, v - .004f)) * 125 * hw / H, ws = (.050f * (1 - v) + .012f) * (.55f + .45f * ro), cg = nv_em(.99f, .90f, v) * ro;
        for (int x = 0; x < W; x++) { float u = (x + .5f - W * .5f) / hw, a = fabsf(u); int e = u > 0; uint8_t *q = o + ((size_t)(Y0 + y) * CLT_CO + X0 + x) * 4; float ben = e ? CLT_KIEU[l].ph : CLT_KIEU[l].tr, w = w0 * ben, r = w > .02f ? a / w : 9, v0 = v - k * (a + .45f * a * a) * (.35f + .65f * ben);          /* v0: goc cua soi long tren song: moi soi 1 gia tri, cong dan len phia dau */
            float s1 = v0 * f, n1 = clt_on(v0 * f * .5f, hat + e * 5), n2 = clt_on(v0 * 23, hat + e * 5 + 1), n3 = clt_on(v0 * 8.5f, hat + e * 5 + 2), W1 = w * (1 - xo * (.75f * n1 + .55f * n2)), d = (W1 - a) * hw / sqrtf(1 + dw * dw);
            /* khe tach giua hai chum soi: hep o trong, mo dan ra mep */ float ho = 0; for (int i = 0; i < CLT_KIEU[l].ranh; i++) { float us = kh[e][i][1], t = (r - us) / (1.02f - us); if (t <= 0) continue; float g = kh[e][i][2] * (.4f + 4.2f * t * t) , c = fabsf(v0 - kh[e][i][0] - .004f * (clt_on(r * 7, hat + i) - .5f)) * H * .93f - g; if (c < d) d = c; if (c < 9) ho = fmaxf(ho, (1 - c / 9) * nv_em(0, .3f, t)); }
            if (a < ws + .02f && v < .97f) { float c = (ws + .012f - a) * hw; if (c > d) d = c; }          /* cuong long luon lien */
            float mm = mem > 0 ? .5f + d / (6 + 16 * mem) - mem * .30f * (clt_on(s1 * 1.7f + u * 3, hat + 9) - .3f) * nv_em(.55f, 1, r) : .5f + d / 6;
            float s = s1 + .35f * n2, p = s - floorf(s), rg = cosf(6.2832f * p), dc = sinf(6.2832f * p), bien = nv_em(.02f, .16f, a - ws * ro) * (1 - .35f * v);
            float R = .625f + bien * ((.030f + .032f * ro) * rg + (.055f + .030f * ro) * (clt_bam((int)floorf(s) * 5 + e + hat * 3) - .5f) + .165f * (n2 - .5f) + .120f * (n3 - .5f)) - .13f * ho - .045f * r * r;          /* tung soi, tung chum soi dam nhat khac nhau: thu nho lai van con van long, khong tron lang nhu nhua */
            float sm = nv_em(ws + .022f, ws - .004f, a) * cg, ke = nv_em(ws + .12f, ws + .02f, a) * cg; R *= 1 - .20f * ke * (1 - sm); { float z = u / (ws + .02f) + .25f; R += (.80f - .16f * z * z - R) * sm; } R *= .88f + .12f * nv_em(0, .25f, v);
            q[0] = (uint8_t)(255 * nv_kep(R, 0, 1) + .5f); q[1] = (uint8_t)(255 * nv_kep(d / (hw * .36f), 0, 1) + .5f); q[2] = (uint8_t)(255 * nv_kep(.5f + .5f * dc * bien * (1 - sm), 0, 1) + .5f); q[3] = (uint8_t)(255 * nv_kep(mm, 0, 1) + .5f); } }
}
/* phien bang / ngoc / kim loai: tinh the nhon hai dau, song lech, 3 mat phang cat bong */
static void clt_da(uint8_t *o, int l, int hat) {
    const int X0 = CLT_O[l][0], Y0 = CLT_O[l][1], W = CLT_O[l][2], H = CLT_O[l][3]; const float hw = W * .5f * CLT_LE; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = (y + .5f) / H, u = (x + .5f - W * .5f) / hw, a = fabsf(u), wt = nv_kep(v < .16f ? .30f + v / .16f * .70f : v < .55f ? 1 : (1 - v) / .45f, 0, 1), wp = nv_kep(v < .24f ? .22f + v / .24f * .70f : v < .66f ? .92f : .92f * (1 - v) / .34f, 0, 1), w = u < 0 ? wt : wp, d = (w - a) * hw * .92f, sg = .10f * (1 - v) - .06f, t = u - sg; uint8_t *q = o + ((size_t)(Y0 + y) * CLT_CO + X0 + x) * 4;
        int m = t < 0 ? 0 : 1; float vat = (w - a) * hw < 9 + 5 * m ? 1 : 0, dc = m ? .55f : -.55f, R = m ? .555f : .665f; if (vat > 0) { dc = m ? .95f : -.95f; R = m ? .50f : .76f; } if (v > .72f + .1f * u) { dc *= .55f; R += .05f; } R += .10f * (clt_on(v * 9 + u * 3.1f, hat) - .5f) + .07f * (clt_on(v * 21 - u * 5.3f, hat + 1) - .5f); if (fabsf(t) * hw < 1.6f && v < .93f) R = .86f; q[0] = (uint8_t)(255 * nv_kep(R, 0, 1) + .5f); q[1] = (uint8_t)(255 * nv_kep(d / (hw * .36f), 0, 1) + .5f); q[2] = (uint8_t)(255 * nv_kep(.5f + .5f * dc, 0, 1) + .5f); q[3] = (uint8_t)(255 * nv_kep(.5f + d / 6, 0, 1) + .5f); }
}
/* ca tam + cac tang thu nho. Moi tang tu can lai do phu de phan long con lai (A > .5) van bang tang 0: dung xa long khong gay di */
static uint8_t *clt_tam(size_t *vt) {
    size_t n = 0; for (int i = 0; i < CLT_TANG; i++) { vt[i] = n; n += (size_t)(CLT_CO >> i) * (CLT_CO >> i) * 4; } uint8_t *o = (uint8_t *)calloc(n, 1); if (!o) return 0; for (int l = 0; l < 6; l++) if (l == 4) clt_da(o, l, 5); else clt_1o(o, l, l * 3 + 1);
    float goc[6]; for (int i = 0; i < CLT_TANG; i++) { int w = CLT_CO >> i; uint8_t *q = o + vt[i]; if (i) { const uint8_t *p = o + vt[i - 1]; int w2 = w * 2; for (int y = 0; y < w; y++) for (int x = 0; x < w; x++) { const uint8_t *a = p + ((size_t)y * 2 * w2 + x * 2) * 4, *b = a + w2 * 4; for (int e = 0; e < 4; e++) q[((size_t)y * w + x) * 4 + e] = (uint8_t)((a[e] + a[e + 4] + b[e] + b[e + 4] + 2) >> 2); } }
        for (int l = 0; l < 6; l++) { int x0 = CLT_O[l][0] >> i, y0 = CLT_O[l][1] >> i, W = CLT_O[l][2] >> i, H = CLT_O[l][3] >> i, dem[256] = {0}, c = 0, t = 255; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) dem[q[((size_t)(y0 + y) * w + x0 + x) * 4 + 3]]++; if (!i) { for (int e = 128; e < 256; e++) c += dem[e]; goc[l] = (float)c / (W * H); continue; } int can = (int)(goc[l] * W * H + .5f); while (t > 40 && c < can) c += dem[t--]; if (t > 200) t = 200; int s = 128 * 256 / (t + 1); if (s < 257 && s > 255) continue; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { uint8_t *a = q + ((size_t)(y0 + y) * w + x0 + x) * 4 + 3; int z = *a * s >> 8; *a = (uint8_t)(z > 255 ? 255 : z); } } }
    return o;
}
#ifndef CLT_CHI_TAM          /* cc/ thu rieng tam hinh thi dung o day */
/* ---- chuong trinh. Dang canh lay THANG chu cua G3_CA_V (khai bao so dang, ham cg, khoi "g<3") luc dich nen long va manh trang tri luon cu dong y het nhau, sua cg mot cho la du.
 * bB: xa goc canh, doc long 0..1 (dau long rung manh hon goc nen lay binh phuong), pha, khuat ; aT: u v trong o hinh, loai, sang ; aM mau + mong ; aV mau vien + hang ; aC nhu manh trang tri */
static const char CLT_V0[] = "layout(location=0)in vec4 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 bB;layout(location=3)in vec4 aT;layout(location=4)in vec4 aM;layout(location=5)in vec4 aV;layout(location=6)in vec4 aC;\n"
"\n#ifdef CBONG\nuniform mat4 B;\n#else\nout vec3 vW;out vec3 vN;out vec4 vU;out vec4 vM;out vec4 vV;out vec4 vB;\n#endif\n";
static const char CLT_V1[] = "void main(){int g=int(aC.x+.5);vec3 q=vec3(aP.xy*(1./200.),aP.z*(1./800.)),n=aN.xyz,p=vec3(0.);vec2 c=aC.yz-128.;vec4 aB=vec4(bB.x,bB.y*bB.y*(1./255.),bB.zw);float pha=aB.z*(1./255.),k=th[0].x;\n";
static const char CLT_V2[] = "\n vec4 P_=vec4(p,1.);vec3 W=vec3(dot(X[0],P_),dot(X[1],P_),dot(X[2],P_));\n"
"\n#ifdef CBONG\n gl_Position=B*vec4(W,1.);gl_Position.xyz=gl_Position.xyz*2.-1.;\n#else\n vW=W;vN=normalize(vec3(dot(X[0].xyz,n),dot(X[1].xyz,n),dot(X[2].xyz,n)));vec2 t=aT.xy*(1./255.);int l=int(aT.z+.5);if(l==2&&pha>.5)l=5;\n"
/* cho cua o hinh: xem CLT_O. vU.xy trong tam, z ngang long -1..1, w loai (am = khong phai) */
" vec4 h=l<2?vec4(float(l)*.25,0.,.25,1.):l==2?vec4(.5,0.,.25,.5):l==3?vec4(.75,0.,.25,.5):l==4?vec4(.5,.5,.25,.5):vec4(.75,.5,.25,.5);t.y=clamp(t.y,.004,.996);vU=vec4(h.xy+t*h.zw,t.x*2.-1.,l==4?1.:l==3?-1.:0.);vM=aM*(1./255.);vV=vec4(aV.rgb*(1./255.),aT.w*(1./255.));vB=vec4(bB.x,aT.y,bB.zw)*(1./255.);gl_Position=VP*vec4(W,1.);\n#endif\n}\n";
/* mau long: mau than x soi long, nhuom mau vien o mep ; sang mem (quang nua sau van con sang), bong mem duoi tung hang (vB.w), anh lua chay ngang soi long (hai ben than long bat sang khac nhau), nang xuyen qua long khi mat troi o ben kia, vien sang mong.
 * md: do trong (2 = chi ghi do sau), luot, giay, do bi ban. Luot 0 dac, chua lai vong quanh tam ngam ; 1 chi trong vong do, mo nhu suong ; 2 ca canh dang mo dan. Hai mat: lat phap tuyen ve phia may nhin. May yeu: bo khung tiep tuyen, chi 1 lan doc hinh + 1 lan doc bong */
static const char CLT_F[] = "in vec3 vW;in vec3 vN;in vec4 vU;in vec4 vM;in vec4 vV;in vec4 vB;out vec4 o;uniform sampler2D tA;uniform vec4 md;uniform vec4 lo;uniform vec4 cl;\n"
"void main(){float mk=smoothstep(0.,1.,(distance(gl_FragCoord.xy,lo.xy)-lo.w)*lo.z);vec4 t=texture(tA,vU.xy,-.5);float al=clamp((t.a-.5)/max(fwidth(t.a),.004)+.5,0.,1.);\n"
"\n#ifdef A2C\n if(al<.05)discard;\n#else\n if(al<.5)discard;\n#endif\n if(md.y<.5?mk<.98:md.y<1.5?mk>=.98:mk<.02)discard;if(md.x>1.5){o=vec4(al);return;}\n"
" vec3 v=vW-C.xyz;float d=length(v);v/=d;vec3 n=normalize(vN);if(dot(n,v)>0.)n=-n;vec3 c=vM.rgb,m=n;float e=1.-smoothstep(.02,.62,t.g),so=t.r*1.6,A=vB.w;c=mix(c,vV.rgb,e*.85);c=max(mix(vec3(dot(c,vec3(.3,.59,.11))),c,1.14),0.);float mx=max(c.r,max(c.g,c.b))+.02;vec3 cs=c/mx;c=cs*exp2(.76*log2(mx));mx=max(c.r,max(c.g,c.b))+.02;float sa=1.-min(c.r,min(c.g,c.b))/mx;float tr=smoothstep(.55,.85,mx)*smoothstep(.55,.25,sa),kv=c.g/mx,kl=smoothstep(.46,.62,kv)*smoothstep(1.,.90,kv)*smoothstep(.72,.45,c.b/mx)*step(c.g,c.r);c+=(1.-c)*.42*tr;c*=mix(1.,so,mix(1.,.80,mx));\n"
"\n#ifndef NHE\n"
" vec3 sx=dFdx(vW),sy=dFdy(vW),r1=cross(sy,n),r2=cross(n,sx),T,L;vec2 z=vec2(vU.z,vB.y),ux=dFdx(z),uy=dFdy(z);float sg=dot(sx,r1)<0.?-1.:1.;T=(r1*ux.x+r2*uy.x)*sg;L=(r1*ux.y+r2*uy.y)*sg;T*=inversesqrt(max(dot(T,T),1e-20));L*=inversesqrt(max(dot(L,L),1e-20));\n"
/* S: huong soi long, xien ra mep va len dau ; phien bang thi nghieng theo mat cat */
" vec3 S=normalize(L*.74+T*(vU.z<0.?-.67:.67));m=normalize(n+(vU.w>.5?T*(t.b-.5)*1.5:cross(n,S)*(t.b-.5)*.55));\n#endif\n"
" float gn=dot(n,N.xyz),nl=dot(m,N.xyz),sh=bong(vW+N.xyz*.14,normalize(mix(n,N.xyz,.8)),d),u=m.y*.5+.5,xa=smoothstep(.05,.9,vB.x);vec3 K_=normalize(N.xyz*.5-v+vec3(0.,.25,0.)),H=normalize(N.xyz-v);float ky=dot(m,K_);\n"
" vec3 E=(mix(vec3(.78,.76,.85),vec3(1.,1.03,1.10),u)+.60*(ky-.80))*mix(.40,1.03,A*A)*mix(.88,1.06,xa)+vec3(.36,.31,.22)*smoothstep(-.35,1.,nl)*sh*mix(.30,1.,A);E=mix(E,E*vec3(1.14,1.02,.82)+vec3(.10,.07,.0)*A,kl);E+=.10*tr*A;vec3 q=c*mix(cs,vec3(1.),mix(.30,1.,A))*E+cs*sa*sqrt(mx)*(.03+.10*xa*vB.y)*A;\n"
" q+=c*cs*vec3(1.,.92,.76)*vM.a*max(-gn,0.)*sh*(.65-.25*e);\n"
"\n#ifndef NHE\n if(vU.w<.5){float th=dot(S,H),tk=dot(S,K_);q+=(c*.85+.06)*(exp2(-th*th*20.)*sh*.36*max(gn*.7+.3,0.)+exp2(-tk*tk*26.)*.27)*A*(1.+kl*.7);}\n"
/* bang, ngoc, kim loai: dom sang gon, sang tu trong ra mep */
" else{float sp=pow(max(dot(m,H),0.),60.)*sh+.5*pow(max(ky,0.),40.);q=q*(.80+.45*smoothstep(-.2,.5,reflect(v,m).y))+mix(c,vec3(1.),.55)*sp*.7+cs*(e*.22+.06)*mx;}\n#else\n float k4=ky*ky;k4*=k4;q+=(c*.8+.05)*k4*k4*.10*A;\n#endif\n"
" float r=1.-abs(dot(m,v)),f_=fract(vB.x*.9-md.z*.19+vB.z*.05),w_=smoothstep(0.,.08,f_)*smoothstep(.30,.08,f_)*(.35+.65*vB.y);q+=(c*.75+.07)*(r*r*.45+e*.10)*(.35+.65*u)*mix(.4,1.,A)+(c*.8+cs*sa*.25)*w_*A*mix(.10,.42,smoothstep(.01,.14,cl.x));\n"
/* tu phat sang: lua, nang luong chay tu goc ra dau long */
" if(vV.a>.01){float w=.5+.5*sin(vB.y*7.-md.z*2.6+vB.z*6.28),y=vB.y*vB.y;q=mix(q,c*(q/max(c,.05)*.45+.42+.22*w)+cs*(.05+(.16+.26*w)*y)*mix(.35,1.,A),vV.a);}\n"
" float mq=max(q.r,max(q.g,q.b)),y=max(mq-.80,0.);q*=(min(mq,.80)+.20*y/(y+.17))/max(mq,.001);q=mix(q,vec3(1.,.16,.10),md.w*.5);if(d>12.)q=mix(q,ton(mS.rgb),1.-exp(-pow(d*mS.w,1.4)));\n"
/* trong vong tam ngam: nhieu lop long chong nhau nen moi lop phai nhat hon manh lien. Ca canh mo dan: mep long da do lan ghi do sau dinh (chi mau nao trung do sau moi ve) nen khong nhan do phu nua, neu khong nen troi se lot qua mep */
" if(md.y<.5){o=vec4(q,al);return;}al=md.y<1.5?al*md.x*mix(.05,1.,mk):md.x*mk;o=vec4(q*al,al);}\n";
static g3ct clt_ct[2]; static GLuint clt_tex;          /* 0 mau, 1 do bong */
/* noi chuong trinh dinh tu 3 khuc cua minh va 3 khuc cua G3_CA_V ; 0 = khong tim thay moc (G3_CA_V bi viet lai) */
static char *clt_noi(const char *g, const char *dau) {
    const char *a = strstr(g, "uniform vec4 X[3]"), *a9 = a ? strchr(a, '\n') : 0, *b = strstr(g, "vec3 gp,"), *b9 = b ? strstr(b, "void main()") : 0, *c = b9 ? strstr(b9, "if(g<3){") : 0, *c9 = c ? strstr(c, "else if(g>4)") : 0; if (!a9 || !b9 || !c9) return 0; size_t n = strlen(g) + sizeof CLT_V0 + sizeof CLT_V1 + sizeof CLT_V2 + strlen(dau) + 64; char *o = (char *)malloc(n); if (o) snprintf(o, n, "%s%.*s\n%s%.*s%s%.*s%s", dau, (int)(a9 - a), a, CLT_V0, (int)(b9 - b), b, CLT_V1, (int)(c9 - c), c, CLT_V2); return o;
}
static void clt_ct_dung(void) {          /* cho dich hong: clt_ct[0].id = 0 -> clt_co() = 0, canh van ve bang manh cu */
    const char *f[] = {G3_CHUNG_F, CLT_F}, *fb[] = {G3_NVB_F}, *u[] = {"X", "cu", "th", "md", "Xd", "lo", "cl", 0}, *ub[] = {"X", "cu", "th", "B", "Xd", 0}; const g3ct cu = g3_ct[CT_CANH]; for (int i = 0; i < 2; i++) if (clt_ct[i].id) glDeleteProgram(clt_ct[i].id); memset(clt_ct, 0, sizeof clt_ct); for (int i = 1; i >= 0; i--) { char *v = clt_noi(G3_CA_V, i ? "#define CBONG 1\n" : ""); if (v && g3_tao(CT_CANH, i ? "clongb" : "clong", v, i ? fb : f, i ? 1 : 2, i ? ub : u)) clt_ct[i] = g3_ct[CT_CANH]; free(v); } g3_ct[CT_CANH] = cu;
    if (!clt_ct[1].id || !clt_ct[0].id || clt_tex) return; size_t vt[CLT_TANG]; uint8_t *o = clt_tam(vt); if (!o) return; glGenTextures(1, &clt_tex); g3_gan(3, GL_TEXTURE_2D, clt_tex); glTexStorage2D(GL_TEXTURE_2D, CLT_TANG, GL_RGBA8, CLT_CO, CLT_CO); for (int i = 0; i < CLT_TANG; i++) glTexSubImage2D(GL_TEXTURE_2D, i, 0, 0, CLT_CO >> i, CLT_CO >> i, GL_RGBA, GL_UNSIGNED_BYTE, o + vt[i]); free(o);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, G.nhe ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, CLT_TANG - 1);
}
static int clt_co(void) { return clt_ct[0].id && clt_ct[1].id && clt_tex; }
static void clt_het(int gl) { for (int i = 0; i < 2; i++) if (gl && clt_ct[i].id) glDeleteProgram(clt_ct[i].id); memset(clt_ct, 0, sizeof clt_ct); if (gl && clt_tex) glDeleteTextures(1, &clt_tex); clt_tex = 0; }
/* ---- luoi long cua tung nguoi */
typedef struct { GLuint vao, vb, ib; int nt; } cltgpu; static cltgpu clt_g[NV_CHO];
static void clt_xoa(int cho, int gl) { cltgpu *g = &clt_g[cho]; if (gl && g->vao) { glDeleteVertexArrays(1, &g->vao); glDeleteBuffers(1, &g->vb); glDeleteBuffers(1, &g->ib); } memset(g, 0, sizeof *g); }
/* 0 = co long ma khong dua len duoc (may khong dich noi chuong trinh, het bo nho): nguoi goi ve luoi gon ca canh thay vao */
static int clt_len(int cho, cltlu *O) {
    int can = O->nt > 0; clt_xoa(cho, 1); cltgpu *g = &clt_g[cho]; if (O->nt && clt_co()) { int S = sizeof(cltd); glGenVertexArrays(1, &g->vao); glBindVertexArray(g->vao); glGenBuffers(1, &g->vb); glBindBuffer(GL_ARRAY_BUFFER, g->vb); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)O->nv * S, O->v, GL_STATIC_DRAW); glGenBuffers(1, &g->ib); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g->ib); g->nt = O->nt; { /* nua sau: cung cac tam giac nhung nguoc thu tu (lop duoi truoc) cho luot nhin xuyen */ uint16_t *t = (uint16_t *)malloc((size_t)O->nt * 4); if (!t) { glBindVertexArray(0); clt_xoa(cho, 1); goto het; } memcpy(t, O->t, (size_t)O->nt * 2); for (int i = 0; i < O->nt; i += 3) memcpy(t + O->nt + i, O->t + O->nt - 3 - i, 6); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)O->nt * 4, t, GL_STATIC_DRAW); free(t); }
        for (GLuint q = 0; q < 7; q++) glEnableVertexAttribArray(q); glVertexAttribPointer(0, 4, GL_SHORT, 0, S, (void *)0); glVertexAttribPointer(1, 4, GL_BYTE, 1, S, (void *)8); for (GLuint q = 2; q < 7; q++) glVertexAttribPointer(q, 4, GL_UNSIGNED_BYTE, 0, S, (void *)(size_t)(q * 4 + 4)); glBindVertexArray(0); }
    het: free(O->v); free(O->t); memset(O, 0, sizeof *O); return !can || clt_g[cho].vao;
}
static void nv_canh_dat(const g3dg *d, const g3ct *c); static int nv_canh_lo(const g3dg *d, float *lo);
static void clt_lenh(const cltgpu *g, int nguoc) { glBindVertexArray(g->vao); glDrawElements(GL_TRIANGLES, g->nt, GL_UNSIGNED_SHORT, (void *)(size_t)(nguoc ? g->nt * 2 : 0)); G.dem[0]++; G.dem[1] += g->nt / 3; glBindVertexArray(0); }
static int clt_deo(const g3dg *d) { return clt_g[d->cho].vao && (d->bac < 2 || d->bac == 2 && d->xa < 18); }          /* nguoi nay dang ve bang long that. Muc dep thap: bac 2 (toi da 4 - 5 nguoi) dung gan van la long that, khong lo tam phang */
static void clt_1luot(const g3dg *d, int luot, float al, int loc) {          /* loc = 1: mep long loc bang alpha to coverage */
    const g3ct *c = &clt_ct[0]; nv_canh_dat(d, c); float md[4] = {al, (float)luot, fmodf(K.t, 1000) + d->id * 1.7f, c3_doi_mau(&c3_vai[d->id])}, lo[4]; nv_canh_lo(d, lo); glUniform4fv(c->u[3], 1, md); glUniform4fv(c->u[5], 1, lo); glUniform4fv(c->u[6], 1, g3_cg[d->cho].cl); g3_gan(3, GL_TEXTURE_2D, clt_tex); int a = loc && G.a2c; if (a) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE); clt_lenh(&clt_g[d->cho], luot == 1); if (a) glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
}
/* luot dac: mep long loc bang so mau phu (alpha to coverage) nen khong can xep thu tu. Canh cua minh cung ve o day, chi chua lai vong quanh tam ngam */
static uint8_t clt_roi[C3_NVAI];          /* khung nay da ve o luot dac (hien con doi giua hai luot nen phai nho, khong thi canh nhay mat 1 khung) */
static void clt_ve_dac(const g3dg *d) { clt_roi[d->id] = clt_deo(d) && c3_q[d->id].hien >= .985f; if (!clt_roi[d->id]) return; glDisable(GL_CULL_FACE); clt_1luot(d, 0, 1, 1); glEnable(GL_CULL_FACE); }          /* 1 luot: luoi xep lop tren cung truoc nen lop duoi bi loai som. Da do luot do sau rieng roi moi to mau: cham hon 1,3 - 1,5 lan */
/* luot trong suot, truoc manh trang tri: vong quanh tam ngam (lop duoi truoc, khong ghi do sau de dich va dan phia sau van thay), hoac ca canh dang mo dan */
static void clt_ve_trong(const g3dg *d, float al) {
    if (!clt_deo(d)) return; float lo[4]; int vong = nv_canh_lo(d, lo); if (!clt_roi[d->id]) { glColorMask(0, 0, 0, 0); glDepthMask(1); clt_1luot(d, 2, 2, 1); glColorMask(1, 1, 1, 1); glDepthMask(0); glDepthFunc(GL_EQUAL); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); clt_1luot(d, 2, al, 0); glDepthFunc(GL_LESS); } else if (vong) { glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); clt_1luot(d, 1, al, 0); }
}
static void clt_bong(const g3dg *d, const float *S) { if (!clt_deo(d)) return; const g3ct *c = &clt_ct[1]; nv_canh_dat(d, c); glUniformMatrix4fv(c->u[3], 1, 0, S); glDisable(GL_CULL_FACE); clt_lenh(&clt_g[d->cho], 0); glEnable(GL_CULL_FACE); }
#endif
