/* io.c - tai nguyen trong jar (zlib), RMS (tep), socket TCP, he thong, SMS, am thanh */
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <io.h>
#include <wchar.h>
#else
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#ifdef __ANDROID__
#include <sys/system_properties.h>
#elif defined(__APPLE__)
#include <sys/types.h>
#include <sys/sysctl.h>
#endif
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#ifdef J2N_STB_ZLIB
/* khong co zlib he thong (Windows): dung bo giai nen deflate cua stb_image (gfx.c) */
int stbi_zlib_decode_noheader_buffer(char *obuffer, int olen, const char *ibuffer, int ilen);
#else
#include <zlib.h>
#endif
#include "natives.h"
#include "platform.h"

/* ============================================================ tep (Windows: duong dan UTF-8 -> UTF-16) */
#ifdef _WIN32
static wchar_t *u8w(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0);
    wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (size_t)(n > 0 ? n : 1));
    if (n <= 0 || !MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n)) w[0] = 0;
    return w;
}
static FILE *u8fopen(const char *path, const char *mode) {
    wchar_t *wp = u8w(path), *wm = u8w(mode);
    FILE *f = _wfopen(wp, wm);
    free(wp);
    free(wm);
    return f;
}
static int u8remove(const char *path) {
    wchar_t *wp = u8w(path);
    int r = DeleteFileW(wp) ? 0 : -1;
    free(wp);
    return r;
}
static int u8rename_over(const char *from, const char *to) {
    wchar_t *a = u8w(from), *b = u8w(to);
    int r = MoveFileExW(a, b, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
    free(a);
    free(b);
    return r;
}
static void file_sync(FILE *f) { _commit(_fileno(f)); }
#else
#define u8fopen fopen
#define u8remove remove
#define u8rename_over rename
#ifdef __ANDROID__
/* v8h-31: Android khong fsync (bo nho may cham: vai chuc ms tren luong game moi lan luu cai dat); ghi tep tam roi doi ten van
   nguyen tu khi app tat / sap, chi mat dien dung luc ghi moi co the mat lan luu cuoi */
static void file_sync(FILE *f) { (void)f; }
#else
static void file_sync(FILE *f) { fsync(fileno(f)); }
#endif
#endif

/* ============================================================ jar */
typedef struct zent {
    char *name;
    uint32_t loff, csize, usize;
    uint16_t method;
} zent;

static uint8_t *jar;
static size_t jar_len;
static zent *ents;
static int nents;
static int *hidx;   /* bang bam ten -> chi so */
static int hcap;
static pthread_once_t jar_once = PTHREAD_ONCE_INIT;

static uint32_t rd16(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t hstr(const char *s, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ (uint8_t)s[i]) * 16777619u;
    return h;
}

static void jar_load(void) {
    size_t ml = 0;
    const uint8_t *mem = plat_jar_mem(&ml);
    if (mem && ml > 22) {
        jar = (uint8_t *)mem;              /* jar nam san trong bo nho (tai nguyen exe / asset) */
        jar_len = ml;
    } else {
        const char *path = plat_jar_path();
#if !defined(_WIN32)
        /* anh xa tep, khong chep ca jar (~100 MB) vao RAM: trang sach, he dieu hanh tu bo khi thieu bo nho */
        int fd = path ? open(path, O_RDONLY) : -1;
        struct stat st;
        if (fd >= 0) {
            void *m = fstat(fd, &st) == 0 && st.st_size > 22 ? mmap(0, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
            close(fd);
            if (m != MAP_FAILED) {
                jar = (uint8_t *)m;
                jar_len = (size_t)st.st_size;
                goto doc_muc;
            }
        }
#endif
        FILE *f = path ? u8fopen(path, "rb") : 0;
        if (!f) {
            rt_log("[jar] khong mo duoc %s", path ? path : "(null)");
            return;
        }
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        jar = (uint8_t *)malloc((size_t)n);
        if (fread(jar, 1, (size_t)n, f) != (size_t)n) {
            fclose(f);
            free(jar);
            jar = 0;
            return;
        }
        fclose(f);
        jar_len = (size_t)n;
    }
#if !defined(_WIN32)
doc_muc:;
#endif
    /* tim end of central directory */
    long e = (long)jar_len - 22;
    while (e >= 0 && !(jar[e] == 'P' && jar[e + 1] == 'K' && jar[e + 2] == 5 && jar[e + 3] == 6)) e--;
    if (e < 0) {
        rt_log("[jar] hong (khong co EOCD)");
        return;
    }
    uint32_t count = rd16(jar + e + 10), cdoff = rd32(jar + e + 16);
    ents = (zent *)calloc(count, sizeof(zent));
    hcap = 1;
    while (hcap < (int)count * 2) hcap <<= 1;
    hidx = (int *)malloc(sizeof(int) * (size_t)hcap);
    for (int i = 0; i < hcap; i++) hidx[i] = -1;
    size_t p = cdoff;
    for (uint32_t i = 0; i < count && p + 46 <= jar_len; i++) {
        if (rd32(jar + p) != 0x02014b50u) break;
        uint16_t method = (uint16_t)rd16(jar + p + 10);
        uint32_t csize = rd32(jar + p + 20), usize = rd32(jar + p + 24);
        uint32_t nl = rd16(jar + p + 28), xl = rd16(jar + p + 30), cl = rd16(jar + p + 32);
        uint32_t loff = rd32(jar + p + 42);
        zent *z = &ents[nents];
        z->name = (char *)malloc(nl + 1);
        memcpy(z->name, jar + p + 46, nl);
        z->name[nl] = 0;
        z->method = method;
        z->csize = csize;
        z->usize = usize;
        z->loff = loff;
        uint32_t h = hstr(z->name, nl) & (uint32_t)(hcap - 1);
        while (hidx[h] >= 0) h = (h + 1) & (uint32_t)(hcap - 1);
        hidx[h] = nents;
        nents++;
        p += 46 + nl + xl + cl;
    }
}

static zent *jar_find(const char *name) {
    pthread_once(&jar_once, jar_load);
    if (!jar || !hidx) return 0;
    size_t n = strlen(name);
    uint32_t h = hstr(name, n) & (uint32_t)(hcap - 1);
    while (hidx[h] >= 0) {
        zent *z = &ents[hidx[h]];
        if (strcmp(z->name, name) == 0) return z;
        h = (h + 1) & (uint32_t)(hcap - 1);
    }
    return 0;
}

#ifdef J2N_GL
uint8_t *g3_tep_doc(const char *ten, size_t *len);      /* g3app.c */
#endif
/* doc tep trong jar vao bo dem moi (malloc); NULL neu khong co */
uint8_t *cn_tep_doc(const char *ten, size_t *len);      /* capnhat.c */
uint8_t *j2n_jar_read(const char *name, size_t *len) {
    {
        uint8_t *o = cn_tep_doc(name, len);              /* goi cap nhat co tep cung ten */
        if (o) return o;
    }
#ifdef J2N_GL
    if (name[0] == 'c' && name[1] == 't' && (name[2] == '/' || (name[2] == '4' && name[3] == '/'))) {      /* hinh, luoi, am thanh cua Chien Truong Sinh Ton: goi do hoa may chu gui co tep cung ten thi dung tep do */
        uint8_t *o = g3_tep_doc(name, len);
        if (o) return o;
    }
#endif
    zent *z = jar_find(name);
    if (!z) return 0;
    size_t lp = z->loff;
    if (lp + 30 > jar_len || rd32(jar + lp) != 0x04034b50u) return 0;
    size_t data = lp + 30 + rd16(jar + lp + 26) + rd16(jar + lp + 28);
    if (data + z->csize > jar_len) return 0;
    uint8_t *out = (uint8_t *)malloc(z->usize ? z->usize : 1);
    if (z->method == 0) {
        memcpy(out, jar + data, z->usize);
    } else if (z->method == 8) {
#ifdef J2N_STB_ZLIB
        int r = stbi_zlib_decode_noheader_buffer((char *)out, (int)z->usize, (const char *)jar + data, (int)z->csize);
        if (r != (int)z->usize) {
            free(out);
            return 0;
        }
#else
        z_stream s;
        memset(&s, 0, sizeof s);
        if (inflateInit2(&s, -MAX_WBITS) != Z_OK) {
            free(out);
            return 0;
        }
        s.next_in = jar + data;
        s.avail_in = z->csize;
        s.next_out = out;
        s.avail_out = z->usize;
        int r = inflate(&s, Z_FINISH);
        inflateEnd(&s);
        if (r != Z_STREAM_END && s.avail_out != 0) {
            free(out);
            return 0;
        }
#endif
    } else {
        free(out);
        return 0;
    }
    *len = z->usize;
    return out;
}

jobj N_j2n_Res_read(jctx *t, jobj name) {
    if (!name) {
        rt_npe(t);
        return 0;
    }
    char *n = rt_str_cstr(name);
    size_t len = 0;
    uint8_t *d = j2n_jar_read(n, &len);
    if (!d) return 0;
    jobj arr = rt_newarr(t, &rt_arr_B, (int32_t)len);
    if (arr) memcpy(AD(arr, uint8_t), d, len);
    free(d);
    return arr;
}

jobj N_j2n_Res_appProperty(jctx *t, jobj key) {
    if (!key) return 0;
    char *k = rt_str_cstr(key);
    size_t len = 0;
    uint8_t *m = j2n_jar_read("META-INF/MANIFEST.MF", &len);
    if (!m) return 0;
    char *s = (char *)realloc(m, len + 1);
    s[len] = 0;
    size_t kl = strlen(k);
    jobj res = 0;
    char *line = s;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        size_t ll = strlen(line);
        if (ll && line[ll - 1] == '\r') line[--ll] = 0;
        if (ll > kl && strncmp(line, k, kl) == 0 && line[kl] == ':') {
            char *v = line + kl + 1;
            while (*v == ' ') v++;
            res = rt_str_utf8(t, v);
            break;
        }
        line = nl ? nl + 1 : 0;
    }
    free(s);
    return res;
}

/* ============================================================ RMS */
static void rms_path(const char *name, char *out, size_t n) {
    char hex[200];
    int k = 0;
    for (const uint8_t *p = (const uint8_t *)name; *p && k < 190; p++) k += snprintf(hex + k, sizeof hex - (size_t)k, "%02x", *p);
    hex[k] = 0;
    snprintf(out, n, "%s/rms_%s.db", plat_data_dir(), hex);
}

/* ban 78 (khoma.c): kho chi la bo nho dem tai tu may chu (bang mon do, hinh) thi ma hoa tren dia */
int kma_rms_can(const char *n);
void kma_rms_ghi(uint8_t *d, const uint8_t *v, size_t n);
int kma_rms_doc(uint8_t *d, size_t *n);
static int rms_ghi(const char *p, const uint8_t *b, size_t n);

jobj N_j2n_Rms_load(jctx *t, jobj name) {
    char p[1024];
    rms_path(rt_str_cstr(name), p, sizeof p);
    int kin = kma_rms_can(rt_str_cstr(name));
    FILE *f = u8fopen(p, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (kin && n > 0) {
        uint8_t *b = (uint8_t *)malloc((size_t)n + 32);
        size_t m = (size_t)n;
        int r = b && fread(b, 1, m, f) == m ? kma_rms_doc(b, &m) : -1;
        fclose(f);
        jobj a = r < 0 ? 0 : rt_newarr(t, &rt_arr_B, (int32_t)m);      /* tep cua may khac / hong: coi nhu chua co, game tu tai lai */
        if (a) memcpy(AD(a, uint8_t), r ? b + 28 : b, m);
        if (a && !r) {                                                 /* tep cua app cu chua ma hoa: ghi lai ngay */
            uint8_t *d = (uint8_t *)malloc(m + 28);
            if (d) {
                kma_rms_ghi(d, b, m);
                rms_ghi(p, d, m + 28);
                free(d);
            }
        }
        free(b);
        return a;
    }
    jobj arr = rt_newarr(t, &rt_arr_B, (int32_t)n);
    if (arr && n > 0 && fread(AD(arr, uint8_t), 1, (size_t)n, f) != (size_t)n) arr = 0;
    fclose(f);
    return arr;
}

static int rms_ghi(const char *p, const uint8_t *b, size_t n) {
    char tmp[1100];
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    FILE *f = u8fopen(tmp, "wb");
    if (!f) return 0;
    int ok = n == 0 || fwrite(b, 1, n, f) == n;
    ok = (fflush(f) == 0) && ok;
    file_sync(f);
    fclose(f);
    if (!ok) {
        u8remove(tmp);
        return 0;
    }
    return u8rename_over(tmp, p) == 0;   /* ghi nguyen tu: mat dien giua chung khong hong kho cu */
}

int32_t N_j2n_Rms_save(jctx *t, jobj name, jobj data) {
    (void)t;
    char p[1024];
    rms_path(rt_str_cstr(name), p, sizeof p);
    size_t n = data ? (size_t)ALEN(data) : 0;
    if (n && kma_rms_can(rt_str_cstr(name))) {
        uint8_t *d = (uint8_t *)malloc(n + 28);
        if (!d) return 0;
        kma_rms_ghi(d, AD(data, uint8_t), n);
        int ok = rms_ghi(p, d, n + 28);
        free(d);
        return ok;
    }
    return rms_ghi(p, data ? AD(data, uint8_t) : 0, n);
}

int32_t N_j2n_Rms_delete(jctx *t, jobj name) {
    (void)t;
    char p[1024];
    rms_path(rt_str_cstr(name), p, sizeof p);
    return u8remove(p) == 0;
}

jobj N_j2n_Rms_list(jctx *t) {
#ifdef _WIN32
    wchar_t *wd = u8w(plat_data_dir());
    _WDIR *d = _wopendir(wd);
    free(wd);
#else
    DIR *d = opendir(plat_data_dir());
#endif
    if (!d) return rt_newarr(t, rt_arrof(t, &K_java_lang_String), 0);
    char *names[256];
    int n = 0;
#ifdef _WIN32
    struct _wdirent *e;
    char sb[600];
    while ((e = _wreaddir(d)) && n < 256) {
        if (!WideCharToMultiByte(CP_UTF8, 0, e->d_name, -1, sb, sizeof sb, 0, 0)) continue;
        const char *s = sb;
#else
    struct dirent *e;
    while ((e = readdir(d)) && n < 256) {
        const char *s = e->d_name;
#endif
        size_t l = strlen(s);
        if (l > 7 && strncmp(s, "rms_", 4) == 0 && strcmp(s + l - 3, ".db") == 0) {
            size_t hl = (l - 7) / 2;
            char *nm = (char *)malloc(hl + 1);
            for (size_t i = 0; i < hl; i++) {
                unsigned v = 0;
                sscanf(s + 4 + 2 * i, "%2x", &v);
                nm[i] = (char)v;
            }
            nm[hl] = 0;
            names[n++] = nm;
        }
    }
#ifdef _WIN32
    _wclosedir(d);
#else
    closedir(d);
#endif
    jobj arr = rt_newarr(t, rt_arrof(t, &K_java_lang_String), n);
    for (int i = 0; i < n; i++) {
        if (arr) AD(arr, jobj)[i] = rt_str_utf8(t, names[i]);
        free(names[i]);
    }
    return arr;
}

/* ============================================================ socket */
#ifdef _WIN32
static pthread_once_t wsa_once = PTHREAD_ONCE_INIT;
static void wsa_init(void) {
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);
}
#define SOCK_CLOSE closesocket
#else
#define SOCK_CLOSE close
#endif

/* loi mang gan nhat cua luong nay: dua vao thong bao ngoai le (Net.error) + nhat ky */
static __thread char net_err[200];

static void net_seterr(const char *what, const char *h, int port, int code, const char *desc) {
    if (desc && *desc) {
        snprintf(net_err, sizeof net_err, "%s %s:%d (loi %d: %s)", what, h, port, code, desc);
    } else {
        snprintf(net_err, sizeof net_err, "%s %s:%d (loi %d)", what, h, port, code);
    }
    rt_log("[net] %s", net_err);
}

#define NET_CONNECT_MS 15000

static int64_t net_now_ms(void) {
#ifdef _WIN32
    return (int64_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}

/* Avatar: chuyen ket noi 127.0.0.1 / localhost sang may chu nguoi choi chon (client goc noi vao may minh) */
static pthread_mutex_t srv_mu = PTHREAD_MUTEX_INITIALIZER;
static char srv_host[256];
static int srv_port;

void j2n_set_server(const char *spec) {
    char b[256];
    snprintf(b, sizeof b, "%s", spec ? spec : "");
    /* bo khoang trang, http://, duong dan */
    char *p = b;
    while (*p == ' ' || *p == '\t') p++;
    char *sch = strstr(p, "://");
    if (sch) p = sch + 3;
    char *sl = strchr(p, '/');
    if (sl) *sl = 0;
    size_t n = strlen(p);
    while (n && (p[n - 1] == ' ' || p[n - 1] == '\t' || p[n - 1] == '\r' || p[n - 1] == '\n')) p[--n] = 0;
    int port = 0;
    char *c = strrchr(p, ':');
    if (p[0] == '[') {                       /* [IPv6]:cong */
        char *e = strchr(p, ']');
        if (e) {
            if (e[1] == ':') port = atoi(e + 2);
            *e = 0;
            p++;
        }
    } else if (c && c == strchr(p, ':')) {   /* dung 1 dau ':' -> host:cong */
        port = atoi(c + 1);
        *c = 0;
    }
    pthread_mutex_lock(&srv_mu);
    snprintf(srv_host, sizeof srv_host, "%s", p);
    srv_port = port > 0 && port < 65536 ? port : 0;
    pthread_mutex_unlock(&srv_mu);
}

/* ------------------------------------------------------------------ dia chi may chu ma hoa (server.dat)
   XTEA-CTR (ma hoa) + XTEA-CBC-MAC (xac thuc): sua 1 byte hay tu ghi dia chi khac vao tep -> bi tu choi.
   Khoa KHONG nam trong ma nguon: 64 byte duoi day chi la vung danh dau; cong cu ky app (rieng, ngoai repo)
   thay vung nay bang khoa that truoc khi phat hanh. Ban chua nap khoa (ban thu CI) bo qua server.dat.
   Dang tep: 'A' 'V' 2 | nonce 8 | L 1 | ban ma L | the 8.  Khoa: K[i] = A[i] ^ rotl(B[i], 7). */
__attribute__((used)) static volatile const uint8_t srv_kb[64] = {
    'A', 'V', 'S', 'R', 'V', 'K', 'E', 'Y',
    0x74, 0x12, 0xEA, 0x31, 0x80, 0x48, 0xED, 0xFE, 0x66, 0xBA, 0xE9, 0x07, 0x8C, 0x0B,
    0x35, 0x3C, 0x7D, 0xE5, 0x5E, 0xCB, 0x64, 0xFB, 0x1F, 0x89, 0x68, 0x2E, 0x8D, 0xDB,
    0xFE, 0x67, 0xE0, 0x5F, 0x49, 0xFA, 0xD1, 0xA8, 0x9D, 0x37, 0x12, 0x39, 0x28, 0xC7,
    0xDC, 0x76, 0xEE, 0x7C, 0x70, 0xB6, 0xBA, 0x54, 0xA5, 0xF5, 0xFC, 0x58, 0x09, 0x7F
};

static uint32_t se_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static void se_xtea(uint32_t *v0p, uint32_t *v1p, const uint32_t k[4]) {
    uint32_t v0 = *v0p, v1 = *v1p, s = 0;
    for (int i = 0; i < 32; i++) {
        v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (s + k[s & 3]);
        s += 0x9E3779B9u;
        v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (s + k[(s >> 11) & 3]);
    }
    *v0p = v0;
    *v1p = v1;
}

int j2n_set_server_enc(const unsigned char *d, int n) {
    uint8_t kb[64];
    for (int i = 0; i < 64; i++) kb[i] = srv_kb[i];
    if (memcmp(kb, "AVSRVKEY", 8) == 0) return 0;          /* ban chua nap khoa */
    uint32_t K[8];
    for (int i = 0; i < 8; i++) {
        uint32_t b = se_be32(kb + 32 + 4 * i);
        K[i] = se_be32(kb + 4 * i) ^ ((b << 7) | (b >> 25));
    }
    memset(kb, 0, sizeof kb);
    int ok = 0;
    if (d && n >= 21 && d[0] == 'A' && d[1] == 'V' && d[2] == 2) {
        int L = d[11];
        if (L > 0 && L <= 200 && n == 12 + L + 8) {
            /* the xac thuc: CBC-MAC tren (dau tep + ban ma), dem 0 cho du khoi 8 byte, khoi cuoi chua do dai */
            uint32_t s0 = 0, s1 = 0;
            int m = 12 + L;
            for (int i = 0; i < m; i += 8) {
                uint8_t blk[8] = {0};
                for (int j = 0; j < 8 && i + j < m; j++) blk[j] = d[i + j];
                s0 ^= se_be32(blk); s1 ^= se_be32(blk + 4);
                se_xtea(&s0, &s1, K + 4);
            }
            s0 ^= (uint32_t)m; s1 ^= 0x5A5A5A5Au;
            se_xtea(&s0, &s1, K + 4);
            uint8_t tag[8] = {(uint8_t)(s0 >> 24), (uint8_t)(s0 >> 16), (uint8_t)(s0 >> 8), (uint8_t)s0,
                              (uint8_t)(s1 >> 24), (uint8_t)(s1 >> 16), (uint8_t)(s1 >> 8), (uint8_t)s1};
            uint8_t diff = 0;
            for (int j = 0; j < 8; j++) diff |= tag[j] ^ d[m + j];
            if (diff == 0) {
                char addr[208];
                uint32_t n0 = se_be32(d + 3), n1 = se_be32(d + 7);
                for (int i = 0; i < L; i += 8) {
                    uint32_t a = n0 ^ (uint32_t)(i / 8), b = n1;
                    se_xtea(&a, &b, K);
                    uint8_t ks[8] = {(uint8_t)(a >> 24), (uint8_t)(a >> 16), (uint8_t)(a >> 8), (uint8_t)a,
                                     (uint8_t)(b >> 24), (uint8_t)(b >> 16), (uint8_t)(b >> 8), (uint8_t)b};
                    for (int j = 0; j < 8 && i + j < L; j++) addr[i + j] = (char)(d[12 + i + j] ^ ks[j]);
                }
                addr[L] = 0;
                j2n_set_server(addr);
                memset(addr, 0, sizeof addr);
                ok = 1;
            }
        }
    }
    memset(K, 0, sizeof K);
    return ok;
}

int32_t N_j2n_Net_connect(jctx *t, jobj host, int32_t port) {
    (void)t;
#ifdef _WIN32
    pthread_once(&wsa_once, wsa_init);
#endif
    char *h = rt_str_cstr(host);
    char rh[256];
    if (h && (strcmp(h, "127.0.0.1") == 0 || strcmp(h, "localhost") == 0)) {
        int rp;
        pthread_mutex_lock(&srv_mu);
        snprintf(rh, sizeof rh, "%s", srv_host);
        rp = srv_port;
        pthread_mutex_unlock(&srv_mu);
        if (rh[0]) {
            char lb[400];
            snprintf(lb, sizeof lb, "[mang] %s:%d -> may chu", h, (int)port);   /* khong ghi dia chi may chu ra log */
            plat_log(lb);
            h = rh;
            if (rp > 0) port = rp;
        }
    }
    char ps[16];
    snprintf(ps, sizeof ps, "%d", port);
    struct addrinfo hints, *res = 0;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
#if defined(__APPLE__) && defined(AI_DEFAULT)
    /* CHI iOS: tu tong hop dia chi IPv6 tren mang NAT64. Android (bionic) cung dinh nghia AI_DEFAULT nhung
       getaddrinfo cua no tu choi co AI_V4MAPPED_CFG (EAI_BADFLAGS) -> moi ket noi tren Android deu hong */
    hints.ai_flags = AI_DEFAULT;
#endif
    int gr = EAI_AGAIN;
    for (int k = 0; k < 3; k++) {        /* EAI_AGAIN (DNS tam loi / bi ngat): thu lai */
        gr = getaddrinfo(h, ps, &hints, &res);
        if (gr == 0 && res) break;
        if (res) {
            freeaddrinfo(res);
            res = 0;
        }
        if (gr == EAI_BADFLAGS && hints.ai_flags) {
            hints.ai_flags = 0;          /* he dieu hanh khong nhan co: thu lai khong co */
            continue;
        }
        if (gr != EAI_AGAIN) break;
    }
    if (gr != 0 || !res) {
#ifdef _WIN32
        net_seterr("khong phan giai duoc", h, port, gr, 0);
#else
        net_seterr("khong phan giai duoc", h, port, gr, gai_strerror(gr));
#endif
        return -1;
    }
    int fd = -1, err = 0;
    for (struct addrinfo *a = res; a; a = a->ai_next) {
#ifdef _WIN32
        SOCKET sk = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (sk == INVALID_SOCKET) {
            err = WSAGetLastError();
            continue;
        }
        fd = (int)sk;
        u_long nb = 1;
        ioctlsocket(sk, FIONBIO, &nb);
        int r = connect(sk, a->ai_addr, (int)a->ai_addrlen);
        if (r != 0 && WSAGetLastError() == WSAEWOULDBLOCK) {
            fd_set wf, ef;
            FD_ZERO(&wf);
            FD_ZERO(&ef);
            FD_SET(sk, &wf);
            FD_SET(sk, &ef);
            struct timeval tv = {NET_CONNECT_MS / 1000, 0};
            r = select(0, 0, &wf, &ef, &tv);
            if (r == 1 && FD_ISSET(sk, &wf)) {
                int e2 = 0;
                int el = sizeof e2;
                getsockopt(sk, SOL_SOCKET, SO_ERROR, (char *)&e2, &el);
                r = e2 == 0 ? 0 : -1;
                if (e2) err = e2;
            } else {
                if (r == 0) {
                    err = WSAETIMEDOUT;
                } else {
                    int e2 = 0;
                    int el = sizeof e2;
                    getsockopt(sk, SOL_SOCKET, SO_ERROR, (char *)&e2, &el);
                    err = e2 ? e2 : WSAGetLastError();
                }
                r = -1;
            }
        } else if (r != 0) {
            err = WSAGetLastError();
        }
        if (r == 0) {
            nb = 0;
            ioctlsocket(sk, FIONBIO, &nb);
            BOOL one = TRUE;
            setsockopt(sk, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
            setsockopt(sk, SOL_SOCKET, SO_KEEPALIVE, (const char *)&one, sizeof one);
            break;
        }
        closesocket(sk);
        fd = -1;
#else
        fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd < 0) {
            err = errno;
            continue;
        }
        int fl = fcntl(fd, F_GETFL, 0);
        fcntl(fd, F_SETFL, fl | O_NONBLOCK);
        int r = connect(fd, a->ai_addr, a->ai_addrlen);
        if (r != 0 && (errno == EINPROGRESS || errno == EINTR || errno == EAGAIN)) {
            /* Boehm GC dung cac luong bang tin hieu (Linux / Android): poll bi ngat (EINTR) thi doi tiep
               phan thoi gian con lai, khong coi la ket noi hong */
            int64_t end = net_now_ms() + NET_CONNECT_MS;
            for (;;) {
                int64_t left = end - net_now_ms();
                if (left < 0) left = 0;
                struct pollfd pf = {fd, POLLOUT, 0};
                r = poll(&pf, 1, (int)left);
                if (r < 0 && errno == EINTR) continue;
                break;
            }
            if (r == 1) {
                int e2 = 0;
                socklen_t el = sizeof e2;
                getsockopt(fd, SOL_SOCKET, SO_ERROR, &e2, &el);
                r = e2 == 0 ? 0 : -1;
                if (e2) err = e2;
            } else {
                err = r == 0 ? ETIMEDOUT : errno;
                r = -1;
            }
        } else if (r != 0) {
            err = errno;
        }
        if (r == 0) {
            fcntl(fd, F_SETFL, fl & ~O_NONBLOCK);
            int one = 1;
            setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
            setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &one, sizeof one);
#ifdef SO_NOSIGPIPE
            setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
            break;
        }
        close(fd);
        fd = -1;
#endif
    }
    freeaddrinfo(res);
    if (fd < 0) {
#ifdef _WIN32
        net_seterr("khong ket noi duoc", h, port, err, 0);
#else
        net_seterr("khong ket noi duoc", h, port, err, strerror(err));
#endif
    }
    return fd;
}

jobj N_j2n_Net_error(jctx *t) { return rt_str_utf8(t, net_err[0] ? net_err : "loi mang"); }

/* thoi gian cho toi da moi lan doc / ghi (ms); 0 = cho mai (mac dinh) */
void N_j2n_Net_timeout(jctx *t, int32_t fd, int32_t ms) {
    (void)t;
    if (ms < 0) ms = 0;
#ifdef _WIN32
    DWORD v = (DWORD)ms;
    setsockopt((SOCKET)fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&v, sizeof v);
    setsockopt((SOCKET)fd, SOL_SOCKET, SO_SNDTIMEO, (const char *)&v, sizeof v);
#else
    struct timeval tv;
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
#endif
}

int32_t N_j2n_Net_read(jctx *t, int32_t fd, jobj b, int32_t off, int32_t len) {
    if (!b) {
        rt_npe(t);
        return -2;
    }
    for (;;) {
#ifdef _WIN32
        int n = recv((SOCKET)fd, (char *)AD(b, uint8_t) + off, len, 0);
        if (n > 0) return n;
        if (n == 0) return -1;
        int we = WSAGetLastError();
        if (we == WSAEINTR) continue;
        snprintf(net_err, sizeof net_err, "loi doc mang (loi %d%s)", we, we == WSAETIMEDOUT ? ": het thoi gian cho" : "");
        return -2;
#else
        ssize_t n = recv(fd, AD(b, uint8_t) + off, (size_t)len, 0);
        if (n > 0) return (int32_t)n;
        if (n == 0) return -1;
        if (errno == EINTR) continue;
        snprintf(net_err, sizeof net_err, "loi doc mang (loi %d: %s)", errno,
                 errno == EAGAIN || errno == EWOULDBLOCK ? "het thoi gian cho" : strerror(errno));
        return -2;
#endif
    }
}

int32_t N_j2n_Net_write(jctx *t, int32_t fd, jobj b, int32_t off, int32_t len) {
    if (!b) {
        rt_npe(t);
        return -2;
    }
#ifdef MSG_NOSIGNAL
    int fl = MSG_NOSIGNAL;
#else
    int fl = 0;
#endif
    for (;;) {
#ifdef _WIN32
        int n = send((SOCKET)fd, (const char *)AD(b, uint8_t) + off, len, fl);
        if (n >= 0) return n;
        if (WSAGetLastError() == WSAEINTR) continue;
        return -2;
#else
        ssize_t n = send(fd, AD(b, uint8_t) + off, (size_t)len, fl);
        if (n >= 0) return (int32_t)n;
        if (errno == EINTR) continue;
        return -2;
#endif
    }
}

int32_t N_j2n_Net_available(jctx *t, int32_t fd) {
    (void)t;
#ifdef _WIN32
    u_long n = 0;
    if (ioctlsocket((SOCKET)fd, FIONREAD, &n) != 0) return 0;
    return (int32_t)n;
#else
    int n = 0;
    if (ioctl(fd, FIONREAD, &n) != 0) return 0;
    return n;
#endif
}

void N_j2n_Net_shutdown(jctx *t, int32_t fd) {
    (void)t;
#ifdef _WIN32
    shutdown((SOCKET)fd, SD_BOTH);
#else
    shutdown(fd, SHUT_RDWR);
#endif
}

void N_j2n_Net_close(jctx *t, int32_t fd) {
    (void)t;
    SOCK_CLOSE(fd);
}

jobj N_j2n_Net_localAddress(jctx *t, int32_t fd) {
    struct sockaddr_storage ss;
    socklen_t l = sizeof ss;
    char b[64] = "0.0.0.0";
    if (getsockname(fd, (struct sockaddr *)&ss, &l) == 0) {
        if (ss.ss_family == AF_INET) inet_ntop(AF_INET, &((struct sockaddr_in *)&ss)->sin_addr, b, sizeof b);
        else if (ss.ss_family == AF_INET6) inet_ntop(AF_INET6, &((struct sockaddr_in6 *)&ss)->sin6_addr, b, sizeof b);
    }
    return rt_str_utf8(t, b);
}

int32_t N_j2n_Net_localPort(jctx *t, int32_t fd) {
    (void)t;
    struct sockaddr_storage ss;
    socklen_t l = sizeof ss;
    if (getsockname(fd, (struct sockaddr *)&ss, &l) != 0) return 0;
    if (ss.ss_family == AF_INET) return ntohs(((struct sockaddr_in *)&ss)->sin_port);
    if (ss.ss_family == AF_INET6) return ntohs(((struct sockaddr_in6 *)&ss)->sin6_port);
    return 0;
}

/* ============================================================ he thong */
/* ban 84: System.getProperty("j2n.may") = "ios iPhone13,2" / "android SM-A125F" / "pc ...": loai may cho so do toc do tran 3D (CtDo.java), khong phai so may, khong doc gi khac cua may */
static void may_ten(char *b, size_t n) {
#ifdef __ANDROID__
    char m[PROP_VALUE_MAX + 1] = ""; __system_property_get("ro.product.model", m); snprintf(b, n, "android %s", m);
#elif defined(__APPLE__)
    char m[64] = ""; size_t l = sizeof m - 1; if (sysctlbyname("hw.machine", m, &l, 0, 0) != 0) m[0] = 0; m[sizeof m - 1] = 0; snprintf(b, n, "ios %s", m);
#elif defined(_WIN32)
    snprintf(b, n, "pc Windows");
#else
    snprintf(b, n, "pc Linux");
#endif
}

jobj N_j2n_Sys_property0(jctx *t, jobj key) {
    if (key) { const char *k = rt_str_cstr(key); if (k && !strcmp(k, "j2n.may")) { char b[140]; may_ten(b, sizeof b); return rt_str_utf8(t, b); } }
#if defined(__linux__) && !defined(__ANDROID__)
    /* ban thu tren Linux: System.getProperty("j2n.env:TEN") = bien moi truong TEN (bat cong cu go loi cua client) */
    if (key) {
        const char *k = rt_str_cstr(key);
        if (k && !strncmp(k, "j2n.env:", 8)) {
            const char *v = getenv(k + 8);
            return v ? rt_str_utf8(t, v) : 0;
        }
    }
#else
    (void)t; (void)key;
#endif
    return 0;
}

int32_t N_j2n_Sys_tzOffset(jctx *t) {
    (void)t;
    time_t now = time(0);
#ifdef _WIN32
    struct tm g;
    gmtime_s(&g, &now);
    g.tm_isdst = -1;
    time_t gt = mktime(&g);              /* gio dia phuong hieu nhu UTC -> do lech mui gio */
    return (int32_t)((now - gt) * 1000);
#else
    struct tm lt;
    localtime_r(&now, &lt);
    return (int32_t)(lt.tm_gmtoff * 1000);
#endif
}

jobj N_j2n_Sys_tzId(jctx *t) {
    int32_t off = N_j2n_Sys_tzOffset(t) / 60000;
    char b[32];
    snprintf(b, sizeof b, "GMT%c%02d:%02d", off < 0 ? '-' : '+', abs(off) / 60, abs(off) % 60);
    return rt_str_utf8(t, b);
}

void N_j2n_Sys_log(jctx *t, jobj s) {
    (void)t;
    if (s) plat_log(rt_str_cstr(s));
}

/* ============================================================ SMS / am thanh */
int32_t N_j2n_SmsConn_sms(jctx *t, jobj num, jobj text) {
    (void)t;
    return plat_sms(num ? rt_str_cstr(num) : "", text ? rt_str_cstr(text) : "");
}

int midi_to_wav(const uint8_t *m, int n, uint8_t **out, int *outlen);

/* ------------------------------------------------------------ v8h-31: nhac MIDI dung san o luong nen
 * Dung MIDI -> WAV mat 0,1 s (may tinh) den 0,3 - 1 s (dien thoai) - truoc day chay tren luong game luc bat nhac (dung hinh).
 * Khi vao game, luong nen dung san moi tep .mid trong jar; tao nhac thi lay ban da dung (dang dung do thi cho xong). */
#define MW_MAX 4
typedef struct midi_wav {
    uint32_t h;
    int n;
    uint8_t *wav;
    int wl;
    int dang;
} midi_wav;
static midi_wav g_mw[MW_MAX];
static int g_nmw;
static pthread_mutex_t g_mw_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_mw_cv = PTHREAD_COND_INITIALIZER;

static uint32_t hbytes(const uint8_t *d, int n) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; i++) h = (h ^ d[i]) * 16777619u;
    return h;
}

static int la_mid(const char *nm) {
    size_t l = strlen(nm);
    if (l < 5) return 0;
    const char *e = nm + l - 4;
    return e[0] == '.' && (e[1] | 32) == 'm' && (e[2] | 32) == 'i' && (e[3] | 32) == 'd';
}

static void *midi_bg(void *arg) {
    (void)arg;
    pthread_once(&jar_once, jar_load);
    for (int i = 0; i < nents; i++) {
        if (!la_mid(ents[i].name)) continue;
        size_t len = 0;
        uint8_t *m = j2n_jar_read(ents[i].name, &len);
        if (!m) continue;
        pthread_mutex_lock(&g_mw_mu);
        if (g_nmw >= MW_MAX) {
            pthread_mutex_unlock(&g_mw_mu);
            free(m);
            break;
        }
        midi_wav *w = &g_mw[g_nmw++];
        w->h = hbytes(m, (int)len);
        w->n = (int)len;
        w->wav = 0;
        w->wl = 0;
        w->dang = 1;
        pthread_mutex_unlock(&g_mw_mu);
        uint8_t *out = 0;
        int ol = 0;
        int ok = midi_to_wav(m, (int)len, &out, &ol);
        free(m);
        pthread_mutex_lock(&g_mw_mu);
        w->dang = 0;
        if (ok) {
            w->wav = out;
            w->wl = ol;
        }
        pthread_cond_broadcast(&g_mw_cv);
        pthread_mutex_unlock(&g_mw_mu);
    }
    return 0;
}

void j2n_midi_san(void) {
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    pthread_t th;
    pthread_create(&th, &at, midi_bg, 0);
    pthread_attr_destroy(&at);
}

/* ban WAV da dung san cua tep MIDI nay (cho toi 10 giay neu luong nen dang dung); NULL = khong co */
static const uint8_t *midi_san(const uint8_t *d, int n, int *wl) {
    uint32_t h = hbytes(d, n);
    const uint8_t *r = 0;
    pthread_mutex_lock(&g_mw_mu);
    for (int k = 0; k < g_nmw; k++) {
        midi_wav *w = &g_mw[k];
        if (w->h != h || w->n != n) continue;
        if (w->dang) {
            struct timespec dl;
            clock_gettime(CLOCK_REALTIME, &dl);
            dl.tv_sec += 10;
            while (w->dang && pthread_cond_timedwait(&g_mw_cv, &g_mw_mu, &dl) == 0) {
            }
        }
        if (!w->dang && w->wav) {
            r = w->wav;
            *wl = w->wl;
        }
        break;
    }
    pthread_mutex_unlock(&g_mw_mu);
    return r;
}

int32_t N_j2n_SoundPlayer_create(jctx *t, jobj data, jobj type) {
    (void)t;
    if (!data) return -1;
    const char *ty = type ? rt_str_cstr(type) : "";
    const uint8_t *d = AD(data, uint8_t);
    int n = ALEN(data);
    if (strstr(ty, "mid") || (n > 4 && memcmp(d, "MThd", 4) == 0)) {
        /* MIDI: dung san thanh WAV (nen tang chi can phat PCM) */
        int sl = 0;
        const uint8_t *san = midi_san(d, n, &sl);
        if (san) {
            return plat_sound_create(san, sl, "audio/x-wav");
        }
        uint8_t *w = 0;
        int wl = 0;
        if (midi_to_wav(d, n, &w, &wl)) {
            int h = plat_sound_create(w, wl, "audio/x-wav");
            free(w);
            return h;
        }
        return -1;
    }
    return plat_sound_create(d, n, ty);
}

void N_j2n_SoundPlayer_start0(jctx *t, int32_t h, int32_t loops) { (void)t; plat_sound_start(h, loops); }
void N_j2n_SoundPlayer_stop0(jctx *t, int32_t h) { (void)t; plat_sound_stop(h); }
void N_j2n_SoundPlayer_close0(jctx *t, int32_t h) { (void)t; plat_sound_close(h); }
void N_j2n_SoundPlayer_volume0(jctx *t, int32_t h, int32_t l) { (void)t; plat_sound_volume(h, l); }

/* ============================================================ loa mic (ban 72): lop j2n.LoaMic, Connector.open("avtmic:") */
#include "tieng.c"
/* ============================================================ tron am thanh trong app (ban 84) */
#include "amtron.c"

int32_t N_j2n_LoaMic_kn(jctx *t) {
    (void)t;
    return tg_lenh(0, 0);
}

int32_t N_j2n_LoaMic_doc(jctx *t, jobj b, int32_t off, int32_t len) {
    if (!b) {
        rt_npe(t);
        return 0;
    }
    uint8_t *d = AD(b, uint8_t) + off;
    if (len < 1 || off < 0 || off + len > ALEN(b)) return 0;
    if (d[0] == 1) return len >= TG_GOI + 2 ? tg_mic_lay(d) : 0;
    if (d[0] == 2) return tg_tt(d, len);
    return 0;
}

int32_t N_j2n_LoaMic_ghi(jctx *t, jobj b, int32_t off, int32_t len) {
    if (!b) {
        rt_npe(t);
        return -1;
    }
    const uint8_t *d = AD(b, uint8_t) + off;
    if (len < 3 || off < 0 || off + len > ALEN(b)) return -1;
    if (d[0] == 1 && len == 8 + TG_GOI) return tg_ghi((int32_t)se_be32(d + 1), d[5], d[6], d[7], d + 8);
    if (d[0] == 2) return tg_lenh(d[1], d[2]);
    return -1;
}

#ifdef J2N_GL
/* goi canh 3D tai ve (g3app.c): 1 khoi nen zlib -> dung nra byte ; ma kiem tra crc32 */
int g3_giai_nen(uint8_t *ra, size_t nra, const uint8_t *vao, size_t nvao) { uLongf n = (uLongf)nra; return uncompress(ra, &n, vao, (uLong)nvao) == Z_OK && n == nra; }
uint32_t g3_crc(uint32_t c, const uint8_t *p, size_t n) { return (uint32_t)crc32(c, p, (uInt)n); }
#endif

#include "khoma.c"          /* ban 78: kho hinh mon do ma hoa, khoa theo app + may */
#include "capnhat.c"        /* ban 91: goi cap nhat app */
