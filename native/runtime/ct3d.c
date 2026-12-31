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

/* do cao cua luoi dat dang VE (o b x 2,5 m, moi o 2 tam giac) */
static float c3_sai[3][256]; static uint8_t c3_lod[256];        /* sai so lon nhat (m) cua luoi 5 / 10 / 20 m tren tung manh ; co luoi khung nay */
static float c3_cao_luoi(float x, float z, int b) {
    float fx = x * .4f / b, fz = z * .4f / b; int n = 256 / b, i = (int)fx, j = (int)fz; i = i < 0 ? 0 : i > n - 1 ? n - 1 : i; j = j < 0 ? 0 : j > n - 1 ? n - 1 : j; float a = fx - i, c = fz - j; const float *p = c3_h + (size_t)j * b * C3_N + i * b; float A = p[0], B = p[b], D = p[(size_t)b * C3_N], C = p[(size_t)b * C3_N + b];
    return a >= c ? A + (B - A) * a + (C - B) * c : A + (C - D) * a + (D - A) * c;
}

/* ------------------------------------------------------------------ luong phu */
#define C3_NL 4
/* ban 91b (31/12 20:08 "phai muot hon, nhanh hon"): ca luot viec nam gon trong 1 so 64 bit: ve = luot << 32 | so viec << 16 | viec ke. Luong nao lay duoc ve thi lam.
 * Luong chinh chi cho VIEC xong, khong cho luong phu tinh day: truoc day moi luot phai doi du mat ca nhom, may dien thoai danh thuc luong mat 0,05 - 0,5 ms, 1 khung co 6 - 10 luot.
 * Luong phu tinh day tre thay het viec thi ngu tiep ; vua lam xong thi canh them C3_CANH us (luot sau thuong toi ngay). */
#define C3_CANH 30
static struct { pthread_mutex_t mu; pthread_cond_t co, xong; void (*viec)(int, int); uint64_t ve; uint32_t xongN; int ngu, cho, nl, mo; } c3_ho = {.mu = PTHREAD_MUTEX_INITIALIZER, .co = PTHREAD_COND_INITIALIZER, .xong = PTHREAD_COND_INITIALIZER};
void rt_thread_qos(void);
static inline void c3_nghi(void) {
#if defined(__aarch64__) || defined(__arm__)
    __asm__ __volatile__("yield");
#elif defined(__x86_64__) || defined(__i386__)
    __asm__ __volatile__("pause");
#endif
}
static inline int64_t c3_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000; }
/* lam viec cua luot 'dot' toi khi het */
static void c3_an(int l, uint32_t dot) {
    uint64_t v = __atomic_load_n(&c3_ho.ve, __ATOMIC_ACQUIRE);
    for (;;) {
        uint32_t i = (uint32_t)v & 0xFFFF, n = (uint32_t)v >> 16; if ((uint32_t)(v >> 32) != dot || i >= n) return;
        if (!__atomic_compare_exchange_n(&c3_ho.ve, &v, v + 1, 1, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) continue;
        c3_ho.viec(l, (int)i);          /* luot nay chua the xong khi viec i chua xong, nen viec khong doi */
        if (__atomic_add_fetch(&c3_ho.xongN, 1, __ATOMIC_SEQ_CST) == n && __atomic_load_n(&c3_ho.cho, __ATOMIC_SEQ_CST)) { pthread_mutex_lock(&c3_ho.mu); pthread_cond_signal(&c3_ho.xong); pthread_mutex_unlock(&c3_ho.mu); }
        v = __atomic_load_n(&c3_ho.ve, __ATOMIC_ACQUIRE);
    }
}
static void *c3_luong(void *a) {
    int l = (int)(intptr_t)a; uint32_t d = 0, m; rt_thread_qos();
    for (;;) {
        int64_t han = 0;
        while ((m = (uint32_t)(__atomic_load_n(&c3_ho.ve, __ATOMIC_ACQUIRE) >> 32)) == d) {
            int64_t t = c3_us(); if (!han) han = t + (d ? C3_CANH : 0); if (t < han) { for (int q = 0; q < 24; q++) c3_nghi(); continue; }
            pthread_mutex_lock(&c3_ho.mu); __atomic_add_fetch(&c3_ho.ngu, 1, __ATOMIC_SEQ_CST);
            while ((uint32_t)(__atomic_load_n(&c3_ho.ve, __ATOMIC_SEQ_CST) >> 32) == d) pthread_cond_wait(&c3_ho.co, &c3_ho.mu);
            __atomic_sub_fetch(&c3_ho.ngu, 1, __ATOMIC_SEQ_CST); pthread_mutex_unlock(&c3_ho.mu);
        }
        d = m; c3_an(l, d);
    }
    return 0;
}
int c3_so_luong;                     /* 0 = tu chon */
static void c3_mo_luong(void) {
    if (c3_ho.mo) return;
    long n = c3_so_luong > 0 ? c3_so_luong : sysconf(_SC_NPROCESSORS_ONLN);
    if (c3_so_luong <= 0 && n > 5) n = 4;            /* may 8 nhan: 4 luong la du, nhan yeu khong giup gi */
    n = n < 1 ? 1 : n > C3_NL ? C3_NL : n; c3_ho.nl = 1; c3_ho.mo = 1;
    for (int i = 1; i < n; i++) { pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED); if (pthread_create(&t, &at, c3_luong, (void *)(intptr_t)c3_ho.nl) == 0) c3_ho.nl++; pthread_attr_destroy(&at); }
}
static void c3_chay(void (*f)(int, int), int n) {
    if (n <= 0) return;
    if (c3_ho.nl < 2 || n == 1 || n > 65535) { for (int i = 0; i < n; i++) f(0, i); return; }
    uint32_t dot = (uint32_t)(__atomic_load_n(&c3_ho.ve, __ATOMIC_RELAXED) >> 32) + 1; if (!dot) dot = 1;
    c3_ho.viec = f; __atomic_store_n(&c3_ho.xongN, 0, __ATOMIC_RELAXED); __atomic_store_n(&c3_ho.ve, (uint64_t)dot << 32 | (uint64_t)(uint32_t)n << 16, __ATOMIC_SEQ_CST);
    if (__atomic_load_n(&c3_ho.ngu, __ATOMIC_SEQ_CST) > 0) { pthread_mutex_lock(&c3_ho.mu); pthread_cond_broadcast(&c3_ho.co); pthread_mutex_unlock(&c3_ho.mu); }
    c3_an(0, dot);
    for (int64_t han = 0; __atomic_load_n(&c3_ho.xongN, __ATOMIC_ACQUIRE) != (uint32_t)n;) {
        int64_t t = c3_us(); if (!han) han = t + 60; if (t < han) { for (int q = 0; q < 16; q++) c3_nghi(); continue; }
        pthread_mutex_lock(&c3_ho.mu); __atomic_store_n(&c3_ho.cho, 1, __ATOMIC_SEQ_CST);
        while (__atomic_load_n(&c3_ho.xongN, __ATOMIC_SEQ_CST) != (uint32_t)n) pthread_cond_wait(&c3_ho.xong, &c3_ho.mu);
        __atomic_store_n(&c3_ho.cho, 0, __ATOMIC_SEQ_CST); pthread_mutex_unlock(&c3_ho.mu); break;
    }
}

/* ------------------------------------------------------------------ khung dang ve */
/* a = sang trong bong (B G R, 1.0 = 8192), f = suong (0..124) * 64, n = sang ngoai nang (B G R) ; rieng dat: n = {ty le chat 2 * 64, do dam chi tiet * 64, -} ; u v s t d da nhan w */
typedef struct { float x, y, z, w, u, v, s, t, a[3], f, n[3], d; } c3v;
enum { V_DAC, V_LO, V_DAT, V_NUOC, V_CONG, V_TRON };
typedef struct { uint32_t a, b, c; uint8_t kieu, tex, tex2, bong; uint32_t viec; } c3tam;       /* viec = thu tu (gan truoc) cua viec sinh ra no */
typedef struct c3khoi { int n; struct c3khoi *ke; uint32_t t[61]; } c3khoi;
#define C3_NO 96
#define C3_NB 16                     /* bang cua ban do bong */
typedef struct {
    c3v *v; c3tam *t; int nv, nt, mv, mt; c3khoi *kh; int nkh, mkh; c3khoi *dau[C3_NO][3], *cuoi[C3_NO][3];
    int viec; float *bv; int nbv, mbv; c3khoi *bdau[C3_NB], *bcuoi[C3_NB];                 /* tam giac do bong: 3 dinh (x y d u v) + tex */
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
    float nx, ny, nr, nc, nz;       /* nguoi choi tren man (diem anh): tam, nua rong, nua cao ; nz = xa theo truc nhin, 0 = khong co */
    float xaNg;                     /* may nhin toi nguoi choi (m), 0 = khong co */
    uint32_t *ph; float *zh;        /* anh TRUOC khi ve hieu ung (chi dung o o co hieu ung) ; 1 / do sau cua hieu ung gan nhat, 0 = khong co */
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
    c3tam *t = q->t + q->nt; t->a = a; t->b = b; t->c = c; t->kieu = (uint8_t)kieu; t->tex = (uint8_t)tex; t->tex2 = (uint8_t)tex2; t->bong = (uint8_t)bong; t->viec = (uint32_t)q->viec;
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
C3_INL c3i8 c3_mau_(const c3lay *m, int32_t U, int32_t V, const int kep) {   /* kep: khong quan vong theo v (the la, co: dong duoi khong loe len tren ngon) */
    /* lay mau song tuyen: 4 lan thap = B G R A 0..255 */
    int x0 = (U >> 16) & m->mw, y0 = V >> 16, x1 = (x0 + 1) & m->mw, y1 = y0 + 1; if (kep) { y0 = y0 < 0 ? 0 : y0 > m->mh ? m->mh : y0; y1 = y1 < 0 ? 0 : y1 > m->mh ? m->mh : y1; } else { y0 &= m->mh; y1 &= m->mh; } const uint32_t *a = m->p + ((size_t)y0 << m->lw), *b = m->p + ((size_t)y1 << m->lw);
    uint16_t fx = (uint16_t)((U >> 8) & 255), fy = (uint16_t)((V >> 8) & 255), ix = 256 - fx, iy = 256 - fy;
    c3u8 r0 = (c3u8)c3_mo(a[x0], a[x1]), r1 = (c3u8)c3_mo(b[x0], b[x1]);
    c3u8 v = (r0 * (c3u8)c3_deu(iy) + r1 * (c3u8)c3_deu(fy)) >> 8, w = {ix, ix, ix, ix, fx, fx, fx, fx}; v *= w;
    return (c3i8)((v + (c3u8)c3_cao4((c3i8)v)) >> 8);
}
#define c3_mau(m, U, V) c3_mau_(m, U, V, 0)
C3_INL void c3_dat_lay_(c3lay *m, const c3tex *t, int muc, float u0, float v0, float du, float dv, const int kep) {   /* u v = vong lap ; du dv = buoc 1 diem anh */
    if (muc < 0) muc = 0; if (muc >= t->nm) muc = t->nm - 1;
    int lw = t->lw - muc, lh = t->lh - muc; lw = lw < 0 ? 0 : lw; lh = lh < 0 ? 0 : lh;
    float kw = (float)(1 << lw) * 65536.0f, kh = (float)(1 << lh) * 65536.0f;
    u0 -= floorf(u0); if (!kep) v0 -= floorf(v0);
    m->p = t->m[muc]; m->lw = lw; m->mw = (1 << lw) - 1; m->mh = (1 << lh) - 1; m->U = (int32_t)(u0 * kw) - 32768; m->V = (int32_t)(v0 * kh) - 32768; m->dU = (int32_t)(du * kw); m->dV = (int32_t)(dv * kh);
}
#define c3_dat_lay(m, t, mu, u, v, du, dv) c3_dat_lay_(m, t, mu, u, v, du, dv, 0)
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
                else c3_dat_lay_(&A, tx, c3_muc(J * z3), g0[0], g0[1], g1[0], g1[1], kieu == V_LO);
                int kt = 0;
                if (kieu == V_DAT) { kt = L[5] >> 6; if (kt > 0) { int mu = c3_muc(J1 * z3); c3_dat_lay(&B, ta, mu, g0[0] * 200, g0[1] * 200, g1[0] * 200, g1[1] * 200); if (hai) c3_dat_lay(&C, tb, mu, g0[0] * 200, g0[1] * 200, g1[0] * 200, g1[1] * 200); } }
                int32_t S = 0, S1 = 0, Tt = 0, T1 = 0; float D = 0, D1 = 0;
                if (bong == 1) { S = (int32_t)(g0[2] * 65536.0f) - 32768; S1 = (int32_t)(g1[2] * 65536.0f); Tt = (int32_t)(g0[3] * 65536.0f) - 32768; T1 = (int32_t)(g1[3] * 65536.0f); D = p3[3] * z0; D1 = ((p3[3] + n * xx3[3]) * z1 - D) * nn; D += kieu == V_DAT ? 22.0f : 60.0f; }
                float zq = z0 * z1;
                for (int i = 0; m; i++, m >>= 1, L += buoc) {
                    if (!(m & 1)) continue;
                    int32_t U = A.U + i * A.dU, Vv = A.V + i * A.dV; c3i8 c = c3_mau_(&A, U, Vv, kieu == V_LO), l = L >> 6, o; uint32_t *px = pr + x + i;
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
                        if (kieu > V_NUOC && ((c[3] * l[3]) >> 7) < 2) continue;                  /* do dac 0: khoi tinh tiep */
                        float dz = (w + i * wx - zr[x + i]) * zq; if (zr[x + i] <= 0) dz = 99;
                        c3i8 nen = c3_mo(*px, 0);
                        if (kieu == V_NUOC) {
                            c3i8 e = c3_mau(&B, B.U + i * B.dU, B.V + i * B.dV); int sg = ((c[1] + e[1]) >> 1) - 128, al = dz >= 5 ? 128 : dz >= 1.6f ? 118 + (int)((dz - 1.6f) * 2.95f) : (int)(dz * 74.0f), k = l[4], bot = 0;
                            if (dz < .55f) { bot = (int)((.55f - dz) * 230.0f) + (c[1] - 150) * 2; bot = bot < 0 ? 0 : bot > 100 ? 100 : bot; if (dz < .06f) bot = bot * (int)(dz * 1000) / 60; }
                            int ch = (sg * k) >> 5, lp = sg > 26 ? ((sg - 26) * l[5]) >> 3 : 0; o = l + c3_deu(ch + lp); o = c3_kep(o); al = al < l[6] ? l[6] * (dz > .3f ? 1 : dz * 3.3f) : al; if (al > 128) al = 128;
                            c3i8 r = nen + (((o - nen) * c3_deu(al)) >> 7); if (bot > 0) { const c3i8 trang = {240, 246, 244, 0, 0, 0, 0, 0}; r += ((trang - r) * c3_deu(bot)) >> 7; }
                            r += ((muSuong - r) * c3_deu(l[3])) >> 7; *px = c3_dong(r) | 0xFF000000u;
                        } else {                                              /* hieu ung: a = mau (128 = 1), f = do dac 0..128 ; mem o cho cham vat */
                            int al = (c[3] * l[3]) >> 7; if (!hai && dz < .5f) al = (int)(al * dz * 2); if (al <= 0) continue; if (al > 5) { float we = w + i * wx, *zh = K.zh + (size_t)y * W + x + i; if (we > *zh) *zh = we; }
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
static void __attribute__((noinline)) c3_to_hu(const c3tam *T, const c3v *V, int x0, int y0, int x1, int y1) { if (T->kieu == V_CONG) { if (T->tex2) c3_to(T, V, x0, y0, x1, y1, V_CONG, 0, 1); else c3_to(T, V, x0, y0, x1, y1, V_CONG, 0, 0); } else if (T->tex2 & 1) c3_to(T, V, x0, y0, x1, y1, V_TRON, 0, 1); else c3_to(T, V, x0, y0, x1, y1, V_TRON, 0, 0); }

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
    for (int y = Y0; y < Y1; y++) { memset(K.zb + (size_t)y * K.W + X0, 0, (size_t)(X1 - X0) * 4); memset(K.zh + (size_t)y * K.W + X0, 0, (size_t)(X1 - X0) * 4); }
    for (int lop = 0; lop < 3; lop++) {
        /* tron danh sach cua cac luong theo thu tu viec: luon ve gan truoc xa sau (do ve de), hinh khong tuy luong nao nhanh hon */
        const c3khoi *b[C3_NL]; int e[C3_NL], co = 0; for (int k = 0; k < c3_ho.nl; k++) { b[k] = c3_kho[k].dau[o][lop]; e[k] = 0; co |= b[k] != 0; }
        if (lop == 2 && co) for (int y = Y0; y < Y1; y++) memcpy(K.ph + (size_t)y * K.W + X0, K.px + (size_t)y * K.W + X0, (size_t)(X1 - X0) * 4);
        for (;;) {
            int k = -1; uint32_t viec = 0; for (int i = 0; i < c3_ho.nl; i++) if (b[i]) { uint32_t v = c3_kho[i].t[b[i]->t[e[i]]].viec; if (k < 0 || v < viec) { k = i; viec = v; } }
            if (k < 0) break; const c3kho *q = &c3_kho[k];
            do { const c3tam *t = q->t + b[k]->t[e[k]]; if (t->viec != viec) break;
                switch (t->kieu) { case V_DAC: c3_to_dac(t, q->v, X0, Y0, X1, Y1); break; case V_LO: c3_to_lo(t, q->v, X0, Y0, X1, Y1); break; case V_DAT: c3_to_dat(t, q->v, X0, Y0, X1, Y1); break; case V_NUOC: c3_to_nuoc(t, q->v, X0, Y0, X1, Y1); break; default: c3_to_hu(t, q->v, X0, Y0, X1, Y1); }
                if (++e[k] >= b[k]->n) { b[k] = b[k]->ke; e[k] = 0; } } while (b[k]);
        }
        if (lop == 0) c3_ve_troi(X0, Y0, X1, Y1);
    }
}
/* ------------------------------------------------------------------ nap goi canh */
#define C3_TROI 30
#define C3_SONG 31
#define C3_XA0 64                    /* hoa tiet hinh xa cua cay: 64 + loai */
static float c3_ymin[256], c3_ymax[256]; int c3_da_nap; static int c3_sanh;          /* 1 = dang ve sanh cho (a[3]) */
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
static struct { const uint8_t *p; int n; } c3_ct5[C3_NTEX];          /* goi loai 5: chi tiet be mat (phap tuyen x, y, do bong) di kem hinh loai 1 cung so ; g3ct.c giai luc dua len GPU */
static int c3_gon;                        /* 1 = canh ve bang GPU (g3app.c): khong giai cac hoa tiet cua canh cu */
static int c3_nap(const uint8_t *g, size_t n) {
    if (n < 8 || memcmp(g, "CT01", 4)) return 0;
    int so = (int)c3_u32(g + 4), codat = 0;
    for (int i = 0; i < so; i++) {
        const uint8_t *e = g + 8 + 12 * i, *p = g + c3_u32(e + 4); int k = e[0], id = e[2] | e[3] << 8, len = (int)c3_u32(e + 8), w, h;
        if (c3_u32(e + 4) + (size_t)len > n) return 0;
        if (c3_gon && (k == 1 && (id < 34 || id >= 64 && id < 80) || k == 3 && (id == 2 || id == 5))) continue;
        if (k == 5) { if (id < C3_NTEX) { c3_ct5[id].p = p; c3_ct5[id].n = len; } continue; }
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
    for (int o = 0; o < 256; o++) for (int m = 0; m < 3; m++) { float e = 0; for (int y = 0; y <= 16; y++) for (int x = 0; x <= 16; x++) { int X = (o & 15) * 16 + x, Z = (o >> 4) * 16 + y; float h = c3_h[Z * C3_N + X], q = h > -1.5f ? fabsf(h - c3_cao_luoi(X * 2.5f, Z * 2.5f, 2 << m)) : 0; if (q > e) e = q; } c3_sai[m][o] = e; }
    c3_vaty = (float *)malloc((size_t)c3_nvat * 4 + 4); c3_ov = (int *)malloc((size_t)c3_nvat * 4 + 4); memset(c3_o0, 0, sizeof c3_o0);
#define C3_OCUA(v) ((int)((v).z / 1600) * C3_OV + (int)((v).x / 1600))
    for (int i = 0; i < c3_nvat; i++) {
        const c3vat *v = c3_vat + i; float X = v->x * .01f, Z = v->z * .01f, y = c3_cao(X, Z);
        if (v->loai >= 7 && v->loai <= 9) { float r = c3_mh[v->loai].r * .62f * v->s * .01f, th = y, mx = c3_mh[v->loai].y1 * .5f * v->s * .01f; for (int k = 0; k < 8; k++) { float q = c3_cao(X + cosf(k * .7854f) * r, Z + sinf(k * .7854f) * r); if (q < th) th = q; } y -= y - th > mx ? mx : y - th; }        /* da tren suon doc: ha xuong cho day khong ho ra */
        c3_vaty[i] = y; c3_o0[C3_OCUA(*v) + 1]++; }
    for (int i = 0; i < C3_OV * C3_OV; i++) c3_o0[i + 1] += c3_o0[i];
    { int *d = (int *)malloc(sizeof c3_o0); memcpy(d, c3_o0, sizeof c3_o0); for (int i = 0; i < c3_nvat; i++) c3_ov[d[C3_OCUA(c3_vat[i])]++] = i; free(d); }
    if (c3_co) for (int i = 0; i < c3_nvat; i++) if (c3_vat[i].loai == 28) for (int b = -3; b <= 3; b++) for (int a = -3; a <= 3; a++) { int X = c3_vat[i].x / 125 + a, Z = c3_vat[i].z / 125 + b; if (a * a + b * b <= 5 && X >= 0 && Z >= 0 && X < 512 && Z < 512) ((uint8_t *)(uintptr_t)c3_co)[Z * 512 + X] = 0; }        /* thuyen: co khong dam qua day */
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
    if (K.xaNg > 0 && xa < 10 && (m == &c3_mh[20] || m == &c3_mh[19] || m == &c3_mh[22])) {        /* L_TUONG, L_RAO, L_COT dung giua may nhin va nguc nguoi choi: khong ve vat do */
        float A[3], B[3], P[2][3] = {{K.C[0], K.C[1], K.C[2]}, {K.tam[0], K.tam[1] + .85f, K.tam[2]}}, t0 = 0, t1 = 1, day = m == &c3_mh[22] ? .85f : .36f, lo_[3] = {m == &c3_mh[22] ? -.85f : -m->r, m->y0, -day}, hi[3] = {-lo_[0], m->y1, day};
        for (int i = 0; i < 2; i++) { float X = P[i][0] - x, Y = P[i][1] - y, Z = P[i][2] - z, *o = i ? B : A; o[0] = (X * c - Z * sn) / s; o[1] = Y / s; o[2] = (X * sn + Z * c) / s; }
        for (int i = 0; i < 3 && t0 <= t1; i++) { float d = B[i] - A[i]; if (fabsf(d) < 1e-5f) { if (A[i] < lo_[i] || A[i] > hi[i]) t0 = 2; continue; } float a = (lo_[i] - A[i]) / d, b = (hi[i] - A[i]) / d; if (a > b) { float e = a; a = b; b = e; } if (a > t0) t0 = a; if (b < t1) t1 = b; } if (t0 <= t1) return;
    }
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
    int lo = (int)(m - c3_mh), chan = 0; if (lo <= 5 && xa < 9 && K.xaNg > 0) { float ax = K.tam[0] - K.C[0], az = K.tam[2] - K.C[2], l = sqrtf(ax * ax + az * az) + .01f, d1 = (dx * ax + dz * az) / l, d2 = fabsf(dx * az - dz * ax) / l; chan = d1 > .1f && d1 < l - .35f && d2 < .35f + .45f * s; }        /* than cay dung chan giua may nhin va nguoi choi: khong ve */
    if (lo <= 5 && !chan && xa < 14 && K.nz > 0) { const c3v *w = q->v + g0;        /* canh nghieng, than cay gan may nhin de len nguoi choi tren man: cung khong ve phan go cua cay do */
        for (int i = 0; i < m->nh && !chan; i++) { const c3nhom *b = m->h + i; if (c3_tex[b->tex].thung) continue; const uint16_t *t = m->t + b->dau * 3; for (uint32_t j = 0; j < b->so; j++, t += 3) { if (h->co && (h->sau[t[0]] | h->sau[t[1]] | h->sau[t[2]])) continue; const c3v *A = w + t[0], *B = w + t[1], *C = w + t[2]; if (A->z > K.nz - .2f || B->z > K.nz - .2f || C->z > K.nz - .2f) continue;
            float x0 = fminf(A->x, fminf(B->x, C->x)), x1 = fmaxf(A->x, fmaxf(B->x, C->x)), y0 = fminf(A->y, fminf(B->y, C->y)), y1 = fmaxf(A->y, fmaxf(B->y, C->y)); if (x0 < K.nx + K.nr * .5f && x1 > K.nx - K.nr * .5f && y0 < K.ny + K.nc * .8f && y1 > K.ny - K.nc * .8f) { chan = 1; break; } } } }
    for (int i = 0; i < m->nh; i++) { const c3nhom *b = m->h + i; const uint16_t *t = m->t + b->dau * 3; int ki = c3_tex[b->tex].thung ? V_LO : V_DAC; if (chan && ki == V_DAC) continue; float zn = ki == V_LO && lo <= 6 && xa < 14 ? K.xaNg : 0; for (uint32_t j = 0; j < b->so; j++, t += 3) { if (zn > 0) { const c3v *w = q->v + g0; const c3v *a_ = w + t[0], *b_ = w + t[1], *c_ = w + t[2]; if (lo < 6 && a_->z < zn && b_->z < zn && c_->z < zn) continue; if (K.nz > 0 && (!h->co || !(h->sau[t[0]] | h->sau[t[1]] | h->sau[t[2]])) && (a_->z < K.nz || b_->z < K.nz || c_->z < K.nz)) { float x0 = fminf(a_->x, fminf(b_->x, c_->x)), x1 = fmaxf(a_->x, fmaxf(b_->x, c_->x)), y0 = fminf(a_->y, fminf(b_->y, c_->y)), y1 = fmaxf(a_->y, fmaxf(b_->y, c_->y)); if (x0 < K.nx + K.nr && x1 > K.nx - K.nr && y0 < K.ny + K.nc && y1 > K.ny - K.nc) continue; } }        /* tam la nao de len nguoi choi thi bo */ c3_tg(q, h, g0, t[0], t[1], t[2], ki, b->tex, b->tex, bong, b->hai); } }        /* la nam giua may nhin va nguoi choi: bo, khong che nguoi */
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
    const c3vat *v = c3_vat + i; *x = v->x * .01f; *z = v->z * .01f; *g = v->g * (6.2831853f / 256); *s = v->s * .01f; *y = v->loai == L_CAU ? .1f : v->loai == L_THUYEN ? (c3_vaty[i] < .1f ? -.15f : c3_vaty[i] - .2f) : c3_vaty[i];
}
static void c3_ve_o_vat(int l, int o) {
    for (int k = c3_o0[o]; k < c3_o0[o + 1]; k++) {
        int i = c3_ov[k], lo = c3_vat[i].loai; const c3mh *m = &c3_mh[lo]; float x, y, z, g, s; if (!m->nv) continue; c3_vi_vat(i, &x, &y, &z, &g, &s); { int b = c3_lod[(int)(z / 40) * 16 + (int)(x / 40)]; if (b > 1 && lo != L_CAU && c3_vaty[i] >= .1f) y += c3_cao_luoi(x, z, b) - c3_cao(x, z); }        /* dung tren dung mat luoi dang ve: xa khong lo lung */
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
    { int i0 = i > 0 ? i - 1 : i, i1 = i < C3_N - 1 ? i + 1 : i, j0 = j > 0 ? j - 1 : j, j1 = j < C3_N - 1 ? j + 1 : j; float gx = (c3_h[j * C3_N + i0] - c3_h[j * C3_N + i1]) / ((i1 - i0) * 2.5f), gz = (c3_h[j0 * C3_N + i] - c3_h[j1 * C3_N + i]) / ((j1 - j0) * 2.5f), n = 1 / sqrtf(gx * gx + 1 + gz * gz), nl = (gx * C3_NANG[0] + C3_NANG[1] + gz * C3_NANG[2]) * n, k = 1 - nl * (1 / .743f); k = k < 0 ? 0 : k > 1 ? 1 : k;
        v->a[0] = 5750 + k * 2300; v->a[1] = 4850 + k * 2850; v->a[2] = 4300 + k * 3100; } v->f = c3_mu(d) * 64;        /* suon quay lung ve mat troi: mau nen da toi san, bong cay khong lam toi them lan nua */ v->n[0] = 0; v->n[2] = d; d = (78 - d) * ks; d = d < 0 ? 0 : d > 1 ? 1 : d; v->n[1] = d * 124 * 64;
}
static int c3_trongb(const c3v *v) { return v->s > 2 && v->t > 2 && v->s < C3_BN - 3 && v->t < C3_BN - 3; }
/* chon co luoi moi manh: theo xa, nhung sai so tren man khong qua ~6 diem (nui, mieng nui lua khong nhay hinh) */
static void c3_chon_luoi(void) {
    for (int o = 0; o < 256; o++) { float x0 = (o & 15) * 40.0f, z0 = (o >> 4) * 40.0f, dx = K.C[0] < x0 ? x0 - K.C[0] : K.C[0] > x0 + 40 ? K.C[0] - x0 - 40 : 0, dz = K.C[2] < z0 ? z0 - K.C[2] : K.C[2] > z0 + 40 ? K.C[2] - z0 - 40 : 0, d = sqrtf(dx * dx + dz * dz) / K.xa, e = d * .008f;
        c3_lod[o] = d < 34 || (d < 90 && c3_sai[0][o] > e) ? 1 : d < 90 || c3_sai[1][o] > e ? 2 : d < 210 || c3_sai[2][o] > e ? 4 : 8; }
}
static void c3_ve_manh(int l, int o) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int ci = (o & 15) * 16, cj = (o >> 4) * 16; 
    int b = c3_lod[o], n = 16 / b, m = n + 1; if (q->nv + 2400 > q->mv) return;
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
static int c3_sd_che(float x, float z);      /* a8c.c: bui co moc de len khau sung duoi dat -> khong ve */
static void c3_ve_co(int l, int o) {
    int cx = (o & 1023) , cz = o >> 10; c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; uint32_t r = c3_bam((uint32_t)(cx * 7349 + cz * 104729 + 5)); int n = K.muc > 1 ? 7 : K.muc ? 13 : 20;
    for (int k = 0; k < n; k++) {
        r = c3_bam(r + 0x9E3779B9u + (uint32_t)k); float x = (cx + (r & 1023) * (1 / 1024.0f)) * C3_CO, z = (cz + (r >> 10 & 1023) * (1 / 1024.0f)) * C3_CO; int ix = (int)(x * .8f), iz = (int)(z * .8f); if ((unsigned)ix > 511 || (unsigned)iz > 511) continue;
        int dd = c3_co[iz * 512 + ix]; if ((int)(r >> 20 & 255) > dd) continue;
        float y = c3_cao(x, z), dx = x - K.C[0], dz = z - K.C[2], d = sqrtf(dx * dx + dz * dz); if (y < .5f || d > 30 || d < .8f) continue; if (!c3_thay(x, y + .3f, z, .7f) || c3_sd_che(x, z)) continue;
        if (q->nv + 80 > q->mv) return;
        uint32_t e = c3_bam(r ^ 0x55aa33u); int t = 12 + (int)(e & 3); if (t == 15 && (e >> 2 & 3)) t = 12 + (int)(e >> 4 & 1);
        float mo = d > 20 ? (30 - d) * .1f : 1, w = .42f + (e >> 8 & 255) * .0013f, ca = (.46f + (e >> 16 & 255) * .0018f) * (.35f + .65f * mo) * (dd > 150 ? 1.15f : .9f), sat = d < 3 ? (d - .8f) / 2.2f : 1, go = atan2f(dx, dz) + ((int)(e >> 24) - 128) * .0065f, rx = cosf(go) * w, rz = -sinf(go) * w, yd[2] = {c3_cao(x - rx, z - rz), c3_cao(x + rx, z + rz)}, la = sinf(K.t * 1.9f + x * .55f + z * .4f) * .07f + sinf(K.t * 3.7f + x * 1.3f) * .03f;
        const uint32_t *nn = c3_nen.m[2]; uint32_t mn = nn[((int)(z * .8f) & 511) * 512 + ((int)(x * .8f) & 511)]; float f = c3_mu(d) * 64, sg = .9f + (e & 255) * .0012f; int g = q->nv; c3v *v = q->v + g, bv; c3_toaBong(&bv, x, y + .2f, z); int bo = K.coBong && c3_trongb(&bv);
        /* mau co theo mau dat ngay do: hoa tiet co mau tb (96,128,52) */
        static const float tb[3] = {1 / 58.0f, 1 / 122.0f, 1 / 98.0f}; float mc[3]; for (int j = 0; j < 3; j++) { mc[j] = (mn >> (8 * j) & 255) * tb[j]; mc[j] = t == 15 ? 1 : t == 13 ? .72f + .28f * (mc[j] > 1.5f ? 1.5f : mc[j]) : .35f + .65f * (mc[j] > 1.6f ? 1.6f : mc[j]); } if (t == 13) mc[2] *= .90f;
        for (int i = 0; i < 4; i++) { static const float W4[4][4] = {{-1, 0, 0, 1}, {1, 0, 1, 1}, {1, 1, 1, 0}, {-1, 1, 0, 0}}; float tr = W4[i][1]; c3_nhin(v + i, x + rx * W4[i][0] + tr * la, yd[W4[i][0] > 0] - .06f + tr * ca * sat, z + rz * W4[i][0] + tr * la * .7f); v[i].u = W4[i][2] * .97f + .015f; v[i].v = W4[i][3] * .98f + .01f; v[i].s = bv.s; v[i].t = bv.t; v[i].d = bv.d + 90; v[i].f = f;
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
static int c3_ds_bong[1024], c3_nds, c3_bmk; static uint16_t *c3_bdM; static float c3_bmsm[3], c3_bmsc[3]; static int c3_bmc;       /* ban do bong moi dung dan 4 khung roi moi thay: khong giat khi xoay may / chay */
static void c3_viec_bong1(int l, int i) { int o = c3_ds_bong[c3_bmk + i]; for (int k = c3_o0[o]; k < c3_o0[o + 1]; k++) { int v = c3_ov[k], lo = c3_vat[v].loai; const c3mh *m = &c3_mh[lo]; if (!m->nv || lo == L_NAM) continue; float x, y, z, g, s; c3_vi_vat(v, &x, &y, &z, &g, &s); c3_bong_mh(l, m, x, y, z, g, s); } }
static void c3_viec_bong2(int l, int i) { (void)l; if (!c3_bmk) memset(c3_bdM + (size_t)i * C3_BN / C3_NB * C3_BN, 0, (size_t)C3_BN / C3_NB * C3_BN * 2); c3_bong_bang(c3_bdM, i); }
static void c3_xoa_bong(void) { for (int i = 0; i < c3_ho.nl; i++) { c3kho *q = &c3_kho[i]; q->nbv = 0; q->nkh = 0; memset(q->bdau, 0, sizeof q->bdau); memset(q->bcuoi, 0, sizeof q->bcuoi); } }
static void c3_dat_bong(void) {
    float tx = K.C[0] + sinf(K.yaw) * 30, tz = K.C[2] + cosf(K.yaw) * 30, ty = K.tam[1], xa2 = (tx - K.sc[0]) * (tx - K.sc[0]) + (tz - K.sc[2]) * (tz - K.sc[2]), giu[3]; int gap = !K.coBong || K.bongMoi || xa2 > 26 * 26; if (!gap && !c3_bmc && xa2 < 49) return; memcpy(giu, K.sm, 12); if (c3_bmc && !gap) goto tiep;
    /* 2 truc vuong goc voi tia nang */
    float n = sqrtf(C3_NANG[0] * C3_NANG[0] + C3_NANG[2] * C3_NANG[2]); K.sa[0] = C3_NANG[2] / n; K.sa[1] = 0; K.sa[2] = -C3_NANG[0] / n; K.sb[0] = C3_NANG[1] * K.sa[2] - C3_NANG[2] * K.sa[1]; K.sb[1] = C3_NANG[2] * K.sa[0] - C3_NANG[0] * K.sa[2]; K.sb[2] = C3_NANG[0] * K.sa[1] - C3_NANG[1] * K.sa[0];
    c3_bmsc[0] = tx; c3_bmsc[1] = ty; c3_bmsc[2] = tz; K.sk = C3_BN / C3_BM; float a = floorf((tx * K.sa[0] + ty * K.sa[1] + tz * K.sa[2]) * K.sk) / K.sk, b = floorf((tx * K.sb[0] + ty * K.sb[1] + tz * K.sb[2]) * K.sk) / K.sk, d = tx * C3_NANG[0] + ty * C3_NANG[1] + tz * C3_NANG[2];
    for (int i = 0; i < 3; i++) K.sm[i] = K.sa[i] * a + K.sb[i] * b + C3_NANG[i] * d;
    memcpy(c3_bmsm, K.sm, 12); c3_nds = c3_bmk = 0; c3_bmc = 1; float r = C3_BM * .5f * 1.5f + 14; int i0 = (int)((tx - r) / 16), i1 = (int)((tx + r) / 16), j0 = (int)((tz - r) / 16), j1 = (int)((tz + r) / 16);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (i >= 0 && j >= 0 && i < C3_OV && j < C3_OV && c3_nds < 1024) { float X = i * 16 + 8 - K.sm[0], Y = c3_cao(i * 16 + 8, j * 16 + 8) + 4 - K.sm[1], Z = j * 16 + 8 - K.sm[2]; if (fabsf(X * K.sa[0] + Y * K.sa[1] + Z * K.sa[2]) > C3_BM * .5f + 26 || fabsf(X * K.sb[0] + Y * K.sb[1] + Z * K.sb[2]) > C3_BM * .5f + 34) continue; c3_ds_bong[c3_nds++] = j * C3_OV + i; }
tiep: memcpy(K.sm, c3_bmsm, 12);
    do { int n = gap ? c3_nds : (c3_nds + 3) / 4; if (n > c3_nds - c3_bmk) n = c3_nds - c3_bmk; c3_xoa_bong(); c3_chay(c3_viec_bong1, n); c3_chay(c3_viec_bong2, C3_NB); c3_bmk += n > 0 ? n : 1; } while (gap && c3_bmk < c3_nds);
    c3_xoa_bong(); if (c3_bmk >= c3_nds) { uint16_t *t = K.bdT; K.bdT = c3_bdM; c3_bdM = t; memcpy(K.sc, c3_bmsc, 12); c3_bmc = 0; K.coBong = 1; K.bongMoi = 0; } else memcpy(K.sm, giu, 12);
}
/* ------------------------------------------------------------------ 1 khung */
typedef struct { float d; int l, id; } c3viec; static c3viec *c3_v; static int c3_nv, c3_mv; int c3_dem[4];
static void c3_them(int l, int id, float d) { if (c3_nv == c3_mv) { c3_mv = c3_mv ? c3_mv * 2 : 1024; c3_v = (c3viec *)realloc(c3_v, (size_t)c3_mv * sizeof(c3viec)); } c3_v[c3_nv].d = d; c3_v[c3_nv].l = l; c3_v[c3_nv++].id = id; }
static int c3_ss(const void *a, const void *b) { float x = ((const c3viec *)a)->d, y = ((const c3viec *)b)->d; return x < y ? -1 : x > y; }
static void c3_ve_dong(int l, int i);        /* nhan vat, boss, dan: phan dong */
static void c3_viec_hinh(int l, int i) { const c3viec *v = c3_v + i; c3_kho[l].viec = i; switch (v->l) { case 0: c3_ve_manh(l, v->id); break; case 1: c3_ve_o_vat(l, v->id); break; case 2: c3_ve_co(l, v->id); break; case 3: c3_ve_nuoc(l, v->id); break; default: c3_ve_dong(l, v->id); } }
static int c3_so_dong(void); static void c3_bong_dong(void); static void c3_hieu_ung(void);
#define C3_DU 30000                    /* dinh danh rieng cho hieu ung (luong 0): rung day cay van con dan, no, vong canh bao, tuong bo */
static void c3_cap(int W, int H) {
    size_t n = (size_t)(W + 16) * H; if (n > K.cap) { free(K.px); free(K.zb); free(K.ph); free(K.zh); K.px = (uint32_t *)malloc(n * 4 + 64); K.zb = (float *)malloc(n * 4 + 64); K.ph = (uint32_t *)malloc(n * 4 + 64); K.zh = (float *)malloc(n * 4 + 64); K.cap = n; }
    if (!c3_kho[0].v) for (int i = 0; i < c3_ho.nl; i++) { c3kho *q = &c3_kho[i]; q->mv = 170000; q->mt = 90000; q->mkh = 9000; q->mbv = 40000; q->v = (c3v *)c3_cap16((size_t)(q->mv + C3_DU) * sizeof(c3v)); q->t = (c3tam *)malloc((size_t)(q->mt + C3_DU) * sizeof(c3tam)); q->kh = (c3khoi *)malloc((size_t)q->mkh * sizeof(c3khoi)); q->bv = (float *)malloc((size_t)q->mbv * 64); }
    if (!K.bd) { K.bd = (uint16_t *)calloc(C3_BN * C3_BN, 2); K.bdT = (uint16_t *)calloc(C3_BN * C3_BN, 2); c3_bdM = (uint16_t *)calloc(C3_BN * C3_BN, 2); c3_bmc = 0; }
    if (K.mu[255] == 0) for (int i = 0; i < 260; i++) K.mu[i] = 124 * (1 - expf(-powf(i * 2.5f / 380, 1.55f)));
}
/* may nhin (x y z yaw pitch), goc mo ngang fov (radian), t giay, (tx ty tz) = cho nguoi choi */
static float c3_tam_y = .5f;                     /* tam ngam nam o may phan chieu cao man (man ngang: cao hon giua, thay ro nhan vat) */
static void c3_khung(int W, int H, float x, float y, float z, float yaw, float pitch, float fov, float t, float tx, float ty, float tz) {
    c3_mo_luong(); c3_cap(W, H); K.W = W; K.H = H; K.ox = W > 900 ? 8 : W > 500 ? 6 : 4; K.oy = H > 900 ? 10 : H > 420 ? 5 : 4; if (K.ox * K.oy > C3_NO) K.oy = C3_NO / K.ox;
    K.cx = W * .5f; K.cy = H * c3_tam_y; K.F = W * .5f / tanf(fov * .5f); K.C[0] = x; K.C[1] = y; K.C[2] = z; K.yaw = yaw; K.pitch = pitch; K.t = t; K.tam[0] = tx; K.tam[1] = ty; K.tam[2] = tz; if (K.xa <= 0) K.xa = 1; K.xaNg = sqrtf((tx - x) * (tx - x) + (ty + 1 - y) * (ty + 1 - y) + (tz - z) * (tz - z)); K.xaNg = K.xaNg < 9 ? K.xaNg + .3f : 0;
    float sy = sinf(yaw), cy = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch); K.R[0] = cy; K.R[1] = 0; K.R[2] = -sy; K.D[0] = sy * cp; K.D[1] = sp; K.D[2] = cy * cp; K.U[0] = -sy * sp; K.U[1] = cp; K.U[2] = -cy * sp;
    { c3v v; c3_nhin(&v, tx, ty + .85f, tz); K.nz = K.xaNg > 0 && v.z > .4f ? v.z : 0; if (K.nz > 0) { float s = K.F / v.z; K.nx = K.cx + v.x * s; K.ny = K.cy - v.y * s; K.nr = .55f * s; K.nc = .85f * s; } }
    K.mauSuongP = 0xFFC9D6DE; K.mauSuong = c3_mo(K.mauSuongP & 0xFFFFFF, 0); K.nuocX = t * -.011f; K.nuocZ = t * .017f; K.nuocX -= floorf(K.nuocX); K.nuocZ -= floorf(K.nuocZ); c3_troi_luoi();
    c3_dat_bong(); c3_bong_dong();
    for (int i = 0; i < c3_ho.nl; i++) { c3kho *q = &c3_kho[i]; q->nv = q->nt = q->nkh = 0; memset(q->dau, 0, sizeof q->dau); memset(q->cuoi, 0, sizeof q->cuoi); }
    c3_chon_luoi(); c3_nv = 0; int nd = c3_so_dong(); for (int i = 0; i < nd; i++) c3_them(4, i, 0);
    for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) { float a = c3_ymin[j * 16 + i], b = c3_ymax[j * 16 + i], X = i * 40 + 20, Z = j * 40 + 20, h = (b - a) * .5f; if (!c3_thay(X, (a + b) * .5f, Z, sqrtf(800 + h * h))) continue; c3_them(0, j * 16 + i, hypotf(X - x, Z - z) + 14); }
    for (int j = 0; j < C3_OV; j++) for (int i = 0; i < C3_OV; i++) { int o = j * C3_OV + i; if (c3_o0[o] == c3_o0[o + 1]) continue; float X = i * 16 + 8, Z = j * 16 + 8, d = hypotf(X - x, Z - z); if (d > 720 * K.xa || !c3_thay(X, c3_cao(X, Z) + 5, Z, 26)) continue; c3_them(1, o, d); }
    int gx = (int)(x / C3_CO), gz = (int)(z / C3_CO); for (int j = gz - 8; j <= gz + 8; j++) for (int i = gx - 8; i <= gx + 8; i++) { if (i < 0 || j < 0 || i >= 160 || j >= 160) continue; float X = (i + .5f) * C3_CO, Z = (j + .5f) * C3_CO, d = hypotf(X - x, Z - z); if (d < 32 && c3_thay(X, c3_cao(X, Z) + .3f, Z, 4.5f)) c3_them(2, j << 10 | i, d); }
    /* nuoc: vong 20 m (9 x 9 o), 60 m, 300 m ; bo phan da co vong trong */
    float bx = floorf(x / 60) * 60, bz = floorf(z / 60) * 60, cx = floorf(x / 300) * 300, cz = floorf(z / 300) * 300; int px = (int)((bx - cx) / 60), pz = (int)((bz - cz) / 60); (void)px; (void)pz;
    for (int j = -3; j < 6; j++) for (int i = -3; i < 6; i++) c3_them(3, 0 << 16 | (j + 7) << 8 | (i + 7), -1);
    for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) if (!(i >= -1 && i <= 1 && j >= -1 && j <= 1)) c3_them(3, 1 << 16 | (j + 7) << 8 | (i + 7), -1);
    for (int j = -7; j <= 7; j++) for (int i = -7; i <= 7; i++) { float X = cx + i * 300, Z = cz + j * 300; if (X >= bx - 360 && X + 300 <= bx + 420 && Z >= bz - 360 && Z + 300 <= bz + 420) continue; c3_them(3, 2 << 16 | (j + 7) << 8 | (i + 7), -1); }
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
    float vx, vz, v, pha, mat, wchay, wngam, toc, toc2, khan, khan2, giat, lx, lz, nghieng, gt; int moi, tam;          /* tam = 1: do cua nguoi nay chua dung xong, may ve GPU cho mac do mac dinh (khong duoc tang hinh) */
    c3bx B[28]; float nong[3], dau[3]; float goc[3]; int thay; float xa;
} c3vai;
#define C3_NVAI 80
static c3vai c3_vai[C3_NVAI]; static int c3_dsv[C3_NVAI], c3_nds2; static float c3_dt;
static float c3_gocgan(float a) { return a - 2 * C3_PI * floorf(a * (.5f / C3_PI) + .5f); }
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
static float c3_doi_mau(const c3vai *S) { return S->tt == D_CHET ? 0 : S->gt * (S->loai < 100 ? .35f : S->loai == 100 ? .30f : .62f); }        /* boss bi ban lien tuc: chi ung do nhe, van thay hoa tiet */
/* ================================================================== nhan vat cua game dung trong canh 3D
 * Hinh 2D NGUYEN BAN cua game (khong phong khoi, khong danh bong): Java ve tung lop do vao 1 anh 11 o (o 64 x 72 diem logic, chan o (32, 64)), may tach
 * thanh cac manh dau / dau nhin tu sau / ao / quan / nam, canh la anh rieng. Ve o a8b.c, o do net cua MAN THAT sau khi canh da phong len, co so do sau
 * voi canh. O day: nap hinh, tinh dang, bong do. */
#define C3_NAV 24
#define C3_TEXAV 128                 /* hinh den de do bong: 128 + cho ; canh: 160 + cho */
#define C3_TEXCANH 160
#define C3_DL .0345f                 /* 1 diem logic = met */
enum { H_DAU, H_SAU, H_AO0, H_AO7, H_AO8, H_QUAN0, H_QUAN1, H_QUAN2, H_NAM, H_LUNG0, H_LUNG7, H_LUNG8, H_HET };        /* LUNG: ao nhin tu sau */
enum { O_DAU, O_DAU0, O_TOC, O_MU, O_AO0, O_AO7, O_AO8, O_QUAN0, O_QUAN1, O_QUAN2, O_NAM, O_HET };       /* o trong anh Java gui: dau du mat mui ; dau tron ; toc ; mu ; ao tu the 0 7 8 ; quan 0 1 2 ; ca nguoi nam (tu the 5) */
typedef struct { int nm, w[5], h[5]; uint32_t *m[5]; uint8_t *co[5]; float o[5], ox, oy, k;
    uint32_t *g;                     /* khoi tung diem anh muc 0 (chi than nguoi, canh khong co): nx | ny << 8 | chi tiet net ve << 16 (co dau) | xa vien << 24 (logic x 48) */
    uint8_t *day, *phu; int cw, ch; float cx0, cy0, dmax;        /* luoi thua 1 diem logic: do day khoi (logic x 16) de lam thi sai ; do phu 0..255 de do bong len nhau ; tam o (i, j) = logic (cx0 + i, cy0 + j), y xuong */
} c3hinh;        /* mau da nhan do trong, vien 1 diem trong ; (ox oy) = logic cua mep tren trai so voi chan (x phai, y XUONG) ; o[l] = lech toa do muc l ; co[l] = o 8 x 8 diem: bit 1 2 = co hinh (tinh ca 8 o quanh), bit 4 = dac kin */
#define C3_OMW 37
#define C3_OMH 42
typedef struct { int co, canh; c3hinh h[H_HET], c; float cao, rong, khop; uint8_t om[2][C3_OMH][C3_OMW]; } c3av;        /* khop = cach truc bao nhieu logic thi toi ban le canh (phan trong: trang, vong sang sau dau) ; om = than + dau (nhin truoc / nhin sau) lam mo, o 2 logic, x -36..36, y 0..84 len: do bong len canh */ static c3av c3_avt[C3_NAV];
static inline float c3_kf(float v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
static c3hinh c3_bmo; static uint32_t *c3_kn; static size_t c3_knn;        /* bong mo duoi chan ; kho diem anh da nhuom sang toi cua khung nay (a8b.c) */
static void c3_hinh_bo(c3hinh *H) { if (H == &c3_bmo) { free(c3_kn); c3_kn = 0; c3_knn = 0; }        /* roi che do: c3_bo_het bo c3_bmo -> tra luon kho nhuom */ for (int i = 0; i < 5; i++) { free(H->m[i]); free(H->co[i]); } free(H->g); free(H->day); free(H->phu); memset(H, 0, sizeof *H); }
/* s: ARGB thang, buoc hang st ; vung w x h ; (gx gy) px cua chan trong vung ; k px / logic */
static void c3_hinh_dat(c3hinh *H, const uint32_t *s, int st, int w, int h, float gx, float gy, int k) {
    int x0 = w, y0 = h, x1 = -1, y1 = -1; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if ((s[(size_t)y * st + x] >> 24) > 5) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    c3_hinh_bo(H); if (x1 < x0) return; int W = x1 - x0 + 3, G = y1 - y0 + 3; uint32_t *t = (uint32_t *)calloc((size_t)W * G, 4);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { uint32_t p = s[(size_t)y * st + x], a = p >> 24; if (a < 3) continue; uint32_t rb = (p & 0xFF00FF) * a, g = (p >> 8 & 255) * a; rb = ((rb + 0x800080 + (rb >> 8 & 0xFF00FF)) >> 8) & 0xFF00FF; g = (g + 128 + (g >> 8)) >> 8; t[(size_t)(y - y0 + 1) * W + x - x0 + 1] = a << 24 | rb | g << 8; }
    H->ox = (x0 - 1 - gx) / k; H->oy = (y0 - 1 - gy) / k; H->k = (float)k; H->m[0] = t; H->w[0] = W; H->h[0] = G; H->nm = 1;
    while (H->nm < 5 && H->w[H->nm - 1] > 14 && H->h[H->nm - 1] > 14) {       /* cac muc nho dan, moi muc them vien trong: diem i lay diem 2(i-1), 2(i-1)+1 cua muc truoc */
        int l = H->nm, a = H->w[l - 1], b = H->h[l - 1], c = (a + 1) / 2 + 2, d = (b + 1) / 2 + 2; const uint32_t *u = H->m[l - 1]; uint32_t *v = (uint32_t *)calloc((size_t)c * d, 4);
        for (int y = 1; y < d - 1; y++) for (int x = 1; x < c - 1; x++) { uint32_t rb = 0, ag = 0; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { int X = 2 * (x - 1) + i, Y = 2 * (y - 1) + j; if (X >= a || Y >= b) continue; uint32_t p = u[(size_t)Y * a + X]; rb += p & 0xFF00FF; ag += p >> 8 & 0xFF00FF; } v[(size_t)y * c + x] = ((rb + 0x20002) >> 2 & 0xFF00FF) | ((ag + 0x20002) >> 2 & 0xFF00FF) << 8; }
        H->m[l] = v; H->w[l] = c; H->h[l] = d; H->o[l] = H->o[l - 1] * .5f + 1; H->nm++;
    }
    for (int l = 0; l < H->nm; l++) { int a = H->w[l], b = H->h[l], c = (a + 7) >> 3, d = (b + 7) >> 3; uint8_t *q = (uint8_t *)calloc((size_t)c * d, 1); for (int y = 0; y < b; y++) for (int x = 0; x < a; x++) if (H->m[l][(size_t)y * a + x] >> 24) { int X = x >> 3, Y = y >> 3; if (q[Y * c + X] & 2) { x |= 7; continue; } for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) if ((unsigned)(X + i) < (unsigned)c && (unsigned)(Y + j) < (unsigned)d) q[(Y + j) * c + X + i] |= 1; q[Y * c + X] |= 2; }
        /* bit 4: o nay va ca 8 o quanh deu dac kin -> dan khong can pha voi nen */ uint8_t *kin = (uint8_t *)malloc((size_t)c * d); memset(kin, 1, (size_t)c * d); for (int y = 0; y < b; y++) for (int x = 0; x < a; x++) if (H->m[l][(size_t)y * a + x] >> 24 < 255) { kin[(y >> 3) * c + (x >> 3)] = 0; x |= 7; } for (int Y = 1; Y < d - 1; Y++) for (int X = 1; X < c - 1; X++) { int k9 = 1; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) k9 &= kin[(Y + j) * c + X + i]; if (k9) q[Y * c + X] |= 4; } free(kin); H->co[l] = q; }
}
/* chong lop b len lop a (ARGB thang) */
static void c3_chong(uint32_t *a, const uint32_t *b, int n) {
    for (int i = 0; i < n; i++) { uint32_t p = b[i], q = a[i]; int pa = p >> 24, qa = q >> 24; if (!pa) continue; if (pa == 255 || !qa) { a[i] = p; continue; } int oa = pa * 255 + qa * (255 - pa), r = ((p >> 16 & 255) * pa * 255 + (q >> 16 & 255) * qa * (255 - pa)) / oa, g = ((p >> 8 & 255) * pa * 255 + (q >> 8 & 255) * qa * (255 - pa)) / oa, c = ((p & 255) * pa * 255 + (q & 255) * qa * (255 - pa)) / oa; a[i] = (uint32_t)(oa / 255) << 24 | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)c; }
}
/* ---- dau nhin tu sau ----
 * Toc sau gay VE LAI bang soi: khong keo gian diem anh cua mai truoc (cach cu ra mot mang mau phang). Soi toa ra tu xoay toc tren dinh dau, om theo khoi dau roi
 * buong xuong gay, chia lon nhon dai ngan khac nhau ; mau lay tu chinh bo toc dang mac (net vien, toi, nen, sang, choi). Duoi toc, chop toc nam ngoai khoi dau
 * giu nguyen net ve cua game. */
static float c3_ngau(int i, int j) { return (c3_bam((uint32_t)i * 7919u ^ (uint32_t)j * 104729u ^ 0x5bd1e995u) & 0xFFFF) * (1 / 65536.0f); }
static float c3_song(float t, int i) { int a = (int)floorf(t); float f = t - a, u = c3_ngau(i, a), v = c3_ngau(i, a + 1); f = f * f * (3 - 2 * f); return u + (v - u) * f; }        /* nhieu 1 chieu 0..1 */
static inline int c3_do_sang(uint32_t p) { return ((int)(p >> 16 & 255) * 77 + (int)(p >> 8 & 255) * 150 + (int)(p & 255) * 29) >> 8; }
static int c3_ss_sang(const void *a, const void *b) { int x = c3_do_sang(*(const uint32_t *)a), y = c3_do_sang(*(const uint32_t *)b); return x - y; }
static void c3_tb_mau(const uint32_t *a, int i0, int i1, float *o) { float s[3] = {0, 0, 0}; if (i1 <= i0) i1 = i0 + 1; for (int i = i0; i < i1; i++) for (int c = 0; c < 3; c++) s[c] += a[i] >> (8 * c) & 255; for (int c = 0; c < 3; c++) o[c] = s[c] / (i1 - i0); }
static float c3_sang3(const float *m) { return m[2] * .30f + m[1] * .587f + m[0] * .113f; }
static void c3_ep_sang(float *m, float l) { float a = c3_sang3(m), k = l / (a + .5f); if (a < 4) { m[0] = m[1] = m[2] = l; return; } for (int c = 0; c < 3; c++) { float v = m[c] * k; m[c] = v > 250 ? 250 : v; } float b = c3_sang3(m); if (b < l - 1) for (int c = 0; c < 3; c++) m[c] += (250 - m[c]) * (l - b) / (251 - b); }
/* bang mau toc: 0 net vien, 1 toi, 2 nen, 3 sang, 4 choi */
static int c3_bang_toc(const uint32_t *T, int w, int h, float cx, float cy, float R, float P[5][3]) {
    uint32_t *a = (uint32_t *)malloc((size_t)w * h * 4); int n = 0; for (int lan = 0; lan < 2 && n < 200; lan++) { n = 0; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (T[y * w + x] >> 24 > 240 && (lan || fabsf(x - cx) < R * .8f && y < cy)) a[n++] = T[y * w + x]; }
    if (n < 40) { free(a); return 0; } qsort(a, (size_t)n, 4, c3_ss_sang); c3_tb_mau(a, 0, n * 4 / 100, P[0]); c3_tb_mau(a, n * 14 / 100, n * 32 / 100, P[1]); c3_tb_mau(a, n * 40 / 100, n * 66 / 100, P[2]); c3_tb_mau(a, n * 74 / 100, n * 90 / 100, P[3]); c3_tb_mau(a, n * 94 / 100, n, P[4]); free(a);
    float L = c3_sang3(P[2]), l1 = c3_sang3(P[1]), l3 = c3_sang3(P[3]), l4 = c3_sang3(P[4]), l0 = c3_sang3(P[0]); if (L < 26) { L = 26; c3_ep_sang(P[2], L); } if (l1 > L * .74f) c3_ep_sang(P[1], L * .74f); if (l1 < L * .45f) c3_ep_sang(P[1], L * .5f); if (l3 < L * 1.18f + 7) c3_ep_sang(P[3], L * 1.18f + 7 > 236 ? 236 : L * 1.18f + 7); l3 = c3_sang3(P[3]); if (l4 < l3 * 1.12f + 8) c3_ep_sang(P[4], l3 * 1.12f + 8 > 246 ? 246 : l3 * 1.12f + 8); if (l0 > L * .40f) c3_ep_sang(P[0], L * .34f);
    /* toc co hai mau chenh nhau qua (vai mang rat sang): sang / choi chi hon nen vua phai, khong thanh vay ca */ l3 = c3_sang3(P[3]); float t3 = L * 1.45f + 12; if (l3 > t3) { float a = (l3 - t3) / (l3 - L); for (int c = 0; c < 3; c++) P[3][c] += (P[2][c] - P[3][c]) * a; } l4 = c3_sang3(P[4]); t3 = L * 1.85f + 22; if (l4 > t3) { float a = (l4 - t3) / (l4 - L); for (int c = 0; c < 3; c++) P[4][c] += (P[2][c] - P[4][c]) * a; } return 1;
}
static inline float c3_mep(float d) { return d <= -.6f ? 0 : d >= .6f ? 1 : (d + .6f) / 1.2f; }        /* phu cua mep: d = so diem anh tinh vao trong */
static void c3_pha(float *c, const float *m, float a) { if (a <= 0) return; if (a > 1) a = 1; for (int i = 0; i < 3; i++) c[i] += (m[i] - c[i]) * a; }
/* xa toi diem gan nhat co m[] = 0 (diem anh), toi da lon */
static void c3_xa_mep(const uint8_t *m, float *d, int w, int h, float lon) {
    for (int i = 0; i < w * h; i++) d[i] = m[i] ? lon : 0;
#define C3_XM(a, b) { float v_ = d[(b)] + (a); if (v_ < d[p]) d[p] = v_; }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int p = y * w + x; if (d[p] <= 0) continue; if (x) C3_XM(1, p - 1) if (y) { C3_XM(1, p - w) if (x) C3_XM(1.4142f, p - w - 1) if (x < w - 1) C3_XM(1.4142f, p - w + 1) } }
    for (int y = h - 1; y >= 0; y--) for (int x = w - 1; x >= 0; x--) { int p = y * w + x; if (d[p] <= 0) continue; if (x < w - 1) C3_XM(1, p + 1) if (y < h - 1) { C3_XM(1, p + w) if (x < w - 1) C3_XM(1.4142f, p + w + 1) if (x) C3_XM(1.4142f, p + w - 1) } }
}
/* ---- luoi diem anh goc: hinh game la net ve diem anh da phong k lan. Net ve them phai nam tren DUNG luoi do, dung dung bang mau do, roi phong len giu canh nhu app -> lien mot net voi hinh goc */
/* 1 diem anh goc = may diem cua hinh da phong: k (hinh thuong) hoac k / 2 (hinh net cao) ; *muot = 1: hinh von mem (phong noi suy, nhieu mau) */
static int c3_co_diem(const uint32_t *T, int w, int h, int k, int *muot) {
    long e[16] = {0}, bang = 0, tong = 0; *muot = 0; if (k < 2 || k > 16) return 1; for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) { uint32_t p = T[y * w + x]; if (p >> 24 < 241) continue; for (int b = 0; b < 2; b++) { uint32_t q = T[b ? (y + 1) * w + x : y * w + x + 1]; if (q >> 24 < 241) continue; int d = abs((int)(p >> 16 & 255) - (int)(q >> 16 & 255)) + abs((int)(p >> 8 & 255) - (int)(q >> 8 & 255)) + abs((int)(p & 255) - (int)(q & 255)); tong++; if (d < 3) bang++; if (d > 24) e[(b ? y : x) % k]++; } }
    if (tong < 40) return k; *muot = bang * 100 < tong * 35; long a = e[k - 1], b = 0; if (k & 1) { for (int i = 0; i < k - 1; i++) b += e[i]; b /= k - 1; } else b = e[k / 2 - 1]; return a * 2 > b * 3 ? k : k & 1 ? 1 : k / 2;
}
/* phong anh ma n = 2 / 3 lan, giu canh cheo (net ve diem anh) ; tra anh moi, bo anh cu */
static uint8_t *c3_phong_ma(uint8_t *a, int w, int h, int n) {
    uint8_t *o = (uint8_t *)malloc((size_t)w * h * n * n); int W = w * n; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int l = x ? 1 : 0, r = x < w - 1 ? 1 : 0, u = y ? w : 0, d = y < h - 1 ? w : 0; const uint8_t *p = a + y * w + x; int E = *p, B = p[-u], H = p[d], D = p[-l], F = p[r]; uint8_t *q = o + (size_t)y * n * W + x * n; int cheo = B != H && D != F;
        if (n == 2) { q[0] = cheo && D == B ? D : E; q[1] = cheo && B == F ? F : E; q[W] = cheo && D == H ? D : E; q[W + 1] = cheo && H == F ? F : E; }
        else { int A = p[-u - l], C = p[-u + r], G = p[d - l], I = p[d + r]; uint8_t *z = q + W, *t = z + W; q[0] = cheo && D == B ? D : E; q[1] = cheo && (D == B && E != C || B == F && E != A) ? B : E; q[2] = cheo && B == F ? F : E; z[0] = cheo && (D == B && E != G || D == H && E != A) ? D : E; z[1] = E; z[2] = cheo && (B == F && E != I || H == F && E != C) ? F : E; t[0] = cheo && D == H ? D : E; t[1] = cheo && (D == H && E != I || H == F && E != G) ? H : E; t[2] = cheo && H == F ? F : E; } }
    free(a); return o;
}
static uint8_t *c3_phong_luoi(uint8_t *a, int w, int h, int c) { while (c > 1) { int n = c % 2 == 0 ? 2 : c % 3 == 0 ? 3 : 0; if (!n) break; a = c3_phong_ma(a, w, h, n); w *= n; h *= n; c /= n; } return a; }
/* 1 tang lon toc: goc quanh xoay toc gl, da di hx diem tu xoay. Tra ve so diem (vuong goc voi mep) con nam trong lon ; am = ngoai */
typedef struct { int i; float f, rong; } c3lon; typedef struct { float sl, chop, lech, cao; } c3tang;
static float c3_lon(int hat, float gl, float hx, float R, float sl, float chop, float lech, float cao, float be, c3lon *L) {
    float c = gl * (sl / C3_PI) + .5f + .7f * (c3_song(hx / (R * .8f), hat) - .5f) + 100 + c3_ngau(hat, 5); int i = (int)c; float f = c - i, fc = .5f + .30f * (c3_ngau(hat + 1, i) - .5f), vat = f < fc ? (fc - f) / fc : (f - fc) / (1 - fc), nua = be * (C3_PI / sl) * (f < fc ? fc : 1 - fc), b = chop + (c3_ngau(hat + 2, i) - .5f) * lech - cao * vat * sqrtf(vat), doc = cao * 1.5f * sqrtf(vat) / (nua + .01f);
    L->i = i; L->f = f; L->rong = be * (C3_PI / sl); return (b - hx) / sqrtf(1 + doc * doc * .8f);
}
static void c3_dau_sau(uint32_t *o, const uint32_t *T, int w, int h, int k) {
    int sd = 0, st = 0, yt = h, yb = -1; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (o[y * w + x] >> 24 > 127) { sd++; if (y < yt) yt = y; if (y > yb) yb = y; if (T[y * w + x] >> 24 > 127) st++; }
    if (sd < 60 * k * k || st * 100 < sd * 12) { c3_chong(o, T, w * h); return; }       /* troc / vai soi: de nguyen da dau */
    /* khoi dau (khong tinh tai): be ngang lon nhat o nua tren */ float H = yb - yt + 1.0f; int xl = w, xr = 0; for (int y = yt; y < yt + (int)(H * .42f); y++) for (int x = 0; x < w; x++) if (o[y * w + x] >> 24 > 127) { if (x < xl) xl = x; if (x > xr) xr = x; }
    float cx = (xl + xr + 1) * .5f, R = (xr - xl + 1) * .5f, cy = yt + H * .50f, Ry = H * .5f, P[5][3], B[7][3]; if (!c3_bang_toc(T, w, h, cx, cy, R, P)) { c3_chong(o, T, w * h); return; }
    /* bang 7 mau: vien, vien nhat, toi, toi nhat, nen, sang, choi */ for (int i = 0; i < 3; i++) { B[0][i] = P[0][i]; B[1][i] = (P[0][i] + P[1][i]) * .5f; B[2][i] = P[1][i]; B[3][i] = (P[1][i] + P[2][i]) * .5f; B[4][i] = P[2][i]; B[5][i] = P[3][i]; B[6][i] = P[4][i]; }
    /* toc hai ben dai toi dau */ float yd[2]; for (int b = 0; b < 2; b++) { int n = 0, d[256]; for (int x = (int)(cx + (b ? .55f : -1.02f) * R); x <= (int)(cx + (b ? 1.02f : -.55f) * R) && n < 256; x++) { if (x < 0 || x >= w) continue; int e = 0; for (int y = h - 1; y >= 0; y--) if (T[y * w + x] >> 24 > 127) { e = y; break; } int i = n++; while (i > 0 && d[i - 1] > e) { d[i] = d[i - 1]; i--; } d[i] = e; } yd[b] = n ? (float)d[n * 7 / 10] : 0; }
    float ngan = yb - 1.6f * k, ye = yd[0] < yd[1] ? yd[0] : yd[1]; int dai = ye > yb - 1.2f * k; if (!dai) ye = ngan > ye ? ngan : ye; else ye = ye > yb + 9.0f * k ? yb + 9.0f * k : ye < yb + k ? yb + k : ye;
    int hat = (int)(P[2][0] * 3 + P[2][1] * 7 + P[2][2] * 13 + R), muot, c = c3_co_diem(T, w, h, k, &muot), cw = w / c, ch = h / c; size_t N = (size_t)w * h; uint32_t *g = (uint32_t *)malloc(N * 4); memcpy(g, o, N * 4); c3_chong(g, T, w * h); float *xm = (float *)malloc(N * 4); uint8_t *q = (uint8_t *)malloc(N), *C = (uint8_t *)calloc((size_t)cw * ch, 1);
    /* xm = xa toi cho ho (mat, tran): toc truoc giu lai tru dai sat duong chan toc */ for (size_t i = 0; i < N; i++) { float X = ((int)(i % w) + .5f - cx) / R, Y = (cy - (int)(i / w) - .5f) / Ry; q[i] = !(T[i] >> 24 < 128 && X * X + Y * Y < 1.0f); } c3_xa_mep(q, xm, w, h, 60);
    float nghieng = c3_ngau(hat, 1) < .5f ? -1 : 1, px = nghieng * .10f, py = .93f, pz = sqrtf(1 - px * px - py * py), al = sqrtf(pz * pz + px * px), ax = pz / al, az = -px / al, bx = py * az, by = pz * ax - px * az, bz = -py * ax, net = c > .55f * k ? c : .55f * k; const int to = c >= k; const float *trong_ = B[1];        /* to: hinh diem to (1 diem = 1 logic): it net, lon to hon, net ben trong chi la mau toi cua toc ; */ /* xoay toc P o gan dinh ; A = (ax 0 az) vuong goc P ; B = P x A = huong len ; net = be day 1 net vien */
    /* tung diem anh goc: ma mau 1..7 = B[ma - 1] ; 8 9 10 = da co toi dan duoi chan toc ; 0 = giu nguyen hinh goc */
    for (int j = 0; j < ch; j++) for (int i = 0; i < cw; i++) {
        float x = (i + .5f) * c, y = (j + .5f) * c, X = (x - cx) / R, Y = (cy - y) / Ry, r = sqrtf(X * X + Y * Y), dt = 99; int id = (int)y * w + (int)x, co = T[id] >> 24 > 127, trong = r < 1, rem = dai && y > cy && fabsf(X) < 1.0f && y < ye + 2 * k; if (!trong && !rem && !(co && xm[id] < 6 * k && y > cy - Ry * .5f)) continue;
        float u = X, v = Y, X9 = fabsf(X) > .97f ? .97f : fabsf(X); if (r > .97f) { u *= .97f / r; v *= .97f / r; } if (v < 0) { v = 0; u = X < 0 ? -X9 : X9; } float z = sqrtf(1 - u * u - v * v), nA = u * ax + z * az, nB = u * bx + v * by + z * bz, nP = u * px + v * py + z * pz, th = acosf(nP > 1 ? 1 : nP), hx = th * R + (y > cy ? y - cy : 0), gl = atan2f(nA, -nB) + nghieng * .22f * (hx / R - 1), be = R * sinf(th); c3lon L; uint8_t *ma = C + j * cw + i;
        /* toc truoc: cat rang cua thanh nhon theo lon, vien 1 net */ if (co) { c3_lon(hat + 40, gl, 0, R, 7, 0, 0, 1, be, &L); float fc = .5f + .30f * (c3_ngau(hat + 41, L.i) - .5f), vat = L.f < fc ? (fc - L.f) / fc : (L.f - fc) / (1 - fc), cat = xm[id] - (1.25f + 2.3f * powf(vat, 1.4f) + .9f * c3_ngau(hat + 42, L.i)) * k; if (cat > 0) { if (cat < net) *ma = to ? (vat < .75f ? 3 : 0) : vat < .8f ? 2 : 3; continue; } dt = -cat; }
        else { int b = 0; for (int e = 1; e <= 3 * k && (int)y - e >= 0; e++) if (T[((int)y - e) * w + (int)x] >> 24 > 127) { b = e; break; } if (b) dt = b + 1.6f * k; }        /* cach mep toc truoc bao xa (de do bong) */
        static const c3tang TG_[2][2] = {{{3.7f, 1.16f, .40f, .66f}, {4.7f, 1.74f, .40f, .62f}}, {{2.9f, 1.10f, .34f, .72f}, {3.6f, 1.74f, .34f, .70f}}}; const c3tang *TG = TG_[to]; float duoi = 99, gan = 99, m[3]; int tang = 2; for (int a = 0; a < 2; a++) { float d = c3_lon(hat + 50 + a * 10, gl, hx, R, TG[a].sl, TG[a].chop * R, TG[a].lech * R, TG[a].cao * R, be, &L); if (d > 0) { tang = a; duoi = d; break; } if (-d < gan) gan = -d; }
        if (tang == 2) { float d = c3_lon(hat + 70, gl, y, R, to ? 4.2f : dai ? 5.0f : 5.8f, ye + (dai ? .4f : .7f) * k, (dai ? 1.6f : 2.4f) * k, (dai ? 2.3f : 2.9f) * k, be, &L); duoi = Y > -.15f ? 99 : d; if (duoi < 0) { if (trong && !co) *ma = -duoi < 1.2f * k ? 8 : -duoi < 2.0f * k ? 9 : -duoi < 2.9f * k ? 10 : 0; continue; } }
        /* mau: tang duoi toi hon tang tren, bong cua tang tren de len */ memcpy(m, P[2], 12); if (tang == 2) c3_pha(m, P[1], to ? .30f : .55f); else if (tang == 1) c3_pha(m, P[1], .16f); float rd = c3_ngau(hat + 7 + tang, L.i) - .5f; if (rd > 0) c3_pha(m, P[1], rd * .55f); else c3_pha(m, P[3], -rd * .30f); if (gan < dt) dt = gan; c3_pha(m, P[1], (to ? .95f : .8f) * (1 - c3_em(.3f * k, (to ? 1.7f : 2.3f) * k, dt))); if (!to) c3_pha(m, P[0], .35f * (1 - c3_em(0, 1.2f * k, dt)));
        float rg = L.rong, f = L.f; int n = L.i; for (int a = 0; a < (c >= k ? 1 : 2); a++) {        /* 1..2 net soi trong lon, vuot nhon hai dau */ float vt = (c >= k ? .56f : .30f) + .40f * a + .20f * (c3_ngau(hat + 11 + a, n + tang * 31) - .5f), g0 = R * (.15f + .8f * c3_ngau(hat + 13 + a, n + tang * 31)) + tang * .35f * R, dl = R * (.5f + .5f * c3_ngau(hat + 15 + a, n)), e = (hx - g0 - dl * .5f) / (dl * .5f); if (fabsf(e) < 1 && c3_ngau(hat + 17 + a, n + tang * 7) > .25f && fabsf(f - vt) * rg < .5f * c * (e > .6f || e < -.6f ? .7f : 1)) c3_pha(m, P[1], .85f); }
        /* vet sang: 1 dai chu M quanh dau o tang tren, 1 dai mo hon o tang giua */ if (tang < 2) { float zc = R * ((tang ? 1.30f : .74f) + .10f * (c3_ngau(hat + 19, n + tang * 5) - .5f)), dd = R * (.18f + .16f * c3_ngau(hat + 21, n + tang * 5)), e = (hx - zc + fabsf(f - .5f) * .30f * R) / dd, hv = c3_ngau(hat + 23, n + tang * 5); if (fabsf(e) < 1 && hv > .22f) { float nua = rg * (.09f + .09f * hv) * (1 - e * e), l1 = fabsf(f - .46f - .20f * (hv - .6f)) * rg; if (nua < .5f * c && fabsf(e) < .72f) nua = .5f * c; if (l1 < nua) { c3_pha(m, P[3], tang ? .62f : 1); if (!tang && hv > .5f && l1 < .5f * c && fabsf(e) < .55f) memcpy(m, P[4], 12); } } }
        if (duoi < net * (tang == 2 && !to ? 1.25f : .95f)) memcpy(m, tang == 2 ? P[0] : trong_, 12); else if (duoi < net * (tang == 2 ? 2.2f : 1.8f) && !(to && tang < 2)) c3_pha(m, P[1], .6f);        /* net vien cua lon, sat vien toi hon */
        int gn = 0; float dn = 1e9f; for (int a = 0; a < 7; a++) { float d = (m[0] - B[a][0]) * (m[0] - B[a][0]) + 2 * (m[1] - B[a][1]) * (m[1] - B[a][1]) + (m[2] - B[a][2]) * (m[2] - B[a][2]); if (d < dn) { dn = d; gn = a; } } *ma = (uint8_t)(gn + 1);
    }
    uint8_t *U = 0; if (!muot || c == 1) U = C = c3_phong_luoi(C, cw, ch, c); if (U && (cw * c != w || ch * c != h)) { free(C); free(g); free(xm); free(q); c3_chong(o, T, w * h); return; }
    static const float TD[3] = {.66f, .80f, .92f}; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int id = y * w + x; float X = (x + .5f - cx) / R, Y = (cy - y - .5f) / Ry, a = 0, m[3] = {0, 0, 0}, da = 1; uint32_t s = o[id], t = T[id]; int trong = X * X + Y * Y < 1, co = t >> 24 > 127;
        if (U) { int u = U[id]; if (!u) continue; if (u > 7) da = TD[u - 8]; else { a = 1; memcpy(m, B[u - 1], 12); } }
        else {        /* toc von mem: noi diem nhu hinh goc */ float fx = (x + .5f) / c - .5f, fy = (y + .5f) / c - .5f; int i0 = (int)floorf(fx), j0 = (int)floorf(fy); fx -= i0; fy -= j0; for (int e = 0; e < 4; e++) { int i = i0 + (e & 1), j = j0 + (e >> 1); if (i < 0 || j < 0 || i >= cw || j >= ch) continue; int u = C[j * cw + i]; float z = (e & 1 ? fx : 1 - fx) * (e >> 1 ? fy : 1 - fy); if (u > 7) da -= z * (1 - TD[u - 8]); else if (u) { a += z; for (int b = 0; b < 3; b++) m[b] += z * B[u - 1][b]; } } if (a > .01f) for (int b = 0; b < 3; b++) m[b] /= a; }
        uint32_t nen = g[id]; if (da < 1 && !co && trong && s >> 24) { nen = s & 0xFF000000u; for (int b = 0; b < 24; b += 8) nen |= (uint32_t)((s >> b & 255) * da) << b; } if (a > .01f) { uint32_t A = nen >> 24; if (!trong && !co) { if (A < a * 255) A = (uint32_t)(a * 255); if (!(nen >> 24)) nen = 0; } uint32_t e = A << 24; for (int b = 0; b < 3; b++) { float n0 = nen >> 24 ? (float)(nen >> (8 * b) & 255) : m[b]; e |= (uint32_t)(n0 + (m[b] - n0) * a) << (8 * b); } nen = e; } g[id] = nen;
    }
    /* vien ngoai cung cua phan toc ve them: net vien toc (truoc day la vien da dau) */
    for (size_t i = 0; i < N; i++) q[i] = g[i] >> 24 > 127; c3_xa_mep(q, xm, w, h, 60); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int id = y * w + x; float X = (x + .5f - cx) / R, Y = (cy - y - .5f) / Ry; if (!q[id] || T[id] >> 24 > 127 || o[id] >> 24 < 128 || X * X + Y * Y >= 1.0f || y > ye - 1.2f * k || xm[id] > 1.02f * k) continue; g[id] = (g[id] & 0xFF000000u) | (uint32_t)P[0][0] | (uint32_t)P[0][1] << 8 | (uint32_t)P[0][2] << 16; }
    memcpy(o, g, N * 4); free(g); free(xm); free(q); free(C);
}
/* ao nhin tu sau: bo co ao, nguc, chu, no o giua than ; to lai bang mau vai cua chinh ao (hoa van day thi soi lai tu nua than ben kia), them song lung va hai nep. da = mau da */
static int c3_gan_mau(uint32_t p, const int *d, int tt) { int l = c3_do_sang(p) + 1, q = (d[2] * 77 + d[1] * 150 + d[0] * 29) / 256 + 1; if (l * 100 < q * 42) return 0; int s = 0; for (int c = 0; c < 3; c++) s += abs((int)(p >> (8 * c) & 255) * 200 / l - d[c] * 200 / q); return s < tt; }
/* mau chiem nhieu nhat trong n diem ; tra ve phan tram */
static int c3_mau_nhieu(const uint32_t *v, int n, int toi, float *o) {
    int *b = (int *)calloc(4096, 4), k = 0, m = 0; for (int i = 0; i < n; i++) if (c3_do_sang(v[i]) >= toi) { b[(v[i] >> 20 & 15) << 8 | (v[i] >> 12 & 15) << 4 | (v[i] >> 4 & 15)]++; m++; } int lon = -1; for (int i = 0; i < 4096; i++) { if (!b[i]) continue; int t = b[i] * 2; for (int j = 0; j < 3; j++) { int s = 1 << (4 * j), c = i >> (4 * j) & 15; if (c) t += b[i - s]; if (c < 15) t += b[i + s]; } if (t > lon) { lon = t; k = i; } }
    free(b); float s[3] = {0, 0, 0}; int c = 0; for (int i = 0; i < n; i++) { int d = abs((int)(v[i] >> 16 & 255) - ((k >> 8) * 16 + 8)) + abs((int)(v[i] >> 8 & 255) - ((k >> 4 & 15) * 16 + 8)) + abs((int)(v[i] & 255) - ((k & 15) * 16 + 8)); if (d > 54) continue; c++; for (int j = 0; j < 3; j++) s[j] += v[i] >> (8 * j) & 255; } if (!c) return 0; for (int j = 0; j < 3; j++) o[j] = s[j] / c; return m ? c * 100 / m : 0;
}
static void c3_ao_sau(uint32_t *a, int w, int h, int k, const int *da) {
    int yt = h, yb = -1; size_t N = (size_t)w * h; for (int y = 0; y < h; y++) for (int x = 28 * k; x < 33 * k; x++) if (a[y * w + x] >> 24 > 127) { if (y < yt) yt = y; if (y > yb) yb = y; } if (yb - yt < 4 * k) return;
    uint32_t *v = (uint32_t *)malloc(N * 4); int n = 0, nd = 0, tong = 0; for (int y = yt + k; y <= yb; y++) for (int x = 25 * k; x < 35 * k; x++) { uint32_t p = a[y * w + x]; if (p >> 24 < 250) continue; tong++; if (c3_gan_mau(p, da, 60)) { nd++; continue; } v[n++] = p; }
    int tran = n * 100 < tong * 30, pt; float nen[3], toi[3]; if (tran) { n = 0; for (int y = yt + k; y <= yb; y++) for (int x = 26 * k; x < 34 * k; x++) { uint32_t p = a[y * w + x]; if (p >> 24 > 250 && c3_gan_mau(p, da, 60)) v[n++] = p; } } if (n < 3 * k * k) { free(v); return; }
    pt = c3_mau_nhieu(v, n, 48, nen); if (pt < 18) { int q = c3_mau_nhieu(v, n, 0, nen); if (q > pt) pt = q; } if (!tran && fmaxf(nen[0], fmaxf(nen[1], nen[2])) - fminf(nen[0], fminf(nen[1], nen[2])) < 30) {       /* mau nhieu nhat la trang / xam (co ao, ao trong) ma ao con mau that: lay mau that */ int m = 0; for (int i = 0; i < n; i++) { int b = v[i] & 255, g = v[i] >> 8 & 255, r = v[i] >> 16 & 255, l = b > g ? b : g, q = b < g ? b : g; if (r > l) l = r; if (r < q) q = r; if (l - q > 60) v[m++] = v[i]; } if (m * 100 > n * 33) c3_mau_nhieu(v, m, 48, nen); } for (int c = 0; c < 3; c++) toi[c] = nen[c] * (c == 0 ? .80f : c == 1 ? .74f : .75f); int hoa = 0;
    /* vung co ao: da ho o giua phia tren */ int cl = 28 * k, cr = 33 * k, cd = yt + 3 * k; if (!tran) for (int y = yt; y < yt + 6 * k && y <= yb; y++) for (int x = 27 * k; x < 36 * k; x++) if (a[y * w + x] >> 24 > 127 && c3_gan_mau(a[y * w + x], da, 60)) { int tay = 0; for (int i = x; i > 26 * k; i--) if (!c3_gan_mau(a[y * w + i], da, 60)) tay++; if (x > 33 * k && tay > 3 * k) continue; if (x < cl) cl = x; if (x > cr) cr = x; if (y > cd) cd = y; }
    float cx = (cl + cr) * .5f, nua = (cr - cl) * .5f / k + 1.5f; if (nua < 3.6f) nua = 3.6f; if (nua > 5.2f) nua = 5.2f; if (cx < 29.4f * k) cx = 29.4f * k; if (cx > 31.2f * k) cx = 31.2f * k; (void)cd;
    uint8_t *q = (uint8_t *)malloc(N); float *xm = (float *)malloc(N * 4); for (size_t i = 0; i < N; i++) q[i] = a[i] >> 24 > 127; c3_xa_mep(q, xm, w, h, 40); memcpy(v, a, N * 4); if (!tran) { int m = 0, u = 0, d = 0, c = 0; for (int x = (int)(26.4f * k); x < (int)(29.4f * k); x++) { int cu = -1; c++; for (int y = yt + k; y <= yb - k; y++) if (xm[y * w + x] > 1.3f * k) { int t = c3_do_sang(a[y * w + x]) < c3_sang3(nen) * .45f; m++; u += t; if (cu >= 0 && t != cu) d++; cu = t; } } hoa = u * 100 > m * 42 && d * 10 > c * 21 && c3_sang3(nen) > 40; }        /* ao ke o: nhieu o den xen */
    /* nep vai, song lung ve tren luoi diem anh goc cua chinh cai ao: ma 1 vai, 2 vai sang, 3 nep, 4 song lung / lai ao */ int muot, c = c3_co_diem(a, w, h, k, &muot), cw = w / c, ch = h / c; uint8_t *C = (uint8_t *)calloc((size_t)cw * ch, 1); float be = c > .5f * k ? c : .5f * k; (void)muot;
    for (int j = yt / c; j <= yb / c && j < ch; j++) for (int i = 0; i < cw; i++) { float d = ((i + .5f) * c - cx) / k, ad = fabsf(d), t = ((j + .5f) * c - yt) / (yb - yt + 1); if (ad > nua) continue; int m = ad > .8f && ad < 2.5f && t > .16f && t < .62f ? 2 : 1; float nx = 3.3f - 2.0f * t; if (fabsf(ad - nx) * k < be * .5f && t > .22f && t < .90f) m = 3; if (ad * k < be * .5f && t > .16f) m = t > .30f ? 4 : 3; if (t > .88f) m = m > 2 ? 4 : 3; C[j * cw + i] = (uint8_t)m; }
    C = c3_phong_luoi(C, cw, ch, c); if (cw * c == w && ch * c == h) for (int y = yt; y <= yb; y++) for (int x = (int)(cx - nua * k); x < (int)(cx + nua * k); x++) {
        if (x < 0 || x >= w) continue; uint32_t p = a[y * w + x]; int ma = C[y * w + x]; if (p >> 24 < 128 || !ma) continue; float ad = fabsf(x + .5f - cx) / k, m[3]; int la_da = c3_gan_mau(p, da, 60), toi_den = c3_do_sang(p) < c3_sang3(nen) * .5f; if (xm[y * w + x] < 1.0f * k && y > yt + 2 * k && toi_den) continue;        /* net vien ngoai */ if (toi_den && ad > nua - 1.6f && !tran) continue;
        memcpy(m, nen, 12); if (hoa) { int l0 = (int)(26.2f * k), l1 = (int)(29.2f * k), dd = l1 - l0, e = (x - l0) % (2 * dd); if (e < 0) e += 2 * dd; uint32_t s = a[y * w + (e < dd ? l0 + e : l0 + 2 * dd - 1 - e)]; if (s >> 24 > 250 && !c3_gan_mau(s, da, 60)) { m[0] = (float)(s & 255); m[1] = (float)(s >> 8 & 255); m[2] = (float)(s >> 16 & 255); } }
        float tt[3]; memcpy(tt, toi, 12); if (hoa) for (int b = 0; b < 3; b++) tt[b] = m[b] * .66f; if (ma == 2) { for (int b = 0; b < 3; b++) m[b] = m[b] * 1.07f > 250 ? 250 : m[b] * 1.07f; } else if (ma > 2) c3_pha(m, tt, ma == 3 ? .62f : 1);
        if (ad > nua - .5f && !(la_da && !tran)) continue; uint32_t e = p & 0xFF000000u; for (int b = 0; b < 3; b++) e |= (uint32_t)m[b] << (8 * b); v[y * w + x] = e;
    }
    memcpy(a, v, N * 4); free(v); free(q); free(xm); free(C);
}
/* hinh den do bong: thu vung (x0 y0 x1 y1 px) cua anh ARGB ve 128 x 128 */
static void c3_hinh_den(int tex, const uint32_t *s, int st, int x0, int y0, int x1, int y1) {
    uint32_t *t = (uint32_t *)malloc(128 * 128 * 4); for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { int X = x0 + (int)((x + .5f) * (x1 - x0) / 128), Y = y0 + (int)((y + .5f) * (y1 - y0) / 128); t[y * 128 + x] = s[(size_t)Y * st + X]; } c3_tex_dat(tex, t, 128, 128, 1);
}
/* ---- khoi cua 1 manh (dau, ao, quan): do day tinh tu chinh hinh bao cua no (phuong trinh mang cang: -lap u = 1, vien = 0 -> tron deu moi phia, khong co song giua), chi tiet tu dam nhat cua
 * net ve (soi toc, nep ao). Khong doi mau diem nao ; chi dung de tinh sang toi (c3_nhuom) va thi sai luc quay. mat[] (cung co w x h cua o goc, 0 = khong): diem la da mat -> sang toi nhe, khong lay net mat lam nep */
static void c3_lam_khoi(c3hinh *H, float bep, float bepd, const uint8_t *mat, int st, float gx, float gy) {
    if (!H->nm) return; int W = H->w[0], G = H->h[0], k = (int)H->k; size_t N = (size_t)W * G; const uint32_t *m = H->m[0]; H->cx0 = floorf(H->ox) - 1.5f; H->cy0 = floorf(H->oy) - 1.5f; int cw = H->cw = (int)(W / H->k) + 6, ch = H->ch = (int)(G / H->k) + 6, C = cw * ch;
    float *f = (float *)calloc((size_t)C * 5, 4), *u = f + C, *z = u + C, *gxo = z + C, *gyo = gxo + C; for (int y = 0; y < G; y++) { int j = (int)(H->oy + (y + .5f) / k - H->cy0 + .5f); for (int x = 0; x < W; x++) if (m[y * W + x] >> 24) f[j * cw + (int)(H->ox + (x + .5f) / k - H->cx0 + .5f)] += m[y * W + x] >> 24; } float kk = 1.0f / (255.0f * k * k); for (int i = 0; i < C; i++) f[i] *= kk;
    for (int lap = 0; lap < 46; lap++) for (int j = 1; j < ch - 1; j++) { float *p = u + j * cw; for (int i = 1; i < cw - 1; i++) if (f[j * cw + i] > .38f) { float v = (p[i - 1] + p[i + 1] + p[i - cw] + p[i + cw] + 1) * .25f; p[i] += (v - p[i]) * 1.72f; } }
    float um = 0; for (int i = 0; i < C; i++) { if (u[i] > um) um = u[i]; z[i] = u[i] > 0 ? sqrtf(3.4f * u[i]) : 0; } H->dmax = sqrtf(4 * um); H->day = (uint8_t *)calloc((size_t)C, 1); H->phu = (uint8_t *)calloc((size_t)C, 1); for (int i = 0; i < C; i++) { float v = um > 0 ? u[i] / um : 0; v = H->dmax * v * sqrtf(v) * 16;        /* mu 1,5: sat vien gan nhu 0 -> net vien dung yen, khong bi keo soc khi quay */ H->day[i] = (uint8_t)(v > 255 ? 255 : v < 0 ? 0 : v); }
    for (int j = 1; j < ch - 1; j++) for (int i = 1; i < cw - 1; i++) { int c = j * cw + i; float v = f[c] * 4 + 2 * (f[c - 1] + f[c + 1] + f[c - cw] + f[c + cw]) + f[c - cw - 1] + f[c - cw + 1] + f[c + cw - 1] + f[c + cw + 1]; H->phu[c] = (uint8_t)(v * (255 / 16.0f) > 255 ? 255 : v * (255 / 16.0f)); gxo[c] = (z[c + 1] - z[c - 1]) * .25f + (z[c - cw + 1] - z[c - cw - 1] + z[c + cw + 1] - z[c + cw - 1]) * .125f; gyo[c] = (z[c + cw] - z[c - cw]) * .25f + (z[c + cw - 1] - z[c - cw - 1] + z[c + cw + 1] - z[c - cw + 1]) * .125f; }
    /* dam nhat so voi xung quanh (trung binh o vuong, bo qua vien) */ uint8_t *q = (uint8_t *)malloc(N); float *xm = (float *)malloc(N * 4); for (size_t i = 0; i < N; i++) q[i] = m[i] >> 24 > 127; c3_xa_mep(q, xm, W, G, 5.3f * k);
    int32_t *I = (int32_t *)calloc((size_t)(W + 1) * (G + 1) * 2, 4), *J = I + (size_t)(W + 1) * (G + 1); for (int y = 0; y < G; y++) { int32_t a = 0, b = 0; for (int x = 0; x < W; x++) { uint32_t p = m[y * W + x]; int t = p >> 24, w8 = t < 200 ? 0 : xm[y * W + x] > 1.1f * k ? 8 : 1; a += w8; b += w8 * c3_do_sang(p); I[(y + 1) * (W + 1) + x + 1] = I[y * (W + 1) + x + 1] + a; J[(y + 1) * (W + 1) + x + 1] = J[y * (W + 1) + x + 1] + b; } }
    H->g = (uint32_t *)calloc(N, 4); int r = (3 * k + 1) / 2; for (int y = 0; y < G; y++) { float fy = H->oy + (y + .5f) / k - H->cy0; int j = (int)fy; float b = fy - j; for (int x = 0; x < W; x++) {
        uint32_t p = m[y * W + x]; if (!(p >> 24)) continue; float fx = H->ox + (x + .5f) / k - H->cx0; int i = (int)fx, c = j * cw + i; float a = fx - i, A = (1 - a) * (1 - b), B = a * (1 - b), D = (1 - a) * b, E = a * b, nx = -(gxo[c] * A + gxo[c + 1] * B + gxo[c + cw] * D + gxo[c + cw + 1] * E) * bep, ny = (gyo[c] * A + gyo[c + 1] * B + gyo[c + cw] * D + gyo[c + cw + 1] * E) * bepd;        /* than, ong quan la hinh tru dung: cong ngang nhieu, cong doc it (bepd) */ int la_mat = 0; if (mat) { int X = (int)floorf(H->ox * k + gx + .5f) + x, Y = (int)floorf(H->oy * k + gy + .5f) + y; la_mat = X >= 0 && Y >= 0 && X < st && mat[(size_t)Y * st + X]; }
        if (la_mat) { nx *= .74f; ny *= .50f; } float l = 1 / sqrtf(1 + nx * nx + ny * ny); int x0 = x - r < 0 ? 0 : x - r, x1 = x + r + 1 > W ? W : x + r + 1, y0 = y - r < 0 ? 0 : y - r, y1 = y + r + 1 > G ? G : y + r + 1, n = I[y1 * (W + 1) + x1] - I[y0 * (W + 1) + x1] - I[y1 * (W + 1) + x0] + I[y0 * (W + 1) + x0], s = J[y1 * (W + 1) + x1] - J[y0 * (W + 1) + x1] - J[y1 * (W + 1) + x0] + J[y0 * (W + 1) + x0]; float ct = 0; if (la_mat) { /* mat: gan nhu sang het, tru bong toc mai / vanh mu do xuong tran */ ct = 36; int X = (int)floorf(H->ox * k + gx + .5f) + x, Y = (int)floorf(H->oy * k + gy + .5f) + y, xa = (int)(1.5f * k + .5f); for (int e = 1; e <= xa && Y - e >= 0; e++) if (!mat[(size_t)(Y - e) * st + X]) { ct = -100; break; } } else if (n > 0 && p >> 24 > 200) { float tb = (float)s / n; ct = (c3_do_sang(p) - tb) * 150 / (tb + 46); ct = ct > 100 ? 100 : ct < -100 ? -100 : ct; }
        float e = xm[y * W + x] / k * 48; H->g[y * W + x] = (uint32_t)(uint8_t)(int8_t)(nx * l * 127) | (uint32_t)(uint8_t)(int8_t)(ny * l * 127) << 8 | (uint32_t)(uint8_t)(int8_t)ct << 16 | (uint32_t)(e > 255 ? 255 : e) << 24; } }
    free(I); free(xm); free(q); free(f);
}
/* doc luoi thua (do day / do phu) o diem logic (x, y xuong) */
static inline float c3_luoi1(const uint8_t *a, const c3hinh *H, float x, float y) { x -= H->cx0; y -= H->cy0; if (x < 0 || y < 0 || x >= H->cw - 1.001f || y >= H->ch - 1.001f) return 0; int i = (int)x, j = (int)y; float p = x - i, q = y - j; a += j * H->cw + i; return (a[0] * (1 - p) + a[1] * p) * (1 - q) + (a[H->cw] * (1 - p) + a[H->cw + 1] * p) * q; }
/* cac hang co hinh cua mot o (noi them 2 logic, tron theo luoi k) : chi lam viec trong do */
static void c3_hang_co(const uint32_t *a, int w, int h, int k, int *y0, int *y1) { int a0 = h, a1 = 0; for (int y = 0; y < h; y++) { uint32_t c = 0; for (int x = 0; x < w; x++) c |= a[y * w + x]; if (c >> 24) { if (a0 == h) a0 = y; a1 = y + 1; } } a0 = a0 / k * k - 2 * k; a1 = (a1 + k - 1) / k * k + 2 * k; *y0 = a0 < 0 ? 0 : a0; *y1 = a1 > h ? h : a1; if (*y1 < *y0) *y1 = *y0 = 0; }
/* tam hinh Java gui (CtVe3.O_RONG): 11 o canh nhau, moi o rong rieng (dau co mu / trai tim cam tay va ca nguoi nam: 128 ; ao quan co canh lua, ta ao: 80), cao 84, chan o giua o, hang 76 ; k diem anh / logic */
#define C3_OCAO 84
#define C3_OCHAN 76
#define C3_OTONG 1008
static const uint8_t C3_ORONG[O_HET] = {128, 64, 80, 128, 80, 80, 80, 80, 80, 80, 128};
/* chep o i vao giua bo dem rong dw diem anh, cho thieu de trong ; o rong hon thi cat hai ben */
static void c3_lay_o(uint32_t *d, int dw, const uint32_t *a, int w, int i, int k) {
    int x = 0; for (int j = 0; j < i; j++) x += C3_ORONG[j]; int r = C3_ORONG[i] * k, le = (dw - r) / 2, s0 = le < 0 ? -le : 0, d0 = le < 0 ? 0 : le, n = r - 2 * s0; a += (size_t)x * k + s0; for (int y = 0; y < C3_OCAO * k; y++, d += dw, a += w) { if (d0) { memset(d, 0, (size_t)d0 * 4); memset(d + d0 + n, 0, (size_t)(dw - d0 - n) * 4); } memcpy(d + d0, a, (size_t)n * 4); }
}
static void c3_av_dat(int cho, const uint32_t *a, int w, int h, int k) {
    if (cho < 0 || cho >= C3_NAV || k < 1 || w < C3_OTONG * k || h < C3_OCAO * k) return; c3av *A = &c3_avt[cho]; int cw = 80 * k, cl = 128 * k, ch = C3_OCAO * k; float gx = 40.0f * k, gy = (float)C3_OCHAN * k;        /* cw: o de sua ao, quan, toc ; cl: o rong co mu, do cam tay */
    static const uint8_t TU[H_HET] = {O_DAU, O_DAU0, O_AO0, O_AO7, O_AO8, O_QUAN0, O_QUAN1, O_QUAN2, O_NAM, O_AO0, O_AO7, O_AO8};
    uint32_t *t = (uint32_t *)malloc((size_t)cl * ch * 4), *m = (uint32_t *)malloc((size_t)cl * ch * 4);
#define C3_O(d, i) c3_lay_o(d, cw, a, w, i, k)
#define C3_OL(d, i) c3_lay_o(d, cl, a, w, i, k)
    for (int f = 0; f < H_LUNG0; f++) if (f != H_SAU) { C3_OL(t, TU[f]); c3_hinh_dat(&A->h[f], t, cl, cl, ch, cl * .5f, gy, k); }
    /* quan: noi mep tren len 2 diem logic (nam duoi ao) -> het khe ho o that lung khi nguoi nghieng, nhun. Chi o khuc eo: ta ao bay, ngon lua hai ben cao hon eo thi de nguyen */ for (int f = H_QUAN0; f <= H_QUAN2; f++) { C3_O(t, TU[f]); int yt = ch, e0 = (int)gx - 9 * k, e1 = (int)gx + 9 * k; for (int y = 0; y < ch && yt == ch; y++) for (int x = e0; x < e1; x++) if (t[y * cw + x] >> 24 > 200) { yt = y; break; } if (yt > ch - 3 * k || yt < 3 * k) continue; for (int x = e0; x < e1; x++) { int y = yt; while (y < yt + 2 * k && t[y * cw + x] >> 24 <= 200) y++; if (y >= yt + 2 * k) continue; uint32_t p = t[(y + k / 2) * cw + x] | 0xFF000000u; for (int j = y; j >= yt - 2 * k; j--) t[j * cw + x] = p; } c3_hinh_dat(&A->h[f], t, cw, cw, ch, gx, gy, k); }
    C3_O(t, O_DAU0); long sm[4] = {0, 0, 0, 0}; for (int y = 0; y < ch; y++) for (int x = 32 * k; x < 48 * k; x++) { uint32_t p = t[y * cw + x]; if (p >> 24 > 250 && c3_do_sang(p) > 60) { sm[0] += p & 255; sm[1] += p >> 8 & 255; sm[2] += p >> 16 & 255; sm[3]++; } } int da[3] = {150, 185, 235}; if (sm[3] > 20) for (int c = 0; c < 3; c++) da[c] = (int)(sm[c] / sm[3]);
    for (int f = H_LUNG0; f < H_HET; f++) { C3_O(t, TU[f]); int y0, y1; c3_hang_co(t, cw, ch, k, &y0, &y1); if (y1 > y0) c3_ao_sau(t + (size_t)y0 * cw + 8 * k, cw, y1 - y0, k, da);        /* ham nay tinh theo o rong 64 (giua = 32) */ c3_hinh_dat(&A->h[f], t, cw, cw, ch, gx, gy, k); }
    C3_O(t, O_DAU0); C3_O(m, O_TOC); { int y0, y1, y2, y3; c3_hang_co(t, cw, ch, k, &y0, &y1); c3_hang_co(m, cw, ch, k, &y2, &y3); if (y3 > y2) { if (y2 < y0) y0 = y2; if (y3 > y1) y1 = y3; } if (y1 > y0) c3_dau_sau(t + (size_t)y0 * cw, m + (size_t)y0 * cw, cw, y1 - y0, k); } /* noi rong bo dem ra cl roi moi doi mu, do cam tay len */ for (int y = ch - 1, le = (cl - cw) / 2; y >= 0; y--) { uint32_t *d = t + (size_t)y * cl; memmove(d + le, t + (size_t)y * cw, (size_t)cw * 4); memset(d, 0, (size_t)le * 4); memset(d + le + cw, 0, (size_t)(cl - le - cw) * 4); } C3_OL(m, O_MU); c3_chong(t, m, cl * ch); c3_hinh_dat(&A->h[H_SAU], t, cl, cl, ch, cl * .5f, gy, k);
    C3_O(t, O_QUAN0); C3_O(m, O_AO7); c3_chong(t, m, cw * ch); C3_O(m, O_DAU); c3_chong(t, m, cw * ch); c3_hinh_den(C3_TEXAV + cho, t, cw, 8 * k, (C3_OCHAN - 64) * k, 72 * k, (C3_OCHAN + 8) * k);
    /* khoi: mat (diem khong phai toc, mu) cho sang toi nhe */ C3_OL(t, O_TOC); C3_OL(m, O_MU); uint8_t *mat = (uint8_t *)malloc((size_t)cl * ch); for (int i = 0; i < cl * ch; i++) mat[i] = t[i] >> 24 < 110 && m[i] >> 24 < 110; for (int f = 0; f < H_HET; f++) c3_lam_khoi(&A->h[f], f == H_DAU || f == H_SAU ? .80f : f == H_NAM ? .42f : .74f, f == H_DAU || f == H_SAU ? .80f : f == H_NAM ? .34f : .26f, f == H_DAU ? mat : 0, cl, cl * .5f, gy); free(mat);
    for (int b = 0; b < 2; b++) { static const uint8_t DS[2][3] = {{H_DAU, H_AO7, H_QUAN0}, {H_SAU, H_LUNG7, H_QUAN0}}; uint8_t (*o)[C3_OMW] = A->om[b]; for (int j = 0; j < C3_OMH; j++) for (int i = 0; i < C3_OMW; i++) { float v = 0; for (int e = 0; e < 3; e++) { const c3hinh *Q = &A->h[DS[b][e]]; float a = Q->phu ? c3_luoi1(Q->phu, Q, (i - 18) * 2.0f, -(j * 2.0f + 1)) : 0; if (a > v) v = a; } o[j][i] = (uint8_t)v; } for (int lap = 0; lap < 2; lap++) { uint8_t z[C3_OMH][C3_OMW]; memcpy(z, o, sizeof z); for (int j = 0; j < C3_OMH; j++) for (int i = 0; i < C3_OMW; i++) { int v = 0; for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { int a = i + x, c = j + y < 0 ? 0 : j + y; if (a >= 0 && a < C3_OMW && c < C3_OMH) v += z[c][a] * (2 - abs(x)) * (2 - abs(y)); } o[j][i] = (uint8_t)(v / 16); } } }
    free(t); free(m); const c3hinh *D = &A->h[H_DAU]; A->cao = D->nm ? -D->oy : 44; if (A->cao < 20 || A->cao > 64) A->cao = 44; A->co = 1; A->canh = 0; A->khop = 0;      /* cho nay vua doi nguoi: canh (neu co) duoc nap ngay sau day, khong thi khong deo canh cua nguoi truoc */
}
/* canh: anh w x h (k diem / logic), (gx, gy) logic = goc canh (chan nguoi) trong anh */
static void c3_av_canh(int cho, const uint32_t *a, int w, int h, int k, float gx, float gy) {
    if (cho < 0 || cho >= C3_NAV) return; c3av *A = &c3_avt[cho]; c3_hinh_dat(&A->c, a, w, w, h, gx * k, gy * k, k); A->canh = A->c.nm > 0; if (!A->canh) return; const c3hinh *C = &A->c; A->rong = C->w[0] / C->k;
    /* tim ban le: phan tren (cao hon vai) co vat trang tri o giua (trang, vong sang) thi ban le nam ngoai vat do, o cho thua nhat ; khong co thi canh moc ngay song lung ; loc xoay / hao quang phu kin than thi khong co ban le */
    { float d[34] = {0}, giua = 0, than = 0, it = 1e9f; int n = 0, nt = 0; for (int i = 0; i < 34; i++) { int c = 0, m = 0; for (int b = -1; b < 2; b += 2) { int X = (int)((gx + b * (i + .5f)) * k); if (X < 0 || X >= w) continue; for (int y = 27; y < 82; y += 1) { int Y = (int)((gy - y) * k); if (Y < 0 || Y >= h) continue; m++; c += a[(size_t)Y * w + X] >> 24 > 90; } if (i < 8) for (int y = 5; y < 36; y++) { int Y = (int)((gy - y) * k); if (Y >= 0 && Y < h) { nt++; than += a[(size_t)Y * w + X] >> 24 > 90; } } } d[i] = m ? (float)c / m : 0; if (i < 8) { giua += d[i]; n++; } } giua /= n; than /= nt + 1; A->khop = 3; if (giua > .10f) for (int i = 11; i < 32; i++) { float v = d[i - 1] + d[i] * 2 + d[i + 1] + i * .004f; if (v < it) { it = v; A->khop = i + .5f; } } if (than > .55f && A->rong < 100) A->khop = 999; }
    int x0 = (int)((C->ox + gx) * k), y0 = (int)((C->oy + gy) * k), x1 = x0 + C->w[0], y1 = y0 + C->h[0]; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > w) x1 = w; if (y1 > h) y1 = h; c3_hinh_den(C3_TEXCANH + cho, a, w, x0, y0, x1, y1);
}
/* dang 1 nguoi. Goc (radian, duong = nga sang phai man), do dai theo diem logic. S->B[1] = than (cho dat sung), B[18] = sung */
typedef struct {
    float th, sx, quan, ao, dau, nhun, xoay, nang, tho, goc, lech;        /* goc = huong mat so voi may, da lam muot ; lech = nghieng khoi mat phang truoc / sau: 0 = nhin thang, PI/2 = nhin ngang ; nhun = than len xuong */
    float nhac, bep, hong, vai, cx[2], cy[2], dx, dy;                     /* nhac = ca hai chan roi dat ; bep = than nen xuong (1 = thuong) ; hong / vai xoay nguoc nhau khi chay ; cx cy = tung ban chan dua toi lui, nhac len ; dx dy = dau tre so voi than */
    float ep, vep, gk, vgk, tx, vtx, ty, vty, cn, vcn, vrc;               /* lo xo: dap dat, giat sung, toc tre ngang / doc, canh nghieng tre */
    float doi, bancu, gam, tamx, cup, nhoc, dam, vuon, thu, lao, bo, nhip, day, hien, vung, cuu; int dtay, truoc, phai, co, nam, truoc2, phai2, ttcu;      /* tamx = tam xoay cua xoay (cao, logic) ; dam = con bao nhieu giay cua cu dam, vuon = tay vuon ra (logic), thu = tay kia thu ve, lao = than lao theo cu dam, day = dang chong day (giay con lai), hien = canh hien ro 0..1, vung = tay khong thi vung tay theo buoc chay (-1..1), cuu = dang quy cuu dong doi (0..1), dtay = lan nay tay nao ; bo = dang bo (0..1), nhip = pha bo ; nhoc = nhac len luc lon nguoc dau (lan) cho dinh dau khong lun xuong dat ; cup = canh cup lai 0..1 ; doi = con bao nhieu giay nua thi xong viec doi hinh (hinh cu: truoc2, phai2) */
} c3quay; static c3quay c3_q[C3_NVAI];
#define D_CUU 7                      /* dang cuu dong doi (Java gui tt = 7, huong mat = ve phia nguoi dang nam): khuyu goi, cui xuong, hai tay an tung nhip, sung cat di */
#define D_GUC 6                      /* trang thai nguoi bi ha guc (chua chet): Java gui tt = 6, tg = giay tu luc guc ; nam sap, bo cham theo toc do that, tho */
#define C3_DAM .36f                  /* giay 1 cu dam tay khong */
#define C3_DOI .15f                  /* giay doi hinh truoc / sau, trai / phai */
static void c3_loxo(float *x, float *v, float dich, float k, float c) { float dt = c3_dt; for (int i = 0; i < 2; i++) { *v += ((dich - *x) * k - *v * c) * dt * .5f; *x += *v * dt * .5f; } }
/* nhip than trong 1 buoc (f = 0 luc ban chan cham dat): lun xuong nhanh, roi day bat len */
static float c3_nhip_than(float f, float cao, float lun) { f -= floorf(f); float d = f - .10f; if (d > .5f) d -= 1; return cao * sinf(C3_PI * f) - lun * expf(-d * d * 95); }
static float c3_lech(const c3quay *Q, int truoc, int phai) { float ca = cosf(Q->goc), ph = -sinf(Q->goc); return atan2f(phai ? ph : -ph, truoc ? ca : -ca); }
static void c3_dang_av(int id, c3vai *S) {
    c3quay *Q = &c3_q[id]; float al = atan2f(K.C[0] - S->x, K.C[2] - S->z), huong = S->wngam > .1f || S->sung >= 0 && S->v < .4f ? S->ngam : S->v > .4f ? atan2f(S->vx, S->vz) : S->ngam; if (S->tt == D_LAN) huong = atan2f(S->vx, S->vz);
    float rel = c3_gocgan(huong - al), muot = 14 * c3_dt; int moi = !Q->co; if (moi) { memset(Q, 0, sizeof *Q); Q->goc = rel; Q->bep = Q->hien = 1; } Q->goc = c3_gocgan(Q->goc + c3_gocgan(rel - Q->goc) * (muot > 1 ? 1 : muot)); float ca = cosf(Q->goc), ph = -sinf(Q->goc);     /* ph > 0: mat huong ve ben phai man */
    if (moi) { Q->co = 1; Q->truoc = ca > 0; Q->phai = ph >= 0; Q->nang = -1; Q->ttcu = S->tt; }
    int t0 = Q->truoc, p0 = Q->phai; if (ca > .12f) Q->truoc = 1; else if (ca < -.12f) Q->truoc = 0; float ng = S->loai == 100 ? .30f : .16f; if (ph > ng) Q->phai = 1; else if (ph < -ng) Q->phai = 0; if (!Q->truoc && ph < .30f && ph > -.30f && S->v < .4f) Q->phai = 1;
    if (Q->doi > 0) Q->doi -= c3_dt; if ((t0 != Q->truoc || p0 != Q->phai) && !moi && Q->doi <= 0) { Q->doi = C3_DOI; Q->truoc2 = t0; Q->phai2 = p0; }
    Q->lech = c3_lech(Q, Q->truoc, Q->phai); Q->sx = Q->truoc == Q->phai ? 1.0f : -1.0f; Q->th = c3_gocgan(al + (Q->truoc ? 0 : C3_PI)); S->mat = Q->th;
    float v = S->v, w = c3_em(.15f, 1.0f, v), ch = c3_em(2.2f, 4.6f, v), f = S->pha, t = K.t + S->lx, th = sinf(t * 2.3f), m = C3_DL, vr = S->vx * K.R[0] + S->vz * K.R[2], s1 = sinf(2 * C3_PI * f), nga = .034f * vr * w; nga = nga > .17f ? .17f : nga < -.17f ? -.17f : nga; c3bx *B = S->B;
    /* giat sung: moi phat 1 cu day vao vai roi tu hoi ; dap dat: khuyu xuong roi bat len */ int khong = S->sung < 0 && S->tt == D_THUONG; if (S->ban > Q->bancu + .25f && khong) { if (Q->dam < C3_DAM * .35f) { Q->dam = C3_DAM; Q->dtay ^= 1; } } else if (S->ban > Q->bancu + .25f) Q->vgk += S->sung == 1 ? 34 : 27; Q->bancu = S->ban; c3_loxo(&Q->gk, &Q->vgk, 0, 460, 25); if (Q->gk > 1.5f) Q->gk = 1.5f;
    if (S->tt != Q->ttcu) { if (Q->ttcu == D_DU && S->tt == D_THUONG) Q->vep -= 78; if (Q->ttcu == D_LAN && S->tt == D_THUONG) Q->vep -= 30; if (S->tt == D_LAN) Q->vep -= 20; if (Q->ttcu == D_GUC && S->tt == D_THUONG) { Q->vep -= 60; Q->day = .34f; }        /* duoc cuu: chong goi dung day */ Q->ttcu = S->tt; } c3_loxo(&Q->ep, &Q->vep, 0, 260, 21); if (Q->ep < -4.4f) Q->ep = -4.4f;
    float gk = Q->gk * (Q->phai ? -1 : 1), nb = c3_nhip_than(2 * f, .8f + 2.1f * ch, .5f + 1.2f * ch) * w, tre = c3_nhip_than(2 * f - .17f, .8f + 2.1f * ch, .5f + 1.2f * ch) * w;
    Q->nhun = nb + Q->ep - 1.1f * Q->gk; Q->nhac = nb > 0 ? nb * .42f * ch : 0; Q->bep = 1 + (nb < 0 ? nb * .035f : nb * .008f) * w + Q->ep * .034f - .035f * Q->gk; Q->hong = .20f * s1 * w; Q->vai = -.22f * s1 * w; Q->dx = 0; Q->dy = (tre - nb) * .55f - .9f * ch - .22f * Q->ep - 1.0f * Q->gk;
    Q->quan = nga * .35f + .035f * s1 * w; Q->ao = nga - .040f * s1 * w + .010f * th * (1 - w) + .085f * gk; Q->dau = nga * .55f + .030f * sinf(2 * C3_PI * f - .9f) * w + .05f * S->toc2 + .020f * sinf(t * 1.3f) * (1 - w) + .135f * gk; Q->tho = .45f * th * (1 - w); Q->xoay = 0; Q->nam = 0; Q->nhoc = 0; Q->tamx = S->tt == D_CHET || S->tt == D_GUC ? 2 : 15; Q->cup = c3_tien(Q->cup, S->tt == D_LAN || S->tt == D_CHET || S->tt == D_GUC ? 1 : S->tt == D_CUU ? .92f : 0, S->tt == D_LAN ? 16 : 7);        /* quy cuu dong doi: canh khep lai, khong che nguoi dang nam */
    /* hai ban chan: nhin ngang thi sai toi lui, nhin truoc / sau thi chan nhac len lan luot */ float ngang = sinf(Q->lech); ngang = ngang < 0 ? 0 : ngang; for (int i = 0; i < 2; i++) { float d, c, g; c3_nhip(f + (i ? .5f : 0), .62f - .26f * ch, &d, &c, &g, .30f); Q->cx[i] = -d * (3.0f + 2.4f * ch) * ngang * w; Q->cy[i] = c * (5.5f + 3.0f * ch) * w; }
    /* toc, canh tre theo lo xo: chay thi bay nguoc huong chay, dung lai thi vang toi roi moi yen */ float ax = c3_dt > .001f ? (vr - Q->vrc) / c3_dt : 0; Q->vrc = vr; ax = ax > 60 ? 60 : ax < -60 ? -60 : ax; if (moi) ax = 0; c3_loxo(&Q->tx, &Q->vtx, -.42f * vr - .05f * ax - 1.7f * S->toc2 * 1.5f + 1.1f * gk, 120, 9); c3_loxo(&Q->ty, &Q->vty, -.75f * (nb - .6f * ch) - .5f * Q->ep + (S->tt == D_DU ? 2.4f : 0), 190, 12); Q->tx = Q->tx > 4 ? 4 : Q->tx < -4 ? -4 : Q->tx; Q->ty = Q->ty > 3 ? 3 : Q->ty < -3 ? -3 : Q->ty; c3_loxo(&Q->cn, &Q->vcn, Q->ao * .75f - .004f * ax, 90, 9); Q->cn = Q->cn > .3f ? .3f : Q->cn < -.3f ? -.3f : Q->cn;
    float bay = Q->nhun * m; B[0].r = c3_rx(0); B[0].p[0] = B[0].p[2] = 0; B[0].p[1] = bay; B[1].r = c3_rx(0); B[1].p[0] = B[1].p[2] = 0; B[1].p[1] = 13.5f * m + bay; B[2] = B[1]; B[2].p[1] += 9 * m; B[3] = B[1];
    /* sung nam trong ban tay phia truoc (7.1, 8.4 logic cua hinh ao): dang ngam / ban thi chia dung huong ngam that ; khong ngam thi vac chech len ra ngoai cho thay ro khau sung. Tay ve sau nen de len bang sung */
    { float dn = S->wngam > .1f ? 1 : 0, hx = -Q->sx, ay = c3_gocgan(S->ngam - Q->th), ah = c3_gocgan(huong - Q->th), cp = cosf(S->doc), gz[3] = {sinf(ay) * cp, sinf(S->doc), cosf(ay) * cp}, ha[3] = {sinf(ah) * .60f + hx * .52f, .42f + .08f * s1 * w, cosf(ah) * .60f}, up[3] = {0, 1, 0}, co = 1.55f; if (moi) Q->gam = dn; Q->gam = c3_tien(Q->gam, dn, dn > Q->gam ? 22 : 5); c3_chuanh(ha); float a = Q->gam * Q->gam * (3 - 2 * Q->gam); for (int i = 0; i < 3; i++) gz[i] = gz[i] * a + ha[i] * (1 - a); gz[1] += .34f * Q->gk; if (c3_chuanh(gz) < .05f) gz[2] = 1;
      memcpy(B[18].r.c[2], gz, 12); c3_cheo(up, gz, B[18].r.c[0]); c3_chuanh(B[18].r.c[0]); c3_cheo(gz, B[18].r.c[0], B[18].r.c[1]); for (int c = 0; c < 3; c++) for (int k = 0; k < 3; k++) B[18].r.c[c][k] *= co;
      float H[3] = {hx * (7.3f - .6f * a) * m, (9.6f + 1.1f * a + 1.5f * Q->gk) * m + bay, Q->truoc ? -1.0f * m : 1.4f * m + .32f * (1 - a) + .24f * a * c3_em(.15f, .6f, sinf(Q->lech))}, lui = -.115f * Q->gk; for (int i = 0; i < 3; i++) B[18].p[i] = H[i] + B[18].r.c[1][i] * .046f + gz[i] * lui; }
    S->thay = S->sung >= 0 && S->tt != D_DU && S->tt != D_ROI && S->tt != D_CHET && S->tt != D_MUNG && S->tt != D_LAN && S->tt != D_GUC;
    { float h = S->tt == D_CHET || S->tt == D_GUC ? 0 : 1; Q->hien += h > Q->hien ? c3_dt * 3.2f : h < Q->hien ? -c3_dt * 5 : 0; if (Q->hien > 1) Q->hien = 1; if (Q->hien < 0) Q->hien = 0; }
    if (Q->day > 0) { if (S->tt == D_THUONG) { float q = Q->day / .34f; Q->tamx = 2; Q->xoay = 1.05f * q * q * (Q->phai ? -1 : 1); Q->nhun -= 2.2f * q; Q->bep -= .06f * q; if (Q->day > .10f) S->thay = 0; } Q->day -= c3_dt; if (Q->day < 0) Q->day = 0; }
    Q->cuu = c3_tien(Q->cuu, S->tt == D_CUU, S->tt == D_CUU ? 7 : 9); if (Q->cuu < .02f || S->tt != D_CUU && S->tt != D_THUONG) Q->cuu = 0; if (Q->cuu > .35f) S->thay = 0;
    /* dam: lay da (tay rut ve, vai quay ra sau) -> tung thang, ca than lao theo -> thu ve. Hai lan lien tiep doi tay: tay truoc nhanh, tay sau xoay nguoi manh hon */
    Q->vung = khong && Q->dam <= 0 ? -s1 * w * (.55f + .45f * ch) : 0; Q->vuon = Q->thu = Q->lao = 0; if (!khong && Q->dam > .08f) Q->dam = .08f; if (Q->dam > 0) { Q->dam -= c3_dt; if (Q->dam < 0) Q->dam = 0; float q = 1 - Q->dam / C3_DAM, da = c3_em(0, .16f, q) * (1 - c3_em(.18f, .30f, q)), tung = c3_em(.18f, .36f, q) * (1 - c3_em(.56f, 1, q)), ng_ = ngang, h = Q->phai ? 1 : -1, man = Q->dtay ? 1.25f : 1, xo = sinf(C3_PI * c3_em(.30f, .62f, q)); Q->vuon = (4.6f * tung + .7f * xo * tung - 1.3f * da) * man; Q->thu = 1.6f * tung;
        Q->ao += h * (.17f * tung - .07f * da) * (.35f + .65f * ng_) * man; Q->dau += h * (.10f * tung - .05f * da) * (.35f + .65f * ng_); Q->vai += (.34f * tung - .22f * da) * (Q->dtay ? -1 : 1); Q->nhun -= .9f * tung + .5f * da; Q->bep -= .035f * tung; Q->dx += h * 1.0f * tung * ng_; Q->lao = h * (2.6f * tung - .7f * da) * ng_ * man; Q->dy -= .5f * tung; Q->cx[0] += 1.6f * tung * ng_; Q->cx[1] -= 1.2f * tung * ng_; Q->tx -= h * .8f * da; }
    if (Q->cuu > 0) {        /* nhin ngang: cui han ve phia truoc ; nhin tu truoc / sau: than ngan lai, dau thap xuong */ float q = Q->cuu, n = sinf(K.t * 7.2f), a = n > 0 ? n : 0, h = Q->phai ? 1 : -1, g = .22f + .78f * ngang, t_ = 1 - ngang;
        Q->ao += h * (.42f + .09f * a) * g * q; Q->dau += h * (.17f + .05f * a) * g * q; Q->nhac *= 1 - q; Q->nhun -= (3.1f + .9f * a) * q; Q->bep -= (.05f + .03f * a + .08f * t_) * q; Q->dy -= (.9f + 2.3f * t_ + .5f * a) * q; Q->dx += h * 1.5f * ngang * q;
        Q->cx[0] += 2.6f * ngang * q; Q->cx[1] -= 2.2f * ngang * q; Q->vuon = (1.2f + 1.9f * a) * q; Q->vung = 0; Q->tho *= 1 - q; }
    if (S->tt == D_LAN) { float q = S->tg / .52f; q = q > 1 ? 1 : q; Q->xoay = 2 * C3_PI * c3_em(0, 1, q) * (fabsf(vr) > 1.2f ? vr > 0 ? 1 : -1 : Q->phai ? 1 : -1); Q->nhoc = 12.5f * (1 - cosf(Q->xoay)) * .5f; Q->nhun = Q->nhac = 1.5f * sinf(C3_PI * q); Q->bep = 1 - .16f * sinf(C3_PI * q); Q->dy = -3.0f * sinf(C3_PI * q); }
    else if (S->tt == D_GUC) {        /* guc: nga xuong nhu bi ha, roi nam sap chong tay ; bo thi truon toi tung nhip, dung yen thi tho nang */ float q = S->tg / .26f, b = c3_em(.06f, .5f, v), dich = b; Q->bo = c3_tien(Q->bo, dich, 6); Q->nhip += c3_dt * (.55f + .75f * (v > 1.6f ? 1.6f : v)) * Q->bo; Q->nhip -= floorf(Q->nhip); Q->bep = 1; Q->dy = 0;
        if (q < 1) { Q->xoay = 1.25f * q * q * (Q->phai ? -1 : 1); Q->nhun = 1.5f * q; Q->nhac = Q->nhun; } else { Q->nam = 2; float r = (S->tg - .26f) / .22f; Q->nhun = r < 1 ? 1.8f * sinf(C3_PI * r) : 0; Q->tho = sinf(K.t * 3.1f + S->tex * 1.7f); } }
    else if (S->tt == D_CHET) { float q = S->tg / .26f; Q->bep = 1; Q->dy = 0; if (q >= 1) { Q->nam = 1; float r = (S->tg - .26f) / .22f; Q->nhun = r < 1 ? 2.2f * sinf(C3_PI * r) : 0; } else { Q->xoay = 1.25f * q * q * (Q->phai ? -1 : 1); Q->nhun = 1.5f * q; Q->nhac = Q->nhun; } }
    else if (S->tt == D_DU || S->tt == D_ROI) { Q->quan = .10f * sinf(t * 2.1f + .8f); Q->ao = .05f * sinf(t * 1.6f) + nga * .6f; Q->dau = .05f * sinf(t * 1.6f - .5f); Q->nhun = Q->nhac = Q->dy = 0; Q->bep = 1; for (int i = 0; i < 2; i++) { Q->cx[i] = 1.3f * sinf(t * 2.6f + i * 2.4f); Q->cy[i] = .8f + .8f * sinf(t * 2.1f + i * 1.9f); } }
    else if (S->tt == D_MUNG) { float q = fabsf(sinf(t * 5)); Q->nhun = 5.5f * q; Q->nhac = Q->nhun; Q->bep = q < .2f ? .90f + .5f * q : 1.02f; Q->dy = 0; Q->ao = Q->dau = .06f * sinf(t * 5); }
}
static int c3_h_ao(const c3vai *S) { if (c3_q[S - c3_vai].dam > 0 || c3_q[S - c3_vai].cuu > .35f) return H_AO7; return S->tt == D_DU || S->tt == D_MUNG || S->tt == D_ROI ? H_AO8 : S->sung >= 0 && S->tt != D_CHET && S->tt != D_GUC ? H_AO7 : H_AO0; }
/* nhin ngang (ngang > ,55) thi dung hinh chan sai o giua buoc, con lai hinh chan dung + tung chan tu nhac */
static int c3_h_quan(const c3vai *S, float ngang) { if (S->tt == D_ROI || c3_q[S - c3_vai].cuu > .35f && ngang >= .55f) return H_QUAN2; if (S->tt == D_DU) return sinf(K.t * 1.3f + S->lx) > .3f ? H_QUAN2 : H_QUAN0; if (S->tt == D_CHET || S->tt == D_MUNG || S->v < .35f && S->tt != D_LAN || ngang < .55f) return H_QUAN0; float f = S->pha * 2; f -= floorf(f); return f < .30f || f > .80f ? H_QUAN2 : S->pha < .5f ? H_QUAN1 : H_QUAN0; }
static void c3_ve_du(int l, const c3vai *S);
/* luot ve 3D: chi sung va du ; nguoi + canh ve sau, o do net man that (a8b.c) */
static void c3_ve_av(int l, int id) {
    c3vai *S = &c3_vai[id]; int cho = S->tex; if (cho < 0 || cho >= C3_NAV || !c3_avt[cho].co || S->xa > 380 || !(S->tt == D_DU ? c3_thay(S->x, S->y + 2.5f, S->z, 4.4f) : c3_thay(S->x, S->y + .8f, S->z, 2.4f))) return;
    if (S->thay && S->xa < 90) c3_ve_sung(l, S, K.coBong && c3_trong_bong(S->x, S->y + 1, S->z, 1.2f)); if (S->tt == D_DU) c3_ve_du(l, S);
}
/* bong do cua nguoi + canh: tam dung quay mat ve phia mat troi */
static void c3_bong_tam(int l, const c3vai *S, int tex, float x0, float y0, float x1, float y1, float lat) {
    float az = atan2f(C3_NANG[0], C3_NANG[2]), rx = cosf(az), rz = -sinf(az), V[4][5]; for (int i = 0; i < 4; i++) { float u = i & 1, v = (float)(i >> 1), lx = (x0 + (x1 - x0) * u) * lat * C3_DL, ly = (y0 + (y1 - y0) * v) * C3_DL; c3v b; c3_toaBong(&b, S->x + rx * lx, S->y + ly, S->z + rz * lx); V[i][0] = b.s; V[i][1] = b.t; V[i][2] = b.d; V[i][3] = u; V[i][4] = v; } c3_bt(&c3_kho[l], V[0], V[1], V[2], tex); c3_bt(&c3_kho[l], V[1], V[3], V[2], tex);
}
static float c3_co_canh(const c3av *A) { float k = 104 / (A->rong + 1); return k > .86f ? .86f : k < .40f ? .40f : k; }        /* canh qua to thi thu lai: khong che man */
/* nguoi gan: bong theo dang that, chieu len canh o a8b.c (c3_bong_nguoi) ; con lai (xa, dang nhay du) do vao ban do bong */
static int c3_bong_gan(const c3vai *S) { return S->xa < 24 && S->tt != D_DU && S->tt != D_ROI && S->tex >= 0 && S->tex < C3_NAV && c3_avt[S->tex].co; }
static void c3_bong_av(int l, int id) {
    c3vai *S = &c3_vai[id]; if (c3_bong_gan(S)) return; c3quay *Q = &c3_q[id]; int cho = S->tex; if (cho < 0 || cho >= C3_NAV || !c3_avt[cho].co) return; const c3av *A = &c3_avt[cho]; float lat = Q->phai ? 1 : -1, n = Q->nhun, d = Q->nam ? .35f : 1; c3_bong_tam(l, S, C3_TEXAV + cho, -32, (64 + n) * d, 32, (-8 + n) * d, lat);
    if (A->canh && !Q->nam) { const c3hinh *C = &A->c; float k = c3_co_canh(A), g = 14 * (1 - k); c3_bong_tam(l, S, C3_TEXCANH + cho, C->ox * k, -C->oy * k + g + n, (C->ox + C->w[0] / C->k) * k, -(C->oy + C->h[0] / C->k) * k + g + n, lat); }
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
static int g3_bat; static void g3_dang(int id, c3vai *S);        /* g3ct.c: dang nguoi 3D cho may ve GPU */
static void c3_viec_dang(int l, int i) {
    (void)l; c3vai *S = &c3_vai[c3_dsv[i]]; int av = S->loai >= 100, id = c3_dsv[i]; const c3nguoi *M = av ? 0 : &c3_ng[S->loai]; if (!av && !M->nv) return; float dt = c3_dt > .001f ? c3_dt : .001f, vx = (S->x - S->lx) / dt, vz = (S->z - S->lz) / dt; if (S->moi || vx * vx + vz * vz > 900) { vx = vz = 0; S->vx = S->vz = 0; if (S->moi) { S->mat = S->ngam; S->moi = 0; } } S->lx = S->x; S->lz = S->z;
    float ox = S->vx, oz = S->vz; S->vx = c3_tien(S->vx, vx, 14); S->vz = c3_tien(S->vz, vz, 14); S->v = sqrtf(S->vx * S->vx + S->vz * S->vz); float ch = c3_em(2.2f, 4.6f, S->v); S->pha += dt / (av ? .62f - .14f * ch : S->loai == 5 ? .62f : .92f * sqrtf(M->x[0].y / .95f) * (S->loai == 4 ? 1.12f : 1)) * c3_em(.05f, .5f, S->v); S->pha -= floorf(S->pha);
    if (av && c3_sanh) S->mat = S->ngam;          /* sanh cho: tay nguoi choi xoay ca nguoi (CtXem), than phai quay dung theo chu khong chi ngoanh dau */
    S->giat = S->ban; float dich = S->ngam; float d = c3_gocgan(dich - (av ? S->gt2 : S->mat)), buoc = (av ? 13 : 5) * dt; d *= buoc > 1 ? 1 : buoc; if (av) S->gt2 = c3_gocgan(S->gt2 + d); else S->mat = c3_gocgan(S->mat + d); S->nghieng = c3_tien(S->nghieng, -d / dt * .018f, 8); if (S->nghieng > .22f) S->nghieng = .22f; if (S->nghieng < -.22f) S->nghieng = -.22f;
    S->khan2 += (-S->khan * 90 - S->khan2 * 9 + ((S->vx - ox) * sinf(S->mat) + (S->vz - oz) * cosf(S->mat)) / dt * .10f) * dt; S->khan += S->khan2 * dt; if (S->khan > .5f) S->khan = .5f; if (S->khan < -.5f) S->khan = -.5f; S->toc2 = c3_tien(S->toc2, d / dt * .12f, 6); if (S->toc2 > 1) S->toc2 = 1; if (S->toc2 < -1) S->toc2 = -1;
    if (av) { if (g3_bat) g3_dang(id, S); else c3_dang_av(id, S); } else c3_dang_boss(M, S);
    float a = S->x - K.C[0], b = S->y - K.C[1], c = S->z - K.C[2]; S->xa = sqrtf(a * a + b * b + c * c); float cy = cosf(S->mat), sy = sinf(S->mat);
    #define C3_TG(o, L) { float *P_ = (L); (o)[0] = S->x + P_[0] * cy + P_[2] * sy; (o)[1] = S->y + P_[1]; (o)[2] = S->z - P_[0] * sy + P_[2] * cy; }
    if (av && g3_bat) return;
    if (av) { static const float DN[4] = {.53f, .62f, .63f, .56f}; float n[3] = {0, .04f, S->sung >= 0 ? DN[S->sung & 3] : .5f}, o[3]; c3_ap(&S->B[18].r, n, o); for (int k = 0; k < 3; k++) o[k] += S->B[18].p[k]; C3_TG(S->nong, o); }
    else { float o[3] = {0, 1.6f, 1.6f}, n[3] = {0, 2.7f, 1.6f}; if (S->loai == 7) { o[0] = S->B[4].p[0]; o[1] = S->B[4].p[1] + .1f; o[2] = S->B[4].p[2] + .7f; } C3_TG(S->dau, o); C3_TG(S->nong, n); }        /* boss: mieng (phun), nong sung giua hai tay (ro-bot) */
}
static int c3_nsd; static void c3_sd_ve(int l, int i);      /* a8c.c: sung nam duoi dat */
static int c3_so_dong(void) { return c3_nds2 + c3_nsd; }
static void c3_ve_dong(int l, int i) {
    if (i >= c3_nds2) { c3_sd_ve(l, i - c3_nds2); return; }
    c3vai *S = &c3_vai[c3_dsv[i]]; if (S->loai >= 100) { c3_ve_av(l, c3_dsv[i]); return; } const c3nguoi *M = &c3_ng[S->loai]; if (!M->nv) return; if (K.xaNg > 0) { float dx = S->x - K.C[0], dz = S->z - K.C[2], ax = K.tam[0] - K.C[0], az = K.tam[2] - K.C[2], l = sqrtf(ax * ax + az * az) + .01f, d1 = (dx * ax + dz * az) / l, d2 = fabsf(dx * az - dz * ax) / l; if (d1 < l - .3f && d1 > -M->r && d2 < M->r * .7f + .4f && S->y < K.C[1] + .5f) return; }        /* boss dung giua may nhin va nguoi choi: khong ve */ float r = M->r > M->y1 ? M->r : M->y1, g[3] = {S->x, S->y, S->z}; if (!c3_thay(S->x, S->y + M->y1 * .5f, S->z, r * .9f + .3f)) return; if (S->xa > 420) return; const c3nguoi *N = S->xa > 45 && c3_ng[S->loai + 24].nv ? &c3_ng[S->loai + 24] : M;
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
    float A[3] = {E->x, E->y, E->z}, B[3] = {E->x2, E->y2, E->z2}, d[3], t = E->t; c3_dau_nong(E, A); for (int i = 0; i < 3; i++) d[i] = B[i] - A[i]; float L = sqrtf(c3_dot(d, d)) + 1e-4f; uint32_t s = E->s; const float *m = c3_ms[E->kieu & 3]; float dv = E->cho >= 0 && E->cho < C3_NVAI && c3_vai[E->cho].song && c3_vai[E->cho].tt == 20 ? .10f : 1;          /* dang ngam: nong sung sat may nhin, tia chum lai o dau nong */
#define DIEM(k, o) float o[3] = {A[0] + d[0] * (k), A[1] + d[1] * (k), A[2] + d[2] * (k)}
    if (E->kieu == 1) { float a = 1 - t / .16f; if (a <= 0) return; a *= a; c3_dai(A, B, .055f * dv, .055f, 0, L * .3f, T_TIA, V_CONG, .5f, 1.1f, 1.4f, a * 1.2f, a); c3_dai(A, B, .16f * dv, .16f, 0, L * .2f, T_TIA, V_CONG, m[0], m[1], m[2], a * .75f, a * .6f); c3_dai(A, B, .014f * dv, .014f, 0, L, T_TIA, V_CONG, 2, 2, 2, a * 1.3f, a * 1.3f); }
    else if (E->kieu == 2) { float a = 1 - t / .20f; if (a <= 0) return; for (int lop = 0; lop < 2; lop++) { uint32_t q = s + (uint32_t)(t / .045f) * 77 + lop * 991; float P[3] = {A[0], A[1], A[2]}; int n = 4 + (int)(L / 7); if (n > 12) n = 12; float bien = lop ? .55f : .28f; for (int i = 1; i <= n; i++) { float k = (float)i / n, e = i == n ? 0 : bien * (L > 12 ? 1 : L / 12); float Q[3] = {A[0] + d[0] * k + c3_ngd(&q) * e, A[1] + d[1] * k + c3_ngd(&q) * e, A[2] + d[2] * k + c3_ngd(&q) * e}; c3_dai(P, Q, (lop ? .10f : .17f) * (i == 1 ? dv : 1), lop ? .10f : .17f, i * .5f, i * .5f + .5f, T_SET, V_CONG, 1.1f, 1.2f, 1.7f, a * (lop ? .7f : 1.2f), a * (lop ? .7f : 1.2f)); if (!lop) c3_dai(P, Q, .30f * (i == 1 ? dv : 1), .30f, 0, 1, T_TIA, V_CONG, .35f, .42f, .95f, a * .35f, a * .35f); memcpy(P, Q, 12); } } }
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
/* ------------------------------------------------------------------ du
 * Canh du phong gio 7 mui: hai mat (tren phong, duoi phang), cong ngang, hoi ngua ra sau nen may dung sau lung thay mat tren an nang, mieng truoc ho nen toi. Bung ra trong nua giay, lac theo gio, nghieng theo
 * huong dang lai. Day noi mep duoi canh du voi hai tay: c3_day_du (ve o luot hieu ung nen min). */
#define C3_MUI 7
typedef struct { float cy, sy, lac, nga, mo; } c3ddu;
static c3ddu c3_dang_du(const c3vai *S) {
    c3ddu G; G.cy = cosf(S->ngam); G.sy = sinf(S->ngam); float vr = S->vx * G.cy - S->vz * G.sy, vf = S->vx * G.sy + S->vz * G.cy; vr = vr > 8 ? 8 : vr < -8 ? -8 : vr; vf = vf > 8 ? 8 : vf < -8 ? -8 : vf;
    G.lac = .055f * sinf(K.t * 1.5f + S->tex * 1.7f) + .018f * vr; G.nga = .030f * sinf(K.t * 1.1f + S->tex) + .010f * vf; G.mo = S->tg < .55f ? c3_em(0, .55f, S->tg) : 1; return G;
}
/* a = goc doc sai canh, c = 0 mep truoc .. 1 mep sau, d = cao hon mat duoi (m) -> toa do the gioi */
static void c3_diem_du(const c3vai *S, const c3ddu *G, float a, float c, float d, float *o) {
    float A = a * (.22f + .78f * G->mo), R = 2.95f + d * (1 - .35f * a * a) * G->mo, z = (.5f - c) * 2.0f * (1 - .20f * a * a) * (.5f + .5f * G->mo), x = sinf(A) * R, y = cosf(A) * R + .10f + .85f * G->mo + z * .36f, h = y - 1; x += h * G->lac; z += h * G->nga;
    o[0] = S->x + x * G->cy + z * G->sy; o[1] = S->y + y; o[2] = S->z - x * G->sy + z * G->cy;
}
static void c3_ve_du(int l, const c3vai *S) {
    c3kho *q = &c3_kho[l]; c3nhap *h = &c3_nh[l]; int g0 = q->nv; if (g0 + 200 > q->mv) return; const c3ddu G = c3_dang_du(S); float f0 = c3_mu(S->xa) * 64;
    static const float MU[6][3] = {{.70f, .17f, .12f}, {.15f, .33f, .58f}, {.84f, .45f, .10f}, {.20f, .42f, .22f}, {.80f, .62f, .16f}, {.34f, .24f, .48f}}, KEM[3] = {.86f, .83f, .76f}, C[7] = {0, .22f, .60f, 1, 1, .5f, .02f}, D[7] = {.10f, .34f, .26f, .02f, 0, 0, 0}, N[7] = {.95f, .22f, -.26f, -.45f, 0, 0, 0};        /* 4 hang mat tren (truoc -> sau), 3 hang mat duoi (sau -> truoc) */
    for (int m = 0; m < C3_MUI; m++) { const float *M = m == 2 || m == 4 ? KEM : MU[S->tex % 6]; for (int i = 0; i < 3; i++) for (int j = 0; j < 7; j++) {
        float a = ((m + i * .5f) / C3_MUI - .5f) * 1.84f, o[3], A = a * (.22f + .78f * G.mo), n[3] = {sinf(A) + (i - 1) * .30f, cosf(A), N[j] - .36f}; int tren = j < 4; c3_diem_du(S, &G, a, C[j], D[j] + (i == 1 ? tren ? j == 3 ? .02f : .075f : -.04f : 0), o); c3v *v = q->v + q->nv++; c3_nhin(v, o[0], o[1], o[2]); v->u = .05f + .19f * i; v->v = (m & 1 ? .06f : .54f) + .38f * C[j]; v->s = v->t = v->d = 0; v->f = f0; c3_chuanh(n);
        float su = (n[0] * G.cy + n[2] * G.sy) * C3_NANG[0] + n[1] * C3_NANG[1] + (n[2] * G.cy - n[0] * G.sy) * C3_NANG[2], nen = tren ? .30f + .12f * n[1] : j == 6 ? .12f : .26f, nang = tren ? su > 0 ? su * .80f : 0 : j == 6 ? 0 : su > 0 ? su * .34f : 0, vach = i == 1 ? 1 : .76f;        /* mat duoi: nang xuyen qua vai */
        for (int c = 0; c < 3; c++) { float x = (nen + c3_mau_nang[c] * nang) * M[2 - c] * vach * 13500; v->a[c] = v->n[c] = x > 16400 ? 16400 : x; } } }
    c3_chieu_luoi(q, g0, C3_MUI * 21, h);
#define C3_O4(a, b, c, d) { c3_tg(q, h, g0, a, b, c, V_DAC, 18, 18, 0, 1); c3_tg(q, h, g0, a, c, d, V_DAC, 18, 18, 0, 1); }
    for (int m = 0; m < C3_MUI; m++) for (int i = 0; i < 2; i++) { int p = m * 21 + i * 7; for (int j = 0; j < 6; j++) if (j != 3) C3_O4(p + j, p + j + 7, p + j + 8, p + j + 1); C3_O4(p + 6, p + 13, p + 7, p); }
#undef C3_O4
}
static void c3_day_du(void) {
    for (int i = 0; i < c3_nds2; i++) { const c3vai *S = &c3_vai[c3_dsv[i]]; if (S->loai < 100 || S->tt != D_DU || S->xa > 70 || S->tex < 0) continue; const c3ddu G = c3_dang_du(S); float ro = (1 - c3_em(40, 70, S->xa)) * G.mo, w = fmaxf(.015f, .92f * S->xa / K.F);        /* mong nhat gan 2 diem anh: khong dut doan */
        for (int b = -1; b < 2; b += 2) { float T[3] = {S->x + b * .34f * G.cy, S->y + .90f, S->z - b * .34f * G.sy}, o[3]; const float *t_ = S->B[b > 0 ? 9 : 6].p; if (t_[1] > 6) { float c_ = cosf(S->mat), s_ = sinf(S->mat); T[0] = S->x + (t_[0] * c_ + t_[2] * s_) * .0405f; T[1] = S->y + (t_[1] + .9f) * .0405f; T[2] = S->z + (t_[2] * c_ - t_[0] * s_) * .0405f; } /* nguoi 3D: day xuat phat tu hai ban tay that */ for (int k = 0; k < 4; k++) for (int e = 0; e < 2; e++) { c3_diem_du(S, &G, b * (.92f - k * .263f), e ? .82f : .14f, -.02f, o); c3_dai(T, o, w, w, .5f, .5f, T_KHOI, V_TRON, 1.0f, .97f, .88f, ro * .82f, ro * .70f); } } }
}
static int c3_ssh(const void *a, const void *b) { int i = *(const int *)a, j = *(const int *)b; float x = c3_h_[i].d, y = c3_h_[j].d; return x > y ? -1 : x < y ? 1 : i - j; }        /* cung do sau: giu thu tu (qsort moi may moi khac) */
static void c3_hu_sd(void);      /* a8c.c */
static void c3_hieu_ung(void) {
    c3_nh_ = 0; c3_ve_bo(); c3_hu_sd(); c3_day_du(); for (int i = 0; i < c3_nhu; i++) { const c3hu *E = &c3_hu[i]; switch (E->loai) { case 1: c3_hu_tia(E); break; case 2: c3_hu_no(E); break; case 3: c3_hu_loe(E); break; case 4: c3_hu_vung(E); break; case 5: c3_hu_song(E); break; case 6: c3_hu_dan(E); break; case 7: c3_hu_phun(E); break; case 8: c3_hu_chieu(E); break; case 9: c3_hu_khoi(E); break; case 10: c3_dom(E->x, E->y, E->z, E->r, 0, T_SANG, V_CONG, (E->mau >> 16 & 255) / 170.0f, (E->mau >> 8 & 255) / 170.0f, (E->mau & 255) / 170.0f, .8f); break; } }
    if (!c3_nh_) return; static int *th; static int mt; if (mt < c3_nh_) { mt = c3_nh_ + 512; th = (int *)realloc(th, (size_t)mt * 4); } for (int i = 0; i < c3_nh_; i++) th[i] = i; qsort(th, (size_t)c3_nh_, 4, c3_ssh);
    c3kho *q = &c3_kho[0]; c3nhap *n = &c3_nh[0]; q->viec = c3_nv; q->mv += C3_DU; q->mt += C3_DU; for (int i = 0; i < c3_nh_; i++) { c3hat *h = &c3_h_[th[i]]; if (q->nv + 24 > q->mv) break; int g = q->nv; memcpy(q->v + g, h->v, sizeof h->v); q->nv += 4; c3_chieu_luoi(q, g, 4, n); int k = h->kieu & 7; c3_tg(q, n, g, 0, 1, 2, k, h->tex, h->kieu >> 3, 0, 1); c3_tg(q, n, g, 0, 2, 3, k, h->tex, h->kieu >> 3, 0, 1); } q->mv -= C3_DU; q->mt -= C3_DU;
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
/* phong len vung dich (song tuyen) : keo ngang tung hang nguon 1 lan, giu 2 hang gan nhat, roi tron doc 4 diem / lan */
static uint32_t *c3_hang; static int c3_hangn;
static void c3_keo_ngang(const uint32_t *a, uint32_t *o, int w, int fx) {
    int sx = (fx >> 1) - 32768; for (int x = 0; x < w; x++, sx += fx) { int s = sx < 0 ? 0 : sx, i = s >> 16, u = s >> 8 & 255, i1 = i + 1 < K.W ? i + 1 : i; uint16_t g = (uint16_t)u, f = (uint16_t)(256 - u); const c3u8 k = {f, f, f, f, g, g, g, g}; c3u8 r = (c3u8)c3_mo(a[i], a[i1]) * k; o[x] = c3_dong((c3i8)((r + (c3u8)c3_cao4((c3i8)r)) >> 8)); }
}
static void c3_viec_ra(int l, int b) {
    int w = c3_ra.w, h = c3_ra.h, Y0 = b * 24, Y1 = Y0 + 24, co[2] = {-1, -1}, n = (w + 3) & ~3; if (Y1 > h) Y1 = h; int fx = (int)(((int64_t)K.W << 16) / w), fy = (int)(((int64_t)K.H << 16) / h); uint32_t *g[2] = {c3_hang + (size_t)l * 2 * n, c3_hang + (size_t)(l * 2 + 1) * n}; const c3u8 m = (c3u8)c3_deu(255);
    for (int y = Y0; y < Y1; y++) {
        int sy = y * fy + (fy >> 1) - 32768; if (sy < 0) sy = 0; int j = sy >> 16, wy = sy >> 8 & 255, j1 = j + 1 < K.H ? j + 1 : j; uint32_t *o = c3_ra.px + (size_t)(c3_ra.y0 + y) * c3_ra.stride + c3_ra.x0;
        if (co[j & 1] != j) { c3_keo_ngang(c3_px2 + (size_t)j * K.W, g[j & 1], w, fx); co[j & 1] = j; } if (co[j1 & 1] != j1) { c3_keo_ngang(c3_px2 + (size_t)j1 * K.W, g[j1 & 1], w, fx); co[j1 & 1] = j1; }
        const uint32_t *p = g[j & 1], *q = g[j1 & 1]; const c3u8 WY = (c3u8)c3_deu(wy), IY = (c3u8)c3_deu(256 - wy), dac = {0, 0xFF00, 0, 0xFF00, 0, 0xFF00, 0, 0xFF00};
        for (int x = 0; x < w; x += 4) { c3u8 A, B, r; memcpy(&A, p + x, 16); memcpy(&B, q + x, 16); r = (((A & m) * IY + (B & m) * WY) >> 8) | (((A >> 8) * IY + (B >> 8) * WY) & ~m) | dac; memcpy(o + x, &r, x + 4 <= w ? 16 : (size_t)(w - x) * 4); }
    }
}
static void c3_bong_nguoi(void);      /* a8b.c: bong do cua nguoi o gan, chieu len canh da ve */
static void c3_hau(uint32_t *dich, int stride, int x0, int y0, int w, int h) {
    c3_lam_lut(); size_t n = (size_t)K.W * K.H; if (n > c3_px2n) { free(c3_px2); c3_px2 = (uint32_t *)malloc(n * 4 + 64); c3_px2n = n; } c3_bong_nguoi(); c3_chay(c3_viec_hau, (K.H + 17) / 18); if (!dich) return; c3_ra.px = dich; c3_ra.stride = stride; c3_ra.x0 = x0; c3_ra.y0 = y0; c3_ra.w = w; c3_ra.h = h; { int n = ((w + 3) & ~3) * 2 * C3_NL; if (n > c3_hangn) { free(c3_hang); c3_hang = (uint32_t *)c3_cap16((size_t)n * 4); c3_hangn = n; } } c3_chay(c3_viec_ra, (h + 23) / 24);
}
/* ================================================================== nguoi choi: hinh 2D cua game dung trong canh, ve o do net man that (sau khi canh da phong len), so do sau voi canh
 * Moi nguoi moi khung:
 *   1) c3_lop_nguoi: dat tung manh (canh xa, canh gan, quan, ao, dau) thanh lop: phep dat + cach uon (thi sai theo do day, chan buoc, toc tre, canh hai tam co phoi canh)
 *   2) c3_viec_nhuom: nhuom sang toi vao ban sao cua manh, o dung do net hinh goc: phia nang am sang, phia khuat nguoi toi, ranh sang toi di theo soi toc / nep ao, dau do bong len than,
 *      vien den phia nang doi thanh mau sang cua chinh manh do (khong ve vien trang quanh nguoi, khong dom bong)
 *   3) c3_viec_nguoi: dan len man theo o 8 x 8 diem; goc o tinh dung phep uon, trong o noi tuyen tinh -> vong trong van la lay mau noi tuyen thuong
 * Thu tu: canh -> quan -> ao -> dau (nhu trong game: nguoi luon nam truoc canh cua minh). Hieu ung (dan, no, khoi) o gan hon nguoi thi cong tro lai. */
/* ---- 2 diem 1 lan */
C3_INL c3u8 c3_tai2(const uint32_t *p) {        /* 2 diem lien nhau -> 8 lan 16 bit */
#if defined(__SSE2__)
    return (c3u8)_mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(const void *)p), _mm_setzero_si128());
#elif defined(__ARM_NEON)
    return (c3u8)vmovl_u8(vld1_u8((const uint8_t *)(const void *)p));
#else
    return (c3u8)c3_mo(p[0], p[1]);
#endif
}
C3_INL void c3_cat2(uint32_t *o, c3i8 v) {        /* 8 lan -> 2 diem dac, kep 0..255 */
#if defined(__SSE2__)
    _mm_storel_epi64((__m128i *)(void *)o, _mm_or_si128(_mm_packus_epi16((__m128i)v, (__m128i)v), _mm_set1_epi32((int)0xFF000000u)));
#elif defined(__ARM_NEON)
    vst1_u8((uint8_t *)(void *)o, vorr_u8(vqmovun_s16((int16x8_t)v), vreinterpret_u8_u32(vdup_n_u32(0xFF000000u))));
#else
    o[0] = c3_dong(v) | 0xFF000000u; o[1] = c3_dong(c3_cao4(v)) | 0xFF000000u;
#endif
}
C3_INL c3u8 c3_gop2(c3u8 a, c3u8 b) {        /* (nua thap + nua cao) cua a va cua b -> 2 diem */
#if defined(__SSE2__)
    return (c3u8)_mm_unpacklo_epi64((__m128i)a, (__m128i)b) + (c3u8)_mm_unpackhi_epi64((__m128i)a, (__m128i)b);
#elif defined(__ARM_NEON)
    uint16x8_t x = (uint16x8_t)a, y = (uint16x8_t)b; return (c3u8)vcombine_u16(vadd_u16(vget_low_u16(x), vget_high_u16(x)), vadd_u16(vget_low_u16(y), vget_high_u16(y)));
#else
    c3u8 r = {(uint16_t)(a[0] + a[4]), (uint16_t)(a[1] + a[5]), (uint16_t)(a[2] + a[6]), (uint16_t)(a[3] + a[7]), (uint16_t)(b[0] + b[4]), (uint16_t)(b[1] + b[5]), (uint16_t)(b[2] + b[6]), (uint16_t)(b[3] + b[7])}; return r;
#endif
}
C3_INL c3u8 c3_trong2(c3u8 r) {        /* do trong cua 2 diem trai ra 4 lan */
#if defined(__SSE2__)
    return (c3u8)_mm_shufflehi_epi16(_mm_shufflelo_epi16((__m128i)r, 0xFF), 0xFF);
#elif defined(__ARM_NEON)
    uint16x8_t x = (uint16x8_t)r; return (c3u8)vcombine_u16(vdup_lane_u16(vget_low_u16(x), 3), vdup_lane_u16(vget_high_u16(x), 3));
#else
    c3u8 o = {r[3], r[3], r[3], r[3], r[7], r[7], r[7], r[7]}; return o;
#endif
}
C3_INL c3u8 c3_ghep2(c3u8 a, c3u8 b) {        /* nua thap cua a va cua b */
#if defined(__SSE2__)
    return (c3u8)_mm_unpacklo_epi64((__m128i)a, (__m128i)b);
#elif defined(__ARM_NEON)
    return (c3u8)vcombine_u16(vget_low_u16((uint16x8_t)a), vget_low_u16((uint16x8_t)b));
#else
    c3u8 r = {a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3]}; return r;
#endif
}
/* trai lan thu i (0 2 4 6) ra ca 8 lan */
#if defined(__SSE2__)
#define c3_trai(w, i) ((c3u8)((i) < 4 ? _mm_unpacklo_epi64(_mm_shufflelo_epi16((__m128i)(w), ((i) & 3) * 0x55), _mm_shufflelo_epi16((__m128i)(w), ((i) & 3) * 0x55)) : _mm_unpackhi_epi64(_mm_shufflehi_epi16((__m128i)(w), ((i) & 3) * 0x55), _mm_shufflehi_epi16((__m128i)(w), ((i) & 3) * 0x55))))
C3_INL c3i8 c3_kep256(c3i8 v) { return (c3i8)_mm_max_epi16(_mm_min_epi16((__m128i)v, _mm_set1_epi16(256)), _mm_setzero_si128()); }
#elif defined(__ARM_NEON)
#define c3_trai(w, i) ((c3u8)vdupq_lane_u16((i) < 4 ? vget_low_u16((uint16x8_t)(w)) : vget_high_u16((uint16x8_t)(w)), (i) & 3))
C3_INL c3i8 c3_kep256(c3i8 v) { return (c3i8)vmaxq_s16(vminq_s16((int16x8_t)v, vdupq_n_s16(256)), vdupq_n_s16(0)); }
#else
#define c3_trai(w, i) ((c3u8)c3_deu((w)[i]))
C3_INL c3i8 c3_kep256(c3i8 v) { for (int i = 0; i < 8; i++) v[i] = v[i] < 0 ? 0 : v[i] > 256 ? 256 : v[i]; return v; }
#endif
C3_INL int c3_bit4(c3i4 m) {        /* 4 lan -1 / 0 -> 4 bit */
#if defined(__SSE2__)
    return _mm_movemask_ps((__m128)m);
#elif defined(__ARM_NEON)
    static const uint16_t bit[4] = {1, 2, 4, 8}; uint16x4_t s = vand_u16(vmovn_u32((uint32x4_t)m), vld1_u16(bit)); s = vpadd_u16(s, s); s = vpadd_u16(s, s); return vget_lane_u16(s, 0);
#else
    return (m[0] & 1) | (m[1] & 2) | (m[2] & 4) | (m[3] & 8);
#endif
}
typedef struct { float a, b, c, d, e, f; } c3af;                      /* (x phai, y len) logic -> x' = ax + by + e, y' = cx + dy + f */
static c3af c3_af(c3af p, c3af q) { c3af r = {p.a * q.a + p.b * q.c, p.a * q.b + p.b * q.d, p.c * q.a + p.d * q.c, p.c * q.b + p.d * q.d, p.a * q.e + p.b * q.f + p.e, p.c * q.e + p.d * q.f + p.f}; return r; }
static c3af c3_af_xoay(float g, float x, float y) { float c = cosf(g), s = sinf(g); c3af r = {c, s, -s, c, x - c * x - s * y, y + s * x - c * y}; return r; }       /* duong = nga sang phai */
#define C3_NNG 24                    /* nguoi ve cung luc */
#define C3_NLOP (C3_NNG * 12)
enum { U_PHANG, U_DAU, U_CHAN, U_CANH, U_TAY, U_NAM };
/* nguoi dang ve trong khung nay */
typedef struct {
    float X0, Y0, s, vx, vy, D, lat, n, sx, sy, sz, loang[8][9]; int co_loang, nd0, nd1;        /* X0 Y0 = chan tren man, s = diem / logic ; (vx vy) = tam nhin so voi chan (logic, x theo chieu hinh) ; D = xa (logic) ; sx sy sz = huong nang: phai, len, ve phia may */
} c3ngv;
static c3ngv c3_nv_[C3_NNG]; static int c3_nnv;
typedef struct {
    const uint32_t *m; const uint8_t *co, *om; int w, h, kieu, x0, y0, x1, y1, net, al, nhuom; float ia, ib, ic, ie, c0, d0, ku, u0, v0, tx, ty, p[16], sg; const c3hinh *H; const c3ngv *V;        /* man -> logic (x = ia X + ib Y + c0, y = ic X + ie Y + d0) -> uon -> diem anh u = x ku + u0, v = v0 - y ku */
    float ua, ub, Y0, s, vz, sau, nuoc, sg2, sx0, sy0, sx1, sy1, sg_[8], song[26]; c3u8 M, N;        /* (sx0 ..) = khung sung cua chinh nguoi nay tren man, sg_ = truc sung: canh khong de len sung ; song = do gon doc cua canh theo khoang cach toi ban le, moi o 6 logic */        /* U_CANH: do sang doi dan tu ban le (sg) ra mep (sg + sg2) */
} c3lop;
static c3lop c3_lp[C3_NLOP]; static int c3_nlp;
/* viec nhuom sang toi 1 manh */
typedef struct { const c3hinh *H, *cheH; int l, vien; size_t ra; float cx, cy, lat, chem; } c3nhu1;        /* vien: do manh cua vien sang phia nang (256 = dau ; ao, quan net den day thi it hon) */
static c3nhu1 c3_nm[C3_NNG * 8]; static int c3_nnm; static size_t c3_knd;

/* ------------------------------------------------------------------ dat lop */
static c3lop *c3_them_lop(const c3hinh *H, c3af t, float lat, const c3lop *mau, float noi) {        /* noi = phan noi them khung bao vi uon (logic) */
    if (!H->nm || c3_nlp >= C3_NLOP) return 0; c3lop *L = &c3_lp[c3_nlp]; *L = *mau; float X0 = L->V->X0, Y0 = L->V->Y0, s = L->V->s; t.a *= lat; t.c *= lat;
    float det = t.a * t.d - t.b * t.c; if (fabsf(det) < 1e-4f || s < .02f) return 0; float pt = sqrtf(fabsf(det)) * s / H->k; int l = 0; while (l < H->nm - 1 && pt < .62f) { pt *= 2; l++; }       /* pt = diem man / diem anh cua muc l */
    float kl = H->k / (1 << l), w = (float)H->w[0] / H->k, h = (float)H->h[0] / H->k, x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (int i = 0; i < 4; i++) { float x = H->ox + (i & 1 ? w + noi : -noi), y = -(H->oy + (i & 2 ? h + noi : -noi)), X = X0 + s * (t.a * x + t.b * y + t.e), Y = Y0 - s * (t.c * x + t.d * y + t.f); if (X < x0) x0 = X; if (X > x1) x1 = X; if (Y < y0) y0 = Y; if (Y > y1) y1 = Y; }
    if (x1 < 0 || y1 < 0 || x0 >= c3_ra.w || y0 >= c3_ra.h) return 0; L->x0 = x0 < 0 ? 0 : (int)x0; L->y0 = y0 < 0 ? 0 : (int)y0; L->x1 = x1 + 1 > c3_ra.w ? c3_ra.w : (int)x1 + 1; L->y1 = y1 + 1 > c3_ra.h ? c3_ra.h : (int)y1 + 1; if (L->x0 >= L->x1 || L->y0 >= L->y1) return 0;
    float id = 1 / det, is = 1 / s, ia = t.d * id, ib = -t.b * id, ic = -t.c * id, ie = t.a * id; L->ia = ia * is; L->ib = -ib * is; L->c0 = ia * (-X0 * is - t.e) + ib * (Y0 * is - t.f); L->ic = ic * is; L->ie = -ie * is; L->d0 = ic * (-X0 * is - t.e) + ie * (Y0 * is - t.f);
    L->H = H; L->ku = kl; L->u0 = -H->ox * kl + H->o[l]; L->v0 = -H->oy * kl + H->o[l]; L->m = H->m[l]; L->co = H->co[l]; L->w = H->w[l]; L->h = H->h[l]; L->ua = -1e9f; L->ub = 1e9f; L->nhuom = -1; float n = pt * 1.15f; n = n < 1 ? 1 : n > 4 ? 4 : n; L->net = (int)(n * 16); L->Y0 = Y0; L->s = s; c3_nlp++; return L;
}
/* xin nhuom sang toi cho lop L: ban sao rieng o kho chung ; cheH = manh nam tren do bong xuong manh nay (dau -> ao, ao -> quan), lech (cx, cy) logic, chem = nho ra truoc bao nhieu */
static void c3_xin_nhuom(c3lop *L, float lat, const c3hinh *cheH, float cx, float cy, float chem) {
    if (!L || !L->H->g || c3_nnm >= C3_NNG * 8) return; int l = 0; while (l < L->H->nm && L->H->m[l] != L->m) l++; c3nhu1 *n = &c3_nm[c3_nnm]; n->H = L->H; n->cheH = cheH; n->l = l; n->ra = c3_knd; n->cx = cx; n->cy = cy; n->lat = lat; n->chem = chem; n->vien = cheH ? 110 : 256; c3_knd += (size_t)L->w * L->h; L->nhuom = c3_nnm++;
}
/* ------------------------------------------------------------------ nhuom sang toi */
#define C3_TAI8(v, p) memcpy(&(v), (p), 8)
static uint64_t c3_goi4(float b, float g, float r, float a) { uint16_t q[4] = {(uint16_t)(b < 0 ? 0 : b), (uint16_t)(g < 0 ? 0 : g), (uint16_t)(r < 0 ? 0 : r), (uint16_t)a}; uint64_t v; memcpy(&v, q, 8); return v; }
typedef struct { uint64_t nang[512], tren[64], am, them; int8_t nl[4096]; uint8_t vien[4096]; } c3den;
/* bang sang toi cua 1 nguoi: nang[] = phan nang theo goc chieu (ranh gon, khong chuyen mau tron nhu nhua), tren[] = anh sang troi tren / dat duoi theo huong len xuong */
static void c3_lam_den(c3den *D, const c3ngv *V, float lat) {
    float sx = V->sx * lat, sy = V->sy, sz = V->sz, n = V->n; /* nang chieu thang mat thi khoi bep: den chinh luon chech it nhat ~35 do sang ben dang co nang */ { float a = sx + .46f * sx / (fabsf(sx) + .12f), b = sz > .42f ? .42f + (sz - .42f) * .3f : sz, l = 1 / sqrtf(a * a + sy * sy * .72f + b * b); sx = a * l; sy *= .85f * l; sz = b * l; } float l2 = sqrtf(sx * sx + sy * sy) + .001f, vx = sx / l2, vy = sy / l2, nguoc = sz < 0 ? -sz : 0;
    for (int j = 0; j < 64; j++) for (int i = 0; i < 64; i++) { float nx = ((i ^ 32) - 32) * (4 / 127.0f), ny = ((j ^ 32) - 32) * (4 / 127.0f), q = nx * nx + ny * ny, z = q < 1 ? sqrtf(1 - q) : 0, v = nx * sx + ny * sy + z * sz, e = q > .06f ? (nx * vx + ny * vy) / sqrtf(q) : 0; int id = j << 6 | i; D->nl[id] = (int8_t)(v * 127 > 127 ? 127 : v * 127 < -127 ? -127 : v * 127); e = (e - .30f) * 1.55f * (q < .5f ? q * 2 : 1); e = e < 0 ? 0 : e > 1 ? 1 : e; D->vien[id] = (uint8_t)(e * (.30f + .70f * n) * (190 + 60 * nguoc)); }
    D->am = c3_goi4(150 + 40 * nguoc, 164 + 60 * nguoc, 172 + 76 * nguoc, 128); D->them = c3_goi4(10 + 62 * nguoc, 17 + 92 * nguoc, 24 + 118 * nguoc, 0);
    /* trong bong ram van con anh sang tan cung phia (yeu hon) nen khoi khong bep mat */ float ma = .34f + .66f * n; for (int i = 0; i < 512; i++) { float v = (i - 256) / 127.0f, e = c3_em(.17f, .30f, v) * (.84f + .16f * c3_em(.3f, 1, v)) * ma; D->nang[i] = c3_goi4(28 * e, 38 * e, 46 * e, 0); }
    for (int j = 0; j < 64; j++) { float ny = ((j ^ 32) - 32) * (4 / 127.0f), t = ny * .5f + .5f; t = t < 0 ? 0 : t > 1 ? 1 : t; D->tren[j] = c3_goi4(91 + 30 * t, 89 + 28 * t, 101 + 24 * t, 128); }        /* phia khuat nga tim: da khong bi xam, ao trang khong bi ban */
}
static void c3_nhuom(const c3nhu1 *J, const c3den *D, const c3ngv *V, uint32_t *o) {
    const c3hinh *H = J->H; int l = J->l, W = H->w[l], G = H->h[l], W0 = H->w[0], G0 = H->h[0], b = 1 << l, lech = (2 << l) - 2 - (b >> 1), k = (int)H->k; const uint32_t *m = H->m[l], *g = H->g; const c3hinh *C = J->cheH; float ik = 1 / H->k; int e1 = (int)(48 * 1.25f), rv = (int)(2.2f * k * 256) >> l; c3u8 am = {0}, them = {0}; C3_TAI8(am, &D->am); C3_TAI8(them, &D->them); if (e1 < (48 << l) / k) e1 = (48 << l) / k;
    /* bong cua manh tren: truot theo tia nang (nang tu tren cao nen luon co phan do xuong duoi) */ float bx = J->cx + V->sx * J->lat * J->chem * .8f, by = J->cy - (.45f + .75f * V->sy) * J->chem;
    for (int y = 0; y < G; y++) {
        int y0 = (y << l) - lech; y0 = y0 < 0 ? 0 : y0 > G0 - 1 ? G0 - 1 : y0; const uint32_t *p = m + (size_t)y * W, *q = g + (size_t)y0 * W0; uint32_t *r = o + (size_t)y * W;
        for (int x = 0; x < W; x++) {
            uint32_t c = p[x]; if (c >> 24 < 3) { r[x] = c >> 24 ? c : 0; continue; } int x0 = (x << l) - lech; x0 = x0 < 0 ? 0 : x0 > W0 - 1 ? W0 - 1 : x0; uint32_t d = q[x0]; int id = (int)(d >> 2 & 63) | (int)(d >> 10 & 63) << 6, i = 256 + D->nl[id] + ((int8_t)(d >> 16) * 40 >> 6); i = i < 0 ? 0 : i > 511 ? 511 : i;
            c3u8 S = {0}, T = {0}, F; C3_TAI8(S, &D->nang[i]); C3_TAI8(T, &D->tren[id >> 6]); int bo = 0;
            if (C) { float v = c3_luoi1(C->phu, C, H->ox + (x0 + .5f) * ik + bx, H->oy + (y0 + .5f) * ik + by); bo = (int)((v - 70) * 1.9f); bo = bo < 0 ? 0 : bo > 256 ? 256 : bo; S = (S * (c3u8)c3_deu(256 - bo)) >> 8; const c3u8 bong = {42, 42, 34, 0, 0, 0, 0, 0}; T -= (T * (((c3u8)c3_deu(bo) * bong) >> 8)) >> 8; }
            F = S + T; c3u8 z = ((c3u8)c3_mo(c, 0) * F) >> 7; int e = (int)(d >> 24);
            if (e < e1 && D->vien[id]) {        /* vien phia nang: thay net den bang mau ben trong, sang va am ; mong dan vao trong */
                int w = (D->vien[id] * (e1 - e) / e1 * (256 - (bo * 200 >> 8)) >> 8) * J->vien >> 8, nx = (int8_t)d, ny = (int8_t)(d >> 8), X = x - (nx * rv >> 15), Y = y + (ny * rv >> 15); if (w > 6 && X >= 0 && Y >= 0 && X < W && Y < G) { uint32_t t = m[(size_t)Y * W + X]; if (t >> 24 > 200) { c3u8 v = ((c3u8)c3_kep((c3i8)((((c3u8)c3_mo(t, 0) * am) >> 7) + them)) * (c3u8)c3_deu(c >> 24)) >> 8; c3i8 h = (c3i8)v - (c3i8)z; const c3i8 giu = {-1, -1, -1, 0, 0, 0, 0, 0}; z = (c3u8)((c3i8)z + (((h & giu) * c3_deu(w >> 1)) >> 7)); } }
            }
            r[x] = c3_dong((c3i8)z);
        }
    }
}
static void c3_viec_nhuom(int l, int i) {
    (void)l; const c3ngv *V = &c3_nv_[i]; if (V->nd0 >= V->nd1) return; c3den D; float lat = 0; for (int j = V->nd0; j < V->nd1; j++) { const c3nhu1 *J = &c3_nm[j]; if (J->lat != lat) { lat = J->lat; c3_lam_den(&D, V, lat); } c3_nhuom(J, &D, V, c3_kn + J->ra); }
}
/* ------------------------------------------------------------------ dat nguoi */
/* bong mo sat dat duoi chan: nguoi dung chac tren dat, khong lo lung */
static void c3_lam_bmo(void) { if (c3_bmo.nm) return; const int w = 96, h = 32; uint32_t *t = (uint32_t *)calloc((size_t)w * h, 4); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float a = (x + .5f) / w * 2 - 1, b = (y + .5f) / h * 2 - 1, r = 1 - sqrtf(a * a + b * b); if (r > 0) t[y * w + x] = (uint32_t)(150 * c3_em(0, .75f, r)) << 24 | 0x100C08; } c3_hinh_dat(&c3_bmo, t, w, w, h, w * .5f, h * .5f, 3); free(t); }
static float c3_nang_diem(float x, float y, float z) {                /* 0 = trong bong, 1 = ngoai nang */
    if (K.coBong) { c3v b; c3_toaBong(&b, x, y, z); if (b.s > 3 && b.t > 3 && b.s < C3_BN - 4 && b.t < C3_BN - 4) return c3_bongdo((int32_t)(b.s * 65536.0f) - 32768, (int32_t)(b.t * 65536.0f) - 32768, (int)(b.d + 150)) / 128.0f; }
    int X = (int)(x * (1024 / C3_S)), Y = (int)(z * (1024 / C3_S)); if (X < 0 || Y < 0 || X > 1023 || Y > 1023 || !c3_bong) return 1; return c3_bong[Y * 1024 + X] / 255.0f;
}
/* chi bong cua cay, nha, da (ban do tinh): nguoi khong tu do bong len canh minh */
static float c3_nang_tinh(float x, float y, float z) { c3v b; c3_toaBong(&b, x, y, z); int X = (int)b.s, Y = (int)b.t, d = (int)(b.d + 60); if (X < 3 || Y < 3 || X > C3_BN - 5 || Y > C3_BN - 5) return 1; const uint16_t *p = K.bdT + (size_t)Y * C3_BN + X; float a = b.s - X, c = b.t - Y; return ((d >= p[0]) * (1 - a) + (d >= p[1]) * a) * (1 - c) + ((d >= p[C3_BN]) * (1 - a) + (d >= p[C3_BN + 1]) * a) * c; }
/* canh: phan giua (trang, vong sang sau dau) la tam xoay it ; hai canh la hai tam gan o ban le cach truc A->khop, xoay quanh truc dung cua ban le (vay, xoe ra sau), co phoi canh: tam gan to hon tam xa.
 * Toa do tinh theo chieu hinh goc (x lat theo mat): nguoi luon "quay sang phai" mot goc lech. Diem cach ban le r: ngang = xh + r dx, ve phia may = zh + r dz. */
static void c3_tam_canh(const c3av *A, const c3quay *Q, const c3lop *C, float lat, float k, float b, float dx, float dz, float xh, float zh, float rc, float r0, float r1, float vay, float pha, float sg0, float sg1) {
    const c3hinh *H = &A->c; const c3ngv *V = C->V; if (fabsf(dx) < .10f || c3_nlp >= C3_NLOP) return; c3lop *L = &c3_lp[c3_nlp]; *L = *C; if (fabsf(dx) < .36f) { L->al = (int)(L->al * c3_em(.10f, .36f, fabsf(dx))); if (L->al < 5) return; }        /* gan nhu nhin nghieng canh: mo di, khong thanh cay que */  float s = V->s, D = V->D, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, ng = Q->cn * lat, day = 14 * (1 - k), yd = (-H->oy - H->h[0] / H->k) * k + day - vay * 1.6f, yt = -H->oy * k + day + vay * 1.6f, sx_ = sinf(Q->xoay * lat), cx_ = cosf(Q->xoay * lat), tam = Q->tamx;        /* lan, nga: ca canh xoay cung nguoi quanh (0, tam) */
    for (int i = 0; i < 6; i++) { float r = r0 + (r1 - r0) * .5f * (i >> 1), y = i & 1 ? yd : yt, q = 1 - (zh + r * dz) / D; if (q < .25f) q = .25f; float A_ = V->vx + (xh + r * dx - V->vx) / q, B_ = Q->nhun + V->vy + (y - V->vy) / q - tam, X = V->X0 + lat * s * (cx_ * A_ + sx_ * B_), Y = V->Y0 - s * (tam + Q->nhoc - sx_ * A_ + cx_ * B_); if (X < x0) x0 = X; if (X > x1) x1 = X; if (Y < y0) y0 = Y; if (Y > y1) y1 = Y; } { float noi = s * (fabsf(ng) * 60 + 2); x0 -= noi; x1 += noi; y0 -= noi; y1 += noi; } if (x1 < 0 || y1 < 0 || x0 >= c3_ra.w || y0 >= c3_ra.h) return; L->x0 = x0 < 0 ? 0 : (int)x0; L->y0 = y0 < 0 ? 0 : (int)y0; L->x1 = x1 + 1 > c3_ra.w ? c3_ra.w : (int)x1 + 1; L->y1 = y1 + 1 > c3_ra.h ? c3_ra.h : (int)y1 + 1; if (L->x0 >= L->x1 || L->y0 >= L->y1) return;
    float pt = s * k * sqrtf(fabsf(dx)) / H->k; int l = 0; while (l < H->nm - 1 && pt < .60f) { pt *= 2; l++; } float kl = H->k / (1 << l), n = pt * 1.15f; n = n < 1 ? 1 : n > 4 ? 4 : n; L->net = (int)(n * 16); L->H = H; L->ku = kl; L->u0 = -H->ox * kl + H->o[l]; L->v0 = -H->oy * kl + H->o[l]; L->m = H->m[l]; L->co = H->co[l]; L->w = H->w[l]; L->h = H->h[l]; L->nhuom = -1; L->Y0 = V->Y0; L->s = s; L->kieu = U_CANH;
    { float a = (b * (rc + r0)) / k * kl + L->u0, c = (b * (rc + r1)) / k * kl + L->u0; L->ua = a < c ? a : c; L->ub = a < c ? c : a; } float *q = L->p; q[0] = b / k; q[1] = dx; q[2] = dz / D; q[3] = xh; q[4] = zh / D; q[5] = rc; q[6] = ng; q[7] = Q->nhun; q[8] = vay; q[9] = pha; q[10] = day; q[11] = 1 / k; q[12] = sx_; q[13] = cx_; q[14] = tam + Q->nhoc; q[15] = tam; L->sg = 128 * sg0; L->sg2 = 128 * (sg1 - sg0); if (vay > 0) for (int i = 0; i < 26; i++) { float t = i * .1f; L->song[i] = vay * sinf(pha - 1.2f * t) * t * (t > 1.5f ? 1.5f : t); } c3_nlp++;
}
/* goc hai canh luc nay, nhin tu phia lam nguoi lech le (may nhin hoac mat troi) */
typedef struct { float k, le3, phc, xc, zc, al, rc, rmax, vay, pha; int giua; } c3gcanh;
static c3gcanh c3_goc_canh(const c3av *A, const c3vai *S, const c3quay *Q, float le, int truoc) {
    const c3hinh *H = &A->c; c3gcanh G; float chay = c3_em(.6f, 3.5f, S->v), w = S->tt == D_DU || S->tt == D_ROI ? 7.0f : 3.6f + 4.2f * chay, p = K.t * w + S->lx * .3f, nhip = sinf(p + .45f * sinf(p)); G.k = c3_co_canh(A); G.giua = A->khop > 3.5f; G.rc = A->khop * G.k; G.le3 = le * .34f; G.phc = 1 - c3_em(.72f, 1, sinf(le)); G.xc = -4.2f * sinf(le); G.zc = -4.2f * (truoc ? 1 : -1) * G.phc;
    G.al = .40f + .46f * c3_em(.25f, 1, sinf(le)) + .14f * chay + (.20f + .10f * chay) * nhip; G.al += (1.12f - G.al) * Q->cup;        /* cup lai luc lan, nga */ G.rmax = (-H->ox > H->ox + H->w[0] / H->k ? -H->ox : H->ox + H->w[0] / H->k) * G.k; G.vay = (2.6f + 2.4f * chay) * G.k; G.pha = p - .55f; return G;
}
static inline float c3_xoe(const c3gcanh *G, int b, float le) { float be = G->al + b * le; return G->giua && be > 1.18f ? 1.18f : be; }
static void c3_lop_canh(const c3av *A, const c3vai *S, const c3quay *Q, const c3lop *C, float lat) {
    const c3ngv *V = C->V; const float le = Q->lech, truoc = Q->truoc ? 1 : -1, sg0 = .88f + .12f * V->n; const c3gcanh G = c3_goc_canh(A, S, Q, le, Q->truoc); const float k = G.k, le3 = G.le3, phc = G.phc, xc = G.xc, zc = G.zc, rc = G.rc, rmax = G.rmax; const float vien = C->al < 250 ? 0 : .06f; const int giua = G.giua, gan = truoc > 0 ? -1 : 1;        /* canh gan may hon (ve sau): mat truoc quay phai thi canh trai gan hon */
    if (A->khop > 900) { c3_tam_canh(A, Q, C, lat, k, 1, cosf(le3), 0, xc, zc, 0, -rmax, rmax, 0, 0, sg0, sg0); return; }        /* loc xoay, hao quang om than: 1 tam */
    for (int lap = 0; lap < 3; lap++) {
        if (lap == 1) { if (giua) c3_tam_canh(A, Q, C, lat, k, 1, cosf(le3), -truoc * sinf(le3) * phc, xc, zc, 0, -rc - vien, rc + vien, 0, 0, sg0, sg0); continue; }
        int b = lap ? gan : -gan; float be = c3_xoe(&G, b, le), dx = b * cosf(be), dz = -truoc * sinf(be) * phc, hx = dx > 0 ? -dz : dz, nl = hx * V->sx * lat + fabsf(dx) * V->sz * .9f + .30f * V->sy, sg = nl > 0 ? .74f + .50f * nl * V->n : .74f - .24f * nl * V->n;        /* canh huong nang sang, canh khuat toi, nang xuyen tu sau qua mang canh thi hung len */
        c3_tam_canh(A, Q, C, lat, k, (float)b, dx, dz, xc + b * rc * cosf(le3), zc - truoc * rc * sinf(b * le3) * phc, rc, 0, rmax - rc, G.vay, G.pha, sg0 * .92f, sg > 1.20f ? 1.20f : sg);
    }
}
/* phep dat quan, ao, dau (logic, chan = goc). gq ga gd = goc nghieng quan, ao, dau ; chan dung tren dat: keo gian giua ban chan va hong, than thi nhun ; dau: goc o co (tam co theo than), tu xoay rieng */
#define C3_HONG 8.0f
static void c3_dat_than(const c3quay *Q, c3af g0, float le, float gq, float ga, float gd, c3af *quan, c3af *ao, c3af *dau) {
    float hep = 1 - .13f * c3_em(.45f, 1, le), no = 1 / sqrtf(Q->bep > .5f ? Q->bep : .5f), dai = (C3_HONG + Q->nhun - Q->nhac) / C3_HONG; if (dai < .5f) dai = .5f;
    c3af q = {hep * (.5f + .5f * no), 0, 0, dai, 0, Q->nhac}, a = {hep * no, 0, 0, Q->bep, 0, Q->nhun + C3_HONG * (1 - Q->bep) + Q->tho * .4f}, ve = {1 + (no - 1) * .6f, 0, 0, 1 + (Q->bep - 1) * .5f, 0, -17}; *quan = c3_af(c3_af(g0, c3_af_xoay(gq, 0, C3_HONG)), q); *ao = c3_af(c3_af(g0, c3_af_xoay(ga, 0, C3_HONG)), a); ao->e += Q->lao; quan->b += Q->lao * (1 / C3_HONG);        /* lao toi: hong theo than, ban chan o lai */
    c3af d = c3_af_xoay(gd + Q->xoay, 0, 0); d.e += ao->b * 17 + ao->e + Q->dx; d.f += ao->d * 17 + ao->f + Q->dy + Q->tho * .5f; *dau = c3_af(d, ve);
}
/* nguoi nam: chet thi nam yen ; guc thi truon theo nhip (ruon dai ra, thu lai), khong bo thi phap phong theo hoi tho */
static c3af c3_dat_nam(const c3quay *Q) { c3af t = {1, 0, 0, 1, 0, Q->nhun}; if (Q->nam == 2) { float s = sinf(2 * C3_PI * Q->nhip), b = Q->bo, h = Q->tho * (1 - .7f * b); t.a = 1 + .055f * s * b; t.d = 1 - .045f * s * b + .030f * h; t.b = -.05f * sinf(2 * C3_PI * Q->nhip + .9f) * b; t.f += .55f * fabsf(s) * b; } return t; }
/* quan, ao, dau cua 1 nguoi nhin tu phia truoc / sau, mat huong phai / trai */
static void c3_lop_than(const c3av *A, const c3vai *S, const c3quay *Q, const c3lop *L0, c3af g0, int truoc, int phai, float xa, float lo) {        /* lo: 1 = binh thuong, 0 = giua luc doi ben: hai ben dau can nhau */
    float lat = phai ? 1 : -1, lech = c3_lech(Q, truoc, phai), le = sinf(lech); c3af quan, ao, dau; c3_dat_than(Q, g0, le, Q->quan, Q->ao, Q->dau, &quan, &ao, &dau);
    /* quay nguoi: hinh bao giu nguyen, net ben trong (mat, toc, co ao) truot theo do day khoi -> thay xoay that chu khong lat to giay. Hinh goc ve nghieng san ~25 do */ float xg = truoc ? .72f * (le - .40f) : -.62f * le, tren = atan2f(K.C[1] - S->y - 1.0f, xa), yg = .62f * sinf((tren > .6f ? .6f : tren < -.5f ? -.5f : tren) + (truoc ? -.5f : .5f) * S->doc * S->wngam), hv = truoc ? 1 : -1; if (xg > .37f) xg = .37f; if (xg < -.37f) xg = -.37f; if (yg > .30f) yg = .30f; if (yg < -.30f) yg = -.30f;
    const c3hinh *HD = &A->h[truoc ? H_DAU : H_SAU], *HA = &A->h[c3_h_ao(S) + (truoc ? 0 : H_LUNG0 - H_AO0)], *HQ = &A->h[c3_h_quan(S, le)];
    c3lop *q = c3_them_lop(HQ, quan, lat, L0, 2.5f); if (q) { q->tx = xg * .7f + Q->hong * hv; q->kieu = U_CHAN; float *p = q->p; p[0] = -1.6f; p[1] = C3_HONG; p[2] = Q->cx[0]; p[3] = Q->cy[0]; p[4] = Q->cx[1]; p[5] = Q->cy[1]; } c3_xin_nhuom(q, lat, HA, 0, 0, .9f);
    q = c3_them_lop(HA, ao, lat, L0, Q->vuon != 0 ? 9 : Q->vung != 0 ? 3 : 0); if (q) { q->tx = xg * .9f + Q->vai * hv; q->ty = -yg * .5f; if (q->tx > .40f) q->tx = .40f; if (q->tx < -.40f) q->tx = -.40f; if (Q->vuon != 0) { q->kieu = U_TAY; float *p = q->p, c = 1 - le; p[0] = Q->vuon * (.30f + .70f * le); p[1] = (Q->vuon > 0 ? Q->vuon : 0) * (.20f + .55f * c); p[2] = -Q->thu; p[3] = Q->thu * .5f; } else if (Q->vung != 0) {        /* chay tay khong: hai tay danh nguoc nhau */ q->kieu = U_TAY; float *p = q->p, g = Q->vung, c = 1 - .6f * le; p[0] = g * (.6f + 1.5f * le); p[1] = (g > 0 ? g * 1.7f : g * .5f) * c + .4f * fabsf(g); p[2] = g * (.5f + 1.2f * le); p[3] = (g < 0 ? -g * 1.7f : -g * .5f) * c + .4f * fabsf(g); } } c3_xin_nhuom(q, lat, HD, 0, 0, 1.35f);
    q = c3_them_lop(HD, dau, lat, L0, 5); if (q) { q->tx = xg; q->ty = -yg; q->kieu = U_DAU; float *p = q->p; p[0] = Q->tx * lat; p[1] = Q->ty; p[2] = .35f + .055f * S->v; p[3] = K.t * (5.2f + .5f * S->v) + S->lx; p[4] = p[6] = 1; if (lo < 1) { float a = -10.5f - HD->ox, b = HD->ox + HD->w[0] / HD->k - 7.5f, m; a = a < .6f ? .6f : a; b = b < .6f ? .6f : b; m = (a + b) * .5f; lo = lo * lo * (3 - 2 * lo); p[4] = lo + (1 - lo) * m / a; p[6] = lo + (1 - lo) * m / b; if (p[4] > 1.5f) p[4] = 1.5f; if (p[6] > 1.5f) p[6] = 1.5f; } } c3_xin_nhuom(q, lat, 0, 0, 0, 0);
}
static void c3_lop_nguoi(int id) {
    c3vai *S = &c3_vai[id]; c3quay *Q = &c3_q[id]; int cho = S->tex; if (cho < 0 || cho >= C3_NAV || !c3_avt[cho].co || S->xa > 420 || c3_nnv >= C3_NNG) return; const c3av *A = &c3_avt[cho]; c3v v; c3_nhin(&v, S->x, S->y, S->z); if (v.z < .45f) return;
    float rx = (float)c3_ra.w / K.W, ry = (float)c3_ra.h / K.H, X0 = (K.cx + v.x * K.F / v.z) * rx, Y0 = (K.cy - v.y * K.F / v.z) * ry, s = K.F / v.z * C3_DL * rx, lat = Q->phai ? 1 : -1; if (X0 < -150 * s || X0 > c3_ra.w + 150 * s || Y0 < -20 * s || Y0 > c3_ra.h + 160 * s) return;
    float n = 0; for (int i = 0; i < 3; i++) n += c3_nang_diem(S->x, S->y + .3f + i * .6f, S->z); n /= 3; float bu = 7 * c3_dt; if (Q->nang < 0) Q->nang = n; else Q->nang += (n - Q->nang) * (bu > 1 ? 1 : bu); n = Q->nang;
    c3ngv *V = &c3_nv_[c3_nnv++]; float ex = K.C[0] - S->x, ez = K.C[2] - S->z, el = 1 / (sqrtf(ex * ex + ez * ez) + .01f); ex *= el; ez *= el; V->X0 = X0; V->Y0 = Y0; V->s = s; V->lat = lat; V->n = n; V->sx = -ez * C3_NANG[0] + ex * C3_NANG[2]; V->sy = C3_NANG[1]; V->sz = ex * C3_NANG[0] + ez * C3_NANG[2]; V->D = v.z / C3_DL; V->vx = 0;        /* truc z cua canh nam doc tia nhin toi nguoi nen tam phoi canh ngang la chinh nguoi ; doc: duong chan troi */ V->vy = (Y0 - (K.cy + K.F * tanf(K.pitch)) * ry) / s; V->vy = V->vy < 6 ? 6 : V->vy > 62 ? 62 : V->vy;        /* nguoi la hinh dung thang huong ve may: may chuc xuong / nguoc len nhieu thi canh cung khong keo dai theo */ V->nd0 = V->nd1 = c3_nnm;
    /* nang loang lo duoi tan cay: moi cho tren nguoi va canh mot khac */ V->co_loang = K.coBong && S->xa < 45; if (V->co_loang) { float lo = 1, hi = 0; for (int j = 0; j < 8; j++) for (int i = 0; i < 9; i++) { float lx = (i - 4) * 17.0f * C3_DL, ly = (j * 12.0f + 1) * C3_DL, q = c3_nang_tinh(S->x - ez * lx, S->y + ly, S->z + ex * lx); V->loang[j][i] = q; if (q < lo) lo = q; if (q > hi) hi = q; } if (hi - lo < .02f) V->co_loang = 0; else for (int j = 0; j < 8; j++) for (int i = 0; i < 9; i++) { float q = 1 + (V->loang[j][i] - n) * .34f; V->loang[j][i] = q > 1.16f ? 1.16f : q; } }
    c3lop L; memset(&L, 0, sizeof L); L.V = V; L.sg = 128; float g = c3_mu(v.z) / 128, do_ = c3_doi_mau(S) * .75f, sang = (1 - g) * (1 - do_) * (Q->nam == 1 ? .80f : 1); static const float TR[3] = {114, 106, 100}, NG[3] = {126, 129, 132}, SU[3] = {222, 214, 201}, DO_[3] = {60, 52, 255};
    int mm[3], mc[3], nn[3]; for (int c = 0; c < 3; c++) { mm[c] = (int)(128 * sang); mc[c] = (int)((TR[c] + (NG[c] - TR[c]) * n) * sang); nn[c] = (int)(SU[c] * g + DO_[c] * do_ * (1 - g)); } c3u8 M = {(uint16_t)mm[0], (uint16_t)mm[1], (uint16_t)mm[2], 128, 0, 0, 0, 0}, MC = {(uint16_t)mc[0], (uint16_t)mc[1], (uint16_t)mc[2], 128, 0, 0, 0, 0}, N = {(uint16_t)nn[0], (uint16_t)nn[1], (uint16_t)nn[2], 0, 0, 0, 0, 0}; L.M = M; L.N = N;
    float ro = S->loai == 100 ? c3_em(.8f, 1.6f, v.z) : c3_em(.9f, 2.7f, v.z), roc = S->loai == 100 ? c3_em(1.7f, 3.4f, v.z) : ro; L.al = (int)(256 * ro); if (L.al < 6) return; L.vz = v.z;        /* dung sat may nhin: mo dan cho khoi che het man */ L.sau = Q->nam ? .55f : .42f; L.nuoc = S->y < -.05f && S->tt != D_DU ? -S->y / C3_DL : -99;
    if (S->tt != D_DU && L.nuoc < 0) { c3_lam_bmo(); c3lop B = L; B.sau = 1.1f; B.N = (c3u8)c3_deu(0); const c3u8 bm = {40, 40, 40, 128, 0, 0, 0, 0}; B.M = bm; B.al = (int)(220 * ro * (1 - g) / (1 + Q->nhun * .10f)); float dep = .30f + .7f * fabsf(K.D[1]); c3af t = {Q->nam ? 1.25f : .80f, 0, 0, dep, 0, -.3f}; c3_them_lop(&c3_bmo, t, 1, &B, 0); }
    if (Q->nam) { c3lop *q = c3_them_lop(&A->h[H_NAM], c3_dat_nam(Q), lat, &L, 2); if (q && Q->nam == 2) { q->kieu = U_NAM; float *p = q->p; p[0] = Q->nhip * 2 * C3_PI; p[1] = Q->bo; p[2] = Q->tho; } c3_xin_nhuom(q, lat, 0, 0, 0, 0); V->nd1 = c3_nnm; return; }
    c3af g0 = {1, 0, 0, 1, 0, 0}; if (Q->xoay != 0) { c3af x = c3_af_xoay(Q->xoay, 0, Q->tamx); g0 = c3_af(g0, x); g0.f += Q->nhoc; }
    if (A->canh && Q->hien > .03f) { c3lop C = L; C.M = MC; C.vz += .30f; C.sau += .55f; C.sx1 = -1;
        if (S->thay) {        /* truc sung tren man (bang -> nong), 1 / do sau doi deu theo man */ const c3bx *x = &S->B[18]; float cy = cosf(S->mat), sy = sinf(S->mat), P[2][3], e[2][3], le = 0; for (int c = 0; c < 3; c++) P[0][c] = x->p[c] - x->r.c[2][c] * .27f; float a = P[0][0]; P[0][0] = S->x + a * cy + P[0][2] * sy; P[0][1] += S->y; P[0][2] = S->z - a * sy + P[0][2] * cy; memcpy(P[1], S->nong, 12); int tot = 1;
            for (int i = 0; i < 2; i++) { c3v u; c3_nhin(&u, P[i][0], P[i][1], P[i][2]); if (u.z < .3f) { tot = 0; break; } e[i][0] = (K.cx + u.x * K.F / u.z) * rx; e[i][1] = (K.cy - u.y * K.F / u.z) * ry; e[i][2] = 1 / u.z; le = fmaxf(le, .25f * K.F / u.z * rx); }
            if (tot) { float dx = e[1][0] - e[0][0], dy = e[1][1] - e[0][1], l2 = dx * dx + dy * dy + 1; C.sx0 = fminf(e[0][0], e[1][0]) - le; C.sx1 = fmaxf(e[0][0], e[1][0]) + le; C.sy0 = fminf(e[0][1], e[1][1]) - le; C.sy1 = fmaxf(e[0][1], e[1][1]) + le; float q[8] = {e[0][0], e[0][1], dx, dy, 1 / l2, e[0][2], e[1][2] - e[0][2], le * le}; memcpy(C.sg_, q, sizeof q); } }
        if (S->loai == 100 && S->wngam > .02f) C.al = (int)(256 * roc * (1 - .62f * S->wngam)); else C.al = (int)(256 * roc); C.al = (int)(C.al * Q->hien); C.om = A->om[Q->truoc ? 0 : 1][0]; c3_lop_canh(A, S, Q, &C, lat); }
    /* doi hinh truoc / sau, trai / phai: hinh cu o duoi, hinh moi hien dan len tren trong C3_DOI giay (khong lat bup) */ float hien = Q->doi > 0 ? 1 - Q->doi / C3_DOI : 1; if (hien < 1 && Q->phai2 == Q->phai) {        /* truoc <-> sau: khoi xoay that nen net moi quet tu mep sau toi mep truoc mat (hoac nguoc lai) */ c3_lop_than(A, S, Q, &L, g0, Q->truoc2, Q->phai2, v.z, 1); int m1 = c3_nlp; c3_lop_than(A, S, Q, &L, g0, Q->truoc, Q->phai, v.z, 1); float x = Q->truoc ? 14 - 34 * hien : -20 + 34 * hien; for (int i = m1; i < c3_nlp; i++) { c3lop *q = &c3_lp[i]; float u = x * q->ku + q->u0; if (Q->truoc) q->ua = u; else q->ub = u; } }
    else if (hien < 1 && Q->truoc2 == Q->truoc) {        /* trai <-> phai: di qua luc nhin thang (hoac thang lung). Phan toc, mu chia ra mot ben (chum toc, vanh mu) thu dan vao sau dau roi lo dan ra ben kia ; doi hinh dung luc hai ben can nhau */ if (hien < .5f) c3_lop_than(A, S, Q, &L, g0, Q->truoc2, Q->phai2, v.z, 1 - 2 * hien); else c3_lop_than(A, S, Q, &L, g0, Q->truoc, Q->phai, v.z, 2 * hien - 1); }
    else { if (hien < 1) { c3lop O = L; O.al = (int)(L.al * (hien < .5f ? 1 : 2 - 2 * hien)); if (O.al > 5) c3_lop_than(A, S, Q, &O, g0, Q->truoc2, Q->phai2, v.z, 1); L.al = (int)(L.al * (hien < .5f ? 2 * hien : 1)); } if (L.al > 5) c3_lop_than(A, S, Q, &L, g0, Q->truoc, Q->phai, v.z, 1); } V->nd1 = c3_nnm;
}
/* ------------------------------------------------------------------ bong do theo dang that
 * Nguoi gan (toi da C3_NBG): moi khung ve hinh den cua DUNG dang luc do (chan dang buoc, than nghieng, canh dang vay, sung) nhin tu phia mat troi vao mot tam nho (1 o = 1 logic), roi chieu theo tia nang len tung
 * diem cua canh (doc do sau da co) -> bong nam sat theo mat dat, sac o got, mem va nhat dan ra xa. Cho da nam trong bong cay thi khong toi them. Nguoi xa va luc nhay du: ban do bong (c3_bong_av). */
#define C3_NBG 6
#define C3_MBW 160
#define C3_MBH 96
typedef struct { const c3vai *S; float rx, rz, ex, ez, dam; int x0, y0, x1, y1; uint8_t m[C3_MBH][C3_MBW]; } c3bgn;        /* (rx rz) = phai nhin tu mat troi, (ex ez) = ve phia mat troi (ngang) ; m = do toi (da mem dan, nhat dan theo do cao) ; o (i, j) = logic (i - 80, j - 4) */
static c3bgn c3_bg[C3_NBG]; static int c3_nbg;
static int c3_xa_gan(const void *a, const void *b) { float x = c3_vai[*(const int *)a].xa, y = c3_vai[*(const int *)b].xa; return x < y ? -1 : x > y ? 1 : *(const int *)a - *(const int *)b; }
static void c3_bg_hinh(c3bgn *G, const c3hinh *H, c3af t, float lat, const c3quay *chan) {        /* 1 manh dat phang ; chan != 0: quan, co buoc chan */
    if (!H->nm) return; int l = 0; while (l < H->nm - 1 && H->k / (1 << l) > 1.3f) l++; t.a *= lat; t.c *= lat; float det = t.a * t.d - t.b * t.c, kl = H->k / (1 << l), w = H->w[0] / H->k, h = H->h[0] / H->k, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; if (fabsf(det) < 1e-3f) return;
    for (int i = 0; i < 4; i++) { float x = H->ox + (i & 1 ? w : 0), y = -(H->oy + (i & 2 ? h : 0)), X = t.a * x + t.b * y + t.e, Y = t.c * x + t.d * y + t.f; if (X < x0) x0 = X; if (X > x1) x1 = X; if (Y < y0) y0 = Y; if (Y > y1) y1 = Y; } if (chan) { x0 -= 3; x1 += 3; y1 += 3; }
    int i0 = (int)(x0 + 80), i1 = (int)(x1 + 81), j0 = (int)(y0 + 4), j1 = (int)(y1 + 5), W = H->w[l], C = H->h[l]; i0 = i0 < 1 ? 1 : i0; j0 = j0 < 1 ? 1 : j0; i1 = i1 > C3_MBW - 1 ? C3_MBW - 1 : i1; j1 = j1 > C3_MBH - 1 ? C3_MBH - 1 : j1; const uint32_t *m = H->m[l]; float id = 1 / det;
    for (int j = j0; j < j1; j++) for (int i = i0; i < i1; i++) { float X = i - 79.5f - t.e, Y = j - 3.5f - t.f, x = (t.d * X - t.b * Y) * id, y = (t.a * Y - t.c * X) * id; if (chan) { float c = (C3_HONG - y) * (1 / C3_HONG); if (c > 0) { int b = x > -1.6f; c = c > 1 ? 1 : c; x -= chan->cx[b] * c; y -= chan->cy[b] * c; } } int u = (int)((x - H->ox) * kl + H->o[l]), v = (int)((-y - H->oy) * kl + H->o[l]); if ((unsigned)u >= (unsigned)W || (unsigned)v >= (unsigned)C) continue; int a = (int)(m[(size_t)v * W + u] >> 24); if (a > G->m[j][i]) G->m[j][i] = (uint8_t)a; }
}
static void c3_bg_canh(c3bgn *G, const c3av *A, const c3quay *Q, float lat, float k, float b, float dx, float xh, float rc, float r0, float r1, float vay, float pha, float nhun) {
    if (fabsf(dx) < .05f || Q->xoay != 0) return;        /* lan, nga: chi do bong than */ const c3hinh *H = &A->c; int l = 0; while (l < H->nm - 1 && H->k * k / (1 << l) > 1.5f) l++; float kl = H->k / (1 << l), day = 14 * (1 - k); int W = H->w[l], C = H->h[l]; const uint32_t *m = H->m[l];
    for (int i = 1; i < C3_MBW - 1; i++) { float r = ((i - 79.5f) * lat - xh) / dx; if (r < r0 || r >= r1) continue; int u = (int)((b / k * (rc + r) - H->ox) * kl + H->o[l]); if ((unsigned)u >= (unsigned)W) continue; float t = r * (1 / 60.0f), dy = vay > 0 && t > 0 ? vay * sinf(pha - 1.2f * t) * t * (t > 1.5f ? 1.5f : t) : 0, dv = -kl / k, v = (-(1 - 3.5f - nhun - dy - day) / k - H->oy) * kl + H->o[l];
        for (int j = 1; j < C3_MBH - 1; j++, v += dv) { int q = (int)v; if (v < 0 || q >= C) continue; int a = (int)(m[(size_t)q * W + u] >> 24) * 230 >> 8; if (a > G->m[j][i]) G->m[j][i] = (uint8_t)a; } }
}
static void c3_viec_bgh(int l_, int g) {        /* ve hinh den cua 1 nguoi */
    (void)l_; c3bgn *G = &c3_bg[g]; const c3vai *S = G->S; const c3quay *Q = &c3_q[S - c3_vai]; const c3av *A = &c3_avt[S->tex]; memset(G->m, 0, sizeof G->m); float goc = c3_gocgan(Q->goc + atan2f(K.C[0] - S->x, K.C[2] - S->z) - atan2f(C3_NANG[0], C3_NANG[2])), ca = cosf(goc), ph = -sinf(goc), lat = ph >= 0 ? 1 : -1, le = atan2f(fabsf(ph), fabsf(ca)); int truoc = ca > 0; c3af g0 = {1, 0, 0, 1, 0, 0};
    if (Q->nam) c3_bg_hinh(G, &A->h[H_NAM], c3_dat_nam(Q), lat, 0);
    else {
        if (Q->xoay != 0) { c3af x = c3_af_xoay(Q->xoay, 0, Q->tamx); g0 = c3_af(g0, x); g0.f += Q->nhoc; } float nga = .034f * (S->vx * G->rx + S->vz * G->rz) * c3_em(.15f, 1.0f, S->v); nga = nga > .17f ? .17f : nga < -.17f ? -.17f : nga; c3af quan, ao, dau; c3_dat_than(Q, g0, sinf(le), nga * .35f, nga, nga * .55f, &quan, &ao, &dau);
        c3_bg_hinh(G, &A->h[c3_h_quan(S, sinf(le))], quan, lat, Q); c3_bg_hinh(G, &A->h[c3_h_ao(S)], ao, lat, 0); c3_bg_hinh(G, &A->h[truoc ? H_DAU : H_SAU], dau, lat, 0);
        if (A->canh) { const c3gcanh C = c3_goc_canh(A, S, Q, le, truoc); if (A->khop > 900) c3_bg_canh(G, A, Q, lat, C.k, 1, cosf(C.le3), C.xc, 0, -C.rmax, C.rmax, 0, 0, Q->nhun); else { if (C.giua) c3_bg_canh(G, A, Q, lat, C.k, 1, cosf(C.le3), C.xc, 0, -C.rc, C.rc, 0, 0, Q->nhun); for (int b = -1; b < 2; b += 2) c3_bg_canh(G, A, Q, lat, C.k, (float)b, b * cosf(c3_xoe(&C, b, le)), C.xc + b * C.rc * cosf(C.le3), C.rc, 0, C.rmax - C.rc, C.vay, C.pha, Q->nhun); } }
        if (S->thay) {        /* sung: doan thang day 2 logic tu bang toi nong */ const c3bx *x = &S->B[18]; float cy = cosf(S->mat), sy = sinf(S->mat), q[2][2], P[2][3] = {{x->p[0] * cy + x->p[2] * sy, x->p[1], -x->p[0] * sy + x->p[2] * cy}, {S->nong[0] - S->x, S->nong[1] - S->y, S->nong[2] - S->z}}; for (int i = 0; i < 2; i++) { q[i][0] = (P[i][0] * G->rx + P[i][2] * G->rz) / C3_DL; q[i][1] = (P[i][1] - (P[i][0] * G->ex + P[i][2] * G->ez) * C3_NANG[1] / .669f) / C3_DL; }
            float ax = q[0][0], ay = q[0][1], bx = q[1][0] - ax, by = q[1][1] - ay, L = bx * bx + by * by + .01f, x0 = fminf(ax, ax + bx) - 3, x1 = fmaxf(ax, ax + bx) + 3, y0 = fminf(ay, ay + by) - 3, y1 = fmaxf(ay, ay + by) + 3; int i0 = (int)(x0 + 80), i1 = (int)(x1 + 80), j0 = (int)(y0 + 4), j1 = (int)(y1 + 4); i0 = i0 < 1 ? 1 : i0; j0 = j0 < 1 ? 1 : j0; i1 = i1 > C3_MBW - 1 ? C3_MBW - 1 : i1; j1 = j1 > C3_MBH - 1 ? C3_MBH - 1 : j1; for (int j = j0; j < j1; j++) for (int i = i0; i < i1; i++) { float X = i - 79.5f - ax, Y = j - 3.5f - ay, t = (X * bx + Y * by) / L; t = t < -.12f ? -.12f : t > 1 ? 1 : t; X -= bx * t; Y -= by * t; float d = 2.3f - sqrtf(X * X + Y * Y); if (d <= 0) continue; int a = (int)(d >= 1 ? 235 : d * 235); if (a > G->m[j][i]) G->m[j][i] = (uint8_t)a; } }
    }
    /* cang xa got cang mem (tron dan voi trung binh 5 x 5) va cang nhat */ static __thread uint16_t z[C3_MBH][C3_MBW]; for (int j = 0; j < C3_MBH; j++) { const uint8_t *a = G->m[j]; int v = 0; z[j][0] = z[j][1] = z[j][C3_MBW - 1] = z[j][C3_MBW - 2] = 0; for (int i = 0; i < 4; i++) v += a[i]; for (int i = 2; i < C3_MBW - 2; i++) { v += a[i + 2]; z[j][i] = (uint16_t)v; v -= a[i - 2]; } }
    for (int j = 2; j < C3_MBH - 2; j++) { float t = (j - 10) * (1 / 40.0f); t = t < 0 ? 0 : t > 1 ? 1 : t; int nh = (int)(256 * (1 - .36f * t)), b = (int)(nh * t), a = nh - b; uint8_t *m = G->m[j]; for (int i = 0; i < C3_MBW; i++) m[i] = (uint8_t)((m[i] * a + ((z[j - 2][i] + z[j - 1][i] + z[j][i] + z[j + 1][i] + z[j + 2][i]) * 41 >> 10) * b) >> 8); }
}
static void c3_viec_bgn(int l_, int b) {        /* chieu len canh, dai 18 hang ; toa do diem canh = may + z (truc nhin + ngang + doc) */
    (void)l_; const int W = K.W; int Ya = b * 18, Yb = Ya + 18; if (Yb > K.H) Yb = K.H; const float iF = 1 / K.F  , iN = 1 / .6690f; const c3u8 TL = {102, 133, 151, 0, 0, 0, 0, 0};        /* phan nang mat di trong bong: xanh, luc, do (nhu mat dat: c3_dinh_dat) */
    for (int g = 0; g < c3_nbg; g++) {
        const c3bgn *G = &c3_bg[g]; int y0 = G->y0 > Ya ? G->y0 : Ya, y1 = G->y1 < Yb ? G->y1 : Yb; if (y0 >= y1) continue; const float dl = 1 / C3_DL, cx = K.C[0] - G->S->x, cy = K.C[1] - G->S->y, cz = K.C[2] - G->S->z, ax0 = (cx * G->rx + cz * G->rz) * dl, ae0 = cx * G->ex + cz * G->ez, axx = (K.R[0] * G->rx + K.R[2] * G->rz) * iF * dl, aex = (K.R[0] * G->ex + K.R[2] * G->ez) * iF;
        for (int y = y0; y < y1; y++) {
            float Y = (K.cy - y - .5f) * iF, d0 = K.D[0] + Y * K.U[0], d1 = K.D[1] + Y * K.U[1], d2 = K.D[2] + Y * K.U[2], X0 = (.5f - K.cx) * iF, e0 = d0 + X0 * K.R[0], e2 = d2 + X0 * K.R[2], bx = (e0 * G->rx + e2 * G->rz) * dl, be = e0 * G->ex + e2 * G->ez; const float *zb = K.zb + (size_t)y * W, *zh = K.zh + (size_t)y * W; uint32_t *p = K.px + (size_t)y * W; const uint32_t *ph = K.ph + (size_t)y * W; int sang = 256, moc = 1 << 30;
            const c3f4 buoc = {0, 1, 2, 3}, mot = {1, 1, 1, 1}, khong = {0, 0, 0, 0}, uM = {C3_MBW - 2.5f, C3_MBW - 2.5f, C3_MBW - 2.5f, C3_MBW - 2.5f}, vM = {C3_MBH - 2.5f, C3_MBH - 2.5f, C3_MBH - 2.5f, C3_MBH - 2.5f}, eM = {.02f, .02f, .02f, .02f}; const float kv = -iN * .743f * dl, v0 = cy * dl + 3.5f, v1 = d1 * dl;
            for (int x4 = G->x0; x4 < G->x1; x4 += 4) {        /* 4 diem 1 lan: diem nao ngoai tam hinh den thi bo ngay (do sau 0 = troi -> NaN / vo cuc -> bo) */
                c3f4 w; memcpy(&w, zb + x4, 16); c3f4 z = mot / w, xx = buoc + (float)x4, e = z * (xx * aex + be) + ae0, v = e * kv + z * v1 + v0, u = z * (xx * axx + bx) + (ax0 + 79.5f); int bit = c3_bit4((e < eM) & (v > khong) & (v < vM) & (u > khong) & (u < uM));
                for (int q4 = 0; bit; q4++, bit >>= 1) { int x = x4 + q4; if (!(bit & 1) || x >= G->x1) continue;
                    float uu = u[q4], vv = v[q4]; int i = (int)uu, j = (int)vv; const uint8_t *a = G->m[j] + i; if (!(a[0] | a[1] | a[C3_MBW] | a[C3_MBW + 1])) continue; float zz = z[q4]; if (cy + zz * d1 > .30f && e[q4] > -.50f) continue;        /* sung, tay cua chinh minh */
                    int fu = (int)((uu - i) * 256), fv = (int)((vv - j) * 256), al = ((a[0] * (256 - fu) + a[1] * fu) * (256 - fv) + (a[C3_MBW] * (256 - fu) + a[C3_MBW + 1] * fu) * fv) >> 16;
                    if (x - moc >= 8 || x < moc) { moc = x; float X = X0 + x * iF; sang = K.C[1] + zz * d1 < -.05f ? 0 : (int)(256 * G->dam * c3_nang_tinh(K.C[0] + zz * (d0 + X * K.R[0]), K.C[1] + zz * d1, K.C[2] + zz * (d2 + X * K.R[2]))); } al = al * sang >> 8; if (al < 3) continue;
                    c3i8 q = c3_mo(p[x], 0), n = zh[x] > 0 ? c3_mo(ph[x], 0) : q; p[x] = c3_dong(q - (c3i8)(((c3u8)n * (((c3u8)c3_deu(al) * TL) >> 8)) >> 8)) | 0xFF000000u; }
            }
        }
    }
}
/* bong gan: goi truoc khi khu rang cua (c3_hau) */
static void c3_bong_nguoi(void) {
    int ds[C3_NVAI], n = 0; c3_nbg = 0; if (!K.coBong) return; for (int i = 0; i < c3_nds2; i++) if (c3_vai[c3_dsv[i]].loai >= 100 && c3_bong_gan(&c3_vai[c3_dsv[i]])) ds[n++] = c3_dsv[i]; if (!n) return; qsort(ds, (size_t)n, sizeof(int), c3_xa_gan); if (n > C3_NBG) n = C3_NBG; const float nh = 1 / .6690f;
    for (int i = 0; i < n; i++) {
        const c3vai *S = &c3_vai[ds[i]]; const c3av *A = &c3_avt[S->tex]; c3bgn *G = &c3_bg[c3_nbg]; G->S = S; G->ex = C3_NANG[0] * nh; G->ez = C3_NANG[2] * nh; G->rx = -G->ez; G->rz = G->ex; G->dam = 1 - c3_em(19, 24, S->xa); float rong = A->canh ? A->rong * c3_co_canh(A) * .5f + 5 : 22, cao = A->canh ? 88 : A->cao + 10, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; if (rong < 22) rong = 22; if (rong > 78) rong = 78; int sau = 0;
        for (int j = 0; j < 5; j++) for (int e = 0; e < 5; e++) { float lx = (e - 2) * .5f * rong * C3_DL, s = (j * .25f * cao - 1) * C3_DL, X = S->x + G->rx * lx - C3_NANG[0] / C3_NANG[1] * s, Z = S->z + G->rz * lx - C3_NANG[2] / C3_NANG[1] * s; float dat = c3_cao(X, Z); for (int t = 0; t < (fabsf(dat - S->y) > .25f ? 2 : 1); t++) {        /* mat dat, va mat san ngang chan (cau, bac thang) neu khac */ c3v v; c3_nhin(&v, X, t ? S->y : dat, Z); if (v.z < .4f) { sau = 1; continue; } float a = K.cx + v.x * K.F / v.z, b = K.cy - v.y * K.F / v.z; if (a < x0) x0 = a; if (a > x1) x1 = a; if (b < y0) y0 = b; if (b > y1) y1 = b; } }
        if (sau) { x0 = 0; x1 = (float)K.W; y1 = (float)K.H; } if (x1 < x0) continue; float no = 6 + .12f * (y1 - y0) + 40 / (S->xa + 1); G->x0 = x0 - no < 0 ? 0 : (int)(x0 - no); G->x1 = x1 + no > K.W ? K.W : (int)(x1 + no); G->y0 = y0 - no < 0 ? 0 : (int)(y0 - no); G->y1 = y1 + no > K.H ? K.H : (int)(y1 + no); if (G->x0 >= G->x1 || G->y0 >= G->y1) continue; c3_nbg++;
    }
    if (c3_nbg) { c3_chay(c3_viec_bgh, c3_nbg); c3_chay(c3_viec_bgn, (K.H + 17) / 18); }
}
/* ------------------------------------------------------------------ dan len man */
/* nguoi do bong mo len canh sau lung (diem logic so voi chan, y len): 0..~115 */
static inline float c3_om(const uint8_t *o, float x, float y, const c3ngv *V) { x = (x + V->sx * V->lat * 3.2f) * .5f + 18; y = (y + 2.2f) * .5f - .5f; if (x < 0 || y < 0 || x >= C3_OMW - 1.01f || y >= C3_OMH - 1.01f) return 0; int i = (int)x, j = (int)y; float a = x - i, b = y - j; o += j * C3_OMW + i; return ((o[0] * (1 - a) + o[1] * a) * (1 - b) + (o[C3_OMW] * (1 - a) + o[C3_OMW + 1] * a) * b) * .46f; }
/* 1 nut: diem man (X, Y) -> o[] = {u, v diem anh ; do sang 128 = 1 ; gan hon mat phang nguoi bao nhieu met} */
static inline void c3_nut(const c3lop *L, float X, float Y, float *o) {
    const c3ngv *V = L->V; const float *p = L->p; float x, y, sg = L->sg, gan = 0;
    if (L->kieu == U_CANH) {
        float a = V->lat * (X - V->X0) / V->s, c = (V->Y0 - Y) / V->s; if (p[12] != 0) { float a1 = a, c1 = c - p[14]; a = p[13] * a1 - p[12] * c1; c = p[12] * a1 + p[13] * c1 + p[15]; } c -= p[7]; x = a - p[6] * (c - 13); c += p[6] * a; float e = x - V->vx, r = (V->vx + e * (1 - p[4]) - p[3]) / (p[1] + e * p[2]), q = p[4] + r * p[2], t = r * (1 / 60.0f); y = V->vy + (c - V->vy) * (1 - q); gan = q * V->D * C3_DL;
        if (p[8] > 0 && t > 0) { float e10 = t * 10; int i = e10 < 24 ? (int)e10 : 24; e10 -= i; y -= L->song[i] + (L->song[i + 1] - L->song[i]) * (e10 > 1 ? 1 : e10); } if (r > 0) sg += L->sg2 * (r > 15 ? 1 : r * (1 / 15.0f)); x = p[0] * (p[5] + r); y = (y - p[10]) * p[11]; if (L->om) sg *= 1 - c3_om(L->om, a, c, V) * (1 / 255.0f);
    } else {
        x = L->ia * X + L->ib * Y + L->c0; y = L->ic * X + L->ie * Y + L->d0; if (L->om) sg *= 1 - c3_om(L->om, V->lat * (X - V->X0) / V->s, (V->Y0 - Y) / V->s, V) * (1 / 255.0f);
        if (L->kieu == U_DAU) {        /* phan toc nam ngoai khoi dau (duoi toc, toc dai, chop toc): cang xa cang tre theo lo xo, phat pho ; dau tron tam (-1.5, 25.5) ban kinh ~9 */
            if (p[4] != 1 && x < -10.5f) x = -10.5f + (x + 10.5f) / p[4]; if (p[6] != 1 && x > 7.5f) x = 7.5f + (x - 7.5f) / p[6]; float dx = x + 1.5f, dy = y - 25.5f, q = dx * dx + dy * dy; if (q > 81) { float c = (sqrtf(q) - 9) * .085f, z; c = c > 1.4f ? 1.4f : c; z = c * p[2] * sinf(p[3] - .42f * (fabsf(dx) + (dy < 0 ? -dy : dy * .6f))); x -= p[0] * c + z; y -= p[1] * c + z * .5f; }
        } else if (L->kieu == U_TAY) {        /* dam: ban tay phia truoc (x > 3) vuon ra p[0], nhac len p[1] ; tay kia (x < -3) rut ve */ float d = c3_em(2.6f, 6.4f, -x), t = 0; if (x > 2.4f) { float q = 2.8f / (2.8f + p[0]); if (x < 5.2f + p[0]) { t = (x - 2.4f) / (2.8f + p[0]); x = 2.4f + (x - 2.4f) * q; } else { t = 1; x -= p[0]; } } x += p[2] * d; y -= p[1] * t + p[3] * d;        /* vai -> co tay gian deu, nam dam giu nguyen hinh */
        } else if (L->kieu == U_NAM) {        /* bo: dau (phia truoc) nhap nho, chan sau dap luan phien ; nam yen: dau gat nhe theo hoi tho */ float t = c3_em(-6, 8, x), c = c3_em(4, 16, -x); y -= t * (1.1f * sinf(p[0] + .6f) * p[1] + .45f * p[2] * (1 - p[1])); y -= c * 1.6f * p[1] * (sinf(p[0] * 2) > 0 ? sinf(p[0] * 2) : 0); x -= t * .9f * cosf(p[0]) * p[1];
        } else if (L->kieu == U_CHAN) { float c = (p[1] - y) / p[1]; if (c > 0) { float z = c3_em(p[0] - 1.1f, p[0] + 1.1f, x); c = c > 1 ? 1 : c; x -= (p[2] + (p[4] - p[2]) * z) * c; y -= (p[3] + (p[5] - p[3]) * z) * c; } }
        if (L->tx != 0 || L->ty != 0) { float h = c3_luoi1(L->H->day, L->H, x, -y) * (1 / 16.0f); x -= L->tx * h; y -= L->ty * h; }
    }
    if (V->co_loang) { float a = (X - V->X0) / V->s * (1 / 17.0f) + 4, b = (V->Y0 - Y) / V->s * (1 / 12.0f); a = a < 0 ? 0 : a > 7.99f ? 7.99f : a; b = b < 0 ? 0 : b > 6.99f ? 6.99f : b; int i = (int)a, j = (int)b; a -= i; b -= j; const float *q = V->loang[j] + i; sg *= (q[0] * (1 - a) + q[1] * a) * (1 - b) + (q[9] * (1 - a) + q[10] * a) * b; }
    x = x * L->ku + L->u0; y = L->v0 - y * L->ku; o[0] = x > -9999 ? x < 9999 ? x : 9999 : -9999; o[1] = y > -9999 ? y < 9999 ? y : 9999 : -9999; o[2] = sg; o[3] = gan;        /* kep: nut ngoai xa / vo cuc khong tran so */
}
#define C3_BNG 24
#define C3_NUTM 520
/* co hinh o tam anh 8 x 8 chua diem (u, v) (da noi 1 tam moi phia) ? */
static inline int c3_cohinh(const uint8_t *tr, int tw, int th, float u, float v) { if (!(u >= 0 && v >= 0)) return 0; int i = (int)u >> 3, j = (int)v >> 3; return i < tw && j < th && tr[j * tw + i]; }
/* lay mau noi tuyen 4 diem, mep duoc lam gat lai theo net (phong to van thay ro tung diem anh, khong nhoe) */
#define C3_LAYMAU(khong) \
    int iu = U >> 16, iv = Vv >> 16; if ((unsigned)iu > (unsigned)(mw - 2) || (unsigned)iv > (unsigned)(mh - 2)) khong; const uint32_t *p = m + (size_t)iv * mw + iu; if (!((p[0] | p[1] | p[mw] | p[mw + 1]) >> 24)) khong; \
    int fu = (((U >> 8 & 255) - 128) * net >> 4) + 128, fv = (((Vv >> 8 & 255) - 128) * net >> 4) + 128; fu = fu < 0 ? 0 : fu > 256 ? 256 : fu; fv = fv < 0 ? 0 : fv > 256 ? 256 : fv; uint16_t g = (uint16_t)fu, f = (uint16_t)(256 - fu); const c3u8 k = {f, f, f, f, g, g, g, g}; \
    c3u8 r = (((c3u8)c3_mo(p[0], p[1]) * (c3u8)c3_deu(256 - fv) + (c3u8)c3_mo(p[mw], p[mw + 1]) * (c3u8)c3_deu(fv)) >> 8) * k; r = (r + (c3u8)c3_cao4((c3i8)r)) >> 8; int aa = r[3]; if (aa < 2) khong; \
    c3u8 cc = ((r * (Mx >> 7)) >> 7) + ((N * (c3u8)c3_deu(aa)) >> 8);
static float c3_ws(const c3lop *L, float Y, float gan) { float ca = (L->Y0 - Y) / L->s, z = L->vz - gan + ca * C3_DL * K.D[1] - (ca < 1 ? L->sau : ca > 9 ? .06f : .06f + (L->sau - .06f) * (9 - ca) / 8); return 1 / (z < .3f ? .3f : z); }
static void c3_viec_nguoi(int l, int b) {
    (void)l; int Ya = b * C3_BNG, Yb = Ya + C3_BNG; if (Yb > c3_ra.h) Yb = c3_ra.h; float gx = (float)K.W / c3_ra.w, gy = (float)K.H / c3_ra.h, nut[2][C3_NUTM][4]; const int W = K.W; int fx0 = (int)(gx * 65536);
    for (int q = 0; q < c3_nlp; q++) {
        const c3lop *L = &c3_lp[q]; if (L->y1 <= Ya || L->y0 >= Yb) continue; int bx0 = L->x0 >> 3, bx1 = (L->x1 + 7) >> 3, by0 = (L->y0 > Ya ? L->y0 : Ya) >> 3, by1 = ((L->y1 < Yb ? L->y1 : Yb) + 7) >> 3; if (bx1 - bx0 > C3_NUTM - 1) bx1 = bx0 + C3_NUTM - 1; const int nb = bx1 - bx0, mw = L->w, mh = L->h, net = L->net, tw = (mw + 7) >> 3, th = (mh + 7) >> 3; const uint32_t *m = L->m; const uint8_t *tr = L->co; const c3u8 M = L->M, N = L->N;
        for (int i = 0; i <= nb; i++) c3_nut(L, (float)((bx0 + i) << 3), (float)(by0 << 3), nut[0][i]);
        for (int by = by0; by < by1; by++) {
            float (*A)[4] = nut[(by - by0) & 1], (*B)[4] = nut[(by - by0 + 1) & 1]; for (int i = 0; i <= nb; i++) c3_nut(L, (float)((bx0 + i) << 3), (float)((by + 1) << 3), B[i]);
            int Y1 = (by << 3) + 8; if (Y1 > Yb) Y1 = Yb; int jz0 = (int)((by << 3) * gy - .5f), jz1 = (int)((Y1 - .5f) * gy - .5f) + 1; if (jz0 < 0) jz0 = 0; if (jz1 > K.H - 1) jz1 = K.H - 1; if (jz0 > jz1) jz0 = jz1;
            for (int bi = 0; bi < nb; bi++) {
                const float *a = A[bi], *c = A[bi + 1], *d = B[bi], *e = B[bi + 1]; const int h0 = c3_cohinh(tr, tw, th, (a[0] + c[0] + d[0] + e[0]) * .25f, (a[1] + c[1] + d[1] + e[1]) * .25f), h1 = c3_cohinh(tr, tw, th, a[0], a[1]), h2 = c3_cohinh(tr, tw, th, c[0], c[1]), h3 = c3_cohinh(tr, tw, th, d[0], d[1]), h4 = c3_cohinh(tr, tw, th, e[0], e[1]); if (!(h0 | h1 | h2 | h3 | h4)) continue; const int dac = (h0 & h1 & h2 & h3 & h4 & 4) && L->al == 256;
                int kep = L->ua > 0 || L->ub < 1e8f; if (kep) { float t0 = fminf(fminf(a[0], c[0]), fminf(d[0], e[0])), t1 = fmaxf(fmaxf(a[0], c[0]), fmaxf(d[0], e[0])); if (t1 < L->ua || t0 >= L->ub) continue; kep = t0 < L->ua || t1 >= L->ub; } int32_t ka = kep ? (int32_t)((L->ua < 0 ? 0 : L->ua) * 65536) - 32768 : 0, kb = kep ? (int32_t)((L->ub > mw ? mw : L->ub) * 65536) - 32768 : 0;
                int X0 = (bx0 + bi) << 3, X1 = X0 + 8 > c3_ra.w ? c3_ra.w : X0 + 8, xz0 = (int)(X0 * gx - .5f), xz1 = (int)((X1 - .5f) * gx - .5f) + 1; if (xz0 < 0) xz0 = 0; if (xz1 > W - 1) xz1 = W - 1; if (xz0 > xz1) xz0 = xz1;
                /* do sau: ca o bi che -> bo ; ca o thay het va khong co hieu ung phia truoc -> vong nhanh */ float gan = (a[3] + c[3] + d[3] + e[3]) * .25f, ws0 = c3_ws(L, (by << 3) + .5f, gan), ws1 = c3_ws(L, (by << 3) + 7.5f, gan); int gansung = L->kieu == U_CANH && X0 < L->sx1 && X1 > L->sx0 && (by << 3) < L->sy1 && Y1 > L->sy0; float wl = ws0 < ws1 ? ws0 : ws1, wh = ws0 < ws1 ? ws1 : ws0; const c3f4 Wl = {wl, wl, wl, wl}, Wh = {wh, wh, wh, wh}; c3i4 coche = {0, 0, 0, 0}, chehet = {-1, -1, -1, -1}; for (int j = jz0; j <= jz1; j++) { const float *za = K.zb + (size_t)j * W, *zh = K.zh + (size_t)j * W; for (int i = xz0; i <= xz1; i += 4) { c3f4 z, u; memcpy(&z, za + i, 16); memcpy(&u, zh + i, 16); coche |= (z > Wl) | (u > Wl); chehet &= z > Wh; } } if (c3_bit4(chehet) == 15) continue;        /* doc lo sang phai toi da 3 diem: chi them than trong */
                int nhanh = !kep && !gansung && !c3_bit4(coche) && (L->Y0 - (by << 3) - 8) / L->s >= L->nuoc + 1.3f;
                int trong = 0; if (nhanh && !((X1 - X0) & 1)) { float u0 = fminf(fminf(a[0], c[0]), fminf(d[0], e[0])), u1 = fmaxf(fmaxf(a[0], c[0]), fmaxf(d[0], e[0])), v0 = fminf(fminf(a[1], c[1]), fminf(d[1], e[1])), v1 = fmaxf(fmaxf(a[1], c[1]), fmaxf(d[1], e[1])); trong = u0 > .51f && v0 > .51f && u1 < mw - .55f && v1 < mh - .55f; }
                int32_t Ul = (int32_t)(a[0] * 65536), Ur = (int32_t)(c[0] * 65536), Vl = (int32_t)(a[1] * 65536), Vr = (int32_t)(c[1] * 65536), uL = ((int32_t)(d[0] * 65536) - Ul) >> 3, uR = ((int32_t)(e[0] * 65536) - Ur) >> 3, vL = ((int32_t)(d[1] * 65536) - Vl) >> 3, vR = ((int32_t)(e[1] * 65536) - Vr) >> 3; Ul += (uL >> 1) - 32768; Ur += (uR >> 1) - 32768; Vl += (vL >> 1) - 32768; Vr += (vR >> 1) - 32768; float gl = a[2], gr = c[2], gL = (d[2] - gl) * .125f, gR = (e[2] - gr) * .125f; gl += gL * .5f; gr += gR * .5f;
                for (int Y = by << 3; Y < Y1; Y++, Ul += uL, Ur += uR, Vl += vL, Vr += vR, gl += gL, gr += gR) {
                    int32_t dU = (Ur - Ul) >> 3, dV = (Vr - Vl) >> 3, U = Ul + (dU >> 1), Vv = Vl + (dV >> 1); c3u8 Mx = M * (c3u8)c3_deu((int)gl); const c3u8 dM = (c3u8)(((c3i8)M * c3_deu((int)(gr - gl))) >> 3); uint32_t *o = c3_ra.px + (size_t)(c3_ra.y0 + Y) * c3_ra.stride + c3_ra.x0 + X0;
                    if (trong) {        /* ca o nam gon trong anh, khong gi che: 2 diem 1 lan */
                        const c3u8 dM2 = dM + dM, NN = c3_ghep2(N, N), NET = (c3u8)c3_deu(net), GIUA = (c3u8)c3_deu(128), H256 = (c3u8)c3_deu(256), KA = {256, 256, 256, 256, 0, 0, 0, 0}, DAU = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 1, 1, 1, 1}, AL = (c3u8)c3_deu(L->al); const int al = L->al; c3u8 Mm = c3_ghep2(Mx, Mx + dM); const c3i4 le = {255, 255, 255, 255}, d2 = {2 * dU, 2 * dV, 2 * dU, 2 * dV}; c3i4 TT = {U, Vv, U + dU, Vv + dV};
#define C3_HAIDIEM(rong) const uint32_t *p = m + (size_t)(Vv >> 16) * mw + (U >> 16), *q = m + (size_t)((Vv + dV) >> 16) * mw + ((U + dU) >> 16); if (!dac && !((p[0] | p[1] | p[mw] | p[mw + 1] | q[0] | q[1] | q[mw] | q[mw + 1]) >> 24)) continue; \
                            const c3i8 w = c3_kep256((c3i8)(((c3i8)(((c3u8)((TT >> 8) & le) - GIUA) * NET) >> 4) + (c3i8)GIUA)); const c3u8 fv = c3_trai(w, 2), gv = c3_trai(w, 6), A2 = ((c3_tai2(p) * (H256 - fv) + c3_tai2(p + mw) * fv) >> 8) * (KA + c3_trai(w, 0) * DAU), B2 = ((c3_tai2(q) * (H256 - gv) + c3_tai2(q + mw) * gv) >> 8) * (KA + c3_trai(w, 4) * DAU), R2 = c3_gop2(A2, B2) >> 8;
                        if (dac) { const c3u8 NG = (NN * (c3u8)c3_deu(255)) >> 8; for (int X = X0; X < X1; X += 2, o += 2, Mm += dM2, U += 2 * dU, Vv += 2 * dV, TT += d2) { C3_HAIDIEM(0) c3_cat2(o, (c3i8)(((R2 * (Mm >> 7)) >> 7) + NG)); } }
                        else for (int X = X0; X < X1; X += 2, o += 2, Mm += dM2, U += 2 * dU, Vv += 2 * dV, TT += d2) { C3_HAIDIEM(1) c3u8 aa = c3_trong2(R2), cc = ((R2 * (Mm >> 7)) >> 7) + ((NN * aa) >> 8); if (al < 256) { cc = ((c3u8)c3_kep((c3i8)cc) * AL) >> 8; aa = (aa * AL) >> 8; } c3_cat2(o, (c3i8)((c3_tai2(o) * (H256 - aa - (aa >> 7))) >> 8) + (c3i8)cc); }
                        continue;
                    }
                    if (nhanh) {
                        for (int X = X0; X < X1; X++, U += dU, Vv += dV, o++, Mx += dM) { C3_LAYMAU(continue) int al = L->al; if (al < 256) { cc = ((c3u8)c3_kep((c3i8)cc) * (c3u8)c3_deu(al)) >> 8; aa = aa * al >> 8; } int na = 256 - aa - (aa >> 7); c3i8 dd = (c3i8)(((c3u8)c3_mo(*o, 0) * (c3u8)c3_deu(na)) >> 8) + (c3i8)cc; *o = c3_dong(dd) | 0xFF000000u; }
                        continue;
                    }
                    float yc = Y + .5f, cao = (L->Y0 - yc) / L->s, ws = ws0 + (ws1 - ws0) * (Y - (by << 3)) * (1 / 7.0f); int nuoc = cao < L->nuoc + 1.3f; float ly = yc * gy - .5f; if (ly < 0) ly = 0; int j = (int)ly, wy = (int)((ly - j) * 256); if (j > K.H - 2) { j = K.H - 2; wy = 255; } const float *za = K.zb + (size_t)j * W, *zc = za + W; const float *zh = K.zh + (size_t)(wy > 127 ? j + 1 : j) * W; const uint32_t *sau = K.px + (size_t)(wy > 127 ? j + 1 : j) * W, *trc = K.ph + (size_t)(wy > 127 ? j + 1 : j) * W; int fx = (int)(((X0 + .5f) * gx - .5f) * 65536);
                    for (int X = X0; X < X1; X++, U += dU, Vv += dV, fx += fx0, o++, Mx += dM) {
                        int phu = 256; if (kep) { if (L->al >= 250) { if (U < ka || U >= kb) continue; } else { /* noi 2 tam trong suot: moi tam phu mot phan diem o mep, cong lai vua du, khong thanh vach */ float du = fabsf((float)dU) + 1, m0 = (U - ka) / du + .5f, m1 = (kb - U) / du + .5f; if (m1 < m0) m0 = m1; if (m0 <= 0) continue; phu = m0 >= 1 ? 256 : (int)(m0 * 256); } } C3_LAYMAU(continue)
                        int s = fx < 0 ? 0 : fx, ex = s >> 16, wx = s >> 8 & 255; if (ex > W - 2) { ex = W - 2; wx = 255; } int t0 = za[ex] <= ws, t1 = za[ex + 1] <= ws, t2 = zc[ex] <= ws, t3 = zc[ex + 1] <= ws; if (gansung) { const float *g = L->sg_; float dx = X + .5f - g[0], dy = yc - g[1], t = (dx * g[2] + dy * g[3]) * g[4]; t = t < 0 ? 0 : t > 1 ? 1 : t; dx -= g[2] * t; dy -= g[3] * t; if (dx * dx + dy * dy < g[7]) { float wg = g[5] + g[6] * t, tr = wg * .97f, sa = wg * 1.05f; t0 &= !(za[ex] > tr && za[ex] < sa); t1 &= !(za[ex + 1] > tr && za[ex + 1] < sa); t2 &= !(zc[ex] > tr && zc[ex] < sa); t3 &= !(zc[ex + 1] > tr && zc[ex + 1] < sa); } } int thay = t0 + t1 + t2 + t3; if (!thay) continue; int al = L->al * phu >> 8; if (thay < 4) { al = al * (((t0 * (256 - wx) + t1 * wx) * (256 - wy) + (t2 * (256 - wx) + t3 * wx) * wy) >> 8) >> 8; if (al < 3) continue; }
                        if (nuoc) { float mat = L->nuoc + .7f * sinf(X / L->s * .55f + K.t * 3.1f); if (cao < mat) { al = al * 72 >> 8; if (cao > mat - 1.1f) al = al * 2; } }
                        int E = wx > 127 ? ex + 1 : ex; if (zh[E] > ws) { c3i8 t = c3_mo(sau[E], 0) - c3_mo(trc[E], 0), h = (c3i8)cc + ((t * c3_deu(aa >> 1)) >> 7); const c3i8 giu = {-1, -1, -1, 0, 0, 0, 0, 0}, khong = {0, 0, 0, 0, 0, 0, 0, 0}; h = h & (h > khong) & giu; h = c3_kep(h); cc = (c3u8)h; }
                        if (al < 256) { cc = ((c3u8)c3_kep((c3i8)cc) * (c3u8)c3_deu(al)) >> 8; aa = aa * al >> 8; } int na = 256 - aa - (aa >> 7); c3i8 dd = (c3i8)(((c3u8)c3_mo(*o, 0) * (c3u8)c3_deu(na)) >> 8) + (c3i8)cc; *o = c3_dong(dd) | 0xFF000000u;
                    }
                }
            }
        }
    }
}
static int c3_xa_truoc(const void *a, const void *b) { float x = c3_vai[*(const int *)a].xa, y = c3_vai[*(const int *)b].xa; return x > y ? -1 : x < y ? 1 : *(const int *)a - *(const int *)b; }
static void c3_ve_nguoi(void) {
    int ds[C3_NVAI], n = 0; for (int i = 0; i < c3_nds2; i++) if (c3_vai[c3_dsv[i]].loai >= 100) ds[n++] = c3_dsv[i]; if (!n || !c3_ra.px) return; qsort(ds, (size_t)n, sizeof(int), c3_xa_truoc);
    c3_nlp = c3_nnv = c3_nnm = 0; c3_knd = 0; for (int i = 0; i < n; i++) c3_lop_nguoi(ds[i]); if (!c3_nlp) return;
    if (c3_knd > c3_knn) { free(c3_kn); c3_knn = c3_knd + c3_knd / 4; c3_kn = (uint32_t *)malloc(c3_knn * 4); if (!c3_kn) { c3_knn = 0; return; } } for (int i = 0; i < c3_nlp; i++) if (c3_lp[i].nhuom >= 0) c3_lp[i].m = c3_kn + c3_nm[c3_lp[i].nhuom].ra;
    c3_chay(c3_viec_nhuom, c3_nnv); c3_chay(c3_viec_nguoi, (c3_ra.h + C3_BNG - 1) / C3_BNG);
}
/* ================================================================== sung nam duoi dat (Java gui hieu ung loai 11: kieu = loai sung, x y z = cho nam, r = 1 neu la khau dang doi duoc, s = ma).
 * Khau that (c3_mh 40..43) to gap 1.75, nga nghieng tren mat dat theo do doc ; bong tiep dat, quang nhat cung mau tia, vet sang mong bay len, thinh thoang loe mot diem o nong. */
#define C3_NSD 160
#define C3_SDL 1.75f
static struct { float x, y, z, xa, f[3], n[3]; c3m r; int loai, chon; uint32_t s; } c3_sd[C3_NSD]; static int c3_nsd;
static struct { int co; float thap, giua, dau; } c3_sdm[4];      /* moi loai: diem thap nhat theo phap tuyen dat, giua va dau nong theo truc sung (met) */
/* khau o xa: ban gon cua mo hinh (gop dinh nam chung mot o luoi 3 cm / 7 cm), dung 1 lan. Khau gan (duoi 12 m) van ve du net */
static struct { c3dinh *v; uint16_t *t; c3nhom h[8]; int nv, nt, nh; } c3_sdl[4][2];
static void c3_sd_bo(void) { for (int l = 0; l < 4; l++) { c3_sdm[l].co = 0; for (int k = 0; k < 2; k++) { free(c3_sdl[l][k].v); free(c3_sdl[l][k].t); memset(&c3_sdl[l][k], 0, sizeof c3_sdl[l][k]); } } }
static void c3_sd_gon(int l, int k, int o) {
    const c3mh *m = &c3_mh[C3_SUNG + l]; int nt = 0, nv = 0, n3 = 0; if (m->nh > 8) return; for (int i = 0; i < m->nh; i++) n3 += (int)m->h[i].so * 3; c3dinh *V = (c3dinh *)malloc((size_t)(n3 + 1) * sizeof(c3dinh)); uint16_t *T = (uint16_t *)malloc((size_t)(n3 + 1) * 2); if (!V || !T) { free(V); free(T); return; }
    for (int i = 0; i < m->nh; i++) {
        const c3nhom *b = m->h + i; const uint16_t *t = m->t + b->dau * 3; int v0 = nv, dau = nt; for (uint32_t j = 0; j < b->so; j++, t += 3) { int q[3]; for (int e = 0; e < 3; e++) { const c3dinh *d = m->v + t[e]; int a = (d->p[0] + 20000) / o, c = (d->p[1] + 20000) / o, f = (d->p[2] + 20000) / o, r = v0; while (r < nv && ((V[r].p[0] + 20000) / o != a || (V[r].p[1] + 20000) / o != c || (V[r].p[2] + 20000) / o != f)) r++; if (r == nv) V[nv++] = *d; q[e] = r; }
            if (q[0] != q[1] && q[1] != q[2] && q[0] != q[2]) { T[nt * 3] = (uint16_t)q[0]; T[nt * 3 + 1] = (uint16_t)q[1]; T[nt * 3 + 2] = (uint16_t)q[2]; nt++; } }
        c3_sdl[l][k].h[i] = *b; c3_sdl[l][k].h[i].dau = (uint32_t)dau; c3_sdl[l][k].h[i].so = (uint32_t)(nt - dau);
    }
    c3_sdl[l][k].v = V; c3_sdl[l][k].t = T; c3_sdl[l][k].nv = nv; c3_sdl[l][k].nt = nt; c3_sdl[l][k].nh = m->nh;
}
static const float C3_SDN[2] = {.927f, .375f};                  /* cos, sin cua goc nga: truc ngang cua sung ngua len troi, truc dung nga ra */
/* do cao mat dat DANG VE (luoi tam giac, theo co luoi cua manh do) : khau sung va bong nam sat dat, khong chim khong lo lung */
static float c3_sd_cao(float x, float z) { int i = (int)(x * .025f), j = (int)(z * .025f); i = i < 0 ? 0 : i > 15 ? 15 : i; j = j < 0 ? 0 : j > 15 ? 15 : j; int b = c3_lod[j * 16 + i]; return c3_cao_luoi(x, z, b < 1 ? 1 : b); }
/* mat cho khau thu i nam: mat dat dang ve, hoac mat cau (Java gui do cao cho dung: cao hon dat ro la dang o tren cau - truoc day sung tren cau bi ve chim duoi day song) */
static float c3_sd_nen(int i) { float y = c3_sd_cao(c3_sd[i].x, c3_sd[i].z); return c3_sd[i].y > y + .22f ? c3_sd[i].y + .02f : y; }
/* mieng tron nam tren dat (cau > -90: phang o do cao nay): (fx fz) = truc doc, rd = nua dai, rn = nua ngang */
static void c3_sd_dat(float x, float z, float cau, float fx, float fz, float rd, float rn, float nang, int kieu, float cr, float cg, float cb, float a) {
    if (a <= .004f) return; float l = sqrtf(fx * fx + fz * fz) + 1e-6f; fx /= l; fz /= l; c3v V[9]; for (int k = 0; k < 9; k++) { float u = (float)(k % 3 - 1), v = (float)(k / 3 - 1), X = x + fz * u * rn + fx * v * rd, Z = z - fx * u * rn + fz * v * rd; c3_nhin(&V[k], X, (cau > -90 ? cau : c3_sd_cao(X, Z)) + nang, Z); V[k].u = u * .49f + .5f; V[k].v = v * .49f + .5f; c3_mauv(&V[k], cr, cg, cb, a, V[k].z); }
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { static const int W4[4] = {0, 1, 4, 3}; c3hat *h; float zt = 0; int sau = 0; for (int k = 0; k < 4; k++) { float d = V[j * 3 + i + W4[k]].z; zt += d; sau += d < C3_GAN; } if (sau == 4 || !(h = c3_hat())) continue; for (int k = 0; k < 4; k++) h->v[k] = V[j * 3 + i + W4[k]]; h->d = zt * .25f + (kieu == V_TRON ? .02f : 0); h->tex = T_SANG; h->kieu = (uint8_t)(kieu | 8); }
}
static void c3_sd_them(const c3hu *E) {
    int l = E->kieu & 3; const c3mh *m = &c3_mh[C3_SUNG + l]; if (c3_nsd >= C3_NSD || !m->nv) return;
    if (!c3_sdm[l].co) { float a = 9, b = -9, t = 9, k = C3_SDL / 400; for (int i = 0; i < m->nv; i++) { const int16_t *p = m->v[i].p; float h = (p[0] * C3_SDN[0] + p[1] * C3_SDN[1]) * k, z = p[2] * k; if (h < t) t = h; if (z < a) a = z; if (z > b) b = z; } c3_sdm[l].thap = t; c3_sdm[l].giua = (a + b) * .5f; c3_sdm[l].dau = b; c3_sd_gon(l, 0, 7); c3_sd_gon(l, 1, 16); c3_sdm[l].co = 1; }
    int i = c3_nsd++; uint32_t s = E->s * 2654435761u + 40503u; float q = c3_nn(&s) * 6.2831853f, x = E->x, z = E->z, h = .45f, dx = x - K.C[0], dz = z - K.C[2];
    float n[3] = {c3_cao_luoi(x - h, z, 1) - c3_cao_luoi(x + h, z, 1), 2 * h, c3_cao_luoi(x, z - h, 1) - c3_cao_luoi(x, z + h, 1)}; if (E->y > c3_cao_luoi(x, z, 1) + .22f) n[0] = n[2] = 0; /* tren cau: nam ngang */ c3_chuanh(n); float f[3] = {sinf(q), 0, cosf(q)}, d = c3_dot(f, n), g[3]; for (int k = 0; k < 3; k++) f[k] -= n[k] * d; c3_chuanh(f); c3_cheo(n, f, g);       /* n, f, g = ngang */
    c3_sd[i].x = x; c3_sd[i].y = E->y; c3_sd[i].z = z; c3_sd[i].loai = l; c3_sd[i].chon = E->r > .5f; c3_sd[i].s = s; c3_sd[i].xa = sqrtf(dx * dx + dz * dz); memcpy(c3_sd[i].f, f, 12); memcpy(c3_sd[i].n, n, 12);
    for (int k = 0; k < 3; k++) { c3_sd[i].r.c[0][k] = n[k] * C3_SDN[0] - g[k] * C3_SDN[1]; c3_sd[i].r.c[1][k] = n[k] * C3_SDN[1] + g[k] * C3_SDN[0]; c3_sd[i].r.c[2][k] = f[k]; }      /* truc x, y, z cua khau sung trong the gioi */
}
static int c3_sd_che(float x, float z) { for (int i = 0; i < c3_nsd; i++) { float a = c3_sd[i].x - x, b = c3_sd[i].z - z; if (c3_sd[i].xa < 32 && a * a + b * b < 1.15f) return 1; } return 0; }
static void c3_sd_ve(int l, int i) {
    int lo = c3_sd[i].loai, gon = c3_sd[i].xa < 12 ? -1 : c3_sd[i].xa < 26 ? 0 : 1; c3mh mg = c3_mh[C3_SUNG + lo]; const c3mh *m = &mg; if (gon >= 0 && c3_sdl[lo][gon].nv) { mg.nv = c3_sdl[lo][gon].nv; mg.nh = c3_sdl[lo][gon].nh; mg.v = c3_sdl[lo][gon].v; mg.t = c3_sdl[lo][gon].t; mg.h = c3_sdl[lo][gon].h; } const c3m *r = &c3_sd[i].r; const float *N = c3_sd[i].n, *F = c3_sd[i].f; float h = -c3_sdm[lo].thap - .012f, gi = c3_sdm[lo].giua, X = c3_sd[i].x + N[0] * h - F[0] * gi, Y = c3_sd_nen(i) + N[1] * h - F[1] * gi, Z = c3_sd[i].z + N[2] * h - F[2] * gi;
    if (!c3_thay(c3_sd[i].x, c3_sd[i].y + .2f, c3_sd[i].z, .8f)) return; c3kho *q = &c3_kho[l]; c3nhap *hh = &c3_nh[l]; int n = m->nv, g0 = q->nv, bong = K.coBong && c3_trong_bong(X, Y, Z, .8f); if (g0 + n + 100 > q->mv) return;
    float k = C3_SDL / 400; c3f4 M4[3], T = C3_COT(X - K.C[0], Y - K.C[1], Z - K.C[2]); float N3[3], NY[3]; for (int c = 0; c < 3; c++) { const float *a = r->c[c]; c3f4 u = C3_COT(a[0] * k, a[1] * k, a[2] * k); M4[c] = u; N3[c] = (a[0] * C3_NANG[0] + a[1] * C3_NANG[1] + a[2] * C3_NANG[2]) / 127; NY[c] = a[1] / 127; }
    c3v bv; c3_toaBong(&bv, c3_sd[i].x, c3_sd[i].y + .25f, c3_sd[i].z); float f0 = c3_mu(c3_sd[i].xa) * 64, sg = 9600 * (1 + .12f * c3_sd[i].chon); const c3dinh *v = m->v; c3v *o = q->v + g0;
    for (int e = 0; e < n; e++, v++, o++) { c3f4 p = T + M4[0] * (float)v->p[0] + M4[1] * (float)v->p[1] + M4[2] * (float)v->p[2]; o->x = p[0]; o->y = p[1]; o->z = p[2]; o->u = v->uv[0] * (1.0f / 1024); o->v = v->uv[1] * (1.0f / 1024); o->s = bv.s; o->t = bv.t; o->d = bv.d + 40; o->f = f0; float nl = N3[0] * v->n[0] + N3[1] * v->n[1] + N3[2] * v->n[2], t = (NY[0] * v->n[0] + NY[1] * v->n[1] + NY[2] * v->n[2]) * .5f + .5f; nl = nl < 0 ? 0 : nl; for (int j = 0; j < 3; j++) { float A = (c3_mt_duoi[j] + (c3_mt_tren[j] - c3_mt_duoi[j]) * t) * sg, B = A + c3_mau_nang[j] * nl * sg; o->a[j] = A; o->n[j] = B > 16440 ? 16440 : B; } }
    q->nv += n; c3_chieu_luoi(q, g0, n, hh); for (int e = 0; e < m->nh; e++) { const c3nhom *b = m->h + e; const uint16_t *t = m->t + b->dau * 3; if (b->hai & 2) for (uint32_t j = 0; j < b->so * 3; j++) { c3v *w = q->v + g0 + t[j]; for (int c = 0; c < 3; c++) w->a[c] = w->n[c] = 11500; } for (uint32_t j = 0; j < b->so; j++, t += 3) c3_tg(q, hh, g0, t[0], t[1], t[2], V_DAC, b->tex, b->tex, bong, b->hai & 1); }
}
/* bong tiep dat, quang nhat, vet sang bay len, loe o nong */
static void c3_hu_sd(void) {
    for (int i = 0; i < c3_nsd; i++) {
        float xa = c3_sd[i].xa, x = c3_sd[i].x, y = c3_sd_nen(i), z = c3_sd[i].z, cau = y > c3_sd_cao(x, z) + .1f ? y : -99, a = 1 - c3_em(52, 78, xa); if (a <= 0 || !c3_thay(x, y + .8f, z, 1.6f)) continue; const float *m = c3_ms[c3_sd[i].loai], *F = c3_sd[i].f; int ch = c3_sd[i].chon; uint32_t s = c3_sd[i].s; float ph = c3_nn(&s), nh = .82f + .18f * sinf(K.t * 2.1f + ph * 6.28f);
        if (xa < 46) { float d = (c3_sdm[c3_sd[i].loai].dau - c3_sdm[c3_sd[i].loai].giua) * 1.55f, r = ch ? 1.3f : .80f + .65f * c3_em(4, 14, xa); c3_sd_dat(x, z, cau, F[0], F[2], r, r, .05f, V_CONG, m[0], m[1], m[2], (ch ? .60f : .36f) * nh * a); c3_sd_dat(x, z, cau, F[0], F[2], d, .62f, .06f, V_TRON, .02f, .025f, .03f, .85f * a); }
        float lon = 1 + .018f * xa, A[3] = {x, y + .12f, z}, B[3] = {x, y + (ch ? 2.0f : 1.5f) + .012f * xa, z}; c3_dai(A, B, .26f * lon, .10f * lon, .5f, .5f, T_TIA, V_CONG, m[0], m[1], m[2], (ch ? .34f : .22f * c3_em(5, 12, xa)) * nh * a, 0);      /* vet sang de thay tu xa: toi gan thi tat dan */
        float k = K.t * .30f + ph; k -= floorf(k); if (k < .10f) { float e = sinf(k * 31.4159f), d = c3_sdm[c3_sd[i].loai].dau - c3_sdm[c3_sd[i].loai].giua - .06f; c3_dom(x + F[0] * d, y + F[1] * d + .16f, z + F[2] * d, .24f * e * lon, k * 9, T_TOE, V_CONG, 1.25f, 1.2f, 1.05f, e * .8f * a); }
    }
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
    c3_sd_bo();
    for (int i = 0; i < C3_NTEX; i++) { for (int k = 0; k < 13; k++) { free(c3_tex[i].m[k]); c3_tex[i].m[k] = 0; } } for (int k = 0; k < 13; k++) { free(c3_nen.m[k]); c3_nen.m[k] = 0; } memset(&c3_troi, 0, sizeof c3_troi);
    for (int i = 0; i < C3_NMH; i++) { free(c3_mh[i].h); memset(&c3_mh[i], 0, sizeof c3_mh[i]); } for (int i = 0; i < C3_NNV; i++) { free(c3_ng[i].h); memset(&c3_ng[i], 0, sizeof c3_ng[i]); }
    for (int i = 0; i < C3_NAV; i++) { for (int f = 0; f < H_HET; f++) c3_hinh_bo(&c3_avt[i].h[f]); c3_hinh_bo(&c3_avt[i].c); memset(&c3_avt[i], 0, sizeof c3_avt[i]); }
    c3_hinh_bo(&c3_bmo); free(c3_bong); c3_bong = 0; free(c3_vaty); c3_vaty = 0; free(c3_ov); c3_ov = 0; for (int i = 0; i < C3_NL; i++) { c3kho *q = &c3_kho[i]; free(q->v); free(q->t); free(q->kh); free(q->bv); memset(q, 0, sizeof *q); }
    free(K.px); free(K.zb); free(K.ph); free(K.zh); free(K.bd); free(K.bdT); free(c3_bdM); c3_bdM = 0; c3_bmc = 0; memset(&K, 0, sizeof K); free(c3_px2); c3_px2 = 0; c3_px2n = 0; free(c3_hang); c3_hang = 0; c3_hangn = 0; for (int i = 0; i < c3_ngoi; i++) free(c3_goi_[i]); c3_ngoi = 0; memset(c3_ct5, 0, sizeof c3_ct5); memset(c3_vai, 0, sizeof c3_vai); memset(c3_q, 0, sizeof c3_q); c3_da_nap = 0; c3_nds2 = c3_nhu = c3_nsd = 0; c3_vat = 0; c3_nvat = 0;
}
static void c3_chieu_diem(float x, float y, float z, float lw, float lh, int32_t *o) {
    c3v v; c3_nhin(&v, x, y, z); if (v.z < .3f) { o[0] = -9999; o[1] = 0; o[2] = c3_bi(v.z); return; } float sx = (K.cx + v.x * K.F / v.z) * lw / K.W, sy = (K.cy - v.y * K.F / v.z) * lh / K.H; o[0] = (int)(sx < -9000 ? -9000 : sx > 9000 ? 9000 : sx); o[1] = (int)(sy < -9000 ? -9000 : sy > 9000 ? 9000 : sy); o[2] = c3_bi(v.z);
}
/* so xau (NaN, vo cuc, qua lon) -> bo, khong de sap / treo */
static int c3_tot(const int32_t *q, int n, float m) { for (int i = 0; i < n; i++) { float f = c3_fl(q[i]); if (!(f > -m && f < m)) return 0; } return 1; }
/* a: n so nguyen ; vung ve (diem anh that) x0 y0 w h trong dich ; k = diem that / logic. Tra ve 1 neu da ve */
#ifdef J2N_GL
int plat_xoay(int ngang);          /* platform.h */
static int g3_co_hinh(int t); static int g3_san(void); static int g3_ve_canh(int32_t *a, int x0, int y0, int w, int h, int pw, int ph); static int g3_lenh_phu(int32_t *a, int n); static void g3_bo_het(void); static int g3_nhip(void);
#else
#define g3_co_hinh(t) 0
#define g3_san() 0
#define g3_ve_canh(a, x, y, w, h, pw, ph) 0
#define g3_lenh_phu(a, n) ((a)[0] = 0)
#define g3_bo_het() ((void)0)
#define g3_nhip() 1
static void g3_dang(int id, c3vai *S) { (void)id; (void)S; }
#endif
#ifdef J2N_G3THU
static const void *c3_goc; static int c3_gocn;          /* g3thu.c: mang lenh goc cua khung nay */
#endif
static int c3_lenh(int32_t *a, int n, uint32_t *px, int stride, int x0, int y0, int w, int h, int k, int ph) {
    if (n < 4) return 0;
    if (a[0] == 1) { int len = a[1]; if (len <= 0 || (len + 3) / 4 + 2 > n || c3_ngoi >= 4) return 0; uint8_t *g = (uint8_t *)malloc((size_t)len + 16); memcpy(g, a + 2, (size_t)len); c3_goi_[c3_ngoi++] = g; a[0] = c3_nap(g, (size_t)len); if (!a[0]) c3_bo_het(); return a[0]; }
    if (a[0] == 4) { g3_bo_het(); c3_bo_het(); return 1; }
    if (a[0] == 11) { for (int y = y0; px && y < y0 + h; y++) memset(px + (size_t)y * stride + x0, 0, (size_t)w * 4); return 1; }      /* ban 78: xoa anh nhap thanh trong suot */
    if (a[0] >= 5 && a[0] <= 9 || a[0] == 12 || a[0] == 13) return g3_lenh_phu(a, n);          /* 13: so do toc do, g3baocao.h */
#ifdef J2N_GL
    if (a[0] == 10) return plat_xoay(a[1]);          /* {10, 1 / 0}: app man doc xoay ngang / tra ve man doc */
#endif
    if (a[0] != 2 || !c3_da_nap || w < 16 || h < 16) return 0;
#ifdef J2N_G3THU
    c3_goc = a; c3_gocn = n;
#endif
    double t0 = c3_gio(); int ne = a[1], nh = a[2], np = a[20], e0 = 24, h0 = e0 + ne * 16, p0 = h0 + nh * 13; if (ne < 0 || nh < 0 || np < 0 || ne > C3_NVAI || nh > 4096 || np > 4096 || p0 + np * 3 > n || !c3_tot(a + 4, 16, 1e5f)) return 0;
    /* co ve: theo suc may. Man doc / vung nho: khong lon hon diem anh that */
    int W = c3_rong_ve, H; if (w < h) { H = c3_rong_ve; if (H > h) H = h; W = (int)((int64_t)H * w / h); } else { if (W > w) W = w; H = (int)((int64_t)W * h / w); } if (H > 1400) H = 1400; W &= ~1; H &= ~1; if (W < 8 || H < 8) return 0;
    c3_sanh = a[3] & 1; c3_nsd = 0; c3_dt = c3_fl(a[11]); if (c3_dt < .001f) c3_dt = .001f; if (c3_dt > .1f) c3_dt = .1f; c3_nds2 = 0; for (int i = 0; i < C3_NVAI; i++) c3_vai[i].song = 0;
    for (int i = 0; i < ne; i++) { const int32_t *q = a + e0 + i * 16; int id = q[0]; if (id < 0 || id >= C3_NVAI || c3_vai[id].song) continue; if (!c3_tot(q + 6, 3, 1e5f) || !c3_tot(q + 9, 7, 1e12f)) { a[e0 + i * 16] = -1; continue; } c3vai *S = &c3_vai[id]; S->song = 1; S->loai = q[1]; if (S->loai < 100 && (S->loai < 0 || S->loai >= 24)) S->loai = 2; S->tex = q[2]; if (S->loai < 100 && (S->tex < 0 || S->tex >= C3_NTEX || !c3_tex[S->tex].m[0] && !g3_co_hinh(S->tex))) S->tex = -1; S->sung = q[3] > 3 ? -1 : q[3]; if (S->tt != q[4]) S->tt = q[4]; S->tam = q[5] >> 1 & 1; if (q[5] & 1) { S->moi = 1; c3_q[id].co = 0; S->khan = S->khan2 = S->nghieng = S->toc = S->toc2 = S->pha = S->giat = 0; S->gt2 = c3_fl(q[9]); } S->x = c3_fl(q[6]); S->y = c3_fl(q[7]); S->z = c3_fl(q[8]); S->ngam = c3_fl(q[9]); S->doc = c3_fl(q[10]); S->tg = c3_fl(q[11]); S->co = c3_fl(q[12]); S->ban = c3_fl(q[13]); S->gt = c3_fl(q[14]); S->wngam = c3_fl(q[15]); c3_dsv[c3_nds2++] = id; }
    c3_nhu = 0; for (int i = 0; i < nh && c3_nhu < 256; i++) { const int32_t *q = a + h0 + i * 13; if (!c3_tot(q + 4, 8, 1e5f) || q[1] < 0) continue; c3hu *E = &c3_hu[c3_nhu++]; E->loai = q[0]; E->kieu = q[1]; E->cho = q[2]; E->mau = (uint32_t)q[3]; E->x = c3_fl(q[4]); E->y = c3_fl(q[5]); E->z = c3_fl(q[6]); E->x2 = c3_fl(q[7]); E->y2 = c3_fl(q[8]); E->z2 = c3_fl(q[9]); E->r = c3_fl(q[10]); E->t = c3_fl(q[11]); E->s = (uint32_t)q[12]; if (E->loai == 11) { c3_nhu--; c3_sd_them(E); } }
    c3_bo.x = c3_fl(a[15]); c3_bo.z = c3_fl(a[16]); c3_bo.r = c3_fl(a[17]); c3_bo.co = c3_bo.r > 0; c3_dau_mau = c3_fl(a[18]); c3_ngoaibo = c3_fl(a[19]); K.xa = 1; K.muc = c3_rong_ve < 900 ? 1 : 0;
    c3_tam_y = a[21] >= 200 && a[21] <= 800 ? a[21] * .001f : .5f;
    int gpu = 0; if (g3_san()) { gpu = g3_ve_canh(a, x0, y0, w, h, stride, ph); if (gpu && dl_xin) dl_xin = 2; else if (gpu) for (int y = y0; y < y0 + h; y++) memset(px + (size_t)y * stride + x0, 0, (size_t)w * 4); W = K.W ? K.W : W; H = K.H ? K.H : H; }
    if (!gpu) c3_khung(W, H, c3_fl(a[4]), c3_fl(a[5]), c3_fl(a[6]), c3_fl(a[7]), c3_fl(a[8]), c3_fl(a[9]), c3_fl(a[10]), c3_fl(a[12]), c3_fl(a[13]), c3_fl(a[14])); if (!gpu) { c3_hau(px, stride, x0, y0, w, h); c3_ve_nguoi(); }
    float lw = (float)w / k, lh = (float)h / k; for (int i = 0; i < ne; i++) { int32_t *q = a + e0 + i * 16; int id = q[0]; if (id < 0 || id >= C3_NVAI) continue; const c3vai *S = &c3_vai[id]; float cao = S->loai >= 100 ? (S->tt == D_CHET || S->tt == 6 ? .5f : (gpu ? 1.62f : S->tex >= 0 && S->tex < C3_NAV && c3_avt[S->tex].co ? c3_avt[S->tex].cao * C3_DL + .16f : 1.75f)) : c3_ng[S->loai].y1 + .3f; c3_chieu_diem(S->x, S->y + cao, S->z, lw, lh, q + 6); }
    for (int i = 0; i < np; i++) { int32_t *q = a + p0 + i * 3; c3_chieu_diem(c3_fl(q[0]), c3_fl(q[1]), c3_fl(q[2]), lw, lh, q); }
    /* tu chinh co ve: may yeu -> ve nho hon ; may khoe -> net hon */
    if (gpu) { a[21] = W; a[22] = c3_bi((float)(c3_gio() - t0)); a[23] = g3_nhip(); return 1; }
    double ms = c3_gio() - t0; c3_ms_tb = c3_ms_tb <= 0 ? (float)ms : c3_ms_tb * .92f + (float)ms * .08f; c3_dem_kh++; if (c3_dem_kh - c3_doi_luc > 45) { if (c3_ms_tb > 27 && c3_rong_ve > 560) { c3_rong_ve -= 160; if (c3_rong_ve < 560) c3_rong_ve = 560; K.muc = c3_rong_ve < 900 ? 1 : 0; c3_doi_luc = c3_dem_kh; c3_ms_tb *= .8f; } else if (c3_ms_tb < 12 && c3_rong_ve < 1280 && c3_dem_kh - c3_doi_luc > 240) { c3_rong_ve += 80; K.muc = c3_rong_ve < 900 ? 1 : 0; c3_doi_luc = c3_dem_kh; } }
    a[21] = W; a[22] = c3_bi(c3_ms_tb); a[23] = c3_dem[1]; return 1;
}
