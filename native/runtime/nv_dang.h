/* nv_dang.h - dang dung, di, chay, nhay, boi, cam sung, dam, lan, guc, nga... cua nguoi 3D (chen vao dau g3ct.c).
 * Moi trang thai dien 1 the (g3th): cho + huong hong, do cong lung, nguc, co ; dich cua hai co tay va hai co chan. Doi trang thai thi tron dan tu the DANG HIEN sang the moi roi moi dung xuong -> khong bao gio nhay hinh.
 * Lo xo (dap dat, giat sung, trung dan, lay da) cong them sau cung. Don vi d (NV_TI), he nguoi: x phai, y len, z ra truoc, goc o mat dat giua hai ban chan.
 * Goc (y, x, z): y duong = quay sang phai, x duong = cui toi truoc, z duong = nghieng sang trai. Moi so do deu theo than moi: hong 8, nguc 11,7, co 14, tam dau 22,4 ; tay dai 6, chan dai 6,1 */
static c3xuong nv_xu[X_HET]; static c3nguoi nv_M; static int g3_bat;      /* g3_bat = 1: khung nay ve bang GPU */
typedef struct {
    float p[3], h[3], l[3], n[3], d[3];                /* hong: cho, goc ; lung, nguc, dau: goc so voi khuc duoi */
    float t[2][3], kt[2][3];                           /* co tay so voi khop vai (he nguc), huong khuyu ; 0 trai, 1 phai */
    float c[2][3], kc[2][3], ng[2], xc[2];             /* co chan (he nguoi), huong goi, ban chan chuc xuong, ban chan quay ngang */
    float om, cham;                                    /* om: hai tay om sung 0..1 ; cham: 1 = nam, lan: ha / nang ca nguoi cho vua cham dat */
} g3th;
#define G3_THN ((int)(sizeof(g3th) / sizeof(float)))
static struct { float yc, vy, kk, dat, vdat, gam, vai, bn, ds, canh[2], nx, nz, ax, az, bx, xoay; int co, tren;       /* yc = cao khung truoc ; kk = dang o tren khong 0..1 ; ds = chay nuoc rut 0..1 ; nx nz = toc tre ; bx = nhip canh ; xoay = nguc van sang phai luc giuong sung */
    float pha, vt, gt, qua, gtx, vgtx, gtz, vgtz, gtc, om, boi, tron, tron0, dam[2][2], pit, goc, lui; int tt, nguoc; g3th cu, hi; } g3_q[C3_NVAI];       /* pha = nhip buoc ; vt = van toc truoc khung truoc, gt = da lay da ; qua = toc do xoay tai cho ; gtx gtz = giat nguoi khi trung dan ; tron = con bao nhieu giay tron tu the cu sang ; dam = tung tay dang vuon / rut bao nhieu ; pit = ngang sung len xuong da lam muot ; nguoc = dang buoc lui, goc = hong xoay theo huong di, lui = 1 toi .. -1 lui (muot) ; hi = the dang hien */
static void nv_xuong_goc(void) { static const int8_t CHA[X_HET] = {0, 0, 1, 2, 2, 4, 5, 2, 7, 8, 0, 10, 11, 0, 13, 14, 2, 0, 2, 3}; for (int i = 0; i < X_HET; i++) { nv_xu[i].x = NV_X0[i][0]; nv_xu[i].y = NV_X0[i][1]; nv_xu[i].z = NV_X0[i][2]; nv_xu[i].cha = CHA[i]; } nv_M.x = nv_xu; nv_M.nb = X_HET; }
static const float NV_SUNG_DAI[4] = {.53f, .62f, .63f, .56f}; static const float NV_SUNG_CO = 1.0f;          /* goc sung -> nong (m) ; co sung so voi mo hinh: than ngan, tay ngan nen sung cung thu lai */
static void g3_v3(float *o, float x, float y, float z) { o[0] = x; o[1] = y; o[2] = z; }
static void g3_ve3(float *o, float x, float y, float z, float k) { o[0] += (x - o[0]) * k; o[1] += (y - o[1]) * k; o[2] += (z - o[2]) * k; }          /* keo o ve (x y z) mot phan k */
static void g3_tron_the(g3th *m, const g3th *tu, float k) { float *o = (float *)m; const float *u = (const float *)tu; for (int i = 0; i < G3_THN; i++) o[i] = u[i] + (o[i] - u[i]) * k; }          /* m = tu (k 0) .. m (k 1) */
/* so ngau nhien -1..1 doi theo tung quang 1 don vi: chuyen nhanh o dau quang roi giu yen (nguoi that doi chan, ngoanh nhin roi dung mot luc, khong dua deu nhu qua lac) */
static float g3_nh(float t, uint32_t s) { float i = floorf(t), f = c3_em(0, .38f, t - i); uint32_t k = (uint32_t)(int32_t)i * 7919u + s * 104729u; float a = (g3_bam(k) & 1023) / 511.5f - 1, b = (g3_bam(k + 7919u) & 1023) / 511.5f - 1; return a + (b - a) * f; }
/* 1 buoc cua 1 chan, f 0..1 (0 = got vua cham dat phia truoc), be = phan cham dat: z .5 truoc .. -.5 sau, y = nhac 0..1, ng = ban chan chuc xuong */
static void g3_buoc(float f, float be, float *z, float *y, float *ng) {
    f -= floorf(f); if (f < be) { float t = f / be; *z = .5f - t; *y = .10f * c3_em(.55f, 1, t); *ng = -.26f * (1 - c3_em(0, .25f, t)) + .60f * c3_em(.55f, 1, t); }
    else { float t = (f - be) / (1 - be), s = t * t * (3 - 2 * t); *z = -.5f + s + .06f * sinf(C3_PI * t); *y = .10f * (1 - c3_em(0, .3f, t)) + .95f * sinf(C3_PI * powf(t, .68f)); *ng = .60f * (1 - c3_em(.1f, .8f, t)) + .75f * sinf(C3_PI * powf(t, .62f)) - .26f * c3_em(.6f, 1, t); }
}
/* ================================================================ xuong */
/* IK 2 khuc nhu c3_ik nhung tay / chan duoc gian toi da "gian" lan khi voi khong toi (tay ngan om khau sung, bam mat dat): khong bao gio dut khoi cho nam */
static void g3_ik(c3bx *B, int a, const float *T, const float *V, float gian) {
    const c3xuong *X = nv_xu; int b = a + 1, c = a + 2; float u0[3] = {X[b].x - X[a].x, X[b].y - X[a].y, X[b].z - X[a].z}, l0[3] = {X[c].x - X[b].x, X[c].y - X[b].y, X[c].z - X[b].z}, L1 = sqrtf(c3_dot(u0, u0)), L2 = sqrtf(c3_dot(l0, l0)), *S = B[a].p, d[3] = {T[0] - S[0], T[1] - S[1], T[2] - S[2]}, L = c3_chuanh(d), Lm = (L1 + L2) * .996f, Ln = fabsf(L1 - L2) * 1.02f + .9f;
    if (L < 1e-4f) { g3_v3(d, 0, -1, 0); L = 1e-4f; } if (L > Lm) { float q = L / Lm; if (q > gian) q = gian; L1 *= q; L2 *= q; Lm *= q; if (L > Lm) L = Lm; } if (L < Ln) L = Ln;
    float e[3], h = (L1 * L1 + L * L - L2 * L2) / (2 * L), r = L1 * L1 - h * h, k = c3_dot(V, d); r = r > 0 ? sqrtf(r) : 0; for (int i = 0; i < 3; i++) e[i] = V[i] - d[i] * k; if (c3_chuanh(e) < 1e-3f) { float z[3] = {0, 0, a < 10 ? -1.0f : 1.0f}, q = c3_dot(z, d); for (int i = 0; i < 3; i++) e[i] = z[i] - d[i] * q; c3_chuanh(e); }
    float E[3], C[3], u[3], l[3], n[3], n0[3], cuc[3] = {0, 0, a < 10 ? -1.0f : 1.0f}, tong[3] = {u0[0] + l0[0], u0[1] + l0[1], u0[2] + l0[2]}; for (int i = 0; i < 3; i++) { E[i] = S[i] + d[i] * h + e[i] * r; C[i] = S[i] + d[i] * L; u[i] = E[i] - S[i]; l[i] = C[i] - E[i]; } c3_cheo(d, e, n); c3_cheo(tong, cuc, n0); c3_chuanh(n0);
    c3m f0 = c3_khungtd(u0, n0), f1 = c3_khungtd(u, n); B[a].r = c3_doi_khung(&f0, &f1); f0 = c3_khungtd(l0, n0); f1 = c3_khungtd(l, n); B[b].r = c3_doi_khung(&f0, &f1); memcpy(B[b].p, E, 12); memcpy(B[c].p, C, 12);
}
/* cho thap nhat cua ca nguoi so voi dat: dau (qua cau 8,8 quanh tam cach co 8,4), hong, nguc, goi, ban chan, ban tay */
static float g3_day_nguoi(const c3bx *B) {
    static const struct { uint8_t x; float r; } R[11] = {{X_HONG, 2.5f}, {X_LUNG, 2.4f}, {X_NGUC, 2.7f}, {X_GOIT, 1.3f}, {X_GOIP, 1.3f}, {X_CHANT, 1.4f}, {X_CHANP, 1.4f}, {X_TAYT, 1.1f}, {X_TAYP, 1.1f}, {X_KHUT, 1.0f}, {X_KHUP, 1.0f}};
    float c[3] = {0, 8.4f, 0}, e[3], m; c3_ap(&B[X_DAU].r, c, e); m = B[X_DAU].p[1] + e[1] - 8.8f; for (int i = 0; i < 11; i++) { float y = B[R[i].x].p[1] - R[i].r; if (y < m) m = y; } return m;
}
static void g3_than(c3vai *S, const g3th *m) { c3bx *B = S->B; memcpy(B[0].p, m->p, 12); B[0].r = c3_euler(m->h[0], m->h[1], m->h[2]); c3m r = c3_euler(m->l[0], m->l[1], m->l[2]); c3_con(&nv_M, B, X_LUNG, &r); r = c3_euler(m->n[0], m->n[1], m->n[2]); c3_con(&nv_M, B, X_NGUC, &r); r = c3_euler(m->d[0], m->d[1], m->d[2]); c3_con(&nv_M, B, X_DAU, &r); c3_con(&nv_M, B, X_TOC, 0); }
/* tay, chan. HS: hai cho nam tren sung (he nguoi) ; lech: mat dat duoi tung ban chan cao thap bao nhieu */
static void g3_tay_chan(c3vai *S, const g3th *m, float HS[2][3], const float *lech) {
    c3bx *B = S->B; const c3nguoi *M = &nv_M; float o[3]; for (int k = 0; k < 2; k++) {
        int a = k ? X_VAIP : X_VAIT; float gg = k ? 1 : -1, T[3], V[3], g[3], nh = c3_em(-1.5f, 3.5f, m->t[k][1]) * (1 - m->om), vai[3] = {-gg * .45f * nh, 1.0f * nh, .15f * nh}; c3_con(M, B, a, 0); c3_ap(&B[X_NGUC].r, vai, o); for (int i = 0; i < 3; i++) B[a].p[i] += o[i];          /* gio tay cao thi vai nhac theo */
        c3_ap(&B[X_NGUC].r, m->t[k], T); c3_ap(&B[X_NGUC].r, m->kt[k], V); for (int i = 0; i < 3; i++) T[i] += B[a].p[i]; if (m->om > .001f) { for (int i = 0; i < 3; i++) g[i] = B[a].p[i] - HS[k][i]; c3_chuanh(g); for (int i = 0; i < 3; i++) T[i] += (HS[k][i] + g[i] * 1.15f - T[i]) * m->om; }          /* long ban tay cach co tay 1,15 */
        if (m->cham > .5f && T[1] < 1.1f) T[1] = 1.1f; g3_ik(B, a, T, V, 1.18f); B[a + 2].r = B[a + 1].r; }
    for (int k = 0; k < 2; k++) { int a = k ? X_HANGP : X_HANGT; float T[3] = {m->c[k][0], m->c[k][1] + lech[k], m->c[k][2]}; c3_con(M, B, a, 0); g3_ik(B, a, T, m->kc[k], 1.06f); B[a + 2].r = c3_euler(m->xc[k], m->ng[k], 0); }
}
/* ================================================================ cac the */
typedef struct { float t, w, ch, rut, f, hx, hz, gam, kk, len, an, pit, nga, xo, goc, lui; uint32_t hat; int tayk; } g3bt;          /* so da tinh cua khung nay: t gio rieng tung nguoi, w dang di 0..1, ch chay 0..1, f nhip buoc, (hx hz) huong di he nguoi, gam giuong sung, an / pit huong ngam so voi than, nga = nguoi do ve truoc, xo = xoay tai cho */
static void g3_th_goc(g3th *m) {          /* dung thang, tay buong */
    memset(m, 0, sizeof *m); g3_v3(m->p, 0, 7.92f, 0); for (int k = 0; k < 2; k++) { float g = k ? 1 : -1; g3_v3(m->t[k], g * 2.1f, -5.35f, .45f); g3_v3(m->kt[k], g * .55f, -.2f, -1); g3_v3(m->c[k], g * 2.3f, 1.5f, k ? -.45f : .45f); g3_v3(m->kc[k], g * .16f, 0, 1); m->xc[k] = g * .16f; }
}
/* dung yen, di, chay, chay ngang / lui, nhay, giuong sung */
static void g3_th_dung(const c3vai *S, const c3quay *Q, const g3bt *b, g3th *m) {
    g3_th_goc(m); const float w = b->w, y0 = 1 - w, ch = b->ch, rut = b->rut, f = b->f, gam = b->gam, nghi = y0 * (1 - gam) * (1 - b->kk); float cs = cosf(2 * C3_PI * (f - .04f)) * w, sg = cosf(2 * C3_PI * (f - .16f)) * w, tho = sinf(b->t * 1.85f), dua = g3_nh(b->t * .21f, b->hat) * nghi, nhin = g3_nh(b->t * .29f, b->hat + 77) * nghi, cui = g3_nh(b->t * .23f, b->hat + 991) * nghi;
    const float lui = b->lui, hy = b->goc * .70f * w;
    float nga = b->nga, lech = -(.03f + .06f * ch) * w * b->hx + S->nghieng * .8f, nb = c3_nhip_than(2 * f - .08f, .30f + 1.05f * ch, .30f + .45f * ch) * w;
    /* hong, lung, nguc, dau: hong va vai xoay nguoc nhau theo buoc, dau giu yen */ g3_v3(m->p, .60f * dua - .34f * sg * (1 - .4f * ch), 7.92f - .10f * fabsf(dua) - (.22f + .30f * ch) * w + nb - (.60f * y0 + .35f * w) * gam, -.44f * nga + .10f * cui);
    float xo = .96f * gam; g3_v3(m->h, hy + .17f * cs + .30f * gam, nga * .45f + .08f * b->kk * b->len, lech * .5f + .055f * dua - .055f * sg); g3_v3(m->l, -hy * .5f - .17f * cs + .26f * gam, nga * .30f + .012f * tho + b->pit * .14f * gam, lech * .3f - .06f * dua + .03f * sg); g3_v3(m->n, -hy * .5f - .20f * cs + .40f * gam, nga * .25f + .020f * tho + b->pit * .22f * gam, lech * .2f - .035f * dua + .02f * sg);
    float dn = b->an, qua = fabsf(dn); dn = nv_kep(dn, -1.1f, 1.1f) * (.65f + .35f * gam) * (1 - c3_em(1.75f, 2.6f, qua));          /* may nhin vong ra truoc mat: dau nhin thang, khong ngoat qua lai */ g3_v3(m->d, dn - xo + .14f * cs + .42f * nhin, -nga * .88f + b->pit * .42f + .05f * c3_nhip_than(2 * f - .22f, 1, 1) * w + .07f * cui - .018f * tho, -lech * .75f + .05f * dua + .06f * g3_nh(b->t * .25f, b->hat + 5) * nghi);
    /* chan */ float dai = (2.25f + 1.85f * ch + .85f * rut) * w, cao = (1.15f + 1.60f * ch + .7f * rut) * w, be = .57f - .24f * ch;
    for (int k = 0; k < 2; k++) { float g = k ? 1 : -1, z, y, ng; g3_buoc(f + (k ? .5f : 0), be, &z, &y, &ng); float *c = m->c[k]; c[0] = g * (2.3f - .35f * ch * w + .35f * gam * y0) + b->hx * z * 2 * dai * .8f; c[1] = 1.5f + y * cao; c[2] = (k ? -.45f : .45f) * y0 * (1 + 2.2f * gam) + b->hz * z * 2 * dai + .15f * w; m->ng[k] = ng * w * lui * (.45f + .55f * ch); g3_v3(m->kc[k], sinf(hy + .3f * gam) + g * .16f, 0, cosf(hy + .3f * gam)); m->xc[k] = hy * .85f + g * .16f * (1 - .7f * ch * w) + (k ? .55f : .10f) * gam * y0;
        /* xoay tai cho: nhac chan doi buoc */ float xb = b->xo * y0 * fmaxf(0, sinf(2 * C3_PI * (f + k * .5f))); c[1] += .9f * xb; m->ng[k] += .25f * xb; }
    /* tay khong: danh tay nguoc chan, khuyu gap khi chay */ float hv = .5f * (1 + rut); for (int k = 0; k < 2; k++) { float g = k ? 1 : -1, u = .5f + .5f * (k ? cs : -cs), dd = sinf(C3_PI * u) * w, *t = m->t[k];
        float s0[3] = {g * 2.05f, -5.1f, -1.7f}, s1[3] = {g * 1.55f, -4.9f, 2.3f}, c0[3] = {g * (2.45f + .1f * hv), -4.0f + .5f * rut, -2.6f - .7f * rut}, c1[3] = {g * (.55f - .4f * rut), -2.8f + 1.0f * rut, 3.5f + .4f * rut}; for (int i = 0; i < 3; i++) { float a = s0[i] + (c0[i] - s0[i]) * ch, e = s1[i] + (c1[i] - s1[i]) * ch, v = a + (e - a) * u; t[i] += (v - t[i]) * w; } t[1] -= (.25f + .75f * ch) * dd; t[1] -= .09f * tho * nghi; t[0] += g * .10f * tho * nghi; g3_ve3(m->kt[k], g * .40f, -.25f, -1, w); }
    /* tren khong */ if (b->kk > .01f) { float q = b->kk, l = b->len, r = .35f * sinf(b->t * 9); g3_ve3(m->c[0], -2.1f, m->p[1] - 5.3f + 1.6f * l, .9f + 1.1f * l, q); g3_ve3(m->c[1], 2.3f, m->p[1] - 5.6f + .5f * l, -.3f - 1.4f * l, q); m->ng[0] += (.35f - m->ng[0]) * q; m->ng[1] += (.45f + .5f * l - m->ng[1]) * q; for (int k = 0; k < 2; k++) { float g = k ? 1 : -1; g3_ve3(m->t[k], g * (3.9f - .9f * l), .1f - 2.4f * l + r, .1f + (k ? -.5f : 1.0f) * l, q); } }
    /* dap dat: khuyu goi, tay vang ra */ if (Q->ep < 0) { m->p[1] += Q->ep; m->l[1] -= Q->ep * .05f; m->n[1] -= Q->ep * .04f; m->d[1] += Q->ep * .05f; for (int k = 0; k < 2; k++) { m->t[k][0] -= (k ? 1 : -1) * Q->ep * .30f; m->t[k][1] -= Q->ep * .45f; } } else m->p[1] += Q->ep * .5f;
}
/* thu the va dam tay khong: rut tay lay da, van nguoi tung thang ra truoc, tay kia che can. Moi tay co muc vuon / rut rieng, di muot toi dich: dam don dap thi tay cu thu ve dan chu khong bien mat */
static void g3_th_dam(int id, const c3quay *Q, const g3bt *b, g3th *m, float the) {
    float q = 1 - Q->dam / C3_DAM, da = 0, tung = 0, (*u)[2] = g3_q[id].dam; if (Q->dam > 0) { da = c3_em(0, .20f, q) * (1 - c3_em(.22f, .36f, q)); tung = c3_em(.20f, .38f, q) * (1 - c3_em(.58f, 1, q)); }
    for (int k = 0; k < 2; k++) { int tr = k == !Q->dtay; float g = k ? 1 : -1; u[k][0] = c3_tien(u[k][0], tr ? tung : 0, 38); u[k][1] = c3_tien(u[k][1], tr ? da : 0, 38); float T = u[k][0], D = u[k][1]; g3_ve3(m->t[k], g * (.75f - 1.35f * T + .9f * D), -1.9f + .75f * T - .5f * D, 3.3f + 2.9f * T - 2.9f * D, the); g3_ve3(m->kt[k], g * .9f, -.75f, -.5f, the); }
    /* hT, hD: vuon / rut co dau (tay phai duong) -> van hong, nguc, dau giu thang */ float hT = u[1][0] - u[0][0], hD = u[1][1] - u[0][1], T = u[1][0] + u[0][0], D = u[1][1] + u[0][1]; m->h[0] -= (.22f * hT - .14f * hD) * the; m->n[0] -= (.50f * hT - .34f * hD) * the; m->d[0] += (.58f * hT - .40f * hD) * the; m->p[2] += (1.5f * T - .5f * D) * the; m->p[1] -= .5f * the + .35f * T; m->l[1] += .10f * the + .10f * T; m->d[1] -= .08f * the; if (b->w < .5f) { m->c[0][2] += .9f * the; m->c[1][2] -= .9f * the; }
}
/* sanh cho: thinh thoang vay tay, nhun nhay, vuon vai, ngam canh cua minh, chong hong ; xen giua la dung nghi */
static void g3_th_sanh(const g3bt *b, g3th *m) {
    float T = 7.5f, u = b->t / T, i = floorf(u), s = (u - i) * T; uint32_t r = g3_bam((uint32_t)(int32_t)i * 40503u + b->hat * 977u) % 6; if (r == 0) return; static const float DAI[6] = {0, 2.6f, 1.9f, 2.7f, 4.2f, 3.2f}; float L = DAI[r], v = s - 1.2f; if (v < 0 || v > L) return; float k = c3_em(0, .35f, v) * (1 - c3_em(L - .45f, L, v)), x = sinf(v * 13);
    if (r == 1) { /* vay tay */ g3_ve3(m->t[1], 5.0f + .9f * x, 2.6f - .3f * fabsf(x), 2.9f, k); g3_ve3(m->kt[1], .9f, -.6f, -.3f, k); m->d[2] -= .13f * k; m->l[2] += .06f * k; m->p[0] += .5f * k; m->d[0] += (.10f - m->d[0]) * k; m->p[1] += .12f * fabsf(x) * k; }
    else if (r == 2) { /* nhun nhay hai cai */ float n = fabsf(sinf(C3_PI * v / .62f)), e = 1 - n; m->p[1] += (2.2f * n - .55f * e * e * e) * k; for (int q = 0; q < 2; q++) { float g = q ? 1 : -1; m->c[q][1] += 1.7f * n * k; m->ng[q] += .5f * n * k; g3_ve3(m->t[q], g * (2.6f + .7f * n), -4.0f + 1.6f * n, 1.6f, k); } m->d[1] -= .08f * n * k; m->d[2] += .08f * sinf(C3_PI * v / 1.24f) * k; }
    else if (r == 3) { /* vuon vai */ for (int q = 0; q < 2; q++) { float g = q ? 1 : -1; g3_ve3(m->t[q], g * 4.3f, 3.9f, -.2f, k); g3_ve3(m->kt[q], g * .8f, -.3f, -.9f, k); } m->l[1] -= .10f * k; m->n[1] -= .13f * k; m->d[1] -= .10f * k; m->p[1] += .15f * k; }
    else if (r == 4) { /* ngoanh ra sau ngam canh, ngam giay */ float h = i * .5f - floorf(i * .5f) > .2f ? 1 : -1, e = k * (.85f + .15f * sinf(v * 2.2f)); m->h[0] += .26f * h * e; m->l[0] += .24f * h * e; m->n[0] += .26f * h * e; m->d[0] += (.62f * h - m->d[0]) * e; m->d[1] += .10f * e; int q = h > 0; g3_ve3(m->t[q], h * 3.1f, -4.3f, -1.4f, e); g3_ve3(m->t[!q], -h * 1.6f, -4.4f, 1.9f, e); m->p[0] -= .4f * h * e; }
    else { /* chong hong, hech mat */ for (int q = 0; q < 2; q++) { float g = q ? 1 : -1; g3_ve3(m->t[q], g * .75f, -4.5f, .7f, k); g3_ve3(m->kt[q], g * 1, -.1f, -.45f, k); } m->n[1] -= .07f * k; m->d[1] -= .07f * k; m->d[2] += .06f * sinf(v * 1.6f) * k; m->c[0][0] -= .4f * k; m->c[1][0] += .4f * k; }
}
/* boi: than nam nghieng gan mat nuoc, sai tay thay nhau, dap chan ; dung yen thi dung nuoc. mn = mat nuoc cao hon goc nguoi bao nhieu d */
static void g3_th_boi(const g3bt *b, g3th *m, float mn) {
    float w = b->w, y0 = 1 - w, f = b->f * 2 * C3_PI; g3_th_goc(m); g3_v3(m->p, 0, mn - 12.2f * y0 - 4.6f * w + .35f * sinf(b->t * 1.9f), -2.6f * w); g3_v3(m->h, .10f * sinf(f) * w, .12f * y0 + 1.12f * w, .10f * sinf(f) * w); g3_v3(m->l, .10f * sinf(f) * w, -.08f * w, 0); g3_v3(m->n, .16f * sinf(f) * w, -.14f * w, .12f * sinf(f) * w); g3_v3(m->d, b->an * .5f - .24f * sinf(f) * w, -.10f * y0 - .74f * w, -.12f * sinf(f) * w);
    for (int k = 0; k < 2; k++) { float g = k ? 1 : -1, a = f + k * C3_PI, x = b->t * 3.4f + k * .4f, e[3] = {g * (2.4f + .5f * cosf(a)), 3.6f * cosf(a), 1.6f + 3.2f * sinf(a) * (sinf(a) > 0 ? -.75f : -1)}, q[3] = {g * (3.6f + .7f * sinf(x)), -2.6f + .5f * cosf(x), 2.0f + .7f * cosf(x)}; for (int i = 0; i < 3; i++) m->t[k][i] = q[i] * y0 + e[i] * w; g3_v3(m->kt[k], g * 1, .1f, -.5f);
        float dap = sinf(f * 3 + k * C3_PI), dn = sinf(b->t * 3.1f + k * C3_PI); g3_v3(m->c[k], g * 1.9f, m->p[1] - 5.2f * y0 + (-1.2f + 1.3f * dap) * w + .5f * dn * y0, m->p[2] + 1.1f * dn * y0 - 5.7f * w); m->ng[k] = .5f + .9f * w; m->xc[k] = g * .2f; }
}
/* cui nguoi cuu dong doi: goi phai quy, chan trai chong, hai tay an tung nhip */
static void g3_th_cuu(const g3bt *b, g3th *m) {
    float n = sinf(b->t * 7.2f), a = n > 0 ? n : 0; g3_th_goc(m); g3_v3(m->p, 0, 5.35f - .22f * a, -.9f); g3_v3(m->h, .10f, .30f, 0); g3_v3(m->l, -.06f, .24f + .05f * a, 0); g3_v3(m->n, -.04f, .20f + .05f * a, 0); g3_v3(m->d, .08f * g3_nh(b->t * .8f, b->hat), -.18f - .04f * a, .05f * g3_nh(b->t * .7f, b->hat + 3));
    g3_v3(m->c[0], -2.7f, 1.5f, 2.3f); g3_v3(m->c[1], 2.3f, 1.35f, -4.0f); m->ng[1] = 1.15f; g3_v3(m->kc[1], .25f, -.9f, 1); g3_v3(m->kc[0], -.35f, .2f, 1); for (int k = 0; k < 2; k++) { float g = k ? 1 : -1; g3_v3(m->t[k], -g * 2.6f, -3.6f - .9f * a, 3.9f); g3_v3(m->kt[k], g * 1, -.1f, -.4f); }
}
/* dat chan theo he hong (cac the nam, lan, treo) */
static void g3_chan_hong(g3th *m, int k, float x, float y, float z, float gx, float gy, float gz) { c3m r = c3_euler(m->h[0], m->h[1], m->h[2]); float v[3] = {x, y, z}, g[3] = {gx, gy, gz}, o[3]; c3_ap(&r, v, o); for (int i = 0; i < 3; i++) m->c[k][i] = m->p[i] + o[i]; c3_ap(&r, g, m->kc[k]); }
/* lan: thu nguoi thanh qua bong, cuon tron 1 vong qua vai */
static void g3_th_lan(const c3vai *S, g3th *m) {
    float q = nv_kep(S->tg / .52f, 0, 1), a = 2 * C3_PI * (q < .5f ? 1.8f * q * q + .1f * q : 1 - 1.8f * (1 - q) * (1 - q) - .1f * (1 - q)), u = c3_em(0, .32f, q) * (1 - c3_em(.74f, 1, q)); g3_th_goc(m); m->cham = 1;
    g3_v3(m->h, .10f * u, a, .12f * sinf(a)); g3_v3(m->l, 0, .50f * u, 0); g3_v3(m->n, 0, .52f * u, 0); g3_v3(m->d, 0, .40f * u, 0); g3_v3(m->p, 0, 7.6f - 1.6f * u + 3.5f * (1 - cosf(a)), -5.2f * sinf(a) * u);
    for (int k = 0; k < 2; k++) { float g = k ? 1 : -1; g3_chan_hong(m, k, g * 2.2f, -6.2f + 3.6f * u, .4f + 3.6f * u, g * .25f, .3f, 1); m->ng[k] = a + .55f * u; m->xc[k] = 0; g3_ve3(m->t[k], g * -.2f, -3.9f, 4.1f, u); g3_v3(m->kt[k], g * 1, -.2f, -.3f); }
}
/* chet: giat nguoi, nga ngua ra sau, nay nhe roi nam yen: lung sat dat, dau goi len, tay chan buong */
static void g3_th_chet(const c3vai *S, const g3bt *b, g3th *m) {
    float tg = S->tg, q = nv_kep(tg / .50f, 0, 1), e = q * q * (1.25f - .25f * q), r = nv_kep((tg - .50f) / .34f, 0, 1), nay = sinf(C3_PI * r) * (1 - r) * (tg > .5f), gi = c3_em(0, .10f, tg) * (1 - c3_em(.10f, .40f, tg)), h = b->hat & 1 ? 1 : -1; g3_th_goc(m); m->cham = c3_em(.45f, .9f, q);
    g3_v3(m->p, .4f * h * e, 7.92f - 5.3f * e * e + .9f * nay, -.4f * q - 4.6f * e); g3_v3(m->h, .12f * h * e, -.10f * gi - 1.50f * e + .16f * nay, .05f * h * e); g3_v3(m->l, .05f * h * e, -.16f * gi + .10f * e, 0); g3_v3(m->n, .06f * h * e, -.18f * gi + .14f * e - .10f * nay, 0); g3_v3(m->d, .55f * h * c3_em(.3f, 1, q), .20f * gi + .36f * e - .25f * nay, -.16f * h * e);
    for (int k = 0; k < 2; k++) { int thang = k == (h > 0); float g = k ? 1 : -1, l = 1 - e, *c = m->c[k]; g3_chan_hong(m, k, g * (thang ? 2.0f : 2.9f), thang ? -5.9f : -4.7f, thang ? -.9f : -1.2f, g * (thang ? .2f : .8f), 0, 1); c[0] = c[0] * e + g * 2.3f * l; c[1] = c[1] * e + 1.5f * l + 1.2f * sinf(C3_PI * q) * q; c[2] = c[2] * e + (k ? -.4f : .5f) * l; m->ng[k] = -1.35f * e; m->xc[k] = g * (.16f + .5f * e);
        g3_ve3(m->t[k], g * 3.8f, 1.5f, 2.6f, c3_em(0, .4f, q)); g3_ve3(m->t[k], g * 4.6f, thang ? 2.4f : -1.6f, -1.9f, c3_em(.5f, 1, q)); g3_ve3(m->kt[k], g * .3f, -1, -.2f, e); }
}
/* bi ha guc (chua chet): khuyu xuong, chong hai tay, bo cham tay no chan kia ; dung yen thi tho nang, dau guc guc */
static void g3_th_guc(const c3vai *S, const g3bt *b, g3th *m) {
    float q = c3_em(0, .42f, S->tg), v = c3_em(.12f, .7f, S->v), f = b->t * (.75f + .55f * S->v) * 5, s1 = sinf(f) * v, tho = sinf(b->t * 2.9f) * (1 - v); g3_th_goc(m); m->cham = q;
    g3_ve3(m->p, .35f * s1, 3.1f + .12f * tho, -3.6f, q); g3_v3(m->h, .10f * s1 * q, 1.32f * q, .08f * s1 * q); g3_v3(m->l, .08f * s1 * q, (-.24f + .02f * tho) * q, 0); g3_v3(m->n, .08f * s1 * q, (-.28f + .03f * tho) * q, -.06f * s1 * q); g3_v3(m->d, (-.20f * s1 + .25f * g3_nh(b->t * .35f, b->hat)) * q, (-.52f + .12f * (1 - v) + .05f * tho) * q, (.05f * s1 + .08f * g3_nh(b->t * .3f, b->hat + 9)) * q);
    for (int k = 0; k < 2; k++) { float g = k ? 1 : -1, e = sinf(f + k * C3_PI) * v, n = fmaxf(0, cosf(f + k * C3_PI)) * v, z = -e; g3_ve3(m->t[k], g * (1.1f + .5f * n), -3.2f + 1.2f * n + .3f * e, 3.6f + 1.4f * e, q); g3_ve3(m->kt[k], g * 1, -.4f, -.5f, q); g3_ve3(m->c[k], g * (2.4f + .9f * fmaxf(z, 0)), 1.35f, -9.0f + 1.9f * z, q); g3_ve3(m->kc[k], g * .8f, -.2f, .7f, q); m->ng[k] = 1.35f * q; m->xc[k] = g * .35f * q; }
}
/* dang du: hai tay nam day, nguoi dung dua duoi canh du ; vua nhay ra: nam sap dang tay chan, ngang dau nhin toi */
static void g3_th_du(const c3vai *S, const g3bt *b, g3th *m) {
    const c3ddu G_ = c3_dang_du(S); float t = b->t; g3_th_goc(m); g3_v3(m->p, 0, 8, 0); g3_v3(m->h, 0, G_.nga * 1.3f + .04f, -G_.lac * 1.5f); g3_v3(m->l, 0, .03f * sinf(t * 1.1f), -G_.lac * .4f); g3_v3(m->d, .35f * g3_nh(t * .3f, b->hat), .12f + .05f * sinf(t * 1.3f), G_.lac * .8f);
    for (int k = 0; k < 2; k++) { float g = k ? 1 : -1; g3_v3(m->t[k], g * 3.55f, 3.75f + .10f * sinf(t * 2.3f + k), 1.0f); g3_v3(m->kt[k], g * 1, -.35f, -.5f); g3_chan_hong(m, k, g * 2.0f, -5.5f + .3f * sinf(t * 1.7f + k * 2), .9f - k * .8f + .8f * sinf(t * 1.6f + k * 2.4f) - G_.nga * 6, g * .1f, .1f, 1); m->ng[k] = .50f + .15f * sinf(t * 1.6f + k * 2.4f + .6f); }
}
static void g3_th_roi(const g3bt *b, g3th *m) {
    float t = b->t, r = sinf(t * 1.3f); g3_th_goc(m); g3_v3(m->p, 0, 11 + .5f * sinf(t * 1.7f), -4.5f); g3_v3(m->h, 0, 1.28f, .12f * r); g3_v3(m->l, 0, -.10f, .04f * r); g3_v3(m->n, 0, -.12f, 0); g3_v3(m->d, .12f * r, -.62f, -.06f * r);
    for (int k = 0; k < 2; k++) { float g = k ? 1 : -1, x = .28f * sinf(t * 15 + k * 1.9f); g3_v3(m->t[k], g * 4.5f, 2.3f + x, -1.5f + x); g3_v3(m->kt[k], g * .5f, -1, -.1f); g3_chan_hong(m, k, g * 3.3f, -5.0f, -2.3f + 1.2f * x, g * .2f, -.2f, 1); m->ng[k] = 2.5f; m->xc[k] = g * .3f; }
}
/* thang tran: nhay len dam tay, dap dat nhun, lac nguoi */
static void g3_th_mung(const g3bt *b, g3th *m) {
    float t = b->t * 1.62f, i = floorf(t), f = t - i, n = f < .72f ? sinf(C3_PI * f / .72f) : 0, lun = f > .66f ? sinf(C3_PI * (f - .66f) / .34f) : 0, h = i * .5f - floorf(i * .5f) > .2f ? 1 : -1; g3_th_goc(m); g3_v3(m->p, 0, 7.92f + 3.6f * n - 1.5f * lun, 0); g3_v3(m->h, .16f * h * n, -.05f * n + .10f * lun, .05f * h * n); g3_v3(m->l, .06f * h * n, -.07f * n + .10f * lun, .05f * h * n); g3_v3(m->n, .08f * h * n, -.08f * n + .06f * lun, 0); g3_v3(m->d, -.14f * h * n, -.10f * n - .08f * lun, .10f * h);
    for (int k = 0; k < 2; k++) { int cao = k == (h > 0); float g = k ? 1 : -1; g3_v3(m->t[k], g * (4.3f - .3f * cao), .6f + (2.5f + 1.0f * cao) * n - 2.6f * lun, .9f + .8f * lun); g3_v3(m->kt[k], g * .9f, -.7f, -.4f); g3_v3(m->c[k], g * 2.4f, 1.5f + (3.2f + 1.5f * !cao) * n, (k ? -.4f : .4f) - 1.7f * !cao * n); m->ng[k] = .7f * n; }
}
/* ================================================================ khau sung + tay cam (sau khi da co than) */
/* sung dung yen / di: cheo truoc bung, nong ve ben trai ; giuong: kep nach phai, nong theo dung huong ngam. Ra khung sung B[18] va hai cho nam HS */
static void g3_cam_sung(c3vai *S, const c3quay *Q, const g3bt *b, float HS[2][3]) {
    c3bx *B = S->B; float w = b->w, gam = b->gam, rut = b->rut, cs = cosf(2 * C3_PI * (b->f - .10f)) * w, s2 = sinf(4 * C3_PI * b->f + .6f) * w, tho = sinf(b->t * 1.85f), G1[3] = {2.3f + .30f * cs, -2.8f + .28f * s2 * b->ch - .10f * tho * (1 - w), 4.1f}, G2[3] = {3.15f, -1.15f, 2.7f}, g1[3], g2[3];
    c3m R1 = c3_euler(-1.16f - .10f * rut + .10f * cs, -.06f - .22f * b->ch * w - .20f * rut + .05f * s2, -.20f), Rn = c3_euler(b->an, b->pit - .09f * Q->gk, 0), Ry = c3_ry(b->an), Rx = c3_rx(b->pit), Rg; R1 = c3_nhan(&B[X_NGUC].r, &R1); c3_ap(&B[X_NGUC].r, G1, g1); c3_ap(&Rx, G2, g2); { float z[3] = {g2[0], g2[1] - .95f, g2[2]}; c3_ap(&Ry, z, g2); }
    float fz[3], up[3], *Gd = B[18].p; for (int i = 0; i < 3; i++) { Gd[i] = B[X_NGUC].p[i] + g1[i] + (g2[i] - g1[i]) * gam; fz[i] = R1.c[2][i] + (Rn.c[2][i] - R1.c[2][i]) * gam; up[i] = R1.c[1][i] + (Rn.c[1][i] - R1.c[1][i]) * gam; } if (c3_chuanh(fz) < .05f) fz[2] = 1; c3_cheo(up, fz, Rg.c[0]); c3_chuanh(Rg.c[0]); c3_cheo(fz, Rg.c[0], Rg.c[1]); memcpy(Rg.c[2], fz, 12);
    for (int i = 0; i < 3; i++) Gd[i] -= fz[i] * 1.15f * Q->gk; B[18].r = Rg; float k = NV_SUNG_CO, tp[3] = {0, -1.75f * k, -1.0f * k}, tt[3] = {0, -.50f * k, (5.0f - .6f * gam) * k}, o[3]; c3_ap(&Rg, tt, o); for (int i = 0; i < 3; i++) HS[0][i] = Gd[i] + o[i]; c3_ap(&Rg, tp, o); for (int i = 0; i < 3; i++) HS[1][i] = Gd[i] + o[i];
}
/* ================================================================ dang ngam (may nhin nam ngay mat minh): khong ve nguoi, chi ve khau sung o goc phai duoi man, giat lui khi ban, lac nhe khi di */
#define D_NGAM1 20
static float g3_x1[12]; static int g3_co1, g3_su1;
static void g3_ngam1(int id, c3vai *S) {
    c3quay *Q = &c3_q[id]; if (!Q->co) { memset(Q, 0, sizeof *Q); Q->co = 1; Q->hien = 1; } if (g3_q[id].co) { memset(&g3_q[id], 0, sizeof g3_q[id]); Q->gam = 0; } Q->ttcu = D_THUONG; S->mat = S->ngam; S->thay = 0; g3_q[id].yc = S->y; g3_q[id].vy = c3_tien(g3_q[id].vy, 1, 9);          /* vy: sung dua len 0..1 */
    if (S->ban > Q->bancu + .25f) Q->vgk += S->sung == 1 ? 26 : 20; Q->bancu = S->ban; c3_loxo(&Q->gk, &Q->vgk, 0, 460, 25); if (Q->gk > 1.4f) Q->gk = 1.4f;
    float cy = cosf(K.yaw), sy = sinf(K.yaw), cp = cosf(K.pitch), sp = sinf(K.pitch), R[3] = {cy, 0, -sy}, U[3] = {-sy * sp, cp, -cy * sp}, D[3] = {sy * cp, sp, cy * cp}, w = c3_em(.2f, 3, S->v), p = S->pha * 2 * C3_PI, tx = K.W * .5f / K.F, ty = (K.H - K.cy) / K.F, z = .44f - .05f * Q->gk, len = g3_q[id].vy, co = .50f, x = tx * .43f * (.62f + .02f * sinf(p) * w), y = -ty * .43f * (.84f + .03f * cosf(2 * p) * w + .02f * sinf(K.t * 1.7f)) - .12f * (1 - len) * (1 - len);
    if (x > .125f) x = .125f; if (y < -.16f) y = -.16f; float a = atan2f(x, 9) + .035f, ca = cosf(a), sa = sinf(a), e = .05f * Q->gk - .25f * (1 - len), ce = cosf(e), se = sinf(e), F[3], N[3], G_[3]; for (int i = 0; i < 3; i++) { float f = D[i] * ca - R[i] * sa; G_[i] = R[i] * ca + D[i] * sa; F[i] = f * ce + U[i] * se; N[i] = U[i] * ce - f * se; }
    for (int i = 0; i < 3; i++) { g3_x1[i * 4] = G_[i] * co; g3_x1[i * 4 + 1] = N[i] * co; g3_x1[i * 4 + 2] = F[i] * co; g3_x1[i * 4 + 3] = K.C[i] + R[i] * x + U[i] * y + D[i] * z; S->nong[i] = g3_x1[i * 4 + 3] + F[i] * NV_SUNG_DAI[S->sung & 3] * co + N[i] * .04f * co; } g3_co1 = S->sung >= 0; g3_su1 = S->sung & 3;
}
/* ================================================================ 1 khung cua 1 nguoi: S->B[] don vi d, he nguoi (mat +z) ; S->mat = huong than */
static float g3_lo;          /* lo nhin quanh tam ngam tren canh cua minh: 0 tay khong, vua khi cam sung, ro khi ban */
/* huong than, nhip buoc, lo xo ; dien b */
static void g3_nhip_nguoi(int id, c3vai *S, g3bt *b) {
    c3quay *Q = &c3_q[id]; float dt = c3_dt, v = S->v; int tt = S->tt, du = tt == D_DU || tt == D_ROI, ban = S->wngam > .1f || S->ban > .02f; memset(b, 0, sizeof *b); b->hat = (uint32_t)id * 31u + 7; b->t = K.t + id * 2.37f; b->tayk = S->sung < 0 && tt == D_THUONG;
    /* than quay theo huong chay ; dang ngam, ban, du, cuu: theo huong nhin */ float huong = ban || du || tt == D_CUU ? S->ngam : v > .4f ? atan2f(S->vx, S->vz) : S->mat; if (tt == D_LAN && v > .5f) huong = atan2f(S->vx, S->vz); if (tt == D_CHET) huong = S->mat; { float k = dt * (ban ? 17 : 11), d = c3_gocgan(huong - S->mat); d *= k > 1 ? 1 : k; S->mat = c3_gocgan(S->mat + d); if (dt > .001f) g3_q[id].qua = c3_tien(g3_q[id].qua, fabsf(d) / dt, 9); }
    /* tren khong */ float dat = c3_cao(S->x, S->z), vy = dt > .001f ? (S->y - g3_q[id].yc) / dt : g3_q[id].vy; g3_q[id].yc = S->y; int khong = tt == D_THUONG && S->co > .16f && dat > -.9f; g3_q[id].vy = c3_tien(g3_q[id].vy, vy, 20); if (g3_q[id].tren && !khong) Q->vep -= nv_kep(-g3_q[id].vy * 9, 26, 62); g3_q[id].tren = khong; g3_q[id].kk = c3_tien(g3_q[id].kk, khong, khong ? 16 : 14); b->kk = g3_q[id].kk; b->len = c3_em(-1.5f, 2.0f, g3_q[id].vy);
    /* huong di trong he nguoi, nhip buoc: chan ngan nen buoc nhanh */ float c = cosf(S->mat), s = sinf(S->mat), l = sqrtf(S->vx * S->vx + S->vz * S->vz) + 1e-5f, ax = S->vx * c - S->vz * s, az = S->vx * s + S->vz * c; b->hx = ax / l; b->hz = az / l;
    /* hong xoay theo huong buoc. Di cheo ra sau quanh 107 do thi buoc toi hay buoc lui deu duoc: chon roi giu (hai moc khac nhau) va xoay dan, khong lat qua lai tung khung */ if (g3_q[id].nguoc ? b->hz > -.12f : b->hz < -.46f) g3_q[id].nguoc ^= 1; { float g = g3_q[id].nguoc ? -1 : 1, d = nv_kep(atan2f(b->hx * g, b->hz * g), -.95f, .95f); g3_q[id].goc = c3_tien(g3_q[id].goc, v > .2f ? d : 0, 13); g3_q[id].lui = c3_tien(g3_q[id].lui, g, 13); b->goc = g3_q[id].goc; b->lui = g3_q[id].lui; }
    b->w = c3_em(.15f, 1.0f, v) * (1 - b->kk); b->ch = c3_em(1.0f, 4.0f, v); b->rut = g3_q[id].ds = c3_tien(g3_q[id].ds, c3_em(6.2f, 7.2f, v), 6); b->xo = c3_em(1.2f, 4, g3_q[id].qua);
    /* chan chi dai 25 cm: 1,8 m/s da phai chay lon ton, buoc dai va nhanh thi ban chan moi khong truot tren dat */ float nhip = v < .15f ? 2.0f * b->xo : 1.35f + .42f * nv_kep(v, 0, 2.5f) + .12f * nv_kep(v - 2.5f, 0, 5.5f); if (g3_q[id].boi > .5f) nhip = .9f; g3_q[id].pha += dt * nhip; g3_q[id].pha -= floorf(g3_q[id].pha); b->f = g3_q[id].pha;
    /* lay da: tang toc thi do ve truoc, dung lai thi nga ra sau roi moi thang */ float gia = dt > .001f ? nv_kep((az - g3_q[id].vt) / dt, -40, 40) : 0; g3_q[id].vt = az; g3_q[id].gt = c3_tien(g3_q[id].gt, gia, 9); b->nga = b->hz * b->w * (.07f + .15f * b->ch + .13f * b->rut) + nv_kep(g3_q[id].gt * .011f, -.20f, .16f) * (1 - b->kk);
    /* dap dat, giat sung, dam */ if (tt != Q->ttcu) { if (Q->ttcu == D_DU && tt == D_THUONG) Q->vep -= 58; if (Q->ttcu == D_LAN) Q->vep -= 24; if (Q->ttcu == D_GUC && tt == D_THUONG) Q->day = .5f; Q->ttcu = tt; } c3_loxo(&Q->ep, &Q->vep, 0, 230, 17); Q->ep = nv_kep(Q->ep, -2.9f, 1.2f); if (Q->day > 0) Q->day -= dt;
    if (S->ban > Q->bancu + .25f) { if (b->tayk) { if (Q->dam < C3_DAM * .35f) { Q->dam = C3_DAM; Q->dtay ^= 1; } } else Q->vgk += S->sung == 1 ? 30 : 23; } Q->bancu = S->ban; c3_loxo(&Q->gk, &Q->vgk, 0, 460, 25); if (Q->gk > 1.4f) Q->gk = 1.4f; if (Q->dam > 0) Q->dam -= dt; if (!b->tayk) Q->dam = 0;
    /* trung dan: giat nguoi 1 cai, nghieng ngau nhien */ if (S->gt > g3_q[id].gtc + .3f && tt != D_CHET) { uint32_t r = g3_bam((uint32_t)(K.t * 997) + b->hat); g3_q[id].vgtx -= 3.2f; g3_q[id].vgtz += (r & 1 ? 3.0f : -3.0f) * (.5f + (r >> 8 & 255) / 512.0f); } g3_q[id].gtc = S->gt; c3_loxo(&g3_q[id].gtx, &g3_q[id].vgtx, 0, 210, 15); c3_loxo(&g3_q[id].gtz, &g3_q[id].vgtz, 0, 210, 15);
    Q->gam = c3_tien(Q->gam, ban && S->sung >= 0, ban ? 20 : 5); b->gam = Q->gam * Q->gam * (3 - 2 * Q->gam); g3_q[id].pit = c3_tien(g3_q[id].pit, -S->doc, 30); b->pit = g3_q[id].pit; b->an = c3_gocgan(S->ngam - S->mat); g3_q[id].boi = c3_tien(g3_q[id].boi, tt == D_THUONG && dat < -.78f && S->y < -.55f, 5);
    /* toc, vat ao tre theo chuyen dong */ c3_loxo(&g3_q[id].nx, &g3_q[id].ax, -ax * .34f - S->toc2 * 1.2f, 70, 8); c3_loxo(&g3_q[id].nz, &g3_q[id].az, -az * .42f, 70, 8);
}
/* dien the theo trang thai */
static void g3_the(int id, const c3vai *S, const g3bt *b, g3th *m) {
    const c3quay *Q = &c3_q[id]; switch (S->tt) { case D_LAN: g3_th_lan(S, m); return; case D_CHET: g3_th_chet(S, b, m); return; case D_GUC: g3_th_guc(S, b, m); return; case D_DU: g3_th_du(S, b, m); return; case D_ROI: g3_th_roi(b, m); return; case D_MUNG: g3_th_mung(b, m); return; case D_CUU: g3_th_cuu(b, m); return; }
    g3_th_dung(S, Q, b, m); g3_q[id].bn = c3_tien(g3_q[id].bn, b->tayk && (S->wngam > .1f || Q->dam > 0), 12); if (g3_q[id].bn > .01f) g3_th_dam(id, Q, b, m, g3_q[id].bn); if (c3_sanh && S->sung < 0 && S->tg > .01f) { g3th q = *m; g3_th_sanh(b, m); if (S->tg < .99f) g3_tron_the(m, &q, S->tg); }          /* tg (Java gui): 0 = dang xoay ngam thi dung yen, 1 = tu do cu dong */ if (g3_q[id].boi > .01f) { g3th q = *m; g3_th_boi(b, m, -S->y / NV_TI); g3_tron_the(m, &q, g3_q[id].boi); }
}
/* doi trang thai: tron tu the dang hien. Goc cua the cu quy ve gan the moi (lan du 1 vong = 0) */
static void g3_doi_the(int id, int tt, g3th *m, int moi) {
    if (tt != g3_q[id].tt) { static const float LAU[8] = {.22f, .07f, .06f, .30f, .30f, .18f, .10f, .24f}; int cu = g3_q[id].tt; g3_q[id].tron = g3_q[id].tron0 = cu == D_GUC && tt == D_THUONG ? .52f : cu == D_LAN ? .13f + .20f * fabsf(c3_gocgan(g3_q[id].hi.h[1])) / C3_PI : LAU[tt & 7]; g3_q[id].tt = tt; g3th *u = &g3_q[id].cu; *u = g3_q[id].hi; u->h[1] = c3_gocgan(u->h[1]); for (int k = 0; k < 2; k++) { u->ng[k] = c3_gocgan(u->ng[k]); if (tt == D_ROI && u->ng[k] < 0) u->ng[k] = 0; } }
    if (g3_q[id].tron > 0 && !moi) { float k = c3_em(0, 1, 1 - g3_q[id].tron / g3_q[id].tron0), om = m->om; g3_tron_the(m, &g3_q[id].cu, k); m->om = om; if (g3_q[id].tron0 > .5f) { m->p[1] -= 1.4f * sinf(C3_PI * k); m->l[1] += .25f * sinf(C3_PI * k); }          /* chong goi dung day */ g3_q[id].tron -= c3_dt; } g3_q[id].hi = *m;
}
/* mat dat duoi tung ban chan (dung tren suon doc: chan nao cung cham dat, nguoi ha xuong theo chan thap) */
static void g3_chan_dat(int id, c3vai *S, const g3th *m, float *lech, float HS[2][3]) {
    float dat = c3_cao(S->x, S->z), ha = 0; if (S->tt == D_THUONG && !c3_sanh && S->co < .10f && fabsf(S->y - dat) < .12f && g3_q[id].boi < .1f) { float c = cosf(S->mat), s = sinf(S->mat); for (int k = 0; k < 2; k++) { float x = m->c[k][0] * NV_TI, z = m->c[k][2] * NV_TI; lech[k] = nv_kep((c3_cao(S->x + x * c + z * s, S->z - x * s + z * c) - dat) / NV_TI, -2.6f, 2.6f); if (lech[k] < ha) ha = lech[k]; } }
    float h = g3_q[id].dat = c3_tien(g3_q[id].dat, ha * .8f, 14); if (h < -.01f) { for (int i = 0; i <= X_DAU; i++) S->B[i].p[1] += h; S->B[18].p[1] += h; HS[0][1] += h; HS[1][1] += h; }
}
static void g3_dang(int id, c3vai *S) {
    if (S->tt == D_NGAM1) { g3_ngam1(id, S); return; } if (S->loai == 100) g3_lo = c3_tien(g3_lo, S->sung < 0 || S->tt != D_THUONG ? 0 : S->wngam > .1f || S->ban > .02f ? .93f : .38f, 7);
    c3quay *Q = &c3_q[id]; if (!nv_M.nb) nv_xuong_goc(); int moi = !Q->co || !g3_q[id].co; if (moi) { memset(Q, 0, sizeof *Q); Q->co = 1; Q->hien = 1; Q->ttcu = S->tt; memset(&g3_q[id], 0, sizeof g3_q[id]); g3_q[id].co = 1; g3_q[id].yc = S->y; g3_q[id].tt = S->tt; g3_q[id].pit = -S->doc; g3_q[id].lui = 1; S->mat = S->ngam; }
    g3bt b; g3th m; g3_nhip_nguoi(id, S, &b); g3_the(id, S, &b, &m); const int tt = S->tt;
    int cs = S->sung >= 0 && tt == D_THUONG && Q->day <= .1f && g3_q[id].boi < .4f; S->thay = cs; if (moi) g3_q[id].om = cs; g3_q[id].om = c3_tien(g3_q[id].om, cs, cs ? 13 : 11); m.om = nv_kep(g3_q[id].om * 1.04f - .02f, 0, 1); g3_doi_the(id, tt, &m, moi);
    /* giat nguoi (trung dan), giat sung */ float gx = g3_q[id].gtx, gz = g3_q[id].gtz; m.l[1] += gx * .9f; m.n[1] += gx * .8f - .07f * Q->gk; m.l[2] += gz * .5f; m.n[2] += gz * .5f; m.d[1] -= gx * .9f; m.d[2] -= gz * .3f; m.p[2] += gx * 2 - .22f * Q->gk; g3_q[id].xoay = tt == D_THUONG ? .96f * b.gam : 0;
    c3bx *B = S->B; float HS[2][3] = {{0}}, lech[2] = {0, 0}; g3_than(S, &m); g3_cam_sung(S, Q, &b, HS); g3_chan_dat(id, S, &m, lech, HS); g3_tay_chan(S, &m, HS, lech);
    /* nam, lan: vua cham dat (khong lun, khong lo lung) */ if (m.cham > 0) { float d = g3_day_nguoi(B), n = -d * m.cham; if (d + n < 0) n = -d; for (int i = 0; i < X_HET; i++) B[i].p[1] += n; }
    /* vat ao, vay */ { float t = b.t, nx = nv_kep(g3_q[id].nx, -4.5f, 4.5f), nz = nv_kep(g3_q[id].nz, -4.5f, 4.5f), s1 = sinf(2 * C3_PI * b.f) * b.w; c3m q = c3_euler(.05f * sinf(t * 1.7f), nv_kep(.12f + nz * .10f - .05f * sinf(t * 3.1f), -.2f, 1.1f), nx * .05f); c3_con(&nv_M, B, X_AOC, &q); q = c3_euler(0, nv_kep(-nz * .045f, -.30f, .30f) + .05f * sinf(4 * C3_PI * b.f) * b.w, nv_kep(nx * .05f, -.25f, .25f) + .05f * s1); c3_con(&nv_M, B, X_VAY, &q); }
    /* nong sung ra the gioi */ { float c = cosf(S->mat), s = sinf(S->mat), n[3] = {0, .04f / NV_TI, S->sung >= 0 ? NV_SUNG_DAI[S->sung & 3] * NV_SUNG_CO / NV_TI : 9}, o[3]; c3_ap(&B[18].r, n, o); for (int k = 0; k < 3; k++) o[k] = (o[k] + B[18].p[k]) * NV_TI; S->nong[0] = S->x + o[0] * c + o[2] * s; S->nong[1] = S->y + o[1]; S->nong[2] = S->z - o[0] * s + o[2] * c; }
}
