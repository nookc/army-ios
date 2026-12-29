/* g3nv.c - nhan vat 3D dung tu CHINH hinh ve cua game (moi mon do dang mac), quay nhin moi phia.
 * Java gui 1 tam 8 o (dau tron 30, mat 40, toc 50, mu 60, kinh / mat na 52-54, ao 20, quan 10, do cam tay 65), mau nhan do trong ; luong phu dung:
 *   nv_goc.h  anh, phong to sac net, tam hinh chung, luoi, boc luoi ; nv_than.h than tay chan ; nv_dau.h dau mat ; nv_khoi.h + nv_toc.h toc ; nv_mu.h mu, do cam tay ; nv_nen.h nen ETC2 ; nv_to.h chuong trinh ve + GPU ; canh: nv_canh.h (g3ct.c goi)
 * Nhin tu truoc phai y nhu hinh 2D ngoai game: cung dang, cung mau, cung net ; ben hong va sau lung dung tiep tu mau cua chinh hinh do. */
#include "nv_goc.h"
#include "nv_vl.h"
#include "nv_than.h"
#include "nv_dau.h"
#include "nv_khoi.h"
#include "nv_toc.h"
#include "nv_mu.h"
#include "nv_nen.h"
#include "nv_to.h"
/* tach o hinh tu tam Java gui (nua tren nen trang, nua duoi nen den) */
static nvanh nv_o(const uint32_t *s, int st, int k, int o, int thang) {
    int x0 = 0; for (int i = 0; i < o; i++) x0 += NV_ORONG[i]; int w = NV_ORONG[o] * k, h = NV_OCAO * k; nvanh a = nv_tao(w, h, (float)k, -NV_ORONG[o] * .5f, NV_OCHAN); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { uint32_t A = s[(size_t)j * st + x0 * k + i]; nvm *p = a.p + (size_t)j * w + i; if (thang) { float al = p->a = (A >> 24) / 255.0f, z = thang == 2 && al > .01f ? 1 / al : 1; /* 2 = mau da nhan do trong */ p->r = nv_kep((A >> 16 & 255) / 255.0f * z, 0, 1); p->g = nv_kep((A >> 8 & 255) / 255.0f * z, 0, 1); p->b = nv_kep((A & 255) / 255.0f * z, 0, 1); } else { uint32_t B = s[(size_t)(j + h) * st + x0 * k + i]; int d = (int)(A >> 16 & 255) - (int)(B >> 16 & 255) + (int)(A >> 8 & 255) - (int)(B >> 8 & 255) + (int)(A & 255) - (int)(B & 255); float al = 1 - d / 765.0f; al = nv_kep(al, 0, 1); p->a = al; if (al > .01f) { p->r = nv_kep((B >> 16 & 255) / 255.0f / al, 0, 1); p->g = nv_kep((B >> 8 & 255) / 255.0f / al, 0, 1); p->b = nv_kep((B & 255) / 255.0f / al, 0, 1); } } } return a;
}
static void nv_tha(nvtho *T) { for (int c = 0; c < NV_BAC; c++) { free(T->L[c].v); free(T->L[c].t); } for (int c = 0; c <= NV_BAC; c++) { free(T->gv[c].v); free(T->gv[c].t); } if (T->at.p != T->hinh.p[0]) free(T->at.p); nvh_bo(&T->hinh); memset(T, 0, sizeof *T); }
/* K = diem anh / d cua hinh dan len nguoi (minh 16, nguoi khac 8). Tam hinh khong du cho thi ha K roi dung lai */
static void nv_dung(const uint32_t *s, int st, int k, int thang, nvtho *T, float K) {
    nvanh O[NO_HET]; int hat = 0; for (int i = 0; i < NO_HET; i++) { O[i] = nv_o(s, st, k, i, thang); if (i == NO_TOC) nvd_vet(&O[NO_TOC], &O[NO_DAU]); if (i == NO_TOC || i == NO_MU) hat += nv_bo_hat(&O[i]); } nvdau D = {-1.2f, 21.0f, 12.5f * G3_PI / 180, {.95f, .76f, .62f, 1}}; { nvm m = nv_giua_hang(&O[NO_DAU], 17.0f, D.cx - 4, D.cx + 5); if (nv_lay(&O[NO_DAU], D.cx, 17.0f).a > .5f) D.da = m; } nv_bo_dom(&O[NO_AO]); nv_bo_dom(&O[NO_QUAN]);
    for (int lan = 0; lan < 5; lan++, K *= .75f) { memset(T, 0, sizeof *T); T->D = D; T->K = K; T->hat = hat; T->at.W = K > 10 ? 2048 : 1024; T->at.mx = 2048; nv_toc(T, &O[NO_TOC], &O[NO_MU], &O[NO_KINH], &O[NO_DAU]); nv_khoi_mu(T, &O[NO_MU], 1); nv_dau_dung(T, O); nv_than(T, &O[NO_AO], &O[NO_QUAN]); nv_cam_dung(T, &O[NO_TIM]); if (!T->at.tran) break; if (lan < 4) nv_tha(T); } for (int i = 0; i < NO_HET; i++) nv_bo(&O[i]);
}
