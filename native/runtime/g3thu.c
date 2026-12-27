/* g3thu.c - CHI co trong ban thu Linux (-DJ2N_G3THU): may thu khong co GPU nen canh 3D rat cham. J2N_G3GHI=TEP: khong ve canh, chi ghi moi lenh ve + hinh nguoi + lop
 * giao dien ra tep de choi o toc do that ; platform/linux/quay3.c doc lai tep do, ve bang dung ma cua app o net cao roi dong thanh video. Dang tep: {'H'|'C'|'T', ms, co nen, co that, du lieu zlib} */
#include <zlib.h>
static FILE *g3_gf; static pthread_mutex_t g3_gmu = PTHREAD_MUTEX_INITIALIZER; static double g3_gt0;
static int g3_ghi_mo(void) { static int d; if (!d) { d = 1; const char *p = getenv("J2N_G3GHI"); if (p) { g3_gf = fopen(p, "wb"); g3_gt0 = c3_gio(); } } return g3_gf != 0; }
static void g3_ghi_khuc(char k, const void *a, size_t na, const void *b, size_t nb) {
    uLong c = compressBound((uLong)(na + nb)); uint8_t *v = (uint8_t *)malloc(na + nb), *z = (uint8_t *)malloc(c); memcpy(v, a, na); if (nb) memcpy(v + na, b, nb); compress2(z, &c, v, (uLong)(na + nb), 1); int32_t h[4] = {k, (int32_t)(c3_gio() - g3_gt0), (int32_t)c, (int32_t)(na + nb)}; pthread_mutex_lock(&g3_gmu); fwrite(h, 4, 4, g3_gf); fwrite(z, 1, c, g3_gf); fflush(g3_gf); pthread_mutex_unlock(&g3_gmu); free(v); free(z);
}
static int g3_ghi_hinh(int cho, int loai, const uint32_t *p, int w, int h, int k, float gx, float gy) { if (!g3_ghi_mo()) return 0; int32_t d[7] = {cho, loai, w, h, k, c3_bi(gx), c3_bi(gy)}; g3_ghi_khuc('H', d, sizeof d, p, (size_t)w * h * 4); return 1; }
static int g3_ghi_canh(const int32_t *a, int n, int x0, int y0, int w, int h, int pw, int ph) { if (!g3_ghi_mo()) return 0; int32_t d[7] = {n, x0, y0, w, h, pw, ph}; g3_ghi_khuc('C', d, sizeof d, a, (size_t)n * 4); return 1; }
static int g3_ghi_lop(const uint32_t *px, int w, int h) {          /* lop giao dien: chi ghi cho khac khung truoc (xor) cho nhe */
    if (!g3_gf) return 0; static uint32_t *cu, *b; static int cw, ch; size_t n = (size_t)w * h; int32_t d[3] = {w, h, cw == w && ch == h}; if (!d[2]) { free(cu); free(b); cu = (uint32_t *)malloc(n * 4); b = (uint32_t *)malloc(n * 4); cw = w; ch = h; memcpy(b, px, n * 4); } else for (size_t i = 0; i < n; i++) b[i] = px[i] ^ cu[i]; memcpy(cu, px, n * 4); g3_ghi_khuc('T', d, sizeof d, b, n * 4); return 1;
}
