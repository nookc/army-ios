/*
 * platform.h - giao dien giua runtime (C) va nen tang (iOS ObjC / Linux harness).
 *
 * Nen tang cai dat cac ham plat_*; runtime cung cap cac ham j2n_* cho nen tang goi (an toan da luong).
 */
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------- nen tang cai dat ---------------- */
/* khung hinh moi da ve xong: fb = 0xFFRRGGBB, w*h diem (runtime giu bo dem, nen tang copy hoac dung ngay trong ham) */
void plat_present(const uint32_t *fb, int w, int h);
/* hien hop nhap chu (TextBox); khi xong goi j2n_text_done(). constraints: MIDP TextField (2 = so, 0x10000 = mat khau) */
void plat_show_textbox(const char *title, const char *text, int max_size, int constraints);
int plat_open_url(const char *url);
int plat_sms(const char *number, const char *text);
void plat_vibrate(int ms);
void plat_exit(void);
/* thu muc ghi du lieu (RMS) - ton tai, ghi duoc */
const char *plat_data_dir(void);
/* duong dan tep jar cua game */
const char *plat_jar_path(void);
/* jar nam san trong bo nho (tai nguyen exe / asset apk); NULL = doc tep plat_jar_path() */
const uint8_t *plat_jar_mem(size_t *len);
/* am thanh: tra ve handle >= 0 hoac -1 */
int plat_sound_create(const uint8_t *data, int len, const char *type);
void plat_sound_start(int h, int loops);
void plat_sound_stop(int h);
void plat_sound_close(int h);
void plat_sound_volume(int h, int level);
/* tron am thanh trong app (amtron.c, ban 84): nen tang chi mo 1 duong ra loa va lay mau 16 bit 2 kenh tu tron_lay ; tron_tao tra -1 neu khong phai WAV PCM */
int tron_tao(const uint8_t *wav, int len);
void tron_phat(int h, int lap);
void tron_dung(int h);
void tron_to(int h, int to);
void tron_dong(int h);
void tron_dang(int mo);
int tron_lay(int16_t *ra, int n, int hz);
int tron_im_lau(void);
int tron_can(void);
void plat_log(const char *s);
/* ---- mat ve 3D (OpenGL ES 3, ban 75: Chien Truong Sinh Ton). Chi nen tang nao bien dich voi -DJ2N_GL moi can cai dat.
   plat_gl_co: may co GLES 3 khong (hoi duoc bat cu luc nao). plat_gl_bat(1): xin mo mat ve phu kin man game, khong cho: 0 = dang mo, 1 = xong, -1 = hong ;
   plat_gl_bat(0): dong mat ve. plat_gl_lay: giu khoa + dua ngu canh GL ve luong goi, tra kich thuoc mat ve va khung dich ; 0 = luc nay khong duoc ve (app o nen, mat ve
   dang mat). plat_gl_nha: nha khoa. plat_gl_xong: day khung len man roi nha khoa. */
int plat_gl_co(void);
int plat_gl_bat(int bat);
int plat_gl_lay(int *w, int *h, unsigned *dich);
void plat_gl_nha(void);
void plat_gl_xong(void);
/* ban 75 (cung chi khi co -DJ2N_GL): app man DOC xoay ngang luc vao Chien Truong Sinh Ton. plat_xoay(1): xin xoay ngang, tra 1 = dang xoay, xoay xong nen tang goi
   j2n_dat_co(co man ngang) ; 0 = khong xoay (app man ngang, may khong cho). plat_xoay(0): goi j2n_dat_co(co man doc cu) ngay trong ham nay roi moi xoay ve. Goi tu luong nao cung duoc */
int plat_xoay(int ngang);
/* ghi log khan cap: chi write(), khong khoa/khong cap phat (dung trong GC, tin hieu loi) */
void plat_log_raw(const char *s);

/* ---------------- runtime cung cap ---------------- */
enum {
    J2N_KEY_PRESS = 1,
    J2N_KEY_RELEASE = 2,
    J2N_POINTER_PRESS = 3,
    J2N_POINTER_DRAG = 4,
    J2N_POINTER_RELEASE = 5,
    J2N_SIZE = 9,
    J2N_KEY_REPEAT = 10,
    J2N_GC = 13, /* tu kiem thu: chay GC tren luong su kien Java */
    J2N_POINTER2_DRAG = 14, /* avatar ban 69: ngon tay thu hai keo ; a = -((2 << 24) + (y << 12 | x)) */
};
/* khoi dong game tren luong moi; w,h = kich thuoc Canvas */
int j2n_start(const char *midlet_class, int w, int h);
/* doi co man logic luc game dang chay (xem plat_xoay) */
void j2n_dat_co(int w, int h);
/* nhu j2n_start nhung chay game ngay tren luong goi (khong tra ve khi game con chay) */
int j2n_run(const char *midlet_class, int w, int h);
void j2n_post(int type, int a, int b);
void j2n_text_done(int ok, const char *utf8);
/* v8h-31: 1 nhip quet man hinh (t_ns dong ho don dieu, vd Choreographer frameTimeNanos) - vong lap game ve khung theo nhip nay
   (khong goi = ngu theo dong ho nhu cu). j2n_vsync_mode: 0 tat, 1 khoa 30 khung/giay (mac dinh), 2 trung binh 30 ms khop nhip */
void j2n_vsync(int64_t t_ns);
extern int j2n_vsync_mode;
/* chup khung hinh hien tai (cho kiem thu): copy vao out (w*h) neu kich thuoc khop, tra ve so khung da ve */
int j2n_snapshot(uint32_t *out, int w, int h);
/* chup khung hien tai voi kich thuoc that (man phong to lon hon w x h): tra ve bo dem malloc (nguoi goi free) hoac NULL */
uint32_t *j2n_snapshot_any(int *w, int *h, int *frame_no);
/* Avatar: Canvas co ten lop trong 'names' (cach nhau dau phay, vd "FishGame") ve phong to 'scale' lan - goi truoc j2n_start */
void j2n_set_hd(const char *names, int scale);
/* Avatar HD: 1 = app xin bo anh HD x2 cua may chu (nhan vat, do, ban do ve net gap doi; toa do game giu nguyen) */
void j2n_set_hd_anh(int on);
/* May HD (ban "Avatar 250 HD"): k = 2..4 diem anh that cho 1 diem logic o moi dich ve - anh duoc phong to thong minh, bo dem
   ngoai man hinh + hinh ve + chu deu net cao; khung trinh bay co (w*k) x (h*k). 0 = tat. Goi truoc j2n_start */
void j2n_set_hd_k(int k);
/* May HD: han muc bo nho kho anh net cao (MB, mac dinh 192) - dat theo RAM cua may truoc khi chay game */
void j2n_set_hd_budget(int mb);
/* May HD: muc hieu ung 3D (0 tat, 1 khoi noi + bong do, 2 them hau ky canh). Mac dinh 2 */
void j2n_set_hd_fx(int muc);
/* May HD: le an toan cua man hinh (tai tho, goc bo tron), don vi diem logic: trai, phai, duoi (day du) + le cho vat o goc
 * man hinh ben trai / phai */
void j2n_set_hd_inset(int l, int r, int b, int gl, int gr);
/* Avatar: ket noi toi 127.0.0.1 / localhost duoc chuyen sang may chu nay: "host" (giu cong cua game) hoac "host:cong";
   NULL / "" = khong chuyen. Goi luc nao cung duoc (ap dung tu lan ket noi sau) */
void j2n_set_server(const char *spec);
/* dia chi may chu ma hoa (server.dat ghi boi DoiMayChu): 1 = hop le va da dat */
int j2n_set_server_enc(const unsigned char *d, int n);
int j2n_frames(void);
/* ban 91: bat phan tu cap nhat app (capnhat.c), goi truoc j2n_start: 1 iOS, 2 Android, 3 may tinh */
void j2n_cap_nhat(int nen);
/* Avatar: nen tang dang ky ham bat/tat ban phim he thong khi game vao/ra o go chu (show 1/0, area_bottom: day vung game
   con dung duoc tinh bang diem anh Canvas, 0 = ca man). Khong dang ky = bo qua */
void j2n_set_keyboard_hook(void (*fn)(int show, int area_bottom));
/* ---- loa mic (Avatar ban 72, runtime/tieng.c). Nen tang khong goi j2n_set_loa_mic = may khong co loa mic, app tu an nut.
   co: J2N_LM_LOA (phat duoc) | J2N_LM_MIC (thu duoc).
   loa(1 / 0): mo / dong duong phat 16 kHz mono 16 bit, nen tang keo mau bang j2n_loa_lay().
   mic(1 / 0): bat / tat thu 16 kHz mono 16 bit (tu hoi quyen micro), dua mau bang j2n_mic_dua(), bao ket qua bang j2n_mic_tt().
   Hai ham nay duoc goi tu luong game: khong duoc cho lau. j2n_loa_lay / j2n_mic_dua goi tu luong am thanh nao cung duoc (khong khoa, khong GC). */
enum { J2N_LM_LOA = 1, J2N_LM_MIC = 2 };
enum { J2N_MIC_TAT = 0, J2N_MIC_HOI = 1, J2N_MIC_THU = 2, J2N_MIC_CAM = -1 /* khong co quyen */, J2N_MIC_LOI = -2 /* mic hong, app khac giu */,
       J2N_MIC_NGAT = -3 /* cuoc goi toi, khoa man, ra khoi app */ };
void j2n_set_loa_mic(int co, void (*loa)(int bat), void (*mic)(int bat));
void j2n_loa_lay(int16_t *pcm, int n);
void j2n_mic_dua(const int16_t *pcm, int n);
void j2n_mic_tt(int tt);
/* so vung du lieu tinh GC da xet / da nhan lam goc (iOS: chi giu cua app) */
void rt_gc_roots_stats(unsigned *seen, unsigned *kept);

#ifdef __cplusplus
}
#endif
