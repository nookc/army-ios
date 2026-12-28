/* lopve.c - ban 78: lop giao dien nam tren canh 3D cua Chien Truong Sinh Ton (nut, ban do nho, ten, so) KHONG ve lai ca man moi khung nua.
 * Sau lenh ve canh 3D, moi lenh ve cua game chi duoc GHI LAI (loai, thong so, hinh nguon) kem dau cua no vao tung o 32 x 16 diem logic no cham toi.
 * Het khung: o nao co dau khac khung truoc thi xoa va ve lai dung cac lenh cham o do (cat theo o) ; o nao y nguyen thi giu, cung khong dua len GPU.
 * Truoc day moi khung xoa + ve lai + do dau ca 3,4 trieu diem anh (net x5) = 8 - 10 ms CPU, nay chi ton theo phan that su doi.
 * Lenh la (chep vung, kieu ve doc nen...) -> dl_bo(): ve het nhung gi da ghi roi khung do ve thang nhu cu. Linux thu nghiem: J2N_DLKIEM=1 so tung diem voi cach ve cu. */
enum { DL_RECT = 1, DL_ANH, DL_VUNG, DL_RGB, DL_LINE, DL_KHUNG, DL_TRON, DL_CUNG, DL_TG, DL_CHU };
typedef struct { uint8_t loai; int16_t x0, y0, x1, y1; int cx, cy, cw, ch, tx, ty, color, mau, lac, chan, chanK, phong, vq, vx, vy, kieu, a[9]; uint8_t hdp; int rgb; jobj o; uint64_t bam; } dlo;
#define DL_N 2600
static dlo dl_o[DL_N]; static int dl_n; static int dl_mo_co, dl_mo_a[6]; static uint32_t dl_mo;          /* man mo phu CA MAN HINH vua ghi (chop den luc nhay du, nen toi cua bang ket qua): neu la lenh cuoi khung thi de GPU phu, khoi ve lai ca lop moi khung */ static uint64_t dl_dem;
static uint32_t *dl_rgb; static int dl_rgbn, dl_rgbm;        /* diem anh cua drawRGB nhieu mau */
static jctx *dl_t; static jobj dl_g; static int dl_so, dl_tat = -1; static uint64_t dl_dau[DL_NO]; static int dl_biet;      /* dl_dau: dau cua hinh dang nam trong px ; dl_biet = 0: khong biet px dang co gi */
int dl_do[4];           /* thu nghiem: so lenh, so o ve lai, so khung, so lan phai bo */

static inline uint64_t dl_tron(uint64_t h, uint64_t v) { h = (h ^ v) * 0x9E3779B97F4A7C15ull; return h ^ h >> 29; }

/* bat dau ghi (vua ve xong canh 3D, dich = ca man net k) ; 0 = khong lam duoc, noi goi tu xoa vung canh nhu cu */
static int dl_bat(jctx *t, jobj self, const tgt *o) {
    if (dl_tat < 0) dl_tat = getenv("J2N_DLTAT") != NULL;
    if (dl_tat || !o->px || o->k < 1 || gfx_world) return 0;
    int w = o->w / o->k, h = o->h / o->k, ow = (w + DL_OW - 1) / DL_OW, oh = (h + DL_OH - 1) / DL_OH; if (w * o->k != o->w || h * o->k != o->h || ow * oh > DL_NO) return 0;
    if (dl_px != o->px || dl_k != o->k || dl_w != w || dl_h != h) dl_biet = 0;
    dl_px = o->px; dl_k = o->k; dl_w = w; dl_h = h; dl_ow = ow; dl_oh = oh; dl_t = t; dl_g = self; dl_n = dl_rgbn = dl_mo_co = 0; memset(dl_moi, 0, (size_t)(ow * oh) * 8); if (++dl_khung == 0) dl_khung = 1; dl_on = 1; dl_co = 0; return 1;
}
/* ghi 1 lenh ; x0 y0 x1 y1 = khung bao (diem logic tuyet doi, x1 y1 khong tinh) ; dong = 1: hinh tu doi theo gio, khung nao cung ve lai. 1 = da ghi */
static int dl_ghi(jobj self, int loai, jobj ob, uint64_t ma, int64_t x0, int64_t y0, int64_t x1, int64_t y1, int na, const int *a, int rgb, int dong) {
    if (dl_mo_co) { dl_mo_co = 0; struct O_javax_microedition_lcdui_Graphics *q = G(self), luu = *q; q->f_cx_I = q->f_cy_I = q->f_tx_I = q->f_ty_I = 0; q->f_cw_I = dl_w; q->f_ch_I = dl_h; dl_ghi(self, DL_RGB, 0, dl_mo, 0, 0, dl_w, dl_h, 6, dl_mo_a, -1, 0); *q = luu; if (!dl_on) return 0; }          /* con lenh khac ve de len: man mo phai nam dung thu tu */
    struct O_javax_microedition_lcdui_Graphics *g = G(self); int64_t cx0 = g->f_cx_I, cy0 = g->f_cy_I, cx1 = cx0 + g->f_cw_I, cy1 = cy0 + g->f_ch_I; if (cx0 < 0) cx0 = 0; if (cy0 < 0) cy0 = 0; if (cx1 > dl_w) cx1 = dl_w; if (cy1 > dl_h) cy1 = dl_h;
    if (x0 < cx0) x0 = cx0; if (y0 < cy0) y0 = cy0; if (x1 > cx1) x1 = cx1; if (y1 > cy1) y1 = cy1; if (x1 <= x0 || y1 <= y0) return 1; if (dl_n >= DL_N) { dl_bo(); return 0; }
    dlo *d = dl_o + dl_n++; d->loai = (uint8_t)loai; d->x0 = (int16_t)x0; d->y0 = (int16_t)y0; d->x1 = (int16_t)x1; d->y1 = (int16_t)y1; d->cx = (int)cx0; d->cy = (int)cy0; d->cw = (int)(cx1 - cx0); d->ch = (int)(cy1 - cy0); d->tx = g->f_tx_I; d->ty = g->f_ty_I; d->color = g->f_color_I; d->mau = g->f_hdMau_I;
    d->lac = g->f_hdLac_I; d->chan = g->f_hdChan_I; d->chanK = g->f_hdChanK_I; d->phong = g->f_hdPhong_I; d->vq = g->f_hdVq_I; d->vx = g->f_hdVx_I; d->vy = g->f_hdVy_I; d->kieu = g->f_hdKieu_I; d->hdp = g->f_hdp_Z != 0; d->rgb = rgb; d->o = ob;
    uint64_t h = dl_tron((uint64_t)loai * 0x100000001B3ull + 7, ma); h = dl_tron(h, (uint64_t)(uint32_t)d->cx << 32 | (uint32_t)d->cy); h = dl_tron(h, (uint64_t)(uint32_t)d->cw << 32 | (uint32_t)d->ch); h = dl_tron(h, (uint64_t)(uint32_t)d->tx << 32 | (uint32_t)d->ty); h = dl_tron(h, (uint64_t)(uint32_t)d->color << 32 | (uint32_t)d->mau);
    h = dl_tron(h, (uint64_t)(uint32_t)d->phong << 32 | (uint32_t)d->vq); h = dl_tron(h, (uint64_t)(uint32_t)d->vx << 32 | (uint32_t)d->vy); h = dl_tron(h, (uint64_t)(uint32_t)d->kieu << 33 | (uint64_t)d->hdp << 32 | (uint32_t)d->lac); for (int i = 0; i < 9; i++) { d->a[i] = i < na ? a[i] : 0; } for (int i = 0; i < na; i += 2) h = dl_tron(h, (uint64_t)(uint32_t)d->a[i] << 32 | (uint32_t)(i + 1 < 9 ? d->a[i + 1] : 0)); if (dong) h = dl_tron(h, ++dl_dem); d->bam = h;
    for (int j = (int)(y0 / DL_OH); j <= (int)((y1 - 1) / DL_OH); j++) { uint64_t *q = dl_moi + j * dl_ow; for (int i = (int)(x0 / DL_OW); i <= (int)((x1 - 1) / DL_OW); i++) q[i] = dl_tron(q[i], h); } return 1;
}
/* dau cua hinh nguon: so rieng cua anh, lan bi ve de, ban net cao dang dung (chua co ban net cao thi khac voi luc da co) */
static uint64_t dl_dau_anh(jctx *t, struct O_javax_microedition_lcdui_Image *im) {
    static int so; if (!im->f_so_I) im->f_so_I = ++so; if (im->f_mutable_Z) im->f_dlk_I = dl_khung; int stride, sc, kind; hd_ent *pin; const uint32_t *p = img_px(t, im, dl_k, &stride, &sc, &kind, &pin); uint64_t h = dl_tron((uint64_t)(uint32_t)im->f_so_I << 32 | (uint32_t)im->f_doi_I, pin ? (uint64_t)(pin - hd_tab + 1) << 32 | pin->gen : (uint64_t)(uintptr_t)p); if (pin) hd_put(pin); return h;
}
static void dl_goi(const dlo *d) {          /* goi lai dung ham ve cua game */
    jctx *t = dl_t; jobj g = dl_g; const int *a = d->a; switch (d->loai) {
    case DL_RECT: N_javax_microedition_lcdui_Graphics_fillRect(t, g, a[0], a[1], a[2], a[3]); break; case DL_ANH: N_javax_microedition_lcdui_Graphics_drawImage0(t, g, d->o, a[0], a[1], a[2]); break;
    case DL_VUNG: N_javax_microedition_lcdui_Graphics_drawRegion0(t, g, d->o, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]); break; case DL_LINE: N_javax_microedition_lcdui_Graphics_drawLine(t, g, a[0], a[1], a[2], a[3]); break; case DL_KHUNG: N_javax_microedition_lcdui_Graphics_drawRect(t, g, a[0], a[1], a[2], a[3]); break;
    case DL_TRON: round_rect(t, g, a[0], a[1], a[2], a[3], a[4], a[5], a[6]); break; case DL_CUNG: arc(t, g, a[0], a[1], a[2], a[3], a[4], a[5], a[6]); break; case DL_TG: N_javax_microedition_lcdui_Graphics_fillTriangle(t, g, a[0], a[1], a[2], a[3], a[4], a[5]); break; case DL_CHU: N_javax_microedition_lcdui_Graphics_drawText(t, g, d->o, a[0], a[1], a[2]); break;
    case DL_RGB: { tgt o; if (target(t, g, &o)) rgb_ve(&o, d->rgb >= 0 ? dl_rgb + d->rgb : 0, (uint32_t)a[5], a[2], a[0] + o.tx, a[1] + o.ty, a[2], a[3], a[4]); break; } }
}
static void dl_dat(const dlo *d, int x0, int y0, int x1, int y1) {          /* trang thai cua Graphics luc ghi, vung cat thu lai trong o */
    struct O_javax_microedition_lcdui_Graphics *g = G(dl_g); int a = d->cx > x0 ? d->cx : x0, b = d->cy > y0 ? d->cy : y0, c = d->cx + d->cw < x1 ? d->cx + d->cw : x1, e = d->cy + d->ch < y1 ? d->cy + d->ch : y1; g->f_cx_I = a; g->f_cy_I = b; g->f_cw_I = c > a ? c - a : 0; g->f_ch_I = e > b ? e - b : 0;
    g->f_tx_I = d->tx; g->f_ty_I = d->ty; g->f_color_I = d->color; g->f_hdMau_I = d->mau; g->f_hdLac_I = d->lac; g->f_hdChan_I = d->chan; g->f_hdChanK_I = d->chanK; g->f_hdPhong_I = d->phong; g->f_hdVq_I = d->vq; g->f_hdVx_I = d->vx; g->f_hdVy_I = d->vy; g->f_hdKieu_I = d->kieu; g->f_hdp_Z = d->hdp;
}
static void dl_ve_lai(int x0, int y0, int x1, int y1) {          /* xoa vung nay (diem logic) roi ve lai moi lenh cham toi no */
    int k = dl_k, W = dl_w * k; for (int y = y0 * k; y < y1 * k; y++) memset(dl_px + (size_t)y * W + x0 * k, 0, (size_t)(x1 - x0) * k * 4);
    for (int i = 0; i < dl_n; i++) { const dlo *d = dl_o + i; if (d->x0 >= x1 || d->x1 <= x0 || d->y0 >= y1 || d->y1 <= y0) continue; dl_dat(d, x0, y0, x1, y1); dl_goi(d); }
}
#if defined(__linux__) && !defined(__ANDROID__)
static void dl_kiem(void) {          /* thu nghiem: ve lai ca khung theo cach cu vao bo dem trong, so tung diem */
    size_t n = (size_t)dl_w * dl_k * dl_h * dl_k; uint32_t *b = (uint32_t *)malloc(n * 4); memcpy(b, dl_px, n * 4); memset(dl_px, 0, n * 4); static long kh, saiKh; for (int i = 0; i < dl_n; i++) { dl_dat(dl_o + i, 0, 0, dl_w, dl_h); dl_goi(dl_o + i); } long s = 0; int X = -1, Y = -1; for (size_t i = 0; i < n; i++) if (b[i] != dl_px[i]) { if (!s) { X = (int)(i % (size_t)(dl_w * dl_k)); Y = (int)(i / (size_t)(dl_w * dl_k)); } s++; }
    kh++; if (s) { saiKh++; if (saiKh < 40) { fprintf(stderr, "[dl] KHAC %ld diem, dau tien (%d, %d) = o logic (%d, %d): moi %08x cu %08x\n", s, X, Y, X / dl_k, Y / dl_k, b[(size_t)Y * dl_w * dl_k + X], dl_px[(size_t)Y * dl_w * dl_k + X]); for (int i = 0; i < dl_n; i++) { const dlo *d = dl_o + i; if (X / dl_k >= d->x0 && X / dl_k < d->x1 && Y / dl_k >= d->y0 && Y / dl_k < d->y1) fprintf(stderr, "   lenh %d loai %d a %d %d %d %d %d %d %d mau %x phong %d vq %d\n", i, d->loai, d->a[0], d->a[1], d->a[2], d->a[3], d->a[4], d->a[5], d->a[6], d->mau, d->phong, d->vq); } } }
    if (kh % 300 == 0) fprintf(stderr, "[dl] da so %ld khung, %ld khung khac\n", kh, saiKh); free(b);
}
#endif
static void dl_ve(void) {          /* het khung: ve lai cac o vua doi */
    int n = dl_ow * dl_oh; static uint8_t ban[DL_NO]; int c = 0; for (int i = 0; i < n; i++) c += ban[i] = !dl_biet || dl_moi[i] != dl_dau[i]; dl_do[0] += dl_n; dl_do[1] += c; dl_do[2]++; if (!c) return;
    struct O_javax_microedition_lcdui_Graphics *g = G(dl_g), luu = *g;
    for (int j = 0; j < dl_oh; j++) for (int i = 0; i < dl_ow; i++) { if (!ban[j * dl_ow + i]) continue; int i1 = i, j1 = j + 1; while (i1 < dl_ow && ban[j * dl_ow + i1]) i1++; for (; j1 < dl_oh; j1++) { int du = 1; for (int q = i; q < i1 && du; q++) du = ban[j1 * dl_ow + q]; if (!du) break; } for (int a = j; a < j1; a++) memset(ban + a * dl_ow + i, 0, (size_t)(i1 - i));
        dl_ve_lai(i * DL_OW, j * DL_OH, i1 * DL_OW < dl_w ? i1 * DL_OW : dl_w, j1 * DL_OH < dl_h ? j1 * DL_OH : dl_h); }
    memcpy(dl_dau, dl_moi, (size_t)n * 8); dl_biet = 1;
#if defined(__linux__) && !defined(__ANDROID__)
    if (getenv("J2N_DLKIEM")) dl_kiem();
#endif
    *g = luu;
}
/* het khung ; 1 = khung nay dung lop ghi lai: dl_moi la dau cua tung o dang nam trong px */
static int dl_xong(const uint32_t *px) { int r = dl_on && px == dl_px; if (r) { if (dl_mo_co) { dl_mo_co = 0;
#ifdef J2N_GL
    g3_phu = dl_mo;
#endif
    } dl_on = 0; dl_ve(); dl_co = 1; } else { dl_on = 0; if (!dl_co || px != dl_px) dl_biet = 0; r = 0; } dl_co = 0; return r; }
/* giua khung gap lenh khong ghi duoc: ve het phan da ghi, phan con lai cua khung ve thang */
static void dl_bo(void) { if (!dl_on) return; int mo = dl_mo_co; dl_mo_co = 0; dl_on = 0; dl_biet = 0; dl_ve(); if (mo) { tgt o = {dl_px, dl_w * dl_k, dl_h * dl_k, dl_k, 0, 0, dl_w, dl_h, 0, 0, 0, 0}; rgb_ve(&o, 0, dl_mo, 0, 0, 0, dl_w, dl_h, 1); } dl_biet = 0; dl_do[3]++; }
