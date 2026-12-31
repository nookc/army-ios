/* kyso.c - kiem chu ky Ed25519 (RFC 8032) cho goi cap nhat. Gop vao cuoi io.c, chi co phan KIEM (khoa bi mat nam o bo KHOA, khong o app, khong o may chu).
 * Theo cach tinh cua TweetNaCl (cong vuc cong cong, Bernstein - van Gastel - Janssen - Lange - Schwabe - Smetsers): so mod 2^255-19 dang 16 o 16 bit. */
typedef int64_t ky_f[16];
typedef struct { uint64_t h[8]; uint8_t b[128]; size_t n; uint64_t dai; } ky_sha;
static const uint64_t ky_K[80] = {
    0x428a2f98d728ae22ull, 0x7137449123ef65cdull, 0xb5c0fbcfec4d3b2full, 0xe9b5dba58189dbbcull, 0x3956c25bf348b538ull, 0x59f111f1b605d019ull, 0x923f82a4af194f9bull, 0xab1c5ed5da6d8118ull,
    0xd807aa98a3030242ull, 0x12835b0145706fbeull, 0x243185be4ee4b28cull, 0x550c7dc3d5ffb4e2ull, 0x72be5d74f27b896full, 0x80deb1fe3b1696b1ull, 0x9bdc06a725c71235ull, 0xc19bf174cf692694ull,
    0xe49b69c19ef14ad2ull, 0xefbe4786384f25e3ull, 0x0fc19dc68b8cd5b5ull, 0x240ca1cc77ac9c65ull, 0x2de92c6f592b0275ull, 0x4a7484aa6ea6e483ull, 0x5cb0a9dcbd41fbd4ull, 0x76f988da831153b5ull,
    0x983e5152ee66dfabull, 0xa831c66d2db43210ull, 0xb00327c898fb213full, 0xbf597fc7beef0ee4ull, 0xc6e00bf33da88fc2ull, 0xd5a79147930aa725ull, 0x06ca6351e003826full, 0x142929670a0e6e70ull,
    0x27b70a8546d22ffcull, 0x2e1b21385c26c926ull, 0x4d2c6dfc5ac42aedull, 0x53380d139d95b3dfull, 0x650a73548baf63deull, 0x766a0abb3c77b2a8ull, 0x81c2c92e47edaee6ull, 0x92722c851482353bull,
    0xa2bfe8a14cf10364ull, 0xa81a664bbc423001ull, 0xc24b8b70d0f89791ull, 0xc76c51a30654be30ull, 0xd192e819d6ef5218ull, 0xd69906245565a910ull, 0xf40e35855771202aull, 0x106aa07032bbd1b8ull,
    0x19a4c116b8d2d0c8ull, 0x1e376c085141ab53ull, 0x2748774cdf8eeb99ull, 0x34b0bcb5e19b48a8ull, 0x391c0cb3c5c95a63ull, 0x4ed8aa4ae3418acbull, 0x5b9cca4f7763e373ull, 0x682e6ff3d6b2b8a3ull,
    0x748f82ee5defb2fcull, 0x78a5636f43172f60ull, 0x84c87814a1f0ab72ull, 0x8cc702081a6439ecull, 0x90befffa23631e28ull, 0xa4506cebde82bde9ull, 0xbef9a3f7b2c67915ull, 0xc67178f2e372532bull,
    0xca273eceea26619cull, 0xd186b8c721c0c207ull, 0xeada7dd6cde0eb1eull, 0xf57d4f7fee6ed178ull, 0x06f067aa72176fbaull, 0x0a637dc5a2c898a6ull, 0x113f9804bef90daeull, 0x1b710b35131c471bull,
    0x28db77f523047d84ull, 0x32caab7b40c72493ull, 0x3c9ebe0a15c9bebcull, 0x431d67c49c100d4cull, 0x4cc5d4becb3e42b6ull, 0x597f299cfc657e2aull, 0x5fcb6fab3ad6faecull, 0x6c44198c4a475817ull};
static void ky_khoi(uint64_t h[8], const uint8_t *p) {
    uint64_t w[80], a[8];
    for (int i = 0; i < 16; i++) { w[i] = 0; for (int j = 0; j < 8; j++) w[i] = w[i] << 8 | p[i * 8 + j]; }
#define KY_R(x, n) ((x) >> (n) | (x) << (64 - (n)))
    for (int i = 16; i < 80; i++) w[i] = w[i - 16] + w[i - 7] + (KY_R(w[i - 15], 1) ^ KY_R(w[i - 15], 8) ^ w[i - 15] >> 7) + (KY_R(w[i - 2], 19) ^ KY_R(w[i - 2], 61) ^ w[i - 2] >> 6);
    memcpy(a, h, 64);
    for (int i = 0; i < 80; i++) {
        uint64_t x = a[7] + (KY_R(a[4], 14) ^ KY_R(a[4], 18) ^ KY_R(a[4], 41)) + ((a[4] & a[5]) ^ (~a[4] & a[6])) + ky_K[i] + w[i], y = (KY_R(a[0], 28) ^ KY_R(a[0], 34) ^ KY_R(a[0], 39)) + ((a[0] & a[1]) ^ (a[0] & a[2]) ^ (a[1] & a[2]));
        a[7] = a[6]; a[6] = a[5]; a[5] = a[4]; a[4] = a[3] + x; a[3] = a[2]; a[2] = a[1]; a[1] = a[0]; a[0] = x + y;
    }
    for (int i = 0; i < 8; i++) h[i] += a[i];
}
static void ky_sha_dau(ky_sha *s) { static const uint64_t H[8] = {0x6a09e667f3bcc908ull, 0xbb67ae8584caa73bull, 0x3c6ef372fe94f82bull, 0xa54ff53a5f1d36f1ull, 0x510e527fade682d1ull, 0x9b05688c2b3e6c1full, 0x1f83d9abfb41bd6bull, 0x5be0cd19137e2179ull}; memcpy(s->h, H, 64); s->n = 0; s->dai = 0; }
static void ky_sha_them(ky_sha *s, const uint8_t *p, size_t n) {
    s->dai += n;
    if (s->n) { size_t m = 128 - s->n < n ? 128 - s->n : n; memcpy(s->b + s->n, p, m); s->n += m; p += m; n -= m; if (s->n == 128) { ky_khoi(s->h, s->b); s->n = 0; } }
    for (; n >= 128; p += 128, n -= 128) ky_khoi(s->h, p);
    if (n) { memcpy(s->b, p, n); s->n = n; }
}
static void ky_sha_xong(ky_sha *s, uint8_t o[64]) {
    uint64_t d = s->dai * 8; s->b[s->n++] = 0x80;
    if (s->n > 112) { memset(s->b + s->n, 0, 128 - s->n); ky_khoi(s->h, s->b); s->n = 0; }
    memset(s->b + s->n, 0, 120 - s->n); for (int i = 0; i < 8; i++) s->b[120 + i] = (uint8_t)(d >> (56 - 8 * i)); ky_khoi(s->h, s->b);
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) o[i * 8 + j] = (uint8_t)(s->h[i] >> (56 - 8 * j));
}
static const ky_f ky_0 = {0}, ky_1 = {1},
    ky_D = {0x78a3, 0x1359, 0x4dca, 0x75eb, 0xd8ab, 0x4141, 0x0a4d, 0x0070, 0xe898, 0x7779, 0x4079, 0x8cc7, 0xfe73, 0x2b6f, 0x6cee, 0x5203},
    ky_D2 = {0xf159, 0x26b2, 0x9b94, 0xebd6, 0xb156, 0x8283, 0x149a, 0x00e0, 0xd130, 0xeef3, 0x80f2, 0x198e, 0xfce7, 0x56df, 0xd9dc, 0x2406},
    ky_X = {0xd51a, 0x8f25, 0x2d60, 0xc956, 0xa7b2, 0x9525, 0xc760, 0x692c, 0xdc5c, 0xfdd6, 0xe231, 0xc0a4, 0x53fe, 0xcd6e, 0x36d3, 0x2169},
    ky_Y = {0x6658, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666},
    ky_I = {0xa0b0, 0x4a0e, 0x1b27, 0xc4ee, 0xe478, 0xad2f, 0x1806, 0x2f43, 0xd7a7, 0x3dfb, 0x0099, 0x2b4d, 0xdf0b, 0x4fc1, 0x2480, 0x2b83};
static void ky_nho(ky_f o) { for (int i = 0; i < 16; i++) { o[i] += (int64_t)1 << 16; int64_t c = o[i] >> 16; o[(i + 1) * (i < 15)] += c - 1 + 37 * (c - 1) * (i == 15); o[i] -= (int64_t)((uint64_t)c << 16); } }
static void ky_chon(ky_f p, ky_f q, int b) { int64_t c = ~(int64_t)(b - 1); for (int i = 0; i < 16; i++) { int64_t t = c & (p[i] ^ q[i]); p[i] ^= t; q[i] ^= t; } }
static void ky_goi(uint8_t *o, const ky_f n) {
    ky_f m, t; memcpy(t, n, sizeof t); ky_nho(t); ky_nho(t); ky_nho(t);
    for (int j = 0; j < 2; j++) {
        m[0] = t[0] - 0xffed;
        for (int i = 1; i < 15; i++) { m[i] = t[i] - 0xffff - ((m[i - 1] >> 16) & 1); m[i - 1] &= 0xffff; }
        m[15] = t[15] - 0x7fff - ((m[14] >> 16) & 1); int b = (int)((m[15] >> 16) & 1); m[14] &= 0xffff; ky_chon(t, m, 1 - b);
    }
    for (int i = 0; i < 16; i++) { o[2 * i] = (uint8_t)(t[i] & 0xff); o[2 * i + 1] = (uint8_t)(t[i] >> 8); }
}
static int ky_khac(const uint8_t *a, const uint8_t *b) { uint32_t d = 0; for (int i = 0; i < 32; i++) d |= a[i] ^ b[i]; return d != 0; }
static int ky_neq(const ky_f a, const ky_f b) { uint8_t c[32], d[32]; ky_goi(c, a); ky_goi(d, b); return ky_khac(c, d); }
static uint8_t ky_le(const ky_f a) { uint8_t d[32]; ky_goi(d, a); return d[0] & 1; }
static void ky_A(ky_f o, const ky_f a, const ky_f b) { for (int i = 0; i < 16; i++) o[i] = a[i] + b[i]; }
static void ky_Z(ky_f o, const ky_f a, const ky_f b) { for (int i = 0; i < 16; i++) o[i] = a[i] - b[i]; }
static void ky_M(ky_f o, const ky_f a, const ky_f b) { int64_t t[31] = {0}; for (int i = 0; i < 16; i++) for (int j = 0; j < 16; j++) t[i + j] += a[i] * b[j]; for (int i = 0; i < 15; i++) t[i] += 38 * t[i + 16]; memcpy(o, t, sizeof(ky_f)); ky_nho(o); ky_nho(o); }
static void ky_mu(ky_f o, const ky_f i, int tu, int bo1, int bo2) { ky_f c; memcpy(c, i, sizeof c); for (int a = tu; a >= 0; a--) { ky_M(c, c, c); if (a != bo1 && a != bo2) ky_M(c, c, i); } memcpy(o, c, sizeof c); }
static int ky_mo(ky_f r[4], const uint8_t p[32]) {      /* diem -A tu 32 byte */
    ky_f t, k, n, d, d2, d4, d6; memcpy(r[2], ky_1, sizeof(ky_f)); for (int i = 0; i < 16; i++) r[1][i] = p[2 * i] + ((int64_t)p[2 * i + 1] << 8); r[1][15] &= 0x7fff;
    ky_M(n, r[1], r[1]); ky_M(d, n, ky_D); ky_Z(n, n, r[2]); ky_A(d, r[2], d); ky_M(d2, d, d); ky_M(d4, d2, d2); ky_M(d6, d4, d2); ky_M(t, d6, n); ky_M(t, t, d);
    ky_mu(t, t, 250, 1, 1); ky_M(t, t, n); ky_M(t, t, d); ky_M(t, t, d); ky_M(r[0], t, d); ky_M(k, r[0], r[0]); ky_M(k, k, d); if (ky_neq(k, n)) ky_M(r[0], r[0], ky_I);
    ky_M(k, r[0], r[0]); ky_M(k, k, d); if (ky_neq(k, n)) return 0; if (ky_le(r[0]) == (p[31] >> 7)) ky_Z(r[0], ky_0, r[0]); ky_M(r[3], r[0], r[1]); return 1;
}
static void ky_cong(ky_f p[4], ky_f q[4]) {
    ky_f a, b, c, d, t, e, f, g, h; ky_Z(a, p[1], p[0]); ky_Z(t, q[1], q[0]); ky_M(a, a, t); ky_A(b, p[0], p[1]); ky_A(t, q[0], q[1]); ky_M(b, b, t); ky_M(c, p[3], q[3]); ky_M(c, c, ky_D2); ky_M(d, p[2], q[2]); ky_A(d, d, d);
    ky_Z(e, b, a); ky_Z(f, d, c); ky_A(g, d, c); ky_A(h, b, a); ky_M(p[0], e, f); ky_M(p[1], h, g); ky_M(p[2], g, f); ky_M(p[3], e, h);
}
static void ky_nhan(ky_f p[4], ky_f q[4], const uint8_t *s) {
    memcpy(p[0], ky_0, sizeof(ky_f)); memcpy(p[1], ky_1, sizeof(ky_f)); memcpy(p[2], ky_1, sizeof(ky_f)); memcpy(p[3], ky_0, sizeof(ky_f));
    for (int i = 255; i >= 0; i--) { int b = (s[i / 8] >> (i & 7)) & 1; for (int j = 0; j < 4; j++) ky_chon(p[j], q[j], b); ky_cong(q, p); ky_cong(p, p); for (int j = 0; j < 4; j++) ky_chon(p[j], q[j], b); }
}
static const int64_t ky_L[32] = {0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10};
static void ky_rut(uint8_t r[64]) {         /* so 512 bit mod L */
    int64_t x[64], c; for (int i = 0; i < 64; i++) x[i] = r[i]; memset(r, 0, 64);
    for (int i = 63; i >= 32; i--) { c = 0; int j; for (j = i - 32; j < i - 12; j++) { x[j] += c - 16 * x[i] * ky_L[j - (i - 32)]; c = (x[j] + 128) >> 8; x[j] -= (int64_t)((uint64_t)c << 8); } x[j] += c; x[i] = 0; }
    c = 0; for (int j = 0; j < 32; j++) { x[j] += c - (x[31] >> 4) * ky_L[j]; c = x[j] >> 8; x[j] &= 255; } for (int j = 0; j < 32; j++) x[j] -= c * ky_L[j]; for (int i = 0; i < 32; i++) { x[i + 1] += x[i] >> 8; r[i] = (uint8_t)(x[i] & 255); }
}
/* h = SHA-512(R || khoa || noi dung) da tinh san (tep lon doc tung khuc) ; 1 = chu ky dung */
static int ky_dung_bam(const uint8_t ky[64], const uint8_t khoa[32], uint8_t h[64]) {
    ky_f q[4], p[4], B[4]; uint8_t t[32];
    for (int i = 31; i >= 0; i--) { if (ky[32 + i] < ky_L[i]) break; if (ky[32 + i] > ky_L[i] || i == 0) return 0; }        /* S phai nho hon L */
    if (!ky_mo(q, khoa)) return 0;
    ky_rut(h); ky_nhan(p, q, h);
    memcpy(B[0], ky_X, sizeof(ky_f)); memcpy(B[1], ky_Y, sizeof(ky_f)); memcpy(B[2], ky_1, sizeof(ky_f)); ky_M(B[3], ky_X, ky_Y); ky_nhan(q, B, ky + 32); ky_cong(p, q);
    ky_f z, x, y; ky_mu(z, p[2], 253, 2, 4); ky_M(x, p[0], z); ky_M(y, p[1], z); ky_goi(t, y); t[31] ^= (uint8_t)(ky_le(x) << 7);
    return !ky_khac(t, ky);
}
