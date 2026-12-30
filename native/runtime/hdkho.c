/* hdkho.c - kho anh net cao cua may HD (ban "Avatar 250 HD"). Nam trong gfx.c (#include).
 *
 * Anh bat bien cua game (x1 / x2) duoc phong to len he so cua dich ve (K = 2..4). Viec phong to (xBRZ / bicubic + khoi noi)
 * ton vai ms / anh nen KHONG lam trong luong ve: lan dau anh duoc ve thi xep viec cho cac luong phu, trong luc cho anh
 * duoc ve tam bang diem anh goc (vai khung), xong thi ve ban net. Anh nho thi lam ngay (co han muc moi khung).
 *
 * Bo nho: diem anh net cao la malloc (khong qua GC), nam trong bang hd_tab; anh (Image) chi giu (o, the he). Tong bo nho co
 * han muc (hd_budget): vuot thi bo ban lau khong ve nhat (LRU) - anh do lan sau duoc ve se lam lai. Anh chet (GC thu) thi o
 * cua no tu gia di va bi bo khi can cho -> khong can finalizer / tham chieu yeu.
 * An toan luong: moi thao tac bang giu hd_mu; ban dang duoc ve thi "ghim" (pins) de khong bi bo giua chung.
 */
#include <pthread.h>
#include <time.h>
#include <unistd.h>

#define HD_SLOTS 8192
#define HD_BIG_MAX 11000000         /* anh net cao lon nhat (diem anh) - lon hon thi giam he so */
#define HD_SYNC_PX 2500             /* anh logic nho hon muc nay: lam ngay trong luong ve (neu con han muc khung) */
#define HD_SYNC_US 3000             /* han muc lam ngay moi khung (micro giay) */

enum { HD_FREE = 0, HD_WAIT, HD_BUILD, HD_READY, HD_NONE };
#define HD_MODE_TH 0x1F00           /* ban 36: ma chu de trong che do anh (bit 8-12) */
#define HD_MODE_CU 0x10000          /* ban 36: o lam theo chu de cu (dang lam / dang ve luc doi chu de) -> lan ve sau lam lai */

typedef struct hd_ent {
    uint32_t *px;               /* diem anh he so k (malloc) */
    uint8_t *shd;               /* mat na bong do theo huong nang (hd3d.c hd_shadow_make): w x shm hang + bang doan, NULL = khong co */
    int shm;                    /* so hang cua mat na */
    int w, h, k, kind;
    int flags;                  /* HDF_PLANT (cay: lay theo gio), HDF_GLOW (hao quang: khong do bong) - hdbong.c */
    uint32_t gen;               /* the he cua o: Image.bgen phai khop */
    uint32_t last;              /* khung dung gan nhat */
    int state, pins, rq;        /* rq = he so duoc yeu cau */
    const uint32_t *src;        /* viec: nguon (mang GC duoc giu song boi hd_pin) */
    const uint32_t *gon;        /* ban 87: nguon o dang gon (gon.c) thay cho src: luong phu bung tam, xong bo ngay */
    int sw, sh, s, smooth, mode, pmode;     /* mode = che do da yeu cau, pmode = che do xu ly that */
    size_t est;
    int next;
    /* ban 66 - NEN CHAY: anh lon (canh, thu cuoi, hao quang) 50-70% la diem trong suot. Lan ve thuong dau tien thi doi sang danh sach DOAN co mau
     * cua tung hang (rl) va bo px: do ton bo nho 2-3 lan (het canh kho day 192 MB -> lam lai anh lien tuc -> lag khi dong nguoi) va ve nhanh hon
     * (khong phai duyet diem trong suot, doan dac chep thang). giu = 1: anh nay phai giu px (co gian / lay theo gio / nen khong loi) */
    uint32_t *rl;
    size_t by;                  /* so byte dang tinh vao hd_bytes */
    uint8_t giu;
} hd_ent;

static hd_ent hd_tab[HD_SLOTS];
static void *hd_pin[HD_SLOTS];      /* vung tinh -> GC quet: giu mang nguon song khi viec con cho / dang lam */
static pthread_mutex_t hd_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t hd_cv = PTHREAD_COND_INITIALIZER;
static int hd_qh = -1, hd_qt = -1, hd_qn;
static int hd_free_top = -2;        /* ngan xep o trong (-2 = chua khoi tao) */
static int hd_free_stk[HD_SLOTS];
static size_t hd_bytes, hd_pend;
static size_t hd_budget = (size_t)192 << 20;
static uint32_t hd_frame_no = 8;
static int hd_nworker, hd_nready;
static int hd_sync_left = HD_SYNC_US;
int gfx_hd_mode;                    /* che do xu ly cho anh duoc ve luc nay (bit 0: khoi noi, bit 1: bong do) - bat khi ve the gioi */
int gfx_hd_fx = 2;                  /* muc hieu ung 3D: 0 tat, 1 khoi noi + bong, 2 them hau ky canh (loa sang, tia nang...) */

void j2n_set_hd_fx(int muc) { gfx_hd_fx = muc < 0 ? 0 : muc > 2 ? 2 : muc; }

void j2n_set_hd_budget(int mb) {
    if (mb < 48) mb = 48;
    if (mb > 1024) mb = 1024;
    hd_budget = (size_t)mb << 20;
}

static void hd_post(uint32_t *px, int w, int h, int k, int mode);
static uint8_t *hd_shadow_make(const uint32_t *px, int w, int h, int k, int *omg);
#define SH_SIZE(w, mh) (((((size_t)(w) * (size_t)(mh)) + 1) & ~(size_t)1) + (size_t)(mh) * 4)
static int hd_flags(const uint32_t *px, int w, int h, int k, int mode);
static __thread int hd_flags_cu;        /* co cua anh luong nay vua lam xong (hd_do ghi, nguoi goi doc ngay sau) */

static int64_t hd_now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

/* lam 1 viec (khong giu khoa): tra ve diem anh (malloc) + kich thuoc + kieu alpha */
static uint32_t *hd_do(const uint32_t *src, int sw, int sh, int s, int k, int smooth, int mode, int *ow, int *oh, int *okind,
                       uint8_t **osh, int *oshm) {
    uint32_t *px = hd_make(src, sw, sh, s, k, smooth, ow, oh);
    *osh = 0;
    *oshm = 0;
    if (!px) return 0;
    hd_flags_cu = hd_flags(px, *ow, *oh, k, mode);      /* truoc khi doi mau theo chu de */
    if (mode) hd_post(px, *ow, *oh, k, mode);
    if ((mode & 2) && !(hd_flags_cu & 2)) *osh = hd_shadow_make(px, *ow, *oh, k, oshm);    /* hao quang (HDF_GLOW = 2): khong do bong */
    int kind = 0;
    size_t n = (size_t)*ow * *oh;
    for (size_t i = 0; i < n; i++) {
        uint32_t a = px[i] >> 24;
        if (a != 255) {
            if (a != 0) {
                kind = 2;
                break;
            }
            kind = 1;
        }
    }
    *okind = kind;
    return px;
}

static void *hd_worker(void *arg) {
    (void)arg;
#ifdef __APPLE__
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED, 0);
#endif
    for (;;) {
        pthread_mutex_lock(&hd_mu);
        while (hd_qh < 0) pthread_cond_wait(&hd_cv, &hd_mu);
        int slot = hd_qh;
        hd_ent *e = &hd_tab[slot];
        hd_qh = e->next;
        if (hd_qh < 0) hd_qt = -1;
        hd_qn--;
        e->state = HD_BUILD;
        const uint32_t *src = e->src, *gon = e->gon;
        int sw = e->sw, sh = e->sh, s = e->s, k = e->k, smooth = e->smooth, mode = e->pmode;
        pthread_mutex_unlock(&hd_mu);
        uint32_t *bung = src || !gon ? 0 : gon_bung(gon);
        int ow = 0, oh = 0, kind = 0, shm = 0;
        uint8_t *shp = 0;
        uint32_t *px = src || bung ? hd_do(bung ? bung : src, sw, sh, s, k, smooth, mode, &ow, &oh, &kind, &shp, &shm) : 0;
        int co = hd_flags_cu;
        free(bung);
        pthread_mutex_lock(&hd_mu);
        e->flags = co;
        hd_pend -= e->est;
        hd_pin[slot] = 0;
        e->src = e->gon = 0;
        if (px) {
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
            e->state = HD_NONE;
        }
        pthread_mutex_unlock(&hd_mu);
    }
    return 0;
}

static void hd_start_workers(void) {
    int n = (int)sysconf(_SC_NPROCESSORS_ONLN) - 1;
    if (n < 1) n = 1;
    if (n > 3) n = 3;
    for (int i = 0; i < n; i++) {
        pthread_attr_t at;
        pthread_attr_init(&at);
        pthread_attr_setstacksize(&at, 1u << 20);
        pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
        pthread_t th;
        if (pthread_create(&th, &at, hd_worker, 0) == 0) hd_nworker++;
        pthread_attr_destroy(&at);
    }
    if (hd_nworker == 0) hd_nworker = -1;       /* khong tao duoc luong: moi anh lam ngay trong luong ve */
}

/* dang giu khoa: thu hoi o READY / NONE neu khong ai dang ve no. 1 = da thu hoi.
 * Doi trang thai truoc (duong nhanh cua hd_get thoi nhan o nay), roi moi xem so ghim; con ghim thi tra lai. */
static void hd_drop(int slot);
static int hd_drop_try(int slot) {
    hd_ent *e = &hd_tab[slot];
    int st = e->state;
    if (st != HD_READY && st != HD_NONE) return 0;
    __atomic_store_n(&e->state, HD_BUILD, __ATOMIC_SEQ_CST);
    if (__atomic_load_n(&e->pins, __ATOMIC_SEQ_CST) != 0) {
        __atomic_store_n(&e->state, st, __ATOMIC_SEQ_CST);
        return 0;
    }
    hd_drop(slot);
    return 1;
}

static void hd_drop(int slot) {
    hd_ent *e = &hd_tab[slot];
    if (e->px || e->rl) {
        hd_bytes -= e->by;
        free(e->px);
        free(e->rl);
        free(e->shd);
        e->px = 0;
        e->rl = 0;
        e->shd = 0;
        e->by = 0;
        hd_nready--;
    }
    e->giu = 0;
    e->state = HD_FREE;
    e->gen++;
    hd_free_stk[++hd_free_top] = slot;
}

/* tim o READY / NONE lau khong dung nhat (tuoi >= min_age khung), -1 neu khong co */
static int hd_oldest(uint32_t min_age, int only_px) {
    int best = -1;
    uint32_t age = 0;
    for (int i = 0; i < HD_SLOTS; i++) {
        hd_ent *e = &hd_tab[i];
        if ((e->state == HD_READY || (!only_px && e->state == HD_NONE)) && e->pins == 0) {
            uint32_t a = hd_frame_no - e->last;
            if (a >= min_age && (best < 0 || a > age)) {
                age = a;
                best = i;
            }
        }
    }
    return best;
}

/* ban 71: khung cua 1 vong hoat hinh (0,75 - 1,5 giay) dung lai sau ca vong. Het cho ma bo hinh vua ve 0,1 giay truoc thi ca dam thu cuoi thay nhau bi bo
 * roi lam lai mai (75 ms CPU / khung) -> chi bo hinh khong ve tu 2 giay ; hinh moi chua co cho thi ve tam ban goc, khung sau thu lai. */
#define HD_GIU 60               /* x 33 ms */
/* dang giu khoa: don cho cho 'need' byte, chi bo hinh khong ve tu 'tuoi' x 33 ms. 1 = du cho */
static int hd_room(size_t need, uint32_t tuoi) {
    int guard = 0;
    while (hd_bytes + hd_pend + need > hd_budget && guard++ < 512) {
        int v = hd_oldest(tuoi, 1);
        if (v < 0) return 0;
        if (!hd_drop_try(v)) hd_tab[v].last = hd_frame_no;       /* dang duoc ve: coi nhu vua dung */
    }
    return hd_bytes + hd_pend + need <= hd_budget;
}

/* ban 72: kho het cho ma moi hinh deu vua ve trong 2 giay (30 nguoi mac 30 canh 5S khac nhau) -> hinh moi cu phai ve tam ban goc, rat cham (3 - 12 khung / giay).
 * Bao cho game (System.getProperty("j2n.khodoi") = "1"): canh / hao quang chi dung khung CHAN, bot nua bo nho. Het 10 giay thu lai du khung ; lai thieu
 * ngay thi keo dai gap 4 (toi da 5 phut) de khong giat tung hoi. */
static uint32_t hd_thieu_luc, hd_thieu_den, hd_thieu_dai = 300;
static int hd_thieu_n;
static void hd_thieu(void) {                    /* dang giu khoa */
    if (hd_frame_no - hd_thieu_luc > 30) {
        hd_thieu_luc = hd_frame_no;
        hd_thieu_n = 0;
    }
    if (++hd_thieu_n < 12 || (int32_t)(hd_thieu_den - hd_frame_no) > 0) return;
    hd_thieu_dai = hd_thieu_den && hd_frame_no - hd_thieu_den < 600 ? (hd_thieu_dai >= 2250 ? 9000 : hd_thieu_dai * 4) : 300;
    hd_thieu_den = hd_frame_no + hd_thieu_dai;
    hd_thieu_n = 0;
}

struct O_javax_microedition_lcdui_Image;
static hd_ent *hd_get(struct O_javax_microedition_lcdui_Image *im, int rq);

static void hd_put(hd_ent *e) { __atomic_sub_fetch(&e->pins, 1, __ATOMIC_SEQ_CST); }

/* ------------------------------------------------------------ ban 66: nen chay
 * khoi nho rl: [0] = so doan, [1 .. h+1] = doan dau cua tung hang (h + 1 so), [h+2 .. 2h+1] = vi tri diem dau cua tung hang, tiep theo la cac doan
 * (moi doan 1 so 32 bit: deu << 31 | x << 16 | dac << 15 | dai), cuoi cung la cac diem anh noi lien nhau. deu = ca doan 1 mau -> chi giu 1 diem. */
#define RL_HO 8                 /* khe trong suot ngan hon muc nay thi gop vao doan ban trong */
#define RL_DAC 8                /* doan dac (alpha 255) dai tu muc nay thi tach rieng -> chep thang */
#define RL_DEU 32            /* tu bang nay diem lien nhau cung 1 mau: giu 1 diem */
static int hd_rl_con;           /* so anh con duoc nen trong khung nay */

/* ep = 1: luon nen (khung giao dien) ; 0: chi nen khi bot duoc tu 7% bo nho */
static uint32_t *hd_rl_make(const uint32_t *px, int w, int h, int ep, size_t *byte) {
    if (w < 8 || w > 32760 || h < 8) return 0;
    size_t nd = 0, np = 0;
    uint32_t *rl = 0, *dau = 0, *vt = 0, *dn = 0, *q = 0;
    for (int lan = 0; lan < 2; lan++) {
        size_t d = 0, p = 0;
        for (int y = 0; y < h; y++) {
            const uint32_t *r = px + (size_t)y * w;
            if (lan) {
                dau[y] = (uint32_t)d;
                vt[y] = (uint32_t)p;
            }
            int x = 0;
            while (x < w) {
                while (x < w && !(r[x] >> 24)) x++;
                if (x >= w) break;
                int x0 = x, dac;
                if ((r[x] >> 24) == 255) {
                    while (x < w && (r[x] >> 24) == 255) x++;
                    dac = x - x0 >= RL_DAC || x >= w || !(r[x] >> 24);
                    if (!dac) x = x0;
                } else dac = 0;
                if (!dac) {
                    /* doan ban trong: keo toi khi gap khe trong suot dai hoac doan dac dai */
                    int cuoi = x0;
                    while (x < w) {
                        uint32_t a = r[x] >> 24;
                        if (a == 0) {
                            int z = x;
                            while (z < w && z - x < RL_HO && !(r[z] >> 24)) z++;
                            if (z >= w || z - x >= RL_HO) break;
                            x = z;
                        } else if (a == 255) {
                            int z = x;
                            while (z < w && z - x < RL_DAC && (r[z] >> 24) == 255) z++;
                            if (z - x >= RL_DAC) break;
                            x = z;
                            cuoi = x;
                        } else {
                            x++;
                            cuoi = x;
                        }
                    }
                    x = cuoi;
                }
                /* tach khoi 1 mau dai (long khung giao dien) thanh doan rieng chi giu 1 diem */
                for (int a = x0; a < x;) {
                    int b = a, u = a, deu = 0;
                    while (b < x) {
                        u = b + 1;
                        while (u < x && r[u] == r[b]) u++;
                        if (u - b >= RL_DEU) {
                            deu = 1;
                            break;
                        }
                        b = u;
                    }
                    if (b > a) {
                        if (lan) {
                            dn[d] = ((uint32_t)a << 16) | (dac ? 0x8000u : 0) | (uint32_t)(b - a);
                            memcpy(q + p, r + a, (size_t)(b - a) * 4);
                        }
                        d++;
                        p += (size_t)(b - a);
                    }
                    if (deu) {
                        if (lan) {
                            dn[d] = 0x80000000u | ((uint32_t)b << 16) | (dac ? 0x8000u : 0) | (uint32_t)(u - b);
                            q[p] = r[b];
                        }
                        d++;
                        p++;
                    }
                    a = deu ? u : x;
                }
            }
        }
        if (!lan) {
            nd = d;
            np = p;
            size_t tong = 2 + (size_t)h * 2 + nd + np;
            if (!ep && tong * 100 > (size_t)w * h * 93) return 0;          /* loi chua toi 7%: khong nen (nen con ve nhanh hon: doan dac chi chep, khong tron - nen dau truong) */
            rl = (uint32_t *)malloc(tong * 4);
            if (!rl) return 0;
            *byte = tong * 4;
            dau = rl + 1;
            vt = dau + h + 1;
            dn = vt + h;
            q = dn + nd;
            rl[0] = (uint32_t)nd;
        } else {
            dau[h] = (uint32_t)d;
        }
    }
    return rl;
}

/* giai nen vao px moi (malloc) */
static uint32_t *hd_rl_giai(const hd_ent *e) {
    int w = e->w, h = e->h;
    uint32_t *px = (uint32_t *)calloc((size_t)w * h, 4);
    if (!px) return 0;
    const uint32_t *rl = e->rl, *dau = rl + 1, *vt = dau + h + 1, *dn = vt + h, *q = dn + rl[0];
    for (int y = 0; y < h; y++) {
        const uint32_t *p = q + vt[y];
        for (uint32_t i = dau[y]; i < dau[y + 1]; i++) {
            int n = dn[i] & 0x7FFF;
            uint32_t *d = px + (size_t)y * w + ((dn[i] >> 16) & 0x7FFF);
            if (dn[i] >> 31) {
                for (int z = 0; z < n; z++) d[z] = p[0];
                p++;
            } else {
                memcpy(d, p, (size_t)n * 4);
                p += n;
            }
        }
    }
    return px;
}

/* doi 1 ban dang duoc MINH ghim (pins == 1): nen = 1 px -> rl, 0 rl -> px (va giu px tu day). Dung giao thuc cua hd_drop_try: doi trang thai truoc,
 * xem so ghim sau -> luong khac dang doc px / rl thi thoi. 1 = da doi */
static int hd_rl_doi(hd_ent *e, int nen) {
    int ok = 0;
    pthread_mutex_lock(&hd_mu);
    if (e->state == HD_READY && (nen ? (e->px && !e->rl && !e->giu) : (e->rl && !e->px))) {
        __atomic_store_n(&e->state, HD_BUILD, __ATOMIC_SEQ_CST);
        if (__atomic_load_n(&e->pins, __ATOMIC_SEQ_CST) == 1) {
            size_t bong = e->shd ? SH_SIZE(e->w, e->shm) : 0, by = 0;
            if (nen) {
                uint32_t *rl = (e->flags & 1) ? 0 : hd_rl_make(e->px, e->w, e->h, 0, &by);        /* cay (HDF_PLANT = 1): lay theo gio, giu px */
                if (rl) {
                    free(e->px);
                    e->px = 0;
                    e->rl = rl;
                    ok = 1;
                } else {
                    e->giu = 1;
                }
            } else {
                uint32_t *px = hd_rl_giai(e);
                if (px) {
                    free(e->rl);
                    e->rl = 0;
                    e->px = px;
                    by = (size_t)e->w * e->h * 4;
                    ok = 1;
                }
                e->giu = 1;
            }
            if (ok) {
                hd_bytes = hd_bytes - e->by + by + bong;
                e->by = by + bong;
            }
        }
        __atomic_store_n(&e->state, HD_READY, __ATOMIC_SEQ_CST);
    }
    pthread_mutex_unlock(&hd_mu);
    return ok;
}

/* moi khung 1 lan (luong ve) */
extern int gfx_world;
void gfx_hd_frame(void) {
    gfx_hd_mode = 0;                /* moi khung bat dau o che do giao dien (phong khi man nao do khong bao ket thuc the gioi) */
    gfx_world = 0;
    pthread_mutex_lock(&hd_mu);
    hd_frame_no = (uint32_t)(hd_now_us() / 33333) + 8;     /* ban 71: tuoi tinh theo buoc 33 ms, khong theo so khung ve duoc */
    hd_sync_left = HD_SYNC_US;
    hd_rl_con = 6;
    pthread_mutex_unlock(&hd_mu);
}

/* thong tin: 0 = so viec dang cho, 1 = MB dang giu, 2 = so anh net cao, 3 = han muc MB */
int gfx_hd_info(int what) {
    switch (what) {
    case 0: return hd_qn + (hd_pend ? 1 : 0);
    case 1: return (int)(hd_bytes >> 20);
    case 2: return hd_nready;
    case 3: return (int)(hd_budget >> 20);
    case 13: return hd_thieu_den && (int32_t)(hd_thieu_den - hd_frame_no) > 0;
    default: return 0;
    }
}

/* doi chu de: anh da xu ly theo chu de cu (nhuom nen, tuyet dong) phai lam lai -> bo het ban cu */
extern int gfx_theme;
int gfx_theme_trai;                 /* ban 51: dang o nong trai -> chu de Giang sinh KHONG phu tuyet len cay trong / vat the (de biet dang trong gi) */
void gfx_hd_set_theme2(int th, int trai) {
    trai = trai ? 1 : 0;
    if (th < 0 || th > 31 || (th == gfx_theme && trai == gfx_theme_trai)) return;
    pthread_mutex_lock(&hd_mu);
    gfx_theme = th;
    gfx_theme_trai = trai;
    for (int i = 0; i < HD_SLOTS; i++)
        if (!hd_drop_try(i) && hd_tab[i].state != HD_FREE)
            __atomic_or_fetch(&hd_tab[i].mode, HD_MODE_CU, __ATOMIC_SEQ_CST);    /* dang lam / dang ve: danh dau, lan sau lam lai */
    pthread_mutex_unlock(&hd_mu);
}
void gfx_hd_set_theme(int th) {
    gfx_hd_set_theme2(th, 0);
}

/* doi he so K luc dang chay (tu ha do net khi may yeu): bo het ban cu khong con dung */
void gfx_hd_set_k(int k) {
    if (k < 2 || k > HDK_MAX || k == gfx_hdk) return;
    pthread_mutex_lock(&hd_mu);
    gfx_hdk = k;
    for (int i = 0; i < HD_SLOTS; i++) hd_drop_try(i);
    pthread_mutex_unlock(&hd_mu);
}
