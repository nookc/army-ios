/*
 * tieng.c - loa mic (noi chuyen bang giong) cua Chien Truong Sinh Ton. Gop vao cuoi io.c nen khong phai them tep vao cac kich ban dung app.
 *
 *   mic cua may -> j2n_mic_dua() -> [vong mau] -> loc tram, chan vong, nhan biet co tieng, chinh do to -> nen ADPCM 4 bit -> goi 324 byte -> Java
 *   Java -> goi cua tung nguoi -> [hang goi] -> dem chong giat, giai nen, che cho mat, tron toi da 4 nguoi -> j2n_loa_lay() -> loa cua may
 *
 * Luong:
 *   - luong mic cua he thong: chi goi j2n_mic_dua (chep mau vao vong, khong khoa, khong cap phat)
 *   - luong loa cua he thong: chi goi j2n_loa_lay (moi trang thai nguoi noi la cua rieng luong nay, khong khoa)
 *   - luong Java: tg_doc / tg_ghi / tg_lenh (co khoa tg_mu)
 * Ca ba khong dung bo nho cua GC (luong he thong khong dang ky voi GC).
 * Rieng tu: tieng chi nam trong RAM vai giay, khong ghi tep, khong ghi nhat ky ; tat mic la xoa trang vong mau.
 */

#define TG_KHUNG 640            /* 40 ms o 16 kHz */
#define TG_K10 160              /* 10 ms */
#define TG_GOI 324              /* 2 byte mau dau, 1 byte buoc, 1 byte do to, 320 byte ADPCM */
#define TG_NGUOI 4              /* tron toi da 4 nguoi noi cung luc */
#define TG_HANG 64              /* hang goi giua luong mang va luong loa (luy thua 2) */
#define TG_VONG 16384           /* vong mau mic: 1 giay (luy thua 2) */
#define TG_CHO 26               /* moi nguoi giu toi da 26 goi (1 giay) */
#define TG_DEM_IT 80            /* dem chong giat it nhat / nhieu nhat (ms) */
#define TG_DEM_NHIEU 320
#define TG_NOI_THEM 8           /* im 8 goi (0,32 giay) moi coi la het cau */

/* co trong goi */
#define TG_CO_DAU 1             /* goi dau cua mot luot noi */
#define TG_CO_CUOI 2            /* goi cuoi */

#ifndef TG_NAY
#define TG_NAY() net_now_ms()
#endif
#ifndef TG_DO                   /* chi ban thu dem so lan che / rut / bo goi */
#define TG_DO(x)
#endif

static const int16_t tg_buoc[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
    1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132,
    7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int8_t tg_doi[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

static float tg_can2(float x) { return x > 0 ? __builtin_sqrtf(x) : 0; }

/* ============================================================ nen / giai nen (IMA ADPCM 4 bit, moi goi giai duoc rieng) */
#ifndef TG_BAC
#define TG_BAC 8                /* bac bo loc nan nhieu theo pho giong noi */
#endif
#ifndef TG_GAMA
#define TG_GAMA 0.66f
#endif
typedef struct tg_nen_tt {
    int pred, idx;
    float e[TG_BAC];            /* sai so cac mau truoc: nan nhieu cho nup duoi giong noi (cho nao giong to thi nhieu to hon mot chut) */
} tg_nen_tt;

#define TG_DUONG 4              /* so duong giu lai khi tim cach nen tot nhat */

/* he so du doan cua khung (tu tuong quan + Levinson), da nhan gama^k */
static void tg_pho(const int16_t *x, float *c) {
    float r[TG_BAC + 1], a[TG_BAC + 1] = {1}, t[TG_BAC + 1];
    for (int k = 0; k <= TG_BAC; k++) {
        float s = 0;
        for (int i = k; i < TG_KHUNG; i++) s += (float)x[i] * x[i - k];
        r[k] = s;
    }
    r[0] = r[0] * 1.0005f + 100;
    float loi = r[0];
    for (int k = 1; k <= TG_BAC; k++) a[k] = 0;
    for (int k = 1; k <= TG_BAC; k++) {
        float v = r[k];
        for (int i = 1; i < k; i++) v += a[i] * r[k - i];
        v = -v / loi;
        for (int i = 1; i < k; i++) t[i] = a[i] + v * a[k - i];
        for (int i = 1; i < k; i++) a[i] = t[i];
        a[k] = v;
        loi *= 1 - v * v;
        if (loi < 1) break;
    }
    float g = 1;
    for (int k = 1; k <= TG_BAC; k++) {
        g *= TG_GAMA;
        c[k - 1] = -a[k] * g;
    }
}

static void tg_nen(tg_nen_tt *s, const int16_t *x, uint8_t *g, int to) {
    typedef struct { int pred, idx; float e, loi; } duong;
    static uint8_t nib[TG_KHUNG][TG_DUONG], cha[TG_KHUNG][TG_DUONG];
    duong a[TG_DUONG], b[TG_DUONG];
    float le[TG_DUONG][TG_BAC], lm[TG_DUONG][TG_BAC], c[TG_BAC];
    int na = 1;
    tg_pho(x, c);
    a[0].pred = s->pred;
    a[0].idx = s->idx;
    a[0].loi = 0;
    memcpy(le[0], s->e, sizeof le[0]);
    g[0] = (uint8_t)(s->pred & 255);
    g[1] = (uint8_t)((s->pred >> 8) & 255);
    g[2] = (uint8_t)s->idx;
    g[3] = (uint8_t)(to < 0 ? 0 : to > 255 ? 255 : to);
    for (int n = 0; n < TG_KHUNG; n++) {
        int nb = 0;
        for (int k = 0; k < na; k++) {
            const duong *p = &a[k];
            float nh = 0;
            for (int i = 0; i < TG_BAC; i++) nh += c[i] * le[k][i];
            nh = nh > 1500 ? 1500 : nh < -1500 ? -1500 : nh;
            float u = (float)x[n] + nh, d = u - (float)p->pred;
            int st = tg_buoc[p->idx], dau = d < 0;
            if (dau) d = -d;
            int m0 = (int)(d * 4.0f / (float)st);
            if (m0 > 7) m0 = 7;
            for (int e = 0; e < 3; e++) {
                int m = e == 0 ? m0 : e == 1 ? m0 + 1 : m0 - 1;
                if (m < 0 || m > 7) continue;
                int dl = st >> 3;
                if (m & 4) dl += st;
                if (m & 2) dl += st >> 1;
                if (m & 1) dl += st >> 2;
                int np = dau ? p->pred - dl : p->pred + dl;
                np = np > 32767 ? 32767 : np < -32768 ? -32768 : np;
                int ni = p->idx + tg_doi[m];
                ni = ni < 0 ? 0 : ni > 88 ? 88 : ni;
                float q = (float)np - u, loi = p->loi + q * q;
                int j = 0;
                while (j < nb && !(b[j].pred == np && b[j].idx == ni)) j++;      /* cung trang thai: giu duong it loi hon */
                if (j < nb) {
                    if (b[j].loi <= loi) continue;
                    for (; j + 1 < nb; j++) {
                        b[j] = b[j + 1];
                        nib[n][j] = nib[n][j + 1];
                        cha[n][j] = cha[n][j + 1];
                    }
                    nb--;
                } else if (nb == TG_DUONG && b[nb - 1].loi <= loi) {
                    continue;
                }
                int v = nb < TG_DUONG ? nb++ : TG_DUONG - 1;
                while (v > 0 && b[v - 1].loi > loi) {
                    b[v] = b[v - 1];
                    nib[n][v] = nib[n][v - 1];
                    cha[n][v] = cha[n][v - 1];
                    v--;
                }
                b[v].pred = np;
                b[v].idx = ni;
                b[v].e = (float)(np - x[n]);
                b[v].loi = loi;
                nib[n][v] = (uint8_t)(m | (dau ? 8 : 0));
                cha[n][v] = (uint8_t)k;
            }
        }
        for (int k = 0; k < nb; k++) {
            lm[k][0] = b[k].e;
            memcpy(lm[k] + 1, le[cha[n][k]], sizeof(float) * (TG_BAC - 1));
        }
        memcpy(le, lm, sizeof(float) * TG_BAC * (size_t)nb);
        memcpy(a, b, sizeof(duong) * (size_t)nb);
        na = nb;
    }
    s->pred = a[0].pred;
    s->idx = a[0].idx;
    memcpy(s->e, le[0], sizeof le[0]);
    int k = 0;
    for (int n = TG_KHUNG - 1; n >= 0; n--) {
        uint8_t v = nib[n][k];
        if (n & 1) g[4 + (n >> 1)] = (uint8_t)(v << 4);
        else g[4 + (n >> 1)] |= v;
        k = cha[n][k];
    }
}

static void tg_giai(const uint8_t *g, int16_t *o) {
    int pred = (int16_t)(g[0] | (g[1] << 8)), idx = g[2] > 88 ? 88 : g[2];
    for (int n = 0; n < TG_KHUNG; n++) {
        int v = n & 1 ? g[4 + (n >> 1)] >> 4 : g[4 + (n >> 1)] & 15, st = tg_buoc[idx], dl = st >> 3;
        if (v & 4) dl += st;
        if (v & 2) dl += st >> 1;
        if (v & 1) dl += st >> 2;
        pred = v & 8 ? pred - dl : pred + dl;
        pred = pred > 32767 ? 32767 : pred < -32768 ? -32768 : pred;
        idx += tg_doi[v & 7];
        idx = idx < 0 ? 0 : idx > 88 ? 88 : idx;
        o[n] = (int16_t)pred;
    }
}

/* ============================================================ mic */
static pthread_mutex_t tg_mu = PTHREAD_MUTEX_INITIALIZER;
static int tg_co;                                   /* J2N_LM_* cua nen tang */
static void (*tg_mo_loa)(int);
static void (*tg_mo_mic)(int);

static int16_t tg_vong[TG_VONG];
static uint32_t tg_vg, tg_vd;                       /* ghi (luong mic), doc (luong Java) */
static uint32_t tg_vx[TG_VONG / 32];                 /* luc thu 32 mau nay loa da phat toi mau nao */
static int tg_thu;                                  /* 1 = nguoi choi dang bat mic: chi luc nay mau moi duoc nhan */
static int tg_mic_tt;                               /* J2N_MIC_* */
static int tg_micTo;                                /* do to cua minh 0..100, 0 khi khong noi */
static int64_t tg_micLuc;

/* tieng vua dua ra loa: de khu vong tu loa vao mic. 1 giay (luy thua 2) */
#define TG_XA 16384
static int16_t tg_xa[TG_XA];
static uint32_t tg_xaN;                             /* tong so mau da dua ra loa */

static struct {
    float x1, x2, y1, y2;                           /* loc thong cao */
    float muot, sanK[8], san;                       /* nen on */
    int sanN, sanO;
    float agc, gc;                                  /* chinh do to, he so cuoi khoi truoc */
    int noi, vua;                                   /* con bao nhieu goi moi coi la im ; diem tich luy de bat dau */
    tg_nen_tt nen;
    uint8_t seq;
    uint8_t truoc[2][TG_GOI];                       /* hai goi ngay truoc luc bat dau noi: khong cut dau chu */
    int nTruoc;
    uint8_t ra[8][TG_GOI + 2];                      /* goi cho Java lay */
    int rg, rd;
} tgm;

/* ------------------------------------------------------------ khu vong (tieng nguoi khac tu loa lot vao mic)
 * iPhone va hau het may Android da tu khu vong: khi do doan nay khong tim thay vong va khong dung toi tieng noi. May nao khong co thi:
 *   1) so dang song cua mic voi tieng vua dua ra loa o moi do tre 0..320 ms ; giong nhau ro va dung yen o mot do tre = co vong
 *   2) loc thich nghi (NLMS, 32 ms) uoc tieng vong roi tru di ; phan con sot lai thi ha nho khi minh khong noi. Hai bo loc: mot bo hoc lien tuc, mot bo
 *      dung that ; bo hoc chi thay bo dung khi no tru tot hon ro rang, nen luc minh noi chen vao bo dung khong bi hong */
#define TG_TRE 1280                                 /* so do tre xet, moi buoc 4 mau (0,25 ms) */
#define TG_TAP 512
static struct {
    int32_t moc;                                    /* mau loa = mau mic + moc */
    int coMoc, lech;
    float c[TG_TRE], ef[TG_TRE], em;                /* tuong quan, nang luong loa, nang luong mic (nho dan) */
    float dm, df;                                   /* mau truoc (loc sai phan) */
    int l, ben, yeu, khoa;                          /* do tre tot nhat, so khung dung yen, so khung yeu, do tre da khoa (-1 = khong co vong) */
    float w[TG_TAP], h[TG_TAP], ro;                 /* bo loc dang dung, bo loc dang hoc ; phan vong con sot sau khi tru */
    int hon, kem;                                   /* so khoi lien tiep bo hoc tot hon / kem hon */
} tgv;

static void tg_vong_lai(void) {
    memset(&tgv, 0, sizeof tgv);
    tgv.khoa = tgv.l = -1;
    tgv.ro = 0.3f;
}

static float tg_nhan8(const float *a, const float *b, int n) {
    float s[8] = {0};
    for (int i = 0; i < n; i += 8) for (int j = 0; j < 8; j++) s[j] += a[i + j] * b[i + j];
    return s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];
}

/* y = 1 khung mic (sua tai cho) bat dau o mau n0, gm[4] = he so ha phan sot cho tung 10 ms. xb = moc loa cua mau dau va mau cuoi khung */
static void tg_khu_vong(float *y, uint32_t n0, uint32_t xb, float *gm) {
    static float f[TG_TRE + 160 + 1], m[160], x[TG_TAP + TG_KHUNG + 16];
    uint32_t xn = __atomic_load_n(&tg_xaN, __ATOMIC_ACQUIRE);
    int32_t mo = (int32_t)(xb - n0);
    if (!tgv.coMoc) {
        tgv.moc = mo;
        tgv.coMoc = 1;
    } else if (mo - tgv.moc > 1600 || mo - tgv.moc < -1600) {
        if (++tgv.lech > 8) tg_vong_lai();          /* loa hoac mic vua dung mot luc: do lai tu dau */
        return;
    } else {
        tgv.lech = 0;
    }
    uint32_t d = n0 + (uint32_t)tgv.moc;            /* mau loa ung voi mau dau khung */
#define TG_X(i) ((int32_t)(xn - (i)) > 0 && (int32_t)(xn - (i)) < TG_XA - 1000 ? tg_xa[(i) & (TG_XA - 1)] : 0)
    /* loa co dang phat gi trong 0,36 giay qua khong */
    float nl = 0;
    for (int i = -TG_TRE; i < 160; i += 4) {
        float v = TG_X(d + (uint32_t)(i * 4));
        nl += v * v;
    }
    if (nl / 360 < 150 * 150) return;
    float tr = tgv.df;
    for (int i = 0; i <= TG_TRE + 160; i++) {
        uint32_t k = d + (uint32_t)((i - 1 - TG_TRE) * 4);
        float v = (float)(TG_X(k) + TG_X(k + 1) + TG_X(k + 2) + TG_X(k + 3)) * 0.25f;
        f[i] = v - 0.9f * tr;
        tr = v;
    }
    float em = 0;
    for (int i = 0; i < 160; i++) {
        float v = (y[i * 4] + y[i * 4 + 1] + y[i * 4 + 2] + y[i * 4 + 3]) * 0.25f;
        m[i] = v - 0.9f * tgv.dm;
        tgv.dm = v;
        em += m[i] * m[i];
    }
    tgv.em = tgv.em * 0.95f + em;
    float s = 0, tot = 0;
    int vt = -1;
    for (int i = 0; i < 160; i++) s += f[1 + TG_TRE + i] * f[1 + TG_TRE + i];
    for (int l = 0; l < TG_TRE; l++) {              /* f + 1 + TG_TRE - l: tieng loa som hon l buoc */
        const float *p = f + 1 + TG_TRE - l;
        if (l > 0) s += p[0] * p[0] - p[160] * p[160];
        tgv.ef[l] = tgv.ef[l] * 0.95f + (s > 0 ? s : 0);
        tgv.c[l] = tgv.c[l] * 0.95f + tg_nhan8(m, p, 160);
        float v = tgv.c[l] < 0 ? -tgv.c[l] : tgv.c[l], r = v * v / (tgv.ef[l] * tgv.em + 1000);
        if (r > tot) {
            tot = r;
            vt = l;
        }
    }
    if (tot > 0.2f && vt >= tgv.l - 2 && vt <= tgv.l + 2) tgv.ben++;
    else tgv.ben = 0;
    tgv.l = vt;
    if (tgv.ben >= 6 && (tgv.khoa < 0 || vt < tgv.khoa - 8 || vt > tgv.khoa + 60)) {
        tgv.khoa = vt;
        tgv.ro = 0.5f;
        tgv.hon = tgv.kem = 0;
        memset(tgv.w, 0, sizeof tgv.w);
        memset(tgv.h, 0, sizeof tgv.h);
    }
    if (tgv.khoa < 0) return;
    if (tot < 0.02f) {                              /* lau khong thay vong (vua cam tai nghe): thoi */
        if (++tgv.yeu > 100) tgv.khoa = -1;
    } else {
        tgv.yeu = 0;
    }
    /* tru vong: x[i] xep nguoc thoi gian khong tien cho nhan8 -> bo loc w[k] ung voi mau loa thu k ke tu cu nhat */
    uint32_t dau = d - (uint32_t)(tgv.khoa * 4) + 40 - TG_TAP + 1;
    for (int i = 0; i < TG_TAP + TG_KHUNG; i++) x[i] = (float)TG_X(dau + (uint32_t)i);
    float nx = 1000;
    for (int i = 0; i < TG_TAP; i++) nx += x[i] * x[i];
    for (int b = 0; b < 4; b++) {
        float eV = 1, eS = 1, eH = 1;
        for (int i = b * TG_K10; i < (b + 1) * TG_K10; i++) {
            const float *p = x + i;
            float v = tg_nhan8(tgv.w, p, TG_TAP), sai = y[i] - v, sh = y[i] - tg_nhan8(tgv.h, p, TG_TAP), k = 0.4f * sh / (nx + 160000);
            eV += v * v;
            eS += sai * sai;
            eH += sh * sh;
            for (int j = 0; j < TG_TAP; j++) tgv.h[j] += k * p[j];
            nx += p[TG_TAP] * p[TG_TAP] - p[0] * p[0];
            y[i] = sai;
        }
        tgv.hon = eH < eS * 0.8f ? tgv.hon + 1 : 0;
        tgv.kem = eH > eS * 2 ? tgv.kem + 1 : 0;
        if (tgv.hon >= 3) {
            memcpy(tgv.w, tgv.h, sizeof tgv.w);
            tgv.hon = 0;
        } else if (tgv.kem >= 8) {
            memcpy(tgv.h, tgv.w, sizeof tgv.h);
            tgv.kem = 0;
        }
        float ti = eS / eV, g = 1;                  /* con sot bao nhieu so voi vong uoc duoc ; minh noi chen vao thi ti lon: khong tinh */
        if (eV > 160 * 400 && ti < 1) tgv.ro += (ti - tgv.ro) * 0.06f;
        if (tgv.ro < 0.4f) g = 1 - 3.0f * (tgv.ro + 0.01f) * eV / eS;          /* bo loc chua chac tay thi khong ha gi ca */
        gm[b] = g < 0.3f ? 0 : g;
    }
#undef TG_X
}

static void tg_mic_lai(void) {                      /* goi khi dang giu tg_mu */
    memset(&tgm, 0, sizeof tgm);
    tgm.san = 1e9f;
    for (int i = 0; i < 8; i++) tgm.sanK[i] = 1e9f;
    tgm.agc = 1;
    tgm.gc = 1;
    tg_vong_lai();
    memset(tg_vong, 0, sizeof tg_vong);
    __atomic_store_n(&tg_vd, __atomic_load_n(&tg_vg, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);
}

void j2n_mic_dua(const int16_t *pcm, int n) {
    static int ban;
    if (!pcm || n <= 0 || !__atomic_load_n(&tg_thu, __ATOMIC_ACQUIRE) || __atomic_exchange_n(&ban, 1, __ATOMIC_ACQUIRE)) return;
    uint32_t g = __atomic_load_n(&tg_vg, __ATOMIC_RELAXED), d = __atomic_load_n(&tg_vd, __ATOMIC_ACQUIRE);
    int con = TG_VONG - (int)(g - d);
    if (n > con) n = con;                           /* game ket lau: bo phan khong chua noi */
    uint32_t xn = __atomic_load_n(&tg_xaN, __ATOMIC_RELAXED);
    for (int i = 0; i < n; i++) {
        uint32_t c = g + (uint32_t)i;
        tg_vong[c & (TG_VONG - 1)] = pcm[i];
        if ((c & 31) == 0) tg_vx[(c & (TG_VONG - 1)) >> 5] = xn;
    }
    __atomic_store_n(&tg_vg, g + (uint32_t)n, __ATOMIC_RELEASE);
    __atomic_store_n(&ban, 0, __ATOMIC_RELEASE);
}

void j2n_mic_tt(int tt) {
    if (tt > 0 && !__atomic_load_n(&tg_thu, __ATOMIC_ACQUIRE)) return;     /* nguoi choi da tat trong luc may dang hoi quyen */
    if (tt <= 0) {
        __atomic_store_n(&tg_thu, 0, __ATOMIC_RELEASE);
        __atomic_store_n(&tg_micTo, 0, __ATOMIC_RELAXED);
    }
    __atomic_store_n(&tg_mic_tt, tt, __ATOMIC_RELEASE);
}

static void tg_xep_ra(const uint8_t *goi, int co) {
    if (tgm.rg - tgm.rd >= 8) tgm.rd++;             /* Java khong lay kip: bo goi cu nhat */
    uint8_t *r = tgm.ra[tgm.rg++ & 7];
    r[0] = tgm.seq++;
    r[1] = (uint8_t)co;
    memcpy(r + 2, goi, TG_GOI);
}

static int tg_db(float rms) {                       /* do to -> 0..100 (-50 dB .. -10 dB) */
    int v = 0;
    float k = 104;                                  /* -50 dBFS */
    while (v < 100 && rms > k) {
        k *= 1.0471f;                               /* 0,4 dB moi nac */
        v++;
    }
    return v;
}

/* 1 khung 40 ms cua mic: du tieng thi nen va xep vao hang ra */
static void tg_mic_khung(const int16_t *vao, uint32_t n0, uint32_t xb) {
    float y[TG_KHUNG], e[4], gm[4];
    int16_t o[TG_KHUNG];
    /* thong cao 110 Hz (Butterworth bac 2, 16 kHz): bo tieng u, hoi tho */
    float x1 = tgm.x1, x2 = tgm.x2, y1 = tgm.y1, y2 = tgm.y2;
    for (int i = 0; i < TG_KHUNG; i++) {
        float x0 = vao[i], v = 0.969925f * x0 - 1.939850f * x1 + 0.969925f * x2 + 1.938945f * y1 - 0.940754f * y2;
        x2 = x1;
        x1 = x0;
        y2 = y1;
        y1 = v;
        y[i] = v;
    }
    tgm.x1 = x1;
    tgm.x2 = x2;
    tgm.y1 = y1;
    tgm.y2 = y2;
    for (int b = 0; b < 4; b++) gm[b] = 1;
    tg_khu_vong(y, n0, xb, gm);
    int to = 0, toNhe = 0;
    float dinh = 1, nlt = 0;
    for (int b = 0; b < 4; b++) {
        const float *p = y + b * TG_K10;
        float s = 0, m = 0;
        for (int i = 0; i < TG_K10; i++) {
            float a = p[i] < 0 ? -p[i] : p[i];
            s += p[i] * p[i];
            if (a > m) m = a;
        }
        s /= TG_K10;
        TG_DO(cam += gm[b] < 0.5f && s > 90000);
        if (gm[b] < 1) {
            s *= gm[b] * gm[b];
            m *= gm[b];
        }
        e[b] = s;
        if (m > dinh) dinh = m;
        /* nen on: nho nhat trong 1,6 giay gan day */
        tgm.muot = tgm.muot == 0 ? s : tgm.muot * 0.7f + s * 0.3f;
        if (tgm.muot < tgm.sanK[tgm.sanO]) tgm.sanK[tgm.sanO] = tgm.muot;
        if (++tgm.sanN >= 20) {
            tgm.sanN = 0;
            float n = 1e9f;
            for (int k = 0; k < 8; k++) if (tgm.sanK[k] < n) n = tgm.sanK[k];
            tgm.san = n;
            tgm.sanO = (tgm.sanO + 1) & 7;
            tgm.sanK[tgm.sanO] = 1e9f;
        }
        float san = tgm.san > 1e8f ? tgm.sanK[0] : tgm.san;
        if (san < 60) san = 60;
        if (s > san * 9 && s > 5200) {              /* tren nen on 9,5 dB va tren -53 dBFS */
            to++;
            nlt += s;
        } else if (s > san * 4 && s > 2600) {
            toNhe++;
        }
    }
    tgm.vua = tgm.vua / 2 + to;
    int dang = tgm.noi > 0, batDau = 0;
    if (!dang) {
        if (to >= 2 || tgm.vua >= 2) {
            batDau = 1;
            tgm.noi = TG_NOI_THEM;
        }
    } else if (to > 0 || toNhe >= 2) {
        tgm.noi = TG_NOI_THEM;
    } else {
        tgm.noi--;
    }
    /* do to: keo dan ve -20 dBFS, tieng to thi ha nhanh */
    if (to > 0) {
        float muon = 3300.0f / tg_can2(nlt / to);
        muon = muon > 5 ? 5 : muon < 0.35f ? 0.35f : muon;
        tgm.agc += (muon - tgm.agc) * (muon < tgm.agc ? 0.25f : 0.05f);
    }
    float tong = 0;
    for (int b = 0; b < 4; b++) {
        float san = tgm.san > 1e8f ? 60 : tgm.san < 60 ? 60 : tgm.san;
        float g = tgm.agc * (gm[b] < 1 ? gm[b] : e[b] > san * 4 ? 1.0f : 0.6f);
        if (dinh * g > 29000) g = 29000 / dinh;
        float g0 = tgm.gc;
        for (int i = 0; i < TG_K10; i++) {
            float v = y[b * TG_K10 + i] * (g0 + (g - g0) * (float)(i + 1) / TG_K10);
            v = v > 32000 ? 32000 : v < -32000 ? -32000 : v;
            o[b * TG_K10 + i] = (int16_t)(v < 0 ? v - 0.5f : v + 0.5f);
            tong += v * v;
        }
        tgm.gc = g;
    }
    float rms = tg_can2(tong / TG_KHUNG);
    int muc = tg_db(rms);
    uint8_t goi[TG_GOI];
    tg_nen(&tgm.nen, o, goi, muc);
    if (batDau) {
        int co = TG_CO_DAU;
        for (int i = 0; i < tgm.nTruoc; i++) {
            tg_xep_ra(tgm.truoc[i], co);
            co = 0;
        }
        tg_xep_ra(goi, co);
        tgm.nTruoc = 0;
    } else if (dang) {
        tg_xep_ra(goi, tgm.noi == 0 ? TG_CO_CUOI : 0);
    } else {                                        /* im: chi nho 2 goi gan nhat */
        if (tgm.nTruoc == 2) {
            memcpy(tgm.truoc[0], tgm.truoc[1], TG_GOI);
            tgm.nTruoc = 1;
        }
        memcpy(tgm.truoc[tgm.nTruoc++], goi, TG_GOI);
    }
    __atomic_store_n(&tg_micTo, tgm.noi > 0 && to + toNhe > 0 ? muc : 0, __ATOMIC_RELAXED);
    if (tgm.noi > 0) __atomic_store_n(&tg_micLuc, TG_NAY(), __ATOMIC_RELAXED);
}

/* lay 1 goi da nen cua minh: [seq][co][324 byte] ; tra ve so byte hoac 0 */
static int tg_mic_lay(uint8_t *b) {
    int r = 0;
    pthread_mutex_lock(&tg_mu);
    if (__atomic_load_n(&tg_thu, __ATOMIC_ACQUIRE)) {
        uint32_t g = __atomic_load_n(&tg_vg, __ATOMIC_ACQUIRE), d = tg_vd;
        if (g - d > 16 * 480) {                     /* game vua dung hinh lau: bo phan cu, chi giu 120 ms moi nhat */
            d = g - 16 * 120;
            tgm.noi = 0;
            tgm.nTruoc = 0;
        }
        while (g - d >= TG_KHUNG && tgm.rg - tgm.rd < 6) {
            int16_t k[TG_KHUNG];
            uint32_t xb = tg_vx[((d + 31) & (TG_VONG - 1)) >> 5];
            for (int i = 0; i < TG_KHUNG; i++) k[i] = tg_vong[(d + (uint32_t)i) & (TG_VONG - 1)];
            tg_mic_khung(k, d, xb);
            d += TG_KHUNG;
        }
        __atomic_store_n(&tg_vd, d, __ATOMIC_RELEASE);
        if (tgm.rg > tgm.rd) {
            memcpy(b, tgm.ra[tgm.rd++ & 7], TG_GOI + 2);
            r = TG_GOI + 2;
        }
    }
    pthread_mutex_unlock(&tg_mu);
    return r;
}

/* ============================================================ loa: moi thu duoi day la cua luong loa */
typedef struct tg_goi {
    int32_t id;
    uint8_t seq, co, uu;
    int64_t luc;
    uint8_t d[TG_GOI];
} tg_goi;

static tg_goi tg_h[TG_HANG];
static uint32_t tg_hg, tg_hd;                       /* ghi (luong mang, giu tg_mu), doc (luong loa) */
static uint32_t tg_xoa;                             /* tang 1 = luong loa bo het tieng dang co */

#define TG_SU 640                                   /* giu lai 40 ms vua phat (de che cho mat) */
#define TG_P (TG_KHUNG * 4)
typedef struct tg_nguoi {
    int32_t id;
    int co, uu, phat, het;                          /* giu cho ; uu tien (cung doi) ; dang phat ; goi vua mo la goi cuoi cau */
    struct { uint8_t seq, co, d[TG_GOI]; } q[TG_CHO];
    int qd, qn;
    uint8_t seq, nhan;                              /* goi se mo tiep ; goi vua nhan */
    int64_t nen, cuoi;                              /* moc gio cua goi so 0 trong luot ; lan cuoi co goi */
    int k;                                          /* so goi da nhan trong luot */
    float dinh;                                     /* do giat mang gan day (ms) */
    int dich;                                       /* dem muc tieu (ms) */
    int16_t b[TG_SU + TG_P];                        /* 40 ms vua phat, roi toi cac mau cho phat */
    int np;                                         /* so mau cho phat */
    int che, lag;                                   /* so mau che lien tiep ; chu ky giong luc bat dau che */
    int it, itN, nhanh;                             /* dem it nhat trong nua giay qua ; so lan rut ngan (am: keo dai) con lai */
    int moi;                                        /* vua bat dau: to dan 10 ms */
    float muc;
} tg_nguoi;

static tg_nguoi tgn[TG_NGUOI];
static int16_t tg_kh[TG_K10];
static int tg_kc;
static uint32_t tg_daXoa;
static float tg_gt = 1;                             /* ha chung khi nhieu nguoi noi to cung luc */
static int32_t tg_hienId[TG_NGUOI];                 /* cho giao dien: ai dang noi, to bao nhieu */
static int tg_hienMuc[TG_NGUOI];
static int64_t tg_loaLuc;                           /* lan cuoi co tieng / co goi */

static int tg_dem_ms(const tg_nguoi *p) { return (p->qn * TG_KHUNG + p->np) / 16; }

static void tg_nguoi_moi(tg_nguoi *p, int32_t id) {
    memset(p, 0, sizeof *p);
    p->id = id;
    p->co = 1;
    p->dinh = 60;
    p->dich = 100;
}

static float tg_khop(const int16_t *a, const int16_t *b, int n) {
    float s = 0, x = 1, y = 1;
    for (int i = 0; i < n; i += 2) {
        s += (float)a[i] * b[i];
        x += (float)a[i] * a[i];
        y += (float)b[i] * b[i];
    }
    return s <= 0 ? 0 : s / tg_can2(x * y);
}

/* chu ky giong (2,5 .. 15 ms) cua doan ket thuc o e */
static int tg_chu_ky(const int16_t *e) {
    int tot = 160;
    float d = 0;
    for (int l = 40; l <= 240; l++) {
        float v = tg_khop(e - 240, e - 240 - l, 240);
        if (v > d + 0.01f) {
            d = v;
            tot = l;
        }
    }
    return tot;
}

/* them n mau che vao cuoi cho phat: lap lai chu ky giong cuoi, nho dan, 80 ms thi tat han */
static void tg_che(tg_nguoi *p, int n) {
    int16_t *e = p->b + TG_SU + p->np;
    if (p->che == 0) p->lag = tg_chu_ky(e);
    TG_DO(che += n);
    float g = p->che < 160 ? 0.97f : 1.0f - 0.0026f * (float)p->lag;      /* 80 ms: con khoang -28 dB */
    int tat = p->che + n >= 1280;
    for (int i = 0; i < n; i++) {
        float v = (float)e[i - p->lag] * g;
        if (tat) v *= 1.0f - (float)(i + 1) / (float)n;
        e[i] = (int16_t)v;
    }
    p->np += n;
    p->che += n;
}

/* giai nen goi dau hang, noi vao cuoi cho phat ; cho gay (mat goi, vua phai che) thi hoa 5 ms cho khoi lach cach */
static void tg_mo_goi(tg_nguoi *p) {
    uint8_t s = p->q[p->qd].seq, co = p->q[p->qd].co;
    int thieu = (uint8_t)(s - p->seq);
    if (thieu > 0 && thieu <= 3 && !p->moi && !(co & TG_CO_DAU) && p->che == 0 && p->np <= TG_KHUNG && tg_dem_ms(p) < p->dich + 40) {
        tg_che(p, thieu > 1 ? TG_KHUNG * 2 : TG_KHUNG);                        /* mat 1 - 3 goi: giu nhip noi bang doan che */
    }
    int16_t *e = p->b + TG_SU + p->np;
    tg_giai(p->q[p->qd].d, e);
    if (!p->moi && (p->che > 0 || (s != p->seq && !(co & TG_CO_DAU)))) {
        int l = p->che > 0 ? p->lag : tg_chu_ky(e);
        for (int i = 0; i < 80; i++) {
            float w = (float)(i + 1) / 81.0f;
            e[i] = (int16_t)((float)e[(i % l) - l] * (1 - w) + (float)e[i] * w);
        }
    }
    p->che = 0;
    p->np += TG_KHUNG;
    p->seq = (uint8_t)(s + 1);
    p->het = (co & TG_CO_CUOI) != 0;
    p->qd = (p->qd + 1) % TG_CHO;
    p->qn--;
}

/* doi do dai ma khong doi cao do: rut = bo dung 1 chu ky giong, gian = lap lai 1 chu ky. Tra ve so mau da doi (0 = cho nay khong lam duoc) */
static int tg_doi_dai(tg_nguoi *p, int gian) {
    int16_t *x = p->b + TG_SU, t[160];
    if (p->np < 160 + 240 + 160 || p->np + 240 > TG_P) return 0;
    int tot = 0;
    float d = 0, nl = 0;
    for (int i = 0; i < 400; i++) nl += (float)x[i] * x[i];
    if (nl / 400 < 90 * 90) {
        tot = 240;                                  /* dang im: doi nhieu cung khong nghe ra */
        d = 1;
    } else {
        for (int l = 40; l <= 240; l++) {
            float v = tg_khop(x, x + l, 160);
            if (v > d) {
                d = v;
                tot = l;
            }
        }
    }
    if (d < 0.5f) return 0;
    memcpy(t, x + tot, sizeof t);
    if (gian) {
        TG_DO(gian += tot);
        memmove(x + tot, x, sizeof(int16_t) * (size_t)p->np);
        for (int i = 0; i < 160; i++) {
            float w = (float)(i + 1) / 161.0f;
            x[tot + i] = (int16_t)((float)t[i] * (1 - w) + (float)x[tot + i] * w);
        }
        p->np += tot;
        return tot;
    }
    TG_DO(rut += tot);
    for (int i = 0; i < 160; i++) {
        float w = (float)(i + 1) / 161.0f;
        x[tot + i] = (int16_t)((float)x[i] * (1 - w) + (float)t[i] * w);
    }
    p->np -= tot;
    memmove(x, x + tot, sizeof(int16_t) * (size_t)p->np);
    return tot;
}

static void tg_bo_dau(tg_nguoi *p) {                /* bo goi cu nhat (p->seq giu nguyen: luc mo goi sau se thay cho gay) */
    TG_DO(bo++);
    p->qd = (p->qd + 1) % TG_CHO;
    p->qn--;
}

static void tg_luot_moi(tg_nguoi *p) {
    p->k = 0;
    p->nen = INT64_MAX;
}

static void tg_nhan_goi(const tg_goi *g) {
    tg_nguoi *p = 0, *im = 0;
    for (int i = 0; i < TG_NGUOI; i++) if (tgn[i].co && tgn[i].id == g->id) p = &tgn[i];
    if (!p) {
        for (int i = 0; i < TG_NGUOI && !p; i++) if (!tgn[i].co) p = &tgn[i];
        for (int i = 0; i < TG_NGUOI && !p; i++) {
            tg_nguoi *v = &tgn[i];
            if (!v->phat && v->qn == 0 && (!im || v->cuoi < im->cuoi)) im = v;
        }
        if (!p) p = im;
        for (int i = 0; i < TG_NGUOI && !p && g->uu; i++) if (!tgn[i].uu) p = &tgn[i];     /* dong doi noi thi nguoi la nhuong cho */
        if (!p) return;                             /* da du 4 nguoi noi */
        tg_nguoi_moi(p, g->id);
        tg_luot_moi(p);
    }
    p->uu = g->uu;
    if ((g->co & TG_CO_DAU) || g->luc - p->cuoi > 1000) tg_luot_moi(p);
    else p->k += (uint8_t)(g->seq - p->nhan - 1) & 15;      /* may chu bo bot goi thi goi nay thuoc ve gio sau hon */
    p->nhan = g->seq;
    /* do giat: goi nay toi tre bao nhieu so voi goi som nhat cua luot */
    int64_t m = g->luc - 40 * (int64_t)p->k;
    if (p->k >= 3 && p->nen != INT64_MAX) {
        float tre = (float)(m - p->nen);
        if (tre > p->dinh) p->dinh = tre > 280 ? 280 : tre;
        else p->dinh *= 0.996f;                     /* 10 giay giam con 1/3 */
        int d = (int)p->dinh + 40;
        p->dich = d < TG_DEM_IT ? TG_DEM_IT : d > TG_DEM_NHIEU ? TG_DEM_NHIEU : d;
    }
    if (m < p->nen) p->nen = m;
    p->k++;
    p->cuoi = g->luc;
    if (p->qn == TG_CHO) tg_bo_dau(p);
    int c = (p->qd + p->qn) % TG_CHO;
    p->q[c].seq = g->seq;
    p->q[c].co = g->co;
    memcpy(p->q[c].d, g->d, TG_GOI);
    p->qn++;
}

/* 10 ms cua 1 nguoi ; 0 = dang im */
static int tg_nguoi_lay(tg_nguoi *p, int64_t nay, int16_t *o) {
    if (!p->phat) {
        if (p->qn == 0) return 0;
        if (nay - p->nen < p->dich && !(p->q[(p->qd + p->qn - 1) % TG_CHO].co & TG_CO_CUOI) && p->qn * 40 < p->dich + 40) return 0;
        p->phat = p->moi = 1;
        p->np = p->che = p->het = p->itN = p->nhanh = 0;
        p->it = 9999;
        p->seq = p->q[p->qd].seq;
        memset(p->b, 0, sizeof(int16_t) * TG_SU);
    }
    /* mang vua dut roi don ve mot luc: bo phan cu, nghe phan moi */
    if (tg_dem_ms(p) > p->dich + 460) {
        while (p->qn > 1 && tg_dem_ms(p) > p->dich + 60) tg_bo_dau(p);
        p->it = 9999;
        p->itN = 0;
    }
    int dem = tg_dem_ms(p);
    if (dem < p->it) p->it = dem;
    if (++p->itN >= 50) {
        /* tre hon can thiet: rut dan trong nua giay toi ; dem sap can: noi cham lai mot chut cho day lai */
        p->nhanh = p->it > p->dich + 20 ? (p->it - p->dich) / 6 + 1 : p->it < 25 ? (p->it - 45) / 6 : 0;
        p->it = 9999;
        p->itN = 0;
    }
    if (p->nhanh != 0 && p->itN % 4 == 0) {
        while (p->np < 560 && p->qn > 0) tg_mo_goi(p);
        if (tg_doi_dai(p, p->nhanh < 0) > 0) p->nhanh += p->nhanh > 0 ? -1 : 1;
    }
    while (p->np < TG_K10 && p->qn > 0) tg_mo_goi(p);
    int het = 0;
    if (p->np < TG_K10) {
        if (p->het) {                               /* het cau: phat not roi nghi */
            memset(p->b + TG_SU + p->np, 0, sizeof(int16_t) * (size_t)(TG_K10 - p->np));
            p->np = TG_K10;
            het = 1;
        } else {                                    /* mang tre: che toi da 80 ms, chua co tieng thi dem lai tu dau */
            if (p->che == 0) p->dinh = p->dinh + 30 > 280 ? 280 : p->dinh + 30;
            tg_che(p, TG_K10 - p->np);
            if (p->che >= 1280) {
                het = 1;
                tg_luot_moi(p);
                p->dich = p->dinh + 40 > TG_DEM_NHIEU ? TG_DEM_NHIEU : (int)p->dinh + 40;
            }
        }
    }
    memcpy(o, p->b + TG_SU, sizeof(int16_t) * TG_K10);
    p->np -= TG_K10;
    memmove(p->b, p->b + TG_K10, sizeof(int16_t) * (size_t)(TG_SU + p->np));
    if (p->moi) {
        for (int i = 0; i < TG_K10; i++) o[i] = (int16_t)((float)o[i] * ((float)(i + 1) / TG_K10));
        p->moi = 0;
    }
    if (het) p->phat = 0;
    return 1;
}

static void tg_tron10(int16_t *o) {
    int64_t nay = TG_NAY();
    int32_t t[TG_K10];
    int16_t v[TG_K10];
    memset(t, 0, sizeof t);
    uint32_t x = __atomic_load_n(&tg_xoa, __ATOMIC_ACQUIRE), g = __atomic_load_n(&tg_hg, __ATOMIC_ACQUIRE), d = tg_hd;
    if (x != tg_daXoa) {
        tg_daXoa = x;
        d = g;
        memset(tgn, 0, sizeof tgn);
        for (int i = 0; i < TG_NGUOI; i++) __atomic_store_n(&tg_hienMuc[i], 0, __ATOMIC_RELAXED);
    }
    for (; d != g; d++) tg_nhan_goi(&tg_h[d & (TG_HANG - 1)]);
    __atomic_store_n(&tg_hd, d, __ATOMIC_RELEASE);
    int co = 0;
    for (int i = 0; i < TG_NGUOI; i++) {
        tg_nguoi *p = &tgn[i];
        float s = 0;
        if (p->co && tg_nguoi_lay(p, nay, v)) {
            co = 1;
            for (int j = 0; j < TG_K10; j++) {
                t[j] += v[j];
                s += (float)v[j] * v[j];
            }
        }
        float m = (float)tg_db(tg_can2(s / TG_K10));
        p->muc = m > p->muc ? m : p->muc * 0.9f;
        __atomic_store_n(&tg_hienId[i], p->id, __ATOMIC_RELAXED);
        __atomic_store_n(&tg_hienMuc[i], p->co && p->phat ? 1 + (int)p->muc : 0, __ATOMIC_RELAXED);
    }
    float dinh = 1;
    if (co) {
        for (int j = 0; j < TG_K10; j++) {
            float a = (float)(t[j] < 0 ? -t[j] : t[j]);
            if (a > dinh) dinh = a;
        }
        float gm = dinh > 30000 ? 30000 / dinh : 1, g0 = tg_gt, g1 = gm < g0 ? gm : g0 + (gm - g0) * 0.06f;
        for (int j = 0; j < TG_K10; j++) {
            float a = (float)t[j] * (gm < g0 ? gm : g0 + (g1 - g0) * (float)(j + 1) / TG_K10);
            o[j] = (int16_t)(a > 32700 ? 32700 : a < -32700 ? -32700 : a);
        }
        tg_gt = g1;
        __atomic_store_n(&tg_loaLuc, nay, __ATOMIC_RELAXED);
    } else {
        memset(o, 0, sizeof(int16_t) * TG_K10);
    }
    uint32_t n = tg_xaN;
    for (int j = 0; j < TG_K10; j++) tg_xa[(n + (uint32_t)j) & (TG_XA - 1)] = o[j];
    __atomic_store_n(&tg_xaN, n + TG_K10, __ATOMIC_RELEASE);
}

void j2n_loa_lay(int16_t *pcm, int n) {
    static int ban;                                 /* doi tai nghe / mo lai: luong cu chua kip dung ma luong moi da chay thi mot ben phat im */
    if (__atomic_exchange_n(&ban, 1, __ATOMIC_ACQUIRE)) {
        memset(pcm, 0, sizeof(int16_t) * (size_t)n);
        return;
    }
    while (n > 0) {
        if (tg_kc == 0) {
            tg_tron10(tg_kh);
            tg_kc = TG_K10;
        }
        int m = n < tg_kc ? n : tg_kc;
        memcpy(pcm, tg_kh + TG_K10 - tg_kc, sizeof(int16_t) * (size_t)m);
        pcm += m;
        n -= m;
        tg_kc -= m;
    }
    __atomic_store_n(&ban, 0, __ATOMIC_RELEASE);
}

/* ============================================================ phia Java */
static int tg_loaBat, tg_loaMo;                     /* nguoi choi dang mo loa ; duong phat cua may dang chay */

void j2n_set_loa_mic(int co, void (*loa)(int bat), void (*mic)(int bat)) {
    pthread_mutex_lock(&tg_mu);
    tg_co = co;
    tg_mo_loa = loa;
    tg_mo_mic = mic;
    pthread_mutex_unlock(&tg_mu);
}

/* 1 goi tieng cua nguoi khac */
static int tg_ghi(int32_t id, int seq, int co, int uu, const uint8_t *d) {
    int mo = 0;
    void (*f)(int) = 0;
    pthread_mutex_lock(&tg_mu);
    if (tg_loaBat && d[2] <= 88) {
        uint32_t g = tg_hg, r = __atomic_load_n(&tg_hd, __ATOMIC_ACQUIRE);
        int64_t nay = TG_NAY();
        if (g - r < TG_HANG) {
            tg_goi *k = &tg_h[g & (TG_HANG - 1)];
            k->id = id;
            k->seq = (uint8_t)seq;
            k->co = (uint8_t)co;
            k->uu = (uint8_t)uu;
            k->luc = nay;
            memcpy(k->d, d, TG_GOI);
            __atomic_store_n(&tg_hg, g + 1, __ATOMIC_RELEASE);
            mo = 1;
        }
        __atomic_store_n(&tg_loaLuc, nay, __ATOMIC_RELAXED);
        if (!tg_loaMo && tg_mo_loa) {               /* co nguoi noi moi mo duong phat cua may */
            tg_loaMo = 1;
            f = tg_mo_loa;
        }
    }
    pthread_mutex_unlock(&tg_mu);
    if (f) f(1);
    return mo;
}

/* viec: 0 kha nang cua may, 1 mic bat / tat, 2 loa bat / tat, 3 nhip (moi vai tram ms) */
static int tg_lenh(int viec, int a) {
    void (*f)(int) = 0;
    int on = 0, r = 0;
    pthread_mutex_lock(&tg_mu);
    switch (viec) {
        case 0:
            r = tg_co;
            break;
        case 1:
            if (a && (tg_co & J2N_LM_MIC) && tg_mo_mic) {
                tg_mic_lai();
                __atomic_store_n(&tg_mic_tt, J2N_MIC_HOI, __ATOMIC_RELEASE);
                __atomic_store_n(&tg_thu, 1, __ATOMIC_RELEASE);
                f = tg_mo_mic;
                on = 1;
            } else if (!a) {
                __atomic_store_n(&tg_thu, 0, __ATOMIC_RELEASE);
                __atomic_store_n(&tg_mic_tt, J2N_MIC_TAT, __ATOMIC_RELEASE);
                __atomic_store_n(&tg_micTo, 0, __ATOMIC_RELAXED);
                tg_mic_lai();
                f = tg_mo_mic;
            }
            break;
        case 2:
            tg_loaBat = a != 0 && (tg_co & J2N_LM_LOA) != 0;
            __atomic_add_fetch(&tg_xoa, 1, __ATOMIC_RELEASE);
            if (!tg_loaBat && tg_loaMo) {
                tg_loaMo = 0;
                f = tg_mo_loa;
            }
            if (!tg_loaBat) for (int i = 0; i < TG_NGUOI; i++) __atomic_store_n(&tg_hienMuc[i], 0, __ATOMIC_RELAXED);
            break;
        case 3:
            if (tg_loaMo && TG_NAY() - __atomic_load_n(&tg_loaLuc, __ATOMIC_RELAXED) > 8000) {      /* 8 giay khong ai noi: dong duong phat cho do pin */
                tg_loaMo = 0;
                f = tg_mo_loa;
            }
            break;
        default:
            break;
    }
    pthread_mutex_unlock(&tg_mu);
    if (f) f(on);
    return r;
}

/* trang thai: [mic -3..2][do to cua minh][so nguoi][ma 4 byte, do to]* */
static int tg_tt(uint8_t *b, int n) {
    int64_t nay = TG_NAY();
    if (n < 3) return 0;
    b[0] = (uint8_t)(int8_t)__atomic_load_n(&tg_mic_tt, __ATOMIC_ACQUIRE);
    b[1] = (uint8_t)(nay - __atomic_load_n(&tg_micLuc, __ATOMIC_RELAXED) < 250 ? 1 + __atomic_load_n(&tg_micTo, __ATOMIC_RELAXED) : 0);
    int k = 0, p = 3;
    for (int i = 0; i < TG_NGUOI && p + 5 <= n; i++) {
        int m = __atomic_load_n(&tg_hienMuc[i], __ATOMIC_RELAXED);
        int32_t id = __atomic_load_n(&tg_hienId[i], __ATOMIC_RELAXED);
        if (m <= 0) continue;
        b[p] = (uint8_t)(id >> 24);
        b[p + 1] = (uint8_t)(id >> 16);
        b[p + 2] = (uint8_t)(id >> 8);
        b[p + 3] = (uint8_t)id;
        b[p + 4] = (uint8_t)m;
        p += 5;
        k++;
    }
    b[2] = (uint8_t)k;
    return p;
}
