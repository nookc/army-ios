/* khoma.c - ban 78 (quan tri 28/12 17:20: "tai ve nen thanh dang ma hoa o document, dung de lo item"): kho hinh mon do tai tu may chu, 1 tep kho.dat duy nhat trong thu muc
 * du lieu cua app. Gop vao cuoi io.c (dung chung vung khoa nap luc phat hanh).
 * Nen: hinh da la PNG (nen san), khong nen them. Ma hoa ChaCha20, khoa = tron (khoa cua app, ma rieng cua may, 16 byte ngau nhien cua tep): mo tep ra khong thay hinh, khong thay ma mon ; chep sang may khac khong doc duoc.
 * Tep: dau 32 byte { "AVKH" 1, muoi 16, thu 8 } roi tung ban ghi noi duoi nhau: dau 24 byte (ma, do dai, crc32, ngay dung gan nhat, dau kiem) + du lieu, tat ca ma hoa, so dung
 * 1 lan = vi tri ban ghi trong tep. Muc luc dung lai bang cach doc cac dau ban ghi luc mo. Ban ghi hong giua chung (app bi tat luc dang ghi) thi cat tep o do.
 * Lenh tu Java (Graphics.drawRGB(int[], 0x4B480000, ...)), ket qua o a[0]:
 *   1 mo: a[1] = so hieu cach ve (doi thi bo het)   -> a[1] so hinh, a[2] KB      2 co khong: a[1] ma -> a[2] do dai
 *   3 doc: a[1] ma -> a[2] do dai, a[3] crc, a[4..] du lieu      4 ghi: a[1] ma, a[2] do dai, a[4..] du lieu -> 1 da ghi, 2 von da co y het ; a[3] crc      5 bo: a[1] ma */
#define KH_TOI_DA (260LL << 20)         /* ca tep toi da ; vuot thi bo hinh lau khong dung nhat */
#define KH_DAU 32
#define KH_BG 24
static char kh_may[96] = "pc";
/* nen tang dat ma rieng cua may (identifierForVendor / ANDROID_ID) TRUOC khi game chay */
void j2n_dat_may(const char *s) { if (s && *s) snprintf(kh_may, sizeof kh_may, "%s", s); }

/* ---- ChaCha20: 4 khoi 1 luot cho trinh bien dich gop lenh */
typedef struct { uint32_t k[8]; } kma_k;
#define KM_R(v, n) ((v) << (n) | (v) >> (32 - (n)))
static void kma_4(const uint32_t k[8], uint64_t dem, uint64_t so, uint32_t o[16][4]) {
    uint32_t s[16][4], x[16][4]; static const uint32_t c[4] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
    for (int l = 0; l < 4; l++) { for (int i = 0; i < 4; i++) s[i][l] = c[i]; for (int i = 0; i < 8; i++) s[4 + i][l] = k[i]; uint64_t d = dem + (uint64_t)l; s[12][l] = (uint32_t)d; s[13][l] = (uint32_t)(d >> 32); s[14][l] = (uint32_t)so; s[15][l] = (uint32_t)(so >> 32); }
    memcpy(x, s, sizeof x);
#define KM_Q(a, b, c, d) for (int l = 0; l < 4; l++) { x[a][l] += x[b][l]; x[d][l] = KM_R(x[d][l] ^ x[a][l], 16); x[c][l] += x[d][l]; x[b][l] = KM_R(x[b][l] ^ x[c][l], 12); x[a][l] += x[b][l]; x[d][l] = KM_R(x[d][l] ^ x[a][l], 8); x[c][l] += x[d][l]; x[b][l] = KM_R(x[b][l] ^ x[c][l], 7); }
    for (int r = 0; r < 10; r++) { KM_Q(0, 4, 8, 12) KM_Q(1, 5, 9, 13) KM_Q(2, 6, 10, 14) KM_Q(3, 7, 11, 15) KM_Q(0, 5, 10, 15) KM_Q(1, 6, 11, 12) KM_Q(2, 7, 8, 13) KM_Q(3, 4, 9, 14) }
    for (int i = 0; i < 16; i++) for (int l = 0; l < 4; l++) o[i][l] = x[i][l] + s[i][l];
}
/* tron n byte b voi dong khoa cua so dung-1-lan `so`, bat dau tu byte thu vt */
void kma_tron(const uint32_t k[8], uint64_t so, uint64_t vt, uint8_t *b, size_t n) {
    uint32_t o[16][4]; uint8_t z[256];
    while (n) {
        uint64_t d = vt / 256 * 4; size_t p = (size_t)(vt % 256), m = 256 - p < n ? 256 - p : n; kma_4(k, d, so, o);
        for (int l = 0; l < 4; l++) for (int i = 0; i < 16; i++) { uint32_t v = o[i][l]; uint8_t *q = z + l * 64 + i * 4; q[0] = (uint8_t)v; q[1] = (uint8_t)(v >> 8); q[2] = (uint8_t)(v >> 16); q[3] = (uint8_t)(v >> 24); }
        for (size_t i = 0; i < m; i++) b[i] ^= z[p + i];
        b += m; vt += m; n -= m;
    }
}
/* khoa cua 1 tep: khoa app + ma may + muoi cua tep ; viec khac nhau (kho hinh, goi ban do) khoa khac nhau */
void kma_khoa(const uint8_t muoi[16], uint32_t viec, uint32_t ra[8]) {
    uint8_t kb[64]; uint32_t K[8], o[16][4]; for (int i = 0; i < 64; i++) kb[i] = srv_kb[i];
    for (int i = 0; i < 8; i++) { uint32_t b = se_be32(kb + 32 + 4 * i); K[i] = se_be32(kb + 4 * i) ^ (b << 7 | b >> 25); }
    uint64_t h = 1469598103934665603ull, m0 = 0, m1 = 0; for (const char *p = kh_may; *p; p++) h = (h ^ (uint8_t)*p) * 1099511628211ull; for (int i = 0; i < 8; i++) { m0 = m0 << 8 | muoi[i]; m1 = m1 << 8 | muoi[8 + i]; }
    kma_4(K, h, m0, o); for (int i = 0; i < 8; i++) K[i] = o[i][0] ^ o[8 + i][1]; kma_4(K, m1, 0x4B484F0000000000ull | viec, o); for (int i = 0; i < 8; i++) ra[i] = o[i][2]; memset(kb, 0, sizeof kb); memset(K, 0, sizeof K); memset(o, 0, sizeof o);
}
uint32_t kma_crc(const uint8_t *p, size_t n) {
#ifndef J2N_STB_ZLIB
    return (uint32_t)crc32(0, p, (uInt)n);
#else
    static uint32_t T[256]; if (!T[255]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1; T[i] = c; } uint32_t c = ~0u; while (n--) c = T[(c ^ *p++) & 255] ^ c >> 8; return ~c;
#endif
}
void kma_ngau(uint8_t *b, int n) {
#if !defined(_WIN32)
    FILE *f = fopen("/dev/urandom", "rb"); size_t r = f ? fread(b, 1, (size_t)n, f) : 0; if (f) fclose(f); if (r == (size_t)n) return;
#endif
    uint64_t h = (uint64_t)time(0) * 0x9E3779B97F4A7C15ull ^ (uint64_t)(uintptr_t)b; for (int i = 0; i < n; i++) { h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; b[i] = (uint8_t)(h >> 40); }
}

/* ---- kho RMS chi la BO NHO DEM tai tu may chu (bang mon do, hinh gop, nen gach): cung ma hoa. Kho cai dat / dang nhap de nguyen. Tep: "AVR1" muoi 16, the 8 (crc, dai), du lieu */
int kma_rms_can(const char *n) {
    if (!strncmp(n, "2.5.8", 5)) n += 5; static const char *const D[] = {"avatarPart", "avatarImgData", "avatarItemInfo", "avatarImgBig", "avatarImgFarm", "avatarDataFarm", "avatarTreeInfoFarm", "avatarMapItemType", "avatarMapType", "avatarVs", "avatarVSFarm", "partImageNormal"};
    for (size_t i = 0; i < sizeof D / sizeof D[0]; i++) if (!strncmp(n, D[i], strlen(D[i]))) return 1; return n[0] == 'n' && n[1] == 'g' && n[2] >= '0' && n[2] <= '9' && !n[3];
}
#define KMA_RMS 28
void kma_rms_ghi(uint8_t *d, const uint8_t *v, size_t n) { uint32_t k[8], w[2] = {kma_crc(v, n), (uint32_t)n}; memcpy(d, "AVR1", 4); kma_ngau(d + 4, 16); kma_khoa(d + 4, 3, k); memcpy(d + 20, w, 8); kma_tron(k, 1, 0, d + 20, 8); memcpy(d + KMA_RMS, v, n); kma_tron(k, 2, 0, d + KMA_RMS, n); }
/* 1 = da giai (d + KMA_RMS, *n = do dai that), 0 = tep thuong, -1 = hong / cua may khac */
int kma_rms_doc(uint8_t *d, size_t *n) { if (*n < KMA_RMS || memcmp(d, "AVR1", 4)) return 0; uint32_t k[8], w[2]; kma_khoa(d + 4, 3, k); kma_tron(k, 1, 0, d + 20, 8); memcpy(w, d + 20, 8); size_t m = *n - KMA_RMS; if (w[1] != m) return -1; kma_tron(k, 2, 0, d + KMA_RMS, m); if (kma_crc(d + KMA_RMS, m) != w[0]) return -1; *n = m; return 1; }
/* goi ban do: khoa rieng cua may cho tung goi, tron theo vi tri byte trong goi */
void kma_goi(uint32_t ma, uint64_t vt, uint8_t *b, size_t n) { static __thread uint32_t k[8], cu; static __thread int co; if (!co || cu != ma) { uint8_t m[16]; for (int i = 0; i < 16; i++) m[i] = (uint8_t)(ma >> (i & 3) * 8 ^ i * 37); kma_khoa(m, 2, k); cu = ma; co = 1; } kma_tron(k, 3, vt, b, n); }

#ifdef _WIN32
void kh_lenh(int32_t *a, int n) { if (n > 0) a[0] = 0; }
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#endif
typedef struct { uint32_t ma, len, crc, ngay; int64_t vt; } kh_mon;
static struct { int fd; int64_t dai, rac; uint32_t k[8]; kh_mon *m; int co, so; } kh = {.fd = -1};          /* m: bang bam mo, co = suc chua (luy thua 2), ma 0 = trong */
static pthread_mutex_t kh_mu = PTHREAD_MUTEX_INITIALIZER;
static const char *kh_noi(void) {
#if defined(__ANDROID__)
    static char d[1100]; if (d[0]) return d; const char *g = plat_data_dir(); size_t l = strlen(g); if (l < 11 || l >= sizeof d - 12 || strcmp(g + l - 10, "/files/rms")) return g; memcpy(d, g, l - 10); strcpy(d + l - 10, "/no_backup"); struct stat st; if ((mkdir(d, 0771) != 0 && errno != EEXIST) || stat(d, &st) != 0 || !S_ISDIR(st.st_mode)) { d[0] = 0; return g; } return d;
#else
    return plat_data_dir();
#endif
}
static kh_mon *kh_tim(uint32_t ma) { if (!kh.co) return 0; uint32_t i = ma * 2654435761u; for (;; i++) { kh_mon *m = &kh.m[i & (uint32_t)(kh.co - 1)]; if (!m->ma || m->ma == ma) return m; } }
static int kh_dat(kh_mon v) {
    if ((kh.so + 1) * 10 > kh.co * 6) { int cu = kh.co; kh_mon *o = kh.m, *z = (kh_mon *)calloc((size_t)(cu ? cu * 2 : 1024), sizeof(kh_mon)); if (!z) return 0; kh.m = z; kh.co = cu ? cu * 2 : 1024; for (int i = 0; i < cu; i++) if (o[i].ma) *kh_tim(o[i].ma) = o[i]; free(o); }
    kh_mon *m = kh_tim(v.ma); if (m->ma) kh.rac += KH_BG + m->len; else kh.so++; *m = v; return 1;
}
static void kh_xoa(uint32_t ma) {       /* bo 1 mon, don lai chuoi bam */
    kh_mon *m = kh_tim(ma); if (!m || !m->ma) return; kh.rac += KH_BG + m->len; kh.so--; uint32_t i = (uint32_t)(m - kh.m), t = (uint32_t)(kh.co - 1); kh.m[i].ma = 0; for (uint32_t j = (i + 1) & t; kh.m[j].ma; j = (j + 1) & t) { kh_mon v = kh.m[j]; kh.m[j].ma = 0; *kh_tim(v.ma) = v; }
}
static uint32_t kh_kiem(const uint32_t *w, const uint32_t *k) { uint32_t h = k[6] ^ 0x5BD1E995u; for (int i = 0; i < 4; i++) { h ^= w[i] * 0xCC9E2D51u; h = (h << 13 | h >> 19) * 5 + 0xE6546B64u; } h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; return h ^ k[7]; }
static void kh_dau(uint32_t *w, const kh_mon *m, const uint32_t *k, int64_t vt) { w[0] = m->ma; w[1] = m->len; w[2] = m->crc; w[3] = m->ngay; w[4] = kh_kiem(w, k); w[5] = 0; kma_tron(k, (uint64_t)vt, 0, (uint8_t *)w, KH_BG); }
static uint32_t kh_nay(void) { return (uint32_t)(time(0) / 86400); }
static int kh_tao(const char *p, uint32_t doi, uint32_t k[8]) {
    int fd = open(p, O_RDWR | O_CREAT | O_TRUNC, 0600); if (fd < 0) return -1; uint8_t d[KH_DAU] = {'A', 'V', 'K', 'H', 1}; kma_ngau(d + 8, 16); kma_khoa(d + 8, 1, k); uint32_t t[2] = {0x4F4B4B4Fu, doi}; memcpy(d + 24, t, 8); kma_tron(k, 1, 0, d + 24, 8);
    if (pwrite(fd, d, KH_DAU, 0) != KH_DAU) { close(fd); unlink(p); return -1; }
#if defined(__APPLE__)
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(0, (const UInt8 *)p, (CFIndex)strlen(p), 0); if (u) { CFURLSetResourcePropertyForKey(u, kCFURLIsExcludedFromBackupKey, kCFBooleanTrue, 0); CFRelease(u); }
#endif
    return fd;
}
static void kh_quen(void) { if (kh.fd >= 0) close(kh.fd); free(kh.m); memset(&kh, 0, sizeof kh); kh.fd = -1; }
static int kh_mo(uint32_t doi) {
    char p[1200]; snprintf(p, sizeof p, "%s/kho.dat", kh_noi()); if (kh.fd >= 0) { uint8_t d[8]; uint32_t t[2]; if (pread(kh.fd, d, 8, 24) == 8) { kma_tron(kh.k, 1, 0, d, 8); memcpy(t, d, 8); if (t[1] == doi) return 1; } } kh_quen();
    int fd = open(p, O_RDWR); if (fd >= 0) { uint8_t d[KH_DAU]; uint32_t t[2] = {0, 0}; if (pread(fd, d, KH_DAU, 0) == KH_DAU && !memcmp(d, "AVKH\1", 5)) { kma_khoa(d + 8, 1, kh.k); kma_tron(kh.k, 1, 0, d + 24, 8); memcpy(t, d + 24, 8); } if (t[0] != 0x4F4B4B4Fu || t[1] != doi) { close(fd); fd = -1; } }          /* tep cua may khac / khoa khac / cach ve cu: lam lai */
    if (fd < 0) { fd = kh_tao(p, doi, kh.k); if (fd < 0) return 0; } kh.fd = fd; struct stat st; if (fstat(fd, &st) != 0) { kh_quen(); return 0; } int64_t vt = KH_DAU, het = st.st_size;
    while (vt + KH_BG <= het) { uint32_t w[6]; if (pread(fd, w, KH_BG, vt) != KH_BG) break; kma_tron(kh.k, (uint64_t)vt, 0, (uint8_t *)w, KH_BG); if (w[4] != kh_kiem(w, kh.k) || !w[0] || w[1] > 4000000 || vt + KH_BG + (int64_t)w[1] > het) break; kh_mon m = {w[0], w[1], w[2], w[3], vt}; if (!w[1]) { kh_xoa(w[0]); kh.rac += KH_BG; } else if (!kh_dat(m)) break; vt += KH_BG + w[1]; }
    if (vt < het && ftruncate(fd, vt) != 0) { kh_quen(); return 0; } kh.dai = vt; return 1;
}
/* chep lai tep, bo phan rac ; con qua day thi bo hinh lau khong dung nhat. Chi luong rieng cua KhoAnh goi */
static void kh_don(void) {
    char p[1200], q[1200]; snprintf(p, sizeof p, "%s/kho.dat", kh_noi()); snprintf(q, sizeof q, "%s/kho.tam", kh_noi()); int64_t giu = kh.dai - kh.rac; uint32_t moc = 0;
    if (giu > KH_TOI_DA * 4 / 5) { int64_t ng[400] = {0}; uint32_t nay = kh_nay(); for (int i = 0; i < kh.co; i++) if (kh.m[i].ma) { uint32_t d = nay > kh.m[i].ngay ? nay - kh.m[i].ngay : 0; ng[d > 399 ? 399 : d] += KH_BG + kh.m[i].len; } int64_t t = 0; for (int d = 0; d < 400; d++) { t += ng[d]; if (t > KH_TOI_DA * 4 / 5) { moc = nay - (uint32_t)d + (d == 0 ? 0 : 1); break; } } }
    uint8_t dd[8]; uint32_t t2[2] = {0, 0}, k[8]; if (pread(kh.fd, dd, 8, 24) == 8) { kma_tron(kh.k, 1, 0, dd, 8); memcpy(t2, dd, 8); } int fd = kh_tao(q, t2[1], k); if (fd < 0) return; int64_t vt = KH_DAU; uint8_t *b = 0; size_t bn = 0; int n = 0, hong = 0; kh_mon *ds = (kh_mon *)malloc(sizeof(kh_mon) * (size_t)(kh.so + 1)); if (!ds) { close(fd); unlink(q); return; }
    for (int i = 0; i < kh.co && !hong; i++) { kh_mon m = kh.m[i]; if (!m.ma || m.ngay < moc || vt > KH_TOI_DA * 9 / 10) continue; if (bn < m.len) { bn = m.len + 65536; uint8_t *z = (uint8_t *)realloc(b, bn); if (!z) { hong = 1; break; } b = z; } if (pread(kh.fd, b, m.len, m.vt + KH_BG) != (ssize_t)m.len) continue; kma_tron(kh.k, (uint64_t)m.vt, 64, b, m.len); uint32_t w[6]; kh_mon v = m; v.vt = vt; kh_dau(w, &v, k, vt); kma_tron(k, (uint64_t)vt, 64, b, m.len); if (pwrite(fd, w, KH_BG, vt) != KH_BG || pwrite(fd, b, m.len, vt + KH_BG) != (ssize_t)m.len) { hong = 1; break; } ds[n++] = v; vt += KH_BG + m.len; }
    free(b); if (hong || rename(q, p) != 0) { close(fd); unlink(q); free(ds); return; } pthread_mutex_lock(&kh_mu); kh_quen(); kh.fd = fd; memcpy(kh.k, k, sizeof k); kh.dai = vt; for (int i = 0; i < n; i++) kh_dat(ds[i]); kh.rac = 0; pthread_mutex_unlock(&kh_mu); free(ds);
}
void kh_lenh(int32_t *a, int n) {
    if (n < 4) return; int l = a[0]; uint32_t ma = (uint32_t)a[1]; a[0] = 0;
    if (l == 1) { pthread_mutex_lock(&kh_mu); a[0] = kh_mo(ma); a[1] = kh.so; a[2] = (int32_t)(kh.dai >> 10); pthread_mutex_unlock(&kh_mu); if (a[0] && (kh.rac > 48 << 20 || (kh.rac * 3 > kh.dai && kh.rac > 8 << 20))) kh_don(); return; }
    pthread_mutex_lock(&kh_mu); kh_mon *m = kh.fd >= 0 && ma ? kh_tim(ma) : 0, v = m && m->ma ? *m : (kh_mon){0}; int fd = kh.fd; pthread_mutex_unlock(&kh_mu); if (fd < 0) return;
    if (l == 2) { a[0] = v.ma != 0; a[2] = (int32_t)v.len; return; }
    if (l == 3) {
        if (!v.ma || n < 4 + (int)((v.len + 3) / 4)) return; uint8_t *b = (uint8_t *)(a + 4); if (pread(fd, b, v.len, v.vt + KH_BG) == (ssize_t)v.len) { kma_tron(kh.k, (uint64_t)v.vt, 64, b, v.len); if (kma_crc(b, v.len) == v.crc) { a[0] = 1; a[2] = (int32_t)v.len; a[3] = (int32_t)v.crc; uint32_t nay = kh_nay(); if (v.ngay != nay) { uint32_t w[6]; v.ngay = nay; kh_dau(w, &v, kh.k, v.vt); if (pwrite(fd, w, KH_BG, v.vt) == KH_BG) { pthread_mutex_lock(&kh_mu); m = kh_tim(ma); if (m && m->ma) m->ngay = nay; pthread_mutex_unlock(&kh_mu); } } return; } } l = 5;
    }
    if (l == 4) {
        int len = a[2]; if (len <= 0 || n < 4 + (len + 3) / 4) return; const uint8_t *b = (const uint8_t *)(a + 4); uint32_t c = kma_crc(b, (size_t)len); a[3] = (int32_t)c; if (v.ma && v.crc == c && v.len == (uint32_t)len) { a[0] = 2; return; }
        struct statvfs s; if (fstatvfs(fd, &s) == 0 && (double)s.f_bavail * (double)s.f_frsize < 60e6) return; if (kh.dai - kh.rac > KH_TOI_DA || kh.dai > KH_TOI_DA + (64LL << 20)) { kh_don(); fd = kh.fd; if (kh.dai > KH_TOI_DA) return; }
        kh_mon q = {ma, (uint32_t)len, c, kh_nay(), kh.dai}; uint32_t w[6]; kh_dau(w, &q, kh.k, q.vt); uint8_t *z = (uint8_t *)malloc((size_t)len); if (!z) return; memcpy(z, b, (size_t)len); kma_tron(kh.k, (uint64_t)q.vt, 64, z, (size_t)len);
        /* du lieu truoc, dau ban ghi sau: bi tat giua chung thi dau khong dung -> cat bo luc mo */ int ok = pwrite(fd, z, (size_t)len, q.vt + KH_BG) == len && pwrite(fd, w, KH_BG, q.vt) == KH_BG; free(z); if (!ok) { if (ftruncate(fd, q.vt) != 0) { } return; } pthread_mutex_lock(&kh_mu); a[0] = kh_dat(q); kh.dai = q.vt + KH_BG + len; pthread_mutex_unlock(&kh_mu); return;
    }
    if (l == 5 && v.ma) { pthread_mutex_lock(&kh_mu); kh_xoa(ma); pthread_mutex_unlock(&kh_mu); a[0] = 0; }
}
#endif
