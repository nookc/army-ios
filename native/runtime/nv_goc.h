/* nv_goc.h - do nghe dung nhan vat 3D tu hinh 2D cua game (g3nv.c): anh, phong to sac net, tam hinh chung, luoi, boc luoi.
 * Don vi: 1 diem logic cua game ("d") ; NV_TI met / d. He hinh: X phai man, Y len, Z ve phia nguoi xem. He nguoi: x = -X (mat nhin ra truoc = +z). */
#define NV_TI .0405f
#define NV_LUOI 2                                     /* o luoi hinh: 2 / d */
enum { NO_DAU, NO_MAT, NO_TOC, NO_MU, NO_KINH, NO_AO, NO_QUAN, NO_TIM, NO_HET };
static const uint8_t NV_ORONG[NO_HET] = {64, 64, 128, 128, 80, 96, 96, 128};
#define NV_OTONG 784
#define NV_OCAO 84
#define NV_OCHAN 76
typedef struct { float r, g, b, a; } nvm;             /* mau thang (khong nhan do trong), a 0..1 */
/* 4 so di cung nhau (SSE, NEON), cung cach nam trong bo nho nhu nvm. aligned(4): malloc cua may 32 bit chi hua can hang 8 byte, doc kieu can hang 16 la sap */
typedef float nv4 __attribute__((vector_size(16), aligned(4))); typedef int32_t nvi4 __attribute__((vector_size(16), aligned(4)));
#define NV4(p) (*(const nv4 *)(const void *)(p))
static inline nv4 nv4_nho(nv4 a, nv4 b) { nvi4 m = a < b; return (nv4)(((nvi4)a & m) | ((nvi4)b & ~m)); }
static inline nv4 nv4_to(nv4 a, nv4 b) { nvi4 m = a > b; return (nv4)(((nvi4)a & m) | ((nvi4)b & ~m)); }
typedef struct { int w, h; float k, x0, y1; nvm *p; } nvanh;     /* diem (i, j) nam o x = x0 + (i + .5) / k, y = y1 - (j + .5) / k */
static void nv_bo(nvanh *a) { free(a->p); a->p = 0; }
static nvanh nv_tao(int w, int h, float k, float x0, float y1) { if (w < 1) w = 1; if (h < 1) h = 1; /* hinh la (mon do 1 diem, nam ngoai o) co the tinh ra canh am */ nvanh a = {w, h, k, x0, y1, (nvm *)calloc((size_t)w * h, sizeof(nvm))}; return a; }
static inline float nv_kep(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float nv_em(float a, float b, float x) { x = nv_kep((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static inline nvm nv_lay(const nvanh *a, float x, float y) {      /* noi suy, ria keo dai ; mau nhan do trong roi chia lai */
    float u = (x - a->x0) * a->k - .5f, v = (a->y1 - y) * a->k - .5f; u = nv_kep(u, 0, a->w - 1.001f); v = nv_kep(v, 0, a->h - 1.001f); int i = (int)u, j = (int)v; float f = u - i, g = v - j; const nvm *p = a->p + (size_t)j * a->w + i, *q = p + (j + 1 < a->h ? a->w : 0); int d = i + 1 < a->w;
    float A = p->a + 1e-4f, B = p[d].a + 1e-4f, C = q->a + 1e-4f, D = q[d].a + 1e-4f, w0 = (1 - f) * (1 - g) * A, w1 = f * (1 - g) * B, w2 = (1 - f) * g * C, w3 = f * g * D, t = w0 + w1 + w2 + w3; nv4 z = (NV4(p) * w0 + NV4(p + d) * w1 + NV4(q) * w2 + NV4(q + d) * w3) * (1 / t); nvm o; memcpy(&o, &z, 16); o.a = t - 1e-4f; return o;
}
/* ---- mat na 2D tren luoi NV_LUOI / d, goc o tam dau */
typedef struct { int w, h; float x0, y0; float *p; } nvl;      /* o (i, j): x = x0 + i / LUOI, y = y0 + j / LUOI (j len tren) */
static nvl nvl_tao(int w, int h, float x0, float y0) { nvl a = {w, h, x0, y0, (float *)calloc((size_t)w * h, 4)}; return a; }
static inline float nvl_lay(const nvl *a, float x, float y) { float u = (x - a->x0) * NV_LUOI, v = (y - a->y0) * NV_LUOI; u = nv_kep(u, 0, a->w - 1.001f); v = nv_kep(v, 0, a->h - 1.001f); int i = (int)u, j = (int)v; float f = u - i, g = v - j; const float *p = a->p + j * a->w + i, *q = p + a->w; return (p[0] + (p[1] - p[0]) * f) * (1 - g) + (q[0] + (q[1] - q[0]) * f) * g; }
/* khoang cach co dau (duong = trong) tu mat na 0/1, don vi d ; quet 2 luot 8 huong */
static void nvl_xa(const uint8_t *m, nvl *d) {
    int w = d->w, h = d->h; float L = 1.0f / NV_LUOI, C = 1.4142f * L; float *a = (float *)malloc((size_t)w * h * 4), *b = (float *)malloc((size_t)w * h * 4);
    for (int k = 0; k < 2; k++) { float *o = k ? b : a; for (int i = 0; i < w * h; i++) o[i] = (m[i] != 0) == !k ? 1e6f : 0;
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { float v = o[j * w + i]; if (v == 0) continue; if (i && o[j * w + i - 1] + L < v) v = o[j * w + i - 1] + L; if (j) { const float *q = o + (j - 1) * w + i; if (q[0] + L < v) v = q[0] + L; if (i && q[-1] + C < v) v = q[-1] + C; if (i < w - 1 && q[1] + C < v) v = q[1] + C; } else if (!k && L < v) v = L; if ((!i || i == w - 1) && !k && L < v) v = L; o[j * w + i] = v; }
        for (int j = h - 1; j >= 0; j--) for (int i = w - 1; i >= 0; i--) { float v = o[j * w + i]; if (v == 0) continue; if (i < w - 1 && o[j * w + i + 1] + L < v) v = o[j * w + i + 1] + L; if (j < h - 1) { const float *q = o + (j + 1) * w + i; if (q[0] + L < v) v = q[0] + L; if (i && q[-1] + C < v) v = q[-1] + C; if (i < w - 1 && q[1] + C < v) v = q[1] + C; } else if (!k && L < v) v = L; o[j * w + i] = v; } }
    for (int i = 0; i < w * h; i++) d->p[i] = m[i] ? a[i] - .5f * L : -(b[i] - .5f * L); free(a); free(b);
}
/* thoi phong: giai Poisson trong mat na (bien = 0) -> u ; be day nua = can(u) ; ngoai mat na: am dan theo khoang cach */
static void nvl_phong(const uint8_t *m, const nvl *d, nvl *u) {
    int w = d->w, h = d->h; float H2 = 3.0f / (NV_LUOI * NV_LUOI) * .25f, om = 1.82f; memset(u->p, 0, (size_t)w * h * 4); for (int i = 0; i < w * h; i++) if (m[i]) u->p[i] = d->p[i] * 4;
    for (int l = 0; l < 110; l++) for (int c = 0; c < 2; c++) for (int j = 1; j < h - 1; j++) { float *q = u->p + j * w; const uint8_t *z = m + j * w; for (int i = 1 + ((j + c) & 1); i < w - 1; i += 2) if (z[i]) { float g = (q[i - 1] + q[i + 1] + q[i - w] + q[i + w]) * .25f + H2; q[i] += (g - q[i]) * om; } }
    for (int i = 0; i < w * h; i++) if (!m[i]) u->p[i] = d->p[i] * 5.0f - .2f;
}
/* bo manh roi: giu manh lon nhat va manh >= ti le ; tra ve so manh nho da bo (hat lap lanh) */
static int nv_loc(uint8_t *m, int w, int h, float ti, float itnhat, int *tong) {
    int *nh = (int *)calloc((size_t)w * h, 4), *hd = (int *)malloc((size_t)w * h * 4), n = 0, dt[512], mx = 0, bo = 0; for (int i = 0; i < w * h; i++) if (m[i] && !nh[i] && n < 511) { int a = 0, b = 0; hd[b++] = i; nh[i] = ++n; while (a < b) { int p = hd[a++], x = p % w, y = p / w; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int X = x + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; int q = Y * w + X; if (m[q] && !nh[q]) { nh[q] = n; hd[b++] = q; } } } dt[n] = b; if (b > mx) mx = b; }
    int s = 0; for (int i = 1; i <= n; i++) if (dt[i] < mx * ti || dt[i] < itnhat) bo++; for (int i = 0; i < w * h; i++) { if (nh[i] && (dt[nh[i]] < mx * ti || dt[nh[i]] < itnhat)) m[i] = 0; s += m[i] != 0; if (m[i] && !nh[i]) m[i] = 0; } free(nh); free(hd); if (tong) *tong = s; return bo;
}
/* ---- lam sach mau: bo net vien den o mep, loang mau ben trong ra ngoai (keo - day qua cac tang thu nho). Diem tin duoc: (mau, 1), con lai 0 ; thu nho = trung binh cac diem tin duoc, di nguoc len thi lap cho trong bang tang nho hon */
static void nv_loang(nvanh *a, const uint8_t *tin) {        /* tin[i] = 1: mau dung duoc */
    int w = a->w, h = a->h, nt = 1; nv4 *T[12]; int W[12], H[12]; const nv4 khong = {0, 0, 0, 0}; T[0] = 0; W[0] = w; H[0] = h;
    for (; nt < 11 && (W[nt - 1] > 1 || H[nt - 1] > 1); nt++) { int X = (W[nt - 1] + 1) / 2, Y = (H[nt - 1] + 1) / 2, sw = W[nt - 1], sh = H[nt - 1]; W[nt] = X; H[nt] = Y; nv4 *o = T[nt] = (nv4 *)malloc((size_t)X * Y * 16); if (!o) break;
        for (int j = 0; j < Y; j++, o += X) { int j2 = j * 2 + 1 < sh; if (nt == 1) { const nvm *p = a->p + (size_t)(j * 2) * sw, *q = p + sw; const uint8_t *t = tin + (size_t)(j * 2) * sw, *u = t + sw; for (int i = 0; i < X; i++) { int e = i * 2, f = e + 1 < sw; nv4 s = khong; float n = 0; if (t[e]) { s += NV4(p + e); n++; } if (f && t[e + 1]) { s += NV4(p + e + 1); n++; } if (j2) { if (u[e]) { s += NV4(q + e); n++; } if (f && u[e + 1]) { s += NV4(q + e + 1); n++; } } if (n > 0) { s *= 1 / n; s[3] = 1; } o[i] = s; } }
            else { const nv4 *p = T[nt - 1] + (size_t)(j * 2) * sw, *q = p + sw; for (int i = 0; i < X; i++) { int e = i * 2, f = e + 1 < sw; nv4 s = p[e]; if (f) s += p[e + 1]; if (j2) { s += q[e]; if (f) s += q[e + 1]; } float n = s[3]; if (n > 1) s *= 1 / n; o[i] = s; } } } }
    for (int l = nt - 2; l >= 0; l--) { const nv4 *s = T[l + 1]; int X = W[l + 1], Y = H[l + 1]; for (int j = 0; j < H[l]; j++) { float v = nv_kep((j + .5f) * .5f - .5f, 0, Y - 1); int y = (int)v; float g = v - y; const nv4 *A = s + (size_t)y * X, *C = y + 1 < Y ? A + X : A; nv4 *o = l ? T[l] + (size_t)j * W[l] : (nv4 *)(void *)(a->p + (size_t)j * w); const uint8_t *t = l ? 0 : tin + (size_t)j * w;
        for (int i = 0; i < W[l]; i++) { if (t ? t[i] : o[i][3] > 0) continue; float u = nv_kep((i + .5f) * .5f - .5f, 0, X - 1); int x = (int)u, x1 = x + 1 < X ? x + 1 : x; float f = u - x; nv4 m = A[x] + (A[x1] - A[x]) * f, k = C[x] + (C[x1] - C[x]) * f; m += (k - m) * g; m[3] = l ? 1 : o[i][3]; o[i] = m; } } }
    for (int l = 1; l < nt; l++) free(T[l]);
}
static inline float nv_sang(const nvm *p) { return p->r * .30f + p->g * .59f + p->b * .11f; }
/* net vien = diem cach mep < day (d) va toi han so voi trung binh ben trong */
static uint8_t *nv_tin(const nvanh *a, float day, float toi) {
    int w = a->w, h = a->h; uint8_t *t = (uint8_t *)calloc((size_t)w * h, 1); float *d = (float *)malloc((size_t)w * h * 4); float L = 1 / a->k; for (int i = 0; i < w * h; i++) d[i] = a->p[i].a > .5f ? 1e6f : 0;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { float *q = d + (size_t)j * w + i; if (*q == 0) continue; float v = *q; if (!i || !j) v = L; if (i && q[-1] + L < v) v = q[-1] + L; if (j && q[-w] + L < v) v = q[-w] + L; if (i && j && q[-w - 1] + 1.414f * L < v) v = q[-w - 1] + 1.414f * L; if (i < w - 1 && j && q[-w + 1] + 1.414f * L < v) v = q[-w + 1] + 1.414f * L; *q = v; }
    for (int j = h - 1; j >= 0; j--) for (int i = w - 1; i >= 0; i--) { float *q = d + (size_t)j * w + i; if (*q == 0) continue; float v = *q; if (i == w - 1 || j == h - 1) v = L; if (i < w - 1 && q[1] + L < v) v = q[1] + L; if (j < h - 1 && q[w] + L < v) v = q[w] + L; if (i < w - 1 && j < h - 1 && q[w + 1] + 1.414f * L < v) v = q[w + 1] + 1.414f * L; if (i && j < h - 1 && q[w - 1] + 1.414f * L < v) v = q[w - 1] + 1.414f * L; *q = v; }
    double s = 0; int n = 0; for (int i = 0; i < w * h; i++) if (d[i] > day * 1.3f) { s += nv_sang(a->p + i); n++; } if (n < 12) { s = 0; n = 0; for (int i = 0; i < w * h; i++) if (d[i] > 0) { s += nv_sang(a->p + i); n++; } } float tb = n ? (float)(s / n) : .5f;
    /* sat mep: chi tin diem cung mau voi phan trong ngay canh do (bo net vien den, bo vien mau da / nen lem vao) */
    int nt = 0; for (int i = 0; i < w * h; i++) { t[i] = d[i] >= day; nt += t[i]; } nvanh F = *a; F.p = 0; if (nt > 60) { F.p = (nvm *)malloc((size_t)w * h * sizeof(nvm)); memcpy(F.p, a->p, (size_t)w * h * sizeof(nvm)); nv_loang(&F, t); }
    nt = 0; for (int i = 0; i < w * h; i++) { const nvm *p = a->p + i, *q = F.p + i; if (!t[i] && d[i] > day * .22f) t[i] = F.p ? fabsf(p->r - q->r) + fabsf(p->g - q->g) + fabsf(p->b - q->b) < .40f : d[i] > day * .30f && nv_sang(p) > tb * toi; nt += t[i]; } free(F.p); if (nt < 20) for (int i = 0; i < w * h; i++) t[i] = d[i] > 0; free(d); return t;
}
/* ---- phong to sac net. Hinh game la hinh diem (hoac ban net x4): keo to len thi mep bi nhoe. Catmull-Rom len K diem / d roi 3 luot "day diem lay mau ra xa mep": mep gon lai nhu net ve,
 * khong loang thanh dom nhu loc xung. le = le trong quanh hinh (d). Tra anh da cat sat phan co hinh (p = 0 neu hinh rong).
 * Viec nang nhat luc dung 1 nguoi. Do lech cua diem lay mau (truong muot) tinh o nua co ; keo diem anh thi lam du co nhung bo qua o 8 x 8 phang hoac trong */
static int nv_gauss(float *g, float s) { int r = (int)ceilf(s * 2.6f); if (r > 24) r = 24; float tg = 0; for (int i = 0; i <= r; i++) { g[i] = expf(-.5f * i * i / (s * s)); tg += i ? 2 * g[i] : g[i]; } for (int i = 0; i <= r; i++) g[i] /= tg; return r; }
/* lam mo Gauss 4 kenh, tai cho ; t: 1 hang + (2r + 1) hang tam (w * (2r + 2) + 2r o) */
static void nv_mo4n(nv4 *a, nv4 *t, int w, int h, float s) {
    float g[25]; int r = nv_gauss(g, s), n = 2 * r + 1; nv4 *H = t + w + 2 * r; for (int j = 0; j < h + r; j++) { nv4 *q = H + (size_t)(j % n) * w;
        if (j < h) { nv4 *z = t + r; memcpy(z, a + (size_t)j * w, (size_t)w * 16); for (int e = 1; e <= r; e++) { z[-e] = z[0]; z[w - 1 + e] = z[w - 1]; } for (int i = 0; i < w; i++) { nv4 o = z[i] * g[0]; for (int e = 1; e <= r; e++) o += (z[i - e] + z[i + e]) * g[e]; q[i] = o; } }
        int c = j - r; if (c < 0) continue; nv4 *o = a + (size_t)c * w; const nv4 *p = H + (size_t)(c % n) * w; for (int i = 0; i < w; i++) o[i] = p[i] * g[0];
        for (int e = 1; e <= r; e++) { int u = c - e < 0 ? 0 : c - e, d = c + e >= h ? h - 1 : c + e; const nv4 *x = H + (size_t)(u % n) * w, *y = H + (size_t)(d % n) * w; for (int i = 0; i < w; i++) o[i] += (x[i] + y[i]) * g[e]; } }
}
/* lam mo Gauss 4 kenh a -> b (duoc trung nhau) ; t khong dung. Hai cach goi: nv_mo4(a, b, t, w, h, s) va tai cho nv_mo4(a, t, w, h, s) */
#define NV_MO4_(a, b, c, d, e, f, N, ...) N
#define nv_mo4(...) NV_MO4_(__VA_ARGS__, nv_mo4a, nv_mo4n, 0)(__VA_ARGS__)
static void nv_mo4a(const nv4 *a, nv4 *b, nv4 *t, int w, int h, float s) { (void)t; nv4 *z = (nv4 *)malloc((size_t)(w * 50 + 64) * 16); if (a != b) memcpy(b, a, (size_t)w * h * 16); if (z) nv_mo4n(b, z, w, h, s); free(z); }
/* lam mo Gauss 1 kenh a -> b (duoc trung nhau) ; t: w * h o tam */
static void nv_mo1(const float *a, float *b, float *t, int w, int h, float s) {
    float g[25]; int r = nv_gauss(g, s); for (int j = 0; j < h; j++) { const float *restrict p = a + (size_t)j * w; float *restrict q = t + (size_t)j * w; if (w <= 2 * r) { for (int i = 0; i < w; i++) { float o = p[i] * g[0]; for (int e = 1; e <= r; e++) o += (p[i - e < 0 ? 0 : i - e] + p[i + e >= w ? w - 1 : i + e]) * g[e]; q[i] = o; } continue; }
        for (int i = r; i < w - r; i++) q[i] = p[i] * g[0]; for (int e = 1; e <= r; e++) { float k = g[e]; for (int i = r; i < w - r; i++) q[i] += (p[i - e] + p[i + e]) * k; } for (int c = 0; c < 2 * r; c++) { int i = c < r ? c : w - 2 * r + c; float o = p[i] * g[0]; for (int e = 1; e <= r; e++) o += (p[i - e < 0 ? 0 : i - e] + p[i + e >= w ? w - 1 : i + e]) * g[e]; q[i] = o; } }
    for (int j = 0; j < h; j++) { float *restrict q = b + (size_t)j * w; const float *restrict p = t + (size_t)j * w; for (int i = 0; i < w; i++) q[i] = p[i] * g[0]; for (int e = 1; e <= r; e++) { const float *restrict x = t + (size_t)(j - e < 0 ? 0 : j - e) * w, *restrict y = t + (size_t)(j + e >= h ? h - 1 : j + e) * w; float k = g[e]; for (int i = 0; i < w; i++) q[i] += (x[i] + y[i]) * k; } }
}
static void nv_no1(const float *a, float *b, float *t, int w, int h, int r) {          /* gia tri lon nhat trong o vuong canh 2r + 1 */
    for (int j = 0; j < h; j++) { const float *restrict p = a + (size_t)j * w; float *restrict q = t + (size_t)j * w; memcpy(q, p, (size_t)w * 4); for (int e = 1; e <= r && e < w; e++) { for (int i = e; i < w; i++) q[i] = p[i - e] > q[i] ? p[i - e] : q[i]; for (int i = 0; i < w - e; i++) q[i] = p[i + e] > q[i] ? p[i + e] : q[i]; } }
    for (int j = 0; j < h; j++) { float *restrict q = b + (size_t)j * w; memcpy(q, t + (size_t)j * w, (size_t)w * 4); for (int e = -r; e <= r; e++) { int y = j + e; if (!e || y < 0 || y >= h) continue; const float *restrict p = t + (size_t)y * w; for (int i = 0; i < w; i++) q[i] = p[i] > q[i] ? p[i] : q[i]; } }
}
static inline void nv_he_cr(float t, float *w) { float a = t * t, b = a * t; w[0] = -.5f * b + a - .5f * t; w[1] = 1.5f * b - 2.5f * a + 1; w[2] = -1.5f * b + 2 * a + .5f * t; w[3] = .5f * b - .5f * a; }
/* phong to Catmull-Rom vung [X0, X0 + W / K) x (Y1 - H / K, Y1], mau nhan do trong */
static nv4 *nv_keo_to(const nvanh *a, float K, float X0, float Y1, int W, int H) {
    int j0 = (int)floorf((a->y1 - Y1) * a->k) - 2, j1 = (int)ceilf((a->y1 - Y1 + H / K) * a->k) + 2; if (j0 < 0) j0 = 0; if (j1 > a->h) j1 = a->h; int hs = j1 - j0; if (hs < 1) return 0; nv4 *A = (nv4 *)malloc((size_t)W * H * 16), *R = (nv4 *)malloc((size_t)W * hs * 16), *S = (nv4 *)malloc((size_t)(a->w + 8) * 16); int *X = (int *)malloc((size_t)W * 4); float (*C)[4] = (float (*)[4])malloc((size_t)W * 16);
    if (!A || !R || !S || !X || !C) { free(A); free(R); free(S); free(X); free(C); return 0; }
    for (int i = 0; i < W; i++) { float u = (X0 + (i + .5f) / K - a->x0) * a->k - .5f; int x = (int)floorf(u); nv_he_cr(u - x, C[i]); if (x < -3 || x > a->w + 1) { x = -3; memset(C[i], 0, 16); } X[i] = x + 3; }
    memset(S, 0, (size_t)(a->w + 8) * 16); for (int j = 0; j < hs; j++) { const nvm *p = a->p + (size_t)(j + j0) * a->w; nv4 *q = R + (size_t)j * W, *s = S + 4; for (int i = 0; i < a->w; i++) { float al = p[i].a; nv4 v = {p[i].r, p[i].g, p[i].b, 1}; s[i] = v * al; } for (int i = 0; i < W; i++) { const nv4 *m = S + X[i]; const float *c = C[i]; q[i] = m[0] * c[0] + m[1] * c[1] + m[2] * c[2] + m[3] * c[3]; } }
    const nv4 khong = {0, 0, 0, 0}, mot = {1, 1, 1, 1}; for (int j = 0; j < H; j++) { float v = (a->y1 - (Y1 - (j + .5f) / K)) * a->k - .5f, c[4]; int y = (int)floorf(v); nv_he_cr(v - y, c); nv4 *restrict q = A + (size_t)j * W; memset(q, 0, (size_t)W * 16); for (int e = 0; e < 4; e++) { int z = y + e - 1 - j0; if (z < 0 || z >= hs) continue; const nv4 *restrict r = R + (size_t)z * W; float k = c[e]; for (int i = 0; i < W; i++) q[i] += r[i] * k; }
        for (int i = 0; i < W; i++) { nv4 z = nv4_to(q[i], khong); float al = z[3] < 1 ? z[3] : 1; nv4 m = {al, al, al, 1}; q[i] = nv4_nho(nv4_nho(z, m), mot); } }
    free(R); free(S); free(X); free(C); return A;
}
static nvanh nv_net(const nvanh *a, float K, float le) {
    nvanh o = {0, 0, K, 0, 0, 0}; int x0 = a->w, x1 = -1, y0 = a->h, y1 = -1; for (int j = 0; j < a->h; j++) { const nvm *p = a->p + (size_t)j * a->w; for (int i = 0; i < a->w; i++) if (p[i].a > .03f) { if (i < x0) x0 = i; if (i > x1) x1 = i; if (j < y0) y0 = j; if (j > y1) y1 = j; } } if (x1 < 0) return o;
    float S = K / a->k, X0 = floorf((a->x0 + x0 / a->k - le) * K) / K, Y1 = ceilf((a->y1 - y0 / a->k + le) * K) / K; int W = (int)ceilf((a->x0 + (x1 + 1) / a->k + le - X0) * K), H = (int)ceilf((Y1 - (a->y1 - (y1 + 1) / a->k) + le) * K); size_t N = (size_t)W * H;
    nv4 *A = nv_keo_to(a, K, X0, Y1, W, H), *B = (nv4 *)malloc(N * 16); if (!A || !B) { free(A); free(B); return o; }
    if (S > 1.3f && W > 8 && H > 8) {
        const int n = 2; int w = (W + n - 1) / n, h = (H + n - 1) / n; size_t M_ = (size_t)w * h; nv4 *P = (nv4 *)malloc(M_ * 16), *t4 = (nv4 *)malloc((size_t)(w * 28 + 64) * 16); float *G = (float *)malloc(M_ * 28), *E = G + M_, *T = E + M_, *M = T + M_, *DX = M + M_, *DY = DX + M_, *U = DY + M_, *hx = (float *)malloc((size_t)(W + 8) * 20), *hy = hx + W + 8, *FX = hy + W + 8, *FY = FX + W + 8; int32_t *VT = (int32_t *)(void *)(FY + W + 8);
        /* s1: mo truoc khi do doc ; s2: be rong vung quanh mep ; day: keo xa nhat (diem anh du co) */ float s1 = .28f * S + .1f, s2 = .5f * S + .2f, day = .72f * S, m1 = sqrtf(nv_kep(s1 * s1 / (n * n) - (n > 1 ? .0833f * (1 - 1.0f / (n * n)) + .02f : 0), .01f, 99));
        if (P && t4 && G && hx) for (int l = 0; l < 3; l++) {
            if (n == 1) memcpy(P, A, N * 16); else for (int j = 0; j < h; j++) { const nv4 *p = A + (size_t)(j * 2) * W, *q = j * 2 + 1 < H ? p + W : p; nv4 *z = P + (size_t)j * w; for (int i = 0; i < W / 2; i++) z[i] = (p[i * 2] + p[i * 2 + 1] + q[i * 2] + q[i * 2 + 1]) * .25f; if (W & 1) z[w - 1] = (p[W - 1] + q[W - 1]) * .5f; }
            if (m1 > .3f) nv_mo4n(P, t4, w, h, m1); memset(G, 0, M_ * 4); const nv4 he = {.8f, 1, .6f, 1.2f}; for (int j = 1; j < h - 1; j++) { const nv4 *p = P + (size_t)j * w, *u = p - w, *d = p + w; float *q = G + (size_t)j * w; for (int i = 1; i < w - 1; i++) { nv4 gx = u[i + 1] - u[i - 1] + (p[i + 1] - p[i - 1]) * 2 + d[i + 1] - d[i - 1], gy = d[i - 1] - u[i - 1] + (d[i] - u[i]) * 2 + d[i + 1] - u[i + 1], z = (gx * gx + gy * gy) * he; q[i] = z[0] + z[1] + z[2] + z[3]; } } { float k = .125f / n; for (size_t i = 0; i < M_; i++) G[i] = sqrtf(G[i]) * k; }
            nv_no1(G, M, T, w, h, (int)(s2 * 2 / n + .5f)); nv_mo1(M, M, T, w, h, s2 * 1.2f / n); for (size_t i = 0; i < M_; i++) E[i] = G[i] / (M[i] + .004f); nv_mo1(E, E, T, w, h, s2 / n);
            /* do lech cua diem lay mau, diem anh du co */ memset(DX, 0, M_ * 8); float he2 = .275f * s2 * day / n; for (int j = 1; j < h - 1; j++) { const float *restrict p = E + (size_t)j * w, *restrict u = p - w, *restrict d = p + w, *restrict m = M + (size_t)j * w; float *restrict ox = DX + (size_t)j * w, *restrict oy = DY + (size_t)j * w; for (int i = 1; i < w - 1; i++) { float k = (m[i] + .004f) * 33; k = (k > 1 ? 1 : k) * he2; float x = (u[i + 1] - u[i - 1] + 2 * (p[i + 1] - p[i - 1]) + d[i + 1] - d[i - 1]) * k, y = (d[i - 1] - u[i - 1] + 2 * (d[i] - u[i]) + d[i + 1] - u[i + 1]) * k, c = x * x + y * y, z = day * day; z = c > z ? day / sqrtf(c) : 1; ox[i] = x * z; oy[i] = y * z; } }
            for (int j = 0; j < H; j++) { nv4 *q = B + (size_t)j * W; const nv4 *z = A + (size_t)j * W; const float *ax = DX, *ay = DY; if (n == 1) { ax += (size_t)j * w; ay += (size_t)j * w; } else { float v = (j + .5f) / n - .5f; v = nv_kep(v, 0, h - 1.001f); int y = (int)v; float g = v - y, g1 = 1 - g; const float *restrict e = DX + (size_t)y * w, *restrict f = e + w, *restrict e2 = DY + (size_t)y * w, *restrict f2 = e2 + w; float *restrict u = U, *restrict u2 = T; for (int i = 0; i < w; i++) { u[i] = e[i] * g1 + f[i] * g; u2[i] = e2[i] * g1 + f2[i] * g; }
                    hx[0] = u[0]; hy[0] = u2[0]; for (int i = 0; i < w - 1; i++) { hx[i * 2 + 1] = u[i] * .75f + u[i + 1] * .25f; hx[i * 2 + 2] = u[i] * .25f + u[i + 1] * .75f; hy[i * 2 + 1] = u2[i] * .75f + u2[i + 1] * .25f; hy[i * 2 + 2] = u2[i] * .25f + u2[i + 1] * .75f; } hx[w * 2 - 1] = u[w - 1]; hy[w * 2 - 1] = u2[w - 1]; ax = hx; ay = hy; }
                if (!j || j == H - 1) { memcpy(q, z, (size_t)W * 16); continue; }
                /* cho lay mau cua ca hang (vong don gian de trinh bien dich gom 4) roi moi doc diem ; doan 8 diem dung yen thi chep thang */ { const float *restrict vx = ax, *restrict vy = ay; float *restrict gx = FX, *restrict gy = FY; int32_t *restrict vt = VT; float mx = W - 1.001f, my = H - 1.001f; for (int i = 0; i < W; i++) { float X = i - vx[i], Y = j - vy[i]; X = X < 0 ? 0 : X; X = X > mx ? mx : X; Y = Y < 0 ? 0 : Y; Y = Y > my ? my : Y; int32_t x = (int32_t)X, y = (int32_t)Y; gx[i] = X - x; gy[i] = Y - y; vt[i] = y * W + x; } }
                for (int i0 = 0; i0 < W; i0 += 8) { int i1 = i0 + 8 > W ? W : i0 + 8; float c = 0; for (int i = i0; i < i1; i++) c += ax[i] * ax[i] + ay[i] * ay[i]; if (c < .0008f) { memcpy(q + i0, z + i0, (size_t)(i1 - i0) * 16); continue; } for (int i = i0; i < i1; i++) { const nv4 *c = A + VT[i]; nv4 u = c[0], d = c[W]; u += (c[1] - u) * FX[i]; d += (c[W + 1] - d) * FX[i]; q[i] = u + (d - u) * FY[i]; } } }
            nv4 *z = A; A = B; B = z; }
        free(P); free(t4); free(G); free(hx); }
    o.w = W; o.h = H; o.x0 = X0; o.y1 = Y1; o.p = (nvm *)malloc(N * sizeof(nvm)); if (o.p) { const nv4 khong = {0, 0, 0, 0}, mot = {1, 1, 1, 1}; for (size_t i = 0; i < N; i++) { nv4 z = A[i]; float al = z[3]; if (al < .002f) { memset(o.p + i, 0, sizeof(nvm)); o.p[i].a = al < 0 ? 0 : al; continue; } z = nv4_nho(nv4_to(z * (1 / al), khong), mot); z[3] = al > 1 ? 1 : al; memcpy(o.p + i, &z, 16); } }
    free(A); free(B); return o;
}
/* ================================================================ tam hinh chung (atlas) cua 1 nguoi: moi phan xin 1 o, dan anh vao ; dinh chi can toa do trong tam -> ca nguoi 1 hinh, 1 lenh ve.
 * Kenh a = do bong cua chat lieu (0 mo nhu vai, 255 bong nhu kim loai, da quy) */
typedef struct { int W, H, mx; uint8_t *p; int x, y, hang, tran; } nvat;
typedef struct { int x, y, w, h; float k, x0, y1; } nvo;          /* o trong tam: diem (X, Y) d nam o x + (X - x0) * k, y + (y1 - Y) * k */
#define NV_LE 4                                       /* le quanh moi o: mau mep keo dai ra, thu nho 3 lan van khong lem sang o ben */
static int nvat_xin(nvat *A, int w, int h, nvo *o) {          /* xin 1 o w x h diem ; 0 = het cho */
    int W = w + 2 * NV_LE, H = h + 2 * NV_LE; if (W > A->W) { A->tran = 1; return 0; } if (A->x + W > A->W) { A->y += A->hang; A->x = A->hang = 0; } int y1 = A->y + (H > A->hang ? H : A->hang); if (y1 > A->mx) { A->tran = 1; return 0; }
    if (y1 > A->H) { int h2 = A->H ? A->H : 256; while (h2 < y1) h2 *= 2; if (h2 > A->mx) h2 = A->mx; uint8_t *p = (uint8_t *)realloc(A->p, (size_t)A->W * h2 * 4); if (!p) { A->tran = 1; return 0; } memset(p + (size_t)A->W * A->H * 4, 0, (size_t)A->W * (h2 - A->H) * 4); A->p = p; A->H = h2; }
    o->x = A->x + NV_LE; o->y = A->y + NV_LE; o->w = w; o->h = h; A->x += W; if (H > A->hang) A->hang = H; return 1;
}
/* dan anh (mau thang, bo qua do trong) vao tam, keo dai mep ra le ; bong: do bong chung, hoac tung diem lay o kenh a cua anh neu bong < 0 */
static void nvat_ve(nvat *A, const nvo *o, const nvanh *a, int bong) {
    const nv4 khong = {0, 0, 0, 0}, mot = {1, 1, 1, 1}; for (int j = -NV_LE; j < o->h + NV_LE; j++) { int y = j < 0 ? 0 : j >= a->h ? a->h - 1 : j; uint8_t *q = A->p + ((size_t)(o->y + j) * A->W + o->x - NV_LE) * 4; const nvm *p = a->p + (size_t)y * a->w;
        for (int i = -NV_LE; i < o->w + NV_LE; i++, q += 4) { nvi4 z = __builtin_convertvector(nv4_nho(nv4_to(NV4(p + (i < 0 ? 0 : i >= a->w ? a->w - 1 : i)), khong), mot) * 255.0f + .5f, nvi4); q[0] = (uint8_t)z[0]; q[1] = (uint8_t)z[1]; q[2] = (uint8_t)z[2]; q[3] = bong < 0 ? (uint8_t)z[3] : (uint8_t)bong; } }
}
/* xin o vua bang anh roi dan ; toa do o theo toa do anh */
static int nvat_dan(nvat *A, const nvanh *a, int bong, nvo *o) { if (!nvat_xin(A, a->w, a->h, o)) return 0; o->k = a->k; o->x0 = a->x0; o->y1 = a->y1; nvat_ve(A, o, a, bong); return 1; }
/* toa do diem anh trong tam (chua chia W, H: chia luc gop luoi, vi tam con co the cao them) */
static inline void nvo_uv(const nvo *o, float X, float Y, float *u, float *v) { *u = o->x + nv_kep((X - o->x0) * o->k, .5f, o->w - .5f); *v = o->y + nv_kep((o->y1 - Y) * o->k, .5f, o->h - .5f); }
/* ================================================================ luoi */
typedef struct { float p[3], n[3], u[4], w, ao, tr; uint8_t b0, b1, ph; } nvdt;          /* dinh luc dung (chua nen): vi tri d, phap tuyen, uv chinh + uv phu (diem anh trong tam), he so xuong b0, khuat sang, tron 0..1 (0 = uv chinh, 1 = uv phu), xuong, phan */
typedef struct { int16_t p[3], ph; int8_t n[4]; uint8_t b[4]; uint16_t uv[4]; } nvdinh;      /* dinh gui GPU 24 byte: p x 256, ph = phan (0 than, 1 dau, 2 toc, 3 mu, 4 do cam) ; n.w = tron ; b: xuong 0, xuong 1, he so, khuat ; uv, uv phu x 65535 */
typedef struct { nvdt *v; uint16_t *t; int nv, nt, mv, mt; } nvluoi;
enum { PH_THAN, PH_DAU, PH_TOC, PH_MU, PH_CAM };
/* them 1 dinh ; tra so dinh (65535 dinh la het: tra dinh cuoi) */
static int nv_dinh(nvluoi *L, int ph, const float *p, const float *n, int b0, int b1, float w, float ao, float u, float v) {
    if (L->nv >= 65500) return L->nv - 1; if (L->nv == L->mv) { L->mv = L->mv ? L->mv * 2 : 1024; L->v = (nvdt *)realloc(L->v, (size_t)L->mv * sizeof(nvdt)); } nvdt *d = L->v + L->nv; memcpy(d->p, p, 12); memcpy(d->n, n, 12); d->u[0] = d->u[2] = u; d->u[1] = d->u[3] = v; d->w = w; d->ao = ao; d->tr = 0; d->b0 = (uint8_t)b0; d->b1 = (uint8_t)b1; d->ph = (uint8_t)ph; return L->nv++;
}
static void nv_tg(nvluoi *L, int a, int b, int c) { if (L->nv >= 65500 && (a >= L->nv || b >= L->nv || c >= L->nv)) return; /* het cho cho dinh ma nguoi goi tu danh so: bo tam giac tro toi dinh khong co */ if (L->nt + 3 > L->mt) { L->mt = L->mt ? L->mt * 2 : 4096; L->t = (uint16_t *)realloc(L->t, (size_t)L->mt * 2); } L->t[L->nt++] = (uint16_t)a; L->t[L->nt++] = (uint16_t)b; L->t[L->nt++] = (uint16_t)c; }
/* sua chieu tam giac cua phan luoi tu chi so t0 theo phap tuyen dinh, cho mat ngoai nguoc chieu kim dong ho tren man (he nguoi la he tay trai nen tich co huong phai nguoc phap tuyen) */
static void nv_chinh(nvluoi *L, int t0) { for (int i = t0; i + 2 < L->nt; i += 3) { const nvdt *a = L->v + L->t[i], *b = L->v + L->t[i + 1], *c = L->v + L->t[i + 2]; float u[3], v[3], n[3]; for (int q = 0; q < 3; q++) { u[q] = b->p[q] - a->p[q]; v[q] = c->p[q] - a->p[q]; n[q] = a->n[q] + b->n[q] + c->n[q]; } if ((u[1] * v[2] - u[2] * v[1]) * n[0] + (u[2] * v[0] - u[0] * v[2]) * n[1] + (u[0] * v[1] - u[1] * v[0]) * n[2] > 0) { uint16_t t = L->t[i + 1]; L->t[i + 1] = L->t[i + 2]; L->t[i + 2] = t; } } }
/* ---- boc luoi mat f = 0 (f > 0 la trong) : surface nets, lam muot 2 luot, phap tuyen tu luoi ; he nhin cua hinh: X phai man, Y len, Z ve phia nguoi xem */
typedef struct { int nx, ny, nz; float o, x0, y0, z0; float *f; } nvkhoi3;
static float nvk_lay(const nvkhoi3 *K, float x, float y, float z) { x = nv_kep((x - K->x0) / K->o, 0, K->nx - 1.001f); y = nv_kep((y - K->y0) / K->o, 0, K->ny - 1.001f); z = nv_kep((z - K->z0) / K->o, 0, K->nz - 1.001f); int i = (int)x, j = (int)y, k = (int)z; float a = x - i, b = y - j, c = z - k; const float *p = K->f + ((size_t)k * K->ny + j) * K->nx + i, *q = p + (size_t)K->nx * K->ny; int s = K->nx; return ((p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[s] * (1 - a) + p[s + 1] * a) * b) * (1 - c) + ((q[0] * (1 - a) + q[1] * a) * (1 - b) + (q[s] * (1 - a) + q[s + 1] * a) * b) * c; }
static void nv_boc(const nvkhoi3 *K, nvluoi *L, int ph, int xuong, int lat) {
    int nx = K->nx, ny = K->ny, nz = K->nz, m = 0, n = 0, mt = 0, nt = 0; int *id = (int *)malloc((size_t)nx * ny * nz * 4); float (*P)[3] = 0; int (*T)[4] = 0; size_t sx = 1, sy = nx, sz = (size_t)nx * ny; memset(id, -1, (size_t)nx * ny * nz * 4);
    for (int k = 0; k < nz - 1; k++) for (int j = 0; j < ny - 1; j++) for (int i = 0; i < nx - 1; i++) { size_t q = k * sz + j * sy + i; const float *f = K->f + q; float g[8] = {f[0], f[sx], f[sy], f[sy + sx], f[sz], f[sz + sx], f[sz + sy], f[sz + sy + sx]}; int s = 0; for (int c = 0; c < 8; c++) s |= (g[c] > 0) << c; if (s == 0 || s == 255) continue;
        static const uint8_t E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}}; float c[3] = {0, 0, 0}; int ne = 0; for (int e = 0; e < 12; e++) { int a = E[e][0], b = E[e][1]; if ((s >> a & 1) == (s >> b & 1)) continue; float t = g[a] / (g[a] - g[b]); c[0] += (a & 1) + t * ((b & 1) - (a & 1)); c[1] += (a >> 1 & 1) + t * ((b >> 1 & 1) - (a >> 1 & 1)); c[2] += (a >> 2) + t * ((b >> 2) - (a >> 2)); ne++; }
        if (n == m) { m = m ? m * 2 : 8192; P = realloc(P, (size_t)m * 12); } P[n][0] = K->x0 + (i + c[0] / ne) * K->o; P[n][1] = K->y0 + (j + c[1] / ne) * K->o; P[n][2] = K->z0 + (k + c[2] / ne) * K->o; id[q] = n++; }
    for (int k = 1; k < nz - 1; k++) for (int j = 1; j < ny - 1; j++) for (int i = 1; i < nx - 1; i++) { size_t q = k * sz + j * sy + i; int a = K->f[q] > 0; for (int c = 0; c < 3; c++) { size_t s = c == 0 ? sx : c == 1 ? sy : sz; if ((K->f[q + s] > 0) == a) continue; size_t u = c == 0 ? sy : c == 1 ? sz : sx, v = c == 0 ? sz : c == 1 ? sx : sy; int A = id[q - u - v], B = id[q - v], C = id[q], D = id[q - u]; if (A < 0 || B < 0 || C < 0 || D < 0) continue; if (nt == mt) { mt = mt ? mt * 2 : 8192; T = realloc(T, (size_t)mt * 16); } if (a) { T[nt][0] = A; T[nt][1] = B; T[nt][2] = C; T[nt][3] = D; } else { T[nt][0] = A; T[nt][1] = D; T[nt][2] = C; T[nt][3] = B; } nt++; } }
    float (*S)[4] = malloc((size_t)(n + 1) * 16); for (int l = 0; l < 3; l++) { memset(S, 0, (size_t)n * 16); for (int i = 0; i < nt; i++) for (int c = 0; c < 4; c++) { int a = T[i][c], b = T[i][(c + 1) & 3]; for (int q = 0; q < 3; q++) { S[a][q] += P[b][q]; S[b][q] += P[a][q]; } S[a][3]++; S[b][3]++; } float la = l == 0 ? .55f : l == 1 ? .50f : -.30f; for (int i = 0; i < n; i++) if (S[i][3] > 0) for (int q = 0; q < 3; q++) P[i][q] += (S[i][q] / S[i][3] - P[i][q]) * la; }
    memset(S, 0, (size_t)n * 16); for (int i = 0; i < nt; i++) { const float *a = P[T[i][0]], *b = P[T[i][1]], *c = P[T[i][2]], *d = P[T[i][3]]; float u[3], v[3], w[3]; for (int q = 0; q < 3; q++) { u[q] = c[q] - a[q]; v[q] = d[q] - b[q]; } w[0] = u[1] * v[2] - u[2] * v[1]; w[1] = u[2] * v[0] - u[0] * v[2]; w[2] = u[0] * v[1] - u[1] * v[0]; for (int k = 0; k < 4; k++) for (int q = 0; q < 3; q++) S[T[i][k]][q] += w[q]; }
    if (L->nv + n < 65000) { int d0 = L->nv; for (int i = 0; i < n; i++) { float l = 1 / sqrtf(S[i][0] * S[i][0] + S[i][1] * S[i][1] + S[i][2] * S[i][2] + 1e-12f), N[3] = {S[i][0] * l, S[i][1] * l, S[i][2] * l}, *p = P[i], a1 = nvk_lay(K, p[0] + N[0] * 1.1f, p[1] + N[1] * 1.1f, p[2] + N[2] * 1.1f), a2 = nvk_lay(K, p[0] + N[0] * 2.4f, p[1] + N[1] * 2.4f, p[2] + N[2] * 2.4f), ao = 1 - .42f * nv_em(-9, 3, a1) - .30f * nv_em(-16, 4, a2); nv_dinh(L, ph, p, N, xuong, xuong, 1, ao, 0, 0); }
        for (int i = 0; i < nt; i++) { int *t = T[i]; if (lat) { nv_tg(L, d0 + t[0], d0 + t[2], d0 + t[1]); nv_tg(L, d0 + t[0], d0 + t[3], d0 + t[2]); } else { nv_tg(L, d0 + t[0], d0 + t[1], d0 + t[2]); nv_tg(L, d0 + t[0], d0 + t[2], d0 + t[3]); } } }
    free(id); free(P); free(T); free(S);
}
/* bo manh vun lo lung cua luoi (it hon ti le ti so voi manh lon nhat) */
static void nv_bo_vun(nvluoi *L, float ti) {
    if (L->nt < 30 || L->nv < 3) return; int *c = (int *)malloc((size_t)L->nv * 4), *n = (int *)calloc((size_t)L->nv, 4), mx = 0, k = 0; if (!c || !n) { free(c); free(n); return; } for (int i = 0; i < L->nv; i++) c[i] = i;
#define NV_GOC(x) while (c[x] != x) { c[x] = c[c[x]]; x = c[x]; }
    for (int i = 0; i < L->nt; i += 3) { int a = L->t[i]; NV_GOC(a); for (int e = 1; e < 3; e++) { int b = L->t[i + e]; NV_GOC(b); if (a != b) c[b] = a; } }
    for (int i = 0; i < L->nt; i += 3) { int a = L->t[i]; NV_GOC(a); if (++n[a] > mx) mx = n[a]; }
    for (int i = 0; i < L->nt; i += 3) { int a = L->t[i]; NV_GOC(a); if (n[a] < mx * ti) continue; for (int e = 0; e < 3; e++) L->t[k++] = L->t[i + e]; } L->nt = k; free(c); free(n);
}
/* ================================================================ 1 nguoi dang dung (luong phu) */
#define NV_BAC 3                                      /* bac chi tiet: 0 gan (dang nhin ky), 1 vua, 2 xa */
#define NV_MUC 4                                      /* so tang thu nho cua tam hinh (le NV_LE quanh moi o chi du cho 4 tang) */
/* 1 hinh san sang dua len GPU (nv_nen.h): cac tang thu nho lam san o luong phu, RGBA8 hoac ETC2 ; m, hang: dang dua toi tang nao, hang nao ; tex: hinh tren GPU, dua xong nguoi goi lay di */
#define NV_TANG 12
typedef struct { uint8_t *p[NV_TANG]; int w, h, so, nen, m, hang; unsigned tex; } nvhinh;
typedef struct { float cx, cy, lech; nvm da; } nvdau;         /* tam dau trong o hinh ; lech = goc hinh nhin cheo (mat quay ve ben phai man) ; mau da */
typedef struct {
    nvluoi L[NV_BAC]; nvat at; nvdau D; float K;          /* K = so diem anh moi d cua hinh dan len nguoi nay (minh 16, nguoi khac 8) */
    int vay, hat, cam; float mahat[3];                    /* co vay ; so hat lap lanh quanh toc, mau cua chung ; cam: do cam tay di theo 1 tay phai, 2 tay trai, 3 than nguoi (lo lung canh nguoi, vong quanh nguoi), 0 khong co */
    struct { void *v, *t; int nv, nt, to; } gv[NV_BAC + 1];          /* luoi da nen, san sang dua len GPU ; bac cuoi (NV_BAC) = luoi rat gon cho nguoi xa, tu gom tu bac 2 */
    nvhinh hinh; int nen, tu;                             /* tam hinh san sang dua len GPU ; nen = 1: xin nen ETC2 ; tu = bac dau tien can dung (may yeu: nguoi khac khong bao gio ve bac 0) */
} nvtho;
static nvm nv_tron(nvm a, nvm b, float t) { a.r += (b.r - a.r) * t; a.g += (b.g - a.g) * t; a.b += (b.b - a.b) * t; return a; }
/* giong mau da toi dau (0..1) */
static float nv_da(const nvm *p, const nvm *da) { float t = p->r + p->g + p->b + 1e-3f, u = da->r + da->g + da->b + 1e-3f, k = fabsf(p->r / t - da->r / u) + fabsf(p->g / t - da->g / u) + fabsf(p->b / t - da->b / u); return (1 - nv_em(.07f, .16f, k)) * nv_em(.25f, .45f, nv_sang(p)); }
