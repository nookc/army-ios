/*
 * ngnoi.c - ban 78: NEN GACH NOI KHOI 3D (quan tri 28/12: "nen cung phai chuyen dong vip"). Gop vao nengach.c.
 * Goi nen co them phan 11 (ban do so vien: moi vien gach trong o lap 1 so, 0 = khe) va phan 12 (tham so). Moi khung: mot dot song chay cheo qua nen, vien nao toi luot thi
 * nho len khoi mat dat (co mat dung phia truoc, khe quanh no ho sang), qua dinh song thi ha xuong ; buoc chan tha 1 vong song nho lan ra ; lac dac vai vien tu nho len ha xuong ;
 * dia tron (hinh chim tron) dang ca tam luc no phat sang. Chi nhung o 24 x 24 dang co vien nho moi ve cach nay, con lai ve thang nhu cu.
 */
#ifdef NG_NOI_KIEU
#define NG_HM 6                 /* diem: nho cao nhat */
typedef struct { int co, quet, sang /* phan tram: vien nho len sang them bao nhieu (nen trang de thap khoi loa) */, m1[3], m2[3], kh[3], khd, qm[3]; float cao, buoc, rong, toc, roi, dia; } ng_np;
typedef struct { uint8_t *id; int8_t *nm[3]; float cx[256], cy[256]; uint8_t ds[16][96], nds[16]; ng_np p; } ng_3d;
#else
static void ng_3d_bo(ng_3d *d) { free(d->id); for (int i = 0; i < 3; i++) free(d->nm[i]); memset(d, 0, sizeof *d); }
static void ng_3d_doc(ng_np *p, const uint8_t *b, int n) {
    memset(p, 0, sizeof *p); if (!b || n < 20) return; p->cao = b[0] / 8.f; p->buoc = b[1] * 8.f; p->rong = b[2] * 2.f; p->toc = b[3]; p->roi = b[4] / 8.f; p->quet = b[5]; for (int i = 0; i < 3; i++) { p->m1[i] = b[6 + i]; p->m2[i] = b[9 + i]; p->kh[i] = b[12 + i]; p->qm[i] = b[17 + i]; } p->khd = b[15]; p->dia = b[16] / 8.f; p->sang = n > 20 && b[20] ? b[20] : 100;
    if (p->cao > NG_HM) p->cao = NG_HM; if (p->dia > NG_HM) p->dia = NG_HM; p->co = p->buoc >= 60 && p->rong >= 8 && p->rong * 2 < p->buoc;
}
/* ban do so vien o net that + tam tung vien + vien nao nam trong o 24 x 24 nao */
static int ng_3d_so(ng_3d *d, const uint8_t *s, int sw, int k) {
    int W = 96 * k; d->id = (uint8_t *)malloc((size_t)W * W); if (!d->id) return 0;
    for (int y = 0; y < W; y++) { const uint8_t *p = s + (size_t)((2 * y + 1) * sw / (2 * W)) * sw; uint8_t *q = d->id + (size_t)y * W; for (int x = 0; x < W; x++) q[x] = p[(2 * x + 1) * sw / (2 * W)]; }
    static float C[256][4]; memset(C, 0, sizeof C); float co[576], si[576]; if (sw > 576) return 0; for (int i = 0; i < sw; i++) { co[i] = cosf((i + .5f) * 6.2831853f / sw); si[i] = sinf((i + .5f) * 6.2831853f / sw); }
    for (int y = 0; y < sw; y += 2) for (int x = 0; x < sw; x += 2) { float *c = C[s[(size_t)y * sw + x]]; c[0] += co[x]; c[1] += si[x]; c[2] += co[y]; c[3] += si[y]; }
    for (int i = 0; i < 256; i++) { float a = atan2f(C[i][1], C[i][0]) * 96 / 6.2831853f, b = atan2f(C[i][3], C[i][2]) * 96 / 6.2831853f; d->cx[i] = a < 0 ? a + 96 : a; d->cy[i] = b < 0 ? b + 96 : b; }
    for (int o = 0; o < 16; o++) { uint8_t co_[256] = {0}; int gx = (o & 3) * 24 * k, gy = (o >> 2) * 24 * k; for (int y = gy; y < gy + (24 + NG_HM) * k; y++) { const uint8_t *q = d->id + (size_t)(y % W) * W + gx; for (int x = 0; x < 24 * k; x++) co_[q[x]] = 1; } int n = 0; for (int i = 1; i < 255; i++) if (co_[i] && n < 96) d->ds[o][n++] = (uint8_t)i; d->nds[o] = (uint8_t)n; }
    return 1;
}
/* go noi: phap tuyen tu mep vien + van sang toi cua hinh. a = anh, id lap theo W (co the null), net = mat na net hinh chim */
static int8_t *ng_3d_go(const uint32_t *a, int w, int h, int k, const uint8_t *id, int W, int lx, const uint32_t *net, int cuon) {
    if (!a) return 0; size_t n = (size_t)w * h; float *f = (float *)malloc(n * 8); int8_t *o = (int8_t *)malloc(n * 2); if (!f || !o) { free(f); free(o); return 0; } float *g = f + n;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; uint32_t v = a[i]; float l = ((v >> 16 & 255) * 3 + (v >> 8 & 255) * 5 + (v & 255)) / 9.f; f[i] = l; float m = 1; if (id) { const uint8_t *q = id + (size_t)(y % W) * W; int u = (x + lx) % W, c = q[u]; m = c && c == q[u + 1 == W ? 0 : u + 1] && c == id[(size_t)((y + 1) % W) * W + u] ? 1 : 0; } if (net) { uint32_t e = net[i]; if (e >> 31) m = 1; m += (e >> 16 & 255) / 255.f * .7f; } g[i] = m; }
    ng_nhoe(f, w, h, .30f * k, cuon); ng_nhoe(g, w, h, .42f * k, cuon);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; int x0 = x ? x - 1 : cuon ? w - 1 : 0, x1 = x + 1 < w ? x + 1 : cuon ? 0 : x, y0 = y ? y - 1 : cuon ? h - 1 : 0, y1 = y + 1 < h ? y + 1 : cuon ? 0 : y; const float *p = f, *q = g; size_t R = (size_t)w;
        float gx = (q[y * R + x1] - q[y * R + x0]) * 95.f * k + (p[y * R + x1] - p[y * R + x0]) * 1.1f * k, gy = (q[y1 * R + x] - q[y0 * R + x]) * 95.f * k + (p[y1 * R + x] - p[y0 * R + x]) * 1.1f * k; o[i * 2] = (int8_t)(gx > 127 ? 127 : gx < -127 ? -127 : gx); o[i * 2 + 1] = (int8_t)(gy > 127 ? 127 : gy < -127 ? -127 : gy);
    }
    free(f); return o;
}

/* ---- moi khung */
static __thread uint8_t ng_ib[(24 + NG_HM) * 6 * 24 * 6 + 64], ng_dv[144 * 144], ng_sd[144 * 144], ng_h[256]; static __thread int ng_w[256] /* 0..256 */, ng_to[256];        /* moi luong ve 1 o rieng */
static float ng_dot(const ng_np *p, float X, float Y, float *doc) {
    float t = (float)(ng.t % 3600000) / 1000.f, u = (X + Y * .62f - t * p->toc) / p->buoc, w = 0; u -= floorf(u); float d = (u - .5f) * p->buoc / p->rong; *doc = 0;
    if (d > -1 && d < 1) { w = .5f + .5f * cosf(d * 3.14159265f); *doc = d; }
    for (int i = 0; i < ng.nr; i++) { float dx = X - ng.rx[i], dy = (Y - ng.ry[i]) * 1.5f; if (dx > 46 || dx < -46 || dy > 46 || dy < -46) continue; float g = ng.ra[i] / 255.f, r = sqrtf(dx * dx + dy * dy), e = (r - 5 - 36 * g) / 8.5f; e = expf(-e * e) * (1 - g) * .75f; if (e > w) { w = e; *doc = (r - 5 - 36 * g) / 14.f; } }
    return w;
}
static float ng_chan(float X, float Y) { float m = 1; for (int i = 0; i < ng.nc; i++) { float dx = X - ng.cx[i], dy = (Y - ng.cy[i]) * 1.5f, r = dx * dx + dy * dy; if (r < 400) { float v = r / 400; m *= v * v; } } return m; }

/* tinh o 24 x 24 dang ve co vien nao nho khong. Tra 0 = khong co (ve thang) ; >0 = so hang (diem anh) nho cao nhat, da dien ng_dv (lay mau thap xuong bao nhieu hang), ng_sd (1..255 mat dung) */
static int ng_3d_o(const ng_3d *d, int mx, int my, int kieu, const ng_hinh *hc, const uint32_t *gm, int gw, int x0, int y0, int x1, int y1, int X0, int Y0, int bx, int by, float *g4) {
    const ng_np *p = &d->p; int k = ng.k; if (!p->co || !d->id || k > 6) return 0;
    int lx = ng_du(mx - ng.ox, 96), ly = ng_du(my - ng.oy, 96), o = ly / 24 * 4 + lx / 24, hm = 0; float bX = (float)(mx - lx), bY = (float)(my - ly); int kx = ng_du(mx - lx, 960) / 96, ky = ng_du(my - ly, 960) / 96; float tg = (float)(ng.t % 3600000) / 1000.f;
    if (lx % 24 || ly % 24) return 0;
    for (int j = 0; j < d->nds[o]; j++) {
        int i = d->ds[o][j]; float cx = d->cx[i], cy = d->cy[i], doc; if (cx - lx - 12 > 48) cx -= 96; if (cx - lx - 12 < -48) cx += 96; if (cy - ly - 12 > 48) cy -= 96; if (cy - ly - 12 < -48) cy += 96;
        float X = bX + cx, Y = bY + cy, w = ng_dot(p, X, Y, &doc), c = p->cao * w; int wx = cx < 0 ? -1 : cx >= 96 ? 1 : 0, wy = cy < 0 ? -1 : cy >= 96 ? 1 : 0;
        if (p->roi > 0 && k > 1) { uint32_t b = ng_bam((uint32_t)i * 7919u ^ (uint32_t)(kx + wx + 20) * 73856093u ^ (uint32_t)(ky + wy + 20) * 19349663u); float s = sinf((tg * (.10f + (b >> 10 & 255) / 2550.f) + (b & 1023) / 1023.f) * 6.2831853f); if (s > .86f && (b >> 18 & 3) == 0) { s = (s - .86f) / .14f; s = s * s * (3 - 2 * s); if (p->roi * s > c) { c = p->roi * s; if (s * .7f > w) { w = s * .7f; doc = 0; } } } }
        float m = c > 0 ? ng_chan(X, Y) : 1; c *= m; w *= m; int h = (int)(c * k + .5f); ng_h[i] = (uint8_t)h; ng_w[i] = (int)(w * 256); ng_to[i] = 256 + (int)(w * (58 - 74 * doc) * p->sang / 100); if (h > hm) hm = h;
    }
    ng_h[0] = 0; ng_w[0] = 0; ng_to[0] = 256; ng_h[255] = 0; ng_w[255] = 0; ng_to[255] = 256;
    int dia = hc && hc->loai == 1 && gm; if (dia && hc->nang > 0) { int h = (int)(p->dia * k * hc->nang + .5f); ng_h[255] = (uint8_t)h; ng_w[255] = (int)(hc->nang * 200); ng_to[255] = 256 + (int)(hc->nang * .30f * p->sang); if (h > hm) hm = h; }
    if (hm < 1) return 0;
    int W = 96 * k, n = 24 * k, R = n + hm, het = R; { int c = mx / 24, r = my / 24; if (kieu == 1) het = 18 * k; else if (!(c >= 0 && c < ng.ncol && r + 1 < 31 && (ng.cot[c] >> (r + 1) & 1))) het = n; }        /* duoi nua khong phai gach: khong co vien nao nho len tu do */
    for (int y = y0 - Y0; y < R && y < y1 - Y0 + hm; y++) { uint8_t *q = ng_ib + (size_t)y * n; if (y >= het) { memset(q, 0, (size_t)n); continue; } memcpy(q, d->id + (size_t)((ly * k + y) % W) * W + lx * k, (size_t)n); if (dia) { int v = my * k + y - hc->y * k; if (v >= 0 && v < 72 * k) { const uint32_t *f = gm + (size_t)v * gw + (mx - hc->x) * k; for (int x = 0; x < n; x++) if (f[x] >> 31) q[x] = 255; } } }
    int hn = hm >> 1;
    for (int y = y0 - Y0; y < y1 - Y0; y++) {
        const uint8_t *q = ng_ib + (size_t)y * n; uint8_t *v = ng_dv + (size_t)y * n, *s = ng_sd + (size_t)y * n; const uint8_t *q1 = q + (size_t)hm * n, *q2 = q + (size_t)hn * n;
        for (int x = x0 - X0; x < x1 - X0; x++) {
            int a = q[x], b = q1[x], h; s[x] = 0;
            if (b != a && b && (h = ng_h[b]) && q[x + h * n] == b) { v[x] = (uint8_t)h; continue; }
            int c = q2[x]; if (c != a && c != b && c && (h = ng_h[c]) && q[x + h * n] == c) { v[x] = (uint8_t)h; continue; }
            h = ng_h[a]; if (!h || q[x + h * n] == a) { v[x] = (uint8_t)h; continue; }
            int j = 1; while (j < h && q[x + j * n] == a) j++; v[x] = 0; s[x] = (uint8_t)(1 + 254 * (h - j + 1) / h);
        }
    }
    float z; g4[0] = ng_dot(p, (float)mx, (float)my, &z); g4[1] = ng_dot(p, mx + 24.f, (float)my, &z); g4[2] = ng_dot(p, (float)mx, my + 24.f, &z); g4[3] = ng_dot(p, mx + 24.f, my + 24.f, &z); (void)bx; (void)by; return hm;
}
/* mau tung diem: mat tren (lay mau thap xuong), mat dung, khe ho sang */
static void ng_3d_mau(tgt *o, const ng_3d *d, const ng_dich *D, const ng_hinh *hc, const uint32_t *gh, int gw, int mx, int my, int x0, int y0, int x1, int y1, int X0, int Y0, int hm, const float *g4) {
    const ng_np *p = &d->p; int k = ng.k, W = 96 * k, n = 24 * k, lx = ng_du(mx - ng.ox, 96) * k, ly = ng_du(my - ng.oy, 96) * k, toi = ng.dem ? 150 : 256; const uint32_t *rp[NG_HM * 6 + 1]; const int8_t *np[NG_HM * 6 + 1]; int L = hc ? hc->loai : -1; const int8_t *nh = hc ? d->nm[1 + L] : 0;
    for (int y = y0; y < y1; y++) {
        int yy = y - Y0; uint32_t *o_ = o->px + (size_t)y * o->w + X0; const uint8_t *q = ng_ib + (size_t)yy * n, *v = ng_dv + (size_t)yy * n, *s = ng_sd + (size_t)yy * n;
        for (int h = 0; h <= hm; h++) { int r = my * k + yy + h; if (hc && r >= hc->y * k && r < (hc->y + 72) * k) { size_t i = (size_t)(r - hc->y * k) * gw + (mx - hc->x) * k; rp[h] = gh + i; np[h] = nh ? nh + i * 2 : 0; } else { size_t i = (size_t)((ly + yy + h) % W) * W + lx; rp[h] = D->nen + i; np[h] = d->nm[0] ? d->nm[0] + i * 2 : 0; } }
        float f = (float)yy / n, wa = g4[0] * (1 - f) + g4[2] * f, wb = g4[1] * (1 - f) + g4[3] * f; int w0 = (int)(wa * 65536), dw = (int)((wb - wa) * 65536 / n);
        for (int x = x0 - X0; x < x1 - X0; x++) {
            int h = v[x], sd = s[x]; uint32_t c;
            if (sd) {                                               /* mat dung: tren sang duoi toi, sat dat hung anh sang tu khe */
                int a = q[x], g = sd * p->khd * ng_w[a] >> 16, r[3]; for (int i = 0; i < 3; i++) { int z = ((p->m1[i] * (255 - sd) + p->m2[i] * sd) * toi >> 16) + (p->kh[i] * g >> 9); r[i] = z > 255 ? 255 : z; } o_[x] = 0xFF000000u | (uint32_t)r[0] << 16 | (uint32_t)r[1] << 8 | (uint32_t)r[2]; continue;
            }
            c = rp[h][x]; int a = h ? q[x + h * n] : q[x];
            if (!a) { int g = (int)((w0 + dw * x) >> 8) * p->khd >> 8; if (g > 6) c = ng_cong(c, (uint64_t)(p->kh[0] * g) << 42 | (uint64_t)(p->kh[1] * g) << 21 | (uint64_t)(p->kh[2] * g)); o_[x] = c; continue; }
            int w = ng_w[a]; if (w) {
                int m = ng_to[a], r = (int)(c >> 16 & 255) * m >> 8, g = (int)(c >> 8 & 255) * m >> 8, b = (int)(c & 255) * m >> 8;
                if (np[h]) { int e = (np[h][x * 2] * 5 + np[h][x * 2 + 1] * 8) * w / 2048; e = e * p->quet / 256; if (e > 0) { r += p->qm[0] * e >> 8; g += p->qm[1] * e >> 8; b += p->qm[2] * e >> 8; } else { e = 256 + e * 2; if (e < 150) e = 150; r = r * e >> 8; g = g * e >> 8; b = b * e >> 8; } }
                c = 0xFF000000u | (uint32_t)(r > 255 ? 255 : r) << 16 | (uint32_t)(g > 255 ? 255 : g) << 8 | (uint32_t)(b > 255 ? 255 : b);
            }
            o_[x] = c;
        }
    }
}
/* nen nuoc: dot song that chay qua (mat nuoc doi len, suon toi sang len, suon sau toi di, dinh song vuong bot trang). Tra 1 = da ve lop nen cua o nay */
static int ng_3d_nuoc(tgt *o, const ng_3d *d, const ng_dich *D, int mx, int my, int x0, int y0, int x1, int y1, int X0, int Y0) {
    const ng_np *p = &d->p; if (!p->co || d->id) return 0; float w[4], s[4], M = 0; for (int i = 0; i < 4; i++) { w[i] = ng_dot(p, mx + (i & 1) * 24.f, my + (i >> 1) * 24.f, &s[i]); s[i] *= w[i] * 2; if (w[i] > M) M = w[i]; } if (M < .02f) return 0;
    int k = ng.k, W = 96 * k, n = 24 * k, lx = ng_du(mx - ng.ox, 96) * k, ly = ng_du(my - ng.oy, 96) * k; float tg = (float)(ng.t % 3600000) / 1000.f; const uint32_t *g0 = D->g[0];
    for (int y = y0; y < y1; y++) {
        uint32_t *o_ = o->px + (size_t)y * o->w; float f = (float)(y - Y0) / n, q = (float)(my * k + y - Y0) / k, wa = w[0] * (1 - f) + w[2] * f, wb = w[1] * (1 - f) + w[3] * f, sa = s[0] * (1 - f) + s[2] * f, sb = s[1] * (1 - f) + s[3] * f; int lu = (int)lroundf(k * (.85f * sinf(q * .19f + tg * 1.5625f) + .45f * sinf(q * .43f - tg * 2.439f)));
        for (int x = x0; x < x1; x++) {
            float e = (float)(x - X0) / n, W_ = wa + (wb - wa) * e, S = sa + (sb - sa) * e; int v = ng_du(ly + y - Y0 + (int)(W_ * p->cao * k), W), u = ng_du(lx + x - X0 + lu + (int)(S * 2.2f * k), W); uint32_t c = D->nen[(size_t)v * W + u]; int m = 256 + (int)(W_ * 34 - S * 82), r = (int)(c >> 16 & 255) * m >> 8, g = (int)(c >> 8 & 255) * m >> 8, b = (int)(c & 255) * m >> 8;
            float z = (W_ - .80f) * 5; if (z > 0) { uint32_t a = g0[(size_t)ng_du(v + 17 * k, W) * W + u]; int l = (int)(z * z * (26 + (a >> 8 & 255) * .55f + (a >> 16 & 255) * .8f)); r += p->qm[0] * l >> 8; g += p->qm[1] * l >> 8; b += p->qm[2] * l >> 8; }
            o_[x] = 0xFF000000u | (uint32_t)(r > 255 ? 255 : r < 0 ? 0 : r) << 16 | (uint32_t)(g > 255 ? 255 : g < 0 ? 0 : g) << 8 | (uint32_t)(b > 255 ? 255 : b < 0 ? 0 : b);
        }
    }
    return 1;
}
#endif
