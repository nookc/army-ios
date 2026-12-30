/* ngco.c - ban 78: mep co cua nen gach (quan tri 28/12 15:07: "dung cho no ranh gioi qua, bien doi tone mau co cho no hop"). Truoc day o co va o gach cat ngang thang tap.
 * Nay: 1) co canh gach ngả dan sang tone cua kieu nen (tro than quanh dung nham, phu suong quanh bang...) trong ~1 o, 2) bong mem cua mep co tren mat gach,
 * 3) bui co ru xuong / cham sang mat gach, mau lay tu chinh co dang ve o do nen ban nao, ngay hay dem deu khop. Chi lam voi o ben canh la CO (xanh la) ; duong, tuong, nuoc de yen. */
#include "gop8.h"
#define NC_KY 192               /* chu ky cua dai co (diem logic) */
#define NC_XA 26                /* tone lan xa bao nhieu diem */
typedef struct { int w, h, g; uint8_t *p; } nc_dai;          /* p: 2 byte / diem: do sang (128 = nguyen mau co), do trong ; g = hang / cot cua mep */
static nc_dai nc_d[3];          /* 0 co o tren ru xuong, 1 co ben trai cham sang phai (ben phai lat guong), 2 co o duoi moc len */
static nc_dai nc_dd[3];         /* nhu tren nhung la cat / dat (bo o rieng: bai bien, Vuong quoc bong dem): vet cat tran len mat gach, khong lay theo gio */
static int nc_k, nc_tr, nc_tg, nc_tb, nc_tm, nc_dem = -1;
static uint8_t *nc_m; static int nc_mw, nc_mh; static uint32_t nc_cot[2 * NG_COT]; static int nc_n = -1;

static uint32_t nc_hat_;
static float nc_r(void) { nc_hat_ = ng_bam(nc_hat_ + 0x9E3779B9u); return ng_so(nc_hat_); }

/* 1 la co: goc (x0, y0), be cong (x1, y1), ngon (x2, y2), nua be day goc r ; phu len dai (cuon theo chieu dai cuon) */
static void nc_la(float *L, float *A, int w, int h, int doc, float x0, float y0, float x1, float y1, float x2, float y2, float r, float sang) {
    float ax = fminf(x0, fminf(x1, x2)) - r - 1, bx = fmaxf(x0, fmaxf(x1, x2)) + r + 1, ay = fminf(y0, fminf(y1, y2)) - r - 1, by = fmaxf(y0, fmaxf(y1, y2)) + r + 1;
    int X = (int)floorf(ax), Y = (int)floorf(ay), bw = (int)ceilf(bx) - X + 1, bh = (int)ceilf(by) - Y + 1; if (bw < 1 || bh < 1 || bw * bh > 200000) return;
    float *c = (float *)calloc((size_t)(bw * bh) * 2, sizeof(float)); if (!c) return; float dai = hypotf(x1 - x0, y1 - y0) + hypotf(x2 - x1, y2 - y1); int n = (int)(dai * 1.6f) + 4;
    for (int i = 0; i <= n; i++) {
        float s = (float)i / n, a = (1 - s) * (1 - s), b = 2 * s * (1 - s), d = s * s, px = a * x0 + b * x1 + d * x2 - X, py = a * y0 + b * y1 + d * y2 - Y, q = r * powf(1 - s, .72f) + .22f, l = sang * (.74f + .52f * s);
        for (int y = (int)floorf(py - q - 1); y <= py + q + 1; y++) for (int x = (int)floorf(px - q - 1); x <= px + q + 1; x++) {
            if ((unsigned)x >= (unsigned)bw || (unsigned)y >= (unsigned)bh) continue; float e = q + .5f - hypotf(x + .5f - px, y + .5f - py); if (e <= 0) continue; if (e > 1) e = 1;
            float *o = c + (y * bw + x) * 2; if (e >= o[0]) { o[0] = e; o[1] = l * (x + .5f < px - q * .25f ? 1.10f : .97f); } } }
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        float e = c[(y * bw + x) * 2]; if (e <= 0) continue; int u = x + X, v = y + Y; if (doc) v = ((v % h) + h) % h; else u = ((u % w) + w) % w; if ((unsigned)u >= (unsigned)w || (unsigned)v >= (unsigned)h) continue;
        size_t i = (size_t)v * w + u; L[i] = L[i] * (1 - e) + c[(y * bw + x) * 2 + 1] * e; A[i] += e * (1 - A[i]); }
    free(c);
}
/* nhieu tron deu theo chieu doc mep, cuon theo chu ky NC_KY */
static float nc_nh(float x, float y, int o, uint32_t hat) {
    float u = x / o, v = y / o; int n = NC_KY / o, a = (int)floorf(u), b = (int)floorf(v); u -= a; v -= b; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); a = ((a % n) + n) % n; int c = (a + 1) % n;
    #define NC_H(i, j) ng_so(ng_bam((uint32_t)(i) * 7919u ^ (uint32_t)((j) + 64) * 104729u ^ hat))
    return (NC_H(a, b) * (1 - u) + NC_H(c, b) * u) * (1 - v) + (NC_H(a, b + 1) * (1 - u) + NC_H(c, b + 1) * u) * v;
    #undef NC_H
}
static void nc_dung_dat(int k) {
    for (int l = 0; l < 3; l++) {
        nc_dai *d = &nc_dd[l]; free(d->p); int doc = l == 1, day = 15, g = l == 2 ? 11 : 4; d->w = (doc ? day : NC_KY) * k; d->h = (doc ? NC_KY : day) * k; d->g = g * k; d->p = (uint8_t *)calloc((size_t)d->w * d->h, 2); if (!d->p) continue; uint32_t hat = 5381u + (uint32_t)l * 977u;
        for (int i = 0; i < NC_KY * k; i++) {
            float x = (i + .5f) / k, ra = 7.6f * nc_nh(x, 0, 16, hat) * nc_nh(x, 3, 32, hat + 1) + 2.2f * nc_nh(x, 7, 6, hat + 2) + .9f * nc_nh(x, 9, 3, hat + 3) - .4f;
            for (int j = 0; j < day * k; j++) {
                float v = l == 2 ? g - (j + .5f) / k : (j + .5f) / k - g, h1 = nc_nh(x, v + 40, 1, hat + 4), h2 = nc_nh(x, v + 40, 2, hat + 5), a = (ra - v) * 1.25f + (h1 - .5f) * .9f, b = (v + 3.6f) / 2.4f, L = 1.f + (h2 - .5f) * .16f;
                if (a > 1) a = 1; if (a < 0) a = 0; if (v > ra && h1 > .80f && v < ra + 3.4f) { float e = (h1 - .80f) * 5.5f * (1 - (v - ra) / 3.4f); if (e > a) { a = e > .85f ? .85f : e; L = .94f; } }          /* vai hat cat vuong ra ngoai */
                float m = ra - v; if (m > -.4f && m < 1.6f) L += .07f * (1 - fabsf(m - .6f)); if (b > 1) b = 1; if (b < 0) b = 0; a *= b; size_t q = doc ? (size_t)i * d->w + j : (size_t)j * d->w + i; d->p[q * 2] = (uint8_t)(L * 128); d->p[q * 2 + 1] = (uint8_t)(a * 255);
            } } }
}
static void nc_dung(int k) {
    if (nc_k == k) return; nc_k = k; nc_dung_dat(k);
    for (int l = 0; l < 3; l++) {
        nc_dai *d = &nc_d[l]; free(d->p); int doc = l == 1, day = l == 2 ? 17 : 15, g = l == 2 ? 13 : 4; d->w = (doc ? day : NC_KY) * k; d->h = (doc ? NC_KY : day) * k; d->g = g * k; size_t n = (size_t)d->w * d->h; d->p = (uint8_t *)calloc(n, 2);
        float *L = (float *)malloc(n * sizeof(float)), *A = (float *)calloc(n, sizeof(float)); if (!d->p || !L || !A) { free(L); free(A); free(d->p); d->p = 0; continue; } for (size_t i = 0; i < n; i++) L[i] = .86f; nc_hat_ = 7711u + (uint32_t)l * 131u;
        /* tham co lien mep: mep duoi gon song, tan dan vao trong co */
        for (int i = 0; i < NC_KY * k; i++) {
            float t = (float)i / k * 6.2831853f / NC_KY, ra = .7f + .75f * sinf(t * 9 + 1) + .5f * sinf(t * 23 + 2.2f) + .35f * sinf(t * 41);
            for (int j = 0; j < day * k; j++) {
                float v = (l == 2 ? g - (j + .5f) / k : (j + .5f) / k - g), a = (ra - v) * k + .5f, b = (v + 3.6f) / 2.4f; if (a > 1) a = 1; if (b > 1) b = 1; if (a <= 0 || b <= 0) continue; size_t q = doc ? (size_t)i * d->w + j : (size_t)j * d->w + i; A[q] = a * b; L[q] = .90f - .10f * (v + 3) / 4; } }
        for (int lop = 0; lop < 2; lop++) {              /* lop sau dam, lop truoc sang */
            for (float c = lop * 2.1f; c < NC_KY; c += 3.1f + nc_r() * 3.4f) {
                float to = powf(nc_r(), 1.5f), D = l == 2 ? 3.6f + 7.2f * to : 2.3f + 5.6f * to, xo = 1.7f + D * .42f; int so = 5 + (int)(nc_r() * 3);
                for (int i = 0; i < so; i++) {
                    float e = so > 1 ? 2.f * i / (so - 1) - 1 : 0, bx = c + e * 1.5f, by = -1.6f + nc_r() * 1.2f, tx = c + e * xo + (nc_r() - .5f) * 1.2f, ty = D * (1 - .42f * e * e) * (.82f + .30f * nc_r()), cx = bx + (tx - bx) * .28f + (nc_r() - .5f) * .6f, cy = by + (ty - by) * .62f, r = .62f + .26f * nc_r(), sg = (lop ? .98f : .72f) + (nc_r() - .5f) * .22f;
                    if (l == 0) nc_la(L, A, d->w, d->h, 0, bx * k, (g + by) * k, cx * k, (g + cy) * k, tx * k, (g + ty) * k, r * k, sg);
                    else if (l == 1) { float ru = .8f + ty * .34f; nc_la(L, A, d->w, d->h, 1, (g + by) * k, bx * k, (g + cy) * k, (cx - .4f) * k, (g + ty) * k, (tx + ru) * k, r * k, sg); }
                    else nc_la(L, A, d->w, d->h, 0, bx * k, (g - by) * k, cx * k, (g - cy) * k, tx * k, (g - ty) * k, r * .92f * k, sg);
                } } }
        for (size_t i = 0; i < n; i++) { float s = L[i] * 128; d->p[i * 2] = s > 255 ? 255 : (uint8_t)s; d->p[i * 2 + 1] = (uint8_t)(A[i] * 255 + .5f); } free(L); free(A);
    }
}

static inline int nc_gach(int c, int r) { return c >= 0 && c < ng.ncol && r >= 0 && r < 31 && (ng.cot[c] >> r & 1); }
static inline int nc_via(int c, int r) { return c >= 0 && c < ng.ncol && r >= 0 && r < 31 && (ng.via[c] >> r & 1); }

/* ban do do dam cua tone (luoi 2 diem): theo khoang cach toi o gach gan nhat, them van cho khoi deu */
static void nc_xep(void) {
    int n = ng.ncol; if (nc_m && nc_n == n && !memcmp(nc_cot, ng.cot, (size_t)n * 4) && !memcmp(nc_cot + NG_COT, ng.via, (size_t)n * 4)) return;
    nc_n = n; memcpy(nc_cot, ng.cot, (size_t)n * 4); memcpy(nc_cot + NG_COT, ng.via, (size_t)n * 4); nc_mw = n * 12; nc_mh = 32 * 12; free(nc_m); nc_m = (uint8_t *)calloc((size_t)nc_mw * nc_mh, 1); if (!nc_m) { nc_n = -1; return; }
    for (int r = 0; r < 32; r++) for (int c = 0; c < n; c++) {
        if (nc_gach(c, r) || nc_via(c, r - 1)) continue; int co = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) co |= nc_gach(c + i, r + j) && !(j < 0 && nc_via(c + i, r + j)); if (!co) continue;
        for (int y = 0; y < 12; y++) for (int x = 0; x < 12; x++) {
            float px = x * 2 + 1.f, py = y * 2 + 1.f, g = 1e9f; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { if (!nc_gach(c + i, r + j) || (j < 0 && nc_via(c + i, r + j))) continue; float dx = i < 0 ? px : i > 0 ? 24 - px : 0, dy = j < 0 ? py : j > 0 ? 24 - py : 0, e = dx * dx + dy * dy; if (e < g) g = e; }
            float X = c * 24 + px, Y = r * 24 + py, v = .5f + .22f * sinf(X * .21f + 1.3f * sinf(Y * .17f)) + .18f * sinf(Y * .31f - X * .093f) + .12f * sinf(X * .53f + Y * .41f), q = 1 - sqrtf(g) / (NC_XA - 7 + 9 * v); if (q <= 0) continue; q = powf(q, 1.25f) * (.80f + .34f * v); nc_m[(size_t)(r * 12 + y) * nc_mw + c * 12 + x] = q > 1 ? 255 : (uint8_t)(q * 255); }
    }
}

/* co hay khong: xanh la troi hon do va xanh duong */
static inline int nc_xanh(uint32_t v) { int r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255, m = r > b ? r : b; return g - m; }

/* lay mau co doc theo mep 1 o: 8 mau, cho khong phai co thi muon cua mau ben canh ; tra ve so mau that */
static int nc_lay(const tgt *o, int x, int y, int bx, int by, int k, int m[8][3], int dat) {
    int co = 0, that[8];
    for (int i = 0; i < 8; i++) {
        int r = 0, g = 0, b = 0, n = 0, X = x + bx * (i * 3 + 1) * k, Y = y + by * (i * 3 + 1) * k;
        for (int j = -1; j <= 1; j++) for (int l = -1; l <= 1; l++) { int u = X + l * k, v = Y + j * k; if ((unsigned)u >= (unsigned)o->w || (unsigned)v >= (unsigned)o->h) continue; uint32_t p = o->px[(size_t)v * o->w + u]; if (!dat && nc_xanh(p) < 9) continue; r += p >> 16 & 255; g += p >> 8 & 255; b += p & 255; n++; }
        that[i] = n >= 3; if (n) { m[i][0] = r / n; m[i][1] = g / n; m[i][2] = b / n; } co += that[i]; }
    if (!co) return 0;
    for (int i = 0; i < 8; i++) if (!that[i]) for (int d = 1; d < 8; d++) { int a = i - d, b = i + d; if (a >= 0 && that[a]) { memcpy(m[i], m[a], sizeof m[i]); break; } if (b < 8 && that[b]) { memcpy(m[i], m[b], sizeof m[i]); break; } }
    return co;
}

static inline int nc_co(int c, int r) { return c >= 0 && c < ng.ncol && r >= 0 && r < 31 && (ng.co[c] >> r & 1); }
/* co dang mang mau khac (chu de tuyet, do, vang, bien): 8 mau lay thang, bo mau lac (trung vat tren co) ; tra 1 neu la tuyet (trang, nhat mau) -> mep tuyet tran, khong ve la co */
static int nc_g[3], nc_gn;       /* mau co thuong gap cua khung truoc (chi khi co mang mau khac): o khong biet la gi (loi ra vao) ma giong mau nay thi cung la co */
static int nc_loc(int m[8][3], int g[3]) {
    int s[8]; for (int j = 0; j < 3; j++) { for (int i = 0; i < 8; i++) s[i] = m[i][j]; for (int i = 1; i < 8; i++) { int v = s[i], l = i; while (l && s[l - 1] > v) { s[l] = s[l - 1]; l--; } s[l] = v; } g[j] = (s[3] + s[4]) / 2; }
    for (int i = 0; i < 8; i++) if (abs(m[i][0] - g[0]) + abs(m[i][1] - g[1]) + abs(m[i][2] - g[2]) > 90) memcpy(m[i], g, 3 * sizeof(int));
    int lo = g[0] < g[1] ? g[0] : g[1], hi = g[0] > g[1] ? g[0] : g[1]; if (g[2] < lo) lo = g[2]; if (g[2] > hi) hi = g[2]; return lo > 128 && hi - lo < 62;
}

/* chia man thanh cac dai ngang cho nhieu luong: buoc 1 tone, buoc 2 lay mau co (1 luong, sau khi tone xong het), buoc 3 bong + bui co. Moi luong chi ghi trong dai cua minh */
#define NC_DAI 8
typedef struct { short c, r, h, dat; int m[8][3]; } nc_canh;         /* dat: 0 la co, 1 vet tran (cat, dat, tuyet) */
static nc_canh nc_ds[480]; static int nc_nds; static tgt nc_o; static int nc_lx, nc_ly;
static void nc_dai_y(const tgt *o, int k, int i, int *a, int *b) { int y0 = o->y0 * k, y1 = o->y1 * k; if (y1 > o->h) y1 = o->h; *a = y0 + (y1 - y0) * i / NC_DAI; *b = y0 + (y1 - y0) * (i + 1) / NC_DAI; }
/* 1 doan diem lien nhau: ngả sang tone nen, theo do sang cua chinh diem do (con thay van co) ; diem khong xanh thi giu nguyen */
static void nc_tone_doan(uint32_t *d, const uint8_t *W, int n, int tr, int tg, int tb, int tm) {
    int x = 0;
#ifdef G8_CO
    if (tm <= 256 && (tr | tg | tb) < 256) for (; x + 8 <= n; x += 8) {
        g8 w = G8_BYTE(W + x), r, g, b; if (g8_het(w)) continue; g8_doc(d + x, &r, &g, &b); g8 e = G8_TRUKEP(g, G8_MAX(r, b)); if (g8_het(e)) continue; e = g8_chon(e, 23, G8_1(256), G8_NHAN(e, G8_1(11)));
        w = G8_MIN(G8_NHANCAO(G8_NHAN(w, G8_1(tm)), e), G8_1(256)); g8 iw = G8_TRU(G8_1(256), w), s = G8_CONG(G8_PHAI(G8_CONG(G8_CONG(G8_NHAN(r, G8_1(77)), G8_NHAN(g, G8_1(150))), G8_NHAN(b, G8_1(29))), 8), G8_1(60)), m = G8_1(255);
        #define NC_1(c, t) G8_PHAI(G8_CONG(G8_NHAN(c, iw), G8_NHAN(G8_MIN(g8_nhan8(s, t), m), w)), 8)
        g8_ghi(d + x, NC_1(r, tr), NC_1(g, tg), NC_1(b, tb));
        #undef NC_1
    }
#endif
    for (; x < n; x++) {
        int w = W[x]; if (!w) continue; int v = (int)d[x], r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255, m = r > b ? r : b, e = g - m; if (e <= 0) continue; e = e > 23 ? 256 : e * 11; w = w * tm * e >> 16; int s = ((r * 77 + g * 150 + b * 29) >> 8) + 60, R = tr * s >> 8, G = tg * s >> 8, B = tb * s >> 8;
        if (R > 255) R = 255; if (G > 255) G = 255; if (B > 255) B = 255; r += (R - r) * w >> 8; g += (G - g) * w >> 8; b += (B - b) * w >> 8; d[x] = 0xFF000000u | (uint32_t)(r << 16 | g << 8 | b);
    }
}
static void nc_tone1(int luong, int dai) {
    tgt *o = &nc_o; int k = ng.k, CX0 = o->x0 * k, CX1 = o->x1 * k, CY0, CY1; (void)luong; if (CX1 > o->w) CX1 = o->w; nc_dai_y(o, k, dai, &CY0, &CY1); if (CX1 <= CX0 || CY1 <= CY0) return;
    int ox = nc_lx * k, oy = nc_ly * k, tr = nc_tr, tg = nc_tg, tb = nc_tb; if (ng.dem) { tr = tr * 141 >> 8; tg = tg * 156 >> 8; tb = tb * 205 >> 8; }
    /* 1. tone */
    int b2 = 2 * k; static __thread uint8_t *W; static __thread int Wn; int n = CX1 - CX0 + 4 * b2; if (Wn < n) { Wn = n + 64; W = (uint8_t *)realloc(W, (size_t)Wn); if (!W) { Wn = 0; return; } }
    for (int j = (CY0 - oy) / b2 > 0 ? (CY0 - oy) / b2 : 0; j < nc_mh; j++) {
        int ya = oy + j * b2, yb = ya + b2; if (ya >= CY1) break; const uint8_t *p = nc_m + (size_t)j * nc_mw, *q = j + 1 < nc_mh ? p + nc_mw : p; int i0 = (CX0 - ox) / b2 - 1, i1 = (CX1 - ox) / b2 + 1; if (i0 < 0) i0 = 0; if (i1 > nc_mw - 1) i1 = nc_mw - 1;
        for (int i = i0; i <= i1; i++) {                       /* chi lam tung khuc co tone */
            if (!p[i]) continue; int e = i; while (e <= i1 && p[e]) e++; int xa = ox + i * b2 - CX0, xb = xa + (e - i) * b2, u0 = xa < 0 ? 0 : xa, u1 = xb > CX1 - CX0 ? CX1 - CX0 : xb;
            if (u1 > u0) for (int y = ya < CY0 ? CY0 : ya; y < yb && y < CY1; y++) {
                int f = (y - ya) * 256 / b2; uint8_t *t = W;
                for (int c = i; c < e; c++, t += b2) { int a = p[c] * (256 - f) + q[c] * f, b = c < nc_mw - 1 && p[c + 1] ? p[c + 1] * (256 - f) + q[c + 1] * f : a, bu = (b - a) * 16 / b2, z = a * 16; for (int x = 0; x < b2; x++, z += bu) t[x] = (uint8_t)(z >> 12); }
                nc_tone_doan(o->px + (size_t)y * o->w + CX0 + u0, W + (u0 - xa), u1 - u0, tr, tg, tb, nc_tm);
            }
            i = e;
        } }
}
static void nc_bui1(int luong, int dai) {
    tgt *o = &nc_o; int k = ng.k, CX0 = o->x0 * k, CX1 = o->x1 * k, CY0, CY1; (void)luong; if (CX1 > o->w) CX1 = o->w; nc_dai_y(o, k, dai, &CY0, &CY1); if (CX1 <= CX0 || CY1 <= CY0) return; int ox = nc_lx * k, oy = nc_ly * k;
    /* 2, 3. bong + bui co tren mat gach */
    float gio = ng.t / 1000.f;
    for (int ii = 0; ii < nc_nds; ii++) {
        const nc_canh *cc = &nc_ds[ii]; int c = cc->c, r = cc->r, h = cc->h, dat = cc->dat, X = ox + c * 24 * k, Y = oy + r * 24 * k; const int (*m)[3] = cc->m; if (Y - 14 * k > CY1 || Y + 38 * k < CY0) continue;
        if (h >= 4) {                    /* goc loi cua cat / tuyet: noi vong cung giua hai vet tran canh nhau (lay dung hai dau cua hai dai) */
            int ph = h & 1, du = h >> 1 & 1, R = 11 * k, ky = NC_KY * k, uh = ((c + ph) * 24 + r * 53) * k % ky, uv = ((r + du) * 24 + c * 37) * k % ky; const nc_dai *a = &nc_dd[du ? 2 : 0], *b = &nc_dd[1]; if (!a->p || !b->p) continue; if (ph) uh = (uh + ky - 1) % ky; if (du) uv = (uv + ky - 1) % ky;
            for (int j = 0; j < R; j++) {
                int y = du ? Y + 24 * k - 1 - j : Y + j; if (y < CY0 || y >= CY1) continue; uint32_t *t = o->px + (size_t)y * o->w;
                for (int i = 0; i < R; i++) {
                    int x = ph ? X + 24 * k - 1 - i : X + i, d = (int)sqrtf((float)(i * i + j * j)); if (x < CX0 || x >= CX1 || d >= R - 1) continue; int g = i + j ? i * 256 / (i + j) : 128 /* 0 sat dai ngang o ben kia, 256 sat dai doc */;
                    const uint8_t *q = a->p + ((size_t)(du ? a->g - 1 - d : a->g + d) * a->w + uh) * 2, *w = b->p + ((size_t)uv * b->w + b->g + d) * 2; int A = (q[1] * (256 - g) + w[1] * g) >> 8, S = (q[0] * (256 - g) + w[0] * g) >> 8;
                    if (A < 255 && !du) { int e = d < 8 * k ? 8 * k - d : 0, z = (e * e * 92 / (64 * k * k)) * 5 >> 3; if (z) { uint32_t v = t[x]; int f = 256 - z; t[x] = 0xFF000000u | ((v & 0xFF00FF) * f >> 8 & 0xFF00FF) | ((v & 0xFF00) * f >> 8 & 0xFF00); } }
                    if (!A) continue; uint32_t v = t[x]; int R0 = m[0][0] * S >> 7, G = m[0][1] * S >> 7, B = m[0][2] * S >> 7; if (R0 > 255) R0 = 255; if (G > 255) G = 255; if (B > 255) B = 255; A += A >> 7; int r0 = v >> 16 & 255, g0 = v >> 8 & 255, b0 = v & 255;
                    t[x] = 0xFF000000u | (uint32_t)(r0 + ((R0 - r0) * A >> 8)) << 16 | (uint32_t)(g0 + ((G - g0) * A >> 8)) << 8 | (uint32_t)(b0 + ((B - b0) * A >> 8)); } }
            continue;
        }
        {
            const nc_dai *d = &(dat ? nc_dd : nc_d)[h == 0 ? 0 : h == 3 ? 2 : 1]; if (!d->p) continue; int doc = h == 1 || h == 2, Dg = d->g, day = doc ? d->w : d->h, L = 24 * k, goc = doc ? (r * 24 + c * 37) * k : (c * 24 + r * 53) * k, ky = NC_KY * k, via = nc_via(c, r) ? 18 * k : L, M[24 * 8][3]; if (k > 8) return;
            for (int i = 0; i < L; i++) { int z = i * 256 / (3 * k) - 85, a = z < 0 ? 0 : z >> 8, f = z < 0 ? 0 : z & 255, b; if (a > 7) a = 7; b = a < 7 ? a + 1 : 7; for (int e = 0; e < 3; e++) M[i][e] = m[a][e] * (256 - f) + m[b][e] * f; }          /* mau co doc theo mep */
            #define NC_TOI(t, z) do { uint32_t v = t; int f = 256 - (z); t = 0xFF000000u | ((v & 0xFF00FF) * f >> 8 & 0xFF00FF) | ((v & 0xFF00) * f >> 8 & 0xFF00); } while (0)
            #define NC_PHU(t, A, S, i) do { uint32_t v = t; int R = M[i][0] * (S) >> 15, G = M[i][1] * (S) >> 15, B = M[i][2] * (S) >> 15, w = (A) + ((A) >> 7), r0 = v >> 16 & 255, g0 = v >> 8 & 255, b0 = v & 255; if (R > 255) R = 255; if (G > 255) G = 255; if (B > 255) B = 255; \
                t = 0xFF000000u | (uint32_t)(r0 + ((R - r0) * w >> 8)) << 16 | (uint32_t)(g0 + ((G - g0) * w >> 8)) << 8 | (uint32_t)(b0 + ((B - b0) * w >> 8)); } while (0)
            /* j: ngang qua mep, tu trong co ra gach ; q: so diem da ra khoi mep (am: con trong co) ; lac: dau la dua theo gio */
            #define NC_LAC(q) ((q) > 0 && !dat ? (int)lroundf(.85f * k * (float)((q) * (q)) / (64.f * k * k) * sinf(gio * 1.7f + c * .55f + r)) : 0)
            if (!doc) {
                int i0 = X < CX0 ? CX0 - X : 0, i1 = X + L > CX1 ? CX1 - X : L;
                for (int j = 0; j < day; j++) {
                    int q = h == 3 ? Dg - 1 - j : j - Dg, y = h == 0 ? Y + j - Dg : Y + L + j - Dg; if (y < CY0 || y >= CY1) continue; uint32_t *t = o->px + (size_t)y * o->w + X; const uint8_t *s = d->p + (size_t)j * d->w * 2, *bs = j >= 2 * k ? s - (size_t)(2 * k - k / 2) * d->w * 2 : 0;
                    int u = (goc + i0 - NC_LAC(q)) % ky, e = q < 8 * k ? 8 * k - q : 0, z0 = q >= 0 && h == 0 ? e * e * 92 / (64 * k * k) : -1; if (u < 0) u += ky;
                    for (int i = i0; i < i1; i++) {
                        int A = s[u * 2 + 1]; if (z0 >= 0 && A < 255) { int z = z0; if (bs) { int us = u - k; if (us < 0) us += ky; z += bs[us * 2 + 1] * 84 >> 8; } if (z > 150) z = 150; if (dat) z = z * 5 >> 3; if (z) NC_TOI(t[i], z); }
                        if (A) NC_PHU(t[i], A, s[u * 2], i); if (++u == ky) u = 0; } }
            } else {
                int la[17 * 8], z0[17 * 8], j0 = 0, j1 = day; if (h == 1) { if (X - Dg < CX0) j0 = CX0 - X + Dg; if (X - Dg + day > CX1) j1 = CX1 - X + Dg; } else { if (X + L - 1 + Dg >= CX1) j0 = X + L + Dg - CX1; if (X + L - day + Dg < CX0) j1 = X + L + Dg - CX0; }
                for (int j = j0; j < j1; j++) { int q = j - Dg, e = q < 6 * k ? 6 * k - q : 0; la[j] = NC_LAC(q) / 2; z0[j] = q >= 0 ? e * e * 78 / (36 * k * k) : -1; }
                if (j1 > j0) for (int i = Y < CY0 ? CY0 - Y : 0; i < via && Y + i < CY1; i++) {
                    uint32_t *t = o->px + (size_t)(Y + i) * o->w + (h == 1 ? X - Dg : X + L - 1 + Dg); int g = (goc + i) % ky;
                    for (int j = j0; j < j1; j++) {
                        int u = g - la[j]; if (u < 0) u += ky; else if (u >= ky) u -= ky; const uint8_t *s = d->p + ((size_t)u * d->w + j) * 2; int A = s[1]; uint32_t *dp = h == 1 ? t + j : t - j;
                        if (z0[j] >= 0 && A < 255) { int z = z0[j]; if (j >= k) z += s[-2 * k + 1] * 60 >> 8; if (z > 130) z = 130; if (dat) z >>= 1; if (z) NC_TOI(*dp, z); }
                        if (A) NC_PHU(*dp, A, s[0], i); } }
            } }
    }
}
static void ng_mep(tgt *o, int lx, int ly) {
    int k = ng.k; if (!k || o->k != k || !nc_tm) return; nc_dung(k); nc_xep(); if (!nc_m) return;
    int CX0 = o->x0 * k, CY0 = o->y0 * k, CX1 = o->x1 * k, CY1 = o->y1 * k; if (CX1 > o->w) CX1 = o->w; if (CY1 > o->h) CY1 = o->h; if (CX1 <= CX0 || CY1 <= CY0) return; int ox = lx * k, oy = ly * k;
    nc_o = *o; nc_lx = lx; nc_ly = ly; c3_mo_luong(); c3_chay(nc_tone1, NC_DAI); nc_nds = 0;
    int c0 = (CX0 - ox) / (24 * k) - 1, c1 = (CX1 - ox) / (24 * k) + 1; if (c0 < 0) c0 = 0; if (c1 > ng.ncol - 1) c1 = ng.ncol - 1;
    static int nc_t; int coT = 0;         /* khung truoc co mep tuyet */
    int sg[3] = {0, 0, 0}, sn = 0;
    for (int c = c0; c <= c1; c++) for (int r = 0; r < 31; r++) {
        if (!nc_gach(c, r)) continue; int X = ox + c * 24 * k, Y = oy + r * 24 * k; if (Y > CY1 || Y + 24 * k < CY0) continue;
        for (int h = 0; h < 4; h++) {            /* 0 tren, 1 trai, 2 phai, 3 duoi */
            if (h == 0 ? r == 0 || nc_gach(c, r - 1) : h == 1 ? c == 0 || nc_gach(c - 1, r) : h == 2 ? c == ng.ncol - 1 || nc_gach(c + 1, r) : nc_via(c, r) || nc_gach(c, r + 1)) continue;
            if (nc_nds >= 480) break; int m[8][3]; int dt = ng.dat, xa = (dt ? 3 : 6) * k, co = h == 0 ? nc_lay(o, X, Y - xa, 1, 0, k, m, dt) : h == 1 ? nc_lay(o, X - xa, Y, 0, 1, k, m, dt) : h == 2 ? nc_lay(o, X + 24 * k + xa, Y, 0, 1, k, m, dt) : nc_lay(o, X, Y + 24 * k + xa, 1, 0, k, m, dt);
            int laco = co < 2 && !dt ? nc_co(h == 1 ? c - 1 : h == 2 ? c + 1 : c, h == 0 ? r - 1 : h == 3 ? r + 1 : r) : 0;
            if (laco || co < 2 && !dt && nc_gn) { int m2[8][3], g[3]; xa = 3 * k; int c2 = h == 0 ? nc_lay(o, X, Y - xa, 1, 0, k, m2, 1) : h == 1 ? nc_lay(o, X - xa, Y, 0, 1, k, m2, 1) : h == 2 ? nc_lay(o, X + 24 * k + xa, Y, 0, 1, k, m2, 1) : nc_lay(o, X, Y + 24 * k + xa, 1, 0, k, m2, 1); if (c2 >= 2) { int ty = nc_loc(m2, g); if (!laco && abs(g[0] - nc_g[0]) + abs(g[1] - nc_g[1]) + abs(g[2] - nc_g[2]) > 70) continue; co = c2; memcpy(m, m2, sizeof m); dt = ty; if (laco) { sg[0] += g[0]; sg[1] += g[1]; sg[2] += g[2]; sn++; } } }
            if (co < 2) continue; nc_canh *q = &nc_ds[nc_nds++]; q->c = (short)c; q->r = (short)r; q->h = (short)h; q->dat = (short)dt; memcpy(q->m, m, sizeof m); if (dt) coT = 1;
        }
        for (int h = 4; h < 8 && (ng.dat || nc_t); h++) {            /* goc: hai ben la gach, cheo goc la cat / tuyet */
            int dx = h & 1 ? 1 : -1, dy = h & 2 ? 1 : -1, x = c + dx, y = r + dy; if (nc_nds >= 480 || x < 0 || x >= ng.ncol || y < 0 || nc_gach(x, y) || !nc_gach(x, r) || !nc_gach(c, y) || nc_via(c, r) || dy < 0 && nc_via(c, y)) continue;
            int m[8][3], g[3]; if (nc_lay(o, X + (dx > 0 ? 24 * k + 3 * k : -3 * k), Y + (dy > 0 ? 24 * k + 3 * k : -3 * k), 0, 0, k, m, 1) < 2) continue; if (!ng.dat && (!nc_loc(m, g) || !nc_co(x, y))) continue;
            nc_canh *q = &nc_ds[nc_nds++]; q->c = (short)c; q->r = (short)r; q->h = (short)h; q->dat = 1; memcpy(q->m, m, sizeof m);
        } }
    nc_t = coT; nc_gn = sn; if (sn) for (int i = 0; i < 3; i++) nc_g[i] = sg[i] / sn;
    c3_chay(nc_bui1, NC_DAI);
}
