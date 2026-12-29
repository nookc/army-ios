/* nv_to.h - phan GPU cua nguoi 3D: chuong trinh ve, dua luoi + tam hinh len, ve, bong. Mau trong tam da la mau cuoi (nhu game 2D) nen anh sang chi day len / ha xuong nhe, khong qua ton().
 * aP.w: phan (3 bit: 0 than, 1 dau, 2 toc, 3 mu, 4 do cam) + huong day net vien (bat dien 6 + 6 bit) ; aN.w: tron uv phu ; lac: toc tre theo chuyen dong ; md: do day net vien theo xa (0 = luot thuong), nhin ky, lech mip, - */
static const char G3_NV_V[] = "layout(location=0)in vec4 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aB;layout(location=3)in vec4 aU;uniform vec4 X[60];uniform vec4 lac;uniform vec4 md;uniform sampler2D tBong;out vec3 vW;out vec3 vN;out vec4 vU;out vec3 vA;flat out vec4 vD;\n"
"void main(){int m=int(aP.w),pt=m&7;vec4 p=vec4(aP.xyz*(1./256.),1.);vec3 n=aN.xyz;int a=int(aB.x+.5)*3,b=int(aB.y+.5)*3;float w=aB.z*(1./255.);vU=aU;\n"
" if(md.x>0.){vec2 e=vec2(float(m>>3&63),float(m>>9&63))*(2./63.)-1.;n=vec3(e,1.-abs(e.x)-abs(e.y));if(n.z<0.)n.xy=(1.-abs(n.yx))*vec2(n.x<0.?-1.:1.,n.y<0.?-1.:1.);}\n"
" if(pt==2){float k=clamp((-1.-p.y)/13.,0.,1.);k*=k;p.xyz+=lac.xyz*k*(1.+.25*sin(lac.w+p.x*.5+p.z*.4));}\n"
" vec4 r0=X[a]*w+X[b]*(1.-w),r1=X[a+1]*w+X[b+1]*(1.-w),r2=X[a+2]*w+X[b+2]*(1.-w);vec3 W=vec3(dot(r0,p),dot(r1,p),dot(r2,p)),q=normalize(vec3(dot(r0.xyz,n),dot(r1.xyz,n),dot(r2.xyz,n)));vN=q;\n"
/* khuat sang: phan ve san trong luoi x bong mem cua cai dau to len vai, nguc, tay (dau la 1 qua cau: xuong 19) */
" float ao=aB.w*(1./255.);if(pt==0||pt==4){vec3 h=vec3(X[57].w,X[58].w,X[59].w)-W;float l=dot(h,h);ao*=1.-min(max(dot(q,h),0.)*inversesqrt(l)*.105/l,.5);}\n"
" vA=vec3(ao,aN.w,textureLod(tBong,W.xz/640.,1.).r);vD=vec4(-normalize(vec3(X[57].y,X[58].y,X[59].y)),float(pt));\n"
/* net vien: day vo ra theo huong da lam muot, lui sau 1 cm de net giua hai lop sat nhau (mai toc - tran) mong hon net ngoai */
" if(md.x>0.){vec3 e=W-C.xyz;float d=length(e);W+=q*clamp(d*md.x,.0024,.020)+e*(.010/d);}vW=W;gl_Position=VP*vec4(W,1.);}\n";
static const char G3_NV_F[] = "in vec3 vW;in vec3 vN;in vec4 vU;in vec3 vA;flat in vec4 vD;out vec4 o;uniform sampler2D tA;uniform vec4 md;uniform vec4 mu;\n"      /* mu: nhuom, a = do bi ban */
"void main(){vec4 t=mix(texture(tA,vU.xy,md.z),texture(tA,vU.zw,md.z),smoothstep(.30,.70,vA.y));vec3 c=t.rgb,v=vW-C.xyz;float d=length(v);v/=d;float f=1.-exp(-pow(d*mS.w,1.4)),mx=max(max(c.r,c.g),c.b)+.02;vec3 sg=ton(mS.rgb);\n"
/* net vien: chinh mau do, dam va tuoi hon (nhu nguoi ve di net), xa thi nhat dan */
" if(md.x>0.){c=c*c/mx*mix(.34,.62,smoothstep(7.,24.,d))*(.72+.28*vA.z);c=mix(c,vec3(.55,.05,.03),mu.a*.6);o=vec4(mix(c,sg,f),1.);return;}\n"
" vec3 n=normalize(vN);float h=dot(c,vec3(.3,.59,.11)),g=t.a;\n"
"\n#ifndef NHE\n if(md.y>.5){bool e=vA.y<.5;vec2 u=e?vU.xy:vU.zw,x=dFdx(vU.xy),y=dFdy(vU.xy),z=dFdx(vU.zw),w=dFdy(vU.zw);if(!e){x=z;y=w;}vec2 r=1.6/vec2(textureSize(tA,0));const vec3 L=vec3(.3,.59,.11);\n"      /* nhin ky: net ve, soi toc, nep ao noi nhe theo dam nhat cua hinh */
"  n=noi(n,vW,u,vec2(h-dot(textureGrad(tA,u+vec2(r.x,0.),x*2.,y*2.).rgb,L),h-dot(textureGrad(tA,u+vec2(0.,r.y),x*2.,y*2.).rgb,L))*.42);}\n#endif\n"
" vec3 H=normalize(N.xyz-v);float nl=dot(n,N.xyz),s=bong(vW+N.xyz*.16,normalize(mix(n,N.xyz,.8)),d),k=smoothstep(-.30,.80,nl)*s,u=n.y*.5+.5,r=1.-max(dot(n,-v),0.),ao=vA.x;\n"
/* mau hinh ve DA co sang toi cua nguoi ve, nen cho khuat nang van giu ~93% mau goc (toi nua la da thanh nau xam, ao trang thanh ao cu) ; khuat goc (ao) nhe dan tren mau sang vi anh sang hat lai */
" float q_=nl*.5+.5;vec3 e=mix(c*mix(vec3(1.),c/mx,.20*(1.-q_))*(vec3(.905,.892,.900)+vec3(.080,.075,.065)*q_+vec3(.045,.055,.070)*u)*mix(.80,1.,vA.z),c*vec3(1.09,1.06,1.),k)*mix(vec3(.62)+c*.27,vec3(1.),ao);\n"
/* bong: toc = vet sang doc theo lon toc (huong ngon toc chieu len mat cong), con lai theo do bong cua chat lieu ; kim loai, da quy soi troi va dat */
" float sp;if(vD.w==2.){vec3 T=normalize(vD.xyz-n*(dot(vD.xyz,n)-(h-.5)*.45));float q=dot(T,H);sp=pow(max(1.-q*q,0.),84.)*max(nl*.7+.3,0.)*.20;}else sp=pow(max(dot(n,H),0.),exp2(3.+4.6*g))*g*(.35+.9*g);\n"
" float kl=smoothstep(.45,.85,g);e*=1.+kl*(smoothstep(-.12,.30,reflect(v,n).y)*.55-.26);e+=(vD.w==2.?c*1.15+.06:c*.78+.24)*vec3(1.,.96,.88)*sp*(.18+.82*s)*ao;\n"
" r*=r*r;e+=(c*.95+.02)*r*ao*(vec3(.17,.20,.26)*u+vec3(1.10,.86,.52)*k*.55+vec3(1.1,.80,.42)*pow(max(dot(v,N.xyz),0.),3.)*s);\n"
" vec3 z=max(e-.88,0.);e=e-z+.12*(1.-exp(-z*8.3));e=mix(e,vec3(1.,.16,.10),mu.a*.5);o=vec4(mix(e,sg,f),1.);}\n";
static const char G3_NVB_V[] = "layout(location=0)in vec3 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 aB;uniform vec4 X[60];uniform mat4 B;void main(){vec4 p=vec4(aP*(1./256.),1.);int a=int(aB.x+.5)*3,b=int(aB.y+.5)*3;float w=aB.z*(1./255.);vec4 r0=X[a]*w+X[b]*(1.-w),r1=X[a+1]*w+X[b+1]*(1.-w),r2=X[a+2]*w+X[b+2]*(1.-w);vec3 W=vec3(dot(r0,p),dot(r1,p),dot(r2,p));gl_Position=B*vec4(W,1.);gl_Position.xyz=gl_Position.xyz*2.-1.;}\n";
static const char G3_NVB_F[] = "void main(){}\n";
typedef struct { int co, vay, canh, cam; GLuint vao[NV_BAC], vb[NV_BAC], ib[NV_BAC]; int nt[NV_BAC], to[NV_BAC]; GLuint tex; int tw, th; float lech; int hat; float mahat[3]; GLuint tcanh; float gcanh[5]; float hatx[16][2], hatm[16][3]; int nhat; GLuint thq; float ghq[3]; } nvgpu;     /* tex: tam hinh chung ; gcanh: x0 y1 rong cao (d) va khop */
#define NV_CHO 24
static nvgpu g3_nv[NV_CHO]; static struct { GLuint vao, vb, ib; int nt; } g3_nv3[NV_CHO];          /* g3_nv3: luoi rat gon (bac NV_BAC) */
/* huong day net vien cua tung dinh: trung binh phap tuyen cac dinh cung cho (dinh tach doi o canh sac, o mep hinh thi net khong ho goc), nen bat dien 6 + 6 bit */
static uint16_t nv_bat_dien(const float *n) { float l = 1 / (fabsf(n[0]) + fabsf(n[1]) + fabsf(n[2]) + 1e-9f), x = n[0] * l, y = n[1] * l; if (n[2] < 0) { float a = (1 - fabsf(y)) * (x < 0 ? -1 : 1), b = (1 - fabsf(x)) * (y < 0 ? -1 : 1); x = a; y = b; } return (uint16_t)((int)((x * .5f + .5f) * 63 + .5f) | (int)((y * .5f + .5f) * 63 + .5f) << 6); }
static void nv_vien(const nvluoi *L, nvdinh *v) {
    int n = L->nv, m = 1; while (m < n * 2) m <<= 1; int32_t *b = (int32_t *)malloc((size_t)m * 4), *g = (int32_t *)malloc((size_t)n * 4); float (*S)[3] = (float (*)[3])calloc((size_t)n, 12); if (!b || !g || !S) { free(b); free(g); free(S); return; } memset(b, 255, (size_t)m * 4);
    for (int i = 0; i < n; i++) { uint32_t h = (uint16_t)v[i].p[0] * 73856093u ^ (uint16_t)v[i].p[1] * 19349663u ^ (uint16_t)v[i].p[2] * 83492791u; h ^= h >> 15; int q = (int)(h & (uint32_t)(m - 1)); while (b[q] >= 0 && (memcmp(v[b[q]].p, v[i].p, 6) || v[b[q]].b[0] != v[i].b[0])) q = (q + 1) & (m - 1); if (b[q] < 0) b[q] = i; g[i] = b[q]; for (int e = 0; e < 3; e++) S[b[q]][e] += L->v[i].n[e]; }
    for (int i = 0; i < n; i++) { const float *s = S[g[i]]; v[i].ph = (int16_t)(v[i].ph | nv_bat_dien(s[0] * s[0] + s[1] * s[1] + s[2] * s[2] > .01f ? s : L->v[i].n) << 3); } free(b); free(g); free(S);
}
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
        for (int i = 0; i < L->nv; i++) { const nvdt *a = L->v + i; nvdinh *b = v + i; for (int q = 0; q < 3; q++) { b->p[q] = (int16_t)lrintf(nv_kep(a->p[q], -127, 127) * 256); b->n[q] = (int8_t)lrintf(nv_kep(a->n[q], -1, 1) * 127); } b->ph = a->ph; b->n[3] = (int8_t)lrintf(nv_kep(a->tr, 0, 1) * 127); b->b[0] = a->b0; b->b[1] = a->b1; b->b[2] = (uint8_t)lrintf(nv_kep(a->w, 0, 1) * 255); b->b[3] = (uint8_t)lrintf(nv_kep(a->ao, 0, 1) * 255); for (int q = 0; q < 4; q++) b->uv[q] = (uint16_t)lrintf(nv_kep(a->u[q] * (q & 1 ? kv : ku), 0, 65535)); }
        if (c < 2) nv_vien(L, v); T->gv[c].v = v; T->gv[c].nv = L->nv; T->gv[c].nt = L->nt; T->gv[c].t = L->t; L->t = 0; free(L->v); L->v = 0; }
    nv_gom(T); nvh_lam(&T->hinh, T->at.p, T->at.W, T->at.H, NV_MUC, T->nen); if (T->hinh.nen) T->at.p = 0;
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
    nvgpu *g = &g3_nv[cho]; nv_bo_than(g); for (int c = 0; c < NV_BAC; c++) { g->vao[c] = U->vao[c]; g->vb[c] = U->vb[c]; g->ib[c] = U->ib[c]; g->nt[c] = U->vao[c] ? T->gv[c].nt : 0; g->to[c] = 0; } g3_nv3[cho].vao = U->vao[NV_BAC]; g3_nv3[cho].vb = U->vb[NV_BAC]; g3_nv3[cho].ib = U->ib[NV_BAC]; g3_nv3[cho].nt = U->vao[NV_BAC] ? T->gv[NV_BAC].nt : 0;
    g->tex = T->hinh.tex; T->hinh.tex = 0; g->tw = T->hinh.w; g->th = T->hinh.h; g->lech = T->D.lech; g->vay = T->vay; g->cam = T->cam; g->hat = T->hat; memcpy(g->mahat, T->mahat, 12); g->co = 1; memset(U, 0, sizeof *U);
#if defined(__linux__) && !defined(__ANDROID__)
    if (getenv("J2N_G3LOG")) fprintf(stderr, "[nv] cho %d: %d + %d + %d + %d tam giac, hinh %d x %d%s, %.0f diem / d\n", cho, g->nt[0] / 3, g->nt[1] / 3, g->nt[2] / 3, g3_nv3[cho].nt / 3, g->tw, g->th, T->hinh.nen ? " etc2" : "", T->K);
#endif
    return 1;
}
static void nv_len_gpu(int cho, nvtho *T) { nvlen U; memset(&U, 0, sizeof U); nv_bo_gpu(&g3_nv[cho]); while (!nv_len_buoc(cho, T, &U, 1 << 30)) {} }          /* cong cu cc/: dua len 1 lan */
static int nv_dung_ct(void) { const char *f[] = {G3_CHUNG_F, G3_NV_F}, *b[] = {G3_NVB_F}; const char *u[] = {"X", "md", "lac", "mu", 0}, *ub[] = {"X", "B", 0}; return g3_tao(CT_NGUOI, "nguoi", G3_NV_V, f, 2, u) && g3_tao(CT_BNG, "bongnguoi", G3_NVB_V, b, 1, ub); }
/* ---- ve 1 nguoi: X = 20 xuong x 3 hang (the gioi) da gom doi don vi */
static void nv_lenh(const nvgpu *g, int i) { int ho = i >= NV_BAC, c = (int)(g - g3_nv), n = ho ? g3_nv3[c].nt : g->nt[i]; glBindVertexArray(ho ? g3_nv3[c].vao : g->vao[i]); glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, 0); G.dem[0]++; G.dem[1] += n / 3; }
/* bac muon ve khong co (may yeu khong dung bac 0, nguoi qua it dinh khong co bac cuoi): lay bac gan nhat co that */
static int nv_bac_co(const nvgpu *g, int b) { int c = (int)(g - g3_nv); if (b >= NV_BAC) { if (g3_nv3[c].nt) return NV_BAC; b = NV_BAC - 1; } for (int i = b; i < NV_BAC; i++) if (g->nt[i]) return i; for (int i = b - 1; i >= 0; i--) if (g->nt[i]) return i; return -1; }
/* bac: 0 gan (min nhat), 1 vua, 2 xa, 3 rat xa ; ky = 1: nhin gan */
static void nv_ve(const nvgpu *g, const float *X, const float *lac, const float *mu, int bac, int vien, int ky) {
    const g3ct *c = &g3_ct[CT_NGUOI]; if ((bac = nv_bac_co(g, bac)) < 0) return; glUseProgram(c->id); glUniform4fv(c->u[0], 60, X); float md[4] = {0, (float)ky, ky ? -.7f : -.5f, 0}; if (vien) { float x = X[3] - G.C[0], y = X[7] - G.C[1], z = X[11] - G.C[2], cao = 1.25f * G.F / sqrtf(x * x + y * y + z * z + .01f); md[0] = 1.15f / G.F * c3_em(88, 150, cao) + 1e-6f; }          /* net vien mong dan toi khi nguoi chi con ~90 diem anh cao: di xa khong thay net tat phut */ glUniform4fv(c->u[1], 1, md); glUniform4fv(c->u[2], 1, lac); glUniform4fv(c->u[3], 1, mu); g3_gan(3, GL_TEXTURE_2D, g->tex); if (vien) glCullFace(GL_FRONT); nv_lenh(g, bac); if (vien) glCullFace(GL_BACK); glBindVertexArray(0);
}
/* bong do cua nguoi: minh luoi vua, nguoi khac (bac 2) luoi rat gon - tren ban do bong 1,5 cm / diem nhin nhu nhau */
static void nv_ve_bong(const nvgpu *g, const float *X, const float *S, int bac) { const g3ct *c = &g3_ct[CT_BNG]; if ((bac = nv_bac_co(g, bac > 1 ? NV_BAC : bac)) < 0) return; glUseProgram(c->id); glUniform4fv(c->u[0], 60, X); glUniformMatrix4fv(c->u[1], 1, 0, S); nv_lenh(g, bac); glBindVertexArray(0); }
