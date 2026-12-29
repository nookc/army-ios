/* g3muc.h - muc dep tu chinh theo suc may (g3app.c goi). 3 nac: muc 0..6 (so dong cua canh, khu rang cua, co, mo hinh), bot 0..3 (bot thu it thay truoc: loc xien, bong, co, tam lop chi tiet, nguoi trong dam dong), ti (co khung ve %).
 * May duoi thi bo theo thu tu: loc xien, bong thua hon -> it co, lop chi tiet gan hon -> nguoi xa ve gon -> thu nho khung ve (khong duoi 70 % tu muc 2) -> xuong muc -> khoa deu 30 khung / giay. DO NET bi bo sau cung.
 * May ranh thi lam nguoc lai: net tro lai truoc. Sanh cho (chi vai nguoi, nguoi choi ngam nhan vat) co so do rieng va ve dung co man. */
#define G3_NMUC 7
static const struct { short dong; signed char ms; float co, lod; } G3_MUC[G3_NMUC] = {{480, 2, .12f, .45f}, {560, 2, .24f, .52f}, {720, 2, .42f, .66f}, {864, 4, .60f, .80f}, {1080, 4, .82f, .95f}, {1290, 4, 1, 1.05f}, {1440, 4, 1, 1.10f}};          /* so dong, so mau khu rang cua, do day co, nhan cu ly doi mo hinh gon */
static int g3_muc_ = -1, g3_nhe_tay = -1, g3_muc_tay = -1;
static int g3_ti = 100;          /* co khung ve bang bao nhieu phan tram co cua muc: thu phong tung nac nhanh, khong phai tao lai khung */
static int g3_bot;               /* 0..3 nac bot cho nhe truoc khi dung toi do net */
static int g3_nk = 1;            /* 1 = 60 khung / giay, 2 = 30 khung / giay deu tam tap (may khong giu noi 60: deu 30 de chiu hon 35 - 50 that thuong) */
static int g3_ngan = 1080;       /* canh ngan cua vung nhin tren man that (diem anh) */
static struct { double luc; int n, tre, cham, nang, ban, yen, ranh, lai, doi, vua, sanh, cu[4]; float tb; } g3_d;          /* vua: vua len 1 nac, chua chac ; cu: so do truoc khi len (muc, ti, bot, nhip) */
static struct { int co, muc, ti, bot, nk, doi; } g3_cho_[2];          /* so do dang de danh: [0] trong tran, [1] sanh cho */
static struct { int co, muc, ti, nk, bot, kieu, smuc, sti, sbot, dongcu, nhe; } g3_nho_;          /* doc tu ct_muc.txt ; kieu: 0 chuong trinh nhe chua thu ban day du, 1 dang dung ban day du, 2 da thu ban day du nhung nang qua ; nhe: lan nay dang dung ban nhe */
/* so dong cua canh o muc m khi khung ve 100 % ; kem man duoi 10 % thi ve dung tung diem cua man (phong 1,08 lan chi lam nhoe ma khong nhe di may) */
static int g3_dong_ve(int m) { int d = c3_sanh && m >= 2 ? 9999 : G3_MUC[m].dong; return d * 10 >= g3_ngan * 9 ? g3_ngan : d; }
static int g3_ti_day(int m) { return m >= 2 ? 70 : 60; }
static void g3_ap_muc(void) { static const float CO[4] = {1, 1, .62f, .42f}; G.kCo = G3_MUC[g3_muc_].co * CO[g3_bot]; G.kLod = G3_MUC[g3_muc_].lod * (g3_bot > 2 ? .86f : 1); G.tam = g3_bot > 2 ? 0 : g3_bot > 1 ? 4.5f : g3_muc_ > 3 ? 9 : 6.5f; G.coMoi = 1; g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = g3_d.ban = 0; }
static void g3_dat_muc(int m) { g3_muc_ = m < 0 ? 0 : m >= G3_NMUC ? G3_NMUC - 1 : m; g3_ap_muc(); g3_d.tb = 0; }
static int g3_so_sau(const char *r, const char *ten) { const char *a = strstr(r, ten); if (!a) return -1; a += strlen(ten); while (*a && (*a < '0' || *a > '9')) a++; return atoi(a); }
/* doan muc dau theo ten chip ; sau do g3_do_may tu chinh theo toc do that */
static int g3_muc_chip(const char *r) {
    int v; if (!r) return 2; if (strstr(r, "llvmpipe") || strstr(r, "SwiftShader") || strstr(r, "oftware") || strstr(r, "softpipe")) return 0;
    if (strstr(r, "Apple A")) { v = g3_so_sau(r, "Apple A"); return v >= 17 ? 6 : v >= 14 ? 5 : v >= 12 ? 4 : v >= 10 ? 2 : 1; } if (strstr(r, "Apple")) return 6;
    if ((v = g3_so_sau(r, "Adreno")) >= 0) return v >= 830 || v >= 740 && v < 800 ? 6 : v >= 820 || v >= 730 && v < 800 ? 5 : v >= 800 ? 4 : v >= 720 ? 4 : v >= 710 ? 3 : v >= 700 ? 1 : v >= 650 ? 4 : v >= 630 ? 3 : v >= 616 ? 2 : v >= 600 ? 1 : v >= 530 ? 2 : v >= 512 ? 1 : 0;
    if (strstr(r, "Immortalis") || strstr(r, "Mali-G1-") || strstr(r, "Mali G1-")) return 6; if ((v = g3_so_sau(r, "Mali-G")) >= 0) return v >= 710 ? 5 : v >= 610 ? 4 : v >= 300 ? 1 : v >= 76 && v < 100 ? 4 : v == 68 || v >= 71 ? 3 : v == 57 ? 2 : v >= 51 ? 1 : 0;
    if (strstr(r, "Mali")) return 0; if ((v = g3_so_sau(r, "Xclipse")) >= 0) return v >= 940 ? 5 : v >= 900 || v < 100 ? 4 : 3; if (strstr(r, "PowerVR")) return strstr(r, "DX") ? 4 : strstr(r, "BX") ? 2 : 0; return 2;
}
/* nho muc da chinh xong cho lan sau vao la muot ngay (ca khi tat app). "81 muc ti nhip bot kieu | sanh: muc ti bot". Tep cua app cu ("78 muc ti nhip") : giu so dong da do duoc, doi sang bang muc moi */
static void g3_ten_muc(char *p, size_t n) { snprintf(p, n, "%s/ct_muc.txt", g3_noi()); }
static int g3_kep(int x, int a, int b) { return x < a ? a : x > b ? b : x; }
static void g3_muc_doc(void) {
    memset(&g3_nho_, 0, sizeof g3_nho_); char p[600]; g3_ten_muc(p, sizeof p); FILE *f = fopen(p, "r"); if (!f) return; int b = 0, v[8] = {0, 100, 1, 0, 0, 0, 100, 1}, n = fscanf(f, "%d %d %d %d %d %d %d %d %d", &b, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7); fclose(f); if (n < 4 || b != 78 && b != 81 || v[0] < 0 || v[0] >= G3_NMUC) return;
    g3_nho_.co = 1; g3_nho_.muc = v[0]; g3_nho_.nk = v[2] == 2 ? 2 : 1; if (b == 78) { static const short CU[6] = {480, 560, 660, 760, 900, 1080}; if (v[0] > 5) v[0] = 5; g3_nho_.ti = 100; g3_nho_.bot = 1; g3_nho_.dongcu = CU[v[0]] * g3_kep(v[1], 60, 100) / 100; g3_nho_.smuc = -1; return; }
    g3_nho_.ti = g3_kep(v[1], g3_ti_day(v[0]), 100); g3_nho_.bot = g3_kep(v[3], 0, 3); g3_nho_.kieu = g3_kep(v[4], 0, 2); g3_nho_.smuc = n >= 9 ? g3_kep(v[5], 0, G3_NMUC - 1) : -1; g3_nho_.sti = g3_kep(v[6], 60, 100); g3_nho_.sbot = g3_kep(v[7], 0, 3);
}
/* may nay dung chuong trinh nhe (it hinh, it phep tinh) khong: theo chip ; may tung giu duoc muc 4 bang ban nhe thi cho thu ban day du 1 lan, nang qua thi thoi han */
static int g3_muc_nhe(const char *r) {
    int yeu = g3_muc_chip(r) <= 2; g3_muc_doc(); if (g3_nho_.co) { if (g3_nho_.muc <= 1) { if (g3_nho_.kieu == 1) g3_nho_.kieu = 2; yeu = 1; } else if (g3_nho_.kieu == 1) yeu = 0; else if (yeu && g3_nho_.kieu == 0 && g3_nho_.muc >= 4 && !g3_nho_.dongcu) yeu = 0; } return yeu;
}
static void g3_muc_ghi(void) {
    if (g3_muc_ < 0 || g3_muc_tay >= 0 || getenv("J2N_G3MUC")) return; int s = g3_d.sanh, m[2], t[2], b[2], nk = s ? g3_cho_[0].nk : g3_nk; for (int i = 0; i < 2; i++) { int nay = i == s; m[i] = nay ? g3_muc_ : g3_cho_[i].co ? g3_cho_[i].muc : -1; t[i] = nay ? g3_ti : g3_cho_[i].ti; b[i] = nay ? g3_bot : g3_cho_[i].bot; } if (m[0] < 0) { m[0] = m[1]; t[0] = t[1]; b[0] = b[1]; nk = 1; } if (m[1] < 0) { m[1] = m[0]; t[1] = 100; b[1] = 1; }
    char p[600]; g3_ten_muc(p, sizeof p); FILE *f = fopen(p, "w"); if (f) { fprintf(f, "81 %d %d %d %d %d %d %d %d\n", m[0], t[0], nk == 2 ? 2 : 1, b[0], g3_nho_.nhe ? g3_nho_.kieu == 2 ? 2 : 0 : 1, m[1], t[1], b[1]); fclose(f); }
}
static void g3_bao_muc(const char *vi) { char b[200]; snprintf(b, sizeof b, "[3d] %s: muc %d, co ve %d%%, bot %d, %d khung / giay (khung tb %.1f ms)%s", vi, g3_muc_, g3_ti, g3_bot, g3_nk == 2 ? 30 : 60, g3_d.tb, g3_d.sanh ? ", sanh" : ""); plat_log(b); }
/* khung dau tien cua lan mo man nay */
static void g3_muc_dau(void) {
    const char *r = (const char *)glGetString(GL_RENDERER); int m = g3_muc_chip(r); memset(&g3_d, 0, sizeof g3_d); memset(g3_cho_, 0, sizeof g3_cho_); g3_d.doi = 700; g3_d.sanh = c3_sanh != 0; g3_ti = m == 3 || m == 4 ? 90 : 100; g3_bot = m > 0; g3_nk = 1;
    if (g3_nho_.co) { m = g3_nho_.muc; g3_ti = g3_nho_.ti; g3_nk = g3_nho_.nk; g3_bot = g3_nho_.bot; if (g3_nho_.dongcu) { int s = c3_sanh; c3_sanh = 0; g3_ti = g3_kep((g3_nho_.dongcu * 20 / g3_dong_ve(m) + 1) * 5, g3_ti_day(m), 100); c3_sanh = s; } }
    /* sanh: neu lan truoc chua do thi lay theo tran, net du co man */ g3_cho_[0].co = 1; g3_cho_[0].muc = m; g3_cho_[0].ti = g3_ti; g3_cho_[0].bot = g3_bot; g3_cho_[0].nk = g3_nk; g3_cho_[0].doi = 700; if (g3_d.sanh) { g3_nk = 1; if (g3_nho_.co && g3_nho_.smuc >= 0) { m = g3_nho_.smuc; g3_ti = g3_kep(g3_nho_.sti, g3_ti_day(m), 100); g3_bot = g3_nho_.sbot; } else { g3_ti = 100; g3_bot = 1; } }
    if (getenv("J2N_G3MUC")) { m = atoi(getenv("J2N_G3MUC")); g3_ti = 100; g3_bot = 0; } if (g3_muc_tay >= 0) { m = g3_muc_tay; g3_ti = 100; g3_bot = 0; } char b[300]; snprintf(b, sizeof b, "[3d] may ve %s: doan muc %d, lan truoc %d (%d%%, bot %d, nhip %d), chuong trinh %s", r ? r : "?", g3_muc_chip(r), g3_nho_.co ? g3_nho_.muc : -1, g3_nho_.ti, g3_nho_.bot, g3_nho_.nk, G.nhe ? "nhe" : "day du"); plat_log(b); g3_dat_muc(m);
}
/* sanh <-> tran: moi noi 1 so do (sanh nhe hon nhieu, dung mang muc cua sanh vao tran roi khung) */
static void g3_doi_cho(void) {
    int s = c3_sanh != 0, c = g3_d.sanh; if (s == c || g3_muc_tay >= 0) { g3_d.sanh = s; return; } g3_cho_[c].co = 1; g3_cho_[c].muc = g3_muc_; g3_cho_[c].ti = g3_ti; g3_cho_[c].bot = g3_bot; g3_cho_[c].nk = g3_nk; g3_cho_[c].doi = g3_d.doi; double l = g3_d.luc; memset(&g3_d, 0, sizeof g3_d); g3_d.luc = l; g3_d.sanh = s;
    if (g3_cho_[s].co) { g3_ti = g3_cho_[s].ti; g3_bot = g3_cho_[s].bot; g3_nk = g3_cho_[s].nk; g3_d.doi = g3_cho_[s].doi; g3_dat_muc(g3_cho_[s].muc); } else { g3_ti = 100; g3_bot = 1; g3_nk = 1; g3_d.doi = 700; g3_dat_muc(g3_muc_); } if (g3_d.doi < 700) g3_d.doi = 700; g3_bao_muc("doi cho");
}
/* doi muc ma giu nguyen so dong dang ve (roi moi net dan len): doi muc khong bao gio lam khung nang vot */
static void g3_qua_muc(int m) { int d = g3_dong_ve(g3_muc_) * g3_ti / 100, q = g3_dong_ve(m); g3_ti = g3_kep((d * 20 / (q > 0 ? q : 1)) * 5, g3_ti_day(m), 100); g3_bot = 1; g3_dat_muc(m); }
static void g3_ha(int manh, int gpu) {
    g3_d.yen = g3_d.ranh = g3_d.lai = 0; if (g3_d.vua) { g3_d.vua = 0; g3_d.doi = g3_kep(g3_d.doi * 2, 1400, 9000); g3_ti = g3_d.cu[1]; g3_bot = g3_d.cu[2]; g3_nk = g3_d.cu[3]; g3_dat_muc(g3_d.cu[0]); g3_bao_muc("len khong noi, ve nac cu"); return; }
    for (int b = manh ? 3 : 1; b > 0; b--) {
        if (g3_bot < 3) { g3_bot++; g3_ap_muc(); } else if (gpu && g3_ti > g3_ti_day(g3_muc_)) g3_ti = g3_kep(g3_ti - 10, g3_ti_day(g3_muc_), 100); else if (g3_muc_ > 0) { g3_qua_muc(g3_muc_ - 1); break; } else if (g3_nk == 1) { g3_nk = 2; break; } else if (g3_ti > 60) g3_ti = g3_kep(g3_ti - 10, 60, 100); else { g3_ap_muc(); return; } }
    g3_ap_muc(); g3_bao_muc(gpu ? "may ve nang" : "may tinh nang");
}
static void g3_len(void) {
    const int cu[4] = {g3_muc_, g3_ti, g3_bot, g3_nk}; g3_d.yen = g3_d.ranh = 0; if (g3_nk == 2) g3_nk = 1; else if (g3_ti < 100) g3_ti = g3_kep(g3_ti + 10, 60, 100); else if (g3_bot > 0) { g3_bot--; g3_ap_muc(); } else if (g3_muc_ < G3_NMUC - 1) g3_qua_muc(g3_muc_ + 1); else return; memcpy(g3_d.cu, cu, sizeof cu); g3_d.vua = 1; g3_bao_muc("may ranh");
}
/* tu chinh theo suc may, xet moi ~20 khung (1/3 giay). GPU: dau moi khung hoi hang rao cua khung TRUOC: xong roi = may ve con du suc ; chua xong = sat tran.
 *   khung hay tre -> ha 1 nac (3 nac neu rat nang) ; tre lai rai (1 khung trong 4 - 8) keo dai 2 giay cung ha, thua hon nua ma may ve dang sat tran (may nong len) thi sau 4 giay ; muot va may ve ranh ~2,5 giay -> len 1 nac ngay ; muot ma may ve ban -> ~12 giay moi thu ; len roi lai tre -> quay ve, doi lau gap doi, thoi len nhanh */
static void g3_do_may(void) {
    g3_doi_cho(); double nay = c3_gio(), d = nay - g3_d.luc; g3_d.luc = nay; int tre = 0;
    GLsync *moi = &g3_k.cho[g3_k.kc ^ 1], *cu = &g3_k.cho[g3_k.kc]; if (*moi) tre = glClientWaitSync(*moi, 0, 0) == GL_TIMEOUT_EXPIRED; if (*cu) { if (glClientWaitSync(*cu, 0, 0) == GL_TIMEOUT_EXPIRED) glClientWaitSync(*cu, GL_SYNC_FLUSH_COMMANDS_BIT, 60000000); glDeleteSync(*cu); *cu = 0; }          /* chi doi khung TRUOC NUA, de CPU va GPU lam goi dau nhau */
    if (g3_muc_tay >= 0 || d > 260 || d <= 0) return; double B = 16.7 * g3_nk; int cham = d > B * 1.28 + 1.5; g3_d.n++; g3_d.cham += cham; g3_d.tre += cham && tre; g3_d.ban += tre; g3_d.nang += d > B * 2.4; g3_d.tb += ((float)d - g3_d.tb) * (g3_d.n < 8 ? .5f : .1f);
    if (g3_d.nang >= 4 && g3_d.n >= 5) { g3_ha(1, g3_d.tre * 2 >= g3_d.cham); return; } if (g3_d.n < 20) return;
    int n = g3_d.n, c = g3_d.cham, g = g3_d.tre, b = g3_d.ban; g3_d.n = g3_d.tre = g3_d.cham = g3_d.nang = g3_d.ban = 0; if (c * 100 >= n * 28) { g3_ha(c * 100 > n * 65, g * 2 >= c); return; } if (c * 100 > n * 12 || c && b * 2 >= n) { g3_d.yen = g3_d.ranh = 0; if ((g3_d.lai += c * 100 > n * 12 ? 2 : 1) >= 12) { g3_d.lai = 0; g3_ha(0, g * 2 >= c); } return; } if (g3_d.lai > 0) g3_d.lai--; g3_d.yen += n; g3_d.ranh = b * 100 <= n * 15 ? g3_d.ranh + n : 0; if (g3_d.vua && g3_d.yen > 260) g3_d.vua = 0;
    if (g3_d.yen >= (g3_d.ranh >= 150 && g3_d.doi <= 700 ? 150 : g3_d.doi) / g3_nk) g3_len();
}
