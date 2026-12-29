/* quay3.c - ban thu Linux: doc tep J2N_G3GHI (g3thu.c) va ve lai bang dung ma cua app o net cao.
 *   quay3 TEP ra.mp4 RONG CAO FPS [tu_giay den_giay]      hoac   quay3 TEP anh_%d.ppm RONG CAO 0 giay1 giay2 ... (chup vai khung)
 * J2N_G3MUC = muc dep (0..5), GOI = tep ct75.bin, CANH / NV = canh.bin, nv.bin */
#define _GNU_SOURCE 1
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>
#include <zlib.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#define J2N_GL 1
#define G3_QUAY 1
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include "stb_image.h"
static int g3_quay_bo;          /* 1 = khung nay chi chay dang nguoi, khong ve */
/* lop giao dien ghi lai (lopve.c) khong dung o day */
#define DL_OW 32
#define DL_OH 16
#define DL_NO 2048
static int dl_k, dl_ow, dl_oh, dl_xin; static uint64_t dl_moi[DL_NO]; static int dl_xong(const uint32_t *px) { (void)px; return 0; }
#include <stddef.h>
void kma_goi(uint32_t ma, uint64_t vt, uint8_t *b, size_t n) { (void)ma; (void)vt; (void)b; (void)n; }      /* o day goi de tran, khong ma hoa */
#include "../../runtime/ct3d.c"
#include "../../runtime/g3.c"
#include "../../runtime/g3nv.c"
#include "../../runtime/g3ct.c"
#include "../../runtime/g3app.c"
static EGLDisplay gd; static EGLContext gc; static int gw, gh; static GLuint gfb, grb; static uint32_t *gpx; static FILE *ong; static const char *kieu; static int soanh, viet;
void plat_log(const char *s) { fprintf(stderr, "%s\n", s); } int plat_gl_co(void) { return 1; } int plat_gl_bat(int b) { (void)b; return 1; } int plat_xoay(int n) { (void)n; return 0; } void plat_gl_nha(void) {} const char *plat_data_dir(void) { return "/tmp"; }
int plat_gl_lay(int *w, int *h, unsigned *d) { *w = gw; *h = gh; *d = gfb; return 1; }
void plat_gl_xong(void) { if (!viet) return; glBindFramebuffer(GL_FRAMEBUFFER, gfb); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, gw, gh, GL_RGBA, GL_UNSIGNED_BYTE, gpx); static uint8_t *b; if (!b) b = (uint8_t *)malloc((size_t)gw * gh * 3); for (int y = 0; y < gh; y++) { const uint32_t *s = gpx + (size_t)(gh - 1 - y) * gw; uint8_t *d = b + (size_t)y * gw * 3; for (int x = 0; x < gw; x++) { d[x * 3] = (uint8_t)s[x]; d[x * 3 + 1] = (uint8_t)(s[x] >> 8); d[x * 3 + 2] = (uint8_t)(s[x] >> 16); } } if (ong) for (int i = 0; i < viet; i++) fwrite(b, 3, (size_t)gw * gh, ong); else { char p[300]; snprintf(p, sizeof p, kieu, soanh++); FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", gw, gh); fwrite(b, 3, (size_t)gw * gh, f); fclose(f); } }
int g3_giai_nen(uint8_t *ra, size_t nra, const uint8_t *vao, size_t nvao) { uLongf n = (uLongf)nra; return uncompress(ra, &n, vao, (uLong)nvao) == Z_OK && n == nra; } uint32_t g3_crc(uint32_t c, const uint8_t *p, size_t n) { return (uint32_t)crc32(c, p, (uInt)n); }
static uint8_t *doc(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); } fseek(f, 0, 2); *n = ftell(f); rewind(f); uint8_t *b = (uint8_t *)malloc((size_t)*n); if (fread(b, 1, (size_t)*n, f) != (size_t)*n) exit(1); fclose(f); return b; }
int main(int c, char **v) {
    gw = atoi(v[3]); gh = atoi(v[4]); int fps = atoi(v[5]); kieu = v[2]; PFNEGLGETPLATFORMDISPLAYEXTPROC g = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT"); gd = g(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, 0); EGLint A, B, n; eglInitialize(gd, &A, &B); eglBindAPI(EGL_OPENGL_ES_API); EGLint ca[] = {EGL_SURFACE_TYPE, 0, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE}, xa[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE}; EGLConfig cf; eglChooseConfig(gd, ca, &cf, 1, &n); gc = eglCreateContext(gd, cf, 0, xa); if (!eglMakeCurrent(gd, EGL_NO_SURFACE, EGL_NO_SURFACE, gc)) { fprintf(stderr, "khong mo duoc GL\n"); return 1; }
    glGenFramebuffers(1, &gfb); glGenRenderbuffers(1, &grb); glBindRenderbuffer(GL_RENDERBUFFER, grb); glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, gw, gh); glBindFramebuffer(GL_FRAMEBUFFER, gfb); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, grb); gpx = (uint32_t *)malloc((size_t)gw * gh * 4);
    long k; uint8_t *q = doc(getenv("CANH"), &k); if (!c3_nap(q, (size_t)k)) return 1; q = doc(getenv("NV"), &k); if (!c3_nap(q, (size_t)k)) return 1; q = doc(getenv("GOI"), &k); if (getenv("GOI_MA")) g3_tep_nap((uint32_t)strtoul(getenv("GOI_MA"), 0, 16));      /* goi tai len: chuong trinh ve, tep trong phan phu (ct<ma>.dat o thu muc du lieu) */
    G.a2c = 1; if (getenv("J2N_G3NHE") && atoi(getenv("J2N_G3NHE"))) { G.nhe = 1; g3_bm = 1024; } if (!g3_nap(q, (size_t)k)) { fprintf(stderr, "nap hong: %s\n", g3_loi); return 1; } free(q); g3_mac_dinh(); if (!g3_len_dong()) return 1; g3_a.tt = 2; memcpy(c3_h, g3_h, sizeof c3_h);
    double tu = fps && c > 6 ? atof(v[6]) : 0, den = fps && c > 7 ? atof(v[7]) : 1e9; if (fps) { char p[600]; snprintf(p, sizeof p, "ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -r %d -i - -c:v libx264 -preset fast -crf %s -pix_fmt yuv420p -movflags +faststart %s", gw, gh, fps, getenv("CRF") ? getenv("CRF") : "19", v[2]); ong = popen(p, "w"); }
    FILE *f = fopen(v[1], "rb"); int32_t h[4]; long so = 0, ve = 0, da = 0; int moc = 6; uint32_t *tam = 0; size_t ntam = 0; int32_t *canh = 0; int nc = 0; double gio0 = c3_gio(); int32_t *dc = 0; uint32_t *lop = 0;
    while (fread(h, 4, 4, f) == 4) {
        uint8_t *z = (uint8_t *)malloc((size_t)h[2]), *b = (uint8_t *)malloc((size_t)h[3]); if (fread(z, 1, (size_t)h[2], f) != (size_t)h[2]) break; uLongf L = (uLongf)h[3]; uncompress(b, &L, z, (uLong)h[2]); free(z); double t = h[1] * .001; int32_t *d = (int32_t *)b;
        if (h[0] == 'H') { int cho = d[0], loai = d[1] & 15, mot = d[1] >> 4; if (loai == 1 && getenv("BOCANH") && cho == atoi(getenv("BOCANH"))) { free(b); continue; } g3vn V; memset(&V, 0, sizeof V); g3vn *w = (g3vn *)calloc(1, sizeof *w); w->cho = cho; w->loai = loai; w->w = d[2]; w->h = d[3]; w->k = d[4]; w->mot = mot; w->gx = c3_fl(d[5]); w->gy = c3_fl(d[6]); size_t s = (size_t)d[2] * d[3] * 4; w->px = (uint32_t *)malloc(s); memcpy(w->px, d + 7, s); if (loai == 0 && w->gx > 0) g3_an[cho] = 1; int h1 = mot ? w->h : w->h / 2; w->xong = 1; if (loai == 0) { nv_dung(w->px, w->w, w->k, mot ? 2 : 0, &w->T, cho ? 8 : 16); nv_san(&w->T); } else if (loai == 1) nv_canh_dung(cho, w->px, w->w, h1, w->k, w->gx, w->gy, mot, &w->C); else nv_hq_doi(cho, w->px, w->w, h1, mot, &w->Q); g3vn **e = &g3_v.ra; while (*e) e = &(*e)->ke; *e = w; for (int c0 = 0; g3_v.ra && c0 < 60; c0++) g3_len_hinh(); }
        else if (h[0] == 'C') { free(dc); dc = (int32_t *)b; b = 0; canh = dc + 7; nc = dc[0]; }
        else if (h[0] == 'T') { static uint32_t *cu; static size_t nc_; size_t n = (size_t)d[0] * d[1]; if (n != nc_) { free(cu); cu = (uint32_t *)calloc(n, 4); nc_ = n; } uint32_t *m = (uint32_t *)(d + 3); if (d[2]) for (size_t i = 0; i < n; i++) cu[i] ^= m[i]; else memcpy(cu, m, n * 4); lop = cu; if (!canh) { free(b); continue; }
            int chup = 0; so++; if (fps) { long can = (long)((t - tu) * fps); viet = t < tu || t > den ? 0 : (int)(can - da); if (viet < 0) viet = 0; if (viet > 0) da += viet; if (t > den) break; } else { viet = 0; while (moc < c && t >= atof(v[moc])) { moc++; chup = viet = 1; } if (moc >= c && !chup) break; }
            size_t s = (size_t)dc[5] * dc[6]; if (s > ntam) { free(tam); tam = (uint32_t *)malloc(s * 4); ntam = s; } if (viet) { g3_muc_tay = getenv("J2N_G3MUC") ? atoi(getenv("J2N_G3MUC")) : 4; if (g3_muc_ < 0) g3_dat_muc(g3_muc_tay); c3_lenh(canh, nc, tam, dc[5], dc[1], dc[2], dc[3], dc[4], 1, dc[6]); if (getenv("DEM")) fprintf(stderr, "t %.1f muc %d %dx%d: %d lenh %d nghin tg = bong gan %d xa %d, vat %d la %d co %d dat %d, nguoi + khac %d\n", t, g3_muc_, G.W, G.H, G.dem[0], G.dem[1] / 1000, G.dem[2] / 1000, G.dem[3] / 1000, G.dem[4] / 1000, G.dem[5] / 1000, G.dem[6] / 1000, G.dem[7] / 1000, (G.dem[1] - G.dem[2] - G.dem[3] - G.dem[4] - G.dem[5] - G.dem[6] - G.dem[7]) / 1000);  g3_trinh(lop, d[0], d[1]); ve++; if (ve % 50 == 0) fprintf(stderr, "%.1f giay phim, %ld khung, %.0f giay may\n", t, ve, (c3_gio() - gio0) / 1000); }
            else { /* khong ve khung nay: van chay dang nguoi (lo xo, buoc chan) cho lien mach */ g3_quay_bo = 1; c3_lenh(canh, nc, tam, dc[5], dc[1], dc[2], dc[3], dc[4], 1, dc[6]); g3_quay_bo = 0; g3_co3d = 0; }
        }
        free(b);
    }
    if (ong) pclose(ong); fprintf(stderr, "xong: %ld khung ghi, ve %ld, %.0f giay may\n", so, ve, (c3_gio() - gio0) / 1000); return 0;
}
