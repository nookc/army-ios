/*
 * nengach.c - ban 79: NEN GACH cua ban do ngoai troi. May chu gui 1 goi hinh (nen lap 96 x 96 diem x6, mat na net sang cua gach, ban do so vien, hinh song duoi nen),
 * lop NenGach.java dua vao day qua Graphics.drawRGB(a, NG_MA, ...) voi a[0] = lenh:
 *   1 nap phan: a[1] loai, a[2] rong, a[3] cao, a[4] so byte / so diem, a[5..] du lieu      9 xoa ban dang nap     10 dung ban vua nap
 *   2 dau khung: xem ng_khung        3 ve 1 o 24 x 24: a[1] x, a[2] y (ban do), a[3] kieu (0 giua, 1 mep duoi co bo via)       4 hat bay sau khi ve nen
 *   5 bo het         6 hoi: a[1] = 1 neu ve duoc         7 tone cua co quanh nen (ngco.c): a[1..3] mau, a[4] do dam
 * Ket qua ghi vao a[4] (lenh 3: 1 = da ve). Tat ca chay o luong ve.
 * Ban 78 tung lam gach nho len ha xuong (ngnoi.c): quan tri che "bien dang gach", BO. Gach phai nam yen, chi hinh ben duoi chuyen dong (ngrong.c).
 */
#define NG_MA 0x4E470000
#define NG_R 26                 /* ban kinh vung sang duoi chan (diem logic, chieu ngang) */
#define NG_F 56                 /* so dia tron + bui sen + khoang trong toi da 1 ban do */
#define NG_C 14                 /* so ca toi da */
#define NG_COT 200              /* so cot o toi da cua 1 ban do (ban 88: khu rong 132 cot, truoc la 96) */

typedef struct { uint8_t *b; int n, w, h; } ng_b;
typedef struct {
    int co, kieu, nuoc, ca, manh, ck, bx, by, hat, mat, qn, qt, nc;
    float r1;
    int m1[3], m2[3], h1[3], h2[3], t1[3], t2[3], ms[8][3];
    ng_b so, rg[3];             /* ban 79: ban do so vien 8 bit ; hinh song duoi nen (ngrong.c): JPEG do sang, 3 byte moi diem {do trong, vat lieu, -}, tham so */
    ng_b jpg[3], mn[3], sp[5];  /* jpg: byte nen ; mn: 3 byte moi diem (net, mang, pha) x4 ; sp: ARGB x4 (0-1 la sen, 2-4 ca) */
} ng_nguon;

static inline uint32_t ng_cong(uint32_t d, uint64_t s);
static inline uint32_t ng_bam(uint32_t a);
static inline int ng_du(int a, int n);
static void ng_nhoe(float *a, int w, int h, float s, int cuon);
typedef struct ng_dich ng_dich;
typedef struct ng_hinh ng_hinh;
static void ng_thu(const uint8_t *s, int sw, int sh, int nk, uint8_t *d, int dw, int dh);
#include "gop8.h"
#define NG_GO_KIEU
#include "nggo.c"
#undef NG_GO_KIEU
#define RG_KIEU
#include "ngrong.c"
#undef RG_KIEU
struct ng_dich {
    ng_go go; rg_dl rg;
    int k, dem, ban, buoc;      /* he so, dem, so hieu nguon, dang dung toi phan nao (NG_XONG = du) */
    uint32_t *nen;              /* 96k x 96k */
    uint32_t *g;                /* o lap: mang (bit 31) | pha cua quang / 2 (7 bit) | net << 16 | quang << 8 | pha cua net */
    uint32_t *sen[2];
    uint8_t *bk;                /* bang khoang cach 0..255 trong hinh bau duc ban kinh NG_R */
};
#define NG_XONG 99

struct ng_hinh { int x, y, loai, lech_x, lech_y; };       /* loai 1 dia tron (ngrong.c ve), 2-3 cum la sen noi, 4 khoang trong giua loi di (x = mep trai, y = be ngang) cho hinh dung yen */
typedef struct { float x, y, c, s, pha; int m; } ng_ca;

static int ng_muc;               /* 0 du hieu ung ; 1, 2 bot dan khi may yeu (xem ng_do_khung) */
static ng_nguon ng_s, ng_s2;
static ng_dich ng_d, ng_d2;
static int ng_ban;
static struct {
    int dung /* ban 80: nen dung yen, hinh duoi nen van con nhung khong chuyen dong */; int k, dem, dat /* bo o rieng: canh nen la cat / dat, khong phai co */, ox, oy, nh, nc, nr, nca, ncol, y0, y1, ban_w;
    int64_t t;
    uint64_t l[256], q[256];
    ng_hinh h[NG_F];
    ng_ca c[NG_C];
    int cx[24], cy[24], rx[32], ry[32], ra[32];
    uint64_t lc[256], lr[32][256];
    uint32_t co[NG_COT] /* o co */, cot[NG_COT], via[NG_COT];  /* cot ban do: bit r = hang r la gach ; via: o gach do co bo via o mep duoi */
    int nuoc_n[2], nuoc_t[2];
    int lan_y, lan_s;           /* loi di chinh cho hinh song duoi nen: hang giua (diem game), co (phan tram) ; 0 = khong co */
    int lan_c[NG_COT];              /* tam loi di tai tung cot, 1/16 diem (ban 79: giua mat nen nhin thay cua dung cho do) */
} ng;

#include "nggo.c"
#include "ngrong.c"

/* ban 83: net cua man co luc khac net cua bo hinh nen dang co: do hoa Thuong (gfx_hdk = 0) ve man x1 hay x3 tuy khung truoc co hinh net cao hay khong ; may net cao dong nguoi thi ha x6 -> x4 roi len lai.
 * Truoc day cu doi net la dung lai bo hinh tu dau, trong luc do hien nen xam cu: nhay nen (quan tri 29/12 15:23). Nay bo dang co van dung tiep qua man nhap (ng_th) toi khi bo moi dung xong.
 * Do hoa Thuong: ban do co nen moi thi giu luon man x3 cho net khong doi qua doi lai ; may ve khong kip (ng_thap) thi giu bo x1, man x1 hay x3 nen van nhin nhu nhau */
static tgt ng_th; static int ng_lech, ng_thap, ng_tsl, ng_nghi; static uint32_t *ng_tp, *ng_tg; static size_t ng_tn; static int *ng_tx; static int ng_txn; static float ng_tv = 8; static double ng_tdau; static double ng_dong(void);

static void ng_bo_nguon(ng_nguon *s) {
    for (int i = 0; i < 3; i++) { free(s->jpg[i].b); free(s->mn[i].b); }
    for (int i = 0; i < 5; i++) free(s->sp[i].b);
    free(s->so.b); for (int i = 0; i < 3; i++) free(s->rg[i].b);
    memset(s, 0, sizeof *s);
}
static void ng_bo_dich(ng_dich *d) {
    free(d->nen); free(d->g); free(d->sen[0]); free(d->sen[1]); free(d->bk);
    ng_go_bo(&d->go); rg_bo(&d->rg);
    memset(d, 0, sizeof *d);
}

/* thu / phong n kenh 8 bit ve dw x dh: thu = trung binh dien tich, phong = noi suy 2 chieu */
static void ng_thu(const uint8_t *s, int sw, int sh, int nk, uint8_t *d, int dw, int dh) {
    if (sw == dw && sh == dh) { memcpy(d, s, (size_t)sw * sh * nk); return; }
    float *t = (float *)malloc(sizeof(float) * (size_t)dw * sh * nk), *w = (float *)malloc(sizeof(float) * (size_t)dw * nk);
    if (!t || !w) { free(t); free(w); memset(d, 0, (size_t)dw * dh * nk); return; }
    float fx = (float)sw / dw, fy = (float)sh / dh;
    for (int x = 0; x < dw; x++) {
        float a = x * fx, b = a + fx;
        if (fx < 1) { a = (x + .5f) * fx - .5f; }
        for (int y = 0; y < sh; y++) {
            const uint8_t *p = s + (size_t)y * sw * nk;
            float *o = t + ((size_t)y * dw + x) * nk;
            for (int c = 0; c < nk; c++) {
                float v = 0;
                if (fx < 1) {
                    int i = (int)floorf(a), i1 = i + 1; float f = a - i;
                    if (i < 0) i = 0; if (i1 > sw - 1) i1 = sw - 1; if (i > sw - 1) i = sw - 1;
                    v = p[i * nk + c] * (1 - f) + p[i1 * nk + c] * f;
                } else {
                    int i0 = (int)a, i1 = (int)ceilf(b - 1e-4f); if (i1 > sw) i1 = sw;
                    for (int i = i0; i < i1; i++) { float l = i > a ? i : a, r = i + 1 < b ? i + 1 : b; if (r > l) v += p[i * nk + c] * (r - l); }
                    v /= fx;
                }
                o[c] = v;
            }
        }
    }
    for (int y = 0; y < dh; y++) {
        float a = y * fy, b = a + fy;
        if (fy < 1) {
            a = (y + .5f) * fy - .5f; int i = (int)floorf(a), i1 = i + 1; float f = a - i;
            if (i < 0) i = 0; if (i1 > sh - 1) i1 = sh - 1; if (i > sh - 1) i = sh - 1;
            const float *p = t + (size_t)i * dw * nk, *q = t + (size_t)i1 * dw * nk;
            for (int x = 0; x < dw * nk; x++) d[(size_t)y * dw * nk + x] = (uint8_t)(p[x] * (1 - f) + q[x] * f + .5f);
        } else {
            for (int x = 0; x < dw * nk; x++) w[x] = 0;
            int i0 = (int)a, i1 = (int)ceilf(b - 1e-4f); if (i1 > sh) i1 = sh;
            for (int i = i0; i < i1; i++) {
                float l = i > a ? i : a, r = i + 1 < b ? i + 1 : b, g = (r - l) / fy; const float *p = t + (size_t)i * dw * nk;
                if (g > 0) for (int x = 0; x < dw * nk; x++) w[x] += p[x] * g;
            }
            for (int x = 0; x < dw * nk; x++) d[(size_t)y * dw * nk + x] = (uint8_t)(w[x] + .5f > 255 ? 255 : w[x] + .5f);
        }
    }
    free(t); free(w);
}

/* nhoe hop 3 lan (gan Gauss) ; cuon = 1: noi vong 4 phia */
static void ng_nhoe(float *a, int w, int h, float s, int cuon) {
    int r = (int)(s * .98f + .5f); if (r < 1) r = 1;
    int n = w > h ? w : h; float *t = (float *)malloc(sizeof(float) * (size_t)n); if (!t) return;
    float m = 1.f / (2 * r + 1);
    for (int lan = 0; lan < 3; lan++) {
        for (int y = 0; y < h; y++) {
            float *p = a + (size_t)y * w, v = 0;
#define NG_L(i, n) (cuon ? ((i) % (n) + (n)) % (n) : (i) < 0 ? 0 : (i) >= (n) ? (n) - 1 : (i))
            for (int i = -r; i <= r; i++) v += p[NG_L(i, w)];
            for (int x = 0; x < w; x++) { t[x] = v * m; v += p[NG_L(x + r + 1, w)] - p[NG_L(x - r, w)]; }
            memcpy(p, t, sizeof(float) * (size_t)w);
        }
        for (int x = 0; x < w; x++) {
            float *p = a + x, v = 0;
            for (int i = -r; i <= r; i++) v += p[(size_t)NG_L(i, h) * w];
            for (int y = 0; y < h; y++) { t[y] = v * m; v += p[(size_t)NG_L(y + r + 1, h) * w] - p[(size_t)NG_L(y - r, h) * w]; }
            for (int y = 0; y < h; y++) p[(size_t)y * w] = t[y];
        }
    }
    free(t);
}

static uint32_t *ng_anh(const ng_b *j, int w, int h, int dem) {
    if (!j->b) return 0;
    int sw, sh, c; unsigned char *p = stbi_load_from_memory(j->b, j->n, &sw, &sh, &c, 3);
    if (!p) return 0;
    uint8_t *q = (uint8_t *)malloc((size_t)w * h * 3); uint32_t *o = (uint32_t *)malloc((size_t)w * h * 4);
    if (q && o) {
        ng_thu(p, sw, sh, 3, q, w, h);
        int nr = dem ? 141 : 256, ngg = dem ? 156 : 256, nb = dem ? 205 : 256;      /* ban dem: toi va xanh hon, anh sang cua hinh chim van nguyen */
        for (size_t i = 0; i < (size_t)w * h; i++) o[i] = 0xFF000000u | (uint32_t)(q[i * 3] * nr >> 8) << 16 | (uint32_t)(q[i * 3 + 1] * ngg >> 8) << 8 | (uint32_t)(q[i * 3 + 2] * nb >> 8);
    } else { free(o); o = 0; }
    free(q); stbi_image_free(p); return o;
}

static uint32_t *ng_matna(const ng_b *m, int w, int h, int k) {
    if (!m->b) return 0;
    size_t n = (size_t)m->w * m->h, N = (size_t)w * h; uint8_t *a = (uint8_t *)malloc(n), *b = (uint8_t *)malloc(N * 2); float *f = (float *)malloc(N * 2 * sizeof(float)); uint32_t *o = (uint32_t *)malloc(N * 4);
    if (!a || !b || !f || !o) { free(a); free(b); free(f); free(o); return 0; }
    for (int c = 0; c < 2; c++) { for (size_t i = 0; i < n; i++) a[i] = m->b[i * 3 + c]; ng_thu(a, m->w, m->h, 1, b + N * c, w, h); }
    float *g = f + N; for (size_t i = 0; i < N; i++) f[i] = g[i] = b[i]; ng_nhoe(f, w, h, .8f * k, 1); ng_nhoe(g, w, h, 2.4f * k, 1);
    for (int y = 0; y < h; y++) { int sy = y * m->h / h; for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; float q = f[i] * .9f + g[i] * .8f + b[N + i] * .30f; int G = q > 255 ? 255 : (int)q; G = G < 9 ? 0 : (G - 8) * 264 >> 8; if (G > 255) G = 255;          /* duoi quang qua mo thi cat (mem) de con doan trong ma nhay qua */ uint32_t P = m->b[((size_t)sy * m->w + x * m->w / w) * 3 + 2]; o[i] = (P >> 1) << 24 | (uint32_t)b[i] << 16 | (uint32_t)G << 8 | P; } }
    for (int y = 0; y < h; y++) for (int x = w - 1, n0 = 0; x >= 0; x--) { uint32_t *q = o + (size_t)y * w + x; if (*q & 0xFFFF00) n0 = 0; else { if (n0 < 255) n0++; *q = (*q & 0xFF000000u) | (uint32_t)n0; } }          /* diem trong: byte thap = so diem trong lien tiep ben phai (ke ca no), de nhay qua ca doan */
    free(a); free(b); free(f); return o;
}

static uint32_t *ng_argb(const ng_b *s, int w, int h, int dem) {
    if (!s->b) return 0;
    size_t n = (size_t)s->w * s->h; uint8_t *a = (uint8_t *)malloc(n * 4), *b = (uint8_t *)malloc((size_t)w * h * 4); uint32_t *o = (uint32_t *)malloc((size_t)w * h * 4); const uint32_t *p = (const uint32_t *)s->b;
    if (!a || !b || !o) { free(a); free(b); free(o); return 0; }
    for (size_t i = 0; i < n; i++) { uint32_t v = p[i], A = v >> 24; a[i * 4] = (uint8_t)A; a[i * 4 + 1] = (uint8_t)((v >> 16 & 255) * A / 255); a[i * 4 + 2] = (uint8_t)((v >> 8 & 255) * A / 255); a[i * 4 + 3] = (uint8_t)((v & 255) * A / 255); }
    ng_thu(a, s->w, s->h, 4, b, w, h);
    int nr = dem ? 141 : 256, ngg = dem ? 156 : 256, nb = dem ? 205 : 256;
    for (size_t i = 0; i < (size_t)w * h; i++) { int A = b[i * 4]; o[i] = A < 3 ? 0 : (uint32_t)A << 24 | (uint32_t)((b[i * 4 + 1] * 255 / A > 255 ? 255 : b[i * 4 + 1] * 255 / A) * nr >> 8) << 16 | (uint32_t)((b[i * 4 + 2] * 255 / A > 255 ? 255 : b[i * 4 + 2] * 255 / A) * ngg >> 8) << 8 | (uint32_t)((b[i * 4 + 3] * 255 / A > 255 ? 255 : b[i * 4 + 3] * 255 / A) * nb >> 8); }
    free(a); free(b); return o;
}

/* dung 1 phan moi khung hinh (khong khung lai) ; het thi doi sang */
static void ng_dung(int k, int dem) {
    if (!ng_s.co || (ng_d.buoc == NG_XONG && ng_d.k == k && ng_d.dem == dem && ng_d.ban == ng_ban)) { if (ng_d2.buoc) ng_bo_dich(&ng_d2); return; }
    ng_dich *d = &ng_d2; ng_nguon *s = &ng_s;
    if (!d->buoc || d->k != k || d->dem != dem || d->ban != ng_ban) { ng_bo_dich(d); d->k = k; d->dem = dem; d->ban = ng_ban; d->buoc = 1; }
    switch (d->buoc) {
    case 1: d->nen = ng_anh(&s->jpg[0], 96 * k, 96 * k, dem && s->kieu); break;      /* ban 86: nen tron (khong anh sang) giu nguyen do sang ban dem nhu nen cu cua game */
    case 2: d->g = ng_matna(&s->mn[0], 96 * k, 96 * k, k); break;
    case 3: for (int i = 0; i < 2; i++) d->sen[i] = ng_argb(&s->sp[i], 120 * k, 72 * k, dem); break;
    case 4: if (s->rg[2].b) rg_nap(&d->rg, &s->rg[0], &s->rg[1], &s->rg[2], k, dem); break;
    case 5: if (d->rg.p.loai && s->so.b && ng_go_so(&d->go, s->so.b, s->so.w, k)) d->go.nm = ng_go_lam(d->nen, 96 * k, k, d->go.id); break;
    case 6: if (d->nen) { double t = 0; size_t n = (size_t)96 * k * 96 * k; for (size_t i = 0; i < n; i += 5) { uint32_t v = d->nen[i]; t += (v >> 16 & 255) * 3 + (v >> 8 & 255) * 5 + (v & 255); } d->rg.tb = (int)(t * 5 / n / 9) + 1; if (d->rg.p.loai) rg_van(&d->rg, d->nen, d->g, n); } break;
    default: {
        int w = 2 * NG_R * k, h = 2 * NG_R * k * 2 / 3; d->bk = (uint8_t *)malloc((size_t)w * h);
        if (d->bk) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float a = (x + .5f - w * .5f) / (w * .5f), b = (y + .5f - h * .5f) / (h * .5f), r = sqrtf(a * a + b * b) * 255; d->bk[(size_t)y * w + x] = r > 255 ? 255 : (uint8_t)r; }
        if (d->nen && d->g && d->bk) { ng_bo_dich(&ng_d); ng_d = *d; memset(d, 0, sizeof *d); ng_d.buoc = NG_XONG; }
        else { ng_bo_dich(d); ng_s.co = 0; }            /* thieu bo nho: thoi, nen cu */
        return;
    }
    }
    d->buoc++;
}

static inline uint64_t ng_lan(const int *c, float v) {
    if (v < 0) v = 0; else if (v > 1) v = 1;
    return (uint64_t)(int)(c[0] * v) << 42 | (uint64_t)(int)(c[1] * v) << 21 | (uint64_t)(int)(c[2] * v);
}
static void ng_mau(const int *a, const int *b, float t, int *o) { if (t < 0) t = 0; else if (t > 1) t = 1; for (int i = 0; i < 3; i++) o[i] = (int)(a[i] * (1 - t) + b[i] * t); }

/* 1 - (1 - d)(1 - s) tung kenh ; s = 3 lan 21 bit, he so 256 */
static inline uint32_t ng_cong(uint32_t d, uint64_t s) {
    uint32_t r = (uint32_t)(s >> 50) & 0x1FFF, g = (uint32_t)(s >> 29) & 0x1FFF, b = (uint32_t)(s >> 8) & 0x1FFF;
    if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    r += (d >> 16 & 255) * (255 - r) >> 8; g += (d >> 8 & 255) * (255 - g) >> 8; b += (d & 255) * (255 - b) >> 8;
    return 0xFF000000u | r << 16 | g << 8 | b;
}

static uint8_t *ng_fk; static const uint8_t *ng_fk_nguon; static int ng_fk_k;
static void ng_khung(const int32_t *a, int n, int k, const tgt *o) {
    /* a: 2, dem, ox, oy, y0, y1, ban_w, ncot, nHinh, nChan, nGon, [cot...], [x, y, loai]..., [x, y]..., [x, y, tuoi 0..255]... */
    static int64_t t0; int64_t t = fx_ms(); if (!t0) t0 = t; t -= t0; ng.dung = a[1] >> 3 & 1; if (ng.dung) t = 0; ng.t = t;
    ng.dem = a[1] & 1; ng.dat = a[1] >> 1 & 1; ng.lan_s = a[1] >> 8 & 255; ng.lan_y = a[1] >> 16 & 0x7FFF; ng.ox = a[2]; ng.oy = a[3]; ng.y0 = a[4]; ng.y1 = a[5]; ng.ban_w = a[6]; ng.ncol = a[7] > NG_COT ? NG_COT : a[7];
    int p = 11, nh = a[8] > NG_F ? NG_F : a[8], nc = a[9] > 24 ? 24 : a[9], nr = a[10] > 32 ? 32 : a[10];
    if (p + a[7] * 2 + a[8] * 3 + a[9] * 2 + a[10] * 3 > n) { ng.k = 0; return; }
    int coc = p + a[7] * 3 + a[8] * 3 + a[9] * 2 + a[10] * 3 <= n; for (int i = 0; i < ng.ncol; i++) ng.co[i] = coc ? (uint32_t)a[n - a[7] + i] : 0;
    for (int i = 0; i < ng.ncol; i++) ng.lan_c[i] = a[1] & 4 && n >= 2 * a[7] ? a[n - 2 * a[7] + i] : ng.lan_y * 16;
    for (int i = 0; i < ng.ncol; i++) { ng.cot[i] = (uint32_t)a[p + i]; ng.via[i] = (uint32_t)a[p + a[7] + i]; }
    p += a[7] * 2;
    ng_dung(k, ng.dem);
    if (ng_d.buoc != NG_XONG) { ng.k = 0; return; }
    ng.k = k = ng_d.k; ng_nguon *s = &ng_s;
    /* anh sang cua o lap */
    float tt = (float)(t % (s->ck * 64)) / s->ck, mh = s->manh / 255.f;
    for (int i = 0; i < 256; i++) {
        float ph = i / 256.f, v = 0, c; int m[3], m1[3], m2[3]; memcpy(m1, s->m1, sizeof m1); memcpy(m2, s->m2, sizeof m2);
        switch (s->kieu) {
        case 1: v = .45f + .55f * (.5f + .5f * sinf((ph + tt) * 6.2831853f)); break;
        case 2: c = cosf((ph - tt) * 6.2831853f); v = c > 0 ? powf(c, 10) : 0; break;
        case 3: c = cosf((ph - tt) * 6.2831853f); v = c > 0 ? powf(c, 6) : 0; break;
        case 4: c = tt - ph; c -= floorf(c); v = expf(-c / .10f); if (c > .94f) v = (c - .94f) / .06f; break;
        case 5: c = tt - ph; c -= floorf(c); v = expf(-c / .09f); if (c > .97f) v = (c - .97f) / .03f; break;
        case 6: v = .30f + .70f * (.5f + .5f * sinf((ph * 3 + tt) * 6.2831853f)); if (s->nc) { float q = ph * s->nc; int j = (int)q; ng_mau(s->ms[j % s->nc], s->ms[(j + 1) % s->nc], q - j, m1); ng_mau(m1, m2, .45f, m2); } break;
        default: break;
        }
        if (ng.dung && s->kieu) v = .36f;
        v *= mh; ng_mau(m1, m2, v * 1.15f - .25f, m); ng.l[i] = ng_lan(m, v); ng.q[i] = ng_lan(m1, v * .45f);
    }
    if (s->nuoc) { ng.nuoc_n[0] = (int)(t * 11 * k / 1000) % (96 * k); ng.nuoc_n[1] = (int)(t * 4 * k / 1000) % (96 * k); ng.nuoc_t[0] = 96 * k - 1 - (int)(t * 8 * k / 1000) % (96 * k); ng.nuoc_t[1] = 96 * k - 1 - (int)(t * 6 * k / 1000) % (96 * k); }
    ng.nh = nh; for (int i = 0; i < nh; i++) { ng_hinh *h = &ng.h[i]; h->x = a[p + i * 3]; h->y = a[p + i * 3 + 1]; h->loai = a[p + i * 3 + 2]; h->lech_y = ng.dung ? 0 : (int)lroundf(.8f * k * sinf(t / 1300.f + i * 1.7f)); h->lech_x = ng.dung ? 0 : (int)lroundf(.7f * k * sinf(t / 1900.f + i)); }
    p += a[8] * 3;
    /* vung sang duoi chan + gon song */
    ng.nc = nc; for (int i = 0; i < nc; i++) { ng.cx[i] = a[p + i * 2]; ng.cy[i] = a[p + i * 2 + 1]; }
    p += a[9] * 2; if (ng.dung) nr = 0; ng.nr = nr; for (int i = 0; i < nr; i++) { ng.rx[i] = a[p + i * 3]; ng.ry[i] = a[p + i * 3 + 1]; ng.ra[i] = a[p + i * 3 + 2]; }
    for (int i = 0; i < 256; i++) { float r = i / 255.f, v = (1 - r * r); v = v > 0 ? v * v : 0; ng.lc[i] = (uint64_t)(int)(v * 255); }
    if (ng_fk_nguon != ng_d.bk || ng_fk_k != k) {                      /* ban 91b: do sang theo khoang cach, tinh san cho ca hinh bau duc (chi doi khi bang bk doi) */
        size_t m = (size_t)(2 * NG_R * k) * (2 * NG_R * k * 2 / 3); free(ng_fk); ng_fk = (uint8_t *)malloc(m); ng_fk_nguon = ng_d.bk; ng_fk_k = k; if (ng_fk) for (size_t i = 0; i < m; i++) ng_fk[i] = (uint8_t)ng.lc[ng_d.bk[i]];
    }
    for (int j = 0; j < nr; j++) {
        float g = ng.ra[j] / 255.f, R = .10f + .80f * powf(g, .7f), do_ = (1 - g) * (1 - g) * (s->nuoc ? .85f : .50f);
        for (int i = 0; i < 256; i++) { float d = (i / 255.f - R) / (s->nuoc ? .055f : .075f), v = expf(-d * d) * do_; if (s->nuoc) { float e = (i / 255.f - R * .62f) / .05f; v += expf(-e * e) * do_ * .45f; } int m[3]; ng_mau(s->nuoc ? s->m1 : s->h1, s->nuoc ? s->m2 : s->h2, v * 1.2f, m); ng.lr[j][i] = i > 250 ? 0 : ng_lan(m, v); }
    }
    /* ca koi: moi con 1 lan boi, luon nhe */
    int soca = 0;
    if (s->ca && ng.y1 > ng.y0) {
        soca = ng.ban_w / 105 + 1; if (soca > NG_C) soca = NG_C; float dai = ng.ban_w + 160.f, cao = (float)(ng.y1 - ng.y0);
        for (int i = 0; i < soca; i++) {
            ng_ca *c = &ng.c[i]; float v = 13 + (i * 7 % 11), chieu = i & 1 ? -1 : 1, x = fmodf(i * dai / soca * 1.13f + t * v / 1000.f, dai), w1 = .9f + .13f * (i % 5), ph = i * 1.9f; if (chieu < 0) x = dai - x; x -= 80;
            float lan = ng.y0 + 11 + fmodf(i * 23.7f, cao - 22 > 1 ? cao - 22 : 1), y = lan + 7 * sinf(t / 1000.f * w1 * .5f + ph), dy = 7 * w1 * .5f * cosf(t / 1000.f * w1 * .5f + ph), g = atan2f(dy * 1.4f, chieu * v);
            c->x = x; c->y = y; c->c = cosf(g); c->s = sinf(g); c->pha = t / 1000.f * (5.5f + v * .16f) + ph; c->m = i % 3;
        }
    }
    ng.nca = soca;
    rg_khung(&ng_d.rg, o->x0 - o->tx, o->x1 - o->tx);
}

/* --------------------------------------------------------------- ve 1 o */
static inline int ng_du(int a, int n) { a %= n; return a < 0 ? a + n : a; }

/* to phan hinh song duoi nen cua o (mx, my) len mat gach da ve */
static void rg_ve(tgt *o, const ng_dich *D, int mx, int my, int x0, int y0, int x1, int y1, int X0, int Y0) {
    float g[49][3]; const rg_dl *d = &D->rg; if (!rg_quang(mx, my, g)) return; int k = ng.k, W = 96 * k, co = 0, q4 = 4 * k; float V = 0;
    const rg_con *cc[RG_CON]; int nc = 0; for (int i = 0; i < rg_nc; i++) { const rg_con *c = &rg_c[i]; if (c->x1 >= (mx - RG_LX) * k && c->x0 <= (mx + 24) * k && c->y1 >= (my - RG_LY) * k && c->y0 <= (my + 24) * k) cc[nc++] = c; }
    int nh = (24 + RG_LX) * k, le = RG_LY * k * nh + RG_LX * k, b1 = ((RG_LY * k * 7 / 8) * nh + RG_LX * k * 3 / 4), b2 = ((RG_LY * k * 5 / 8) * nh + RG_LX * k), b3 = ((RG_LY * k * 5 / 8) * nh + RG_LX * k / 2), bd = ng_muc ? 0 : ng.dem ? 84 : 108, r1 = RG_LY * k * 7 / 8, r2 = RG_LY * k * 5 / 8, c1 = RG_LX * k * 3 / 4, c2 = RG_LX * k, c3 = RG_LX * k / 2;
    for (int i = nc - 1; i >= 0; i--) if (rg_o2(d, cc[i], mx, my, x0 - X0, y0 - Y0, x1 - X0, y1 - Y0, co)) { co = 1; if (cc[i]->V > V) V = cc[i]->V; }          /* con o tren ve truoc */
    if (!d->van || !d->tru) return; const uint8_t *id = D->go.id; const int8_t *nm = D->go.nm; int lx = ng_du(mx - ng.ox, 96) * k, ly = ng_du(my - ng.oy, 96) * k, a1 = (int)(V * 238), a2 = (int)(V * (d->p.kh ? d->p.kh : 104));
    for (int y = y0; y < y1; y++) {
        int yy = y - Y0, j = yy / q4; float f = (float)(yy - j * q4) / q4, r[7][3]; for (int i = 0; i < 7; i++) for (int z = 0; z < 3; z++) r[i][z] = (g[j * 7 + i][z] * (1 - f) + g[j * 7 + 7 + i][z] * f) * (z ? 1.5f * 65536 : 65536);
        size_t hang = (size_t)((ly + yy) % W) * W + lx; uint32_t *p = o->px + (size_t)y * o->w + X0; const uint32_t *van = d->van + hang; const uint16_t *tru = d->tru + hang; const uint8_t *I_ = id ? id + hang : 0; const int8_t *N = nm ? nm + hang * 2 : 0; const uint16_t *P = rg_P + le + (size_t)yy * nh; const uint8_t *A = rg_A + le + (size_t)yy * nh, *M = rg_M + le + (size_t)yy * nh;
        int ca = 32000, cb = -1;                                    /* doan co hinh hoac bong do cua hang nay */
        if (co) {
            int q = yy + RG_LY * k; ca = rg_xa[q]; cb = rg_xb[q];
            if (bd) { int e = q - r1, m = q - r2; if (rg_xb[e] >= 0) { if (rg_xa[e] + c1 < ca) ca = rg_xa[e] + c1; if (rg_xb[e] + c1 > cb) cb = rg_xb[e] + c1; } if (rg_xb[m] >= 0) { if (rg_xa[m] + c3 < ca) ca = rg_xa[m] + c3; if (rg_xb[m] + c2 > cb) cb = rg_xb[m] + c2; } }
            ca -= RG_LX * k; cb -= RG_LX * k; if (ca < 0) ca = 0;
        }
        uint32_t cn = cb >= ca ? (uint32_t)(cb - ca + 1) : 0;
        for (int i = (x0 - X0) / q4; i < 6 && X0 + i * q4 < x1; i++) {
            int a = i * q4 < x0 - X0 ? x0 - X0 : i * q4, b = (i + 1) * q4 < x1 - X0 ? (i + 1) * q4 : x1 - X0, e = a - i * q4, dt = (int)(r[i + 1][0] - r[i][0]) / q4, dx = (int)(r[i + 1][1] - r[i][1]) / q4, dy = (int)(r[i + 1][2] - r[i][2]) / q4, t = (int)r[i][0] + dt * e, gx = (int)r[i][1] + dx * e, gy = (int)r[i][2] + dy * e, sang = r[i][0] > 262 || r[i + 1][0] > 262;
            if (!sang && (!cn || ca >= b || cb < a)) continue;
            for (int x = a; x < b; x++, t += dt, gx += dx, gy += dy) {
                uint32_t c = p[x]; int hc = (uint32_t)(x - ca) < cn, al = hc ? A[x] : 0, che = al > 251 && (!I_ || I_[x]);          /* che: hinh che gan kin diem nay */
                if (!che && t > 262) {
                    int s = (t >> 8) * tru[x] >> 8; if (N) { int z = (N[x * 2] * gx + N[x * 2 + 1] * gy) >> 16; if (z > 0) s += z; else if (z < 0) { uint32_t v = (uint32_t)(256 + (z * 282 >> 8)); if (z < -78) v = 170; c = 0xFF000000u | ((c & 0xFF00FF) * v >> 8 & 0xFF00FF) | ((c & 0xFF00) * v >> 8 & 0xFF00); } }
                    if (s > 0) c = ng_cong(c, d->qs[s > 255 ? 255 : s]); }
                if (hc) {
                    if (bd && !che) { int bo = (A[x - b1] * 2 + A[x - b2] + A[x - b3]) >> 2; if (bo) { uint32_t e = (uint32_t)(256 - (bo * bd >> 8)); c = 0xFF000000u | ((c & 0xFF00FF) * e >> 8 & 0xFF00FF) | ((c & 0xFF00) * e >> 8 & 0xFF00); } }      /* bong do cua con vat xuong lop duoi */
                    if (al) {                                                                            /* van gach hien nhe tren hinh */
                        uint32_t h = d->bang[M[x]][P[x] * rg_nd[al] >> 16], z = van[x], l = z >> 24, rb = ((h & 0xFF00FF) * l >> 7 & 0x1FF01FF) + (z & 0xFF00FF), r_ = rb >> 16, g_ = ((h >> 8 & 255) * l >> 7) + (z >> 8 & 255), b_ = rb & 0xFFFF; if (r_ > 255) r_ = 255; if (g_ > 255) g_ = 255; if (b_ > 255) b_ = 255;
                        c = blend((uint32_t)(al * (I_ && !I_[x] ? a2 : a1) >> 8) << 24 | r_ << 16 | g_ << 8 | b_, c); } }
                p[x] = c;
            }
        }
    }
}

#ifndef J2N_G3THU
#define ng_ep 0
#else
static int ng_ep;
#endif
/* 1 doan vung sang duoi chan: d = man, m = bang net gach (R net, G nen), f = do sang theo khoang cach toi chan (fk = lc[e] tinh san) */
static void ng_chan(uint32_t *d, const uint32_t *m, const uint8_t *fk, const uint8_t *e, int n, const int *h1, const int *h2) {
    int x = 0;
#ifdef G8_CO
    if (fk) for (; x + 8 <= n; x += 8) {
        g8 f = G8_BYTE(fk + x); if (g8_het(f)) continue;
        g8 mr, mg, mb, r, g, b; g8_doc(m + x, &mr, &mg, &mb); g8 L = G8_NHANCAO(G8_NHAN(mr, f), G8_1(160)), G = G8_CONG(G8_PHAI(G8_NHAN(mg, f), 10), G8_PHAI(G8_NHAN(f, G8_1(22)), 8)), T = G8_CONG(L, G);
        g8_doc(d + x, &r, &g, &b); const g8 k255 = G8_1(255);
        #define NG_1(c, i) do { g8 v = G8_MIN(G8_PHAI(G8_CONG(G8_NHAN(L, G8_1(h2[i])), G8_NHAN(G, G8_1(h1[i]))), 8), k255); c = g8_chon(T, 1, G8_CONG(v, G8_PHAI(G8_NHAN(c, G8_TRU(k255, v)), 8)), c); } while (0)
        NG_1(r, 0); NG_1(g, 1); NG_1(b, 2);
        #undef NG_1
        g8_ghi(d + x, r, g, b);
    }
#endif
    for (; x < n; x++) {
        uint32_t f = (uint32_t)ng.lc[e[x]]; if (!f) continue;
        uint32_t v = m[x], L = (v >> 16 & 255) * f * 5 >> 11, G = ((v >> 8 & 255) * f >> 10) + (f * 22 >> 8); if (L + G < 2) continue;
        uint64_t t = ((uint64_t)h2[0] * L + (uint64_t)h1[0] * G) << 42 | ((uint64_t)h2[1] * L + (uint64_t)h1[1] * G) << 21 | ((uint64_t)h2[2] * L + (uint64_t)h1[2] * G); d[x] = ng_cong(d[x], t);
    }
}
static int ng_o(tgt *o, int mx, int my, int kieu, int lx, int ly) {
    int k = ng.k; if (!k || o->k != k) return 0;
    int X0 = lx * k, Y0 = ly * k, x0 = X0, y0 = Y0, x1 = X0 + 24 * k, y1 = Y0 + 24 * k;
    if (x0 < o->x0 * k) x0 = o->x0 * k; if (y0 < o->y0 * k) y0 = o->y0 * k; if (x1 > o->x1 * k) x1 = o->x1 * k; if (y1 > o->y1 * k) y1 = o->y1 * k;
    if (x1 > o->w) x1 = o->w; if (y1 > o->h) y1 = o->h;
    if (x1 <= x0 || y1 <= y0) return 1;
    ng_nguon *s = &ng_s; int W = 96 * k, bx = mx * k - X0, by = my * k - Y0;          /* (x + bx, y + by) = toa do ban do, diem anh that */
    int ox = ng.ox * k, oy = ng.oy * k, n = x1 - x0;
    /* 1. nen: gach nam yen */
    for (int y = y0; y < y1; y++) {
        uint32_t *d = o->px + (size_t)y * o->w + x0;
        int v = ng_du(y + by - oy, W), u = ng_du(x0 + bx - ox, W); const uint32_t *p = ng_d.nen + (size_t)v * W; int m = W - u;
        if (m >= n) memcpy(d, p + u, (size_t)n * 4); else { memcpy(d, p + u, (size_t)m * 4); memcpy(d + m, p, (size_t)(n - m) * 4); }
    }
    /* bo via cua hang gach cuoi: mep sang, khe toi, mat dung toi dan */
    if (kieu == 1) for (int y = y0; y < y1; y++) {
        float q = (y - Y0 + .5f) / k; if (q < 17.6f) continue;
        int m = q < 18.4f ? 330 : q < 19.0f ? 262 : q < 19.7f ? 96 : (int)(176 - (q - 19.7f) * 18); if (q > 23.4f) m = 52;
        uint32_t *d = o->px + (size_t)y * o->w;
        for (int x = x0; x < x1; x++) { int mm = m; if (q >= 19.0f) { int c = ng_du(x + bx - ox, 24 * k); if (c < k * 2 / 5 + 1) mm = m * 2 / 3; else if (c < k) mm = m * 5 / 4; } uint32_t v = d[x]; int r = (int)(v >> 16 & 255) * mm >> 8, g = (int)(v >> 8 & 255) * mm >> 8, b = (int)(v & 255) * mm >> 8; d[x] = 0xFF000000u | (uint32_t)(r > 255 ? 255 : r) << 16 | (uint32_t)(g > 255 ? 255 : g) << 8 | (uint32_t)(b > 255 ? 255 : b); }
    }
    int yv = y1; if (kieu == 1 && yv > Y0 + 18 * k) yv = Y0 + 18 * k;                  /* anh sang khong len mat dung cua bo via */
    /* 2. ca koi boi duoi nuoc */
    for (int i = 0; i < ng.nca; i++) {
        ng_ca *c = &ng.c[i]; const ng_b *sp = &s->sp[2 + c->m]; if (!sp->b) continue;
        float R = 25; if (c->x + R < mx || c->x - R > mx + 24 || c->y + R < my || c->y - R > my + 24) continue;
        const uint32_t *q = (const uint32_t *)sp->b; float ik = 1.f / k, tl = 4 / .74f; int toi = ng.dem ? 150 : 256;
        for (int y = y0; y < yv; y++) {
            uint32_t *d = o->px + (size_t)y * o->w; float fy = ((y + by) + .5f) * ik - c->y;
            if (fy > 15 || fy < -12) continue;
            for (int x = x0; x < x1; x++) {
                float fx = ((x + bx) + .5f) * ik - c->x; if (fx > R || fx < -R) continue;
                for (int l = 0; l < 2; l++) {                            /* 0 bong duoi day, 1 ca */
                    float dx = l ? fx : fx - 1.8f, dy = (l ? fy : fy - 4.0f) * 1.36f, u = (dx * c->c + dy * c->s) * tl + 112, v = (dy * c->c - dx * c->s) * tl + 56;
                    if (u < 0 || u >= 222) continue;
                    float z = 1 - u / 224.f; v -= (3.0f + 15 * z * z) * sinf(z * 4.6f + c->pha); if (v < 0 || v >= 110) continue;
                    int iu = (int)u, iv = (int)v; float a = u - iu, b = v - iv; const uint32_t *w = q + (size_t)iv * 224 + iu; uint32_t p[4] = {w[0], w[1], w[224], w[225]}; float g[4] = {(1 - a) * (1 - b), a * (1 - b), (1 - a) * b, a * b}, A = 0, r = 0, gg = 0, bb = 0;
                    for (int j = 0; j < 4; j++) { float e = (p[j] >> 24) * g[j]; A += e; r += (p[j] >> 16 & 255) * e; gg += (p[j] >> 8 & 255) * e; bb += (p[j] & 255) * e; }
                    if (A < 3) continue;
                    if (!l) { uint32_t e = (uint32_t)(256 - A * .30f), t = d[x]; d[x] = 0xFF000000u | ((t & 0xFF00FF) * e >> 8 & 0xFF00FF) | ((t & 0xFF00) * e >> 8 & 0xFF00); }
                    else { r /= A; gg /= A; bb /= A; r = r * .84f + 31 * .16f; gg = gg * .84f + 127 * .16f; bb = bb * .84f + 142 * .16f; uint32_t e = (uint32_t)(A * .96f); d[x] = blend(e << 24 | (uint32_t)((int)r * toi >> 8) << 16 | (uint32_t)((int)gg * toi >> 8) << 8 | (uint32_t)((int)bb * toi >> 8), d[x]); }
                }
            }
        }
    }
    /* 3. anh sang cua o lap */
    if (s->kieu) {
        const uint32_t *g0 = ng_d.g; int pd = ng_du((ng_du(mx - ng.ox, 288) / 96) * s->bx + (ng_du(my - ng.oy, 288) / 96) * s->by, 256);
        for (int y = y0; y < yv; y++) {
            uint32_t *d = o->px + (size_t)y * o->w; int v = ng_du(y + by - oy, W), u = ng_du(x0 + bx - ox, W); const uint32_t *p = g0 + (size_t)v * W;
            if (s->nuoc) {
                const uint32_t *q1 = g0 + (size_t)ng_du(v + ng.nuoc_n[1], W) * W, *q2 = g0 + (size_t)ng_du(v * 1 + ng.nuoc_t[1] + 37 * k, W) * W; int u1 = ng_du(u + ng.nuoc_n[0], W), u2 = ng_du(u + ng.nuoc_t[0] + 41 * k, W);
                for (int x = x0; x < x1; x++) {
                    uint32_t a = q1[u1], b = q2[u2]; if (!(a & 0xFFFF00)) { int q = a & 255; x += q - 1; u1 += q; if (u1 >= W) u1 -= W; u2 += q; if (u2 >= W) u2 -= W; continue; } if (++u1 == W) u1 = 0; if (++u2 == W) u2 = 0;
                    uint32_t la = (a >> 16 & 255) + (a >> 8 & 255), lb = (b >> 16 & 255) + (b >> 8 & 255), e = la * lb >> 9; if (e < 4) continue; if (e > 255) e = 255;
                    uint32_t t = e * (uint32_t)s->manh / 255 * 5 / 4; if (t > 255) t = 255; int r = (s->m1[0] * (int)(255 - t) + s->m2[0] * (int)t) / 255, gg = (s->m1[1] * (int)(255 - t) + s->m2[1] * (int)t) / 255, bb = (s->m1[2] * (int)(255 - t) + s->m2[2] * (int)t) / 255; d[x] = blend(t << 24 | (uint32_t)r << 16 | (uint32_t)gg << 8 | (uint32_t)bb, d[x]);
                }
                continue;
            }
            for (int x = x0; x < x1; x++) {
                uint32_t m = p[u]; if (!(m & 0xFFFF00)) { int q = m & 255; x += q - 1; u += q; if (u >= W) u -= W; continue; }
                if (++u == W) u = 0;
                int e = (int)(m + (uint32_t)pd) & 255; uint64_t t = ng.l[e] * (m >> 16 & 255) + ng.q[e] * (m >> 8 & 255); if (t) d[x] = ng_cong(d[x], t);
            }
        }
    }
    /* 3b. hinh song duoi nen: quanh no gach sang len, khe va mep vien bat sang ; hinh hien qua mat gach, van gach va khe van nam tren */
    if (rg_nc) rg_ve(o, &ng_d, mx, my, x0, y0, x1, yv, X0, Y0);
    /* 4. la sen noi tren mat nuoc */
    for (int i = 0; i < ng.nh; i++) {
        ng_hinh *h = &ng.h[i]; if (h->loai < 2 || h->loai > 3 || !ng_d.sen[h->loai - 2]) continue;
        int hx = h->x * k + h->lech_x - bx, hy = h->y * k + h->lech_y - by, a0 = x0 > hx ? x0 : hx, a1 = x1 < hx + 120 * k ? x1 : hx + 120 * k, b0 = y0 > hy ? y0 : hy, b1 = yv < hy + 72 * k ? yv : hy + 72 * k; const uint32_t *q = ng_d.sen[h->loai - 2];
        for (int y = b0; y < b1; y++) { uint32_t *d = o->px + (size_t)y * o->w; const uint32_t *p = q + (size_t)(y - hy) * 120 * k - hx; for (int x = a0; x < a1; x++) if (p[x] >> 24) d[x] = blend(p[x], d[x]); }
    }
    /* 6. duoi chan: net gan chan sang len + quang nhe ; gon lan ra theo buoc chan */
    int bw = 2 * NG_R * k, bh = 2 * NG_R * k * 2 / 3;
    for (int i = 0; i < ng.nc + ng.nr; i++) {
        int gon = i >= ng.nc, j = i - ng.nc, X = (gon ? ng.rx[j] : ng.cx[i]) * k - bw / 2 - bx, Y = (gon ? ng.ry[j] : ng.cy[i]) * k - bh / 2 - by, a0 = x0 > X ? x0 : X, a1 = x1 < X + bw ? x1 : X + bw, b0 = y0 > Y ? y0 : Y, b1 = yv < Y + bh ? yv : Y + bh; if (a0 >= a1 || b0 >= b1) continue;
        for (int y = b0; y < b1; y++) {
            uint32_t *d = o->px + (size_t)y * o->w; const uint8_t *e = ng_d.bk + (size_t)(y - Y) * bw - X;
            if (gon) { const uint64_t *l = ng.lr[j]; for (int x = a0; x < a1; x++) { uint64_t t = l[e[x]]; if (t) d[x] = ng_cong(d[x], t << 8); } continue; }
            const uint32_t *p = ng_d.g + (size_t)ng_du(y + by - oy, W) * W; int u = ng_du(a0 + bx - ox, W);
            const uint8_t *fk = ng_fk ? ng_fk + (size_t)(y - Y) * bw - X : 0;
            for (int x = a0; x < a1;) { int n_ = a1 - x < W - u ? a1 - x : W - u; ng_chan(d + x, p + u, fk ? fk + x : 0, e + x, n_, s->h1, s->h2); x += n_; u += n_; if (u == W) u = 0; }
        }
    }
    return 1;
}

/* --------------------------------------------------------------- hat bay (sau khi ve het nen, truoc vat the) */
static inline uint32_t ng_bam(uint32_t a) { a ^= a >> 16; a *= 0x7FEB352Du; a ^= a >> 15; a *= 0x846CA68Bu; return a ^ a >> 16; }
static inline float ng_so(uint32_t a) { return (ng_bam(a) & 0xFFFFFF) / 16777216.f; }

static void ng_hat1(tgt *o, float x, float y, float r, float goc, float lat, float A, int kieu, const int *c1, const int *c2) {
    int k = o->k; x *= k; y *= k; r *= k; float R = kieu == 1 || kieu == 5 || kieu == 3 ? r * 2.6f : r * 1.5f; int x0 = (int)floorf(x - R), x1 = (int)ceilf(x + R), y0 = (int)floorf(y - R), y1 = (int)ceilf(y + R);
    if (x0 < o->x0 * k) x0 = o->x0 * k; if (y0 < o->y0 * k) y0 = o->y0 * k; if (x1 > o->x1 * k) x1 = o->x1 * k; if (y1 > o->y1 * k) y1 = o->y1 * k; if (x1 > o->w) x1 = o->w; if (y1 > o->h) y1 = o->h;
    float cg = cosf(goc), sg = sinf(goc), ir = 1 / r;
    for (int j = y0; j < y1; j++) {
        uint32_t *d = o->px + (size_t)j * o->w;
        for (int i = x0; i < x1; i++) {
            float dx = (i + .5f - x) * ir, dy = (j + .5f - y) * ir, u = dx * cg + dy * sg, v = dy * cg - dx * sg, I = 0, t = 0; int cong = 1;
            switch (kieu) {
            case 1: case 5: { float q = u * u + v * v, g = expf(-q * 2.6f), st = expf(-fabsf(dx) * 9 - dy * dy * .8f) + expf(-fabsf(dy) * 9 - dx * dx * .8f); if (kieu == 5) st = 0; I = g + st * .55f; t = g * 1.1f; break; }
            case 3: { float q = sqrtf(u * u + v * v); if (q < 2.4f) { float g = atan2f(v, u), e = fabsf(cosf(g * 3)); e *= e; e *= e; e *= e; I = (q < 1.6f ? (1 - q / 1.6f) * (.30f + .95f * e) : 0) + expf(-q * q * 9) * .8f; t = 1; } break; }
            case 2: { float vv = v / (lat < .18f ? .18f : lat), b = 1 - u * u; if (b > 0) { float w = .62f * sqrtf(b) * (1 - .34f * u), m = (w - fabsf(vv)) * r * .9f; I = m > 1 ? 1 : m > 0 ? m : 0; t = .5f + .5f * u; } cong = 0; break; }
            case 4: { float X = u * 1.25f, Y = -v * 1.25f + .12f, q = X * X + Y * Y - 1, e = q * q * q - X * X * Y * Y * Y, g = 3.2f / r; I = e < -g ? 1 : e > g ? 0 : .5f - e / (2 * g); t = .5f + .4f * Y - .3f * X; cong = 0; break; }
            case 6: { float q = sqrtf(dx * dx + dy * dy), g = (q - .86f) * 7; I = expf(-g * g) * .8f + (q < .9f ? .10f : 0) + expf(-((dx + .34f) * (dx + .34f) + (dy + .38f) * (dy + .38f)) * 26) * .9f; t = I; break; }
            case 7: { float q = fabsf(u) > fabsf(v) ? fabsf(u) : fabsf(v); I = q < .62f ? .85f : q < 1.4f ? (1.4f - q) * .55f : 0; t = q < .62f ? .9f : 0; break; }
            }
            I *= A; if (I < .012f) continue; int m[3]; ng_mau(c1, c2, t, m);
            if (cong) d[i] = ng_cong(d[i], ng_lan(m, I) << 8);
            else { if (I > 1) I = 1; d[i] = blend((uint32_t)(I * 255) << 24 | (uint32_t)m[0] << 16 | (uint32_t)m[1] << 8 | (uint32_t)m[2], d[i]); }
        }
    }
}

static int ng_gach(float x, float y) { int c = (int)floorf(x / 24), r = (int)floorf(y / 24); return c >= 0 && c < ng.ncol && r >= 0 && r < 31 && (ng.cot[c] >> r & 1); }

static void ng_hat(tgt *o) {
    ng_nguon *s = &ng_s; if (ng.dung || !ng.k || o->k != ng.k || !s->hat || !s->mat || ng.y1 <= ng.y0) return;
    int X0 = o->x0 - o->tx, X1 = o->x1 - o->tx, B = 40, sl = 3; float ga = s->mat / 255.f; int64_t t = ng.t;
    for (int c = (X0 - 40) / B - 1; c * B < X1 + 40; c++) for (int j = 0; j < sl; j++) {
        uint32_t h0 = ng_bam((uint32_t)c * 73856093u ^ ((uint32_t)j * 19349663u + 77)); int dai = 2600 + (int)(h0 % 2400); int64_t tt = t + (h0 >> 8) % 5000; uint32_t vong = (uint32_t)(tt / dai), hh = ng_bam(h0 ^ vong * 2654435761u); float f = (float)(tt % dai) / dai;
        if (ng_so(hh + 9) > ga) continue;
        float x = c * B + ng_so(hh + 1) * B, y = ng.y0 + 4 + ng_so(hh + 2) * (ng.y1 - ng.y0 - 6), a1 = ng_so(hh + 3), a2 = ng_so(hh + 4); if (!ng_gach(x, y)) continue;
        float A = sinf(f * 3.14159f), r = 1.2f + a1 * .9f, goc = 0, lat = 1; A = powf(A, .7f);
        switch (s->hat) {
        case 1: y -= f * (16 + a2 * 18); x += 3 * sinf(f * 5 + a1 * 6); A *= .55f + .45f * sinf(t / 130.f + a2 * 40); r *= .9f; break;
        case 2: { float roi = 1 - f; y -= roi * roi * (30 + a2 * 22); x += (a1 - .3f) * 26 * f + 5 * sinf(f * 6 + a2 * 6); goc = a1 * 6 + f * (a2 * 5 - 2.5f); lat = f > .85f ? .9f : fabsf(cosf(f * 9 + a2 * 6)); r = 1.9f + a1 * 1.1f; A = f < .12f ? f / .12f : f > .8f ? (1 - f) / .2f : 1; break; }
        case 3: { float roi = 1 - f; y -= roi * (34 + a2 * 24); x += 6 * sinf(f * 5 + a2 * 6); goc = f * 2 + a1 * 3; r = 1.3f + a1 * 1.1f; A = f < .15f ? f / .15f : f > .85f ? (1 - f) / .15f : 1; A *= .9f; break; }
        case 4: y -= f * (20 + a2 * 20); x += 4 * sinf(f * 6 + a1 * 6); goc = .3f * sinf(f * 8 + a2 * 6); r = 1.7f + a1 * 1.2f; break;
        case 5: { float fl = f * f * .4f + f * .6f; y -= fl * (30 + a2 * 28); x += 7 * sinf(f * 7 + a1 * 6) * f + 6 * f; A *= .6f + .4f * sinf(t / 60.f + a2 * 50); r = (.75f + a1 * .75f) * (1 - f * .45f); break; }
        case 6: y -= f * 9; x += 1.5f * sinf(f * 14 + a1 * 6); r = (1.1f + a1 * 1.3f) * (.5f + .5f * f); A = f > .92f ? 0 : A * .8f; break;
        case 7: y -= f * (18 + a2 * 18); r = .7f + a1 * .9f; A *= .75f; break;
        }
        if (A > .02f) ng_hat1(o, x + o->tx, y + o->ty, r, goc, lat, A > 1 ? 1 : A, s->hat, s->t1, s->t2);
    }
}

#include "ngco.c"

#include <time.h>
/* tu giu muot: nen gach an trung binh qua 9 ms moi khung (khoang 2 giay lien) thi bot 1 muc: 1 hinh duoi nen khong co bong do ; 2 bo ca hat bay. Co lan xuong gach KHONG BAO GIO bo (quan tri 28/12 23:00: "dung cho no cat nhu nay"). Nhe lai 10 giay lien thi
 * thu len muc cu, moi lan thu ma van nang thi lan sau doi lau gap 3. Doi kieu nen thi tinh lai tu dau */
static float ng_tb; static double ng_tk; static int ng_cham, ng_tot, ng_doi = 600;
static double ng_dong(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e3 + t.tv_nsec * 1e-6; }
#ifdef J2N_G3THU
static double ng_do_s[4]; static int ng_do_n, ng_do = -1;      /* chi ban thu: J2N_NGDO=1 in ms / khung cua tung phan nen gach, J2N_NGMUC=0..2 ep muc */
#endif
static void ng_do_khung(double ms) {
#ifdef J2N_G3THU
    if (ng_ep) return;
#endif
    if (ms > 60) ms = 60; ng_tb += ((float)ms - ng_tb) * .05f; if (ng_muc > 0 && ng_tb < 5.5f) { if (++ng_tot > ng_doi) { ng_muc--; ng_tot = ng_cham = 0; if (ng_doi < 20000) ng_doi *= 3; ng_tb = 6; } } else ng_tot = 0;
    if (ng_tb < 9 || ng_muc >= 2) { ng_cham = 0; return; }
    if (++ng_cham > 90) { ng_muc++; ng_cham = 0; ng_tb = 5; }
}
/* o gach khong ve ngay ma gom lai, toi lenh 4 (sau khi ve het nen) chia cho cac luong cung ve: moi o 1 vung rieng cua man hinh nen khong dung nhau */
/* man nhap co net cua bo hinh, cung khung logic voi man o ; ng_nhap: 0 = thieu bo nho */
static tgt ng_man(const tgt *o) { tgt h = *o; h.px = ng_th.px; h.w = ng_th.w; h.h = ng_th.h; h.k = ng_th.k; return h; }
static int ng_nhap(const tgt *o) {
    int k = ng.k, w = (o->w + o->k - 1) / o->k * k, h = (o->h + o->k - 1) / o->k * k; size_t n = (size_t)w * h; if (w <= 0 || h <= 0) return 0;
    if (n > ng_tn) { free(ng_tp); free(ng_tg); ng_tp = (uint32_t *)malloc(n * 4); ng_tg = (uint32_t *)malloc(n * 4); ng_tn = n; if (!ng_tp || !ng_tg) { free(ng_tp); free(ng_tg); ng_tp = ng_tg = 0; ng_tn = 0; return 0; } }
    int nx = o->w > w ? o->w : w; if (nx > ng_txn) { free(ng_tx); ng_tx = (int *)malloc(sizeof(int) * (size_t)nx); ng_txn = ng_tx ? nx : 0; if (!ng_tx) return 0; }
    ng_th = *o; ng_th.px = ng_tp; ng_th.w = w; ng_th.h = h; ng_th.k = k; return 1;
}
/* vung logic [x0, x1) x [y0, y1) cua man o -> man nhap, giu 1 ban de biet diem nao bi ve len */
static void ng_vao(const tgt *o, const tgt *h, int x0, int y0, int x1, int y1) {
    int K = o->k, k = h->k, a = x0 * k, b = x1 * k, c = y0 * k, d = y1 * k; if (a < 0) a = 0; if (c < 0) c = 0; if (b > h->w) b = h->w; if (d > h->h) d = h->h; if (a >= b) return;
    for (int x = a; x < b; x++) { int u = (x * K + K / 2) / k; ng_tx[x] = u < o->w ? u : o->w - 1; }
    for (int y = c; y < d; y++) { int v = (y * K + K / 2) / k; if (v >= o->h) v = o->h - 1; const uint32_t *p = o->px + (size_t)v * o->w; uint32_t *q = h->px + (size_t)y * h->w; for (int x = a; x < b; x++) q[x] = p[ng_tx[x]]; memcpy(ng_tg + (size_t)y * h->w + a, q + a, (size_t)(b - a) * 4); }
}
/* man nhap -> man o. het = 1: ca vung ; 0: chi nhung diem da bi ve len */
static void ng_ra(tgt *o, const tgt *h, int x0, int y0, int x1, int y1, int het) {
    int K = o->k, k = h->k; if (x0 < o->x0) x0 = o->x0; if (y0 < o->y0) y0 = o->y0; if (x1 > o->x1) x1 = o->x1; if (y1 > o->y1) y1 = o->y1; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; int a = x0 * K, b = x1 * K, c = y0 * K, d = y1 * K; if (b > o->w) b = o->w; if (d > o->h) d = o->h; if (a >= b) return;
    for (int x = a; x < b; x++) { int u = (x * k + k / 2) / K; ng_tx[x] = u < h->w ? u : h->w - 1; }
    for (int y = c; y < d; y++) {
        int v = (y * k + k / 2) / K; if (v >= h->h) v = h->h - 1; const uint32_t *p = h->px + (size_t)v * h->w, *g = ng_tg + (size_t)v * h->w; uint32_t *q = o->px + (size_t)y * o->w;
        if (het) for (int x = a; x < b; x++) q[x] = p[ng_tx[x]]; else { int s = ng_tx[a], e = ng_tx[b - 1] + 1; if (!memcmp(p + s, g + s, (size_t)(e - s) * 4)) continue; for (int x = a; x < b; x++) { int u = ng_tx[x]; if (p[u] != g[u]) q[x] = p[u]; } }
    }
}
/* cac hang man co the bi nen dung toi: gach, mep co, tone quanh no, hat bay len */
static void ng_hang(const tgt *o, int ly, int *a, int *b) {
    int r0 = 31, r1 = -1; for (int c = 0; c < ng.ncol; c++) { uint32_t m = ng.cot[c] | ng.via[c]; if (!m) continue; for (int r = 0; r < 31; r++) if (m >> r & 1) { if (r < r0) r0 = r; if (r > r1) r1 = r; } }
    *a = r1 < 0 ? 0 : r0 * 24 - 76 + ly; *b = r1 < 0 ? 0 : r1 * 24 + 24 + 44 + ly; if (*a < o->y0) *a = o->y0; if (*b > o->y1) *b = o->y1; if (*a < 0) *a = 0;
}
/* disp.c goi khi khung vua ve xong: do hoa Thuong giu man x3 ma ca khung ve qua 21 ms (khong kip 40 khung / giay) thi thoi, ha ve x1 cho toi khi mo lai app */
void ng_het_khung(void) {
    if (ng_tdau == 0) return; double d = ng_dong() - ng_tdau; ng_tdau = 0; if (ng_thap || gfx_hdk > 1) return;
#ifdef J2N_G3THU
    { static int cham = -1; if (cham < 0) { const char *e = getenv("J2N_NGCHAM"); cham = e ? atoi(e) : 0; } d += cham; }          /* chi ban thu: gia lam may ve cham them bay nhieu ms */
#endif
    if (d > 80) d = 80;
    ng_tv += ((float)d - ng_tv) * .03f; if (++ng_tsl > 160 && ng_tv > 21) ng_thap = 1;
}
#ifdef J2N_G3THU
void ng_dat_thap(int v) { ng_thap = v; }         /* chi ban thu tren Linux: gia lam may yeu */
#endif
typedef struct { int mx, my, kieu, lx, ly; } ng_vo;
static ng_vo ng_ds[640]; static int ng_nds; static tgt ng_dt;
static void ng_vo1(int l, int i) { (void)l; const ng_vo *v = &ng_ds[i]; tgt o = ng_dt; ng_o(&o, v->mx, v->my, v->kieu, v->lx, v->ly); }
static void ng_xa(void) { int n = ng_nds; ng_nds = 0; if (n < 1) return; c3_mo_luong(); if (n < 8 || c3_ho.nl < 2) for (int i = 0; i < n; i++) ng_vo1(0, i); else c3_chay(ng_vo1, n); }
static void ng_lenh1(int32_t *a, int n, tgt *o, int lx, int ly);
static void ng_lenh(int32_t *a, int n, tgt *o, int lx, int ly) {
    if (n < 5) return;
    int l = a[0]; if (l < 2 || l > 4) { ng_lenh1(a, n, o, lx, ly); return; }
    double t = ng_dong(); ng_lenh1(a, n, o, lx, ly); t = ng_dong() - t; if (l == 2) ng_tk = 0; ng_tk += t; if (l == 4 && ng.k) ng_do_khung(ng_tk);
#ifdef J2N_G3THU
    if (ng_do < 0) { ng_do = getenv("J2N_NGDO") != 0; if (getenv("J2N_NGMUC")) { ng_ep = 1; ng_muc = atoi(getenv("J2N_NGMUC")); } }
    ng_do_s[l - 1] += t; if (l == 4 && ++ng_do_n == 100) { if (ng_do) fprintf(stderr, "[ngdo] khung %.2f o %.2f mep+hat %.2f ms ; muc %d\n", ng_do_s[1] / 100, ng_do_s[2] / 100, ng_do_s[3] / 100, ng_muc); memset(ng_do_s, 0, sizeof ng_do_s); ng_do_n = 0; }
#endif
}
static void ng_lenh1(int32_t *a, int n, tgt *o, int lx, int ly) {
    if (n < 5) return;
    int32_t *kq = a + 4;
    switch (a[0]) {
    case 9: ng_bo_nguon(&ng_s2); *kq = 1; break;
    case 1: {
        int l = a[1], w = a[2], h = a[3], m = a[4]; ng_nguon *s = &ng_s2; ng_b *b = l < 3 ? &s->jpg[l] : l < 6 ? &s->mn[l - 3] : l < 11 ? &s->sp[l - 6] : l == 11 ? &s->so : l >= 13 && l <= 15 ? &s->rg[l - 13] : 0; if (!b || w <= 0 || h <= 0 || m <= 0) { *kq = 0; break; }
        free(b->b); b->b = 0; b->w = w; b->h = h; b->n = m; *kq = 0;
        if (l < 3) { if (n < 5 + (m + 3) / 4) break; b->b = (uint8_t *)malloc((size_t)m); if (b->b) memcpy(b->b, a + 5, (size_t)m); }
        else if (l == 13 || l == 15) { if (n < 5 + (m + 3) / 4) break; b->b = (uint8_t *)malloc((size_t)m); if (b->b) memcpy(b->b, a + 5, (size_t)m); }
        else if (n < 5 + (int64_t)w * h) break;
        else if (l == 11) { b->b = (uint8_t *)malloc((size_t)w * h); if (b->b) for (size_t i = 0; i < (size_t)w * h; i++) b->b[i] = (uint8_t)a[5 + i]; }
        else if (l < 6 || l == 14) { b->b = (uint8_t *)malloc((size_t)w * h * 3); if (b->b) for (size_t i = 0; i < (size_t)w * h; i++) { uint32_t v = (uint32_t)a[5 + i]; b->b[i * 3] = v >> 16; b->b[i * 3 + 1] = v >> 8; b->b[i * 3 + 2] = v; } }
        else { b->b = (uint8_t *)malloc((size_t)w * h * 4); if (b->b) memcpy(b->b, a + 5, (size_t)w * h * 4); }
        *kq = b->b != 0; break;
    }
    case 10: {           /* tham so (byte trong a[5..], a[4] = so byte) */
        const uint8_t *p = (const uint8_t *)(a + 5); int m = a[4]; ng_nguon *s = &ng_s2; if (m < 40 || n < 5 + (m + 3) / 4 || !s->jpg[0].b || !s->mn[0].b) { *kq = 0; break; }
        s->kieu = p[0]; s->nuoc = p[1] & 1; s->ca = p[1] >> 1 & 1; s->manh = p[2]; s->ck = p[3] << 8 | p[4]; if (s->ck < 200) s->ck = 200; s->bx = p[5]; s->by = p[6]; int *mm[4] = {s->m1, s->m2, s->h1, s->h2}; for (int i = 0; i < 12; i++) mm[i / 3][i % 3] = p[7 + i];
        s->hat = p[19]; s->mat = p[20]; for (int i = 0; i < 3; i++) { s->t1[i] = p[21 + i]; s->t2[i] = p[24 + i]; } s->r1 = (p[27] << 8 | p[28]) / 8.f; s->qn = (int8_t)p[29]; s->qt = (int8_t)p[30]; s->nc = p[31] > 8 ? 8 : p[31]; for (int i = 0; i < s->nc * 3; i++) s->ms[i / 3][i % 3] = p[32 + i];
        ng_bo_nguon(&ng_s); ng_s = *s; memset(s, 0, sizeof *s); ng_s.co = 1; ng_ban++; if (!ng_ep) ng_muc = 0; ng_tb = 0; ng_cham = ng_tot = 0; ng_doi = 600; *kq = 1; break;
    }
    case 2: ng_nds = 0; if (ng_lech) ng_nghi = 0; else if (ng_tp && ++ng_nghi > 200) { free(ng_tp); free(ng_tg); ng_tp = ng_tg = 0; ng_tn = 0; } ng_lech = 0;
        if (o) {
            int k = o->k; if (gfx_hdk < 2) { k = ng_thap ? 1 : 3; if (!ng_thap) { if (gfx_hd_seen < 3) gfx_hd_seen = 3; if (o->k == 3) ng_tdau = ng_dong(); } }          /* do hoa Thuong: giu man x3 khi ban do co nen moi */
            ng_khung(a, n, k, o); if (ng.k && ng.k != o->k) { ng_lech = ng_nhap(o); if (!ng_lech) ng.k = 0; }
        }
        a[4] = ng.k != 0; break;
    case 3: {            /* a[3]: bit 0 mep duoi co bo via ; bit 1 ve ngay (game ve vat len o nay lien sau do) */
        *kq = 0; if (!o || !ng.k || (o->k != ng.k && !ng_lech)) break; *kq = 1; tgt h_; if (ng_lech) { h_ = ng_man(o); if (a[3] & 2) { ng_o(&h_, a[1], a[2], a[3] & 1, lx, ly); ng_ra(o, &h_, lx, ly, lx + 24, ly + 24, 1); break; } o = &h_; }
        if (a[3] & 2) { ng_o(o, a[1], a[2], a[3] & 1, lx, ly); break; }
        if (ng_nds && (ng_dt.px != o->px || ng_dt.x0 != o->x0 || ng_dt.y0 != o->y0 || ng_dt.x1 != o->x1 || ng_dt.y1 != o->y1) || ng_nds >= 640) ng_xa(); if (!ng_nds) ng_dt = *o; ng_vo *v = &ng_ds[ng_nds++]; v->mx = a[1]; v->my = a[2]; v->kieu = a[3]; v->lx = lx; v->ly = ly; break;
    }
    case 4: if (o && ng_lech) { tgt h_ = ng_man(o); int y0, y1; ng_hang(o, ly, &y0, &y1); ng_vao(o, &h_, o->x0, y0, o->x1, y1); ng_xa(); ng_mep(&h_, lx, ly); if (ng_muc < 2) ng_hat(&h_); ng_ra(o, &h_, o->x0, y0, o->x1, y1, 0); break; }
        if (o) { ng_xa(); ng_mep(o, lx, ly); if (ng_muc < 2) ng_hat(o); } break;
    case 7: nc_tr = a[1]; nc_tg = a[2]; nc_tb = a[3]; nc_tm = a[4]; break;       /* tone cua co quanh nen ; a[4] = do dam 0..255, 0 = de mep cu */
    case 5: ng_bo_nguon(&ng_s); ng_bo_nguon(&ng_s2); ng_bo_dich(&ng_d); ng_bo_dich(&ng_d2); ng.k = 0; ng.nh = 0; break;
    default: break;
    }
}
