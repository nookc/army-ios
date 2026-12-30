/* gon.c - ban 87: hinh tai ve tu may chu (thu cuoi, canh, hao quang, pet) giu trong bo nho o dang GON: bang 256 mau + doan diem co mau cua tung
 * hang, moi diem 1 byte. Truoc day moi khung hinh la ca tam 4 byte / diem, ke ca phan trong suot: 1 con thu 3D net x4 (40 khung 696 x 456) = 50 MB,
 * 20 con khac nhau o 1 khu la day bo nho may 3 GB. Dang gon con ~1/10, ve cung nhanh hon (khong duyet diem trong suot).
 * KHONG mat mau: chi dung khi ca hinh co toi da 255 mau (PNG co bang mau cua may chu), hinh khac giu nhu cu.
 * Image.argb = null, Image.gon = mang int: [0] dau, [1] w, [2] h, [3] so doan, [4] so byte diem, [5 .. 260] bang mau, roi dau[h + 1] (doan dau cua
 * hang), vt[h] (byte dau cua hang), dn[so doan] (x << 16 | dac << 15 | dai), cac byte diem. Cho nao can du diem anh (thu phong, cat hinh...) thi bung tam.
 * Tep nay duoc #include 2 lan trong gfx.c: phan du lieu (truoc hdkho.c) va phan ve (sau cac ham ve hang, GON_VE). */
#ifndef GON_VE
#define GON_MA 0x474F4E31u
#define GON_BANG 5
#define GON_MIN 9000            /* hinh it diem hon muc nay: giu nhu cu */
#define GON_HO 8                /* khe trong suot ngan hon muc nay thi gop vao doan ban trong */
#define GON_DAC 8               /* doan dac dai tu muc nay thi tach rieng (chep thang, khong tron) */

typedef struct { const uint32_t *pal, *dau, *vt, *dn; const uint8_t *q; int w, h; } gon_t;
static inline gon_t gon_mo(const uint32_t *g) {
    gon_t o;
    o.w = (int)g[1]; o.h = (int)g[2];
    o.pal = g + GON_BANG; o.dau = o.pal + 256; o.vt = o.dau + o.h + 1; o.dn = o.vt + o.h; o.q = (const uint8_t *)(o.dn + g[3]);
    return o;
}

/* diem RGBA cua stb (w x h) -> so thu tu mau tung diem (malloc) + bang mau ARGB ; 0 = qua 255 mau. pal[0] = trong suot */
static uint8_t *gon_mau(const unsigned char *px, int w, int h, uint32_t *pal, int *kieu) {
    size_t n = (size_t)w * h;
    uint8_t *ix = (uint8_t *)malloc(n);
    if (!ix) return 0;
    static const int M = 1024;
    uint32_t bang[1024]; int16_t so[1024]; for (int i = 0; i < M; i++) so[i] = -1;
    memset(pal, 0, 256 * 4);
    int m = 1, k = 0; uint32_t cu = 0; int cuS = 0;                /* mau cua diem lien truoc */
    for (size_t i = 0; i < n; i++, px += 4) {
        if (!px[3]) { ix[i] = 0; if (!k) k = 1; continue; }
        if (px[3] != 255) k = 2;
        uint32_t v = (uint32_t)px[3] << 24 | (uint32_t)px[0] << 16 | (uint32_t)px[1] << 8 | px[2];
        if (v == cu) { ix[i] = (uint8_t)cuS; continue; }
        uint32_t b = (v * 0x9E3779B1u) >> 22;
        while (so[b] >= 0 && bang[b] != v) b = (b + 1) & (M - 1);
        if (so[b] < 0) {
            if (m > 255) { free(ix); return 0; }
            bang[b] = v; so[b] = (int16_t)m; pal[m++] = v;
        }
        cu = v; cuS = so[b]; ix[i] = (uint8_t)cuS;
    }
    *kieu = k;
    return ix;
}

/* cat 1 hang thanh doan. dn / q = 0: chi dem */
static void gon_cat(const uint8_t *r, int w, const uint8_t *dac_, uint32_t *dn, uint8_t *q, size_t *pd, size_t *pq) {
    size_t d = *pd, p = *pq;
    for (int x = 0; x < w;) {
        while (x < w && !r[x]) x++;
        if (x >= w) break;
        int x0 = x, dac = 0;
        if (dac_[r[x]]) {
            while (x < w && dac_[r[x]]) x++;
            dac = x - x0 >= GON_DAC || x >= w || !r[x];
            if (!dac) x = x0;
        }
        if (!dac) {
            int cuoi = x0;                      /* doan ban trong: keo toi khi gap khe trong suot dai hoac doan dac dai */
            while (x < w) {
                if (!r[x]) { int z = x; while (z < w && z - x < GON_HO && !r[z]) z++; if (z >= w || z - x >= GON_HO) break; x = z; }
                else if (dac_[r[x]]) { int z = x; while (z < w && z - x < GON_DAC && dac_[r[z]]) z++; if (z - x >= GON_DAC) break; cuoi = x = z; }
                else cuoi = ++x;
            }
            x = cuoi;
        }
        if (dn) { dn[d] = (uint32_t)x0 << 16 | (dac ? 0x8000u : 0) | (uint32_t)(x - x0); memcpy(q + p, r + x0, (size_t)(x - x0)); }
        d++; p += (size_t)(x - x0);
    }
    *pd = d; *pq = p;
}

/* bung 1 hang ra buf (w diem) */
static void gon_hang(const gon_t *g, int y, uint32_t *buf) {
    memset(buf, 0, (size_t)g->w * 4);
    if (y < 0 || y >= g->h) return;
    const uint8_t *p = g->q + g->vt[y];
    for (uint32_t i = g->dau[y]; i < g->dau[y + 1]; i++) { int x = (int)(g->dn[i] >> 16), n = (int)(g->dn[i] & 0x7FFF); for (int j = 0; j < n; j++) buf[x + j] = g->pal[p[j]]; p += n; }
}
static void gon_bung_vao(const uint32_t *a, uint32_t *d) { gon_t g = gon_mo(a); for (int y = 0; y < g.h; y++) gon_hang(&g, y, d + (size_t)y * g.w); }
/* ca tam 4 byte / diem (malloc, noi goi free) */
static uint32_t *gon_bung(const uint32_t *a) { uint32_t *d = (uint32_t *)malloc((size_t)a[1] * a[2] * 4); if (d) gon_bung_vao(a, d); return d; }

#else
/* ------------------------------------------------------------ phan ve */
/* ve thang (diem anh that cua dich, cung do net) ; tr 0 thuong, 1 lat doc, 2 lat ngang, 3 quay 180 */
static void gon_ve(const tgt *o, const uint32_t *a_, int xs, int ys, int w, int h, int tr, int px, int py) {
    gon_t g = gon_mo(a_);
    int vx0 = px > o->x0 ? px : o->x0, vy0 = py > o->y0 ? py : o->y0;
    int vx1 = px + w < o->x1 ? px + w : o->x1, vy1 = py + h < o->y1 ? py + h : o->y1;
    if (vx1 <= vx0 || vy1 <= vy0) return;
    int lat = tr == 2 || tr == 3, nguoc = tr == 1 || tr == 3;
    int sa = lat ? xs + w - (vx1 - px) : xs + (vx0 - px), sb = lat ? xs + w - (vx0 - px) : xs + (vx1 - px);      /* cot nguon nhin thay [sa, sb) */
    int64_t dem = 0;
    uint32_t tam[512];
    for (int yy = vy0; yy < vy1; yy++) {
        int sy = ys + (nguoc ? h - 1 - (yy - py) : yy - py);
        if (sy < 0 || sy >= g.h) continue;
        uint32_t *d = o->px + (size_t)yy * o->w;
        const uint8_t *p = g.q + g.vt[sy];
        for (uint32_t i = g.dau[sy], het = g.dau[sy + 1]; i < het; i++) {
            int x = (int)(g.dn[i] >> 16), n = (int)(g.dn[i] & 0x7FFF);
            if (x >= sb) break;
            int a = x > sa ? x : sa, b = x + n < sb ? x + n : sb, m = b - a;
            if (m > 0) {
                const uint8_t *s = p + (a - x);
                uint32_t *dd = lat ? d + px + w - (b - xs) : d + px + (a - xs);
                dem += m;
                if (g.dn[i] & 0x8000) {
                    if (lat) for (int j = 0; j < m; j++) dd[j] = g.pal[s[m - 1 - j]];
                    else for (int j = 0; j < m; j++) dd[j] = g.pal[s[j]];
                } else for (int c = 0; c < m; c += 512) {
                    int k = m - c < 512 ? m - c : 512;
                    if (lat) { const uint8_t *e = s + m - 1 - c; for (int j = 0; j < k; j++) tam[j] = g.pal[e[-j]]; }
                    else { const uint8_t *e = s + c; for (int j = 0; j < k; j++) tam[j] = g.pal[e[j]]; }
                    row_blend(dd + c, tam, k);
                }
            }
            p += n;
        }
    }
    gfx_dem[2] += dem;
}

/* ve 1 vung hinh gon (xs, ys, w, h logic, he so s) len dich ; khac do net thi lay mau gan nhat theo hang (nhu draw_img: chi la hinh tam trong luc cho ban phong min) */
static void gon_ve_anh(tgt *o, const uint32_t *a, int s, int xs, int ys, int w, int h, int tr, int px, int py) {
    if (s > gfx_hd_seen) gfx_hd_seen = s;
    int k = o->k;
    if (s == k) {
        tgt p = *o;
        p.k = 1; p.x0 = o->x0 * k; p.y0 = o->y0 * k; p.x1 = o->x1 * k; p.y1 = o->y1 * k;
        gon_ve(&p, a, xs * s, ys * s, w * s, h * s, tr, px * k, py * k);
        return;
    }
    gon_t g = gon_mo(a);
    int X0 = px * k, Y0 = py * k, x0 = X0 > o->x0 * k ? X0 : o->x0 * k, y0 = Y0 > o->y0 * k ? Y0 : o->y0 * k, x1 = X0 + w * k < o->x1 * k ? X0 + w * k : o->x1 * k, y1 = Y0 + h * k < o->y1 * k ? Y0 + h * k : o->y1 * k;
    if (x1 <= x0 || y1 <= y0 || g.w > 8192) return;
    uint32_t *b = (uint32_t *)malloc((size_t)g.w * 4); if (!b) return;
    int lat = tr == 2 || tr == 3, nguoc = tr == 1 || tr == 3, cu = -1;
    for (int Y = y0; Y < y1; Y++) {
        int ly = (Y - Y0) * s / k, sy = ys * s + (nguoc ? h * s - 1 - ly : ly);
        if (sy != cu) { gon_hang(&g, sy, b); cu = sy; }
        uint32_t *d = o->px + (size_t)Y * o->w;
        for (int X = x0; X < x1; X++) {
            int lx = (X - X0) * s / k, sx = xs * s + (lat ? w * s - 1 - lx : lx);
            if (sx < 0 || sx >= g.w) continue;
            uint32_t v = b[sx], al = v >> 24;
            if (al == 255) d[X] = v; else if (al) d[X] = blend(v, d[X]);
        }
    }
    free(b);
}
#endif
