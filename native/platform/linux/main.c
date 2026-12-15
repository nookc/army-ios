/* Bo chay thu tren Linux: kich ban lenh (giong pmdrive), chup khung hinh ra PPM.
 *   army2n <jar> <lop MIDlet> <rong> <cao> <tep lenh> <thu muc ra>
 * Lenh: key N | down N | up N | type:abc | sleep MS | shot TEN | tap X Y | drag X1 Y1 X2 Y2 |
 *       text:chuoi (OK hop nhap chu) | textcancel | quit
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

static char g_jar[1024], g_out[1024], g_data[1100];
static int W, H;
static volatile int textbox_open;

void plat_present(const uint32_t *fb, int w, int h) { (void)fb; (void)w; (void)h; }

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
    (void)d;
    fprintf(stderr, "[harness] sound %s (%d byte)\n", type, len);
    return g_sounds++;
}
void plat_sound_start(int h, int loops) { (void)h; (void)loops; }
void plat_sound_stop(int h) { (void)h; }
void plat_sound_close(int h) { (void)h; }
void plat_sound_volume(int h, int l) { (void)h; (void)l; }

/* v8h-87 thoai (kiem thu): J2N_MIC_GIA=1 -> micro gia phat tieng 440 Hz ngat quang; loa dem mau co tieng, ghi log */
static volatile int g_mic_chay, g_loa_chay;
static void *mic_gia(void *a) {
    int rate = (int)(intptr_t)a, k = 0;
    int16_t b[160];
    while (g_mic_chay) {
        for (int i = 0; i < 160; i++, k++) {
            int pha = (k / (rate / 2)) % 2; /* 0,5 giay noi / 0,5 giay im */
            b[i] = pha ? 0 : (int16_t)(((k * 440 * 2 / rate) % 2) ? 6000 : -6000);
        }
        j2n_mic_push(b, 160);
        usleep(20000);
    }
    return 0;
}
static void *loa_gia(void *a) {
    (void)a;
    int16_t b[160];
    long co = 0, tong = 0;
    time_t t0 = time(0);
    while (g_loa_chay) {
        int n = j2n_pcm_pull(b, 160);
        for (int i = 0; i < n; i++) if (b[i] > 500 || b[i] < -500) co++;
        tong += n;
        if (time(0) - t0 >= 2) {
            fprintf(stderr, "[loa] 2 giay: %ld mau, %ld mau co tieng\n", tong, co);
            t0 = time(0);
            co = tong = 0;
        }
        usleep(20000);
    }
    return 0;
}
int plat_mic_start(int rate) {
    if (!getenv("J2N_MIC_GIA")) return 0;
    if (g_mic_chay) return 1;
    g_mic_chay = 1;
    pthread_t th;
    pthread_create(&th, 0, mic_gia, (void *)(intptr_t)rate);
    pthread_detach(th);
    fprintf(stderr, "[mic] mo %d Hz (gia)\n", rate);
    return 1;
}
void plat_mic_stop(void) { g_mic_chay = 0; fprintf(stderr, "[mic] dong\n"); }
int plat_pcm_start(int rate) {
    if (g_loa_chay) return 1;
    g_loa_chay = 1;
    pthread_t th;
    pthread_create(&th, 0, loa_gia, 0);
    pthread_detach(th);
    fprintf(stderr, "[loa] mo %d Hz\n", rate);
    return 1;
}
void plat_pcm_stop(void) { g_loa_chay = 0; fprintf(stderr, "[loa] dong\n"); }

/* v8h-88 The gioi 3D (thu): J2N_WEB_THU=<thu muc> -> co lop 3D gia: tin gui di ghi <dir>/web_ra.jsonl,
   tin trang gui len doc tu <dir>/web_vao.jsonl (moi dong 1 tin, doc dan) */
static long g_web_doc;
static void *web_vao_gia(void *arg) {
    (void)arg;
    const char *d = getenv("J2N_WEB_THU");
    char p[600];
    snprintf(p, sizeof p, "%s/web_vao.jsonl", d);
    for (;;) {
        FILE *f = fopen(p, "r");
        if (f) {
            fseek(f, g_web_doc, SEEK_SET);
            char *line = 0;
            size_t cap = 0;
            ssize_t n;
            while ((n = getline(&line, &cap, f)) > 0) {
                if (line[n - 1] != '\n') break;
                g_web_doc += n;
                line[n - 1] = 0;
                if (line[0]) j2n_web_day(line);
            }
            free(line);
            fclose(f);
        }
        usleep(100000);
    }
    return 0;
}
int plat_web_co(void) { return getenv("J2N_WEB_THU") ? 1 : 0; }
int plat_web_mo(const char *trang) {
    if (!getenv("J2N_WEB_THU")) return 0;
    static int chay;
    fprintf(stderr, "[web] mo %s\n", trang);
    if (!chay) {
        chay = 1;
        pthread_t th;
        pthread_create(&th, 0, web_vao_gia, 0);
        pthread_detach(th);
    }
    return 1;
}
void plat_web_dong(void) { fprintf(stderr, "[web] dong\n"); }
void plat_web_gui(const char *json) {
    const char *d = getenv("J2N_WEB_THU");
    if (!d) return;
    char p[600];
    snprintf(p, sizeof p, "%s/web_ra.jsonl", d);
    FILE *f = fopen(p, "a");
    if (f) {
        fputs(json, f);
        fputc('\n', f);
        fclose(f);
    }
}


const uint8_t *plat_jar_mem(size_t *len) {
    (void)len;
    return NULL;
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
    uint32_t *buf = (uint32_t *)malloc((size_t)W * H * 4);
    int f = j2n_snapshot(buf, W, H);
    char p[1200];
    snprintf(p, sizeof p, "%s/%s.ppm", g_out, name);
    FILE *o = fopen(p, "wb");
    if (o) {
        fprintf(o, "P6\n%d %d\n255\n", W, H);
        for (int i = 0; i < W * H; i++) {
            uint8_t px[3] = {(uint8_t)(buf[i] >> 16), (uint8_t)(buf[i] >> 8), (uint8_t)buf[i]};
            fwrite(px, 1, 3, o);
        }
        fclose(o);
    }
    fprintf(stderr, "[harness] shot %s (khung %d)\n", name, f);
    free(buf);
}

static void run_cmd(char *line) {
    size_t n = strlen(line);
    while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
    if (!n || line[0] == '#') return;
    if (strncmp(line, "type:", 5) == 0) {
        for (char *c = line + 5; *c; c++) {
            j2n_post(J2N_KEY_PRESS, (unsigned char)*c, 0);
            msleep(60);
            j2n_post(J2N_KEY_RELEASE, (unsigned char)*c, 0);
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
    char op[32];
    int a = 0, b = 0, c = 0, d = 0;
    char name[256];
    if (sscanf(line, "shot %255s", name) == 1) {
        shot(name);
        return;
    }
    int k = sscanf(line, "%31s %d %d %d %d", op, &a, &b, &c, &d);
    if (k < 1) return;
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
    } else if (!strcmp(op, "drag")) {
        j2n_post(J2N_POINTER_PRESS, a, b);
        for (int i = 1; i <= 10; i++) {
            msleep(20);
            j2n_post(J2N_POINTER_DRAG, a + (c - a) * i / 10, b + (d - b) * i / 10);
        }
        j2n_post(J2N_POINTER_RELEASE, c, d);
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

int main(int argc, char **argv) {
    const char *vhz = getenv("J2N_VSYNC_HZ");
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
