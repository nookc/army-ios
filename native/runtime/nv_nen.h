/* nv_nen.h - nen ETC2 RGBA ngay tren may (luong phu): 1 byte / diem thay vi 4 -> tam hinh cua 19 nguoi khac nhe di 4 lan, dua len GPU nhanh gap 4, GPU doc do ton bang thong. Moi may GLES 3.0 deu co san.
 * Nhanh la chinh: o phang hay mau chuyen em (phan lon tam hinh) -> che do phang ; con lai -> 2 nua kieu ETC1 (ca hai chieu cat) ; o co hai mau khac han nhau (mep net ve) -> che do T / H.
 * Sai so tinh theo trong so do 5, luc 8, lam 3 (tong 16) ; ca hai kieu nua va T / H deu lech theo truc xam nen loi cua 1 diem chi con phu thuoc 1 so s = tong trong so x lech mau */
typedef struct { int32_t c[4][16]; } nvo16;          /* 1 o 4 x 4: r g b a ; thu tu diem cua ETC: cot truoc, x * 4 + y */
static const int NVN_W[3] = {5, 8, 3}, NVN_L[8][2] = {{2, 8}, {5, 17}, {9, 29}, {13, 42}, {18, 60}, {24, 80}, {33, 106}, {47, 183}}, NVN_D[8] = {3, 6, 11, 16, 23, 32, 41, 64};
static inline int nvn_k(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
static inline nvi4 nvn_k4(nvi4 v) { v &= ~(v >> 31); nvi4 m = v > 255; return (v & ~m) | (m & 255); }          /* 4 so mot lan */
static void nvn_ghi(uint8_t *o, uint32_t a, uint32_t b) { for (int i = 0; i < 4; i++) { o[i] = (uint8_t)(a >> (24 - 8 * i)); o[4 + i] = (uint8_t)(b >> (24 - 8 * i)); } }
/* 3 bit cao + 1 bit dau de kenh nay TRAN (bao cho may giai ma biet la che do moi): v2 = 2 bit thap cua mau goc, d2 = 2 bit thap cua so chenh ; tra 5 bit goc | 3 bit chenh << 8 */
static inline int nvn_tran(int v2, int d2) { return v2 + d2 < 4 ? v2 | (4 | d2) << 8 : 28 | v2 | d2 << 8; }
/* ---- che do phang: 3 mau O (goc), H (phai), V (duoi), binh phuong nho nhat ; tra sai so, chua ghi */
static int nvn_phang(const nvo16 *p, int q[3][3]) {
    int e = 0; for (int c = 0; c < 3; c++) {
        const int32_t *v = p->c[c]; int S = 0, X = 0, Y = 0, mx = c == 1 ? 127 : 63; for (int x = 0; x < 4; x++) { const int32_t *a = v + x * 4; int t = a[0] + a[1] + a[2] + a[3]; S += t; X += t * (2 * x - 3); Y += 3 * (a[3] - a[0]) + a[2] - a[1]; }
        /* don vi 1/80: tb = S * 5 ; doc = X / 40 ; O = tb - 1,5 doc x - 1,5 doc y */ int O = S * 5 - 3 * X - 3 * Y, w[3] = {O, O + 8 * X, O + 8 * Y}, z[3]; for (int k = 0; k < 3; k++) { int t = (w[k] * mx + 10200) / 20400; t = w[k] < 0 ? 0 : t > mx ? mx : t; q[k][c] = t; z[k] = c == 1 ? t << 1 | t >> 6 : t << 2 | t >> 4; }
        int dx = z[1] - z[0], dy = z[2] - z[0]; const nvi4 Y4 = {0, 1, 2, 3}; nvi4 s = {0, 0, 0, 0}; for (int x = 0; x < 4; x++) { nvi4 a; memcpy(&a, v + x * 4, 16); nvi4 r = nvn_k4((Y4 * dy + (x * dx + 4 * z[0] + 2)) >> 2) - a; s += r * r; } e += (s[0] + s[1] + s[2] + s[3]) * NVN_W[c]; }
    return e;
}
static void nvn_ghi_phang(int q[3][3], uint8_t *o) {
    int R = q[0][0], G = q[0][1], B = q[0][2], RH = q[1][0], t = nvn_tran(B >> 3 & 3, B >> 1 & 3); uint32_t a = (uint32_t)(R << 25 | (G >> 6) << 24 | (G & 63) << 17 | (B >> 5) << 16 | (t & 31) << 11 | (t >> 8) << 8 | (B & 1) << 7 | (RH >> 1) << 2 | 2 | (RH & 1));
    /* do va luc KHONG duoc tran: chinh bit bo khong */ int d = (int)(a >> 24 & 7); d -= d > 3 ? 8 : 0; if ((int)(a >> 27 & 15) + d < 0) a |= 0x80000000u; d = (int)(a >> 16 & 7); d -= d > 3 ? 8 : 0; if ((int)(a >> 19 & 15) + d < 0) a |= 1u << 23;
    nvn_ghi(o, a, (uint32_t)q[1][1] << 25 | (uint32_t)q[1][2] << 19 | (uint32_t)q[2][0] << 13 | (uint32_t)q[2][1] << 6 | (uint32_t)q[2][2]);
}
/* ---- 1 nua o (8 diem, goc mau b): s = lech co trong so ; tra sai so nho nhat trong 8 bang, *t = bang */
static inline int nvn_nua(const int32_t p[3][8], const int *b, int32_t *s, int *t) {
    nvi4 A[2], E = {0, 0, 0, 0}; for (int q = 0; q < 2; q++) { nvi4 r, g, l; memcpy(&r, p[0] + q * 4, 16); memcpy(&g, p[1] + q * 4, 16); memcpy(&l, p[2] + q * 4, 16); r -= b[0]; g -= b[1]; l -= b[2]; nvi4 z = r * 5 + g * 8 + l * 3, d = z >> 31; memcpy(s + q * 4, &z, 16); A[q] = (z ^ d) - d; E += r * r * 5 + g * g * 8 + l * l * 3; }
    /* chi thu 4 bang quanh do lech lon nhat (bang nho qua hay to qua khong bao gio thang) */ int mx = 0, m = 1 << 30, k = 0; for (int i = 0; i < 4; i++) { if (A[0][i] > mx) mx = A[0][i]; if (A[1][i] > mx) mx = A[1][i]; } while (k < 4 && NVN_L[k][1] * 32 < mx) k++;
    for (int c = k + 4; k < c; k++) { int u = NVN_L[k][0], v = NVN_L[k][1], n = 8 * (u + v); nvi4 r = {0, 0, 0, 0}; for (int q = 0; q < 2; q++) { nvi4 z = A[q] < n; r += (z & (16 * u * u - A[q] * (2 * u))) | (~z & (16 * v * v - A[q] * (2 * v))); } int e = r[0] + r[1] + r[2] + r[3]; if (e < m) { m = e; *t = k; } } return E[0] + E[1] + E[2] + E[3] + m;
}
typedef struct { int e, cat, rieng, q[2][3], t[2]; int32_t s[2][8]; } nvn1;          /* ket qua ETC1: cat 0 trai / phai, 1 tren / duoi ; rieng = 1: moi nua 4 bit, 0: 5 bit + chenh */
/* luong tu hai mau goc (tong 8 diem moi kenh, don vi 1/8) roi tinh sai so ca o */
static int nvn_thu(const int32_t p[2][3][8], const int tb[2][3], nvn1 *o) {
    int b[2][3], ok = 1; for (int c = 0; c < 3; c++) { for (int h = 0; h < 2; h++) { int t = (nvn_k(tb[h][c] >> 3) * 8 == 0 && tb[h][c] <= 0 ? 0 : tb[h][c] > 2040 ? 2040 : tb[h][c]); o->q[h][c] = (t * 31 + 1020) / 2040; } int d = o->q[1][c] - o->q[0][c]; ok &= d >= -4 && d <= 3; } o->rieng = !ok;
    for (int h = 0; h < 2; h++) for (int c = 0; c < 3; c++) { int t = tb[h][c] < 0 ? 0 : tb[h][c] > 2040 ? 2040 : tb[h][c]; if (!ok) { o->q[h][c] = (t * 15 + 1020) / 2040; b[h][c] = o->q[h][c] * 17; } else b[h][c] = o->q[h][c] << 3 | o->q[h][c] >> 2; }
    return o->e = nvn_nua(p[0], b[0], o->s[0], &o->t[0]) + nvn_nua(p[1], b[1], o->s[1], &o->t[1]);
}
static inline int nvn_cho(int cat, int h, int i) { return cat ? (i >> 1) * 4 + h * 2 + (i & 1) : h * 8 + i; }          /* diem thu i cua nua h -> x * 4 + y */
static void nvn_etc1(const nvo16 *p, nvn1 *o) {
    o->e = 1 << 30; int32_t P[2][2][3][8]; for (int c = 0; c < 3; c++) { const int32_t *v = p->c[c]; memcpy(P[0][0][c], v, 32); memcpy(P[0][1][c], v + 8, 32); for (int x = 0; x < 4; x++) { memcpy(P[1][0][c] + x * 2, v + x * 4, 8); memcpy(P[1][1][c] + x * 2, v + x * 4 + 2, 8); } }          /* xep nhu nvn_cho */
    for (int k = 0; k < 2; k++) { int tb[2][3]; for (int h = 0; h < 2; h++) for (int c = 0; c < 3; c++) { int t = 0; for (int i = 0; i < 8; i++) t += P[k][h][c][i]; tb[h][c] = t; } nvn1 z; z.cat = k; if (nvn_thu(P[k], tb, &z) < o->e) *o = z; }
    /* chinh lai mau goc theo cac muc lech vua chon (toi da 2 lan) */ for (int l = 0; l < 2 && o->e > 3000; l++) { nvn1 z; int tb[2][3], k = z.cat = o->cat; for (int h = 0; h < 2; h++) { int m = 0, u = NVN_L[o->t[h]][0], v = NVN_L[o->t[h]][1]; for (int i = 0; i < 8; i++) { int s = o->s[h][i], a = s < 0 ? -s : s, d = a < 8 * (u + v) ? u : v; m += s < 0 ? -d : d; } for (int c = 0; c < 3; c++) { int t = -m; for (int i = 0; i < 8; i++) t += P[k][h][c][i]; tb[h][c] = t; } } if (nvn_thu(P[k], tb, &z) < o->e) *o = z; else break; }
}
static void nvn_ghi_etc1(const nvn1 *z, uint8_t *o) {
    uint32_t a = 0, b = 0; for (int c = 0; c < 3; c++) { int sh = 24 - 8 * c; a |= (uint32_t)(z->rieng ? z->q[0][c] << 4 | z->q[1][c] : z->q[0][c] << 3 | ((z->q[1][c] - z->q[0][c]) & 7)) << sh; } a |= (uint32_t)(z->t[0] << 5 | z->t[1] << 2 | !z->rieng << 1 | z->cat);
    for (int h = 0; h < 2; h++) for (int i = 0; i < 8; i++) { int s = z->s[h][i], u = s < 0 ? -s : s, j = nvn_cho(z->cat, h, i); b |= (uint32_t)(s < 0) << (16 + j) | (uint32_t)(u >= 8 * (NVN_L[z->t[h]][0] + NVN_L[z->t[h]][1])) << j; } nvn_ghi(o, a, b);
}
/* ---- T / H: hai cum mau. T: cum A 1 mau, cum B 3 muc sang ; H: moi cum 2 muc sang. Chi thu khi cach tren con loi nhieu ; tra 1 neu tot hon gh (da ghi vao o) */
static int nvn_th(const nvo16 *p, int gh, uint8_t *o) {
    /* tach cum theo kenh chenh nhieu nhat, chinh 2 lan */ int k0 = 0, rm = -1; for (int c = 0; c < 3; c++) { int a = 255, b = 0; for (int i = 0; i < 16; i++) { int v = p->c[c][i]; if (v < a) a = v; if (v > b) b = v; } int r = (b - a) * (NVN_W[c] + 6); if (r > rm) { rm = r; k0 = c; } } int g = 0; for (int i = 0; i < 16; i++) g += p->c[k0][i]; uint8_t cu[16]; for (int i = 0; i < 16; i++) cu[i] = p->c[k0][i] * 16 > g;
    int q[2][3], b[2][3]; for (int l = 0; l < 3; l++) { int s[2][3] = {{0}}, n[2] = {0, 0}; for (int i = 0; i < 16; i++) { n[cu[i]]++; for (int c = 0; c < 3; c++) s[cu[i]][c] += p->c[c][i]; } if (!n[0] || !n[1]) return 0; for (int h = 0; h < 2; h++) for (int c = 0; c < 3; c++) { q[h][c] = (s[h][c] * 15 + n[h] * 127) / (n[h] * 255); b[h][c] = q[h][c] * 17; }
        for (int i = 0; i < 16; i++) { int e[2]; for (int h = 0; h < 2; h++) { int r = p->c[0][i] - b[h][0], g_ = p->c[1][i] - b[h][1], t = p->c[2][i] - b[h][2]; e[h] = 5 * r * r + 8 * g_ * g_ + 3 * t * t; } cu[i] = e[1] < e[0]; } }
    int32_t s[2][16], E[2][16]; for (int h = 0; h < 2; h++) for (int i = 0; i < 16; i++) { int r = p->c[0][i] - b[h][0], g_ = p->c[1][i] - b[h][1], t = p->c[2][i] - b[h][2]; s[h][i] = 5 * r + 8 * g_ + 3 * t; E[h][i] = 5 * r * r + 8 * g_ * g_ + 3 * t * t; }
    int bk = -1, bd = 0, be = gh; nvi4 F[2][4], G[2][4]; for (int h = 0; h < 2; h++) for (int i = 0; i < 4; i++) { memcpy(F[h] + i, E[h] + i * 4, 16); memcpy(G[h] + i, s[h] + i * 4, 16); nvi4 t = G[h][i] >> 31; G[h][i] = (G[h][i] ^ t) - t; }
#define NVN_NHO(a, b) (((a) & ((a) < (b))) | ((b) & ~((a) < (b))))
    for (int d = 0; d < 8; d++) { int D = NVN_D[d], D2 = 16 * D * D; nvi4 h_ = {0, 0, 0, 0}, t0 = h_, t1 = h_; for (int i = 0; i < 4; i++) { nvi4 a = F[0][i] + D2 - G[0][i] * (2 * D), b = F[1][i] + D2 - G[1][i] * (2 * D), m = NVN_NHO(F[0][i], F[1][i]); h_ += NVN_NHO(a, b); t0 += NVN_NHO(b, m); t1 += NVN_NHO(a, m); }
        int eT[2] = {t0[0] + t0[1] + t0[2] + t0[3], t1[0] + t1[1] + t1[2] + t1[3]}, eH = h_[0] + h_[1] + h_[2] + h_[3]; if (eH < be) { be = eH; bk = 2; bd = d; } for (int h = 0; h < 2; h++) if (eT[h] < be) { be = eT[h]; bk = h; bd = d; } }
    if (bk < 0) return 0; int D = NVN_D[bd], D2 = 16 * D * D; uint32_t a, x = 0;
    if (bk < 2) {          /* T: cum bk = A (1 mau) */ const int *A = q[bk], *B = q[!bk]; int t = nvn_tran(A[0] >> 2, A[0] & 3); a = (uint32_t)(t & 31) << 27 | (uint32_t)(t >> 8) << 24 | (uint32_t)(A[1] << 20 | A[2] << 16 | B[0] << 12 | B[1] << 8 | B[2] << 4 | (bd >> 1) << 2 | 2 | (bd & 1));
        for (int i = 0; i < 16; i++) { int l = E[!bk][i] + D2 - 2 * D * abs(s[!bk][i]), m = E[bk][i], v = 0; if (E[!bk][i] < m) { m = E[!bk][i]; v = 2; } if (l < m) v = s[!bk][i] < 0 ? 3 : 1; x |= (uint32_t)(v >> 1) << (16 + i) | (uint32_t)(v & 1) << i; } }
    else {          /* H: thu tu hai mau mang 1 bit cua bang lech */ int v0 = q[0][0] << 8 | q[0][1] << 4 | q[0][2], v1 = q[1][0] << 8 | q[1][1] << 4 | q[1][2], h0 = (v0 >= v1) == (bd & 1) ? 0 : 1; if (v0 == v1 && !(bd & 1)) return 0; const int *A = q[h0], *B = q[!h0]; int t = nvn_tran((A[1] & 1) << 1 | A[2] >> 3, A[2] >> 1 & 3);
        a = (uint32_t)A[0] << 27 | (uint32_t)(A[1] >> 1) << 24 | (uint32_t)(t & 31) << 19 | (uint32_t)(t >> 8) << 16 | (uint32_t)((A[2] & 1) << 15 | B[0] << 11 | B[1] << 7 | B[2] << 3 | (bd >> 2) << 2 | 2 | (bd >> 1 & 1)); /* do khong duoc tran */ { int d = A[1] >> 1; d -= d > 3 ? 8 : 0; if (A[0] + d < 0) a |= 0x80000000u; }
        for (int i = 0; i < 16; i++) { int l0 = E[h0][i] - 2 * D * abs(s[h0][i]), l1 = E[!h0][i] - 2 * D * abs(s[!h0][i]), h = l1 < l0, v = h * 2 + (s[h ? !h0 : h0][i] < 0); x |= (uint32_t)(v >> 1) << (16 + i) | (uint32_t)(v & 1) << i; } }
    nvn_ghi(o, a, x); return 1;
}
/* ---- kenh a (do bong hoac do trong) */
static void nvn_a(const int32_t *v, uint8_t *o) {
    static const int8_t M[16][8] = {{-3, -6, -9, -15, 2, 5, 8, 14}, {-3, -7, -10, -13, 2, 6, 9, 12}, {-2, -5, -8, -13, 1, 4, 7, 12}, {-2, -4, -6, -13, 1, 3, 5, 12}, {-3, -6, -8, -12, 2, 5, 7, 11}, {-3, -7, -9, -11, 2, 6, 8, 10}, {-4, -7, -8, -11, 3, 6, 7, 10}, {-3, -5, -8, -11, 2, 4, 7, 10}, {-2, -6, -8, -10, 1, 5, 7, 9}, {-2, -5, -8, -10, 1, 4, 7, 9}, {-2, -4, -8, -10, 1, 3, 7, 9}, {-2, -5, -7, -10, 1, 4, 6, 9}, {-3, -4, -7, -10, 2, 3, 6, 9}, {-1, -2, -3, -10, 0, 1, 2, 9}, {-4, -6, -8, -9, 3, 5, 7, 8}, {-3, -5, -7, -9, 2, 4, 6, 8}};
    int a = 255, b = 0; for (int i = 0; i < 16; i++) { if (v[i] < a) a = v[i]; if (v[i] > b) b = v[i]; } if (a == b) { static const uint8_t F[7] = {0x1d, 0x92, 0x49, 0x24, 0x92, 0x49, 0x24}; o[0] = (uint8_t)a; memcpy(o + 1, F, 7); return; }          /* bang 13, he so 1, muc 0 */
    static const uint8_t THU[6] = {0, 2, 5, 10, 13, 15}; int m = 1 << 30, bt = 0, bg = 0, bh = 1; /* lech trung binh duoi 2 / 255 la du */ nvi4 V[4]; memcpy(V, v, 64); for (int k = 0; k < 6 && m > 48; k++) { int t = THU[k], lo = M[t][3], hi = M[t][7], h = ((b - a) * 2 + hi - lo) / (2 * (hi - lo)); h = h < 1 ? 1 : h > 15 ? 15 : h; int g = nvn_k((a + b - (lo + hi) * h + 1) >> 1); nvi4 e[4]; for (int j = 0; j < 4; j++) e[j] = (nvi4){1 << 20, 1 << 20, 1 << 20, 1 << 20};
        for (int j = 0; j < 8; j++) { int w = nvn_k(g + M[t][j] * h); for (int i = 0; i < 4; i++) { nvi4 d = V[i] - w; d *= d; nvi4 z = d < e[i]; e[i] = (d & z) | (e[i] & ~z); } } nvi4 r = e[0] + e[1] + e[2] + e[3]; int s = r[0] + r[1] + r[2] + r[3]; if (s < m) { m = s; bt = t; bg = g; bh = h; } }
    nvi4 e[4], J[4]; for (int i = 0; i < 4; i++) { e[i] = (nvi4){1 << 20, 1 << 20, 1 << 20, 1 << 20}; J[i] = (nvi4){0, 0, 0, 0}; } for (int j = 0; j < 8; j++) { int w = nvn_k(bg + M[bt][j] * bh); for (int i = 0; i < 4; i++) { nvi4 d = V[i] - w; d *= d; nvi4 z = d < e[i]; e[i] = (d & z) | (e[i] & ~z); J[i] = (z & j) | (J[i] & ~z); } }
    uint64_t x = 0; for (int i = 0; i < 16; i++) x = x << 3 | (uint64_t)J[i >> 2][i & 3]; o[0] = (uint8_t)bg; o[1] = (uint8_t)(bh << 4 | bt); for (int i = 0; i < 6; i++) o[2 + i] = (uint8_t)(x >> (40 - 8 * i));
}
/* a: RGBA 8 bit, w x h (le 4 thi o cuoi lap lai mep) -> o: 16 byte moi o 4 x 4 (GL_COMPRESSED_RGBA8_ETC2_EAC) */
static void nv_etc2(const uint8_t *a, int w, int h, uint8_t *o) {
    uint32_t cu = 0; uint8_t lu[16]; int co = 0; for (int j = 0; j < h; j += 4) for (int i = 0; i < w; i += 4, o += 16) {
        int32_t d[16]; if (i + 4 <= w && j + 4 <= h) for (int y = 0; y < 4; y++) memcpy(d + y * 4, a + ((size_t)(j + y) * w + i) * 4, 16); else for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { int X = i + x < w ? i + x : w - 1, Y = j + y < h ? j + y : h - 1; memcpy(d + y * 4 + x, a + ((size_t)Y * w + X) * 4, 4); }
        nvi4 R[4], z; memcpy(R, d, 64); z = (R[0] ^ d[0]) | (R[1] ^ d[0]) | (R[2] ^ d[0]) | (R[3] ^ d[0]); int tron = !(z[0] | z[1] | z[2] | z[3]); if (tron && co && (uint32_t)d[0] == cu) { memcpy(o, lu, 16); continue; }          /* nua tam hinh la o 1 mau (cho trong, mang phang): dung lai o 1 mau truoc do */
        nvo16 p; int32_t t[16]; for (int x = 0; x < 4; x++) for (int y = 0; y < 4; y++) t[x * 4 + y] = d[y * 4 + x]; for (int x = 0; x < 4; x++) { nvi4 v; memcpy(&v, t + x * 4, 16); for (int c = 0; c < 4; c++) { nvi4 u = v >> (8 * c) & 255; memcpy(p.c[c] + x * 4, &u, 16); } }
        nvn_a(p.c[3], o); int q[3][3], e = nvn_phang(&p, q); if (tron || e < 1100) { nvn_ghi_phang(q, o + 8); if (tron) { cu = (uint32_t)d[0]; co = 1; memcpy(lu, o, 16); } continue; } nvn1 n; nvn_etc1(&p, &n); int m = n.e < e ? n.e : e; if (m > 9000 && nvn_th(&p, m, o + 8)) continue; if (n.e < e) nvn_ghi_etc1(&n, o + 8); else nvn_ghi_phang(q, o + 8); }
}
/* ================================================================ hinh -> GPU: luong phu lam san moi tang, luong ve chi viec chep len tung khuc */
/* 1 tang thu nho: trung binh 4 diem, ca 4 kenh (mau nhan do trong hay khong tuy nguoi goi) ; canh le thi bo cot / hang cuoi */
static void nvh_nho(const uint8_t *a, int w, int h, uint8_t *b) {
    for (int j = 0; j < h / 2; j++) { const uint32_t *restrict p = (const uint32_t *)(const void *)a + (size_t)(j * 2) * w, *restrict q = p + w; uint32_t *restrict o = (uint32_t *)(void *)b + (size_t)j * (w / 2); for (int i = 0; i < w / 2; i++) { uint32_t x = p[i * 2], y = p[i * 2 + 1], z = q[i * 2], t = q[i * 2 + 1]; o[i] = (((x & 0xff00ffu) + (y & 0xff00ffu) + (z & 0xff00ffu) + (t & 0xff00ffu) + 0x20002u) >> 2 & 0xff00ffu) | (((x >> 8 & 0xff00ffu) + (y >> 8 & 0xff00ffu) + (z >> 8 & 0xff00ffu) + (t >> 8 & 0xff00ffu) + 0x20002u) >> 2 & 0xff00ffu) << 8; } }
}
static inline int nvh_co(const nvhinh *o, int m) { int w = o->w >> m, h = o->h >> m; return o->nen ? ((w + 3) / 4) * ((h + 3) / 4) * (o->nen > 1 ? 8 : 16) : w * h * 4; }          /* byte cua tang m ; nen = 2: ETC2 khong co do trong (g3mh.h), nua dung luong */
/* luong phu: nhan luon vung nho rgba (malloc, w x h x 4), toi da so tang (dung truoc khi canh nho hon 4) ; nen = 1: ETC2. Het bo nho thi it tang hon hoac de nguyen RGBA8 */
static void nvh_lam(nvhinh *o, uint8_t *rgba, int w, int h, int so, int nen) {
    memset(o, 0, sizeof *o); o->w = w; o->h = h; o->p[0] = rgba; if (!rgba) return; o->so = 1; for (int m = 1; m < so && m < NV_TANG && w >> m > 3 && h >> m > 3; m++) { if (!(o->p[m] = (uint8_t *)malloc((size_t)(w >> m) * (h >> m) * 4))) break; nvh_nho(o->p[m - 1], w >> (m - 1), h >> (m - 1), o->p[m]); o->so++; }
    if (!nen) return; uint8_t *z[NV_TANG] = {0}; o->nen = 1; for (int m = 0; m < o->so; m++) if (!(z[m] = (uint8_t *)malloc((size_t)nvh_co(o, m)))) nen = 0; if (!nen) { o->nen = 0; for (int m = 0; m < o->so; m++) free(z[m]); return; }          /* du cho cho moi tang moi lam: khong duoc tang nen tang khong */
    for (int m = 0; m < o->so; m++) { nv_etc2(o->p[m], w >> m, h >> m, z[m]); free(o->p[m]); o->p[m] = z[m]; }
}
static void nvh_bo(nvhinh *o) { for (int m = 0; m < NV_TANG; m++) { free(o->p[m]); o->p[m] = 0; } }
/* luong ve: chep tiep toi khi het *con byte cua khung nay. 1 = du ca (o->tex), 0 = khung sau goi tiep. loc: khu mo khi nhin nghieng (1, 4, 8) */
static int nvh_len(nvhinh *o, int *con, int loc) {
    const GLenum T = GL_TEXTURE_2D, kieu = o->nen > 1 ? GL_COMPRESSED_RGB8_ETC2 : o->nen ? GL_COMPRESSED_RGBA8_ETC2_EAC : GL_RGBA8; if (!o->so) return 1; glActiveTexture(GL_TEXTURE0);
    if (!o->tex) { if (*con < 60000) return 0; glGenTextures(1, &o->tex); glBindTexture(T, o->tex); glTexStorage2D(T, o->so, kieu, o->w, o->h); glTexParameteri(T, GL_TEXTURE_MAX_LEVEL, o->so - 1); /* tam hinh khong du toi tang 1 x 1: vai trinh dieu khien khong tu kep so tang -> coi la hinh thieu, doc ra den */ glTexParameteri(T, GL_TEXTURE_MIN_FILTER, o->so > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(T, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(T, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(T, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); if (loc > 1) glTexParameterf(T, GL_TEXTURE_MAX_ANISOTROPY_EXT, (float)loc); if (glGetError() == GL_OUT_OF_MEMORY) g3_het = 1; }
    glBindTexture(T, o->tex); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); while (o->m < o->so) {
        int m = o->m, w = o->w >> m, h = o->h >> m, hg = o->nen ? 4 : 1, bh = o->nen ? (w + 3) / 4 * (o->nen > 1 ? 8 : 16) : w * 4, cl = (h - o->hang + hg - 1) / hg, n = *con / bh; if (n < 1) return 0; if (n > cl) n = cl; int y = o->hang, cao = y + n * hg > h ? h - y : n * hg; const uint8_t *p = o->p[m] + (size_t)(y / hg) * bh;          /* bh: byte 1 hang (nen: 1 hang o 4 x 4) */
        if (o->nen) glCompressedTexSubImage2D(T, m, 0, y, w, cao, kieu, n * bh, p); else glTexSubImage2D(T, m, 0, y, w, cao, GL_RGBA, GL_UNSIGNED_BYTE, p); *con -= n * bh; o->hang += cao; if (o->hang >= h) { o->hang = 0; o->m++; } }
    return 1;
}
