/* amtron.c - tron am thanh ngay trong app (ban 84). Gop vao cuoi io.c nen khong phai them tep vao cac kich ban dung app.
 *
 * Truoc day moi tieng (sung, trung dan, no, buoc chan...) la 1 tay phat rieng cua he dieu hanh. Tren iPhone dung roi phat lai mot tay phat mat 5 - 60 ms va lam
 * ngay tren luong game / luong ve: dong nguoi ban nhau, gap boss la vai chuc tieng mot giay, khung hinh dung cho tieng nen giat du do hoa da ha het co.
 * O day app chi mo MOT duong ra loa ; moi tieng la 1 con tro chay tren mau da nam san trong bo nho, cong vao nhau. Goi phat / dung chi ghi 2 con so: khong khoa,
 * khong cap phat, khong goi he dieu hanh.
 *
 * Luong: luong game goi tron_tao / phat / dung / to / dong ; luong loa cua he thong goi tron_lay (khong khoa, khong cap phat, khong goi GC). */
#define TRON_MAX 96
typedef struct {
    /* luong game ghi, luong loa doc */
    int16_t *pcm;
    int n, kenh, hz;            /* so khung, 1 / 2 kenh, mau moi giay */
    int dung;                   /* 0 trong, 1 dang dung, 2 da dong: cho luong loa buong roi moi tra bo nho */
    uint32_t lenh, luc;         /* lenh: moi lan phat / dung tang 2 ; bit 0: 1 = phat, 0 = dung ; luc: ms cua lan phat cuoi */
    int lap, to;                /* so lan phat (< 0: mai) ; do to 0..100 */
    uint32_t luotDong;
    /* rieng cua luong loa */
    uint32_t daLam;
    int chay, con, duoi;        /* con: so lan con lai ; duoi: so khung con lai cua doan cu dang tat dan */
    double vt, vtD;
    float g, gD;
} tronm;
static tronm tron_m[TRON_MAX];
static pthread_mutex_t tron_mu = PTHREAD_MUTEX_INITIALIZER;     /* chi giua cac luong game voi nhau */
static uint32_t tron_luot;      /* so lan tron_lay da xong */
static int tron_co, tron_mo, tron_im;   /* co: cho cao nhat da dung + 1 ; mo: duong ra loa dang chay ; im: so khung lien tiep khong co tieng */
static float tron_gl = 1;       /* ham chung: nhieu tieng to cung luc thi ha deu, khong vo tieng */
#define TRON_DOC(x) __atomic_load_n(&(x), __ATOMIC_ACQUIRE)
#define TRON_GHI(x, v) __atomic_store_n(&(x), (v), __ATOMIC_RELEASE)

static uint32_t tron_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)((uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000);
}
static int tron_16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t tron_32(const uint8_t *p) { return (uint32_t)tron_16(p) | (uint32_t)tron_16(p + 2) << 16; }

/* tra bo nho cua cac tieng da dong: luong loa da qua it nhat 1 lan lay tron ven ke tu luc dong (hoac duong ra dang tat) thi khong con doc nua. Dang giu tron_mu */
static void tron_don(void) {
    for (int i = 0; i < tron_co; i++) {
        tronm *m = &tron_m[i];
        if (TRON_DOC(m->dung) != 2 || (TRON_DOC(tron_mo) && TRON_DOC(tron_luot) - m->luotDong < 2)) continue;
        free(m->pcm);
        m->pcm = 0;
        TRON_GHI(m->dung, 0);
    }
}

/* WAV PCM 8 / 16 bit, 1 / 2 kenh -> so hieu 0.. ; -1 = khong phai loai nay hoac het cho (nen tang tu lo cach khac) */
int tron_tao(const uint8_t *d, int len) {
    if (!d || len < 44 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return -1;
    int fmt = 0, ch = 0, bit = 0, hz = 0, off = -1;
    long dai = 0, p = 12;
    while (p + 8 <= len) {
        long cl = (long)tron_32(d + p + 4);
        if (!memcmp(d + p, "fmt ", 4) && p + 24 <= len) {
            fmt = tron_16(d + p + 8);
            ch = tron_16(d + p + 10);
            hz = (int)tron_32(d + p + 12);
            bit = tron_16(d + p + 22);
        } else if (!memcmp(d + p, "data", 4)) {
            off = (int)p + 8;
            dai = cl > len - off ? len - off : cl;
            if (fmt) break;
        }
        p += 8 + cl + (cl & 1);
        if (cl > len) break;
    }
    if (fmt != 1 || off < 0 || (ch != 1 && ch != 2) || (bit != 8 && bit != 16) || hz < 4000 || hz > 96000) return -1;
    long n = dai / (ch * bit / 8);
    if (n < 1) return -1;
    int16_t *q = (int16_t *)malloc((size_t)(n * ch) * 2);
    if (!q) return -1;
    for (long i = 0; i < n * ch; i++) q[i] = bit == 16 ? (int16_t)tron_16(d + off + i * 2) : (int16_t)((d[off + i] - 128) * 256);
    int h = -1;
    pthread_mutex_lock(&tron_mu);
    tron_don();
    for (int i = 0; i < TRON_MAX && h < 0; i++) if (TRON_DOC(tron_m[i].dung) == 0) h = i;
    if (h >= 0) {
        tronm *m = &tron_m[h];
        memset(m, 0, sizeof *m);
        m->pcm = q;
        m->n = (int)n;
        m->kenh = ch;
        m->hz = hz;
        m->to = 100;
        if (h >= tron_co) TRON_GHI(tron_co, h + 1);
        TRON_GHI(m->dung, 1);
    }
    pthread_mutex_unlock(&tron_mu);
    if (h < 0) free(q);
    return h;
}

static tronm *tron_lay_m(int h) { return h >= 0 && h < TRON_MAX && TRON_DOC(tron_m[h].dung) == 1 ? &tron_m[h] : 0; }
static void tron_lenh(tronm *m, int phat) {
    uint32_t c = TRON_DOC(m->lenh), v;
    do v = ((c | 1) + 1) | (uint32_t)phat; while (!__atomic_compare_exchange_n(&m->lenh, &c, v, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE));
}
void tron_phat(int h, int lap) {
    tronm *m = tron_lay_m(h);
    if (!m) return;
    TRON_GHI(m->lap, lap == 0 ? 1 : lap);
    TRON_GHI(m->luc, tron_ms());
    tron_lenh(m, 1);
}
void tron_dung(int h) {
    tronm *m = tron_lay_m(h);
    if (m && TRON_DOC(m->lenh) & 1) tron_lenh(m, 0);
}
void tron_to(int h, int to) {
    tronm *m = tron_lay_m(h);
    if (m) TRON_GHI(m->to, to < 0 ? 0 : to > 100 ? 100 : to);
}
void tron_dong(int h) {
    pthread_mutex_lock(&tron_mu);
    tronm *m = tron_lay_m(h);
    if (m) {
        TRON_GHI(m->dung, 2);
        m->luotDong = TRON_DOC(tron_luot);
    }
    tron_don();
    pthread_mutex_unlock(&tron_mu);
}
/* nen tang bao duong ra loa vua chay (1) hoac da dung han (0: chac chan khong con goi tron_lay nua) */
void tron_dang(int mo) { TRON_GHI(tron_im, 0); TRON_GHI(tron_mo, mo); }
/* con tieng dang keu do hoac vua xin phat ma chua keu: phai mo (lai) duong ra. Chi goi khi duong ra dang tat */
int tron_can(void) {
    for (int i = 0; i < TRON_DOC(tron_co); i++) {
        const tronm *m = &tron_m[i];
        if (TRON_DOC(m->dung) != 1) continue;
        uint32_t l = TRON_DOC(m->lenh);
        if (l != m->daLam ? l & 1 : m->chay) return 1;
    }
    return 0;
}
/* da im bao nhieu khung lien tiep (nen tang tat duong ra khi im lau de do ton pin) */
int tron_im_lau(void) { return TRON_DOC(tron_im); }

/* cong 1 doan mau vao t[] (2 kenh xen ke, hz mau moi giay) ; noi suy bac 3 (Hermite) giua cac mau ; con: so lan phat con lai (< 0: mai), noi lap lien mach. Tra so khung da lay duoc truoc khi het */
static int tron_cong(const tronm *m, double *pvt, float *t, int n, int hz, float g, float g1, int *con) {
    const int16_t *q = m->pcm;
    const int N = m->n, c = m->kenh;
    const double b = (double)m->hz / hz;
    const float dg = (g1 - g) / (float)n;
    double vt = *pvt;
    int i = 0;
    for (; i < n; i++, g += dg, vt += b) {
        int k = (int)vt;
        if (k >= N) {
            if (*con >= 0 && --*con <= 0) break;
            vt -= N;
            k = (int)vt;
            if (k >= N) vt = k = 0;
        }
        float f = (float)(vt - k);
        const int vong = *con < 0 || *con > 1;
        int k0 = k > 0 ? k - 1 : vong ? N - 1 : 0, k2 = k + 1 < N ? k + 1 : vong ? 0 : N - 1, k3 = k + 2 < N ? k + 2 : vong ? (k + 2) % N : N - 1;
        for (int e = 0; e < c; e++) {
            float a = q[k0 * c + e], x = q[k * c + e], y = q[k2 * c + e], z = q[k3 * c + e];
            float c1 = .5f * (y - a), c2 = a - 2.5f * x + 2 * y - .5f * z, c3 = .5f * (z - a) + 1.5f * (x - y), v = (((c3 * f + c2) * f + c1) * f + x) * g;
            t[i * 2 + e] += v;
            if (c == 1) t[i * 2 + 1] += v;
        }
    }
    *pvt = vt;
    return i;
}

#define TRON_KHUC 256
/* luong loa: lay n khung 16 bit 2 kenh xen ke o hz mau moi giay. Tra so tieng dang keu (0 = im lang) */
int tron_lay(int16_t *ra, int n, int hz) {
    static float t[TRON_KHUC * 2];
    const uint32_t nay = tron_ms();
    int keu = 0, co = TRON_DOC(tron_co), tat = hz / 200;        /* tat: 5 ms cho doan bi cat ngang tat dan, khong lop bop */
    for (int d = 0; d < n; d += TRON_KHUC) {
        int m1 = n - d < TRON_KHUC ? n - d : TRON_KHUC, dem = 0;
        memset(t, 0, (size_t)m1 * 8);
        for (int i = 0; i < co; i++) {
            tronm *m = &tron_m[i];
            if (TRON_DOC(m->dung) != 1) {
                m->chay = m->duoi = 0;
                continue;
            }
            uint32_t l = TRON_DOC(m->lenh);
            float g = (float)TRON_DOC(m->to) * .01f;
            if (l != m->daLam) {
                m->daLam = l;
                if (m->chay) {          /* dang keu ma phat lai / dung: doan cu tat dan */
                    m->duoi = tat;
                    m->vtD = m->vt;
                    m->gD = m->g;
                }
                m->chay = (int)(l & 1);
                if (m->chay) {
                    m->vt = 0;
                    m->con = TRON_DOC(m->lap);
                    /* duong ra loa vua mo lai sau cuoc goi, sau luc im lau: tieng ngan xin tu nay gio da cu, bo (khong don ca chum tieng sung ra mot luc) */
                    if (m->con >= 0 && nay - TRON_DOC(m->luc) > 400 && nay - TRON_DOC(m->luc) < 0x7fffffffu) m->chay = 0;
                    m->g = g;           /* tieng sung can bat ngay, khong len dan */
                }
            }
            if (m->duoi > 0) {
                int k = m->duoi < m1 ? m->duoi : m1;
                float g0 = m->gD * (float)m->duoi / (float)tat, g1 = m->gD * (float)(m->duoi - k) / (float)tat;
                int mot = 1;
                m->duoi = tron_cong(m, &m->vtD, t, k, hz, g0, g1, &mot) < k ? 0 : m->duoi - k;
                dem++;
            }
            if (m->chay) {
                dem++;
                if (tron_cong(m, &m->vt, t, m1, hz, m->g, g, &m->con) < m1) m->chay = 0;
                m->g = g;
            }
        }
        keu = dem > keu ? dem : keu;
        /* ham: dinh vuot 0,92 thi ha ca khuc ngay, sau do len lai tu tu ~0,3 giay */
        float dinh = 0, g0 = tron_gl, g1;
        for (int i = 0; i < m1 * 2; i++) {
            float a = t[i] < 0 ? -t[i] : t[i];
            if (a > dinh) dinh = a;
        }
        g1 = dinh > 30146.f ? 30146.f / dinh : 1;
        if (g1 > g0) g1 = g0 + (g1 - g0) * (float)m1 / (float)(hz * 3 / 10);
        else g0 = g1;
        tron_gl = g1;
        for (int i = 0; i < m1; i++) {
            float g = g0 + (g1 - g0) * (float)i / (float)m1;
            for (int e = 0; e < 2; e++) {
                float v = t[i * 2 + e] * g;
                ra[(d + i) * 2 + e] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
        }
    }
    TRON_GHI(tron_im, keu ? 0 : TRON_DOC(tron_im) + n > 100000000 ? 100000000 : TRON_DOC(tron_im) + n);
    __atomic_add_fetch(&tron_luot, 1, __ATOMIC_ACQ_REL);
    return keu;
}
