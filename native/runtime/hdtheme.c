/* hdtheme.c - CHU DE cua may HD (nam trong gfx.c, sau hd3d.c). Quan tri chon chu de trong trang quan tri, may chu bao
 * cho app (HdUi -> Graphics.setStrokeStyle(0x4870 + ma)):
 *   1 Giang sinh : tuyet roi 3 lop, mat dat / co phu trang, dinh vat the co tuyet dong
 *   2 Tinh nhan  : trai tim bay len, sao lap lanh
 *   3 Vui nhon   : phao giay roi, bong bay
 *   4 Halloween  : doi bay, hon ma lo lung, suong tim, canh nga chieu toi
 *   6 Co hon     : (ban 35) troi + nen do tham toi nhu tan the (th_ground), vat the nhuom do sam (th_cohon), suong do day, khoi do
 *                  bay o dinh man, tan lua do cam bay len, tro xam roi, doi do den, hon ma do mo; dau lau to giua Cong vien (HdTrangTri)
 * Hat ve bang "con dau" (anh nho ve bang cong thuc, co khoi sang toi) to mau luc ve; vi tri hat tinh theo thoi gian
 * (khong can trang thai) nen khong ton gi khi tat.
 */
int gfx_theme;                      /* chu de dang bat (0 = khong) */
extern int gfx_theme_trai;

/* ------------------------------------------------------------ con dau: moi diem = do sang L (180 = mau goc, 255 = trang)
 * + do duc A */
typedef struct th_stamp {
    uint8_t *la;                    /* w * h * 2 byte: L, A */
    int w, h;
} th_stamp;

enum {
    TS_FLAKE = 0, TS_HEART, TS_STAR, TS_BALLOON, TS_GHOST, TS_BAT0, TS_BAT1, TS_BAT2, TS_CONF0,
    TS_BUOM0 = TS_CONF0 + 8, TS_BUOM1, TS_BUOM2,        /* buom: canh mo het / mo vua / khep */
    TS_LA0, TS_LA1, TS_LA2, TS_LA3,                     /* canh hoa / la nho, 4 goc xoay */
    TS_HOA0, TS_HOA1,                                   /* ban 37: hoa 5 canh (mai / dao), 2 goc xoay */
    TS_CHIM0, TS_CHIM1,                                 /* ban 37: chim hai au: canh vo len / ha xuong */
    TS_DIEU,                                            /* ban 37: dieu hinh thoi (nan cheo) */
    TS_CA,                                              /* ban 37: ca nho boi (dai duong) */
    TS_N
};
static th_stamp th_st[TS_N];
static int th_k;

/* ham hinh: (u, v) trong [-1, 1] -> do sang L (0..255), tra ve 0 neu ngoai hinh, 1 neu trong */
static int th_shape(int id, float u, float v, int *L) {
    switch (id) {
    case TS_BUOM0:
    case TS_BUOM1:
    case TS_BUOM2: {                /* buom nhin tu tren: than + 2 doi canh, be ngang canh theo muc mo */
        static const float mo[3] = {1.0f, 0.62f, 0.26f};
        float sx = mo[id - TS_BUOM0];
        if (fabsf(u) < 0.085f && v > -0.50f && v < 0.56f) {
            *L = 46;
            return 1;
        }
        if (v < -0.48f && v > -0.84f && fabsf(fabsf(u) - (0.06f + (-0.48f - v) * 0.55f)) < 0.045f) {     /* rau */
            *L = 46;
            return 1;
        }
        float x = fabsf(u) / sx;
        if (x > 1.0f) return 0;
        float a1 = (x - 0.47f) / 0.47f, b1 = (v + 0.30f) / 0.44f;          /* canh tren */
        float a2 = (x - 0.36f) / 0.34f, b2 = (v - 0.36f) / 0.32f;          /* canh duoi */
        float d1 = a1 * a1 + b1 * b1, d2 = a2 * a2 + b2 * b2;
        float d = d1 < d2 ? d1 : d2;
        if (d > 1.0f) return 0;
        float sh;
        if (d > 0.70f) sh = 76.0f;                                         /* vien toi */
        else if (d1 < 0.15f) sh = 246.0f;                                  /* dom sang giua canh */
        else if (d2 < 0.13f) sh = 234.0f;
        else sh = 182.0f - d * 26.0f;
        *L = (int)sh;
        return 1;
    }
    case TS_LA0:
    case TS_LA1:
    case TS_LA2:
    case TS_LA3: {                  /* canh hoa / la nho hinh thoi tron */
        float g = (float)(id - TS_LA0) * 0.7853982f;
        float c = cosf(g), sn = sinf(g);
        float x = u * c + v * sn, y = -u * sn + v * c;
        float d = x * x / 0.80f + y * y / 0.20f;
        if (d > 1.0f) return 0;
        float sh = 190.0f + x * 44.0f - (d > 0.68f ? 42.0f : 0.0f);
        *L = sh < 60 ? 60 : sh > 255 ? 255 : (int)sh;
        return 1;
    }
    case TS_HOA0:
    case TS_HOA1: {                 /* ban 37: hoa 5 canh (mai vang / dao hong): canh tron, nhuy toi hon */
        float r = sqrtf(u * u + v * v);
        if (r > 1.0f) return 0;
        float a = atan2f(v, u) + (id == TS_HOA1 ? 0.6283185f : 0.0f);
        float R = 0.50f + 0.50f * fabsf(cosf(a * 2.5f));
        if (r > R) return 0;
        if (r < 0.26f) {
            *L = 118;                       /* nhuy */
            return 1;
        }
        float sh = 214.0f - r * 30.0f - v * 18.0f;
        if (r > R - 0.12f) sh -= 40.0f;    /* vien canh */
        *L = sh < 90 ? 90 : sh > 255 ? 255 : (int)sh;
        return 1;
    }
    case TS_CHIM0:
    case TS_CHIM1: {                /* ban 37: chim hai au nhin xa: than nho + 2 canh cong hinh chu M, dau canh toi */
        float ax = fabsf(u);
        if (u * u / 0.02f + (v - 0.05f) * (v - 0.05f) / 0.012f <= 1.0f) {
            *L = 236;
            return 1;
        }
        if (ax > 0.98f) return 0;
        float yc = id == TS_CHIM0 ? -0.42f * sinf(ax * 3.14159f) + 0.05f : 0.30f * ax * ax - 0.08f * sinf(ax * 3.14159f);
        float day = 0.11f * (1.0f - ax * 0.7f);
        if (fabsf(v - yc) > day) return 0;
        *L = ax > 0.78f ? 70 : 240;
        return 1;
    }
    case TS_CA: {                   /* ban 37: ca nho nhin ngang: than bau duc + duoi tam giac + mat, quay sang phai */
        float bx = (u - 0.12f) / 0.62f, by = v / 0.40f;
        float d = bx * bx + by * by;
        if (d <= 1.0f) {
            if ((u - 0.48f) * (u - 0.48f) + (v + 0.08f) * (v + 0.08f) < 0.006f) { *L = 30; return 1; }
            float sh = 214.0f - v * 60.0f;
            if (fabsf(u - 0.05f) < 0.05f && d < 0.8f) sh -= 50.0f;         /* soc */
            if (d > 0.82f) sh -= 50.0f;
            *L = sh < 60 ? 60 : sh > 255 ? 255 : (int)sh;
            return 1;
        }
        if (u < -0.42f && u > -0.95f && fabsf(v) < (-0.42f - u) * 0.95f) { *L = 150; return 1; }
        return 0;
    }
    case TS_DIEU: {                 /* ban 37: dieu thoi: 4 o mau sang / toi xen ke, nan cheo, vien toi */
        float d = fabsf(u) / 0.72f + fabsf(v + 0.1f) / (v < -0.1f ? 0.62f : 0.95f);
        if (d > 1.0f) return 0;
        if (d > 0.88f) { *L = 70; return 1; }
        if (fabsf(u) < 0.035f || fabsf(v + 0.1f) < 0.035f) { *L = 250; return 1; }
        *L = ((u < 0) == (v < -0.1f)) ? 214 : 160;
        return 1;
    }
    case TS_FLAKE: {                /* bong tuyet 6 canh */
        float r = sqrtf(u * u + v * v);
        if (r > 1.0f) return 0;
        float a = atan2f(v, u);
        float sp = fabsf(sinf(a * 3.0f));                   /* 6 canh */
        float wdt = 0.16f + 0.10f * (1.0f - r);
        int in = r < 0.22f || sp < wdt || (r > 0.45f && r < 0.62f && sp < 0.42f);
        if (!in) return 0;
        *L = 255;
        return 1;
    }
    case TS_HEART: {
        float x = u * 1.25f, y = -v * 1.25f + 0.22f;
        float q = x * x + y * y - 1.0f;
        float f = q * q * q - x * x * y * y * y;
        if (f > 0) return 0;
        float hl = (u + 0.38f) * (u + 0.38f) * 5.0f + (v + 0.40f) * (v + 0.40f) * 9.0f;       /* dom sang trai-tren */
        float sh = 180.0f + (-v) * 26.0f - u * 14.0f;
        if (hl < 1.0f) sh += (1.0f - hl) * 70.0f;
        if (f > -0.06f) sh -= 46.0f;                        /* vien toi */
        *L = sh < 60 ? 60 : sh > 255 ? 255 : (int)sh;
        return 1;
    }
    case TS_STAR: {                 /* sao 4 canh lap lanh */
        float f = sqrtf(fabsf(u)) + sqrtf(fabsf(v));
        if (f > 1.0f) return 0;
        *L = 255;
        return 1;
    }
    case TS_BALLOON: {
        float x = u / 0.74f, y = (v + 0.14f) / 0.84f;
        float r = x * x + y * y;
        if (r <= 1.0f) {
            float hl = (u + 0.26f) * (u + 0.26f) * 9.0f + (v + 0.50f) * (v + 0.50f) * 6.0f;
            float sh = 176.0f - u * 22.0f - v * 24.0f;
            if (hl < 1.0f) sh += (1.0f - hl) * 76.0f;
            if (r > 0.86f) sh -= 40.0f;
            *L = sh < 50 ? 50 : sh > 255 ? 255 : (int)sh;
            return 1;
        }
        if (v > 0.68f && v < 0.84f && fabsf(u) < (v - 0.66f) * 0.9f) {        /* nut buoc */
            *L = 130;
            return 1;
        }
        return 0;
    }
    case TS_GHOST: {
        float top = sqrtf(u * u / 0.5184f + (v + 0.28f) * (v + 0.28f) / 0.5184f);     /* dau tron ban kinh 0,72 */
        int in = 0;
        if (v <= -0.28f) in = top <= 1.0f;
        else if (fabsf(u) <= 0.72f) {
            float day = 0.80f + 0.12f * sinf(u * 13.0f);                               /* vien duoi luon song */
            in = v <= day;
        }
        if (!in) return 0;
        /* mat + mieng */
        float e1 = (u + 0.26f) * (u + 0.26f) / 0.016f + (v + 0.30f) * (v + 0.30f) / 0.03f;
        float e2 = (u - 0.26f) * (u - 0.26f) / 0.016f + (v + 0.30f) * (v + 0.30f) / 0.03f;
        float m = u * u / 0.02f + (v - 0.06f) * (v - 0.06f) / 0.03f;
        if (e1 < 1.0f || e2 < 1.0f || m < 1.0f) {
            *L = 20;
            return 1;
        }
        float sh = 200.0f - u * 30.0f - v * 18.0f;
        *L = sh < 120 ? 120 : sh > 255 ? 255 : (int)sh;
        return 1;
    }
    case TS_BAT0:
    case TS_BAT1:
    case TS_BAT2: {
        float lift = id == TS_BAT0 ? -0.34f : id == TS_BAT1 ? 0.0f : 0.30f;            /* canh gio len / ngang / cup xuong */
        float ax = fabsf(u);
        /* than + tai */
        if (u * u / 0.026f + v * v / 0.085f <= 1.0f) {
            *L = 150;
            return 1;
        }
        if (ax < 0.15f && v < -0.20f && v > -0.50f && ax > 0.03f && (v + 0.50f) > (ax - 0.03f) * 1.6f) {
            *L = 150;
            return 1;
        }
        if (ax < 0.12f || ax > 1.0f) return 0;
        float t = (ax - 0.12f) / 0.88f;                     /* 0 sat than .. 1 dau canh */
        float tren = -0.10f + lift * t - 0.34f * sinf(t * 3.14159f);                   /* mep tren cong */
        float duoi = 0.10f + lift * t + 0.20f * (1.0f - t) + 0.10f * fabsf(sinf(t * 9.42f));   /* mep duoi rang cua */
        if (v < tren || v > duoi) return 0;
        *L = 170 - (int)(t * 40);
        return 1;
    }
    default: {                      /* phao giay: hinh chu nhat xoay (8 goc) */
        float a = (float)(id - TS_CONF0) * 0.3927f;
        float c = cosf(a), s = sinf(a);
        float x = u * c + v * s, y = -u * s + v * c;
        if (fabsf(x) > 0.86f || fabsf(y) > 0.40f) return 0;
        *L = 150 + (int)((y + 0.4f) * 90.0f);
        return 1;
    }
    }
}

static void th_build(int k) {
    static const int co[TS_N] = {7, 12, 6, 15, 16, 14, 14, 14, 5, 5, 5, 5, 5, 5, 5, 5,
                                 10, 10, 10, 5, 5, 5, 5, 7, 7, 11, 11, 12, 9};      /* canh (diem logic) */
    for (int i = 0; i < TS_N; i++) {
        free(th_st[i].la);
        int n = co[i] * k;
        th_st[i].w = th_st[i].h = n;
        th_st[i].la = (uint8_t *)calloc((size_t)n * n, 2);
        if (!th_st[i].la) continue;
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                int cnt = 0, sum = 0;
                for (int sy = 0; sy < 3; sy++)
                    for (int sx = 0; sx < 3; sx++) {
                        float u = ((x + (sx + 0.5f) / 3.0f) / n) * 2.0f - 1.0f, v = ((y + (sy + 0.5f) / 3.0f) / n) * 2.0f - 1.0f;
                        int L = 0;
                        if (th_shape(i, u, v, &L)) {
                            cnt++;
                            sum += L;
                        }
                    }
                if (cnt) {
                    th_st[i].la[((size_t)y * n + x) * 2] = (uint8_t)(sum / cnt);
                    th_st[i].la[((size_t)y * n + x) * 2 + 1] = (uint8_t)(cnt * 255 / 9);
                }
            }
    }
    th_k = k;
}

/* dong con dau tam (cx, cy), mau (r, g, b), do duc 0..256, lat ngang neu flip */
static void th_blit(uint32_t *fb, int W, int H, int x0, int y0, int x1, int y1, const th_stamp *s, int cx, int cy, int r, int g,
                    int b, int alpha, int flip) {
    if (!s->la || alpha <= 0) return;
    int ox = cx - s->w / 2, oy = cy - s->h / 2;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > W) x1 = W;
    if (y1 > H) y1 = H;
    int ya = oy < y0 ? y0 : oy, yb = oy + s->h > y1 ? y1 : oy + s->h;
    int xa = ox < x0 ? x0 : ox, xb = ox + s->w > x1 ? x1 : ox + s->w;
    for (int y = ya; y < yb; y++) {
        const uint8_t *m = s->la + (size_t)(y - oy) * s->w * 2;
        uint32_t *d = fb + (size_t)y * W;
        for (int x = xa; x < xb; x++) {
            int sx = flip ? s->w - 1 - (x - ox) : x - ox;
            int A = m[sx * 2 + 1];
            if (!A) continue;
            int L = m[sx * 2];
            int R, G, B;
            if (L <= 180) {
                R = r * L / 180;
                G = g * L / 180;
                B = b * L / 180;
            } else {
                int t = (L - 180) * 256 / 75;
                R = r + (255 - r) * t / 256;
                G = g + (255 - g) * t / 256;
                B = b + (255 - b) * t / 256;
            }
            A = A * alpha >> 8;
            uint32_t v = d[x];
            int dr = (v >> 16) & 255, dg = (v >> 8) & 255, db = v & 255;
            dr += (R - dr) * A / 255;
            dg += (G - dg) * A / 255;
            db += (B - db) * A / 255;
            d[x] = 0xFF000000u | ((uint32_t)dr << 16) | ((uint32_t)dg << 8) | (uint32_t)db;
        }
    }
}

static inline unsigned th_hash(unsigned i) {
    i = i * 2654435761u;
    i ^= i >> 15;
    i *= 2246822519u;
    i ^= i >> 13;
    return i;
}

/* ve hat cua chu de len khung (sau hau ky canh). dem: 0 ngay, 1 dem, 2 trong nha (khong ve) */
/* Su song cua canh ngoai troi ban ngay (khi khong bat chu de): buom bay luon + canh hoa / la roi cheo theo gio. Vi tri tinh
 * theo THE GIOI (tx = do doi ngang cua the gioi tren man hinh, diem logic): cuon ban do thi buom / la o lai cho cu, khong
 * dinh theo man hinh. Khong can trang thai: moi con la 1 ham cua thoi gian. */
static void th_life(uint32_t *fb, int W, int H, int x0, int y0, int x1, int y1, int k, int tx) {
    if (th_k != k) th_build(k);
    int rw = x1 - x0, rh = y1 - y0;
    float lw = (float)rw / k, lh = (float)rh / k;
    double t = (double)(fx_ms() % 36000000) / 1000.0;
    float P = lw + 120.0f;                                  /* chu ky lap theo chieu ngang (rong hon man hinh) */
    static const int mb[5][3] = {{255, 214, 60}, {250, 250, 255}, {255, 150, 50}, {120, 190, 255}, {255, 150, 200}};
    for (int i = 0; i < 7; i++) {
        unsigned h = th_hash((unsigned)i + 4201);
        float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
        float w1 = 0.31f * (0.7f + fz), w2 = 0.47f * (0.7f + fx);
        float x = fx * P + 30.0f * sinf((float)t * w1 + fx * 11.0f) + 9.0f * sinf((float)t * 1.9f + fy * 5.0f);
        float y = lh * (0.36f + 0.40f * fy) + 12.0f * sinf((float)t * w2 + fy * 7.0f) + 4.0f * sinf((float)t * 2.7f + fx * 3.0f);
        x = fmodf(x + (float)tx, P);
        if (x < 0) x += P;
        x -= 60.0f;
        int kh = (int)(t * 13.0 + i * 3) & 3;               /* vo canh: mo - vua - khep - vua */
        const int *c = mb[h % 5];
        th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_BUOM0 + (kh == 3 ? 1 : kh)], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1],
                c[2], 255, 0);
    }
    static const int ml[4][3] = {{255, 196, 214}, {255, 236, 242}, {168, 214, 96}, {244, 214, 96}};
    for (int i = 0; i < 12; i++) {
        unsigned h = th_hash((unsigned)i + 5303);
        float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
        float sp = 9.0f + fz * 8.0f, mh = lh + 30.0f;
        float y = fmodf(fy * mh + (float)t * sp, mh) - 15.0f;
        float x = fx * P + (float)fmod(t * (5.0 + fz * 5.0), (double)P) + sinf((float)t * (0.9f + fz) + fy * 20.0f) * 7.0f;
        x = fmodf(x + (float)tx, P);
        if (x < 0) x += P;
        x -= 60.0f;
        int quay = (int)((float)t * (2.2f + fz * 2.0f) + fx * 8.0f) & 3;
        const int *c = ml[h % 4];
        th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_LA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 228, 0);
    }
}

/* dai duong (ban 37): phu nuoc bien len ca vung the gioi + tia nang xien (bang 1 chieu theo duong cheo, tinh 1 lan / diem
 * logic). Vong trong lien tuc, 1 mang do dam: out = v*(256-a) + mau nuoc*a0 + mau sang*(a-a0) -> trinh dich vector hoa duoc
 * (NEON tren may Android / iOS: ~1-2 ms o 2160x1000). Khong dung sinf tung diem (lan 1 ve 30 ms -> may tu ha do net). */
static void th_nuoc(uint32_t *fb, int W, int x0, int y0, int x1, int y1, int k, double t, int tia) {
    enum { LMAX = 110, LA = 50, A0 = 50, AD = 24 };
    static uint8_t ray[4608];
    static uint32_t A[8192];
    int rw = x1 - x0, rh = y1 - y0;
    if (k < 1 || rw <= 0 || rh <= 0) return;
    int nlw = rw / k, nlh = rh / k;
    if (nlh <= 0) nlh = 1;
    if (rw > 8192 || nlw + nlh / 2 + 4 > 4608) tia = 0;
    float tt = (float)t;
    if (tia)
        for (int i = 0; i < nlw + nlh / 2 + 4; i++) {
            float u = (float)i;
            float r = sinf(u * 0.021f + tt * 0.31f) * 0.55f + sinf(u * 0.047f - tt * 0.47f) * 0.3f + sinf(u * 0.09f + tt * 0.9f) * 0.15f;
            r = r > 0.25f ? (r - 0.25f) / 0.75f : 0.0f;
            ray[i] = (uint8_t)(r * 255.0f);
        }
    const uint32_t LRB = 190u << 16 | 255u, LG8 = 248u << 8;                     /* mau tia nang (190, 248, 255) */
    for (int ly = 0; ly * k < rh; ly++) {
        float fy = (float)ly / (float)nlh;
        if (fy > 1.0f) fy = 1.0f;
        int rf = tia && fy < 0.85f ? (int)(256.0f * (0.85f - fy) / 0.85f) : 0;   /* tia nang nhat dan xuong duoi */
        uint32_t a0 = (uint32_t)(A0 + (int)(fy * AD));
        uint32_t wrb = (10u << 16 | 170u) * a0, wg = (96u << 8) * a0;            /* mau nuoc (10, 96, 170) */
        int yo = ly / 2, co = 0;
        if (rf > 8)
            for (int x = 0; x * k < rw; x++) {
                int L = ray[x + yo] * rf >> 8;
                if (L > LMAX) L = LMAX;
                co |= L;
                uint32_t av = a0 + (uint32_t)(L * LA / 100);
                int e = (x + 1) * k > rw ? rw : (x + 1) * k;
                for (int i = x * k; i < e; i++) A[i] = av;
            }
        for (int j = 0; j < k && ly * k + j < rh; j++) {
            uint32_t *d = fb + (size_t)(y0 + ly * k + j) * W + x0;
            if (co) {
                for (int x = 0; x < rw; x++) {
                    uint32_t v = d[x], a = A[x], ia = 256 - a, b = a - a0;
                    d[x] = 0xFF000000u | ((((v & 0xFF00FFu) * ia + wrb + LRB * b) >> 8) & 0xFF00FFu) | ((((v & 0x00FF00u) * ia + wg + LG8 * b) >> 8) & 0x00FF00u);
                }
            } else {
                uint32_t ia = 256 - a0;
                for (int x = 0; x < rw; x++) {
                    uint32_t v = d[x];
                    d[x] = 0xFF000000u | ((((v & 0xFF00FFu) * ia + wrb) >> 8) & 0xFF00FFu) | ((((v & 0x00FF00u) * ia + wg) >> 8) & 0x00FF00u);
                }
            }
        }
    }
}

static void th_draw(uint32_t *fb, int W, int H, int x0, int y0, int x1, int y1, int k, int dem) {
    int th = gfx_theme;
    if (th <= 0 || dem == 2) return;
    if (th_k != k) th_build(k);
    int rw = x1 - x0, rh = y1 - y0;
    float lw = (float)rw / k, lh = (float)rh / k;           /* kich thuoc logic cua vung */
    double t = (double)(fx_ms() % 36000000) / 1000.0;
    if (th == 1) {
        /* --- tuyet: xa (nho, cham), giua, gan (bong tuyet to) */
        for (int i = 0; i < 150; i++) {
            unsigned h = th_hash((unsigned)i + 17);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            int lop = i < 80 ? 0 : i < 132 ? 1 : 2;
            float sp = lop == 0 ? 11.0f + fz * 7.0f : lop == 1 ? 20.0f + fz * 12.0f : 34.0f + fz * 16.0f;
            float mh = lh + 30.0f, mw = lw + 30.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 15.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.5f + fz) + fx * 30.0f) * (6.0f + lop * 5.0f) + (float)t * (3.0f + lop * 3.0f), mw) - 15.0f;
            int cx = x0 + (int)(x * k), cy = y0 + (int)(y * k);
            if (lop == 2) {
                th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_FLAKE], cx, cy, 255, 255, 255, 215, 0);
            } else {
                int rad = (int)((lop == 0 ? 0.8f + fz * 0.5f : 1.3f + fz * 0.8f) * k);
                fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, rad < 2 ? 2 : rad, lop == 0 ? 150 : 215, 255, 255, 255);
            }
        }
    } else if (th == 2) {
        /* --- trai tim bay len + sao lap lanh */
        static const int mau[4][3] = {{255, 70, 120}, {255, 120, 170}, {236, 40, 80}, {255, 170, 200}};
        for (int i = 0; i < 30; i++) {
            unsigned h = th_hash((unsigned)i + 91);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 9.0f + fz * 13.0f, mh = lh + 40.0f;
            float y = lh + 20.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (0.6f + fz * 0.8f) + fy * 20.0f) * (7.0f + fz * 9.0f);
            float life = 1.0f - (lh + 20.0f - y) / mh;                          /* 1 moi sinh .. 0 len toi dinh */
            int a = (int)(256 * (life < 0.2f ? life / 0.2f : life > 0.85f ? (1.0f - life) / 0.15f : 1.0f) * (0.55f + fz * 0.4f));
            const int *c = mau[h % 4];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_HEART], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], a, 0);
        }
        for (int i = 0; i < 22; i++) {
            unsigned h = th_hash((unsigned)i + 333);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float tw = sinf((float)t * (1.5f + fz * 2.5f) + fx * 40.0f);
            if (tw <= 0.2f) continue;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], x0 + (int)(fx * lw * k), y0 + (int)(fy * lh * 0.8f * k), 255, 235, 245,
                    (int)(230 * tw), 0);
        }
    } else if (th == 3) {
        /* --- phao giay roi (xoay) + bong bay */
        static const int mau[7][3] = {{255, 80, 80}, {255, 190, 40}, {70, 200, 110}, {70, 150, 255}, {190, 110, 255}, {255, 120, 200}, {60, 215, 220}};
        for (int i = 0; i < 70; i++) {
            unsigned h = th_hash((unsigned)i + 505);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 22.0f + fz * 26.0f, mh = lh + 24.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fx * lw + sinf((float)t * (1.2f + fz * 1.6f) + fy * 25.0f) * (8.0f + fz * 10.0f);
            int quay = (int)((float)t * (5.0f + fz * 7.0f) + fx * 16.0f) & 7;
            const int *c = mau[h % 7];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_CONF0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 240, 0);
        }
        for (int i = 0; i < 9; i++) {
            unsigned h = th_hash((unsigned)i + 777);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 10.0f + fz * 8.0f, mh = lh + 70.0f;
            float y = lh + 35.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (0.5f + fz * 0.5f) + fy * 15.0f) * 9.0f;
            const int *c = mau[(h >> 3) % 7];
            int cx = x0 + (int)(x * k), cy = y0 + (int)(y * k);
            /* day bong */
            for (int j = 0; j < 14 * k; j++) {
                int px = cx + (int)(sinf(j * 0.35f / k + (float)t * 2.0f + fx * 9.0f) * 1.2f * k), py = cy + 12 * k + j;
                if (px >= x0 && px < x1 && py >= y0 && py < y1) fb[(size_t)py * W + px] = fx_add(fb[(size_t)py * W + px], 60, 60, 60);
            }
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_BALLOON], cx, cy, c[0], c[1], c[2], 238, 0);
        }
    } else if (th == 4) {
        /* --- suong tim sat day (do day theo cot tinh 1 lan / khung, moi o 4 diem ngang), hon ma lo lung, doi bay */
        {
            static uint8_t *cot;
            static int cot_n;
            int nc = rw / 4 + 1;
            if (cot_n < nc) {
                free(cot);
                cot = (uint8_t *)malloc((size_t)nc);
                cot_n = cot ? nc : 0;
            }
            if (cot) {
                for (int i = 0; i < nc; i++) {
                    float x = (float)(i * 4);
                    float n = sinf(x * 0.048f / k + (float)t * 0.35f) * 0.5f + sinf(x * 0.124f / k - (float)t * 0.22f) * 0.5f;
                    cot[i] = (uint8_t)(34.0f + n * 22.0f);
                }
                int ytop = y1 - rh / 4;
                for (int y = ytop < y0 ? y0 : ytop; y < y1; y++) {
                    int q = (y - ytop) * 256 / (rh / 4);
                    q = q * q >> 8;
                    uint32_t *d = fb + (size_t)y * W + x0;
                    for (int x = 0; x < rw; x++) {
                        uint32_t a = (uint32_t)(cot[x >> 2] * q) >> 8;
                        if (!a) continue;
                        uint32_t v = d[x], ia = 256 - a;
                        uint32_t rb = (((v & 0xFF00FFu) * ia + 0x00A800C8u * a) >> 8) & 0xFF00FFu;
                        uint32_t gg = (((v & 0x00FF00u) * ia + 0x00009600u * a) >> 8) & 0x00FF00u;
                        d[x] = 0xFF000000u | rb | gg;
                    }
                }
            }
        }
        for (int i = 0; i < 4; i++) {
            unsigned h = th_hash((unsigned)i + 1201);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float chu = 26.0f + fz * 14.0f;                                     /* chu ky hien / an (giay) */
            float ph = fmodf((float)t + fx * chu, chu) / chu;
            float al = ph < 0.15f ? ph / 0.15f : ph > 0.7f ? (ph < 0.85f ? (0.85f - ph) / 0.15f : 0) : 1.0f;
            if (al <= 0) continue;
            float x = fmodf(fx * lw + (float)t * (5.0f + fz * 4.0f), lw + 40.0f) - 20.0f;
            float y = lh * (0.25f + fy * 0.45f) + sinf((float)t * (0.8f + fz) + fx * 9.0f) * 7.0f;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_GHOST], x0 + (int)(x * k), y0 + (int)(y * k), 236, 240, 255, (int)(150 * al), 0);
        }
        for (int i = 0; i < 9; i++) {
            unsigned h = th_hash((unsigned)i + 1777);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            int trai = h & 1;                                                   /* huong bay */
            float sp = 34.0f + fz * 30.0f, mw = lw + 60.0f;
            float x = fmodf(fx * mw + (float)t * sp, mw) - 30.0f;
            if (trai) x = lw - x;
            float y = lh * (0.08f + fy * 0.42f) + sinf((float)t * (2.0f + fz * 2.0f) + fx * 12.0f) * 9.0f;
            int pose = (int)((float)t * (9.0f + fz * 4.0f) + fx * 7.0f) % 4;
            pose = pose == 3 ? 1 : pose;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_BAT0 + pose], x0 + (int)(x * k), y0 + (int)(y * k), 44, 26, 62, 235, 0);
        }
    } else if (th == 5) {
        /* --- CONG VIEN HOA (ban 37): buom nhieu mau bay luon (them vao canh song), canh hoa nhieu mau troi nhe theo gio */
        static const int mb[6][3] = {{255, 140, 60}, {255, 214, 60}, {120, 180, 255}, {255, 120, 190}, {190, 130, 255}, {255, 255, 255}};
        for (int i = 0; i < 8; i++) {
            unsigned h = th_hash((unsigned)i + 5011);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float mw = lw + 60.0f;
            float x = fmodf(fx * mw + 34.0f * sinf((float)t * (0.23f + fz * 0.2f) + fy * 9.0f) + (float)t * (3.0f + fz * 4.0f) + 2.0f * mw, mw) - 30.0f;
            float y = lh * (0.25f + fy * 0.6f) + 12.0f * sinf((float)t * (0.5f + fz * 0.4f) + fx * 13.0f) + 3.0f * sinf((float)t * 2.6f + fx * 7.0f);
            int kh = (int)(t * (11.0 + fz * 5.0) + i * 3) & 3;
            const int *c = mb[h % 6];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_BUOM0 + (kh == 3 ? 1 : kh)], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 250, 0);
        }
        static const int pm[5][3] = {{255, 170, 200}, {255, 250, 250}, {255, 220, 90}, {214, 170, 255}, {255, 130, 140}};
        for (int i = 0; i < 26; i++) {
            unsigned h = th_hash((unsigned)i + 5101);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 7.0f + fz * 9.0f, mh = lh + 24.0f, mw = lw + 40.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.7f + fz * 0.9f) + fy * 25.0f) * (9.0f + fz * 9.0f) + (float)t * (5.0f + fz * 5.0f), mw) - 20.0f;
            int quay = (int)((float)t * (2.0f + fz * 3.0f) + fx * 16.0f) & 3;
            const int *c = pm[h % 5];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_LA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 232, 0);
        }
    } else if (th == 7) {
        /* --- TET (ban 37): canh mai vang / dao hong roi xoay, hoa 5 canh nguyen bong roi cham, manh xac phao do lac, sao vang lap lanh */
        static const int mau[4][3] = {{255, 206, 40}, {255, 150, 190}, {255, 226, 90}, {250, 120, 170}};
        for (int i = 0; i < 46; i++) {
            unsigned h = th_hash((unsigned)i + 7307);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 9.0f + fz * 12.0f, mh = lh + 24.0f, mw = lw + 30.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.6f + fz * 0.9f) + fy * 25.0f) * (10.0f + fz * 10.0f) + (float)t * (2.0f + fz * 3.0f), mw) - 15.0f;
            int quay = (int)((float)t * (2.0f + fz * 3.0f) + fx * 16.0f) & 3;
            const int *c = mau[h % 4];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_LA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 236, 0);
        }
        for (int i = 0; i < 14; i++) {
            unsigned h = th_hash((unsigned)i + 7411);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 7.0f + fz * 8.0f, mh = lh + 24.0f, mw = lw + 30.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.5f + fz * 0.6f) + fy * 19.0f) * (12.0f + fz * 8.0f) + (float)t * 2.5f, mw) - 15.0f;
            int quay = (int)((float)t * (1.2f + fz * 1.5f) + fx * 8.0f) & 1;
            const int *c = mau[(h >> 4) % 2];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_HOA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 245, 0);
        }
        for (int i = 0; i < 12; i++) {
            unsigned h = th_hash((unsigned)i + 7517);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 16.0f + fz * 14.0f, mh = lh + 24.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fx * lw + sinf((float)t * (1.4f + fz * 1.6f) + fy * 25.0f) * (6.0f + fz * 6.0f);
            int quay = (int)((float)t * (6.0f + fz * 6.0f) + fx * 16.0f) & 7;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_CONF0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), 222, 30, 36, 240, 0);
        }
        for (int i = 0; i < 16; i++) {
            unsigned h = th_hash((unsigned)i + 7621);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float tw = sinf((float)t * (1.6f + fz * 2.2f) + fx * 40.0f);
            if (tw <= 0.25f) continue;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], x0 + (int)(fx * lw * k), y0 + (int)(fy * lh * 0.7f * k), 255, 226, 120, (int)(220 * tw), 0);
        }
    } else if (th == 8) {
        /* --- NAM MOI 2027 (ban 37): troi chieu tim than o tren (ban ngay) cho phao hoa noi, PHAO HOA no tung chum (len -> no tron ->
         * roi xuong, tat dan), phao giay kim tuyen roi, sao lap lanh */
        if (dem == 0) {
            int cao = rh * 34 / 100, mem = cao * 45 / 100, yday = y0 + cao;
            for (int y = y0; y < yday; y++) {
                int du = yday - y, q = du >= mem ? 256 : du * 256 / mem;
                uint32_t a = (uint32_t)(140 * q) >> 8;
                if (!a) continue;
                uint32_t ia = 256 - a, *d = fb + (size_t)y * W + x0;
                for (int x = 0; x < rw; x++) {
                    uint32_t v = d[x];
                    uint32_t rb = (((v & 0xFF00FFu) * ia + 0x00260058u * a) >> 8) & 0xFF00FFu;
                    uint32_t gg = (((v & 0x00FF00u) * ia + 0x00001A00u * a) >> 8) & 0x00FF00u;
                    d[x] = 0xFF000000u | rb | gg;
                }
            }
        }
        static const int pm[7][3] = {{255, 90, 110}, {255, 206, 70}, {90, 170, 255}, {120, 255, 160}, {200, 120, 255}, {255, 150, 60}, {255, 255, 255}};
        for (int i = 0; i < 6; i++) {
            unsigned h0 = th_hash((unsigned)i + 8011);
            float per = 2.6f + (float)(h0 & 255) / 255.0f * 1.4f;
            float tt = (float)t + (float)((h0 >> 8) & 1023) / 1023.0f * per;
            unsigned lan = (unsigned)(tt / per);
            float ph = (tt - (float)lan * per) / per;                         /* 0..1 trong 1 lan phao */
            unsigned h = th_hash(lan * 131u + (unsigned)i * 7919u + 17u);
            float bx = 0.08f + (float)(h & 1023) / 1023.0f * 0.84f, by = 0.10f + (float)((h >> 10) & 1023) / 1023.0f * 0.24f;
            const int *c = pm[(h >> 20) % 7], *c2 = pm[(h >> 23) % 7];
            float X = bx * lw, Y = by * lh;
            if (ph < 0.22f) {                                                 /* phong len: dom sang + duoi */
                float u = ph / 0.22f, yy = lh * 0.62f + (Y - lh * 0.62f) * (1.0f - (1.0f - u) * (1.0f - u));
                for (int j = 0; j < 5; j++) {
                    int cx = x0 + (int)(X * k), cy = y0 + (int)((yy + j * 2.2f) * k);
                    fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, (int)(k * (1.1f - j * 0.15f)) + 1, 230 - j * 40, 255, 230, 170);
                }
                continue;
            }
            float u = (ph - 0.22f) / 0.78f;                                   /* 0 vua no .. 1 tat */
            float R = (20.0f + (float)((h >> 4) & 15) * 1.2f) * (1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u));
            float sa = u * u * 10.0f;                                          /* rot xuong */
            int amp = (int)(255 * (u < 0.65f ? 1.0f : (1.0f - u) / 0.35f));
            int n = 34 + (int)((h >> 8) % 12);
            for (int j = 0; j < n / 2; j++) {                                  /* vong trong mau thu 2 */
                float a = 6.2831853f * j / (n / 2) + 0.2f;
                int cx = x0 + (int)((X + cosf(a) * R * 0.55f) * k), cy = y0 + (int)((Y + sinf(a) * R * 0.55f + sa * 0.8f) * k);
                fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, (int)(k * 0.8f) + 1, amp * 3 / 4, c2[0], c2[1], c2[2]);
            }
            for (int j = 0; j < n; j++) {
                float a = 6.2831853f * j / n + (float)(h & 63) * 0.1f;
                float ca = cosf(a), sa2 = sinf(a);
                const int *cc = (j & 3) == 0 ? c2 : c;
                for (int q = 0; q < 3; q++) {                                  /* tia + 2 dom duoi */
                    float rr = R * (1.0f - q * 0.11f);
                    int cx = x0 + (int)((X + ca * rr) * k), cy = y0 + (int)((Y + sa2 * rr + sa * (1.0f - q * 0.2f)) * k);
                    int rad = q == 0 ? (int)(k * 0.95f) + 1 : (int)(k * 0.6f) + 1;
                    int am = q == 0 ? amp : amp * (3 - q) / 4;
                    if (q == 0 && ((j + lan) % 5) == 0 && u > 0.4f) fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, rad + 1, am, 255, 255, 255);
                    else fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, rad, am, cc[0], cc[1], cc[2]);
                }
            }
            if (u < 0.18f) fx_dot_mau(fb, W, H, x0, y0, x1, y1, x0 + (int)(X * k), y0 + (int)(Y * k), (int)(6 * k * (1.0f - u / 0.18f)) + 1, 200, 255, 245, 210);
        }
        static const int cf[5][3] = {{255, 206, 70}, {230, 236, 250}, {200, 120, 255}, {90, 170, 255}, {255, 110, 160}};
        for (int i = 0; i < 40; i++) {
            unsigned h = th_hash((unsigned)i + 8513);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 18.0f + fz * 20.0f, mh = lh + 24.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fx * lw + sinf((float)t * (1.2f + fz * 1.6f) + fy * 25.0f) * (8.0f + fz * 8.0f);
            int quay = (int)((float)t * (5.0f + fz * 7.0f) + fx * 16.0f) & 7;
            const int *c = cf[h % 5];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_CONF0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 236, 0);
        }
        for (int i = 0; i < 18; i++) {
            unsigned h = th_hash((unsigned)i + 8627);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float tw = sinf((float)t * (1.8f + fz * 2.4f) + fx * 40.0f);
            if (tw <= 0.3f) continue;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], x0 + (int)(fx * lw * k), y0 + (int)(fy * lh * 0.3f * k), 255, 250, 220, (int)(230 * tw), 0);
        }
    } else if (th == 9) {
        /* --- KEO NGOT (ban 37): hat duong pastel roi xoay, sao lap lanh, bong bay pastel bay len cham */
        static const int pm[6][3] = {{255, 150, 196}, {130, 210, 255}, {255, 226, 110}, {150, 230, 170}, {200, 160, 255}, {255, 255, 255}};
        for (int i = 0; i < 64; i++) {
            unsigned h = th_hash((unsigned)i + 9091);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 16.0f + fz * 18.0f, mh = lh + 24.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fx * lw + sinf((float)t * (1.1f + fz * 1.4f) + fy * 25.0f) * (6.0f + fz * 8.0f);
            int quay = (int)((float)t * (4.0f + fz * 6.0f) + fx * 16.0f) & 7;
            const int *c = pm[h % 6];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_CONF0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 240, 0);
        }
        for (int i = 0; i < 6; i++) {
            unsigned h = th_hash((unsigned)i + 9203);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 9.0f + fz * 7.0f, mh = lh + 70.0f;
            float y = lh + 35.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (0.5f + fz * 0.5f) + fy * 15.0f) * 9.0f;
            const int *c = pm[(h >> 3) % 5];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_BALLOON], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 236, 0);
        }
        for (int i = 0; i < 18; i++) {
            unsigned h = th_hash((unsigned)i + 9311);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float tw = sinf((float)t * (1.6f + fz * 2.2f) + fx * 40.0f);
            if (tw <= 0.3f) continue;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], x0 + (int)(fx * lw * k), y0 + (int)(fy * lh * 0.8f * k), 255, 236, 250, (int)(220 * tw), 0);
        }
    } else if (th == 10) {
        /* --- HOA ANH DAO (ban 37): canh hoa hong roi day theo gio nhe, hoa nguyen bong xoay, vai dom sang mem */
        static const int pm[4][3] = {{255, 182, 204}, {255, 214, 226}, {250, 150, 186}, {255, 236, 242}};
        for (int i = 0; i < 70; i++) {
            unsigned h = th_hash((unsigned)i + 10103);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 8.0f + fz * 11.0f, mh = lh + 24.0f, mw = lw + 40.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.7f + fz * 0.9f) + fy * 25.0f) * (9.0f + fz * 9.0f) + (float)t * (5.0f + fz * 5.0f), mw) - 20.0f;
            int quay = (int)((float)t * (2.0f + fz * 3.0f) + fx * 16.0f) & 3;
            const int *c = pm[h % 4];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_LA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 236, 0);
        }
        for (int i = 0; i < 12; i++) {
            unsigned h = th_hash((unsigned)i + 10211);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 6.0f + fz * 7.0f, mh = lh + 24.0f, mw = lw + 40.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.5f + fz * 0.6f) + fy * 19.0f) * (12.0f + fz * 8.0f) + (float)t * 4.0f, mw) - 20.0f;
            int quay = (int)((float)t * (1.2f + fz * 1.5f) + fx * 8.0f) & 1;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_HOA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), 255, 196, 214, 245, 0);
        }
    } else if (th == 11) {
        /* --- TRUNG THU (ban 37): troi toi xanh tham o tren (ban ngay), TRANG RAM to sang goc phai, den troi bay len lap loe, sao */
        if (dem == 0) {
            int cao = rh * 36 / 100, mem = cao * 45 / 100, yday = y0 + cao;
            for (int y = y0; y < yday; y++) {
                int du = yday - y, q = du >= mem ? 256 : du * 256 / mem;
                uint32_t a = (uint32_t)(160 * q) >> 8;
                if (!a) continue;
                uint32_t ia = 256 - a, *d = fb + (size_t)y * W + x0;
                for (int x = 0; x < rw; x++) {
                    uint32_t v = d[x];
                    uint32_t rb = (((v & 0xFF00FFu) * ia + 0x00100046u * a) >> 8) & 0xFF00FFu;
                    uint32_t gg = (((v & 0x00FF00u) * ia + 0x00001C00u * a) >> 8) & 0x00FF00u;
                    d[x] = 0xFF000000u | rb | gg;
                }
            }
        }
        {   /* trang ram + quang */
            float mx = lw * 0.84f, my = lh * 0.15f, R = 13.0f;
            int cx = x0 + (int)(mx * k), cy = y0 + (int)(my * k), Rk = (int)(R * k);
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, Rk * 3, 70, 255, 236, 170);
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, Rk * 2, 90, 255, 240, 190);
            for (int y = cy - Rk; y <= cy + Rk; y++) {
                if (y < y0 || y >= y1) continue;
                for (int x = cx - Rk; x <= cx + Rk; x++) {
                    if (x < x0 || x >= x1) continue;
                    int dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy;
                    if (d2 > Rk * Rk) continue;
                    int r = 255, g = 244, b = 200;
                    float fx2 = (float)dx / Rk, fy2 = (float)dy / Rk;
                    if ((fx2 + 0.3f) * (fx2 + 0.3f) + (fy2 + 0.2f) * (fy2 + 0.2f) < 0.06f || (fx2 - 0.35f) * (fx2 - 0.35f) + (fy2 - 0.3f) * (fy2 - 0.3f) < 0.035f
                        || (fx2 - 0.1f) * (fx2 - 0.1f) + (fy2 + 0.45f) * (fy2 + 0.45f) < 0.02f) {
                        r = 238; g = 222; b = 170;                                       /* vet trang (cung trang mo) */
                    }
                    int a = d2 > (Rk - k) * (Rk - k) ? 160 : 250;
                    uint32_t *q = fb + (size_t)y * W + x, vv = *q;
                    int R0 = (vv >> 16) & 255, G0 = (vv >> 8) & 255, B0 = vv & 255;
                    *q = 0xFF000000u | ((uint32_t)((r * a + R0 * (256 - a)) >> 8) << 16) | ((uint32_t)((g * a + G0 * (256 - a)) >> 8) << 8) | (uint32_t)((b * a + B0 * (256 - a)) >> 8);
                }
            }
        }
        for (int i = 0; i < 14; i++) {                                           /* den troi bay len */
            unsigned h = th_hash((unsigned)i + 11011);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 6.0f + fz * 6.0f, mh = lh + 40.0f;
            float y = lh + 20.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (0.4f + fz * 0.4f) + fy * 15.0f) * 8.0f;
            float life = 1.0f - (lh + 20.0f - y) / mh;
            int a = (int)(230 * (life < 0.15f ? life / 0.15f : life > 0.8f ? (1.0f - life) / 0.2f : 1.0f));
            float nh = 0.8f + 0.2f * sinf((float)t * 7.0f + fx * 30.0f);
            int cx = x0 + (int)(x * k), cy = y0 + (int)(y * k);
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, (int)(5 * k), (int)(a * 0.45f * nh), 255, 170, 60);
            int rr = (int)((1.6f + fz * 0.8f) * k), hh2 = (int)((2.2f + fz * 1.0f) * k);
            for (int yy = cy - hh2; yy <= cy + hh2; yy++) {
                if (yy < y0 || yy >= y1) continue;
                int ww = rr - (yy < cy ? (cy - yy) * rr / (hh2 * 3) : 0);
                for (int xx = cx - ww; xx <= cx + ww; xx++) {
                    if (xx < x0 || xx >= x1) continue;
                    uint32_t *q = fb + (size_t)yy * W + xx;
                    int sang = 180 + (int)(60 * nh) - (yy - cy) * 20 / (hh2 + 1);
                    *q = fx_add(*q, sang * a >> 8, (sang - 70) * a >> 8, 20 * a >> 8);
                }
            }
        }
        for (int i = 0; i < 18; i++) {
            unsigned h = th_hash((unsigned)i + 11117);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float tw = sinf((float)t * (1.6f + fz * 2.0f) + fx * 40.0f);
            if (tw <= 0.3f) continue;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], x0 + (int)(fx * lw * 0.75f * k), y0 + (int)(fy * lh * 0.3f * k), 255, 250, 220, (int)(220 * tw), 0);
        }
    } else if (th == 12) {
        /* --- MUA HE BIEN (ban 37): hai au bay luot, dom nang lap lanh, bong xa phong troi */
        for (int i = 0; i < 7; i++) {
            unsigned h = th_hash((unsigned)i + 12011);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            int trai = h & 1;
            float sp = 14.0f + fz * 12.0f, mw = lw + 60.0f;
            float x = fmodf(fx * mw + (float)t * sp, mw) - 30.0f;
            if (trai) x = lw - x;
            float y = lh * (0.06f + fy * 0.3f) + sinf((float)t * (0.7f + fz) + fx * 12.0f) * 6.0f;
            int pose = (int)((float)t * (2.4f + fz * 1.5f) + fx * 7.0f) & 1;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_CHIM0 + pose], x0 + (int)(x * k), y0 + (int)(y * k), 250, 250, 255, 240, trai);
        }
        for (int i = 0; i < 24; i++) {
            unsigned h = th_hash((unsigned)i + 12113);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float tw = sinf((float)t * (2.0f + fz * 2.5f) + fx * 40.0f);
            if (tw <= 0.45f) continue;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], x0 + (int)(fx * lw * k), y0 + (int)(fy * lh * k), 255, 250, 210, (int)(200 * tw), 0);
        }
        for (int i = 0; i < 10; i++) {                                           /* bong xa phong */
            unsigned h = th_hash((unsigned)i + 12217);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 7.0f + fz * 6.0f, mh = lh + 30.0f;
            float y = lh + 15.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (0.8f + fz) + fy * 20.0f) * 10.0f;
            int R = (int)((2.0f + fz * 2.2f) * k), cx = x0 + (int)(x * k), cy = y0 + (int)(y * k);
            for (int yy = cy - R; yy <= cy + R; yy++) {
                if (yy < y0 || yy >= y1) continue;
                for (int xx = cx - R; xx <= cx + R; xx++) {
                    if (xx < x0 || xx >= x1) continue;
                    int d2 = (xx - cx) * (xx - cx) + (yy - cy) * (yy - cy);
                    if (d2 > R * R || d2 < (R - k / 2 - 1) * (R - k / 2 - 1)) continue;
                    uint32_t *q = fb + (size_t)yy * W + xx;
                    int hue = (xx - cx) * 60 / (R + 1);
                    *q = fx_add(*q, 70 + hue, 80, 90 - hue);
                }
            }
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx - R / 3, cy - R / 3, R / 3 + 1, 200, 255, 255, 255);
        }
    } else if (th == 13) {
        /* --- MUA THU (ban 37): la phong do / cam / vang roi xoay chao theo gio */
        static const int pm[5][3] = {{226, 70, 36}, {250, 140, 40}, {255, 200, 60}, {196, 50, 40}, {176, 110, 60}};
        for (int i = 0; i < 56; i++) {
            unsigned h = th_hash((unsigned)i + 13013);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 12.0f + fz * 14.0f, mh = lh + 24.0f, mw = lw + 50.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.9f + fz * 1.1f) + fy * 25.0f) * (12.0f + fz * 12.0f) + (float)t * (8.0f + fz * 8.0f), mw) - 25.0f;
            int quay = (int)((float)t * (3.0f + fz * 4.0f) + fx * 16.0f) & 3;
            const int *c = pm[h % 5];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_LA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 245, 0);
        }
    } else if (th == 17) {
        /* --- PHO DEN LONG (ban 86): it la vang cam roi cham, dom sang am lo lung */
        static const int pm[4][3] = {{255, 190, 56}, {250, 140, 40}, {236, 96, 34}, {255, 214, 92}};
        for (int i = 0; i < 20; i++) {
            unsigned h = th_hash((unsigned)i + 17017);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 9.0f + fz * 9.0f, mh = lh + 24.0f, mw = lw + 50.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.8f + fz * 0.9f) + fy * 25.0f) * (11.0f + fz * 10.0f) + (float)t * (5.0f + fz * 6.0f), mw) - 25.0f;
            int quay = (int)((float)t * (2.2f + fz * 3.0f) + fx * 16.0f) & 3;
            const int *c = pm[h % 4];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_LA0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 240, 0);
        }
        for (int i = 0; i < 16; i++) {
            unsigned h = th_hash((unsigned)i + 17117);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float x = fx * lw + sinf((float)t * (0.25f + fz * 0.3f) + fy * 20.0f) * 14.0f, y = (0.30f + fy * 0.62f) * lh + sinf((float)t * (0.4f + fz * 0.4f) + fx * 17.0f) * 7.0f;
            float s = 0.5f + 0.5f * sinf((float)t * (1.2f + fz) + fx * 31.0f);
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, x0 + (int)(x * k), y0 + (int)(y * k), (int)(k * (1.0f + fz * 0.8f)) + 1, (int)(40 + 130 * s), 255, 214, 130);
        }
    } else if (th == 14) {
        /* --- THIEU NHI (ban 37): dieu bay luon gio tren cao (duoi dieu luon song), bong bay mau bay len, phao giay it */
        static const int pm[6][3] = {{255, 90, 110}, {90, 170, 255}, {255, 206, 60}, {120, 210, 120}, {190, 120, 255}, {255, 150, 60}};
        for (int i = 0; i < 6; i++) {
            unsigned h = th_hash((unsigned)i + 14011);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float X = 0.08f + fx * 0.84f, Y = 0.08f + fy * 0.22f;
            float x = X * lw + sinf((float)t * (0.35f + fz * 0.3f) + fx * 9.0f) * 10.0f, y = Y * lh + sinf((float)t * (0.6f + fz * 0.4f) + fy * 7.0f) * 5.0f;
            const int *c = pm[h % 6];
            for (int j = 1; j <= 9; j++) {                                    /* duoi dieu */
                float tx = x - j * 2.2f, ty = y + 6.0f + j * 1.8f + sinf((float)t * 3.0f + j * 0.8f + fx * 10.0f) * 2.0f;
                const int *cc = pm[(h + j) % 6];
                fx_dot_mau(fb, W, H, x0, y0, x1, y1, x0 + (int)(tx * k), y0 + (int)(ty * k), (int)(k * 0.9f) + 1, 210, cc[0], cc[1], cc[2]);
            }
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_DIEU], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 250, 0);
        }
        for (int i = 0; i < 8; i++) {
            unsigned h = th_hash((unsigned)i + 14117);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 10.0f + fz * 8.0f, mh = lh + 70.0f;
            float y = lh + 35.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (0.5f + fz * 0.5f) + fy * 15.0f) * 9.0f;
            const int *c = pm[(h >> 3) % 6];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_BALLOON], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 238, 0);
        }
        for (int i = 0; i < 24; i++) {
            unsigned h = th_hash((unsigned)i + 14221);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 20.0f + fz * 20.0f, mh = lh + 24.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 12.0f;
            float x = fx * lw + sinf((float)t * (1.2f + fz * 1.6f) + fy * 25.0f) * (8.0f + fz * 8.0f);
            int quay = (int)((float)t * (5.0f + fz * 7.0f) + fx * 16.0f) & 7;
            const int *c = pm[h % 6];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_CONF0 + quay], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 236, 0);
        }
    } else if (th == 15) {
        /* --- DAI DUONG (ban 37): nuoc bien phu xanh (dam dan xuong duoi), tia nang xien tu mat nuoc (ban ngay), vet nang lung
         * linh tren mat dat, ca boi, bong khi noi len */
        th_nuoc(fb, W, x0, y0, x1, y1, k, t, dem == 0);
        if (dem == 0 && gfx_fx_bui > 0)
            for (int i = 0; i < 16; i++) {                                    /* vet nang lung linh tren nen (nua duoi) */
                unsigned h = th_hash((unsigned)i + 15203);
                float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
                float x = fmodf(fx * (lw + 40.0f) + (float)t * (2.0f + fz * 3.0f), lw + 40.0f) - 20.0f;
                float y = lh * (0.45f + fy * 0.5f) + sinf((float)t * (0.4f + fz * 0.5f) + fx * 9.0f) * 6.0f;
                float nh = 0.55f + 0.45f * sinf((float)t * (0.8f + fz * 1.1f) + fy * 31.0f);
                fx_dot_mau(fb, W, H, x0, y0, x1, y1, x0 + (int)(x * k), y0 + (int)(y * k), (int)((6.0f + fz * 6.0f) * k),
                           (int)(46.0f * nh) * gfx_fx_bui / 100, 150, 235, 255);
            }
        static const int pm[6][3] = {{255, 150, 50}, {255, 214, 60}, {90, 200, 255}, {255, 110, 150}, {150, 255, 190}, {200, 140, 255}};
        for (int i = 0; i < 12; i++) {                                        /* ca boi */
            unsigned h = th_hash((unsigned)i + 15011);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            int trai = h & 1;
            float sp = 10.0f + fz * 14.0f, mw = lw + 40.0f;
            float x = fmodf(fx * mw + (float)t * sp, mw) - 20.0f;
            if (trai) x = lw - x;
            float y = lh * (0.1f + fy * 0.75f) + sinf((float)t * (1.2f + fz) + fx * 12.0f) * 4.0f;
            const int *c = pm[h % 6];
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_CA], x0 + (int)(x * k), y0 + (int)(y * k), c[0], c[1], c[2], 240, trai);
        }
        for (int i = 0; i < 26; i++) {                                        /* bong khi */
            unsigned h = th_hash((unsigned)i + 15117);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 12.0f + fz * 14.0f, mh = lh + 20.0f;
            float y = lh + 10.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (1.6f + fz * 1.4f) + fy * 20.0f) * 3.0f;
            int R = (int)((0.9f + fz * 1.6f) * k), cx = x0 + (int)(x * k), cy = y0 + (int)(y * k);
            for (int yy = cy - R; yy <= cy + R; yy++) {
                if (yy < y0 || yy >= y1) continue;
                for (int xx = cx - R; xx <= cx + R; xx++) {
                    if (xx < x0 || xx >= x1) continue;
                    int d2 = (xx - cx) * (xx - cx) + (yy - cy) * (yy - cy);
                    if (d2 > R * R || d2 < (R - k / 2 - 1) * (R - k / 2 - 1)) continue;
                    uint32_t *q = fb + (size_t)yy * W + xx;
                    *q = fx_add(*q, 70, 100, 110);
                }
            }
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx - R / 3, cy - R / 3, R / 3 + 1, 220, 255, 255, 255);
        }
    } else if (th == 16) {
        /* --- RUNG THAN TIEN (ban 37): troi tim than o tren (ban ngay), dom dom vang xanh bay lap loe, bui tien lap lanh */
        if (dem == 0) {
            int cao = rh * 38 / 100, mem = cao * 50 / 100, yday = y0 + cao;
            for (int y = y0; y < yday; y++) {
                int du = yday - y, q = du >= mem ? 256 : du * 256 / mem;
                uint32_t a = (uint32_t)(150 * q) >> 8;
                if (!a) continue;
                uint32_t ia = 256 - a, *d = fb + (size_t)y * W + x0;
                for (int x = 0; x < rw; x++) {
                    uint32_t v = d[x];
                    uint32_t rb = (((v & 0xFF00FFu) * ia + 0x00300050u * a) >> 8) & 0xFF00FFu;
                    uint32_t gg = (((v & 0x00FF00u) * ia + 0x00002A00u * a) >> 8) & 0x00FF00u;
                    d[x] = 0xFF000000u | rb | gg;
                }
            }
        }
        for (int i = 0; i < 46; i++) {
            unsigned h = th_hash((unsigned)i + 16011);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float x = fmodf(fx * lw + sinf((float)t * (0.3f + fz * 0.4f) + fy * 13.0f) * 22.0f + 2.0f * lw, lw);
            float y = lh * (0.15f + fy * 0.8f) + sinf((float)t * (0.5f + fz * 0.6f) + fx * 17.0f) * 9.0f;
            float nh = 0.5f + 0.5f * sinf((float)t * (2.0f + fz * 3.0f) + fx * 50.0f);
            if (nh < 0.15f) continue;
            int cx = x0 + (int)(x * k), cy = y0 + (int)(y * k);
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, (int)(3.6f * k), (int)(120 * nh), 200, 255, 120);
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, (int)(1.0f * k) + 1, (int)(255 * nh), 255, 255, 200);
        }
        for (int i = 0; i < 22; i++) {
            unsigned h = th_hash((unsigned)i + 16117);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float tw = sinf((float)t * (1.8f + fz * 2.6f) + fx * 40.0f);
            if (tw <= 0.35f) continue;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], x0 + (int)(fx * lw * k), y0 + (int)(fy * lh * k), 220, 200, 255, (int)(220 * tw), 0);
        }
    } else if (th == 6) {
        /* --- CO HON (ban 35): khoi do tham o dinh man + suong do day sat dat (do day theo cot, tinh 1 lan / khung, moi o 4 diem ngang) */
        {
            static uint8_t *cot;
            static int cot_n;
            int nc = rw / 4 + 1;
            if (cot_n < nc) {
                free(cot);
                cot = (uint8_t *)malloc((size_t)nc);
                cot_n = cot ? nc : 0;
            }
            if (cot) {
                for (int i = 0; i < nc; i++) {
                    float x = (float)(i * 4);
                    float n = sinf(x * 0.041f / k + (float)t * 0.28f) * 0.5f + sinf(x * 0.113f / k - (float)t * 0.19f) * 0.5f;
                    cot[i] = (uint8_t)(52.0f + n * 26.0f);
                }
                /* suong do sat dat: 1/3 duoi */
                int ytop = y1 - rh / 3;
                for (int y = ytop < y0 ? y0 : ytop; y < y1; y++) {
                    int q = (y - ytop) * 256 / (rh / 3);
                    q = q * q >> 8;
                    uint32_t *d = fb + (size_t)y * W + x0;
                    for (int x = 0; x < rw; x++) {
                        uint32_t a = (uint32_t)(cot[x >> 2] * q) >> 8;
                        if (!a) continue;
                        uint32_t v = d[x], ia = 256 - a;
                        uint32_t rb = (((v & 0xFF00FFu) * ia + 0x00960010u * a) >> 8) & 0xFF00FFu;
                        uint32_t gg = (((v & 0x00FF00u) * ia + 0x00000C00u * a) >> 8) & 0x00FF00u;
                        d[x] = 0xFF000000u | rb | gg;
                    }
                }
                /* khoi do tham o dinh: 3/10 tren, dam dan len tren (troi do tham nhu tan the, phu ca hang cay nen phia tren) */
                int cao = rh * 36 / 100, mem = cao * 35 / 100;           /* 65% tren dam deu, 35% duoi mo dan */
                int yday = y0 + cao;
                for (int y = y0; y < yday; y++) {
                    int du = yday - y;
                    int q = du >= mem ? 256 : du * 256 / mem;
                    uint32_t *d = fb + (size_t)y * W + x0;
                    for (int x = 0; x < rw; x++) {
                        uint32_t a = (uint32_t)((cot[x >> 2] + 90) * q * 3 / 2) >> 8;
                        if (!a) continue;
                        if (a > 190) a = 190;
                        uint32_t v = d[x], ia = 256 - a;
                        uint32_t rb = (((v & 0xFF00FFu) * ia + 0x0070000Eu * a) >> 8) & 0xFF00FFu;
                        uint32_t gg = (((v & 0x00FF00u) * ia + 0x00000600u * a) >> 8) & 0x00FF00u;
                        d[x] = 0xFF000000u | rb | gg;
                    }
                }
            }
        }
        /* tan lua do cam bay len (lap loe), mot so dom to sang */
        for (int i = 0; i < 70; i++) {
            unsigned h = th_hash((unsigned)i + 6061);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 10.0f + fz * 18.0f, mh = lh + 30.0f;
            float y = lh + 15.0f - fmodf(fy * mh + (float)t * sp, mh);
            float x = fx * lw + sinf((float)t * (0.9f + fz * 1.3f) + fy * 21.0f) * (5.0f + fz * 8.0f);
            float life = 1.0f - (lh + 15.0f - y) / mh;
            float nh = 0.55f + 0.45f * sinf((float)t * (6.0f + fz * 7.0f) + fx * 50.0f);
            int a = (int)(256 * (life < 0.15f ? life / 0.15f : life > 0.7f ? (1.0f - life) / 0.3f : 1.0f) * nh);
            if (a <= 8) continue;
            int cx = x0 + (int)(x * k), cy = y0 + (int)(y * k);
            if (i % 9 == 0) {
                th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_STAR], cx, cy, 255, 96, 40, a * 3 / 4, 0);
            } else {
                int rad = (int)((0.8f + fz * 0.9f) * k);
                fx_dot_mau(fb, W, H, x0, y0, x1, y1, cx, cy, rad < 2 ? 2 : rad, a > 255 ? 255 : a, 255, 70 + (int)(fz * 90), 20);
            }
        }
        /* tro xam roi cham */
        for (int i = 0; i < 46; i++) {
            unsigned h = th_hash((unsigned)i + 7177);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float sp = 6.0f + fz * 8.0f, mh = lh + 20.0f, mw = lw + 20.0f;
            float y = fmodf(fy * mh + (float)t * sp, mh) - 10.0f;
            float x = fmodf(fx * mw + sinf((float)t * (0.4f + fz) + fx * 30.0f) * 7.0f + (float)t * 2.0f, mw) - 10.0f;
            int rad = (int)((0.7f + fz * 0.7f) * k);
            fx_dot_mau(fb, W, H, x0, y0, x1, y1, x0 + (int)(x * k), y0 + (int)(y * k), rad < 2 ? 2 : rad, 150, 92, 80, 84);
        }
        /* hon ma do mo lo lung */
        for (int i = 0; i < 3; i++) {
            unsigned h = th_hash((unsigned)i + 8101);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            float chu = 24.0f + fz * 14.0f;
            float ph = fmodf((float)t + fx * chu, chu) / chu;
            float al = ph < 0.15f ? ph / 0.15f : ph > 0.7f ? (ph < 0.85f ? (0.85f - ph) / 0.15f : 0) : 1.0f;
            if (al <= 0) continue;
            float x = fmodf(fx * lw + (float)t * (4.0f + fz * 4.0f), lw + 40.0f) - 20.0f;
            float y = lh * (0.2f + fy * 0.4f) + sinf((float)t * (0.8f + fz) + fx * 9.0f) * 7.0f;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_GHOST], x0 + (int)(x * k), y0 + (int)(y * k), 255, 170, 170, (int)(120 * al), 0);
        }
        /* doi do den */
        for (int i = 0; i < 8; i++) {
            unsigned h = th_hash((unsigned)i + 9203);
            float fx = (h & 1023) / 1023.0f, fy = ((h >> 10) & 1023) / 1023.0f, fz = ((h >> 20) & 1023) / 1023.0f;
            int trai = h & 1;
            float sp = 30.0f + fz * 28.0f, mw = lw + 60.0f;
            float x = fmodf(fx * mw + (float)t * sp, mw) - 30.0f;
            if (trai) x = lw - x;
            float y = lh * (0.06f + fy * 0.36f) + sinf((float)t * (2.0f + fz * 2.0f) + fx * 12.0f) * 9.0f;
            int pose = (int)((float)t * (9.0f + fz * 4.0f) + fx * 7.0f) % 4;
            pose = pose == 3 ? 1 : pose;
            th_blit(fb, W, H, x0, y0, x1, y1, &th_st[TS_BAT0 + pose], x0 + (int)(x * k), y0 + (int)(y * k), 70, 10, 14, 240, trai);
        }
    }
}

/* ------------------------------------------------------------ xu ly anh theo chu de (luong phu, luc phong to)
 * nen (o gach, anh nen): nhuom mau theo chu de; vat the: tuyet dong tren dinh (Giang sinh) */
static void th_tuyet_nen(uint32_t *px, int w, int h, int k);

static void th_tet_nen(uint32_t *px, int w, int h, int k, int th);
static void th_thu_nen(uint32_t *px, int w, int h, int k);
static void th_ground(uint32_t *px, int w, int h, int th, int k) {
    if (th == 1) {
        th_tuyet_nen(px, w, h, k);          /* ban 36: phu tuyet ca ban do */
        return;
    }
    if (th == 13) {
        th_thu_nen(px, w, h, k);            /* ban 37: mua thu - co vang ua + la phong roi */
        return;
    }
    if (th == 17) return;                   /* ban 86: Pho den long - giu nguyen mau dat co */
    if ((th >= 7 && th <= 16) || th == 3 || th == 5) {
        th_tet_nen(px, w, h, k, th);        /* ban 37: Tet - xac phao do / Nam moi - phao giay ...; vui nhon / cong vien hoa (nang cap) */
        return;
    }
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        if (th == 4) {
            /* mua thu: co nga vang, moi thu am len (van sang, khong toi) */
            int xanh = g - (r > b ? r : b);
            if (xanh > 10) {
                r += (g - r) * 150 / 256 + 10;                                    /* xanh la -> vang o liu */
                b = b * 200 / 256;
            } else {
                r += (255 - r) * 14 / 256;
                b = b * 226 / 256;
            }
            r = r > 255 ? 255 : r;
        } else if (th == 6) {
            /* co hon (ban 35): nen + troi do tham toi nhu tan the - giu net / hoa van theo do sang o goc */
            int lum = (r * 77 + g * 150 + b * 29) >> 8;
            int R, G, B;
            if (lum < 110) {                                                     /* toi: gan den do */
                R = 22 + lum * 98 / 110;
                G = 6 + lum * 16 / 110;
                B = 10 + lum * 14 / 110;
            } else {                                                             /* sang: do son -> cam do */
                int t2 = lum - 110;
                R = 120 + t2 * 110 / 145;
                G = 22 + t2 * 62 / 145;
                B = 24 + t2 * 30 / 145;
            }
            r = (R * 224 + r * 32) >> 8;
            g = (G * 224 + g * 32) >> 8;
            b = (B * 224 + b * 32) >> 8;
        } else if (th == 2) {
            r += (255 - r) * 14 / 256;                                           /* am hong nhe */
            b += (255 - b) * 6 / 256;
        }
        px[i] = (c & 0xFF000000u) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }
    if (th == 2 || th == 4 || th == 6) th_tet_nen(px, w, h, k, th);   /* ban 37: rai canh hong / la kho / vang ma len nen */
}

/* ============================================================ GIANG SINH (ban 36): PHU TUYET CA BAN DO
 * Quan tri gui anh mau Noel cua 1 game khac (05/12: "Noel phai trang tri nhu nay, full map j j luon ho dep"): co -> tuyet trang hoi
 * xanh lanh, bui / tan cay -> phu tuyet kin (trang - xanh nhat, khoi sang toi theo do sang goc nen van ra hinh cay), ho -> bang xanh
 * nhat, san gach / duong -> lanh va sang hon, duong dat -> phu tuyet mong. Ban 32 truoc day chi keo co ve trang ~59% (con xanh, "mo").
 * BANG O THANH PHO (anh 7 x 18 o, moi o 24 diem logic, dung chung cho moi khu ngoai troi + trong nha): moi o 1 loai trong TH_O_TP,
 * o trong nha (san go / gach vang, tuong, quay hang, tu, chan dung, tham xanh) GIU NGUYEN - khong thi vao nha cung phu tuyet.
 *   P san gach / duong nhua   W nuoc (ho)   D duong dat / cat   G co, bui cay   O vat dung tren co / san (ghe, rao, chan den, thung rac)
 *   I trong nha / khac: giu nguyen */
static const char TH_O_TP[] = "PWDDIIG" "PWDDIIG" "POOIIIG" "POOIIID" "GOOIIID" "GOOOIOD" "GOIIIPD" "POGOIGD" "POIIIPD"
                              "GOIIIOD" "GOIIIWI" "GOIIIWI" "GODIIID" "WGDIIID" "WGDIIID" "WODIIID" "WDDIIII" "WDDIIGI";

/* bang mau theo do sang: {t (0..256), r, g, b} tang dan */
static void th_ramp(const int (*m)[4], int n, int t, int *R, int *G, int *B) {
    if (t <= m[0][0]) {
        *R = m[0][1], *G = m[0][2], *B = m[0][3];
        return;
    }
    for (int i = 1; i < n; i++)
        if (t <= m[i][0]) {
            int d = m[i][0] - m[i - 1][0], u = t - m[i - 1][0];
            *R = m[i - 1][1] + (m[i][1] - m[i - 1][1]) * u / d;
            *G = m[i - 1][2] + (m[i][2] - m[i - 1][2]) * u / d;
            *B = m[i - 1][3] + (m[i][3] - m[i - 1][3]) * u / d;
            return;
        }
    *R = m[n - 1][1], *G = m[n - 1][2], *B = m[n - 1][3];
}
/* tuyet mat dat (co): it tuong phan - van co / hoa van nhe; tuyet tren cay / bui: tuong phan cao hon, bong xanh lanh */
static const int TH_TUYET_NEN[4][4] = {{0, 136, 158, 200}, {96, 192, 211, 238}, {176, 228, 237, 250}, {256, 248, 251, 255}};
static const int TH_TUYET_VAT[5][4] = {{0, 70, 92, 140}, {70, 130, 158, 206}, {140, 190, 210, 240}, {200, 230, 240, 252}, {256, 251, 253, 255}};
static const int TH_BANG[3][4] = {{0, 58, 132, 194}, {128, 122, 198, 240}, {256, 212, 244, 255}};       /* bang xanh ngoc (anh mau: ho xanh sang) */

static inline int th_la_xanh(int r, int g, int b) {         /* mau la / co: xanh la ro (ca vang chanh, xanh reu) */
    int m = r > b ? r : b, n = r < b ? r : b;
    return g > m + 8 && g - n > 24;
}

static inline uint32_t th_hop(uint32_t c, int r, int g, int b) {
    r = r < 0 ? 0 : r > 255 ? 255 : r;
    g = g < 0 ? 0 : g > 255 ? 255 : g;
    b = b < 0 ? 0 : b > 255 ? 255 : b;
    return (c & 0xFF000000u) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

/* 1 diem cua nen theo loai o (0 = anh khac: chi phu tuyet len mau co / la) */
static uint32_t th_tuyet_diem(uint32_t c, int loai) {
    int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    int L = (r * 77 + g * 150 + b * 29) >> 8;
    int R, G, B;
    if (th_la_xanh(r, g, b)) {
        int t = (L - 36) * 256 / 176;
        th_ramp(TH_TUYET_NEN, 4, t < 0 ? 0 : t > 256 ? 256 : t, &R, &G, &B);
        return th_hop(c, R, G, B);
    }
    if (!loai) return c;
    if (r > 190 && g > 150 && b < 120 && r - b > 110) {                  /* hoa vang tren co -> do (trang mau Noel, nhu qua mong do tren tuyet) */
        int t = L;
        return th_hop(c, 150 + t * 105 / 255, 18 + t * 40 / 255, 30 + t * 36 / 255);
    }
    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    if (loai == 'W' && b > r + 30 && b + 8 >= g) {                     /* nuoc -> mat bang xanh nhat, giu van song theo do sang */
        int t = (L - 60) * 256 / 170;
        th_ramp(TH_BANG, 3, t < 0 ? 0 : t > 256 ? 256 : t, &R, &G, &B);
        return th_hop(c, (R * 208 + r * 48) >> 8, (G * 208 + g * 48) >> 8, (B * 208 + b * 48) >> 8);
    }
    if (mx - mn < 30) {                                                 /* xam: gach lat, da, chan den -> lanh + sang (tuyet mong) */
        int a = loai == 'P' ? 104 : 48;
        return th_hop(c, r + (238 - r) * a / 256, g + (243 - g) * a / 256, b + (251 - b) * a / 256);
    }
    if ((loai == 'D' || loai == 'O') && r > b + 18 && g + 12 >= b) {      /* dat / cat / go -> phu tuyet (duong dat: lop tuyet day, van thay van dat) */
        int a = loai == 'D' ? 148 : 34;
        return th_hop(c, r + (232 - r) * a / 256, g + (238 - g) * a / 256, b + (248 - b) * a / 256);
    }
    return c;
}

/* duong dat phu tuyet: rac vai dom tuyet tron mem (ban kinh ~0.8 diem logic) theo bam co dinh -> moi o lap lai giong nhau, khong nhap nhay */
static void th_dom_tuyet(uint32_t *px, int w, int x0, int y0, int T, int k, int so) {
    uint32_t h = 2166136261u ^ (uint32_t)(so * 16777619u);
    int n = 5;
    for (int i = 0; i < n; i++) {
        h = h * 1103515245u + 12345u;
        int cx = x0 + 2 * k + (int)((h >> 8) % (uint32_t)(T - 4 * k));       /* chua le 2 diem: dom khong tran sang o ben canh (khong lo duong noi) */
        h = h * 1103515245u + 12345u;
        int cy = y0 + 2 * k + (int)((h >> 8) % (uint32_t)(T - 4 * k));
        int R = k * 4 / 5 + 1 + (int)((h >> 20) & 1) * k / 3;
        for (int y = cy - R; y <= cy + R; y++)
            for (int x = cx - R; x <= cx + R; x++) {
                int dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy;
                if (d2 > R * R) continue;
                uint32_t *q = px + (size_t)y * w + x;
                uint32_t c = *q;
                if ((c >> 24) == 0) continue;
                int a = 200 - d2 * 140 / (R * R);                      /* tam dac, mep mo */
                int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
                *q = th_hop(c, r + (246 - r) * a / 256, g + (249 - g) * a / 256, b + (255 - b) * a / 256);
            }
    }
}

static void th_tuyet_nen(uint32_t *px, int w, int h, int k) {
    int T = 24 * k;
    int bang_tp = k > 0 && w == 7 * T && h == 18 * T;                   /* bang o thanh pho */
    if (bang_tp) {
        for (int oy = 0; oy < 18; oy++)
            for (int ox = 0; ox < 7; ox++) {
                int loai = TH_O_TP[oy * 7 + ox];
                if (loai == 'I') continue;
                for (int y = oy * T; y < (oy + 1) * T; y++) {
                    uint32_t *d = px + (size_t)y * w + ox * T;
                    for (int x = 0; x < T; x++)
                        if (d[x] >> 24) d[x] = th_tuyet_diem(d[x], loai);
                }
                if (loai == 'D') th_dom_tuyet(px, w, ox * T, oy * T, T, k, oy * 7 + ox);
            }
        return;
    }
    /* anh nen khac (ban do thanh pho, bieu tuong khu, o nong trai...): chi phu tuyet len co / la */
    size_t n = (size_t)w * h;
    if (gfx_theme_trai) {
        /* ban 51 (quan tri 09/12 "cho nay cho no mau goc de biet dang trong gi"): o nong trai, hinh CO DIEM TRONG SUOT (cay trong, rau,
         * hoa - khong phai o nen kin) giu mau goc */
        for (size_t i = 0; i < n; i++)
            if ((px[i] >> 24) == 0) return;
    }
    for (size_t i = 0; i < n; i++)
        if (px[i] >> 24) px[i] = th_tuyet_diem(px[i], 0);
}

/* ban 51: troi + rung xa cua ban do o chu de Giang sinh. Quan tri 09/12: "cay phia sau cho no ve do hoa goc" roi "cho no mem mai ti,
 * dung co mot lat cat nhu ranh gioi": phan tren (troi, tan cay xa) GIU anh goc; tu ~45% chieu cao tro xuong tuyet phu DAN len co / bui
 * (do phu tang dan + nhieu theo diem nen mep loang lo, khong thanh duong thang); sat day la tuyet kin, noi lien voi mat dat tuyet. */
static void th_tuyet_xa(uint32_t *px, int w, int h, int k) {
    if (k < 1) k = 1;
    int y0 = h * 45 / 100, y1 = h * 93 / 100;
    if (y1 <= y0) return;
    for (int y = y0; y < h; y++) {
        int t = y >= y1 ? 256 : (y - y0) * 256 / (y1 - y0);
        t = t * t * (3 * 256 - 2 * t) / (256 * 256);                         /* muot 2 dau */
        uint32_t *d = px + (size_t)y * w;
        for (int x = 0; x < w; x++) {
            uint32_t c = d[x];
            if ((c >> 24) == 0) continue;
            unsigned hs = th_hash((unsigned)(x / (2 * k)) * 7919u + (unsigned)(y / (2 * k)) * 104729u);
            int a = t + (int)(hs & 127) - 64;                                /* nhieu: tuyet bam lom dom o vung chuyen */
            if (t >= 250) a = 256;
            if (a <= 0) continue;
            if (a > 256) a = 256;
            uint32_t s2 = th_tuyet_diem(c, 0);
            if (s2 == c) continue;
            int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
            int R = (s2 >> 16) & 255, G = (s2 >> 8) & 255, B = s2 & 255;
            r += (R - r) * a / 256; g += (G - g) * a / 256; b += (B - b) * a / 256;
            d[x] = (c & 0xFF000000u) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        }
    }
}

/* ============================================================ TET (ban 37): XAC PHAO DO tren san gach / duong dat (manh giay do
 * xoay ngau nhien, vai manh vang kim), CANH MAI VANG / DAO HONG roi tren co. Moi o rac theo bam co dinh (khong nhap nhay); chua le 2
 * diem logic nen manh khong tran sang o ben canh. Co giu mau xanh tuoi (mua xuan). */
static void th_manh(uint32_t *px, int w, int cx, int cy, float dai, float rong, float goc, int r0, int g0, int b0) {
    float c = cosf(goc), sn = sinf(goc);
    int R = (int)(dai + 1.5f);
    for (int y = cy - R; y <= cy + R; y++)
        for (int x = cx - R; x <= cx + R; x++) {
            float dx = (float)(x - cx), dy = (float)(y - cy);
            float a = dx * c + dy * sn, b = -dx * sn + dy * c;
            if (fabsf(a) > dai || fabsf(b) > rong) continue;
            uint32_t *q = px + (size_t)y * w + x;
            if ((*q >> 24) == 0) continue;
            int sang = b < 0 ? 18 : -14;                       /* nua tren sang, nua duoi toi: giay cong nhe */
            *q = th_hop(*q, r0 + sang, g0 + sang / 2, b0 + sang / 2);
        }
}

static void th_canh_roi(uint32_t *px, int w, int cx, int cy, float r, float goc, int r0, int g0, int b0) {
    float c = cosf(goc), sn = sinf(goc);
    int R = (int)(r + 1.5f);
    for (int y = cy - R; y <= cy + R; y++)
        for (int x = cx - R; x <= cx + R; x++) {
            float dx = (float)(x - cx), dy = (float)(y - cy);
            float a = (dx * c + dy * sn) / r, b = (-dx * sn + dy * c) / (r * 0.62f);
            float d = a * a + b * b;
            if (d > 1.0f) continue;
            uint32_t *q = px + (size_t)y * w + x;
            if ((*q >> 24) == 0) continue;
            int k2 = d > 0.7f ? -30 : (int)(20 - d * 20);
            *q = th_hop(*q, r0 + k2, g0 + k2, b0 + k2 / 2);
        }
}

/* hoa nho 5 canh (ban 37, cong vien hoa): 5 canh quanh tam + nhuy vang. r = ban kinh ca bong (diem that) */
static void th_hoa_nho(uint32_t *px, int w, int cx, int cy, float r, float goc, int r0, int g0, int b0) {
    for (int i = 0; i < 5; i++) {
        float a = goc + (float)i * 1.2566f;
        th_canh_roi(px, w, cx + (int)(cosf(a) * r * 0.55f), cy + (int)(sinf(a) * r * 0.55f), r * 0.5f, a, r0, g0, b0);
    }
    th_canh_roi(px, w, cx, cy, r * 0.3f, goc, 255, 200, 60);
}

/* tim nho (ban 37, tinh nhan): trai tim dac, sang goc tren trai, vien toi */
static void th_tim_nho(uint32_t *px, int w, int cx, int cy, float r, int r0, int g0, int b0) {
    int R = (int)(r + 1.5f);
    for (int y = cy - R; y <= cy + R; y++)
        for (int x = cx - R; x <= cx + R; x++) {
            float X = (float)(x - cx) / r * 1.2f, Y = -(float)(y - cy) / r * 1.2f + 0.25f;
            float q = X * X + Y * Y - 1.0f, f = q * q * q - X * X * Y * Y * Y;
            if (f > 0) continue;
            uint32_t *p = px + (size_t)y * w + x;
            if ((*p >> 24) == 0) continue;
            int sh = f > -0.06f ? -40 : (int)(26.0f * (-X - Y + 0.4f));
            sh = sh > 40 ? 40 : sh < -40 ? -40 : sh;
            *p = th_hop(*p, r0 + sh, g0 + sh, b0 + sh / 2);
        }
}

/* ban 37: rac hoa nho (kieu 0, cong vien hoa) / tim nho (kieu 1, tinh nhan) len TAN LA cua vat the ban do (cay, bui) - moi anh 1 lan.
 * Chi dat o diem ma tam + 4 diem quanh deu la la xanh dac (khong ra mep, khong len mai / tuong xanh nhat). */
static void th_rac_vat(uint32_t *px, int w, int h, int k, int kieu) {
    if (k < 1) k = 1;
    int buoc = 6 * k, R = 2 * k, le = R + 2 * k + 2;
    if (w < 2 * le + buoc || h < 2 * le + buoc) return;
    static const int cap[4][2][3] = {{{255, 150, 190}, {255, 255, 255}}, {{255, 220, 70}, {255, 255, 255}},
                                     {{250, 90, 110}, {255, 170, 200}}, {{200, 150, 255}, {255, 255, 255}}};
    static const int tim[3][3] = {{236, 40, 80}, {255, 110, 160}, {255, 70, 110}};
    const int (*cp)[3] = cap[((unsigned)w * 7u + (unsigned)h * 13u) % 4u];
    uint32_t hs = 2166136261u ^ (uint32_t)(w * 131 + h * 7);
    for (int gy = le; gy < h - le; gy += buoc)
        for (int gx = le + ((gy / buoc) & 1) * (buoc / 2); gx < w - le; gx += buoc) {
            hs = hs * 1103515245u + 12345u;
            int cx = gx + (int)((hs >> 8) % (uint32_t)(buoc / 2 + 1)) - buoc / 4;
            hs = hs * 1103515245u + 12345u;
            int cy = gy + (int)((hs >> 8) % (uint32_t)(buoc / 2 + 1)) - buoc / 4;
            if (cx < le || cx >= w - le || cy < le || cy >= h - le) continue;
            if (((hs >> 20) % 5) < (kieu ? 3u : 2u)) continue;           /* thua bot (tim thua hon hoa) */
            int ok = 1;
            static const int dd[5][2] = {{0, 0}, {2, 0}, {-2, 0}, {0, 2}, {0, -2}};
            for (int q = 0; q < 5 && ok; q++) {
                uint32_t c = px[(size_t)(cy + dd[q][1] * k) * w + cx + dd[q][0] * k];
                int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255, mn = r < b ? r : b;
                int lum = (r * 77 + g * 150 + b * 29) >> 8;
                if ((c >> 24) < 250 || !th_la_xanh(r, g, b) || (lum > 170 && g - mn < 44)) ok = 0;
            }
            if (!ok) continue;
            if (kieu == 0) {
                const int *m = cp[((hs >> 12) % 10) < 7 ? 0 : 1];
                th_hoa_nho(px, w, cx, cy, 1.7f * k, (float)((hs >> 8) % 628) / 100.0f, m[0], m[1], m[2]);
            } else {
                const int *m = tim[(hs >> 12) % 3];
                th_tim_nho(px, w, cx, cy, 1.6f * k, m[0], m[1], m[2]);
            }
        }
}

static void th_tet_nen(uint32_t *px, int w, int h, int k, int th) {
    int T = 24 * k;
    int bang_tp = k > 0 && w == 7 * T && h == 18 * T;
    if (!bang_tp) return;
    for (int oy = 0; oy < 18; oy++)
        for (int ox = 0; ox < 7; ox++) {
            int loai = TH_O_TP[oy * 7 + ox];
            if (loai != 'P' && loai != 'D' && loai != 'G') continue;
            if (loai != 'G') {
                /* app 74: san gach, duong nga nhe theo tong mau cua chu de ; canh hoa, xac phao, la, vo so... rai tren loi di la hinh rieng dat
                 * cho ngau nhien (HdTrangTri.raiDat), khong in vao o nen nua (in vao o thi o nao cung y het nhau, nhin ra o luoi) */
                static const short tn[17][3] = {{256, 256, 256}, {256, 256, 256}, {266, 248, 252}, {258, 257, 254}, {256, 256, 256}, {257, 259, 250}, {256, 256, 256}, {266, 254, 242},
                                                {247, 250, 270}, {272, 250, 264}, {268, 250, 259}, {267, 255, 234}, {276, 258, 220}, {266, 253, 232}, {260, 257, 248}, {250, 258, 262}, {240, 262, 256}};
                const short *q = tn[th <= 16 ? th : 0];
                if (q[0] != 256 || q[1] != 256 || q[2] != 256)
                    for (int y = oy * T; y < (oy + 1) * T; y++) {
                        uint32_t *d = px + (size_t)y * w + ox * T;
                        for (int x = 0; x < T; x++) {
                            uint32_t c = d[x];
                            int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
                            if (!(c >> 24) || th_la_xanh(r, g, b)) continue;
                            r = r * q[0] >> 8, g = g * q[1] >> 8, b = b * q[2] >> 8;
                            d[x] = th_hop(c, r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
                        }
                    }
                if (th != 12 && th != 14 && th != 15) continue;
            }
            if (th == 11 || th == 16) continue;                  /* trung thu / rung than tien: co giu nguyen */
            if (th == 2 || th == 4) {                            /* tinh nhan: canh hong do / hong; halloween: la kho cam / nau / tim */
                static const int pm2[3][3] = {{214, 30, 60}, {255, 120, 160}, {255, 176, 200}};
                static const int pm4[5][3] = {{226, 110, 30}, {176, 70, 30}, {120, 56, 32}, {140, 60, 120}, {240, 160, 40}};
                uint32_t h2 = 2166136261u ^ (uint32_t)((oy * 7 + ox + (th == 2 ? 202 : 404)) * 16777619u);
                int n2 = loai == 'G' ? 1 : 3;
                for (int i = 0; i < n2; i++) {
                    h2 = h2 * 1103515245u + 12345u;
                    int cx = ox * T + 2 * k + (int)((h2 >> 8) % (uint32_t)(T - 4 * k));
                    h2 = h2 * 1103515245u + 12345u;
                    int cy = oy * T + 2 * k + (int)((h2 >> 8) % (uint32_t)(T - 4 * k));
                    h2 = h2 * 1103515245u + 12345u;
                    const int *c = th == 2 ? pm2[(h2 >> 16) % 3] : pm4[(h2 >> 16) % 5];
                    th_canh_roi(px, w, cx, cy, (th == 2 ? 1.1f : 1.3f) * k, (float)((h2 >> 8) % 628) / 100.0f, c[0], c[1], c[2]);
                }
                continue;
            }
            if (th == 3 || th == 6) {                            /* vui nhon: phao giay nhieu mau; co hon: manh vang ma vang / do */
                if (loai == 'G') continue;
                static const int pm3[7][3] = {{255, 80, 80}, {255, 190, 40}, {70, 200, 110}, {70, 150, 255}, {190, 110, 255}, {255, 120, 200}, {60, 215, 220}};
                static const int pm6[3][3] = {{236, 190, 60}, {196, 36, 32}, {250, 226, 140}};
                uint32_t h3 = 2166136261u ^ (uint32_t)((oy * 7 + ox + (th == 3 ? 333 : 666)) * 16777619u);
                int n3 = th == 3 ? 4 : 2;
                for (int i = 0; i < n3; i++) {
                    h3 = h3 * 1103515245u + 12345u;
                    int cx = ox * T + 2 * k + (int)((h3 >> 8) % (uint32_t)(T - 4 * k));
                    h3 = h3 * 1103515245u + 12345u;
                    int cy = oy * T + 2 * k + (int)((h3 >> 8) % (uint32_t)(T - 4 * k));
                    h3 = h3 * 1103515245u + 12345u;
                    const int *c = th == 3 ? pm3[(h3 >> 16) % 7] : pm6[(h3 >> 16) % 3];
                    th_manh(px, w, cx, cy, (th == 3 ? 0.85f : 1.1f) * k, (th == 3 ? 0.42f : 0.7f) * k, (float)((h3 >> 8) % 628) / 100.0f, c[0], c[1], c[2]);
                }
                continue;
            }
            if (th == 5) {                                       /* cong vien hoa: hoa nho 5 canh moc tren co, canh hoa roi tren loi di */
                static const int pm5[5][3] = {{255, 140, 180}, {255, 250, 250}, {255, 214, 60}, {200, 150, 255}, {250, 110, 110}};
                uint32_t h5 = 2166136261u ^ (uint32_t)((oy * 7 + ox + 505) * 16777619u);
                int n5 = loai == 'G' ? 3 : 1;
                for (int i = 0; i < n5; i++) {
                    h5 = h5 * 1103515245u + 12345u;
                    int cx = ox * T + 3 * k + (int)((h5 >> 8) % (uint32_t)(T - 6 * k));
                    h5 = h5 * 1103515245u + 12345u;
                    int cy = oy * T + 3 * k + (int)((h5 >> 8) % (uint32_t)(T - 6 * k));
                    h5 = h5 * 1103515245u + 12345u;
                    const int *c = pm5[(h5 >> 16) % 5];
                    if (loai == 'G') th_hoa_nho(px, w, cx, cy, 1.5f * k, (float)((h5 >> 8) % 628) / 100.0f, c[0], c[1], c[2]);
                    else th_canh_roi(px, w, cx, cy, 1.0f * k, (float)((h5 >> 8) % 628) / 100.0f, c[0], c[1], c[2]);
                }
                continue;
            }
            if (th == 15) {                                      /* dai duong: co -> rong xanh ngoc, duong dat -> cat, vo so */
                for (int y = oy * T; y < (oy + 1) * T; y++) {
                    uint32_t *d = px + (size_t)y * w + ox * T;
                    for (int x = 0; x < T; x++) {
                        uint32_t c = d[x];
                        if (!(c >> 24)) continue;
                        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
                        int L = (r * 77 + g * 150 + b * 29) >> 8;
                        if (loai == 'G' && th_la_xanh(r, g, b)) d[x] = th_hop(c, r * 120 / 256, g * 236 / 256, (b + 60) * 220 / 256 + 20);
                        else if (loai == 'D') d[x] = th_hop(c, 150 + L * 104 / 255, 124 + L * 106 / 255, 74 + L * 92 / 255);
                    }
                }
                if (loai == 'G' || k) continue;
                uint32_t h15 = 2166136261u ^ (uint32_t)((oy * 7 + ox + 1515) * 16777619u);
                h15 = h15 * 1103515245u + 12345u;
                int cx = ox * T + 3 * k + (int)((h15 >> 8) % (uint32_t)(T - 6 * k));
                h15 = h15 * 1103515245u + 12345u;
                int cy = oy * T + 3 * k + (int)((h15 >> 8) % (uint32_t)(T - 6 * k));
                th_canh_roi(px, w, cx, cy, 1.0f * k, (float)((h15 >> 8) % 628) / 100.0f, 255, 214, 226);
                continue;
            }
            if (th == 14) {                                      /* thieu nhi: hinh ve phan mau tren san gach (sao / tim / mat cuoi) */
                if (loai != 'P') continue;
                uint32_t h14 = 2166136261u ^ (uint32_t)((oy * 7 + ox + 1414) * 16777619u);
                h14 = h14 * 1103515245u + 12345u;
                if ((h14 >> 16) % 3) continue;
                static const int pm[5][3] = {{255, 170, 200}, {150, 210, 255}, {255, 236, 140}, {180, 240, 180}, {220, 180, 255}};
                const int *cc = pm[(h14 >> 8) % 5];
                int cx = ox * T + T / 2, cy = oy * T + T / 2, R = 7 * k, kieu = (h14 >> 20) % 3;
                for (int y = cy - R - k; y <= cy + R + k; y++)
                    for (int x = cx - R - k; x <= cx + R + k; x++) {
                        float fx = (float)(x - cx) / R, fy = (float)(y - cy) / R;
                        float d;
                        if (kieu == 0) {                         /* sao 5 canh: khoang cach toi bien sao */
                            float a = atan2f(fy, fx) + 1.5708f, rr = sqrtf(fx * fx + fy * fy);
                            float m = fmodf(a + 31.4159f, 1.2566f) / 1.2566f;
                            float bien = 0.42f + 0.58f * fabsf(m - 0.5f) * 2.0f;
                            d = fabsf(rr - bien);
                        } else if (kieu == 1) {                  /* trai tim */
                            float X = fx * 1.2f, Y = -fy * 1.2f + 0.25f, q = X * X + Y * Y - 1.0f;
                            float f = q * q * q - X * X * Y * Y * Y;
                            d = fabsf(f) * 2.2f;
                        } else {                                 /* mat cuoi: vong tron + 2 mat + mieng */
                            float rr = sqrtf(fx * fx + fy * fy);
                            d = fabsf(rr - 0.9f);
                            float e1 = (fx + 0.32f) * (fx + 0.32f) + (fy + 0.25f) * (fy + 0.25f), e2 = (fx - 0.32f) * (fx - 0.32f) + (fy + 0.25f) * (fy + 0.25f);
                            if (e1 < 0.012f || e2 < 0.012f) d = 0;
                            if (fy > 0.15f && fabsf(rr - 0.52f) < 0.07f) d = 0;
                        }
                        if (d > 0.09f) continue;
                        uint32_t *q = px + (size_t)y * w + x;
                        if ((*q >> 24) == 0) continue;
                        int r0 = (*q >> 16) & 255, g0 = (*q >> 8) & 255, b0 = *q & 255;
                        *q = th_hop(*q, (r0 * 70 + cc[0] * 186) >> 8, (g0 * 70 + cc[1] * 186) >> 8, (b0 * 70 + cc[2] * 186) >> 8);
                    }
                continue;
            }
            if (th == 12) {                                      /* mua he bien: duong dat -> cat vang sang + vo so / sao bien nho */
                if (loai != 'D') continue;
                for (int y = oy * T; y < (oy + 1) * T; y++) {
                    uint32_t *d = px + (size_t)y * w + ox * T;
                    for (int x = 0; x < T; x++) {
                        uint32_t c = d[x];
                        if (!(c >> 24)) continue;
                        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
                        int L = (r * 77 + g * 150 + b * 29) >> 8;
                        d[x] = th_hop(c, 150 + L * 104 / 255, 124 + L * 106 / 255, 74 + L * 92 / 255);
                    }
                }
                uint32_t h12 = 2166136261u ^ (uint32_t)((oy * 7 + ox + 1212) * 16777619u);
                for (int i = 0; i < 0; i++) {
                    h12 = h12 * 1103515245u + 12345u;
                    int cx = ox * T + 3 * k + (int)((h12 >> 8) % (uint32_t)(T - 6 * k));
                    h12 = h12 * 1103515245u + 12345u;
                    int cy = oy * T + 3 * k + (int)((h12 >> 8) % (uint32_t)(T - 6 * k));
                    if ((h12 >> 20) & 1) th_canh_roi(px, w, cx, cy, 1.0f * k, (float)((h12 >> 8) % 628) / 100.0f, 255, 236, 226);
                    else th_canh_roi(px, w, cx, cy, 0.9f * k, (float)((h12 >> 8) % 628) / 100.0f, 255, 150, 110);
                }
                continue;
            }
            if (th == 10) {                                      /* hoa anh dao: canh hong rai tren co + loi di */
                uint32_t h10 = 2166136261u ^ (uint32_t)((oy * 7 + ox + 707) * 16777619u);
                int n10 = loai == 'G' ? 3 : 4;
                for (int i = 0; i < n10; i++) {
                    h10 = h10 * 1103515245u + 12345u;
                    int cx = ox * T + 2 * k + (int)((h10 >> 8) % (uint32_t)(T - 4 * k));
                    h10 = h10 * 1103515245u + 12345u;
                    int cy = oy * T + 2 * k + (int)((h10 >> 8) % (uint32_t)(T - 4 * k));
                    h10 = h10 * 1103515245u + 12345u;
                    int tr = (int)((h10 >> 20) % 3) * 18;
                    th_canh_roi(px, w, cx, cy, 1.05f * k, (float)((h10 >> 8) % 628) / 100.0f, 255, 182 + tr, 204 + tr / 2);
                }
                continue;
            }
            if (th == 8 || th == 9) {                            /* nam moi: phao giay kim tuyen / keo ngot: hat duong pastel tren loi di */
                if (loai == 'G') continue;
                static const int pm8[6][3] = {{255, 208, 70}, {226, 232, 246}, {90, 150, 255}, {255, 96, 150}, {176, 110, 250}, {80, 210, 160}};
                static const int pm9[6][3] = {{255, 150, 196}, {150, 226, 255}, {255, 236, 130}, {170, 236, 180}, {214, 170, 255}, {255, 255, 255}};
                const int (*pm)[3] = th == 8 ? pm8 : pm9;
                uint32_t h8 = 2166136261u ^ (uint32_t)((oy * 7 + ox + 303) * 16777619u);
                for (int i = 0; i < 4; i++) {
                    h8 = h8 * 1103515245u + 12345u;
                    int cx = ox * T + 2 * k + (int)((h8 >> 8) % (uint32_t)(T - 4 * k));
                    h8 = h8 * 1103515245u + 12345u;
                    int cy = oy * T + 2 * k + (int)((h8 >> 8) % (uint32_t)(T - 4 * k));
                    h8 = h8 * 1103515245u + 12345u;
                    const int *c = pm[(h8 >> 16) % 6];
                    th_manh(px, w, cx, cy, 0.85f * k, 0.42f * k, (float)((h8 >> 8) % 628) / 100.0f, c[0], c[1], c[2]);
                }
                continue;
            }
            uint32_t hh = 2166136261u ^ (uint32_t)((oy * 7 + ox + 101) * 16777619u);
            int n = loai == 'G' ? 2 : 4;
            for (int i = 0; i < n; i++) {
                hh = hh * 1103515245u + 12345u;
                int cx = ox * T + 2 * k + (int)((hh >> 8) % (uint32_t)(T - 4 * k));
                hh = hh * 1103515245u + 12345u;
                int cy = oy * T + 2 * k + (int)((hh >> 8) % (uint32_t)(T - 4 * k));
                hh = hh * 1103515245u + 12345u;
                float goc = (float)((hh >> 8) % 628) / 100.0f;
                int vang = ((hh >> 20) % 6) == 0;
                if (loai == 'G') {
                    if ((hh >> 24) & 1) th_canh_roi(px, w, cx, cy, 1.1f * k, goc, 255, 206, 40);       /* canh mai vang */
                    else th_canh_roi(px, w, cx, cy, 1.0f * k, goc, 255, 150, 186);                    /* canh dao hong */
                } else if (vang) {
                    th_manh(px, w, cx, cy, 1.0f * k, 0.45f * k, goc, 255, 204, 70);                   /* manh giay vang kim */
                } else {
                    th_manh(px, w, cx, cy, (0.9f + (float)((hh >> 12) % 5) * 0.12f) * k, 0.5f * k, goc, 214, 26, 32);   /* xac phao do */
                }
            }
        }
}

/* vat the ban do (cay, bui, nha...): tan la xanh -> phu tuyet kin (truoc khoi noi; tuyet dong tren dinh lam sau) */
static void th_tuyet_vat(uint32_t *px, int w, int h) {
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        if (!th_la_xanh(r, g, b)) continue;
        int L = (r * 77 + g * 150 + b * 29) >> 8, R, G, B;
        int n = r < b ? r : b;
        if (L > 170 && g - n < 44) {                /* xanh nhat it mau (mai ton, son tuong): khong phai la -> xam xanh lanh, giu van */
            px[i] = th_hop(c, L - 16, L - 6, L + 8);
            continue;
        }
        int t = (L - 28) * 256 / 180;
        th_ramp(TH_TUYET_VAT, 5, t < 0 ? 0 : t > 256 ? 256 : t, &R, &G, &B);
        px[i] = th_hop(c, R, G, B);
    }
}

/* ============================================================ MUA THU (ban 37): co ua vang, la phong do / cam / vang roi tren co va loi di */
static void th_thu_nen(uint32_t *px, int w, int h, int k) {
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        int xanh = g - (r > b ? r : b);
        if (xanh <= 10) continue;
        r += (g - r) * 170 / 256 + 16;                                      /* xanh la -> vang ua / o liu */
        g = g * 236 / 256;
        b = b * 170 / 256;
        px[i] = th_hop(c, r, g, b);
    }
    int T = 24 * k;
    if (!(k > 0 && w == 7 * T && h == 18 * T)) return;
    static const int pm[5][3] = {{220, 70, 36}, {246, 140, 40}, {250, 196, 60}, {190, 50, 40}, {170, 110, 60}};
    for (int oy = 0; oy < 18; oy++)
        for (int ox = 0; ox < 7; ox++) {
            int loai = TH_O_TP[oy * 7 + ox];
            if (loai != 'G') continue;                                      /* app 74: la tren loi di rai bang hinh rieng (HdTrangTri.raiDat) */
            uint32_t hh = 2166136261u ^ (uint32_t)((oy * 7 + ox + 1313) * 16777619u);
            int so = loai == 'G' ? 4 : 3;
            for (int i = 0; i < so; i++) {
                hh = hh * 1103515245u + 12345u;
                int cx = ox * T + 2 * k + (int)((hh >> 8) % (uint32_t)(T - 4 * k));
                hh = hh * 1103515245u + 12345u;
                int cy = oy * T + 2 * k + (int)((hh >> 8) % (uint32_t)(T - 4 * k));
                hh = hh * 1103515245u + 12345u;
                const int *cc = pm[(hh >> 16) % 5];
                th_canh_roi(px, w, cx, cy, 1.25f * k, (float)((hh >> 8) % 628) / 100.0f, cc[0], cc[1], cc[2]);
            }
        }
}

/* mua thu: tan cay / bui -> do, cam hoac vang (moi anh 1 tong theo kich thuoc anh -> cay nao cung khac nhau) */
static void th_thu_vat(uint32_t *px, int w, int h) {
    int tong = (int)(((unsigned)w * 31u + (unsigned)h * 7u) % 3u);
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        if (g < r + 14 || g < b + 14) continue;
        int mn = r < b ? r : b, lum = (r * 77 + g * 150 + b * 29) >> 8;
        if (lum > 170 && g - mn < 44) continue;
        int t = lum < 30 ? 0 : lum > 220 ? 190 : lum - 30;               /* 0..190 */
        int R, G, B;
        if (tong == 0) { R = 120 + t * 130 / 190; G = 20 + t * 70 / 190; B = 16 + t * 20 / 190; }          /* do phong */
        else if (tong == 1) { R = 150 + t * 105 / 190; G = 50 + t * 120 / 190; B = 14 + t * 30 / 190; }    /* cam */
        else { R = 160 + t * 95 / 190; G = 100 + t * 130 / 190; B = 20 + t * 50 / 190; }                  /* vang */
        px[i] = th_hop(c, R, G, B);
    }
}

/* dai duong (ban 37): tan cay -> SAN HO hong / cam / tim (moi anh 1 mau); than tien: tan cay -> xanh ngoc lam huyen bi */
static void th_san_ho_vat(uint32_t *px, int w, int h, int than_tien) {
    int tong = (int)(((unsigned)w * 17u + (unsigned)h * 29u) % 3u);
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        if (!th_la_xanh(r, g, b)) continue;
        int mn = r < b ? r : b, lum = (r * 77 + g * 150 + b * 29) >> 8;
        if (lum > 170 && g - mn < 44) continue;
        int t = lum < 30 ? 0 : lum > 220 ? 190 : lum - 30;
        int R, G, B;
        if (than_tien) { R = 20 + t * 90 / 190; G = 70 + t * 170 / 190; B = 90 + t * 150 / 190; }
        else if (tong == 0) { R = 150 + t * 105 / 190; G = 50 + t * 110 / 190; B = 80 + t * 100 / 190; }        /* hong san ho */
        else if (tong == 1) { R = 170 + t * 85 / 190; G = 80 + t * 110 / 190; B = 40 + t * 60 / 190; }         /* cam */
        else { R = 100 + t * 110 / 190; G = 50 + t * 100 / 190; B = 150 + t * 105 / 190; }                    /* tim */
        px[i] = th_hop(c, R, G, B);
    }
}

/* hoa anh dao (ban 37): tan la xanh cua cay / bui -> hong anh dao (giu khoi sang toi theo do sang goc), mai / tuong xanh nhat giu nguyen */
static const int TH_ANH_DAO[5][4] = {{0, 120, 50, 80}, {70, 196, 96, 130}, {140, 238, 150, 178}, {200, 255, 196, 214}, {256, 255, 232, 240}};
static void th_anh_dao_vat(uint32_t *px, int w, int h) {
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        if (!th_la_xanh(r, g, b)) continue;
        int L = (r * 77 + g * 150 + b * 29) >> 8, R, G, B;
        int mn = r < b ? r : b;
        if (L > 170 && g - mn < 44) continue;               /* xanh nhat it mau (mai ton, son tuong): khong phai la */
        int t = (L - 24) * 256 / 190;
        th_ramp(TH_ANH_DAO, 5, t < 0 ? 0 : t > 256 ? 256 : t, &R, &G, &B);
        px[i] = th_hop(c, R, G, B);
    }
}

/* co hon (ban 35): vat the ban do (cay, nha, cot den...) nhuom do sam nhung giu mot phan mau goc de con nhan ra */
static void th_cohon(uint32_t *px, int w, int h) {
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        int lum = (r * 77 + g * 150 + b * 29) >> 8;
        int R = 30 + lum * 210 / 255, G = 8 + lum * 70 / 255, B = 12 + lum * 60 / 255;
        r = (R * 150 + r * 106) >> 8;
        g = (G * 150 + g * 106 * 2 / 3) >> 8;
        b = (B * 150 + b * 106 * 2 / 3) >> 8;
        px[i] = (c & 0xFF000000u) | ((uint32_t)(r > 255 ? 255 : r) << 16) | ((uint32_t)(g > 255 ? 255 : g) << 8) | (uint32_t)(b > 255 ? 255 : b);
    }
}

/* tuyet dong tren dinh vat the: diem dac ma phia tren (cach 1 doan) la trong suot -> to trang, mem dan xuong duoi */
static void th_snowcap(uint32_t *px, int w, int h, int k) {
    if (w < 8 * k || h < 8 * k) return;
    int day = 3 * k;                            /* do day lop tuyet (ban 36: 2,5 -> 3 diem logic) */
    for (int x = 0; x < w; x++) {
        int trong = day + 1;                    /* so diem lien tiep phia tren la trong suot (tinh ca ngoai anh? khong: bien = than) */
        trong = 0;
        for (int y = 0; y < h; y++) {
            uint32_t c = px[(size_t)y * w + x];
            int a = c >> 24;
            if (a < 128) {
                trong++;
                continue;
            }
            if (trong > 0 && y > 0) {
                /* gap mep tren cua 1 khoi: to trang 'day' diem (giam dan), can khoang trong phia tren du rong */
                int rong = trong >= 2 * k ? day : 0;
                for (int j = 0; j < rong && y + j < h; j++) {
                    uint32_t v = px[(size_t)(y + j) * w + x];
                    if ((v >> 24) < 128) break;
                    /* tren trang, xuong day lop nga xanh lanh (tuyet co khoi) */
                    int t = 240 - j * 120 / day;
                    int sr = 250 - j * 30 / day, sg = 252 - j * 20 / day, sb = 255 - j * 6 / day;
                    int r = (v >> 16) & 255, g = (v >> 8) & 255, b = v & 255;
                    r += (sr - r) * t / 256;
                    g += (sg - g) * t / 256;
                    b += (sb - b) * t / 256;
                    px[(size_t)(y + j) * w + x] = (v & 0xFF000000u) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
                }
            }
            trong = 0;
        }
    }
}

/* Halloween - tan cay / bui cay cua ban do: xanh la -> la thu (do nau -> cam -> vang theo do sang) */
static void th_autumn(uint32_t *px, int w, int h) {
    size_t n = (size_t)w * h;
    for (size_t i = 0; i < n; i++) {
        uint32_t c = px[i];
        if ((c >> 24) == 0) continue;
        int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
        if (g < r + 14 || g < b + 14) continue;                 /* chi mau xanh la ro rang */
        int lum = (r * 77 + g * 150 + b * 29) >> 8;
        int R, G, B;
        if (lum < 90) {                                         /* toi: nau do */
            R = 70 + lum * 110 / 90;
            G = 20 + lum * 50 / 90;
            B = 14 + lum * 12 / 90;
        } else if (lum < 170) {                                 /* giua: cam */
            int t = lum - 90;
            R = 180 + t * 64 / 80;
            G = 70 + t * 70 / 80;
            B = 26 + t * 10 / 80;
        } else {                                                /* sang: vang */
            int t = lum - 170;
            if (t > 85) t = 85;
            R = 244 + t * 11 / 85;
            G = 140 + t * 84 / 85;
            B = 36 + t * 50 / 85;
        }
        px[i] = (c & 0xFF000000u) | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
    }
}
