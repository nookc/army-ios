/* g3.c - may ve 3D bang GPU (OpenGL ES 3.0) cua Chien Truong Sinh Ton (app 75).
 * Ve thang len mat man (co san khung GL do nen tang mo) : bong nang 2 tang, dat tron 5 chat, cay la that co loc nang, co tung ngon, nuoc, troi may, nhan vat 3D.
 * Toa do: x dong, y len, z bac, met ; nhin: R phai, U len, D toi truoc. Goi "CT02" (dong_goi.py). */
#if defined(__APPLE__)
#include <TargetConditionals.h>
#define GLES_SILENCE_DEPRECATION 1
#include <OpenGLES/ES3/gl.h>
#include <OpenGLES/ES3/glext.h>
#else
#include <GLES3/gl3.h>
#endif
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "g3_shader.h"
#if (defined(__APPLE__) && TARGET_OS_SIMULATOR) || (defined(__ANDROID__) && defined(__x86_64__)) || defined(G3_TT_LINUX)
#define G3_TT 1                /* may ao: co phan tu kiem thu g3tt.c */
#endif
static int g3_bm = 2048;              /* canh ban do bong ; may yeu 1024 (vao shader qua BM) */
#define G3_PI 3.14159265f
typedef struct { GLuint id; int w, h, lop; } g3tex;
typedef struct { uint16_t tex, co; uint32_t dau, so; } g3nhom;                    /* co: 1 la (cat alpha), 2 hai mat */
typedef struct { GLuint vb, ib, vao; int nv, ni, nh; g3nhom h[16]; float r, y0, y1; } g3mh;
typedef struct { float x, y, z, s, c, sn, sang, rn; } g3ban;                      /* 1 ban sao */
#define G3_NTX 160
#define G3_LOPT 136          /* chat dat: moi lop 1 hinh rieng (khong dung mang hinh: vai may ve tra mau den voi mang hinh nen) */
#define G3_NMH 512
#define G3_LOD 4
static g3tex g3_tx[G3_NTX]; static g3mh g3_mh[G3_NMH];
#define G3_S 640.0f
#define G3_N 257
static float g3_h[G3_N * G3_N]; static uint8_t *g3_co, *g3_mauco;                  /* do day co 512 x 512 ; mau co 512 x 512 x 3 */
typedef struct { uint8_t loai, pad; uint16_t i; float x, y, z, g, s, r; } g3vat;
static g3vat *g3_vat; static int g3_nvat;
#define G3_O 40
static int g3_o0[G3_O * G3_O + 1], *g3_ov;
static struct {
    int nap, W, H; float C[3], R[3], U[3], D[3], F, cy, yaw, pitch, t, Q[3], gio; float VP[16], S[2][16], sr[2], sc[2][3];
    GLuint ubo, bongFB[3], bongT[3], ban, coB4[4], coI[2], coVao[2], datVB, datIB, datVao, nuocVB, nuocIB, nuocVao, trongVao; int nuocN, coN[2], coLN[2]; float coX, coZ; int coMoi; int a2c, nhe; float caoco; double nn[8]; int dem[8]; float phoi; float kLod, kCo;         /* kLod: nhan cu ly doi mo hinh gon, kCo: do day co 0..1 */
    int bongCo, xaT, xaBuoc, xaNen; float xaC[3], xaS[16], xaSc[3];         /* bong xa dung dan qua nhieu khung vao tam du (xaT = tam dang dung 1 / 2) */
} G;
static const float G3_NANG[3] = {-.6113f, .743f, -.272f};
static uint32_t g3_u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t g3_bam(uint32_t x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; x ^= x >> 15; return x; }
static float g3_cao(float x, float z) {
    float fx = x * .4f, fz = z * .4f; if (!(fx > 0)) fx = 0; if (!(fz > 0)) fz = 0; if (fx > G3_N - 1.001f) fx = G3_N - 1.001f; if (fz > G3_N - 1.001f) fz = G3_N - 1.001f;
    int i = (int)fx, j = (int)fz; float a = fx - i, b = fz - j; const float *p = g3_h + j * G3_N + i; return a >= b ? p[0] + (p[1] - p[0]) * a + (p[G3_N + 1] - p[1]) * b : p[0] + (p[G3_N + 1] - p[G3_N]) * a + (p[G3_N] - p[0]) * b;
}
/* ---------------------------------------------------------------- chuong trinh */
typedef struct { GLuint id; GLint u[12]; } g3ct;
enum { CT_DAT, CT_VAT, CT_LA, CT_BONG, CT_CO, CT_NUOC, CT_TROI, CT_NGUOI, CT_VIEN, CT_BNG, CT_HU, CT_XA, CT_THAN, CT_HET };
static g3ct g3_ct[CT_HET + 4]; static char g3_loi[2048];
static GLuint g3_dich(GLenum k, const char *const *s, int n, const char *ten) {
    GLuint o = glCreateShader(k); glShaderSource(o, n, s, 0); glCompileShader(o); GLint ok = 0; glGetShaderiv(o, GL_COMPILE_STATUS, &ok);
    if (!ok) { char b[1600] = ""; glGetShaderInfoLog(o, sizeof b, 0, b); snprintf(g3_loi, sizeof g3_loi, "%s: %s", ten, b); fprintf(stderr, "[g3] loi dich %s\n%s\n", ten, b); glDeleteShader(o); return 0; } return o;
}
static char *g3_chu(const char *ten, char duoi);
/* goi do hoa co the mang san chuong trinh ve moi (phan phu cuoi goi, loai 6, ten "<ten>.v" / "<ten>.f"): dich hong thi dung ban trong app */
static int g3_tao1(int c, const char *ten, const char *v, const char *const *f, int nf, const char *const *u);
static int g3_tao(int c, const char *ten, const char *v, const char *const *f, int nf, const char *const *u) {
    char *a = g3_chu(ten, 'v'), *b = g3_chu(ten, 'f'); if (a || b) { const char *q[1] = {b}; int r = g3_tao1(c, ten, a ? a : v, b ? q : f, b ? 1 : nf, u); free(a); free(b); if (r) return 1; g3_loi[0] = 0; } return g3_tao1(c, ten, v, f, nf, u);
}
static int g3_tao1(int c, const char *ten, const char *v, const char *const *f, int nf, const char *const *u) {
    const char *vs[3] = {G3_DAU, G3_KHUNG, v}; char dn[96]; snprintf(dn, sizeof dn, "%s%s#define BM %d.\n", G.a2c ? "#define A2C 1\n" : "", G.nhe ? "#define NHE 1\n" : "", g3_bm); const char *fs[8] = {G3_DAU, dn, G3_KHUNG}; for (int i = 0; i < nf; i++) fs[3 + i] = f[i];
    GLuint a = g3_dich(GL_VERTEX_SHADER, vs, 3, ten), b = g3_dich(GL_FRAGMENT_SHADER, fs, 3 + nf, ten); if (!a || !b) return 0; GLuint p = glCreateProgram(); glAttachShader(p, a); glAttachShader(p, b); glLinkProgram(p); GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); glDeleteShader(a); glDeleteShader(b);
    if (!ok) { char l[1600] = ""; glGetProgramInfoLog(p, sizeof l, 0, l); snprintf(g3_loi, sizeof g3_loi, "%s: %s", ten, l); fprintf(stderr, "[g3] loi noi %s\n%s\n", ten, l); glDeleteProgram(p); return 0; }
    g3_ct[c].id = p; glUseProgram(p); GLuint k = glGetUniformBlockIndex(p, "Kh"); if (k != GL_INVALID_INDEX) glUniformBlockBinding(p, k, 0);
    static const char *const SM[] = {"B0", "B1", "tBong", "tA", "tN", "tS", "tM", "tH", "tT", "a1", "a2", "a3", "a4", "n0", "n1", "n2", "n3", "n4", 0}; for (int i = 0; SM[i]; i++) { GLint l = glGetUniformLocation(p, SM[i]); if (l >= 0) glUniform1i(l, i < 13 ? i : i == 13 ? 4 : i == 14 ? 7 : i == 15 ? 8 : i - 3); }          /* moi ten hinh 1 o co dinh */
    for (int i = 0; i < 12; i++) g3_ct[c].u[i] = -1; for (int i = 0; u && u[i]; i++) g3_ct[c].u[i] = glGetUniformLocation(p, u[i]); return 1;
}
static int g3_dung_ct(void) {
    const char *dat[] = {G3_CHUNG_F, G3_DAT_F}, *vat[] = {G3_CHUNG_F, G3_VAT_F}, *than[] = {G3_CHUNG_F, "#define MO 1\n", G3_VAT_F}, *la[] = {G3_CHUNG_F, G3_LA_F}, *bo[] = {G3_BONG_F}, *co[] = {G3_CHUNG_F, G3_CO_F}, *nu[] = {G3_CHUNG_F, G3_NUOC_F, G3_TROI_H}, *tr[] = {G3_CHUNG_F, G3_TROI_F, G3_TROI_H};
    const char *ud[] = {"tb", "dang", 0}, *uv[] = {"nh", 0}, *ub[] = {"B", "lo", 0}, *ut[] = {"tia", 0};
    return g3_tao(CT_DAT, "dat", G3_DAT_V, dat, 2, ud) && g3_tao(CT_VAT, "vat", G3_VAT_V, vat, 2, uv) && g3_tao(CT_THAN, "than", G3_VAT_V, than, 3, uv) && g3_tao(CT_LA, "la", G3_VAT_V, la, 2, uv) && g3_tao(CT_BONG, "bong", G3_BONG_V, bo, 1, ub) && g3_tao(CT_CO, "co", G3_CO_V, co, 2, 0) && g3_tao(CT_NUOC, "nuoc", G3_NUOC_V, nu, 3, 0) && g3_tao(CT_TROI, "troi", G3_TROI_V, tr, 3, ut);
}
/* ---------------------------------------------------------------- nap goi */
static const struct { GLenum in, f, t; int kh; } G3_DANG[] = {{GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, -4}, {GL_COMPRESSED_RGB8_ETC2, 0, 0, 8}, {GL_COMPRESSED_SRGB8_ETC2, 0, 0, 8}, {GL_COMPRESSED_RGBA8_ETC2_EAC, 0, 0, 16}, {GL_COMPRESSED_SRGB8_ALPHA8_ETC2_EAC, 0, 0, 16}, {GL_COMPRESSED_RG11_EAC, 0, 0, 16}, {GL_R8, GL_RED, GL_UNSIGNED_BYTE, -1}, {GL_COMPRESSED_R11_EAC, 0, 0, 8}, {GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, -4}, {GL_R16F, GL_RED, GL_HALF_FLOAT, -2}};
static size_t g3_co_muc(int d, int w, int h) { int k = G3_DANG[d].kh; return k < 0 ? (size_t)w * h * -k : (size_t)((w + 3) / 4) * ((h + 3) / 4) * k; }
static int g3_het;          /* 1 = may het bo nho hinh luc nap */
static int g3_du(int k, int id, uint32_t len, uint32_t a, uint32_t b, uint32_t c) {          /* muc nay co du byte nhu no khai khong (tep hong tren dia) */
    if (k == 3) return 12 + 12 * (uint64_t)c + 20 * (uint64_t)a + 2 * (uint64_t)b <= len; if (k == 4) return len >= (id == 1 ? 262144u : id == 2 ? 786432u : 0); if (k != 1 && k != 2) return 1;
    uint64_t t = 0; int d = b & 255, nm = b >> 8 & 255; if (d >= (int)(sizeof G3_DANG / sizeof G3_DANG[0]) || nm > 14) return 0; for (int m = 0; m < nm; m++) { int W = (int)(a & 65535) >> m, H = (int)(a >> 16) >> m; t += (uint64_t)g3_co_muc(d, W ? W : 1, H ? H : 1); } return t * (k == 2 ? b >> 16 & 255 : 1) <= len;
}
static void g3_nap_tex(int id, int kieu, const uint8_t *p, uint32_t a, uint32_t b) {
    int w = a & 65535, h = a >> 16, d = b & 255, nm = b >> 8 & 255, lop = kieu == 2 ? (b >> 16) & 255 : 1, kep = kieu == 1 ? b >> 16 & 3 : 0; if (kieu == 2 && (id > 2 || lop > 8)) return; const GLenum T = GL_TEXTURE_2D; glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
    for (int l = 0; l < lop; l++) { g3tex *t = &g3_tx[kieu == 2 ? G3_LOPT + id * 8 + l : id]; if (t->id) glDeleteTextures(1, &t->id); glGenTextures(1, &t->id); glBindTexture(T, t->id); t->w = w; t->h = h; t->lop = 1; glTexStorage2D(T, nm, G3_DANG[d].in, w, h); const uint8_t *q = p;
        for (int m = 0; m < nm; m++) { int W = w >> m ? w >> m : 1, H = h >> m ? h >> m : 1; size_t n = g3_co_muc(d, W, H); const uint8_t *o = q + n * (size_t)l; if (G3_DANG[d].f) glTexSubImage2D(T, m, 0, 0, W, H, G3_DANG[d].f, G3_DANG[d].t, o); else glCompressedTexSubImage2D(T, m, 0, 0, W, H, G3_DANG[d].in, (GLsizei)n, o); q += n * (size_t)lop; }
        glTexParameteri(T, GL_TEXTURE_MIN_FILTER, nm > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(T, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(T, GL_TEXTURE_WRAP_S, kep == 1 ? GL_CLAMP_TO_EDGE : GL_REPEAT); glTexParameteri(T, GL_TEXTURE_WRAP_T, kep ? GL_CLAMP_TO_EDGE : GL_REPEAT);
        if (glGetError() == GL_OUT_OF_MEMORY) g3_het = 1; if (nm > 1) { glTexParameterf(T, GL_TEXTURE_MAX_ANISOTROPY_EXT, G.nhe ? 1 : 4); (void)glGetError(); } }
}
static void g3_nap_mh(int id, const uint8_t *p, uint32_t nv, uint32_t ni, uint32_t nh) {
    g3mh *m = &g3_mh[id]; m->nv = (int)nv; m->ni = (int)ni; m->nh = (int)(nh > 16 ? 16 : nh); memcpy(&m->r, p, 12); p += 12; memcpy(m->h, p, 12 * (size_t)m->nh); p += 12 * nh;
    glGenVertexArrays(1, &m->vao); glBindVertexArray(m->vao); glGenBuffers(1, &m->vb); glBindBuffer(GL_ARRAY_BUFFER, m->vb); glBufferData(GL_ARRAY_BUFFER, 20 * (GLsizeiptr)nv, p, GL_STATIC_DRAW); p += 20 * (size_t)nv; glGenBuffers(1, &m->ib); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m->ib); glBufferData(GL_ELEMENT_ARRAY_BUFFER, 2 * (GLsizeiptr)ni, p, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_SHORT, 0, 20, (void *)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_SHORT, 0, 20, (void *)8); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_BYTE, 1, 20, (void *)12); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, 20, (void *)16);
    glEnableVertexAttribArray(4); glEnableVertexAttribArray(5); glVertexAttribDivisor(4, 1); glVertexAttribDivisor(5, 1); glBindVertexArray(0);
}
static void g3_dung_dat(void);
static void g3_dung_co(void);
static int g3_nap_i, g3_nap_so; static void g3_nap_cuoi(void);
/* nap tiep goi CT02 toi khi het gio cho phep (giay, dong ho don dieu) ; tra 0..1000 = da xong bao nhieu phan nghin, -1 = hong */
static double g3_gio(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + t.tv_nsec * 1e-9; }
/* ban 78: goi trong may da ma hoa (khoma.c), g3_kin = ma goi ; muc luc va tung khoi giai ra bo nho tam roi moi dua len GPU, khong bao gio giai ca goi */
void kma_goi(uint32_t ma, uint64_t vt, uint8_t *b, size_t n);
static uint32_t g3_kin; static uint8_t *g3_dh, *g3_kt; static size_t g3_ktn;
static const uint8_t *g3_giai(const uint8_t *g, size_t off, size_t len) { if (!g3_kin) return g + off; if (g3_ktn < len + 16) { free(g3_kt); g3_ktn = len + 65536; g3_kt = (uint8_t *)malloc(g3_ktn); if (!g3_kt) { g3_ktn = 0; return 0; } } memcpy(g3_kt, g + off, len); kma_goi(g3_kin, off, g3_kt, len); return g3_kt; }
uint8_t *g3_tep_lay(int loai, const char *ten, size_t *len);          /* g3app.c */
static char *g3_chu(const char *ten, char duoi) {
    char b[64]; size_t n = 0; snprintf(b, sizeof b, "%s.%c", ten, duoi); uint8_t *o = g3_tep_lay(6, b, &n); if (!o) return 0; char *q = n < 200000 ? (char *)realloc(o, n + 1) : 0; if (!q) { free(o); return 0; } q[n] = 0; return q;
}
static void g3_giai_xong(void) { free(g3_dh); free(g3_kt); g3_dh = g3_kt = 0; g3_ktn = 0; }
static int g3_nap_tiep(const uint8_t *g, size_t n, double han) {
    if (G.nap) return 1000; if (n < 8) return -1; if (!g3_nap_i) { const uint8_t *q = g3_giai(g, 0, 8); if (!q || memcmp(q, "CT02", 4)) return -1; g3_nap_so = (int)g3_u32(q + 4); if (g3_nap_so < 4 || g3_nap_so > 4000 || 8 + (size_t)g3_nap_so * 24 > n) return -1; if (g3_kin) { size_t m = 8 + (size_t)g3_nap_so * 24; free(g3_dh); g3_dh = (uint8_t *)malloc(m); q = g3_giai(g, 0, m); if (!g3_dh || !q) return -1; memcpy(g3_dh, q, m); } if (!g3_ct[CT_DAT].id && !g3_dung_ct()) return -1; }
    const uint8_t *dh = g3_kin ? g3_dh : g; if (!dh) return -1;
    while (g3_nap_i < g3_nap_so) {
        const uint8_t *e = dh + 8 + 24 * g3_nap_i; int k = e[0] | e[1] << 8, id = e[2] | e[3] << 8; uint32_t off = g3_u32(e + 4), len = g3_u32(e + 8), a = g3_u32(e + 12), b = g3_u32(e + 16), c = g3_u32(e + 20); if ((size_t)off + len > n || !g3_du(k, id, len, a, b, c)) return -1; const uint8_t *p = g3_giai(g, off, len); if (!p) return -1; g3_nap_i++;
        if (k == 1 || k == 2) { if (id < G3_NTX && (b & 255) < sizeof G3_DANG / sizeof G3_DANG[0]) g3_nap_tex(id, k, p, a, b); } else if (k == 3) { if (id < G3_NMH) g3_nap_mh(id, p, a, b, c); }
        else if (k == 4) {
            if (id == 0 && len >= G3_N * G3_N * 2) { for (int j = 0; j < G3_N * G3_N; j++) g3_h[j] = (int16_t)(p[j * 2] | p[j * 2 + 1] << 8) * .01f; }
            else if (id == 1) { free(g3_co); g3_co = (uint8_t *)malloc(len); memcpy(g3_co, p, len); } else if (id == 2) { free(g3_mauco); g3_mauco = (uint8_t *)malloc(len); memcpy(g3_mauco, p, len); }
            else if (id == 3) { free(g3_vat); g3_nvat = (int)(len / 8); g3_vat = (g3vat *)calloc((size_t)g3_nvat + 1, sizeof(g3vat)); for (int j = 0; j < g3_nvat; j++, p += 8) { g3vat *v = g3_vat + j; v->loai = p[0]; v->g = p[1] * (2 * G3_PI / 256); v->s = p[2] * .01f; v->x = (p[4] | p[5] << 8) * .01f; v->z = (p[6] | p[7] << 8) * .01f; } }
        }
        if (g3_gio() > han) return g3_nap_i * 990 / g3_nap_so;
    }
    g3_giai_xong(); if (!g3_vat || !g3_co || !g3_mauco) return -1; g3_nap_cuoi(); return 1000;
}
static int g3_nap(const uint8_t *g, size_t n) { return g3_nap_tiep(g, n, 1e18) == 1000; }
static void g3_nap_cuoi(void) {
    g3_dung_dat(); g3_dung_co(); g3_ov = (int *)malloc((size_t)(g3_nvat + 1) * 4); memset(g3_o0, 0, sizeof g3_o0);
#define G3_OCUA(v) ((int)((v)->z / 16) * G3_O + (int)((v)->x / 16))
    for (int i = 0; i < g3_nvat; i++) { g3vat *v = g3_vat + i; v->r = (g3_bam((uint32_t)i * 7919u + 17) & 1023) / 1023.0f; float y = g3_cao(v->x, v->z);
        if (v->loai >= 7 && v->loai <= 9) { const g3mh *m = &g3_mh[v->loai * G3_LOD]; float r = m->r * .62f * v->s, th = y, mx = m->y1 * .5f * v->s; for (int k = 0; k < 8; k++) { float q = g3_cao(v->x + cosf(k * .7854f) * r, v->z + sinf(k * .7854f) * r); if (q < th) th = q; } y -= y - th > mx ? mx : y - th; }
        if (v->loai == 27) y = .1f; else if (v->loai == 28) y = y < .1f ? -.15f : y - .2f; else if (v->loai == 13) y -= .10f; else if (v->loai == 26) y -= .22f; else if (v->loai == 30) { v->g = (v->x < 130 ? 68 : 195) * (2 * G3_PI / 256); y -= .60f; }          /* san kho, nha tho ngang mat dung cua game ; bo xuong nam doc theo suon cat */
        if (v->loai == 13 || v->loai == 26 || v->loai == 29) { float hx = v->loai == 13 ? 8.2f : v->loai == 26 ? 4.9f : 1.9f, hz = v->loai == 13 ? 12.4f : v->loai == 26 ? 8.8f : 2.1f, c = cosf(v->g), s = sinf(v->g); for (float a = -hx; a <= hx; a += .5f) for (float b = -hz; b <= hz; b += .5f) { int ix = (int)((v->x + a * c + b * s) * .8f), iz = (int)((v->z - a * s + b * c) * .8f); if ((unsigned)ix < 512 && (unsigned)iz < 512) g3_co[iz * 512 + ix] = 0; } }          /* co khong moc trong nha, trong leu */
        v->y = y; g3_o0[G3_OCUA(v) + 1]++; }
    for (int i = 0; i < G3_O * G3_O; i++) g3_o0[i + 1] += g3_o0[i]; { int *d = (int *)malloc(sizeof g3_o0); memcpy(d, g3_o0, sizeof g3_o0); for (int i = 0; i < g3_nvat; i++) g3_ov[d[G3_OCUA(g3_vat + i)]++] = i; free(d); }
    glGenBuffers(1, &G.ubo); glGenBuffers(1, &G.ban); glGenVertexArrays(1, &G.trongVao);
    for (int i = 0; i < 3; i++) { glGenTextures(1, &G.bongT[i]); glBindTexture(GL_TEXTURE_2D, G.bongT[i]); glTexStorage2D(GL_TEXTURE_2D, 1, GL_DEPTH_COMPONENT16, g3_bm, g3_bm); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &G.bongFB[i]); glBindFramebuffer(GL_FRAMEBUFFER, G.bongFB[i]); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, G.bongT[i], 0); GLenum no = GL_NONE; glDrawBuffers(1, &no); glReadBuffer(GL_NONE); }
    G.nap = 1; G.coMoi = 1; G.xaT = -1; G.kLod = 1; G.kCo = 1;
}
/* ---------------------------------------------------------------- luoi dat: 16 x 16 manh, moi manh 17 x 17 dinh + vat ao, 4 co luoi */
static struct { int dau[4], so[4], tong; } g3_dl; static float g3_ymin[256], g3_ymax[256], g3_sai[3][256];
typedef struct { float x, z, h; int8_t n[2]; int8_t pad[2]; } g3dd;
static void g3_dung_dat(void) {
    int V1 = 17 * 17 + 4 * 17; g3dd *v = (g3dd *)malloc((size_t)256 * V1 * sizeof(g3dd)), *o = v;
#define G3_H(i, j) g3_h[((j) < 0 ? 0 : (j) > G3_N - 1 ? G3_N - 1 : (j)) * G3_N + ((i) < 0 ? 0 : (i) > G3_N - 1 ? G3_N - 1 : (i))]
    for (int c = 0; c < 256; c++) { int ci = (c & 15) * 16, cj = (c >> 4) * 16; g3dd *b = o; float a = 1e9f, e = -1e9f;
        for (int j = 0; j <= 16; j++) for (int i = 0; i <= 16; i++, o++) { int x = ci + i, z = cj + j; float gx = (G3_H(x - 1, z) - G3_H(x + 1, z)) / 5.0f, gz = (G3_H(x, z - 1) - G3_H(x, z + 1)) / 5.0f, n = 127 / sqrtf(gx * gx + gz * gz + 1); o->x = x * 2.5f; o->z = z * 2.5f; o->h = G3_H(x, z); o->n[0] = (int8_t)lrintf(gx * n); o->n[1] = (int8_t)lrintf(gz * n); if (o->h < a) a = o->h; if (o->h > e) e = o->h; }
        for (int k = 0; k < 4; k++) for (int i = 0; i <= 16; i++, o++) { int p = k == 0 ? i : k == 1 ? 16 * 17 + i : k == 2 ? i * 17 : i * 17 + 16; *o = b[p]; o->h -= 3.5f; } g3_ymin[c] = a; g3_ymax[c] = e;
        for (int m = 0; m < 3; m++) { int s = 2 << m; float q = 0; for (int j = 0; j <= 16; j++) for (int i = 0; i <= 16; i++) { int i0 = i / s * s, j0 = j / s * s; if (i0 > 16 - s) i0 = 16 - s; if (j0 > 16 - s) j0 = 16 - s; float u = (float)(i - i0) / s, w = (float)(j - j0) / s, A = b[j0 * 17 + i0].h, B = b[j0 * 17 + i0 + s].h, D = b[(j0 + s) * 17 + i0].h, C = b[(j0 + s) * 17 + i0 + s].h, h = u >= w ? A + (B - A) * u + (C - B) * w : A + (C - D) * u + (D - A) * w, r = b[j * 17 + i].h; float f = r > -1.5f ? fabsf(h - r) : 0; if (f > q) q = f; } g3_sai[m][c] = q; } }
    glGenVertexArrays(1, &G.datVao); glBindVertexArray(G.datVao); glGenBuffers(1, &G.datVB); glBindBuffer(GL_ARRAY_BUFFER, G.datVB); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)256 * V1 * (GLsizeiptr)sizeof(g3dd), v, GL_STATIC_DRAW); free(v);
    uint16_t *ix = (uint16_t *)malloc(sizeof(uint16_t) * 12000), *q = ix; for (int m = 0; m < 4; m++) { int s = 1 << m; g3_dl.dau[m] = (int)(q - ix);
        for (int j = 0; j < 16; j += s) for (int i = 0; i < 16; i += s) { int a = j * 17 + i, b = a + s, c = a + s * 17 + s, d = a + s * 17; *q++ = (uint16_t)a; *q++ = (uint16_t)b; *q++ = (uint16_t)c; *q++ = (uint16_t)a; *q++ = (uint16_t)c; *q++ = (uint16_t)d; }
        for (int k = 0; k < 4; k++) for (int i = 0; i < 16; i += s) { int p0 = k == 0 ? i : k == 1 ? 16 * 17 + i : k == 2 ? i * 17 : i * 17 + 16, p1 = k == 0 ? i + s : k == 1 ? 16 * 17 + i + s : k == 2 ? (i + s) * 17 : (i + s) * 17 + 16, r0 = 289 + k * 17 + i, r1 = r0 + s; *q++ = (uint16_t)p0; *q++ = (uint16_t)r0; *q++ = (uint16_t)p1; *q++ = (uint16_t)p1; *q++ = (uint16_t)r0; *q++ = (uint16_t)r1; }
        g3_dl.so[m] = (int)(q - ix) - g3_dl.dau[m]; }
    int tong = g3_dl.tong = (int)(q - ix); uint32_t *ib = (uint32_t *)malloc((size_t)256 * tong * 4); for (int c = 0; c < 256; c++) for (int i = 0; i < tong; i++) ib[c * tong + i] = (uint32_t)(ix[i] + c * V1);
    glGenBuffers(1, &G.datIB); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, G.datIB); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)256 * tong * 4, ib, GL_STATIC_DRAW); free(ib); free(ix); glBindBuffer(GL_ARRAY_BUFFER, G.datVB); for (int i = 0; i < 3; i++) glEnableVertexAttribArray((GLuint)i); glVertexAttribPointer(0, 2, GL_FLOAT, 0, sizeof(g3dd), (void *)0); glVertexAttribPointer(1, 1, GL_FLOAT, 0, sizeof(g3dd), (void *)8); glVertexAttribPointer(2, 2, GL_BYTE, 1, sizeof(g3dd), (void *)12); glBindVertexArray(0);
    /* mat nuoc: luoi vuong 65 x 65, giãn dan ra xa trong shader */
    int M = 64; float *w = (float *)malloc((size_t)(M + 1) * (M + 1) * 8); uint16_t *t = (uint16_t *)malloc((size_t)M * M * 12); for (int j = 0; j <= M; j++) for (int i = 0; i <= M; i++) { w[(j * (M + 1) + i) * 2] = i * 2.0f / M - 1; w[(j * (M + 1) + i) * 2 + 1] = j * 2.0f / M - 1; } int nt = 0; for (int j = 0; j < M; j++) for (int i = 0; i < M; i++) { int a = j * (M + 1) + i; t[nt++] = (uint16_t)a; t[nt++] = (uint16_t)(a + 1); t[nt++] = (uint16_t)(a + M + 2); t[nt++] = (uint16_t)a; t[nt++] = (uint16_t)(a + M + 2); t[nt++] = (uint16_t)(a + M + 1); }
    glGenVertexArrays(1, &G.nuocVao); glBindVertexArray(G.nuocVao); glGenBuffers(1, &G.nuocVB); glBindBuffer(GL_ARRAY_BUFFER, G.nuocVB); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(M + 1) * (M + 1) * 8, w, GL_STATIC_DRAW); glGenBuffers(1, &G.nuocIB); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, G.nuocIB); glBufferData(GL_ELEMENT_ARRAY_BUFFER, nt * 2, t, GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, 0, 8, 0); glBindVertexArray(0); G.nuocN = nt; free(w); free(t);
}
/* ---------------------------------------------------------------- co: 1 bui = nhieu ngon that */
static void g3_dung_co(void) {
    for (int l = 0; l < 2; l++) {
        int nb = l ? 6 : 11, sg = l ? 1 : 2, nv = 0, ni = 0; float *v = (float *)malloc(sizeof(float) * 4 * (size_t)nb * (size_t)(2 * sg + 1)); uint16_t *t = (uint16_t *)malloc(sizeof(uint16_t) * 3 * (size_t)nb * (size_t)(2 * sg)); uint32_t s = 77 + (uint32_t)l;
        for (int b = 0; b < nb; b++) {
#define RN ((s = g3_bam(s + 0x9E3779B9u)) & 65535) / 65535.0f
            float a = RN * 6.2832f, r = .30f * sqrtf(RN), x = cosf(a) * r, z = sinf(a) * r, g = RN * 6.2832f, h = .42f + .58f * RN, rg = (l ? .036f : .0150f) * (.8f + .5f * RN), ng = .10f + .34f * RN, gx = cosf(g), gz = sinf(g), f2 = g + 1.5708f + (RN - .5f) * 1.2f, rx = cosf(f2) * rg, rz = sinf(f2) * rg; int d = nv;
            for (int k = 0; k <= sg; k++) { float u = (float)k / sg, w = 1 - u * u * .85f, cx = x + gx * ng * u * u * h, cz = z + gz * ng * u * u * h, cy = h * (u - .16f * u * u * ng * 2); if (k < sg) { float *p = v + nv * 4; p[0] = cx - rx * w; p[1] = cy; p[2] = cz - rz * w; p[3] = 0; p[4] = cx + rx * w; p[5] = cy; p[6] = cz + rz * w; p[7] = 1; nv += 2; } else { float *p = v + nv * 4; p[0] = cx; p[1] = cy; p[2] = cz; p[3] = .5f; nv++; } }
            for (int k = 0; k < sg; k++) { int p = d + k * 2; if (k < sg - 1) { t[ni++] = (uint16_t)p; t[ni++] = (uint16_t)(p + 1); t[ni++] = (uint16_t)(p + 3); t[ni++] = (uint16_t)p; t[ni++] = (uint16_t)(p + 3); t[ni++] = (uint16_t)(p + 2); } else { t[ni++] = (uint16_t)p; t[ni++] = (uint16_t)(p + 1); t[ni++] = (uint16_t)(p + 2); } }
        }
        GLuint *b = G.coB4 + l * 2; glGenVertexArrays(1, &G.coVao[l]); glBindVertexArray(G.coVao[l]); glGenBuffers(2, b); glBindBuffer(GL_ARRAY_BUFFER, b[0]); glBufferData(GL_ARRAY_BUFFER, nv * 16, v, GL_STATIC_DRAW); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b[1]); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ni * 2, t, GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, 0, 16, 0); glGenBuffers(1, &G.coI[l]); glBindBuffer(GL_ARRAY_BUFFER, G.coI[l]); glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_FLOAT, 0, 36, (void *)0); glEnableVertexAttribArray(5); glVertexAttribPointer(5, 4, GL_FLOAT, 0, 36, (void *)16); glEnableVertexAttribArray(3); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, 36, (void *)32); for (int i = 3; i < 6; i++) glVertexAttribDivisor((GLuint)i, 1); glBindVertexArray(0); G.coLN[l] = ni; free(v); free(t);
    }
}
typedef struct { float x, y, z, s, c, sn, cao, xa; uint8_t m[4]; } g3coi;
static void g3_rai_co(void) {          /* dung lai danh sach bui co quanh may nhin khi da di qua 2 m */
    float dx = G.C[0] - G.coX, dz = G.C[2] - G.coZ; if (!G.coMoi && dx * dx + dz * dz < 4) return; G.coX = G.C[0]; G.coZ = G.C[2]; G.coMoi = 0; if (!g3_co) return; static g3coi *b[2]; int n[2] = {0, 0}, mx[2] = {5200, 9000}; for (int l = 0; l < 2; l++) if (!b[l]) b[l] = (g3coi *)malloc((size_t)mx[l] * sizeof(g3coi));
    const float XA[2] = {17 * (.6f + .4f * G.kCo), 58 * (.45f + .55f * G.kCo)}, co = 2.0f; int R = (int)(XA[1] / co) + 1, cx = (int)floorf(G.C[0] / co), cz = (int)floorf(G.C[2] / co);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { int X = cx + i, Z = cz + j; if (X < 0 || Z < 0 || X >= 320 || Z >= 320) continue; float ox = (X + .5f) * co - G.C[0], oz = (Z + .5f) * co - G.C[2], d = sqrtf(ox * ox + oz * oz); if (d > XA[1]) continue; int m = d < XA[0] + 2 ? 15 : d < 34 ? 8 : 4; m = (int)(m * (.35f + .65f * G.kCo) + .5f); uint32_t r = g3_bam((uint32_t)(X * 7349 + Z * 104729 + 5));
        for (int k = 0; k < m; k++) { r = g3_bam(r + 0x9E3779B9u + (uint32_t)k); float x = (X + (r & 1023) / 1024.0f) * co, z = (Z + (r >> 10 & 1023) / 1024.0f) * co; int ix = (int)(x * .8f), iz = (int)(z * .8f); if ((unsigned)ix > 511 || (unsigned)iz > 511) continue; int dd = g3_co[iz * 512 + ix]; if ((int)(r >> 20 & 255) > dd * 5 / 4) continue; float y = g3_cao(x, z); if (y < .45f) continue; float e = hypotf(x - G.C[0], z - G.C[2]); int l = e < XA[0] ? 0 : 1; if (n[l] >= mx[l]) continue;
            uint32_t q = g3_bam(r ^ 0x55aa33u); g3coi *o = b[l] + n[l]++; float a = (q & 1023) * 6.2832f / 1024, kv = .55f + .9f * (dd / 255.0f); o->x = x; o->y = y - .02f; o->z = z; o->s = (l ? (m == 4 ? 1.55f : 1.15f) : .95f) * (.8f + .45f * (q >> 10 & 255) / 255.0f); o->c = cosf(a); o->sn = sinf(a); o->cao = G.caoco * kv * (.65f + .7f * (q >> 18 & 255) / 255.0f); o->xa = l ? XA[1] : 60; const uint8_t *mm = g3_mauco + 3 * ((size_t)iz * 512 + ix); float t = .86f + .28f * (q >> 24) / 255.0f, kh = (q >> 5 & 31) < 5 ? 1 : 0; for (int c = 0; c < 3; c++) { static const float KH[3] = {1.35f, 1.15f, .95f}; float w = mm[c] * t * (kh ? KH[c] : 1) * .5f; o->m[c] = (uint8_t)(w > 255 ? 255 : w); } o->m[3] = 255; } }
    for (int l = 0; l < 2; l++) { G.coN[l] = n[l]; glBindBuffer(GL_ARRAY_BUFFER, G.coI[l]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(n[l] * sizeof(g3coi)), b[l], GL_DYNAMIC_DRAW); }
}
/* ---------------------------------------------------------------- khung nhin */
static void g3_khung(int W, int H, const float *C, float yaw, float pitch, float F, float cy, float t, const float *Q) {
    G.W = W; G.H = H; G.F = F; G.cy = cy; G.yaw = yaw; G.pitch = pitch; G.t = t; memcpy(G.C, C, 12); memcpy(G.Q, Q, 12); float sy = sinf(yaw), c = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch); G.R[0] = c; G.R[1] = 0; G.R[2] = -sy; G.D[0] = sy * cp; G.D[1] = sp; G.D[2] = c * cp; G.U[0] = -sy * sp; G.U[1] = cp; G.U[2] = -c * sp;
    const float n = .12f, f = 1500; float A = (f + n) / (f - n), B = -2 * f * n / (f - n), kx = 2 * F / W, ky = 2 * F / H, oy = 1 - 2 * cy / H, tr = -(G.R[0] * C[0] + G.R[1] * C[1] + G.R[2] * C[2]), tu = -(G.U[0] * C[0] + G.U[1] * C[1] + G.U[2] * C[2]), td = -(G.D[0] * C[0] + G.D[1] * C[1] + G.D[2] * C[2]);
    for (int i = 0; i < 3; i++) { G.VP[i * 4] = kx * G.R[i]; G.VP[i * 4 + 1] = ky * G.U[i] + oy * G.D[i]; G.VP[i * 4 + 2] = A * G.D[i]; G.VP[i * 4 + 3] = G.D[i]; } G.VP[12] = kx * tr; G.VP[13] = ky * tu + oy * td; G.VP[14] = A * td + B; G.VP[15] = td;
}
static int g3_thay(float x, float y, float z, float r) {
    x -= G.C[0]; y -= G.C[1]; z -= G.C[2]; float Z = x * G.D[0] + y * G.D[1] + z * G.D[2]; if (Z < -r) return 0; float X = fabsf(x * G.R[0] + y * G.R[1] + z * G.R[2]), Y = x * G.U[0] + y * G.U[1] + z * G.U[2], a = G.W * .5f / G.F, bt = G.cy / G.F, bd = (G.H - G.cy) / G.F; return X <= Z * a + r * sqrtf(1 + a * a) && Y <= Z * bt + r * sqrtf(1 + bt * bt) && -Y <= Z * bd + r * sqrtf(1 + bd * bd);
}
static const float G3_BR[2] = {21, 86};
#define G3_XA 74.0f                  /* nua canh vung bong xa (m), tam o cho nguoi choi */
static void g3_mt_nang(float *S, const float *T, float r, float zr) {        /* ma tran the gioi -> o bong 0..1, tam lam tron theo diem bong cho khoi rung */
    float n = sqrtf(G3_NANG[0] * G3_NANG[0] + G3_NANG[2] * G3_NANG[2]), a[3] = {G3_NANG[2] / n, 0, -G3_NANG[0] / n}, b[3] = {G3_NANG[1] * a[2] - G3_NANG[2] * a[1], G3_NANG[2] * a[0] - G3_NANG[0] * a[2], G3_NANG[0] * a[1] - G3_NANG[1] * a[0]}, tx = 2 * r / g3_bm, u = floorf((T[0] * a[0] + T[1] * a[1] + T[2] * a[2]) / tx) * tx, v = floorf((T[0] * b[0] + T[1] * b[1] + T[2] * b[2]) / tx) * tx, w = T[0] * G3_NANG[0] + T[1] * G3_NANG[1] + T[2] * G3_NANG[2];
    for (int i = 0; i < 3; i++) { S[i * 4] = a[i] / (2 * r); S[i * 4 + 1] = b[i] / (2 * r); S[i * 4 + 2] = -G3_NANG[i] / (2 * zr); S[i * 4 + 3] = 0; } S[12] = .5f - u / (2 * r); S[13] = .5f - v / (2 * r); S[14] = .5f + w / (2 * zr); S[15] = 1;
}
static void g3_mt_gan(void) { float T[3], e = 11.5f; T[0] = G.C[0] + sinf(G.yaw) * e; T[1] = G.Q[1] + 1; T[2] = G.C[2] + cosf(G.yaw) * e; g3_mt_nang(G.S[0], T, 15.5f, 60); G.sr[0] = 15.5f; }
/* vat co do bong vao tang k ? (hinh cau xet trong khong gian nang) */
static int g3_trong_bong(int k, float x, float y, float z, float r) { const float *S = k ? G.xaS : G.S[0]; float X = S[0] * x + S[4] * y + S[8] * z + S[12] - .5f, Y = S[1] * x + S[5] * y + S[9] * z + S[13] - .5f, e = .5f + r / (2 * G.sr[k]); return fabsf(X) < e && fabsf(Y) < e; }
/* ---------------------------------------------------------------- gom ban sao theo mo hinh */
static struct { g3ban *b; int n, m; } g3_gb; typedef struct { int mh, dau, so; } g3lo;
static g3lo g3_ln[3][G3_NMH]; static int g3_nl[3];                                      /* 0 man hinh, 1, 2: hai tang bong */
static struct { int32_t mh; g3ban b; } *g3_tm; static int g3_ntm, g3_mtm;
static void g3_them(int mh, const g3vat *v, float sang) { if (g3_ntm == g3_mtm) { g3_mtm = g3_mtm ? g3_mtm * 2 : 2048; g3_tm = realloc(g3_tm, (size_t)g3_mtm * sizeof *g3_tm); } g3ban *o = &g3_tm[g3_ntm].b; g3_tm[g3_ntm++].mh = mh; o->x = v->x; o->y = v->y; o->z = v->z; o->s = v->s; o->c = cosf(v->g); o->sn = sinf(v->g); o->sang = sang; o->rn = v->r; }
static void g3_chot(int k) {              /* xep theo mo hinh (dem) */
    static int dem[G3_NMH + 1]; memset(dem, 0, sizeof dem); for (int i = 0; i < g3_ntm; i++) dem[g3_tm[i].mh + 1]++; for (int i = 0; i < G3_NMH; i++) dem[i + 1] += dem[i]; if (g3_gb.n + g3_ntm > g3_gb.m) { g3_gb.m = (g3_gb.n + g3_ntm) * 3 / 2 + 1024; g3_gb.b = (g3ban *)realloc(g3_gb.b, (size_t)g3_gb.m * sizeof(g3ban)); }
    int d0 = g3_gb.n; g3_nl[k] = 0; for (int i = 0; i < G3_NMH; i++) if (dem[i + 1] > dem[i]) { g3lo *l = &g3_ln[k][g3_nl[k]++]; l->mh = i; l->dau = d0 + dem[i]; l->so = dem[i + 1] - dem[i]; } for (int i = 0; i < g3_ntm; i++) g3_gb.b[d0 + dem[g3_tm[i].mh]++] = g3_tm[i].b; g3_gb.n += g3_ntm; g3_ntm = 0;
}
/* xa nhat tung loai (m) va moc doi mo hinh gon */
static float g3_xam[64], g3_m1[64], g3_m2[64];
#define G3_XB 8                      /* bong xa dung xong trong bay nhieu khung */
static int g3_gom_bong = 1;
static void g3_gom(void) {
    g3_gb.n = 0; for (int k = 0; k < 3; k++) {
        if (k == 2 && G.xaT < 0 || k == 1 && !g3_gom_bong) { g3_nl[k] = 0; continue; } float Rm = k == 0 ? 900 : 40;
        for (int j = 0; j < G3_O; j++) for (int i = 0; i < G3_O; i++) { int o = j * G3_O + i; if (g3_o0[o] == g3_o0[o + 1] || k == 2 && (i * 3 + j * 5) % G3_XB != G.xaBuoc) continue; float X = i * 16 + 8, Z = j * 16 + 8, d = hypotf(X - (k == 2 ? G.xaC[0] : G.C[0]), Z - (k == 2 ? G.xaC[2] : G.C[2])); if (d > (k == 2 ? 130 : Rm + 14)) continue; float Y = g3_cao(X, Z) + 5; if (k == 0 ? !g3_thay(X, Y, Z, 28) : !g3_trong_bong(k - 1, X, Y, Z, 30)) continue;
            for (int q = g3_o0[o]; q < g3_o0[o + 1]; q++) { const g3vat *v = g3_vat + g3_ov[q]; int lo = v->loai, id = lo * G3_LOD; const g3mh *m = &g3_mh[id]; if (!m->nv) continue; float e = hypotf(v->x - G.C[0], v->z - G.C[2]), r = m->r * v->s, h2 = (m->y1 - m->y0) * .5f * v->s, yc = v->y + m->y0 * v->s + h2, rr = sqrtf(r * r + h2 * h2); if (k < 2 && e > g3_xam[lo] * (lo == 6 || lo == 7 || lo == 33 ? G.kLod : 1) + r) continue; if (k == 0 ? !g3_thay(v->x, yc, v->z, rr) : !g3_trong_bong(k - 1, v->x, yc, v->z, rr)) continue;
                if (k == 2) { static const uint32_t BE = 1u << 6 | 1u << 7 | 1u << 16 | 1u << 17 | 1u << 19 | 1u << 25; if (lo == 33 || lo < 32 && (BE >> lo & 1)) continue; } int l = e > g3_m2[lo] * G.kLod && g3_mh[id + 2].nv ? 2 : e > g3_m1[lo] * G.kLod && g3_mh[id + 1].nv ? 1 : 0; if (k == 2) l = G.kLod < .8f && g3_mh[id + 2].nv ? 2 : g3_mh[id + 1].nv ? 1 : 0; g3_them(id + l, v, .88f + .24f * v->r); } }
        g3_chot(k); }
    glBindBuffer(GL_ARRAY_BUFFER, G.ban); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(g3_gb.n * sizeof(g3ban)), g3_gb.b, GL_STREAM_DRAW);
}
/* thong so vat lieu theo ma hinh: do bong, mu, dam noi */
static float g3_vl[G3_NTX][4]; 
static void g3_gan(int o, GLenum T, GLuint id) { glActiveTexture(GL_TEXTURE0 + (GLenum)o); glBindTexture(T, id); }
static void g3_ve_ban(int k) {
    int bong = k > 0; for (int lop = 0; lop < 2; lop++) { int c = bong ? CT_BONG : lop ? CT_LA : CT_VAT; if (!bong || lop == 0) glUseProgram(g3_ct[c].id); if (!bong && lop && G.a2c) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        for (int i = 0; i < g3_nl[k]; i++) { const g3lo *l = &g3_ln[k][i]; const g3mh *m = &g3_mh[l->mh]; int co = 0; for (int h = 0; h < m->nh; h++) co |= (m->h[h].co & 1) == lop; if (!co) continue; if (!bong && !lop) { int ct = l->mh < 6 * G3_LOD && l->mh % G3_LOD == 0 ? CT_THAN : CT_VAT; if (ct != c) glUseProgram(g3_ct[c = ct].id); } glBindVertexArray(m->vao); glBindBuffer(GL_ARRAY_BUFFER, G.ban); glVertexAttribPointer(4, 4, GL_FLOAT, 0, 32, (void *)((size_t)l->dau * 32)); glVertexAttribPointer(5, 4, GL_FLOAT, 0, 32, (void *)((size_t)l->dau * 32 + 16));
            for (int h = 0; h < m->nh; h++) { const g3nhom *g = &m->h[h]; if ((g->co & 1) != lop) continue; if (bong) { glUniform1f(g3_ct[c].u[1], (float)lop); if (lop) g3_gan(3, GL_TEXTURE_2D, g3_tx[g->tex].id); } else { g3_gan(3, GL_TEXTURE_2D, g3_tx[g->tex].id); g3_gan(4, GL_TEXTURE_2D, g3_tx[g->tex + 1].id); g3_vl[g->tex][3] = g->co & 4 ? 1 : 0; glUniform4fv(g3_ct[c].u[0], 1, g3_vl[g->tex]); }
                if (g->co & 2 || lop) glDisable(GL_CULL_FACE); else glEnable(GL_CULL_FACE); glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)g->so, GL_UNSIGNED_SHORT, (void *)((size_t)g->dau * 2), l->so); G.dem[0]++; G.dem[1] += (int)(g->so / 3) * l->so; G.dem[bong ? 1 + k : 4 + lop] += (int)(g->so / 3) * l->so; } }
    } if (G.a2c) glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE); glEnable(GL_CULL_FACE); glBindVertexArray(0);
}
static const float G3_TB[5][4] = {{.105f, .135f, .036f, 0}, {.095f, .060f, .030f, 0}, {.205f, .140f, .080f, 0}, {.560f, .410f, .235f, 0}, {.260f, .230f, .190f, 0}};      /* mau trung binh (tuyen tinh) tung chat dat */
static float g3_tbm[5][4]; static const float G3_DG[5][4] = {{1 / 2.6f, .95f, 0, 0}, {1 / 2.6f, .9f, 0, 0}, {1 / 3.2f, .8f, 0, 0}, {1 / 4.5f, .55f, 0, 0}, {1 / 6.5f, 1.1f, 0, 0}};
#ifdef G3_TT
static int g3_bien;           /* chi khi tu kiem thu: thu tu / cach ve khac de tim loi cua may ve */
#endif
static void g3_ve_dat(void) {
    const g3ct *c = &g3_ct[CT_DAT]; glUseProgram(c->id); glUniform4fv(c->u[0], 5, g3_tbm[0]); glUniform4fv(c->u[1], 5, G3_DG[0]); { static const uint8_t O[2][5] = {{3, 9, 10, 11, 12}, {4, 7, 8, 13, 14}}; for (int k = 0; k < 2; k++) for (int l = 0; l < 5; l++) g3_gan(O[k][l], GL_TEXTURE_2D, g3_tx[G3_LOPT + k * 8 + l].id); } g3_gan(5, GL_TEXTURE_2D, g3_tx[2].id); g3_gan(6, GL_TEXTURE_2D, g3_tx[3].id); glBindVertexArray(G.datVao); glDisable(GL_CULL_FACE);
    for (int o = 0; o < 256; o++) { float x0 = (o & 15) * 40.0f, z0 = (o >> 4) * 40.0f, h2 = (g3_ymax[o] - g3_ymin[o]) * .5f; if (!g3_thay(x0 + 20, (g3_ymax[o] + g3_ymin[o]) * .5f, z0 + 20, sqrtf(800 + h2 * h2))) continue; float dx = G.C[0] < x0 ? x0 - G.C[0] : G.C[0] > x0 + 40 ? G.C[0] - x0 - 40 : 0, dz = G.C[2] < z0 ? z0 - G.C[2] : G.C[2] > z0 + 40 ? G.C[2] - z0 - 40 : 0, d = sqrtf(dx * dx + dz * dz), e = d * .0045f; int m = d < 60 || g3_sai[0][o] > e ? 0 : d < 130 || g3_sai[1][o] > e ? 1 : g3_sai[2][o] > e ? 2 : 3;
        glDrawElements(GL_TRIANGLES, g3_dl.so[m], GL_UNSIGNED_INT, (void *)(((size_t)o * g3_dl.tong + g3_dl.dau[m]) * 4)); G.dem[0]++; G.dem[1] += g3_dl.so[m] / 3; G.dem[7] += g3_dl.so[m] / 3; }
    glEnable(GL_CULL_FACE); glBindVertexArray(0);
}
static void g3_ve_troi(void) { const g3ct *c = &g3_ct[CT_TROI]; float T[9]; for (int i = 0; i < 3; i++) { T[i] = G.D[i] + G.U[i] * (G.cy - G.H * .5f) / G.F; T[3 + i] = G.R[i] * G.W * .5f / G.F; T[6 + i] = G.U[i] * G.H * .5f / G.F; } glUseProgram(c->id); glUniform3fv(c->u[0], 3, T); g3_gan(8, GL_TEXTURE_2D, g3_tx[4].id); glDepthFunc(GL_LEQUAL); glDepthMask(0); glBindVertexArray(G.trongVao); glDrawArrays(GL_TRIANGLES, 0, 3); glDepthMask(1); glDepthFunc(GL_LESS); }
static void g3_ve_nuoc(void) { glUseProgram(g3_ct[CT_NUOC].id); g3_gan(4, GL_TEXTURE_2D, g3_tx[5].id); g3_gan(7, GL_TEXTURE_2D, g3_tx[6].id); g3_gan(8, GL_TEXTURE_2D, g3_tx[4].id); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_CULL_FACE); glBindVertexArray(G.nuocVao); glDrawElements(GL_TRIANGLES, G.nuocN, GL_UNSIGNED_SHORT, 0); glEnable(GL_CULL_FACE); glDisable(GL_BLEND); }
static void g3_ve_co(void) { glUseProgram(g3_ct[CT_CO].id); glDisable(GL_CULL_FACE); for (int l = 0; l < 2; l++) if (G.coN[l]) { glBindVertexArray(G.coVao[l]); glDrawElementsInstanced(GL_TRIANGLES, G.coLN[l], GL_UNSIGNED_SHORT, 0, G.coN[l]); G.dem[0]++; G.dem[1] += G.coLN[l] / 3 * G.coN[l]; G.dem[6] += G.coLN[l] / 3 * G.coN[l]; } glEnable(GL_CULL_FACE); }
/* phan dong (nhan vat...) do g3nv.c dang ky */
static void (*g3_ve_dong)(void), (*g3_bong_dong)(int k), (*g3_ve_trong_)(void);
/* khung thong so chung cua moi chuong trinh ; k = 1: luot dung bong xa (gio dung yen cho bong khoi lech) */
static void g3_ubo(int k) {
    struct { float VP[16], S0[16], S1[16], C[4], N[4], mN[4], mT[4], mD[4], mS[4], P[4], Q[4]; } K_; memcpy(K_.VP, G.VP, 64); memcpy(K_.S0, G.S[0], 64); memcpy(K_.S1, G.S[1], 64); memcpy(K_.C, G.C, 12); K_.C[3] = k ? 0 : G.t; memcpy(K_.N, G3_NANG, 12); K_.N[3] = G3_BR[0]; float mN[4] = {3.30f, 2.95f, 2.42f, 1}, mT[4] = {.56f, .72f, .98f, 0}, mD[4] = {.34f, .32f, .25f, 0}, mS[4] = {.72f, .86f, 1.02f, 1 / 760.0f}; memcpy(K_.mN, mN, 16); memcpy(K_.mT, mT, 16); memcpy(K_.mD, mD, 16); memcpy(K_.mS, mS, 16); K_.P[0] = (float)G.W; K_.P[1] = (float)G.H; K_.P[2] = k ? 0 : G.gio > 0 ? G.gio : 1; K_.P[3] = G.phoi > 0 ? G.phoi : .60f; memcpy(K_.Q, G.Q, 12); K_.Q[3] = G3_XA * .96f;
    glBindBuffer(GL_UNIFORM_BUFFER, G.ubo); glBufferData(GL_UNIFORM_BUFFER, sizeof K_, &K_, GL_STREAM_DRAW); glBindBufferBase(GL_UNIFORM_BUFFER, 0, G.ubo);
}
/* ve 1 khung vao khung GL dich (0 = mat man) */
static int g3_bong_thua = 1;          /* bong gan dung lai moi may khung 1 lan */
static void g3_ve(GLuint dich) {
    if (!G.nap) return; memset(G.dem, 0, sizeof G.dem); g3_rai_co(); static unsigned dk; int moi = !G.bongCo || g3_bong_thua < 2 || ++dk % (unsigned)g3_bong_thua == 0; if (moi) { g3_mt_gan(); G.bongCo = 1; } g3_gom_bong = moi;
    /* bong xa (cay, nha dung yen): dung dan vao tam du, xong moi doi ; di xa 9 m thi dung tam moi */
    int dau = 0; if (G.xaT < 0 && (!G.xaNen || hypotf(G.Q[0] - G.xaSc[0], G.Q[2] - G.xaSc[2]) > 9)) { G.xaT = G.xaNen == 1 ? 2 : 1; G.xaBuoc = 0; memcpy(G.xaC, G.Q, 12); g3_mt_nang(G.xaS, G.xaC, G3_XA, 150); G.sr[1] = G3_XA; dau = 1; }
    for (int lap = 0; lap < (G.xaNen ? 1 : G3_XB); lap++) { g3_gom();
        for (int k = 0; k < 2; k++) { if (k && G.xaT < 0 || !k && (lap || !moi)) continue; glBindFramebuffer(GL_FRAMEBUFFER, G.bongFB[k ? G.xaT : 0]); glViewport(0, 0, g3_bm, g3_bm); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(1); glDisable(GL_BLEND); glCullFace(GL_BACK); glFrontFace(GL_CCW); if (!k || dau) glClear(GL_DEPTH_BUFFER_BIT); if (k) dau = 0; glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.6f, 3); glUseProgram(g3_ct[CT_BONG].id); g3_ubo(k); glUniformMatrix4fv(g3_ct[CT_BONG].u[0], 1, 0, k ? G.xaS : G.S[0]); g3_ve_ban(k + 1); if (!k && g3_bong_dong) g3_bong_dong(0); glDisable(GL_POLYGON_OFFSET_FILL); }
        if (G.xaT > 0 && ++G.xaBuoc >= G3_XB) { G.xaNen = G.xaT; G.xaT = -1; memcpy(G.S[1], G.xaS, 64); memcpy(G.xaSc, G.xaC, 12); } }
    g3_ubo(0); glBindFramebuffer(GL_FRAMEBUFFER, dich); glViewport(0, 0, G.W, G.H); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(1); glDisable(GL_BLEND); glCullFace(GL_BACK); glFrontFace(GL_CCW); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); g3_gan(0, GL_TEXTURE_2D, G.bongT[0]); g3_gan(1, GL_TEXTURE_2D, G.bongT[G.xaNen]); g3_gan(2, GL_TEXTURE_2D, g3_tx[7].id);
#ifdef G3_TT
    if (g3_bien) { if (g3_bien & 1) g3_ve_dat(); if (g3_ve_dong) g3_ve_dong(); g3_ve_ban(0); if (!(g3_bien & 2)) g3_ve_co(); if (!(g3_bien & 1)) { if (g3_bien & 4) glDepthFunc(GL_ALWAYS); g3_ve_dat(); glDepthFunc(GL_LESS); } g3_ve_troi(); g3_ve_nuoc(); if (g3_ve_trong_) g3_ve_trong_(); } else
#endif
    {
    if (g3_ve_dong) g3_ve_dong(); g3_ve_ban(0); g3_ve_co(); g3_ve_dat(); g3_ve_troi(); g3_ve_nuoc(); if (g3_ve_trong_) g3_ve_trong_();
    }
}
/* thong so mac dinh cua vat lieu, tam nhin */
static void g3_mac_dinh(void) {
    G.caoco = .36f;
    static const float XA[34] = {900, 900, 900, 900, 900, 600, 150, 110, 300, 700, 900, 900, 600, 900, 700, 600, 150, 130, 160, 150, 320, 360, 360, 600, 900, 110, 900, 600, 300, 260, 340, 300, 320, 80};
    for (int i = 0; i < 64; i++) { g3_xam[i] = i < 34 ? XA[i] : 300; g3_m1[i] = i < 6 ? 42 : i == 6 ? 26 : 70; g3_m2[i] = 1e9f; }
    { static const float M2[10] = {92, 92, 118, 88, 105, 80, 1e9f, 1e9f, 105, 150}; memcpy(g3_m2, M2, sizeof M2); }          /* cay, da xa: mo hinh rat gon */
    for (int i = 0; i < G3_NTX; i++) { g3_vl[i][0] = .10f; g3_vl[i][1] = 12; g3_vl[i][2] = .8f; g3_vl[i][3] = 0; } g3_vl[26][0] = .55f; g3_vl[26][1] = 38; g3_vl[34][0] = .16f; g3_vl[34][1] = 22; for (int i = 16; i <= 24; i += 2) g3_vl[i][2] = .55f;
    static const float TB[5][4] = {{.0889f, .1053f, .0221f, 0}, {.0891f, .0529f, .0178f, 0}, {.1945f, .1266f, .0665f, 0}, {.5585f, .4104f, .219f, 0}, {.1702f, .1493f, .1208f, 0}}; memcpy(g3_tbm, TB, sizeof TB);
}
