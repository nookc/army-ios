/* gfx.c - man hinh (bo dem khung), Graphics, Image (giai ma PNG), Font. Ngu nghia ve bam theo bo chay phoneME cu. */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "natives.h"

#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_GIF
#define STBI_ONLY_BMP
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "font_data.h"
/* lenh vector (ve hang nhanh, hieu ung HD): phai nam truoc moi tep gop ben duoi */
#if defined(__aarch64__)
#include <arm_neon.h>
#define ROW_NEON 1
#elif defined(__SSE2__)
#include <emmintrin.h>
#define ROW_SSE2 1
#endif
#include "hdscale.c"   /* may HD: phong to anh (xBRZ / bicubic). Gop vao day de cac kich ban build khong phai them tep */

#define G(o) ((struct O_javax_microedition_lcdui_Graphics *)(o))
#define IMG(o) ((struct O_javax_microedition_lcdui_Image *)(o))
#define FNT(o) ((struct O_javax_microedition_lcdui_Font *)(o))

/* ------------------------------------------------------------ bo dem man hinh */
uint32_t *gfx_fb;
int gfx_w, gfx_h;

void gfx_init(int w, int h) {
    gfx_w = w;
    gfx_h = h;
    gfx_fb = (uint32_t *)calloc((size_t)w * (size_t)h, 4);
    for (int i = 0; i < w * h; i++) gfx_fb[i] = 0xFF000000u;
}

/* ban 75: doi co man logic luc game dang chay (app man doc xoay ngang khi vao Chien Truong Sinh Ton). Bo dem man thuong thieu cho thi cap cai lon hon, khong tra cai cu
 * (khung dang ve do co the con ghi vao) - chi xay ra lan dau */
void gfx_doi_co(int w, int h) {
    static size_t cho;
    if (w < 16 || h < 16 || w > 4096 || h > 4096) return;
    /* luong khac co the doc duoc rong moi voi cao cu: cho du cho ca hai kieu */
    size_t n = (size_t)(w > gfx_w ? w : gfx_w) * (size_t)(h > gfx_h ? h : gfx_h);
    if (!cho) cho = (size_t)gfx_w * (size_t)gfx_h;
    if (n > cho) {
        uint32_t *m = (uint32_t *)malloc(n * 4);
        if (!m) return;
        for (size_t i = 0; i < n; i++) m[i] = 0xFF000000u;
        gfx_fb = m;
        cho = n;
    }
    if (w > gfx_w) {
        gfx_w = w;
        gfx_h = h;
    } else {
        gfx_h = h;
        gfx_w = w;
    }
}

typedef struct tgt {
    uint32_t *px;
    int w, h;            /* kich thuoc diem anh that cua dich (hang = w) */
    int k;               /* Avatar: diem anh that cho 1 diem logic (man net cao x3), con lai 1 */
    int x0, y0, x1, y1;  /* vung cat [x0,x1) x [y0,y1) trong toa do LOGIC cua dich */
    int tx, ty;
    uint32_t color;      /* 0xFFRRGGBB */
    int hdp;             /* Avatar: ve hinh o diem anh that (man net cao, lop phu dau truong bat) */
} tgt;

/* ban 78: lop giao dien ghi lai cua Chien Truong Sinh Ton (lopve.c) */
#define DL_OW 32
#define DL_OH 16
#define DL_NO 2048
static int dl_mo_co, dl_mo_a[6]; static uint32_t dl_mo;
static int dl_on, dl_co, dl_k, dl_w, dl_h, dl_ow, dl_oh, dl_khung; static uint32_t *dl_px; static uint64_t dl_moi[DL_NO];
static int dl_ghi(jobj self, int loai, jobj ob, uint64_t ma, int64_t x0, int64_t y0, int64_t x1, int64_t y1, int na, const int *a, int rgb, int dong);
static void dl_bo(void);
static int dl_xin;           /* 1: canh 3D sap ve, 2: canh da ve bang GPU, noi goi lo xoa vung canh */
#define DL(self) (dl_on && G(self)->f_img_L && IMG(G(self)->f_img_L)->f_argb__5b && AD(IMG(G(self)->f_img_L)->f_argb__5b, uint32_t) == dl_px)

/* Avatar: khung nay co ve anh net cao (anh dt3/, hd > 1) -> j2n.Ui ve khung sau o man net cao */
volatile int gfx_hd_seen;
volatile int gfx_3d_khung;         /* ban 72: khung nay co ve 3D */

/* ------------------------------------------------------------ may HD (ban "Avatar 250 HD")
 * gfx_hdk = K (2..4): moi dich ve (man hinh, anh mutable) co K diem anh that cho 1 diem logic; game van ve theo toa do
 * logic. Anh bat bien duoc phong to thong minh len dung he so cua dich lan dau duoc ve (Image.big), hinh ve min o diem anh
 * that. 0 = tat (moi thu y nhu truoc). Nen tang dat truoc khi chay game: j2n_set_hd_k(). */
int gfx_hdk;

#define HDK_MAX 6          /* ban 74: may man net cao (iPhone 12 tro len, Android 1080 tro len) ve x5, x6 cho khop diem anh that (truoc toi da x4 roi keo dan 1,1 - 1,5 lan -> mo) */
void j2n_set_hd_k(int k) { gfx_hdk = (k >= 2 && k <= HDK_MAX) ? k : 0; }   /* truoc khi chay game; dang chay: gfx_hd_set_k */

/* anh lon hon muc nay (diem anh that sau phong to) thi phong to it hon / giu nguyen: tranh ngon bo nho */
#include "gon.c"             /* ban 87: hinh tai ve giu o dang bang mau + doan, nho hon ~10 lan */
#include "hdkho.c"
#include "hd3d.c"
#include "hdtheme.c"
#include "hdbong.c"

/* 1 = lan ve nay vao ANH NGOAI MAN HINH net cao (game ve 1 lan roi dung mai, vd nen rung / troi cua ban do, man chao): ban
 * net cao cua anh nguon phai co NGAY - neu ve tam ban goc thi o vuong bi "nuong" vao anh do vinh vien. Moi luong 1 ban (nap
 * ban do co the chay o luong mang, song song voi luong ve). */
static __thread int hd_ngay;

/* lay (va ghim) ban he so rq cua anh bat bien; NULL = chua co (dang lam / khong lam duoc) -> ve tam bang diem anh goc */
/* ban 36: che do anh = co (bit 0-7) + MA chu de (bit 8-12, 0..31). Co thi gop bang OR (anh ve ca o giao dien lan the gioi), con ma chu
 * de la SO: khong duoc OR (1 | 2 = 3 la chu de khac). Ban da lam du dung khi: co can >= co da lam va (khong can chu de hoac cung chu de) */
static inline int hd_mode_du(int co, int can) {
    if (co & HD_MODE_CU) return 0;                  /* lam theo chu de cu (dang lam do luc doi chu de): lam lai */
    int tc = can & HD_MODE_TH;
    return ((co | can) & ~HD_MODE_TH) == (co & ~HD_MODE_TH) && (tc == 0 || tc == (co & HD_MODE_TH));
}
static inline int hd_mode_gop(int co, int can) {
    int tc = can & HD_MODE_TH;
    return ((co | can) & ~(HD_MODE_TH | HD_MODE_CU)) | (tc ? tc : (co & HD_MODE_TH));
}

static hd_ent *hd_get(struct O_javax_microedition_lcdui_Image *im, int rq) {
    int s = im->f_hd_I > 1 ? im->f_hd_I : 1;
    {
        /* duong nhanh khong khoa (hau het lan ve): ghim truoc, kiem tra sau. Ben thu hoi (hd_drop_try) doi trang thai
         * truoc roi moi xem so ghim -> it nhat 1 ben thay ben kia (thu tu toan cuc) nen khong bao gio ve ban da bi bo */
        int sl = im->f_bslot_I - 1;
        if (sl >= 0 && sl < HD_SLOTS) {
            hd_ent *f = &hd_tab[sl];
            __atomic_add_fetch(&f->pins, 1, __ATOMIC_SEQ_CST);
            int st = __atomic_load_n(&f->state, __ATOMIC_SEQ_CST);
            if ((st == HD_READY || st == HD_NONE) && f->gen == (uint32_t)im->f_bgen_I && f->rq == rq
                && hd_mode_du(f->mode, gfx_hd_mode)) {
                f->last = hd_frame_no;
                if (st == HD_READY) return f;
                __atomic_sub_fetch(&f->pins, 1, __ATOMIC_SEQ_CST);
                return 0;               /* khong lam duoc ban net cao: ve ban goc */
            }
            __atomic_sub_fetch(&f->pins, 1, __ATOMIC_SEQ_CST);
        }
    }
    int want_mode = gfx_hd_mode;
    pthread_mutex_lock(&hd_mu);
    if (hd_free_top == -2) {
        hd_free_top = -1;
        for (int i = HD_SLOTS - 1; i >= 0; i--) hd_free_stk[++hd_free_top] = i;
    }
    int slot = im->f_bslot_I - 1;
    hd_ent *e = 0;
    if (slot >= 0 && slot < HD_SLOTS) {
        e = &hd_tab[slot];
        if (e->gen != (uint32_t)im->f_bgen_I || e->state == HD_FREE) e = 0;
        else if (e->rq != rq || (!hd_mode_du(e->mode, gfx_hd_mode) && (e->state == HD_READY || e->state == HD_NONE))) {
            /* doi he so (hiem: K vua doi) / anh tung ve o giao dien nay duoc ve trong the gioi (can khoi noi, bong):
             * bo ban cu neu duoc roi lam lai */
            want_mode = hd_mode_gop(e->mode, gfx_hd_mode);
            if (!hd_drop_try(slot)) {
                pthread_mutex_unlock(&hd_mu);
                return 0;
            }
            e = 0;
        }
    }
    if (!e) {
        if ((!im->f_argb__5b && !im->f_gon__5b) || im->f_w_I <= 0 || im->f_h_I <= 0 || im->f_w_I % s || im->f_h_I % s) {
            pthread_mutex_unlock(&hd_mu);
            return 0;
        }
        int lw = im->f_w_I / s, lh = im->f_h_I / s, k = rq;
        while (k > 1 && k > s && (int64_t)lw * k * lh * k > HD_BIG_MAX) k--;
        size_t est = (size_t)lw * k * lh * k * 4;
        int md = (gfx_hd_fx && im->f_smooth_I != 1) ? want_mode : 0;
        int ok = (k > 1 || s > 1) && (k != s || md != 0);       /* cung he so van lam neu can hieu ung (ban sao da xu ly) */
        if (ok && !hd_room(est, hd_ngay ? 3 : HD_GIU)) {          /* hd_ngay: ve 1 lan vao anh nho cua game (nen ban do) - phai net ngay, khong co lan sau */
            /* het han muc va moi thu dang duoc dung: ve tam ban goc, thu lai o khung sau */
            hd_thieu();
            pthread_mutex_unlock(&hd_mu);
            return 0;
        }
        if (hd_free_top < 0) {
            for (int thu = 0; thu < 8 && hd_free_top < 0; thu++) {
                int v = hd_oldest(3, 0);
                if (v < 0) break;
                hd_drop_try(v);
            }
            if (hd_free_top < 0) {
                pthread_mutex_unlock(&hd_mu);
                return 0;
            }
        }
        slot = hd_free_stk[hd_free_top--];
        e = &hd_tab[slot];
        im->f_bslot_I = slot + 1;
        im->f_bgen_I = (int32_t)e->gen;
        e->rq = rq;
        e->k = k;
        e->px = 0;
        e->rl = 0;
        e->by = 0;
        e->giu = 0;
        e->shd = 0;
        e->shm = 0;
        e->pins = 0;
        e->last = hd_frame_no;
        if (!ok) {
            e->mode = want_mode;        /* khong lam duoc: nho che do de khong thu lai moi lan ve */
            e->state = HD_NONE;
            pthread_mutex_unlock(&hd_mu);
            return 0;
        }
        e->src = im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
        e->gon = e->src ? 0 : AD(im->f_gon__5b, uint32_t);
        e->sw = im->f_w_I;
        e->sh = im->f_h_I;
        e->s = s;
        e->smooth = im->f_smooth_I;
        e->mode = want_mode;        /* che do DA YEU CAU (de so khop lan sau); che do xu ly that la md (anh min: 0) */
        e->pmode = md;
        e->est = est;
        e->next = -1;
        hd_pin[slot] = e->src ? im->f_argb__5b : im->f_gon__5b;
        hd_pend += est;
        if (hd_nworker == 0) hd_start_workers();
        if (hd_nworker < 0 || hd_ngay || (lw * lh <= HD_SYNC_PX && hd_sync_left > 0)) {
            /* anh nho: lam ngay (net tu khung dau), co han muc thoi gian moi khung */
            e->state = HD_BUILD;
            const uint32_t *src = e->src, *gon = e->gon;
            int mode = e->pmode, smooth = e->smooth, sw = e->sw, sh = e->sh;
            pthread_mutex_unlock(&hd_mu);
            uint32_t *bung = src || !gon ? 0 : gon_bung(gon);
            int64_t t0 = hd_now_us();
            int ow = 0, oh = 0, kind = 0, shm = 0;
            uint8_t *shp = 0;
            uint32_t *px = src || bung ? hd_do(bung ? bung : src, sw, sh, s, k, smooth, mode, &ow, &oh, &kind, &shp, &shm) : 0;
            int co = hd_flags_cu;
            free(bung);
            int64_t dt = hd_now_us() - t0;
            pthread_mutex_lock(&hd_mu);
            e->flags = co;
            hd_sync_left -= (int)dt;
            hd_pend -= est;
            hd_pin[slot] = 0;
            e->src = e->gon = 0;
            if (!px) {
                e->state = HD_NONE;
                pthread_mutex_unlock(&hd_mu);
                return 0;
            }
            e->px = px;
            e->w = ow;
            e->h = oh;
            e->kind = kind;
            e->shd = shp;
            e->shm = shm;
            e->by = (size_t)ow * oh * 4 + (shp ? SH_SIZE(ow, shm) : 0);
            hd_bytes += e->by;
            hd_nready++;
            __atomic_store_n(&e->state, HD_READY, __ATOMIC_SEQ_CST);
        } else {
            e->state = HD_WAIT;
            if (hd_qt >= 0) hd_tab[hd_qt].next = slot;
            else hd_qh = slot;
            hd_qt = slot;
            hd_qn++;
            pthread_cond_signal(&hd_cv);
            pthread_mutex_unlock(&hd_mu);
            return 0;
        }
    }
    e->last = hd_frame_no;
    if (hd_ngay && (e->state == HD_WAIT || e->state == HD_BUILD)) {
        /* dang xep hang / dang lam o luong nen: cho xong (toi da ~2 giay; chi xay ra luc nap ban do / man hinh) */
        uint32_t gen = e->gen;
        for (int i = 0; i < 2000 && e->gen == gen && (e->state == HD_WAIT || e->state == HD_BUILD); i++) {
            pthread_mutex_unlock(&hd_mu);
            usleep(1000);
            pthread_mutex_lock(&hd_mu);
        }
        if (e->gen != gen) {
            pthread_mutex_unlock(&hd_mu);
            return 0;
        }
    }
    if (e->state != HD_READY) {
        pthread_mutex_unlock(&hd_mu);
        return 0;
    }
    __atomic_add_fetch(&e->pins, 1, __ATOMIC_SEQ_CST);
    pthread_mutex_unlock(&hd_mu);
    return e;
}

/* bo dem ve cua anh cho dich he so k: diem anh, be rong hang, he so, kieu alpha. *pin != NULL: ve xong phai hd_put(*pin). Ban 87: tra NULL ma *pin cung NULL = hinh gon (im->gon) */
static const uint32_t *img_px(jctx *t, struct O_javax_microedition_lcdui_Image *im, int k, int *stride, int *sc, int *kind,
                              hd_ent **pin) {
    (void)t;
    int s = im->f_hd_I > 1 ? im->f_hd_I : 1;
    *pin = 0;
    if (gfx_hdk > 1 && !im->f_mutable_Z) {
        int rq = k > gfx_hdk ? gfx_hdk : k;     /* k = 1: Canvas rieng (ban ca) - anh net cao hon thi thu nho min */
        if (s != rq || (gfx_hd_mode && im->f_smooth_I != 1) || im->f_bslot_I) {
            hd_ent *e = hd_get(im, rq);
            if (e) {
                *pin = e;
                *stride = e->w;
                *sc = e->k;
                *kind = e->kind;
                return e->px;
            }
        }
    }
    *stride = im->f_w_I;
    *sc = s;
    *kind = im->f_akind_I;
    return im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
}

static int target(jctx *t, jobj g, tgt *o) {
    struct O_javax_microedition_lcdui_Graphics *gr = G(g);
    jobj img = gr->f_img_L;
    if (img) {
        jobj arr = IMG(img)->f_argb__5b;
        if (!arr) {
            rt_npe(t);
            return 0;
        }
        IMG(img)->f_doi_I++;                      /* ban 78: hinh trong anh nay sap doi */
        if (dl_on && IMG(img)->f_dlk_I == dl_khung) dl_bo();      /* anh da duoc ghi vao lop giao dien khung nay ma nay bi ve de: ve lop do truoc */
        o->px = AD(arr, uint32_t);
        o->w = IMG(img)->f_w_I;
        o->h = IMG(img)->f_h_I;
    } else {
        o->px = gfx_fb;
        o->w = gfx_w;
        o->h = gfx_h;
    }
    int k = gr->f_k_I;
    if (k < 1 || k > 8) k = 1;
    o->k = k;
    int lw = o->w / k, lh = o->h / k;   /* kich thuoc logic */
    int x0 = gr->f_cx_I, y0 = gr->f_cy_I;
    int x1 = x0 + gr->f_cw_I, y1 = y0 + gr->f_ch_I;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > lw) x1 = lw;
    if (y1 > lh) y1 = lh;
    o->x0 = x0;
    o->y0 = y0;
    o->x1 = x1;
    o->y1 = y1;
    o->tx = gr->f_tx_I;
    o->ty = gr->f_ty_I;
    o->hdp = gr->f_hdp_Z && k > 1;
    o->color = 0xFF000000u | ((uint32_t)gr->f_color_I & 0xFFFFFFu);
    return x1 > x0 && y1 > y0;
}


static inline uint32_t blend(uint32_t s, uint32_t d) {
    uint32_t a = s >> 24;
    if (a == 255) return s;
    if (a == 0) return d;
    uint32_t ia = 255 - a;
    uint32_t rb = (s & 0xFF00FFu) * a + (d & 0xFF00FFu) * ia + 0x800080u;
    rb = ((rb + ((rb >> 8) & 0xFF00FFu)) >> 8) & 0xFF00FFu;
    uint32_t gg = (s & 0x00FF00u) * a + (d & 0x00FF00u) * ia + 0x008000u;
    gg = ((gg + ((gg >> 8) & 0x00FF00u)) >> 8) & 0x00FF00u;
    uint32_t q = (d >> 24) * ia + 128;          /* do dac cua dich: nen dac thi luon 255 ; lop giao dien tren canh 3D (nen trong) thi cong don */
    return (a + ((q + (q >> 8)) >> 8)) << 24 | rb | gg;
}

/* dem diem anh ve theo loai (thu nghiem, J2N_HDLOG): 0 dac, 1 khoa mau, 2 tron, 3 to mau */
int64_t gfx_dem[4];
int gfx_dem_canh;        /* so lan bat dau ve the gioi (go loi: 1 khung ve the gioi may lan) */

/* to 1 hang cung mau (nhanh) */
static inline void row_fill(uint32_t *d, uint32_t c, int n) {
    int i = 0;
#if defined(__aarch64__)
    {
        uint32_t v4[4] = {c, c, c, c};
        uint32x4_t v = vld1q_u32(v4);
        for (; i + 8 <= n; i += 8) {
            vst1q_u32(d + i, v);
            vst1q_u32(d + i + 4, v);
        }
    }
#elif defined(__SSE2__)
    {
        __m128i v = _mm_set1_epi32((int)c);
        for (; i + 8 <= n; i += 8) {
            _mm_storeu_si128((__m128i *)(d + i), v);
            _mm_storeu_si128((__m128i *)(d + i + 4), v);
        }
    }
#endif
    for (; i < n; i++) d[i] = c;
}

static inline void pset(tgt *o, int x, int y) {
    if (o->k == 1) {
        o->px[(size_t)y * o->w + x] = o->color;
        return;
    }
    int k = o->k;
    uint32_t c = o->color;
    uint32_t *p = o->px + (size_t)y * k * o->w + (size_t)x * k;
    for (int r = 0; r < k; r++, p += o->w)
        for (int i = 0; i < k; i++) p[i] = c;
}

/* ghi gia tri v (da xu ly alpha theo kind) vao diem logic (x, y) */
static inline void pput(tgt *o, int x, int y, uint32_t v, int kind) {
    if (o->k == 1) {
        uint32_t *d = o->px + (size_t)y * o->w + x;
        if (kind == 0) *d = v | 0xFF000000u;
        else if (kind == 1) {
            if (v >> 24) *d = v | 0xFF000000u;
        } else *d = blend(v, *d);
        return;
    }
    if (kind != 0 && (v >> 24) == 0) return;
    int k = o->k;
    uint32_t *p = o->px + (size_t)y * k * o->w + (size_t)x * k;
    if (kind == 2 && (v >> 24) != 255) {
        for (int r = 0; r < k; r++, p += o->w)
            for (int i = 0; i < k; i++) p[i] = blend(v, p[i]);
        return;
    }
    v |= 0xFF000000u;
    for (int r = 0; r < k; r++, p += o->w)
        for (int i = 0; i < k; i++) p[i] = v;
}

static inline void plot(tgt *o, int x, int y) {
    if (x >= o->x0 && x < o->x1 && y >= o->y0 && y < o->y1) pset(o, x, y);
}

/* Avatar: chuyen dich sang toa do diem anh that (hinh ve min tren man net cao); tra ve he so cu */
static int phys(tgt *o) {
    int k = o->k;
    o->k = 1;
    o->x0 *= k;
    o->y0 *= k;
    o->x1 *= k;
    o->y1 *= k;
    o->tx *= k;
    o->ty *= k;
    o->hdp = 0;
    return k;
}

/* neo: 0 -> TOP|LEFT; phai co dung 1 bit ngang + 1 bit doc (anh: TOP/BOTTOM/VCENTER, chu: TOP/BOTTOM/BASELINE) */
static int anchor_pos(jctx *t, int anchor, int text, int x, int y, int w, int h, int base, int *ox, int *oy) {
    if (anchor == 0) anchor = 4 | 16;
    int hz = anchor & (1 | 4 | 8);
    int vmask = text ? (16 | 32 | 64) : (16 | 32 | 2);
    int vt = anchor & vmask;
    int allowed = 1 | 4 | 8 | vmask;
    if (!hz || (hz & (hz - 1)) || !vt || (vt & (vt - 1)) || (anchor & ~allowed)) {
        rt_err(t, "java/lang/IllegalArgumentException", "anchor");
        return 0;
    }
    if (hz == 8) x -= w;
    else if (hz == 1) x -= w / 2;
    if (vt == 32) y -= h;
    else if (vt == 2) y -= h / 2;
    else if (vt == 64) y -= base;
    *ox = x;
    *oy = y;
    return 1;
}

/* ------------------------------------------------------------ duong thang (giong draw_line_absolute) */
static void line_abs(tgt *o, int x1, int y1, int x2, int y2) {
    int64_t sx0 = x1, sy0 = y1;
    uint64_t dx = (uint64_t)llabs((int64_t)x2 - sx0), dy = (uint64_t)llabs((int64_t)y2 - sy0);
    int64_t stx = x1 <= x2 ? 1 : -1, sty = y1 <= y2 ? 1 : -1;
    int64_t cl = o->x0, ct = o->y0, cr = (int64_t)o->x1 - 1, cb = (int64_t)o->y1 - 1;
    int xmaj = dx >= dy;
    uint64_t maj = xmaj ? dx : dy, mnr = xmaj ? dy : dx;
    int64_t start = xmaj ? sx0 : sy0, step = xmaj ? stx : sty;
    int64_t lo = xmaj ? cl : ct, hi = xmaj ? cr : cb;
    int64_t first = 0, last = (int64_t)maj;
    if (step > 0) {
        if (lo - start > first) first = lo - start;
        if (hi - start < last) last = hi - start;
    } else {
        if (start - hi > first) first = start - hi;
        if (start - lo < last) last = start - lo;
    }
    if (first > last || last < 0) return;
    if (first < 0) first = 0;
    for (uint64_t s = (uint64_t)first; s <= (uint64_t)last; s++) {
        uint64_t m = 0;
        if (maj != 0 && mnr != 0) {
            uint64_t p = s * mnr;
            m = p / maj + ((p % maj) * 2 >= maj ? 1 : 0);
        }
        int64_t cx = xmaj ? sx0 + stx * (int64_t)s : sx0 + stx * (int64_t)m;
        int64_t cy = xmaj ? sy0 + sty * (int64_t)m : sy0 + sty * (int64_t)s;
        if (cx >= cl && cx <= cr && cy >= ct && cy <= cb) pset(o, (int)cx, (int)cy);
    }
}

void N_javax_microedition_lcdui_Graphics_drawLine(jctx *t, jobj self, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    if (DL(self)) {
        int tx = G(self)->f_tx_I, ty = G(self)->f_ty_I, a[4] = {x1, y1, x2, y2};
        if (dl_ghi(self, 5, 0, 0, (int64_t)(x1 < x2 ? x1 : x2) + tx - 1, (int64_t)(y1 < y2 ? y1 : y2) + ty - 1, (int64_t)(x1 > x2 ? x1 : x2) + tx + 2, (int64_t)(y1 > y2 ? y1 : y2) + ty + 2, 4, a, -1, 0)) return;
    }
    tgt o;
    if (!target(t, self, &o)) return;
    if (o.hdp) {
        int lx1 = x1 + o.tx, ly1 = y1 + o.ty, lx2 = x2 + o.tx, ly2 = y2 + o.ty;
        int k = phys(&o), c = k / 2;
        int X1 = lx1 * k + c, Y1 = ly1 * k + c, X2 = lx2 * k + c, Y2 = ly2 * k + c;
        int xmaj = abs(X2 - X1) >= abs(Y2 - Y1);
        for (int d = -(k - 1) / 2; d <= k / 2; d++) {
            if (xmaj) line_abs(&o, X1, Y1 + d, X2, Y2 + d);
            else line_abs(&o, X1 + d, Y1, X2 + d, Y2);
        }
        return;
    }
    line_abs(&o, x1 + o.tx, y1 + o.ty, x2 + o.tx, y2 + o.ty);
}

/* ban 91b (31/12 "phai muot hon, nhanh hon"): to nen / chep anh nen gan kin man hinh thi chia dong cho cac luong phu. Chi luong ve cua game (la_ve, dat o hdCanh) va chi khi ve thang ra man */
static __thread int la_ve;
static struct { uint32_t *d; const uint32_t *s; size_t dw, ss; int n, h; uint32_t c; } lon_v;
#define LON_HANG 32
static inline void row_opaque(uint32_t *d, const uint32_t *s, int n);
static int lon_duoc(const tgt *o, int w, int h) { if (!la_ve || o->px != gfx_fb || (int64_t)w * h < 220000) return 0; c3_mo_luong(); return 1; }
static void lon_to(int l, int i) { (void)l; for (int y = i * LON_HANG, e = y + LON_HANG < lon_v.h ? y + LON_HANG : lon_v.h; y < e; y++) row_fill(lon_v.d + (size_t)y * lon_v.dw, lon_v.c, lon_v.n); }
static void lon_chep(int l, int i) { (void)l; for (int y = i * LON_HANG, e = y + LON_HANG < lon_v.h ? y + LON_HANG : lon_v.h; y < e; y++) row_opaque(lon_v.d + (size_t)y * lon_v.dw, lon_v.s + (size_t)y * lon_v.ss, lon_v.n); }
static void lon_khoi(int l, int i) { (void)l; size_t a = (size_t)i << 16, n = lon_v.dw - a; if (n > 1 << 16) n = 1 << 16; memcpy(lon_v.d + a, lon_v.s + a, n * 4); }
/* chep n diem (khung vua ve xong -> bo dem hien thi) ; goi tu luong ve */
void gfx_chep_lon(uint32_t *d, const uint32_t *s, size_t n) {
    if (!la_ve || n < 220000) { memcpy(d, s, n * 4); return; }
    c3_mo_luong(); lon_v.d = d; lon_v.s = s; lon_v.dw = n; c3_chay(lon_khoi, (int)((n + 65535) >> 16));
}

static void fill_abs(tgt *o, int x, int y, int w, int h) {
    int x0 = x, y0 = y, x1 = x + w, y1 = y + h;
    if (x0 < o->x0) x0 = o->x0;
    if (y0 < o->y0) y0 = o->y0;
    if (x1 > o->x1) x1 = o->x1;
    if (y1 > o->y1) y1 = o->y1;
    if (x1 <= x0 || y1 <= y0) return;
    uint32_t c = o->color;
    int k = o->k;
    x0 *= k;
    x1 *= k;
    y0 *= k;
    y1 *= k;
    gfx_dem[3] += (int64_t)(x1 - x0) * (y1 - y0);
    if (lon_duoc(o, x1 - x0, y1 - y0)) { lon_v.d = o->px + (size_t)y0 * o->w + x0; lon_v.dw = (size_t)o->w; lon_v.n = x1 - x0; lon_v.h = y1 - y0; lon_v.c = c; c3_chay(lon_to, (lon_v.h + LON_HANG - 1) / LON_HANG); return; }
    for (int yy = y0; yy < y1; yy++) row_fill(o->px + (size_t)yy * o->w + x0, c, x1 - x0);
}

void N_javax_microedition_lcdui_Graphics_fillRect(jctx *t, jobj self, int32_t x, int32_t y, int32_t w, int32_t h) {
    if (w <= 0 || h <= 0) return;
    if (DL(self)) {
        int64_t ax = (int64_t)x + G(self)->f_tx_I, ay = (int64_t)y + G(self)->f_ty_I;
        int a[4] = {x, y, w, h};
        if ((G(self)->f_color_I & 0xFFFFFF) <= 2 && ax <= 0 && ay <= 0 && ax + w >= dl_w && ay + h >= dl_h) dl_bo();      /* xoa ca man bang mau den: co kieu ve rieng */
        else if (dl_ghi(self, 1, 0, 0, ax, ay, ax + w, ay + h, 4, a, -1, 0)) return;
    }
    tgt o;
    if (!target(t, self, &o)) return;
    if (gfx_hdk > 1 && o.k == gfx_hdk && (o.color & 0xFFFFFF) <= 2 && (!G(self)->f_img_L || IMG(G(self)->f_img_L)->f_hd_I <= 1) && x + o.tx <= 0 && y + o.ty <= 0
        && x + o.tx + w >= o.w / o.k && y + o.ty + h >= o.h / o.k && o.x0 <= 0 && o.y0 <= 0 && o.x1 >= o.w / o.k && o.y1 >= o.h / o.k) {
        /* May HD: game xoa ca man hinh bang mau den (ban do / phong nho hon man hinh) -> nen chuyen mau thay cho den tron */
        phys(&o);
        fill_nen(&o);
        return;
    }
    fill_abs(&o, x + o.tx, y + o.ty, w, h);
}

void N_javax_microedition_lcdui_Graphics_drawRect(jctx *t, jobj self, int32_t x, int32_t y, int32_t w, int32_t h) {
    if (w < 0 || h < 0) return;
    if (DL(self)) {
        int64_t ax = (int64_t)x + G(self)->f_tx_I, ay = (int64_t)y + G(self)->f_ty_I;
        int a[4] = {x, y, w, h};
        if (dl_ghi(self, 6, 0, 0, ax - 1, ay - 1, ax + w + 2, ay + h + 2, 4, a, -1, 0)) return;
    }
    tgt o;
    if (!target(t, self, &o)) return;
    int ax = x + o.tx, ay = y + o.ty;
    line_abs(&o, ax, ay, ax + w, ay);
    line_abs(&o, ax, ay, ax, ay + h);
    line_abs(&o, ax + w, ay, ax + w, ay + h);
    line_abs(&o, ax, ay + h, ax + w, ay + h);
}

static int half_mag(int v, int max) {
    int64_t m = v < 0 ? -(int64_t)v : v;
    m /= 2;
    return (int)(m < max ? m : max);
}

static int rounded_contains(int lx, int ly, int w, int h, int rx, int ry) {
    if (lx < 0 || ly < 0 || lx >= w || ly >= h) return 0;
    if (rx <= 0 || ry <= 0 || (lx >= rx && lx < w - rx) || (ly >= ry && ly < h - ry)) return 1;
    double cx = lx < rx ? rx - 0.5 : (w - rx) - 0.5;
    double cy = ly < ry ? ry - 0.5 : (h - ry) - 0.5;
    double nx = (lx + 0.5 - cx) / rx, ny = (ly + 0.5 - cy) / ry;
    return nx * nx + ny * ny <= 1.0;
}

/* doan [L, R] cua hang ly nam trong hinh chu nhat bo goc (dung dung dieu kien rounded_contains); 0 = hang rong */
static int rr_span(int ly, int w, int h, int rx, int ry, int *L, int *R) {
    if (w <= 0 || h <= 0 || ly < 0 || ly >= h) return 0;
    if (rx <= 0 || ry <= 0 || (ly >= ry && ly < h - ry)) {
        *L = 0;
        *R = w - 1;
        return 1;
    }
    int a = 0;
    while (a < w && !rounded_contains(a, ly, w, h, rx, ry)) a++;
    if (a >= w) return 0;
    int b = w - 1;
    while (b > a && !rounded_contains(b, ly, w, h, rx, ry)) b--;
    *L = a;
    *R = b;
    return 1;
}

static void hd_ui(tgt *o, int X, int Y, int Wd, int Hd, int R, int kieu, uint32_t color);
static void hd_ui_kho(tgt *o, int X, int Y, int Wd, int Hd, int R, int kieu, uint32_t color);

static void round_rect(jctx *t, jobj self, int x, int y, int w, int h, int aw, int ah, int fill) {
    if (w <= 0 || h <= 0) return;
    if (DL(self)) {
        int64_t ax = (int64_t)x + G(self)->f_tx_I, ay = (int64_t)y + G(self)->f_ty_I;
        int a[7] = {x, y, w, h, aw, ah, fill};
        if (fill && G(self)->f_hdKieu_I) dl_bo();         /* kieu giao dien doc ca hinh nen ben duoi: ve thang */
        else if (dl_ghi(self, 7, 0, 0, ax - 1, ay - 1, ax + w + 1, ay + h + 1, 7, a, -1, 0)) return;
    }
    tgt o;
    if (!target(t, self, &o)) return;
    if (fill && G(self)->f_hdKieu_I) {
        /* May HD: HdUi dat kieu ve giao dien 3D cho lan fillRoundRect nay (bong do / lop bong sang / nut kinh) */
        int kieu = G(self)->f_hdKieu_I;
        G(self)->f_hdKieu_I = 0;
        if (gfx_hdk > 1 && o.k == gfx_hdk) {
            int k = phys(&o);
            hd_ui_kho(&o, (x + o.tx / k) * k, (y + o.ty / k) * k, w * k, h * k, aw * k / 2, kieu, o.color);
        }
        return;
    }
    int th = 1;   /* do day vien (diem anh dich) */
    if (o.hdp) {
        int k = phys(&o);
        x *= k;
        y *= k;
        w *= k;
        h *= k;
        aw *= k;
        ah *= k;
        th = k;
    }
    int rx = half_mag(aw, w / 2), ry = half_mag(ah, h / 2);
    int ax = x + o.tx, ay = y + o.ty;
    int y0 = ay > o.y0 ? ay : o.y0;
    int y1 = ay + h < o.y1 ? ay + h : o.y1;
    if (ax >= o.x1 || ax + w <= o.x0) return;
    /* v20: tinh theo doan ngang tung hang (hinh chu nhat bo goc la hinh loi -> moi hang la 1 doan lien) thay vi thu
       tung diem cua ca khung - khung vien toan man hinh truoc ton ~3 ms / lan ve, nay ~0,05 ms. Ket qua giong het. */
    int inner = !fill && w > 2 * th && h > 2 * th;
    int rx1 = rx - th > 0 ? rx - th : 0, ry1 = ry - th > 0 ? ry - th : 0;
    for (int yy = y0; yy < y1; yy++) {
        int ly = yy - ay, L, R;
        if (!rr_span(ly, w, h, rx, ry, &L, &R)) continue;
        int iL, iR;
        if (inner && rr_span(ly - th, w - 2 * th, h - 2 * th, rx1, ry1, &iL, &iR)) {
            iL += th;
            iR += th;
            if (iL - 1 >= L) fill_abs(&o, ax + L, yy, (iL - 1 < R ? iL - 1 : R) - L + 1, 1);
            if (iR + 1 <= R) {
                int a = iR + 1 > L ? iR + 1 : L;
                fill_abs(&o, ax + a, yy, R - a + 1, 1);
            }
        } else {
            fill_abs(&o, ax + L, yy, R - L + 1, 1);
        }
    }
}

void N_javax_microedition_lcdui_Graphics_drawRoundRect(jctx *t, jobj self, int32_t x, int32_t y, int32_t w, int32_t h,
                                                       int32_t aw, int32_t ah) {
    round_rect(t, self, x, y, w, h, aw, ah, 0);
}

void N_javax_microedition_lcdui_Graphics_fillRoundRect(jctx *t, jobj self, int32_t x, int32_t y, int32_t w, int32_t h,
                                                       int32_t aw, int32_t ah) {
    round_rect(t, self, x, y, w, h, aw, ah, 1);
}

static int rnd(double v) {
    if (!isfinite(v)) return 0;
    if (v < -2147483648.0) v = -2147483648.0;
    if (v > 2147483647.0) v = 2147483647.0;
    return (int)llround(v);
}

static void arc_draw(tgt *o0, int x, int y, int w, int h, int start, int arcang, int fill);

/* ban 78: vien elip kin day 'day' diem anh that: to 2 doan moi hang nhin thay. Truoc day di vong quanh ca nghin doan thang x 5 lop, vong bo tren ban do nho
 * (ban kinh 700 diem, chi thay mot khuc) ton hon ca phan con lai cua giao dien */
static void vong_kin(tgt *o, int x, int y, int w, int h, int day) {
    double cx = x + o->tx + (w - 1) / 2.0, cy = y + o->ty + (h - 1) / 2.0, rx = (w - 1) / 2.0, ry = (h - 1) / 2.0, ri = rx - day, rj = ry - day;
    int y0 = (int)ceil(cy - ry - 1e-9), y1 = (int)floor(cy + ry + 1e-9);
    if (y0 < o->y0) y0 = o->y0;
    if (y1 > o->y1 - 1) y1 = o->y1 - 1;
    for (int yy = y0; yy <= y1; yy++) {
        double a = (yy - cy) / (ry + .5), q = 1 - a * a, b = rj > 0 ? (yy - cy) / (rj + .5) : 2, p = 1 - b * b;
        if (q < 0) continue;
        double ng = (rx + .5) * sqrt(q);
        int L = (int)ceil(cx - ng - 1e-9), R = (int)floor(cx + ng + 1e-9);
        if (p <= 0 || ri <= 0) {
            fill_abs(o, L, yy, R - L + 1, 1);
            continue;
        }
        double tr = (ri + .5) * sqrt(p);
        int l = (int)ceil(cx - tr - 1e-9) - 1, r = (int)floor(cx + tr + 1e-9) + 1;
        if (l >= L) fill_abs(o, L, yy, l - L + 1, 1);
        if (R >= r) fill_abs(o, r, yy, R - r + 1, 1);
    }
}

static void arc(jctx *t, jobj self, int x, int y, int w, int h, int start, int arcang, int fill) {
    if (w <= 0 || h <= 0 || arcang == 0) return;
    if (DL(self)) {
        int64_t ax = (int64_t)x + G(self)->f_tx_I, ay = (int64_t)y + G(self)->f_ty_I;
        int a[7] = {x, y, w, h, start, arcang, fill};
        if (dl_ghi(self, 8, 0, 0, ax - 1, ay - 1, ax + w + 1, ay + h + 1, 7, a, -1, 0)) return;
    }
    tgt o;
    if (!target(t, self, &o)) return;
    if (o.hdp) {
        int k = phys(&o);
        if (fill) {
            arc_draw(&o, x * k, y * k, w * k, h * k, start, arcang, 1);
        } else if ((arcang >= 360 || arcang <= -360) && w > 2 && h > 2) {
            vong_kin(&o, x * k, y * k, w * k, h * k, k);
        } else {
            for (int i = 0; i < k && w * k - 2 * i > 0 && h * k - 2 * i > 0; i++)
                arc_draw(&o, x * k + i, y * k + i, w * k - 2 * i, h * k - 2 * i, start, arcang, 0);
        }
        return;
    }
    arc_draw(&o, x, y, w, h, start, arcang, fill);
}

static void arc_draw(tgt *o0, int x, int y, int w, int h, int start, int arcang, int fill) {
    if (w <= 0 || h <= 0) return;
    tgt o = *o0;
    int ax = x + o.tx, ay = y + o.ty;
    double cx = ax + (w - 1) / 2.0, cy = ay + (h - 1) / 2.0;
    double rx = (w - 1) / 2.0, ry = (h - 1) / 2.0;
    if (fill && (arcang >= 360 || arcang <= -360) && w >= 3 && h >= 3) {
        /* v8h-33: elip day du to theo hang ngang - quat tu tam de lai ke ho o vong lon (chop trang toan man hinh) */
        int64_t ry0 = (int64_t)ay, ry1 = (int64_t)ay + h;
        if (ry0 < o.y0) ry0 = o.y0;
        if (ry1 > o.y1) ry1 = o.y1;
        for (int64_t yy = ry0; yy < ry1; yy++) {
            double ty = ((double)yy - cy) / (ry + 0.5);
            double q = 1.0 - ty * ty;
            if (q < 0) continue;
            double half = (rx + 0.5) * sqrt(q);
            int64_t xa = (int64_t)ceil(cx - half - 1e-9), xb = (int64_t)floor(cx + half + 1e-9);
            if (xa < o.x0) xa = o.x0;
            if (xb > (int64_t)o.x1 - 1) xb = (int64_t)o.x1 - 1;
            if (xb >= xa) fill_abs(&o, (int)xa, (int)yy, (int)(xb - xa + 1), 1);
        }
        return;
    }
    if (fill && w >= 3 && h >= 3) {
        /* v8h-33: hinh quat to theo diem anh (goc theo quy uoc MIDP: 45 do nam tren duong cheo khung) - khong ho */
        double a0 = (double)(start % 360), sweep = (double)(arcang < -360 ? -360 : arcang > 360 ? 360 : arcang);
        if (sweep < 0) {
            a0 += sweep;
            sweep = -sweep;
        }
        while (a0 < 0) a0 += 360.0;
        int64_t ry0 = (int64_t)ay, ry1 = (int64_t)ay + h, rx0 = (int64_t)ax, rx1 = (int64_t)ax + w;
        if (ry0 < o.y0) ry0 = o.y0;
        if (ry1 > o.y1) ry1 = o.y1;
        if (rx0 < o.x0) rx0 = o.x0;
        if (rx1 > o.x1) rx1 = o.x1;
        const double RAD = 180.0 / 3.14159265358979323846;
        for (int64_t yy = ry0; yy < ry1; yy++) {
            double ty = ((double)yy - cy) / (ry + 0.5);
            for (int64_t xx = rx0; xx < rx1; xx++) {
                double tx = ((double)xx - cx) / (rx + 0.5);
                if (tx * tx + ty * ty > 1.0) continue;
                double ang = (tx == 0 && ty == 0) ? a0 : atan2(-ty, tx) * RAD;
                if (ang < 0) ang += 360.0;
                double d = ang - a0;
                if (d < 0) d += 360.0;
                if (d <= sweep) pset(&o, (int)xx, (int)yy);
            }
        }
        return;
    }
    int ns = start % 360;
    int ca = arcang < -360 ? -360 : arcang > 360 ? 360 : arcang;
    double desired = ceil(fabs((double)ca) * (double)(w > h ? w : h) / 90.0);
    double budget = 8.0 * (o.w / o.k + o.h / o.k);
    if (budget < 64) budget = 64;
    if (budget > 1000000) budget = 1000000;
    int steps = (int)(desired < 1 ? 1 : desired > budget ? budget : desired);
    const double PI = 3.14159265358979323846;
    int px = rnd(cx + rx * cos(ns * PI / 180.0)), py = rnd(cy - ry * sin(ns * PI / 180.0));
    for (int s = 0; s <= steps; s++) {
        double pr = (double)s / steps;
        double a = (ns + ca * pr) * PI / 180.0;
        int qx = rnd(cx + rx * cos(a)), qy = rnd(cy - ry * sin(a));
        line_abs(&o, px, py, qx, qy);
        if (fill) line_abs(&o, rnd(cx), rnd(cy), qx, qy);
        px = qx;
        py = qy;
    }
}

void N_javax_microedition_lcdui_Graphics_fillArc(jctx *t, jobj self, int32_t x, int32_t y, int32_t w, int32_t h,
                                                 int32_t s, int32_t a) {
    arc(t, self, x, y, w, h, s, a, 1);
}

void N_javax_microedition_lcdui_Graphics_drawArc(jctx *t, jobj self, int32_t x, int32_t y, int32_t w, int32_t h,
                                                 int32_t s, int32_t a) {
    arc(t, self, x, y, w, h, s, a, 0);
}

static double edge(int ax, int ay, int bx, int by, int px, int py) {
    return ((double)bx - ax) * ((double)py - ay) - ((double)by - ay) * ((double)px - ax);
}

static int top_left(int ax, int ay, int bx, int by) {
    int64_t ddx = (int64_t)bx - ax, ddy = (int64_t)by - ay;
    return ddy < 0 || (ddy == 0 && ddx > 0);
}

void N_javax_microedition_lcdui_Graphics_fillTriangle(jctx *t, jobj self, int32_t x1, int32_t y1, int32_t x2,
                                                      int32_t y2, int32_t x3, int32_t y3) {
    if (DL(self)) {
        int tx = G(self)->f_tx_I, ty = G(self)->f_ty_I, a[6] = {x1, y1, x2, y2, x3, y3}, xa = x1 < x2 ? x1 : x2, xb = x1 > x2 ? x1 : x2, ya = y1 < y2 ? y1 : y2, yb = y1 > y2 ? y1 : y2;
        if (x3 < xa) xa = x3; if (x3 > xb) xb = x3; if (y3 < ya) ya = y3; if (y3 > yb) yb = y3;
        if (dl_ghi(self, 9, 0, 0, (int64_t)xa + tx - 1, (int64_t)ya + ty - 1, (int64_t)xb + tx + 2, (int64_t)yb + ty + 2, 6, a, -1, 0)) return;
    }
    tgt o;
    if (!target(t, self, &o)) return;
    x1 += o.tx; y1 += o.ty; x2 += o.tx; y2 += o.ty; x3 += o.tx; y3 += o.ty;
    double area = edge(x1, y1, x2, y2, x3, y3);
    if (area == 0) {
        line_abs(&o, x1, y1, x2, y2);
        line_abs(&o, x2, y2, x3, y3);
        line_abs(&o, x3, y3, x1, y1);
        return;
    }
    if (area < 0) {
        int tx_ = x2; x2 = x3; x3 = tx_;
        int ty_ = y2; y2 = y3; y3 = ty_;
    }
    int minx = x1 < x2 ? (x1 < x3 ? x1 : x3) : (x2 < x3 ? x2 : x3);
    int maxx = x1 > x2 ? (x1 > x3 ? x1 : x3) : (x2 > x3 ? x2 : x3);
    int miny = y1 < y2 ? (y1 < y3 ? y1 : y3) : (y2 < y3 ? y2 : y3);
    int maxy = y1 > y2 ? (y1 > y3 ? y1 : y3) : (y2 > y3 ? y2 : y3);
    if (minx < o.x0) minx = o.x0;
    if (miny < o.y0) miny = o.y0;
    if (maxx > o.x1 - 1) maxx = o.x1 - 1;
    if (maxy > o.y1 - 1) maxy = o.y1 - 1;
    int t1 = top_left(x1, y1, x2, y2), t2 = top_left(x2, y2, x3, y3), t3 = top_left(x3, y3, x1, y1);
    for (int yy = miny; yy <= maxy; yy++) {
        for (int xx = minx; xx <= maxx; xx++) {
            double e1 = edge(x1, y1, x2, y2, xx, yy), e2 = edge(x2, y2, x3, y3, xx, yy), e3 = edge(x3, y3, x1, y1, xx, yy);
            if ((e1 > 0 || (e1 == 0 && t1)) && (e2 > 0 || (e2 == 0 && t2)) && (e3 > 0 || (e3 == 0 && t3)))
                pset(&o, xx, yy);
        }
    }
}

/* ------------------------------------------------------------ anh */
static void draw_img(tgt *o, const uint32_t *src, int sstride, int s, int xs, int ys, int w, int h, int tr, int px, int py,
                     int kind);

static int draw_img_lac(tgt *o, const uint32_t *src, int sstride, int k, int xs, int ys, int w, int h, int tr, int px, int py,
                        int kind, int lac);

/* ---- ve 1 hang diem anh (nhanh, 4 diem / buoc bang NEON / SSE2). Ket qua giong het cong thuc blend() tung diem.
 * May HD ve o do net x4 nen so diem anh gap 16 lan: phan lon thoi gian ve khung nam o day. Nhom 4 diem trong suot het
 * thi bo qua, dac het thi chep thang - anh nhan vat (trong dac, ngoai trong suot, vien mong) gan nhu chi con chep. */

/* kind 0: dac (dat alpha 255) */
static inline void row_opaque(uint32_t *d, const uint32_t *s, int n) {
    int i = 0;
#if defined(ROW_NEON)
    const uint32x4_t am = vdupq_n_u32(0xFF000000u);
    for (; i + 4 <= n; i += 4) vst1q_u32(d + i, vorrq_u32(vld1q_u32(s + i), am));
#elif defined(ROW_SSE2)
    const __m128i am = _mm_set1_epi32((int)0xFF000000u);
    for (; i + 4 <= n; i += 4)
        _mm_storeu_si128((__m128i *)(d + i), _mm_or_si128(_mm_loadu_si128((const __m128i *)(s + i)), am));
#endif
    for (; i < n; i++) d[i] = s[i] | 0xFF000000u;
}

/* kind 1: alpha 0 = bo, con lai = dac */
static inline void row_key(uint32_t *d, const uint32_t *s, int n) {
    int i = 0;
#if defined(ROW_NEON)
    const uint32x4_t am = vdupq_n_u32(0xFF000000u);
    for (; i + 4 <= n; i += 4) {
        uint32x4_t sv = vld1q_u32(s + i);
        uint32x4_t a = vshrq_n_u32(sv, 24);
        if (vmaxvq_u32(a) == 0) continue;
        uint32x4_t m = vtstq_u32(sv, am);            /* alpha != 0 */
        vst1q_u32(d + i, vbslq_u32(m, vorrq_u32(sv, am), vld1q_u32(d + i)));
    }
#elif defined(ROW_SSE2)
    const __m128i am = _mm_set1_epi32((int)0xFF000000u), zero = _mm_setzero_si128();
    for (; i + 4 <= n; i += 4) {
        __m128i sv = _mm_loadu_si128((const __m128i *)(s + i));
        __m128i tr = _mm_cmpeq_epi32(_mm_and_si128(sv, am), zero);     /* alpha == 0 */
        int mm = _mm_movemask_epi8(tr);
        if (mm == 0xFFFF) continue;
        __m128i v = _mm_or_si128(sv, am);
        if (mm) {
            __m128i dv = _mm_loadu_si128((const __m128i *)(d + i));
            v = _mm_or_si128(_mm_and_si128(tr, dv), _mm_andnot_si128(tr, v));
        }
        _mm_storeu_si128((__m128i *)(d + i), v);
    }
#endif
    for (; i < n; i++) {
        uint32_t v = s[i];
        if (v >> 24) d[i] = v | 0xFF000000u;
    }
}

/* kind 2: ban trong suot */
static inline void row_blend(uint32_t *d, const uint32_t *s, int n) {
    int i = 0;
#if defined(ROW_NEON)
    const uint32x4_t am = vdupq_n_u32(0xFF000000u);
    const uint16x8_t c128 = vdupq_n_u16(128);
    for (; i + 4 <= n; i += 4) {
        if (i + 16 <= n) {                                  /* ban 91b: 16 diem deu trong / deu dac: lam 1 luot */
            uint32x4_t p0 = vld1q_u32(s + i), p1 = vld1q_u32(s + i + 4), p2 = vld1q_u32(s + i + 8), p3 = vld1q_u32(s + i + 12), va = vandq_u32(vandq_u32(p0, p1), vandq_u32(p2, p3)), vo = vorrq_u32(vorrq_u32(p0, p1), vorrq_u32(p2, p3));
            uint8x8_t ha = vshrn_n_u16(vreinterpretq_u16_u32(vo), 8), hb = vshrn_n_u16(vreinterpretq_u16_u32(va), 8);          /* byte cao cua tung nua: alpha o vi tri le */
            if (!(vget_lane_u64(vreinterpret_u64_u8(ha), 0) & 0xFF00FF00FF00FF00ull)) { i += 12; continue; }
            if ((vget_lane_u64(vreinterpret_u64_u8(hb), 0) & 0xFF00FF00FF00FF00ull) == 0xFF00FF00FF00FF00ull) { vst1q_u32(d + i, p0); vst1q_u32(d + i + 4, p1); vst1q_u32(d + i + 8, p2); vst1q_u32(d + i + 12, p3); i += 12; continue; }
        }
        uint32x4_t sv = vld1q_u32(s + i);
        uint32x4_t a = vshrq_n_u32(sv, 24);
        if (vmaxvq_u32(a) == 0) continue;
        if (vminvq_u32(a) == 255) {
            vst1q_u32(d + i, sv);
            continue;
        }
        uint8x16_t s8 = vreinterpretq_u8_u32(vorrq_u32(sv, am)), d8 = vreinterpretq_u8_u32(vld1q_u32(d + i));
        uint8x16_t a8 = vreinterpretq_u8_u32(vmulq_n_u32(a, 0x01010101u));
        uint8x16_t i8 = vmvnq_u8(a8);
        uint16x8_t lo = vaddq_u16(vaddq_u16(vmull_u8(vget_low_u8(s8), vget_low_u8(a8)), vmull_u8(vget_low_u8(d8), vget_low_u8(i8))), c128);
        uint16x8_t hi = vaddq_u16(vaddq_u16(vmull_u8(vget_high_u8(s8), vget_high_u8(a8)), vmull_u8(vget_high_u8(d8), vget_high_u8(i8))), c128);
        lo = vshrq_n_u16(vaddq_u16(lo, vshrq_n_u16(lo, 8)), 8);
        hi = vshrq_n_u16(vaddq_u16(hi, vshrq_n_u16(hi, 8)), 8);
        uint8x16_t r = vcombine_u8(vmovn_u16(lo), vmovn_u16(hi));
        vst1q_u32(d + i, vreinterpretq_u32_u8(r));          /* do dac = a + d (1 - a) */
    }
#elif defined(ROW_SSE2)
    const __m128i am = _mm_set1_epi32((int)0xFF000000u), zero = _mm_setzero_si128();
    const __m128i c255 = _mm_set1_epi16(255), c128 = _mm_set1_epi16(128);
    for (; i + 4 <= n; i += 4) {
        __m128i sv = _mm_loadu_si128((const __m128i *)(s + i));
        __m128i a = _mm_and_si128(sv, am);
        if (_mm_movemask_epi8(_mm_cmpeq_epi32(a, zero)) == 0xFFFF) continue;
        if (_mm_movemask_epi8(_mm_cmpeq_epi32(a, am)) == 0xFFFF) {
            _mm_storeu_si128((__m128i *)(d + i), sv);
            continue;
        }
        __m128i dv = _mm_loadu_si128((const __m128i *)(d + i));
        __m128i slo = _mm_unpacklo_epi8(sv, zero), shi = _mm_unpackhi_epi8(sv, zero);
        __m128i dlo = _mm_unpacklo_epi8(dv, zero), dhi = _mm_unpackhi_epi8(dv, zero);
        __m128i alo = _mm_shufflehi_epi16(_mm_shufflelo_epi16(slo, 0xFF), 0xFF);
        __m128i ahi = _mm_shufflehi_epi16(_mm_shufflelo_epi16(shi, 0xFF), 0xFF);
        __m128i s1 = _mm_or_si128(sv, am); slo = _mm_unpacklo_epi8(s1, zero); shi = _mm_unpackhi_epi8(s1, zero);        /* do dac = a + d (1 - a) */
        __m128i tlo = _mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(slo, alo), _mm_mullo_epi16(dlo, _mm_sub_epi16(c255, alo))), c128);
        __m128i thi = _mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(shi, ahi), _mm_mullo_epi16(dhi, _mm_sub_epi16(c255, ahi))), c128);
        tlo = _mm_srli_epi16(_mm_add_epi16(tlo, _mm_srli_epi16(tlo, 8)), 8);
        thi = _mm_srli_epi16(_mm_add_epi16(thi, _mm_srli_epi16(thi, 8)), 8);
        _mm_storeu_si128((__m128i *)(d + i), _mm_packus_epi16(tlo, thi));
    }
#endif
    for (; i < n; i++) d[i] = blend(s[i], d[i]);
}

static inline void row_put(uint32_t *d, const uint32_t *s, int n, int kind) {
    gfx_dem[kind & 3] += n;
    if (kind == 0) row_opaque(d, s, n);
    else if (kind == 1) row_key(d, s, n);
    else row_blend(d, s, n);
}

static void blit(tgt *o, const uint32_t *src, int sstride, int sx, int sy, int dx, int dy, int w, int h, int kind) {
    /* cat theo vung cat */
    if (dx < o->x0) { sx += o->x0 - dx; w -= o->x0 - dx; dx = o->x0; }
    if (dy < o->y0) { sy += o->y0 - dy; h -= o->y0 - dy; dy = o->y0; }
    if (dx + w > o->x1) w = o->x1 - dx;
    if (dy + h > o->y1) h = o->y1 - dy;
    if (w <= 0 || h <= 0) return;
    if (kind == 0 && lon_duoc(o, w, h)) { gfx_dem[0] += (int64_t)w * h; lon_v.d = o->px + (size_t)dy * o->w + dx; lon_v.dw = (size_t)o->w; lon_v.s = src + (size_t)sy * sstride + sx; lon_v.ss = (size_t)sstride; lon_v.n = w; lon_v.h = h; c3_chay(lon_chep, (h + LON_HANG - 1) / LON_HANG); return; }
    for (int r = 0; r < h; r++) {
        const uint32_t *s = src + (size_t)(sy + r) * sstride + sx;
        uint32_t *d = o->px + (size_t)(dy + r) * o->w + dx;
        row_put(d, s, w, kind);
    }
}

/* May HD: moc ve the gioi. pha 1 = bat dau ve the gioi (anh duoc ve tu day co khoi noi + bong do);
 * pha 2 = ve xong the gioi: tat che do + hau ky canh (loa sang, tia nang, toi goc, bui sang) len dich hien tai */
void N_javax_microedition_lcdui_Graphics_hdCanh(jctx *t, jobj self, int32_t pha) {
    if (gfx_hdk <= 1) return;
    la_ve = 1;
    if (DL(self)) dl_bo();
    if (((uint32_t)pha >> 24) == 0x50) {
        gfx_khung_phu = pha & 1;        /* ban 66: khung xen giua 2 nhip logic */
        return;
    }
    if (((uint32_t)pha >> 24) == 0x4D) {
        /* le trong 2 ben ban do hep hon man hinh: trai (12 bit) | phai (12 bit), diem logic */
        int l = (pha >> 12) & 0xFFF, r = pha & 0xFFF;
        gfx_le_trai = l > 160 ? 0 : l;
        gfx_le_phai = r > 160 ? 0 : r;
        return;
    }
    if (((uint32_t)pha >> 24) == 0x4F) {
        /* ban 36: chu de may chu bao (0..31; ma cu 0x4870 + n chi toi 7). Linux thu nghiem: bien J2N_THEME de len */
        static int ep = -2;
        if (ep == -2) ep = getenv("J2N_THEME") ? atoi(getenv("J2N_THEME")) : -1;
        gfx_hd_set_theme2(ep >= 0 ? ep : (pha & 0xFF), (pha >> 8) & 1);      /* ban 51: bit 8 = dang o nong trai */
        return;
    }
    if (((uint32_t)pha >> 24) == 0x4E) {
        /* ban 36: nhuom anh mutable dang ve vao (nen troi + rung xa cua ban do - game tu ghep luc vao ban do, may HD khong xu ly
         * anh mutable nen truoc day cay xa van xanh khi bat chu de) theo chu de = 8 bit thap */
        tgt o;
        int th = pha & 0xFF;
        /* ban 51 (quan tri 09/12 "may cai cay phia sau cho no ve do hoa goc"): chu de Giang sinh KHONG nhuom troi + rung xa nua (cay xa
         * thanh khoi xanh nhat than den) - giu anh goc cua game */
        if (th > 0 && gfx_hd_fx >= 1 && target(t, self, &o) && o.px != gfx_fb) {
            if (th == 1) th_tuyet_xa(o.px, o.w, o.h, o.k);
            else th_ground(o.px, o.w, o.h, th, o.k);
        }
        return;
    }
    if (((uint32_t)pha >> 24) == 0x4C) {
        /* nguon sang ban dem: kieu (2 bit) | x + 1024 (12 bit) | y + 256 (10 bit), toa do nhu khi ve (chan cua vat) */
        tgt o;
        if (fx_den_n < DEN_MAX && target(t, self, &o) && o.k == gfx_hdk) {
            fx_den[fx_den_n].x = (short)(((pha >> 10) & 0xFFF) - 1024 + o.tx);
            fx_den[fx_den_n].y = (short)((pha & 0x3FF) - 256 + o.ty);
            fx_den[fx_den_n].kieu = (uint8_t)((pha >> 22) & 3);
            fx_den_n++;
        }
        return;
    }
    if (pha >= 32) {
        gfx_canh_co = pha - 32;         /* co cua canh: 1 ngoai troi, 2 co su song mat dat, 4 ban dem */
        return;
    }
    if (pha >= 16) {
        /* chu de may chu bao (0..4); Linux thu nghiem: bien J2N_THEME de len */
        static int ep = -2;
        if (ep == -2) ep = getenv("J2N_THEME") ? atoi(getenv("J2N_THEME")) : -1;
        gfx_hd_set_theme(ep >= 0 ? ep : pha - 16);
        return;
    }
    int th = gfx_hd_fx >= 1 ? gfx_theme : 0;
    if (pha == 5) {
        /* ban 36: anh tu to khoi san (thu cuoi 3D: da co sang toi, vien, bong duoi chan) -> ve nguyen ban, khong khoi noi / mat na
         * bong do (khoi noi tinh theo mep hinh lam hien vet sang toi la tren than + bong do in len lung thu). Van o trong the gioi;
         * client ve xong bao lai 0x4850 */
        if (gfx_world) gfx_hd_mode = 0;
        return;
    }
    if (pha == 3) {
        gfx_dem_canh++;
        /* sap ve nen (o gach, phong nen): nhuom mau theo chu de + van noi; chuan bi bang danh dau bong do */
        gfx_world = 0;
        gfx_hd_mode = gfx_hd_fx >= 1 ? ((th << 8) | 32 | 128) : 0;
        fx_den_n = 0;
        gfx_le_trai = gfx_le_phai = 0;
        tgt o;
        if (gfx_hd_fx >= 1 && target(t, self, &o) && o.k == gfx_hdk) sh_begin(&o);
        else sh_tgt = 0;
        return;
    }
    if (pha == 1 || pha == 4) {
        /* 1 = vat the dong (nhan vat, thu): khoi noi; 4 = vat the tinh cua ban do (cay, ghe, nha...): them van noi, xu ly
         * theo chu de, cay lay theo gio */
        gfx_world = gfx_hd_fx >= 1;
        gfx_hd_mode = gfx_hd_fx >= 1 ? (3 | (th << 8) | (pha == 4 ? (64 | 128) : 0)) : 0;     /* 1 khoi noi + 2 mat na bong do; chu de o bit 8-12 */
        if (gfx_le_trai > 0 || gfx_le_phai > 0) {
            /* vua ve xong NEN cua ban do hep hon man hinh: lat guong mep nen ra 2 le (truoc khi ve vat the -> chu / vat khong bi
             * lat theo), canh kin man hinh */
            tgt o;
            if (target(t, self, &o) && o.k == gfx_hdk && o.x0 <= 0 && o.x1 * o.k >= o.w)
                fx_lat_le(o.px, o.w, o.h, o.y0 * o.k, o.y1 * o.k, o.k);
            gfx_le_trai = gfx_le_phai = 0;
        }
        return;
    }
    int dang = gfx_world;
    gfx_world = 0;
    gfx_hd_mode = 0;
#if defined(__linux__) && !defined(__ANDROID__)
    {
        static int dem;
        if (getenv("J2N_BONGLOG") && ((dem++ % 90) == 0 || gfx_canh_co == 1)) fprintf(stderr, "[pha2] dang %d fx %d co %d\n", dang, gfx_hd_fx, gfx_canh_co);
    }
#endif
    if (!dang) return;
    tgt o;
    if (!target(t, self, &o)) return;
    if (o.k != gfx_hdk) return;
    if (gfx_hd_fx >= 2) {
        gfx_hd_scene(o.px, o.w, o.h, o.x0 * o.k, o.y0 * o.k, o.x1 * o.k, o.y1 * o.k, o.k, o.tx, o.ty);
    } else {
        /* may yeu da tat hau ky canh: van ve hat cua chu de / buom + la roi (nhe) */
        int X0 = o.x0 * o.k, Y0 = o.y0 * o.k, X1 = o.x1 * o.k, Y1 = o.y1 * o.k;
        if (X0 < 0) X0 = 0;
        if (Y0 < 0) Y0 = 0;
        if (X1 > o.w) X1 = o.w;
        if (Y1 > o.h) Y1 = o.h;
        if (X1 - X0 >= 160 * o.k && Y1 - Y0 >= 120 * o.k) {
            int ngoai = gfx_canh_co & 1;
            int dem = ngoai ? ((gfx_canh_co & 4) ? 1 : 0) : fx_dem(o.px, o.w, X0, Y0, X1, Y1, o.k);
            fx_dem_cu = dem;
            if (ngoai && (gfx_canh_co & 2) && !dem && (!th || th == 5) && gfx_fx_bui > 0) th_life(o.px, o.w, o.h, X0, Y0, X1, Y1, o.k, o.tx);   /* ban 37: + cong vien hoa */
            if (th) th_draw(o.px, o.w, o.h, X0, Y0, X1, Y1, o.k, dem);
        }
    }
}

/* ban 66: chep dao nguoc n diem (nhan vat quay trai) */
static inline void row_dao(uint32_t *d, const uint32_t *s, int n) {
    int i = 0;
#if defined(ROW_NEON)
    for (; i + 4 <= n; i += 4) {
        uint32x4_t v = vrev64q_u32(vld1q_u32(s + n - 4 - i));
        vst1q_u32(d + i, vextq_u32(v, v, 2));
    }
#elif defined(ROW_SSE2)
    for (; i + 4 <= n; i += 4)
        _mm_storeu_si128((__m128i *)(d + i), _mm_shuffle_epi32(_mm_loadu_si128((const __m128i *)(s + n - 4 - i)), 0x1B));
#endif
    for (; i < n; i++) d[i] = s[n - 1 - i];
}

#define GON_VE
#include "gon.c"

/* ban 87: hinh gon -> du diem anh trong argb (mang cua game). 0 = khong co hinh / het bo nho */
static jobj anh_diem(jctx *t, struct O_javax_microedition_lcdui_Image *im) {
    if (!im->f_argb__5b && im->f_gon__5b) {
        const uint32_t *g = AD(im->f_gon__5b, uint32_t);
        jobj m = rt_newarr(t, &rt_arr_I, (int)(g[1] * g[2]));
        if (m) { gon_bung_vao(g, AD(m, uint32_t)); im->f_argb__5b = m; }
    }
    return im->f_argb__5b;
}

/* ban 66: ve anh da nen chay (hdkho.c hd_rl_make) - toa do diem anh that cua dich; tr 0 thuong, 1 lat doc, 2 lat ngang, 3 quay 180 */
static void rl_ve(const tgt *o, const uint32_t *rl, int eh, int xs, int ys, int w, int h, int tr, int px, int py) {
    int vx0 = px > o->x0 ? px : o->x0, vy0 = py > o->y0 ? py : o->y0;
    int vx1 = px + w < o->x1 ? px + w : o->x1, vy1 = py + h < o->y1 ? py + h : o->y1;
    if (vx1 <= vx0 || vy1 <= vy0) return;
    const uint32_t *dau = rl + 1, *vt = dau + eh + 1, *dn = vt + eh, *q = dn + rl[0];
    int lat = tr == 2 || tr == 3, nguoc = tr == 1 || tr == 3;
    int sa = lat ? xs + w - (vx1 - px) : xs + (vx0 - px), sb = lat ? xs + w - (vx0 - px) : xs + (vx1 - px);      /* cot nguon nhin thay [sa, sb) */
    int64_t dem = 0;
    uint32_t tam[1024];
    for (int yy = vy0; yy < vy1; yy++) {
        int sy = ys + (nguoc ? h - 1 - (yy - py) : yy - py);
        if (sy < 0 || sy >= eh) continue;
        uint32_t *d = o->px + (size_t)yy * o->w;
        const uint32_t *p = q + vt[sy];
        for (uint32_t i = dau[sy], het = dau[sy + 1]; i < het; i++) {
            int x = (int)((dn[i] >> 16) & 0x7FFF), n = (int)(dn[i] & 0x7FFF), dac = dn[i] & 0x8000;
            if (x >= sb) break;
            int a = x > sa ? x : sa, b = x + n < sb ? x + n : sb;
            if (dn[i] >> 31) {                      /* doan 1 mau */
                if (a < b) {
                    uint32_t *dd = lat ? d + px + w - (b - xs) : d + px + (a - xs);
                    int m = b - a;
                    dem += m;
                    if (dac) row_fill(dd, p[0], m);
                    else {
                        for (int c = 0; c < m; c += 1024) {
                            int k = m - c < 1024 ? m - c : 1024;
                            if (c == 0) row_fill(tam, p[0], k);
                            row_blend(dd + c, tam, k);
                        }
                    }
                }
                p++;
                continue;
            }
            if (a < b) {
                const uint32_t *s = p + (a - x);
                int m = b - a;
                dem += m;
                if (!lat) {
                    uint32_t *dd = d + px + (a - xs);
                    if (dac) memcpy(dd, s, (size_t)m * 4);
                    else row_blend(dd, s, m);
                } else {
                    uint32_t *dd = d + px + w - (b - xs);
                    if (dac) row_dao(dd, s, m);
                    else {
                        for (int c = 0; c < m; c += 1024) {
                            int k = m - c < 1024 ? m - c : 1024;
                            row_dao(tam, s + m - c - k, k);
                            row_blend(dd + c, tam, k);
                        }
                    }
                }
            }
            p += n;
        }
    }
    gfx_dem[2] += dem;
}

/* ------------------------------------------------------------ ban 66: KHO KHUNG GIAO DIEN
 * Khung menu, nut, bong do... (hd_ui) tinh khoang cach bo goc bang so thuc cho TUNG diem anh, MOI khung: mo 1 bang menu la ton them ~10 ms / khung
 * (hon nua thoi gian ve) -> menu, cua hang, ruong do bi giat. Moi kieu ve deu chi la "phu mau len nen" nen khung cung co + cung mau chi can tinh 1 lan:
 * ve len nen den va nen trang, suy ra mau + do trong suot, nen chay (long khung 1 mau -> gan nhu khong ton bo nho) roi dan lai moi khung.
 * Khung vua gap lan dau (co dang doi luc mo / dong) thi ve thang nhu cu, lan sau gap lai moi luu. */
#define UI_N 96
typedef struct {
    int Wd, Hd, R, kieu, K, le;
    uint32_t color, last;
    uint32_t *rl;
    int lan, w, h;
    size_t by;
} ui_ent;
static ui_ent ui_tab[UI_N];
static size_t ui_bytes;
static pthread_mutex_t ui_mu = PTHREAD_MUTEX_INITIALIZER;
#define UI_MAX ((size_t)48 << 20)

static void ui_bo(ui_ent *e) {
    ui_bytes -= e->by;
    free(e->rl);
    memset(e, 0, sizeof *e);
}

static void ui_lam(ui_ent *e, int K) {
    int le = e->kieu == 11 ? 0 : (e->kieu == 7 || e->kieu == 8 || e->kieu == 10 || e->kieu == 2) ? 2 : 15 * K;       /* bong do ra ngoai khung toi da 14 K */
    int w = e->Wd + 2 * le, h = e->Hd + 2 * le;
    e->lan = -1;                        /* khong luu duoc thi ve thang mai */
    if (w > 4096 || h > 4096 || (int64_t)w * h > 4400000) return;
    size_t n = (size_t)w * h;
    uint32_t *den = (uint32_t *)malloc(n * 4), *tr = (uint32_t *)malloc(n * 4);
    if (den && tr) {
        for (size_t i = 0; i < n; i++) {
            den[i] = 0xFF000000u;
            tr[i] = 0xFFFFFFFFu;
        }
        tgt t;
        memset(&t, 0, sizeof t);
        t.w = w;
        t.h = h;
        t.k = 1;
        t.x1 = w;
        t.y1 = h;
        t.px = den;
        hd_ui(&t, le, le, e->Wd, e->Hd, e->R, e->kieu, e->color);
        t.px = tr;
        hd_ui(&t, le, le, e->Wd, e->Hd, e->R, e->kieu, e->color);
        for (size_t i = 0; i < n; i++) {
            uint32_t b = den[i], c = tr[i];
            int d = (int)((c >> 16) & 255) - (int)((b >> 16) & 255) + (int)((c >> 8) & 255) - (int)((b >> 8) & 255) + (int)(c & 255) - (int)(b & 255);
            int a = 255 - (d + 1) / 3;
            if (a <= 0) {
                den[i] = 0;
                continue;
            }
            if (a >= 255) {
                den[i] = b | 0xFF000000u;
                continue;
            }
            int r = (int)(((b >> 16) & 255) * 255 + a / 2) / a, g = (int)(((b >> 8) & 255) * 255 + a / 2) / a, l = (int)((b & 255) * 255 + a / 2) / a;
            den[i] = ((uint32_t)a << 24) | ((uint32_t)(r > 255 ? 255 : r) << 16) | ((uint32_t)(g > 255 ? 255 : g) << 8) | (uint32_t)(l > 255 ? 255 : l);
        }
        size_t by = 0;
        uint32_t *rl = hd_rl_make(den, w, h, 1, &by);
        if (rl) {
            e->rl = rl;
            e->by = by;
            e->w = w;
            e->h = h;
            e->le = le;
            ui_bytes += by;
        }
    }
    free(den);
    free(tr);
}

static void hd_ui_kho(tgt *o, int X, int Y, int Wd, int Hd, int R, int kieu, uint32_t color) {
    static int tat = -1;
    if (tat < 0) tat = getenv("J2N_UIKHO") ? atoi(getenv("J2N_UIKHO")) == 0 : 0;      /* thu nghiem: J2N_UIKHO=0 ve thang nhu cu */
    if (tat || kieu < 1 || kieu > 11 || Wd <= 0 || Hd <= 0 || (int64_t)Wd * Hd < 2500 || pthread_mutex_trylock(&ui_mu) != 0) {
        hd_ui(o, X, Y, Wd, Hd, R, kieu, color);
        return;
    }
    int K = gfx_hdk > 1 ? gfx_hdk : 1, trong = -1, cu = -1;
    ui_ent *e = 0;
    for (int i = 0; i < UI_N; i++) {
        ui_ent *q = &ui_tab[i];
        if (!q->kieu) {
            if (trong < 0) trong = i;
            continue;
        }
        if (q->Wd == Wd && q->Hd == Hd && q->R == R && q->kieu == kieu && q->color == color && q->K == K) {
            e = q;
            break;
        }
        if (cu < 0 || (int32_t)(q->last - ui_tab[cu].last) < 0) cu = i;
    }
    if (!e) {
        if (trong < 0) {
            ui_bo(&ui_tab[cu]);
            trong = cu;
        }
        e = &ui_tab[trong];
        e->Wd = Wd;
        e->Hd = Hd;
        e->R = R;
        e->kieu = kieu;
        e->color = color;
        e->K = K;
        e->lan = 0;
        e->last = hd_frame_no;
    } else if (!e->rl && e->lan >= 0 && e->last != hd_frame_no && ++e->lan >= 3) {
        ui_lam(e, K);
        while (ui_bytes > UI_MAX) {
            int v = -1;
            for (int i = 0; i < UI_N; i++)
                if (ui_tab[i].rl && &ui_tab[i] != e && (v < 0 || (int32_t)(ui_tab[i].last - ui_tab[v].last) < 0)) v = i;
            if (v < 0) break;
            ui_bo(&ui_tab[v]);
        }
    }
    e->last = hd_frame_no;
    if (e->rl) rl_ve(o, e->rl, e->h, 0, 0, e->w, e->h, 0, X - e->le, Y - e->le);
    else hd_ui(o, X, Y, Wd, Hd, R, kieu, color);
    pthread_mutex_unlock(&ui_mu);
}

/* ve ban net cao dang ghim o dung he so (sc == o->k): da nen thi ve theo doan, chua nen thi ve thuong roi nen (vai anh / khung) */
static void ve_ghim(tgt *o, hd_ent *pin, const uint32_t *src, int stride, int sc, int kind, int xs, int ys, int w, int h, int tr, int px, int py) {
    if (tr >= 0 && tr <= 3) {
        if (!pin->rl && !pin->giu && hd_rl_con > 0 && pin->w * pin->h >= 6000) {
            hd_rl_con--;
            hd_rl_doi(pin, 1);
        }
        if (pin->rl) {
            tgt p = *o;
            p.k = 1;
            p.x0 = o->x0 * sc;
            p.y0 = o->y0 * sc;
            p.x1 = o->x1 * sc;
            p.y1 = o->y1 * sc;
            if (sc > gfx_hd_seen) gfx_hd_seen = sc;
            rl_ve(&p, pin->rl, pin->h, xs * sc, ys * sc, w * sc, h * sc, tr, px * sc, py * sc);
            return;
        }
        src = pin->px;
    } else if (pin->rl && !hd_rl_doi(pin, 0)) {
        return;                         /* luong khac dang ve cung anh nay (rat hiem): bo 1 lan ve */
    } else {
        src = pin->px;
    }
    draw_img(o, src, stride, sc, xs, ys, w, h, tr, px, py, kind);
}

/* ve 1 vung anh (da lay bo dem qua img_px) kem cac hieu ung cua may HD: bong do theo huong nang, chuyen dong song (canh,
 * thu cung, hao quang), cay lay theo gio. Tha ghim neu co. */
/* ban 72: ve nhuom mau (chu mau trong Dao San Boss): mau trang cua hinh -> mau 'm', vien toi giu toi. src: net sc, dich net o->k */
static void ve_mau(tgt *o, const uint32_t *src, int stride, int sc, int xs, int ys, int w, int h, int px, int py, uint32_t m) {
    int k = o->k, x0 = px > o->x0 ? px : o->x0, y0 = py > o->y0 ? py : o->y0, x1 = px + w < o->x1 ? px + w : o->x1, y1 = py + h < o->y1 ? py + h : o->y1;
    uint32_t mr = m >> 16 & 255, mg = m >> 8 & 255, mb = m & 255;
    for (int y = y0 * k; y < y1 * k && y < o->h; y++) {
        const uint32_t *s = src + (size_t)(ys * sc + (y - py * k) * sc / k) * stride;
        uint32_t *d = o->px + (size_t)y * o->w;
        for (int x = x0 * k; x < x1 * k && x < o->w; x++) {
            uint32_t c = s[xs * sc + (x - px * k) * sc / k];
            if (!(c >> 24)) continue;
            d[x] = blend((c & 0xFF000000u) | (c >> 16 & 255) * mr / 255 << 16 | (c >> 8 & 255) * mg / 255 << 8 | (c & 255) * mb / 255, d[x]);
        }
    }
}

/* ban 85: PET SONG DONG (ThuDi.dang -> Graphics 0x54 / 0x55): ve tung hang anh voi cho dat doi theo dang cua pet luc do: nhay len (1/4 diem), co / vuon theo
 * chieu doc (1/4 %), nghieng nguoi (.5 % do cao), uon phan ngon (1/8 diem) ; neo o duong chan. Chi doi hang va dich ngang nen nhanh nhu ve thuong,
 * ve thang tu anh da nen chay, khong phai giai nen. 1 = da ve */
static void rl_hang(uint32_t *d, int x0, int x1, const uint32_t *rl, int eh, int sy, int xs, int w, int lat, int X) {
    const uint32_t *dau = rl + 1, *vt = dau + eh + 1, *dn = vt + eh, *p = dn + rl[0] + vt[sy];
    int a0 = X > x0 ? X : x0, b0 = X + w < x1 ? X + w : x1, sa = lat ? xs + w - (b0 - X) : xs + (a0 - X), sb = lat ? xs + w - (a0 - X) : xs + (b0 - X);
    uint32_t tam[1024];
    if (b0 <= a0) return;
    for (uint32_t i = dau[sy], het = dau[sy + 1]; i < het; i++) {
        int x = (int)((dn[i] >> 16) & 0x7FFF), n = (int)(dn[i] & 0x7FFF), dac = dn[i] & 0x8000, mot = dn[i] >> 31, a = x > sa ? x : sa, b = x + n < sb ? x + n : sb, m = b - a;
        if (x >= sb) break;
        if (m > 0) {
            uint32_t *dd = lat ? d + X + w - (b - xs) : d + X + (a - xs);
            if (mot && dac) row_fill(dd, p[0], m);
            else if (!mot && dac && !lat) memcpy(dd, p + (a - x), (size_t)m * 4);
            else if (!mot && dac) row_dao(dd, p + (a - x), m);
            else for (int c = 0; c < m; c += 1024) {
                int k = m - c < 1024 ? m - c : 1024;
                if (mot) row_fill(tam, p[0], k);
                else if (lat) row_dao(tam, p + (a - x) + m - c - k, k);
                row_blend(dd + c, mot || lat ? tam : p + (a - x) + c, k);
            }
        }
        p += mot ? 1 : n;
    }
}
static __thread int gfx_vung;   /* 1 = lan ve nay la drawRegion (than pet) ; bong tron duoi chan ve bang drawImage thi dung yen */
static int ve_pet(tgt *o, hd_ent *pin, int sc, int kind, int xs, int ys, int w, int h, int tr, int px, int py, int chan, int lac, int uon_) {
    if ((tr != 0 && tr != 2) || w <= 0 || h <= 0 || w > 400 || h > 400) return 0;
    if (!pin->rl && !pin->giu && hd_rl_con > 0 && pin->w * pin->h >= 6000) { hd_rl_con--; hd_rl_doi(pin, 1); }
    int W0 = w * sc, H0 = h * sc, X0 = px * sc, Y0 = py * sc, F = chan == NO_FOOT ? Y0 + H0 : (chan + o->ty) * sc, lat = tr == 2;
    float nhay = (lac >> 16 & 255) * .25f * sc, co = 1.0f + (int8_t)(lac >> 8 & 255) * .0025f, ngh = (int8_t)(lac & 255) * .005f, uon = (int8_t)uon_ * .125f * sc, cao = F - Y0 > 8 ? F - Y0 : 8;
    int ya = (int)floorf(F - nhay - (F - Y0) * co), yb = (int)ceilf(F - nhay + (Y0 + H0 - F) * co), x0 = o->x0 * sc, x1 = o->x1 * sc, y0 = o->y0 * sc, y1 = o->y1 * sc;
    if (x1 > o->w) x1 = o->w;
    if (y1 > o->h) y1 = o->h;
    if (ya < y0) ya = y0;
    if (yb > y1) yb = y1;
    if (sc > gfx_hd_seen) gfx_hd_seen = sc;
    uint32_t hang[1024];
    if (!pin->rl && (lat || kind == 1) && W0 > 1024) return 0;
    for (int Y = ya; Y < yb; Y++) {
        float hs = (F - nhay - (Y + .5f)) / co, q = hs / cao;
        int v = (int)floorf(F - hs) - Y0;
        if (v < 0 || v >= H0) continue;
        int X = X0 + (int)lroundf(hs * ngh + (q > 0 ? uon * q * q : 0)), sy = ys * sc + v;
        if (sy < 0 || sy >= pin->h) continue;
        uint32_t *d = o->px + (size_t)Y * o->w;
        if (pin->rl) { rl_hang(d, x0, x1, pin->rl, pin->h, sy, xs * sc, W0, lat, X); continue; }
        const uint32_t *s = pin->px + (size_t)sy * pin->w + (size_t)xs * sc;
        int a = X > x0 ? X : x0, b = X + W0 < x1 ? X + W0 : x1;
        if (b <= a) continue;
        if (lat) { row_dao(hang, s, W0); s = hang; }
        row_put(d + a, s + (a - X), b - a, kind);
    }
    return 1;
}

static void ve_them_diem(jobj self, tgt *o, struct O_javax_microedition_lcdui_Image *im, hd_ent *pin, const uint32_t *src, int stride,
                    int sc, int kind, int xs, int ys, int w, int h, int tr, int px, int py) {
    if (G(self)->f_hdMau_I && tr == 0) {
        if (!pin || !pin->rl || hd_rl_doi(pin, 0)) ve_mau(o, pin ? pin->px : src, stride, sc, xs, ys, w, h, px, py, (uint32_t)G(self)->f_hdMau_I);
        if (pin) hd_put(pin);
        return;
    }
    int petl = G(self)->f_hdLac_I;
    if (petl & 0x40000000) {
        if (gfx_vung) {
            if (pin && sc == o->k) {
                int chan = G(self)->f_hdChan_I;
                if (gfx_world && gfx_hd_fx >= 1 && chan != NO_FOOT && pin->shd && !G(self)->f_hdChanK_I) sh_cast(o, pin, xs, ys, w, h, tr, px, py, chan, 0);  /* ban 91: nguoi dung tren phi kiem (0x4B + 0x54): chi nghieng, khong do bong len luoi kiem */
                if (ve_pet(o, pin, sc, kind, xs, ys, w, h, tr, px, py, chan, petl, G(self)->f_hdUon_I)) {
                    hd_put(pin);
                    return;
                }
            } else py -= (petl >> 16 & 255) / 4;
        }
        petl = 0;
    }
    if (pin && sc == o->k && gfx_hd_fx >= 1) {
        int lac = petl, chan = G(self)->f_hdChan_I, ck = G(self)->f_hdChanK_I;
        tgt o2;
        tgt *od = o;
        if (gfx_world && chan != NO_FOOT && lac != 3 && pin->shd) sh_cast(o, pin, xs, ys, w, h, tr, px, py, chan, ck != 0);
        if (gfx_world && ck && chan != NO_FOOT && o->px == sh_tgt) {
            /* NHIP THO cua nhan vat: ca nguoi gian / co ~1,7% theo chieu doc quanh duong chan -> moi manh (dau, ao, toc, canh...)
             * dich len / xuong ti le voi do cao cua no (dau nhich ~2 diem anh that, chan dung yen). Dich bang cach doi goc bo
             * dem cua dich di dy hang (diem anh that, min hon 1 diem logic). */
            int FY = (chan + o->ty) * sc;
            int cao = FY - (py * sc + h * sc / 2);
            if (cao > 2 * sc && cao < 130 * sc) {
                float tg = (float)(fx_ms() % 3600000) / 1000.0f;
                float pha = (float)(ck & 0xFF) * (6.2831853f / 256.0f);
                int dy = (int)lroundf(-(float)cao * 0.017f * sinf(tg * 2.3f + pha));
                if (dy > sc) dy = sc;
                else if (dy < -sc) dy = -sc;
                if (dy) {
                    o2 = *o;
                    o2.px = o->px + (ptrdiff_t)dy * o->w;
                    if (dy < 0 && o2.y0 * sc + dy < 0) o2.y0++;             /* giu moi hang ve nam trong bo dem */
                    if (dy > 0 && o2.y1 * sc + dy > o->h) o2.y1--;
                    if (o2.y1 > o2.y0) od = &o2;
                }
            }
        }
        if (lac || (gfx_world && (pin->flags & HDF_PLANT) && tr == 0)) {
            /* co gian / lay: can du diem anh. Anh da nen (vd mon vua o ruong do vua dang mac) thi giai nen va giu luon */
            if (pin->rl && !hd_rl_doi(pin, 0)) {
                hd_put(pin);
                return;
            }
            pin->giu = 1;
            src = pin->px;
        }
        if (lac >= 4 ? draw_img_gio(od, src, stride, sc, xs, ys, w, h, tr, px, py, kind, lac) : lac && draw_img_lac(od, src, stride, sc, xs, ys, w, h, tr, px, py, kind, lac)) {
            hd_put(pin);
            return;
        }
        if (gfx_world && (pin->flags & HDF_PLANT) && tr == 0 && draw_img_sway(od, src, stride, sc, xs, ys, w, h, px, py, kind)) {
            hd_put(pin);
            return;
        }
        ve_ghim(od, pin, src, stride, sc, kind, xs, ys, w, h, tr, px, py);
        hd_put(pin);
        return;
    }
    if (pin) {
        if (sc == o->k) ve_ghim(o, pin, src, stride, sc, kind, xs, ys, w, h, tr, px, py);
        else {
            if (pin->rl && !hd_rl_doi(pin, 0)) {
                hd_put(pin);
                return;
            }
            draw_img(o, pin->px, stride, sc, xs, ys, w, h, tr, px, py, kind);
        }
        hd_put(pin);
        return;
    }
    draw_img(o, src, stride, sc, xs, ys, w, h, tr, px, py, kind);
}

/* ban 87: hinh gon chua co ban phong min thi ve thang tu dang gon ; nhuom mau, xoay 90 do (hiem) thi bung tam */
static void ve_them(jobj self, tgt *o, struct O_javax_microedition_lcdui_Image *im, hd_ent *pin, const uint32_t *src, int stride,
                    int sc, int kind, int xs, int ys, int w, int h, int tr, int px, int py) {
    if (src || pin || !im->f_gon__5b) {
        ve_them_diem(self, o, im, pin, src, stride, sc, kind, xs, ys, w, h, tr, px, py);
        return;
    }
    const uint32_t *g = AD(im->f_gon__5b, uint32_t);
    if ((G(self)->f_hdMau_I && tr == 0) || tr > 3) {
        uint32_t *bung = gon_bung(g);
        if (bung) ve_them_diem(self, o, im, 0, bung, stride, sc, kind, xs, ys, w, h, tr, px, py);
        free(bung);
        return;
    }
    int petl = G(self)->f_hdLac_I;
    if ((petl & 0x40000000) && gfx_vung) py -= (petl >> 16 & 255) / 4;
    gon_ve_anh(o, g, sc, xs, ys, w, h, tr, px, py);
}

static int ve_vung(jctx *t, tgt *o, struct O_javax_microedition_lcdui_Image *im, int xs, int ys, int w, int h, int tr, int xd, int yd, int anchor,
                   int q, int vx, int vy, uint32_t mau);
#define CO_HINH(im) ((im)->f_argb__5b || (im)->f_gon__5b)
static uint64_t dl_dau_anh(jctx *t, struct O_javax_microedition_lcdui_Image *im);
/* ghi 1 lan ve anh vao lop giao dien ; 0 = ve thang (neo sai thi de ham goc bao loi) */
static int dl_ghi_anh(jctx *t, jobj self, struct O_javax_microedition_lcdui_Image *im, int loai, int xs, int ys, int w, int h, int tr, int x, int y, int anchor, int na, const int *a) {
    int px, py, tam = G(self)->f_hdVq_I != 0, q = loai == 3 ? G(self)->f_hdPhong_I & 0xFFFF : 0;
    if (!CO_HINH(im) || w <= 0 || h <= 0) return 0;
    if (q && !tam) {                        /* hinh phong / thu: khung bao theo co sau khi phong */
        w = (int)(((int64_t)w * q + 128) / 256);
        h = (int)(((int64_t)h * q + 128) / 256);
        if (w < 1) w = 1;
        if (h < 1) h = 1;
    }
    if (!anchor_pos(t, anchor, 0, x + G(self)->f_tx_I, y + G(self)->f_ty_I, w, h, 0, &px, &py)) { t->exc = 0; dl_bo(); return 0; }
    int lac = G(self)->f_hdLac_I != 0, W = tr >= 4 ? h : w, H = tr >= 4 ? w : h, r = lac ? 16 : q ? 1 : 0;
    r = dl_ghi(self, loai, (jobj)im, dl_dau_anh(t, im), tam ? -9999 : px - r, tam ? -9999 : py - r, tam ? 99999 : px + W + r, tam ? 99999 : py + H + r, na, a, -1, lac);
    if (r && loai == 3) G(self)->f_hdPhong_I = 0;           /* he so phong chi dung cho 1 lan ve */
    return r;
}

void N_javax_microedition_lcdui_Graphics_drawImage0(jctx *t, jobj self, jobj img, int32_t x, int32_t y, int32_t anchor) {
    struct O_javax_microedition_lcdui_Image *im = IMG(img);
    if (DL(self)) {
        int s = im->f_hd_I > 1 ? im->f_hd_I : 1, a[3] = {x, y, anchor};
        if (dl_ghi_anh(t, self, im, 2, 0, 0, im->f_w_I / s, im->f_h_I / s, 0, x, y, anchor, 3, a)) return;
    }
    tgt o;
    int ok = target(t, self, &o);
    if (t->exc) return;
    int sc = im->f_hd_I > 1 ? im->f_hd_I : 1;
    int lw = im->f_w_I / sc, lh = im->f_h_I / sc;
    int px, py;
    if (G(self)->f_hdVq_I && o.k > 1 && o.k == gfx_hdk) {
        if (!ok || ve_vung(t, &o, im, 0, 0, lw, lh, 0, x, y, anchor, G(self)->f_hdVq_I, G(self)->f_hdVx_I, G(self)->f_hdVy_I, (uint32_t)G(self)->f_hdMau_I)) return;
    }
    if (!anchor_pos(t, anchor, 0, x + o.tx, y + o.ty, lw, lh, 0, &px, &py)) return;
    if (!ok || !CO_HINH(im)) return;
    const uint32_t *src = im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
    if (src && src == o.px) {
        /* ve anh len chinh no: chep tam */
        size_t n = (size_t)im->f_w_I * im->f_h_I;
        uint32_t *tmp = (uint32_t *)malloc(n * 4);
        memcpy(tmp, src, n * 4);
        draw_img(&o, tmp, im->f_w_I, sc, 0, 0, lw, lh, 0, px, py, 2);
        free(tmp);
        return;
    }
    int stride, kind;
    hd_ent *pin;
    hd_ngay = o.k > 1 && o.k == gfx_hdk && G(self)->f_img_L && IMG(G(self)->f_img_L)->f_hd_I > 1;   /* anh ngoai man hinh cua game */
    src = img_px(t, im, o.k, &stride, &sc, &kind, &pin);
    hd_ngay = 0;
    ve_them(self, &o, im, pin, src, stride, sc, kind, 0, 0, lw, lh, 0, px, py);
}

/* bien doi: (lx, ly) dich -> (sx, sy) nguon = base + col*lx + row*ly (giong transform_steps cua bo chay cu) */
static void tsteps(int w, int h, int tr, int *bx, int *by, int *cx, int *cy, int *rx, int *ry) {
    *bx = 0; *by = 0; *cx = 1; *cy = 0; *rx = 0; *ry = 1;
    switch (tr) {
    case 1: *by = h - 1; *ry = -1; break;                                   /* MIRROR_ROT180 */
    case 2: *bx = w - 1; *cx = -1; break;                                   /* MIRROR */
    case 3: *bx = w - 1; *by = h - 1; *cx = -1; *ry = -1; break;            /* ROT180 */
    case 4: *cx = 0; *cy = 1; *rx = 1; *ry = 0; break;                      /* MIRROR_ROT270 */
    case 5: *by = h - 1; *cx = 0; *cy = -1; *rx = 1; *ry = 0; break;        /* ROT90 */
    case 6: *bx = w - 1; *cx = 0; *cy = 1; *rx = -1; *ry = 0; break;        /* ROT270 */
    case 7: *bx = w - 1; *by = h - 1; *cx = 0; *cy = -1; *rx = -1; *ry = 0; break; /* MIRROR_ROT90 */
    default: break;
    }
}

static void region_draw(tgt *o, const uint32_t *src, int sstride, int xs, int ys, int w, int h, int tr, int px, int py,
                        int kind) {
    if (tr == 0) {
        blit(o, src, sstride, xs, ys, px, py, w, h, kind);
        return;
    }
    int ow = (tr >= 4) ? h : w, oh = (tr >= 4) ? w : h;
    int vx0 = px > o->x0 ? px : o->x0, vy0 = py > o->y0 ? py : o->y0;
    int vx1 = px + ow < o->x1 ? px + ow : o->x1, vy1 = py + oh < o->y1 ? py + oh : o->y1;
    if (vx1 <= vx0 || vy1 <= vy0) return;
    int bx, by, cx, cy, rx, ry;
    tsteps(w, h, tr, &bx, &by, &cx, &cy, &rx, &ry);
    const uint32_t *base = src + (size_t)ys * sstride + xs;
    int64_t colstep = (int64_t)cy * sstride + cx, rowstep = (int64_t)ry * sstride + rx;
    int64_t lx0 = vx0 - px, ly0 = vy0 - py;
    int64_t first = ((int64_t)by + (int64_t)cy * lx0 + (int64_t)ry * ly0) * sstride + bx + (int64_t)cx * lx0 + (int64_t)rx * ly0;
    if (tr == 2 || tr == 3) {
        /* lat ngang (nhan vat quay mat) / quay 180: dao hang nguon ra bo dem tam roi ve hang nhanh */
        uint32_t tam[1024];
        int n = vx1 - vx0;
        for (int yy = vy0; yy < vy1; yy++) {
            const uint32_t *sp = base + first + rowstep * (yy - vy0);    /* diem nguon cua cot dau, di lui */
            uint32_t *d = o->px + (size_t)yy * o->w + vx0;
            for (int c = 0; c < n; c += 1024) {
                int m = n - c < 1024 ? n - c : 1024;
                const uint32_t *q = sp - c;
                for (int i = 0; i < m; i++) tam[i] = q[-i];
                row_put(d + c, tam, m, kind);
            }
        }
        return;
    }
    if (tr == 1) {
        /* lat doc: hang nguon di nguoc, cot xuoi */
        for (int yy = vy0; yy < vy1; yy++)
            row_put(o->px + (size_t)yy * o->w + vx0, base + first + rowstep * (yy - vy0), vx1 - vx0, kind);
        return;
    }
    for (int yy = vy0; yy < vy1; yy++) {
        int64_t si = first + rowstep * (yy - vy0);
        uint32_t *d = o->px + (size_t)yy * o->w + vx0;
        for (int xx = vx0; xx < vx1; xx++, si += colstep, d++) {
            uint32_t v = base[si];
            if (kind == 0) *d = v | 0xFF000000u;
            else if (kind == 1) {
                if (v >> 24) *d = v | 0xFF000000u;
            } else *d = blend(v, *d);
        }
    }
}

/* Avatar: ve vung anh len dich voi he so rieng. xs, ys, w, h: toa do LOGIC trong anh; s = diem anh that / diem logic
 * cua anh (anh dt3/: 3); px, py: toa do logic tren dich (he so o->k). k = s = 1 -> dung y nhu cu. */
static void draw_img(tgt *o, const uint32_t *src, int sstride, int s, int xs, int ys, int w, int h, int tr, int px, int py,
                     int kind) {
    if (s < 1) s = 1;
    if (s > gfx_hd_seen) gfx_hd_seen = s;   /* he so lon nhat trong khung: j2n.Ui chon do net man */
    int k = o->k;
    if (s == k) {
        tgt p = *o;
        p.k = 1;
        p.x0 = o->x0 * k;
        p.y0 = o->y0 * k;
        p.x1 = o->x1 * k;
        p.y1 = o->y1 * k;
        region_draw(&p, src, sstride, xs * s, ys * s, w * s, h * s, tr, px * k, py * k, kind);
        return;
    }
    int ow = (tr >= 4) ? h : w, oh = (tr >= 4) ? w : h;
    int bx, by, cx, cy, rx, ry;
    if (s == 1) {
        /* anh thuong len man net cao: moi diem anh thanh o k x k (giong het phong to theo diem anh) */
        int vx0 = px > o->x0 ? px : o->x0, vy0 = py > o->y0 ? py : o->y0;
        int vx1 = px + ow < o->x1 ? px + ow : o->x1, vy1 = py + oh < o->y1 ? py + oh : o->y1;
        if (vx1 <= vx0 || vy1 <= vy0) return;
        tsteps(w, h, tr, &bx, &by, &cx, &cy, &rx, &ry);
        const uint32_t *base = src + (size_t)ys * sstride + xs;
        for (int yy = vy0; yy < vy1; yy++) {
            int ly = yy - py;
            for (int xx = vx0; xx < vx1; xx++) {
                int lx = xx - px;
                int sx = bx + cx * lx + rx * ly, sy = by + cy * lx + ry * ly;
                pput(o, xx, yy, base[(size_t)sy * sstride + sx], kind);
            }
        }
        return;
    }
    /* chung (anh net cao len dich he so khac): lay mau gan nhat theo diem anh that cua dich */
    int64_t X0 = (int64_t)px * k, Y0 = (int64_t)py * k;
    int64_t vx0 = X0 > (int64_t)o->x0 * k ? X0 : (int64_t)o->x0 * k;
    int64_t vy0 = Y0 > (int64_t)o->y0 * k ? Y0 : (int64_t)o->y0 * k;
    int64_t vx1 = X0 + (int64_t)ow * k < (int64_t)o->x1 * k ? X0 + (int64_t)ow * k : (int64_t)o->x1 * k;
    int64_t vy1 = Y0 + (int64_t)oh * k < (int64_t)o->y1 * k ? Y0 + (int64_t)oh * k : (int64_t)o->y1 * k;
    if (vx1 <= vx0 || vy1 <= vy0) return;
    tsteps(w * s, h * s, tr, &bx, &by, &cx, &cy, &rx, &ry);
    const uint32_t *base = src + (size_t)ys * s * sstride + (size_t)xs * s;
    for (int64_t Y = vy0; Y < vy1; Y++) {
        int ly = (int)((Y - Y0) * s / k);
        uint32_t *d = o->px + (size_t)Y * o->w;
        for (int64_t X = vx0; X < vx1; X++) {
            int lx = (int)((X - X0) * s / k);
            int sx = bx + cx * lx + rx * ly, sy = by + cy * lx + ry * ly;
            uint32_t v = base[(size_t)sy * sstride + sx];
            if (kind == 0) d[X] = v | 0xFF000000u;
            else if (kind == 1) {
                if (v >> 24) d[X] = v | 0xFF000000u;
            } else d[X] = blend(v, d[X]);
        }
    }
}

/* May HD - "chuyen dong song": ve vung anh (da o do net cua dich: s == k) co co gian quanh diem neo + nhun doc.
 * lac 1 = canh / duoi / do deo lung (khep mo ngang quanh tam + nhap nho), 2 = thu cung (nhun, bep - gian theo chan),
 * 3 = hao quang (phap phong quanh tam). Pha lech theo vi tri ve de moi nhan vat khong dong deu nhau. Chi ho tro
 * tr = 0 / 2 (khong lat / lat ngang); tra ve 0 neu khong ve duoc (nguoi goi ve binh thuong). */
static int draw_img_lac(tgt *o, const uint32_t *src, int sstride, int k, int xs, int ys, int w, int h, int tr, int px, int py,
                        int kind, int lac) {
    if ((tr != 0 && tr != 2) || w <= 0 || h <= 0 || w > 512 || h > 512) return 0;
    double tg = (double)(fx_ms() % 3600000) / 1000.0 + px * 0.037 + py * 0.011;
    float sx = 1.0f, sy = 1.0f, dy = 0.0f;
    int neo_day = 0;
    if (lac == 1) {
        float f = 0.5f - 0.5f * cosf((float)(tg * 5.2));            /* 0..1 */
        sx = 1.0f - 0.13f * f;
        sy = 1.0f + 0.03f * f;
        dy = -0.9f * k * sinf((float)(tg * 5.2));
    } else if (lac == 2) {
        float f = sinf((float)(tg * 4.0));
        dy = -1.4f * k * (f > 0 ? f : 0);                           /* nhay nhe len roi roi xuong */
        sy = 1.0f + 0.045f * (f > 0 ? f : f * 0.6f);
        sx = 1.0f - 0.03f * (f > 0 ? f : f * 0.6f);
        neo_day = 1;
    } else {
        float f = sinf((float)(tg * 2.6));
        sx = sy = 1.0f + 0.05f * f;
    }
    /* ban 38 (hao quang chuyen dong): sang len / diu xuong theo nhip phap phong + 1 dai sang quet cheo qua (2,4 giay / lan) */
    int sang = 0, quet = -100000, quetRong = 1;
    if (lac == 3) {
        float f = sinf((float)(tg * 2.6));
        sang = (int)(26 + 26 * f);                                  /* 0..52 / 256 sang them */
        float chu = (float)fmod(tg, 2.4) / 2.4f;                    /* 0..1 */
        int dai = w * k + h * k;
        quetRong = dai / 7 + 1;
        quet = (int)(-quetRong * 2 + chu * (dai + quetRong * 4));
    }
    int W0 = w * k, H0 = h * k;
    float W1 = W0 * sx, H1 = H0 * sy;
    float X1 = px * k + (W0 - W1) * 0.5f;
    float Y1 = neo_day ? py * k + (H0 - H1) + dy : py * k + (H0 - H1) * 0.5f + dy;
    int cx0 = o->x0 * k, cy0 = o->y0 * k, cx1 = o->x1 * k, cy1 = o->y1 * k;
    int xa = (int)floorf(X1), xb = (int)ceilf(X1 + W1), ya = (int)floorf(Y1), yb = (int)ceilf(Y1 + H1);
    if (xa < cx0) xa = cx0;
    if (ya < cy0) ya = cy0;
    if (xb > cx1) xb = cx1;
    if (yb > cy1) yb = cy1;
    if (xb <= xa || yb <= ya) return 1;
    float ix = 1.0f / sx, iy = 1.0f / sy;
    const uint32_t *base = src + (size_t)ys * k * sstride + (size_t)xs * k;
    for (int Y = ya; Y < yb; Y++) {
        int v = (int)((Y + 0.5f - Y1) * iy);
        if (v < 0 || v >= H0) continue;
        const uint32_t *row = base + (size_t)v * sstride;
        uint32_t *d = o->px + (size_t)Y * o->w;
        for (int X = xa; X < xb; X++) {
            int u = (int)((X + 0.5f - X1) * ix);
            if (u < 0 || u >= W0) continue;
            uint32_t c = row[tr == 2 ? W0 - 1 - u : u];
            if (lac == 3 && (c >> 24)) {
                /* hao quang: sang theo nhip + dai sang quet (theo duong cheo u + v cua anh goc) */
                int dq = u + v - quet;
                int them = sang;
                if (dq > -quetRong && dq < quetRong) {
                    int q = quetRong - (dq < 0 ? -dq : dq);
                    them += 150 * q / quetRong;
                }
                if (them > 0) {
                    int R = (c >> 16) & 255, G = (c >> 8) & 255, B = c & 255;
                    R += (255 - R) * them >> 8;
                    G += (255 - G) * them >> 8;
                    B += (255 - B) * them >> 8;
                    c = (c & 0xFF000000u) | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
                }
            }
            if (kind == 0) d[X] = c | 0xFF000000u;
            else if ((c >> 24) == 255) d[X] = c;
            else if (c >> 24) d[X] = blend(c, d[X]);
        }
    }
    return 1;
}

/* ---- Avatar ban 61 (quan tri 13/12: "item be voi no k xin, cho no duoc nhu cai nay", "do hoa HD ro net hon"): ve phong / thu 1 vung
 * anh theo he so q / 256 voi LAY MAU MIN tu diem anh THAT cua anh (anh x2 cua may chu) thang ra diem anh that cua dich: thu nho = trung
 * binh o vuong, phong to = noi suy song tuyen; tinh tren mau nhan alpha (khong vien toi). Ket qua giu trong bo nho dem (o do ve lai moi
 * khung). Client: Graphics.setStrokeStyle(0x47000000 | q) truoc drawRegion (OAnh). */
typedef struct { const void *im, *arr; int sx, sy, sw, sh, dw, dh, mo; uint32_t sum; uint32_t *px; unsigned last; } phong_ent;
#define PHONG_N 512                                     /* ban 91: chu cua bang do vui: moi chu 1 cho (truoc 128) */
static phong_ent phong_tab[PHONG_N];
static unsigned phong_tick;
static size_t phong_bytes;

static uint32_t phong_sum(const uint32_t *s, int stride, int sx, int sy, int sw, int sh) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < 16; i++) {
        int x = sx + (int)((int64_t)sw * (2 * (i & 3) + 1) / 8), y = sy + (int)((int64_t)sh * (2 * (i >> 2) + 1) / 8);
        h = (h ^ s[(size_t)y * stride + x]) * 16777619u;
    }
    return h;
}

static uint32_t *phong_make(const uint32_t *src, int stride, int sx, int sy, int sw, int sh, int dw, int dh) {
    uint32_t *out = (uint32_t *)malloc((size_t)dw * dh * 4);
    if (!out) return 0;
    double fx = (double)sw / dw, fy = (double)sh / dh;
    for (int y = 0; y < dh; y++) {
        for (int x = 0; x < dw; x++) {
            double a = 0, r = 0, g = 0, b = 0, wsum = 0;
            if (fx > 1.0 || fy > 1.0) {
                /* thu nho: trung binh cac diem nguon phu o dich (co trong so phan dien tich) */
                double u0 = x * fx, u1 = u0 + fx, v0 = y * fy, v1 = v0 + fy;
                int iu0 = (int)u0, iu1 = (int)ceil(u1), iv0 = (int)v0, iv1 = (int)ceil(v1);
                if (iu1 > sw) iu1 = sw;
                if (iv1 > sh) iv1 = sh;
                for (int v = iv0; v < iv1; v++) {
                    double wy = (v + 1 < v1 ? v + 1 : v1) - (v > v0 ? v : v0);
                    if (wy <= 0) continue;
                    const uint32_t *row = src + (size_t)(sy + v) * stride + sx;
                    for (int u = iu0; u < iu1; u++) {
                        double wx = (u + 1 < u1 ? u + 1 : u1) - (u > u0 ? u : u0);
                        if (wx <= 0) continue;
                        uint32_t c = row[u];
                        double w = wx * wy, al = (c >> 24) / 255.0 * w;
                        a += al; r += ((c >> 16) & 255) * al; g += ((c >> 8) & 255) * al; b += (c & 255) * al; wsum += w;
                    }
                }
            } else {
                /* phong to: noi suy song tuyen */
                double u = (x + 0.5) * fx - 0.5, v = (y + 0.5) * fy - 0.5;
                int u0 = (int)floor(u), v0 = (int)floor(v);
                double du = u - u0, dv = v - v0;
                for (int j = 0; j < 2; j++) {
                    int vv = v0 + j;
                    if (vv < 0) vv = 0;
                    if (vv >= sh) vv = sh - 1;
                    double wy = j ? dv : 1 - dv;
                    for (int i = 0; i < 2; i++) {
                        int uu = u0 + i;
                        if (uu < 0) uu = 0;
                        if (uu >= sw) uu = sw - 1;
                        double w = (i ? du : 1 - du) * wy;
                        uint32_t c = src[(size_t)(sy + vv) * stride + sx + uu];
                        double al = (c >> 24) / 255.0 * w;
                        a += al; r += ((c >> 16) & 255) * al; g += ((c >> 8) & 255) * al; b += (c & 255) * al; wsum += w;
                    }
                }
            }
            uint32_t o = 0;
            if (wsum > 0 && a > 1e-6) {
                double A = a / wsum;
                int ai = (int)(A * 255 + 0.5), ri = (int)(r / a + 0.5), gi = (int)(g / a + 0.5), bi = (int)(b / a + 0.5);
                if (ai > 255) ai = 255;
                if (ri > 255) ri = 255;
                if (gi > 255) gi = 255;
                if (bi > 255) bi = 255;
                if (ai > 0) o = ((uint32_t)ai << 24) | ((uint32_t)ri << 16) | ((uint32_t)gi << 8) | (uint32_t)bi;
            }
            out[(size_t)y * dw + x] = o;
        }
    }
    return out;
}

/* mo: 0 = nguyen do dam ; 1..254 = hinh ve mo di (nut chien truong nguoi choi tu chinh, ban 78) */
static const uint32_t *phong_get(struct O_javax_microedition_lcdui_Image *im, const uint32_t *src, int stride, int sx, int sy,
                                 int sw, int sh, int dw, int dh, int mo) {
    const uint32_t *gon = src || !im->f_gon__5b ? 0 : AD(im->f_gon__5b, uint32_t);
    uint32_t sum = gon ? GON_MA : phong_sum(src, stride, sx, sy, sw, sh);
    const uint32_t *khoa = gon ? gon : src;
    phong_tick++;
    int cu = 0;
    for (int i = 0; i < PHONG_N; i++) {
        phong_ent *e = &phong_tab[i];
        if (e->px && e->im == im && e->arr == khoa && e->sx == sx && e->sy == sy && e->sw == sw && e->sh == sh && e->dw == dw
            && e->dh == dh && e->mo == mo && e->sum == sum) {
            e->last = phong_tick;
            return e->px;
        }
        if (!e->px) cu = i;
        else if (phong_tab[cu].px && e->last < phong_tab[cu].last) cu = i;
    }
    size_t can = (size_t)dw * dh * 4;
    while (phong_bytes + can > (size_t)24 << 20) {
        int v = -1;
        for (int i = 0; i < PHONG_N; i++)
            if (phong_tab[i].px && (v < 0 || phong_tab[i].last < phong_tab[v].last)) v = i;
        if (v < 0) break;
        phong_bytes -= (size_t)phong_tab[v].dw * phong_tab[v].dh * 4;
        free(phong_tab[v].px);
        phong_tab[v].px = 0;
        cu = v;
    }
    phong_ent *e = &phong_tab[cu];
    if (e->px) {
        phong_bytes -= (size_t)e->dw * e->dh * 4;
        free(e->px);
        e->px = 0;
    }
    uint32_t *bung = gon ? gon_bung(gon) : 0;
    if (gon && !bung) return 0;
    uint32_t *p = phong_make(gon ? bung : src, gon ? (int)gon[1] : stride, sx, sy, sw, sh, dw, dh);
    free(bung);
    if (!p) return 0;
    if (mo > 0 && mo < 255) for (int i = 0; i < dw * dh; i++) p[i] = (p[i] & 0xFFFFFF) | (((p[i] >> 24) * (uint32_t)mo + 127) / 255) << 24;
    e->mo = mo;
    e->im = im; e->arr = khoa; e->sx = sx; e->sy = sy; e->sw = sw; e->sh = sh; e->dw = dw; e->dh = dh; e->sum = sum; e->px = p;
    e->last = phong_tick;
    phong_bytes += can;
    return p;
}

/* ve vung (xs, ys, w, h) logic cua anh, phong q / 256, neo theo kich thuoc SAU phong. Tra 0 neu khong lam duoc (ve thuong) */
static int ve_phong(jctx *t, tgt *o, struct O_javax_microedition_lcdui_Image *im, int xs, int ys, int w, int h, int q, int xd,
                    int yd, int anchor, uint32_t mau) {
    int mo = q >> 16 & 255;                                         /* bit 16..23: do dam 1..254, 0 = nguyen (ban 78) */
    q &= 0xFFFF;
    if (q <= 0 || w <= 0 || h <= 0 || !CO_HINH(im)) return 0;
    int s = im->f_hd_I > 1 ? im->f_hd_I : 1, k = o->k;
    if (xs < 0 || ys < 0 || (xs + w) * s > im->f_w_I || (ys + h) * s > im->f_h_I) return 0;
    /* nguon: anh it diem hon man (anh do cu, anh x2 len man x4) -> lay ban may HD da phong min (xBRZ / bicubic, hd_get) roi moi lay mau */
    const uint32_t *nguon = im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
    int stride = im->f_w_I, kind0;
    hd_ent *pin = 0;
    /* ban 62 (quan tri 14/12 03:26 "game phai muot k lag"): chi lay ban phong to (hd_get) khi o dich CAN nhieu diem anh hon anh goc.
     * Hinh to (canh 3D 494 x 350, thu cuoi) thu vao o ruong chi can diem anh goc -> khong bat may dung ban x4 (~2,8 MB / khung, xBRZ
     * ton CPU) chi de thu nho lai: mo ruong nhieu canh / thu khong con giat. */
    int can_w = (int)(((int64_t)w * q * k + 128) / 256), can_h = (int)(((int64_t)h * q * k + 128) / 256);
    if (s < k && gfx_hdk > 1 && (can_w > w * s || can_h > h * s)) {
        int s2;
        const uint32_t *p2 = img_px(t, im, k, &stride, &s2, &kind0, &pin);
        if (pin && !p2 && hd_rl_doi(pin, 0)) p2 = pin->px;          /* ban 66: anh dang nen chay -> giai nen de thu nho */
        if (p2 && s2 > s) {
            nguon = p2;
            s = s2;
        } else {
            if (pin) hd_put(pin);
            pin = 0;
            nguon = im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
            stride = im->f_w_I;
        }
    }
    int sx = xs * s, sy = ys * s, sw = w * s, sh = h * s;
    int lw = (int)(((int64_t)w * q + 128) / 256), lh = (int)(((int64_t)h * q + 128) / 256);
    if (lw < 1) lw = 1;
    if (lh < 1) lh = 1;
    int px, py;
    if (!anchor_pos(t, anchor, 0, xd + o->tx, yd + o->ty, lw, lh, 0, &px, &py)) {
        if (pin) hd_put(pin);
        return 1;
    }
    int dw = (int)(((int64_t)w * q * k + 128) / 256), dh = (int)(((int64_t)h * q * k + 128) / 256);
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    if ((int64_t)dw * dh > 1600 * 1600) {
        if (pin) hd_put(pin);
        return 0;
    }
    const uint32_t *p = phong_get(im, nguon, stride, sx, sy, sw, sh, dw, dh, mo);
    if (pin) hd_put(pin);
    if (!p) return 0;
    /* dat diem anh that: goc (px * k, py * k) va chinh giua phan du khi kich thuoc logic lam tron */
    int X0 = px * k + (lw * k - dw) / 2, Y0 = py * k + (lh * k - dh) / 2;
    tgt r = *o;
    r.k = 1;
    r.x0 = o->x0 * k; r.y0 = o->y0 * k; r.x1 = o->x1 * k; r.y1 = o->y1 * k;
    if (mau) ve_mau(&r, p, dw, 1, 0, 0, dw, dh, X0, Y0, mau);      /* ban 76: 0x49 + 0x47 = vua nhuom vua phong (tia sang, quang sang cua Mo hop) */
    else blit(&r, p, dw, 0, 0, X0, Y0, dw, dh, 2);
    return 1;
}

/* ban 66: ve anh phong q / 256 quanh diem (vx, vy) (Graphics.hdVq): ca nhan vat gom nhieu manh cung to len, moi manh lay tu ban net cao va nho lai
 * (phong_get) nen khung sau chi dan. Chi lat ngang / khong lat (nhan vat khong dung phep xoay). Tra 0 = khong lam duoc, ve thuong */
static int ve_vung(jctx *t, tgt *o, struct O_javax_microedition_lcdui_Image *im, int xs, int ys, int w, int h, int tr, int xd, int yd, int anchor,
                   int q, int vx, int vy, uint32_t mau) {
    if ((tr != 0 && tr != 2) || q <= 0 || w <= 0 || h <= 0 || !CO_HINH(im)) return 0;
    int s = im->f_hd_I > 1 ? im->f_hd_I : 1, k = o->k;
    if (xs < 0 || ys < 0 || (xs + w) * s > im->f_w_I || (ys + h) * s > im->f_h_I) return 0;
    int px, py;
    if (!anchor_pos(t, anchor, 0, xd + o->tx, yd + o->ty, w, h, 0, &px, &py)) return 1;
    int dw = (int)(((int64_t)w * q * k + 128) / 256), dh = (int)(((int64_t)h * q * k + 128) / 256);
    if (dw < 1 || dh < 1 || (int64_t)dw * dh > 1600 * 1600) return 0;
    int ox = vx + o->tx, oy = vy + o->ty;
    int X0 = ox * k + (int)(((int64_t)(px - ox) * k * q) >> 8), Y0 = oy * k + (int)(((int64_t)(py - oy) * k * q) >> 8);
    if (X0 >= o->x1 * k || Y0 >= o->y1 * k || X0 + dw <= o->x0 * k || Y0 + dh <= o->y0 * k) return 1;
    const uint32_t *nguon = im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
    int stride = im->f_w_I, kind0;
    hd_ent *pin = 0;
    if (s < k && gfx_hdk > 1 && (dw > w * s || dh > h * s)) {
        int s2;
        const uint32_t *p2 = img_px(t, im, k, &stride, &s2, &kind0, &pin);
        if (pin && !p2 && hd_rl_doi(pin, 0)) p2 = pin->px;
        if (p2 && s2 > s) {
            nguon = p2;
            s = s2;
        } else {
            if (pin) hd_put(pin);
            pin = 0;
            nguon = im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
            stride = im->f_w_I;
        }
    }
    const uint32_t *p = phong_get(im, nguon, stride, xs * s, ys * s, w * s, h * s, dw, dh, 0);
    if (pin) hd_put(pin);
    if (!p) return 0;
    tgt r = *o;
    r.k = 1;
    r.x0 = o->x0 * k; r.y0 = o->y0 * k; r.x1 = o->x1 * k; r.y1 = o->y1 * k;
    if (tr == 0 && mau) ve_mau(&r, p, dw, 1, 0, 0, dw, dh, X0, Y0, mau);      /* ban 79: chu phong to cung nhuom duoc mau */
    else if (tr == 0) blit(&r, p, dw, 0, 0, X0, Y0, dw, dh, 2);
    else region_draw(&r, p, dw, 0, 0, dw, dh, tr, X0, Y0, 2);
    return 1;
}

#include "ct3d.c"            /* ban 72: may ve 3D cua Dao San Boss (CPU, nhieu luong) */
#include "nengach.c"         /* ban 78: nen gach co hinh chim phat sang, nuoc, ca koi, hat bay */
#include "song.c"            /* ban 88: song, ho, thac, bai cat cua khu ngoai troi do may chu gui */
#ifdef J2N_GL
#include "g3.c"              /* ban 75: may ve GPU (OpenGL ES 3) cua Chien Truong Sinh Ton */
#include "g3nv.c"
#include "g3ct.c"
#include "g3app.c"
#endif
void N_javax_microedition_lcdui_Graphics_drawRegion0(jctx *t, jobj self, jobj img, int32_t xs, int32_t ys, int32_t w,
                                                     int32_t h, int32_t tr, int32_t xd, int32_t yd, int32_t anchor) {
    struct O_javax_microedition_lcdui_Image *im = IMG(img);
    if (tr == C3_MAANH) {                    /* ban 72: hinh nhan vat cho may ve 3D: xs = cho, ys = 0 tam do / 1 canh, (xd, yd) = goc canh trong anh */
        if (anh_diem(t, im)) {
            const uint32_t *p = AD(im->f_argb__5b, uint32_t);
            int k = im->f_hd_I > 1 ? im->f_hd_I : 1, W = im->f_w_I, H = im->f_h_I;
            uint32_t *q = 0;
#ifdef J2N_GL
            if (ys & 8) { g3_nhan_hinh(xs, ys & 3, p, W, H, k, (float)xd, (float)yd, (w == 2) | (ys & 1 && anchor > 0 ? anchor << 4 : 0)); return; }      /* w = 2: anh la 1 tam trong suot (da nhan do trong) ; canh: neo = ma mon (0 = khong biet), xem g3mh.h */
#endif
            if (ys & 2) {                        /* nua tren ve tren nen TRANG, nua duoi cung hinh do tren nen DEN -> tinh ra do trong that */
                H /= 2;
                q = (uint32_t *)malloc((size_t)W * H * 4);
                for (int i = 0; i < W * H; i++) {
                    uint32_t t1 = p[i], d = p[i + W * H];
                    int a = 255 - ((int)(t1 >> 8 & 255) - (int)(d >> 8 & 255)), b1 = 255 - ((int)(t1 & 255) - (int)(d & 255)), r1 = 255 - ((int)(t1 >> 16 & 255) - (int)(d >> 16 & 255));
                    a = (a + b1 + r1 + 1) / 3;
                    if (a <= 2) { q[i] = 0; continue; }
                    if (a > 255) a = 255;
                    int r = (int)(d >> 16 & 255) * 255 / a, g = (int)(d >> 8 & 255) * 255 / a, b = (int)(d & 255) * 255 / a;
                    q[i] = (uint32_t)a << 24 | (uint32_t)(r > 255 ? 255 : r) << 16 | (uint32_t)(g > 255 ? 255 : g) << 8 | (uint32_t)(b > 255 ? 255 : b);
                }
                p = q;
            }
            if ((ys & 1) == 0) c3_av_dat(xs, p, W, H, k);
            else c3_av_canh(xs, p, W, H, k, (float)xd, (float)yd);
            free(q);
        }
        return;
    }
    if (DL(self)) {
        int a[8] = {xs, ys, w, h, tr, xd, yd, anchor};
        if (dl_ghi_anh(t, self, im, 3, xs, ys, w, h, tr, xd, yd, anchor, 8, a)) return;
    }
    tgt o;
    int ok = target(t, self, &o);
    if (t->exc) return;
    {
        int q = G(self)->f_hdPhong_I;
        int vq = G(self)->f_hdVq_I;
        if (vq && o.k > 1 && o.k == gfx_hdk) {
            if (!ok || ve_vung(t, &o, im, xs, ys, w, h, tr, xd, yd, anchor, vq, G(self)->f_hdVx_I, G(self)->f_hdVy_I, (uint32_t)G(self)->f_hdMau_I)) return;
        }
        if (q) {
            G(self)->f_hdPhong_I = 0;
            if (ok && tr == 0 && ve_phong(t, &o, im, xs, ys, w, h, q, xd, yd, anchor, (uint32_t)G(self)->f_hdMau_I)) return;
            if (!ok) return;
        }
    }
    int px, py;
    /* bo chay cu: neo tinh theo kich thuoc vung CHUA bien doi */
    if (!anchor_pos(t, anchor, 0, xd + o.tx, yd + o.ty, w, h, 0, &px, &py)) return;
    if (!ok || !CO_HINH(im)) return;
    const uint32_t *src = im->f_argb__5b ? AD(im->f_argb__5b, uint32_t) : 0;
    int sc = im->f_hd_I > 1 ? im->f_hd_I : 1;
    if (src && src == o.px) {
        size_t n = (size_t)im->f_w_I * im->f_h_I;
        uint32_t *tmp = (uint32_t *)malloc(n * 4);
        memcpy(tmp, src, n * 4);
        draw_img(&o, tmp, im->f_w_I, sc, xs, ys, w, h, tr, px, py, 2);
        free(tmp);
        return;
    }
    int stride, kind;
    hd_ent *pin;
    hd_ngay = o.k > 1 && o.k == gfx_hdk && G(self)->f_img_L && IMG(G(self)->f_img_L)->f_hd_I > 1;   /* anh ngoai man hinh cua game */
    src = img_px(t, im, o.k, &stride, &sc, &kind, &pin);
    hd_ngay = 0;
    gfx_vung = 1;
    ve_them(self, &o, im, pin, src, stride, sc, kind, xs, ys, w, h, tr, px, py);
    gfx_vung = 0;
}

/* ve mang diem anh (diem logic) ; src = 0: ca vung cung 1 mau c */
static void rgb_ve(tgt *o, const uint32_t *src, uint32_t c, int64_t scan, int dx, int dy, int w, int h, int alpha) {
    if (!src && alpha) {                     /* 1 mau trong mo: tron tung hang diem anh that, khong di tung o */
        int k = o->k, x0 = dx > o->x0 ? dx : o->x0, y0 = dy > o->y0 ? dy : o->y0, x1 = dx + w < o->x1 ? dx + w : o->x1, y1 = dy + h < o->y1 ? dy + h : o->y1, n = (x1 - x0) * k;
        if (n <= 0 || y1 <= y0) return;
        static __thread uint32_t hang[8192];
        if (n <= 8192) {
            for (int i = 0; i < n; i++) hang[i] = c;
            for (int y = y0 * k; y < y1 * k; y++) row_blend(o->px + (size_t)y * o->w + x0 * k, hang, n);
            return;
        }
    }
    for (int r = 0; r < h; r++) {
        int yy = dy + r;
        if (yy < o->y0 || yy >= o->y1) continue;
        const uint32_t *s = src ? src + scan * r : 0;
        for (int i = 0; i < w; i++) {
            int xx = dx + i;
            if (xx < o->x0 || xx >= o->x1) continue;
            uint32_t v = s ? s[i] : c;
            if (o->k == 1) {
                uint32_t *d = o->px + (size_t)yy * o->w + xx;
                *d = alpha ? blend(v, *d) : (v | 0xFF000000u);
            } else pput(o, xx, yy, v, alpha ? 2 : 0);
        }
    }
}

#include "lopve.c"           /* ban 78: lop giao dien tren canh 3D chi ve lai cho vua doi */

#define KH_MA 0x4B480000
void kh_lenh(int32_t *a, int n);
void N_javax_microedition_lcdui_Graphics_drawRGB(jctx *t, jobj self, jobj rgb, int32_t off, int32_t scan, int32_t x,
                                                 int32_t y, int32_t w, int32_t h, int32_t alpha) {
    if (!rgb) {
        rt_npe(t);
        return;
    }
    if (off == KH_MA) {                      /* ban 78: kho hinh mon do ma hoa (khoma.c), khong ve gi */
        kh_lenh(AD(rgb, int32_t), (int)ALEN(rgb));
        return;
    }
    if (off == C3_MA) {                      /* ban 72: lenh ve 3D (xem ct3d.c) ; x y w h = vung nhin (diem logic) */
        tgt o;
        if (w <= 0 || h <= 0 || !target(t, self, &o)) { if (AD(rgb, int32_t)[0] == 2) return; o.px = 0; o.k = 1; o.w = 0; o.h = 0; o.tx = o.ty = 0; }
        int k = o.k, x0 = (x + o.tx) * k, y0 = (y + o.ty) * k, x1 = x0 + w * k, y1 = y0 + h * k;
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > o.w) x1 = o.w; if (y1 > o.h) y1 = o.h;
        if (AD(rgb, int32_t)[0] == 2) { gfx_3d_khung = 1; if (gfx_hd_seen < 3) gfx_hd_seen = 3; }      /* ban thuong: khung sau ve tren man net x3 */
        if (dl_on && o.px == dl_px && AD(rgb, int32_t)[0] == 2) dl_bo();    /* hai canh 3D trong 1 khung (khong xay ra) */
        int canh = AD(rgb, int32_t)[0] == 2;    /* lenh khac (xoa anh nhap) co the goi tu luong dung hinh nguoi: khong dung toi trang thai cua luong ve */
        if (canh) dl_xin = 1;
        AD(rgb, int32_t)[3] = c3_lenh(AD(rgb, int32_t), (int)ALEN(rgb), o.px, o.w, x0, y0, x1 - x0, y1 - y0, k, o.h);
        if (canh) {
            if (dl_xin == 2 && !dl_bat(t, self, &o)) for (int j = y0; j < y1; j++) memset(o.px + (size_t)j * o.w + x0, 0, (size_t)(x1 - x0) * 4);
            dl_xin = 0;
        }
        return;
    }
    if (off == SH_MA) { tgt o; int ok = target(t, self, &o); sh_lenh(AD(rgb, int32_t), (int)ALEN(rgb), ok ? &o : 0, x + o.tx, y + o.ty); return; }      /* ban 88: song ho (song.c) */
    if (off == NG_MA) {                      /* ban 78: nen gach (xem nengach.c) ; x y = goc o (diem logic) */
        tgt o; int ok = target(t, self, &o); ng_lenh(AD(rgb, int32_t), (int)ALEN(rgb), ok ? &o : 0, x + o.tx, y + o.ty); return;
    }
    if (w <= 0 || h <= 0) return;
    int64_t len = ALEN(rgb);
    int64_t lo = off + (scan < 0 ? (int64_t)scan * (h - 1) : 0);
    int64_t hi = off + (scan < 0 ? w : (int64_t)scan * (h - 1) + w);
    if (off < 0 || lo < 0 || hi > len) {
        rt_err(t, "java/lang/ArrayIndexOutOfBoundsException", "drawRGB");
        return;
    }
    const uint32_t *src = AD(rgb, uint32_t);
    if (DL(self)) {
        /* 1 mau (o nen mo cua giao dien): chi can nho mau ; nhieu mau: chep rieng */
        uint32_t c = src[off];
        int deu = 1, cho = -1;
        for (int r = 0; r < (scan ? h : 1) && deu; r++) {
            const uint32_t *q = src + off + (int64_t)scan * r;
            for (int i = 0; i < w; i++) if (q[i] != c) { deu = 0; break; }
        }
        uint64_t ma = c;
        if (!deu && (int64_t)w * h <= 1 << 20) {
            if (dl_rgbn + w * h > dl_rgbm) {
                dl_rgbm = (dl_rgbn + w * h) * 3 / 2 + 4096;
                dl_rgb = (uint32_t *)realloc(dl_rgb, (size_t)dl_rgbm * 4);
            }
            cho = dl_rgbn;
            dl_rgbn += w * h;
            for (int r = 0; r < h; r++) for (int i = 0; i < w; i++) ma = (ma ^ (dl_rgb[cho + r * w + i] = src[off + (int64_t)scan * r + i])) * 0x9E3779B97F4A7C15ull, ma ^= ma >> 29;
        }
        int a[6] = {x, y, w, h, alpha != 0, (int)c};
        int64_t ax = (int64_t)x + G(self)->f_tx_I, ay = (int64_t)y + G(self)->f_ty_I;
        if (deu && alpha && ax <= 0 && ay <= 0 && ax + w >= dl_w && ay + h >= dl_h && G(self)->f_cx_I <= 0 && G(self)->f_cy_I <= 0 && G(self)->f_cw_I >= dl_w && G(self)->f_ch_I >= dl_h && !dl_mo_co) {
            int b[6] = {0, 0, dl_w, dl_h, 1, (int)c};
            memcpy(dl_mo_a, b, sizeof b);
            dl_mo = c;
            dl_mo_co = 1;
            return;
        }
        if (!deu && cho < 0) dl_bo();
        else if (dl_ghi(self, 4, 0, ma, ax, ay, ax + w, ay + h, 6, a, cho, 0)) return;
    }
    tgt o;
    if (!target(t, self, &o)) return;
    rgb_ve(&o, src + off, 0, scan, x + o.tx, y + o.ty, w, h, alpha);
}

void N_javax_microedition_lcdui_Graphics_copyArea(jctx *t, jobj self, int32_t xs, int32_t ys, int32_t w, int32_t h,
                                                  int32_t xd, int32_t yd, int32_t anchor) {
    if (DL(self)) dl_bo();
    tgt o;
    int ok = target(t, self, &o);
    if (t->exc) return;
    if (G(self)->f_img_L == 0 && 0) return;
    int ax = xs + o.tx, ay = ys + o.ty;
    if (ax < 0 || ay < 0 || w < 0 || h < 0 || ax + w > o.w / o.k || ay + h > o.h / o.k) {
        rt_err(t, "java/lang/IllegalArgumentException", "copyArea");
        return;
    }
    int px, py;
    if (!anchor_pos(t, anchor, 0, xd + o.tx, yd + o.ty, w, h, 0, &px, &py)) return;
    if (!ok || w == 0 || h == 0) return;
    int k = o.k;
    tgt p = o;
    p.k = 1;
    p.x0 = o.x0 * k;
    p.y0 = o.y0 * k;
    p.x1 = o.x1 * k;
    p.y1 = o.y1 * k;
    int W = w * k, H = h * k;
    size_t n = (size_t)W * H;
    uint32_t *tmp = (uint32_t *)malloc(n * 4);
    for (int r = 0; r < H; r++) memcpy(tmp + (size_t)r * W, o.px + (size_t)(ay * k + r) * o.w + (size_t)ax * k, (size_t)W * 4);
    blit(&p, tmp, W, 0, 0, px * k, py * k, W, H, 0);
    free(tmp);
}

/* ------------------------------------------------------------ chu */
static int glyph_index(uint32_t cp) {
    int lo = 0, hi = FONT_N - 1;
    while (lo <= hi) {
        int m = (lo + hi) >> 1;
        if (FONT_CP[m] == cp) return m;
        if (FONT_CP[m] < cp) lo = m + 1;
        else hi = m - 1;
    }
    return -1;
}

static int char_adv(uint32_t cp) {
    int i = glyph_index(cp);
    if (i < 0) i = glyph_index(0xFFFD);
    return i < 0 ? 7 : FONT_ADV[i];
}

static int text_width(const uint16_t *s, int n) {
    int w = 0;
    for (int i = 0; i < n; i++) w += char_adv(s[i]);
    return w;
}

void N_javax_microedition_lcdui_Graphics_drawText(jctx *t, jobj self, jobj str, int32_t x, int32_t y, int32_t anchor) {
    int n = rt_str_len(str);
    const uint16_t *s = rt_str_chars(str);
    int w = text_width(s, n);
    int px, py;
    if (DL(self) && anchor_pos(t, anchor, 1, x + G(self)->f_tx_I, y + G(self)->f_ty_I, w, FONT_H, FONT_BASE, &px, &py)) {
        uint64_t ma = (uint64_t)n;
        int a[3] = {x, y, anchor};
        for (int i = 0; i < n; i++) ma = (ma ^ s[i]) * 0x100000001B3ull;
        if (dl_ghi(self, 10, str, ma, px - 1, py - 1, px + w + 2, py + FONT_H + 1, 3, a, -1, 0)) return;
    }
    if (t->exc) return;
    tgt o;
    int ok = target(t, self, &o);
    if (t->exc) return;
    if (!anchor_pos(t, anchor, 1, x + o.tx, y + o.ty, w, FONT_H, FONT_BASE, &px, &py)) return;
    if (!ok) return;
    uint32_t col = o.color & 0xFFFFFFu;
    int cx = px;
    for (int i = 0; i < n; i++) {
        int gi = glyph_index(s[i]);
        if (gi < 0) gi = glyph_index(0xFFFD);
        if (gi < 0) {
            cx += 7;
            continue;
        }
        int gw = FONT_W[gi];
        const uint8_t *bits = FONT_BITS + FONT_OFF[gi];
        for (int r = 0; r < FONT_H; r++) {
            int yy = py + r;
            if (yy < o.y0 || yy >= o.y1) continue;
            for (int c = 0; c < gw; c++) {
                int xx = cx + c;
                if (xx < o.x0 || xx >= o.x1) continue;
                uint8_t a = bits[r * gw + c];
                if (!a) continue;
                pput(&o, xx, yy, ((uint32_t)a << 24) | col, 2);
            }
        }
        cx += FONT_ADV[gi];
    }
}

int32_t N_javax_microedition_lcdui_Font_getHeight(jctx *t, jobj self) { (void)t; (void)self; return FONT_H; }
int32_t N_javax_microedition_lcdui_Font_getBaselinePosition(jctx *t, jobj self) { (void)t; (void)self; return FONT_BASE; }
int32_t N_javax_microedition_lcdui_Font_charWidth(jctx *t, jobj self, int32_t c) { (void)t; (void)self; return char_adv((uint32_t)c & 0xFFFF); }

int32_t N_javax_microedition_lcdui_Font_stringWidth(jctx *t, jobj self, jobj s) {
    (void)self;
    if (!s) {
        rt_npe(t);
        return 0;
    }
    return text_width(rt_str_chars(s), rt_str_len(s));
}

/* ------------------------------------------------------------ giai ma anh */
static jobj make_image(jctx *t, int w, int h, jobj arr, int kind) {
    return JM_javax_microedition_lcdui_Image_make(t, w, h, arr, kind);
}

jobj N_javax_microedition_lcdui_Image_decode0(jctx *t, jobj data, int32_t off, int32_t len) {
    if (!data) {
        rt_npe(t);
        return 0;
    }
    int w, h, comp;
    unsigned char *px = stbi_load_from_memory(AD(data, unsigned char) + off, len, &w, &h, &comp, 4);
    if (!px) return 0;
#if defined(__linux__) && !defined(__ANDROID__)
    {
        /* thu nghiem (J2N_HDDUMP=thu muc): ghi moi anh game nap ra tep <crc32>_<rong>x<cao>.png - de tim anh can ve lai
         * (bo thay the hdx/ tra theo crc32 cua byte anh goc) */
        static const char *dir;
        static int hoi;
        if (!hoi) {
            hoi = 1;
            dir = getenv("J2N_HDDUMP");
        }
        if (dir && len > 24) {
            uint32_t c = 0xFFFFFFFFu;
            const unsigned char *q = AD(data, unsigned char) + off;
            for (int i = 0; i < len; i++) {
                c ^= q[i];
                for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
            }
            char f[1200];
            snprintf(f, sizeof f, "%s/%08x_%dx%d.png", dir, ~c, w, h);
            FILE *fo = fopen(f, "wb");
            if (fo) {
                fwrite(q, 1, (size_t)len, fo);
                fclose(fo);
            }
        }
    }
#endif
    jobj arr = rt_newarr(t, &rt_arr_I, w * h);
    if (!arr) {
        stbi_image_free(px);
        return 0;
    }
    uint32_t *d = AD(arr, uint32_t);
    int kind = 0;
    for (int i = 0; i < w * h; i++) {
        uint32_t r = px[i * 4], g = px[i * 4 + 1], b = px[i * 4 + 2], a = px[i * 4 + 3];
        d[i] = (a << 24) | (r << 16) | (g << 8) | b;
        if (a != 255) {
            if (a != 0) kind = 2;
            else if (kind == 0) kind = 1;
        }
    }
    stbi_image_free(px);
    return make_image(t, w, h, arr, kind);
}

/* ban 87: giai nen thang ra dang gon (khong tao tam 4 byte / diem trong bo nho game). null = hinh nho / qua 255 mau / hong: noi goi giai nen nhu cu */
jobj N_javax_microedition_lcdui_Image_decodeGon0(jctx *t, jobj data, int32_t off, int32_t len) {
    if (!data || len < 60) return 0;
    const unsigned char *b = AD(data, unsigned char) + off;
    if (b[0] != 0x89 || b[1] != 'P' || b[25] != 3) return 0;                /* chi PNG co bang mau (IHDR: kieu mau 3) */
    int w0 = b[16] << 24 | b[17] << 16 | b[18] << 8 | b[19], h0 = b[20] << 24 | b[21] << 16 | b[22] << 8 | b[23];
    if (w0 < 8 || h0 < 8 || w0 > 8000 || h0 > 8000 || (int64_t)w0 * h0 < GON_MIN) return 0;
    int w, h, comp, kieu = 0;
    unsigned char *px = stbi_load_from_memory(b, len, &w, &h, &comp, 4);
    if (!px) return 0;
    uint32_t pal[256];
    uint8_t *ix = gon_mau(px, w, h, pal, &kieu), dac[256];
    stbi_image_free(px);
    if (!ix) return 0;
    for (int i = 0; i < 256; i++) dac[i] = pal[i] >> 24 == 255;
    size_t nd = 0, nq = 0;
    for (int y = 0; y < h; y++) gon_cat(ix + (size_t)y * w, w, dac, 0, 0, &nd, &nq);
    size_t dau = GON_BANG + 256, n = dau + (size_t)h * 2 + 1 + nd + (nq + 3) / 4;
    jobj arr = n * 4 < (size_t)w * h * 3 ? rt_newarr(t, &rt_arr_I, (int)n) : 0;
    if (!arr) { free(ix); return 0; }
    uint32_t *g = AD(arr, uint32_t), *d = g + dau, *vt = d + h + 1, *dn = vt + h;
    g[0] = GON_MA; g[1] = (uint32_t)w; g[2] = (uint32_t)h; g[3] = (uint32_t)nd; g[4] = (uint32_t)nq;
    memcpy(g + GON_BANG, pal, sizeof pal);
    uint8_t *q = (uint8_t *)(dn + nd);
    nd = nq = 0;
    for (int y = 0; y < h; y++) { d[y] = (uint32_t)nd; vt[y] = (uint32_t)nq; gon_cat(ix + (size_t)y * w, w, dac, dn, q, &nd, &nq); }
    d[h] = (uint32_t)nd;
    free(ix);
    jobj r = make_image(t, w, h, 0, kieu);
    if (r) IMG(r)->f_gon__5b = arr;
    return r;
}

/* ban 87: Image.getRGB va cho nao can diem anh that: bung vao argb (noi goi tu bo argb sau khi dung) */
void N_javax_microedition_lcdui_Image_bung0(jctx *t, jobj self) { anh_diem(t, IMG(self)); }

jobj N_javax_microedition_lcdui_Image_createImage_6f34(jctx *t, jobj src, int32_t x, int32_t y, int32_t w, int32_t h,
                                                       int32_t tr) {
    if (!src) {
        rt_npe(t);
        return 0;
    }
    struct O_javax_microedition_lcdui_Image *im = IMG(src);
    int sc = im->f_hd_I > 1 ? im->f_hd_I : 1;
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > im->f_w_I / sc || y + h > im->f_h_I / sc || tr < 0 || tr > 7) {
        rt_err(t, "java/lang/IllegalArgumentException", "createImage");
        return 0;
    }
    /* anh net cao: lam viec tren diem anh that roi danh dau anh moi cung he so */
    x *= sc;
    y *= sc;
    w *= sc;
    h *= sc;
    int ow = tr >= 4 ? h : w, oh = tr >= 4 ? w : h;
    jobj arr = rt_newarr(t, &rt_arr_I, ow * oh);
    if (!arr) return 0;
    tgt o;
    o.px = AD(arr, uint32_t);
    o.k = 1;
    o.w = ow;
    o.h = oh;
    o.x0 = 0;
    o.y0 = 0;
    o.x1 = ow;
    o.y1 = oh;
    o.tx = o.ty = 0;
    o.color = 0;
    /* chep nguyen gia tri (ke ca alpha): ve "dac" roi chep alpha */
    int tamGon = !im->f_argb__5b;
    if (!anh_diem(t, im)) return 0;
    const uint32_t *s = AD(im->f_argb__5b, uint32_t);
    int bx, by, cx, cy, rx, ry;
    tsteps(w, h, tr, &bx, &by, &cx, &cy, &rx, &ry);
    for (int ly = 0; ly < oh; ly++) {
        for (int lx = 0; lx < ow; lx++) {
            int sx = bx + cx * lx + rx * ly, sy = by + cy * lx + ry * ly;
            o.px[ly * ow + lx] = s[(size_t)(y + sy) * im->f_w_I + x + sx];
        }
    }
    if (tamGon) im->f_argb__5b = 0;
    jobj r = make_image(t, ow, oh, arr, im->f_akind_I);
    if (r && sc > 1) IMG(r)->f_hd_I = sc;
    if (r) IMG(r)->f_smooth_I = im->f_smooth_I;
    return r;
}
