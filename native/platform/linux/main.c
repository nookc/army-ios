#define _GNU_SOURCE 1
/* Bo chay thu tren Linux: kich ban lenh (giong pmdrive), chup khung hinh ra PPM.
 *   army2n <jar> <lop MIDlet> <rong> <cao> <tep lenh> <thu muc ra>
 * Lenh: key N | down N | up N | type:abc | sleep MS | shot TEN | tap X Y | drag X1 Y1 X2 Y2 |
 *       text:chuoi (OK hop nhap chu) | textcancel | quit
 *       micngat (gia lap co cuoc goi toi)
 *       rec TEP.mp4 RONG CAO FPS (quay video bang ffmpeg, dung thoi gian that) | recstop
 * Tep lenh ket thuc ".live": doc tiep dong moi ghi them.
 */
#include <errno.h>
#include <stdint.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "platform.h"

/* ------------------------------------------------------------ do nong (thu nghiem): lenh "prof TEP" trong tep lenh
 * J2N_PROF=1: hen gio SIGPROF 1 ms theo thoi gian CPU cua ca tien trinh, ghi dia chi lenh dang chay; "prof TEP" ghi ra
 * tep (dia chi tuong doi so voi dau chuong trinh) roi xoa bo dem -> tools ngoai doi ra ten ham bang addr2line. */
#include <signal.h>
#include <sys/time.h>
#include <ucontext.h>
#include <sys/uio.h>
#include <sys/syscall.h>
#define PROF_MAX 60000
#define PROF_SAU 28
typedef struct { int tid, n; uintptr_t pc[PROF_SAU]; } profm;
static profm *prof_pc;
static volatile int prof_n;
extern char __executable_start;

/* moi mau: luong + chuoi goi (di theo con tro khung; ban do phai bien dich -fno-omit-frame-pointer) */
static void prof_tick(int sig, siginfo_t *si, void *uc) {
    (void)sig; (void)si;
    int i = __atomic_fetch_add(&prof_n, 1, __ATOMIC_RELAXED);
    if (i >= PROF_MAX) return;
    profm *m = prof_pc + i;
    m->tid = (int)syscall(SYS_gettid);
    m->n = 0;
#if defined(__x86_64__)
    uintptr_t pc = (uintptr_t)((ucontext_t *)uc)->uc_mcontext.gregs[16], bp = (uintptr_t)((ucontext_t *)uc)->uc_mcontext.gregs[10];
    m->pc[m->n++] = pc;
    while (m->n < PROF_SAU && bp > 4096 && !(bp & 7)) {
        uintptr_t v[2];
        struct iovec a = {v, 16}, b = {(void *)bp, 16};
        if (process_vm_readv(getpid(), &a, 1, &b, 1, 0) != 16 || !v[1]) break;
        m->pc[m->n++] = v[1];
        if (v[0] <= bp || v[0] - bp > (8u << 20)) break;
        bp = v[0];
    }
#endif
}

static void prof_start(void) {
    prof_pc = (profm *)calloc(PROF_MAX, sizeof(profm));
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = prof_tick;
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGPROF, &sa, 0);
    struct itimerval it = {{0, 1000}, {0, 1000}};
    setitimer(ITIMER_PROF, &it, 0);
}

static void prof_dump(const char *file) {
    if (!prof_pc) return;
    FILE *f = strcmp(file, "0") ? fopen(file, "w") : 0;
    int n = prof_n < PROF_MAX ? prof_n : PROF_MAX;
    if (f) {
        for (int i = 0; i < n; i++) {
            fprintf(f, "%d", prof_pc[i].tid);
            for (int k = 0; k < prof_pc[i].n; k++) fprintf(f, " %lx", (unsigned long)(prof_pc[i].pc[k] - (uintptr_t)&__executable_start));
            fputc(10, f);
        }
        fclose(f);
    }
    fprintf(stderr, "[harness] prof %s %d mau\n", file, n);
    prof_n = 0;
}

static void msleep(int ms);
static char g_jar[1024], g_out[1024], g_data[1100];
static int W, H;
static volatile int textbox_open;

/* quay video (lenh rec): moi khung trinh chieu -> ffmpeg; nhan / bo khung de video dung nhip thoi gian that */
static pthread_mutex_t rec_mu = PTHREAD_MUTEX_INITIALIZER;
static FILE *rec_pipe;
static int rec_w, rec_h, rec_fps;
static long long rec_t0, rec_n;
static uint32_t *rec_buf;

static long long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000LL + t.tv_nsec / 1000000L;
}

void plat_present(const uint32_t *fb, int w, int h) {
    /* J2N_FPS=1: in so khung / giay + khoang cach lon nhat giua 2 khung (do do muot) */
    static int fps_on = -1, fps_n;
    static long long fps_t0, fps_last, fps_gap;
    if (fps_on < 0) fps_on = getenv("J2N_FPS") != NULL;
    if (fps_on) {
        long long t = now_ms();
        if (fps_t0 == 0) fps_t0 = fps_last = t;
        if (t - fps_last > fps_gap) fps_gap = t - fps_last;
        fps_last = t;
        fps_n++;
        if (t - fps_t0 >= 1000) {
            fprintf(stderr, "[fps] %d khung/giay, khoang ho lon nhat %lld ms\n", fps_n, fps_gap);
            fps_n = 0; fps_gap = 0; fps_t0 = t;
        }
    }
    pthread_mutex_lock(&rec_mu);
    if (rec_pipe && fb && w > 0 && h > 0) {
        /* khac co: phong / thu nho gan nhat ve co video */
        for (int y = 0; y < rec_h; y++) {
            const uint32_t *src = fb + (size_t)(y * h / rec_h) * w;
            uint32_t *dst = rec_buf + (size_t)y * rec_w;
            for (int x = 0; x < rec_w; x++) dst[x] = src[x * w / rec_w] | 0xFF000000u;
        }
        long long can = (now_ms() - rec_t0) * rec_fps / 1000 + 1;
        while (rec_n < can) {
            fwrite(rec_buf, 4, (size_t)rec_w * rec_h, rec_pipe);
            rec_n++;
        }
    }
    pthread_mutex_unlock(&rec_mu);
}

/* ------------------------------------------------------------ mat ve GL (ban 75) khong man hinh: EGL surfaceless + khung rieng, doc nguoc ve de chup / quay
 * J2N_GLTAT=1: gia lap may khong co GLES 3 ; J2N_GLCO=rong x cao: co man that (mac dinh = man game x he so net) */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
static EGLDisplay gl_d; static EGLContext gl_c; static int gl_tt, gl_w, gl_h, gl_nen; static GLuint gl_fb, gl_rb; static pthread_mutex_t gl_mu = PTHREAD_MUTEX_INITIALIZER; static uint32_t *gl_px; static int gl_doi;
void j2n_gl_anh(const uint32_t *px, int w, int h);
int plat_gl_co(void) { return getenv("J2N_GLTAT") == NULL; }
int plat_gl_bat(int bat) {
    if (!bat || gl_tt) return bat ? gl_tt : 1;
    PFNEGLGETPLATFORMDISPLAYEXTPROC gd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    gl_d = gd ? gd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, 0) : eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint a, b, n;
    if (!eglInitialize(gl_d, &a, &b)) return gl_tt = -1;
    eglBindAPI(EGL_OPENGL_ES_API);
    EGLint ca[] = {EGL_SURFACE_TYPE, 0, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE}, xa[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLConfig c;
    if (!eglChooseConfig(gl_d, ca, &c, 1, &n) || n < 1) return gl_tt = -1;
    gl_c = eglCreateContext(gl_d, c, 0, xa);
    if (!gl_c) return gl_tt = -1;
    extern int gfx_hdk;
    int k = gfx_hdk > 1 ? gfx_hdk : 3;
    gl_w = W * k;
    gl_h = H * k;
    if (getenv("J2N_GLCO")) sscanf(getenv("J2N_GLCO"), "%dx%d", &gl_w, &gl_h);
    return gl_tt = 1;
}
int plat_gl_lay(int *w, int *h, unsigned *dich) {
    pthread_mutex_lock(&gl_mu);
    if (gl_tt != 1 || gl_nen || !eglMakeCurrent(gl_d, EGL_NO_SURFACE, EGL_NO_SURFACE, gl_c)) {
        pthread_mutex_unlock(&gl_mu);
        return 0;
    }
    if (gl_doi) {                                            /* man vua xoay: khung dich co moi */
        gl_doi = 0;
        extern int gfx_hdk;
        int k = gfx_hdk > 1 ? gfx_hdk : 3;
        if (gl_fb) glDeleteFramebuffers(1, &gl_fb);
        if (gl_rb) glDeleteRenderbuffers(1, &gl_rb);
        gl_fb = gl_rb = 0;
        free(gl_px);
        gl_w = W * k;
        gl_h = H * k;
    }
    if (!gl_fb) {
        glGenFramebuffers(1, &gl_fb);
        glGenRenderbuffers(1, &gl_rb);
        glBindRenderbuffer(GL_RENDERBUFFER, gl_rb);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, gl_w, gl_h);
        glBindFramebuffer(GL_FRAMEBUFFER, gl_fb);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, gl_rb);
        gl_px = (uint32_t *)malloc((size_t)gl_w * gl_h * 8);
    }
    *w = gl_w;
    *h = gl_h;
    *dich = gl_fb;
    return 1;
}
void plat_gl_nha(void) { pthread_mutex_unlock(&gl_mu); }
void plat_gl_xong(void) {
    glBindFramebuffer(GL_FRAMEBUFFER, gl_fb);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, gl_w, gl_h, GL_RGBA, GL_UNSIGNED_BYTE, gl_px);
    uint32_t *o = gl_px + (size_t)gl_w * gl_h;
    for (int y = 0; y < gl_h; y++) {
        const uint32_t *s = gl_px + (size_t)(gl_h - 1 - y) * gl_w;
        uint32_t *d = o + (size_t)y * gl_w;
        for (int x = 0; x < gl_w; x++) d[x] = 0xFF000000u | (s[x] & 255) << 16 | (s[x] & 0xFF00) | (s[x] >> 16 & 255);
    }
    pthread_mutex_unlock(&gl_mu);
    if (getenv("J2N_LOP2D")) return;
    j2n_gl_anh(o, gl_w, gl_h);
    plat_present(o, gl_w, gl_h);
}

/* J2N_XOAY=rongxcao[:ms[:trai,phai,duoi,goc,goc]] : gia lap app man DOC xoay ngang khi vao Chien Truong (co logic man ngang, xoay mat bao nhieu ms, le tai tho). Khong dat = khong xoay duoc */
static pthread_mutex_t xo_mu = PTHREAD_MUTEX_INITIALIZER; static int xo_muon, xo_w0, xo_h0;
static void *xo_luong(void *z) {
    (void)z;
    int w = 0, h = 0, ms = 350, le[5] = {0};
    sscanf(getenv("J2N_XOAY"), "%dx%d:%d:%d,%d,%d,%d,%d", &w, &h, &ms, le, le + 1, le + 2, le + 3, le + 4);
    msleep(ms);
    pthread_mutex_lock(&xo_mu);
    if (xo_muon && w > h) {
        j2n_set_hd_inset(le[0], le[1], le[2], le[3], le[4]);
        W = w;
        H = h;
        gl_doi = 1;
        j2n_dat_co(w, h);
        fprintf(stderr, "[harness] da xoay ngang %dx%d\n", w, h);
    }
    pthread_mutex_unlock(&xo_mu);
    return 0;
}
int plat_xoay(int ngang) {
    if (!getenv("J2N_XOAY")) return 0;
    pthread_mutex_lock(&xo_mu);
    if (!xo_w0) {
        xo_w0 = W;
        xo_h0 = H;
    }
    int cu = xo_muon;
    xo_muon = ngang != 0;
    if (!ngang && cu) {
        W = xo_w0;
        H = xo_h0;
        gl_doi = 1;
        j2n_set_hd_inset(0, 0, 0, 0, 0);
        j2n_dat_co(W, H);
        fprintf(stderr, "[harness] tra ve man doc %dx%d\n", W, H);
    }
    pthread_mutex_unlock(&xo_mu);
    if (ngang && !cu) {
        pthread_t t;
        pthread_create(&t, 0, xo_luong, 0);
        pthread_detach(t);
    }
    return 1;
}

/* J2N_AM=thu muc: ghi luc phat / dung tung tieng va luc bat dau quay (ms), cong-cu ghep_tieng.py ghep thanh duong tieng cua phim demo */
static void am_ghi(const char *l, int h) {
    const char *t = getenv("J2N_AM");
    if (!t) return;
    char f[512];
    snprintf(f, sizeof f, "%s/log", t);
    FILE *o = fopen(f, "a");
    if (!o) return;
    fprintf(o, "%lld %s %d\n", now_ms(), l, h);
    fclose(o);
}

static void rec_start(const char *file, int w, int h, int fps) {
    pthread_mutex_lock(&rec_mu);
    if (!rec_pipe && w > 0 && h > 0) {
        char cmd[1600];
        snprintf(cmd, sizeof cmd,
                 "ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s %dx%d -r %d -i - -c:v libx264 -preset veryfast "
                 "-crf 20 -pix_fmt yuv420p -movflags +faststart '%s'", w, h, fps, file);
        rec_buf = (uint32_t *)malloc((size_t)w * h * 4);
        rec_pipe = rec_buf ? popen(cmd, "w") : 0;
        rec_w = w;
        rec_h = h;
        rec_fps = fps > 0 ? fps : 30;
        rec_t0 = now_ms();
        rec_n = 0;
        am_ghi("quay", 0);
        fprintf(stderr, "[harness] rec %s %dx%d %d khung/giay\n", file, w, h, rec_fps);
    }
    pthread_mutex_unlock(&rec_mu);
}

static void rec_stop(void) {
    pthread_mutex_lock(&rec_mu);
    if (rec_pipe) {
        pclose(rec_pipe);
        rec_pipe = 0;
        free(rec_buf);
        rec_buf = 0;
        fprintf(stderr, "[harness] recstop %lld khung\n", rec_n);
    }
    pthread_mutex_unlock(&rec_mu);
}

void plat_show_textbox(const char *title, const char *text, int max, int cons) {
    fprintf(stderr, "[harness] TextBox '%s' text='%s' max=%d cons=0x%x\n", title, text, max, cons);
    textbox_open = 1;
}

int plat_open_url(const char *url) {
    fprintf(stderr, "[harness] platformRequest %s\n", url);
    return 0;
}

int plat_sms(const char *n, const char *t) {
    fprintf(stderr, "[harness] sms %s: %s\n", n, t);
    return 1;
}

void plat_vibrate(int ms) { (void)ms; }

void plat_exit(void) {
    fprintf(stderr, "[harness] notifyDestroyed -> thoat\n");
    exit(0);
}

const char *plat_data_dir(void) { return g_data; }
const char *plat_jar_path(void) { return g_jar; }

static int g_sounds;
int plat_sound_create(const uint8_t *d, int len, const char *type) {
    fprintf(stderr, "[harness] sound %s (%d byte)\n", type, len);
    const char *t = getenv("J2N_AM");
    if (t) {                                            /* cat tep am thanh lai de ghep vao phim demo */
        char f[512];
        snprintf(f, sizeof f, "%s/%d.wav", t, g_sounds);
        FILE *o = fopen(f, "wb");
        if (o) {
            fwrite(d, 1, (size_t)len, o);
            fclose(o);
        }
    }
    return g_sounds++;
}
void plat_sound_start(int h, int loops) { (void)loops; am_ghi("phat", h); }
void plat_sound_stop(int h) { am_ghi("dung", h); }
void plat_sound_close(int h) { am_ghi("dung", h); }
void plat_sound_volume(int h, int l) { (void)h; (void)l; }

const uint8_t *plat_jar_mem(size_t *len) {
    (void)len;
    return NULL;
}

/* ------------------------------------------------------------ loa mic gia (ban 72), chay dung thoi gian that, moi 10 ms mot khoi nhu may that
 * J2N_MIC=tep.wav[:lap]  mic doc tu tep WAV 16 kHz mono 16 bit (het tep thi im ; ":lap" = lap lai)     J2N_LOA=tep.wav  ghi tieng ra loa vao tep
 * J2N_LM=0..3            kha nang cua may (1 loa, 2 mic, mac dinh 3 ; khong co tep thi mic im, loa bo di)
 * J2N_MIC_QUYEN=0        gia lap nguoi choi khong cho dung micro ; so khac = cho sau bay nhieu ms (mac dinh 300)
 * Tep loa la dong thoi gian lien tuc tu luc mo app (khong ai noi thi la im lang). Gio bat dau (CLOCK_MONOTONIC, ms) in ra "[loa mic]" de do do tre. */
static struct {
    int16_t *mic;
    int nMic, viTri, lap, quyen;
    volatile int muonMic, muonLoa;
    pthread_t luong[2];
    int co[2];
    FILE *loa;
    long long t0;
} lm;

static int16_t *lm_doc_wav(const char *ten, int *n) {
    FILE *f = fopen(ten, "rb");
    uint8_t h[12], c[8];
    int16_t *p = 0;
    if (!f || fread(h, 1, 12, f) != 12) {
        fprintf(stderr, "[loa mic] khong doc duoc %s\n", ten);
        if (f) fclose(f);
        return 0;
    }
    while (fread(c, 1, 8, f) == 8) {
        uint32_t l = c[4] | c[5] << 8 | c[6] << 16 | (uint32_t)c[7] << 24;
        if (!memcmp(c, "data", 4)) {
            p = (int16_t *)malloc((size_t)l + 2);
            *n = (int)(fread(p, 1, l, f) / 2);
            break;
        }
        fseek(f, (long)(l + (l & 1)), SEEK_CUR);
    }
    fclose(f);
    return p;
}

static void lm_dau_wav(FILE *f, uint32_t byte) {
    uint8_t h[44] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x80, 0x3E, 0, 0, 0, 0x7D, 0, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a'};
    uint32_t a = byte + 36;
    memcpy(h + 4, &a, 4);
    memcpy(h + 40, &byte, 4);
    fseek(f, 0, SEEK_SET);
    fwrite(h, 1, 44, f);
}

/* luong am thanh cua may gia: 10 ms mot nhip, dung gio */
static void *lm_nhip(void *arg) {
    int laLoa = arg != 0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    long long k = 0;
    int16_t b[160];
    while (laLoa ? lm.muonLoa : lm.muonMic) {
        ts.tv_nsec += 10000000L;
        if (ts.tv_nsec >= 1000000000L) {
            ts.tv_sec++;
            ts.tv_nsec -= 1000000000L;
        }
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, 0) == EINTR) {
        }
        if (laLoa) {
            j2n_loa_lay(b, 160);
            if (lm.loa) {
                if (k == 0) k = (now_ms() - lm.t0) * 16;
                fseek(lm.loa, 44 + (long)k * 2, SEEK_SET);
                fwrite(b, 2, 160, lm.loa);
                k += 160;
                if (k / 160 % 100 == 0) {
                    lm_dau_wav(lm.loa, (uint32_t)k * 2);
                    fflush(lm.loa);
                }
            }
        } else {
            for (int i = 0; i < 160; i++) {
                if (lm.viTri >= lm.nMic && lm.lap && lm.nMic > 0) lm.viTri = 0;
                b[i] = lm.viTri < lm.nMic ? lm.mic[lm.viTri++] : 0;
            }
            j2n_mic_dua(b, 160);
        }
    }
    if (laLoa && lm.loa && k > 0) {
        lm_dau_wav(lm.loa, (uint32_t)k * 2);
        fflush(lm.loa);
    }
    return 0;
}

static void lm_mo_luong(int k, void *(*f)(void *), void *a) {
    if (lm.co[k]) pthread_join(lm.luong[k], 0);     /* luong cu dung trong 10 ms */
    lm.co[k] = pthread_create(&lm.luong[k], 0, f, a) == 0;
}

static void lm_loa(int bat) {
    fprintf(stderr, "[loa mic] %lld loa %s\n", now_ms(), bat ? "mo" : "dong");
    if (bat && lm.muonLoa) return;
    lm.muonLoa = bat;
    if (bat) lm_mo_luong(1, lm_nhip, (void *)1);
}

static void *lm_hoi_quyen(void *arg) {
    (void)arg;
    msleep(lm.quyen > 0 ? lm.quyen : 300);
    if (!lm.muonMic) return 0;
    if (lm.quyen == 0) {
        lm.muonMic = 0;
        j2n_mic_tt(J2N_MIC_CAM);
        return 0;
    }
    j2n_mic_tt(J2N_MIC_THU);
    fprintf(stderr, "[loa mic] %lld mic thu, tep o mau %d\n", now_ms(), lm.viTri);
    return lm_nhip(0);
}

static void lm_mic(int bat) {
    fprintf(stderr, "[loa mic] %lld mic %s\n", now_ms(), bat ? "bat" : "tat");
    if (bat && lm.muonMic) return;
    lm.muonMic = bat;
    if (bat) lm_mo_luong(0, lm_hoi_quyen, 0);
}

static void lm_khoi_dong(void) {
    const char *m = getenv("J2N_MIC"), *l = getenv("J2N_LOA"), *c = getenv("J2N_LM"), *q = getenv("J2N_MIC_QUYEN");
    if (m && m[0]) {
        char t[1024];
        snprintf(t, sizeof t, "%s", m);
        size_t n = strlen(t);
        if (n > 4 && !strcmp(t + n - 4, ":lap")) {
            t[n - 4] = 0;
            lm.lap = 1;
        }
        lm.mic = lm_doc_wav(t, &lm.nMic);
    }
    lm.t0 = now_ms();
    if (l && l[0]) {
        lm.loa = fopen(l, "wb+");
        if (lm.loa) lm_dau_wav(lm.loa, 0);
        fprintf(stderr, "[loa mic] %lld = mau 0 cua %s\n", lm.t0, l);
    }
    lm.quyen = q && q[0] ? atoi(q) : 300;
    j2n_set_loa_mic(c && c[0] ? atoi(c) & 3 : 3, lm_loa, lm_mic);
}

void plat_log(const char *s) {
    fprintf(stderr, "%s\n", s);
}

void plat_log_raw(const char *s) {
    size_t n = strlen(s);
    if (write(2, s, n) < 0 || write(2, "\n", 1) < 0) return;
}

static void msleep(int ms) {
    struct timespec ts = {ms / 1000, (long)(ms % 1000) * 1000000L};
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR) {
    }
}

static void shot(const char *name) {
    int w = 0, h = 0, f = 0;
    uint32_t *buf = j2n_snapshot_any(&w, &h, &f);   /* kich thuoc that (man phong to co the lon hon W x H) */
    char p[1200];
    snprintf(p, sizeof p, "%s/%s.ppm", g_out, name);
    FILE *o = buf ? fopen(p, "wb") : 0;
    if (o) {
        fprintf(o, "P6\n%d %d\n255\n", w, h);
        for (int i = 0; i < w * h; i++) {
            uint8_t px[3] = {(uint8_t)(buf[i] >> 16), (uint8_t)(buf[i] >> 8), (uint8_t)buf[i]};
            fwrite(px, 1, 3, o);
        }
        fclose(o);
    }
    fprintf(stderr, "[harness] shot %s %dx%d (khung %d)\n", name, w, h, f);
    free(buf);
}

static void run_cmd(char *line) {
    size_t n = strlen(line);
    while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
    if (!n || line[0] == '#') return;
    if (strncmp(line, "type:", 5) == 0) {
        /* giai UTF-8 -> ma Unicode (nhu ban phim that cua iOS/Android gui tung ky tu) */
        const unsigned char *c = (const unsigned char *)line + 5;
        while (*c) {
            int cp = *c++;
            if (cp >= 0xE0 && c[0] && c[1]) { cp = ((cp & 0x0F) << 12) | ((c[0] & 0x3F) << 6) | (c[1] & 0x3F); c += 2; }
            else if (cp >= 0xC0 && c[0]) { cp = ((cp & 0x1F) << 6) | (c[0] & 0x3F); c += 1; }
            j2n_post(J2N_KEY_PRESS, cp, 0);
            msleep(60);
            j2n_post(J2N_KEY_RELEASE, cp, 0);
            msleep(60);
        }
        return;
    }
    if (strncmp(line, "text:", 5) == 0) {
        textbox_open = 0;
        j2n_text_done(1, line + 5);
        return;
    }
    if (strcmp(line, "textcancel") == 0) {
        textbox_open = 0;
        j2n_text_done(0, 0);
        return;
    }
    if (strncmp(line, "env ", 4) == 0) {                   /* dat bien moi truong giua chung (ban thu doc qua System.getProperty("j2n.env:TEN")) */
        char *q = strchr(line + 4, '=');
        if (q) {
            *q = 0;
            setenv(line + 4, q + 1, 1);
        }
        return;
    }
    char op[32];
    int a = 0, b = 0, c = 0, d = 0;
    char name[256];
    if (sscanf(line, "prof %255s", name) == 1) {
        prof_dump(name);
        return;
    }
    if (sscanf(line, "shot %255s", name) == 1) {
        shot(name);
        return;
    }
    {
        char f[512];
        int rw = 0, rh = 0, rf = 30;
        if (sscanf(line, "rec %511s %d %d %d", f, &rw, &rh, &rf) >= 3) {
            rec_start(f, rw, rh, rf);
            return;
        }
        if (strcmp(line, "recstop") == 0) {
            rec_stop();
            return;
        }
    }
    int k = sscanf(line, "%31s %d %d %d %d", op, &a, &b, &c, &d);
    if (k < 1) return;
    if (!strcmp(op, "hdk")) { extern volatile int thu_hdk; thu_hdk = a; return; }      /* thu: doi he so net luc dang chay */
    if (!strcmp(op, "thap")) { void ng_dat_thap(int v); ng_dat_thap(a); return; }         /* thu: gia lam may ve cham (nen gach giu bo x1) */
    if (!strcmp(op, "key")) {
        j2n_post(J2N_KEY_PRESS, a, 0);
        msleep(80);
        j2n_post(J2N_KEY_RELEASE, a, 0);
    } else if (!strcmp(op, "down")) {
        j2n_post(J2N_KEY_PRESS, a, 0);
    } else if (!strcmp(op, "up")) {
        j2n_post(J2N_KEY_RELEASE, a, 0);
    } else if (!strcmp(op, "sleep")) {
        msleep(a);
    } else if (!strcmp(op, "tap")) {
        j2n_post(J2N_POINTER_PRESS, a, b);
        msleep(60);
        j2n_post(J2N_POINTER_RELEASE, a, b);
    } else if (!strcmp(op, "pdown")) {
        j2n_post(J2N_POINTER_PRESS, a, b);
    } else if (!strcmp(op, "pmove")) {
        j2n_post(J2N_POINTER_DRAG, a, b);
    } else if (!strcmp(op, "pup")) {
        j2n_post(J2N_POINTER_RELEASE, a, b);
    } else if (!strcmp(op, "p2down") || !strcmp(op, "p2up")) {      /* ngon thu hai: nhu vo app iOS / Android (nha gui dung ma luc nhan) */
        j2n_post(op[2] == 'd' ? J2N_KEY_PRESS : J2N_KEY_RELEASE, -((1 << 24) + ((b & 0xFFF) << 12 | (a & 0xFFF))), 0);
    } else if (!strcmp(op, "p2move")) {
        j2n_post(J2N_POINTER2_DRAG, -((2 << 24) + ((b & 0xFFF) << 12 | (a & 0xFFF))), 0);
    } else if (!strcmp(op, "drag")) {
        j2n_post(J2N_POINTER_PRESS, a, b);
        for (int i = 1; i <= 10; i++) {
            msleep(20);
            j2n_post(J2N_POINTER_DRAG, a + (c - a) * i / 10, b + (d - b) * i / 10);
        }
        j2n_post(J2N_POINTER_RELEASE, c, d);
    } else if (!strcmp(op, "frames")) {
        /* do toc do ve: so khung da trinh chieu + dong ho (ms) */
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        fprintf(stderr, "[frames] %d %lld\n", j2n_frames(), (long long)t.tv_sec * 1000LL + t.tv_nsec / 1000000L);
    } else if (!strcmp(op, "micngat")) {          /* gia lap co cuoc goi toi / khoa man */
        lm.muonMic = 0;
        j2n_mic_tt(J2N_MIC_NGAT);
    } else if (!strcmp(op, "quit")) {
        exit(0);
    }
}

/* v8h-31: J2N_VSYNC_HZ=60 (90, 120...) -> gia lap nhip quet man hinh nhu Android Choreographer (thu nhip khung theo nhip quet).
   J2N_VSYNC_MODE: 1 khoa 30 khung/giay (mac dinh), 2 trung binh 30 ms, 0 tat */
static void *vsync_thread(void *arg) {
    long hz = (long)(intptr_t)arg;
    int64_t per = 1000000000LL / hz;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    for (;;) {
        ts.tv_nsec += per;
        while (ts.tv_nsec >= 1000000000L) {
            ts.tv_sec++;
            ts.tv_nsec -= 1000000000L;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, 0);
        j2n_vsync((int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec);
    }
    return 0;
}

static void kb_hook_log(int show, int area_bottom) {
    if (show >= 10) {            /* ban 26: 10 = an nut "Aa" cua vo app, 11 = hien */
        plat_log(show == 10 ? "[banphim] nut Aa: an" : "[banphim] nut Aa: hien");
        return;
    }
    char b[96];
    snprintf(b, sizeof b, "[banphim] %s%s (vung game toi y=%d)", show ? "hien" : "an", show == 2 ? " - o mat khau" : "",
             area_bottom);
    plat_log(b);
}

int main(int argc, char **argv) {
    const char *vhz = getenv("J2N_VSYNC_HZ");
    if (getenv("J2N_PROF")) prof_start();
    if (getenv("J2N_VSYNC_MODE")) {
        j2n_vsync_mode = atoi(getenv("J2N_VSYNC_MODE"));
    }
    if (vhz && atoi(vhz) > 0) {
        pthread_t vt;
        pthread_create(&vt, 0, vsync_thread, (void *)(intptr_t)atoi(vhz));
        fprintf(stderr, "[harness] gia lap nhip quet %d Hz, che do %d\n", atoi(vhz), j2n_vsync_mode);
    }
    if (argc < 7) {
        fprintf(stderr, "dung: %s <jar> <midlet> <rong> <cao> <tep lenh> <thu muc ra>\n", argv[0]);
        return 2;
    }
    snprintf(g_jar, sizeof g_jar, "%s", argv[1]);
    W = atoi(argv[3]);
    H = atoi(argv[4]);
    snprintf(g_out, sizeof g_out, "%s", argv[6]);
    mkdir(g_out, 0755);
    snprintf(g_data, sizeof g_data, "%s/data", g_out);
    mkdir(g_data, 0755);
    /* Avatar: J2N_SERVER=host[:cong] chuyen ket noi 127.0.0.1; J2N_HD=TenLop[,TenLop]:lan (vd FishGame:2) */
    { void j2n_dat_may(const char *s); j2n_dat_may(getenv("J2N_MAY")); }      /* thu: gia lam may khac */
    const char *srv = getenv("J2N_SERVER");
    if (srv && srv[0]) j2n_set_server(srv);
    if (getenv("J2N_CAPNHAT")) j2n_cap_nhat(3);
    /* J2N_SERVER_DAT=tep: dia chi may chu ma hoa (giong server.dat trong APK / IPA) */
    const char *sd = getenv("J2N_SERVER_DAT");
    if (sd && sd[0]) {
        unsigned char buf[512];
        FILE *fd = fopen(sd, "rb");
        int nr = fd ? (int)fread(buf, 1, sizeof buf, fd) : 0;
        if (fd) fclose(fd);
        fprintf(stderr, "[harness] server.dat: %s\n", j2n_set_server_enc(buf, nr) ? "hop le" : "KHONG hop le");
    }
    const char *ha = getenv("J2N_HDANH");
    if (ha && ha[0] == '1') j2n_set_hd_anh(1);
    const char *hk = getenv("J2N_HDK");
    if (hk && hk[0]) j2n_set_hd_k(atoi(hk));
    if (getenv("J2N_HDFX")) j2n_set_hd_fx(atoi(getenv("J2N_HDFX")));
    if (getenv("J2N_LE")) {
        int l = 0, r = 0, b = 0, gl = -1, gr = -1;      /* thu nghiem: le man hinh "trai,phai,duoi[,goc trai,goc phai]" */
        sscanf(getenv("J2N_LE"), "%d,%d,%d,%d,%d", &l, &r, &b, &gl, &gr);
        j2n_set_hd_inset(l, r, b, gl < 0 ? l : gl, gr < 0 ? r : gr);
    }
    if (getenv("J2N_FX")) {
        /* thu nghiem: cuong do tung hieu ung (%) "loa,toi_goc,tia_nang,bui" */
        extern int gfx_fx_bloom, gfx_fx_vig, gfx_fx_ray, gfx_fx_bui;
        sscanf(getenv("J2N_FX"), "%d,%d,%d,%d", &gfx_fx_bloom, &gfx_fx_vig, &gfx_fx_ray, &gfx_fx_bui);
    }
    const char *hd = getenv("J2N_HD");
    if (hd && hd[0]) {
        char hb[256];
        snprintf(hb, sizeof hb, "%s", hd);
        char *c = strrchr(hb, ':');
        int sc = 2;
        if (c) {
            sc = atoi(c + 1);
            *c = 0;
        }
        j2n_set_hd(hb, sc);
    }
    j2n_set_keyboard_hook(kb_hook_log);
    lm_khoi_dong();
    if (!j2n_start(argv[2], W, H)) {
        fprintf(stderr, "khong khoi dong duoc\n");
        return 1;
    }
    const char *cmdf = argv[5];
    int live = strlen(cmdf) > 5 && strcmp(cmdf + strlen(cmdf) - 5, ".live") == 0;
    FILE *f = fopen(cmdf, "r");
    if (!f) {
        fprintf(stderr, "khong mo duoc %s\n", cmdf);
        for (;;) msleep(1000);
    }
    char line[4096];
    for (;;) {
        if (fgets(line, sizeof line, f)) {
            run_cmd(line);
        } else {
            if (!live) break;
            clearerr(f);
            msleep(100);
        }
    }
    for (;;) msleep(1000);
    return 0;
}
