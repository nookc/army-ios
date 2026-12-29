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
typedef struct { GLuint vb, ib, vao; int nv, ni, nh; g3nhom h[16]; float r, y0, y1, uv[16]; } g3mh;          /* uv: 1 don vi uv cua tung nhom dai bao nhieu met */
typedef struct { float x, y, z, s, c, sn, sang, rn; } g3ban;                      /* 1 ban sao */
#define G3_NTX 160
#define G3_LOPT 136          /* chat dat: moi lop 1 hinh rieng (khong dung mang hinh: vai may ve tra mau den voi mang hinh nen) */
#define G3_NMH 512
#define G3_LOD 4
static g3tex g3_tx[G3_NTX]; static g3mh g3_mh[G3_NMH];
#define G3_S 640.0f
#define G3_N 257
static float g3_h[G3_N * G3_N]; static uint8_t *g3_co, *g3_mauco;                  /* do day co 512 x 512 ; mau co 512 x 512 x 3 */
typedef struct { uint8_t loai, pad; uint16_t i; float x, y, z, g, s, r, yc, bk; } g3vat;          /* yc, bk: tam cao va ban kinh cau bao ca vat (moi muc xa, ke ca gio lay) */
static g3vat *g3_vat; static int g3_nvat;
#define G3_O 40
static int g3_o0[G3_O * G3_O + 1], *g3_ov; static float g3_oc[G3_O * G3_O][4];                  /* g3_oc: cau bao (x y z r) om tron moi vat cua o 16 m: khong bao gio bo oan vat to hon o (kim tu thap), vat tren suon doc */
static struct {
    int nap, W, H; float C[3], R[3], U[3], D[3], F, cy, yaw, pitch, t, Q[3], gio; float VP[16], S[2][16], sr[2], sc[2][3];
    GLuint ubo, bongFB[3], bongT[3], ban, datVB, datIB, datVao, nuocVB, nuocIB, nuocVao, trongVao; int nuocN; float coX, coZ; int coMoi; int a2c, nhe; float caoco; double nn[8]; int dem[8]; float phoi, lech, tam; int loc; float kLod, kCo;         /* kLod: nhan cu ly doi mo hinh gon, kCo: do day co 0..1 ; lech: lech muc thu nho cua hinh (am = net hon), loc: do loc xien dang dat cho hinh dat, vat, tam: lop chi tiet gan toi bao nhieu met (0 = tat) */
    int bongCo, xaT, xaBuoc, xaNen; float xaC[3], xaS[16], xaSc[3];         /* bong xa dung dan qua nhieu khung vao tam du (xaT = tam dang dung 1 / 2) */
} G;
#include <stddef.h>
#include "g3so.h"          /* huong nang, mau sang, suong, co canh... : goi do hoa doi duoc */
/* bo dem dinh doi moi khung (ban sao cua vat): 4 bo dem luan phien, du lau de GPU doc xong bo cu -> ghi de khong phai cho, khong phai xin / tra bo nho cua may ve moi khung. Bo vua dung trong 3 khung gan day (luc dung bong lan dau: nhieu lan trong 1 khung) thi xin vung moi */
typedef struct { GLuint b[4]; GLsizeiptr cho[4]; unsigned luc[4]; int i; } g3vd; static g3vd g3_vdb; static unsigned g3_khung_so = 8;
static GLuint g3_vd_len(g3vd *v, GLsizeiptr n, const void *p) {
    int i = v->i = (v->i + 1) & 3; if (!v->b[i]) glGenBuffers(1, &v->b[i]); glBindBuffer(GL_ARRAY_BUFFER, v->b[i]); if (n > v->cho[i] || g3_khung_so - v->luc[i] < 3) { if (n > v->cho[i]) v->cho[i] = n + n / 2 + 8192; glBufferData(GL_ARRAY_BUFFER, v->cho[i], 0, GL_STREAM_DRAW); } if (n > 0) glBufferSubData(GL_ARRAY_BUFFER, 0, n, p); v->luc[i] = g3_khung_so; return v->b[i];
}
static uint32_t g3_u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t g3_bam(uint32_t x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; x ^= x >> 15; return x; }
static float g3_cao(float x, float z) {
    float fx = x * .4f, fz = z * .4f; if (!(fx > 0)) fx = 0; if (!(fz > 0)) fz = 0; if (fx > G3_N - 1.001f) fx = G3_N - 1.001f; if (fz > G3_N - 1.001f) fz = G3_N - 1.001f;
    int i = (int)fx, j = (int)fz; float a = fx - i, b = fz - j; const float *p = g3_h + j * G3_N + i; return a >= b ? p[0] + (p[1] - p[0]) * a + (p[G3_N + 1] - p[1]) * b : p[0] + (p[G3_N + 1] - p[G3_N]) * a + (p[G3_N] - p[0]) * b;
}
/* ---------------------------------------------------------------- chuong trinh */
typedef struct { GLuint id; GLint u[12]; } g3ct;
enum { CT_DAT, CT_VAT, CT_LA, CT_BONG, CT_CO, CT_NUOC, CT_TROI, CT_NGUOI, CT_VIEN, CT_BNG, CT_HU, CT_XA, CT_THAN, CT_LAG, CT_TIEP, CT_HET };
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
    char dn[96]; const char *vs[4] = {G3_DAU, dn, G3_KHUNG, v}; snprintf(dn, sizeof dn, "%s%s#define BM %d.\n", G.a2c ? "#define A2C 1\n" : "", G.nhe ? "#define NHE 1\n" : "", g3_bm); const char *fs[8] = {G3_DAU, dn, G3_KHUNG}; for (int i = 0; i < nf; i++) fs[3 + i] = f[i];
    GLuint a = g3_dich(GL_VERTEX_SHADER, vs, 4, ten), b = g3_dich(GL_FRAGMENT_SHADER, fs, 3 + nf, ten); if (!a || !b) return 0; GLuint p = glCreateProgram(); glAttachShader(p, a); glAttachShader(p, b); glLinkProgram(p); GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); glDeleteShader(a); glDeleteShader(b);
    if (!ok) { char l[1600] = ""; glGetProgramInfoLog(p, sizeof l, 0, l); snprintf(g3_loi, sizeof g3_loi, "%s: %s", ten, l); fprintf(stderr, "[g3] loi noi %s\n%s\n", ten, l); glDeleteProgram(p); return 0; }
    g3_ct[c].id = p; glUseProgram(p); GLuint k = glGetUniformBlockIndex(p, "Kh"); if (k != GL_INVALID_INDEX) glUniformBlockBinding(p, k, 0);
    static const char *const SM[] = {"B0", "B1", "tBong", "tA", "tN", "tS", "tM", "tH", "tT", "a1", "a2", "a3", "a4", "n0", "n1", "n2", "n3", "n4", "tC", "tD", 0}; for (int i = 0; SM[i]; i++) { GLint l = glGetUniformLocation(p, SM[i]); if (l >= 0) glUniform1i(l, i < 13 ? i : i == 13 ? 4 : i == 14 ? 7 : i == 15 ? 8 : i > 17 ? 15 : i - 3); }          /* moi ten hinh 1 o co dinh */
    for (int i = 0; i < 12; i++) g3_ct[c].u[i] = -1; for (int i = 0; u && u[i]; i++) g3_ct[c].u[i] = glGetUniformLocation(p, u[i]); return 1;
}
static int g3_dung_ct(void) {
    const char *dat[] = {G3_CHUNG_F, G3_DAT_F}, *vat[] = {G3_CHUNG_F, G3_VAT_F}, *than[] = {G3_CHUNG_F, G3_CHE_F, "#define MO 1\n", G3_VAT_F}, *la[] = {G3_CHUNG_F, G3_LA_F}, *lag[] = {G3_CHUNG_F, G3_CHE_F, "#define MO 1\n", G3_LA_F}, *bo[] = {G3_BONG_F}, *co[] = {G3_CHUNG_F, G3_CO_F}, *nu[] = {G3_CHUNG_F, G3_NUOC_F, G3_TROI_H}, *tr[] = {G3_CHUNG_F, G3_TROI_F, G3_TROI_H};
    const char *ud[] = {"tb", "dang", 0}, *uv[] = {"nh", "mo", "vi", 0}, *ub[] = {"B", "lo", 0}, *ut[] = {"tia", 0}, *ue[] = {"kh", 0}, *te[] = {G3_TD_F};
    return g3_tao(CT_DAT, "dat", G3_DAT_V, dat, 2, ud) && g3_tao(CT_VAT, "vat", G3_VAT_V, vat, 2, uv) && g3_tao(CT_THAN, "than", G3_VAT_V, than, 4, uv) && g3_tao(CT_LA, "la", G3_VAT_V, la, 2, uv) && g3_tao(CT_LAG, "lag", G3_VAT_V, lag, 4, uv) && g3_tao(CT_BONG, "bong", G3_BONG_V, bo, 1, ub) && g3_tao(CT_CO, "co", G3_CO_V, co, 2, 0) && g3_tao(CT_NUOC, "nuoc", G3_NUOC_V, nu, 3, 0) && g3_tao(CT_TROI, "troi", G3_TROI_V, tr, 3, ut) && (G.nhe || g3_tao(CT_TIEP, "tiep", G3_TD_V, te, 1, ue));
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
static void g3_gan(int o, GLenum T, GLuint id);
#include "g3net.h"
/* Mat 1 chieu xep dinh NGUOC voi phap tuyen (goi 75: bao cat, nap phuy, than dua, tuong be tong, xuong, dau cot da... ; nv.bin: MOI boss va sung): may ve bo dung mat dang quay ve nguoi nhin, vat thanh rong / thay mat trong.
 * Phap tuyen luon chia ra ngoai, nen luc nap lat lai theo phap tuyen. Ca mang lien nhau (chung dinh) bau chung 1 y theo dien tich ; mang nho phap tuyen lai, khong ro y thi theo so dong cua ca mo hinh. Goi nao cung dung.
 * t: chi so (sua tai cho), v: dinh (st byte, vi tri int16 o dau, phap tuyen int8 o byte no) ; dau, so: cac nhom 1 mat (tinh bang chi so) */
static float g3_nguoc(const uint16_t *t, const uint8_t *v, int st, int no, float *dt) {          /* > 0: tam giac nay nguoc chieu (he truc thuan tay trai: mat dung co tich co huong nguoc phap tuyen) ; dt: hai lan dien tich */
    int16_t P[3][3]; float N[3] = {0, 0, 0}, a[3], b[3], c[3], l; for (int k = 0; k < 3; k++) { const uint8_t *q = v + (size_t)st * t[k]; memcpy(P[k], q, 6); for (int e = 0; e < 3; e++) N[e] += (int8_t)q[no + e]; } for (int e = 0; e < 3; e++) { a[e] = (float)(P[1][e] - P[0][e]); b[e] = (float)(P[2][e] - P[0][e]); }
    c[0] = a[1] * b[2] - a[2] * b[1]; c[1] = a[2] * b[0] - a[0] * b[2]; c[2] = a[0] * b[1] - a[1] * b[0]; l = sqrtf(N[0] * N[0] + N[1] * N[1] + N[2] * N[2]) + 1; *dt = sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]); return (c[0] * N[0] + c[1] * N[1] + c[2] * N[2]) / l;
}
static int g3_goc(int *cha, int x) { while (cha[x] != x) x = cha[x] = cha[cha[x]]; return x; }
static void g3_lat(uint16_t *t, const uint8_t *v, int nv, int st, int no, int nh, const uint32_t *dau, const uint32_t *so) {
    int *cha = (int *)malloc((size_t)(nv + 1) * sizeof(int)); float *y = (float *)calloc((size_t)nv * 2 + 2, sizeof(float)), chung = 0, d; if (!cha || !y) { free(cha); free(y); return; } for (int i = 0; i < nv; i++) cha[i] = i;
    for (int h = 0; h < nh; h++) for (uint32_t i = dau[h]; i < dau[h] + so[h]; i++) if (t[i] >= nv) { free(cha); free(y); return; }
    for (int h = 0; h < nh; h++) for (uint32_t i = dau[h]; i + 2 < dau[h] + so[h]; i += 3) for (int k = 1; k < 3; k++) cha[g3_goc(cha, t[i + k])] = g3_goc(cha, t[i]);
    for (int h = 0; h < nh; h++) for (uint32_t i = dau[h]; i + 2 < dau[h] + so[h]; i += 3) { int g = g3_goc(cha, t[i]); float q = g3_nguoc(t + i, v, st, no, &d); y[g * 2] += q; y[g * 2 + 1] += d; chung += q; }
    for (int h = 0; h < nh; h++) for (uint32_t i = dau[h]; i + 2 < dau[h] + so[h]; i += 3) { const float *q = y + 2 * g3_goc(cha, t[i]); if (fabsf(q[0]) > q[1] * .6f ? q[0] > 0 : chung > 0) { uint16_t a = t[i + 1]; t[i + 1] = t[i + 2]; t[i + 2] = a; } } free(cha); free(y);
}
static void g3_nap_mh(int id, const uint8_t *p, uint32_t nv, uint32_t ni, uint32_t nh) {
    g3mh *m = &g3_mh[id]; m->nv = (int)nv; m->ni = (int)ni; m->nh = (int)(nh > 16 ? 16 : nh); memcpy(&m->r, p, 12); p += 12; memcpy(m->h, p, 12 * (size_t)m->nh); p += 12 * nh; if (!G.nhe) { const uint16_t *t = (const uint16_t *)(const void *)(p + 20 * (size_t)nv); for (int i = 0; i < m->nh; i++) m->uv[i] = m->h[i].co & 1 || (uint64_t)m->h[i].dau + m->h[i].so > ni ? 1 : g3_co_uv(p, t + m->h[i].dau, m->h[i].so); if (id % G3_LOD == 0) g3_dau_chan(id / G3_LOD, p, nv, t, ni); }
    glGenVertexArrays(1, &m->vao); glBindVertexArray(m->vao); glGenBuffers(1, &m->vb); glBindBuffer(GL_ARRAY_BUFFER, m->vb); glBufferData(GL_ARRAY_BUFFER, 20 * (GLsizeiptr)nv, p, GL_STATIC_DRAW); uint16_t *t = (uint16_t *)malloc(2 * (size_t)ni + 2); if (t) { memcpy(t, p + 20 * (size_t)nv, 2 * (size_t)ni); uint32_t d[16], s[16]; int k = 0; for (int h = 0; h < m->nh; h++) if (!(m->h[h].co & 3) && (uint64_t)m->h[h].dau + m->h[h].so <= ni) { d[k] = m->h[h].dau; s[k++] = m->h[h].so; } g3_lat(t, p, m->nv, 20, 12, k, d, s); }
    p += 20 * (size_t)nv; glGenBuffers(1, &m->ib); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m->ib); glBufferData(GL_ELEMENT_ARRAY_BUFFER, 2 * (GLsizeiptr)ni, t ? (const void *)t : (const void *)p, GL_STATIC_DRAW); free(t);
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
    char b[64]; size_t n = 0; snprintf(b, sizeof b, "3/%s.%c", ten, duoi); uint8_t *o = g3_tep_lay(6, b, &n);          /* "3/..." = chi cho app tu ban 81 ; nguoi, canh, boss, hat ban 81 noi khac ban cu nen chi nhan ten co 3/ */
    if (!o) { static const char *const MOI[] = {"nguoi", "bongnguoi", "canh", "canhs", "canhb", "hq", "boss", "bongboss", "hat", 0}; for (int i = 0; MOI[i]; i++) if (!strcmp(ten, MOI[i])) return 0; o = g3_tep_lay(6, b + 2, &n); } if (!o) return 0; char *q = n < 200000 ? (char *)realloc(o, n + 1) : 0; if (!q) { free(o); return 0; } q[n] = 0; return q;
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
static void g3_cau_bao(g3vat *v) {
    float r = 0, a = 1e9f, b = -1e9f; for (int l = 0; l < G3_LOD; l++) { const g3mh *m = &g3_mh[(v->loai & 63) * G3_LOD + l]; if (!m->nv) continue; if (m->r > r) r = m->r; if (m->y0 < a) a = m->y0; if (m->y1 > b) b = m->y1; } if (b < a) a = b = 0;
    float h = (b - a) * .5f * v->s; r = r * v->s + (v->loai < 7 ? .35f : 0); v->yc = v->y + a * v->s + h; v->bk = sqrtf(r * r + h * h);
}
static void g3_cau_o(void) {
    for (int o = 0; o < G3_O * G3_O; o++) { float a[3] = {1e9f, 1e9f, 1e9f}, b[3] = {-1e9f, -1e9f, -1e9f}, *c = g3_oc[o]; c[3] = 0; for (int q = g3_o0[o]; q < g3_o0[o + 1]; q++) { const g3vat *v = g3_vat + g3_ov[q]; const float p[3] = {v->x, v->yc, v->z}; for (int i = 0; i < 3; i++) { if (p[i] - v->bk < a[i]) a[i] = p[i] - v->bk; if (p[i] + v->bk > b[i]) b[i] = p[i] + v->bk; } }
        for (int i = 0; i < 3; i++) c[i] = (a[i] + b[i]) * .5f; for (int q = g3_o0[o]; q < g3_o0[o + 1]; q++) { const g3vat *v = g3_vat + g3_ov[q]; float x = v->x - c[0], y = v->yc - c[1], z = v->z - c[2], d = sqrtf(x * x + y * y + z * z) + v->bk; if (d > c[3]) c[3] = d; } }
}
static void g3_nap_cuoi(void) {
    g3_dung_dat(); g3_dung_co(); g3_ov = (int *)malloc((size_t)(g3_nvat + 1) * 4); memset(g3_o0, 0, sizeof g3_o0);
#define G3_OCUA(v) ((int)((v)->z / 16) * G3_O + (int)((v)->x / 16))
    for (int i = 0; i < g3_nvat; i++) { g3vat *v = g3_vat + i; v->r = (g3_bam((uint32_t)i * 7919u + 17) & 1023) / 1023.0f; float y = g3_cao(v->x, v->z);
        if (v->loai >= 7 && v->loai <= 9) { const g3mh *m = &g3_mh[v->loai * G3_LOD]; float r = m->r * .62f * v->s, th = y, mx = m->y1 * .5f * v->s; for (int k = 0; k < 8; k++) { float q = g3_cao(v->x + cosf(k * .7854f) * r, v->z + sinf(k * .7854f) * r); if (q < th) th = q; } y -= y - th > mx ? mx : y - th; }
        if (v->loai == 27) y = .1f; else if (v->loai == 28) y = y < .1f ? -.15f : y - .2f; else if (v->loai == 13) y -= .10f; else if (v->loai == 26) y -= .22f; else if (v->loai == 30) { v->g = (v->x < 130 ? 68 : 195) * (2 * G3_PI / 256); y -= .60f; }          /* san kho, nha tho ngang mat dung cua game ; bo xuong nam doc theo suon cat */
        if (v->loai == 13 || v->loai == 26 || v->loai == 29) { float hx = v->loai == 13 ? 8.8f : v->loai == 26 ? 4.9f : 1.9f, hz = v->loai == 13 ? 13.4f : v->loai == 26 ? 8.8f : 2.1f, c = cosf(v->g), s = sinf(v->g); for (float a = -hx; a <= hx; a += .5f) for (float b = -hz; b <= hz; b += .5f) { int ix = (int)((v->x + a * c + b * s) * .8f), iz = (int)((v->z - a * s + b * c) * .8f); if ((unsigned)ix < 512 && (unsigned)iz < 512) g3_co[iz * 512 + ix] = 0; } }          /* co khong moc trong nha, trong leu */
        v->y = y; g3_cau_bao(v); g3_o0[G3_OCUA(v) + 1]++; }
    for (int i = 0; i < G3_O * G3_O; i++) g3_o0[i + 1] += g3_o0[i]; { int *d = (int *)malloc(sizeof g3_o0); memcpy(d, g3_o0, sizeof g3_o0); for (int i = 0; i < g3_nvat; i++) g3_ov[d[G3_OCUA(g3_vat + i)]++] = i; free(d); } g3_cau_o();
    glGenBuffers(1, &G.ubo); glGenVertexArrays(1, &G.trongVao);          /* G.ban: g3_vd_len tao */
    for (int i = 0; i < 3; i++) { glGenTextures(1, &G.bongT[i]); glBindTexture(GL_TEXTURE_2D, G.bongT[i]); glTexStorage2D(GL_TEXTURE_2D, 1, GL_DEPTH_COMPONENT16, g3_bm, g3_bm); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &G.bongFB[i]); glBindFramebuffer(GL_FRAMEBUFFER, G.bongFB[i]); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, G.bongT[i], 0); GLenum no = GL_NONE; glDrawBuffers(1, &no); glReadBuffer(GL_NONE); }
    if (!G.nhe) { g3_dung_min(); g3_td_len(); }
    G.nap = 1; G.coMoi = 1; G.xaT = -1; G.kLod = 1; G.kCo = 1;
}
/* loc xien (hinh nam nghieng van net): muc dep doi thi dat lai cho moi hinh dat + vat. la, troi, nuoc giu 4 */
static void g3_dat_loc(int n) {
    static float mx; if (mx <= 0) { glGetFloatv(0x84FF /* GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT */, &mx); if (glGetError() || mx < 1) mx = 1; } if (n > (int)mx) n = (int)mx; if (n == G.loc) return; G.loc = n; glActiveTexture(GL_TEXTURE0); for (int i = 8; i < G3_NTX; i++) if (g3_tx[i].id && (i >= G3_LOPT || i < 16 || i >= 26)) { glBindTexture(GL_TEXTURE_2D, g3_tx[i].id); glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, (float)n); } (void)glGetError();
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
    int tong = g3_dl.tong = (int)(q - ix); uint32_t *ib = (uint32_t *)malloc((size_t)256 * tong * 4); for (int c = 0; c < 256; c++) for (int i = 0; i < tong; i++) { int m = i < g3_dl.dau[1] ? 0 : i < g3_dl.dau[2] ? 1 : i < g3_dl.dau[3] ? 2 : 3; ib[256 * g3_dl.dau[m] + c * g3_dl.so[m] + i - g3_dl.dau[m]] = (uint32_t)(ix[i] + c * V1); }          /* xep theo co luoi truoc, manh sau: cac manh lien nhau cung co luoi nam lien trong bang chi so, ve chung 1 lenh */
    glGenBuffers(1, &G.datIB); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, G.datIB); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)256 * tong * 4, ib, GL_STATIC_DRAW); free(ib); free(ix); glBindBuffer(GL_ARRAY_BUFFER, G.datVB); for (int i = 0; i < 3; i++) glEnableVertexAttribArray((GLuint)i); glVertexAttribPointer(0, 2, GL_FLOAT, 0, sizeof(g3dd), (void *)0); glVertexAttribPointer(1, 1, GL_FLOAT, 0, sizeof(g3dd), (void *)8); glVertexAttribPointer(2, 2, GL_BYTE, 1, sizeof(g3dd), (void *)12); glBindVertexArray(0);
    /* mat nuoc: luoi vuong 65 x 65, giãn dan ra xa trong shader */
    int M = 64; float *w = (float *)malloc((size_t)(M + 1) * (M + 1) * 8); uint16_t *t = (uint16_t *)malloc((size_t)M * M * 12); for (int j = 0; j <= M; j++) for (int i = 0; i <= M; i++) { w[(j * (M + 1) + i) * 2] = i * 2.0f / M - 1; w[(j * (M + 1) + i) * 2 + 1] = j * 2.0f / M - 1; } int nt = 0; for (int j = 0; j < M; j++) for (int i = 0; i < M; i++) { int a = j * (M + 1) + i; t[nt++] = (uint16_t)a; t[nt++] = (uint16_t)(a + 1); t[nt++] = (uint16_t)(a + M + 2); t[nt++] = (uint16_t)a; t[nt++] = (uint16_t)(a + M + 2); t[nt++] = (uint16_t)(a + M + 1); }
    glGenVertexArrays(1, &G.nuocVao); glBindVertexArray(G.nuocVao); glGenBuffers(1, &G.nuocVB); glBindBuffer(GL_ARRAY_BUFFER, G.nuocVB); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(M + 1) * (M + 1) * 8, w, GL_STATIC_DRAW); glGenBuffers(1, &G.nuocIB); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, G.nuocIB); glBufferData(GL_ELEMENT_ARRAY_BUFFER, nt * 2, t, GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, 0, 8, 0); glBindVertexArray(0); G.nuocN = nt; free(w); free(t);
}
/* ---------------------------------------------------------------- co: 1 bui = nhieu ngon that */
#include "g3co.h"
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
static void g3_them(int mh, const g3vat *v, float sang, float tl) { if (g3_ntm == g3_mtm) { g3_mtm = g3_mtm ? g3_mtm * 2 : 2048; g3_tm = realloc(g3_tm, (size_t)g3_mtm * sizeof *g3_tm); } g3ban *o = &g3_tm[g3_ntm].b; g3_tm[g3_ntm++].mh = mh; o->x = v->x; o->y = v->y; o->z = v->z; o->s = v->s * tl; o->c = cosf(v->g); o->sn = sinf(v->g); o->sang = sang; o->rn = v->r; }
static void g3_chot(int k) {              /* xep theo mo hinh (dem) */
    static int dem[G3_NMH + 1]; memset(dem, 0, sizeof dem); for (int i = 0; i < g3_ntm; i++) dem[g3_tm[i].mh + 1]++; for (int i = 0; i < G3_NMH; i++) dem[i + 1] += dem[i]; if (g3_gb.n + g3_ntm > g3_gb.m) { g3_gb.m = (g3_gb.n + g3_ntm) * 3 / 2 + 1024; g3_gb.b = (g3ban *)realloc(g3_gb.b, (size_t)g3_gb.m * sizeof(g3ban)); }
    int d0 = g3_gb.n; g3_nl[k] = 0; for (int i = 0; i < G3_NMH; i++) if (dem[i + 1] > dem[i]) { g3lo *l = &g3_ln[k][g3_nl[k]++]; l->mh = i; l->dau = d0 + dem[i]; l->so = dem[i + 1] - dem[i]; } for (int i = 0; i < g3_ntm; i++) g3_gb.b[d0 + dem[g3_tm[i].mh]++] = g3_tm[i].b; g3_gb.n += g3_ntm; g3_ntm = 0;
}
/* xa nhat tung loai (m) va moc doi mo hinh gon */
static float g3_xam[64], g3_m1[64], g3_m2[64];
#define G3_XB 8                      /* bong xa dung xong trong bay nhieu khung */
static int g3_gom_bong = 1;
/* vat manh co the nam giua may nhin va nguoi minh ma may nhin khong tranh het duoc: cay, bui, choi gac, cot da, cot den */
#define G3_MANH(l) ((l) < 7 || (l) == 14 || (l) == 22 || (l) == 32)
#define G3_GIUA 256                  /* mh + G3_GIUA = ban sao dung giua may nhin va nguoi minh (hoac sat may nhin): ve bang chuong trinh biet cho nhin xuyen mot phan (g3_shader.h: che) ; con lai ve bang ban nhe hon */
/* mo hinh ho (nha, kho, thap, phuy, tuong, xe, cong, kim tu thap, nha tho, cau, thuyen, cot): ve ca hai mat, nhin qua khe hay sat mep mai khong thay xuyen ra troi */
#define G3_HAIMAT (1u << 10 | 1u << 11 | 1u << 12 | 1u << 13 | 1u << 14 | 1u << 17 | 1u << 20 | 1u << 21 | 1u << 22 | 1u << 23 | 1u << 24 | 1u << 26 | 1u << 27 | 1u << 28)
static int g3_sat;                   /* khung nay co cay nao ma dau may sat / nam trong tan la khong */
static float g3_vong;                /* tan cua ban kinh vong mem quanh tam ngam: 30 % be cao man, ngam ban thi rong them 1/4 */
static int g3_giua(const g3vat *v) {      /* cau bao co cham ong ban kinh ~1 m quanh doan may nhin - than nguoi khong */
    float q[3] = {G.Q[0] - G.C[0], G.Q[1] + .85f - G.C[1], G.Q[2] - G.C[2]}, p[3] = {v->x - G.C[0], v->yc - G.C[1], v->z - G.C[2]}, l = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + 1e-4f, t = (p[0] * q[0] + p[1] * q[1] + p[2] * q[2]) / l, d = 0; t = t < 0 ? 0 : t > 1 ? 1 : t; for (int i = 0; i < 3; i++) { float e = p[i] - q[i] * t; d += e * e; } l = v->bk + 1.2f; if (v->loai < 7 && p[0] * p[0] + p[1] * p[1] + p[2] * p[2] < l * l) g3_sat = 1; if (d < l * l) return 1;
    if (v->loai > 6) return 0; float L = q[0] * G.D[0] + q[1] * G.D[1] + q[2] * G.D[2]; t = p[0] * G.D[0] + p[1] * G.D[1] + p[2] * G.D[2]; if (L < 2.5f) L = 2.5f; t = t < 0 ? 0 : t > L ? L : t; d = 0; for (int i = 0; i < 3; i++) { float e = p[i] - G.D[i] * t; d += e * e; } l = v->bk + .2f + t * g3_vong; return d < l * l;          /* tan la cham non quanh tia ngam, truoc nguoi minh */
}
static void g3_gom(void) {
    { float ng = 0; for (int i = 0; i < c3_nds2; i++) if (c3_vai[c3_dsv[i]].loai == 100) ng = c3_vai[c3_dsv[i]].wngam; g3_vong = c3_sanh || G.F < 1 ? 1e-3f : .30f * G.H / G.F * (1 + .25f * (ng < 0 ? 0 : ng > 1 ? 1 : ng)); }
    g3_gb.n = g3_sat = 0; for (int k = 0; k < 3; k++) {
        if (k == 2 && G.xaT < 0 || k == 1 && !g3_gom_bong) { g3_nl[k] = 0; continue; }
        for (int o = 0; o < G3_O * G3_O; o++) { const float *c = g3_oc[o]; if (g3_o0[o] == g3_o0[o + 1] || k == 2 && (o % G3_O * 3 + o / G3_O * 5) % G3_XB != G.xaBuoc) continue; if (k == 0 ? !g3_thay(c[0], c[1], c[2], c[3]) : !g3_trong_bong(k - 1, c[0], c[1], c[2], c[3])) continue;
            for (int q = g3_o0[o]; q < g3_o0[o + 1]; q++) { const g3vat *v = g3_vat + g3_ov[q]; int lo = v->loai, id = lo * G3_LOD, l; if (!g3_mh[id].nv) continue; if (k == 0 ? !g3_thay(v->x, v->yc, v->z, v->bk) : !g3_trong_bong(k - 1, v->x, v->yc, v->z, v->bk)) continue;
                if (k == 2) { static const uint32_t BE = 1u << 6 | 1u << 7 | 1u << 16 | 1u << 17 | 1u << 19 | 1u << 25; if (lo == 33 || lo < 32 && (BE >> lo & 1)) continue; g3_them(id + (G.kLod < .8f && g3_mh[id + 2].nv ? 2 : g3_mh[id + 1].nv ? 1 : 0), v, .88f + .24f * v->r, 1); continue; }
                float e = hypotf(v->x - G.C[0], v->z - G.C[2]), xm = g3_xam[lo] * (lo == 6 || lo == 7 || lo == 33 ? G.kLod : 1), tl = 1; if (e > xm) continue; if (xm < 250 && e > xm * .84f) { tl = (xm - e) / (xm * .16f); tl *= 2 - tl; }          /* vat nho o mep tam ve: moc dan len, khong bat ra / bien mat mot phat */
                l = e > g3_m2[lo] * G.kLod && g3_mh[id + 2].nv ? 2 : e > g3_m1[lo] * G.kLod && g3_mh[id + 1].nv ? 1 : 0; g3_them(id + l + (k == 0 && G3_MANH(lo) && g3_giua(v) ? G3_GIUA : 0), v, .88f + .24f * v->r, tl); } }
        g3_chot(k); }
    G.ban = g3_vd_len(&g3_vdb, (GLsizeiptr)((size_t)g3_gb.n * sizeof(g3ban)), g3_gb.b);
}
/* thong so vat lieu theo ma hinh: do bong, mu, dam noi */
static float g3_vl[G3_NTX][4]; 
static void g3_gan(int o, GLenum T, GLuint id) { glActiveTexture(GL_TEXTURE0 + (GLenum)o); glBindTexture(T, id); }
/* luot = 2: chi ve phan nhin xuyen duoc cua cac ban nam giua may nhin va nguoi minh ; 3: chi la sat may nhin (g3_ve_giua) */
static void g3_ve_ban(int k, int luot) {
    int bong = k > 0, a2 = 0; if (!bong && g3_min) g3_gan(15, GL_TEXTURE_2D, g3_min); for (int lop = 0; lop < 2; lop++) { int c = -1;
        for (int i = 0; i < g3_nl[k]; i++) { const g3lo *l = &g3_ln[k][i]; const g3mh *m = &g3_mh[l->mh & (G3_GIUA - 1)]; int co = 0, giua = l->mh >= G3_GIUA, lo = (l->mh & (G3_GIUA - 1)) / G3_LOD, hai = !bong && lo < 32 && (G3_HAIMAT >> lo & 1); for (int h = 0; h < m->nh; h++) co |= (m->h[h].co & 1) == lop; if (!co || luot > 1 && !giua || luot > 2 && !lop) continue;
            { int ct = bong ? CT_BONG : lop ? giua ? CT_LAG : CT_LA : giua ? CT_THAN : CT_VAT, a = !bong && G.a2c && lop && luot < 2; if (ct != c) { glUseProgram(g3_ct[c = ct].id); if (giua) glUniform1f(g3_ct[c].u[1], (float)luot); } if (a != a2) { if (a) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE); else glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE); a2 = a; } }
            glBindVertexArray(m->vao); glBindBuffer(GL_ARRAY_BUFFER, G.ban); glVertexAttribPointer(4, 4, GL_FLOAT, 0, 32, (void *)((size_t)l->dau * 32)); glVertexAttribPointer(5, 4, GL_FLOAT, 0, 32, (void *)((size_t)l->dau * 32 + 16));
            for (int h = 0; h < m->nh; h++) { const g3nhom *g = &m->h[h]; if ((g->co & 1) != lop) continue; uint32_t so = g->so; if (bong) { glUniform1f(g3_ct[c].u[1], (float)lop); if (lop) g3_gan(3, GL_TEXTURE_2D, g3_tx[g->tex].id); else while (h + 1 < m->nh && !((m->h[h + 1].co ^ g->co) & 3) && m->h[h + 1].dau == g->dau + so) so += m->h[++h].so; /* bong khong can hinh: cac chat lieu nam lien nhau do bong chung 1 lenh */ } else { g3_gan(3, GL_TEXTURE_2D, g3_tx[g->tex].id); g3_gan(4, GL_TEXTURE_2D, g3_tx[g->tex + 1].id); g3_vl[g->tex][3] = g->co & 4 ? 1 : 0; glUniform4fv(g3_ct[c].u[0], 1, g3_vl[g->tex]); if (!lop && g3_min) { float v[4]; g3_hat_vl(g->tex, v); v[0] *= m->uv[h]; glUniform4fv(g3_ct[c].u[2], 1, v); } }
                if (g->co & 2 || lop || hai) glDisable(GL_CULL_FACE); else glEnable(GL_CULL_FACE); glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)so, GL_UNSIGNED_SHORT, (void *)((size_t)g->dau * 2), l->so); G.dem[0]++; G.dem[1] += (int)(so / 3) * l->so; G.dem[bong ? 1 + k : 4 + lop] += (int)(so / 3) * l->so; } }
    } if (a2) glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE); glEnable(GL_CULL_FACE); glBindVertexArray(0);
}
static const float G3_TB[5][4] = {{.105f, .135f, .036f, 0}, {.095f, .060f, .030f, 0}, {.205f, .140f, .080f, 0}, {.560f, .410f, .235f, 0}, {.260f, .230f, .190f, 0}};      /* mau trung binh (tuyen tinh) tung chat dat */
static float g3_tbm[5][4]; static const float G3_DG[5][4] = {{1 / 2.6f, .95f, 0, 0}, {1 / 2.6f, .9f, 0, 0}, {1 / 3.2f, .8f, 0, 0}, {1 / 4.5f, .55f, 0, 0}, {1 / 6.5f, 1.1f, 0, 0}};
#ifdef G3_TT
static int g3_bien;           /* chi khi tu kiem thu: thu tu / cach ve khac de tim loi cua may ve */
#endif
static void g3_ve_dat(void) {
    const g3ct *c = &g3_ct[CT_DAT]; glUseProgram(c->id); glUniform4fv(c->u[0], 5, g3_tbm[0]); glUniform4fv(c->u[1], 5, G3_DG[0]); { static const uint8_t O[2][5] = {{3, 9, 10, 11, 12}, {4, 7, 8, 13, 14}}; for (int k = 0; k < 2; k++) for (int l = 0; l < 5; l++) g3_gan(O[k][l], GL_TEXTURE_2D, g3_tx[G3_LOPT + k * 8 + l].id); } g3_gan(5, GL_TEXTURE_2D, g3_tx[2].id); g3_gan(6, GL_TEXTURE_2D, g3_tx[3].id); if (g3_td.fb) g3_gan(15, GL_TEXTURE_2D, g3_td.tam); glBindVertexArray(G.datVao); glDisable(GL_CULL_FACE);
    int8_t co[257]; memset(co, -1, sizeof co); for (int o = 0; o < 256; o++) { float x0 = (o & 15) * 40.0f, z0 = (o >> 4) * 40.0f, h2 = (g3_ymax[o] - g3_ymin[o]) * .5f; if (!g3_thay(x0 + 20, (g3_ymax[o] + g3_ymin[o]) * .5f, z0 + 20, sqrtf(800 + h2 * h2))) continue; float dx = G.C[0] < x0 ? x0 - G.C[0] : G.C[0] > x0 + 40 ? G.C[0] - x0 - 40 : 0, dz = G.C[2] < z0 ? z0 - G.C[2] : G.C[2] > z0 + 40 ? G.C[2] - z0 - 40 : 0, d = sqrtf(dx * dx + dz * dz), e = d * .0045f; co[o] = d < 60 || g3_sai[0][o] > e ? 0 : d < 130 || g3_sai[1][o] > e ? 1 : g3_sai[2][o] > e ? 2 : 3; }
    for (int o = 0; o < 256; o++) { int m = co[o], a = o; if (m < 0) continue; while (co[o + 1] == m) o++; int n = (o - a + 1) * g3_dl.so[m]; const int V1 = 17 * 17 + 4 * 17; /* so dinh cua 1 manh (g3_dung_dat) ; bao san khoang dinh: nhieu may ve khoi do lai ca bang chi so */ glDrawRangeElements(GL_TRIANGLES, (GLuint)(a * V1), (GLuint)((o + 1) * V1 - 1), n, GL_UNSIGNED_INT, (void *)(((size_t)256 * g3_dl.dau[m] + (size_t)a * g3_dl.so[m]) * 4)); G.dem[0]++; G.dem[1] += n / 3; G.dem[7] += n / 3; }
    glEnable(GL_CULL_FACE); glBindVertexArray(0);
}
static void g3_ve_troi(void) { const g3ct *c = &g3_ct[CT_TROI]; float T[9]; for (int i = 0; i < 3; i++) { T[i] = G.D[i] + G.U[i] * (G.cy - G.H * .5f) / G.F; T[3 + i] = G.R[i] * G.W * .5f / G.F; T[6 + i] = G.U[i] * G.H * .5f / G.F; } glUseProgram(c->id); glUniform3fv(c->u[0], 3, T); g3_gan(4, GL_TEXTURE_2D, g3_tx[5].id); g3_gan(8, GL_TEXTURE_2D, g3_tx[4].id); glDepthFunc(GL_LEQUAL); glDepthMask(0); glBindVertexArray(G.trongVao); glDrawArrays(GL_TRIANGLES, 0, 3); glDepthMask(1); glDepthFunc(GL_LESS); }
static void g3_ve_nuoc(void) { glUseProgram(g3_ct[CT_NUOC].id); g3_gan(4, GL_TEXTURE_2D, g3_tx[5].id); g3_gan(7, GL_TEXTURE_2D, g3_tx[6].id); g3_gan(8, GL_TEXTURE_2D, g3_tx[4].id); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_CULL_FACE); glBindVertexArray(G.nuocVao); glDrawElements(GL_TRIANGLES, G.nuocN, GL_UNSIGNED_SHORT, 0); glEnable(GL_CULL_FACE); glDisable(GL_BLEND); }
/* phan dong (nhan vat...) do g3nv.c dang ky ; g3_dong_giua: boss dung giua may nhin va nguoi minh, tra 0 = khong co con nao */
static void (*g3_ve_dong)(void), (*g3_bong_dong)(int k), (*g3_ve_trong_)(void); static int (*g3_dong_giua)(int ve);
/* sau khi canh, nuoc, canh nguoi da xong: phan nhin xuyen cua vat nam giua may nhin va nguoi minh. Ghi do sau truoc de chi lop gan nhat duoc hoa mau (nhieu lop la chong nhau van con dung mot nua), roi hoa mau */
static void g3_ve_giua(void) {
    int co = g3_dong_giua && g3_dong_giua(0); for (int i = 0; i < g3_nl[0]; i++) co |= g3_ln[0][i].mh >= G3_GIUA; if (!co) return;
    for (int p = 2; p < 3 + g3_sat; p++) for (int l = 0; l < 2; l++) { if (l) { glColorMask(1, 1, 1, 1); glDepthFunc(GL_LEQUAL); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); } else { glColorMask(0, 0, 0, 0); glDepthFunc(GL_LESS); glDisable(GL_BLEND); } g3_ve_ban(0, p); if (p == 2 && g3_dong_giua) g3_dong_giua(1); } glDisable(GL_BLEND); glDepthFunc(GL_LESS);
}
/* khung thong so chung cua moi chuong trinh: 1 bo dem, 2 ban cach nhau G3_KHB byte - 0: canh + bong gan, 1: luot dung bong xa (gio dung yen cho bong khoi lech). Dua len 1 LAN dau khung (g3_ve), moi luot chi doi cho gan: khong ghi bo dem luc khung ve dang do dang */
typedef struct { float VP[16], S0[16], S1[16], C[4], N[4], mN[4], mT[4], mD[4], mS[4], P[4], Q[4], Tn[4], Td[4]; } g3kh;
#define G3_KHB 512          /* boi so cua moi GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT (256 la lon nhat) */
static void g3_kh(g3kh *K_, int k, const float *S1) {
    memcpy(K_->VP, G.VP, 64); memcpy(K_->S0, G.S[0], 64); memcpy(K_->S1, S1, 64); memcpy(K_->C, G.C, 12); K_->C[3] = k ? 0 : G.t; memcpy(K_->N, G3_NANG, 12); K_->N[3] = G3_BR[0]; const g3so *q = &g3_so[c3_sanh]; memcpy(K_->mN, q->mN, 12); K_->mN[3] = 1; memcpy(K_->mT, q->mT, 12); K_->mT[3] = 0; memcpy(K_->mD, q->mD, 12); K_->mD[3] = 0; memcpy(K_->mS, q->suong, 12); K_->mS[3] = 1 / q->suong[3]; K_->P[0] = (float)G.W; K_->P[1] = (float)G.H; K_->P[2] = k ? 0 : G.gio > 0 ? G.gio : 1; K_->P[3] = G.phoi > 0 ? G.phoi : q->phoi[0]; memcpy(K_->Q, G.Q, 12); K_->Q[3] = G3_XA * .96f; K_->Tn[0] = G.lech; K_->Tn[1] = exp2f(G.lech); K_->Tn[2] = G.nhe || G.tam <= 0 ? 1000 : 1 / G.tam; K_->Tn[3] = g3_vong; K_->Td[0] = g3_td.cx; K_->Td[1] = g3_td.cz; K_->Td[2] = 1 / G3_TDM; K_->Td[3] = g3_td.fb ? 1 : 0;
}
static void g3_kh_len(const float *S1) { float b[(G3_KHB + sizeof(g3kh)) / 4] = {0}; g3_kh((g3kh *)(void *)b, 0, S1); g3_kh((g3kh *)(void *)(b + G3_KHB / 4), 1, S1); glBindBuffer(GL_UNIFORM_BUFFER, G.ubo); glBufferData(GL_UNIFORM_BUFFER, sizeof b, b, GL_STREAM_DRAW); }
static void g3_kh_gan(int k) { glBindBufferRange(GL_UNIFORM_BUFFER, 0, G.ubo, k * G3_KHB, sizeof(g3kh)); }
static void g3_ubo(int k) { g3_kh_len(G.S[1]); g3_kh_gan(k); }          /* cong cu cc/: ve roi 1 luot */
/* ve 1 khung vao khung GL dich (0 = mat man) */
static int g3_bong_thua = 1;          /* bong gan dung lai moi may khung 1 lan */
static void g3_ve(GLuint dich) {
    if (!G.nap) return; memset(G.dem, 0, sizeof G.dem); g3_khung_so++; g3_rai_co(); static unsigned dk; int moi = !G.bongCo || g3_bong_thua < 2 || ++dk % (unsigned)g3_bong_thua == 0; if (moi) { g3_mt_gan(); G.bongCo = 1; } g3_gom_bong = moi;
    /* bong xa (cay, nha dung yen): dung dan vao tam du, xong moi doi ; di xa 9 m thi dung tam moi */
    { static float cu[3]; if (memcmp(cu, G3_NANG, 12)) { memcpy(cu, G3_NANG, 12); G.xaNen = 0; G.xaT = -1; } }          /* sanh va tran khac huong nang: dung lai bong xa */
    int dau = 0; if (G.xaT < 0 && (!G.xaNen || hypotf(G.Q[0] - G.xaSc[0], G.Q[2] - G.xaSc[2]) > 9)) { G.xaT = G.xaNen == 1 ? 2 : 1; G.xaBuoc = 0; memcpy(G.xaC, G.Q, 12); g3_mt_nang(G.xaS, G.xaC, G3_XA, 150); G.sr[1] = G3_XA; dau = 1; }
    for (int lap = 0; lap < (G.xaNen ? 1 : G3_XB); lap++) { g3_gom(); if (!lap) { if (!G.nhe) g3_td_dung(); g3_kh_len(G.xaT > 0 && (!G.xaNen || G.xaBuoc + 1 >= G3_XB) ? G.xaS : G.S[1]); }          /* thong so cua ca khung: xong truoc moi luot ve ; bong xa sap xong trong khung nay thi canh dung luon ma tran moi */
        for (int k = 0; k < 2; k++) { if (k && G.xaT < 0 || !k && (lap || !moi)) continue; glBindFramebuffer(GL_FRAMEBUFFER, G.bongFB[k ? G.xaT : 0]); glViewport(0, 0, g3_bm, g3_bm); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(1); glDisable(GL_BLEND); glCullFace(GL_BACK); glFrontFace(GL_CCW); if (!k || dau) glClear(GL_DEPTH_BUFFER_BIT); if (k) dau = 0; glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.6f, 3); glUseProgram(g3_ct[CT_BONG].id); g3_kh_gan(k); glUniformMatrix4fv(g3_ct[CT_BONG].u[0], 1, 0, k ? G.xaS : G.S[0]); g3_ve_ban(k + 1, 1); if (!k && g3_bong_dong) g3_bong_dong(0); glDisable(GL_POLYGON_OFFSET_FILL); }
        if (G.xaT > 0 && ++G.xaBuoc >= G3_XB) { G.xaNen = G.xaT; G.xaT = -1; memcpy(G.S[1], G.xaS, 64); memcpy(G.xaSc, G.xaC, 12); } }
    g3_kh_gan(0); glBindFramebuffer(GL_FRAMEBUFFER, dich); glViewport(0, 0, G.W, G.H); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(1); glDisable(GL_BLEND); glCullFace(GL_BACK); glFrontFace(GL_CCW); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); g3_gan(0, GL_TEXTURE_2D, G.bongT[0]); g3_gan(1, GL_TEXTURE_2D, G.bongT[G.xaNen]); g3_gan(2, GL_TEXTURE_2D, g3_tx[7].id);
#ifdef G3_TT
    if (g3_bien) { if (g3_bien & 1) g3_ve_dat(); if (g3_ve_dong) g3_ve_dong(); g3_ve_ban(0, 1); if (!(g3_bien & 2)) g3_ve_co(); if (!(g3_bien & 1)) { if (g3_bien & 4) glDepthFunc(GL_ALWAYS); g3_ve_dat(); glDepthFunc(GL_LESS); } g3_ve_troi(); g3_ve_nuoc(); if (g3_ve_trong_) g3_ve_trong_(); } else
#endif
    {
    if (g3_ve_dong) g3_ve_dong(); g3_ve_ban(0, 1); g3_ve_co(); g3_ve_dat(); g3_ve_troi(); g3_ve_nuoc(); if (g3_ve_trong_) g3_ve_trong_(); g3_ve_giua();
    }
}
/* thong so mac dinh cua vat lieu, tam nhin */
static void g3_mac_dinh(void) {
    G.caoco = .36f; G.tam = 9;
    static const float XA[34] = {900, 900, 900, 900, 900, 600, 150, 110, 300, 700, 900, 900, 600, 900, 700, 600, 150, 130, 160, 150, 320, 360, 360, 600, 900, 110, 900, 600, 300, 260, 340, 300, 320, 80};
    for (int i = 0; i < 64; i++) { g3_xam[i] = i < 34 ? XA[i] : 300; g3_m1[i] = i < 6 ? 42 : i == 6 ? 26 : 70; g3_m2[i] = 1e9f; }
    { static const float M2[10] = {92, 92, 118, 88, 105, 80, 1e9f, 1e9f, 105, 150}; memcpy(g3_m2, M2, sizeof M2); }          /* cay, da xa: mo hinh rat gon */
    for (int i = 0; i < G3_NTX; i++) { g3_vl[i][0] = .10f; g3_vl[i][1] = 12; g3_vl[i][2] = .8f; g3_vl[i][3] = 0; } g3_vl[26][0] = .55f; g3_vl[26][1] = 38; g3_vl[34][0] = .16f; g3_vl[34][1] = 22; for (int i = 16; i <= 24; i += 2) g3_vl[i][2] = .55f;
    static const float TB[5][4] = {{.0889f, .1053f, .0221f, 0}, {.0891f, .0529f, .0178f, 0}, {.1945f, .1266f, .0665f, 0}, {.5585f, .4104f, .219f, 0}, {.1702f, .1493f, .1208f, 0}}; memcpy(g3_tbm, TB, sizeof TB);
}
