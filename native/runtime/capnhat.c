/* capnhat.c - ban 91: goi cap nhat app (ma Java doi + hinh, am thanh doi) tai tu may chu game, cat trong may, mo app lan sau nap thang tu may. Gop vao cuoi io.c.
 * May chay ma byte: vm.c. Man hinh tai: lib/src/j2n/CapNhat.java. Tep goi: cong-cu lam_goi.py / dong_goi.py:
 *   0  "AVCN" 1 0 0 0      8  ma ban app (16 ky tu)      24 so goi      28 co phan ma (da nen)      32 co phan ma that      36 co phan tep      40 muoi 16
 *   56 chu ky Ed25519 tren [0,56) va [120,het)           120 phan ma (nen zlib) roi toi tung tep (moi tep nen rieng), tat ca tron ChaCha20 theo vi tri
 * Chu ky lam bang khoa bi mat nam o bo KHOA cua chu game: may chu bi chiem hay duong truyen bi sua cung khong dua duoc ma la vao may nguoi choi. */
#include "kyso.c"
static const uint8_t cn_khoa_cong[32] = {0x25, 0x0d, 0xbd, 0x00, 0x08, 0x2b, 0x4b, 0x9b, 0x52, 0x54, 0x8c, 0x21, 0x1b, 0xab, 0x8c, 0x4d, 0x70, 0x3c, 0x20, 0x4b, 0xaa, 0xf8, 0x41, 0x64, 0xbd, 0x46, 0x5d, 0x3f, 0x42, 0xfb, 0xe2, 0x08};
#define CN_DAU 56
#define CN_THAN 120
typedef struct { char *ten; uint32_t co, goi; uint64_t vt; uint8_t nen; } cn_muc;
static struct { int fd; uint32_t so, k[8]; cn_muc *m; int n, cap, *h; uint8_t *ma; } cn = {.fd = -1};
static int cn_san;                                  /* bang tep da dung duoc */
static struct { uint32_t dau, so, dem, hong[5], luc[5]; } cn_tt;        /* capnhat.tt: goi dang dem, so lan mo lien tiep chua on, cac goi bi loai va gio bi loai (12 gio sau thu lai) */
int vm_nap(jctx *t, const uint8_t *b, size_t n);
int vm_so(void);

/* nen tang bat phan tu cap nhat truoc khi chay game: 1 iOS, 2 Android, 3 may tinh (thu) ; khong goi = tat (app khac dung chung runtime) */
static int cn_nen;
void j2n_cap_nhat(int nen) { cn_nen = nen; }
int32_t N_j2n_CapNhat_nen(jctx *t) { (void)t; return cn_nen; }

#ifdef _WIN32
jobj N_j2n_CapNhat_ma(jctx *t) { return rt_str_utf8(t, rt_ma_ban); }
int32_t N_j2n_CapNhat_so(jctx *t) { (void)t; return 0; }
int32_t N_j2n_CapNhat_trongMay(jctx *t, jobj a) { (void)t; (void)a; return 0; }
int32_t N_j2n_CapNhat_mo(jctx *t, int32_t so, int32_t tong) { (void)t; (void)so; (void)tong; return -1; }
int32_t N_j2n_CapNhat_ghi(jctx *t, jobj b, int32_t n) { (void)t; (void)b; (void)n; return -1; }
int32_t N_j2n_CapNhat_xong(jctx *t) { (void)t; return 0; }
int32_t N_j2n_CapNhat_apDung(jctx *t) { (void)t; return 0; }
void N_j2n_CapNhat_bo(jctx *t) { (void)t; }
void N_j2n_CapNhat_on(jctx *t) { (void)t; }
uint8_t *cn_tep_doc(const char *ten, size_t *len) { (void)ten; (void)len; return 0; }
#else
static uint32_t cn_32(const uint8_t *p) { return rd32(p); }
static char *cn_duong(const char *ten) { static __thread char p[1300]; snprintf(p, sizeof p, "%s/%s", kh_noi(), ten); return p; }
/* khoa tron: tu khoa cua app (nap luc phat hanh) + muoi cua goi ; khong theo may (1 goi cho moi nguoi) */
static void cn_khoa(const uint8_t muoi[16], uint32_t ra[8]) {
    uint8_t kb[64]; uint32_t K[8], o[16][4]; for (int i = 0; i < 64; i++) kb[i] = srv_kb[i];
    for (int i = 0; i < 8; i++) { uint32_t b = se_be32(kb + 32 + 4 * i); K[i] = se_be32(kb + 4 * i) ^ (b << 7 | b >> 25); }
    uint64_t a = 0, b = 0; for (int i = 0; i < 8; i++) { a = a << 8 | muoi[i]; b = b << 8 | muoi[8 + i]; }
    kma_4(K, a, 0x434E474F49000001ull, o); for (int i = 0; i < 8; i++) K[i] = o[i][0] ^ o[8 + i][1]; kma_4(K, b, 0x434E474F49000002ull, o); for (int i = 0; i < 8; i++) ra[i] = o[i][2];
    memset(kb, 0, sizeof kb); memset(K, 0, sizeof K); memset(o, 0, sizeof o);
}
static void cn_tt_doc(void) { static int roi; if (roi) return; roi = 1; FILE *f = fopen(cn_duong("capnhat.tt"), "rb"); if (f) { if (fread(&cn_tt, sizeof cn_tt, 1, f) != 1 || cn_tt.dau != 0x5554434Eu) memset(&cn_tt, 0, sizeof cn_tt); fclose(f); } cn_tt.dau = 0x5554434Eu; }
static void cn_tt_ghi(void) { char q[1300]; snprintf(q, sizeof q, "%s", cn_duong("capnhat.tt2")); FILE *f = fopen(q, "wb"); if (!f) return; int ok = fwrite(&cn_tt, sizeof cn_tt, 1, f) == 1; ok = fflush(f) == 0 && ok; fclose(f); if (ok) rename(q, cn_duong("capnhat.tt")); else unlink(q); }
static uint32_t cn_gio(void) { return (uint32_t)(time(0) / 3600); }
static int cn_la_hong(uint32_t so) { for (int i = 0; i < 5; i++) if (so && cn_tt.hong[i] == so && cn_gio() - cn_tt.luc[i] < 12) return 1; return 0; }
static void cn_loai(uint32_t so) { if (!cn_la_hong(so)) { memmove(cn_tt.hong + 1, cn_tt.hong, 16); memmove(cn_tt.luc + 1, cn_tt.luc, 16); cn_tt.hong[0] = so; cn_tt.luc[0] = cn_gio(); } cn_tt.so = cn_tt.dem = 0; cn_tt_ghi(); unlink(cn_duong("capnhat.goi")); rt_log("[capnhat] bo goi %u", so); }
/* dau goi dung dang, dung ban app nay, du dai ; tra ve so goi */
static uint32_t cn_dau(const uint8_t *d, int64_t dai) { if (memcmp(d, "AVCN\1\0\0\0", 8) || memcmp(d + 8, rt_ma_ban, 16)) return 0; if (dai >= 0 && dai != (int64_t)CN_THAN + cn_32(d + 28) + cn_32(d + 36)) return 0; return cn_32(d + 24); }
/* kiem chu ky ca tep, doc tung khuc */
static int cn_kiem(int fd, uint8_t dau[CN_THAN]) {
    struct stat st; if (fstat(fd, &st) || pread(fd, dau, CN_THAN, 0) != CN_THAN || !cn_dau(dau, st.st_size)) return 0;
    ky_sha s; uint8_t h[64]; ky_sha_dau(&s); ky_sha_them(&s, dau + CN_DAU, 32); ky_sha_them(&s, cn_khoa_cong, 32); ky_sha_them(&s, dau, CN_DAU);
    uint8_t *b = (uint8_t *)malloc(1 << 16); int64_t vt = CN_THAN; if (!b) return 0; while (vt < st.st_size) { ssize_t n = pread(fd, b, 1 << 16, vt); if (n <= 0) { free(b); return 0; } ky_sha_them(&s, b, (size_t)n); vt += n; } free(b);
    ky_sha_xong(&s, h); return ky_dung_bam(dau + CN_DAU, cn_khoa_cong, h);
}
static uint32_t cn_bam(const char *s) { uint32_t h = 2166136261u; for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u; return h; }
static int cn_nap(jctx *t) {
    int fd = open(cn_duong("capnhat.goi"), O_RDONLY); if (fd < 0) return 0; uint8_t d[CN_THAN], *a = 0, *b = 0; uint32_t k[8]; int ok = 0;
    if (!cn_kiem(fd, d)) { close(fd); rt_log("[capnhat] goi trong may khong dung chu ky"); return -1; }
    uint32_t nn = cn_32(d + 28), nt = cn_32(d + 32); uint64_t nk = cn_32(d + 36), vt = CN_THAN + (uint64_t)nn; cn_khoa(d + 40, k); a = (uint8_t *)malloc(nn + 1); b = (uint8_t *)malloc((size_t)nt + 1); uLongf ra = nt;
    if (a && b && pread(fd, a, nn, CN_THAN) == (ssize_t)nn) { kma_tron(k, 1, 0, a, nn); if (uncompress(b, &ra, a, nn) == Z_OK && ra == nt && nt >= 8) {
        uint32_t m = cn_32(b); const uint8_t *p = b + 4 + m, *e = b + nt; uint32_t n = m <= nt - 8 ? cn_32(p) : 0; p += 4; ok = m <= nt - 8 && n < 100000;
        if (ok) { cn.m = (cn_muc *)calloc(n + 1u, sizeof(cn_muc)); for (cn.cap = 64; cn.cap < (int)n * 2 + 2; cn.cap *= 2) { } cn.h = (int *)malloc(sizeof(int) * (size_t)cn.cap); memset(cn.h, 255, sizeof(int) * (size_t)cn.cap);
            for (uint32_t i = 0; i < n && ok; i++) { if (p + 2 > e) { ok = 0; break; } uint32_t l = rd16(p); p += 2; if (p + l + 9 > e) { ok = 0; break; } cn_muc *q = &cn.m[i]; q->ten = (char *)malloc(l + 1); memcpy(q->ten, p, l); q->ten[l] = 0; p += l; q->nen = p[0]; q->co = cn_32(p + 1); q->goi = cn_32(p + 5); p += 9; q->vt = vt; vt += q->goi; if (vt > CN_THAN + (uint64_t)nn + nk || (!q->nen && q->co != q->goi)) { ok = 0; break; } uint32_t h = cn_bam(q->ten) & (uint32_t)(cn.cap - 1); while (cn.h[h] >= 0) h = (h + 1) & (uint32_t)(cn.cap - 1); cn.h[h] = (int)i; cn.n = (int)i + 1; } }
        if (ok) ok = vm_nap(t, b + 4, m); } }
    free(a); free(b); if (!ok) { close(fd); return -1; } memcpy(cn.k, k, sizeof k); cn.so = cn_32(d + 24); cn.fd = fd; __atomic_store_n(&cn_san, 1, __ATOMIC_RELEASE); rt_log("[capnhat] dang chay goi %u, %d tep", cn.so, cn.n); return 1;
}
/* tep trong goi (de len tep cung ten trong jar) ; malloc, NULL = khong co */
uint8_t *cn_tep_doc(const char *ten, size_t *len) {
    if (!__atomic_load_n(&cn_san, __ATOMIC_ACQUIRE) || !cn.n) return 0; uint32_t h = cn_bam(ten) & (uint32_t)(cn.cap - 1);
    for (; cn.h[h] >= 0; h = (h + 1) & (uint32_t)(cn.cap - 1)) { cn_muc *q = &cn.m[cn.h[h]]; if (strcmp(q->ten, ten)) continue;
        uint8_t *a = (uint8_t *)malloc((size_t)q->goi + 1); if (!a) return 0; if (pread(cn.fd, a, q->goi, (off_t)q->vt) != (ssize_t)q->goi) { free(a); return 0; } kma_tron(cn.k, 1, q->vt - CN_THAN, a, q->goi); if (!q->nen) { *len = q->co; return a; }
        uint8_t *b = (uint8_t *)malloc((size_t)q->co + 1); z_stream s; memset(&s, 0, sizeof s); int r = b && inflateInit2(&s, -MAX_WBITS) == Z_OK; if (r) { s.next_in = a; s.avail_in = q->goi; s.next_out = b; s.avail_out = q->co; int z = inflate(&s, Z_FINISH); inflateEnd(&s); r = z == Z_STREAM_END && s.avail_out == 0; } free(a); if (!r) { free(b); return 0; } *len = q->co; return b; }
    return 0;
}

/* ---- tai ve: capnhat.tam ghi noi dan, dut giua chung thi lan sau tai tiep */
static int cn_ta = -1; static int64_t cn_da, cn_tong; static uint32_t cn_so_tai;
static uint32_t cn_trong_may(void) { uint8_t d[CN_THAN]; struct stat st; int fd = open(cn_duong("capnhat.goi"), O_RDONLY); if (fd < 0) return 0; uint32_t s = fstat(fd, &st) == 0 && pread(fd, d, CN_THAN, 0) == CN_THAN ? cn_dau(d, st.st_size) : 0; close(fd); return s; }
jobj N_j2n_CapNhat_ma(jctx *t) { return rt_str_utf8(t, rt_ma_ban); }
int32_t N_j2n_CapNhat_so(jctx *t) { (void)t; return vm_so(); }
int32_t N_j2n_CapNhat_trongMay(jctx *t, jobj a) {
    (void)t; cn_tt_doc(); uint32_t s = cn_trong_may(); if (s && (cn_la_hong(s) || (cn_tt.so == s && cn_tt.dem >= 3))) { cn_loai(s); s = 0; }          /* bo ngay truoc khi hoi may chu: lan mo nay da tai duoc goi khac */
    if (a && ALEN(a) > 0) AD(a, int32_t)[0] = cn_la_hong(cn_tt.hong[0]) ? (int32_t)cn_tt.hong[0] : 0; if (!s) unlink(cn_duong("capnhat.goi")); return (int32_t)s;
}
int32_t N_j2n_CapNhat_mo(jctx *t, int32_t so, int32_t tong) {
    (void)t; if (cn_ta >= 0) close(cn_ta); cn_ta = -1; if (tong <= CN_THAN || cn_la_hong((uint32_t)so)) return -1; struct statvfs v; if (statvfs(kh_noi(), &v) == 0 && (double)v.f_bavail * (double)v.f_frsize < (double)tong + 30e6) return -1;
    cn_ta = open(cn_duong("capnhat.tam"), O_RDWR | O_CREAT, 0600); if (cn_ta < 0) return -1; struct stat st; uint8_t d[CN_THAN]; cn_da = 0; cn_tong = tong; cn_so_tai = (uint32_t)so; if (fstat(cn_ta, &st) == 0 && st.st_size >= CN_THAN && st.st_size <= tong && pread(cn_ta, d, CN_THAN, 0) == CN_THAN && cn_dau(d, tong) == (uint32_t)so) cn_da = st.st_size; if (ftruncate(cn_ta, cn_da) != 0) { close(cn_ta); cn_ta = -1; return -1; } return (int32_t)cn_da;
}
int32_t N_j2n_CapNhat_ghi(jctx *t, jobj b, int32_t n) { (void)t; if (cn_ta < 0 || !b || n < 0 || n > ALEN(b) || cn_da + n > cn_tong) return -1; if (n && pwrite(cn_ta, AD(b, uint8_t), (size_t)n, cn_da) != n) { close(cn_ta); cn_ta = -1; return -1; } cn_da += n; return (int32_t)cn_da; }
int32_t N_j2n_CapNhat_xong(jctx *t) {
    (void)t; if (cn_ta < 0) return 0; uint8_t d[CN_THAN]; int ok = cn_da == cn_tong && cn_kiem(cn_ta, d) && cn_32(d + 24) == cn_so_tai; if (ok) fsync(cn_ta); close(cn_ta); cn_ta = -1; char q[1300]; snprintf(q, sizeof q, "%s", cn_duong("capnhat.tam")); if (!ok) { unlink(q); rt_log("[capnhat] goi tai ve khong dung, bo"); return 0; } if (rename(q, cn_duong("capnhat.goi")) != 0) { unlink(q); return 0; }
#if defined(__APPLE__)
    const char *p = cn_duong("capnhat.goi"); CFURLRef u = CFURLCreateFromFileSystemRepresentation(0, (const UInt8 *)p, (CFIndex)strlen(p), 0); if (u) { CFURLSetResourcePropertyForKey(u, kCFURLIsExcludedFromBackupKey, kCFBooleanTrue, 0); CFRelease(u); }
#endif
    rt_log("[capnhat] da tai goi %u, %lld byte", cn_so_tai, (long long)cn_tong); return 1;
}
/* nap goi trong may. Mo app 3 lan lien tiep voi goi nay ma khong toi duoc luc on() (sap, treo, ve loi) thi bo goi, chay ban goc */
int32_t N_j2n_CapNhat_apDung(jctx *t) {
    cn_tt_doc(); if (vm_so()) return vm_so(); uint32_t s = cn_trong_may(); if (!s) return 0; if (cn_la_hong(s) || (cn_tt.so == s && cn_tt.dem >= 3)) { cn_loai(s); return 0; }
    if (cn_tt.so != s) cn_tt.dem = 0; cn_tt.so = s; cn_tt.dem++; cn_tt_ghi(); int r = cn_nap(t); if (r < 0) { cn_loai(s); return 0; } return vm_so();
}
void N_j2n_CapNhat_bo(jctx *t) { (void)t; if (!vm_so()) { unlink(cn_duong("capnhat.goi")); unlink(cn_duong("capnhat.tam")); } }
void N_j2n_CapNhat_on(jctx *t) { (void)t; if (cn_tt.dem) { cn_tt.dem = 0; cn_tt_ghi(); } }
#endif
