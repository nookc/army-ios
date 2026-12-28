/* g3app.c - dua may ve GPU vao app: goi ban do tai ve (tep ct75), nap dan, dung hinh nguoi o luong phu, ve canh vao khung rieng, ghep lop giao dien 2D (trong suot) len tren, tu chinh muc dep theo suc may.
 * Lenh tu Java (Graphics.drawRGB(int[], 0x43543344, ...)):
 * (a[3] luon bi ghi de bang gia tri tra ve)
 *   5 hoi: a[0] = 1 may ve duoc bang GPU ; a[1] = ma goi da co du trong may (0 = chua) ; vao: a[2] = ma goi can, a[3] = so khoi -> a[2] = so khoi da tai do dang, tu a[4]: bit tung khoi
 *   6 nap tiep: a[1] = ma goi -> a[0] = 0..1000 (phan nghin), -1 hong
 *   7 ghi khoi: a[1] so khoi thu, a[2] tong khoi, a[3] co goi (byte), a[4] ma goi (crc32), a[5] byte nen, a[6] byte that, tu a[7]: du lieu nen (zlib) -> a[0] = 1 xong khoi, 2 = da du ca goi, -1 loi ghi, -2 du lieu hong
 *   8 muc dep: a[1] = -1 tu dong, 0..5 -> a[1] = muc dang dung
 *   12 cap nhat do hoa (may chu doi goi): a[1] = 0 hoi trong may co goi cu khong, a[2] = ma goi moi -> a[0] = 1 co ; a[1] = 1 chep khoi giong nhau tu goi cu: a[2] = ma goi moi, a[3] so khoi, a[4] co goi, a[5] tu khoi thu,
 *      tu a[6]: crc32 tung khoi cua goi moi -> a[0] = khoi ke tiep (= so khoi la xong), -1 loi, a[1] = da co bao nhieu khoi
 * Goi do hoa co the mang san tep (hinh nut, luoi nhan vat, sung, tieng ban...) va chuong trinh ve: thay cho ban trong app ma khong can app moi */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include "platform.h"
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#else
#include <EGL/egl.h>
#endif
#ifdef G3_TT
static void g3_chup_anh(unsigned dich, int w, int h);
#endif
extern int gfx_hdk;
int g3_giai_nen(uint8_t *ra, size_t nra, const uint8_t *vao, size_t nvao);          /* io.c: zlib -> 1 neu dung nra byte */
uint32_t g3_crc(uint32_t c, const uint8_t *p, size_t n);
static struct { int tt; /* 0 chua nap, 1 dang nap, 2 san sang, -1 hong */ uint32_t ma; const uint8_t *g; size_t n; int fd; } g3_a;
static struct { uint32_t ma; int so; long co; uint8_t *bit; int xong, fd, ghi; } g3_t;          /* goi dang tai do */
/* thu muc giu goi ban do. Android: no_backup (ban sao luu Google chi nhan 25 MB moi app, goi 60 MB nam trong do thi ca phan luu dang nhap cung bi bo qua) */
static const char *g3_noi(void) {
#if defined(__ANDROID__)
    static char d[560]; if (d[0]) return d; const char *g = plat_data_dir(); size_t l = strlen(g); if (l < 11 || l >= sizeof d - 12 || strcmp(g + l - 10, "/files/rms")) return g; memcpy(d, g, l - 10); strcpy(d + l - 10, "/no_backup"); struct stat st; if ((mkdir(d, 0771) != 0 && errno != EEXIST) || stat(d, &st) != 0 || !S_ISDIR(st.st_mode)) { d[0] = 0; return g; } return d;
#else
    return plat_data_dir();
#endif
}
static void g3_ten(char *o, size_t n, const char *duoi, uint32_t ma) { snprintf(o, n, "%s/ct%08x%s", g3_noi(), ma, duoi); }
static void g3_tai_dong(void) { if (g3_t.fd > 0) close(g3_t.fd); free(g3_t.bit); memset(&g3_t, 0, sizeof g3_t); }
static int g3_tai_mo(uint32_t ma, int so, long co) {          /* mo / tao tep dang tai ; giu lai cac khoi da co */
    if (g3_t.fd > 0 && g3_t.ma == ma && g3_t.so == so) return 1; g3_tai_dong(); if (so < 1 || so > 8000 || co < 1 || co > 400000000L) return 0; char p[600]; g3_ten(p, sizeof p, ".tai", ma); int fd = open(p, O_RDWR | O_CREAT, 0600); if (fd < 0) return 0; if (fd == 0) { fd = dup(fd); } { char u[600]; g3_ten(u, sizeof u, ".tam", ma); unlink(u); /* phan tai do cua app cu: chua ma hoa, bo */ } struct stat st; long can = co + (so + 7) / 8 + 16; int moi = fstat(fd, &st) != 0 || st.st_size != can; struct statvfs v; if (fstatvfs(fd, &v) == 0 && (double)v.f_bavail * (double)v.f_frsize < (double)can - (moi ? 0 : (double)st.st_blocks * 512) + 2e7) { close(fd); unlink(p); return 0; } /* phai con du cho cho ca goi + 20 MB: khong an het bo nho cua may */ if (moi && (ftruncate(fd, 0) != 0 || ftruncate(fd, can) != 0)) { close(fd); unlink(p); return 0; }
    g3_t.fd = fd; g3_t.ma = ma; g3_t.so = so; g3_t.co = co; g3_t.bit = (uint8_t *)calloc(1, (size_t)(so + 7) / 8 + 1); if (!moi && pread(fd, g3_t.bit, (size_t)(so + 7) / 8, co) != (so + 7) / 8) memset(g3_t.bit, 0, (size_t)(so + 7) / 8); for (int i = 0; i < so; i++) g3_t.xong += g3_t.bit[i >> 3] >> (i & 7) & 1; if (g3_t.xong >= so) { g3_t.bit[(so - 1) >> 3] &= (uint8_t)~(1 << ((so - 1) & 7)); g3_t.xong = so - 1; } /* app bi tat giua luc kiem goi: xin lai 1 khoi de kiem lai */ return 1;
}
#define G3_KHOI 49152
static void g3_ngoai_sao_luu(const char *p);
/* ban 78: goi trong may la ct<ma>.dat, ma hoa theo app + may (khoma.c). Goi .goi cua app cu chua ma hoa: ma hoa lai 1 lan, het cho trong thi cu dung nhu cu */
static int g3_doi_cu(uint32_t ma) {
    char a[600], b[600], c[600]; struct stat st; g3_ten(a, sizeof a, ".goi", ma); g3_ten(b, sizeof b, ".tai", ma); g3_ten(c, sizeof c, ".dat", ma); int f = open(a, O_RDONLY); if (f < 0) return 0; struct statvfs v; if (fstat(f, &st) != 0 || st.st_size < 1000 || (fstatvfs(f, &v) == 0 && (double)v.f_bavail * (double)v.f_frsize < (double)st.st_size + 2e7)) { close(f); return 0; }
    int o = open(b, O_RDWR | O_CREAT | O_TRUNC, 0600); if (o < 0) { close(f); return 0; } uint8_t *z = (uint8_t *)malloc(1 << 20); uint32_t k = 0; long co = (long)st.st_size; int ok = z != 0; for (long q = 0; ok && q < co; q += 1 << 20) { long m = co - q < (1 << 20) ? co - q : 1 << 20; ok = pread(f, z, (size_t)m, q) == m; if (ok) { k = g3_crc(k, z, (size_t)m); kma_goi(ma, (uint64_t)q, z, (size_t)m); ok = pwrite(o, z, (size_t)m, q) == m; } } free(z); close(f); if (ok && k != ma) { close(o); unlink(b); unlink(a); return -1; } if (ok) fsync(o); close(o); if (!ok || rename(b, c) != 0) { unlink(b); return 0; } unlink(a); g3_ngoai_sao_luu(c); return 1;
}
static int g3_co_goi(uint32_t ma) { char p[600]; struct stat st; if (!ma) return 0; g3_ten(p, sizeof p, ".dat", ma); if (stat(p, &st) == 0 && st.st_size > 1000) { uint8_t d[4] = {0}; int f = open(p, O_RDONLY); if (f >= 0) { if (pread(f, d, 4, 0) != 4) d[0] = 0; close(f); } kma_goi(ma, 0, d, 4); if (!memcmp(d, "CT02", 4)) return 1; unlink(p); /* chep tu may khac sang: khong giai duoc, tai lai */ } g3_ten(p, sizeof p, ".goi", ma); if (stat(p, &st) != 0 || st.st_size <= 1000) return 0; return g3_doi_cu(ma) >= 0; }
/* goi moi da du: xoa goi ban cu, tep tai do cua goi khac */
static void g3_xoa_cu(uint32_t ma) { const char *d = g3_noi(); DIR *q = opendir(d); if (!q) return; char g[32], t[32], p[600]; snprintf(g, sizeof g, "ct%08x.dat", ma); snprintf(t, sizeof t, "ct%08x.tai", ma); struct dirent *e; while ((e = readdir(q))) { const char *n = e->d_name; size_t l = strlen(n); if (l != 14 || n[0] != 'c' || n[1] != 't' || strcmp(n + 10, ".goi") && strcmp(n + 10, ".tam") && strcmp(n + 10, ".dat") && strcmp(n + 10, ".tai") || !strcmp(n, g) || !strcmp(n, t)) continue; snprintf(p, sizeof p, "%s/%s", d, n); unlink(p); } closedir(q); }
/* iPhone: goi tai lai duoc nen khong dua vao ban sao luu iCloud */
static void g3_ngoai_sao_luu(const char *p) {
#if defined(__APPLE__)
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(0, (const UInt8 *)p, (CFIndex)strlen(p), 0); if (u) { CFURLSetResourcePropertyForKey(u, kCFURLIsExcludedFromBackupKey, kCFBooleanTrue, 0); CFRelease(u); }
#else
    (void)p;
#endif
}
/* ghi 1 khoi (da la du lieu that) vao goi dang tai ; tra 1 xong khoi, 2 du ca goi va dung ma, -1 loi ghi, -2 du khoi ma sai ma */
static int g3_tai_dat(int i, uint8_t *b, int that) {
    uint32_t ma = g3_t.ma; int so = g3_t.so; long co = g3_t.co; if (g3_t.bit[i >> 3] >> (i & 7) & 1) return 1;
    kma_goi(ma, (uint64_t)i * G3_KHOI, b, (size_t)that); if (pwrite(g3_t.fd, b, (size_t)that, (long)i * G3_KHOI) != that) { char p[600]; g3_ten(p, sizeof p, ".tai", ma); g3_tai_dong(); unlink(p); return -1; } g3_t.bit[i >> 3] |= (uint8_t)(1 << (i & 7)); g3_t.xong++; if (++g3_t.ghi >= 24 || g3_t.xong >= so) { g3_t.ghi = 0; if (pwrite(g3_t.fd, g3_t.bit, (size_t)(so + 7) / 8, co) < 0) return -1; } if (g3_t.xong < so) return 1;
    /* du: kiem ma roi moi doi ten thanh goi that */ uint32_t c = 0; uint8_t *z = (uint8_t *)malloc(1 << 20); for (long q = 0; q < co; q += 1 << 20) { long m = co - q < (1 << 20) ? co - q : 1 << 20; if (!z || pread(g3_t.fd, z, (size_t)m, q) != m) { c = ~ma; break; } kma_goi(ma, (uint64_t)q, z, (size_t)m); c = g3_crc(c, z, (size_t)m); } free(z); char p[600], r[600]; g3_ten(p, sizeof p, ".tai", ma); g3_ten(r, sizeof r, ".dat", ma); if (c != ma) { g3_tai_dong(); unlink(p); return -2; } if (ftruncate(g3_t.fd, co) != 0) return -1; fsync(g3_t.fd); g3_tai_dong(); g3_xoa_cu(ma); if (rename(p, r) != 0) return -1; g3_ngoai_sao_luu(r); return 2;
}
static int g3_tai_ghi(int32_t *a, int n) {
    int i = a[1], so = a[2], nen = a[5], that = a[6]; long co = a[3]; uint32_t ma = (uint32_t)a[4]; if (n < 8 || nen <= 0 || (nen + 3) / 4 + 7 > n || that <= 0 || that > G3_KHOI || i < 0 || i >= so || (long)i * G3_KHOI + that > co) return -2; if (!g3_tai_mo(ma, so, co)) return -1; if (g3_t.bit[i >> 3] >> (i & 7) & 1) return 1;
    static uint8_t b[G3_KHOI + 64]; if (!g3_giai_nen(b, (size_t)that, (const uint8_t *)(a + 7), (size_t)nen)) return -2; return g3_tai_dat(i, b, that);
}
/* may chu doi goi: khoi nao cua goi moi giong het khoi cung cho trong goi dang co thi chep sang, chi tai phan khac. Khoi cuoi cung con thieu luon de may chu gui (toi do moi kiem ma ca goi) */
static uint32_t g3_goi_cu(uint32_t moi) {
    DIR *q = opendir(g3_noi()); if (!q) return 0; struct dirent *e; uint32_t m = 0; while (!m && (e = readdir(q))) { const char *n = e->d_name; if (strlen(n) != 14 || n[0] != 'c' || n[1] != 't' || strcmp(n + 10, ".dat")) continue; char *z; uint32_t v = (uint32_t)strtoul(n + 2, &z, 16); if (z == n + 10 && v != moi && g3_co_goi(v)) m = v; } closedir(q); return m;
}
static int g3_chep(int32_t *a, int n) {
    uint32_t ma = (uint32_t)a[2]; if (!a[1]) { uint32_t c = g3_goi_cu(ma); a[1] = (int32_t)c; return c != 0; }
    int so = a[3], i = a[5]; long co = a[4]; if (so < 1 || n < 6 + so || i < 0 || i > so) return -1; uint32_t cu = g3_goi_cu(ma); if (!cu) return -1; if (!g3_tai_mo(ma, so, co)) return -1;
    char p[600]; struct stat st; g3_ten(p, sizeof p, ".dat", cu); int f = open(p, O_RDONLY); if (f < 0 || fstat(f, &st) != 0) { if (f >= 0) close(f); return -1; } static uint8_t b[G3_KHOI + 64]; double han = c3_gio() + 9; int r = 1;
    for (; i < so && r == 1 && c3_gio() < han; i++) {
        long q = (long)i * G3_KHOI, m = co - q < G3_KHOI ? co - q : G3_KHOI; if (m <= 0) break; if (g3_t.xong >= so - 1) { i = so; break; } if (g3_t.bit[i >> 3] >> (i & 7) & 1 || q + m > (long)st.st_size) continue; if (pread(f, b, (size_t)m, q) != m) continue;
        kma_goi(cu, (uint64_t)q, b, (size_t)m); if (g3_crc(0, b, (size_t)m) == (uint32_t)a[6 + i]) r = g3_tai_dat(i, b, (int)m); }
    close(f); a[1] = g3_t.xong; return r == 1 ? i : -1;
}
/* phan phu cuoi goi do hoa: tep thay cho tep cung ten trong app (loai 5: "ct4/x.png", "ct/nv.bin", "ct/am/3.wav"...) va chuong trinh ve (loai 6). 12 byte cuoi: 'CTPH', vi tri bang, so dong ; moi dong 16 byte: loai,
 * crc32 ten, vi tri, dai. Nam o cuoi nen muc luc dau goi (va cac khoi cu) khong xe dich, app cu bo qua */
static pthread_mutex_t g3_tmu = PTHREAD_MUTEX_INITIALIZER;
static struct { uint32_t ma; int n; struct { uint32_t loai, ten, cho, dai; } m[96]; } g3_tt;
static void g3_tep_nap(uint32_t ma) {          /* goi da nam du trong may: doc bang phu */
    if (g3_tt.ma == ma) return; char p[600]; g3_ten(p, sizeof p, ".dat", ma); int f = open(p, O_RDONLY); struct stat st; uint8_t d[12], *h = 0; int n = 0; uint32_t vt = 0; if (f >= 0 && fstat(f, &st) == 0 && st.st_size > 1000 && pread(f, d, 12, st.st_size - 12) == 12) { kma_goi(ma, (uint64_t)st.st_size - 12, d, 12); vt = g3_u32(d + 4); uint32_t so = g3_u32(d + 8); if (!memcmp(d, "CTPH", 4) && so > 0 && so <= 96 && vt + (uint64_t)so * 16 + 12 <= (uint64_t)st.st_size && (h = (uint8_t *)malloc(so * 16)) && pread(f, h, so * 16, vt) == (ssize_t)(so * 16)) { kma_goi(ma, vt, h, so * 16); n = (int)so; } }
    pthread_mutex_lock(&g3_tmu); g3_tt.ma = ma; g3_tt.n = 0; for (int i = 0; i < n; i++) { const uint8_t *e = h + 16 * i; uint32_t off = g3_u32(e + 8), len = g3_u32(e + 12); if (!len || len > 30000000u || (uint64_t)off + len > (uint64_t)st.st_size) continue; g3_tt.m[g3_tt.n].loai = g3_u32(e); g3_tt.m[g3_tt.n].ten = g3_u32(e + 4); g3_tt.m[g3_tt.n].cho = off; g3_tt.m[g3_tt.n++].dai = len; } pthread_mutex_unlock(&g3_tmu); free(h); if (f >= 0) close(f);
}
/* doc 1 tep trong goi (malloc) ; khong co thi tra 0 va app dung ban san trong no. Goi tu moi luong */
uint8_t *g3_tep_lay(int loai, const char *ten, size_t *len) {
    if (!g3_tt.n) return 0; uint32_t h = g3_crc(0, (const uint8_t *)ten, strlen(ten)), cho = 0, dai = 0, ma; pthread_mutex_lock(&g3_tmu); ma = g3_tt.ma; for (int i = 0; i < g3_tt.n; i++) if (g3_tt.m[i].ten == h && (int)g3_tt.m[i].loai == loai) { cho = g3_tt.m[i].cho; dai = g3_tt.m[i].dai; break; } pthread_mutex_unlock(&g3_tmu); if (!dai) return 0;
    char p[600]; g3_ten(p, sizeof p, ".dat", ma); int f = open(p, O_RDONLY); if (f < 0) return 0; uint8_t *o = (uint8_t *)malloc(dai); int ok = o && pread(f, o, dai, cho) == (ssize_t)dai; close(f); if (!ok) { free(o); return 0; } kma_goi(ma, cho, o, dai); *len = dai; return o;
}
uint8_t *g3_tep_doc(const char *ten, size_t *len) { return g3_tep_lay(5, ten, len); }
#ifdef J2N_G3THU
#include "g3thu.c"
#endif
/* ------------------------------------------------------------------ hinh nguoi: luong phu dung khoi, luong ve dua len GPU moi khung 1 nguoi */
typedef struct g3vn { int cho, loai, w, h, k, mot /* 1 = hinh la 1 tam da nhan do trong, 0 = nua tren nen trang nua duoi nen den */; float gx, gy; uint32_t *px; nvtho T; nvcanh C; nvhq Q; int xong; struct g3vn *ke; } g3vn;          /* loai 0: gx = 1 nguoi moi vao cho nay, gy = 1 co deo canh */
static struct { pthread_mutex_t mu; pthread_cond_t co; g3vn *vao, *ra; int mo, dot, lam; } g3_v = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, 0, 0, 0, 0, 0};
static void g3_vn_bo(g3vn *v) { if (v->xong && v->loai == 0) nv_tha(&v->T); if (v->xong && v->loai == 1) free(v->C.q); if (v->xong && v->loai == 2) free(v->Q.b); free(v->px); free(v); }
static void *g3_vn_luong(void *z) { (void)z; for (;;) { pthread_mutex_lock(&g3_v.mu); while (!g3_v.vao) pthread_cond_wait(&g3_v.co, &g3_v.mu); g3vn *v = g3_v.vao; g3_v.vao = v->ke; int dot = g3_v.dot; g3_v.lam = v->cho + 1; pthread_mutex_unlock(&g3_v.mu); int h1 = v->mot ? v->h : v->h / 2; if (v->loai == 2) nv_hq_doi(v->px, v->w, h1, v->mot, &v->Q); else if (v->loai) nv_canh_dung(v->cho, v->px, v->w, h1, v->k, v->gx, v->gy, v->mot, &v->C); else { nv_dung(v->px, v->w, v->k, v->mot ? 2 : 0, &v->T); nv_san(&v->T); } v->xong = 1; free(v->px); v->px = 0; pthread_mutex_lock(&g3_v.mu); g3_v.lam = 0; if (dot != g3_v.dot) { pthread_mutex_unlock(&g3_v.mu); g3_vn_bo(v); continue; } v->ke = 0; g3vn **q = &g3_v.ra; while (*q) q = &(*q)->ke; *q = v; pthread_mutex_unlock(&g3_v.mu); } return 0; }
/* Java dua hinh: loai 0 = tam 8 o, 1 = canh, 2 = hao quang (moi hinh: nua tren nen trang, nua duoi nen den) */
static void g3_nhan_hinh(int cho, int loai, const uint32_t *p, int w, int h, int k, float gx, float gy, int mot) {
    if (cho < 0 || cho >= NV_CHO || k < 1 || h < 2) return; if (loai == 0 && (w < NV_OTONG * k || h < (mot ? 1 : 2) * NV_OCAO * k)) return;
#ifdef J2N_G3THU
    if (g3_ghi_hinh(cho, loai | mot << 4, p, w, h, k, gx, gy)) return;
#endif
    g3vn *v = (g3vn *)calloc(1, sizeof *v); v->cho = cho; v->loai = loai; v->w = w; v->h = h; v->k = k; v->mot = mot; v->gx = gx; v->gy = gy; v->px = (uint32_t *)malloc((size_t)w * h * 4); if (!v->px) { free(v); return; } memcpy(v->px, p, (size_t)w * h * 4);
    pthread_mutex_lock(&g3_v.mu); if (loai == 0 && gx > 0) g3_an[cho] = 1; if (!g3_v.mo) { pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 20); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED); g3_v.mo = pthread_create(&t, &at, g3_vn_luong, 0) == 0; pthread_attr_destroy(&at); }
    /* hinh cu cung loai cua nguoi nay con nam cho: bo ; hao quang (nhe, can deu) chen len dau hang */
    for (int l = 0; l < (loai == 2 ? 2 : 1); l++) { g3vn **q = l ? &g3_v.ra : &g3_v.vao; while (*q) { if ((*q)->cho == cho && (*q)->loai == loai && !(*q)->C.tex) { g3vn *o = *q; *q = o->ke; g3_vn_bo(o); } else q = &(*q)->ke; } }
    if (loai == 2) { v->ke = g3_v.vao; g3_v.vao = v; } else { g3vn **q = &g3_v.vao; while (*q) q = &(*q)->ke; *q = v; } pthread_cond_signal(&g3_v.co); pthread_mutex_unlock(&g3_v.mu);
}
/* luong ve, ngu canh GL dang mo. Moi khung CHI 1 viec nang (luoi 1 nguoi, hoac 1 dai hinh canh) va 1 hinh hao quang: nguoi moi vao khong lam khung ve khung lai */
static void g3_len_hinh(void) {
    int nang = 0, hq = 0; for (int l = 0; l < 3; l++) {
        pthread_mutex_lock(&g3_v.mu); g3vn **q = &g3_v.ra, *v; while ((v = *q) && (v->loai < 2 ? nang : hq || !g3_nv[v->cho].co && v->ke)) q = &v->ke; if (v && v->loai == 1 && !g3_nv[v->cho].co) { /* nguoi chua len ma canh da xong: tim luoi nguoi truoc */ g3vn **r = &g3_v.ra; while (*r && (*r)->loai) r = &(*r)->ke; if (*r) { q = r; v = *r; } else v = 0; } if (v && v->loai == 2 && !g3_nv[v->cho].co) v = 0; if (v) *q = v->ke; pthread_mutex_unlock(&g3_v.mu); if (!v) break;
        if (v->loai == 0) { nang = 1; nvgpu *g = &g3_nv[v->cho]; int moi = v->gx > 0; if ((moi || v->gy <= 0) && g->tcanh) { glDeleteTextures(1, &g->tcanh); g->tcanh = 0; g->canh = 0; } if (moi && g->thq) { glDeleteTextures(1, &g->thq); g->thq = 0; } nvgpu cu = *g; g->tcanh = 0; g->thq = 0; nv_len_gpu(v->cho, &v->T); g3_an[v->cho] = 0; if (moi) g3_q[v->cho].co = 0; /* giu canh, hao quang dang co */ g->canh = cu.canh; g->tcanh = cu.tcanh; memcpy(g->gcanh, cu.gcanh, sizeof cu.gcanh); memcpy(g->hatx, cu.hatx, sizeof cu.hatx); memcpy(g->hatm, cu.hatm, sizeof cu.hatm); g->nhat = cu.nhat; g->thq = cu.thq; memcpy(g->ghq, cu.ghq, sizeof cu.ghq); memcpy(g->hqc, cu.hqc, sizeof cu.hqc); g->whq = cu.whq; g->hhq = cu.hhq; }
        else if (v->loai == 1) { nang = 1; if (!nv_canh_len(v->cho, &v->C)) { pthread_mutex_lock(&g3_v.mu); v->ke = g3_v.ra; g3_v.ra = v; pthread_mutex_unlock(&g3_v.mu); continue; } }
        else { hq = 1; nv_hq_len(v->cho, &v->Q, v->k, v->gx, v->gy); }
        g3_vn_bo(v); }
}
static void g3_bo_hinh(int gl) { pthread_mutex_lock(&g3_v.mu); g3_v.dot++; for (int l = 0; l < 2; l++) { g3vn **q = l ? &g3_v.ra : &g3_v.vao; while (*q) { g3vn *o = *q; *q = o->ke; if (gl && o->C.tex) glDeleteTextures(1, &o->C.tex); g3_vn_bo(o); } } pthread_mutex_unlock(&g3_v.mu); }
/* ------------------------------------------------------------------ khung ve + muc dep */
static int g3_co_mat;          /* mat ve GL dang mo tren man: moi khung (ke ca man nap) deu di qua g3_trinh */
static struct { GLuint fbm, cm, dm, fb, tex, hud[2], ct; GLint uh, ut, up; int w, h, ms, mrt, hw, hh, ke, kieu[2], kc; uint64_t *o[2], *dl[2]; GLsync cho[2]; } g3_k;          /* hud: 2 tam thay phien (tam vua ve khung truoc co the GPU con doc: ghi de vao la phai cho hoac chep ca tam) ; o: dau cua tung o 128 x 64 dang nam trong tam (0 = trong) */
static int g3_muc_ = -1, g3_nhe_tay = -1, g3_muc_tay = -1, g3_co3d, g3_vx, g3_vy, g3_vw, g3_vh; static float g3_msv; static uint32_t g3_phu;          /* g3_phu: man mo phu ca man hinh khung nay (argb), ve bang GPU */
/* moi muc: so dong cua canh, khu rang cua, do day co, nhan cu ly doi mo hinh gon, tam xa */
static const struct { short dong; signed char ms; float co, lod, xa; } G3_MUC[6] = {{480, 2, .12f, .45f, .55f}, {560, 2, .24f, .52f, .7f}, {660, 2, .42f, .66f, .85f}, {760, 4, .62f, .80f, 1}, {900, 4, .85f, .95f, 1}, {1080, 4, 1, 1.10f, 1}};
static int g3_ti = 100;          /* co khung ve bang bao nhieu phan tram co cua muc (60..100): thu phong tung nac nhanh, khong phai tao lai khung */
static int g3_nk = 1;            /* 1 = 60 khung / giay, 2 = 30 khung / giay deu tam tap (may khong giu noi 60: deu 30 de chiu hon 35 - 50 that thuong) */
static struct { double luc, len; int n, tre, cham, nang, yen, doi, tran, vua; float tb; } g3_d;
static void g3_dat_muc(int m) { g3_muc_ = m < 0 ? 0 : m > 5 ? 5 : m; G.kCo = G3_MUC[g3_muc_].co; G.kLod = G3_MUC[g3_muc_].lod; G.coMoi = 1; g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = 0; g3_d.tb = 0; }
static int g3_so_sau(const char *r, const char *ten) { const char *a = strstr(r, ten); if (!a) return -1; a += strlen(ten); while (*a && (*a < '0' || *a > '9')) a++; return atoi(a); }
/* doan muc dau theo ten chip ; sau do g3_do_may tu chinh theo toc do that */
static int g3_muc_chip(const char *r) {
    int v; if (!r) return 2; if (strstr(r, "llvmpipe") || strstr(r, "SwiftShader") || strstr(r, "oftware") || strstr(r, "softpipe")) return 0;
    if (strstr(r, "Apple A")) { v = g3_so_sau(r, "Apple A"); return v >= 17 ? 5 : v >= 14 ? 4 : v >= 12 ? 3 : v >= 10 ? 2 : 1; } if (strstr(r, "Apple")) return 5;
    if ((v = g3_so_sau(r, "Adreno")) >= 0) return v >= 820 || v >= 730 && v < 800 ? 5 : v >= 800 ? 4 : v >= 720 ? 4 : v >= 710 ? 3 : v >= 700 ? 1 : v >= 650 ? 4 : v >= 630 ? 3 : v >= 616 ? 2 : v >= 600 ? 1 : v >= 530 ? 2 : v >= 512 ? 1 : 0;
    if (strstr(r, "Immortalis") || strstr(r, "Mali-G1-") || strstr(r, "Mali G1-")) return 5; if ((v = g3_so_sau(r, "Mali-G")) >= 0) return v >= 710 ? 5 : v >= 610 ? 4 : v >= 300 ? 1 : v >= 76 && v < 100 ? 4 : v == 68 || v >= 71 ? 3 : v == 57 ? 2 : v >= 51 ? 1 : 0;
    if (strstr(r, "Mali")) return 0; if (strstr(r, "Xclipse")) return 4; if (strstr(r, "PowerVR")) return strstr(r, "DX") ? 4 : strstr(r, "BX") ? 2 : 0; return 2;
}
/* nho muc da chinh xong cho lan sau vao la muot ngay (ca khi tat app) */
static void g3_ten_muc(char *p, size_t n) { snprintf(p, n, "%s/ct_muc.txt", g3_noi()); }
static int g3_muc_doc(int *ti, int *nk) { char p[600]; g3_ten_muc(p, sizeof p); FILE *f = fopen(p, "r"); int m = -1, a = 100, b = 1; if (!f) return -1; if (fscanf(f, "78 %d %d %d", &m, &a, &b) != 3 || m < 0 || m > 5) m = -1; fclose(f); if (ti) *ti = a < 60 ? 60 : a > 100 ? 100 : a; if (nk) *nk = b == 2 ? 2 : 1; return m; }
static void g3_muc_ghi(void) { if (g3_muc_ < 0 || g3_muc_tay >= 0 || getenv("J2N_G3MUC")) return; char p[600]; g3_ten_muc(p, sizeof p); FILE *f = fopen(p, "w"); if (f) { fprintf(f, "78 %d %d %d\n", g3_muc_, g3_ti, g3_nk); fclose(f); } }
static void g3_muc_dau(void) { const char *r = (const char *)glGetString(GL_RENDERER); int m = g3_muc_chip(r), ti = 100, nk = 1, cu = g3_muc_doc(&ti, &nk); char b[240]; snprintf(b, sizeof b, "[3d] may ve %s: muc %d, lan truoc %d (%d%%, nhip %d)", r ? r : "?", m, cu, ti, nk); plat_log(b); g3_ti = 100; g3_nk = 1; if (cu >= 0) { m = cu; g3_ti = ti; g3_nk = nk; } if (getenv("J2N_G3MUC")) m = atoi(getenv("J2N_G3MUC")); if (g3_muc_tay >= 0) m = g3_muc_tay; memset(&g3_d, 0, sizeof g3_d); g3_d.tran = 5; g3_d.doi = 700; g3_dat_muc(m); }
static const char G3_GHEP_V[] = "out vec2 v;void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));v=p;gl_Position=vec4(p*2.-1.,0.,1.);}\n";
static const char G3_GHEP_F[] = "in vec2 v;out vec4 o;uniform sampler2D tA;uniform sampler2D tN;uniform vec4 vg;uniform vec4 tl;uniform vec4 ph;\n"
/* tl: canh chi nam trong 1 goc cua khung ve (co khung thu phong theo suc may) ; ph: man mo phu ca man */
"void main(){vec4 h=texture(tN,vec2(v.x,1.-v.y));vec2 u=(vec2(v.x,v.y)-vg.xy)*vg.zw;vec3 c=vec3(0.);if(u.x>=0.&&u.y>=0.&&u.x<=1.&&u.y<=1.)c=texture(tA,min(u*tl.xy,tl.zw)).rgb;vec3 r=h.rgb+c*(1.-h.a);o=vec4(mix(r,ph.rgb,ph.a),1.);}\n";
/* Android: khu rang cua ngay trong o nho cua GPU (EXT_multisampled_render_to_texture), khong phai ghi 4 lan so diem ra bo nho roi gop lai - may tam trung nhe di rat nhieu */
#if !defined(__APPLE__)
typedef void (*g3_frb)(GLenum, GLsizei, GLenum, GLsizei, GLsizei); typedef void (*g3_fft)(GLenum, GLenum, GLenum, GLuint, GLint, GLsizei); static g3_frb g3_rbm; static g3_fft g3_ftm;
static int g3_co_mrt(void) { static int r = -1; if (r < 0) { const char *e = (const char *)glGetString(GL_EXTENSIONS); r = 0; if (e && strstr(e, "GL_EXT_multisampled_render_to_texture") && !getenv("J2N_G3KMRT")) { g3_rbm = (g3_frb)eglGetProcAddress("glRenderbufferStorageMultisampleEXT"); g3_ftm = (g3_fft)eglGetProcAddress("glFramebufferTexture2DMultisampleEXT"); r = g3_rbm && g3_ftm; } plat_log(r ? "[3d] khu rang cua trong o nho: co" : "[3d] khu rang cua trong o nho: khong"); } return r; }
#else
static int g3_co_mrt(void) { return 0; }
#endif
static int g3_khung_san(int w, int h, int ms) {          /* khung ve canh w x h, khu rang cua ms lan */
    if (g3_k.fb && g3_k.w == w && g3_k.h == h && g3_k.ms == ms) return 1; if (!g3_k.fb) { glGenFramebuffers(1, &g3_k.fbm); glGenFramebuffers(1, &g3_k.fb); } else { if (g3_k.cm) glDeleteRenderbuffers(1, &g3_k.cm); glDeleteRenderbuffers(1, &g3_k.dm); glDeleteTextures(1, &g3_k.tex); g3_k.cm = 0; } GLint mx = 0; glGetIntegerv(GL_MAX_SAMPLES, &mx); int s = ms > mx ? mx : ms;
    glGenTextures(1, &g3_k.tex); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, g3_k.tex); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, w, h); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); g3_k.mrt = 0; static int hong;
#if !defined(__APPLE__)
    if (s > 1 && !hong && g3_co_mrt()) {
        glGenRenderbuffers(1, &g3_k.dm); glBindRenderbuffer(GL_RENDERBUFFER, g3_k.dm); g3_rbm(GL_RENDERBUFFER, s, GL_DEPTH_COMPONENT24, w, h); glBindFramebuffer(GL_FRAMEBUFFER, g3_k.fbm); g3_ftm(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g3_k.tex, 0, s); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g3_k.dm);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE && glGetError() == 0) { g3_k.mrt = 1; g3_k.w = w; g3_k.h = h; g3_k.ms = ms; return 1; }
        hong = 1; plat_log("[3d] khu rang cua trong o nho: may khong chiu, ve cach thuong"); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0); glDeleteRenderbuffers(1, &g3_k.dm); while (glGetError()) {} }
#endif
    (void)hong; glGenRenderbuffers(1, &g3_k.cm); glBindRenderbuffer(GL_RENDERBUFFER, g3_k.cm); glRenderbufferStorageMultisample(GL_RENDERBUFFER, s, GL_RGBA8, w, h); glGenRenderbuffers(1, &g3_k.dm); glBindRenderbuffer(GL_RENDERBUFFER, g3_k.dm); glRenderbufferStorageMultisample(GL_RENDERBUFFER, s, GL_DEPTH_COMPONENT24, w, h); glBindFramebuffer(GL_FRAMEBUFFER, g3_k.fbm); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, g3_k.cm); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g3_k.dm); if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    glBindFramebuffer(GL_FRAMEBUFFER, g3_k.fb); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g3_k.tex, 0); if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0; g3_k.w = w; g3_k.h = h; g3_k.ms = ms; return 1;
}
static void g3_bao_muc(const char *vi) { char b[160]; snprintf(b, sizeof b, "[3d] %s: muc %d, co ve %d%%, %d khung / giay (khung tb %.1f ms)", vi, g3_muc_, g3_ti, g3_nk == 2 ? 30 : 60, g3_d.tb); plat_log(b); }
/* tu chinh theo suc may, xet moi ~20 khung (1/3 giay):
 *   khung hay tre -> GPU duoi thi thu nho khung ve truoc (khong thay ro, khong khung), het muc thu nho hoac CPU duoi thi ha 1 muc (it nguoi min, it co, it bong), xuong het ma van tre thi khoa deu 30 khung / giay
 *   muot lien tuc ~12 giay -> thu len 1 nac ; len ma lai tre thi quay ve va doi lau gap doi moi thu lai */
static void g3_ha(int manh, int gpu) {
    if (g3_d.vua) { g3_d.doi = g3_d.doi * 2 > 9000 ? 9000 : g3_d.doi * 2; g3_d.vua = 0; } g3_d.yen = 0;
    if (gpu && g3_ti > 60) { g3_ti -= manh ? 20 : 10; if (g3_ti < 60) g3_ti = 60; g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = 0; } else if (g3_muc_ > 0) { g3_dat_muc(g3_muc_ - 1); g3_ti = g3_ti + 15 > 100 ? 100 : g3_ti + 15; } else if (g3_nk == 1) { g3_nk = 2; g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = 0; } else if (g3_ti > 60) { g3_ti -= 10; g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = 0; } else { g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = 0; return; } g3_bao_muc("may nang");
}
static void g3_do_may(void) {
    double nay = c3_gio(), d = nay - g3_d.luc; g3_d.luc = nay; int tre = 0;
    /* hang rao GPU: khung vua roi ve xong chua (de biet GPU co duoi khong) ; chi doi khung TRUOC NUA, de CPU va GPU lam goi dau nhau */
    GLsync *moi = &g3_k.cho[g3_k.kc ^ 1], *cu = &g3_k.cho[g3_k.kc]; if (*moi) tre = glClientWaitSync(*moi, 0, 0) == GL_TIMEOUT_EXPIRED; if (*cu) { if (glClientWaitSync(*cu, 0, 0) == GL_TIMEOUT_EXPIRED) glClientWaitSync(*cu, GL_SYNC_FLUSH_COMMANDS_BIT, 60000000); glDeleteSync(*cu); *cu = 0; }
    if (g3_muc_tay >= 0 || d > 260 || d <= 0) return; double B = 16.7 * g3_nk; int cham = d > B * 1.28 + 1.5; g3_d.n++; g3_d.cham += cham; g3_d.tre += cham && tre; g3_d.nang += d > B * 2.4; g3_d.tb += ((float)d - g3_d.tb) * (g3_d.n < 8 ? .5f : .1f);
    if (g3_d.nang >= 4 && g3_d.n >= 5) { g3_ha(1, g3_d.tre * 2 >= g3_d.cham); return; } if (g3_d.n < 20) return;
    int n = g3_d.n, c = g3_d.cham, g = g3_d.tre; g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = 0; if (c * 100 >= n * 28) { g3_ha(c * 100 > n * 65, g * 2 >= c); return; } if (c * 100 > n * 12) { g3_d.yen = 0; return; } g3_d.yen += n; if (g3_d.vua && g3_d.yen > 260) g3_d.vua = 0;
    if (g3_d.yen < g3_d.doi / g3_nk) return; g3_d.yen = 0; if (g3_nk == 2) { g3_nk = 1; g3_d.vua = 1; } else if (g3_ti < 100) { g3_ti = g3_ti + 10 > 100 ? 100 : g3_ti + 10; g3_d.vua = 1; } else if (g3_muc_ < 5) { g3_dat_muc(g3_muc_ + 1); g3_ti = 80; g3_d.vua = 1; } else return; g3_bao_muc("may ranh");
}
/* ve canh vao khung rieng ; (x0 y0 w h) vung nhin trong man 2D pw x ph. Tra 1 neu da ve (hoac app dang o nen: bo qua khung) */
static float g3_tlx = 1, g3_tly = 1;
static int g3_ve_canh(int32_t *a, int x0, int y0, int w, int h, int pw, int ph) {
    int sw, sh; unsigned dich; if (g3_a.tt != 2) return 0;
#ifdef G3_QUAY
    if (g3_quay_bo) { g3_may_nhin(1280, 590, c3_fl(a[4]), c3_fl(a[5]), c3_fl(a[6]), c3_fl(a[7]), c3_fl(a[8]), c3_fl(a[9]), c3_fl(a[10]), c3_fl(a[12]), c3_fl(a[13]), c3_fl(a[14])); g3_bat = 1; for (int i = 0; i < c3_nds2; i++) c3_viec_dang(0, i); g3_bat = 0; g3_co3d = 1; return 1; }
#endif
#ifdef J2N_G3THU
    if (g3_ghi_mo()) { int32_t *b = (int32_t *)c3_goc; if (b) g3_ghi_canh(b, c3_gocn, x0, y0, w, h, pw, ph); g3_may_nhin(w < h ? 480 : 480 * w / h, w < h ? 480 * h / w : 480, c3_fl(a[4]), c3_fl(a[5]), c3_fl(a[6]), c3_fl(a[7]), c3_fl(a[8]), c3_fl(a[9]), c3_fl(a[10]), c3_fl(a[12]), c3_fl(a[13]), c3_fl(a[14])); g3_co3d = 1; return 1; }
#endif
    if (!plat_gl_lay(&sw, &sh, &dich)) return 1; double t0 = c3_gio(); if (g3_muc_ < 0) g3_muc_dau(); g3_do_may(); g3_len_hinh();
    int H = G3_MUC[g3_muc_].dong, W, ngan = w < h ? w : h; float ts = (float)sh / ph; int that = (int)(ngan * ts); if (H > that) H = that; if (w < h) { W = H; H = (int)((int64_t)W * h / w); } else W = (int)((int64_t)H * w / h); W = W + 7 & ~7; H = H + 1 & ~1; if (W < 16 || H < 16 || !g3_khung_san(W, H, G3_MUC[g3_muc_].ms)) { g3_k.w = 0; if (g3_muc_ > 0) g3_dat_muc(g3_muc_ - 1); plat_gl_nha(); return 1; }
    int W0 = W, H0 = H; W = (W * g3_ti / 100 + 7) & ~7; H = (H * g3_ti / 100 + 1) & ~1; if (W > W0) W = W0; if (H > H0) H = H0; g3_tlx = (float)W / W0; g3_tly = (float)H / H0;          /* canh ve vao goc W x H cua khung W0 x H0 */
    { int gan = 0; for (int i = 0; i < c3_nds2; i++) { const c3vai *S = &c3_vai[c3_dsv[i]]; gan += S->loai >= 101 && S->xa < 26; } g3_dong_muc = g3_muc_ - (gan >= 13 ? 2 : gan >= 7 ? 1 : 0); if (g3_dong_muc < 0) g3_dong_muc = 0; g3_bong_thua = g3_muc_ >= 5 && gan < 7 ? 1 : g3_muc_ >= 2 ? 2 : 3; }          /* dong nguoi: chi vai nguoi gan nhat ve min */
    g3_canh(W, H, c3_fl(a[4]), c3_fl(a[5]), c3_fl(a[6]), c3_fl(a[7]), c3_fl(a[8]), c3_fl(a[9]), c3_fl(a[10]), c3_fl(a[12]), c3_fl(a[13]), c3_fl(a[14]), g3_k.fbm);
    { static const GLenum sau = GL_DEPTH_ATTACHMENT; glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &sau); }          /* bao bo do sau TRUOC khi doi khung: GPU dien thoai khoi ghi ~30 MB moi khung ra bo nho */
    if (!g3_k.mrt) { glBindFramebuffer(GL_READ_FRAMEBUFFER, g3_k.fbm); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g3_k.fb); glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST); static const GLenum bo[2] = {GL_COLOR_ATTACHMENT0, GL_DEPTH_ATTACHMENT}; glInvalidateFramebuffer(GL_READ_FRAMEBUFFER, 2, bo); } if (getenv("J2N_G3DUMP")) { uint8_t p[4]; glBindFramebuffer(GL_READ_FRAMEBUFFER, g3_k.fb); glReadPixels(W / 2, H / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p); fprintf(stderr, "[g3dump] %d %d %d %d, err %x, cam %.1f %.1f %.1f yaw %.2f fov %.2f cy %.1f\n", p[0], p[1], p[2], p[3], glGetError(), G.C[0], G.C[1], G.C[2], K.yaw, c3_fl(a[9]), K.cy); } glFlush(); g3_co3d = 1; g3_vx = x0; g3_vy = y0; g3_vw = w; g3_vh = h; g3_msv = (float)(c3_gio() - t0); if (getenv("J2N_G3LOG")) { static int d; if (d++ % 60 == 0) fprintf(stderr, "[g3] muc %d, %d x %d (%d%%, nhip %d), CPU %.1f ms, %d lenh, %d nghin tam giac, cham %d / %d, loi %x\n", g3_muc_, W, H, g3_ti, g3_nk, g3_msv, G.dem[0], G.dem[1] / 1000, g3_d.cham, g3_d.n, glGetError()); } plat_gl_nha(); (void)pw; return 1;
}
/* dau cua 1 o: 0 = o trong, khac nhau thi hinh trong o khac nhau (4 lan song song, moi lan 8 byte) */
static uint64_t g3_dau_o(const uint32_t *px, int w, int x0, int n, int y0, int y1) {
    uint64_t q = 0; for (int y = y0; y < y1 && !q; y++) { const uint32_t *p = px + (size_t)y * w + x0; int x = 0; for (; x + 2 <= n; x += 2) { uint64_t v; memcpy(&v, p + x, 8); q |= v; } if (x < n) q |= p[x]; } if (!q) return 0;
    const uint64_t K = 0x9E3779B97F4A7C15ull; uint64_t a[4] = {1, 2, 3, 4}; for (int y = y0; y < y1; y++) { const uint32_t *p = px + (size_t)y * w + x0; int x = 0; for (; x + 8 <= n; x += 8) { uint64_t v[4]; memcpy(v, p + x, 32); for (int i = 0; i < 4; i++) { a[i] = (a[i] ^ v[i]) * K; a[i] ^= a[i] >> 29; } } for (; x < n; x++) { a[x & 3] = (a[x & 3] ^ p[x]) * K; a[x & 3] ^= a[x & 3] >> 29; } }
    return (((a[0] * 3 ^ a[1]) * K ^ a[2]) * K ^ a[3]) | 1;
}
/* trinh bay: canh 3D + lop 2D (mau da nhan do trong). Chi dua len GPU nhung o 128 x 64 vua doi hinh. Tra 1 neu da day khung */
static int dl_xong(const uint32_t *px);
int g3_trinh(const uint32_t *px, int w, int h) {
    int ghi = dl_xong(px);          /* 1 = lop 2D da ghi lai (lopve.c): biet san o nao vua doi, khoi do ca man */
    int ba = g3_co3d; g3_co3d = 0; if (!ba && !g3_co_mat) return 0;
#ifdef J2N_G3THU
    if (g3_ghi_lop(px, w, h)) return 0;
#endif
    int sw, sh; unsigned dich; if (!plat_gl_lay(&sw, &sh, &dich)) return 1; glActiveTexture(GL_TEXTURE0); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); if (!ba) { g3_vx = g3_vy = 0; g3_vw = w; g3_vh = h; }
    if (!g3_k.ct) { const char *v[] = {G3_DAU, G3_GHEP_V}, *f[] = {G3_DAU, G3_GHEP_F}; GLuint A = g3_dich(GL_VERTEX_SHADER, v, 2, "ghep"), B = g3_dich(GL_FRAGMENT_SHADER, f, 2, "ghep"); g3_k.ct = glCreateProgram(); glAttachShader(g3_k.ct, A); glAttachShader(g3_k.ct, B); glLinkProgram(g3_k.ct); glUseProgram(g3_k.ct); glUniform1i(glGetUniformLocation(g3_k.ct, "tA"), 0); glUniform1i(glGetUniformLocation(g3_k.ct, "tN"), 1); g3_k.uh = glGetUniformLocation(g3_k.ct, "vg"); g3_k.ut = glGetUniformLocation(g3_k.ct, "tl"); g3_k.up = glGetUniformLocation(g3_k.ct, "ph"); }
    int ox = (w + 127) / 128, oy = (h + 63) / 64;
    if (!g3_k.hud[0] || g3_k.hw != w || g3_k.hh != h) for (int k = 0; k < 2; k++) {
        if (g3_k.hud[k]) glDeleteTextures(1, &g3_k.hud[k]); glGenTextures(1, &g3_k.hud[k]); glBindTexture(GL_TEXTURE_2D, g3_k.hud[k]); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, w, h); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_R, GL_BLUE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_RED); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        free(g3_k.o[k]); g3_k.o[k] = (uint64_t *)malloc((size_t)(ox * oy) * 8); g3_k.kieu[k] = 0; memset(g3_k.o[k], 255, (size_t)(ox * oy) * 8); g3_k.hw = w; g3_k.hh = h; }
    GLuint hud = g3_k.hud[g3_k.ke]; uint64_t *dau = g3_k.o[g3_k.ke]; int kt = g3_k.ke; g3_k.ke ^= 1; glBindTexture(GL_TEXTURE_2D, hud); glPixelStorei(GL_UNPACK_ROW_LENGTH, w); int nd = 0;
    if (ghi) {
        if (!g3_k.dl[kt]) g3_k.dl[kt] = (uint64_t *)malloc(DL_NO * 8); uint64_t *q = g3_k.dl[kt]; if (g3_k.kieu[kt] != 1 + dl_k * 4096 + dl_ow) { memset(q, 255, DL_NO * 8); g3_k.kieu[kt] = 1 + dl_k * 4096 + dl_ow; } int a = DL_OW * dl_k, b = DL_OH * dl_k;
        for (int j = 0; j < dl_oh; j++) { int d0 = -1, y0 = j * b, y1 = y0 + b > h ? h : y0 + b; for (int i = 0; i <= dl_ow; i++) { int t = j * dl_ow + i, can = i < dl_ow && q[t] != dl_moi[t]; if (can) { q[t] = dl_moi[t]; if (d0 < 0) d0 = i; nd++; } else if (d0 >= 0) { int x0 = d0 * a, x1 = i * a > w ? w : i * a; glTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x1 - x0, y1 - y0, GL_RGBA, GL_UNSIGNED_BYTE, px + (size_t)y0 * w + x0); d0 = -1; } } }
    } else { if (g3_k.kieu[kt]) { memset(dau, 255, (size_t)(ox * oy) * 8); g3_k.kieu[kt] = 0; }
    for (int j = 0; j < oy; j++) { int y1 = j * 64 + 64 > h ? h : j * 64 + 64, d0 = -1; for (int i = 0; i <= ox; i++) { int can = 0; if (i < ox) { int x0 = i * 128; uint64_t b = g3_dau_o(px, w, x0, x0 + 128 > w ? w - x0 : 128, j * 64, y1); can = b != dau[j * ox + i]; dau[j * ox + i] = b; }
            if (can) { if (d0 < 0) d0 = i; nd++; } else if (d0 >= 0) { int x0 = d0 * 128, x1 = i * 128 > w ? w : i * 128; glTexSubImage2D(GL_TEXTURE_2D, 0, x0, j * 64, x1 - x0, y1 - j * 64, GL_RGBA, GL_UNSIGNED_BYTE, px + (size_t)j * 64 * w + x0); d0 = -1; } } } } glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (getenv("J2N_G3LOG")) { static int d, tong; tong += nd; if (++d % 60 == 0) { fprintf(stderr, "[g3] lop 2D %d x %d: dua len GPU %d / %d o moi khung\n", w, h, tong / 60, ox * oy); tong = 0; } }
    glBindFramebuffer(GL_FRAMEBUFFER, dich); glViewport(0, 0, sw, sh); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glUseProgram(g3_k.ct); float vg[4] = {(float)g3_vx / w, 1 - (float)(g3_vy + g3_vh) / h, (float)w / g3_vw, (float)h / g3_vh}; glUniform4fv(g3_k.uh, 1, vg); { float tl[4] = {g3_tlx, g3_tly, g3_tlx - .5f / (g3_k.w > 0 ? g3_k.w : 1), g3_tly - .5f / (g3_k.h > 0 ? g3_k.h : 1)}, p[4] = {(g3_phu >> 16 & 255) / 255.0f, (g3_phu >> 8 & 255) / 255.0f, (g3_phu & 255) / 255.0f, (g3_phu >> 24) / 255.0f}; glUniform4fv(g3_k.ut, 1, tl); glUniform4fv(g3_k.up, 1, p); g3_phu = 0; } g3_gan(0, GL_TEXTURE_2D, ba ? g3_k.tex : hud); g3_gan(1, GL_TEXTURE_2D, hud); if (!G.trongVao) glGenVertexArrays(1, &G.trongVao); glBindVertexArray(G.trongVao); glDrawArrays(GL_TRIANGLES, 0, 3); glBindVertexArray(0); if (ba) { if (g3_k.cho[g3_k.kc]) glDeleteSync(g3_k.cho[g3_k.kc]); g3_k.cho[g3_k.kc] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0); g3_k.kc ^= 1; }
#ifdef G3_TT
    g3_chup_anh(dich, sw, sh);
#endif
    plat_gl_xong(); (void)nd; return 1;
}
/* tra het do cua g3.c, g3nv.c, g3ct.c */
static void g3_don_het(void) {
    for (int i = 0; i < G3_NTX; i++) if (g3_tx[i].id) glDeleteTextures(1, &g3_tx[i].id); memset(g3_tx, 0, sizeof g3_tx); for (int i = 0; i < G3_NMH; i++) if (g3_mh[i].vao) { glDeleteVertexArrays(1, &g3_mh[i].vao); glDeleteBuffers(1, &g3_mh[i].vb); glDeleteBuffers(1, &g3_mh[i].ib); } memset(g3_mh, 0, sizeof g3_mh); for (int i = 0; i < CT_HET2; i++) if (g3_ct[i].id) glDeleteProgram(g3_ct[i].id); memset(g3_ct, 0, sizeof g3_ct);
    for (int i = 0; i < 3; i++) if (G.bongFB[i]) { glDeleteFramebuffers(1, &G.bongFB[i]); glDeleteTextures(1, &G.bongT[i]); } GLuint b[] = {G.ubo, G.ban, G.datVB, G.datIB, G.nuocVB, G.nuocIB, G.coI[0], G.coI[1], G.coB4[0], G.coB4[1], G.coB4[2], G.coB4[3], g3_canhVB, g3_canhIB, g3_huVB, g3_huIB, g3_maVB}, v[] = {G.datVao, G.nuocVao, G.trongVao, G.coVao[0], G.coVao[1], g3_canhVao, g3_huVao, g3_maVao}; glDeleteBuffers((GLsizei)(sizeof b / sizeof b[0]), b); glDeleteVertexArrays((GLsizei)(sizeof v / sizeof v[0]), v); g3_canhVB = g3_canhIB = g3_huVB = g3_huIB = g3_maVB = g3_canhVao = g3_huVao = g3_maVao = 0;
    for (int i = 0; i < 4; i++) if (g3_su[i].vao) { glDeleteVertexArrays(1, &g3_su[i].vao); glDeleteBuffers(1, &g3_su[i].vb); glDeleteBuffers(1, &g3_su[i].ib); } memset(g3_su, 0, sizeof g3_su); for (int i = 0; i < C3_NNV; i++) if (g3_bo_[i].vao) { glDeleteVertexArrays(1, &g3_bo_[i].vao); glDeleteBuffers(1, &g3_bo_[i].vb); glDeleteBuffers(1, &g3_bo_[i].ib); } memset(g3_bo_, 0, sizeof g3_bo_); for (int i = 0; i < C3_NTEX; i++) if (g3_ht[i]) glDeleteTextures(1, &g3_ht[i]); memset(g3_ht, 0, sizeof g3_ht); g3_dc = 0;
    free(g3_co); free(g3_mauco); free(g3_vat); free(g3_ov); g3_co = g3_mauco = 0; g3_vat = 0; g3_ov = 0; g3_nvat = 0; g3_nap_i = 0; memset(&G, 0, sizeof G);
}
/* app dang o nen, khong vao duoc ngu canh GL ma ngu canh sap bi huy: chi quen ten, khong xoa tung mon */
static void g3_quen_het(void) {
    memset(g3_nv, 0, sizeof g3_nv); memset(g3_tx, 0, sizeof g3_tx); memset(g3_mh, 0, sizeof g3_mh); memset(g3_ct, 0, sizeof g3_ct); memset(g3_su, 0, sizeof g3_su); memset(g3_bo_, 0, sizeof g3_bo_); memset(g3_ht, 0, sizeof g3_ht); g3_dc = 0; g3_canhVB = g3_canhIB = g3_huVB = g3_huIB = g3_maVB = g3_canhVao = g3_huVao = g3_maVao = 0;
    free(g3_co); free(g3_mauco); free(g3_vat); free(g3_ov); g3_co = g3_mauco = 0; g3_vat = 0; g3_ov = 0; g3_nvat = 0; g3_nap_i = 0; memset(&G, 0, sizeof G);
}
/* bo het khoi GPU (roi man) */
static void g3_bo_het(void) {
    g3_co3d = 0; if (!g3_a.tt) g3_bo_hinh(0); if (g3_a.tt) { int w, h; unsigned d; int coGl = plat_gl_lay(&w, &h, &d); g3_bo_hinh(coGl); if (coGl) { for (int i = 0; i < NV_CHO; i++) nv_bo_gpu(&g3_nv[i]); g3_don_het(); if (g3_k.fb) { glDeleteFramebuffers(1, &g3_k.fbm); glDeleteFramebuffers(1, &g3_k.fb); if (g3_k.cm) glDeleteRenderbuffers(1, &g3_k.cm); glDeleteRenderbuffers(1, &g3_k.dm); glDeleteTextures(1, &g3_k.tex); } for (int i = 0; i < 2; i++) if (g3_k.hud[i]) glDeleteTextures(1, &g3_k.hud[i]); if (g3_k.ct) glDeleteProgram(g3_k.ct); for (int i = 0; i < 2; i++) if (g3_k.cho[i]) glDeleteSync(g3_k.cho[i]); glFinish(); plat_gl_nha(); } else g3_quen_het(); free(g3_k.o[0]); free(g3_k.o[1]); free(g3_k.dl[0]); free(g3_k.dl[1]); memset(&g3_k, 0, sizeof g3_k); }
    if (g3_a.g) munmap((void *)(uintptr_t)g3_a.g, g3_a.n); if (g3_a.fd > 0) close(g3_a.fd); memset(&g3_a, 0, sizeof g3_a); g3_giai_xong(); g3_muc_ghi(); g3_muc_ = -1; g3_phu = 0; memset(g3_q, 0, sizeof g3_q); c3_gon = 0; g3_co_mat = 0; plat_gl_bat(0);
}
static int g3_nap_app(uint32_t ma) {
    if (g3_a.tt == 2) return 1000; if (g3_a.tt < 0) return -1; int b = plat_gl_bat(1); if (b < 0) { g3_a.tt = -1; plat_gl_bat(0); return -1; } if (!b) return 0; g3_co_mat = 1; c3_gon = 1; if (!g3_a.g) { char p[600]; struct stat st; g3_ten(p, sizeof p, ".dat", ma); int fd = open(p, O_RDONLY); g3_kin = ma; if (fd < 0) { g3_ten(p, sizeof p, ".goi", ma); fd = open(p, O_RDONLY); g3_kin = 0; } if (fd < 0 || fstat(fd, &st) != 0 || st.st_size < 1000) { if (fd >= 0) close(fd); return -1; } void *g = mmap(0, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0); if (g == MAP_FAILED) { close(fd); return -1; } g3_a.g = (const uint8_t *)g; g3_a.n = (size_t)st.st_size; g3_a.fd = fd; g3_a.ma = ma; g3_a.tt = 1; g3_tep_nap(ma); }
    int w, h; unsigned d; if (!plat_gl_lay(&w, &h, &d)) return 1; G.a2c = 1; if (!g3_nap_i) { int yeu = g3_muc_chip((const char *)glGetString(GL_RENDERER)) <= 2, cu = g3_muc_doc(0, 0); if (cu >= 0 && cu <= 1) yeu = 1; const char *ep = getenv("J2N_G3MUC"); if (ep) yeu = atoi(ep) <= 1; if (getenv("J2N_G3NHE")) yeu = atoi(getenv("J2N_G3NHE")); if (g3_nhe_tay >= 0) yeu = g3_nhe_tay; G.nhe = yeu; g3_bm = yeu ? 1024 : 2048; } int r = g3_nap_tiep(g3_a.g, g3_a.n, g3_gio() + .012); if (r == 1000) { g3_mac_dinh(); if (g3_len_dong()) { g3_a.tt = 2; munmap((void *)(uintptr_t)g3_a.g, g3_a.n); close(g3_a.fd); g3_a.g = 0; g3_a.fd = 0; memcpy(c3_h, g3_h, sizeof c3_h); } else r = c3_mh[C3_SUNG].nv && c3_ng[2].nv ? -1 : 995; } GLenum loi = g3_het ? GL_OUT_OF_MEMORY : glGetError(); g3_het = 0; if (loi == GL_OUT_OF_MEMORY || r < 0) { { char b[600]; snprintf(b, sizeof b, "[3d] nap hong: %.500s (%x)", g3_loi, loi); plat_log(b); } if (r < 0 && !g3_loi[0]) { char p[600]; g3_ten(p, sizeof p, ".goi", ma); unlink(p); g3_ten(p, sizeof p, ".dat", ma); unlink(p); } plat_gl_nha(); g3_bo_het(); g3_a.tt = -1; return -1; } plat_gl_nha(); return r;
}
static int g3_co_hinh(int t) { return t >= 0 && t < C3_NTEX && g3_ht[t] != 0; }
static int g3_san(void) { return g3_a.tt == 2; }
static int g3_nhip(void) { return g3_nk; }          /* moi may nhip quet ve 1 khung (Java hen gio theo) */
/* lenh 5..8 */
/* nguoi 3D (ca canh) cua o hinh nay da dung xong va len GPU chua */
static int g3_da_dung(int cho) {
    if (cho < 0 || cho >= NV_CHO) return 1;
#ifdef J2N_G3THU
    if (g3_gf) return 1;
#endif
    pthread_mutex_lock(&g3_v.mu); int con = g3_an[cho] || !g3_nv[cho].co || g3_v.lam == cho + 1; for (int l = 0; l < 2; l++) for (g3vn *o = l ? g3_v.ra : g3_v.vao; o; o = o->ke) con |= o->cho == cho && o->loai < 2; pthread_mutex_unlock(&g3_v.mu); return !con;
}
static int g3_lenh_phu(int32_t *a, int n) {
    if (a[0] == 5) { uint32_t ma = (uint32_t)a[2]; int so = a[3]; long co = a[4]; int duoc = plat_gl_co() && g3_a.tt >= 0; a[0] = duoc; a[1] = duoc && g3_co_goi(ma) ? (int32_t)ma : 0; a[2] = 0; if (a[1]) { g3_tep_nap(ma); a[2] = g3_tt.ma == ma ? g3_tt.n : 0; } if (duoc && !a[1] && ma && so > 0 && n >= 5 + (so + 31) / 32) { memset(a + 4, 0, (size_t)(so + 31) / 32 * 4); if (g3_tai_mo(ma, so, co)) { a[2] = g3_t.xong; memcpy(a + 4, g3_t.bit, (size_t)(so + 7) / 8); } else a[2] = -1; } return duoc; }
    if (a[0] == 9) return a[0] = g3_da_dung(a[1]); if (a[0] == 12) return a[0] = n >= 6 ? g3_chep(a, n) : -1; 
    if (a[0] == 6) return a[0] = g3_nap_app((uint32_t)a[1]); if (a[0] == 7) return a[0] = g3_tai_ghi(a, n); if (a[0] == 8) { if (a[1] >= -1 && a[1] <= 5) { g3_muc_tay = a[1]; if (g3_muc_ >= 0 && a[1] >= 0) g3_dat_muc(a[1]); } a[1] = g3_muc_; return 1; } return 0;
}
#ifdef G3_TT
#include "g3tt.c"
#endif
