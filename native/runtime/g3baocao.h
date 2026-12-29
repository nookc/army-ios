/* g3baocao.h - so do toc do cua tran 3D tren may that (g3app.c chen vao). Luong ve ghi, Java doc (gui ve may chu cho trang "Toc do may nguoi choi"). Chi co so cua may ve, khong co gi rieng cua nguoi choi.
 *
 * LENH 13 tu Java (goi o LUONG VE, trong paint nhu moi lenh khac):
 *     int[] a = new int[G3BC_DAI = 64]; a[0] = 13; a[1] = 1;          // 1 = lay xong thi do lai tu dau ; 0 = chi xem ; 2 = xem rieng 5 giay vua qua
 *     g.drawRGB(a, 0x43543344, 0, 0, 0, 1, 1, false);
 *     if (a[3] == 1 && a[0] > 0) { ... }          // a[3] == 0: app cu, khong co lenh nay ; a[0] = so khung da do tu lan lay truoc
 * Vao tran thi goi 1 lan (a[1] = 1) de bo so cua sanh cho. Moi so thap phan deu nhan 10 (x10), ti le tinh phan nghin (o/oo):
 *   a[0]  so khung                 a[1]  ban cua bang nay (1)       a[2]  do trong bao lau (ms)
 *   a[4]  khung / giay tb (x10)    a[5]  khoang cach 2 khung tb, ms (x10)
 *   a[6]  95 % so khung khong lau hon, ms (x10)                     a[7]  khung lau nhat, ms (x10)
 *   a[8]  o/oo khung tre nhip      a[9]  ms CPU ve canh (x10)       a[10] ms CPU lop giao dien 2D (x10)
 *   a[11] ms cho may ve (x10)      a[12] ms day khung len man (x10)
 *   a[13] muc dep 0..6             a[14] co khung ve % cua muc      a[15] a[16] canh ve rong, cao (diem)      a[17] a[18] man rong, cao (diem)
 *   a[19] nhip: 1 = 60, 2 = 30 khung / giay                         a[20] nac bot 0..3
 *   a[21] do nong cua may 0..3 (cao nhat trong luc do ; may khong bao thi 0)
 *   a[22] nguoi choi khac o gan (< 26 m, dong nhat trong luc do)    a[23] lenh ve moi khung     a[24] nghin tam giac moi khung
 *   a[25] o/oo khung ma may ve chua xong khung truoc (cao = may ve la cho ket ; thap ma van tre = CPU / noi khac)
 *   a[26] 1 = chuong trinh nhe     a[27] lan ha gan nhat vi: 0 chua ha, 1 may ve nang, 2 CPU / noi khac, 3 may nong
 *   a[28] khung lau nhat vuong o: 1 ve canh, 2 lop 2D, 3 cho may ve, 4 day khung, 5 ngoai may ve (Java, mang, tieng, he thong)
 *   a[29] nhip quet cua man (Hz, 0 = chua ro)                       a[30] so lan khung dung tren 100 ms      a[31] = 0
 *   a[32] so chu cua ten may ve, tu a[33]: ten, 4 chu 1 so (chu dau o 8 bit thap) - toi da 47 chu ASCII */
#define G3BC_DAI 64
#define G3BC_O 120
enum { G3BC_CANH, G3BC_LOP, G3BC_CHO, G3BC_DAY, G3BC_NGOAI, G3BC_CV };          /* 1 khung chia ra 5 viec */
typedef struct { int n, tre, ban, dung, gan, nong, daiO; double tong, dai, cv[G3BC_CV], lenh, tg; uint16_t o[G3BC_O]; } g3bcd;          /* 1 dot do ; o: khung dai bao nhieu thi vao o nao (0,5 ms 1 o toi 40 ms, roi 5 ms 1 o) */
static g3bcd g3_bc[3];          /* 0: dot 5 giay dang do, 1: dot cua Java (tu lan lay truoc), 2: dot 5 giay vua xong */
static struct { double cv[G3BC_CV], choT; int gan, nong, vi, hz, mw, mh, cw, ch, muc, ti, nhip, bot, nhe; char may[48]; } g3_bcn;          /* cua khung dang ve ; vi: ly do ha gan nhat ; mw mh man, cw ch canh (diem) ; may: ten may ve ; choT: khung truoc da doi hang rao bao lau */
/* 1 khung vua qua dai d ms ; tre: tre nhip, ban: may ve chua xong khung truoc nua. Tren 2 giay la app ra nen / dung nap, khong tinh */
static void g3_bc_khung(double d, int tre, int ban, int lenh, int tg) {
    double c = 0; for (int i = 0; i < G3BC_NGOAI; i++) c += g3_bcn.cv[i]; g3_bcn.cv[G3BC_NGOAI] = d > c ? d - c : 0; if (d > 0 && d < 2000) for (int k = 0; k < 2; k++) {
        g3bcd *b = &g3_bc[k]; int o = d < 40 ? (int)(d * 2) : 80 + (int)((d - 40) / 5); if (o >= G3BC_O) o = G3BC_O - 1; if (b->o[o] < 65535) b->o[o]++; b->n++; b->tre += tre; b->ban += ban; b->dung += d > 100; b->tong += d; b->lenh += lenh; b->tg += tg; if (g3_bcn.gan > b->gan) b->gan = g3_bcn.gan; if (g3_bcn.nong > b->nong) b->nong = g3_bcn.nong;
        for (int i = 0; i < G3BC_CV; i++) b->cv[i] += g3_bcn.cv[i]; if (d > b->dai) { b->dai = d; b->daiO = 0; double x = -1; for (int i = 0; i < G3BC_CV; i++) { double v = i == G3BC_NGOAI ? g3_bcn.cv[i] - 16 : g3_bcn.cv[i]; if (v > x) { x = v; b->daiO = i + 1; } } } }          /* - 16: luc nao cung co mot quang ngu cho dung nhip */
    memset(g3_bcn.cv, 0, sizeof g3_bcn.cv); if (g3_bc[0].tong >= 5000) { g3_bc[2] = g3_bc[0]; memset(&g3_bc[0], 0, sizeof g3_bc[0]); }
}
static float g3_bc_95(const g3bcd *b) { int can = b->n - b->n / 20, c = 0; for (int i = 0; i < G3BC_O; i++) if ((c += b->o[i]) >= can) { float v = i < 80 ? (i + 1) * .5f : 40 + (i - 79) * 5.0f; return v < b->dai ? v : (float)b->dai; } return (float)b->dai; }
/* lenh 13: chep so cho Java (bang o dau tep) ; 1 = da tra loi */
static int g3_bc_lenh(int32_t *a, int n) {
    if (n < G3BC_DAI) return 0; g3bcd *b = &g3_bc[a[1] == 2 ? 2 : 1]; const int xoa = a[1] == 1, q = b->n > 0 ? b->n : 1; memset(a, 0, G3BC_DAI * 4); a[1] = 1; a[0] = b->n; a[2] = (int32_t)b->tong; a[4] = b->tong > 1 ? (int32_t)(b->n * 10000.0 / b->tong + .5) : 0; a[5] = (int32_t)(b->tong * 10 / q + .5); a[6] = (int32_t)(g3_bc_95(b) * 10 + .5f); a[7] = (int32_t)(b->dai * 10 + .5); a[8] = b->tre * 1000 / q; for (int i = 0; i < 4; i++) a[9 + i] = (int32_t)(b->cv[i] * 10 / q + .5);
    a[13] = g3_bcn.muc; a[14] = g3_bcn.ti; a[15] = g3_bcn.cw; a[16] = g3_bcn.ch; a[17] = g3_bcn.mw; a[18] = g3_bcn.mh; a[19] = g3_bcn.nhip; a[20] = g3_bcn.bot; a[21] = b->nong; a[22] = b->gan; a[23] = (int32_t)(b->lenh / q); a[24] = (int32_t)(b->tg / q / 1000); a[25] = b->ban * 1000 / q; a[26] = g3_bcn.nhe; a[27] = g3_bcn.vi; a[28] = b->daiO; a[29] = g3_bcn.hz; a[30] = b->dung;
    int l = (int)strlen(g3_bcn.may); a[32] = l; for (int i = 0; i < l; i++) a[33 + i / 4] |= (int32_t)((uint32_t)(uint8_t)g3_bcn.may[i] << (i & 3) * 8); if (xoa) memset(b, 0, sizeof *b); return 1;
}
