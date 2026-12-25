/* ct3d.c - may ve 3D cua "Chien Truong Boss" (ban 72). Gop vao cuoi gfx.c nhu hd3d.c, khong them tep build.
 *
 * Ve bang CPU (khong OpenGL / Metal): giong nhau tren moi may, thu duoc tren Linux. Chia man hinh thanh o, nhieu luong cung ve:
 *   1) gom vat nhin thay -> 2) luong phu bien doi dinh, chieu sang, cat mat gan, xep tam giac vao o -> 3) moi luong ve tung o.
 * Bong nang that (ban do bong 1024 x 1024 quanh nguoi choi), dat = anh nen 2048 + hoa tiet can canh, co / cay lay theo gio, nuoc, troi, suong xa.
 * Toa do: x dong, y len, z bac, met. Goi "CT01": goi.py. Lenh tu Java: xem ct3_lenh().
 */
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
static void *c3_cap16(size_t n) { void *p = 0; return posix_memalign(&p, 16, n) ? 0 : p; }       /* aligned_alloc chi co tu Android 9 */
#if defined(__SSE2__)
#include <emmintrin.h>
#elif defined(__ARM_NEON)
#include <arm_neon.h>
#endif

#define C3_INL static inline __attribute__((always_inline))
typedef uint16_t c3u8 __attribute__((vector_size(16)));
typedef int16_t c3i8 __attribute__((vector_size(16)));
typedef float c3f4 __attribute__((vector_size(16)));
typedef int32_t c3i4 __attribute__((vector_size(16)));

/* 2 diem anh -> 8 lan 16 bit (B G R A | B G R A) */
C3_INL c3i8 c3_mo(uint32_t a, uint32_t b) {
#if defined(__SSE2__)
    return (c3i8)_mm_unpacklo_epi8(_mm_set_epi32(0, 0, (int)b, (int)a), _mm_setzero_si128());
#elif defined(__ARM_NEON)
    uint32x2_t v = vset_lane_u32(b, vdup_n_u32(a), 1);
    return (c3i8)vmovl_u8(vreinterpret_u8_u32(v));
#else
    c3i8 r = {a & 255, a >> 8 & 255, a >> 16 & 255, a >> 24, b & 255, b >> 8 & 255, b >> 16 & 255, b >> 24};
    return r;
#endif
}
/* 4 lan thap -> 1 diem anh, kep 0..255 */
C3_INL uint32_t c3_dong(c3i8 v) {
#if defined(__SSE2__)
    return (uint32_t)_mm_cvtsi128_si32(_mm_packus_epi16((__m128i)v, (__m128i)v));
#elif defined(__ARM_NEON)
    return vget_lane_u32(vreinterpret_u32_u8(vqmovun_s16((int16x8_t)v)), 0);
#else
    uint32_t r = 0;
    for (int i = 0; i < 4; i++) { int x = v[i]; x = x < 0 ? 0 : x > 255 ? 255 : x; r |= (uint32_t)x << (8 * i); }
    return r;
#endif
}
C3_INL c3i8 c3_kep(c3i8 v) {
#if defined(__SSE2__)
    return (c3i8)_mm_min_epi16((__m128i)v, _mm_set1_epi16(255));
#elif defined(__ARM_NEON)
    return (c3i8)vminq_s16((int16x8_t)v, vdupq_n_s16(255));
#else
    for (int i = 0; i < 8; i++) if (v[i] > 255) v[i] = 255;
    return v;
#endif
}
C3_INL c3i8 c3_cao4(c3i8 v) {
#if defined(__SSE2__)
    return (c3i8)_mm_unpackhi_epi64((__m128i)v, (__m128i)v);
#elif defined(__ARM_NEON)
    return (c3i8)vcombine_s16(vget_high_s16((int16x8_t)v), vget_high_s16((int16x8_t)v));
#else
    c3i8 r = {v[4], v[5], v[6], v[7], v[4], v[5], v[6], v[7]};
    return r;
#endif
}
C3_INL c3i8 c3_deu(int x) { int16_t s = (int16_t)x; c3i8 r = {s, s, s, s, s, s, s, s}; return r; }
C3_INL c3i8 c3_f4i(c3f4 a) { /* 4 float -> 4 lan 16 bit thap */
#if defined(__SSE2__)
    __m128i i = _mm_cvttps_epi32((__m128)a);
    return (c3i8)_mm_packs_epi32(i, i);
#elif defined(__ARM_NEON)
    int16x4_t s = vqmovn_s32(vcvtq_s32_f32((float32x4_t)a));
    return (c3i8)vcombine_s16(s, s);
#else
    c3i8 r = {(int16_t)a[0], (int16_t)a[1], (int16_t)a[2], (int16_t)a[3], 0, 0, 0, 0};
    return r;
#endif
}

/* ------------------------------------------------------------------ hoa tiet */
#define C3_NTEX 192
typedef struct c3tex {
    int lw, lh, nm, thung;        /* log2 rong / cao, so muc, 1 = co lo (cat theo alpha) */
    uint32_t *m[13];
} c3tex;
static c3tex c3_tex[C3_NTEX];

static void c3_tex_muc(c3tex *t) {
    for (int k = 1; k < t->nm; k++) {
        int w = 1 << (t->lw - k > 0 ? t->lw - k : 0), h = 1 << (t->lh - k > 0 ? t->lh - k : 0), W = 1 << (t->lw - k + 1 > 0 ? t->lw - k + 1 : 0), H = 1 << (t->lh - k + 1 > 0 ? t->lh - k + 1 : 0);
        uint32_t *s = t->m[k - 1], *d = t->m[k] = (uint32_t *)malloc((size_t)w * h * 4);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int x1 = (x * 2 + 1) % W, y1 = (y * 2 + 1) % H, x0 = x * 2 % W, y0 = y * 2 % H;
            uint32_t p[4] = {s[y0 * W + x0], s[y0 * W + x1], s[y1 * W + x0], s[y1 * W + x1]};
            int a = 0, r = 0, g = 0, b = 0;
            for (int i = 0; i < 4; i++) { int q = t->thung ? (int)(p[i] >> 24) + 1 : 256; a += p[i] >> 24; r += (p[i] >> 16 & 255) * q; g += (p[i] >> 8 & 255) * q; b += (p[i] & 255) * q; }
            int q = t->thung ? a + 4 : 1024;
            a = t->thung ? a * 285 / 1024 : 255;              /* giu do day la o xa */
            d[y * w + x] = (uint32_t)(a > 255 ? 255 : a) << 24 | (uint32_t)(r / q) << 16 | (uint32_t)(g / q) << 8 | (uint32_t)(b / q);
        }
    }
}
static int c3_lg(int v) { int k = 0; while ((1 << k) < v) k++; return k; }
/* px: 0xAARRGGBB, giu luon con tro */
static void c3_tex_dat(int id, uint32_t *px, int w, int h, int thung) {
    if (id < 0 || id >= C3_NTEX) { free(px); return; }
    c3tex *t = &c3_tex[id];
    for (int k = 0; k < 13; k++) { free(t->m[k]); t->m[k] = 0; }
    t->lw = c3_lg(w); t->lh = c3_lg(h); t->nm = (t->lw > t->lh ? t->lw : t->lh) + 1; t->thung = thung; t->m[0] = px;
    if (t->nm > 13) t->nm = 13;
    c3_tex_muc(t);
}

/* ------------------------------------------------------------------ mo hinh dung yen */
typedef struct { int16_t p[3], uv[2]; uint8_t c[3]; int8_t n[3]; } c3dinh;
typedef struct { uint16_t tex, hai; uint32_t dau, so; } c3nhom;
typedef struct { int nv, nt, nh; float r, y0, y1; const c3dinh *v; c3nhom *h; const uint16_t *t; } c3mh;
#define C3_NMH 64
static c3mh c3_mh[C3_NMH];
static uint8_t *c3_goi_canh;

/* ------------------------------------------------------------------ dao */
#define C3_S 640.0f
#define C3_N 257
static float c3_h[C3_N * C3_N];
static const uint8_t *c3_W;          /* 4 trong so moi dinh: co, cat, dat, da */
static const uint8_t *c3_co;         /* 512 x 512: do day co */
static uint8_t *c3_bong;             /* 1024 x 1024: bong cay, nha in san tren dat (xa) */
static c3tex c3_nen;                 /* 2048 x 2048 */
typedef struct { uint8_t loai, g, s, p; uint16_t x, z; } c3vat;
static c3vat *c3_vat;
static int c3_nvat;
static float *c3_vaty;
#define C3_OV 40                     /* luoi o 16 m chua vat */
static int c3_o0[C3_OV * C3_OV + 1], *c3_ov;

float c3_cao(float x, float z) {
    float fx = x * .4f, fz = z * .4f;
    if (fx < 0) fx = 0; if (fz < 0) fz = 0; if (fx > C3_N - 1.001f) fx = C3_N - 1.001f; if (fz > C3_N - 1.001f) fz = C3_N - 1.001f;
    int i = (int)fx, j = (int)fz; float a = fx - i, b = fz - j; const float *p = c3_h + j * C3_N + i;
    return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[C3_N] * (1 - a) + p[C3_N + 1] * a) * b;
}

/* ------------------------------------------------------------------ luong phu */
#define C3_NL 4
static struct { pthread_mutex_t mu; pthread_cond_t co, xong; void (*viec)(int, int); int n, chay, dot; volatile int ke; int nl; int mo; } c3_ho = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, PTHREAD_COND_INITIALIZER, 0, 0, 0, 0, 0, 0, 0};
static void c3_an(int l) { for (;;) { int i = __atomic_fetch_add(&c3_ho.ke, 1, __ATOMIC_RELAXED); if (i >= c3_ho.n) return; c3_ho.viec(l, i); } }
static void *c3_luong(void *a) {
    int l = (int)(intptr_t)a, d = 0;
    pthread_mutex_lock(&c3_ho.mu);
    for (;;) {
        while (c3_ho.dot == d) pthread_cond_wait(&c3_ho.co, &c3_ho.mu);
        d = c3_ho.dot; pthread_mutex_unlock(&c3_ho.mu); c3_an(l); pthread_mutex_lock(&c3_ho.mu);
        if (--c3_ho.chay == 0) pthread_cond_signal(&c3_ho.xong);
    }
    return 0;
}
int c3_so_luong;                     /* 0 = tu chon */
static void c3_mo_luong(void) {
    if (c3_ho.mo) return;
    long n = c3_so_luong > 0 ? c3_so_luong : sysconf(_SC_NPROCESSORS_ONLN);
    if (c3_so_luong <= 0 && n > 5) n = 4;            /* may 8 nhan: 4 luong la du, nhan yeu khong giup gi */
    n = n < 1 ? 1 : n > C3_NL ? C3_NL : n; c3_ho.nl = 1; c3_ho.mo = 1;
    for (int i = 1; i < n; i++) { pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED); if (pthread_create(&t, &at, c3_luong, (void *)(intptr_t)i) == 0) c3_ho.nl++; pthread_attr_destroy(&at); }
}
static void c3_chay(void (*f)(int, int), int n) {
    if (n <= 0) return;
    pthread_mutex_lock(&c3_ho.mu); c3_ho.viec = f; c3_ho.n = n; c3_ho.ke = 0; c3_ho.chay = c3_ho.nl - 1; c3_ho.dot++; pthread_cond_broadcast(&c3_ho.co); pthread_mutex_unlock(&c3_ho.mu);
    c3_an(0);
    pthread_mutex_lock(&c3_ho.mu); while (c3_ho.chay > 0) pthread_cond_wait(&c3_ho.xong, &c3_ho.mu); pthread_mutex_unlock(&c3_ho.mu);
}

/* ------------------------------------------------------------------ khung dang ve */
/* a = sang trong bong (B G R, 1.0 = 8192), f = suong (0..124) * 64, n = sang ngoai nang (B G R) ; rieng dat: n = {ty le chat 2 * 64, do dam chi tiet * 64, -} ; u v s t d da nhan w */
typedef struct { float x, y, z, w, u, v, s, t, a[3], f, n[3], d; } c3v;
enum { V_DAC, V_LO, V_DAT, V_NUOC, V_CONG, V_TRON };
typedef struct { uint32_t a, b, c; uint8_t kieu, tex, tex2, bong; } c3tam;
typedef struct c3khoi { int n; struct c3khoi *ke; uint32_t t[61]; } c3khoi;
#define C3_NO 96
#define C3_NB 16                     /* bang cua ban do bong */
typedef struct {
    c3v *v; c3tam *t; int nv, nt, mv, mt; c3khoi *kh; int nkh, mkh; c3khoi *dau[C3_NO][3], *cuoi[C3_NO][3];
    float *bv; int nbv, mbv; c3khoi *bdau[C3_NB], *bcuoi[C3_NB];                 /* tam giac do bong: 3 dinh (x y d u v) + tex */
} c3kho;
static c3kho c3_kho[C3_NL];
#define C3_BN 1024
#define C3_BM 96.0f                  /* met ban do bong phu */
static struct {
    int W, H, ox, oy; uint32_t *px; float *zb; size_t cap; uint16_t *anh;
    float cx, cy, F, C[3], R[3], U[3], D[3], yaw, pitch, t, tam[3];
    float sa[3], sb[3], sc[3], sk, sm[3]; int coBong, bongMoi; uint16_t *bd, *bdT;
    float mu[260]; uint32_t mauSuongP; c3i8 mauSuong; float xa; int muc;
    float nuocX, nuocZ;
    float xaNg;                     /* may nhin toi nguoi choi (m), 0 = khong co */
} K;
static const float C3_NANG[3] = {-.6113f, .743f, -.272f};
#define C3_GAN .14f
/* moi truong (B G R): troi hat xuong, dat hat len, nang */
static float c3_mt_tren[3] = {.74f, .66f, .58f}, c3_mt_duoi[3] = {.27f, .31f, .33f}, c3_mau_nang[3] = {.66f, .82f, .92f};

static c3khoi *c3_khoi(c3kho *q) { if (q->nkh >= q->mkh) return 0; c3khoi *k = q->kh + q->nkh++; k->n = 0; k->ke = 0; return k; }
C3_INL void c3_bo_o(c3kho *q, c3khoi **d, c3khoi **c, uint32_t t) {
    c3khoi *k = *c;
    if (!k || k->n >= 61) { c3khoi *m = c3_khoi(q); if (!m) return; if (k) k->ke = m; else *d = m; *c = k = m; }
    k->t[k->n++] = t;
}
static void c3_tam(c3kho *q, uint32_t a, uint32_t b, uint32_t c, int kieu, int tex, int tex2, int bong, int hai) {
    const c3v *A = q->v + a, *B = q->v + b, *C = q->v + c;
    float s = (B->x - A->x) * (C->y - A->y) - (C->x - A->x) * (B->y - A->y);
    if (hai ? s == 0 : s >= 0) return;
    float x0 = A->x < B->x ? A->x : B->x, x1 = A->x > B->x ? A->x : B->x, y0 = A->y < B->y ? A->y : B->y, y1 = A->y > B->y ? A->y : B->y;
    if (C->x < x0) x0 = C->x; if (C->x > x1) x1 = C->x; if (C->y < y0) y0 = C->y; if (C->y > y1) y1 = C->y;
    if (x1 <= .5f || y1 <= .5f || x0 >= K.W - .5f || y0 >= K.H - .5f) return;
    if (y1 - y0 < 1 && floorf(y0 + .5f) == floorf(y1 + .5f)) return;                          /* khong phu tam diem anh nao */
    if (x1 - x0 < 1 && floorf(x0 + .5f) == floorf(x1 + .5f)) return;
    if (q->nt >= q->mt) return;
    c3tam *t = q->t + q->nt; t->a = a; t->b = b; t->c = c; t->kieu = (uint8_t)kieu; t->tex = (uint8_t)tex; t->tex2 = (uint8_t)tex2; t->bong = (uint8_t)bong;
    int i0 = x0 <= 0 ? 0 : (int)x0 * K.ox / K.W, i1 = x1 >= K.W ? K.ox - 1 : (int)x1 * K.ox / K.W, j0 = y0 <= 0 ? 0 : (int)y0 * K.oy / K.H, j1 = y1 >= K.H ? K.oy - 1 : (int)y1 * K.oy / K.H, l = kieu == V_NUOC ? 1 : kieu > V_NUOC ? 2 : 0;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) c3_bo_o(q, &q->dau[j * K.ox + i][l], &q->cuoi[j * K.ox + i][l], (uint32_t)q->nt);
    q->nt++;
}
C3_INL void c3_chieu(c3v *v) { float w = 1.0f / v->z; v->x = K.cx + v->x * K.F * w; v->y = K.cy - v->y * K.F * w; v->w = w; v->u *= w; v->v *= w; v->s *= w; v->t *= w; v->d *= w; }
C3_INL void c3_nhin(c3v *v, float X, float Y, float Z) { X -= K.C[0]; Y -= K.C[1]; Z -= K.C[2]; v->x = X * K.R[0] + Y * K.R[1] + Z * K.R[2]; v->y = X * K.U[0] + Y * K.U[1] + Z * K.U[2]; v->z = X * K.D[0] + Y * K.D[1] + Z * K.D[2]; }
C3_INL void c3_toaBong(c3v *v, float X, float Y, float Z) { X -= K.sm[0]; Y -= K.sm[1]; Z -= K.sm[2]; v->s = (X * K.sa[0] + Y * K.sa[1] + Z * K.sa[2]) * K.sk + C3_BN * .5f; v->t = (X * K.sb[0] + Y * K.sb[1] + Z * K.sb[2]) * K.sk + C3_BN * .5f; v->d = (X * C3_NANG[0] + Y * C3_NANG[1] + Z * C3_NANG[2]) * 250.0f + 32768.0f; }
C3_INL float c3_mu(float z) { z *= .4f; if (z < 0) z = 0; if (z > 255) z = 255; int i = (int)z; return K.mu[i] + (K.mu[i + 1] - K.mu[i]) * (z - i); }
static uint32_t c3_noi(c3kho *q, uint32_t a, uint32_t b) {        /* diem tren canh a (sau mat) - b (truoc mat) nam dung mat gan */
    c3v *o = q->v + q->nv; const c3v *A = q->v + a, *B = q->v + b; float k = (C3_GAN - A->z) / (B->z - A->z);
    const float *pa = &A->x, *pb = &B->x; float *po = &o->x; for (int i = 0; i < 16; i++) po[i] = pa[i] + (pb[i] - pa[i]) * k; o->z = C3_GAN; c3_chieu(o); return (uint32_t)q->nv++;
}
/* luoi: dinh q->v[g..] da chieu ; sau[i] = 1 la dinh nam sau mat, sao[] = dinh truoc khi chieu */
#define C3_MAXV 8192
typedef struct { uint8_t sau[C3_MAXV]; c3v sao[C3_MAXV]; int co; } c3nhap;
static c3nhap c3_nh[C3_NL];
static void c3_chieu_luoi(c3kho *q, int g, int n, c3nhap *h) {
    int co = 0; for (int i = 0; i < n; i++) if (q->v[g + i].z < C3_GAN) { co = 1; break; }
    h->co = co;
    if (!co) { for (int i = 0; i < n; i++) c3_chieu(q->v + g + i); return; }
    memcpy(h->sao, q->v + g, (size_t)n * sizeof(c3v));
    for (int i = 0; i < n; i++) { c3v *v = q->v + g + i; if (v->z < C3_GAN) h->sau[i] = 1; else { h->sau[i] = 0; c3_chieu(v); } }
}
C3_INL void c3_tg(c3kho *q, c3nhap *h, int g, int a, int b, int c, int kieu, int tex, int tex2, int bong, int hai) {
    int k = h->co ? h->sau[a] | h->sau[b] << 1 | h->sau[c] << 2 : 0;
    if (!k) { c3_tam(q, (uint32_t)(g + a), (uint32_t)(g + b), (uint32_t)(g + c), kieu, tex, tex2, bong, hai); return; }
    if (k == 7 || q->nv + 8 > q->mv) return;
    uint32_t o[3], r[4]; int m = 0, id[3] = {a, b, c}; c3v *V = q->v; for (int j = 0; j < 3; j++) { V[q->nv] = h->sao[id[j]]; o[j] = (uint32_t)q->nv++; }
    for (int j = 0; j < 3; j++) { uint32_t p = o[j], e = o[(j + 1) % 3]; int sp = V[p].z < C3_GAN, se = V[e].z < C3_GAN; if (!sp) r[m++] = p; if (sp != se) r[m++] = sp ? c3_noi(q, p, e) : c3_noi(q, e, p); }
    for (int j = 0; j < 3; j++) if (V[o[j]].z >= C3_GAN) c3_chieu(&V[o[j]]);
    for (int j = 2; j < m; j++) c3_tam(q, r[0], r[j - 1], r[j], kieu, tex, tex2, bong, hai);
}
/* hinh cau (x y z r) co nam trong khung nhin ? */
static int c3_thay(float x, float y, float z, float r) {
    x -= K.C[0]; y -= K.C[1]; z -= K.C[2]; float Z = x * K.D[0] + y * K.D[1] + z * K.D[2]; if (Z < -r) return 0;
    float X = fabsf(x * K.R[0] + y * K.R[1] + z * K.R[2]), Y = x * K.U[0] + y * K.U[1] + z * K.U[2], a = K.cx / K.F, bt = K.cy / K.F, bd = (K.H - K.cy) / K.F;
    return X <= Z * a + r * sqrtf(1 + a * a) && Y <= Z * bt + r * sqrtf(1 + bt * bt) && -Y <= Z * bd + r * sqrtf(1 + bd * bd);
}

/* ------------------------------------------------------------------ to tam giac */
typedef struct { const uint32_t *p; int mw, mh, lw; int32_t U, V, dU, dV; } c3lay;
C3_INL c3i8 c3_mau(const c3lay *m, int32_t U, int32_t V) {      /* lay mau song tuyen: 4 lan thap = B G R A 0..255 */
    int x0 = (U >> 16) & m->mw, y0 = (V >> 16) & m->mh, x1 = (x0 + 1) & m->mw, y1 = (y0 + 1) & m->mh; const uint32_t *a = m->p + ((size_t)y0 << m->lw), *b = m->p + ((size_t)y1 << m->lw);
    uint16_t fx = (uint16_t)((U >> 8) & 255), fy = (uint16_t)((V >> 8) & 255), ix = 256 - fx, iy = 256 - fy;
    c3u8 r0 = (c3u8)c3_mo(a[x0], a[x1]), r1 = (c3u8)c3_mo(b[x0], b[x1]);
    c3u8 v = (r0 * (c3u8)c3_deu(iy) + r1 * (c3u8)c3_deu(fy)) >> 8, w = {ix, ix, ix, ix, fx, fx, fx, fx}; v *= w;
    return (c3i8)((v + (c3u8)c3_cao4((c3i8)v)) >> 8);
}
C3_INL void c3_dat_lay(c3lay *m, const c3tex *t, int muc, float u0, float v0, float du, float dv) {   /* u v = vong lap ; du dv = buoc 1 diem anh */
    if (muc < 0) muc = 0; if (muc >= t->nm) muc = t->nm - 1;
    int lw = t->lw - muc, lh = t->lh - muc; lw = lw < 0 ? 0 : lw; lh = lh < 0 ? 0 : lh;
    float kw = (float)(1 << lw) * 65536.0f, kh = (float)(1 << lh) * 65536.0f;
    u0 -= floorf(u0); v0 -= floorf(v0);
    m->p = t->m[muc]; m->lw = lw; m->mw = (1 << lw) - 1; m->mh = (1 << lh) - 1; m->U = (int32_t)(u0 * kw) - 32768; m->V = (int32_t)(v0 * kh) - 32768; m->dU = (int32_t)(du * kw); m->dV = (int32_t)(dv * kh);
}
C3_INL int c3_muc(float j) { union { float f; int32_t i; } q; q.f = j; int e = ((q.i >> 23) & 255) - 127; return e <= 1 ? 0 : e >> 1; }  /* .5 log2, lam tron xuong: net hon */
/* nang chieu toi duoc: 0..128 (loc 2 x 2) */
C3_INL int c3_bongdo(int32_t S, int32_t T, int d) {
    int x = S >> 16, y = T >> 16; if ((unsigned)x >= C3_BN - 1 || (unsigned)y >= C3_BN - 1) return 128;
    const uint16_t *p = K.bd + (size_t)y * C3_BN + x; int a = d >= p[0], b = d >= p[1], c = d >= p[C3_BN], e = d >= p[C3_BN + 1];
    int s = a + b + c + e; if (s == 4) return 128; if (s == 0) return 0;
    int fx = (S >> 9) & 127, fy = (T >> 9) & 127, u = a * (128 - fx) + b * fx, v = c * (128 - fx) + e * fx; return (u * (128 - fy) + v * fy) >> 7;
}
C3_INL c3i8 c3_f8i(c3f4 a, c3f4 b) {
#if defined(__SSE2__)
    return (c3i8)_mm_packs_epi32(_mm_cvttps_epi32((__m128)a), _mm_cvttps_epi32((__m128)b));
#elif defined(__ARM_NEON)
    return (c3i8)vcombine_s16(vqmovn_s32(vcvtq_s32_f32((float32x4_t)a)), vqmovn_s32(vcvtq_s32_f32((float32x4_t)b)));
#else
    c3i8 r = {(int16_t)a[0], (int16_t)a[1], (int16_t)a[2], (int16_t)a[3], (int16_t)b[0], (int16_t)b[1], (int16_t)b[2], (int16_t)b[3]}; return r;
#endif
}
C3_INL int c3_qua(const float *z, float w, float dw) {           /* 8 diem: bit i = 1 neu w + i dw gan hon z[i] */
    c3f4 A = {w, w + dw, w + 2 * dw, w + 3 * dw}, q, e; float d4 = 4 * dw; c3f4 B = {A[0] + d4, A[1] + d4, A[2] + d4, A[3] + d4}; memcpy(&q, z, 16); memcpy(&e, z + 4, 16);
#if defined(__SSE2__)
    return _mm_movemask_ps(_mm_cmpgt_ps((__m128)A, (__m128)q)) | _mm_movemask_ps(_mm_cmpgt_ps((__m128)B, (__m128)e)) << 4;
#elif defined(__ARM_NEON)
    uint16x8_t m = vcombine_u16(vmovn_u32(vcgtq_f32((float32x4_t)A, (float32x4_t)q)), vmovn_u32(vcgtq_f32((float32x4_t)B, (float32x4_t)e)));
    static const uint16_t bit[8] = {1, 2, 4, 8, 16, 32, 64, 128}; m = vandq_u16(m, vld1q_u16(bit));
    uint16x4_t s = vadd_u16(vget_low_u16(m), vget_high_u16(m)); s = vpadd_u16(s, s); s = vpadd_u16(s, s); return vget_lane_u16(s, 0);
#else
    int r = 0; for (int i = 0; i < 4; i++) r |= (A[i] > q[i]) << i | (B[i] > e[i]) << (i + 4); return r;
#endif
}
#define c3_nap4(p) (*(const c3f4 *)(const void *)(p))

C3_INL int c3_tran(float v) { int i = (int)v; return i + (v > (float)i); }        /* lam tron len, nhanh */
C3_INL void c3_to(const c3tam *T, const c3v *V, int X0, int Y0, int X1, int Y1, const int kieu, const int bong, const int hai) {
    const c3v *a = V + T->a, *b = V + T->b, *c = V + T->c, *g;
    if (b->y < a->y) { g = a; a = b; b = g; } if (c->y < a->y) { g = a; a = c; c = g; } if (c->y < b->y) { g = b; b = c; c = g; }
    float ya = a->y < -9e8f ? -9e8f : a->y, yc_ = c->y > 9e8f ? 9e8f : c->y; int y0 = c3_tran(ya - .5f), y1 = c3_tran(yc_ - .5f), ym = c3_tran((b->y < -9e8f ? -9e8f : b->y > 9e8f ? 9e8f : b->y) - .5f);
    if (y0 < Y0) y0 = Y0; if (y1 > Y1) y1 = Y1; if (y0 >= y1) return;
    float mD = (c->x - a->x) / (c->y - a->y), mT = b->y > a->y ? (b->x - a->x) / (b->y - a->y) : 0, mB = c->y > b->y ? (c->x - b->x) / (c->y - b->y) : 0;
    float e1x = b->x - a->x, e1y = b->y - a->y, e2x = c->x - a->x, e2y = c->y - a->y, det = e1x * e2y - e2x * e1y; if (fabsf(det) < 1e-7f) return;
    int trai = det > 0;                               /* canh dai (a-c) nam ben trai */
    float id = 1 / det, k1 = e2y * id, k2 = -e1y * id, l1 = -e2x * id, l2 = e1x * id;
    const c3tex *tx = kieu == V_DAT ? &c3_nen : &c3_tex[T->tex], *ta = &c3_tex[T->tex], *tb = &c3_tex[T->tex2];
    c3f4 q1 = c3_nap4(&a->u), q2 = c3_nap4(a->a), q3 = c3_nap4(a->n), b1 = c3_nap4(&b->u) - q1, b2 = c3_nap4(b->a) - q2, b3 = c3_nap4(b->n) - q3, c1 = c3_nap4(&c->u) - q1, c2 = c3_nap4(c->a) - q2, c3 = c3_nap4(c->n) - q3;
    c3f4 xx1 = b1 * k1 + c1 * k2, yy1 = b1 * l1 + c1 * l2, xx2 = b2 * k1 + c2 * k2, yy2 = b2 * l1 + c2 * l2, xx3 = b3 * k1 + c3 * k2, yy3 = b3 * l1 + c3 * l2;
    float wa = a->w, wb = b->w - wa, wc = c->w - wa, wx = wb * k1 + wc * k2, wy = wb * l1 + wc * l2;
    /* dien tich hoa tiet tren 1 diem anh = J z^3 -> muc mip */
    float J = fabsf(xx1[0] * (yy1[1] * wa - q1[1] * wy) - yy1[0] * (xx1[1] * wa - q1[1] * wx) + q1[0] * (xx1[1] * wy - yy1[1] * wx)), J1 = J * (float)(1 << (ta->lw + ta->lh)) * 40000.0f;
    J *= (float)(1 << (tx->lw + tx->lh));
    const int W = K.W; const c3i8 muSuong = K.mauSuong; c3i8 buoc = c3_f8i(xx2, xx3);
    for (int y = y0; y < y1; y++) {
        float yc = y + .5f, xL = a->x + (yc - a->y) * mD, xR = y < ym ? a->x + (yc - a->y) * mT : b->x + (yc - b->y) * mB; if (!trai) { float e = xL; xL = xR; xR = e; }
        int x = xL <= X0 ? X0 : xL >= X1 ? X1 : c3_tran(xL - .5f), xe = xR >= X1 ? X1 : xR <= X0 ? X0 : c3_tran(xR - .5f); if (x >= xe) continue;
        float dx = x + .5f - a->x, dy = yc - a->y, w = wa + dx * wx + dy * wy; c3f4 p1 = q1 + xx1 * dx + yy1 * dy, p2 = q2 + xx2 * dx + yy2 * dy, p3 = q3 + xx3 * dx + yy3 * dy;
        float *zr = K.zb + (size_t)y * W; uint32_t *pr = K.px + (size_t)y * W;
        while (x < xe) {
            int n = xe - x; if (n > 8) n = 8;
            int m = c3_qua(zr + x, w, wx) & ((1 << n) - 1);
            if (m) {
                float wd = w < 1e-5f ? 1e-5f : w, we = w + n * wx, z0 = 1 / wd, z1, nn = 1.0f / n; if (we < 1e-5f) we = 1e-5f; z1 = 1 / we;
                c3f4 g0 = p1 * z0, g1 = ((p1 + xx1 * (float)n) * z1 - g0) * nn; float zz = z0 < z1 ? z0 : z1, z3 = zz * zz * zz;
                c3lay A, B, C; c3i8 L = c3_f8i(p2, p3);
                if (kieu == V_NUOC) { int mu = c3_muc(J * z3); c3_dat_lay(&A, tx, mu, g0[0], g0[1], g1[0], g1[1]); c3_dat_lay(&B, tx, mu + 1, g0[0] * .37f + K.nuocX, g0[1] * .37f + K.nuocZ, g1[0] * .37f, g1[1] * .37f); }
                else c3_dat_lay(&A, tx, c3_muc(J * z3), g0[0], g0[1], g1[0], g1[1]);
                int kt = 0;
                if (kieu == V_DAT) { kt = L[5] >> 6; if (kt > 0) { int mu = c3_muc(J1 * z3); c3_dat_lay(&B, ta, mu, g0[0] * 200, g0[1] * 200, g1[0] * 200, g1[1] * 200); if (hai) c3_dat_lay(&C, tb, mu, g0[0] * 200, g0[1] * 200, g1[0] * 200, g1[1] * 200); } }
                int32_t S = 0, S1 = 0, Tt = 0, T1 = 0; float D = 0, D1 = 0;
                if (bong == 1) { S = (int32_t)(g0[2] * 65536.0f) - 32768; S1 = (int32_t)(g1[2] * 65536.0f); Tt = (int32_t)(g0[3] * 65536.0f) - 32768; T1 = (int32_t)(g1[3] * 65536.0f); D = p3[3] * z0; D1 = ((p3[3] + n * xx3[3]) * z1 - D) * nn; D += kieu == V_DAT ? 22.0f : 60.0f; }
                float zq = z0 * z1;
                for (int i = 0; m; i++, m >>= 1, L += buoc) {
                    if (!(m & 1)) continue;
                    int32_t U = A.U + i * A.dU, Vv = A.V + i * A.dV; c3i8 c = c3_mau(&A, U, Vv), l = L >> 6, o; uint32_t *px = pr + x + i;
                    if (kieu == V_LO && c[3] < 104) continue;
                    if (kieu <= V_DAT) {
                        int sh = 128;
                        if (bong == 1) sh = c3_bongdo(S + i * S1, Tt + i * T1, (int)(D + i * D1));
                        if (kieu == V_DAT) {
                            if (bong == 2) sh = c3_bong[(size_t)((Vv >> (17 - (int)(11 - A.lw))) & 1023) * 1024 + ((U >> (17 - (int)(11 - A.lw))) & 1023)] >> 1;
                            if (kt > 0) {
                                c3i8 d = c3_mau(&B, B.U + i * B.dU, B.V + i * B.dV); if (hai) { c3i8 e = c3_mau(&C, C.U + i * C.dU, C.V + i * C.dV); d += ((e - d) * c3_deu(l[4])) >> 7; }
                                const c3i8 mm = {128, 128, 128, 128, 128, 128, 128, 128}; d = mm + (((d - mm) * c3_deu(l[5])) >> 7); c = c3_kep((c3i8)(((c3u8)c * (c3u8)d) >> 7));
                            }
                            const c3i8 mot = {128, 128, 128, 0, 0, 0, 0, 0}; o = l + (((mot - l) * c3_deu(sh)) >> 7);
                        } else { c3i8 hi = c3_cao4(l); o = sh >= 128 ? hi : l + (((hi - l) * c3_deu(sh)) >> 7); }
                        c = c3_kep((c3i8)(((c3u8)c * (c3u8)o) >> 7)); c += ((muSuong - c) * c3_deu(l[3])) >> 7;
                        *px = c3_dong(c) | 0xFF000000u; zr[x + i] = w + i * wx;
                    } else {
                        float dz = (w + i * wx - zr[x + i]) * zq; if (zr[x + i] <= 0) dz = 99;
                        c3i8 nen = c3_mo(*px, 0);
                        if (kieu == V_NUOC) {
                            c3i8 e = c3_mau(&B, B.U + i * B.dU, B.V + i * B.dV); int sg = ((c[1] + e[1]) >> 1) - 128, al = dz >= 1.6f ? 118 : (int)(dz * 74.0f), k = l[4], bot = 0;
                            if (dz < .55f) { bot = (int)((.55f - dz) * 230.0f) + (c[1] - 150) * 2; bot = bot < 0 ? 0 : bot > 100 ? 100 : bot; if (dz < .06f) bot = bot * (int)(dz * 1000) / 60; }
                            int ch = (sg * k) >> 5, lp = sg > 26 ? ((sg - 26) * l[5]) >> 3 : 0; o = l + c3_deu(ch + lp); o = c3_kep(o); al = al < l[6] ? l[6] * (dz > .3f ? 1 : dz * 3.3f) : al; if (al > 124) al = 124;
                            c3i8 r = nen + (((o - nen) * c3_deu(al)) >> 7); if (bot > 0) { const c3i8 trang = {240, 246, 244, 0, 0, 0, 0, 0}; r += ((trang - r) * c3_deu(bot)) >> 7; }
                            r += ((muSuong - r) * c3_deu(l[3])) >> 7; *px = c3_dong(r) | 0xFF000000u;
                        } else {                                              /* hieu ung: a = mau (128 = 1), f = do dac 0..128 ; mem o cho cham vat */
                            int al = (c[3] * l[3]) >> 7; if (!hai && dz < .5f) al = (int)(al * dz * 2); if (al <= 0) continue;
                            o = c3_kep((c3i8)(((c3u8)c * (c3u8)l) >> 7));
                            c3i8 r = kieu == V_CONG ? nen + ((o * c3_deu(al >> 1)) >> 7) : nen + (((o - nen) * c3_deu(al >> 1)) >> 7); *px = c3_dong(r) | 0xFF000000u;
                        }
                    }
                }
            }
            x += n; w += n * wx; p1 += xx1 * (float)n; p2 += xx2 * (float)n; p3 += xx3 * (float)n;
        }
    }
}
static void __attribute__((noinline)) c3_to_dac(const c3tam *T, const c3v *V, int x0, int y0, int x1, int y1) { if (T->bong == 1) c3_to(T, V, x0, y0, x1, y1, V_DAC, 1, 0); else c3_to(T, V, x0, y0, x1, y1, V_DAC, 0, 0); }
static void __attribute__((noinline)) c3_to_lo(const c3tam *T, const c3v *V, int x0, int y0, int x1, int y1) { if (T->bong == 1) c3_to(T, V, x0, y0, x1, y1, V_LO, 1, 0); else c3_to(T, V, x0, y0, x1, y1, V_LO, 0, 0); }
static void __attribute__((noinline)) c3_to_dat(const c3tam *T, const c3v *V, int x0, int y0, int x1, int y1) { if (T->bong == 1) { if (T->tex2 != T->tex) c3_to(T, V, x0, y0, x1, y1, V_DAT, 1, 1); else c3_to(T, V, x0, y0, x1, y1, V_DAT, 1, 0); } else c3_to(T, V, x0, y0, x1, y1, V_DAT, 2, 0); }
static void __attribute__((noinline)) c3_to_nuoc(const c3tam *T, const c3v *V, int x0, int y0, int x1, int y1) { c3_to(T, V, x0, y0, x1, y1, V_NUOC, 0, 0); }
static void __attribute__((noinline)) c3_to_hu(const c3tam *T, const c3v *V, int x0, int y0, int x1, int y1) { if (T->kieu == V_CONG) { if (T->tex2) c3_to(T, V, x0, y0, x1, y1, V_CONG, 0, 1); else c3_to(T, V, x0, y0, x1, y1, V_CONG, 0, 0); } else c3_to(T, V, x0, y0, x1, y1, V_TRON, 0, 0); }

/* ------------------------------------------------------------------ troi */
#define C3_TB 16
static c3tex c3_troi; static float *c3_tu, *c3_tv; static int c3_tw, c3_th;
static void c3_troi_luoi(void) {
    c3_tw = K.W / C3_TB + 2; c3_th = K.H / C3_TB + 2; c3_tu = (float *)realloc(c3_tu, (size_t)c3_tw * c3_th * 4); c3_tv = (float *)realloc(c3_tv, (size_t)c3_tw * c3_th * 4);
    for (int j = 0; j < c3_th; j++) for (int i = 0; i < c3_tw; i++) {
        float X = (i * C3_TB + .5f - K.cx) / K.F, Y = (K.cy - j * C3_TB - .5f) / K.F, x = K.D[0] + X * K.R[0] + Y * K.U[0], y = K.D[1] + X * K.R[1] + Y * K.U[1], z = K.D[2] + X * K.R[2] + Y * K.U[2], n = sqrtf(x * x + z * z);
        c3_tu[j * c3_tw + i] = atan2f(x, z) * .15915494f; c3_tv[j * c3_tw + i] = 1 - atan2f(y, n) * (57.29578f / 70.0f);          /* v = 1: chan troi */
    }
}
static void c3_ve_troi(int X0, int Y0, int X1, int Y1) {
    const c3tex *t = &c3_troi; int mu = 0; float kw = (float)(1 << t->lw) * 65536.0f, kh = (float)(1 << t->lh) * 65536.0f; c3lay A; A.p = t->m[mu]; A.lw = t->lw; A.mw = (1 << t->lw) - 1; A.mh = (1 << t->lh) - 1;
    int vmax = ((1 << t->lh) - 1) << 16;
    for (int y = Y0; y < Y1; y++) {
        int j = y / C3_TB; float b = (y - j * C3_TB) * (1.0f / C3_TB); const float *u0 = c3_tu + j * c3_tw, *u1 = u0 + c3_tw, *v0 = c3_tv + j * c3_tw, *v1 = v0 + c3_tw; const float *z = K.zb + (size_t)y * K.W; uint32_t *p = K.px + (size_t)y * K.W;
        for (int x = X0; x < X1;) {
            int i = x / C3_TB, e = (i + 1) * C3_TB; if (e > X1) e = X1;
            int co = 0; for (int k = x; k < e; k++) if (z[k] <= 0) { co = 1; break; }
            if (co) {
                float r = u0[i], q = u0[i + 1], r1 = u1[i], q1 = u1[i + 1]; if (q - r > .5f) q -= 1; if (q - r < -.5f) q += 1; if (r1 - r > .5f) r1 -= 1; if (r1 - r < -.5f) r1 += 1; if (q1 - r > .5f) q1 -= 1; if (q1 - r < -.5f) q1 += 1;
                float ua = r + (r1 - r) * b, ub = q + (q1 - q) * b, va = v0[i] + (v1[i] - v0[i]) * b, vb = v0[i + 1] + (v1[i + 1] - v0[i + 1]) * b, du = (ub - ua) / C3_TB, dv = (vb - va) / C3_TB; ua += du * (x - i * C3_TB) + 1; va += dv * (x - i * C3_TB);
                int32_t U = (int32_t)((ua - floorf(ua)) * kw), V = (int32_t)(va * kh), dU = (int32_t)(du * kw), dV = (int32_t)(dv * kh);
                for (int k = x; k < e; k++, U += dU, V += dV) if (z[k] <= 0) {
                    int vv = V < 0 ? 0 : V > vmax - 1 ? vmax - 1 : V; c3i8 c = c3_mau(&A, U, vv); int g = (V >> 10) - (int)(kh * (.90f / 1024.0f)); if (g > 0) { g = (int)(g * (1024.0f * 128.0f / (.10f * kh))); if (g > 128) g = 128; c += ((K.mauSuong - c) * c3_deu(g)) >> 7; }
                    p[k] = c3_dong(c) | 0xFF000000u;
                }
            }
            x = e;
        }
    }
}
/* ------------------------------------------------------------------ 1 o man hinh */
static void c3_viec_o(int l, int o) {
    (void)l; int i = o % K.ox, j = o / K.ox, X0 = (i * K.W + K.ox - 1) / K.ox, X1 = ((i + 1) * K.W + K.ox - 1) / K.ox, Y0 = (j * K.H + K.oy - 1) / K.oy, Y1 = ((j + 1) * K.H + K.oy - 1) / K.oy;
    for (int y = Y0; y < Y1; y++) memset(K.zb + (size_t)y * K.W + X0, 0, (size_t)(X1 - X0) * 4);
    for (int lop = 0; lop < 3; lop++) {
        for (int k = 0; k < c3_ho.nl; k++) { const c3kho *q = &c3_kho[k]; for (const c3khoi *b = q->dau[o][lop]; b; b = b->ke) for (int e = 0; e < b->n; e++) { const c3tam *t = q->t + b->t[e];
            switch (t->kieu) { case V_DAC: c3_to_dac(t, q->v, X0, Y0, X1, Y1); break; case V_LO: c3_to_lo(t, q->v, X0, Y0, X1, Y1); break; case V_DAT: c3_to_dat(t, q->v, X0, Y0, X1, Y1); break; case V_NUOC: c3_to_nuoc(t, q->v, X0, Y0, X1, Y1); break; default: c3_to_hu(t, q->v, X0, Y0, X1, Y1); } } }
        if (lop == 0) c3_ve_troi(X0, Y0, X1, Y1);
    }
}
/* ------------------------------------------------------------------ nap goi canh */
#define C3_TROI 30
#define C3_SONG 31
#define C3_XA0 64                    /* hoa tiet hinh xa cua cay: 64 + loai */
static float c3_ymin[256], c3_ymax[256]; int c3_da_nap;
static uint32_t c3_u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t *c3_anh_vao(const uint8_t *p, int n, int *w, int *h) {
    int c; unsigned char *a = stbi_load_from_memory(p, n, w, h, &c, 4); if (!a) return 0;
    size_t m = (size_t)*w * *h; uint32_t *o = (uint32_t *)malloc(m * 4); for (size_t i = 0; i < m; i++) o[i] = (uint32_t)a[i * 4 + 3] << 24 | (uint32_t)a[i * 4] << 16 | (uint32_t)a[i * 4 + 1] << 8 | a[i * 4 + 2];
    stbi_image_free(a); return o;
}
static void c3_chuan(uint32_t *p, int n) {                   /* chat dat: chia cho mau trung binh -> 128, giu van */
    double s[3] = {0, 0, 0}; for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) s[k] += p[i] >> (8 * k) & 255; for (int k = 0; k < 3; k++) s[k] = 128.0 * n / (s[k] + 1);
    for (int i = 0; i < n; i++) { uint32_t o = 0xFF000000u; for (int k = 0; k < 3; k++) { int v = (int)((p[i] >> (8 * k) & 255) * s[k]); o |= (uint32_t)(v > 255 ? 255 : v) << (8 * k); } p[i] = o; }
}
static int c3_doc_mh(c3mh *m, const uint8_t *p) {
    m->nv = p[0] | p[1] << 8; m->nt = p[2] | p[3] << 8; m->nh = p[4] | p[5] << 8; memcpy(&m->r, p + 8, 12); m->v = (const c3dinh *)(const void *)(p + 20); p += 20 + (size_t)m->nv * sizeof(c3dinh);
    m->h = (c3nhom *)malloc((size_t)m->nh * sizeof(c3nhom)); for (int i = 0; i < m->nh; i++, p += 12) { m->h[i].tex = p[0] | p[1] << 8; m->h[i].hai = p[2] | p[3] << 8; m->h[i].dau = c3_u32(p + 4); m->h[i].so = c3_u32(p + 8); }
    m->t = (const uint16_t *)(const void *)p; return 1;
}
/* goi: vung nho giu mai (khong giai phong) */
struct c3nguoi_; static void c3_nap_nv(int id, const uint8_t *p);
static int c3_nap(const uint8_t *g, size_t n) {
    if (n < 8 || memcmp(g, "CT01", 4)) return 0;
    int so = (int)c3_u32(g + 4), codat = 0;
    for (int i = 0; i < so; i++) {
        const uint8_t *e = g + 8 + 12 * i, *p = g + c3_u32(e + 4); int k = e[0], id = e[2] | e[3] << 8, len = (int)c3_u32(e + 8), w, h;
        if (c3_u32(e + 4) + (size_t)len > n) return 0;
        if (k == 1) { uint32_t *a = c3_anh_vao(p, len, &w, &h); if (!a) return 0; if (id < 4) c3_chuan(a, w * h); c3_tex_dat(id, a, w, h, (id >= 6 && id <= 15) || id >= 32 && id != 33 && id < 72 || id >= 120); }
        else if (k == 2) c3_doc_mh(&c3_mh[id], p);
        else if (k == 4) c3_nap_nv(id, p);
        else if (id == 0) { codat = 1; for (int j = 0; j < C3_N * C3_N; j++) c3_h[j] = (int16_t)(p[j * 2] | p[j * 2 + 1] << 8) * .01f; }
        else if (id == 1) c3_W = p;
        else if (id == 2) { uint32_t *a = c3_anh_vao(p, len, &w, &h); if (!a) return 0; c3_nen.lw = c3_lg(w); c3_nen.lh = c3_lg(h); c3_nen.nm = c3_nen.lw + 1; c3_nen.thung = 0; c3_nen.m[0] = a; c3_tex_muc(&c3_nen); }
        else if (id == 3) c3_co = p;
        else if (id == 4) { c3_vat = (c3vat *)(void *)(uintptr_t)p; c3_nvat = len / 8; }
        else if (id == 5) { uint32_t *a = c3_anh_vao(p, len, &w, &h); if (a && w == 1024) { c3_bong = (uint8_t *)malloc(1024 * 1024); for (int j = 0; j < 1024 * 1024; j++) c3_bong[j] = a[j] & 255; } free(a); }
    }
    if (!codat) return 1;
    if (!c3_bong) { c3_bong = (uint8_t *)malloc(1024 * 1024); memset(c3_bong, 255, 1024 * 1024); }
    c3_troi = c3_tex[C3_TROI];
    for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) { float a = 1e9f, b = -1e9f; for (int y = 0; y <= 16; y++) for (int x = 0; x <= 16; x++) { float q = c3_h[(j * 16 + y) * C3_N + i * 16 + x]; if (q < a) a = q; if (q > b) b = q; } c3_ymin[j * 16 + i] = a; c3_ymax[j * 16 + i] = b; }
    c3_vaty = (float *)malloc((size_t)c3_nvat * 4 + 4); c3_ov = (int *)malloc((size_t)c3_nvat * 4 + 4); memset(c3_o0, 0, sizeof c3_o0);
#define C3_OCUA(v) ((int)((v).z / 1600) * C3_OV + (int)((v).x / 1600))
    for (int i = 0; i < c3_nvat; i++) { c3_vaty[i] = c3_cao(c3_vat[i].x * .01f, c3_vat[i].z * .01f); c3_o0[C3_OCUA(c3_vat[i]) + 1]++; }
    for (int i = 0; i < C3_OV * C3_OV; i++) c3_o0[i + 1] += c3_o0[i];
    { int *d = (int *)malloc(sizeof c3_o0); memcpy(d, c3_o0, sizeof c3_o0); for (int i = 0; i < c3_nvat; i++) c3_ov[d[C3_OCUA(c3_vat[i])]++] = i; free(d); }
    c3_da_nap = 1; return 1;
}
/* loai vat: trung ten voi ten_vat.py */
enum { L_CAY1, L_CAY2, L_CAYRUNG, L_THONG, L_DUA, L_CAYCHET, L_BUI, L_DANHO, L_DAVUA, L_DATO, L_NHANGOI, L_NHATANG, L_LAN, L_KHO, L_CHOI, L_TH, L_THUNG, L_PHUY, L_BAO, L_RAO, L_TUONG, L_XE, L_COT, L_CONG, L_KTT, L_BIA, L_NHATHO, L_CAU, L_THUYEN, L_LEU, L_XUONG, L_PHALE, L_DEN, L_NAM, L_HET };
static const int16_t c3_xam[L_HET] = {460, 460, 520, 500, 380, 300, 110, 90, 260, 460, 600, 600, 420, 700, 420, 420, 110, 100, 130, 120, 220, 260, 260, 420, 700, 90, 700, 420, 220, 220, 260, 240, 240, 70};   /* xa nhat con ve (met) */
static const float c3_dy[L_HET] = {[L_CAU] = 99, [L_THUYEN] = 98};
static uint32_t c3_bam(uint32_t x) { x ^= x >> 15; x *= 0x2c1b3c6du; x ^= x >> 12; x *= 0x297a2d39u; x ^= x >> 15; return x; }

/* ------------------------------------------------------------------ ve 1 mo hinh dung yen */
/* gio > 0: ngon cay dua ; sang: do sang rieng ; bong: nhan bong do */
static void c3_ve_mh(int l, const c3mh *m, float x, float y, float z, float g, float s, float gio, float sang, int bong) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int n = m->nv, g0 = q->nv; if (n > C3_MAXV || q->nv + n + 64 > q->mv) return;
    float c = cosf(g), sn = sinf(g), k = s * (1.0f / 400), dx = x - K.C[0], dy = y - K.C[1], dz = z - K.C[2], xa = sqrtf(dx * dx + dy * dy + dz * dz);
#define C3_COT(a, b, e) {((a) * K.R[0] + (b) * K.R[1] + (e) * K.R[2]), ((a) * K.U[0] + (b) * K.U[1] + (e) * K.U[2]), ((a) * K.D[0] + (b) * K.D[1] + (e) * K.D[2]), 0}
#define C3_COTB(a, b, e) {((a) * K.sa[0] + (b) * K.sa[1] + (e) * K.sa[2]) * K.sk, ((a) * K.sb[0] + (b) * K.sb[1] + (e) * K.sb[2]) * K.sk, ((a) * C3_NANG[0] + (b) * C3_NANG[1] + (e) * C3_NANG[2]) * 250.0f, 0}
    c3f4 X = C3_COT(c * k, 0, -sn * k), Y = C3_COT(0, k, 0), Z = C3_COT(sn * k, 0, c * k), T = C3_COT(dx, dy, dz); float bx = x - K.sm[0], by = y - K.sm[1], bz = z - K.sm[2];
    c3f4 XB = C3_COTB(c * k, 0, -sn * k), YB = C3_COTB(0, k, 0), ZB = C3_COTB(sn * k, 0, c * k), TB = C3_COTB(bx, by, bz); TB[0] += C3_BN * .5f; TB[1] += C3_BN * .5f; TB[2] += 32768.0f;
    float sx = c * C3_NANG[0] - sn * C3_NANG[2], sy = C3_NANG[1], sz = sn * C3_NANG[0] + c * C3_NANG[2];
    c3f4 GX = {0, 0, 0, 0}; float ph = 0, a1 = 0; if (gio > 0) { ph = K.t * 1.6f + x * .13f + z * .17f; a1 = gio * (.6f + .4f * sinf(K.t * .5f + x * .02f)); c3f4 G = C3_COT(.8f, 0, .6f); GX = G; }
    int to = m->r * s > 7; float f0 = c3_mu(xa) * 64, th = s * k;  (void)th;
    float ymx = 1.0f / (m->y1 * 400.0f + 1), nenla = gio > 0 ? 1.65f : 1;       /* tan la: anh sang loc qua la, mat duoi khong den kit */
    const c3dinh *v = m->v; c3v *o = q->v + g0;
    for (int i = 0; i < n; i++, v++, o++) {
        float px = v->p[0], py = v->p[1], pz = v->p[2]; c3f4 p = T + X * px + Y * py + Z * pz;
        if (gio > 0) { float e = py * ymx; e = e < 0 ? 0 : e * e; float w = (sinf(ph + py * .0011f) + .35f * sinf(ph * 2.7f + px * .012f + pz * .009f)) * a1 * e; p += GX * w; }
        o->x = p[0]; o->y = p[1]; o->z = p[2]; o->u = v->uv[0] * (1.0f / 1024); o->v = v->uv[1] * (1.0f / 1024);
        if (bong) { c3f4 b = TB + XB * px + YB * py + ZB * pz; o->s = b[0]; o->t = b[1]; o->d = b[2]; } else { o->s = o->t = o->d = 0; }
        float nx = v->n[0] * (1.0f / 127), ny = v->n[1] * (1.0f / 127), nz = v->n[2] * (1.0f / 127), t = ny * .5f + .5f, su = nx * sx + ny * sy + nz * sz; if (gio > 0) su = su * .72f + .36f; if (su < 0) su = 0;
        for (int j = 0; j < 3; j++) { float mk = v->c[2 - j] * 64.0f * sang, a = (c3_mt_duoi[j] + (c3_mt_tren[j] - c3_mt_duoi[j]) * t) * mk * nenla, b = a + c3_mau_nang[j] * su * mk; o->a[j] = a > 16440 ? 16440 : a; o->n[j] = b > 16440 ? 16440 : b; }
        o->f = to ? c3_mu(sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2])) * 64 : f0;
    }
    q->nv += n; c3_chieu_luoi(q, g0, n, h);
    int chan = 0; if (gio > .15f && xa < 9 && K.xaNg > 0) { float ax = K.tam[0] - K.C[0], az = K.tam[2] - K.C[2], l = sqrtf(ax * ax + az * az) + .01f, d1 = (dx * ax + dz * az) / l, d2 = fabsf(dx * az - dz * ax) / l; chan = d1 > .1f && d1 < l - .35f && d2 < .35f + .45f * s; }        /* than cay dung chan giua may nhin va nguoi choi: khong ve */
    for (int i = 0; i < m->nh; i++) { const c3nhom *b = m->h + i; const uint16_t *t = m->t + b->dau * 3; int ki = c3_tex[b->tex].thung ? V_LO : V_DAC; if (chan && ki == V_DAC) continue; float zn = ki == V_LO && gio > .15f && xa < 14 ? K.xaNg : 0; for (uint32_t j = 0; j < b->so; j++, t += 3) { if (zn > 0) { const c3v *w = q->v + g0; if (w[t[0]].z < zn && w[t[1]].z < zn && w[t[2]].z < zn) continue; } c3_tg(q, h, g0, t[0], t[1], t[2], ki, b->tex, b->tex, bong, b->hai); } }        /* la nam giua may nhin va nguoi choi: bo, khong che nguoi */
}
/* hinh xa cua cay: 1 tam dung quay ve may nhin */
static void c3_ve_xa(int l, int loai, float x, float y, float z, float s, float sang) {
    const c3mh *m = &c3_mh[loai]; c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; if (!c3_tex[C3_XA0 + loai].m[0] || q->nv + 80 > q->mv) return;
    float dx = x - K.C[0], dz = z - K.C[2], d = sqrtf(dx * dx + dz * dz) + .01f, rx = dz / d * m->r * s, rz = -dx / d * m->r * s, y0 = y + m->y0 * s, y1 = y + m->y1 * s, f = c3_mu(d) * 64; int g = q->nv;
    static const float W4[4][4] = {{-1, 0, 0, 1}, {1, 0, 1, 1}, {1, 1, 1, 0}, {-1, 1, 0, 0}};
    for (int i = 0; i < 4; i++) { c3v *o = q->v + g + i; c3_nhin(o, x + rx * W4[i][0], W4[i][1] > 0 ? y1 : y0, z + rz * W4[i][0]); o->u = W4[i][2] * .998f + .001f; o->v = W4[i][3] * .998f + .001f; o->s = o->t = o->d = 0; o->f = f; for (int j = 0; j < 3; j++) o->a[j] = o->n[j] = 8192 * sang; }
    q->nv += 4; c3_chieu_luoi(q, g, 4, h); c3_tg(q, h, g, 0, 1, 2, V_LO, C3_XA0 + loai, 0, 0, 1); c3_tg(q, h, g, 0, 2, 3, V_LO, C3_XA0 + loai, 0, 0, 1);
}
static int c3_trong_bong(float x, float y, float z, float r) {   /* hinh cau nam gon trong ban do bong ? */
    x -= K.sm[0]; y -= K.sm[1]; z -= K.sm[2]; float a = fabsf(x * K.sa[0] + y * K.sa[1] + z * K.sa[2]) + r, b = fabsf(x * K.sb[0] + y * K.sb[1] + z * K.sb[2]) + r; return a < C3_BM * .5f - .3f && b < C3_BM * .5f - .3f;
}
static void c3_vi_vat(int i, float *x, float *y, float *z, float *g, float *s) {
    const c3vat *v = c3_vat + i; *x = v->x * .01f; *z = v->z * .01f; *g = v->g * (6.2831853f / 256); *s = v->s * .01f; *y = v->loai == L_CAU ? .1f : v->loai == L_THUYEN && c3_vaty[i] < .1f ? -.15f : c3_vaty[i];
}
static void c3_ve_o_vat(int l, int o) {
    for (int k = c3_o0[o]; k < c3_o0[o + 1]; k++) {
        int i = c3_ov[k], lo = c3_vat[i].loai; const c3mh *m = &c3_mh[lo]; float x, y, z, g, s; if (!m->nv) continue; c3_vi_vat(i, &x, &y, &z, &g, &s);
        float dx = x - K.C[0], dz = z - K.C[2], d = sqrtf(dx * dx + dz * dz), r = m->r * s, h2 = (m->y1 - m->y0) * .5f * s; if (d > c3_xam[lo] * K.xa) continue;
        if (!c3_thay(x, y + m->y0 * s + h2, z, sqrtf(r * r + h2 * h2))) continue;
        uint32_t b = c3_bam((uint32_t)i * 7919u + 17); float sg = .90f + .2f * (b & 255) * (1 / 255.0f); int cay = lo <= L_BUI;
        if (cay && d > (lo == L_BUI ? 34 : 58) * K.xa) { c3_ve_xa(l, lo, x, y, z, s, sg); continue; }
        int bo = K.coBong && c3_trong_bong(x, y + h2, z, r + h2);
        c3_ve_mh(l, m, x, y, z, g, s, cay && lo != L_CAYCHET ? (lo == L_BUI ? .10f : .26f) * s : 0, sg, bo);
    }
}
/* ------------------------------------------------------------------ dat */
static void c3_dinh_dat(c3v *v, int i, int j, float ks) {
    float x = i * 2.5f, z = j * 2.5f, y = c3_h[j * C3_N + i]; c3_nhin(v, x, y, z); v->u = x * (1 / C3_S); v->v = z * (1 / C3_S); c3_toaBong(v, x, y, z); float d = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    v->a[0] = 5750; v->a[1] = 4850; v->a[2] = 4300; v->f = c3_mu(d) * 64; v->n[0] = 0; v->n[2] = d; d = (78 - d) * ks; d = d < 0 ? 0 : d > 1 ? 1 : d; v->n[1] = d * 124 * 64;
}
static int c3_trongb(const c3v *v) { return v->s > 2 && v->t > 2 && v->s < C3_BN - 3 && v->t < C3_BN - 3; }
static void c3_ve_manh(int l, int o) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int ci = (o & 15) * 16, cj = (o >> 4) * 16; float x0 = ci * 2.5f, z0 = cj * 2.5f, dx = K.C[0] < x0 ? x0 - K.C[0] : K.C[0] > x0 + 40 ? K.C[0] - x0 - 40 : 0, dz = K.C[2] < z0 ? z0 - K.C[2] : K.C[2] > z0 + 40 ? K.C[2] - z0 - 40 : 0, d = sqrtf(dx * dx + dz * dz) / K.xa;
    int b = d < 34 ? 1 : d < 90 ? 2 : d < 210 ? 4 : 8, n = 16 / b, m = n + 1; if (q->nv + 2400 > q->mv) return;
    static __thread c3v L[17 * 17]; for (int j = 0; j <= n; j++) for (int i = 0; i <= n; i++) c3_dinh_dat(&L[j * m + i], ci + i * b, cj + j * b, 1 / 46.0f);
    int g = q->nv;
    if (b == 1) {
        for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
            const uint8_t *w[4]; int t[4] = {0, 0, 0, 0}, a = 0, e = 1; for (int k = 0; k < 4; k++) { w[k] = c3_W + 4 * ((cj + j + (k >> 1)) * C3_N + ci + i + ((k ^ (k >> 1)) & 1)); for (int f = 0; f < 4; f++) t[f] += w[k][f]; }
            for (int f = 1; f < 4; f++) if (t[f] > t[a]) a = f; e = a == 0 ? 1 : 0; for (int f = 0; f < 4; f++) if (f != a && t[f] > t[e]) e = f; if (t[e] < 40) e = a; if (e < a) { int f = a; a = e; e = f; }
            c3v *v = q->v + q->nv; v[0] = L[j * 17 + i]; v[1] = L[j * 17 + i + 1]; v[2] = L[(j + 1) * 17 + i + 1]; v[3] = L[(j + 1) * 17 + i];
            if (e != a) for (int k = 0; k < 4; k++) { float p = w[k][a], r = w[k][e]; v[k].n[0] = (p + r > 0 ? r / (p + r) : .5f) * 128 * 64; }
            int bo = K.coBong && c3_trongb(v) && c3_trongb(v + 1) && c3_trongb(v + 2) && c3_trongb(v + 3); for (int k = 0; k < 4; k++) v[k].n[2] = 0;
            int gg = q->nv; q->nv += 4; c3_chieu_luoi(q, gg, 4, h); c3_tg(q, h, gg, 0, 1, 2, V_DAT, a, e, bo ? 1 : 2, 0); c3_tg(q, h, gg, 0, 2, 3, V_DAT, a, e, bo ? 1 : 2, 0);
        }
        g = q->nv;
    } else {
        memcpy(q->v + g, L, (size_t)m * m * sizeof(c3v)); q->nv += m * m; c3_chieu_luoi(q, g, m * m, h);
        for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { const uint8_t *w = c3_W + 4 * ((cj + j * b + b / 2) * C3_N + ci + i * b + b / 2); int a = 0; for (int f = 1; f < 4; f++) if (w[f] > w[a]) a = f; int p = j * m + i; c3_tg(q, h, g, p, p + 1, p + m + 1, V_DAT, a, a, 2, 0); c3_tg(q, h, g, p, p + m + 1, p + m, V_DAT, a, a, 2, 0); }
        g = q->nv;
    }
    /* vat ao: che khe ho giua 2 manh khac co */
    float ha = b * 1.1f + .3f; int k0 = 0;
    for (int c = 0; c < 4; c++) for (int i = 0; i <= n; i++, k0++) { int p = c == 0 ? i : c == 1 ? n * m + i : c == 2 ? i * m : i * m + n; c3v *v = q->v + g + 2 * k0; v[0] = L[p]; v[1] = L[p]; v[1].x -= ha * K.R[1]; v[1].y -= ha * K.U[1]; v[1].z -= ha * K.D[1]; v[0].n[0] = v[1].n[0] = v[0].n[2] = v[1].n[2] = 0; v[0].n[1] = v[1].n[1] = 0; }
    q->nv += 2 * k0; c3_chieu_luoi(q, g, 2 * k0, h); for (int c = 0; c < 4; c++) for (int i = 0; i < n; i++) { int p = 2 * (c * m + i); c3_tg(q, h, g, p, p + 1, p + 2, V_DAT, 0, 0, 2, 1); c3_tg(q, h, g, p + 1, p + 3, p + 2, V_DAT, 0, 0, 2, 1); }
}
/* ------------------------------------------------------------------ co */
#define C3_CO 4.0f                   /* o co 4 m */
static void c3_ve_co(int l, int o) {
    int cx = (o & 1023) , cz = o >> 10; c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; uint32_t r = c3_bam((uint32_t)(cx * 7349 + cz * 104729 + 5)); int n = K.muc > 1 ? 7 : K.muc ? 13 : 20;
    for (int k = 0; k < n; k++) {
        r = c3_bam(r + 0x9E3779B9u + (uint32_t)k); float x = (cx + (r & 1023) * (1 / 1024.0f)) * C3_CO, z = (cz + (r >> 10 & 1023) * (1 / 1024.0f)) * C3_CO; int ix = (int)(x * .8f), iz = (int)(z * .8f); if ((unsigned)ix > 511 || (unsigned)iz > 511) continue;
        int dd = c3_co[iz * 512 + ix]; if ((int)(r >> 20 & 255) > dd) continue;
        float y = c3_cao(x, z), dx = x - K.C[0], dz = z - K.C[2], d = sqrtf(dx * dx + dz * dz); if (y < .5f || d > 30 || d < .8f) continue; if (!c3_thay(x, y + .3f, z, .7f)) continue;
        if (q->nv + 80 > q->mv) return;
        uint32_t e = c3_bam(r ^ 0x55aa33u); int t = 12 + (int)(e & 3); if (t == 15 && (e >> 2 & 3)) t = 12 + (int)(e >> 4 & 1);
        float mo = d > 20 ? (30 - d) * .1f : 1, w = .42f + (e >> 8 & 255) * .0013f, ca = (.46f + (e >> 16 & 255) * .0018f) * (.35f + .65f * mo) * (dd > 150 ? 1.15f : .9f), sat = d < 3 ? (d - .8f) / 2.2f : 1, go = atan2f(dx, dz) + ((int)(e >> 24) - 128) * .0065f, rx = cosf(go) * w, rz = -sinf(go) * w, la = sinf(K.t * 1.9f + x * .55f + z * .4f) * .07f + sinf(K.t * 3.7f + x * 1.3f) * .03f;
        const uint32_t *nn = c3_nen.m[2]; uint32_t mn = nn[((int)(z * .8f) & 511) * 512 + ((int)(x * .8f) & 511)]; float f = c3_mu(d) * 64, sg = .9f + (e & 255) * .0012f; int g = q->nv; c3v *v = q->v + g, bv; c3_toaBong(&bv, x, y + .2f, z); int bo = K.coBong && c3_trongb(&bv);
        /* mau co theo mau dat ngay do: hoa tiet co mau tb (96,128,52) */
        static const float tb[3] = {1 / 58.0f, 1 / 122.0f, 1 / 98.0f}; float mc[3]; for (int j = 0; j < 3; j++) { mc[j] = (mn >> (8 * j) & 255) * tb[j]; mc[j] = t == 15 ? 1 : t == 13 ? .72f + .28f * (mc[j] > 1.5f ? 1.5f : mc[j]) : .35f + .65f * (mc[j] > 1.6f ? 1.6f : mc[j]); } if (t == 13) mc[2] *= .90f;
        for (int i = 0; i < 4; i++) { static const float W4[4][4] = {{-1, 0, 0, 1}, {1, 0, 1, 1}, {1, 1, 1, 0}, {-1, 1, 0, 0}}; float tr = W4[i][1]; c3_nhin(v + i, x + rx * W4[i][0] + tr * la, y - .06f + tr * ca * sat, z + rz * W4[i][0] + tr * la * .7f); v[i].u = W4[i][2] * .97f + .015f; v[i].v = W4[i][3] * .98f + .01f; v[i].s = bv.s; v[i].t = bv.t; v[i].d = bv.d + 90; v[i].f = f;
            for (int j = 0; j < 3; j++) { float s = sg * mc[j] * (tr > 0 ? 1.18f : .72f) * 8192; v[i].n[j] = s > 16440 ? 16440 : s; v[i].a[j] = s * (j == 0 ? .66f : j == 1 ? .58f : .52f); } }
        q->nv += 4; c3_chieu_luoi(q, g, 4, h); c3_tg(q, h, g, 0, 1, 2, V_LO, t, t, bo, 1); c3_tg(q, h, g, 0, 2, 3, V_LO, t, t, bo, 1);
    }
}
/* ------------------------------------------------------------------ nuoc */
static void c3_ve_nuoc(int l, int o) {
    /* 3 vong o: 20 m, 60 m, 300 m quanh may nhin */
    static const float CO[3] = {20, 60, 300}; int cap = o >> 16, i = (o & 255) - 7, j = (o >> 8 & 255) - 7; float co = CO[cap], g60 = 60, bx = floorf(K.C[0] / g60) * g60, bz = floorf(K.C[2] / g60) * g60; if (cap == 2) { bx = floorf(K.C[0] / 300) * 300; bz = floorf(K.C[2] / 300) * 300; }
    float x0 = bx + i * co, z0 = bz + j * co; if (cap == 0) { x0 = bx + i * co; z0 = bz + j * co; }
    float r = co * .75f; if (!c3_thay(x0 + co * .5f, 0, z0 + co * .5f, r)) return;
    if (co < 100 && x0 >= 0 && z0 >= 0 && x0 + co <= C3_S && z0 + co <= C3_S) { int thap = 0; for (float z = z0; z <= z0 + co && !thap; z += 2.5f) for (float x = x0; x <= x0 + co; x += 2.5f) if (c3_cao(x, z) < .12f) { thap = 1; break; } if (!thap) return; }
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int ch = cap == 0 ? 2 : cap == 1 ? 3 : 5, m = ch + 1, g = q->nv; if (g + 200 > q->mv) return;
    for (int b = 0; b <= ch; b++) for (int a = 0; a <= ch; a++) {
        c3v *v = q->v + g + b * m + a; float x = x0 + co * a / ch, z = z0 + co * b / ch, dx = x - K.C[0], dy = K.C[1], dz = z - K.C[2], d = sqrtf(dx * dx + dy * dy + dz * dz) + .01f, cs = fabsf(dy) / d, fr = 1 - cs; fr *= fr; fr = .05f + .72f * fr * fr; c3_nhin(v, x, 0, z);
        v->u = x * .115f + K.t * .035f; v->v = z * .115f + K.t * .022f; v->s = v->t = v->d = 0; v->f = c3_mu(d) * 64;
        static const float SAU[3] = {.43f, .36f, .09f}, TR[3] = {.93f, .84f, .70f}; for (int k = 0; k < 3; k++) v->a[k] = (SAU[k] + (TR[k] - SAU[k]) * fr) * 16384;
        float ho = (dx * C3_NANG[0] + dz * C3_NANG[2]) / (d * .669f); ho = ho < 0 ? 0 : ho * ho * ho * ho; v->n[0] = (d < 160 ? 22 - d * .09f : 7.6f) * 64; v->n[1] = ho * 26 * 64 * (d < 300 ? 1 : 300 / d); v->n[2] = (28 + fr * 96) * 64;
    }
    q->nv += m * m; c3_chieu_luoi(q, g, m * m, h); for (int b = 0; b < ch; b++) for (int a = 0; a < ch; a++) { int p = b * m + a; c3_tg(q, h, g, p, p + m + 1, p + 1, V_NUOC, C3_SONG, C3_SONG, 0, 1); c3_tg(q, h, g, p, p + m, p + m + 1, V_NUOC, C3_SONG, C3_SONG, 0, 1); }
}
/* ------------------------------------------------------------------ ban do bong */
/* 1 tam giac do bong = 16 so: x y d u v x3 + hoa tiet (-1 = dac) */
static void c3_bt(c3kho *q, const float *a, const float *b, const float *c, int tex) {
    float y0 = a[1] < b[1] ? a[1] : b[1], y1 = a[1] > b[1] ? a[1] : b[1], x0 = a[0] < b[0] ? a[0] : b[0], x1 = a[0] > b[0] ? a[0] : b[0]; if (c[1] < y0) y0 = c[1]; if (c[1] > y1) y1 = c[1]; if (c[0] < x0) x0 = c[0]; if (c[0] > x1) x1 = c[0];
    if (y1 < 0 || x1 < 0 || y0 >= C3_BN || x0 >= C3_BN || q->nbv >= q->mbv) return; float *o = q->bv + 16 * (size_t)q->nbv; memcpy(o, a, 20); memcpy(o + 5, b, 20); memcpy(o + 10, c, 20); o[15] = (float)tex;
    int b0 = y0 < 0 ? 0 : (int)y0 * C3_NB / C3_BN, b1 = y1 >= C3_BN ? C3_NB - 1 : (int)y1 * C3_NB / C3_BN; for (int i = b0; i <= b1; i++) c3_bo_o(q, &q->bdau[i], &q->bcuoi[i], (uint32_t)q->nbv); q->nbv++;
}
static void c3_bong_mh(int l, const c3mh *m, float x, float y, float z, float g, float s) {
    static __thread float V[C3_MAXV][5]; if (m->nv > C3_MAXV) return; float c = cosf(g), sn = sinf(g), k = s * (1.0f / 400), bx = x - K.sm[0], by = y - K.sm[1], bz = z - K.sm[2];
    c3f4 XB = C3_COTB(c * k, 0, -sn * k), YB = C3_COTB(0, k, 0), ZB = C3_COTB(sn * k, 0, c * k), TB = C3_COTB(bx, by, bz); TB[0] += C3_BN * .5f; TB[1] += C3_BN * .5f; TB[2] += 32768.0f; const c3dinh *v = m->v;
    for (int i = 0; i < m->nv; i++, v++) { c3f4 b = TB + XB * (float)v->p[0] + YB * (float)v->p[1] + ZB * (float)v->p[2]; V[i][0] = b[0]; V[i][1] = b[1]; V[i][2] = b[2]; V[i][3] = v->uv[0] * (1.0f / 1024); V[i][4] = v->uv[1] * (1.0f / 1024); }
    for (int i = 0; i < m->nh; i++) { const c3nhom *b = m->h + i; const uint16_t *t = m->t + b->dau * 3; int e = c3_tex[b->tex].thung ? b->tex : -1; for (uint32_t j = 0; j < b->so; j++, t += 3) c3_bt(&c3_kho[l], V[t[0]], V[t[1]], V[t[2]], e); }
}
static void c3_bong_bang(uint16_t *bd, int bang) {
    int Y0 = bang * C3_BN / C3_NB, Y1 = (bang + 1) * C3_BN / C3_NB;
    for (int k = 0; k < c3_ho.nl; k++) for (const c3khoi *b = c3_kho[k].bdau[bang]; b; b = b->ke) for (int e = 0; e < b->n; e++) {
        const float *q = c3_kho[k].bv + 16 * (size_t)b->t[e], *a = q, *u = q + 5, *c = q + 10, *g; if (u[1] < a[1]) { g = a; a = u; u = g; } if (c[1] < a[1]) { g = a; a = c; c = g; } if (c[1] < u[1]) { g = u; u = c; c = g; }
        int y0 = c3_tran(a[1] - .5f), y1 = c3_tran(c[1] - .5f); if (y0 < Y0) y0 = Y0; if (y1 > Y1) y1 = Y1; if (y0 >= y1) continue;
        float e1x = u[0] - a[0], e1y = u[1] - a[1], e2x = c[0] - a[0], e2y = c[1] - a[1], det = e1x * e2y - e2x * e1y; if (fabsf(det) < 1e-6f) continue; float id = 1 / det, dx = ((u[2] - a[2]) * e2y - (c[2] - a[2]) * e1y) * id, dy = ((c[2] - a[2]) * e1x - (u[2] - a[2]) * e2x) * id;
        float ux = ((u[3] - a[3]) * e2y - (c[3] - a[3]) * e1y) * id, uy = ((c[3] - a[3]) * e1x - (u[3] - a[3]) * e2x) * id, vx = ((u[4] - a[4]) * e2y - (c[4] - a[4]) * e1y) * id, vy = ((c[4] - a[4]) * e1x - (u[4] - a[4]) * e2x) * id;
        float mD = e2x / e2y, mT = e1y > 0 ? e1x / e1y : 0, mB = c[1] > u[1] ? (c[0] - u[0]) / (c[1] - u[1]) : 0; int trai = det > 0, tx = (int)q[15], mu = 0; const c3tex *T = tx >= 0 ? &c3_tex[tx] : 0; if (T) { float J = fabsf(ux * vy - uy * vx) * (float)(1 << (T->lw + T->lh)); mu = c3_muc(J); if (mu >= T->nm - 2) mu = T->nm - 3; if (mu < 0) mu = 0; }
        for (int y = y0; y < y1; y++) {
            float yc = y + .5f, xL = a[0] + (yc - a[1]) * mD, xR = yc < u[1] ? a[0] + (yc - a[1]) * mT : u[0] + (yc - u[1]) * mB; if (!trai) { float t = xL; xL = xR; xR = t; } int x = xL <= 0 ? 0 : xL >= C3_BN ? C3_BN : c3_tran(xL - .5f), xe = xR >= C3_BN ? C3_BN : xR <= 0 ? 0 : c3_tran(xR - .5f);
            uint16_t *p = bd + (size_t)y * C3_BN; float fx = x + .5f - a[0], fy = yc - a[1], d = a[2] + fx * dx + fy * dy;
            if (!T) for (; x < xe; x++, d += dx) { int v = (int)d; if (v > 65535) v = 65535; if (v > p[x]) p[x] = (uint16_t)v; }
            else { const uint32_t *tm = T->m[mu]; int lw = T->lw - mu, lh = T->lh - mu, mw = (1 << lw) - 1, mh = (1 << lh) - 1; float U = (a[3] + fx * ux + fy * uy) * (1 << lw), Vv = (a[4] + fx * vx + fy * vy) * (1 << lh), dU = ux * (1 << lw), dV = vx * (1 << lh);
                for (; x < xe; x++, d += dx, U += dU, Vv += dV) { int v = (int)d; if (v <= p[x]) continue; if ((tm[((size_t)((int)floorf(Vv) & mh) << lw) + ((int)floorf(U) & mw)] >> 24) > 96) p[x] = (uint16_t)v; } }
        }
    }
}
static int c3_ds_bong[1024], c3_nds;
static void c3_viec_bong1(int l, int i) { int o = c3_ds_bong[i]; for (int k = c3_o0[o]; k < c3_o0[o + 1]; k++) { int v = c3_ov[k], lo = c3_vat[v].loai; const c3mh *m = &c3_mh[lo]; if (!m->nv || lo == L_NAM) continue; float x, y, z, g, s; c3_vi_vat(v, &x, &y, &z, &g, &s); c3_bong_mh(l, m, x, y, z, g, s); } }
static void c3_viec_bong2(int l, int i) { (void)l; memset(K.bdT + (size_t)i * C3_BN / C3_NB * C3_BN, 0, (size_t)C3_BN / C3_NB * C3_BN * 2); c3_bong_bang(K.bdT, i); }
static void c3_xoa_bong(void) { for (int i = 0; i < c3_ho.nl; i++) { c3kho *q = &c3_kho[i]; q->nbv = 0; q->nkh = 0; memset(q->bdau, 0, sizeof q->bdau); memset(q->bcuoi, 0, sizeof q->bcuoi); } }
static void c3_dat_bong(void) {
    float tx = K.C[0] + sinf(K.yaw) * 30, tz = K.C[2] + cosf(K.yaw) * 30, ty = K.tam[1]; if (K.coBong && !K.bongMoi) { float a = tx - K.sc[0], b = tz - K.sc[2]; if (a * a + b * b < 49) return; }
    /* 2 truc vuong goc voi tia nang */
    float n = sqrtf(C3_NANG[0] * C3_NANG[0] + C3_NANG[2] * C3_NANG[2]); K.sa[0] = C3_NANG[2] / n; K.sa[1] = 0; K.sa[2] = -C3_NANG[0] / n; K.sb[0] = C3_NANG[1] * K.sa[2] - C3_NANG[2] * K.sa[1]; K.sb[1] = C3_NANG[2] * K.sa[0] - C3_NANG[0] * K.sa[2]; K.sb[2] = C3_NANG[0] * K.sa[1] - C3_NANG[1] * K.sa[0];
    K.sc[0] = tx; K.sc[1] = ty; K.sc[2] = tz; K.sk = C3_BN / C3_BM; float a = floorf((tx * K.sa[0] + ty * K.sa[1] + tz * K.sa[2]) * K.sk) / K.sk, b = floorf((tx * K.sb[0] + ty * K.sb[1] + tz * K.sb[2]) * K.sk) / K.sk, d = tx * C3_NANG[0] + ty * C3_NANG[1] + tz * C3_NANG[2];
    for (int i = 0; i < 3; i++) K.sm[i] = K.sa[i] * a + K.sb[i] * b + C3_NANG[i] * d;
    K.coBong = 1; K.bongMoi = 0; c3_xoa_bong(); c3_nds = 0; float r = C3_BM * .5f * 1.5f + 14; int i0 = (int)((tx - r) / 16), i1 = (int)((tx + r) / 16), j0 = (int)((tz - r) / 16), j1 = (int)((tz + r) / 16);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (i >= 0 && j >= 0 && i < C3_OV && j < C3_OV && c3_nds < 1024) { float X = i * 16 + 8 - K.sm[0], Y = c3_cao(i * 16 + 8, j * 16 + 8) + 4 - K.sm[1], Z = j * 16 + 8 - K.sm[2]; if (fabsf(X * K.sa[0] + Y * K.sa[1] + Z * K.sa[2]) > C3_BM * .5f + 26 || fabsf(X * K.sb[0] + Y * K.sb[1] + Z * K.sb[2]) > C3_BM * .5f + 34) continue; c3_ds_bong[c3_nds++] = j * C3_OV + i; }
    c3_chay(c3_viec_bong1, c3_nds); c3_chay(c3_viec_bong2, C3_NB); c3_xoa_bong();
}
/* ------------------------------------------------------------------ 1 khung */
typedef struct { float d; int l, id; } c3viec; static c3viec *c3_v; static int c3_nv, c3_mv; int c3_dem[4];
static void c3_them(int l, int id, float d) { if (c3_nv == c3_mv) { c3_mv = c3_mv ? c3_mv * 2 : 1024; c3_v = (c3viec *)realloc(c3_v, (size_t)c3_mv * sizeof(c3viec)); } c3_v[c3_nv].d = d; c3_v[c3_nv].l = l; c3_v[c3_nv++].id = id; }
static int c3_ss(const void *a, const void *b) { float x = ((const c3viec *)a)->d, y = ((const c3viec *)b)->d; return x < y ? -1 : x > y; }
static void c3_ve_dong(int l, int i);        /* nhan vat, boss, dan: phan dong */
static void c3_viec_hinh(int l, int i) { const c3viec *v = c3_v + i; switch (v->l) { case 0: c3_ve_manh(l, v->id); break; case 1: c3_ve_o_vat(l, v->id); break; case 2: c3_ve_co(l, v->id); break; case 3: c3_ve_nuoc(l, v->id); break; default: c3_ve_dong(l, v->id); } }
static int c3_so_dong(void); static void c3_bong_dong(void); static void c3_hieu_ung(void);
static void c3_cap(int W, int H) {
    size_t n = (size_t)(W + 16) * H; if (n > K.cap) { free(K.px); free(K.zb); K.px = (uint32_t *)malloc(n * 4 + 64); K.zb = (float *)malloc(n * 4 + 64); K.cap = n; }
    if (!c3_kho[0].v) for (int i = 0; i < c3_ho.nl; i++) { c3kho *q = &c3_kho[i]; q->mv = 90000; q->mt = 90000; q->mkh = 9000; q->mbv = 40000; q->v = (c3v *)c3_cap16((size_t)q->mv * sizeof(c3v)); q->t = (c3tam *)malloc((size_t)q->mt * sizeof(c3tam)); q->kh = (c3khoi *)malloc((size_t)q->mkh * sizeof(c3khoi)); q->bv = (float *)malloc((size_t)q->mbv * 64); }
    if (!K.bd) { K.bd = (uint16_t *)calloc(C3_BN * C3_BN, 2); K.bdT = (uint16_t *)calloc(C3_BN * C3_BN, 2); }
    if (K.mu[255] == 0) for (int i = 0; i < 260; i++) K.mu[i] = 124 * (1 - expf(-powf(i * 2.5f / 380, 1.55f)));
}
/* may nhin (x y z yaw pitch), goc mo ngang fov (radian), t giay, (tx ty tz) = cho nguoi choi */
static float c3_tam_y = .5f;                     /* tam ngam nam o may phan chieu cao man (man ngang: cao hon giua, thay ro nhan vat) */
static void c3_khung(int W, int H, float x, float y, float z, float yaw, float pitch, float fov, float t, float tx, float ty, float tz) {
    c3_mo_luong(); c3_cap(W, H); K.W = W; K.H = H; K.ox = W > 900 ? 8 : W > 500 ? 6 : 4; K.oy = H > 900 ? 10 : H > 420 ? 5 : 4; if (K.ox * K.oy > C3_NO) K.oy = C3_NO / K.ox;
    K.cx = W * .5f; K.cy = H * c3_tam_y; K.F = W * .5f / tanf(fov * .5f); K.C[0] = x; K.C[1] = y; K.C[2] = z; K.yaw = yaw; K.pitch = pitch; K.t = t; K.tam[0] = tx; K.tam[1] = ty; K.tam[2] = tz; if (K.xa <= 0) K.xa = 1; K.xaNg = sqrtf((tx - x) * (tx - x) + (ty + 1 - y) * (ty + 1 - y) + (tz - z) * (tz - z)); K.xaNg = K.xaNg < 9 ? K.xaNg + .3f : 0;
    float sy = sinf(yaw), cy = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch); K.R[0] = cy; K.R[1] = 0; K.R[2] = -sy; K.D[0] = sy * cp; K.D[1] = sp; K.D[2] = cy * cp; K.U[0] = -sy * sp; K.U[1] = cp; K.U[2] = -cy * sp;
    K.mauSuongP = 0xFFC9D6DE; K.mauSuong = c3_mo(K.mauSuongP & 0xFFFFFF, 0); K.nuocX = t * -.011f; K.nuocZ = t * .017f; K.nuocX -= floorf(K.nuocX); K.nuocZ -= floorf(K.nuocZ); c3_troi_luoi();
    c3_dat_bong(); c3_bong_dong();
    for (int i = 0; i < c3_ho.nl; i++) { c3kho *q = &c3_kho[i]; q->nv = q->nt = q->nkh = 0; memset(q->dau, 0, sizeof q->dau); memset(q->cuoi, 0, sizeof q->cuoi); }
    c3_nv = 0; int nd = c3_so_dong(); for (int i = 0; i < nd; i++) c3_them(4, i, 0);
    for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) { float a = c3_ymin[j * 16 + i], b = c3_ymax[j * 16 + i], X = i * 40 + 20, Z = j * 40 + 20, h = (b - a) * .5f; if (!c3_thay(X, (a + b) * .5f, Z, sqrtf(800 + h * h))) continue; c3_them(0, j * 16 + i, hypotf(X - x, Z - z) + 14); }
    for (int j = 0; j < C3_OV; j++) for (int i = 0; i < C3_OV; i++) { int o = j * C3_OV + i; if (c3_o0[o] == c3_o0[o + 1]) continue; float X = i * 16 + 8, Z = j * 16 + 8, d = hypotf(X - x, Z - z); if (d > 720 * K.xa || !c3_thay(X, c3_cao(X, Z) + 5, Z, 26)) continue; c3_them(1, o, d); }
    int gx = (int)(x / C3_CO), gz = (int)(z / C3_CO); for (int j = gz - 8; j <= gz + 8; j++) for (int i = gx - 8; i <= gx + 8; i++) { if (i < 0 || j < 0 || i >= 160 || j >= 160) continue; float X = (i + .5f) * C3_CO, Z = (j + .5f) * C3_CO, d = hypotf(X - x, Z - z); if (d < 32 && c3_thay(X, c3_cao(X, Z) + .3f, Z, 4.5f)) c3_them(2, j << 10 | i, d); }
    /* nuoc: vong 20 m (9 x 9 o), 60 m, 300 m ; bo phan da co vong trong */
    float bx = floorf(x / 60) * 60, bz = floorf(z / 60) * 60, cx = floorf(x / 300) * 300, cz = floorf(z / 300) * 300; int px = (int)((bx - cx) / 60), pz = (int)((bz - cz) / 60); (void)px; (void)pz;
    for (int j = -3; j < 6; j++) for (int i = -3; i < 6; i++) c3_them(3, 0 << 16 | (j + 7) << 8 | (i + 7), 9000);
    for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) if (!(i >= -1 && i <= 1 && j >= -1 && j <= 1)) c3_them(3, 1 << 16 | (j + 7) << 8 | (i + 7), 9001);
    for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) { float X = cx + i * 300, Z = cz + j * 300; if (X >= bx - 360 && X + 300 <= bx + 420 && Z >= bz - 360 && Z + 300 <= bz + 420) continue; c3_them(3, 2 << 16 | (j + 7) << 8 | (i + 7), 9002); }
    qsort(c3_v, (size_t)c3_nv, sizeof(c3viec), c3_ss); c3_chay(c3_viec_hinh, c3_nv); c3_hieu_ung(); c3_chay(c3_viec_o, K.ox * K.oy);
    c3_dem[0] = c3_dem[1] = c3_dem[2] = 0; for (int i = 0; i < c3_ho.nl; i++) { c3_dem[0] += c3_kho[i].nv; c3_dem[1] += c3_kho[i].nt; if (c3_kho[i].nkh > c3_dem[2]) c3_dem[2] = c3_kho[i].nkh; } c3_dem[3] = c3_nv;
}
/* ================================================================== phan dong: nhan vat co xuong, boss, hieu ung */
typedef struct { int16_t p[3], uv[2]; int8_t n[3]; uint8_t b0, b1, w; } c3dn;
typedef struct { float x, y, z; int32_t cha; } c3xuong;
typedef struct { int nv, nt, nb, nh; float r, y0, y1; const c3xuong *x; const c3dn *v; c3nhom *h; const uint16_t *t; } c3nguoi;
#define C3_NNV 48
static c3nguoi c3_ng[C3_NNV];                /* 0 nam, 1 nu, 2.. boss ; +24: ban thua dinh cho xa */
static void c3_doc_nv(c3nguoi *m, const uint8_t *p) {
    m->nv = p[0] | p[1] << 8; m->nt = p[2] | p[3] << 8; m->nb = p[4] | p[5] << 8; m->nh = p[6] | p[7] << 8; memcpy(&m->r, p + 8, 12); p += 20; m->x = (const c3xuong *)(const void *)p; p += 16 * (size_t)m->nb; m->v = (const c3dn *)(const void *)p; p += 16 * (size_t)m->nv;
    m->h = (c3nhom *)malloc((size_t)m->nh * sizeof(c3nhom)); for (int i = 0; i < m->nh; i++, p += 12) { m->h[i].tex = p[0] | p[1] << 8; m->h[i].hai = p[2] | p[3] << 8; m->h[i].dau = c3_u32(p + 4); m->h[i].so = c3_u32(p + 8); } m->t = (const uint16_t *)(const void *)p;
}
static void c3_nap_nv(int id, const uint8_t *p) { if (id >= 0 && id < C3_NNV) c3_doc_nv(&c3_ng[id], p); }
/* ---- ma tran 3x3: 3 cot */
typedef struct { float c[3][3]; } c3m;
typedef struct { c3m r; float p[3]; } c3bx;
#define C3_PI 3.14159265f
static c3m c3_nhan(const c3m *a, const c3m *b) { c3m o; for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) o.c[j][i] = a->c[0][i] * b->c[j][0] + a->c[1][i] * b->c[j][1] + a->c[2][i] * b->c[j][2]; return o; }
static void c3_ap(const c3m *a, const float *v, float *o) { float x = v[0], y = v[1], z = v[2]; for (int i = 0; i < 3; i++) o[i] = a->c[0][i] * x + a->c[1][i] * y + a->c[2][i] * z; }
static c3m c3_rx(float a) { float c = cosf(a), s = sinf(a); c3m o = {{{1, 0, 0}, {0, c, s}, {0, -s, c}}}; return o; }
static c3m c3_ry(float a) { float c = cosf(a), s = sinf(a); c3m o = {{{c, 0, -s}, {0, 1, 0}, {s, 0, c}}}; return o; }
static c3m c3_rz(float a) { float c = cosf(a), s = sinf(a); c3m o = {{{c, s, 0}, {-s, c, 0}, {0, 0, 1}}}; return o; }
static c3m c3_euler(float y, float x, float z) { c3m a = c3_ry(y), b = c3_rx(x), c = c3_rz(z); a = c3_nhan(&a, &b); return c3_nhan(&a, &c); }
static float c3_dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float c3_chuanh(float *a) { float l = sqrtf(c3_dot(a, a)); if (l > 1e-8f) { a[0] /= l; a[1] /= l; a[2] /= l; } return l; }
static void c3_cheo(const float *a, const float *b, float *o) { float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0]; o[0] = x; o[1] = y; o[2] = z; }
/* khung toa do tu huong u va mat phang chua n */
static c3m c3_khungtd(const float *u, const float *n) { c3m o; memcpy(o.c[0], u, 12); c3_chuanh(o.c[0]); c3_cheo(o.c[0], n, o.c[2]); if (c3_chuanh(o.c[2]) < 1e-5f) { float t[3] = {.3f, .1f, 1}; c3_cheo(o.c[0], t, o.c[2]); c3_chuanh(o.c[2]); } c3_cheo(o.c[2], o.c[0], o.c[1]); return o; }
static c3m c3_doi_khung(const c3m *a, const c3m *b) { c3m t; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) t.c[i][j] = a->c[j][i]; return c3_nhan(b, &t); }    /* b a^T : dua khung a ve khung b */
/* IK 2 khuc: khop a (da co p), b, c ; dich T ; cuc V (huong khuyu / goi gap ve) */
static void c3_ik(const c3nguoi *M, c3bx *B, int a, int b, int c, const float *T, const float *V) {
    const c3xuong *X = M->x; float u0[3] = {X[b].x - X[a].x, X[b].y - X[a].y, X[b].z - X[a].z}, l0[3] = {X[c].x - X[b].x, X[c].y - X[b].y, X[c].z - X[b].z}, L1 = sqrtf(c3_dot(u0, u0)), L2 = sqrtf(c3_dot(l0, l0)), *S = B[a].p, d[3] = {T[0] - S[0], T[1] - S[1], T[2] - S[2]}, L = c3_chuanh(d);
    float Lm = (L1 + L2) * .9985f, Ln = fabsf(L1 - L2) * 1.02f + .001f; if (L > Lm) L = Lm; if (L < Ln) L = Ln;
    float e[3], h = (L1 * L1 + L * L - L2 * L2) / (2 * L), r = L1 * L1 - h * h, k = c3_dot(V, d); r = r > 0 ? sqrtf(r) : 0; for (int i = 0; i < 3; i++) e[i] = V[i] - d[i] * k; c3_chuanh(e);
    float E[3], C[3], u[3], l[3], n[3], n0[3]; for (int i = 0; i < 3; i++) { E[i] = S[i] + d[i] * h + e[i] * r; C[i] = S[i] + d[i] * L; u[i] = E[i] - S[i]; l[i] = C[i] - E[i]; } c3_cheo(d, e, n);
    /* mat phang goc cua tay / chan luc nghi: gap ve cung phia (tay: khuyu ra sau, chan: goi ra truoc) */
    float cuc0[3] = {0, 0, c < 10 ? -1.0f : 1.0f}, tong[3] = {u0[0] + l0[0], u0[1] + l0[1], u0[2] + l0[2]}; c3_cheo(tong, cuc0, n0); c3_chuanh(n0);
    c3m f0 = c3_khungtd(u0, n0), f1 = c3_khungtd(u, n); B[a].r = c3_doi_khung(&f0, &f1); f0 = c3_khungtd(l0, n0); f1 = c3_khungtd(l, n); B[b].r = c3_doi_khung(&f0, &f1); memcpy(B[b].p, E, 12); memcpy(B[c].p, C, 12);
}
static void c3_con(const c3nguoi *M, c3bx *B, int i, const c3m *r) {     /* khop con theo cha, xoay them r (cuc bo) */
    int c = M->x[i].cha; float d[3] = {M->x[i].x - M->x[c].x, M->x[i].y - M->x[c].y, M->x[i].z - M->x[c].z}, o[3]; c3_ap(&B[c].r, d, o); for (int k = 0; k < 3; k++) B[i].p[k] = B[c].p[k] + o[k]; B[i].r = r ? c3_nhan(&B[c].r, r) : B[c].r;
}
/* ---- trang thai lien tuc cua tung nhan vat (theo cho 0..63) */
enum { D_THUONG, D_LAN, D_CHET, D_DU, D_ROI, D_MUNG };
typedef struct {
    int song, loai, tex, sung, tt; float gt2, x, y, z, ngam, doc, tg, co, ban;       /* tu Java moi khung: ngam = huong sung, doc = ngang len xuong, tg = giay o trang thai, ban = 1 vua no sung -> 0 */
    float vx, vz, v, pha, mat, wchay, wngam, toc, toc2, khan, khan2, giat, lx, lz, nghieng, gt; int moi;
    c3bx B[28]; float nong[3], dau[3]; float goc[3]; int thay; float xa;
} c3vai;
#define C3_NVAI 80
static c3vai c3_vai[C3_NVAI]; static int c3_dsv[C3_NVAI], c3_nds2; static float c3_dt;
static float c3_gocgan(float a) { while (a > C3_PI) a -= 2 * C3_PI; while (a < -C3_PI) a += 2 * C3_PI; return a; }
static float c3_em(float a, float b, float x) { x = (x - a) / (b - a); x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
static float c3_tien(float a, float b, float k) { k *= c3_dt; return a + (b - a) * (k > 1 ? 1 : k); }
/* nhip chan: pha 0..1 -> doi doc theo huong chay, nhac len, nghieng ban chan */
static void c3_nhip(float f, float be, float *doc, float *cao, float *nga, float nhac) {
    f -= floorf(f); if (f < be) { float t = f / be; *doc = .5f - t; *cao = .10f * c3_em(.62f, 1, t) * (nhac > .1f ? 1 : .6f); *nga = -.25f * (1 - c3_em(0, .22f, t)) + .75f * c3_em(.60f, 1, t); }
    else { float t = (f - be) / (1 - be), s = t * t * (3 - 2 * t); *doc = -.5f + s; *cao = .10f * (1 - c3_em(0, .4f, t)) + nhac * sinf(C3_PI * powf(t, .80f)) ; *nga = .75f + (nhac * 1.5f) * sinf(C3_PI * t) * .8f - 1.0f * s; }
}
/* dang linh: tinh B[] trong khong gian nhan vat (mat +z, goc giua 2 ban chan) */
static void c3_dang_linh(const c3nguoi *M, c3vai *S) {
    c3bx *B = S->B; const c3xuong *X = M->x; float v = S->v, w = c3_em(.15f, 1.2f, v), ch = c3_em(2.2f, 4.6f, v), f = S->pha, t = K.t + S->lx * 1.7f, hx = 0, hz = 1, dai = 0, th = sinf(t * 1.9f);
    float bx = S->vx, bz = S->vz, m = S->mat, c = cosf(m), s = sinf(m), l = sqrtf(bx * bx + bz * bz) + 1e-5f; hx = (bx * c - bz * s) / l; hz = (bx * s + bz * c) / l;       /* huong chay trong he nhan vat */
    float be = .62f - .32f * ch, T = 1.02f - .42f * ch, lui = hz < -.25f ? -1.0f : 1.0f, goc = w > 0 ? atan2f(hx * lui, hz * lui) : 0; if (goc > .85f) goc = .85f; if (goc < -.85f) goc = -.85f; dai = v * be * T; if (dai > 1.08f) dai = 1.08f;
    float lan = S->tt == D_LAN ? S->tg / .62f : 2, thap = S->co * .26f, xl = 0; if (lan < 1) { xl = -2 * C3_PI * c3_em(.05f, .95f, lan); thap = .50f * sinf(C3_PI * c3_em(0, 1, lan)); }
    float ngam = S->wngam, hy = goc * .62f * w, nh = (.030f + .022f * ch) * w * cosf(4 * C3_PI * f + .7f), cao = X[0].y - .012f - (.030f + .035f * ch) * w - thap + nh + .004f * th * (1 - w);
    float nga = (.06f + .16f * ch) * w * hz + .05f * S->co, lech = -(.03f + .08f * ch) * w * hx + S->nghieng;
    c3m r = c3_euler(hy + .13f * w * sinf(2 * C3_PI * f), nga * .55f, lech * .6f + .035f * w * sinf(2 * C3_PI * f)); B[0].r = r; B[0].p[0] = .016f * w * sinf(2 * C3_PI * f) + .008f * sinf(t * .7f) * (1 - w); B[0].p[1] = cao; B[0].p[2] = -.02f * w - .05f * S->co + X[0].z;
    float dy = -hy, pit = -S->doc; r = c3_euler(dy * .5f - .10f * w * sinf(2 * C3_PI * f), nga * .30f + pit * .16f * ngam + .010f * th, lech * .3f); c3_con(M, B, 1, &r); r = c3_euler(dy * .5f - .10f * w * sinf(2 * C3_PI * f) - .16f * ngam, nga * .22f + pit * .30f * ngam + .012f * th - .05f * S->giat, lech * .2f); c3_con(M, B, 2, &r);
    /* dau nhin theo sung */
    r = c3_euler(.16f * ngam + .10f * sinf(t * .31f) * (1 - ngam) * (1 - w), -nga * .9f + pit * .45f + .06f * ngam, -lech * .8f); c3_con(M, B, 3, &r);
    /* chan */
    float nhac = .10f * w + .20f * ch;
    for (int k = 0; k < 2; k++) {
        int a = k ? 13 : 10; c3_con(M, B, a, 0); float d, cc, ng; c3_nhip(f + (k ? .5f : 0), be, &d, &cc, &ng, nhac); float A[3] = {X[a + 2].x * (1 + .10f * (1 - w) + .25f * S->co) , X[a + 2].y, X[a + 2].z + (k ? -.06f : .05f) * (1 - w) * (.6f + ngam)}, dd = d * dai * w; A[0] = A[0] * (1 - .35f * ch) + hx * dd; A[2] += hz * dd + .03f * w; A[1] += cc * w; ng *= w * lui;
        if (lan < 1) { float q = c3_em(0, .25f, lan) * (1 - c3_em(.75f, 1, lan)); A[0] = A[0] * .9f; A[1] += .16f * q; A[2] += .10f * q; }
        if (S->tt == D_DU || S->tt == D_ROI) { float q = S->tt == D_DU ? .16f : -.38f; A[0] = X[a + 2].x * (S->tt == D_DU ? 1.0f : 2.2f); A[1] = cao - (S->tt == D_DU ? .74f : .66f) + .02f * sinf(t * 2 + k * 2); A[2] = q + .06f * sinf(t * 1.7f + k * 2.4f); ng = S->tt == D_DU ? .7f : 1.1f; }
        float V[3] = {sinf(hy * .8f) + (k ? .12f : -.12f), 0, cosf(hy * .8f)}; c3_ik(M, B, a, a + 1, a + 2, A, V); c3m q = c3_euler(hy * .75f + (k ? .10f : -.10f) * (1 - ch), ng, 0); B[a + 2].r = q;
    }
    /* sung: 2 the - bung sung chay (cheo truoc nguc) va ngam ban */
    float P1[3] = {.085f, -.165f, .185f}, P2[3] = {.115f, .055f, .235f}, G[3], gn = ngam, ra; c3m R1 = c3_euler(.62f + .10f * sinf(2 * C3_PI * f) * w, .52f + .06f * cosf(4 * C3_PI * f) * w, .30f), Rg; (void)ra;
    for (int i = 0; i < 3; i++) G[i] = P1[i] + (P2[i] - P1[i]) * gn; G[2] -= .055f * S->giat; G[1] += .010f * S->giat + .012f * w * cosf(4 * C3_PI * f + 1.1f) * (1 - .6f * gn) - .006f * th; G[0] += .010f * w * sinf(2 * C3_PI * f);
    float g2[3]; c3_ap(&B[2].r, G, g2); for (int i = 0; i < 3; i++) G[i] = B[2].p[i] + g2[i]; G[1] += (X[2].y - 1.24f);
    c3m Rn = c3_euler(0, pit - .035f * S->giat, 0); R1 = c3_nhan(&B[2].r, &R1); { float fz[3], up[3]; for (int i = 0; i < 3; i++) { fz[i] = R1.c[2][i] * (1 - gn) + Rn.c[2][i] * gn; up[i] = R1.c[1][i] * (1 - gn) + Rn.c[1][i] * gn; } c3_chuanh(fz); c3_cheo(up, fz, Rg.c[0]); c3_chuanh(Rg.c[0]); c3_cheo(fz, Rg.c[0], Rg.c[1]); memcpy(Rg.c[2], fz, 12); }
    float tp[3] = {0, -.050f, -.010f}, tt[3] = {0, -.028f, .285f}, HR[3], HL[3], q3[3]; int co_sung = S->sung >= 0;
    c3_ap(&Rg, tp, q3); for (int i = 0; i < 3; i++) HR[i] = G[i] + q3[i]; c3_ap(&Rg, tt, q3); for (int i = 0; i < 3; i++) HL[i] = G[i] + q3[i];
    c3_con(M, B, 7, 0); c3_con(M, B, 4, 0); float VR[3] = {.75f, -.75f, -.35f}, VL[3] = {-.70f, -.85f, -.10f};
    if (S->tt == D_DU || S->tt == D_ROI) { float q = S->tt == D_DU; HR[0] = q ? .30f : .62f; HR[1] = cao + (q ? .92f : .30f) + .02f * sinf(t * 2.3f); HR[2] = q ? .06f : .20f; HL[0] = -HR[0]; HL[1] = HR[1] - .01f; HL[2] = HR[2]; co_sung = 0; VR[2] = VL[2] = q ? -.2f : -.8f; VR[1] = VL[1] = q ? -1 : .1f; }
    if (S->tt == D_MUNG) { float q = fabsf(sinf(t * 5)); HR[0] = .32f; HR[1] = cao + .85f + .12f * q; HR[2] = .10f; HL[0] = -.34f; HL[1] = cao + .80f + .12f * q; HL[2] = .10f; co_sung = 0; }
    for (int lap = 0; lap < 2; lap++) for (int k = 0; k < 2; k++) { int a = k ? 7 : 4; float *H = k ? HR : HL, T3[3]; if (lap == 0) { float d[3] = {B[a].p[0] - H[0], B[a].p[1] - H[1], B[a].p[2] - H[2]}; c3_chuanh(d); for (int i = 0; i < 3; i++) T3[i] = H[i] + d[i] * .055f; } else { float d[3]; for (int i = 0; i < 3; i++) d[i] = B[a + 1].p[i] - B[a + 2].p[i]; c3_chuanh(d); for (int i = 0; i < 3; i++) T3[i] = H[i] + d[i] * .060f; } c3_ik(M, B, a, a + 1, a + 2, T3, k ? VR : VL); B[a + 2].r = B[a + 1].r; }
    B[18].r = Rg; memcpy(B[18].p, G, 12); S->thay = co_sung;
    /* khan + toc: tre theo toc do, bay phap phoi */
    r = c3_euler(.10f * sinf(t * 6.3f) * (.35f + .65f * ch) + .16f * S->toc2, -(.42f - .40f * c3_em(.5f, 5, v)) + .10f * sinf(t * 9.1f) * (.25f + .75f * ch) + S->khan, .05f * sinf(t * 5)); c3_con(M, B, 16, &r); if (M->nb > 17) { r = c3_euler(.06f * sinf(t * 4.1f) * ch, .10f + .10f * v * .5f + .07f * sinf(4 * C3_PI * f + .5f) * w + S->khan * .8f, .10f * S->toc2 + .05f * sinf(2 * C3_PI * f) * w); c3_con(M, B, 17, &r); }
    if (S->tt == D_LAN && lan < 1) { float o[3] = {0, .56f, 0}; c3m q = c3_rx(-xl); for (int i = 0; i < 19; i++) { float d[3] = {B[i].p[0] - o[0], B[i].p[1] - o[1], B[i].p[2] - o[2]}, e[3]; c3_ap(&q, d, e); for (int k = 0; k < 3; k++) B[i].p[k] = e[k] + o[k]; B[i].r = c3_nhan(&q, &B[i].r); } }
    if (S->tt == D_CHET || S->tt == D_ROI) { float a, o[3] = {0, .10f, 0}; if (S->tt == D_CHET) { float q = S->tg / .75f; q = q > 1 ? 1 : q; a = -1.50f * q * q * (1 - .10f * sinf(q * C3_PI)); o[1] = .13f * c3_em(0, 1, q); } else a = 1.25f, o[1] = .9f; c3m q = c3_rx(a); for (int i = 0; i < 19; i++) { float d[3] = {B[i].p[0], B[i].p[1] - (S->tt == D_ROI ? .9f : 0), B[i].p[2]}, e[3]; c3_ap(&q, d, e); for (int k = 0; k < 3; k++) B[i].p[k] = e[k] + (k == 1 ? o[1] : 0); B[i].r = c3_nhan(&q, &B[i].r); } }
}
/* ---- dua dinh len man: tron 2 xuong, chieu sang ; ghi vao q->v tu g */
static void c3_ve_da(int l, const c3nguoi *m, const c3bx *B, const float *goc, float yaw, float ti, int tex, float sang, float do_, int bong) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int n = m->nv, g0 = q->nv; if (n > C3_MAXV || g0 + n + 200 > q->mv) return;
    c3f4 MX[28][4], MB[28][4]; float NL[28][4], cy = cosf(yaw), sy = sinf(yaw), k = ti / 400; float xa = 0;
    for (int b = 0; b < m->nb; b++) {     /* xuong: he nhan vat -> the gioi -> may nhin / ban do bong */
        const c3bx *x = B + b; float J[3] = {m->x[b].x, m->x[b].y, m->x[b].z}, o[3], P[3]; c3_ap(&x->r, J, o); for (int i = 0; i < 3; i++) P[i] = (x->p[i] - o[i]) * ti; float wx = goc[0] + P[0] * cy + P[2] * sy, wy = goc[1] + P[1], wz = goc[2] - P[0] * sy + P[2] * cy;
        for (int c = 0; c < 3; c++) { float a = x->r.c[c][0], e = x->r.c[c][1], f = x->r.c[c][2], X = (a * cy + f * sy) * k, Y = e * k, Z = (-a * sy + f * cy) * k; c3f4 u = C3_COT(X, Y, Z), v = C3_COTB(X, Y, Z); MX[b][c] = u; MB[b][c] = v; NL[b][c] = (X * C3_NANG[0] + Y * C3_NANG[1] + Z * C3_NANG[2]) / (k * 127); }
        float ddx = wx - K.C[0], ddy = wy - K.C[1], ddz = wz - K.C[2], bx = wx - K.sm[0], by = wy - K.sm[1], bz = wz - K.sm[2]; c3f4 u = C3_COT(ddx, ddy, ddz), v = C3_COTB(bx, by, bz); v[0] += C3_BN * .5f; v[1] += C3_BN * .5f; v[2] += 32768.0f; MX[b][3] = u; MB[b][3] = v;
    }
    { float a = goc[0] - K.C[0], b = goc[1] - K.C[1], c = goc[2] - K.C[2]; xa = sqrtf(a * a + b * b + c * c); } float f0 = c3_mu(xa) * 64, S8 = 8192 * sang; const c3dn *v = m->v; c3v *o = q->v + g0;
    /* xoay ny: chi can thanh phan y cua truc xuong */
    for (int i = 0; i < n; i++, v++, o++) {
        float px = v->p[0], py = v->p[1], pz = v->p[2], w0 = v->w * (1 / 255.0f), w1 = 1 - w0; int a = v->b0, b = v->b1; c3f4 p = MX[a][3] + MX[a][0] * px + MX[a][1] * py + MX[a][2] * pz, s = MB[a][3] + MB[a][0] * px + MB[a][1] * py + MB[a][2] * pz;
        float nl = NL[a][0] * v->n[0] + NL[a][1] * v->n[1] + NL[a][2] * v->n[2], ny = (B[a].r.c[0][1] * v->n[0] + B[a].r.c[1][1] * v->n[1] + B[a].r.c[2][1] * v->n[2]) * (1 / 127.0f);
        if (v->w < 254) { p = p * w0 + (MX[b][3] + MX[b][0] * px + MX[b][1] * py + MX[b][2] * pz) * w1; s = s * w0 + (MB[b][3] + MB[b][0] * px + MB[b][1] * py + MB[b][2] * pz) * w1; nl = nl * w0 + (NL[b][0] * v->n[0] + NL[b][1] * v->n[1] + NL[b][2] * v->n[2]) * w1; ny = ny * w0 + (B[b].r.c[0][1] * v->n[0] + B[b].r.c[1][1] * v->n[1] + B[b].r.c[2][1] * v->n[2]) * (1 / 127.0f) * w1; }
        o->x = p[0]; o->y = p[1]; o->z = p[2]; o->u = v->uv[0] * (1.0f / 1024); o->v = v->uv[1] * (1.0f / 1024); o->s = s[0]; o->t = s[1]; o->d = s[2]; o->f = f0;
        float t = ny * .5f + .5f, su = nl * .86f + .14f; if (su < 0) su = 0; for (int j = 0; j < 3; j++) { float A = (c3_mt_duoi[j] + (c3_mt_tren[j] - c3_mt_duoi[j]) * t) * S8, N = A + c3_mau_nang[j] * su * S8; if (do_ > 0) { float d = (j == 2 ? 15000 : 2600); A += (d - A) * do_; N += (d - N) * do_; } o->a[j] = A > 16440 ? 16440 : A; o->n[j] = N > 16440 ? 16440 : N; }
    }
    q->nv += n; c3_chieu_luoi(q, g0, n, h);
    for (int i = 0; i < m->nh; i++) { const c3nhom *b = m->h + i; int tx = tex >= 0 && !(b->hai & 4) ? tex : b->tex; const uint16_t *t = m->t + b->dau * 3; if (b->hai & 2) { for (uint32_t j = 0; j < b->so * 3; j++) { c3v *e = q->v + g0 + t[j]; for (int c = 0; c < 3; c++) e->a[c] = e->n[c] = 10400; } } for (uint32_t j = 0; j < b->so; j++, t += 3) c3_tg(q, h, g0, t[0], t[1], t[2], c3_tex[tx].thung ? V_LO : V_DAC, tx, tx, bong, b->hai & 1); }
}
/* bong do cua mo hinh co xuong */
static void c3_bong_da(int l, const c3nguoi *m, const c3bx *B, const float *goc, float yaw, float ti) {
    static __thread float V[C3_MAXV][5]; float cy = cosf(yaw), sy = sinf(yaw), k = ti / 400; c3f4 MB[28][4]; if (m->nv > C3_MAXV) return;
    for (int b = 0; b < m->nb; b++) { const c3bx *x = B + b; float J[3] = {m->x[b].x, m->x[b].y, m->x[b].z}, o[3], P[3]; c3_ap(&x->r, J, o); for (int i = 0; i < 3; i++) P[i] = (x->p[i] - o[i]) * ti; float bx = goc[0] + P[0] * cy + P[2] * sy - K.sm[0], by = goc[1] + P[1] - K.sm[1], bz = goc[2] - P[0] * sy + P[2] * cy - K.sm[2];
        for (int c = 0; c < 3; c++) { float a = x->r.c[c][0], e = x->r.c[c][1], f = x->r.c[c][2], X = (a * cy + f * sy) * k, Y = e * k, Z = (-a * sy + f * cy) * k; c3f4 v = C3_COTB(X, Y, Z); MB[b][c] = v; } c3f4 v = C3_COTB(bx, by, bz); v[0] += C3_BN * .5f; v[1] += C3_BN * .5f; v[2] += 32768.0f; MB[b][3] = v; }
    const c3dn *v = m->v; for (int i = 0; i < m->nv; i++, v++) { int a = v->b0, b = v->b1; float w0 = v->w * (1 / 255.0f), px = v->p[0], py = v->p[1], pz = v->p[2]; c3f4 s = MB[a][3] + MB[a][0] * px + MB[a][1] * py + MB[a][2] * pz; if (v->w < 254) s = s * w0 + (MB[b][3] + MB[b][0] * px + MB[b][1] * py + MB[b][2] * pz) * (1 - w0); V[i][0] = s[0]; V[i][1] = s[1]; V[i][2] = s[2]; }
    for (int i = 0; i < m->nt; i++) c3_bt(&c3_kho[l], V[m->t[i * 3]], V[m->t[i * 3 + 1]], V[m->t[i * 3 + 2]], -1);
}
/* sung: mo hinh dung yen (c3_mh 40 + loai), dat theo B[18] */
#define C3_SUNG 40
static void c3_ve_sung(int l, const c3vai *S, int bong) {
    const c3mh *m = &c3_mh[C3_SUNG + S->sung]; if (S->sung < 0 || !m->nv) return; c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int n = m->nv, g0 = q->nv; if (g0 + n + 100 > q->mv) return; const c3bx *x = &S->B[18]; float cy = cosf(S->mat), sy = sinf(S->mat), k = 1 / 400.0f;
    float wx = S->x + x->p[0] * cy + x->p[2] * sy - K.C[0], wy = S->y + x->p[1] - K.C[1], wz = S->z - x->p[0] * sy + x->p[2] * cy - K.C[2]; c3f4 M4[3], T = C3_COT(wx, wy, wz); float N3[3], NY[3]; for (int c = 0; c < 3; c++) { float a = x->r.c[c][0], e = x->r.c[c][1], f = x->r.c[c][2], X = (a * cy + f * sy), Y = e, Z = (-a * sy + f * cy); c3f4 u = C3_COT(X * k, Y * k, Z * k); M4[c] = u; N3[c] = (X * C3_NANG[0] + Y * C3_NANG[1] + Z * C3_NANG[2]) / 127; NY[c] = Y / 127; }
    c3v bv; c3_toaBong(&bv, S->x + x->p[0] * cy + x->p[2] * sy, S->y + x->p[1] + .10f, S->z - x->p[0] * sy + x->p[2] * cy); float f0 = c3_mu(S->xa) * 64; const c3dinh *v = m->v; c3v *o = q->v + g0;
    for (int i = 0; i < n; i++, v++, o++) { c3f4 p = T + M4[0] * (float)v->p[0] + M4[1] * (float)v->p[1] + M4[2] * (float)v->p[2]; o->x = p[0]; o->y = p[1]; o->z = p[2]; o->u = v->uv[0] * (1.0f / 1024); o->v = v->uv[1] * (1.0f / 1024); o->s = bv.s; o->t = bv.t; o->d = bv.d + 40; o->f = f0; float nl = N3[0] * v->n[0] + N3[1] * v->n[1] + N3[2] * v->n[2], ny = NY[0] * v->n[0] + NY[1] * v->n[1] + NY[2] * v->n[2], t = ny * .5f + .5f; nl = nl < 0 ? 0 : nl; for (int j = 0; j < 3; j++) { float A = (c3_mt_duoi[j] + (c3_mt_tren[j] - c3_mt_duoi[j]) * t) * 8900, N = A + c3_mau_nang[j] * nl * 8900; o->a[j] = A; o->n[j] = N > 16440 ? 16440 : N; } }
    q->nv += n; c3_chieu_luoi(q, g0, n, h); for (int i = 0; i < m->nh; i++) { const c3nhom *b = m->h + i; const uint16_t *t = m->t + b->dau * 3; if (b->hai & 2) for (uint32_t j = 0; j < b->so * 3; j++) { c3v *e = q->v + g0 + t[j]; for (int c = 0; c < 3; c++) e->a[c] = e->n[c] = 11500 + 3000 * S->giat; } for (uint32_t j = 0; j < b->so; j++, t += 3) c3_tg(q, h, g0, t[0], t[1], t[2], V_DAC, b->tex, b->tex, bong, b->hai & 1); }
}
static float c3_doi_mau(const c3vai *S) { return S->tt == D_CHET ? 0 : S->gt; }
/* ================================================================== nhan vat cua game dung noi 3D
 * Java ve tung lop do (dau, toc, ao, quan, canh) cua nguoi choi vao 1 anh ngoai man hinh (o 64 x 72 diem logic, chan o (32, 64)), may o day
 * phong thanh khoi: do day tinh tu khoang cach toi mep hinh -> dau tron, than day ; mat sau: toc phu kin mat. Moi nguoi 1 hoa tiet 512 x 512. */
#define C3_NAV 24
#define C3_TEXAV 128                 /* hoa tiet nguoi: 128 + cho ; canh: 160 + cho */
#define C3_TEXCANH 160
#define C3_DL .0345f                 /* 1 diem logic = met */
enum { P_DAU, P_AO0, P_AO7, P_AO8, P_QUAN0, P_QUAN1, P_QUAN2, P_HET };
typedef struct { float p[3], uv[2], uvs[2], n[3]; } c3da;        /* uv mat truoc, uvs mat sau */
typedef struct { int nv, nt, tren; c3da *v; uint16_t *t; float x0, y0, x1, y1; } c3phan;
typedef struct { int co, canh; c3phan p[P_HET]; float cx0, cy0, cx1, cy1; float cao; } c3av; static c3av c3_avt[C3_NAV];
static const float c3_oav[P_HET][8] = {   /* o nguon, x0 y0 x1 y1 (logic trong o), vi tri + co trong hoa tiet (px) */
    {0, 2, 4, 62, 62, 0, 0, 256}, {3, 10, 30, 54, 67, 0, 256, 152}, {4, 10, 30, 54, 67, 160, 256, 152}, {5, 10, 30, 54, 67, 320, 256, 152}, {6, 12, 44, 52, 68, 0, 392, 190}, {7, 12, 44, 52, 68, 170, 392, 0}, {8, 12, 44, 52, 68, 340, 392, 0}};
static inline float c3_kf(float v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
/* lay mau nguon (nhan truoc) tai x y (px nguon) */
static void c3_nguon(const uint32_t *a, int w, int h, float x, float y, float *o) {
    x -= .5f; y -= .5f; int i = (int)floorf(x), j = (int)floorf(y); float fx = x - i, fy = y - j; o[0] = o[1] = o[2] = o[3] = 0;
    for (int b = 0; b < 2; b++) for (int c = 0; c < 2; c++) { int X = i + c, Y = j + b; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; uint32_t p = a[(size_t)Y * w + X]; float k = (c ? fx : 1 - fx) * (b ? fy : 1 - fy), al = (p >> 24) * k; o[3] += al; al /= 255; o[0] += (p & 255) * al; o[1] += (p >> 8 & 255) * al; o[2] += (p >> 16 & 255) * al; }
}
static void c3_lan_mau(uint32_t *t, int W, int x0, int y0, int w, int h, int lan) {      /* keo mau ra vung trong suot */
    for (int k = 0; k < lan; k++) { int co = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) { uint32_t *p = t + (size_t)y * W + x; if (*p & 0xFFFFFF || *p >> 24) continue; int r = 0, g = 0, b = 0, n = 0; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { int X = x + i, Y = y + j; if (X < x0 || Y < y0 || X >= x0 + w || Y >= y0 + h) continue; uint32_t q = t[(size_t)Y * W + X]; if ((q >> 24) >= 2 || (q >> 24) == 1) { r += q >> 16 & 255; g += q >> 8 & 255; b += q & 255; n++; } } if (n) { *p = 0x02000000u | (uint32_t)(r / n) << 16 | (uint32_t)(g / n) << 8 | (uint32_t)(b / n); co = 1; } } for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) { uint32_t *p = t + (size_t)y * W + x; if ((*p >> 24) == 2) *p = (*p & 0xFFFFFF) | 0x01000000u; } if (!co) break; }
}
static void c3_phong_khoi(c3phan *P, const uint32_t *t, int W, int X0, int Y0, int w, int h, float lx0, float ly0, float lx1, float ly1, float R, float day, float o_, int Xs, int Ys) {
    /* khoang cach toi mep (chamfer 3-4), tinh o 1/2 co */
    int a = w / 2, b = h / 2; float *d = (float *)malloc((size_t)a * b * 8), *z = d + a * b, dv = (lx1 - lx0) / a; 
    for (int j = 0; j < b; j++) for (int i = 0; i < a; i++) d[j * a + i] = (t[(size_t)(Y0 + j * 2) * W + X0 + i * 2] >> 24) > 110 && i > 0 && j > 0 && i < a - 1 && j < b - 1 ? 1e6f : 0;
    for (int j = 1; j < b; j++) for (int i = 1; i < a - 1; i++) { float *q = d + j * a + i, m = *q; if (m > 0) { if (q[-1] + 1 < m) m = q[-1] + 1; if (q[-a] + 1 < m) m = q[-a] + 1; if (q[-a - 1] + 1.4f < m) m = q[-a - 1] + 1.4f; if (q[-a + 1] + 1.4f < m) m = q[-a + 1] + 1.4f; *q = m; } }
    for (int j = b - 2; j >= 0; j--) for (int i = a - 2; i > 0; i--) { float *q = d + j * a + i, m = *q; if (m > 0) { if (q[1] + 1 < m) m = q[1] + 1; if (q[a] + 1 < m) m = q[a] + 1; if (q[a - 1] + 1.4f < m) m = q[a - 1] + 1.4f; if (q[a + 1] + 1.4f < m) m = q[a + 1] + 1.4f; *q = m; } }
    for (int i = 0; i < a * b; i++) { float q = d[i] * dv / R; q = q > 1 ? 1 : q; z[i] = day * sqrtf(1 - (1 - q) * (1 - q)); }
    int bk = (int)(1.7f / dv); if (bk < 1) bk = 1; float *u = (float *)malloc((size_t)(a > b ? a : b) * 4);
    for (int lap = 0; lap < 2; lap++) { for (int j = 0; j < b; j++) { float s = 0; float *q = z + j * a; for (int i = -bk; i < a; i++) { if (i + bk < a) s += q[i + bk]; if (i - bk - 1 >= 0) s -= q[i - bk - 1]; if (i >= 0) u[i] = s / (2 * bk + 1); } memcpy(q, u, (size_t)a * 4); } for (int i = 0; i < a; i++) { float s = 0; for (int j = -bk; j < b; j++) { if (j + bk < b) s += z[(j + bk) * a + i]; if (j - bk - 1 >= 0) s -= z[(j - bk - 1) * a + i]; if (j >= 0) u[j] = s / (2 * bk + 1); } for (int j = 0; j < b; j++) z[j * a + i] = u[j]; } }
    int nx = (int)((lx1 - lx0) / o_ + .5f), ny = (int)((ly1 - ly0) / o_ + .5f); free(P->v); free(P->t); P->v = (c3da *)malloc((size_t)(nx + 1) * (ny + 1) * sizeof(c3da)); P->t = (uint16_t *)malloc((size_t)nx * ny * 12); P->nv = (nx + 1) * (ny + 1); P->nt = 0; P->x0 = 99; P->x1 = -99; P->y0 = 99; P->y1 = -99;
#define ZM(i, j) z[((j) < 0 ? 0 : (j) >= b ? b - 1 : (j)) * a + ((i) < 0 ? 0 : (i) >= a ? a - 1 : (i))]
    for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { c3da *v = P->v + j * (nx + 1) + i; float fx = (float)i / nx, fy = (float)j / ny; int px = (int)(fx * (a - 1)), py = (int)(fy * (b - 1)), e = bk + 1; float gx = (ZM(px + e, py) - ZM(px - e, py)) / (2 * e * dv), gy = (ZM(px, py + e) - ZM(px, py - e)) / (2 * e * dv), n = 1 / sqrtf(1 + gx * gx + gy * gy);
        v->p[0] = lx0 + fx * (lx1 - lx0) - 32; v->p[1] = 64 - (ly0 + fy * (ly1 - ly0)); v->p[2] = ZM(px, py); v->uv[0] = (X0 + .5f + fx * (w - 1)) / W; v->uv[1] = (Y0 + .5f + fy * (h - 1)) / W; v->uvs[0] = (Xs + .5f + fx * (w - 1)) / W; v->uvs[1] = (Ys + .5f + fy * (h - 1)) / W; v->n[0] = -gx * n; v->n[1] = gy * n; v->n[2] = n; }
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { int co = 0; for (int y = Y0 + j * h / ny; y < Y0 + (j + 1) * h / ny && !co; y++) for (int x = X0 + i * w / nx; x < X0 + (i + 1) * w / nx; x++) if ((t[(size_t)y * W + x] >> 24) > 100) { co = 1; break; } if (!co) continue; uint16_t q = (uint16_t)(j * (nx + 1) + i), *e = P->t + P->nt * 3; e[0] = q; e[1] = q + 1; e[2] = q + nx + 2; e[3] = q; e[4] = q + nx + 2; e[5] = q + nx + 1; P->nt += 2; c3da *v = P->v + q; if (v->p[0] < P->x0) P->x0 = v->p[0]; if (v[1].p[0] > P->x1) P->x1 = v[1].p[0]; if (v->p[1] > P->y1) P->y1 = v->p[1]; if (v[nx + 1].p[1] < P->y0) P->y0 = v[nx + 1].p[1]; }
    free(u); free(d);
}
/* tam: 9 o x 64 logic ngang, 72 cao, k diem anh / logic. cho 0..C3_NAV-1 */
static void c3_av_dat(int cho, const uint32_t *a, int w, int h, int k) {
    if (cho < 0 || cho >= C3_NAV) return; c3av *A = &c3_avt[cho]; const int W = 512; uint32_t *t = (uint32_t *)calloc((size_t)W * W, 4); float o[4];
    for (int f = 0; f < P_HET; f++) {
        const float *q = c3_oav[f]; int X = (int)q[5], Y = (int)q[6], rw = f == P_DAU ? 256 : f < P_QUAN0 ? 152 : 160, rh = f == P_DAU ? 256 : f < P_QUAN0 ? 128 : 96;
        for (int y = 0; y < rh; y++) for (int x = 0; x < rw; x++) { float lx = q[1] + (x + .5f) / rw * (q[3] - q[1]), ly = q[2] + (y + .5f) / rh * (q[4] - q[2]); c3_nguon(a, w, h, (q[0] * 64 + lx) * k, ly * k, o); if (o[3] < 1) continue; float g = 255 / o[3]; t[(size_t)(Y + y) * W + X + x] = (uint32_t)c3_kf(o[3]) << 24 | (uint32_t)c3_kf(o[2] * g) << 16 | (uint32_t)c3_kf(o[1] * g) << 8 | (uint32_t)c3_kf(o[0] * g); }
    }
    /* mat sau cua dau: o 1 = dau + toc khong mat mui, o 2 = chi toc / mu. Vung da mat -> mau toc lay doi xung */
    { const float *q = c3_oav[0]; double sr = 0, sg = 0, sb = 0, sn = 0; int x0 = 999, x1 = -1, y1 = -1; static __thread uint32_t H[256 * 256];
        for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) { float lx = q[1] + (x + .5f) / 256 * (q[3] - q[1]), ly = q[2] + (y + .5f) / 256 * (q[4] - q[2]); c3_nguon(a, w, h, (2 * 64 + lx) * k, ly * k, o); uint32_t p = 0; if (o[3] > 1) { float g = 255 / o[3]; p = (uint32_t)c3_kf(o[3]) << 24 | (uint32_t)c3_kf(o[2] * g) << 16 | (uint32_t)c3_kf(o[1] * g) << 8 | (uint32_t)c3_kf(o[0] * g); if (o[3] > 200) { sr += p >> 16 & 255; sg += p >> 8 & 255; sb += p & 255; sn++; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y > y1) y1 = y; } } H[y * 256 + x] = p; }
        int toc = sn > 900; int d0 = 999, d1 = -1, dx0 = 999, dx1 = -1; for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) { float lx = q[1] + (x + .5f) / 256 * (q[3] - q[1]), ly = q[2] + (y + .5f) / 256 * (q[4] - q[2]); c3_nguon(a, w, h, (64 + lx) * k, ly * k, o); uint32_t p = 0; if (o[3] > 1) { float g = 255 / o[3]; p = (uint32_t)c3_kf(o[3]) << 24 | (uint32_t)c3_kf(o[2] * g) << 16 | (uint32_t)c3_kf(o[1] * g) << 8 | (uint32_t)c3_kf(o[0] * g); if ((H[y * 256 + x] >> 24) < 60 && o[3] > 128) { if (y < d0) d0 = y; if (y > d1) d1 = y; if (x < dx0) dx0 = x; if (x > dx1) dx1 = x; } } t[(size_t)y * W + 256 + x] = p; }
        if (toc && d1 > d0) { int gay = d1 - (d1 - d0) / 6; float mr = (float)(sr / sn), mg = (float)(sg / sn), mb = (float)(sb / sn); (void)y1;
            for (int y = 0; y < gay; y++) for (int x = 0; x < 256; x++) { uint32_t hh = H[y * 256 + x]; int ah = hh >> 24; uint32_t *p = &t[(size_t)y * W + 256 + x]; if (ah > 230 || !(*p >> 24)) continue; int xg = x0 + x1 - x; uint32_t e = xg >= 0 && xg < 256 ? H[y * 256 + xg] : 0; float r, g, b, soc = .86f + .14f * sinf(x * .55f + sinf(y * .045f) * 3.0f) * (.6f + .4f * sinf(x * .19f)); float tv = (float)(y - d0) / (gay - d0 + 1); soc *= 1.0f - .22f * tv * tv; if ((e >> 24) > 200) { r = (e >> 16 & 255) * .55f + mr * .45f * soc; g = (e >> 8 & 255) * .55f + mg * .45f * soc; b = (e & 255) * .55f + mb * .45f * soc; } else { r = mr * soc; g = mg * soc; b = mb * soc; }
                float mk = 1; { float rang = gay - 7 + 6 * sinf(x * .42f) + 3 * sinf(x * 1.1f); if (y > rang) mk = 0; } if (mk <= 0) continue; float al = ah / 255.0f; r = (hh >> 16 & 255) * al + r * (1 - al); g = (hh >> 8 & 255) * al + g * (1 - al); b = (hh & 255) * al + b * (1 - al); *p = (*p & 0xFF000000u) | (uint32_t)c3_kf(r) << 16 | (uint32_t)c3_kf(g) << 8 | (uint32_t)c3_kf(b); } }
    }
    static const float DAY[P_HET][3] = {{12.5f, 12.0f, 3.5f}, {7.5f, 6.2f, 2.9f}, {7.5f, 6.2f, 2.9f}, {7.5f, 6.2f, 2.9f}, {5, 4.4f, 2.9f}, {5, 4.4f, 2.9f}, {5, 4.4f, 2.9f}};
    for (int f = 0; f < P_HET; f++) { const float *q = c3_oav[f]; int X = (int)q[5], Y = (int)q[6], rw = f == P_DAU ? 256 : f < P_QUAN0 ? 152 : 160, rh = f == P_DAU ? 256 : f < P_QUAN0 ? 128 : 96; c3_phong_khoi(&A->p[f], t, W, X, Y, rw, rh, q[1], q[2], q[3], q[4], DAY[f][0], DAY[f][1], DAY[f][2], f == P_DAU ? 256 : X, Y); }
    for (int f = 0; f < P_HET; f++) { const float *q = c3_oav[f]; int rw = f == P_DAU ? 512 : f < P_QUAN0 ? 152 : 160, rh = f == P_DAU ? 256 : f < P_QUAN0 ? 128 : 96; if (f == P_DAU) { c3_lan_mau(t, W, 0, 0, 256, 256, 10); c3_lan_mau(t, W, 256, 0, 256, 256, 10); } else c3_lan_mau(t, W, (int)q[5], (int)q[6], rw, rh, 10); }
    A->cao = A->p[P_DAU].y1 > 20 ? A->p[P_DAU].y1 : 44; c3_tex_dat(C3_TEXAV + cho, t, W, W, 1); A->co = 1;
}
/* canh: anh w x h (k diem / logic), (gx, gy) logic = goc canh trong anh */
static void c3_av_canh(int cho, const uint32_t *a, int w, int h, int k, float gx, float gy) {
    if (cho < 0 || cho >= C3_NAV) return; c3av *A = &c3_avt[cho]; int x0 = w, y0 = h, x1 = -1, y1 = -1; for (int y = 0; y < h; y += 2) for (int x = 0; x < w; x += 2) if ((a[(size_t)y * w + x] >> 24) > 20) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; } if (x1 <= x0) { A->canh = 0; return; }
    x0 -= 3; y0 -= 3; x1 += 3; y1 += 3; const int W = 256; uint32_t *t = (uint32_t *)calloc((size_t)W * W, 4); float o[4]; float sx = (float)(x1 - x0) / W, sy = (float)(y1 - y0) / W; int n = sx > 1.5f ? 2 : 1;
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { float s[4] = {0, 0, 0, 0}; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { c3_nguon(a, w, h, x0 + (x + (i + .5f) / n) * sx, y0 + (y + (j + .5f) / n) * sy, o); for (int c = 0; c < 4; c++) s[c] += o[c]; } for (int c = 0; c < 4; c++) s[c] /= n * n; if (s[3] < 1) continue; float g = 255 / s[3]; t[y * W + x] = (uint32_t)c3_kf(s[3]) << 24 | (uint32_t)c3_kf(s[2] * g) << 16 | (uint32_t)c3_kf(s[1] * g) << 8 | (uint32_t)c3_kf(s[0] * g); }
    c3_lan_mau(t, W, 0, 0, W, W, 8); c3_tex_dat(C3_TEXCANH + cho, t, W, W, 1); A->cx0 = (float)x0 / k - gx; A->cx1 = (float)x1 / k - gx; A->cy1 = gy - (float)y0 / k; A->cy0 = gy - (float)y1 / k; A->canh = 1;
}
/* dang: tinh khung cua dau, than, chan + sung. Dung S->B: 0 chan, 1 than, 2 dau, 3 canh, 18 sung ; S->khan = quay mat, khan2 = lat */
typedef struct { float th, sx, wsx; int truoc, phai, co; } c3quay; static c3quay c3_q[C3_NVAI];
static void c3_dang_av(int id, c3vai *S) {
    c3quay *Q = &c3_q[id]; float al = atan2f(K.C[0] - S->x, K.C[2] - S->z), huong = S->wngam > .1f || S->sung >= 0 && S->v < .4f ? S->ngam : S->v > .4f ? atan2f(S->vx, S->vz) : S->ngam; if (S->tt == D_LAN) huong = atan2f(S->vx, S->vz);
    float rel = c3_gocgan(huong - al), ca = cosf(rel), ph = sinf(huong) * -cosf(al) + cosf(huong) * sinf(al);     /* ph > 0: mat huong ve ben phai man */
    if (!Q->co) { Q->co = 1; Q->truoc = ca > 0; Q->phai = ph >= 0; Q->th = al + (Q->truoc ? 0 : C3_PI); Q->sx = 1; Q->wsx = 0; }
    if (ca > .12f) Q->truoc = 1; else if (ca < -.12f) Q->truoc = 0; float ng = S->loai == 100 ? .30f : .16f; if (ph > ng) Q->phai = 1; else if (ph < -ng) Q->phai = 0; if (!Q->truoc && ph < .30f && ph > -.30f && S->v < .4f) Q->phai = 1;
    float sx = Q->truoc == Q->phai ? 1.0f : -1.0f, lech = ph * .34f; if (lech > .34f) lech = .34f; if (lech < -.34f) lech = -.34f; float dich = al + (Q->truoc ? 0 : C3_PI) + (Q->truoc ? -lech : lech), d = c3_gocgan(dich - Q->th), b = 16 * c3_dt; Q->th = c3_gocgan(Q->th + d * (b > 1 ? 1 : b)); d = sx - Q->sx; b = 17 * c3_dt; if (d > b) d = b; if (d < -b) d = -b; Q->sx += d;
    S->mat = Q->th; c3bx *B = S->B; float v = S->v, w = c3_em(.15f, 1.0f, v), ch = c3_em(2.2f, 4.6f, v), f = S->pha, t = K.t + S->lx, s2 = sinf(4 * C3_PI * f), nh = fabsf(sinf(2 * C3_PI * f)), th = sinf(t * 2.3f), m = C3_DL, cy = cosf(Q->th), sy = sinf(Q->th);
    float fx = S->vx * cy - S->vz * sy, fz = S->vx * sy + S->vz * cy, nga = .030f * fz * w, ngh = -.030f * fx * w; if (nga > .24f) nga = .24f; if (nga < -.24f) nga = -.24f; if (ngh > .24f) ngh = .24f; if (ngh < -.24f) ngh = -.24f;
    float bay = (.030f + .075f * ch) * nh * w, lac = .085f * sinf(2 * C3_PI * f) * w, thap = S->co * .16f; c3m r = c3_euler(0, nga * .5f, lac * .5f); B[0].r = r; B[0].p[0] = 0; B[0].p[1] = bay; B[0].p[2] = 0;
    float ho = 13.5f * m; r = c3_euler(.10f * sinf(2 * C3_PI * f) * w, nga + (Q->truoc ? 1 : -1) * .05f * S->giat, ngh + lac * .7f + .012f * th * (1 - w)); B[1].r = r; float g[3] = {0, ho, 0}, o[3]; c3_ap(&B[0].r, g, o); for (int k = 0; k < 3; k++) B[1].p[k] = B[0].p[k] + o[k]; B[1].p[1] += .006f * th * (1 - w) - thap * .4f;
    float hd = 9.0f * m; g[1] = hd; c3_ap(&B[1].r, g, o); float doc = S->doc * (Q->truoc ? -.30f : .30f); r = c3_euler(0, nga * .3f + doc, ngh * .4f - lac * .6f + .03f * S->toc2 + .02f * sinf(t * 1.3f) * (1 - w)); B[2].r = r; for (int k = 0; k < 3; k++) B[2].p[k] = B[1].p[k] + o[k]; B[2].p[1] += -.020f * fabsf(s2) * w + .010f * sinf(t * 2.3f + .8f) * (1 - w) - thap * .5f;
    /* canh sau lung */
    g[0] = 0; g[1] = 1.0f * m; g[2] = -6.6f * m; c3_ap(&B[1].r, g, o); B[3].r = B[1].r; for (int k = 0; k < 3; k++) B[3].p[k] = B[1].p[k] + o[k];
    /* sung: chia dung huong ngam that, nam ben phia mat */
    float px = -15.5f * m * (Q->sx > 0 ? 1 : -1) * (.35f + .65f * fabsf(Q->sx)), pz = (Q->truoc ? 5.0f : -5.0f) * m; g[0] = px; g[1] = 3.2f * m; g[2] = pz; c3_ap(&B[1].r, g, o); for (int k = 0; k < 3; k++) o[k] += B[1].p[k]; float ay = c3_gocgan(S->ngam - Q->th), pd = S->doc, cp = cosf(pd), gz[3] = {sinf(ay) * cp, sinf(pd), cosf(ay) * cp}; float k0 = .10f - .10f * S->giat; for (int k = 0; k < 3; k++) B[18].p[k] = o[k] + gz[k] * k0; B[18].p[1] += .010f * s2 * w;
    float up[3] = {0, 1, 0}; memcpy(B[18].r.c[2], gz, 12); c3_cheo(up, gz, B[18].r.c[0]); c3_chuanh(B[18].r.c[0]); c3_cheo(gz, B[18].r.c[0], B[18].r.c[1]); for (int c = 0; c < 3; c++) for (int k = 0; k < 3; k++) B[18].r.c[c][k] *= 1.22f; S->thay = S->sung >= 0 && S->tt != D_DU && S->tt != D_ROI && S->tt != D_CHET && S->tt != D_MUNG && S->tt != D_LAN;
    float lan = S->tt == D_LAN ? S->tg / .55f : 2; if (lan < 1 || S->tt == D_CHET || S->tt == D_ROI) { float a, tam = .52f, len = 0; if (lan < 1) { a = 2 * C3_PI * c3_em(0, 1, lan) * (fz > 0 ? 1 : -1); len = -.10f * sinf(C3_PI * lan); } else if (S->tt == D_CHET) { float q = S->tg / .55f; q = q > 1 ? 1 : q; a = -1.5f * q * q; tam = .12f; len = .10f * q; } else { a = 1.15f * (Q->truoc ? 1 : -1); } c3m q = c3_rx(a); for (int i = 0; i < 4; i++) { float d3[3] = {B[i].p[0], B[i].p[1] - tam, B[i].p[2]}, e[3]; c3_ap(&q, d3, e); for (int k = 0; k < 3; k++) B[i].p[k] = e[k] + (k == 1 ? tam + len : 0); B[i].r = c3_nhan(&q, &B[i].r); } }
}
static int c3_phan_ao(const c3vai *S) { return S->tt == D_DU || S->tt == D_MUNG || S->tt == D_ROI ? P_AO8 : S->sung >= 0 && S->tt != D_CHET ? P_AO7 : P_AO0; }
static int c3_phan_quan(const c3vai *S) { if (S->tt == D_ROI) return P_QUAN2; if (S->tt == D_DU || S->tt == D_CHET || S->v < .35f && S->tt != D_LAN) return P_QUAN0; int k = (int)(S->pha * 4) & 3; return k == 0 ? P_QUAN1 : k == 2 ? P_QUAN2 : P_QUAN0; }
static const float c3_truc[P_HET] = {22.5f, 13.5f, 13.5f, 13.5f, 0, 0, 0};       /* do cao diem xoay cua tung phan (logic tu chan) */
static void c3_ve_phan(int l, const c3vai *S, const c3quay *Q, const c3phan *P, const c3bx *X, float truc, int tex, int bong, float do_) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int n = P->nv; if (!P->nt) return; float cy = cosf(Q->th), sy = sinf(Q->th), m = C3_DL, f0 = c3_mu(S->xa) * 64;
    float wx = S->x + X->p[0] * cy + X->p[2] * sy, wy = S->y + X->p[1], wz = S->z - X->p[0] * sy + X->p[2] * cy, dx = wx - K.C[0], dy = wy - K.C[1], dz = wz - K.C[2], bx = wx - K.sm[0], by = wy - K.sm[1], bz = wz - K.sm[2]; c3f4 T = C3_COT(dx, dy, dz), TB = C3_COTB(bx, by, bz), M[3], MB[3]; TB[0] += C3_BN * .5f; TB[1] += C3_BN * .5f; TB[2] += 32768.0f; float NL[3], NY[3];
    for (int c = 0; c < 3; c++) { float a = X->r.c[c][0], e = X->r.c[c][1], f = X->r.c[c][2], x = a * cy + f * sy, y = e, z = -a * sy + f * cy; c3f4 u = C3_COT(x * m, y * m, z * m), v = C3_COTB(x * m, y * m, z * m); M[c] = u; MB[c] = v; NL[c] = x * C3_NANG[0] + y * C3_NANG[1] + z * C3_NANG[2]; NY[c] = y; }
    float cd = (K.C[0] - S->x) * sy + (K.C[2] - S->z) * cy;
    for (int mat = 0; mat < 2; mat++) {                                   /* 0 mat truoc (+z), 1 mat sau */
        int g0 = q->nv; if (g0 + n + 100 > q->mv) return; const c3da *v = P->v; c3v *o = q->v + g0; float zs = mat ? -1 : 1; (void)cd;
        for (int i = 0; i < n; i++, v++, o++) {
            float px = -v->p[0] * Q->sx, py = v->p[1] - truc, pz = v->p[2] * zs, nx = -v->n[0] * (Q->sx < 0 ? -1 : 1), ny = v->n[1], nz = v->n[2] * zs; c3f4 p = T + M[0] * px + M[1] * py + M[2] * pz, b = TB + MB[0] * px + MB[1] * py + MB[2] * pz; o->x = p[0]; o->y = p[1]; o->z = p[2]; o->u = mat ? v->uvs[0] : v->uv[0]; o->v = mat ? v->uvs[1] : v->uv[1]; o->s = b[0]; o->t = b[1]; o->d = b[2] + 55; o->f = f0;
            float nl = NL[0] * nx + NL[1] * ny + NL[2] * nz, t = (NY[0] * nx + NY[1] * ny + NY[2] * nz) * .5f + .5f, su = nl * .34f + .66f; su = su < 0 ? 0 : su; for (int j = 0; j < 3; j++) { float A = (.50f + .17f * t + (c3_mt_tren[j] - .66f) * .35f) * 8900, N = A + (.50f + c3_mau_nang[j] * .28f) * su * 4300; if (do_ > 0) { float d = j == 2 ? 15500 : 3000; A += (d - A) * do_; N += (d - N) * do_; } o->a[j] = A > 16440 ? 16440 : A; o->n[j] = N > 16440 ? 16440 : N; }
        }
        q->nv += n; c3_chieu_luoi(q, g0, n, h); const uint16_t *t = P->t; for (int i = 0; i < P->nt; i++, t += 3) c3_tg(q, h, g0, t[0], t[1], t[2], V_LO, tex, tex, bong, 1);
    }
}
static void c3_ve_canh(int l, const c3vai *S, const c3quay *Q, const c3av *A, int cho, int bong) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; if (q->nv + 80 > q->mv) return; const c3bx *X = &S->B[3]; float cy = cosf(Q->th), sy = sinf(Q->th), m = C3_DL * .50f, f0 = c3_mu(S->xa) * 64, vay = sinf(K.t * (S->v > 1 ? 9.0f : 5.2f) + S->lx), gap = .20f + .20f * vay + .24f * S->wngam; int g0 = q->nv;
    float w = A->cx1 - A->cx0, u0 = -A->cx0 / w;                         /* u cua truc giua */
    for (int b = 0; b < 2; b++) for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) {
        float k = i * .5f, le = b ? A->cx1 * k : A->cx0 * k, u = u0 + le / w, xa = fabsf(le), g = gap * (.75f + .5f * k), x = xa * cosf(g) * (b ? -1 : 1) * m, z = -xa * sinf(g) * m, y = (j ? A->cy0 : A->cy1) * m, d[3] = {x, y, z}, e[3]; c3_ap(&X->r, d, e); for (int c = 0; c < 3; c++) e[c] += X->p[c]; float wx = S->x + e[0] * cy + e[2] * sy, wy = S->y + e[1], wz = S->z - e[0] * sy + e[2] * cy;
        c3v *o = q->v + q->nv++; c3_nhin(o, wx, wy, wz); o->u = u; o->v = j ? .998f : .002f; c3v bv; c3_toaBong(&bv, wx, wy, wz); o->s = bv.s; o->t = bv.t; o->d = bv.d + 70; o->f = f0; for (int c = 0; c < 3; c++) { o->a[c] = 7800; o->n[c] = 10200; }
    }
    c3_chieu_luoi(q, g0, 12, h); int tex = C3_TEXCANH + cho; for (int b = 0; b < 2; b++) for (int i = 0; i < 2; i++) { int p = b * 6 + i * 2; c3_tg(q, h, g0, p, p + 1, p + 2, V_LO, tex, tex, bong, 1); c3_tg(q, h, g0, p + 1, p + 3, p + 2, V_LO, tex, tex, bong, 1); }
}
static void c3_ve_du(int l, const c3vai *S);
static void c3_ve_av(int l, int id) {
    c3vai *S = &c3_vai[id]; c3quay *Q = &c3_q[id]; int cho = S->tex; if (cho < 0 || cho >= C3_NAV || !c3_avt[cho].co) return; c3av *A = &c3_avt[cho]; if (S->xa > 380 || !c3_thay(S->x, S->y + .8f, S->z, A->canh ? 2.4f : 1.3f)) return; int tex = C3_TEXAV + cho, bo = K.coBong && c3_trong_bong(S->x, S->y + 1, S->z, 1.2f); float d = c3_doi_mau(S);
    c3_ve_phan(l, S, Q, &A->p[c3_phan_quan(S)], &S->B[0], 0, tex, bo, d); c3_ve_phan(l, S, Q, &A->p[c3_phan_ao(S)], &S->B[1], 13.5f, tex, bo, d); c3_ve_phan(l, S, Q, &A->p[P_DAU], &S->B[2], 22.5f, tex, bo, d);
    if (A->canh && S->tt != D_CHET) c3_ve_canh(l, S, Q, A, cho, bo); if (S->thay && S->xa < 90) c3_ve_sung(l, S, bo); if (S->tt == D_DU) c3_ve_du(l, S);
}
/* bong do cua nguoi: 3 tam (mat truoc) nhin tu huong nang */
static void c3_bong_av(int l, int id) {
    c3vai *S = &c3_vai[id]; c3quay *Q = &c3_q[id]; int cho = S->tex; if (cho < 0 || cho >= C3_NAV || !c3_avt[cho].co) return; c3av *A = &c3_avt[cho]; float cy = cosf(Q->th), sy = sinf(Q->th), m = C3_DL; static __thread float V[1024][5]; int ph[3] = {c3_phan_quan(S), c3_phan_ao(S), P_DAU};
    for (int k = 0; k < 3; k++) { const c3phan *P = &A->p[ph[k]]; const c3bx *X = &S->B[k]; if (P->nv > 1024) continue; for (int mat = 0; mat < 2; mat++) { for (int i = 0; i < P->nv; i++) { float d[3] = {-P->v[i].p[0] * Q->sx * m, (P->v[i].p[1] - c3_truc[ph[k]]) * m, P->v[i].p[2] * m * (mat ? -1 : 1)}, e[3]; c3_ap(&X->r, d, e); for (int c = 0; c < 3; c++) e[c] += X->p[c]; c3v b; c3_toaBong(&b, S->x + e[0] * cy + e[2] * sy, S->y + e[1], S->z - e[0] * sy + e[2] * cy); V[i][0] = b.s; V[i][1] = b.t; V[i][2] = b.d; V[i][3] = P->v[i].uv[0]; V[i][4] = P->v[i].uv[1]; } for (int i = 0; i < P->nt; i++) c3_bt(&c3_kho[l], V[P->t[i * 3]], V[P->t[i * 3 + 1]], V[P->t[i * 3 + 2]], C3_TEXAV + cho); } }
    if (A->canh && S->tt != D_CHET) { const c3bx *X = &S->B[3]; float w = A->cx1 - A->cx0, u0 = -A->cx0 / w, mm = C3_DL * .50f, gap = .20f + .20f * sinf(K.t * (S->v > 1 ? 9.0f : 5.2f) + S->lx) + .24f * S->wngam; for (int b = 0; b < 2; b++) { for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { float le = b ? A->cx1 * i : A->cx0 * i, xa = fabsf(le), d[3] = {xa * cosf(gap) * (b ? -1 : 1) * mm, (j ? A->cy0 : A->cy1) * mm, -xa * sinf(gap) * mm}, e[3]; c3_ap(&X->r, d, e); for (int c = 0; c < 3; c++) e[c] += X->p[c]; c3v bv; c3_toaBong(&bv, S->x + e[0] * cy + e[2] * sy, S->y + e[1], S->z - e[0] * sy + e[2] * cy); float *o = V[i * 2 + j]; o[0] = bv.s; o[1] = bv.t; o[2] = bv.d; o[3] = u0 + le / w; o[4] = j; } c3_bt(&c3_kho[l], V[0], V[1], V[2], C3_TEXCANH + cho); c3_bt(&c3_kho[l], V[1], V[3], V[2], C3_TEXCANH + cho); } }
}
/* ================================================================== dang cua boss : 2 nguoi 2 chan (xac uop, vua xuong, nguoi da, ro-bot), 5 nhen, 7 rong
 * tt: 0 di / dung, 2 chet, 10 dap 2 tay (trung dat luc .95 s), 11 ban / nem / quet, 12 dam chan (luc .85 s), 13 phun (0,5 s bat dau) */
enum { D_DAP = 10, D_NEM, D_DAM, D_PHUN };
#define C3_HB 1.0f
static void c3_ik_tay(const c3nguoi *M, c3bx *B, int a, const float *T, float ngoai, float sau) { float V[3] = {a == 7 ? ngoai : -ngoai, -.55f, sau}; c3_chuanh(V); c3_ik(M, B, a, a + 1, a + 2, T, V); B[a + 2].r = B[a + 1].r; }
static void c3_boss_2chan(const c3nguoi *M, c3vai *S) {
    c3bx *B = S->B; const c3xuong *X = M->x; float s = X[0].y / .95f, v = S->v, w = c3_em(.15f, .9f, v), T = .92f * sqrtf(s) * (S->loai == 4 ? 1.12f : 1), f = S->pha, t = K.t + S->lx * .0f + S->loai * 1.7f, th = sinf(t * 1.25f), tg = S->tg; int L = S->loai;
    float cd = X[10].y - X[12].y + .001f, dai = v * .60f * T; if (dai > .80f * cd) dai = .80f * cd; float s1 = sinf(2 * C3_PI * f), nh = -cosf(4 * C3_PI * f + .5f), gu = L == 2 ? .20f : L == 4 ? .14f : L == 3 ? .06f : .03f, dam = 0, quay = 0, cui = 0, ngua = 0, ha = 0;
    float D2 = 0, DL = 0; /* tay: D2 = giua lung chung, DL = dap */
    if (S->tt == D_DAP) { D2 = c3_em(0, .55f, tg) * (1 - c3_em(.80f, .95f, tg)); DL = c3_em(.80f, .95f, tg) * (1 - c3_em(1.30f, 1.80f, tg)); ngua = .30f * D2; cui = .62f * DL; ha = .16f * DL; }
    if (S->tt == D_DAM) { dam = c3_em(0, .55f, tg) * (1 - c3_em(.72f, .85f, tg)); ha = .07f * c3_em(.80f, .88f, tg) * (1 - c3_em(1.1f, 1.5f, tg)); ngua = .12f * dam; }
    if (S->tt == D_NEM && L == 3) { quay = -.95f * c3_em(0, .55f, tg) * (1 - c3_em(.72f, .92f, tg)) + 1.05f * c3_em(.72f, .92f, tg) * (1 - c3_em(1.2f, 1.7f, tg)); cui = .16f * c3_em(.5f, .9f, tg) * (1 - c3_em(1.2f, 1.7f, tg)); }
    if (S->tt == D_NEM && (L == 2 || L == 4)) { D2 = L == 4 ? c3_em(0, .60f, tg) * (1 - c3_em(.80f, .95f, tg)) : 0; ngua = .22f * c3_em(0, .6f, tg) * (1 - c3_em(.8f, .95f, tg)); cui = .36f * c3_em(.8f, .95f, tg) * (1 - c3_em(1.15f, 1.6f, tg)); quay = L == 2 ? -.45f * c3_em(0, .6f, tg) * (1 - c3_em(.8f, .95f, tg)) + .35f * c3_em(.8f, .95f, tg) * (1 - c3_em(1.15f, 1.6f, tg)) : 0; }
    c3m r = c3_euler(.10f * w * s1 + quay * .35f, gu * .35f + .06f * w + cui * .45f - ngua * .4f, .045f * w * s1); B[0].r = r; B[0].p[0] = .035f * s * w * s1; B[0].p[1] = X[0].y - .035f * s + .022f * s * nh * w + .006f * s * th * (1 - w) - ha * s; B[0].p[2] = X[0].z - .03f * s - .10f * s * cui;
    r = c3_euler(-.10f * w * s1 + quay * .35f, gu * .5f + .012f * th + cui * .40f - ngua * .35f, -.03f * w * s1); c3_con(M, B, 1, &r); r = c3_euler(-.12f * w * s1 + quay * .45f, gu * .6f + .018f * th + cui * .35f - ngua * .45f - .05f * S->giat, -.03f * w * s1); c3_con(M, B, 2, &r);
    float nx = c3_gocgan(S->ngam - S->mat); if (nx > .8f) nx = .8f; if (nx < -.8f) nx = -.8f; r = c3_euler(nx * .6f + .10f * sinf(t * .6f) * (1 - w) - quay * .5f, -gu * 1.1f - S->doc * .5f - cui * .55f + ngua * .5f + .02f * sinf(t * 1.9f), .05f * sinf(t * .8f)); c3_con(M, B, 3, &r);
    for (int k = 0; k < 2; k++) {          /* chan */
        int a = k ? 13 : 10; c3_con(M, B, a, 0); float d, cc, ng; c3_nhip(f + (k ? .5f : 0), .60f, &d, &cc, &ng, .13f); float A[3] = {X[a + 2].x * (1 + .10f * (1 - w)), X[a + 2].y + cc * s * w, X[a + 2].z + d * dai * w + (k ? -.08f : .06f) * s * (1 - w)}; ng *= .55f * w; if (k && dam > 0) { A[1] += .42f * s * dam; A[2] += .20f * s * dam; ng = -.2f * dam; } if (S->tt == D_DAP) A[2] += (k ? -.14f : .12f) * s * (D2 + DL);
        float V[3] = {k ? .22f : -.22f, 0, L == 6 ? -1 : 1}; if (L == 6) V[2] = 1; c3_ik(M, B, a, a + 1, a + 2, A, V); r = c3_euler(k ? .12f : -.12f, ng, 0); B[a + 2].r = r;
    }
    for (int k = 0; k < 2; k++) {          /* tay */
        int a = k ? 7 : 4; float b = k ? 1 : -1; c3_con(M, B, a, 0); float sw = (k ? 1 : -1) * s1, d[3] = {X[a + 2].x - X[2].x, X[a + 2].y - X[2].y, X[a + 2].z - X[2].z}, H[3], o[3]; float ld = X[a].y - X[a + 2].y; (void)ld;
        d[2] += .26f * s * sw * w + (L == 2 ? .16f : .05f) * s; d[1] += .10f * s * fabsf(sw) * w + .010f * s * th + (L == 2 ? .10f * s : 0); d[0] += b * .02f * s * th;
        if (L == 6) { d[0] = b * .54f * s; d[1] = -.22f * s; d[2] = .30f * s + .06f * s * sw * w; }
        c3_ap(&B[2].r, d, o); for (int i = 0; i < 3; i++) H[i] = B[2].p[i] + o[i]; float ng = .7f, sau = -.6f;
        if (S->tt == D_DAP || S->tt == D_NEM && L == 4) { float U[3] = {b * .20f * s, X[a].y + .62f * s, -.10f * s}, G[3] = {b * .26f * s, .10f * s, .98f * s}, N[3] = {b * .30f * s, 1.05f * s, 1.05f * s}; float dl = S->tt == D_NEM ? c3_em(.80f, .95f, tg) * (1 - c3_em(1.15f, 1.6f, tg)) : DL; for (int i = 0; i < 3; i++) H[i] = H[i] * (1 - D2 - dl > 0 ? 1 - D2 - dl : 0) + U[i] * D2 + (S->tt == D_NEM ? N[i] : G[i]) * dl; ng = .9f; sau = -.2f; }
        if (S->tt == D_NEM && L == 2 && k) { float a1 = c3_em(0, .6f, tg) * (1 - c3_em(.8f, .95f, tg)), a2 = c3_em(.8f, .95f, tg) * (1 - c3_em(1.15f, 1.6f, tg)), U[3] = {.62f * s, 1.72f * s, -.30f * s}, N[3] = {.10f * s, 1.20f * s, .95f * s}; for (int i = 0; i < 3; i++) H[i] = H[i] * (1 - a1 - a2 > 0 ? 1 - a1 - a2 : 0) + U[i] * a1 + N[i] * a2; }
        if (S->tt == D_NEM && L == 3 && k) { float q = c3_em(0, .55f, tg) * (1 - c3_em(.72f, .92f, tg)), a2 = c3_em(.72f, .92f, tg) * (1 - c3_em(1.2f, 1.7f, tg)), U[3] = {.60f * s, 1.35f * s, -.35f * s}, N[3] = {-.35f * s, 1.00f * s, .72f * s}; for (int i = 0; i < 3; i++) H[i] = H[i] * (1 - q - a2 > 0 ? 1 - q - a2 : 0) + U[i] * q + N[i] * a2; }
        if (S->tt == D_NEM && L == 6) { float q = c3_em(0, .35f, tg) * (1 - c3_em(2.1f, 2.5f, tg)), rg = q * .025f * s * sinf(t * 55 + k * 2); H[0] += rg; H[1] += (.12f + .5f * S->doc) * s * q; H[2] += .16f * s * q - fabsf(rg) * 1.4f; }
        if (S->tt == D_PHUN) { float q = c3_em(0, .4f, tg) * (1 - c3_em(2.0f, 2.4f, tg)); H[0] += b * .22f * s * q; H[1] += .30f * s * q; H[2] -= .12f * s * q; }
        c3_ik_tay(M, B, a, H, ng, sau);
        if (L == 6) { r = c3_euler(nx, -S->doc, 0); B[a + 2].r = c3_nhan(&B[2].r, &r); B[a + 1].r = B[a + 2].r; B[a + 1].p[0] += 0; float e[3] = {X[a + 2].x - X[a + 1].x, X[a + 2].y - X[a + 1].y, X[a + 2].z - X[a + 1].z}; c3_ap(&B[a + 1].r, e, o); for (int i = 0; i < 3; i++) B[a + 2].p[i] = B[a + 1].p[i] + o[i]; }
    }
    if (L == 3) { /* guom: chem thi vung theo tay, di thi vac cheo ; ao choang bay ; ham ha */
        float q = S->tt == D_NEM ? c3_em(0, .5f, tg) * (1 - c3_em(1.2f, 1.7f, tg)) : S->tt == D_DAP ? c3_em(0, .5f, tg) * (1 - c3_em(1.3f, 1.8f, tg)) : 0; r = c3_euler(0, -.35f * (1 - q) + (S->tt == D_DAP ? .9f * D2 - 1.0f * DL : -.5f) * q, 0); B[9].r = c3_nhan(&B[8].r, &r);
        r = c3_euler(.05f * sinf(t * 1.7f), .10f + .10f * v / 3 + .05f * sinf(t * 2.3f) + S->khan * .5f, 0); c3_con(M, B, 16, &r); r = c3_euler(.06f * sinf(t * 1.7f - .8f), .06f + .14f * v / 3 + .08f * sinf(t * 2.3f - 1.0f) + S->khan * .5f, .03f * sinf(t * 1.1f)); c3_con(M, B, 17, &r); r = c3_rx(.10f + .08f * sinf(t * 3) + (S->tt >= 10 ? .35f * c3_em(0, .4f, tg) * (1 - c3_em(1.2f, 1.6f, tg)) : 0)); c3_con(M, B, 18, &r); }
    if (L == 2) { r = c3_euler(.20f * sinf(t * 2.1f), .25f * sinf(t * 1.6f) + S->khan, .25f * sinf(t * 1.9f + 1)); c3_con(M, B, 16, &r); { c3m g = c3_rx(0); B[16].r = c3_nhan(&g, &r); } r = c3_euler(.14f * sinf(t * 1.5f), .10f + .07f * v + .14f * sinf(t * 2.0f) + S->khan, .16f * sinf(t * 1.7f)); c3_con(M, B, 17, &r); }
}
static void c3_boss_nhen(const c3nguoi *M, c3vai *S) {
    c3bx *B = S->B; const c3xuong *X = M->x; float s = X[0].y / .62f, v = S->v, w = c3_em(.1f, .8f, v), f = S->pha, t = K.t, tg = S->tg, chom = 0, ha = 0, ngua = 0;
    if (S->tt == D_DAP) { ngua = .42f * c3_em(0, .6f, tg) * (1 - c3_em(.80f, .95f, tg)); chom = .30f * c3_em(.80f, .95f, tg) * (1 - c3_em(1.2f, 1.7f, tg)); } if (S->tt == D_NEM || S->tt == D_PHUN) ngua = .20f * c3_em(0, .5f, tg) * (1 - c3_em(1.0f, 1.5f, tg)); if (S->tt == D_DAM) ha = .20f * c3_em(0, .55f, tg) * (1 - c3_em(.75f, .85f, tg));
    c3m r = c3_euler(.05f * w * sinf(2 * C3_PI * f), -ngua + chom * .6f + .03f * sinf(t * 1.3f), .04f * w * sinf(2 * C3_PI * f)); B[0].r = r; B[0].p[0] = 0; B[0].p[1] = X[0].y + .02f * s * sinf(t * 1.6f) + .018f * s * w * sinf(4 * C3_PI * f) - ha * s + ngua * .14f * s; B[0].p[2] = X[0].z + chom * .6f * s; r = c3_euler(.08f * sinf(t * 1.1f), .10f * sinf(t * 1.6f + 1) + ngua * .5f, .03f * sinf(t * 2.2f)); c3_con(M, B, 1, &r);
    for (int k = 0; k < 8; k++) { int a = 2 + 3 * k, ben = k / 4, i = k % 4; c3_con(M, B, a, 0); float ph = f + ((i + ben) & 1 ? .5f : 0) + i * .06f, d, cc, ng; c3_nhip(ph, .62f, &d, &cc, &ng, .22f); float dai = v * .62f * .62f; if (dai > .5f * s) dai = .5f * s; float A[3] = {X[a + 2].x, X[a + 2].y + cc * s * w * .9f, X[a + 2].z + d * dai * w + .02f * s * sinf(t * 1.4f + k * 1.7f) * (1 - w)}; if (i == 0 && ngua > 0 && S->tt == D_DAP) { A[1] += ngua * 2.0f * s; A[2] += ngua * .8f * s; } if (i == 0 && chom > 0) A[2] += chom * 1.2f * s;
        /* IK 3 diem: goc dui - cang - mui */ float V[3] = {0, 1, 0}, l0; (void)l0; const c3xuong *Xa = X + a; float u0[3] = {Xa[1].x - Xa[0].x, Xa[1].y - Xa[0].y, Xa[1].z - Xa[0].z}, q0[3] = {Xa[2].x - Xa[1].x, Xa[2].y - Xa[1].y, Xa[2].z - Xa[1].z}, L1 = sqrtf(c3_dot(u0, u0)), L2 = sqrtf(c3_dot(q0, q0)), *S0 = B[a].p, dd[3] = {A[0] - S0[0], A[1] - S0[1], A[2] - S0[2]}, L = c3_chuanh(dd), Lm = (L1 + L2) * .998f; if (L > Lm) L = Lm; float h = (L1 * L1 + L * L - L2 * L2) / (2 * L), rr = L1 * L1 - h * h, kv = c3_dot(V, dd), e[3], E[3], C[3], u[3], q[3], n[3], n0[3], tong[3]; rr = rr > 0 ? sqrtf(rr) : 0; for (int j = 0; j < 3; j++) e[j] = V[j] - dd[j] * kv; c3_chuanh(e); for (int j = 0; j < 3; j++) { E[j] = S0[j] + dd[j] * h + e[j] * rr; C[j] = S0[j] + dd[j] * L; u[j] = E[j] - S0[j]; q[j] = C[j] - E[j]; tong[j] = u0[j] + q0[j]; } c3_cheo(dd, e, n); c3_cheo(tong, V, n0); c3_chuanh(n0);
        c3m f0 = c3_khungtd(u0, n0), f1 = c3_khungtd(u, n); B[a].r = c3_doi_khung(&f0, &f1); f0 = c3_khungtd(q0, n0); f1 = c3_khungtd(q, n); B[a + 1].r = c3_doi_khung(&f0, &f1); memcpy(B[a + 1].p, E, 12); memcpy(B[a + 2].p, C, 12); B[a + 2].r = B[a + 1].r; }
}
static void c3_boss_rong(const c3nguoi *M, c3vai *S) {
    c3bx *B = S->B; const c3xuong *X = M->x; float s = X[0].y / 1.0f, v = S->v, t = K.t, tg = S->tg, om = 4.6f, wv = t * om, lien = c3_em(5, 11, v) * .35f, A = .62f * (1 - lien), phun = S->tt == D_PHUN ? c3_em(0, .45f, tg) * (1 - c3_em(2.1f, 2.6f, tg)) : 0, bo = S->tt == D_DAP ? c3_em(0, .7f, tg) * (1 - c3_em(1.2f, 1.7f, tg)) : 0;
    c3m r = c3_euler(0, -.10f - S->doc * .5f + .05f * sinf(wv + .6f) + .25f * bo, S->nghieng * 1.6f); B[0].r = r; B[0].p[0] = X[0].x; B[0].p[1] = X[0].y - .075f * s * sinf(wv + .35f); B[0].p[2] = X[0].z; r = c3_euler(0, .05f * sinf(wv), 0); c3_con(M, B, 1, &r);
    float nx = c3_gocgan(S->ngam - S->mat); if (nx > 1.0f) nx = 1.0f; if (nx < -1.0f) nx = -1.0f; float dp = -S->doc; r = c3_euler(nx * .28f + .05f * sinf(t * 1.1f), .12f + dp * .2f - .10f * phun, 0); c3_con(M, B, 2, &r); r = c3_euler(nx * .30f + .05f * sinf(t * 1.1f - .7f), .20f + dp * .25f + .05f * sinf(wv - .8f) + .12f * phun, 0); c3_con(M, B, 3, &r); r = c3_euler(nx * .30f, -.30f + dp * .35f + .22f * phun + .04f * sinf(t * 1.7f), .06f * sinf(t * .9f)); c3_con(M, B, 4, &r); r = c3_rx(.10f + .06f * sinf(t * 2.1f) + .55f * phun); c3_con(M, B, 5, &r);
    for (int k = 0; k < 3; k++) { r = c3_euler(.16f * sinf(t * 1.8f - k * .9f) - S->toc2 * .20f, .07f * sinf(wv - .7f - k * .8f) + .05f, 0); c3_con(M, B, 6 + k, &r); }
    for (int b = 0; b < 2; b++) { int a = b ? 12 : 9; float g = b ? 1 : -1, q = sinf(wv), q2 = sinf(wv - .75f), q3 = sinf(wv - 1.4f); r = c3_euler(g * (.10f + .10f * cosf(wv)), .10f * cosf(wv), g * (A * q + .12f - .25f * bo)); c3_con(M, B, a, &r); r = c3_euler(0, 0, g * (A * .85f * q2 - .10f)); c3_con(M, B, a + 1, &r); r = c3_euler(0, 0, g * (A * .70f * q3 - .05f)); c3_con(M, B, a + 2, &r); }
    for (int k = 0; k < 4; k++) { r = c3_euler(0, (k & 1 ? .75f : .55f) - .5f * bo + .08f * sinf(wv + k), 0); c3_con(M, B, 15 + k, &r); }
}
static void c3_dang_boss(const c3nguoi *M, c3vai *S) {
    if (S->loai == 5) c3_boss_nhen(M, S); else if (S->loai == 7) c3_boss_rong(M, S); else c3_boss_2chan(M, S);
    if (S->tt == D_CHET) { float q = S->tg / 1.3f, a, tam = S->loai == 7 ? M->x[0].y * .8f : 0; q = q > 1 ? 1 : q; a = (S->loai == 5 ? 0 : S->loai == 7 ? .5f : -1.45f) * q * q; float ha = S->loai == 5 ? .42f * M->x[0].y * q : S->loai == 7 ? tam * q : -.10f * M->x[0].y * q, chim = c3_em(3.0f, 5.0f, S->tg) * M->y1 * .5f; c3m m = c3_rx(a); for (int i = 0; i < M->nb; i++) { float d[3] = {S->B[i].p[0], S->B[i].p[1] - tam, S->B[i].p[2]}, e[3]; c3_ap(&m, d, e); for (int k = 0; k < 3; k++) S->B[i].p[k] = e[k] + (k == 1 ? tam - ha - chim : 0); S->B[i].r = c3_nhan(&m, &S->B[i].r); } }
}
/* cap nhat trang thai + tinh dang cho moi nhan vat (goi truoc khi ve bong) */
static void c3_viec_dang(int l, int i) {
    (void)l; c3vai *S = &c3_vai[c3_dsv[i]]; int av = S->loai >= 100, id = c3_dsv[i]; const c3nguoi *M = av ? 0 : &c3_ng[S->loai]; if (!av && !M->nv) return; float dt = c3_dt > .001f ? c3_dt : .001f, vx = (S->x - S->lx) / dt, vz = (S->z - S->lz) / dt; if (S->moi || vx * vx + vz * vz > 900) { vx = vz = 0; S->vx = S->vz = 0; if (S->moi) { S->mat = S->ngam; S->moi = 0; } } S->lx = S->x; S->lz = S->z;
    float ox = S->vx, oz = S->vz; S->vx = c3_tien(S->vx, vx, 14); S->vz = c3_tien(S->vz, vz, 14); S->v = sqrtf(S->vx * S->vx + S->vz * S->vz); float ch = c3_em(2.2f, 4.6f, S->v); S->pha += dt / (av ? .62f - .14f * ch : S->loai == 5 ? .62f : .92f * sqrtf(M->x[0].y / .95f) * (S->loai == 4 ? 1.12f : 1)) * c3_em(.05f, .5f, S->v); S->pha -= floorf(S->pha);
    S->giat = S->ban; float dich = S->ngam; float d = c3_gocgan(dich - (av ? S->gt2 : S->mat)), buoc = (av ? 13 : 5) * dt; d *= buoc > 1 ? 1 : buoc; if (av) S->gt2 = c3_gocgan(S->gt2 + d); else S->mat = c3_gocgan(S->mat + d); S->nghieng = c3_tien(S->nghieng, -d / dt * .018f, 8); if (S->nghieng > .22f) S->nghieng = .22f; if (S->nghieng < -.22f) S->nghieng = -.22f;
    S->khan2 += (-S->khan * 90 - S->khan2 * 9 + ((S->vx - ox) * sinf(S->mat) + (S->vz - oz) * cosf(S->mat)) / dt * .10f) * dt; S->khan += S->khan2 * dt; if (S->khan > .5f) S->khan = .5f; if (S->khan < -.5f) S->khan = -.5f; S->toc2 = c3_tien(S->toc2, d / dt * .12f, 6); if (S->toc2 > 1) S->toc2 = 1; if (S->toc2 < -1) S->toc2 = -1;
    if (av) c3_dang_av(id, S); else c3_dang_boss(M, S);
    float a = S->x - K.C[0], b = S->y - K.C[1], c = S->z - K.C[2]; S->xa = sqrtf(a * a + b * b + c * c); float cy = cosf(S->mat), sy = sinf(S->mat);
    #define C3_TG(o, L) { float *P_ = (L); (o)[0] = S->x + P_[0] * cy + P_[2] * sy; (o)[1] = S->y + P_[1]; (o)[2] = S->z - P_[0] * sy + P_[2] * cy; }
    if (av) { static const float DN[4] = {.53f, .62f, .63f, .56f}; float n[3] = {0, .04f, S->sung >= 0 ? DN[S->sung & 3] : .5f}, o[3]; c3_ap(&S->B[18].r, n, o); for (int k = 0; k < 3; k++) o[k] += S->B[18].p[k]; C3_TG(S->nong, o); }
    else { float o[3] = {0, 1.6f, 1.6f}, n[3] = {0, 2.7f, 1.6f}; if (S->loai == 7) { o[0] = S->B[4].p[0]; o[1] = S->B[4].p[1] + .1f; o[2] = S->B[4].p[2] + .7f; } C3_TG(S->dau, o); C3_TG(S->nong, n); }        /* boss: mieng (phun), nong sung giua hai tay (ro-bot) */
}
static int c3_so_dong(void) { return c3_nds2; }
static void c3_ve_dong(int l, int i) {
    c3vai *S = &c3_vai[c3_dsv[i]]; if (S->loai >= 100) { c3_ve_av(l, c3_dsv[i]); return; } const c3nguoi *M = &c3_ng[S->loai]; if (!M->nv) return; float r = M->r > M->y1 ? M->r : M->y1, g[3] = {S->x, S->y, S->z}; if (!c3_thay(S->x, S->y + M->y1 * .5f, S->z, r * .9f + .3f)) return; if (S->xa > 420) return; const c3nguoi *N = S->xa > 45 && c3_ng[S->loai + 24].nv ? &c3_ng[S->loai + 24] : M;
    int bo = K.coBong && c3_trong_bong(S->x, S->y + 1, S->z, r * .8f + .5f); c3_ve_da(l, N, S->B, g, S->mat, 1, S->tex, 1.06f, c3_doi_mau(S), bo);
}
static int c3_dsb[C3_NVAI], c3_ndsb;
static void c3_viec_bd(int l, int i) { c3vai *S = &c3_vai[c3_dsb[i]]; if (S->loai >= 100) { c3_bong_av(l, c3_dsb[i]); return; } float g[3] = {S->x, S->y, S->z}; const c3nguoi *M = &c3_ng[S->loai], *N = c3_ng[S->loai + 24].nv ? &c3_ng[S->loai + 24] : M; c3_bong_da(l, N, S->B, g, S->mat, 1); }
static uint8_t c3_bang[C3_NB]; static void c3_viec_bd2(int l, int i) { (void)l; memcpy(K.bd + (size_t)i * C3_BN / C3_NB * C3_BN, K.bdT + (size_t)i * C3_BN / C3_NB * C3_BN, (size_t)C3_BN / C3_NB * C3_BN * 2); c3_bong_bang(K.bd, i); }
static void c3_bong_dong(void) {
    c3_chay(c3_viec_dang, c3_nds2); c3_ndsb = 0; for (int i = 0; i < c3_nds2; i++) { c3vai *S = &c3_vai[c3_dsv[i]]; if ((S->loai >= 100 || c3_ng[S->loai].nv) && c3_trong_bong(S->x, S->y + 1, S->z, 1.5f)) c3_dsb[c3_ndsb++] = c3_dsv[i]; }
    c3_xoa_bong(); c3_chay(c3_viec_bd, c3_ndsb); c3_chay(c3_viec_bd2, C3_NB); c3_xoa_bong();
}
/* ================================================================== hieu ung: hat, tia, vong canh bao, tuong bo, du */
#define T_SANG 34
#define T_KHOI 35
#define T_LUA 36
#define T_TIA 37
#define T_SET 38
#define T_VONG 39
#define T_BONG 40
#define T_TOE 41
#define T_BUI 42
#define T_BO 43
typedef struct { float d; c3v v[4]; uint8_t tex, kieu; } c3hat; static c3hat *c3_h_; static int c3_nh_, c3_mh_;
typedef struct { int loai, kieu, cho; uint32_t mau; float x, y, z, x2, y2, z2, r, t; uint32_t s; } c3hu; static c3hu c3_hu[256]; static int c3_nhu;
static struct { float x, z, r; int co; } c3_bo;
static c3hat *c3_hat(void) { if (c3_nh_ >= 6000) return 0; if (c3_nh_ == c3_mh_) { c3_mh_ = c3_mh_ ? c3_mh_ * 2 : 512; c3_h_ = (c3hat *)realloc(c3_h_, (size_t)c3_mh_ * sizeof(c3hat)); } return &c3_h_[c3_nh_++]; }
static float c3_nn(uint32_t *s) { *s = c3_bam(*s + 0x9E3779B9u); return (*s & 0xFFFFFF) * (1.0f / 16777216); }     /* 0..1 */
static float c3_ngd(uint32_t *s) { return c3_nn(s) * 2 - 1; }
static void c3_mauv(c3v *v, float r, float g, float b, float a, float d) { float k = 8192; v->a[0] = b * k > 16400 ? 16400 : b * k; v->a[1] = g * k > 16400 ? 16400 : g * k; v->a[2] = r * k > 16400 ? 16400 : r * k; float mo = 1 - c3_mu(d) / 135; v->f = (a > 1 ? 1 : a) * mo * 127 * 64; v->n[0] = v->n[1] = v->n[2] = 0; v->s = v->t = v->d = 0; }
/* dom quay ve may nhin: ban kinh r (rx neu > 0 la nua be ngang), goc quay q */
static void c3_dom(float x, float y, float z, float r, float q, int tex, int kieu, float cr, float cg, float cb, float a) {
    if (a <= .004f || r <= 0) return; c3v g; c3_nhin(&g, x, y, z); if (g.z < .05f || g.z > 700) return; if (fabsf(g.x) - r > g.z * K.cx / K.F * 1.1f || fabsf(g.y) - r > g.z * (K.H - K.cy > K.cy ? K.H - K.cy : K.cy) / K.F * 1.1f) return; c3hat *h = c3_hat(); if (!h) return; h->d = g.z; h->tex = (uint8_t)tex; h->kieu = (uint8_t)kieu; float c = cosf(q) * r, s = sinf(q) * r;
    static const float W4[4][4] = {{-1, -1, 0, 1}, {1, -1, 1, 1}, {1, 1, 1, 0}, {-1, 1, 0, 0}}; for (int i = 0; i < 4; i++) { c3v *v = &h->v[i]; *v = g; v->x += W4[i][0] * c - W4[i][1] * s; v->y += W4[i][0] * s + W4[i][1] * c; v->u = W4[i][2] * .98f + .01f; v->v = W4[i][3] * .98f + .01f; c3_mauv(v, cr, cg, cb, a, g.z); }
}
/* dai tu A toi B, be ngang w0 -> w1, u0..u1 doc theo dai */
static void c3_dai(const float *A, const float *B, float w0, float w1, float u0, float u1, int tex, int kieu, float cr, float cg, float cb, float a0, float a1) {
    if (a0 <= .004f && a1 <= .004f) return; c3v p, q; c3_nhin(&p, A[0], A[1], A[2]); c3_nhin(&q, B[0], B[1], B[2]); if (p.z < C3_GAN && q.z < C3_GAN) return; c3hat *h = c3_hat(); if (!h) return; h->d = (p.z + q.z) * .5f; h->tex = (uint8_t)tex; h->kieu = (uint8_t)kieu;
    float dx = q.x - p.x, dy = q.y - p.y, dz = q.z - p.z, nx = dy * p.z - dz * p.y, ny = dz * p.x - dx * p.z, nz = dx * p.y - dy * p.x, l = sqrtf(nx * nx + ny * ny + nz * nz) + 1e-6f; nx /= l; ny /= l; nz /= l;
    for (int i = 0; i < 4; i++) { int e = i == 1 || i == 2, t = i >= 2; float w = (e ? w1 : w0) * (t ? 1 : -1); c3v *v = &h->v[i]; *v = e ? q : p; v->x += nx * w; v->y += ny * w; v->z += nz * w; v->u = e ? u1 : u0; v->v = t ? .99f : .01f; c3_mauv(v, cr, cg, cb, e ? a1 : a0, v->z); }
}
/* hinh nam tren mat dat (vong canh bao, song xung kich): luoi n x n om theo doi */
static void c3_mat_dat(float x, float z, float r, float q, int tex, int kieu, float cr, float cg, float cb, float a, int n) {
    if (a <= .004f) return; float c = cosf(q) * r, s = sinf(q) * r; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { c3hat *h = 0; float zt = 0; c3v V[4]; int sau = 0; for (int k = 0; k < 4; k++) { float u = (float)(i + (k == 1 || k == 2)) / n, v = (float)(j + (k >= 2)) / n, X = u * 2 - 1, Y = v * 2 - 1, wx = x + X * c - Y * s, wz = z + X * s + Y * c, wy = c3_cao(wx, wz); if (wy < .05f) wy = .05f; c3_nhin(&V[k], wx, wy + .10f, wz); V[k].u = u * .98f + .01f; V[k].v = v * .98f + .01f; c3_mauv(&V[k], cr, cg, cb, a, V[k].z); zt += V[k].z; if (V[k].z < C3_GAN) sau++; } if (sau == 4 || zt > 2000) continue; h = c3_hat(); if (!h) return; memcpy(h->v, V, sizeof V); h->d = zt * .25f; h->tex = (uint8_t)tex; h->kieu = (uint8_t)(kieu | 8); }
}
static const float c3_ms[4][3] = {{.55f, .92f, 1.0f}, {.35f, .95f, 1.0f}, {.80f, .85f, 1.0f}, {1.0f, .55f, .16f}};      /* mau 4 sung */
/* cho dau nong cua E->cho ; ro-bot: tay trai / tay phai luan phien theo hat */
static int c3_dau_nong(const c3hu *E, float *o) { if (E->cho < 0 || E->cho >= C3_NVAI || !c3_vai[E->cho].song) return 0; const c3vai *S = &c3_vai[E->cho]; memcpy(o, S->nong, 12); if (S->loai == 6) { float k = E->s & 2 ? 1.45f : -1.45f; o[0] += cosf(S->mat) * k; o[2] -= sinf(S->mat) * k; } return 1; }
static void c3_hu_tia(const c3hu *E) {
    float A[3] = {E->x, E->y, E->z}, B[3] = {E->x2, E->y2, E->z2}, d[3], t = E->t; c3_dau_nong(E, A); for (int i = 0; i < 3; i++) d[i] = B[i] - A[i]; float L = sqrtf(c3_dot(d, d)) + 1e-4f; uint32_t s = E->s; const float *m = c3_ms[E->kieu & 3];
#define DIEM(k, o) float o[3] = {A[0] + d[0] * (k), A[1] + d[1] * (k), A[2] + d[2] * (k)}
    if (E->kieu == 1) { float a = 1 - t / .16f; if (a <= 0) return; a *= a; c3_dai(A, B, .055f, .055f, 0, L * .3f, T_TIA, V_CONG, .5f, 1.1f, 1.4f, a * 1.2f, a); c3_dai(A, B, .16f, .16f, 0, L * .2f, T_TIA, V_CONG, m[0], m[1], m[2], a * .75f, a * .6f); c3_dai(A, B, .014f, .014f, 0, L, T_TIA, V_CONG, 2, 2, 2, a * 1.3f, a * 1.3f); }
    else if (E->kieu == 2) { float a = 1 - t / .20f; if (a <= 0) return; for (int lop = 0; lop < 2; lop++) { uint32_t q = s + (uint32_t)(t / .045f) * 77 + lop * 991; float P[3] = {A[0], A[1], A[2]}; int n = 4 + (int)(L / 7); if (n > 12) n = 12; float bien = lop ? .55f : .28f; for (int i = 1; i <= n; i++) { float k = (float)i / n, e = i == n ? 0 : bien * (L > 12 ? 1 : L / 12); float Q[3] = {A[0] + d[0] * k + c3_ngd(&q) * e, A[1] + d[1] * k + c3_ngd(&q) * e, A[2] + d[2] * k + c3_ngd(&q) * e}; c3_dai(P, Q, lop ? .10f : .17f, lop ? .10f : .17f, i * .5f, i * .5f + .5f, T_SET, V_CONG, 1.1f, 1.2f, 1.7f, a * (lop ? .7f : 1.2f), a * (lop ? .7f : 1.2f)); if (!lop) c3_dai(P, Q, .30f, .30f, 0, 1, T_TIA, V_CONG, .35f, .42f, .95f, a * .35f, a * .35f); memcpy(P, Q, 12); } } }
    else if (E->kieu == 0) { float v = 46, x = t * v; for (int i = 0; i < 6; i++) { float k = (x - i * .95f) / L; if (k < 0 || k > 1) continue; DIEM(k, o); float r = .10f + .06f * c3_nn(&s), w = sinf(t * 22 + i * 1.9f) * .08f; c3_dom(o[0] + w, o[1] + sinf(t * 17 + i) * .07f, o[2] - w, r, 0, T_BONG, V_TRON, 1, 1, 1, .95f); c3_dom(o[0] + w, o[1], o[2] - w, r * 1.9f, 0, T_SANG, V_CONG, .3f, .7f, .9f, .35f); } }
    else { float v = 38, x = t * v; for (int i = 0; i < 9; i++) { float k = (x - i * .55f) / L; if (k < 0 || k > 1) continue; DIEM(k, o); float g = i / 9.0f, r = .16f + .30f * k + .10f * g; c3_dom(o[0] + c3_ngd(&s) * .10f, o[1] + c3_ngd(&s) * .10f, o[2] + c3_ngd(&s) * .10f, r, t * 9 + i * 1.3f, i & 1 ? T_LUA : T_KHOI, V_CONG, 1.5f - .3f * g, .75f - .30f * g, .22f, .95f - .7f * g); } c3_dom(A[0] + d[0] * (x / L > 1 ? 1 : x / L), A[1] + d[1] * (x / L > 1 ? 1 : x / L), A[2] + d[2] * (x / L > 1 ? 1 : x / L), .55f, 0, T_SANG, V_CONG, 1.3f, .55f, .15f, x / L > 1 ? 0 : .8f); }
}
static void c3_hu_no(const c3hu *E) {            /* trung dan / no: r = co, kieu = loai sung, 4 = da / dat, 5 = to nhen, 6 = mau bui xuong */
    float t = E->t, R = E->r > 0 ? E->r : 1; uint32_t s = E->s | 1; static const float M[7][3] = {{.6f, .95f, 1.1f}, {.5f, 1.1f, 1.3f}, {.9f, 1.0f, 1.6f}, {1.4f, .62f, .18f}, {.75f, .62f, .45f}, {.8f, 1.1f, .5f}, {.9f, .85f, .7f}}; int kd = E->kieu < 0 || E->kieu > 6 ? 4 : E->kieu; const float *m = M[kd]; float x = E->x, y = E->y, z = E->z;
    float a = 1 - t / .18f; if (a > 0 && kd != 4) { c3_dom(x, y, z, R * (.55f + 1.6f * t), 0, T_SANG, V_CONG, m[0] * 1.3f, m[1] * 1.3f, m[2] * 1.3f, a); c3_dom(x, y, z, R * .5f, E->s & 7, T_TOE, V_CONG, 1.6f, 1.6f, 1.6f, a); }
    a = 1 - t / .35f; if (a > 0) c3_dom(x, y, z, R * (.25f + 3.0f * t), 0, T_VONG, V_CONG, m[0], m[1], m[2], a * .55f);
    int n = R > 1.5f ? 26 : 10; for (int i = 0; i < n; i++) { float g = c3_nn(&s) * 6.283f, e = c3_nn(&s) * 1.35f, v = (1.6f + 4.2f * c3_nn(&s)) * sqrtf(R), life = .30f + .45f * c3_nn(&s), k = t / life, vx = cosf(g) * cosf(e) * v, vz = sinf(g) * cosf(e) * v, vy = sinf(e) * v; if (k >= 1) continue; float px = x + vx * t, py = y + vy * t - 4.9f * t * t * (kd == 0 ? .25f : 1), pz = z + vz * t, al = 1 - k * k;
        if (kd == 0) c3_dom(px, py, pz, (.05f + .07f * c3_nn(&s)) * sqrtf(R), 0, T_BONG, V_TRON, 1, 1, 1, al); else if (kd == 4 || kd == 6) { c3_dom(px, py, pz, (.05f + .09f * c3_nn(&s)) * R, g + t * 6, T_BUI, V_TRON, m[0], m[1], m[2], al); } else { float A[3] = {px, py, pz}, B[3] = {px - vx * .045f, py - (vy - 9.8f * t) * .045f, pz - vz * .045f}; c3_dai(A, B, .022f * sqrtf(R), .006f, 0, 1, T_TIA, V_CONG, m[0] * 1.3f, m[1] * 1.3f, m[2] * 1.3f, al * 1.2f, 0); } }
    int nk = kd == 1 || kd == 0 ? 2 : R > 1.5f ? 9 : 4; for (int i = 0; i < nk; i++) { float g = c3_nn(&s) * 6.283f, q = c3_nn(&s), life = .55f + .75f * q, k = t / life; if (k >= 1) continue; float rr = R * (.22f + .75f * k), dx = cosf(g) * R * .45f * k, dz = sinf(g) * R * .45f * k, dy = (.35f + .9f * k) * R * .55f, al = (1 - k) * .55f; if (kd == 3) { c3_dom(x + dx, y + dy * .7f, z + dz, rr * .8f, g + t, T_KHOI, V_TRON, .20f, .18f, .17f, al * .8f); if (k < .55f) c3_dom(x + dx * .7f, y + dy * .4f, z + dz * .7f, rr * .8f, g - t * 2, i & 1 ? T_LUA : T_KHOI, V_CONG, 1.5f, .70f, .20f, (1 - k / .55f) * .95f); } else { float c = kd == 4 ? .62f : .80f; c3_dom(x + dx, y + dy * .6f, z + dz, rr, g + t, T_KHOI, V_TRON, c * (kd == 4 ? .95f : m[0] * .8f), c * (kd == 4 ? .85f : m[1] * .8f), c * (kd == 4 ? .70f : m[2] * .8f), al * (kd == 4 ? .9f : .45f)); } }
}
static void c3_hu_loe(const c3hu *E) {           /* lua dau nong cua nguoi o cho E->cho */
    float p[3]; if (!c3_dau_nong(E, p)) return; float a = 1 - E->t / .09f; if (a <= 0) return; const float *m = c3_ms[E->kieu & 3]; float q = (E->s & 255) * .1f; c3_dom(p[0], p[1], p[2], .34f, 0, T_SANG, V_CONG, m[0] * 1.3f, m[1] * 1.3f, m[2] * 1.3f, a); c3_dom(p[0], p[1], p[2], .20f + .10f * (E->s & 1), q, E->kieu == 3 ? T_LUA : T_TOE, V_CONG, 1.6f, 1.5f, 1.4f, a); if (E->kieu == 0) c3_dom(p[0], p[1], p[2], .12f + .5f * E->t, 0, T_VONG, V_CONG, .7f, 1, 1.1f, a);
}
static void c3_hu_dan(const c3hu *E) {           /* vien dan boss dang bay: 0 cau nguyen rua, 1 da tang, 2 to nhen, 3 cau lua, 4 ten lua, 5 cau xuong */
    float t = E->t, R = E->r, x = E->x, y = E->y, z = E->z; uint32_t s = E->s | 1; static const float M[6][3] = {{1.0f, .75f, .30f}, {.8f, .7f, .55f}, {.75f, 1.0f, .45f}, {1.4f, .60f, .16f}, {1.3f, .62f, .25f}, {.45f, 1.2f, .85f}}; const float *m = M[E->kieu % 6];
    if (E->kieu == 1) { c3_dom(x, y, z, R, t * 3, T_BUI, V_TRON, .62f, .56f, .50f, 1); c3_dom(x + .1f, y, z, R * .8f, -t * 4, T_BUI, V_TRON, .50f, .46f, .42f, 1); } else { c3_dom(x, y, z, R * 1.9f, 0, T_SANG, V_CONG, m[0], m[1], m[2], .85f); c3_dom(x, y, z, R, t * 7, E->kieu == 3 || E->kieu == 4 ? T_LUA : T_KHOI, V_CONG, m[0] * 1.2f, m[1] * 1.2f, m[2] * 1.2f, 1); c3_dom(x, y, z, R * .5f, 0, T_SANG, V_CONG, 1.6f, 1.6f, 1.5f, 1); }
    for (int i = 1; i < 9; i++) { float k = i / 9.0f; c3_dom(x - E->x2 * k * .28f + c3_ngd(&s) * .12f * R, y - E->y2 * k * .28f + c3_ngd(&s) * .12f * R, z - E->z2 * k * .28f + c3_ngd(&s) * .12f * R, R * (1 - .5f * k), t * 5 + i, i > 5 || E->kieu == 1 ? T_KHOI : T_KHOI, i > 5 || E->kieu == 1 ? V_TRON : V_CONG, i > 5 ? .35f : m[0], i > 5 ? .33f : m[1], i > 5 ? .32f : m[2], (1 - k) * .7f); }
}
static void c3_hu_phun(const c3hu *E0) {         /* phun lua / to tu diem (x y z), hoac tu mieng boss E->cho, theo huong (x2 y2 z2), dai r */
    c3hu E1 = *E0; const c3hu *E = &E1; if (E1.cho >= 0 && E1.cho < C3_NVAI && c3_vai[E1.cho].song) { E1.x = c3_vai[E1.cho].dau[0]; E1.y = c3_vai[E1.cho].dau[1]; E1.z = c3_vai[E1.cho].dau[2]; }
    uint32_t s = E->s | 1; float t = E->t; for (int i = 0; i < 46; i++) { float ph = c3_nn(&s), k = t * 1.7f + ph; k -= floorf(k); float g = c3_ngd(&s), e = c3_ngd(&s), sp = .22f * k * E->r, x = E->x + E->x2 * E->r * k + g * sp, y = E->y + E->y2 * E->r * k + e * sp * .7f + k * k * .5f, z = E->z + E->z2 * E->r * k + c3_ngd(&s) * sp, r = E->r * (.035f + .15f * k); if (E->kieu == 5) { c3_dom(x, y, z, r * .8f, ph * 6 + t * 2, T_KHOI, V_TRON, .72f, .95f, .55f, (1 - k) * .65f); continue; } if (k < .72f) c3_dom(x, y, z, r, ph * 6 + t * 5, i % 3 ? T_KHOI : T_LUA, V_CONG, 1.6f - .5f * k, .90f - .62f * k, .30f - .2f * k, (1 - k / .72f) * .9f + .05f); else c3_dom(x, y, z, r * 1.1f, ph * 6 + t, T_KHOI, V_TRON, .22f, .20f, .19f, (1 - k) * 1.1f); } c3_dom(E->x, E->y, E->z, .7f, 0, T_SANG, V_CONG, 1.5f, .8f, .3f, E->kieu == 5 ? 0 : .8f);
}
static void c3_hu_vung(const c3hu *E) {          /* vong canh bao tren dat: t = 0..1 nap day ; x2 = kieu mau 0 do, 1 vang, 2 xanh */
    static const float M[3][3] = {{1.5f, .22f, .12f}, {1.4f, .95f, .25f}, {.3f, 1.0f, 1.4f}}; const float *m = M[E->kieu > 2 || E->kieu < 0 ? 0 : E->kieu]; int n = E->r > 5 ? 8 : 5; c3_mat_dat(E->x, E->z, E->r * 1.24f, K.t * .5f, T_VONG, V_CONG, m[0], m[1], m[2], .85f, n); float k = E->t > 1 ? 1 : E->t; c3_mat_dat(E->x, E->z, E->r * 1.24f * k + .05f, -K.t * .4f, T_VONG, V_CONG, m[0], m[1], m[2], .55f, n); c3_mat_dat(E->x, E->z, E->r * 1.0f, 0, T_SANG, V_CONG, m[0], m[1] * .8f, m[2] * .8f, .20f + .22f * k, n);
}
static void c3_hu_song(const c3hu *E) {          /* song xung kich lan tren dat + bui */
    float k = E->t / .7f; if (k >= 1) return; float R = E->r * (.15f + 1.0f * sqrtf(k)), a = (1 - k) * (1 - k); static const float M[3][3] = {{1.2f, .75f, .40f}, {.5f, 1.0f, 1.3f}, {.9f, 1.1f, .5f}}; const float *m = M[E->kieu > 2 || E->kieu < 0 ? 0 : E->kieu]; c3_mat_dat(E->x, E->z, R * 1.24f, 0, T_VONG, V_CONG, m[0], m[1], m[2], a * 1.2f, 8); uint32_t s = E->s | 1; int n = 26; for (int i = 0; i < n; i++) { float g = i * 6.283f / n + c3_nn(&s) * .2f, q = R * (.80f + .25f * c3_nn(&s)), x = E->x + cosf(g) * q, z = E->z + sinf(g) * q; c3_dom(x, c3_cao(x, z) + .25f + .9f * k, z, E->r * (.07f + .13f * k), g + K.t, T_KHOI, V_TRON, .66f, .58f, .46f, a * .75f); }
}
static void c3_hu_chieu(const c3hu *E) {         /* chieu lon: kieu 0 mua bong bong, 1 phao laser, 2 loi than, 3 rong lua. Tam (x y z), ban kinh r ; 1 va 3: tu (x y z) toi (x2 y2 z2) */
    float t = E->t; uint32_t s = E->s | 1; if (E->kieu == 0) { for (int i = 0; i < 30; i++) { float g = c3_nn(&s) * 6.283f, q = sqrtf(c3_nn(&s)) * E->r, tr = c3_nn(&s) * 1.1f, h = 9 - (t - tr) * 13, x = E->x + cosf(g) * q, z = E->z + sinf(g) * q, y = c3_cao(x, z); if (h > 9) continue; if (h > 0) { c3_dom(x + sinf(t * 5 + i) * .15f, y + h, z, .55f + .35f * c3_nn(&s), 0, T_BONG, V_TRON, 1, 1, 1, 1); } else { c3hu n; memset(&n, 0, sizeof n); n.kieu = 0; n.x = x; n.y = y + .2f; n.z = z; n.r = 1.4f; n.t = -h / 13; n.s = s; if (n.t < .8f) c3_hu_no(&n); } } c3_mat_dat(E->x, E->z, E->r * 1.2f, t, T_VONG, V_CONG, .4f, .9f, 1.2f, t > 1.6f ? 0 : .7f, 8); return; }
    if (E->kieu == 1) { float a = t < .25f ? t * 4 : t < 1.1f ? 1 : 1 - (t - 1.1f) / .35f; if (a <= 0) return; float A[3] = {E->x, E->y, E->z}, B[3] = {E->x2, E->y2, E->z2}; if (E->cho >= 0 && E->cho < C3_NVAI && c3_vai[E->cho].song) memcpy(A, c3_vai[E->cho].nong, 12); float ru = 1 + .12f * sinf(t * 70), w = E->r * a * ru; c3_dai(A, B, w * 2.4f, w * 2.6f, t * -6, t * -6 + 5, T_TIA, V_CONG, .20f, .65f, 1.0f, .8f, .8f); c3_dai(A, B, w * 1.1f, w * 1.2f, t * -9, t * -9 + 7, T_TIA, V_CONG, .7f, 1.3f, 1.6f, 1.1f, 1.1f); c3_dai(A, B, w * .4f, w * .45f, 0, 6, T_TIA, V_CONG, 2, 2, 2, 1.2f, 1.2f); c3_dom(A[0], A[1], A[2], E->r * 1.7f * a, t * 4, T_TOE, V_CONG, 1.2f, 1.6f, 1.9f, a); c3_dom(B[0], B[1], B[2], E->r * 3.0f * a, t * 3, T_SANG, V_CONG, .8f, 1.4f, 1.8f, a); for (int i = 0; i < 14; i++) { float k = c3_nn(&s) + t * .8f; k -= floorf(k); float g = i * 2.4f + t * 9, x = A[0] + (B[0] - A[0]) * k + cosf(g) * w * 1.3f, y = A[1] + (B[1] - A[1]) * k + sinf(g) * w * 1.3f, z = A[2] + (B[2] - A[2]) * k; c3_dom(x, y, z, .16f, 0, T_TOE, V_CONG, .7f, 1.4f, 1.8f, a); } return; }
    if (E->kieu == 2) { for (int i = 0; i < 9; i++) { float tr = i ? c3_nn(&s) * .9f : 0, g = c3_nn(&s) * 6.283f, q = i ? sqrtf(c3_nn(&s)) * E->r * .85f : 0, x = E->x + cosf(g) * q, z = E->z + sinf(g) * q, y = c3_cao(x, z), u = t - tr; uint32_t sd = s; if (u < 0 || u > .9f) continue; if (u < .26f) { float a = 1 - u / .26f; for (int l = 0; l < 2; l++) { uint32_t p = sd + l * 77 + (uint32_t)(u / .05f) * 13; float P[3] = {x + c3_ngd(&p) * 3, y + 34, z + c3_ngd(&p) * 3}; for (int k = 1; k <= 7; k++) { float f = k / 7.0f, e = (1 - f) * 2.6f, Q[3] = {x + c3_ngd(&p) * e, y + 34 * (1 - f), z + c3_ngd(&p) * e}; c3_dai(P, Q, l ? .35f : .75f, l ? .35f : .75f, k * .5f, k * .5f + .5f, T_SET, V_CONG, 1.3f, 1.35f, 1.9f, a * 1.3f, a * 1.3f); if (!l) c3_dai(P, Q, 1.6f, 1.6f, 0, 1, T_TIA, V_CONG, .35f, .40f, 1.0f, a * .5f, a * .5f); memcpy(P, Q, 12); } } } c3hu n; memset(&n, 0, sizeof n); n.kieu = 2; n.x = x; n.y = y + .3f; n.z = z; n.r = 2.6f; n.t = u; n.s = sd; c3_hu_no(&n); } c3_mat_dat(E->x, E->z, E->r * 1.2f, -t, T_VONG, V_CONG, .7f, .8f, 1.6f, t > 1.5f ? 0 : .7f, 8); return; }
    { float dx = E->x2 - E->x, dy = E->y2 - E->y, dz = E->z2 - E->z, L = sqrtf(dx * dx + dy * dy + dz * dz) + .01f, nx = dz / L, nz = -dx / L, v = t * 1.05f; for (int i = 34; i >= 0; i--) { float k = v - i * .020f; if (k < 0 || k > 1) continue; float w = sinf(k * 13 - t * 3) * E->r * .55f, h = 1.0f + .8f * cosf(k * 13 - t * 3) + .5f, x = E->x + dx * k + nx * w, z = E->z + dz * k + nz * w, y = E->y + dy * k + h - .6f, g = i / 34.0f, r = E->r * (.62f - .42f * g); if (i % 2 == 0) c3_dom(x, y, z, r * 1.7f, 0, T_SANG, V_CONG, .9f, .28f, .06f, .20f * (1 - g)); if (i % 2) c3_dom(x, y, z, r * 1.05f, i * 1.3f + t * 8, T_KHOI, V_TRON, 1.05f, .30f - .12f * g, .06f, .62f - .40f * g); else c3_dom(x, y, z, r, i * 1.3f + t * 8, T_LUA, V_CONG, 1.15f, .46f - .22f * g, .09f, .50f - .32f * g); if (i % 3 == 0) c3_dom(x, y + r * .9f, z, r * .7f, 0, T_LUA, V_CONG, 1.1f, .40f, .08f, .45f * (1 - g)); if (i == 0) { c3_dom(x, y, z, r * .8f, 0, T_SANG, V_CONG, 1.3f, .85f, .35f, .75f); float gx = dx / L, gz = dz / L; for (int b = -1; b < 2; b += 2) { c3_dom(x + gx * r * .5f + nx * b * r * .35f, y + r * .35f, z + gz * r * .5f + nz * b * r * .35f, r * .22f, 0, T_SANG, V_CONG, 2, 2, 1.6f, 1.2f); float A[3] = {x + nx * b * r * .3f, y + r * .6f, z + nz * b * r * .3f}, B[3] = {A[0] - gx * r * 1.5f + nx * b * r * .5f, A[1] + r * .8f, A[2] - gz * r * 1.5f + nz * b * r * .5f}; c3_dai(A, B, r * .22f, .02f, 0, 1, T_TIA, V_CONG, 1.7f, 1.0f, .3f, 1, .2f); } } } }
}
static void c3_hu_khoi(const c3hu *E) {          /* cot khoi / lua chay lien tuc: kieu 0 khoi, 1 lua trai */
    uint32_t s = E->s | 1; int n = E->kieu ? 9 : 12; for (int i = 0; i < n; i++) { float ph = c3_nn(&s), k = K.t * (E->kieu ? .9f : .16f) + ph; k -= floorf(k); float h = E->r * (E->kieu ? 1.5f : 7) * k, r = E->r * (E->kieu ? .55f - .35f * k : .5f + 1.6f * k), x = E->x + sinf(ph * 40 + K.t * .7f) * E->r * .25f * (1 + k * 2) + k * (E->kieu ? .1f : 2.2f) * E->r, z = E->z + cosf(ph * 31) * E->r * .3f; if (E->kieu) c3_dom(x, E->y + h * .8f, z, r, ph * 6, i % 2 ? T_LUA : T_KHOI, V_CONG, 1.5f, .72f, .20f, (1 - k) * .9f); else c3_dom(x, E->y + h, z, r, ph * 6 + K.t * .2f, T_KHOI, V_TRON, .30f, .29f, .30f, (k < .1f ? k * 10 : 1 - k) * .55f); }
}
static void c3_ve_bo(void) {                    /* tuong nang luong cua bo: rem xanh trong co luoi, vach sang men theo mat dat */
    if (!c3_bo.co) return; float R = c3_bo.r; int n = R > 120 ? 96 : R > 40 ? 64 : 40; float cung = 6.2831853f * R / n;
    for (int i = 0; i < n; i++) { float am = (i + .5f) * 6.2831853f / n, mx = c3_bo.x + sinf(am) * R - K.C[0], mz = c3_bo.z + cosf(am) * R - K.C[2], d = hypotf(mx, mz); if (d > 440 || mx * K.D[0] + mz * K.D[2] < -cung) continue;
        float dd = (d > 60 ? 1 : .62f + d / 158) * (d > 260 ? (440 - d) / 180 : 1); int chia = d < 45 ? 4 : d < 110 ? 2 : 1; for (int c = 0; c < chia; c++) { float a0 = (i + (float)c / chia) * 6.2831853f / n, a1 = (i + (float)(c + 1) / chia) * 6.2831853f / n, x0 = c3_bo.x + sinf(a0) * R, z0 = c3_bo.z + cosf(a0) * R, x1 = c3_bo.x + sinf(a1) * R, z1 = c3_bo.z + cosf(a1) * R, g0 = c3_cao(x0, z0), g1 = c3_cao(x1, z1), u0 = (i + (float)c / chia) * cung / 9 + K.t * .03f, u1 = (i + (float)(c + 1) / chia) * cung / 9 + K.t * .03f; if (g0 < 0) g0 = 0; if (g1 < 0) g1 = 0;
            static const float YY[4] = {-.6f, 2.4f, 15, 42}, AA[4] = {.92f, .50f, .30f, 0};
            for (int lop = 0; lop < 3; lop++) { c3hat *h = c3_hat(); if (!h) return; h->d = d - lop * .01f; h->tex = T_BO; h->kieu = V_TRON | 16; for (int k = 0; k < 4; k++) { int e = k == 1 || k == 2, t = k >= 2; c3v *v = &h->v[k]; float y = (e ? g1 : g0) + YY[lop + t]; c3_nhin(v, e ? x1 : x0, y, e ? z1 : z0); v->u = e ? u1 : u0; v->v = -y / 9 - K.t * .05f; float m = lop == 0 && !t ? 1.25f : 1; c3_mauv(v, .30f * m, .58f * m, 1.18f * m, AA[lop + t] * dd, d * .35f); } }
            if (d < 170) { float A[3] = {x0, g0 + .14f, z0}, B[3] = {x1, g1 + .14f, z1}; c3_dai(A, B, .20f, .20f, 0, 1, T_TIA, V_CONG, .55f, 1.0f, 1.7f, dd, dd); } } }
}
/* du: vom vai soc + day */
static void c3_ve_du(int l, const c3vai *S) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int nu = 10, nv = 4, g0 = q->nv; if (g0 + 200 > q->mv) return; float yaw = S->ngam, cy = cosf(yaw), sy = sinf(yaw), lac = .10f * sinf(K.t * 1.7f + S->lx), f0 = c3_mu(S->xa) * 64, kh = S->tg < .5f ? c3_em(0, .5f, S->tg) : 1; static const float MU[4][3] = {{.75f, .22f, .16f}, {.86f, .84f, .78f}, {.20f, .36f, .62f}, {.92f, .62f, .18f}};
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { float a = (i / (float)nu - .5f) * 2.35f, b = (j / (float)nv - .5f), x = sinf(a) * 2.9f * kh, y = 2.2f + cosf(a) * 2.35f * (.4f + .6f * kh) - b * b * .9f + .05f * sinf(K.t * 7 + i * 1.7f + j), z = b * 2.6f * kh + .12f * sinf(K.t * 3 + i), px = x + lac * y, wx = S->x + px * cy + z * sy, wy = S->y + y + 1.0f, wz = S->z - px * sy + z * cy; c3v *v = q->v + q->nv++; c3_nhin(v, wx, wy, wz); v->u = i * .5f; v->v = j * .5f; v->s = v->t = v->d = 0; v->f = f0; float n[3] = {sinf(a) * cy, cosf(a), -sinf(a) * sy}, su = n[0] * C3_NANG[0] + n[1] * C3_NANG[1] + n[2] * C3_NANG[2]; su = su * .5f + .5f; const float *m = MU[(i / 2 + S->tex) & 3]; for (int c = 0; c < 3; c++) { float A = (.55f + c3_mau_nang[c] * su * .8f) * m[2 - c] * 13500; v->a[c] = v->n[c] = A > 16400 ? 16400 : A; } }
    c3_chieu_luoi(q, g0, (nu + 1) * (nv + 1), h); for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { int p = j * (nu + 1) + i; c3_tg(q, h, g0, p, p + 1, p + nu + 2, V_DAC, 28, 28, 0, 1); c3_tg(q, h, g0, p, p + nu + 2, p + nu + 1, V_DAC, 28, 28, 0, 1); }
}
static int c3_ssh(const void *a, const void *b) { float x = c3_h_[*(const int *)a].d, y = c3_h_[*(const int *)b].d; return x > y ? -1 : x < y; }
static void c3_hieu_ung(void) {
    c3_nh_ = 0; for (int i = 0; i < c3_nhu; i++) { const c3hu *E = &c3_hu[i]; switch (E->loai) { case 1: c3_hu_tia(E); break; case 2: c3_hu_no(E); break; case 3: c3_hu_loe(E); break; case 4: c3_hu_vung(E); break; case 5: c3_hu_song(E); break; case 6: c3_hu_dan(E); break; case 7: c3_hu_phun(E); break; case 8: c3_hu_chieu(E); break; case 9: c3_hu_khoi(E); break; case 10: c3_dom(E->x, E->y, E->z, E->r, 0, T_SANG, V_CONG, (E->mau >> 16 & 255) / 170.0f, (E->mau >> 8 & 255) / 170.0f, (E->mau & 255) / 170.0f, .8f); break; } }
    c3_ve_bo(); if (!c3_nh_) return; static int *th; static int mt; if (mt < c3_nh_) { mt = c3_nh_ + 512; th = (int *)realloc(th, (size_t)mt * 4); } for (int i = 0; i < c3_nh_; i++) th[i] = i; qsort(th, (size_t)c3_nh_, 4, c3_ssh);
    c3kho *q = &c3_kho[0]; c3nhap *n = &c3_nh[0]; for (int i = 0; i < c3_nh_; i++) { c3hat *h = &c3_h_[th[i]]; if (q->nv + 24 > q->mv) break; int g = q->nv; memcpy(q->v + g, h->v, sizeof h->v); q->nv += 4; c3_chieu_luoi(q, g, 4, n); int k = h->kieu & 7; c3_tg(q, n, g, 0, 1, 2, k, h->tex, h->kieu >> 3, 0, 1); c3_tg(q, n, g, 0, 2, 3, k, h->tex, h->kieu >> 3, 0, 1); }
}
/* ================================================================== hau ky: khu rang cua theo mep do sau, chinh mau, phong len man that */
static uint32_t *c3_px2; static size_t c3_px2n; static uint8_t c3_lut[3][256]; static int c3_lutco; static float c3_dau_mau; /* 0..1 man do khi trung don */ static float c3_ngoaibo;
static struct { uint32_t *px; int w, h, stride, x0, y0, x1, y1; } c3_ra;
static void c3_lam_lut(void) {
    if (c3_lutco) return; c3_lutco = 1; for (int c = 0; c < 3; c++) for (int i = 0; i < 256; i++) { float x = i / 255.0f, y = x - .050f * sinf(6.2831853f * x); y = y * (c == 0 ? .965f : c == 1 ? 1.0f : 1.015f) + (c == 0 ? .012f : c == 2 ? -.004f : 0); y = y < 0 ? 0 : y > 1 ? 1 : y; c3_lut[c][i] = (uint8_t)(y * 255 + .5f); }
}
static inline uint32_t c3_tb5(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) {       /* (a + 2b + 2c + 2d + e) / 8 */
    uint32_t rb = (a & 0xFF00FF) + 2 * (b & 0xFF00FF) + 2 * (c & 0xFF00FF) + 2 * (d & 0xFF00FF) + (e & 0xFF00FF), g = (a >> 8 & 255) + 2 * (b >> 8 & 255) + 2 * (c >> 8 & 255) + 2 * (d >> 8 & 255) + (e >> 8 & 255); return (rb >> 3 & 0xFF00FF) | (g >> 3 & 255) << 8;
}
static void c3_viec_hau(int l, int b) {
    (void)l; int W = K.W, H = K.H, Y0 = b * 18, Y1 = Y0 + 18; if (Y1 > H) Y1 = H; const uint32_t *p = K.px; const float *z = K.zb; float cx = W * .5f, cy = H * .5f, iv = 1 / (cx * cx + cy * cy); uint32_t hat = (uint32_t)(K.t * 977) * 2654435761u + (uint32_t)b * 97; int doi = (int)(c3_dau_mau * 150), bo = (int)(c3_ngoaibo * 70);
    for (int y = Y0; y < Y1; y++) {
        const uint32_t *q = p + (size_t)y * W; const float *w = z + (size_t)y * W; uint32_t *o = c3_px2 + (size_t)y * W; float dy = (y - cy) * (y - cy);
        for (int x = 0; x < W; x += 8) {                      /* toi goc tinh 1 lan cho 8 diem */
            float d = ((x + 4 - cx) * (x + 4 - cx) + dy) * iv; int vg = 256 - (int)(d * d * 62), e = x + 8 < W ? x + 8 : W, do2 = (int)(doi * d * 1.6f) + bo; if (do2 > 200) do2 = 200;
            for (int i = x; i < e; i++) {
                uint32_t c = q[i]; if (y > 1 && y < H - 2 && i > 1 && i < W - 2) { float m = w[i], nguong = m * .035f + 1e-5f, u = fabsf(w[i - W] - m), v = fabsf(w[i + W] - m), le = fabsf(w[i - 1] - m), r = fabsf(w[i + 1] - m), dn = u > v ? u : v, ng = le > r ? le : r; if (dn > nguong || ng > nguong) c = dn >= ng ? c3_tb5(q[i - 2], q[i - 1], c, q[i + 1], q[i + 2]) : c3_tb5(q[i - 2 * W], q[i - W], c, q[i + W], q[i + 2 * W]); }
                int R = c >> 16 & 255, G = c >> 8 & 255, B = c & 255; hat = hat * 1664525u + 1013904223u; int gr = (int)(hat >> 29) - 3; R = (c3_lut[2][R] * vg >> 8) + gr; G = (c3_lut[1][G] * vg >> 8) + gr; B = (c3_lut[0][B] * vg >> 8) + gr; if (do2) { R += ((190 - R) * do2) >> 8; G -= (G * do2) >> 8; B += (((bo ? 110 : 10) - B) * do2) >> 8; }
                o[i] = 0xFF000000u | (uint32_t)(R < 0 ? 0 : R > 255 ? 255 : R) << 16 | (uint32_t)(G < 0 ? 0 : G > 255 ? 255 : G) << 8 | (uint32_t)(B < 0 ? 0 : B > 255 ? 255 : B);
            }
        }
    }
}
/* phong len vung dich (song tuyen) */
static void c3_viec_ra(int l, int b) {
    (void)l; int w = c3_ra.w, h = c3_ra.h, Y0 = b * 24, Y1 = Y0 + 24; if (Y1 > h) Y1 = h; int fx = (int)(((int64_t)K.W << 16) / w), fy = (int)(((int64_t)K.H << 16) / h);
    for (int y = Y0; y < Y1; y++) {
        int Y = c3_ra.y0 + y; int sy = y * fy + (fy >> 1) - 32768; if (sy < 0) sy = 0; int j = sy >> 16, wy = sy >> 8 & 255; const uint32_t *a = c3_px2 + (size_t)j * K.W, *d = j + 1 < K.H ? a + K.W : a; uint32_t *o = c3_ra.px + (size_t)Y * c3_ra.stride + c3_ra.x0; int sx = (fx >> 1) - 32768;
        c3u8 WY = (c3u8)c3_deu(wy), IY = (c3u8)c3_deu(256 - wy); for (int x = 0; x < w; x++, sx += fx) { int s = sx < 0 ? 0 : sx, i = s >> 16, u = s >> 8 & 255, i1 = i + 1 < K.W ? i + 1 : i; c3u8 r = ((c3u8)c3_mo(a[i], a[i1]) * IY + (c3u8)c3_mo(d[i], d[i1]) * WY) >> 8, k = {(uint16_t)(256 - u), (uint16_t)(256 - u), (uint16_t)(256 - u), (uint16_t)(256 - u), (uint16_t)u, (uint16_t)u, (uint16_t)u, (uint16_t)u}; r *= k; o[x] = c3_dong((c3i8)((r + (c3u8)c3_cao4((c3i8)r)) >> 8)) | 0xFF000000u; }
    }
}
static void c3_hau(uint32_t *dich, int stride, int x0, int y0, int w, int h) {
    c3_lam_lut(); size_t n = (size_t)K.W * K.H; if (n > c3_px2n) { free(c3_px2); c3_px2 = (uint32_t *)malloc(n * 4 + 64); c3_px2n = n; } c3_chay(c3_viec_hau, (K.H + 17) / 18); if (!dich) return; c3_ra.px = dich; c3_ra.stride = stride; c3_ra.x0 = x0; c3_ra.y0 = y0; c3_ra.w = w; c3_ra.h = h; c3_chay(c3_viec_ra, (h + 23) / 24);
}
/* ================================================================== cua goi tu Java: Graphics.drawRGB(lenh, 0x43543344, ...) ; anh nguoi: drawRegion(anh, cho, loai, ..., 0x435433, ...) */
#define C3_MA 0x43543344
#define C3_MAANH 0x435433
static uint8_t *c3_goi_[4]; static int c3_ngoi; static int c3_rong_ve = 1200; static float c3_ms_tb = 0; static int c3_dem_kh, c3_doi_luc;
static double c3_gio(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec * 1e-6; }
static inline float c3_fl(int32_t v) { float f; memcpy(&f, &v, 4); return f; }
static inline int32_t c3_bi(float f) { int32_t v; memcpy(&v, &f, 4); return v; }
/* tra het bo nho lon khi roi che do */
static void c3_bo_het(void) {
    for (int i = 0; i < C3_NTEX; i++) { for (int k = 0; k < 13; k++) { free(c3_tex[i].m[k]); c3_tex[i].m[k] = 0; } } for (int k = 0; k < 13; k++) { free(c3_nen.m[k]); c3_nen.m[k] = 0; } memset(&c3_troi, 0, sizeof c3_troi);
    for (int i = 0; i < C3_NMH; i++) { free(c3_mh[i].h); memset(&c3_mh[i], 0, sizeof c3_mh[i]); } for (int i = 0; i < C3_NNV; i++) { free(c3_ng[i].h); memset(&c3_ng[i], 0, sizeof c3_ng[i]); }
    for (int i = 0; i < C3_NAV; i++) { for (int f = 0; f < P_HET; f++) { free(c3_avt[i].p[f].v); free(c3_avt[i].p[f].t); } memset(&c3_avt[i], 0, sizeof c3_avt[i]); }
    free(c3_bong); c3_bong = 0; free(c3_vaty); c3_vaty = 0; free(c3_ov); c3_ov = 0; for (int i = 0; i < C3_NL; i++) { c3kho *q = &c3_kho[i]; free(q->v); free(q->t); free(q->kh); free(q->bv); memset(q, 0, sizeof *q); }
    free(K.px); free(K.zb); free(K.bd); free(K.bdT); memset(&K, 0, sizeof K); free(c3_px2); c3_px2 = 0; c3_px2n = 0; for (int i = 0; i < c3_ngoi; i++) free(c3_goi_[i]); c3_ngoi = 0; memset(c3_vai, 0, sizeof c3_vai); memset(c3_q, 0, sizeof c3_q); c3_da_nap = 0; c3_nds2 = c3_nhu = 0; c3_vat = 0; c3_nvat = 0;
}
static void c3_chieu_diem(float x, float y, float z, float lw, float lh, int32_t *o) {
    c3v v; c3_nhin(&v, x, y, z); if (v.z < .3f) { o[0] = -9999; o[1] = 0; o[2] = c3_bi(v.z); return; } float sx = (K.cx + v.x * K.F / v.z) * lw / K.W, sy = (K.cy - v.y * K.F / v.z) * lh / K.H; o[0] = (int)(sx < -9000 ? -9000 : sx > 9000 ? 9000 : sx); o[1] = (int)(sy < -9000 ? -9000 : sy > 9000 ? 9000 : sy); o[2] = c3_bi(v.z);
}
/* a: n so nguyen ; vung ve (diem anh that) x0 y0 w h trong dich ; k = diem that / logic. Tra ve 1 neu da ve */
static int c3_lenh(int32_t *a, int n, uint32_t *px, int stride, int x0, int y0, int w, int h, int k) {
    if (n < 4) return 0;
    if (a[0] == 1) { int len = a[1]; if (len <= 0 || (len + 3) / 4 + 2 > n || c3_ngoi >= 4) return 0; uint8_t *g = (uint8_t *)malloc((size_t)len + 16); memcpy(g, a + 2, (size_t)len); c3_goi_[c3_ngoi++] = g; a[0] = c3_nap(g, (size_t)len); return a[0]; }
    if (a[0] == 4) { c3_bo_het(); return 1; }
    if (a[0] != 2 || !c3_da_nap || w < 16 || h < 16) return 0;
    double t0 = c3_gio(); int ne = a[1], nh = a[2], np = a[20], e0 = 24, h0 = e0 + ne * 16, p0 = h0 + nh * 13; if (ne < 0 || nh < 0 || np < 0 || ne > C3_NVAI || p0 + np * 3 > n) return 0;
    /* co ve: theo suc may. Man doc / vung nho: khong lon hon diem anh that */
    int W = c3_rong_ve, H; if (w < h) { H = c3_rong_ve; if (H > h) H = h; W = (int)((int64_t)H * w / h); } else { if (W > w) W = w; H = (int)((int64_t)W * h / w); } if (H > 1400) H = 1400; W &= ~1; H &= ~1;
    c3_dt = c3_fl(a[11]); if (c3_dt < .001f) c3_dt = .001f; if (c3_dt > .1f) c3_dt = .1f; c3_nds2 = 0; for (int i = 0; i < C3_NVAI; i++) c3_vai[i].song = 0;
    for (int i = 0; i < ne; i++) { const int32_t *q = a + e0 + i * 16; int id = q[0]; if (id < 0 || id >= C3_NVAI) continue; c3vai *S = &c3_vai[id]; S->song = 1; S->loai = q[1]; if (S->loai < 100 && (S->loai < 0 || S->loai >= 24)) S->loai = 2; S->tex = q[2]; S->sung = q[3]; if (S->tt != q[4]) S->tt = q[4]; if (q[5]) { S->moi = 1; c3_q[id].co = 0; S->khan = S->khan2 = 0; } S->x = c3_fl(q[6]); S->y = c3_fl(q[7]); S->z = c3_fl(q[8]); S->ngam = c3_fl(q[9]); S->doc = c3_fl(q[10]); S->tg = c3_fl(q[11]); S->co = c3_fl(q[12]); S->ban = c3_fl(q[13]); S->gt = c3_fl(q[14]); S->wngam = c3_fl(q[15]); c3_dsv[c3_nds2++] = id; }
    c3_nhu = 0; for (int i = 0; i < nh && c3_nhu < 256; i++) { const int32_t *q = a + h0 + i * 13; c3hu *E = &c3_hu[c3_nhu++]; E->loai = q[0]; E->kieu = q[1]; E->cho = q[2]; E->mau = (uint32_t)q[3]; E->x = c3_fl(q[4]); E->y = c3_fl(q[5]); E->z = c3_fl(q[6]); E->x2 = c3_fl(q[7]); E->y2 = c3_fl(q[8]); E->z2 = c3_fl(q[9]); E->r = c3_fl(q[10]); E->t = c3_fl(q[11]); E->s = (uint32_t)q[12]; }
    c3_bo.x = c3_fl(a[15]); c3_bo.z = c3_fl(a[16]); c3_bo.r = c3_fl(a[17]); c3_bo.co = c3_bo.r > 0; c3_dau_mau = c3_fl(a[18]); c3_ngoaibo = c3_fl(a[19]); K.xa = 1;
    c3_tam_y = a[21] >= 200 && a[21] <= 800 ? a[21] * .001f : .5f;
    c3_khung(W, H, c3_fl(a[4]), c3_fl(a[5]), c3_fl(a[6]), c3_fl(a[7]), c3_fl(a[8]), c3_fl(a[9]), c3_fl(a[10]), c3_fl(a[12]), c3_fl(a[13]), c3_fl(a[14])); c3_hau(px, stride, x0, y0, w, h);
    float lw = (float)w / k, lh = (float)h / k; for (int i = 0; i < ne; i++) { int32_t *q = a + e0 + i * 16; int id = q[0]; if (id < 0 || id >= C3_NVAI) continue; const c3vai *S = &c3_vai[id]; float cao = S->loai >= 100 ? (S->tt == D_CHET ? .5f : (S->tex >= 0 && S->tex < C3_NAV && c3_avt[S->tex].co ? c3_avt[S->tex].cao * C3_DL + .16f : 1.75f)) : c3_ng[S->loai].y1 + .3f; c3_chieu_diem(S->x, S->y + cao, S->z, lw, lh, q + 6); }
    for (int i = 0; i < np; i++) { int32_t *q = a + p0 + i * 3; c3_chieu_diem(c3_fl(q[0]), c3_fl(q[1]), c3_fl(q[2]), lw, lh, q); }
    /* tu chinh co ve: may yeu -> ve nho hon ; may khoe -> net hon */
    double ms = c3_gio() - t0; c3_ms_tb = c3_ms_tb <= 0 ? (float)ms : c3_ms_tb * .92f + (float)ms * .08f; c3_dem_kh++; if (c3_dem_kh - c3_doi_luc > 45) { if (c3_ms_tb > 27 && c3_rong_ve > 560) { c3_rong_ve -= 160; if (c3_rong_ve < 560) c3_rong_ve = 560; K.muc = c3_rong_ve < 900 ? 1 : 0; c3_doi_luc = c3_dem_kh; c3_ms_tb *= .8f; } else if (c3_ms_tb < 12 && c3_rong_ve < 1280 && c3_dem_kh - c3_doi_luc > 240) { c3_rong_ve += 80; K.muc = c3_rong_ve < 900 ? 1 : 0; c3_doi_luc = c3_dem_kh; } }
    a[21] = W; a[22] = c3_bi(c3_ms_tb); a[23] = c3_dem[1]; return 1;
}
