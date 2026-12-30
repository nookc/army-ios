/*
 * song.c - ban 88: SONG, HO cua khu ngoai troi do may chu gui (MapMoi.java). Bo o cua game chi co ao chu nhat; o day bo song cong tu do.
 * Java dua xuong qua Graphics.drawRGB(a, SH_MA, ...), a[0] = lenh:
 *   1 nap khu: a[1] so hieu, a[2] cot, a[3] hang, a[4] kq, a[5] so so nguyen, a[6..] cac hinh (diem game):
 *        1, n, (x, y, ban kinh) x n    dong song (noi cac diem)          2, x, y, rx, ry   ho          3, x, y, rx, ry   dao / doi dat an ra (tru di)
 *        4, x, y0, y1, rong            thac nuoc do tu y0 xuong y1        5, n, (x, y) x n   duong troi cua canh hoa, vet sang (theo dong nuoc)
 *        6, x, y, rx, ry               bai cat (chi hien phan tren bo ; cho nuoc cham cat khong co da, khong co vach dat)
 *   2 ve: goc ban do = (x, y) dang doi ; a[1] bit 0 ban dem ; a[4] = 1 neu da ve. Goi sau khi ve nen, truoc vat the va nguoi        5 bo
 * Truong khoang cach toi bo (duong = trong nuoc) tinh 1 lan, luoi 3 diem. O co bo: hinh dung yen (da cuoi, dat, co ru) tinh 1 lan roi giu; nuoc, song vo bo chay moi khung.
 */
#include "gop8.h"
#define SH_MA 0x53480000
#define SH_B 3                      /* buoc luoi (diem game) */
#ifndef SH_N
#define SH_N 420                    /* so o co bo giu san toi da */
#endif
typedef struct { int o, dung; uint32_t *m; uint8_t *w; } sh_oc;      /* o ban do, khung dung gan nhat, mau tinh, do sau (0 = khong phai nuoc) */
static struct {
    int ma, c, r, W, H, n; float *d, *cat; uint8_t *loai; int *chi;        /* loai o: 0 khong nuoc, 1 co bo, 2 toan nuoc ; chi: o -> cho trong bang giu */
    int th[4][4], nth; int nd; float (*dg)[2]; float dai;            /* thac ; duong troi */
    int k, dem, chu; float co[3]; uint8_t *t1, *t2; int tw; uint32_t bang[256]; sh_oc oc[SH_N]; int noc, khung;
    float ra1[96], ra2[96];
} sh;

static inline uint32_t sh_bam(uint32_t a) { a ^= a >> 16; a *= 0x7FEB352Du; a ^= a >> 15; a *= 0x846CA68Bu; return a ^ a >> 16; }
static inline float sh_so(int x, int y, int s) { return (sh_bam((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)s * 83492791u) & 0xFFFFFF) / 16777216.f; }
static inline float sh_em(float a, float b, float x) { x = (x - a) / (b - a); x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
static inline float sh_kep(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
/* nhieu tron, lap theo n o */
static float sh_nh(float x, float y, int n, int s) {
    int i = (int)floorf(x), j = (int)floorf(y); float a = x - i, b = y - j; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); int i1 = i + 1, j1 = j + 1; if (n) { i = ((i % n) + n) % n; j = ((j % n) + n) % n; i1 = ((i1 % n) + n) % n; j1 = ((j1 % n) + n) % n; }
    return (sh_so(i, j, s) * (1 - a) + sh_so(i1, j, s) * a) * (1 - b) + (sh_so(i, j1, s) * (1 - a) + sh_so(i1, j1, s) * a) * b;
}
static void sh_bo_giu(void) { for (int i = 0; i < SH_N; i++) { free(sh.oc[i].m); free(sh.oc[i].w); } memset(sh.oc, 0, sizeof sh.oc); sh.noc = 0; if (sh.chi) for (int i = 0; i < sh.c * sh.r; i++) sh.chi[i] = -1; }
static void sh_bo(void) { sh_bo_giu(); free(sh.d); free(sh.cat); sh.cat = 0; free(sh.loai); free(sh.chi); free(sh.dg); sh.d = 0; sh.loai = 0; sh.chi = 0; sh.dg = 0; sh.ma = sh.nd = sh.nth = 0; }
static inline float sh_lay2(const float *f, float x, float y) {
    x *= 1.f / SH_B; y *= 1.f / SH_B; if (x < 0) x = 0; if (y < 0) y = 0; int i = (int)x, j = (int)y; if (i > sh.W - 2) i = sh.W - 2; if (j > sh.H - 2) j = sh.H - 2; float a = x - i, b = y - j; if (a > 1) a = 1; if (b > 1) b = 1; const float *p = f + (size_t)j * sh.W + i;
    return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[sh.W] * (1 - a) + p[sh.W + 1] * a) * b;
}
static inline float sh_lay(float x, float y) { return sh_lay2(sh.d, x, y); }          /* khoang cach toi bo tai (x, y) diem game */
/* thanh phan doc cua huong ra giua nuoc: 1 = bo tren (nuoc o phia duoi, nhin thay vach dat), -1 = bo duoi */
static inline float sh_doc(float x, float y) { float gx = sh_lay(x + 3, y) - sh_lay(x - 3, y), gy = sh_lay(x, y + 3) - sh_lay(x, y - 3); return gy / (sqrtf(gx * gx + gy * gy) + .001f); }

static int sh_nap(const int32_t *a, int n) {
    int C = a[2], R = a[3], m = a[5]; if (C < 4 || R < 4 || C > 250 || R > 60 || m < 0 || 6 + m > n) return 0; sh_bo(); sh.c = C; sh.r = R; sh.W = C * 24 / SH_B + 1; sh.H = R * 24 / SH_B + 1; size_t N = (size_t)sh.W * sh.H;
    sh.d = (float *)malloc(N * 4); sh.loai = (uint8_t *)calloc((size_t)C * R, 1); sh.chi = (int *)malloc((size_t)C * R * 4); if (!sh.d || !sh.loai || !sh.chi) { sh_bo(); return 0; }
    for (size_t i = 0; i < N; i++) sh.d[i] = -99; for (int i = 0; i < C * R; i++) sh.chi[i] = -1; const int32_t *p = a + 6, *e = p + m;
    for (int l = 0; l < 2; l++) for (p = a + 6; p < e;) {                          /* luot 0: song, ho ; luot 1: dao */
        int t = *p++;
        if (t == 1) { int q = *p++; if (!l) for (int i = 0; i + 1 < q; i++) {
                float x0 = p[i * 3], y0 = p[i * 3 + 1], r0 = p[i * 3 + 2], dx = p[i * 3 + 3] - x0, dy = p[i * 3 + 4] - y0, dr = p[i * 3 + 5] - r0, L = dx * dx + dy * dy + .01f, M = (r0 > r0 + dr ? r0 : r0 + dr) + 40; int i0 = (int)((fminf(x0, x0 + dx) - M) / SH_B), i1 = (int)((fmaxf(x0, x0 + dx) + M) / SH_B) + 1, j0 = (int)((fminf(y0, y0 + dy) - M) / SH_B), j1 = (int)((fmaxf(y0, y0 + dy) + M) / SH_B) + 1;
                if (i0 < 0) i0 = 0; if (j0 < 0) j0 = 0; if (i1 > sh.W - 1) i1 = sh.W - 1; if (j1 > sh.H - 1) j1 = sh.H - 1;
                for (int j = j0; j <= j1; j++) for (int c = i0; c <= i1; c++) { float x = c * SH_B - x0, y = j * SH_B - y0, u = sh_kep((x * dx + y * dy) / L, 0, 1), X = x - dx * u, Y = y - dy * u, d = r0 + dr * u - sqrtf(X * X + Y * Y), *o = sh.d + (size_t)j * sh.W + c; if (d > *o) *o = d; }
            } p += q * 3; }
        else if (t == 2 || t == 3) { if (l == (t == 3)) { float x0 = p[0], y0 = p[1], rx = p[2], ry = p[3]; for (int j = 0; j < sh.H; j++) for (int c = 0; c < sh.W; c++) {
                float x = c * SH_B - x0, y = j * SH_B - y0, g = atan2f(y / ry, x / rx), q = 1 + .055f * sinf(g * 3 + x0) + .035f * sinf(g * 5 + y0), u = x / (rx * q), v = y / (ry * q), k0 = sqrtf(u * u + v * v), k1 = sqrtf(u * u / (rx * rx) + v * v / (ry * ry)) + 1e-6f, d = k0 * (1 - k0) / k1, *o = sh.d + (size_t)j * sh.W + c; if (k0 < .02f) d = rx < ry ? rx : ry; if (d < -90) continue;
                if (t == 3) { if (-d < *o) *o = -d; } else { float h = sh_kep(.5f + .5f * (d - *o) / 16, 0, 1); *o = *o * (1 - h) + d * h + 16 * h * (1 - h); } } } p += 4; }         /* noi em voi song */
        else if (t == 6) { if (!l) { if (!sh.cat) { sh.cat = (float *)malloc(N * 4); if (sh.cat) for (size_t i = 0; i < N; i++) sh.cat[i] = -99; } if (sh.cat) { float x0 = p[0], y0 = p[1], rx = p[2], ry = p[3]; for (int j = 0; j < sh.H; j++) for (int c = 0; c < sh.W; c++) {
                float x = c * SH_B - x0, y = j * SH_B - y0, g = atan2f(y / ry, x / rx), q = 1 + .06f * sinf(g * 4 + 1) + .04f * sinf(g * 7), u = x / (rx * q), v = y / (ry * q), k0 = sqrtf(u * u + v * v), k1 = sqrtf(u * u / (rx * rx) + v * v / (ry * ry)) + 1e-6f, d = k0 < .02f ? ry : k0 * (1 - k0) / k1, *o = sh.cat + (size_t)j * sh.W + c; if (d > *o) *o = d; } } } p += 4; }
        else if (t == 4) { if (!l && sh.nth < 4) memcpy(sh.th[sh.nth++], p, 16); p += 4; }
        else if (t == 5) { int q = *p++; if (!l && !sh.dg && q > 1) { sh.dg = malloc((size_t)q * 8); if (sh.dg) { sh.nd = q; for (int i = 0; i < q; i++) { sh.dg[i][0] = p[i * 2]; sh.dg[i][1] = p[i * 2 + 1]; } } } p += q * 2; }
        else break;
    }
    for (int j = 0; j < sh.H; j++) for (int c = 0; c < sh.W; c++) { float *o = sh.d + (size_t)j * sh.W + c, x = c * SH_B, y = j * SH_B; if (*o > -40 && *o < 40) *o += (sh_nh(x / 34.f, y / 30.f, 0, 3) - .5f) * 6.5f + (sh_nh(x / 11.f, y / 11.f, 0, 4) - .5f) * 2.4f; }
    int q = 24 / SH_B; for (int j = 0; j < R; j++) for (int c = 0; c < C; c++) { float mn = 1e9f, mx = -1e9f; for (int y = -1; y <= q + 1; y++) for (int x = -1; x <= q + 1; x++) { int X = c * q + x, Y = j * q + y; if (X < 0 || Y < 0 || X >= sh.W || Y >= sh.H) continue; float v = sh.d[(size_t)Y * sh.W + X]; if (v < mn) mn = v; if (v > mx) mx = v; } int z = mx < -4.5f ? 0 : mn > 13 ? 2 : 1; if (!z && sh.cat) { float m2 = -99; for (int y = -1; y <= q + 1; y++) for (int x = -1; x <= q + 1; x++) { int X = c * q + x, Y = j * q + y; if (X >= 0 && Y >= 0 && X < sh.W && Y < sh.H && sh.cat[(size_t)Y * sh.W + X] > m2) m2 = sh.cat[(size_t)Y * sh.W + X]; } z = m2 > -5; } sh.loai[j * C + c] = (uint8_t)z; }
    sh.n = C * R; sh.ma = a[1]; return 1;
}

/* hoa tiet song: 2 lop van sang dang mang luoi, lap 96 diem ; tw = be ngang ke ca phan chep them */
static void sh_van(int k) {
    int W = 96 * k; free(sh.t1); free(sh.t2); sh.tw = W + 24 * k; sh.t1 = (uint8_t *)malloc((size_t)sh.tw * W); sh.t2 = (uint8_t *)malloc((size_t)sh.tw * W); if (!sh.t1 || !sh.t2) { free(sh.t1); free(sh.t2); sh.t1 = sh.t2 = 0; return; }
    for (int l = 0; l < 2; l++) {
        uint8_t *t = l ? sh.t2 : sh.t1; int n = l ? 5 : 6;
        for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) {
            float u = (x + .5f) / W, v = (y + .5f) / W, wx = (sh_nh(u * 4, v * 4, 4, 11 + l) - .5f) * .9f, wy = (sh_nh(u * 4, v * 4, 4, 21 + l) - .5f) * .9f, px = u * n + wx, py = v * n * 1.5f + wy; int N1 = n, N2 = n * 3 / 2 + (n * 3 & 1 ? 0 : 0); py = v * N2 + wy;
            int i = (int)floorf(px), j = (int)floorf(py); float f1 = 9, f2 = 9; for (int b = -1; b <= 1; b++) for (int c = -1; c <= 1; c++) { int I = ((i + c) % N1 + N1) % N1, J = ((j + b) % N2 + N2) % N2; float dx = i + c + .5f + (sh_so(I, J, 31 + l) - .5f) * .8f - px, dy = j + b + .5f + (sh_so(I, J, 41 + l) - .5f) * .8f - py, d = sqrtf(dx * dx + dy * dy); if (d < f1) { f2 = f1; f1 = d; } else if (d < f2) f2 = d; }
            float g = f2 - f1, s = expf(-g * g * 60) * .80f + expf(-g * 4.2f) * .26f; s *= .45f + .7f * sh_nh(u * 3, v * 3, 3, 51 + l); s += .20f * sh_em(.35f, .8f, sh_nh(u * 4, v * 6, 2 * (2 + 0 * l), 55 + l)); t[(size_t)y * sh.tw + x] = (uint8_t)(sh_kep(s, 0, 1) * 255);
        }
        for (int y = 0; y < W; y++) memcpy(t + (size_t)y * sh.tw + W, t + (size_t)y * sh.tw, (size_t)24 * k);
    }
}
static inline uint32_t sh_mau(float r, float g, float b) { return 0xFF000000u | (uint32_t)sh_kep(r, 0, 255) << 16 | (uint32_t)sh_kep(g, 0, 255) << 8 | (uint32_t)sh_kep(b, 0, 255); }
static void sh_doc_mau(float d, float *m) {          /* mau nuoc theo do sau */
    static const float S[6][4] = {{0, 104, 176, 212}, {3, 134, 200, 224}, {10, 158, 215, 232}, {24, 136, 202, 228}, {44, 108, 183, 219}, {90, 88, 164, 208}}; int i = 0; while (i < 4 && d > S[i + 1][0]) i++; float t = sh_kep((d - S[i][0]) / (S[i + 1][0] - S[i][0]), 0, 1); for (int z = 0; z < 3; z++) m[z] = S[i][z + 1] * (1 - t) + S[i + 1][z + 1] * t;
}
/* tinh hinh dung yen cua 1 o co bo */
static void sh_la(sh_oc *q, int k, float X0, float Y0, float x, float y, float dx, float dy, float L, float rg, const float *m) {      /* 1 ngon co cong, goc toi ngon sang */
    int n = 24 * k; float cx = x + dx * L * .55f, cy = y + dy * L * .55f, ex = x + dx * L * .82f, ey = y + dy * L * .60f + L * .42f; float px = x, py = y; int N = 5;
    for (int i = 1; i <= N; i++) {
        float t = (float)i / N, u = 1 - t, qx = u * u * x + 2 * u * t * cx + t * t * ex, qy = u * u * y + 2 * u * t * cy + t * t * ey, r0 = rg * (1 - .80f * (t - 1.f / N)), r1 = rg * (1 - .80f * t), vx = qx - px, vy = qy - py, l2 = vx * vx + vy * vy + 1e-5f; int a0 = (int)((fminf(px, qx) - r0 - .4f - X0) * k), a1 = (int)((fmaxf(px, qx) + r0 + .4f - X0) * k) + 1, b0 = (int)((fminf(py, qy) - r0 - .4f - Y0) * k), b1 = (int)((fmaxf(py, qy) + r0 + .4f - Y0) * k) + 1;
        if (a0 < 0) a0 = 0; if (b0 < 0) b0 = 0; if (a1 > n) a1 = n; if (b1 > n) b1 = n;
        for (int yy = b0; yy < b1; yy++) for (int xx = a0; xx < a1; xx++) {
            float gx = X0 + (xx + .5f) / k - px, gy = Y0 + (yy + .5f) / k - py, z = sh_kep((gx * vx + gy * vy) / l2, 0, 1), ddx = gx - vx * z, ddy = gy - vy * z, d = sqrtf(ddx * ddx + ddy * ddy), rr = r0 + (r1 - r0) * z, A = sh_kep((rr - d) * k + .5f, 0, 1); if (A <= .01f) continue; float tt = t - (1 - z) / N, s = .60f + .62f * tt + (d / rr > .55f ? -.16f : .05f); size_t p = (size_t)yy * n + xx; uint32_t c = sh_mau(m[0] * s, m[1] * s, m[2] * s), cu = q->m[p]; uint32_t ca = cu >> 24;
            if (ca == 255) { q->m[p] = blend((uint32_t)(A * 255) << 24 | (c & 0xFFFFFF), cu); if (A > .45f) q->w[p] = 0; } else if (A * 255 > ca) q->m[p] = (uint32_t)(A * 255) << 24 | (c & 0xFFFFFF);
        }
        px = qx; py = qy;
    }
}
#define SH_D0 .50f                  /* mat nuoc ban dem: xanh tham, con sang hon da va dat 1 chut */
#define SH_D1 .68f
#define SH_D2 .86f
static void sh_tinh(sh_oc *q, int k) {
    int n = 24 * k, c = q->o % sh.c, r = q->o / sh.c; float X0 = c * 24.f, Y0 = r * 24.f; memset(q->m, 0, (size_t)n * n * 4); memset(q->w, 0, (size_t)n * n);
    float dc = sh.dem ? .64f : 1.f;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        float u = X0 + (x + .5f) / k, v = Y0 + (y + .5f) / k, d = sh_lay(u, v), ca = sh.cat ? sh_lay2(sh.cat, u, v) : -99; if (d < -4.2f && ca < -4) continue; float ct = 0; if (ca > -4) { ca += (sh_nh(u * .13f, v * .13f, 0, 65) - .5f) * 7 + (sh_nh(u * .6f, v * .6f, 0, 66) - .5f) * 2.4f; ct = sh_em(-1.2f, 1.6f, ca); } float ny = d < 15 ? sh_doc(u, v) : 0, len = ny > 0 ? ny : 0, f1 = sh_nh(u * .72f, v * .16f, 0, 61), f2 = sh_nh(u * 1.5f, v * .30f, 0, 62);
        float co = (f1 * 1.5f + f2 * .7f - .9f) * (.5f + .5f * len), e = d - co, H = .9f + 4.6f * sh_em(.05f, .85f, len); if (ct > 0) { e = d * ct + e * (1 - ct); H *= 1 - ct; }          /* co: mep dat khong thang ; H: be cao vach dat nhin thay */
        size_t i = (size_t)y * n + x;
        if (e < 0 && ct > .01f) {                                      /* bai cat: hat lam tam, vet song uot sat nuoc */
            float g = sh_nh(u * 2.1f, v * 2.1f, 0, 67), g2 = sh_nh(u * .11f, v * .22f, 0, 68), wet = sh_em(-11 - 5 * g2, -2, d), s = (.93f + .10f * g + .07f * (g2 - .5f)) * dc, so = sh_so((int)(u * 1.6f), (int)(v * 1.6f), 69); if (so > .988f) s *= 1.10f; else if (so < .012f) s *= .80f;
            q->m[i] = (uint32_t)(ct * 255) << 24 | (sh_mau((246 - 50 * wet) * s, (222 - 58 * wet) * s, (164 - 52 * wet) * s) & 0xFFFFFF); continue; }
        if (e < 0) { float a = sh_em(-3.0f, 0, e); if (a > .02f) q->m[i] = (uint32_t)(a * 70) << 24 | 0x0A1E06; continue; }           /* mep co toi dan */
        if (e < H) {                                                       /* vach dat */
            float t = e / H, g = sh_nh(u * .55f, v * .9f, 0, 63), g2 = sh_nh(u * 1.9f, v * 2.6f, 0, 60), s = (.72f + .30f * g + .22f * (g2 - .5f)) * (1 - .30f * t) * dc; q->m[i] = sh_mau(196 * s, 154 * s, 92 * s); continue; }
        float w = e - H, m[3]; sh_doc_mau(w * .9f, m); if (ct > 0) { float z = ct * (1 - sh_em(0, 13, w)) * .62f; m[0] = m[0] * (1 - z) + 226 * z; m[1] = m[1] * (1 - z) + 216 * z; m[2] = m[2] * (1 - z) + 170 * z; } float bt = 1 - .26f * len * (1 - sh_em(.5f, 7.f, w)), nn = 1 + (sh_nh(u * .10f, v * .14f, 0, 64) - .5f) * .12f; bt *= nn; if (sh.dem) { m[0] *= SH_D0; m[1] *= SH_D1; m[2] *= SH_D2; } q->m[i] = sh_mau(m[0] * bt, m[1] * bt, m[2] * bt); int ww = (int)(w * 8); q->w[i] = (uint8_t)(ww < 1 ? 1 : ww > 255 ? 255 : ww);
    }
    /* da ven bo: tung cum, hon to hon nho, mat nham (khong bong), mau nhu da tren co cua game */
    const float S = 7.0f; float fk = (float)k; static const float M[4][3] = {{206, 202, 216}, {190, 188, 204}, {214, 208, 206}, {178, 178, 196}};
    for (int j = (int)floorf((Y0 - 8) / S); j * S < Y0 + 32; j++) for (int i = (int)floorf((X0 - 8) / S); i * S < X0 + 32; i++) {
        float cx = (i + .5f + (sh_so(i, j, 71) - .5f) * .62f) * S, cy = (j + .5f + (sh_so(i, j, 72) - .5f) * .62f) * S, cum = sh_nh(cx / 46.f, cy / 40.f, 0, 81), d = sh_lay(cx, cy); if (cum < .54f || d < -1.f || d > 11 || sh.cat && sh_lay2(sh.cat, cx, cy) > -5) continue; float len = sh_doc(cx, cy); if (len < 0) len = 0; float H = .9f + 4.6f * sh_em(.05f, .85f, len); if (d > H + 4.0f || d < H - 2.6f) continue;
        float h = sh_so(i, j, 73); if (h > .82f) continue; float rx = S * (.36f + .30f * sh_so(i, j, 74)), ry = rx * (.66f + .18f * sh_so(i, j, 75)); const float *mm = M[(int)(sh_so(i, j, 77) * 3.99f)]; float pa = sh_so(i, j, 78) * 6.28f;
        int x0 = (int)((cx - X0 - rx * 1.2f - 1) * fk), x1 = (int)((cx - X0 + rx * 1.2f + 1) * fk) + 1, y0 = (int)((cy - Y0 - rx * 1.2f - 1) * fk), y1 = (int)((cy - Y0 + rx * 1.2f + 2.6f) * fk) + 1; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > n) x1 = n; if (y1 > n) y1 = n;
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
            float u = X0 + (x + .5f) / k - cx, v = Y0 + (y + .5f) / k - cy, a = u / rx, b = v / ry, g = atan2f(b, a), go = 1 + .10f * cosf(g * 3 + pa) + .07f * cosf(g * 5 + pa * 2), r2 = sqrtf(a * a + b * b) / go; size_t p = (size_t)y * n + x;
            if (r2 >= 1) { float b2 = (v - 1.3f) / ry, r3 = sqrtf(a * a + b2 * b2) / go; if (r3 < 1.1f && (q->m[p] >> 24) == 255) { uint32_t z = q->m[p]; float s = .74f + .26f * sh_em(.7f, 1.1f, r3); q->m[p] = sh_mau((z >> 16 & 255) * s, (z >> 8 & 255) * s, (z & 255) * s); } continue; }
            float tr = sh_em(.62f, -.35f, b + a * .25f), nh = sh_nh((u + cx) * .9f, (v + cy) * .9f, 0, 79) * .6f + sh_nh((u + cx) * 2.2f, (v + cy) * 2.2f, 0, 80) * .4f, s = .62f + .40f * tr + (nh - .5f) * .26f, vi = sh_em(.80f, .97f, r2); s *= 1 - .50f * vi;
            q->m[p] = sh_mau(mm[0] * s * dc, mm[1] * s * dc, mm[2] * s * dc); q->w[p] = 0;
        }
    }
    /* co ru: mau lay tu chinh co dang ve o cho nay (chu de nao, ngay hay dem deu khop) */
    for (int j = (int)floorf((Y0 - 11) / 1.7f); j * 1.7f < Y0 + 34; j++) for (int i = (int)floorf((X0 - 11) / 1.25f); i * 1.25f < X0 + 35; i++) {
        float x = (i + sh_so(i, j, 82)) * 1.25f, y = (j + sh_so(i, j, 83)) * 1.7f, d = sh_lay(x, y); if (d > .5f || d < -2.4f || sh.cat && sh_lay2(sh.cat, x, y) > -3) continue; float h = sh_so(i, j, 84); if (h > .74f) continue; float gx = sh_lay(x + 3, y) - sh_lay(x - 3, y), gy = sh_lay(x, y + 3) - sh_lay(x, y - 3), z = 1 / (sqrtf(gx * gx + gy * gy) + .001f), l = gy * z; gx *= z;
        float hx = gx * .8f + (sh_so(i, j, 85) - .5f) * .9f, hy = l > 0 ? .55f + .35f * l : -.62f + .5f * l, L = (l > 0 ? 3.6f + 2.6f * l : 3.2f) * (.75f + .7f * sh_so(i, j, 86)), sg = .80f + .42f * sh_so(i, j, 87), m[3] = {sh.co[0] * sg * (.94f + .16f * sh_so(i, j, 88)), sh.co[1] * sg, sh.co[2] * sg * .92f}; z = 1 / sqrtf(hx * hx + hy * hy); sh_la(q, k, X0, Y0, x, y, hx * z, hy * z, L, .62f + .30f * sh_so(i, j, 89), m);
    }
}

#define SH_VAN(a, b) (((a) * (b) >> 8) + ((a) + (b) >> 3))          /* cho hai lop van gap nhau thi sang, mot lop thi mo */
#ifndef SH_O
#define SH_O 1200                   /* so o nuoc ve trong 1 khung */
#endif
typedef struct { int o, lx, ly, chi; } sh_vo; static sh_vo sh_ds[SH_O]; static int sh_nds; static tgt sh_dt; static int64_t sh_t; static int sh_u1, sh_v1, sh_u2, sh_v2; static uint8_t sh_foam[256];
/* 1 doan mat nuoc: mau nen + van sang ; m = 0: 1 mau nen deu (cc), khac 0: mau nen tung diem */
static void sh_doan(uint32_t *d, const uint8_t *a, const uint8_t *b, const uint32_t *m, int n, uint32_t cc, int s, int sang) {
    int x = 0, R = cc >> 16 & 255, G = cc >> 8 & 255, U = cc & 255;
#ifdef G8_CO
    g8 r = G8_1(R), g = G8_1(G), u = G8_1(U); const g8 sg = G8_1(sang), k256 = G8_1(256), k220 = G8_1(220);
    for (; x + 8 <= n; x += 8) {
        const g8 p = G8_BYTE(a + x), q = G8_BYTE(b + x), h = G8_MIN(g8_nhan8(G8_CONG(G8_PHAI(G8_NHAN(p, q), 8), G8_PHAI(G8_CONG(p, q), 3)), s), k220), ih = G8_TRU(k256, h), sh_ = G8_NHAN(sg, h); if (m) g8_doc(m + x, &r, &g, &u);
        g8_ghi(d + x, G8_PHAI(G8_CONG(G8_NHAN(r, ih), sh_), 8), G8_PHAI(G8_CONG(G8_NHAN(g, ih), sh_), 8), G8_PHAI(G8_CONG(G8_NHAN(u, ih), sh_), 8));
    }
#endif
    for (; x < n; x++) { if (m) { R = m[x] >> 16 & 255; G = m[x] >> 8 & 255; U = m[x] & 255; } int h = SH_VAN(a[x], b[x]) * s >> 8; if (h > 220) h = 220; d[x] = 0xFF000000u | (uint32_t)((R + ((sang - R) * h >> 8)) << 16 | (G + ((sang - G) * h >> 8)) << 8 | (U + ((sang - U) * h >> 8))); }
}
static void sh_ve1(int l, int id) {
    (void)l; const sh_vo *v = &sh_ds[id]; tgt *o = &sh_dt; int k = o->k, n = 24 * k, X0 = v->lx * k, Y0 = v->ly * k, x0 = X0 > o->x0 * k ? X0 : o->x0 * k, y0 = Y0 > o->y0 * k ? Y0 : o->y0 * k, x1 = X0 + n < o->x1 * k ? X0 + n : o->x1 * k, y1 = Y0 + n < o->y1 * k ? Y0 + n : o->y1 * k; if (x1 > o->w) x1 = o->w; if (y1 > o->h) y1 = o->h; if (x0 >= x1 || y0 >= y1) return;
    int c = v->o % sh.c, r = v->o / sh.c, W = 96 * k; sh_oc *q = v->chi >= 0 ? &sh.oc[v->chi] : 0; if (q && q->o != v->o) {
        double s[3] = {0, 0, 0}; int m = 0, b = k < 2 ? 1 : k; for (int y = y0; y < y1; y += b) for (int x = x0; x < x1; x += b) { float d = sh_lay(c * 24 + (x - X0 + .5f) / k, r * 24 + (y - Y0 + .5f) / k); if (d > -5) continue; uint32_t z = o->px[(size_t)y * o->w + x]; int R = z >> 16 & 255, G = z >> 8 & 255, B = z & 255; if (G < R - 40) continue; s[0] += R; s[1] += G; s[2] += B; m++; } if (m > 40) { for (int i = 0; i < 3; i++) sh.co[i] = (float)(s[i] / m); }
        q->o = v->o; sh_tinh(q, k); }
    int mu = (c % 4) * n, mv = (r % 4) * n; int m = x1 - x0, da = x0 - X0;
    float g[2][2]; if (!q) for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) g[j][i] = sh_lay((c + i) * 24.f, (r + j) * 24.f) - 1;
    for (int y = y0; y < y1; y++) {
        int yy = y - Y0; uint32_t *d = o->px + (size_t)y * o->w + x0; const uint8_t *a = sh.t1 + (size_t)((mv + yy + sh_v1) % W) * sh.tw + (mu + sh_u1) % W + da, *b = sh.t2 + (size_t)((mv + yy + sh_v2) % W) * sh.tw + (mu + sh_u2) % W + da;
        if (!q) {                                       /* toan nuoc: mau theo do sau, tron deu trong o */
            float f = (yy + .5f) / n, p0 = g[0][0] * (1 - f) + g[1][0] * f, p1 = g[0][1] * (1 - f) + g[1][1] * f; int B = 4 * k, sang = sh.dem ? 206 : 255;
            for (int x = 0; x < m;) {
                int i = (x + da) / B, e = (i + 1) * B - da; if (e > m) e = m; float t = p0 + (p1 - p0) * ((i + .5f) * B / n); int z = (int)(t * 4); uint32_t cc = sh.bang[z < 0 ? 0 : z > 255 ? 255 : z]; int s = z < 60 ? 250 : z > 200 ? 150 : 250 - (z - 60) * 100 / 140; if (sh.dem) s = s * 5 / 8;
                sh_doan(d + x, a + x, b + x, 0, e - x, cc, s, sang); x = e;
            }
            continue;
        }
        const int sang = sh.dem ? 206 : 255; const uint32_t *s = q->m + (size_t)yy * n + da; const uint8_t *w = q->w + (size_t)yy * n + da;
        for (int x = 0; x < m; x++) {
            int z = w[x]; if (z >= 90) { int e = x + 1; while (e < m && w[e] >= 90) e++; sh_doan(d + x, a + x, b + x, s + x, e - x, 0, sh.dem ? 150 : 240, sang); x = e - 1; continue; }          /* xa bo: khong co song vo */
            uint32_t cc = s[x], al = cc >> 24; if (!al) continue; if (al != 255) { d[x] = blend(cc, d[x]); continue; } if (!z) { d[x] = cc; continue; }
            int h = SH_VAN(a[x], b[x]) * (sh.dem ? 150 : 240) >> 8; if (z < 90) { int p = (z * 5 / 2 + (a[x] >> 2) + (b[x] >> 2) + (int)(sh_t / 9)) & 255; h += sh_foam[p] * (90 - z) >> 7; }
            int R = (int)(cc >> 16 & 255), G = (int)(cc >> 8 & 255), U = (int)(cc & 255); if (h > 220) h = 220; d[x] = 0xFF000000u | (uint32_t)(R + ((sang - R) * h >> 8)) << 16 | (uint32_t)(G + ((sang - G) * h >> 8)) << 8 | (uint32_t)(U + ((sang - U) * h >> 8));
        }
    }
}
static void sh_diem(tgt *o, float x, float y, float rx, float ry, float goc, uint32_t mau, float A, int kieu) {       /* 1 dom bau duc mem ; kieu 1: canh hoa (vien ro) */
    int k = o->k; x *= k; y *= k; rx *= k; ry *= k; float M = (rx > ry ? rx : ry) + 1; int x0 = (int)(x - M), x1 = (int)(x + M) + 1, y0 = (int)(y - M), y1 = (int)(y + M) + 1; if (x0 < o->x0 * k) x0 = o->x0 * k; if (y0 < o->y0 * k) y0 = o->y0 * k; if (x1 > o->x1 * k) x1 = o->x1 * k; if (y1 > o->y1 * k) y1 = o->y1 * k; if (x1 > o->w) x1 = o->w; if (y1 > o->h) y1 = o->h;
    float c = cosf(goc), s = sinf(goc); for (int j = y0; j < y1; j++) { uint32_t *d = o->px + (size_t)j * o->w; for (int i = x0; i < x1; i++) { float a = i + .5f - x, b = j + .5f - y, u = (a * c + b * s) / rx, v = (b * c - a * s) / ry, q = u * u + v * v; if (q >= 1) continue; float e = kieu ? (q > .7f ? (1 - q) / .3f : 1) : (1 - q) * (1 - q); e *= A; if (e < .01f) continue; if (e > 1) e = 1; d[i] = blend((uint32_t)(e * 255) << 24 | (mau & 0xFFFFFF), d[i]); } }
}
static int sh_ve(int co_, tgt *o, int lx, int ly) {          /* co_: bit 0 ban dem ; bit 8.. chu de (doi thi tinh lai co ru) */
    int dem = co_ & 1, chu = co_ >> 8;
    if (!sh.ma || o->k < 1) return 0; int k = o->k; if (sh.k != k || sh.dem != dem || sh.chu != chu || !sh.t1) { sh_bo_giu(); sh.k = k; sh.dem = dem; sh.chu = chu; if (!sh.co[1]) { sh.co[0] = 88; sh.co[1] = 190; sh.co[2] = 40; } sh_van(k); if (!sh.t1) return 0; for (int i = 0; i < 256; i++) { float m[3]; sh_doc_mau(i / 4.f * .9f, m); if (dem) { m[0] *= SH_D0; m[1] *= SH_D1; m[2] *= SH_D2; } sh.bang[i] = sh_mau(m[0], m[1], m[2]); } for (int i = 0; i < 256; i++) { float p = i / 256.f; sh_foam[i] = (uint8_t)(150 * powf(.5f + .5f * cosf(p * 6.2831853f), 7) * (dem ? .5f : 1)); } }
    sh.khung++; static int64_t t0; int64_t t = fx_ms(); if (!t0) t0 = t; sh_t = t -= t0; int W = 96 * k; sh_u1 = W - 1 - (int)(t * 7 * k / 1000) % W; sh_v1 = (int)(t * 3 * k / 1000) % W; sh_u2 = W - 1 - (int)(t * 12 * k / 1000) % W; sh_v2 = W - 1 - (int)(t * 4 * k / 1000) % W; sh_dt = *o; sh_nds = 0;
    int c0 = (int)floorf((o->x0 - lx) / 24.f), c1 = (o->x1 - lx + 23) / 24, r0 = (int)floorf((o->y0 - ly) / 24.f), r1 = (o->y1 - ly + 23) / 24; if (c0 < 0) c0 = 0; if (r0 < 0) r0 = 0; if (c1 > sh.c) c1 = sh.c; if (r1 > sh.r) r1 = sh.r;
    for (int r = r0; r < r1; r++) for (int c = c0; c < c1; c++) {
        int i = r * sh.c + c, l = sh.loai[i], q = -1; if (!l || sh_nds >= SH_O) continue;
        if (l == 1) {
            q = sh.chi[i]; if (q >= 0 && sh.oc[q].dung == -1) q = -1;
            if (q < 0) {                                /* tim cho: cho trong, khong thi cho lau khong dung nhat */
                if (sh.noc < SH_N) q = sh.noc++; else { int b = 0; for (int z = 1; z < SH_N; z++) if (sh.oc[z].dung < sh.oc[b].dung) b = z; if (sh.oc[b].dung == sh.khung) continue; q = b; for (int z = 0; z < sh.n; z++) if (sh.chi[z] == q) { sh.chi[z] = -1; break; } }
                sh_oc *e = &sh.oc[q]; size_t n = (size_t)(24 * k) * (24 * k); if (!e->m) e->m = (uint32_t *)malloc(n * 4); if (!e->w) e->w = (uint8_t *)malloc(n); if (!e->m || !e->w) continue; e->o = -1; sh.chi[i] = q;
            }
            sh.oc[q].dung = sh.khung;
        }
        sh_vo *v = &sh_ds[sh_nds++]; v->o = i; v->lx = lx + c * 24; v->ly = ly + r * 24; v->chi = q;
    }
    if (sh_nds) { c3_mo_luong(); if (sh_nds < 6 || c3_ho.nl < 2) for (int i = 0; i < sh_nds; i++) sh_ve1(0, i); else c3_chay(sh_ve1, sh_nds); }
    /* vet sang va canh hoa troi theo dong nuoc */
    if (sh.nd > 1) {
        float L = 0; for (int i = 1; i < sh.nd; i++) L += hypotf(sh.dg[i][0] - sh.dg[i - 1][0], sh.dg[i][1] - sh.dg[i - 1][1]); int N = (int)(L / 17); if (N > 260) N = 260;
        for (int i = 0; i < N; i++) {
            float h1 = sh_so(i, 1, 91), h2 = sh_so(i, 2, 91), h3 = sh_so(i, 3, 91), v = 9 + 9 * h1, s = fmodf(L * i / N + h2 * 30 + t * v / 1000.f, L), q = 0, x = 0, y = 0, tx = 1, ty = 0; for (int j = 1; j < sh.nd; j++) { float ax = sh.dg[j][0] - sh.dg[j - 1][0], ay = sh.dg[j][1] - sh.dg[j - 1][1], z = hypotf(ax, ay); if (q + z >= s) { float f = (s - q) / (z + .001f); x = sh.dg[j - 1][0] + ax * f; y = sh.dg[j - 1][1] + ay * f; tx = ax / (z + .001f); ty = ay / (z + .001f); break; } q += z; }
            if (x + lx < o->x0 - 60 || x + lx > o->x1 + 60) continue; float be = (h3 - .5f) * 58 + 4 * sinf(t / 1700.f + i), X = x - ty * be, Y = y + tx * be, d = sh_lay(X, Y); if (d < 9) continue; float A = sh_em(9, 15, d) * sh_em(0, 40, s) * sh_em(0, 40, L - s), g = atan2f(ty, tx);
            if (i % 3 == 0) { float lac = sinf(t / 800.f + i * 1.3f); sh_diem(o, X + lx, Y + ly + 1.1f, 2.5f, 1.3f, g + lac, 0x0A3A5A, A * .35f, 0); sh_diem(o, X + lx, Y + ly, 2.1f + .5f * h1, 1.25f, g + i + lac * .7f, i % 2 ? 0xFFB4D2 : 0xFFE3EE, A * (dem ? .65f : .96f), 1); }
            else sh_diem(o, X + lx, Y + ly, 9 + 7 * h1, .75f, g, 0xFFFFFF, A * (.30f + .22f * sinf(t / 600.f + i * 2.1f)) * (dem ? .5f : 1), 0);
        }
    }
    /* thac nuoc */
    for (int i = 0; i < sh.nth; i++) {
        int x = sh.th[i][0], y0 = sh.th[i][1], y1 = sh.th[i][2], w = sh.th[i][3], X0 = (lx + x - w / 2) * k, X1 = (lx + x + w / 2) * k, Y0 = (ly + y0) * k, Y1 = (ly + y1) * k, a0 = X0 > o->x0 * k ? X0 : o->x0 * k, a1 = X1 < o->x1 * k ? X1 : o->x1 * k, b0 = Y0 > o->y0 * k ? Y0 : o->y0 * k, b1 = Y1 < o->y1 * k ? Y1 : o->y1 * k; if (a1 > o->w) a1 = o->w; if (b1 > o->h) b1 = o->h; if (a0 >= a1) continue; int f1 = (int)(t * 62 * k / 1000), f2 = (int)(t * 88 * k / 1000);
        for (int yy = b0; yy < b1; yy++) {
            uint32_t *d = o->px + (size_t)yy * o->w; int v = yy - Y0, r1 = ((v / 3 - f1 / 3) % W + W) % W, r2 = ((v / 4 - f2 / 4 + 31 * k) % W + W) % W; const uint8_t *p = sh.t1 + (size_t)r1 * sh.tw, *q = sh.t2 + (size_t)r2 * sh.tw; float ph = (float)v / (Y1 - Y0); int day = (int)(ph > .72f ? (ph - .72f) * 420 : 0) + (ph < .10f ? (int)((.10f - ph) * 700) : 0);
            for (int xx = a0; xx < a1; xx++) { int u = xx - X0; float e = sh_em(0, 2.6f, (float)u / k) * sh_em(0, 2.6f, (float)(X1 - xx) / k); int h = p[(u * 2 + 13 * k) % W] + q[(u * 3) % W] - 60; h = h < 0 ? 0 : h * 5 / 4; h += day; if (h > 255) h = 255; int R = 96 + (h * 159 >> 8), G = 184 + (h * 71 >> 8), B = 226 + (h * 29 >> 8); if (dem) { R = R * 5 / 9; G = G * 5 / 9; B = B * 5 / 9; } if (e > .01f) d[xx] = blend((uint32_t)(e * 250) << 24 | (uint32_t)R << 16 | (uint32_t)G << 8 | (uint32_t)B, d[xx]); }
        }
        for (int j = 0; j < 26; j++) { float h1 = sh_so(j, i, 95), h2 = sh_so(j, i, 96), ti = fmodf(t / (900.f + 500 * h1) + h2, 1), X = x + (h1 * 1.24f - .62f) * w + sinf(j * 2.f) * 3 * ti, Y = y1 - 1 + (h2 - .5f) * 7 - ti * (6 + 7 * h2), r = 3.0f + 6.5f * ti * (.5f + h2); sh_diem(o, X + lx, Y + ly, r, r * .72f, 0, 0xFFFFFF, (1 - ti) * (dem ? .34f : .62f), 0); }
    }
    return 1;
}
static void sh_lenh(int32_t *a, int n, tgt *o, int lx, int ly) {
    if (n < 5) return; if (a[0] == 1) { a[4] = n > 6 && sh_nap(a, n); return; } if (a[0] == 2) { a[4] = o && sh_ve(a[1], o, lx, ly); return; } if (a[0] == 5) sh_bo();
}
