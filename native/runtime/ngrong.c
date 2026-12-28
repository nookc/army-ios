/*
 * ngrong.c - ban 79: HINH SONG DUOI NEN GACH (quan tri 28/12 21:57: "cho hinh dong ben duoi chuyen dong, dung cho bien dang gach"). Gop vao nengach.c, thay ngnoi.c.
 * Gach dung yen hoan toan. Rong / phuong la nhieu manh hinh (than thang, dau, ham, chan, lon bom, rau, ngoc ; hoac canh, long duoi) gan len luoi cong tinh lai moi khung:
 * than uon theo duong boi, bom rau phap phoi, chan co duoi, canh dap. Ve xuyen qua mat gach (khe va van gach van nam tren), quanh con vat sang len, mep vien gach bat sang theo.
 * Goi nen: phan 13 = JPEG do sang I, phan 14 = PNG {R do trong, G vat lieu * 80}, phan 15 = tham so (rg_doc).
 */
#ifdef RG_KIEU
#define RG_CON 10               /* so con toi da cung luc trong man hinh */
#define RG_TU 420               /* so o luoi toi da moi con */
#define RG_MAU 28
#define RG_VLI 8                /* so vat lieu (bang mau) */
/* vai: loai 1 rong, 2 phuong, 3 dan co canh (en, doi, buom), 4 boi (ca voi, den ca chep), 5 xe tuan loc, 6 ma, 7 tim co canh ; m0 = manh hinh dau tien ; vt toc do, bd bien do / so con, bs buoc song, cach = khoang cach 2 con, cv co (bit 0 di nguoc, 2 cau vong), co = co phan tram, dy = lech hang */
typedef struct { int loai, m0, vt, bd, bs, cach, cv, co, dy, a, b; } rg_vai;
typedef struct { int loai, n, nd, nv, qm[3], kh, ve; rg_vai v[4]; struct { int x, y, w, h; float ox, oy; int q, bd, ck, ph; } o[RG_MAU]; uint8_t lut[RG_VLI][16][3]; } rg_ts;      /* nd manh cuoi = lop dia tron: q do / nua giay, bd nhip phong to, ck chu ky 0,1 giay, ph pha */
#define RG_SAC 24               /* so sac cua rong cau vong */
typedef struct { rg_ts p; uint32_t *px[3]; int w[3], h[3]; uint32_t bang[RG_VLI + 2 * RG_SAC][256]; int tb; uint32_t *van; uint16_t *tru; uint64_t qs[256]; } rg_dl;     /* px: I | A << 16 | vat lieu << 24, 3 co (1, 1/2, 1/4 cho phan bi ep nho) ; tb = do sang trung binh cua gach ; van, tru: moi diem gach (rg_van) ; qs = quang sang nhan san */
typedef struct { float x[4], y[4], u[4], v[4]; short x0, y0, x1, y1; uint8_t gam, cong, sac; } rg_tu;
typedef struct { rg_tu t[RG_TU]; int n; int x0, y0, x1, y1; float V, H; float sx[28], sy[28], sw[28]; int ns, sac, m0; float ep; float kx, ky, kd; int lat; } rg_con;
#else
static void rg_bo(rg_dl *d) { for (int i = 0; i < 3; i++) free(d->px[i]); free(d->van); free(d->tru); memset(d, 0, sizeof *d); }
static uint32_t rg_nd[256];     /* 65536 / do trong, lam tron len: chia nhanh */
/* tinh san cho tung diem gach (n diem): van = do sang nhan vao hinh / 2 << 24 | phan van sang cong them RGB ; tru = suc bat sang cua diem do trong vung quang */
static void rg_van(rg_dl *d, const uint32_t *nen, const uint32_t *g, size_t n) {
    for (int i = 1; i < 256; i++) rg_nd[i] = (65536 + i - 1) / i; int tb = d->tb, vg = d->p.ve; const int *qm = d->p.qm;
    for (int i = 0; i < 256; i++) d->qs[i] = (uint64_t)(qm[0] * i) << 42 | (uint64_t)(qm[1] * i) << 21 | (uint64_t)(qm[2] * i);
    d->van = (uint32_t *)malloc(n * 4); d->tru = (uint16_t *)malloc(n * 2); if (!d->van || !d->tru) { d->p.loai = 0; return; }
    for (size_t i = 0; i < n; i++) {
        uint32_t z = nen[i], m = g ? g[i] : 0; int R = z >> 16 & 255, G = z >> 8 & 255, B = z & 255, s = R * 3 + G * 5 + B, l = s * 256 / (9 * tb), v; l = l < 150 ? 150 : l > 330 ? 330 : l; l = (l + 384) * 2 / 5; if (l > 290) l = 290; l = 256 + ((l - 256) * vg >> 8);
        v = (s / 9 - tb * 5 / 4) * vg >> 8; if (v < 0) v = 0; d->van[i] = (uint32_t)(l >> 1) << 24 | (uint32_t)(v * R >> 8) << 16 | (uint32_t)(v * G >> 8) << 8 | (uint32_t)(v * B >> 8);
        d->tru[i] = (uint16_t)(84 + ((m >> 16 & 255) * 282 + (m >> 8 & 255) * 154 >> 8));
    }
}
static int rg_doc(rg_ts *p, const uint8_t *b, int n) {
    memset(p, 0, sizeof *p); if (!b || n < 8) return 0; p->n = b[0]; p->nd = b[1]; p->nv = b[2]; p->kh = b[3]; for (int i = 0; i < 3; i++) p->qm[i] = b[4 + i]; p->ve = b[7];
    if (p->n > RG_MAU || p->nv > 4 || p->nd > p->n || n < 8 + p->nv * 12 + p->n * 16 + RG_VLI * 48) return 0; const uint8_t *q = b + 8;
    for (int i = 0; i < p->nv; i++, q += 12) { rg_vai *v = &p->v[i]; v->loai = q[0]; v->m0 = q[1]; v->vt = q[2]; v->bd = q[3]; v->bs = q[4]; v->cach = q[5] * 8; v->cv = q[6]; v->co = q[7]; v->dy = (int8_t)q[8]; v->a = q[9]; v->b = q[10]; if (v->cach < 40) v->cach = 40; if (v->bs < 10) v->bs = 10; }
    for (int i = 0; i < p->n; i++, q += 16) { p->o[i].x = q[0] << 8 | q[1]; p->o[i].y = q[2] << 8 | q[3]; p->o[i].w = q[4] << 8 | q[5]; p->o[i].h = q[6] << 8 | q[7]; p->o[i].ox = (int16_t)(q[8] << 8 | q[9]) / 16.f; p->o[i].oy = (int16_t)(q[10] << 8 | q[11]) / 16.f; p->o[i].q = (int8_t)q[12]; p->o[i].bd = q[13]; p->o[i].ck = q[14]; p->o[i].ph = q[15]; }
    memcpy(p->lut, q, RG_VLI * 48); return p->loai = 1;
}
/* tap hinh 6 diem / don vi -> k diem / don vi */
static int rg_nap(rg_dl *d, const ng_b *j, const ng_b *m, const ng_b *p, int k, int dem) {
    if (!p->b || !j->b || !m->b || !rg_doc(&d->p, p->b, p->n)) { d->p.loai = 0; return 0; }
    int sw, sh, c; unsigned char *s = stbi_load_from_memory(j->b, j->n, &sw, &sh, &c, 1); if (!s) { d->p.loai = 0; return 0; }
    size_t n = (size_t)sw * sh; int ok = m->w == sw && m->h == sh; uint8_t *a = (uint8_t *)malloc(n * 2), *b = (uint8_t *)malloc((size_t)(sw * k / 6 + 1) * (sh * k / 6 + 1) * 2); if (!a || !b) ok = 0; if (ok) for (size_t i = 0; i < n; i++) { a[i * 2] = s[i]; a[i * 2 + 1] = m->b[i * 3]; }
    for (int l = 0; l < 3 && ok; l++) {
        int w = sw * k / 6 >> l, h = sh * k / 6 >> l; d->w[l] = w; d->h[l] = h; d->px[l] = (uint32_t *)malloc((size_t)w * h * 4); if (!d->px[l]) { ok = 0; break; } ng_thu(a, sw, sh, 2, b, w, h);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; int M = (m->b[((size_t)((2 * y + 1) * sh / (2 * h)) * sw + (2 * x + 1) * sw / (2 * w)) * 3 + 1] + 16) / 32; d->px[l][i] = b[i * 2] | (uint32_t)b[i * 2 + 1] << 16 | (uint32_t)(M & 7) << 24; }
    }
    (void)dem; for (int l = 0; l < RG_VLI; l++) for (int i = 0; i < 256; i++) { float f = i * 15 / 255.f; int e = (int)f; if (e > 14) e = 14; f -= e; int v[3]; for (int z = 0; z < 3; z++) v[z] = (int)(d->p.lut[l][e][z] * (1 - f) + d->p.lut[l][e + 1][z] * f + .5f); d->bang[l][i] = 0xFF000000u | (uint32_t)v[0] << 16 | (uint32_t)v[1] << 8 | (uint32_t)v[2]; }
    for (int q = 0; q < 2 * RG_SAC; q++) for (int i = 0; i < 256; i++) { float H = (q % RG_SAC) * 6.f / RG_SAC, f = i / 255.f, S = q >= RG_SAC ? .74f : .92f, V = f < .55f ? f / .55f : 1; if (f > .5f) S *= 1 - (f - .5f) * 1.9f; if (S < 0) S = 0; if (q >= RG_SAC) V = V * .85f + .15f; int e = (int)H; H -= e; float v0 = V * (1 - S), v1 = V * (1 - S * H), v2 = V * (1 - S * (1 - H)), R[3] = {e == 0 || e == 5 ? V : e == 1 ? v1 : e == 4 ? v2 : v0, e == 1 || e == 2 ? V : e == 3 ? v1 : e == 0 ? v2 : v0, e == 3 || e == 4 ? V : e == 5 ? v1 : e == 2 ? v2 : v0}; d->bang[RG_VLI + q][i] = 0xFF000000u | (uint32_t)(R[0] * 255) << 16 | (uint32_t)(R[1] * 255) << 8 | (uint32_t)(R[2] * 255); }
    if (!ok) { for (int i = 0; i < 3; i++) { free(d->px[i]); d->px[i] = 0; } d->p.loai = 0; }
    free(a); free(b); stbi_image_free(s); return d->p.loai;
}

/* ---- dung luoi */
static rg_con rg_c[RG_CON]; static int rg_nc;
static float rg_sm(float u) { return u <= 0 ? 0 : u >= 1 ? 1 : u * u * (3 - 2 * u); }
/* 1 o luoi: 4 goc (x, y diem game, u v diem anh 6x cua tap hinh) */
static void rg_4(rg_con *c, const rg_dl *d, const float *x, const float *y, const float *u, const float *v, float gam, float cong) {
    if (c->n >= RG_TU) return; rg_tu *t = &c->t[c->n]; int k = ng.k; float a = 1e9f, b = 1e9f, e = -1e9f, f = -1e9f, q = k / 6.f; (void)d;
    for (int i = 0; i < 4; i++) { float X = (c->kx + (c->lat ? -x[i] : x[i]) * c->kd) * k, Y = (c->ky + y[i] * c->kd) * k; t->x[i] = X; t->y[i] = Y; t->u[i] = u[i] * q; t->v[i] = v[i] * q; if (X < a) a = X; if (X > e) e = X; if (Y < b) b = Y; if (Y > f) f = Y; }
    if (a < -32000 || e > 32000 || b < -32000 || f > 32000) return;
    t->x0 = (short)floorf(a); t->y0 = (short)floorf(b); t->x1 = (short)ceilf(e); t->y1 = (short)ceilf(f); t->gam = (uint8_t)(gam > 1.9f ? 255 : gam * 128); t->cong = (uint8_t)(cong <= 0 ? 0 : cong >= 1 ? 255 : cong * 255); t->sac = (uint8_t)c->sac; c->n++;
    if (t->x0 < c->x0) c->x0 = t->x0; if (t->y0 < c->y0) c->y0 = t->y0; if (t->x1 > c->x1) c->x1 = t->x1; if (t->y1 > c->y1) c->y1 = t->y1;
}
/* manh cung: hinh m dat goc cua no o (x, y), xoay g, phong s */
static void rg_cung(rg_con *c, const rg_dl *d, int m, float x, float y, float g, float s, float gam, float cong) {
    m += c->m0; if (m >= d->p.n) return; float w = d->p.o[m].w / 6.f, h = d->p.o[m].h / 6.f, ox = d->p.o[m].ox, oy = d->p.o[m].oy, C = cosf(g) * s, S = sinf(g) * s, X[4], Y[4], U[4], V[4]; const float ex[4] = {0, 1, 1, 0}, ey[4] = {0, 0, 1, 1};
    for (int i = 0; i < 4; i++) { float a = ex[i] * w - ox, b = ey[i] * h - oy; X[i] = x + a * C - b * S; Y[i] = y + a * S + b * C; U[i] = d->p.o[m].x + ex[i] * d->p.o[m].w; V[i] = d->p.o[m].y + ey[i] * d->p.o[m].h; } rg_4(c, d, X, Y, U, V, gam, cong);
}
/* dai mem: hinh m (goc o x = ox, huong +x) dat doc theo n diem (x, y) ; s = phong be day ; cong[] = sang them tung diem (co the null) */
static void rg_dai(rg_con *c, const rg_dl *d, int m, int n, const float *x, const float *y, float s, float gam, const float *cong, float cg) {
    m += c->m0; if (m >= d->p.n || n < 2) return; float W = d->p.o[m].w, H = d->p.o[m].h, oy = d->p.o[m].oy, h = H / 6.f, ax = 0, ay = 0, bx = 0, by = 0, au = 0;
    for (int i = 0; i < n; i++) {
        float tx = x[i + 1 < n ? i + 1 : i] - x[i ? i - 1 : 0], ty = y[i + 1 < n ? i + 1 : i] - y[i ? i - 1 : 0], l = sqrtf(tx * tx + ty * ty) + 1e-6f; tx /= l; ty /= l; float cx = x[i] + ty * oy * s, cy = y[i] - tx * oy * s, ex = x[i] - ty * (h - oy) * s, ey = y[i] + tx * (h - oy) * s, u = W * i / (n - 1);
        if (i) { float X[4] = {ax, cx, ex, bx}, Y[4] = {ay, cy, ey, by}, x0 = d->p.o[m].x, y0 = d->p.o[m].y, U[4] = {x0 + au, x0 + u, x0 + u, x0 + au}, V[4] = {y0, y0, y0 + H, y0 + H}; rg_4(c, d, X, Y, U, V, gam, cong ? (cong[i] + cong[i - 1]) * .5f : cg); }
        ax = cx; ay = cy; bx = ex; by = ey; au = u;
    }
}
/* soi mem moc tu (x, y) huong g0, tro dan ve huong g1, phap phoi: bien do b, so song f, nhip w */
static void rg_soi(rg_con *c, const rg_dl *d, int m, int n, float x, float y, float g0, float g1, float dai, float s, float b, float f, float w, float gam, float cg) {
    float X[16], Y[16]; if (n > 16) n = 16; float q = dai / (n - 1); for (int i = 0; i < n; i++) { float u = (float)i / (n - 1), g = g0 + (g1 - g0) * rg_sm(u * 1.15f) + b * (.25f + .75f * u) * sinf(f * u - w); X[i] = x; Y[i] = y; x += q * cosf(g); y += q * sinf(g); } rg_dai(c, d, m, n, X, Y, s, gam, 0, cg);
}

/* RONG: manh 0 than + duoi (co o ben phai), 1 dau tren, 2 ham duoi, 3 bom dai, 4 bom ngan, 5 chan gan, 6 chan xa, 7 rau, 8 ngoc, 9 lua ngoc. t giay ; q = pha tieng gam 0..1 (0 = khong) */
#define RG_NB 58
static void rg_rong(rg_con *c, const rg_dl *d, const rg_vai *p, float t, float ph, float sang) {
    float LT = d->p.o[c->m0].w / 6.f, L = LT - d->p.o[c->m0].ox, A = p->bd, K = 6.2831853f / p->bs, om = K * p->vt * 1.22f, X[RG_NB], Y[RG_NB], B[RG_NB], TX[RG_NB], TY[RG_NB]; float s = 0, px = 0, py = 0; int i = 0;      /* ox cua manh 0 = be dai phan duoi */
    #define RG_Y(z) (A * (.36f + .64f * rg_sm((z) / 74.f)) * sinf(K * (z) - om * t + ph) + ((z) > L ? 5.f * ((z) - L) / 38.f * sinf(K * 1.7f * (z) - om * 1.6f * t + ph) : 0))
    py = RG_Y(0); float buoc = LT / (RG_NB - 1), y0 = py; X[0] = 0; Y[0] = py; i = 1;
    for (float z = 1; i < RG_NB && z < LT * 1.6f; z += 1.f) { float y = RG_Y(z), l = sqrtf(1 + (y - py) * (y - py)); while (i < RG_NB && s + l >= buoc * i) { float f = (buoc * i - s) / l; X[i] = -(z - 1 + f); Y[i] = py + (y - py) * f; i++; } s += l; py = y; } (void)px; if (i < RG_NB) return;
    for (int j = 0; j < RG_NB; j++) { int a = j ? j - 1 : 0, b = j + 1 < RG_NB ? j + 1 : j; float dx = X[a] - X[b], dy = Y[a] - Y[b], l = sqrtf(dx * dx + dy * dy) + 1e-6f; TX[j] = dx / l; TY[j] = dy / l; }          /* huong ve dau */
    float hh = 1.12f, ga = atan2f(TY[0], TX[0]) * .80f + .05f * sinf(t * 1.1f + ph), Ch = cosf(ga) * hh, Sh = sinf(ga) * hh, hx = X[0], hy = Y[0], gt = 3.14159265f + atan2f(TY[4], TX[4]); (void)y0;
    #define RG_DX(a, b) (hx + (a) * Ch - (b) * Sh)
    #define RG_DY(a, b) (hy + (a) * Sh + (b) * Ch)
    /* anh sang chay doc than tu duoi len dau */
    float gm = sang > 0 ? sang : 0; for (int j = 0; j < RG_NB; j++) { float u = (float)j / (RG_NB - 1), e = (u - (1.12f - gm * 1.5f)) / .10f; B[j] = gm > 0 && gm < 1 ? expf(-e * e) * .46f : 0; float z = sinf(u * 21.f - t * 2.6f + ph); if (z > .78f) B[j] += (z - .78f) * .7f; }
    float roar = gm > .55f ? sinf((gm - .55f) / .45f * 3.14159265f) : 0, om2 = 2.5f;
    #define RG_SACO(u) (p->cv & 4 ? 1 + (int)(((u) * 1.15f - t * .16f + 40.f - floorf((u) * 1.15f - t * .16f + 40.f)) * RG_SAC) % RG_SAC : 0)
    #define RG_CHAN(m, u, g, sc, gm_) { int sc0 = c->sac; c->sac = p->cv & 4 ? RG_SACO(u) : 0; int j = (int)((u) * (RG_NB - 1)); float nx = -TY[j], ny = TX[j]; rg_cung(c, d, m, X[j] + nx * 1.6f, Y[j] + ny * 1.6f, atan2f(TY[j], TX[j]) + (g), sc, gm_, B[j] * .6f); c->sac = sc0; }
    RG_CHAN(6, .205f, -.52f + .30f * sinf(om2 * t + 2.2f + ph), .60f, .70f) RG_CHAN(6, .555f, .42f + .30f * sinf(om2 * t + 3.9f + ph), .64f, .70f)
    /* than: hinh ve co o ben phai nen dat tu chop duoi ve co */
    { float xx[RG_NB], yy[RG_NB], bb[RG_NB]; for (int j = 0; j < RG_NB; j++) { xx[j] = X[RG_NB - 1 - j]; yy[j] = Y[RG_NB - 1 - j]; bb[j] = B[RG_NB - 1 - j]; } int n0 = c->n; rg_dai(c, d, 0, RG_NB, xx, yy, 1.f, 1.f, bb, 0); if (p->cv & 4) for (int j = n0; j < c->n; j++) c->t[j].sac = (uint8_t)RG_SACO(1 - (j - n0) / (RG_NB - 1.f)); c->sac = RG_SACO(0.f); }
    RG_CHAN(5, .165f, -.20f + .32f * sinf(om2 * t + ph), .62f, 1.f) RG_CHAN(5, .515f, .66f + .32f * sinf(om2 * t + 1.6f + ph), .66f, 1.f)
    /* bom */
    static const float Q[8][4] = {{-1.0f, -7.0f, -2.35f, 25}, {.4f, 6.8f, 2.42f, 22}, {-2.4f, -5.2f, -2.62f, 31}, {-1.4f, 5.2f, 2.66f, 28}, {-3.0f, -3.2f, -2.86f, 36}, {-2.4f, 3.2f, 2.88f, 33}, {-3.4f, 1.0f, 3.08f, 37}, {-3.4f, -1.2f, -3.06f, 39}};
    for (int j = 0; j < 8; j++) { float g0 = Q[j][2] + ga, g1 = gt; while (g1 - g0 > 3.14159f) g1 -= 6.2831853f; while (g1 - g0 < -3.14159f) g1 += 6.2831853f; rg_soi(c, d, j < 2 ? 4 : 3, 8, RG_DX(Q[j][0], Q[j][1]), RG_DY(Q[j][0], Q[j][1]), g0, g1 * .75f + g0 * .25f, Q[j][3], j < 2 ? .92f : 1.f, .40f, 4.4f, t * 4.6f + j * 1.3f + ph, .84f + .16f * (j & 1), roar * .4f); }
    rg_cung(c, d, 2, RG_DX(6.5f, 4.4f), RG_DY(6.5f, 4.4f), ga - .07f + .05f * sinf(t * 1.7f + ph) + .20f * roar, hh, 1.f, roar * .3f);
    rg_cung(c, d, 1, hx, hy, ga - .05f * roar, hh, 1.f, roar * .35f);
    rg_soi(c, d, 7, 14, RG_DX(25.8f, -5.4f), RG_DY(25.8f, -5.4f), ga - .35f, ga - 3.05f, 50, 1.f, .52f, 5.6f, t * 3.1f + ph, 1.05f, roar * .5f);
    rg_soi(c, d, 7, 13, RG_DX(24.6f, -1.6f), RG_DY(24.6f, -1.6f), ga + .30f, ga + 2.75f, 40, .9f, .52f, 5.6f, t * 3.1f + 1.9f + ph, 1.05f, roar * .5f);
    /* ngoc dan duong */
    float ox = 53 + 2.5f * sinf(t * .9f + ph), oy = 2.5f * sinf(t * 1.35f + ph) - 1; ox += hx; oy += hy * .4f;
    for (int j = 0; j < 7; j++) { float g = 3.14159f + (j - 3) * .44f; rg_soi(c, d, 9, 5, ox + 3.4f * cosf(g), oy + 3.4f * sinf(g), g, 3.14159f, (13 - 1.3f * abs(j - 3)) * (1 + .12f * sinf(t * 7 + j * 2)), .62f, .38f, 3.6f, t * 9 + j * 1.7f, 1.f, .15f + .3f * roar); }
    rg_cung(c, d, 8, ox, oy, t * .9f, .80f, 1.f, .10f + .4f * roar);
    /* nguon sang: doc than + dau + ngoc */
    c->ns = 0; for (int j = 0; j < RG_NB - 6 && c->ns < 24; j += 3) { c->sx[c->ns] = X[j]; c->sy[c->ns] = Y[j]; c->sw[c->ns++] = 1.f - .5f * j / RG_NB; } c->sx[c->ns] = RG_DX(12.f, -2.f); c->sy[c->ns] = RG_DY(12.f, -2.f); c->sw[c->ns++] = 1.3f; c->sx[c->ns] = ox; c->sy[c->ns] = oy; c->sw[c->ns++] = 2.2f + .3f * sinf(t * 6);
}
/* PHUONG: manh 0 than + dau, 1 canh (goc vai o ox, oy ; huong +x ra ngon, long ru ve +y), 2 long duoi, 3 mao, 4 lua. Canh tinh 3 chieu roi chieu xuong mat nen (nhin nghieng tu tren) */
static void rg_canh(rg_con *c, const rg_dl *d, int m, int N, float vx, float vy, float vz, int ben, float dai, float ph, float bd, float nang, float sc) {
    m += c->m0; if (m >= d->p.n || N > 11) return; const rg_ts *p = &d->p; float P[11][3], C[11][3], w = p->o[m].w / 6.f, h = p->o[m].h / 6.f, ox = p->o[m].ox, oy = p->o[m].oy; float x = vx, y = vy, z = vz, bu = dai / (N - 1);
    for (int i = 0; i < N; i++) {
        float u = (float)i / (N - 1), be = nang + bd * (.52f + .40f * u) * sinf(ph - 1.05f * u), sw = .10f + .42f * u * u, cb = cosf(be), sb = sinf(be), l = 1 / sqrtf(1 + sw * sw); P[i][0] = x; P[i][1] = y; P[i][2] = z; x += -sw * l * bu; y += sb * l * bu; z += ben * cb * l * bu;
        float tr = .34f * bd * cosf(ph - 1.3f * u - .5f); C[i][0] = -.95f; C[i][1] = tr; C[i][2] = ben * (.06f + .10f * u); }
    #define RG_CX(q) (q[0])
    #define RG_CY(q) (-(q)[1] * .745f + (q)[2] * .667f)
    for (int i = 0; i + 1 < N; i++) {
        float X[4], Y[4], U[4], V[4]; for (int j = 0; j < 4; j++) { int a = i + (j == 1 || j == 2), b = j >= 2; float v = b ? (h - oy) * sc : -oy * sc; X[j] = P[a][0] + C[a][0] * v; Y[j] = RG_CY(P[a]) + RG_CY(C[a]) * v; U[j] = p->o[m].x + (ox + (w - ox) * a / (N - 1.f)) * 6; V[j] = p->o[m].y + (b ? h * 6 : 0); }
        float u = (i + .5f) / (N - 1), g = 1.06f + .16f * sinf(ph - 1.05f * u) + (ben < 0 ? -.10f : .06f); rg_4(c, d, X, Y, U, V, g, 0);
    }
}
static void rg_phuong(rg_con *c, const rg_dl *d, float t, float ph, float sang) {
    float w = t * 3.3f + ph, nhun = 2.8f * sinf(w + 2.5f), s = .66f, g = -.05f + .05f * sinf(w + 1.2f), bx = 0, by = nhun, gm = sang > 0 && sang < 1 ? sinf(sang * 3.14159265f) : 0;
    #define RG_BX(a, b) (bx + ((a) * cosf(g) - (b) * sinf(g)) * s)
    #define RG_BY(a, b) (by + ((a) * sinf(g) + (b) * cosf(g)) * s)
    static const float D[5][4] = {{-.44f, 78, .74f, .84f}, {.46f, 80, .74f, .90f}, {-.20f, 94, .82f, .92f}, {.24f, 96, .82f, 1.f}, {.03f, 108, .92f, 1.f}};
    rg_canh(c, d, 1, 11, RG_BX(9, -4), -by / .745f + 1.5f, -2.5f, -1, 63, w, 1.f, .30f, .80f);
    for (int j = 0; j < 5; j++) rg_soi(c, d, 2, 15, RG_BX(-14, 0), RG_BY(-14, 0) + D[j][0] * 6, 3.14159f - D[j][0] * 1.1f, 3.14159f + D[j][0] * .25f, D[j][1], D[j][2], .30f, 5.2f, t * 2.5f + j * 1.15f + ph, D[j][3], gm * .35f);
    rg_cung(c, d, 0, bx, by, g, s, 1.f, gm * .30f);
    for (int j = 0; j < 3; j++) rg_soi(c, d, 3, 7, RG_BX(31.f - j * 1.4f, -19.6f + j * .5f), RG_BY(31.f - j * 1.4f, -19.6f + j * .5f), -2.0f - .26f * j, -2.9f, 15.f + j * 1.5f, .78f, .34f, 3.4f, t * 4.2f + j * .8f, 1.05f, gm * .3f);
    rg_canh(c, d, 1, 11, RG_BX(8, -3), -by / .745f + 1.5f, 3.0f, 1, 65, w + .12f, 1.f, .30f, .82f);
    c->ns = 0; for (int j = 0; j < 9; j++) { c->sx[c->ns] = RG_BX(-14, 0) - j * 10.f; c->sy[c->ns] = by * .5f; c->sw[c->ns++] = .9f - .06f * j; } for (int j = 0; j < 3; j++) { c->sx[c->ns] = RG_BX(6 - j * 5, -4); c->sy[c->ns] = RG_BY(0, -4); c->sw[c->ns++] = 1.1f; } for (int j = -2; j <= 2; j++) if (j) { c->sx[c->ns] = -4.f - 6 * abs(j); c->sy[c->ns] = by + j * 13.f - 16.f * sinf(w - .5f) * .6f; c->sw[c->ns++] = 1.3f; } c->sx[c->ns] = RG_BX(33, -16); c->sy[c->ns] = RG_BY(33, -16); c->sw[c->ns++] = 1.2f;
}
/* DAN CO CANH (en, doi, buom): manh 0 than, 1 canh (nhu phuong) ; vai: bd = so con, a = nhip dap (1/10 lan / giay), b = 1: luot xen ke (en) */
static void rg_dan(rg_con *c, const rg_dl *d, const rg_vai *v, float t, float ph, float sang) {
    int n = v->bd < 1 ? 1 : v->bd > 7 ? 7 : v->bd; float f = v->a * .62831853f, w1 = d->p.o[c->m0 + 1].w / 6.f - d->p.o[c->m0 + 1].ox; c->ns = 0;
    for (int i = 0; i < n; i++) {
        float s = 1.f - .06f * (i * 3 % 5), x = -i * v->bs * .9f + 7 * sinf(t * .53f + i * 1.9f + ph), y = (i & 1 ? 1 : -1) * ((i + 1) / 2) * v->bs * .30f + 8 * sinf(t * .81f + i * 2.3f + ph), w = t * f * (1 + .05f * (i % 3)) + i * 1.7f + ph, bd = 1, vy = 6.5f * cosf(t * .81f + i * 2.3f + ph) / (v->vt + 6.f);
        if (v->b) { float g = sinf(t * .9f + i * 1.31f + ph); bd = .16f + .84f * rg_sm((g + .25f) * 1.6f); } float nh = bd * 1.8f * sinf(w + 2.5f), g = vy * .9f; y += nh;
        float ax = x + 2.f * s, ay = -(y - 1.f) / .745f; rg_canh(c, d, 1, 6, ax, ay, -1.2f * s, -1, w1 * s * 1.0f, w, bd * 1.15f, .30f, s); rg_cung(c, d, 0, x, y, g, s, 1.f, sang > 0 ? .25f * sinf(sang * 3.14159f) : 0); rg_canh(c, d, 1, 6, ax - .6f, ay, 1.2f * s, 1, w1 * s * 1.0f, w + .1f, bd * 1.15f, .30f, s);
        if (c->ns < 26) { c->sx[c->ns] = x; c->sy[c->ns] = y; c->sw[c->ns++] = 2.0f; }
    }
}
/* BOI (nhin nghieng): manh 0 than ca duoi (dau ben phai), 1 vay gan, 2 vay xa ; vai: bd bien do vay duoi, bs buoc song, a = nhip (1/10), b = lech mieng / co */
static void rg_boi(rg_con *c, const rg_dl *d, const rg_vai *v, float t, float ph, float sang) {
    enum { N = 22 }; float X[N], Y[N], B[N], L = d->p.o[c->m0].w / 6.f, K = 6.2831853f / v->bs, om = v->a * .62831853f; float y0 = 0, gm = sang > 0 && sang < 1 ? sinf(sang * 3.14159f) : 0;
    for (int i = 0; i < N; i++) { float z = L * (1 - (float)i / (N - 1)), e = rg_sm((z - L * .22f) / (L * .78f)); X[i] = -z; Y[i] = v->bd * (.10f + .90f * e) * sinf(K * z - om * t + ph); float u = (z / L - (1.1f - sang * 1.4f)) / .13f; B[i] = sang > 0 ? .5f * expf(-u * u) : 0; if (i == N - 1) y0 = Y[i]; } (void)y0;
    float vx = -L * (v->b ? v->b : 34) / 100.f; int j = (int)((1 + vx / L) * (N - 1)); if (j < 1) j = 1; float g = atan2f(Y[j + 1 < N ? j + 1 : j] - Y[j - 1], X[j + 1 < N ? j + 1 : j] - X[j - 1]);
    if (!(v->cv & 8)) rg_cung(c, d, 2, vx + 3, Y[j] - 1, g + .18f + .22f * sinf(om * .8f * t + 1.2f + ph), .92f, .72f, 0); rg_dai(c, d, 0, N, X, Y, 1.f, 1.f, B, 0); if (!(v->cv & 8)) rg_cung(c, d, 1, vx, Y[j], g + .08f + .26f * sinf(om * .8f * t + ph), 1.f, 1.02f, gm * .2f);
    c->ns = 0; for (int i = 2; i < N && c->ns < 12; i += 2) { c->sx[c->ns] = X[i]; c->sy[c->ns] = Y[i]; c->sw[c->ns++] = L > 80 ? 1.1f : .8f; }
}
/* chan 2 khuc cua tuan loc: goc hong (x, y), goc dui a, goi gap b */
static void rg_2kh(rg_con *c, const rg_dl *d, int m, float x, float y, float a, float b, float l, float gam) { float X[5] = {x}, Y[5] = {y}; float g[4] = {a, a + b * .25f, a + b * .9f, a + b}; for (int i = 0; i < 4; i++) { X[i + 1] = X[i] + l * .25f * cosf(g[i]); Y[i + 1] = Y[i] + l * .25f * sinf(g[i]); } rg_dai(c, d, m, 5, X, Y, 1.f, gam, 0, 0); }
/* XE TUAN LOC: manh 0 than tuan loc, 1 chan, 2 xe + ong gia, 3 day ; vai: bd = so tuan loc, bs = khoang cach, a = nhip chan */
static void rg_xe(rg_con *c, const rg_dl *d, const rg_vai *v, float t, float ph, float sang) {
    int n = v->bd < 1 ? 1 : v->bd > 4 ? 4 : v->bd; float f = v->a * .62831853f, gx[5], gy[5], gm = sang > 0 && sang < 1 ? sinf(sang * 3.14159f) : 0; for (int i = 0; i <= n; i++) { gx[i] = -i * (float)v->bs - (i == n ? 14 : 0); gy[i] = -5.f * sinf(t * 1.15f - i * .62f + ph) - (n - i) * 2.2f + (i == n ? 1.f : -1.8f * fabsf(sinf(t * f * .5f - i * .9f))); }
    for (int lop = 0; lop < 2; lop++) for (int i = 0; i < n; i++) { float X[8], Y[8], x0 = gx[i] - 6, y0 = gy[i] - 1 + lop * 2.5f, x1 = gx[i + 1] + (i + 1 == n ? 19 : 8), y1 = gy[i + 1] + (i + 1 == n ? -1 : -1) + lop * 2.5f; if (lop && i + 1 < n) continue; for (int q = 0; q < 8; q++) { float u = 1 - q / 7.f; X[q] = x0 + (x1 - x0) * u; Y[q] = y0 + (y1 - y0) * u + 3.f * u * (1 - u) * 4 * (.6f + .2f * sinf(t * 3 + i)); } rg_dai(c, d, 3, 8, X, Y, 1.f, lop ? 1.f : .7f, 0, gm * .4f); }
    for (int i = n - 1; i >= 0; i--) {
        float x = gx[i], y = gy[i], g = -.05f + .08f * sinf(t * f + i * .9f + 1.f), w = t * f - i * .9f + ph; static const float H[4][4] = {{8.2f, 4.6f, .55f, -1}, {-8.4f, 4.2f, 3.6f, 1}, {6.8f, 4.8f, 0, -1}, {-9.6f, 4.4f, 3.05f, 1}};       /* x, y, pha, chieu goi */
        for (int q = 0; q < 4; q++) { if (q == 2) rg_cung(c, d, 0, x, y, g, 1.f, 1.f, gm * .25f); float s = sinf(w + H[q][2]), k = cosf(w + H[q][2]), a = 1.57f - .80f * s, b = H[q][3] < 0 ? 1.25f * rg_sm(.5f + .5f * k) + .06f : -.35f - .75f * rg_sm(.5f + .5f * k) + .40f; rg_2kh(c, d, 1, x + H[q][0] * cosf(g) - H[q][1] * sinf(g), y + H[q][0] * sinf(g) + H[q][1] * cosf(g), a + g, b, 14.f, q < 2 ? .66f : 1.f); }
    }
    rg_cung(c, d, 2, gx[n], gy[n], .05f * sinf(t * 1.15f - n * .62f + ph - .8f), 1.f, 1.f, gm * .25f);
    c->ns = 0; for (int i = 0; i <= n; i++) for (int j = 0; j < 2; j++) { c->sx[c->ns] = gx[i] - j * 10 + 4; c->sy[c->ns] = gy[i]; c->sw[c->ns++] = 1.2f; }
}
/* MA: manh 0 = ma doc theo +x (dau o goc trai, vat ao ben phai), dung thang, vat phap phoi */
static void rg_ma(rg_con *c, const rg_dl *d, const rg_vai *v, float t, float ph, float sang) {
    enum { N = 12 }; float X[N], Y[N], L = d->p.o[c->m0].w / 6.f, y = -L * .5f + 5 * sinf(t * 1.1f + ph), x = 4 * sinf(t * .6f + ph), g = 1.5708f, q = L / (N - 1); (void)v;
    for (int i = 0; i < N; i++) { float u = (float)i / (N - 1); X[i] = x; Y[i] = y; float e = g + .30f * u + .42f * u * sinf(4.2f * u - t * 2.6f + ph); x += q * cosf(e); y += q * sinf(e); }
    rg_dai(c, d, 0, N, X, Y, 1.f, 1.f + .10f * sinf(t * 1.7f + ph), 0, sang > 0 ? .4f * sinf(sang * 3.14159f) : 0); c->ns = 0; for (int i = 1; i < N; i += 3) { c->sx[c->ns] = X[i]; c->sy[c->ns] = Y[i]; c->sw[c->ns++] = 1.5f; }
}
/* TIM CO CANH (nhin thang): manh 0 tim, 1 canh (goc trai, long ru xuong) ; vai: bd = so tim, a = nhip dap */
static void rg_tim(rg_con *c, const rg_dl *d, const rg_vai *v, float t, float ph, float sang) {
    int n = v->bd < 1 ? 1 : v->bd > 5 ? 5 : v->bd; float f = v->a * .62831853f, W1 = d->p.o[c->m0 + 1].w / 6.f; c->ns = 0;
    for (int i = 0; i < n; i++) {
        float s = i == 0 ? 1.f : .52f + .10f * (i * 2 % 3), x = i ? -34.f - i * v->bs * .62f + 6 * sinf(t * .6f + i * 2.f) : 0, y = i ? (i & 1 ? -14.f : 13.f) + 6 * sinf(t * .9f + i * 1.7f + ph) : 4 * sinf(t * .8f + ph), w = t * f * (i ? 1.18f : 1.f) + i * 1.9f + ph, dp = sinf(w), nh = 2.6f * s * sinf(w + 2.6f), dt = 1 + .07f * powf(.5f + .5f * sinf(t * 5.2f + i * 1.3f), 4); y += nh;
        for (int b = -1; b <= 1; b += 2) { float X[7], Y[7], px = x + b * 6.6f * s, py = y - 2.4f * s, q = W1 * s / 6; for (int j = 0; j < 7; j++) { float u = j / 6.f, g = -.42f - .62f * (dp * (1 - .25f * u) + .35f * u * cosf(w - .9f)) + .45f * u; X[j] = px; Y[j] = py; px += b * q * cosf(g) * (.80f + .20f * cosf(g)); py += q * sinf(g); } rg_dai(c, d, 1, 7, X, Y, b * s, 1.f + .08f * dp, 0, sang > 0 ? .25f * sinf(sang * 3.14159f) : 0); }
        rg_cung(c, d, 0, x, y, .10f * sinf(t * .9f + i + ph), s * dt, 1.f, .10f + (dt - 1) * 3 + (sang > 0 ? .3f * sinf(sang * 3.14159f) : 0));
        for (int j = -1; j <= 1 && c->ns < 26; j++) { c->sx[c->ns] = x + j * 13 * s; c->sy[c->ns] = y; c->sw[c->ns++] = 1.5f * s; }
    }
}
/* CA KOI (nhin tu tren): b manh than khac mau (0 = 3), roi 1 manh vay nguc ; vai: bd bien do quay duoi, a = nhip */
static void rg_koi(rg_con *c, const rg_dl *d, const rg_vai *v, float t, float ph, int mau) {
    enum { N = 18 }; float X[N], Y[N], L = d->p.o[c->m0].w / 6.f, K = 6.2831853f / v->bs, om = v->a * .62831853f, qu = .22f * sinf(t * .31f + ph * 1.7f); int nm = v->b ? v->b : 3; mau %= nm;
    for (int i = 0; i < N; i++) { float z = L * (1 - (float)i / (N - 1)), e = rg_sm(z / L * 1.15f); X[i] = -z * cosf(qu); Y[i] = z * sinf(qu) * -1.f + v->bd * (.12f + 1.05f * e * e) * sinf(K * z - om * t + ph) + 9 * sinf(t * .23f + ph); }
    int j = (int)((1 - 17.f / L) * (N - 1)); float g = atan2f(Y[j + 1] - Y[j - 1], X[j + 1] - X[j - 1]), nx = -sinf(g), ny = cosf(g), dp = .30f * sinf(om * .55f * t + ph);
    for (int b = -1; b <= 1; b += 2) { float x = X[j] + nx * b * 5.6f, y = Y[j] + ny * b * 5.6f, G = g + b * (2.05f + dp * b), l = 13, xx[4], yy[4]; for (int i = 0; i < 4; i++) { float u = i / 3.f; xx[i] = x + l * u * cosf(G + b * .25f * u); yy[i] = y + l * u * sinf(G + b * .25f * u); } rg_dai(c, d, nm, 4, xx, yy, -b * .95f, .94f, 0, 0); }
    rg_dai(c, d, mau, N, X, Y, 1.f, 1.f, 0, 0); c->ns = 0; for (int i = 2; i < N; i += 5) { c->sx[c->ns] = X[i]; c->sy[c->ns] = Y[i]; c->sw[c->ns++] = .55f; }
}
/* dia tron: cac lop quay rieng, nam nghieng theo mat nen (dep 2/3) */
static void rg_dia(rg_con *c, const rg_dl *d, float t, float ph, float sang) {
    const rg_ts *p = &d->p; for (int i = p->n - p->nd; i < p->n; i++) {
        float g = p->o[i].q * .5f * .0174533f * t + p->o[i].ph * .0245437f, s = 1 + (p->o[i].ck ? p->o[i].bd / 200.f * sinf(6.2831853f * (t * 10.f / p->o[i].ck + p->o[i].ph / 256.f)) : 0), C = cosf(g) * s, S = sinf(g) * s, w = p->o[i].w / 6.f, h = p->o[i].h / 6.f, X[4], Y[4], U[4], V[4]; static const float ex[4] = {0, 1, 1, 0}, ey[4] = {0, 0, 1, 1};
        for (int j = 0; j < 4; j++) { float a = ex[j] * w - p->o[i].ox, b = ey[j] * h - p->o[i].oy; X[j] = a * C - b * S; Y[j] = (a * S + b * C) * .667f; U[j] = p->o[i].x + ex[j] * p->o[i].w; V[j] = p->o[i].y + ey[j] * p->o[i].h; }
        float u = sang * 1.5f - (i - (p->n - p->nd)) * .25f, gm = sang > 0 && u > 0 && u < 1 ? sinf(u * 3.14159f) : 0; rg_4(c, d, X, Y, U, V, 1.f, .42f * gm);
    }
    c->ns = 0; for (int j = 0; j < 12; j++) { float a = j * .5236f + ph; c->sx[c->ns] = 46 * cosf(a); c->sy[c->ns] = 46 * .667f * sinf(a); c->sw[c->ns++] = .95f; }
}
static rg_con *rg_moi(float x, float y, float sc, int m0) { if (rg_nc >= RG_CON) return 0; rg_con *c = &rg_c[rg_nc]; c->n = c->ns = c->sac = c->lat = 0; c->x0 = c->y0 = 1 << 20; c->x1 = c->y1 = -(1 << 20); c->kx = x; c->ky = y; c->kd = sc; c->m0 = m0; c->ep = 1; return c; }
static float rg_xung(rg_con *c, float t, float ck, float ph) { float q = t / ck + ph; q -= floorf(q); float g = q < .34f ? q / .34f : 0, x = g > 0 ? sinf(g * 3.14159265f) : 0; c->V = .88f + .12f * x; c->H = .62f + .60f * x; return g; }
/* tam loi di tai x (diem ban do) */
static float rg_lan(float x) { float c = (x - 12) / 24.f; int i; if (c < 0) c = 0; i = (int)c; if (i >= ng.ncol - 1) return ng.lan_c[ng.ncol > 0 ? ng.ncol - 1 : 0] / 16.f; c -= i; return (ng.lan_c[i] + (ng.lan_c[i + 1] - ng.lan_c[i]) * c) / 16.f; }
/* dung luoi 1 con vai v vao c */
static void rg_con1(rg_con *c, const rg_dl *d, const rg_vai *v, float t, float ph, float g, int i) {
    switch (v->loai) { case 1: rg_rong(c, d, v, t, ph, g); break; case 2: rg_phuong(c, d, t, ph, g); break; case 3: rg_dan(c, d, v, t, ph, g); break; case 4: rg_boi(c, d, v, t, ph, g); break; case 5: rg_xe(c, d, v, t, ph, g); break; case 6: rg_ma(c, d, v, t, ph, g); break; case 7: rg_tim(c, d, v, t, ph, g); break; case 8: rg_koi(c, d, v, t, ph, i); break; }
}
/* NEN DUNG YEN (quan tri 29/12 03:57 "nen co the dong hoac tat dong"): moi khoang trong tren loi di (ng.h loai 4) xep 1 hoac vai con cach deu, khung hinh tung con nam dung giua loi di, con nao cung ngoanh ve giua ban do.
 * Cho dat tinh 1 lan, doi ban do / goi / net ve thi tinh lai ; con khong vua khoang trong thi thu nho lai chut, hep qua thi de trong */
#define RG_YEN 40
static struct { uint32_t khoa; int n; struct { int z, i, lat; float sc, x, y, a, b; } c[RG_YEN]; } rg_yn;
static rg_con rg_tam;
/* tu the dep cua tung loai khi dung yen: phuong, tim giang rong 2 canh ; dan chim moi con 1 nhip */
static float rg_the(int loai, int i, int z) { return loai == 2 ? 4.05f : loai == 7 ? .9f : loai == 4 ? .6f + i * 1.3f : i * 2.4f + z; }
static void rg_xep(const rg_dl *d) {
    const rg_ts *p = &d->p; int so = 0; rg_yn.n = 0; float k = (float)ng.k;
    for (int q = 0; q < ng.nh; q++) {
        const ng_hinh *h = &ng.h[q]; if (h->loai != 4) continue; float L = (float)h->x, W = (float)h->y, tong = 0, kc = 0, B[6][4], S[6]; int m = 0, lat = L + W * .5f > ng.ban_w * .5f + 30, Z[6];
        while (m < 6) {
            int z = (so + m) % p->nv; const rg_vai *v = &p->v[z]; float s = ng.lan_s * v->co / 10000.f; rg_con *c = &rg_tam; c->n = c->ns = c->sac = 0; c->x0 = c->y0 = 1 << 20; c->x1 = c->y1 = -(1 << 20); c->kx = c->ky = 0; c->kd = s; c->m0 = v->m0; c->ep = 1; c->lat = lat;
            rg_con1(c, d, v, 0, rg_the(v->loai, so + m, z), 0, so + m); if (!c->n) break; float be = (c->x1 - c->x0) / k, f = 1, x = be * .42f; if (x < 46) x = 46; if (!m && be > W - 10) { f = (W - 10) / be; if (f < .6f) break; be *= f; }
            if (m && tong + kc + be + x > W - 20) break; if (m) kc += x; tong += be; Z[m] = z; S[m] = s * f; B[m][0] = c->x0 / k * f; B[m][1] = c->x1 / k * f; B[m][2] = c->y0 / k * f; B[m][3] = c->y1 / k * f; m++;
        }
        float x = L, k_ = (W - tong) / (m + 1);
        for (int j = 0; j < m && rg_yn.n < RG_YEN; j++) { x += k_; float e = x + B[j][1] - B[j][0]; rg_yn.c[rg_yn.n].z = Z[j]; rg_yn.c[rg_yn.n].i = so + j; rg_yn.c[rg_yn.n].lat = lat; rg_yn.c[rg_yn.n].sc = S[j]; rg_yn.c[rg_yn.n].x = x - B[j][0]; rg_yn.c[rg_yn.n].y = (rg_lan(x) + rg_lan(e) + 2 * rg_lan((x + e) * .5f)) * .25f - (B[j][2] + B[j][3]) * .5f; rg_yn.c[rg_yn.n].a = x; rg_yn.c[rg_yn.n].b = e; rg_yn.n++; x = e; }
        so += m;
    }
}
static void rg_yen(const rg_dl *d, int lx0, int lx1) {
    uint32_t K = (uint32_t)ng_d.ban * 2654435761u ^ (uint32_t)(ng.k * 131 + ng.lan_s * 7 + ng.ban_w); for (int i = 0; i < ng.nh; i++) K = (K ^ (uint32_t)(ng.h[i].x * 31 + ng.h[i].y * 7 + ng.h[i].loai)) * 16777619u; for (int i = 0; i < ng.ncol; i++) K = (K ^ (uint32_t)ng.lan_c[i]) * 16777619u; if (!K) K = 1;
    if (K != rg_yn.khoa) { rg_xep(d); rg_yn.khoa = K; }
    for (int j = 0; j < rg_yn.n; j++) {
        if (rg_yn.c[j].b < lx0 - 36 || rg_yn.c[j].a > lx1 + 36) continue; const rg_vai *v = &d->p.v[rg_yn.c[j].z]; rg_con *c = rg_moi(rg_yn.c[j].x, rg_yn.c[j].y, rg_yn.c[j].sc, v->m0); if (!c) return;
        c->lat = rg_yn.c[j].lat; c->V = .94f; c->H = .74f; rg_con1(c, d, v, 0, rg_the(v->loai, rg_yn.c[j].i, rg_yn.c[j].z), 0, rg_yn.c[j].i); if (c->n) rg_nc++;
    }
}
/* dat con vat dang o trong man hinh. lx0..lx1 = doan ban do nhin thay (diem game) ; lan: yc = giua loi di, sc = co */
static void rg_khung(const rg_dl *d, int lx0, int lx1) {
    rg_nc = 0; const rg_ts *p = &d->p; if (!p->loai || !d->px[0]) return; float t = (float)(ng.t % 36000000) / 1000.f;
    if (p->nd) for (int i = 0; i < ng.nh; i++) { const ng_hinh *h = &ng.h[i]; if (h->loai != 1 || h->x > lx1 + 4 || h->x + 120 < lx0 - 4) continue; rg_con *c = rg_moi(h->x + 60, h->y + 36, 1.f, 0); if (!c) break; float g = 0; if (ng.dung) c->V = .94f, c->H = .74f; else g = rg_xung(c, t, 8.f, i * .29f); rg_dia(c, d, t, i * 1.1f, g); if (c->n) rg_nc++; }
    if (!ng.lan_s || !p->nv) return;
    if (ng.dung) { rg_yen(d, lx0, lx1); return; }
    for (int z = 0; z < p->nv; z++) {
        const rg_vai *v = &p->v[z]; float sc = ng.lan_s * v->co / 10000.f, dai = 320 * sc, D = ng.ban_w + dai + 80, V = v->vt * sc; int n = (int)(D / (v->cach * ng.lan_s / 100.f) + .5f); if (n < 1) n = 1; if (n > 24) n = 24;
        for (int i = 0; i < n; i++) {
            float x = fmodf(t * V + i * D / n + z * 170.f, D) - 70 * sc; int lat = v->cv & 1; if (lat) x = ng.ban_w - x; float tr = lat ? 240 : 80, sau = lat ? 80 : 240; if (x + tr * sc < lx0 || x - sau * sc > lx1) continue;
            rg_con *c = rg_moi(x, (rg_lan(x) + rg_lan(x + (lat ? 160 : -160) * sc)) * .5f + (v->dy + 4 * sinf(t * .37f + i * 2.f + z)) * ng.lan_s / 100.f, sc, v->m0); if (!c) return; c->lat = lat; float g = rg_xung(c, t, 9.f, i * .37f + z * .21f);
            rg_con1(c, d, v, t, i * 2.4f + z, g, i); if (c->n) rg_nc++;
        }
    }
}

/* ---- to 1 o 24 x 24 */
#define RG_LX 3                 /* le trai / tren cua vung to (diem game): de lay bong do cua phan hinh nam o o ben canh */
#define RG_LY 4
#define RG_KT 8                 /* he so net lon nhat cua may (gfx.c: 1..8) */
#define RG_CO ((24 + RG_LX) * RG_KT * (24 + RG_LY) * RG_KT)
static __thread uint16_t rg_P[RG_CO]; static __thread uint8_t rg_A[RG_CO], rg_M[RG_CO];        /* hang = (24 + RG_LX) k diem ; o (0, 0) cua o gach = diem (RG_LX k, RG_LY k) */
static __thread short rg_xa[(24 + RG_LY) * RG_KT], rg_xb[(24 + RG_LY) * RG_KT]; static __thread int rg_nc_;       /* moi hang: doan [xa, xb] da co hinh ; rg_nc_ = be hang dang dung */
#define RG_VL(m) (uint8_t)(!sac || (m) > 1 ? (m) : ((m) ? RG_VLI - 1 + RG_SAC : RG_VLI - 1) + sac)
static void rg_tg(const rg_dl *d, const rg_tu *t, int a, int b, int e, int ox, int oy, int n, int x0, int y0, int x1, int y1) {
    int X[3] = {(int)lroundf((t->x[a] - ox) * 16), (int)lroundf((t->x[b] - ox) * 16), (int)lroundf((t->x[e] - ox) * 16)}, Y[3] = {(int)lroundf((t->y[a] - oy) * 16), (int)lroundf((t->y[b] - oy) * 16), (int)lroundf((t->y[e] - oy) * 16)}; float U[3] = {t->u[a], t->u[b], t->u[e]}, V[3] = {t->v[a], t->v[b], t->v[e]};
    int64_t dt = (int64_t)(X[1] - X[0]) * (Y[2] - Y[0]) - (int64_t)(X[2] - X[0]) * (Y[1] - Y[0]); if (!dt) return; if (dt < 0) { int z = X[1]; X[1] = X[2]; X[2] = z; z = Y[1]; Y[1] = Y[2]; Y[2] = z; float f = U[1]; U[1] = U[2]; U[2] = f; f = V[1]; V[1] = V[2]; V[2] = f; dt = -dt; }
    int ax = X[0] < X[1] ? X[0] : X[1], bx = X[0] > X[1] ? X[0] : X[1], ay = Y[0] < Y[1] ? Y[0] : Y[1], by = Y[0] > Y[1] ? Y[0] : Y[1]; if (X[2] < ax) ax = X[2]; if (X[2] > bx) bx = X[2]; if (Y[2] < ay) ay = Y[2]; if (Y[2] > by) by = Y[2];
    ax = (ax - 8) >> 4; bx = (bx + 8) >> 4; ay = (ay - 8) >> 4; by = (by + 8) >> 4; if (ax < x0) ax = x0; if (ay < y0) ay = y0; if (bx > x1 - 1) bx = x1 - 1; if (by > y1 - 1) by = y1 - 1; if (ax > bx || ay > by) return;
    float iv = 1.f / (float)dt, ux = ((U[1] - U[0]) * (Y[2] - Y[0]) - (U[2] - U[0]) * (Y[1] - Y[0])) * iv * 16, uy = ((U[2] - U[0]) * (X[1] - X[0]) - (U[1] - U[0]) * (X[2] - X[0])) * iv * 16, vx = ((V[1] - V[0]) * (Y[2] - Y[0]) - (V[2] - V[0]) * (Y[1] - Y[0])) * iv * 16, vy = ((V[2] - V[0]) * (X[1] - X[0]) - (V[1] - V[0]) * (X[2] - X[0])) * iv * 16;
    int64_t E[3], Ey[3]; int Ex[3]; float Ei[3]; for (int i = 0; i < 3; i++) { int j = (i + 1) % 3, dx = X[j] - X[i], dy = Y[j] - Y[i]; int tl = dy < 0 || (dy == 0 && dx > 0); E[i] = (int64_t)dx * (ay * 16 + 8 - Y[i]) - (int64_t)dy * (ax * 16 + 8 - X[i]) - (tl ? 0 : 1); Ex[i] = -dy * 16; Ey[i] = (int64_t)dx * 16; Ei[i] = Ex[i] ? 1.f / (float)Ex[i] : 0; }
    float ep = fabsf(ux * vy - uy * vx); int l = ep > 11 ? 2 : ep > 3.1f ? 1 : 0, sac = t->sac; if (l) { float z = l == 2 ? .25f : .5f; for (int i = 0; i < 3; i++) { U[i] *= z; V[i] *= z; } ux *= z; uy *= z; vx *= z; vy *= z; }
    float px = ax + .5f - X[0] / 16.f, py = ay + .5f - Y[0] / 16.f; int u0 = (int)((U[0] + px * ux + py * uy - .5f) * 65536), v0 = (int)((V[0] + px * vx + py * vy - .5f) * 65536), dux = (int)(ux * 65536), duy = (int)(uy * 65536), dvx = (int)(vx * 65536), dvy = (int)(vy * 65536), W = d->w[l], HH = d->h[l]; uint32_t gam = t->gam, cg = t->cong; const uint32_t *px_ = d->px[l];
    for (int y = ay; y <= by; y++, u0 += duy, v0 += dvy) {
        int xa = 0, xb = bx - ax;
        for (int i = 0; i < 3; i++) {
            int64_t e = E[i]; E[i] += Ey[i]; int D = Ex[i];
            if (D > 0) { if (e < 0) { int q = (int)((float)-e * Ei[i]); while (q > 0 && e + (int64_t)D * (q - 1) >= 0) q--; while (e + (int64_t)D * q < 0) q++; if (q > xa) xa = q; } }
            else if (e < 0) xb = -1; else if (D < 0) { int q = (int)((float)-e * Ei[i]); while (e + (int64_t)D * q < 0) q--; while (e + (int64_t)D * (q + 1) >= 0) q++; if (q < xb) xb = q; }
        }
        if (xa > xb) continue; int u = u0 + dux * xa, v = v0 + dvx * xa; xa += ax; xb += ax; if (xa < rg_xa[y]) rg_xa[y] = (short)xa; if (xb > rg_xb[y]) rg_xb[y] = (short)xb; uint16_t *P = rg_P + (size_t)y * n; uint8_t *A = rg_A + (size_t)y * n, *M = rg_M + (size_t)y * n;
        for (int x = xa; x <= xb; x++, u += dux, v += dvx) {
            uint32_t A0 = A[x]; if (A0 == 255) continue; int iu = u >> 16, iv2 = v >> 16; if ((unsigned)iu >= (unsigned)(W - 1) || (unsigned)iv2 >= (unsigned)(HH - 1)) continue;
            const uint32_t *q = px_ + (size_t)iv2 * W + iu; uint32_t a_ = q[0], b_ = q[1], c_ = q[W], d_ = q[W + 1]; if (!((a_ | b_ | c_ | d_) & 0xFF0000)) continue;
            uint32_t fu = (uint32_t)u >> 8 & 255, fv = (uint32_t)v >> 8 & 255, w0 = (256 - fu) * (256 - fv) >> 8, w1 = fu * (256 - fv) >> 8, w2 = (256 - fu) * fv >> 8, w3 = 256 - w0 - w1 - w2, s = (a_ & 0xFF00FF) * w0 + (b_ & 0xFF00FF) * w1 + (c_ & 0xFF00FF) * w2 + (d_ & 0xFF00FF) * w3, al = s >> 24, I = s >> 8 & 255;
            if (al < 4) continue; if (al > 251) al = 255; if (gam != 128) I = I * gam >> 7; if (cg) I += I * cg >> 7; if (I > 255) I = 255; if (al > 127 && A0 < 128) M[x] = RG_VL(q[fu >> 7] >> 24);
            if (A0) { al = (al * (255 - A0) + 127) / 255; P[x] = (uint16_t)(P[x] + I * al); A[x] = (uint8_t)(A0 + al); } else { P[x] = (uint16_t)(I * al); A[x] = (uint8_t)al; }
        }
    }
}
/* do hinh vao o (mx, my) (kem le) ; da = vung to da co hinh con khac (de chong len, khoi xoa) ; tra 1 = co ve */
static int rg_o2(const rg_dl *d, const rg_con *c, int mx, int my, int x0, int y0, int x1, int y1, int da) {      /* ve con o tren truoc, con o duoi sau */
    int k = ng.k, n = (24 + RG_LX) * k, ox = (mx - RG_LX) * k, oy = (my - RG_LY) * k, co = da, ve = 0, X0, Y0, X1, Y1; x1 += RG_LX * k; y1 += RG_LY * k; if (ng_muc) { x0 += RG_LX * k; y0 += RG_LY * k; }          /* khong bong do thi khoi to phan le */
    X0 = ox + x0; Y0 = oy + y0; X1 = ox + x1; Y1 = oy + y1; if (c->x1 < X0 || c->x0 > X1 || c->y1 < Y0 || c->y0 > Y1) return 0;
    for (int i = c->n - 1; i >= 0; i--) {
        const rg_tu *t = &c->t[i]; if (t->x1 < X0 || t->x0 > X1 || t->y1 < Y0 || t->y0 > Y1) continue;
        if (!co) {                     /* xoa dung phan lan truoc da to */
            co = 1; int nr = (24 + RG_LY) * k; if (rg_nc_ != n) { rg_nc_ = n; memset(rg_P, 0, sizeof rg_P); memset(rg_A, 0, sizeof rg_A); memset(rg_M, 0, sizeof rg_M); for (int y = 0; y < nr; y++) { rg_xa[y] = 32000; rg_xb[y] = -1; } }
            for (int y = 0; y < nr; y++) { int a = rg_xa[y], m = rg_xb[y] - a + 1; if (m <= 0) continue; size_t q = (size_t)y * n + a; memset(rg_P + q, 0, (size_t)m * 2); memset(rg_A + q, 0, (size_t)m); memset(rg_M + q, 0, (size_t)m); rg_xa[y] = 32000; rg_xb[y] = -1; }
        }
        ve = 1; rg_tg(d, t, 0, 2, 3, ox, oy, n, x0, y0, x1, y1); rg_tg(d, t, 0, 1, 2, ox, oy, n, x0, y0, x1, y1);
    }
    return ve;
}
static int rg_o(const rg_dl *d, const rg_con *c, int mx, int my, int x0, int y0, int x1, int y1) { return rg_o2(d, c, mx, my, x0, y0, x1, y1, 0); }
/* luoi sang 7 x 7 (cach 4 diem) quanh con vat: g[0] do sang, g[1] g[2] huong toi nguon sang. Tra 0 = khong co gi */
#define RG_R 36.f
static int rg_quang(int mx, int my, float g[49][3]) {
    float M = 0; memset(g, 0, sizeof(float) * 147);
    for (int j = 0; j < rg_nc; j++) {
        const rg_con *c = &rg_c[j]; float R = RG_R * c->kd, r2 = 1 / (R * R); int k = ng.k; if (c->x1 + (int)R * k < mx * k || c->x0 - (int)R * k > (mx + 24) * k || c->y1 + (int)R * k < my * k || c->y0 - (int)R * k > (my + 24) * k) continue;
        for (int i = 0; i < c->ns; i++) {
            float X = c->kx + (c->lat ? -c->sx[i] : c->sx[i]) * c->kd, Y = c->ky + c->sy[i] * c->kd; if (X + R < mx || X - R > mx + 24 || Y + R < my || Y - R > my + 24) continue; float w = c->sw[i] * c->H * .30f;
            for (int q = 0; q < 49; q++) { float dx = X - (mx + (q % 7) * 4), dy = (Y - (my + (q / 7) * 4)) * 1.18f, e = 1 - (dx * dx + dy * dy) * r2; if (e <= 0) continue; e = e * e * e * w; g[q][0] += e; float l = e / (sqrtf(dx * dx + dy * dy) + 3.f); g[q][1] += dx * l; g[q][2] += dy * l; if (g[q][0] > M) M = g[q][0]; }
        }
    }
    return M > .012f;
}
#endif
