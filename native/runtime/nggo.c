/* nggo.c - go noi cua mat gach (khong lam meo gach): ban do so vien (goi nen phan 11: moi vien trong o lap 1 so, 0 = khe) va phap tuyen mep vien, de mep gach bat sang khi co hinh sang boi qua ben duoi */
#ifdef NG_GO_KIEU
typedef struct { uint8_t *id; int8_t *nm; } ng_go;
#else
static void ng_go_bo(ng_go *d) { free(d->id); free(d->nm); memset(d, 0, sizeof *d); }
static int ng_go_so(ng_go *d, const uint8_t *s, int sw, int k) {
    int W = 96 * k; d->id = (uint8_t *)malloc((size_t)W * W); if (!d->id) return 0;
    for (int y = 0; y < W; y++) { const uint8_t *p = s + (size_t)((2 * y + 1) * sw / (2 * W)) * sw; uint8_t *q = d->id + (size_t)y * W; for (int x = 0; x < W; x++) q[x] = p[(2 * x + 1) * sw / (2 * W)]; } return 1;
}
static int8_t *ng_go_lam(const uint32_t *a, int W, int k, const uint8_t *id) {
    if (!a) return 0; size_t n = (size_t)W * W; float *f = (float *)malloc(n * 8); int8_t *o = (int8_t *)malloc(n * 2); if (!f || !o) { free(f); free(o); return 0; } float *g = f + n;
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; uint32_t v = a[i]; f[i] = ((v >> 16 & 255) * 3 + (v >> 8 & 255) * 5 + (v & 255)) / 9.f; float m = 1; if (id) { int c = id[i]; m = c && c == id[(size_t)y * W + (x + 1 == W ? 0 : x + 1)] && c == id[(size_t)(y + 1 == W ? 0 : y + 1) * W + x] ? 1 : 0; } g[i] = m; }
    ng_nhoe(f, W, W, .30f * k, 1); ng_nhoe(g, W, W, .42f * k, 1);
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) {
        size_t R = (size_t)W, i = y * R + x; int x0 = x ? x - 1 : W - 1, x1 = x + 1 < W ? x + 1 : 0, y0 = y ? y - 1 : W - 1, y1 = y + 1 < W ? y + 1 : 0;
        float gx = (g[y * R + x1] - g[y * R + x0]) * 95.f * k + (f[y * R + x1] - f[y * R + x0]) * 1.1f * k, gy = (g[y1 * R + x] - g[y0 * R + x]) * 95.f * k + (f[y1 * R + x] - f[y0 * R + x]) * 1.1f * k; o[i * 2] = (int8_t)(gx > 127 ? 127 : gx < -127 ? -127 : gx); o[i * 2 + 1] = (int8_t)(gy > 127 ? 127 : gy < -127 ? -127 : gy);
    }
    free(f); return o;
}
#endif
