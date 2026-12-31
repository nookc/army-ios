/* disp.c - hang doi su kien, ve lai, trinh bay khung hinh, hop nhap chu, khoi dong game */
#define GC_THREADS 1
#include "gc.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "natives.h"
#include "platform.h"

void j2n_midi_san(void);
extern uint32_t *gfx_fb;
extern int gfx_w, gfx_h;
void gfx_init(int w, int h);

#define QN 512
typedef struct ev {
    int type, a, b;
} ev;
static ev q[QN];
static int qh, qt;
static int repaint_flag;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static char *text_result;
static int text_active;

/* bo dem trinh bay (de chup / nen tang doc); kich thuoc theo khung moi nhat (man phong to co the lon hon) */
static uint32_t *front;
static size_t front_cap;
static int front_w, front_h;
static pthread_mutex_t fmu = PTHREAD_MUTEX_INITIALIZER;
static int frames;

static void push(int type, int a, int b) {
    pthread_mutex_lock(&mu);
    int n = (qt + 1) % QN;
    if (n != qh) {
        /* gop cac su kien keo lien tiep ; hai ngon cung keo (ban 69) thi hai loai xen ke nhau: van gop dung loai */
        if (type == J2N_POINTER_DRAG || type == J2N_POINTER2_DRAG) {
            for (int i = qt; i != qh;) {
                i = (i + QN - 1) % QN;
                if (q[i].type == type) {
                    q[i].a = a;
                    q[i].b = b;
                    pthread_cond_signal(&cv);
                    pthread_mutex_unlock(&mu);
                    return;
                }
                if (q[i].type != J2N_POINTER_DRAG && q[i].type != J2N_POINTER2_DRAG) break;
            }
        }
        q[qt].type = type;
        q[qt].a = a;
        q[qt].b = b;
        qt = n;
    }
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
}

void j2n_post(int type, int a, int b) { push(type, a, b); }

void j2n_text_done(int ok, const char *utf8) {
    pthread_mutex_lock(&mu);
    free(text_result);
    text_result = utf8 ? strdup(utf8) : 0;
    text_active = 0;
    pthread_mutex_unlock(&mu);
    push(7, ok ? 1 : 0, 0);
}

int32_t N_j2n_Disp_width(jctx *t) { (void)t; return gfx_w; }
int32_t N_j2n_Disp_height(jctx *t) { (void)t; return gfx_h; }

int32_t N_j2n_Disp_waitEvent(jctx *t, jobj arr) {
    int type, a, b;
    pthread_mutex_lock(&mu);
    for (;;) {
        if (qh != qt) {
            type = q[qh].type;
            a = q[qh].a;
            b = q[qh].b;
            qh = (qh + 1) % QN;
            break;
        }
        if (repaint_flag) {
            type = 6;
            a = b = 0;
            break;
        }
        pthread_cond_wait(&cv, &mu);
    }
    pthread_mutex_unlock(&mu);
    if (arr && ALEN(arr) >= 3) {
        AD(arr, int32_t)[0] = type;
        AD(arr, int32_t)[1] = a;
        AD(arr, int32_t)[2] = b;
    }
    (void)t;
    return type;
}

void N_j2n_Disp_requestRepaint(jctx *t) {
    (void)t;
    pthread_mutex_lock(&mu);
    if (!repaint_flag) {
        repaint_flag = 1;
        pthread_cond_signal(&cv);
    }
    pthread_mutex_unlock(&mu);
}

int32_t N_j2n_Disp_repaintPending(jctx *t) {
    (void)t;
    return __atomic_load_n(&repaint_flag, __ATOMIC_ACQUIRE);
}

void N_j2n_Disp_clearRepaint(jctx *t) {
    (void)t;
    pthread_mutex_lock(&mu);
    repaint_flag = 0;
    pthread_mutex_unlock(&mu);
}

/* ban 75: nen tang bao man game vua doi co (xoay ngang / tra ve man doc) */
void j2n_dat_co(int w, int h) {
    extern void gfx_doi_co(int w, int h);
    gfx_doi_co(w, h);
    N_j2n_Disp_requestRepaint(0);
}

void N_j2n_Disp_postEvent(jctx *t, int32_t type, int32_t a, int32_t b) {
    (void)t;
    push(type, a, b);
}

extern int gfx_hdk;
/* May HD: khung 2-3 trieu diem anh (10 MB) - khong chep vao 'front' moi khung (nen tang da co ban sao rieng trong
 * plat_present). Chi chep khi co nguoi xin anh chup (j2n_snapshot*): front_can = so khung can chep tiep. */
static volatile int front_can;
static volatile int front_moi;      /* 1 = 'front' dang la khung moi nhat */

#ifdef J2N_GL
extern int g3_trinh(const uint32_t *px, int w, int h);          /* g3app.c: khung nay co canh 3D ve bang GPU -> ghep va day len mat ve GL */
#endif
extern void ng_het_khung(void);          /* nengach.c: do thoi gian ve 1 khung o do hoa Thuong */
static void present_px(const uint32_t *px, int w, int h) {
    size_t n = (size_t)w * (size_t)h;
    ng_het_khung();
#ifdef J2N_GL
    if (g3_trinh(px, w, h)) {
#if defined(__linux__) && !defined(__ANDROID__)
        if (front_can > 0 && getenv("J2N_LOP2D")) { void j2n_gl_anh(const uint32_t *px, int w, int h); front_can--; j2n_gl_anh(px, w, h); }      /* thu nghiem: chup rieng lop 2D */
#endif
        pthread_mutex_lock(&fmu);
        frames++;
        pthread_mutex_unlock(&fmu);
        return;
    }
#endif
    pthread_mutex_lock(&fmu);
    if (gfx_hdk > 1 && front_can <= 0) {
        front_moi = 0;
    } else {
        if (front_can > 0) front_can--;
        if (!front || n > front_cap) {
            free(front);
            front = (uint32_t *)malloc(n * 4);
            front_cap = front ? n : 0;
        }
        if (front) {
            memcpy(front, px, n * 4);
            front_w = w;
            front_h = h;
            front_moi = 1;
        }
    }
    frames++;
    pthread_mutex_unlock(&fmu);
    plat_present(px, w, h);
}

/* nen tang tu doc duoc khung da ghep canh 3D (ban Linux de thu): dua vao cho chup anh */
void j2n_gl_anh(const uint32_t *px, int w, int h) {
    size_t n = (size_t)w * (size_t)h;
    pthread_mutex_lock(&fmu);
    if (!front || n > front_cap) {
        free(front);
        front = (uint32_t *)malloc(n * 4);
        front_cap = front ? n : 0;
    }
    if (front) {
        memcpy(front, px, n * 4);
        front_w = w;
        front_h = h;
        front_moi = 1;
    }
    pthread_mutex_unlock(&fmu);
}

/* May HD: xin khung moi roi doi (toi da ~0,6 giay) den khi 'front' la khung moi nhat */
static void front_doi(void) {
    if (gfx_hdk <= 1) return;
    front_can = 4;
    for (int i = 0; i < 60 && !front_moi; i++) {
        struct timespec ts = {0, 10 * 1000000L};
        nanosleep(&ts, 0);
    }
}

void N_j2n_Disp_present(jctx *t) {
    (void)t;
    present_px(gfx_fb, gfx_w, gfx_h);
}

/* ------------------------------------------------------------ Avatar: Canvas ve phong to (ban ban ca)
 * Nen tang dat ten lop (cach nhau dau phay) + so lan phong to truoc khi chay game. Canvas do bao kich thuoc
 * rong x cao gap 'scale' lan, ve vao anh rieng; cham duoc nhan len trong j2n.Ui. Khung trinh bay lon hon man thuong. */
static char hd_names[256];
static int hd_scale = 1;

void j2n_set_hd(const char *names, int scale) {
    snprintf(hd_names, sizeof hd_names, "%s", names ? names : "");
    hd_scale = scale < 1 ? 1 : scale > 4 ? 4 : scale;
}

int32_t N_j2n_Disp_hdScale(jctx *t) {
    (void)t;
    return hd_names[0] ? hd_scale : 1;
}

jobj N_j2n_Disp_hdNames(jctx *t) { return hd_names[0] ? rt_str_utf8(t, hd_names) : 0; }

/* Avatar: co "khung vua ve co anh net cao" (gfx.c) -> j2n.Ui ve khung sau o man net cao */
extern volatile int gfx_hd_seen;

int32_t N_j2n_Disp_hdSeen(jctx *t) {
    (void)t;
    int v = gfx_hd_seen;
    gfx_hd_seen = 0;
    return v != 0;
}

/* Avatar HD: he so lon nhat (2 = anh HD x2 cua may chu, 3 = anh dt3/ dau truong) */
int32_t N_j2n_Disp_hdMuc(jctx *t) {
    (void)t;
    int v = gfx_hd_seen;
    gfx_hd_seen = 0;
    return v;
}

static int hd_anh;

void j2n_set_hd_anh(int on) { hd_anh = on != 0; }

/* May HD: he so toan cuc (gfx.c) */
extern int gfx_hdk;

#ifdef J2N_G3THU
void gfx_hd_set_k(int k);
volatile int thu_hdk;               /* chi ban thu tren Linux: lenh "hdk N" doi he so net luc dang chay */
#endif
int32_t N_j2n_Disp_hdK(jctx *t) {
    (void)t;
#ifdef J2N_G3THU
    if (thu_hdk) { gfx_hd_set_k(thu_hdk); thu_hdk = 0; }
#endif
    return gfx_hdk;
}

/* May HD: moc thoi gian ve khung (tu ha do net neu may ve cham) + nhip kho anh.
 * pha 0 = bat dau ve khung, 1 = ve + day khung xong. hdTin: 0 = so viec phong to con cho, 1 = MB kho, 2 = so anh,
 * 3 = han muc MB, 4 = thoi gian ve trung binh (micro giay) cua cua so vua xong (0 = chua du), 5 = so khung da do */
extern int gfx_hd_fx;
void j2n_set_hd_fx(int muc);
void gfx_hd_frame(void);
int gfx_hd_info(int what);
void gfx_hd_set_k(int k);
/* May HD: le an toan cua man hinh (tai tho, goc bo tron) tinh bang diem logic - nen tang dat truoc khi chay game; client
 * (HdUi) doc qua thuoc tinh "j2n.le" de dat nut / phim mem tranh ra. l, r, b = le trai / phai / duoi day du (vat nam giua
 * chieu cao man hinh phai tranh tai tho); gl, gr = le cho vat nam o GOC man hinh (chi can tranh goc bo tron; may co lo
 * camera o goc thi bang le day du). */
static int hd_le[5];
void j2n_set_hd_inset(int l, int r, int b, int gl, int gr) {
    hd_le[0] = l < 0 ? 0 : l > 200 ? 200 : l;
    hd_le[1] = r < 0 ? 0 : r > 200 ? 200 : r;
    hd_le[2] = b < 0 ? 0 : b > 100 ? 100 : b;
    hd_le[3] = gl < 0 ? 0 : gl > 200 ? 200 : gl;
    hd_le[4] = gr < 0 ? 0 : gr > 200 ? 200 : gr;
}

static int64_t hdm_t0, hdm_sum;
static int hdm_n, hdm_avg, hdm_tot;
static int hdm_d[90];

static int hdm_cmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static int64_t hdm_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

void N_j2n_Disp_hdMoc(jctx *t, int32_t pha) {
    (void)t;
    static int64_t ve_sum;
    if (pha == 0) {
        gfx_hd_frame();
        hdm_t0 = hdm_now();
    } else if (pha == 2) {
        if (hdm_t0) ve_sum += hdm_now() - hdm_t0;      /* rieng phan game ve (chua tinh day khung) */
    } else if (hdm_t0) {
        int64_t d = hdm_now() - hdm_t0;
        hdm_t0 = 0;
        extern volatile int gfx_3d_khung;   /* ban 72: khung co ve 3D (ct3d.c tu chinh co ve) khong tinh vao viec ha do net cua game */
        int co3d = gfx_3d_khung;
        gfx_3d_khung = 0;
#if defined(__linux__) && !defined(__ANDROID__)
        if (co3d && getenv("J2N_HDLOG")) {          /* thu nghiem: khung co canh 3D ton bao nhieu CPU: game ve (logic + canh + lop 2D) / dua len man */
            static int64_t tv, tt; static int n, ds[120]; extern int dl_do[4]; static int64_t luc; int64_t nay = hdm_now(); static int cach[120]; tv += ve_sum; tt += d; ve_sum = 0; cach[n] = luc ? (int)(nay - luc) : 0; luc = nay; ds[n] = (int)d;
            if (++n >= 120) { qsort(ds, 120, sizeof ds[0], hdm_cmp); qsort(cach, 120, sizeof cach[0], hdm_cmp); fprintf(stderr, "[3d] khung %d us (giua %d, 95%% %d, dai nhat %d): game ve %d us, day man %d us ; cach nhau giua %d, 95%% %d, dai nhat %d ; lop 2D: %d lenh, ve lai %d o, %d lan bo\n", (int)(tt / n), ds[60], ds[114], ds[119], (int)(tv / n), (int)((tt - tv) / n), cach[60], cach[114], cach[119], dl_do[2] ? dl_do[0] / dl_do[2] : 0, dl_do[2] ? dl_do[1] / dl_do[2] : 0, dl_do[3]); n = 0; tv = tt = 0; dl_do[0] = dl_do[1] = dl_do[2] = dl_do[3] = 0; }
        }
#endif
        if (gfx_hd_info(0) == 0 && !co3d) { /* khong tinh khung dang ban phong to anh (luong phu tranh CPU) */
            hdm_sum += d;
            hdm_d[hdm_n++] = d > 1000000 ? 1000000 : (int)d;
            hdm_tot++;
            if (hdm_n >= 90) {
                /* lay muc 60%: vai khung khung lai (GC, may bi dung, app ra nen) khong lam ha do net oan */
                qsort(hdm_d, 90, sizeof hdm_d[0], hdm_cmp);
                hdm_avg = hdm_d[54] > 0 ? hdm_d[54] : 1;
                hdm_sum = 0;
                hdm_n = 0;
                if (getenv("J2N_HDLOG")) {
                    extern int64_t gfx_dem[4];
                    extern int gfx_dem_canh;
                    fprintf(stderr, "[hd] khung %d us (game ve %d us), kho %d MB / %d MB, %d anh; nghin diem / khung: dac %d, khoa %d, tron %d, to %d; the gioi %d lan / 90 khung\n",
                            hdm_avg, (int)(ve_sum / 90), gfx_hd_info(1), gfx_hd_info(3), gfx_hd_info(2), (int)(gfx_dem[0] / 90000),
                            (int)(gfx_dem[1] / 90000), (int)(gfx_dem[2] / 90000), (int)(gfx_dem[3] / 90000), gfx_dem_canh);
                    gfx_dem[0] = gfx_dem[1] = gfx_dem[2] = gfx_dem[3] = 0;
                    gfx_dem_canh = 0;
                }
                ve_sum = 0;
            }
        } else {
            ve_sum = 0;
            hdm_sum = 0;
            hdm_n = 0;
        }
    }
}

int32_t N_j2n_Disp_hdTin(jctx *t, int32_t what) {
    (void)t;
    if (what == 4) {
        int v = hdm_avg;
        hdm_avg = 0;
        return v;
    }
    if (what >= 8 && what <= 12) return hd_le[what - 8];     /* le man hinh trai / phai / duoi / goc trai / goc phai (diem logic) */
    if (what == 5) return hdm_tot;
    if (what == 7) return gfx_hd_fx;
    if (what == 6) {
        const char *e = getenv("J2N_HDNGUONG");     /* thu nghiem: nguong tu ha do net (micro giay) */
        return e ? atoi(e) : 0;
    }
    return gfx_hd_info(what);
}

/* k = 2..4: doi he so net; 100 + muc: dat muc hieu ung 3D (0..2) */
void N_j2n_Disp_hdDat(jctx *t, int32_t k) {
    (void)t;
    if (k >= 100) j2n_set_hd_fx(k - 100);
    else gfx_hd_set_k(k);
}

int32_t N_j2n_Disp_hdAnh(jctx *t) {
    (void)t;
    return hd_anh;
}

void N_j2n_Disp_presentImage(jctx *t, jobj argb, int32_t w, int32_t h) {
    if (!argb) {
        rt_npe(t);
        return;
    }
    if (w <= 0 || h <= 0 || (int64_t)w * h > (int64_t)ALEN(argb)) return;
    present_px((const uint32_t *)AD(argb, int32_t), w, h);
}

int j2n_snapshot(uint32_t *out, int w, int h) {
    front_doi();
    pthread_mutex_lock(&fmu);
    int f = frames;
    if (front && w == front_w && h == front_h) memcpy(out, front, (size_t)w * h * 4);
    pthread_mutex_unlock(&fmu);
    return f;
}

uint32_t *j2n_snapshot_any(int *w, int *h, int *frame_no) {
    uint32_t *r = 0;
    front_doi();
    pthread_mutex_lock(&fmu);
    if (frame_no) *frame_no = frames;
    if (front && front_w > 0 && front_h > 0) {
        r = (uint32_t *)malloc((size_t)front_w * front_h * 4);
        if (r) {
            memcpy(r, front, (size_t)front_w * front_h * 4);
            *w = front_w;
            *h = front_h;
        }
    }
    pthread_mutex_unlock(&fmu);
    return r;
}

int j2n_frames(void) { return frames; }

/* ------------------------------------------------------------ v8h-31: nhip khung theo nhip quet man hinh
 * Vong lap game (coreLG.a.run) ve 1 khung (serviceRepaints) roi ngu "30 - thoi gian da chay" ms. Man hinh quet 60 / 90 / 120 Hz
 * khong chia het cho ~33 khung/giay + Android danh thuc tre -> moi khung hien 1 hoac 2 nhip quet ngau nhien (giat nhe lien tuc).
 * Nen tang co nhip quet (Android: Choreographer) goi j2n_vsync() moi nhip; lan ngu dau tien sau serviceRepaints cua luong game
 * (Disp.frameMark) doi toi nhip quet hen thay vi ngu theo dong ho:
 *   che do 1: dung K nhip moi khung (K = 33,3 ms / chu ky quet: 60 Hz 2, 90 Hz 3, 120 Hz 4) -> 30 khung/giay deu tuyet doi
 *   che do 2: trung binh 30 ms moi khung nhu cu (~33 khung/giay) nhung khop nhip quet (60 Hz: 2-2-2-2-1 deu dan)
 * Khong co nhip quet gan day (app ra nen, nen tang khong goi) -> ngu nhu cu. */
int j2n_vsync_mode = 1;
static pthread_mutex_t vs_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t vs_cv;
static pthread_once_t vs_once = PTHREAD_ONCE_INIT;
static int64_t vs_tick, vs_wtick, vs_next, vs_last_ns, vs_period_ns, vs_seen_ms, vs_due_ns, vs_wake_ms;
static void *volatile vs_game;
static volatile int vs_mark;

static int64_t vs_mono_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void vs_init(void) {
    pthread_condattr_t a;
    pthread_condattr_init(&a);
#if !defined(__APPLE__) && !defined(_WIN32)
    pthread_condattr_setclock(&a, CLOCK_MONOTONIC);
#endif
    pthread_cond_init(&vs_cv, &a);
    pthread_condattr_destroy(&a);
}

/* nen tang: 1 nhip quet man hinh (t_ns: thoi diem nhip, dong ho don dieu) */
void j2n_vsync(int64_t t_ns) {
    pthread_once(&vs_once, vs_init);
    pthread_mutex_lock(&vs_mu);
    if (vs_last_ns > 0) {
        int64_t d = t_ns - vs_last_ns;
        if (d > 3000000 && d < 60000000) {
            vs_period_ns = vs_period_ns > 0 ? (vs_period_ns * 7 + d) / 8 : d;
        }
    }
    vs_last_ns = t_ns;
    vs_tick++;
    vs_seen_ms = vs_mono_ms();
    pthread_cond_broadcast(&vs_cv);
    pthread_mutex_unlock(&vs_mu);
}

int j2n_man_hz(void) { int64_t p = vs_period_ns; return p > 0 ? (int)((1000000000LL + p / 2) / p) : 0; }          /* nhip quet cua man (g3muc.h, g3baocao.h) */

/* Ui.serviceRepaints (luong game): vua xong 1 khung */
void N_j2n_Disp_frameMark(jctx *t) {
    vs_game = t;
    vs_mark = 1;
}

/* rt_sleep: lan ngu giua 2 khung cua luong game -> doi nhip quet. 1 = da doi, 0 = ngu theo dong ho nhu cu */
int j2n_frame_sleep(void *t, int64_t ms) {
    if (!j2n_vsync_mode || !t || t != vs_game || !vs_mark || ms <= 0 || ms > 100) {
        return 0;
    }
    vs_mark = 0;
    /* chu ky khung game muon = thoi gian da chay tu lan thuc day truoc + thoi gian xin ngu
       (Army 30 ms -> 2 nhip 60 Hz nhu cu, Avatar 50 ms -> 3 nhip deu, ban ban ca 16 ms -> moi nhip) */
    int64_t now_ms = vs_mono_ms();
    int64_t want_ms = ms + ((vs_wake_ms > 0 && now_ms - vs_wake_ms < 250) ? now_ms - vs_wake_ms : 0);
    pthread_once(&vs_once, vs_init);
    pthread_mutex_lock(&vs_mu);
    int64_t per = vs_period_ns;
    if (per <= 0 || vs_mono_ms() - vs_seen_ms > 100) {
        pthread_mutex_unlock(&vs_mu);
        return 0;
    }
    struct timespec dl;
#if defined(__APPLE__) || defined(_WIN32)
    clock_gettime(CLOCK_REALTIME, &dl);
#else
    clock_gettime(CLOCK_MONOTONIC, &dl);
#endif
    dl.tv_nsec += 100 * 1000000L;
    if (dl.tv_nsec >= 1000000000L) {
        dl.tv_sec++;
        dl.tv_nsec -= 1000000000L;
    }
    if (j2n_vsync_mode == 2) {
        /* trung binh 30 ms / khung: hen 'due' cong 30 ms moi khung, thuc o nhip quet dau tien gan due nhat */
        if (vs_due_ns <= 0 || vs_due_ns < vs_last_ns - 30000000LL || vs_due_ns > vs_last_ns + 60000000LL) {
            vs_due_ns = vs_last_ns + 30000000LL;
        }
        while (vs_last_ns + per / 2 < vs_due_ns) {
            if (pthread_cond_timedwait(&vs_cv, &vs_mu, &dl) != 0) {
                break;
            }
        }
        vs_due_ns += 30000000LL;
    } else {
        int k = (int)((want_ms * 1000000LL + per / 2) / per);
        if (k < 1) {
            k = 1;
        }
        if (k > 12) {
            k = 12;
        }
        /* ban 66 (NoiKhung): moi lan ngu co the dai ngan khac nhau (17 / 25 / 50 ms) -> dich = nhip luc thuc day truoc + K cua LAN NAY
           (want_ms cung tinh tu luc thuc day truoc). Truoc day dich tinh bang K cua lan ngu TRUOC -> doi nhip dai ngan la lech 1 nhip.
           Khung nang qua K nhip / lan dau: khung sau bat dau o nhip ke tiep (khong don khung) */
        if (!(vs_wake_ms > 0 && now_ms - vs_wake_ms < 250)) {
            vs_wtick = vs_tick;
        }
        vs_next = vs_wtick + k;
        if (vs_next <= vs_tick || vs_next > vs_tick + k) {
            vs_next = vs_tick + 1;
        }
        while (vs_tick < vs_next) {
            if (pthread_cond_timedwait(&vs_cv, &vs_mu, &dl) != 0) {
                break;
            }
        }
        vs_wtick = vs_tick;
    }
    pthread_mutex_unlock(&vs_mu);
    vs_wake_ms = vs_mono_ms();
    return 1;
}

/* Avatar: ban phim he thong theo o go chu cua game */
static void (*kb_hook)(int, int);

void j2n_set_keyboard_hook(void (*fn)(int show, int area_bottom)) {
    kb_hook = fn;
}

void N_j2n_Disp_wantKeyboard(jctx *t, int32_t show, int32_t area_bottom) {
    (void)t;
    if (kb_hook) {
        kb_hook(show, area_bottom);
    }
}

void N_j2n_Disp_showTextBox(jctx *t, jobj title, jobj text, int32_t max, int32_t cons) {
    (void)t;
    pthread_mutex_lock(&mu);
    text_active = 1;
    pthread_mutex_unlock(&mu);
    plat_show_textbox(title ? rt_str_cstr(title) : "", text ? rt_str_cstr(text) : "", max, cons);
}

jobj N_j2n_Disp_textResult(jctx *t) {
    pthread_mutex_lock(&mu);
    char *s = text_result ? strdup(text_result) : 0;
    pthread_mutex_unlock(&mu);
    if (!s) return 0;
    jobj r = rt_str_utf8(t, s);
    free(s);
    return r;
}

int32_t N_j2n_Disp_platformRequest(jctx *t, jobj url) {
    (void)t;
    return url ? plat_open_url(rt_str_cstr(url)) : 0;
}

int32_t N_j2n_Disp_vibrate(jctx *t, int32_t ms) {
    (void)t;
    plat_vibrate(ms);
    return 1;
}

void N_j2n_Disp_exit(jctx *t) {
    (void)t;
    plat_exit();
}

/* ------------------------------------------------------------ khoi dong */
static char *g_midlet;

static void thread_hook(jctx *t, jobj thread) { JM_java_lang_Thread_entry(t, thread); }

static void *java_main(void *arg) {
    (void)arg;
    jctx *t = rt_cur();
    if (!t) {
        rt_log("[j2n] luong chinh khong co ngu canh");
        return 0;
    }
#ifdef J2N_G3THU
    if (getenv("J2N_GOITHO")) {                 /* thu may chay ma byte: nap thang phan than goi (chua nen, chua ma hoa) */
        extern int vm_nap(jctx *t, const uint8_t *b, size_t n);
        FILE *f = fopen(getenv("J2N_GOITHO"), "rb");
        if (f) {
            fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
            uint8_t *b = (uint8_t *)malloc((size_t)n); uint32_t m;
            if (b && fread(b, 1, (size_t)n, f) == (size_t)n) { memcpy(&m, b, 4); fprintf(stderr, "[harness] nap goi tho: %d\n", vm_nap(t, b + 4, m)); }
            fclose(f);
        }
    }
#endif
    jobj name = rt_str_utf8(t, g_midlet);
    JM_j2n_Boot_main(t, name);
    if (t->exc) rt_print_exc(t, t->exc, "Boot.main");
    return 0;
}

typedef struct mstart {
    int dummy;
} mstart;

static void *main_entry(void *arg) {
    /* luong Java chinh: tao ngu canh rieng */
    extern int rt_attach_thread(jctx *ctx);
    extern void rt_thread_qos(void);
    rt_thread_qos();
    jctx *c = (jctx *)GC_MALLOC_UNCOLLECTABLE(sizeof(jctx));
    memset(c, 0, sizeof *c);
    c->id = 1;
    rt_attach_thread(c);
    return java_main(arg);
}

/* chay game ngay tren luong hien tai (Android: luong rieng do lop nen tang tao, KHONG phai luong UI;
   GC dang ky luong nay lam luong chinh nen no phai song suot doi app - ham khong tra ve khi game con chay) */
int j2n_run(const char *midlet_class, int w, int h) {
    extern int rt_attach_thread(jctx *ctx);
    extern void rt_thread_qos(void);
    rt_init();
    rt_thread_run_hook = thread_hook;
    gfx_init(w, h);
    g_midlet = strdup(midlet_class);
    j2n_midi_san();
    rt_thread_qos();
    jctx *c = (jctx *)GC_MALLOC_UNCOLLECTABLE(sizeof(jctx));
    memset(c, 0, sizeof *c);
    c->id = 1;
    rt_attach_thread(c);
    java_main(0);
    return 1;
}

int j2n_start(const char *midlet_class, int w, int h) {
    rt_init();
    rt_thread_run_hook = thread_hook;
    gfx_init(w, h);
    g_midlet = strdup(midlet_class);
    j2n_midi_san();
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, 16u << 20);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    pthread_t th;
    int r = pthread_create(&th, &at, main_entry, 0);
    pthread_attr_destroy(&at);
    return r == 0;
}
