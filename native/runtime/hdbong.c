/* hdbong.c - them chieu sau cho may HD (nam trong gfx.c, sau hdtheme.c):
 *  1) Bong do theo huong nang (sh_cast): moi vat the / mon do cua nhan vat do bong DAI xuong mat dat phia truoc - ben phai
 *     (nguon sang o sau - trai - tren, cung huong voi khoi noi). Bong = hinh dang cua chinh vat, ep det + xo nghieng, nhat
 *     dan ve phia ngon. Bang danh dau (stencil) moi khung giu cho cho bong chong nhau khong bi toi gap doi.
 *     Client (HdUi) bao "duong chan" cua vat qua Graphics.setStrokeStyle(0x4A00yyyy).
 *  2) Cay lay theo gio (draw_img_sway): vat the tinh co nhieu mau xanh la (cay, bui) duoc ve lech tung hang theo hinh sin,
 *     goc dung yen, ngon lay nhieu nhat.
 *  3) Van noi (hd_bump): moi net ve trong anh nen / vat the tinh thanh go noi (mep trai-tren sang, mep phai-duoi toi).
 *  4) Nen thay cho mau den tron khi game xoa man hinh (ban do / phong nho hon man hinh): chuyen mau xanh dem.
 */
static inline void row_put(uint32_t *d, const uint32_t *s, int n, int kind);
static inline void row_fill(uint32_t *d, uint32_t c, int n);

#define HDF_PLANT 1
#define HDF_GLOW 2
#define NO_FOOT ((int32_t)0x80000000)
#define SH_SQ 0.34f
#define SH_SHX 0.44f

static uint8_t *sh_st;
static int sh_stw, sh_sth;
static const uint32_t *sh_tgt;
static int sh_cx0, sh_cy0, sh_cx1, sh_cy1;
static int fx_dem_cu;               /* ngay / dem cua khung truoc (gfx_hd_scene ghi) */
int gfx_fx_bong = 100;              /* % do dam cua bong do (0 = tat) */

/* bat dau ve the gioi: xoa bang danh dau, nho dich + vung ve (diem anh that) */
static void sh_begin(tgt *o) {
    size_t n = (size_t)o->w * o->h;
    if (!sh_st || sh_stw != o->w || sh_sth != o->h) {
        free(sh_st);
        sh_st = (uint8_t *)malloc(n);
        sh_stw = o->w;
        sh_sth = o->h;
    }
    if (sh_st) memset(sh_st, 0, n);
    sh_tgt = o->px;
    sh_cx0 = o->x0 * o->k;
    sh_cy0 = o->y0 * o->k;
    sh_cx1 = o->x1 * o->k;
    sh_cy1 = o->y1 * o->k;
    if (sh_cx0 < 0) sh_cx0 = 0;
    if (sh_cy0 < 0) sh_cy0 = 0;
    if (sh_cx1 > o->w) sh_cx1 = o->w;
    if (sh_cy1 > o->h) sh_cy1 = o->h;
}

/* 1 dong bong: diem X = ca..cb, mat na mp di toi (buoc 1) hoac lui (-1) ; st = muc toi da ap, a = do dam cua dong.
 * na = a * mat na >> 8 ; chi lam toi khi na > muc cu. Cho chua co bong (hau het) lam 8 diem 1 luot, con lai tung diem nhu ban 91 */
static inline void bong_diem(uint32_t *dp, uint8_t *st, int X, int cv, int a) {
    if (cv < 6) return;
    int na = a * cv >> 8, cu = st[X]; if (na <= cu) return;
    st[X] = (uint8_t)na;
    uint32_t f = cu ? (uint32_t)(((256 - na) << 8) / (256 - cu)) : (uint32_t)(256 - na), fb = f + ((256 - f) * 5 >> 4), v = dp[X];         /* kenh xanh duong toi it hon: bong hoi xanh (anh troi) */
    dp[X] = 0xFF000000u | ((((v & 0xFF0000u) * f) >> 8) & 0xFF0000u) | ((((v & 0x00FF00u) * f) >> 8) & 0x00FF00u) | (((v & 0xFFu) * fb) >> 8);
}
static void bong_dong(uint32_t *dp, uint8_t *st, const uint8_t *mp, int buoc, int ca, int cb, int a) {
    int X = ca;
#if defined(__ARM_NEON) || defined(__aarch64__)
    const uint16x8_t va = vdupq_n_u16((uint16_t)a), v6 = vdupq_n_u16(6), v256 = vdupq_n_u16(256);
    for (; X + 8 <= cb; X += 8, mp += buoc * 8) {
        uint8x8_t m8 = buoc > 0 ? vld1_u8(mp) : vrev64_u8(vld1_u8(mp - 7)); if (!vget_lane_u64(vreinterpret_u64_u8(m8), 0)) continue;
        uint8x8_t c8 = vld1_u8(st + X); uint16x8_t cv = vmovl_u8(m8), na = vshrq_n_u16(vmulq_u16(cv, va), 8), co = vandq_u16(vcgeq_u16(cv, v6), vcgtq_u16(na, vmovl_u8(c8))); uint8x8_t co8 = vmovn_u16(co);
        if (!vget_lane_u64(vreinterpret_u64_u8(co8), 0)) continue;
        if (vget_lane_u64(vreinterpret_u64_u8(vand_u8(co8, c8)), 0)) { for (int i = 0; i < 8; i++) bong_diem(dp, st, X + i, mp[buoc * i], a); continue; }
        vst1_u8(st + X, vbsl_u8(co8, vmovn_u16(na), c8));
        uint16x8_t f = vsubq_u16(v256, na), fb = vaddq_u16(f, vshrq_n_u16(vmulq_n_u16(na, 5), 4)); uint8x8x4_t d = vld4_u8((const uint8_t *)(dp + X));
        d.val[0] = vbsl_u8(co8, vshrn_n_u16(vmulq_u16(vmovl_u8(d.val[0]), fb), 8), d.val[0]); d.val[1] = vbsl_u8(co8, vshrn_n_u16(vmulq_u16(vmovl_u8(d.val[1]), f), 8), d.val[1]);
        d.val[2] = vbsl_u8(co8, vshrn_n_u16(vmulq_u16(vmovl_u8(d.val[2]), f), 8), d.val[2]); d.val[3] = vorr_u8(d.val[3], co8); vst4_u8((uint8_t *)(dp + X), d);
    }
#elif defined(__SSE2__)
    const __m128i z = _mm_setzero_si128(), va = _mm_set1_epi16((short)a), v5 = _mm_set1_epi16(5), v256 = _mm_set1_epi16(256), am = _mm_set1_epi32((int)0xFF000000u);
    for (; X + 8 <= cb; X += 8, mp += buoc * 8) {
        __m128i m8 = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(buoc > 0 ? mp : mp - 7)), z); if (_mm_movemask_epi8(_mm_cmpeq_epi16(m8, z)) == 0xFFFF) continue;
        if (buoc < 0) m8 = _mm_shuffle_epi32(_mm_shufflehi_epi16(_mm_shufflelo_epi16(m8, 0x1B), 0x1B), 0x4E);
        __m128i c = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(st + X)), z), na = _mm_srli_epi16(_mm_mullo_epi16(m8, va), 8), co = _mm_and_si128(_mm_cmpgt_epi16(m8, v5), _mm_cmpgt_epi16(na, c));
        if (!_mm_movemask_epi8(co)) continue;
        if (_mm_movemask_epi8(_mm_cmpeq_epi16(_mm_and_si128(co, c), z)) != 0xFFFF) { for (int i = 0; i < 8; i++) bong_diem(dp, st, X + i, mp[buoc * i], a); continue; }
        _mm_storel_epi64((__m128i *)(st + X), _mm_packus_epi16(_mm_or_si128(_mm_and_si128(co, na), _mm_andnot_si128(co, c)), z));
        __m128i f = _mm_sub_epi16(v256, na), fb = _mm_add_epi16(f, _mm_srli_epi16(_mm_mullo_epi16(na, v5), 4)), gl = _mm_unpacklo_epi16(f, f), gh = _mm_unpackhi_epi16(f, f), bl = _mm_unpacklo_epi16(fb, f), bh = _mm_unpackhi_epi16(fb, f);         /* thu tu kenh: B G | R A */
        for (int q = 0; q < 2; q++) {
            __m128i d = _mm_loadu_si128((const __m128i *)(dp + X + q * 4)), k = q ? _mm_unpackhi_epi16(co, co) : _mm_unpacklo_epi16(co, co), b0 = q ? bh : bl, g0 = q ? gh : gl;
            __m128i lo = _mm_srli_epi16(_mm_mullo_epi16(_mm_unpacklo_epi8(d, z), _mm_unpacklo_epi32(b0, g0)), 8), hi = _mm_srli_epi16(_mm_mullo_epi16(_mm_unpackhi_epi8(d, z), _mm_unpackhi_epi32(b0, g0)), 8), r = _mm_or_si128(_mm_packus_epi16(lo, hi), am);
            _mm_storeu_si128((__m128i *)(dp + X + q * 4), _mm_or_si128(_mm_and_si128(k, r), _mm_andnot_si128(k, d)));
        }
    }
#endif
    for (; X < cb; X++, mp += buoc) bong_diem(dp, st, X, *mp, a);
}

/* do bong cua vung anh (toa do logic xs, ys, w, h trong anh e; ve tai px, py tren dich) xuong mat dat duoi duong chan foot_l.
 * nho = manh cua nhan vat (dau, ao, quan... moi manh chi vai diem): khong ap nguong kich thuoc.
 * Dung mat na tinh san cua anh (e->shd: hinh dang ep det con 1/3 chieu cao, mep da lam mem): moi hang mat na -> 1 hang bong,
 * dich ngang (xo nghieng) + nhat dan theo do cao so voi chan. Bang danh dau giu muc toi DA ap o moi diem -> bong chong nhau
 * chi lay muc toi nhat, khong cong don. */
static void sh_cast(tgt *o, const hd_ent *e, int xs, int ys, int w, int h, int tr, int px, int py, int foot_l, int nho) {
    if (!sh_st || o->px != sh_tgt || o->w != sh_stw || gfx_fx_bong <= 0 || !e->shd) return;
    if (w > 460 || h > 460 || (tr != 0 && tr != 2)) return;
    if (nho ? (h < 2 || w < 2) : (h < 16 || w < 6)) return;
    int k = e->k;
#if defined(__linux__) && !defined(__ANDROID__)
    {
        static int lg = -1, dem;
        if (lg < 0) lg = getenv("J2N_BONGLOG") ? atoi(getenv("J2N_BONGLOG")) : 0;
        if (lg > 0 && (dem++ % lg) == 0)
            fprintf(stderr, "[bong] chan %d ve (%d,%d) %dx%d tr %d ty %d nho %d\n", foot_l, px, py, w, h, tr, o->ty, nho);
    }
#endif
    int FY = (foot_l + o->ty) * k;
    int DX = px * k, DY = py * k, PW = w * k, PH = h * k;
    int IH = e->h, IW = e->w, mh = e->shm;
    int X0 = xs * k, Y0 = ys * k;                       /* goc vung trong anh (diem anh that) */
    if (X0 < 0 || Y0 < 0 || X0 + PW > IW || Y0 + PH > IH) return;
    if (DY >= FY) return;                               /* ca vung nam duoi duong chan */
    {
        int day = DY + PH < FY ? DY + PH : FY;          /* mep duoi cua phan do bong */
        if (FY - day > (nho ? 90 : 40) * k) return;     /* vat lo lung cao tren mat dat (bong bay, chu noi...): khong do bong */
        if (DX + PW + (int)((FY - DY) * SH_SHX) + 4 * k < sh_cx0 || DX - 4 * k > sh_cx1) return;
    }
    int yeu = fx_dem_cu || !(gfx_canh_co & 1);          /* dem / trong nha: bong nhat hon */
    int a0 = (yeu ? 70 : 126) * gfx_fx_bong / 100, a1 = (yeu ? 26 : 52) * gfx_fx_bong / 100;
    int hmax = 64 * k;
    const uint8_t *m = e->shd;
    const uint16_t *sp = (const uint16_t *)(const void *)(m + SH_OFF(IW, mh));
    /* hang mat na r <-> hang anh giua yc = IH - 3r - 2; chi cac hang nam trong vung va tren duong chan */
    int r0 = (IH - (Y0 + PH)) / 3, r1 = (IH - Y0 + 2) / 3;
    if (r0 < 0) r0 = 0;
    if (r1 > mh) r1 = mh;
    for (int r = r0; r < r1; r++) {
        int yc = IH - 3 * r - 2;
        if (yc < Y0) yc = Y0;
        if (yc >= Y0 + PH) continue;
        int sy = DY + (yc - Y0);                        /* hang man hinh cua hang anh do */
        int hg = FY - sy;                               /* do cao so voi chan (diem anh that) */
        if (hg <= 0) continue;
        int Y = FY + hg / 3;
        if (Y < sh_cy0 || Y >= sh_cy1) continue;
        int ua = sp[r * 2], ub = sp[r * 2 + 1];         /* doan co bong tren hang (cot anh) */
        if (ua < X0) ua = X0;
        if (ub > X0 + PW) ub = X0 + PW;
        if (ub <= ua) continue;
        int lech = (int)(hg * SH_SHX);
        int a = hg >= hmax ? a1 : a0 - (a0 - a1) * hg / hmax;
        const uint8_t *mr = m + (size_t)r * IW;
        uint32_t *dp = o->px + (size_t)Y * o->w;
        uint8_t *st = sh_st + (size_t)Y * o->w;
        /* cot anh c -> X man hinh: khong lat: DX + (c - X0) + lech; lat ngang: DX + (X0 + PW - 1 - c) + lech */
        int xa, xb;
        if (tr == 2) {
            xa = DX + (X0 + PW - ub) + lech;
            xb = DX + (X0 + PW - ua) + lech;
        } else {
            xa = DX + (ua - X0) + lech;
            xb = DX + (ub - X0) + lech;
        }
        int ca = xa < sh_cx0 ? sh_cx0 : xa, cb = xb > sh_cx1 ? sh_cx1 : xb;
        if (cb <= ca) continue;
        /* con tro mat na ung voi X = ca, buoc +1 (khong lat) / -1 (lat ngang) */
        const uint8_t *mp = tr == 2 ? mr + (X0 + PW - 1 - (ca - lech - DX)) : mr + (X0 + (ca - lech - DX));
        int buoc = tr == 2 ? -1 : 1;
        bong_dong(dp, st, mp, buoc, ca, cb, a);
    }
}

/* cay lay theo gio: ve tung hang, hang cang cao lech cang nhieu (goc dung yen). 1 = da ve */
static int draw_img_sway(tgt *o, const uint32_t *src, int sstride, int k, int xs, int ys, int w, int h, int px, int py,
                         int kind) {
    if (w <= 0 || h < 20) return 0;
    int W0 = w * k, H0 = h * k;
    float tg = (float)(fx_ms() % 3600000) / 1000.0f;
    float amp = h * 0.03f;
    if (amp > 2.6f) amp = 2.6f;
    amp *= k;
    float ph = px * 0.045f + py * 0.02f;
    float s1 = sinf(tg * 1.25f + ph) * 0.68f + sinf(tg * 2.9f + ph * 1.7f) * 0.32f;
    int cx0 = o->x0 * k, cy0 = o->y0 * k, cx1 = o->x1 * k, cy1 = o->y1 * k;
    const uint32_t *base = src + (size_t)ys * k * sstride + (size_t)xs * k;
    for (int v = 0; v < H0; v++) {
        int Y = py * k + v;
        if (Y < cy0 || Y >= cy1) continue;
        float q = (float)(H0 - 1 - v) / (float)H0;
        int dx = (int)lroundf(amp * q * q * s1);
        int X0 = px * k + dx;
        int xa = X0 > cx0 ? X0 : cx0, xb = X0 + W0 < cx1 ? X0 + W0 : cx1;
        if (xb <= xa) continue;
        row_put(o->px + (size_t)Y * o->w + xa, base + (size_t)v * sstride + (xa - X0), xb - xa, kind);
    }
    return 1;
}

/* app 74: vat trang tri dong dua theo gio (HdVat.lay -> Graphics 0x4884..0x4886). 4 = cay / chum bong: nhu draw_img_sway;
 * 5 = day giang giua 2 cot: cot dung yen, day nhun va den, co, no... treo tren day dua qua lai (cang xa day cang dua nhieu, cho nay lech
 * pha cho kia nen khong dong deu nhau); 6 = mon treo 1 diem o tren (den long tren cot den): duoi dua, tren dung yen. 1 = da ve */
static inline uint32_t blend(uint32_t s, uint32_t d);
static int draw_img_gio(tgt *o, const uint32_t *src, int ss, int k, int xs, int ys, int w, int h, int tr, int px, int py, int kind, int lac) {
    if (tr != 0 || w <= 0 || h <= 0) return 0;
    if (lac == 4) return draw_img_sway(o, src, ss, k, xs, ys, w, h, px, py, kind);
    int W0 = w * k, H0 = h * k, cx0 = o->x0 * k, cy0 = o->y0 * k, cx1 = o->x1 * k, cy1 = o->y1 * k, X0 = px * k;
    const uint32_t *base = src + (size_t)ys * k * ss + (size_t)xs * k;
    float tg = (float)(fx_ms() % 3600000) / 1000.0f, ph = px * 0.043f + py * 0.017f;
    if (lac == 6) {
        float s1 = (sinf(tg * 1.7f + ph) * 0.7f + sinf(tg * 3.1f + ph * 1.6f) * 0.3f) * 1.5f * k;
        for (int v = 0; v < H0; v++) {
            int Y = py * k + v;
            if (Y < cy0 || Y >= cy1) continue;
            int d = X0 + (int)lroundf(s1 * v / H0), xa = d > cx0 ? d : cx0, xb = d + W0 < cx1 ? d + W0 : cx1;
            if (xb > xa) row_put(o->px + (size_t)Y * o->w + xa, base + (size_t)v * ss + (xa - d), xb - xa, kind);
        }
        return 1;
    }
    if (lac == 7) {                                     /* ban 88: vat noi tren nuoc (thuyen, thien nga, den sen): bap benh, troi qua lai theo phan nho cua diem game ; mep duoi chim nhe trong nuoc */
        int dy = (int)lroundf(k * 1.3f * sinf(tg * 1.35f + ph * 5)), dx = (int)lroundf(k * 2.6f * sinf(tg * .42f + ph * 3)), d = X0 + dx, xa = d > cx0 ? d : cx0, xb = d + W0 < cx1 ? d + W0 : cx1;
        if (xb > xa) for (int v = 0; v < H0; v++) { int Y = py * k + v + dy; if (Y < cy0 || Y >= cy1) continue; row_put(o->px + (size_t)Y * o->w + xa, base + (size_t)v * ss + (xa - d), xb - xa, kind); }
        return 1;
    }
    if (lac == 8 || lac == 9) {                         /* ban 88: rem lieu: chan tan dung yen, ngon la dua thanh song chay ngang ; lop sau dua nhe va lech pha nen thay chieu sau */
        enum { NB = 512 }; static float sa[NB], ca[NB]; int B = 2 * k, nb = (W0 + B - 1) / B, xa = X0 > cx0 ? X0 : cx0, xb = X0 + W0 < cx1 ? X0 + W0 : cx1; if (nb > NB || xb <= xa) return nb <= NB; const float bien = (lac == 8 ? 2.9f : 1.9f) * k, p0 = ph + (lac == 8 ? 0 : 1.7f);
        for (int b = 0; b < nb; b++) { float X = b * 2.f, g = tg * 1.12f + p0 - X * .034f, h = tg * 2.05f + p0 * 1.7f + X * .061f; sa[b] = sinf(g) + .34f * sinf(h); ca[b] = cosf(g) + .34f * cosf(h); }
        for (int v = 0; v < H0; v++) {
            int Y = py * k + v; if (Y < cy0 || Y >= cy1) continue; const uint32_t *s = base + (size_t)v * ss; uint32_t *d = o->px + (size_t)Y * o->w; float q = (v / (float)H0 - .16f) / .84f; if (q <= 0) { row_put(d + xa, s + (xa - X0), xb - xa, kind); continue; }
            float f = bien * powf(q, 1.45f), cb = cosf(q * 1.1f) * f, sb = -sinf(q * 1.1f) * f;
            for (int b = (xa - X0) / B; b < nb; b++) { int x = X0 + b * B, e = x + B < X0 + W0 ? x + B : X0 + W0, w = (int)floorf(sa[b] * cb + ca[b] * sb + .5f); if (x >= xb) break; if (x < xa) x = xa; if (e > xb) e = xb; int l = x - X0 - w; if (l < 0) { x -= l; l = 0; } if (l + e - x > W0) e = x + W0 - l; if (e > x) row_put(d + x, s + l, e - x, kind); }
        }
        return 1;
    }
    enum { DM = 1024 };
    static int16_t lx[DM], ly[DM], y0[DM];
    if (W0 > DM || w < 60) return 0;
    for (int x = 0; x < W0; x++) {
        float u = (x + 0.5f) / W0, e = u < 0.5f ? u : 1.0f - u, q = 4.0f * u * (1.0f - u);
        e = (e - 0.055f) / 0.075f;
        e = e < 0 ? 0 : e > 1 ? 1 : e * e * (3 - 2 * e);
        float X = (float)x / k;
        lx[x] = (int16_t)(256.0f * 2.1f * k * e * (sinf(tg * 1.7f + ph + X * 0.034f) * 0.7f + sinf(tg * 2.9f + ph * 1.4f - X * 0.021f) * 0.3f));
        ly[x] = (int16_t)lroundf(e * q * 0.7f * k * sinf(tg * 1.05f + ph * 0.7f));
        y0[x] = (int16_t)((h * 0.15f + h * 0.13f * q) * k);
    }
    int xa = X0 > cx0 ? X0 : cx0, xb = X0 + W0 < cx1 ? X0 + W0 : cx1, vd = H0 * 62 / 100, tam = 22 * k;
    if (xb <= xa) return 1;
    for (int v = 0; v < H0; v++) {
        int Y = py * k + v;
        if (Y < cy0 || Y >= cy1) continue;
        uint32_t *d = o->px + (size_t)Y * o->w;
        if (v >= vd) {                                  /* duoi day chi con 2 cot (dung yen) */
            row_put(d + xa, base + (size_t)v * ss + (xa - X0), xb - xa, kind);
            continue;
        }
        /* ve tung khuc 8 diem anh that (do lech doi rat cham theo chieu ngang nen cho noi khong lo): dung lenh ve hang nhanh san co */
        for (int X = xa; X < xb;) {
            int x = X - X0, x2 = (x & ~7) + 8, g = (x & ~7) + 4;
            if (g >= W0) g = W0 - 1;
            if (x2 > xb - X0) x2 = xb - X0;
            int n = x2 - x, sv = v - ly[g], xd = sv - y0[g], sx = x;
            X += n;
            if (sv < 0 || sv >= H0) continue;
            if (xd > 0) sx = x - (lx[g] * (xd > tam ? tam : xd) / tam >> 8);
            int c0 = sx < 0 ? -sx : 0, c1 = sx + n > W0 ? W0 - sx : n;
            if (c1 > c0) row_put(d + X0 + x + c0, base + (size_t)sv * ss + sx + c0, c1 - c0, kind);
        }
    }
    return 1;
}

/* co cua anh da phong to: cay (nhieu xanh la) / hao quang (nhieu diem ban trong suot) */
static int hd_flags(const uint32_t *px, int w, int h, int k, int mode) {
    size_t n = (size_t)w * h, xanh = 0, dac = 0, mo = 0;
    size_t buoc = n > 300000 ? 5 : 1;
    for (size_t i = 0; i < n; i += buoc) {
        uint32_t c = px[i];
        int a = c >> 24;
        if (a < 8) continue;
        if (a < 235) {
            mo++;
            continue;
        }
        dac++;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        if (g > r + 12 && g > b + 12) xanh++;
    }
    int fl = 0;
    if (mo * 100 > (mo + dac) * 34) fl |= HDF_GLOW;
    if ((mode & 64) && h >= 24 * k && dac > 0 && xanh * 100 >= dac * 30) fl |= HDF_PLANT;
    return fl;
}

/* van noi: sang = sang - manh * (L(x-d, y-d) - L(x+d, y+d)). luoi > 0: anh la bang o (canh o = luoi diem anh that) - khong
 * tinh qua ranh o (o canh nhau trong bang khong lien quan gi nhau) */
static void hd_bump(uint32_t *px, int w, int h, int k, int manh, int luoi) {
    size_t n = (size_t)w * h;
    if (n > 6000000 || w < 4 * k || h < 4 * k) return;
    uint8_t *L = (uint8_t *)malloc(n);
    if (!L) return;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        L[i] = (uint8_t)((((c >> 16) & 255) * 77 + ((c >> 8) & 255) * 150 + (c & 255) * 29) >> 8);
    }
    int d = k >= 4 ? 2 : 1;
    for (int y = d; y < h - d; y++) {
        if (luoi > 0) {
            int my = y % luoi;
            if (my < d || my >= luoi - d) continue;
        }
        uint32_t *row = px + (size_t)y * w;
        for (int x = d; x < w - d; x++) {
            uint32_t c = row[x];
            if ((c >> 24) < 128) continue;
            if (luoi > 0) {
                int mx = x % luoi;
                if (mx < d || mx >= luoi - d) continue;
            }
            size_t ia = (size_t)(y - d) * w + (x - d), ib = (size_t)(y + d) * w + (x + d);
            if ((px[ia] >> 24) < 128 || (px[ib] >> 24) < 128) continue;
            int e = (int)L[ia] - (int)L[ib];
            if (e > 72) e = 72;
            else if (e < -72) e = -72;
            int dl = -e * manh / 256;
            if (!dl) continue;
            int r = (int)((c >> 16) & 255) + dl, g = (int)((c >> 8) & 255) + dl, b = (int)(c & 255) + dl;
            r = r < 0 ? 0 : r > 255 ? 255 : r;
            g = g < 0 ? 0 : g > 255 ? 255 : g;
            b = b < 0 ? 0 : b > 255 ? 255 : b;
            row[x] = (c & 0xFF000000u) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        }
    }
    free(L);
}

/* nen thay cho mau den khi game xoa ca man hinh (dich da o diem anh that) */
static void fill_nen(tgt *o) {
    for (int y = 0; y < o->h; y++) {
        int t = y * 256 / (o->h > 1 ? o->h - 1 : 1);
        /* rat toi (gan den, nga xanh): hoa voi cac o den cua ban do trong nha, khong con den tron */
        uint32_t r = (uint32_t)(7 + (5 - 7) * t / 256), g = (uint32_t)(10 + (19 - 10) * t / 256), b = (uint32_t)(23 + (28 - 23) * t / 256);
        row_fill(o->px + (size_t)y * o->w, 0xFF000000u | (r << 16) | (g << 8) | b, o->w);
    }
}
