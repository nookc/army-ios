/* g3co.h - co tung ngon (g3.c goi). 1 bui = nhieu ngon that, dung san 3 co luoi: sat may nhin 20 ngon manh 3 khuc cong, vua 9 ngon 2 khuc, xa 5 ngon 1 khuc. Ngon b cua ca 3 co la CUNG 1 ngon (cung goc, dang),
 * ngon du lun dan theo khoang cach roi moi doi co luoi, ngon to ra dan khi ra xa (khong nho hon 1 diem anh): di lai gan khong thay co nhay hinh. Moi ngon cao thap, dam nhat khac nhau theo bui (bam trong
 * chuong trinh dinh) nen khong bui nao giong bui nao. Danh sach bui rai quanh may nhin 1 vong 360 do, chia 16 mui: chi ve cac mui nam trong khung nhin (truoc kia GPU phai tinh ca phan sau lung). */
typedef struct { float x, y, z, s; int16_t c, sn, cao, xa; uint8_t m[4]; } g3coi;          /* 1 bui: cho, co ; xoay, chieu cao, tam xa (int16 chuan hoa: cao / 2, xa / 128) ; mau, so rieng */
#define G3_MUI 17          /* 0: sat may nhin, luon ve ; 1..16: mui 22,5 do */
static const struct { int nb, sg, mx; float rg; } G3_COL[3] = {{20, 3, 2400, .0062f}, {9, 2, 4200, .0082f}, {5, 1, 12000, .0135f}};          /* so ngon, so khuc, toi da bui, nua be ngang goc (m) */
static struct { GLuint vao[3], vb[3], ib[3], in[3]; int ni[3], dau[3][G3_MUI + 1]; float gan[3]; int co, dang, j, n[3]; float C[3], Q[3], k_; } g3_cb;          /* gan: bui gan nhat cua moi co luoi (m), tinh tu cho rai ; co: da co danh sach ; dang: dang rai do, j: hang ke tiep, n: so bui da rai, C Q k_: cho may nhin, cho nguoi, do day luc bat dau rai */
static void g3_dung_co(void) {
    for (int l = 0; l < 3; l++) {
        int nb = G3_COL[l].nb, sg = G3_COL[l].sg, nv = 0, ni = 0; float *v = (float *)malloc(sizeof(float) * 8 * (size_t)nb * (size_t)(2 * sg + 1)); uint16_t *t = (uint16_t *)malloc(sizeof(uint16_t) * 3 * (size_t)nb * (size_t)(2 * sg));
        for (int b = 0; b < nb; b++) { uint32_t s = 977u + (uint32_t)b * 7919u;
#define RN ((s = g3_bam(s + 0x9E3779B9u)) & 65535) / 65535.0f
            /* dang ngon: 0 la manh vom, 1 la rong ngan, 2 than co bong (dau to gan ngon) ; be ngang tung khuc tu goc len */
            static const float RO[3][4] = {{.80f, 1.0f, .66f, 0}, {.62f, 1.15f, .92f, 0}, {.34f, .30f, 1.05f, 0}}; float a = RN * 6.2832f, r = .31f * sqrtf(RN), x = cosf(a) * r, z = sinf(a) * r, h = .46f + .54f * RN, k = RN; int d = b < 5 ? 0 : k < .20f ? 1 : k < .34f ? 2 : 0; float ng = (d == 2 ? .10f : d == 1 ? .42f : .20f) + .34f * RN, g = a + (RN - .5f) * 2.6f, gx = cosf(g), gz = sinf(g), f2 = g + 1.5708f + (RN - .5f) * 1.3f, rg = G3_COL[l].rg * (d == 1 ? 1.45f : 1) * (.80f + .45f * RN); if (d == 1) h *= .62f; if (d == 2) h *= 1.18f;
            int dv = nv; for (int j = 0; j <= sg; j++) { float u = (float)j / sg, w = l == 2 ? 1 : RO[d][sg == 2 && j == 1 ? 1 : j], ra = ng * h * powf(u, 1.75f), cy = h * (u * (1 + .10f * ng) - .42f * ng * u * u * u);
                for (int e = 0; e < (j < sg ? 2 : 1); e++, nv++) { float *p = v + nv * 8; p[0] = x + gx * ra; p[1] = cy; p[2] = z + gz * ra; p[3] = (float)(b * 4 + (j == sg ? 1 : e * 2)); p[4] = cosf(f2) * rg * w; p[5] = sinf(f2) * rg * w; p[6] = u; p[7] = (float)d; } }
            for (int j = 0; j < sg; j++) { int p = dv + j * 2; t[ni++] = (uint16_t)p; t[ni++] = (uint16_t)(p + 1); if (j < sg - 1) { t[ni++] = (uint16_t)(p + 3); t[ni++] = (uint16_t)p; t[ni++] = (uint16_t)(p + 3); } t[ni++] = (uint16_t)(p + 2); } }
#undef RN
        glGenVertexArrays(1, &g3_cb.vao[l]); glBindVertexArray(g3_cb.vao[l]); glGenBuffers(1, &g3_cb.vb[l]); glGenBuffers(1, &g3_cb.ib[l]); glGenBuffers(1, &g3_cb.in[l]); glBindBuffer(GL_ARRAY_BUFFER, g3_cb.vb[l]); glBufferData(GL_ARRAY_BUFFER, nv * 32, v, GL_STATIC_DRAW); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g3_cb.ib[l]); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ni * 2, t, GL_STATIC_DRAW);
        for (int i = 0; i < 2; i++) { glEnableVertexAttribArray((GLuint)i); glVertexAttribPointer((GLuint)i, 4, GL_FLOAT, 0, 32, (void *)((size_t)i * 16)); } for (int i = 3; i < 6; i++) { glEnableVertexAttribArray((GLuint)i); glVertexAttribDivisor((GLuint)i, 1); } glBindVertexArray(0); g3_cb.ni[l] = ni; free(v); free(t);
    }
}
static int16_t g3_i16(float x) { x *= 32767; return (int16_t)(x < -32767 ? -32767 : x > 32767 ? 32767 : x); }
/* dung lai danh sach bui quanh may nhin khi da di xa cho cu. Bui thu k cua moi o dat 2 x 2 m luon o cung cho, chi khac tam xa (bui thua tat dan truoc khi mat).
 * Ca danh sach ton ~1 ms may tinh, 4 - 5 ms may Android tam trung, chay bo thi 3 lan moi giay. Nen di qua 1,4 m thi bat dau, rai dan trong ~0,1 giay (danh sach cu van dung duoc toi ~2,4 m), xong moi doi. Lan dau, nhay sang cho khac: lam het ngay */
static g3coi *g3_rb, *g3_rq; static uint8_t *g3_rmu;
static void g3_rai_hang(int j0, int j1) {
    int mt0 = G3_COL[0].mx, mt1 = mt0 + G3_COL[1].mx, *n = g3_cb.n; g3coi *bl[3] = {g3_rb, g3_rb + mt0, g3_rb + mt1}; uint8_t *ml[3] = {g3_rmu, g3_rmu + mt0, g3_rmu + mt1}; const float *C = g3_cb.C, *Q = g3_cb.Q;
    const float k_ = g3_cb.k_, R0 = 9 * (.55f + .45f * k_), R1 = 19.5f * (.6f + .4f * k_), R2 = 58 * (.45f + .55f * k_), co = 2.0f, dk = .35f + .65f * k_; const float XA[4] = {R2, R2 < 34 ? R2 : 34, R1, R0}; const int R = (int)(R2 / co) + 1, cx = (int)floorf(C[0] / co), cz = (int)floorf(C[2] / co); if (j1 > 2 * R + 1) j1 = 2 * R + 1;
    for (int j = j0 - R; j < j1 - R; j++) for (int i = -R; i <= R; i++) {
        int X = cx + i, Z = cz + j; if (X < 0 || Z < 0 || X >= 320 || Z >= 320) continue; float ox = (X + .5f) * co - C[0], oz = (Z + .5f) * co - C[2], d = sqrtf(ox * ox + oz * oz); if (d > R2) continue; int m = d < R0 + 1.5f ? 22 : d < R1 + 1.5f ? 15 : d < 35.5f ? 8 : 4; m = (int)(m * dk + .5f); const int k4 = (int)(4 * dk + .5f), k8 = (int)(8 * dk + .5f), k15 = (int)(15 * dk + .5f); uint32_t r = g3_bam((uint32_t)(X * 7349 + Z * 104729 + 5));
        for (int k = 0; k < m; k++) {
            r = g3_bam(r + 0x9E3779B9u + (uint32_t)k); float x = (X + (r & 1023) / 1024.0f) * co, z = (Z + (r >> 10 & 1023) / 1024.0f) * co; int ix = (int)(x * .8f), iz = (int)(z * .8f); if ((unsigned)ix > 511 || (unsigned)iz > 511) continue; int dd = g3_co[iz * 512 + ix]; if ((int)(r >> 20 & 255) > dd * 5 / 4) continue; float ex = x - C[0], ez = z - C[2], e = sqrtf(ex * ex + ez * ez), xa = XA[k < k4 ? 0 : k < k8 ? 1 : k < k15 ? 2 : 3]; if (e > xa + 2) continue; float y = g3_cao(x, z); if (y < .45f) continue;
            if (c3_sanh) { float u = x - Q[0] * .62f - C[0] * .38f, w = z - Q[2] * .62f - C[2] * .38f; if (u * u + w * w < 5.5f + 5.5f * (r >> 5 & 63) / 64.0f) continue; }          /* sanh cho: co da bi giam quanh cho dung, giay va chan khong bi la co che */
            int l = e < R0 ? 0 : e < R1 ? 1 : 2; if (n[l] >= G3_COL[l].mx) continue; uint32_t u = g3_bam(r ^ 0x55aa33u); float a = atan2f(ex, ez) * (16 / 6.2831853f); ml[l][n[l]] = (uint8_t)(e < 5 ? 0 : 1 + ((int)floorf(a + 16) & 15)); g3coi *o = bl[l] + n[l]++; static const float KH[3] = {1.20f, 1.08f, .92f}; const uint8_t *mm = g3_mauco + 3 * ((size_t)iz * 512 + ix); float g = (u & 1023) * 6.2832f / 1024, kv = .55f + .9f * (dd / 255.0f), t = (.86f + .28f * (u >> 24) / 255.0f) * .5f; int kh = (u >> 5 & 31) < 4;
            o->x = x; o->y = y - .02f; o->z = z; o->s = .95f * (.8f + .45f * (u >> 10 & 255) / 255.0f); o->c = g3_i16(cosf(g)); o->sn = g3_i16(sinf(g)); o->cao = g3_i16(G.caoco * kv * (.65f + .7f * (u >> 18 & 255) / 255.0f) * .5f); o->xa = g3_i16(xa * (1 / 128.0f)); for (int c = 0; c < 3; c++) { float w = mm[c] * t * (kh ? KH[c] : 1); o->m[c] = (uint8_t)(w > 255 ? 255 : w); } o->m[3] = (uint8_t)(u >> 8);
        } }
    g3_cb.j = j1; if (j1 < 2 * R + 1) return;
    /* du: xep theo mui roi dua len GPU, tu day moi dung danh sach moi */
    g3_cb.gan[0] = 5; g3_cb.gan[1] = R0 < 5 ? 5 : R0; g3_cb.gan[2] = R1; G.coX = C[0]; G.coZ = C[2]; g3_cb.dang = 0; g3_cb.co = 1; for (int l = 0; l < 3; l++) { int *D = g3_cb.dau[l]; memset(D, 0, sizeof g3_cb.dau[l]); for (int i = 0; i < n[l]; i++) D[ml[l][i] + 1]++; for (int i = 0; i < G3_MUI; i++) D[i + 1] += D[i]; int c[G3_MUI]; memcpy(c, D, sizeof c); for (int i = 0; i < n[l]; i++) g3_rq[c[ml[l][i]]++] = bl[l][i]; glBindBuffer(GL_ARRAY_BUFFER, g3_cb.in[l]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)n[l] * sizeof *g3_rq), g3_rq, GL_DYNAMIC_DRAW); }
}
static void g3_rai_co(void) {
    if (!g3_co) return; if (!g3_rb) { size_t mt = (size_t)G3_COL[0].mx + G3_COL[1].mx + G3_COL[2].mx; g3_rb = (g3coi *)malloc(mt * sizeof *g3_rb); g3_rq = (g3coi *)malloc((size_t)G3_COL[2].mx * sizeof *g3_rq); g3_rmu = (uint8_t *)malloc(mt); } if (!g3_rb || !g3_rq || !g3_rmu) return;
    float dx = G.C[0] - G.coX, dz = G.C[2] - G.coZ, x = dx * dx + dz * dz; int het = !g3_cb.co || x > 9; if (g3_cb.dang) { dx = G.C[0] - g3_cb.C[0]; dz = G.C[2] - g3_cb.C[2]; if (dx * dx + dz * dz > 6 || G.coMoi) g3_cb.dang = 0; } if (!g3_cb.dang) { if (g3_cb.co && !G.coMoi && x < 1.96f) return; g3_cb.dang = 1; g3_cb.j = 0; memset(g3_cb.n, 0, sizeof g3_cb.n); memcpy(g3_cb.C, G.C, 12); memcpy(g3_cb.Q, G.Q, 12); g3_cb.k_ = G.kCo; G.coMoi = 0; }
    int b = (int)(64 * c3_dt / .1f) + 1; g3_rai_hang(g3_cb.j, het ? 999 : g3_cb.j + (b < 6 ? 6 : b));
}
static void g3_ve_co1(int l, int a, int b) {          /* cac bui a..b-1 */
    if (b <= a) return; const char *p = (const char *)0 + (size_t)a * sizeof(g3coi); glVertexAttribPointer(4, 4, GL_FLOAT, 0, sizeof(g3coi), p); glVertexAttribPointer(5, 4, GL_SHORT, 1, sizeof(g3coi), p + 16); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(g3coi), p + 24); glDrawElementsInstanced(GL_TRIANGLES, g3_cb.ni[l], GL_UNSIGNED_SHORT, 0, b - a); G.dem[0]++; G.dem[1] += g3_cb.ni[l] / 3 * (b - a); G.dem[6] += g3_cb.ni[l] / 3 * (b - a);
}
static void g3_ve_co(void) {
    /* goc ngang rong nhat cua khung nhin (4 goc man chieu xuong mat dat) ; nhin chui xuong qua: ve ca vong */
    float sp = sinf(G.pitch), cp = cosf(G.pitch), x = G.W * .5f / G.F, w = 0; for (int i = 0; i < 2; i++) { float f = cp - (i ? G.cy : G.cy - G.H) / G.F * sp, a = f < .06f ? 4 : atanf(x / f); if (a > w) w = a; }
    glUseProgram(g3_ct[CT_CO].id); if (g3_td.fb) g3_gan(15, GL_TEXTURE_2D, g3_td.tam); glDisable(GL_CULL_FACE);
    for (int l = 0; l < 3; l++) { const int *D = g3_cb.dau[l]; if (!D[G3_MUI]) continue; glBindVertexArray(g3_cb.vao[l]); glBindBuffer(GL_ARRAY_BUFFER, g3_cb.in[l]); float g = w + 1.15f * asinf(2.8f / g3_cb.gan[l]); /* le: may da roi cho rai toi da ~2,4 m, bui toa rong 0,4 m */ if (g > 2.9f) { g3_ve_co1(l, 0, D[G3_MUI]); continue; } int a = (int)floorf((G.yaw - g) * (16 / 6.2831853f)), b = (int)floorf((G.yaw + g) * (16 / 6.2831853f)); if (b - a >= 15) { g3_ve_co1(l, 0, D[G3_MUI]); continue; } a &= 15; b &= 15;
        if (a <= b) { if (a == 0) g3_ve_co1(l, 0, D[b + 2]); else { g3_ve_co1(l, 0, D[1]); g3_ve_co1(l, D[a + 1], D[b + 2]); } } else { g3_ve_co1(l, 0, D[b + 2]); g3_ve_co1(l, D[a + 1], D[G3_MUI]); } }
    glEnable(GL_CULL_FACE); glBindVertexArray(0);
}
static void g3_co_bo(void) { glDeleteVertexArrays(3, g3_cb.vao); glDeleteBuffers(3, g3_cb.vb); glDeleteBuffers(3, g3_cb.ib); glDeleteBuffers(3, g3_cb.in); }
