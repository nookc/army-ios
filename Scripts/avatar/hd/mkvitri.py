#!/usr/bin/env python3
"""Sinh farmfx/HdViTri.java: vi tri vat trang tri ban HD theo ban do + chu de.  python3 mkvitri.py <tep HdViTri.java>"""
import sys
TEN = ["cong_hoa", "khung_anh", "huong_duong", "rom_bi", "bu_nhin", "co_day", "cay_thong", "nguoi_tuyet", "ong_noel", "hop_qua",
       "cong_tim", "chu_love", "gau_tim", "cong_bong", "sao_vui", "bi_ngo", "cay_ma", "bia_mo", "canh_tt", "dai_phun", "khi_cau",
       "xich_du", "den_long", "chau_hoa", "cong_trai", "bi_chong", "nen", "vac_thuoc", "bi_to", "la_thu", "mang_nhen", "bu_nhin_bi",
       "cay_den", "gau_trang", "xe_tuyet", "qua_cau", "bo_hoa", "bong_tim", "banh_kem", "mang_tuyet",
       "cay_thong_to", "bi_khong_lo", "dau_lau_to",
       # ban 36: Giang sinh phu tuyet ca ban do (HdTrangTri.tuDat dat theo bo cuc moi ban do + vai cho dat tay o day)
       "keo_gay", "keo_mut", "keo_mut2", "pha_le", "qua_nho", "tat_noel", "canh_cut", "gau_noel", "thong_tuyet", "nguoi_tuyet2", "cay_bang",
       # ban 37: Tet Nguyen Dan (chu de 7)
       "mai_to", "dao_chau", "chau_quat", "den_long_tet", "banh_chung", "cuc_vang", "den_long_nho", "hop_mut", "bang_tet",
       # ban 37: Nam moi 2027 - phao hoa (chu de 8)
       "bang_2027", "chum_bong", "hop_qua_vang", "den_sao", "gian_phao", "mu_tiec", "keo_no",
       # ban 37: Keo ngot (chu de 9), Hoa anh dao (chu de 10)
       "nha_keo", "keo_mut_cao", "cupcake_to", "kem_que", "cay_keo_bong", "keo_gay2", "keo_deo", "banh_quy",
       "anh_dao_to", "den_da", "chau_anh_dao", "o_giay", "den_giay", "canh_hoa_dong",
       # ban 37: Trung thu (chu de 11), Mua he bien (chu de 12)
       "den_ong_sao_to", "den_ca_chep", "tho_ngoc", "mam_banh", "banh_tt", "den_sao_nho",
       "dua_bien_to", "du_bien", "phao_boi", "lau_cat", "van_luot", "bong_bien", "xo_cat", "dua_nuoc",
       # ban 37: Mua thu (chu de 13), Thieu nhi (chu de 14)
       "cay_phong_to", "dong_la", "gio_tao", "xe_bi_ngo", "nam_thu", "qua_thong",
       "vong_quay_ngua", "chong_chong", "ngua_bap_benh", "gau_bong", "khoi_go", "bong_da",
       # ban 37: Dai duong (chu de 15), Rung than tien (chu de 16)
       "lau_dai_bien", "san_ho", "rong_bien", "ruong_bau", "sao_bien_da", "vo_so", "ngoc_trai",
       "nha_nam", "nam_sang", "den_tien", "hoa_pha_le", "dom_dom_lo",
       # ban 37: nang cap chu de cu len kieu phu kin ban do - Tinh nhan (2), Vui nhon (3), Cong vien hoa (5), Co hon (6)
       "cay_tinh_yeu", "ghe_tim", "hop_socola", "hom_thu_tinh", "nen_tim",
       "banh_kem_to", "hop_lo_xo", "xe_bong_ngo", "keo_bong_gon",
       "thap_hoa", "chau_tulip", "binh_tuoi", "xe_hoa",
       "mam_cung", "den_long_trang", "lo_hoa_vang", "bat_huong"]
# app 74: moi chu de co them day giang (day_), cong chao o loi ra phia sau Cong vien (cong_), mon treo tren cot den duong (tr_) - HdTrangTri.giangDay
TEN += ["%s_%d" % (t, k) for t in ("day", "cong", "tr") for k in range(1, 17)] + ["rai_%d_%d" % (k, i) for k in range(1, 17) for i in (0, 1)]
# app 86: Pho den long (chu de 17)
TEN += ["day_17", "cong_17", "tr_17", "rai_17_0", "rai_17_1", "den_tang", "cot_den_mau", "tu_cau", "tu_cau_hong", "hd_rao", "xich_du_den", "den_sen_to", "den_sen", "den_sen_vang", "den_xanh", "den_tim"]
I = {n: i for i, n in enumerate(TEN)}
V = []


def dat(map_, cd, ten, *xy):
    for k in range(0, len(xy), 2):
        V.append((map_, cd, I[ten], xy[k], xy[k + 1]))


# NGUYEN TAC (quan tri 01/12: "chi trang tri bui cay khung canh, dung lam vuong duong di, bo het may cai vuong cho duong" + anh
# mau cong vien Giang sinh): vat trang tri CHI dat tren THAM CO 2 ben loi di (cot den treo vong hoa, nguoi tuyet, cay nho, hop qua
# xep canh loi vao), KHONG dat tren san gach / duong dat. Tren san chi co vat PHANG nam sat dat (mang tuyet, la rung) - nhan vat
# di de len duoc. Luoi o (24 x 24) lay tu game (HdTrangTri.dumpO): ma o 4 / 5 = co. Cuoi tep co kiem tra: vat khong phang ma
# chan khong nam tren o co la bao loi.
PHANG = ('la_thu', 'mang_tuyet', 'canh_hoa_dong')
# ban 35 (quan tri 05/12 gui anh dung giua bai co hoa vang phia tren quang truong Cong vien: "ve cay thong hoac trang tri theo chu de no o day,
# chinh giua nhu nay, cay thong phai to dep, halowin thi thay bang bi, qua bi, voi ca them chu de co hon ... o day se co mot dau lau to dep"):
# VAT GIUA dat dung giua Cong vien (x 528, chan o mep duoi bai co hang 2) - to hon o nen khong xet o chan
GIUA = ('cay_thong_to', 'bi_khong_lo', 'dau_lau_to', 'cay_bang', 'mai_to', 'bang_tet', 'bang_2027', 'nha_keo', 'anh_dao_to', 'den_ong_sao_to', 'dua_bien_to', 'cay_phong_to', 'vong_quay_ngua', 'lau_dai_bien', 'nha_nam', 'cay_tinh_yeu', 'banh_kem_to', 'thap_hoa', 'den_tang')
TREO = ('mang_nhen', 'den_long', 'co_day')          # treo cao / giang ngang tren co: khong xet o chan
LUOI = {
    11: """28 32 32 9 9 9 32 28 32 28 9 9 43 43 43 43 9 9 9 28 32 32 32 28 32 32 9 9 43 43 9 9 32 32 9 32 9 32 9 9 9 32 32 28
31 4 5 5 22 23 4 5 98 4 24 6 2 0 2 0 6 24 4 5 22 23 4 5 4 5 12 1 0 0 1 12 5 4 5 4 22 23 5 22 23 4 4 31
31 24 4 4 6 6 4 4 4 24 6 1 0 2 0 0 2 6 24 4 6 6 4 5 5 12 0 0 1 0 1 1 12 5 5 4 6 6 4 6 6 4 24 31""",
    9: """33 33 33 33 28 33 33 33 33 33 33 33 33 33 33 28 33 33 33 33 33 33 33 33 33 33 28 33 33 33 33 33 33 28 32 32 32 32 32 28 32 32
24 2 1 0 5 4 96 96 96 24 4 4 4 4 4 4 24 4 4 4 5 4 4 4 5 4 4 4 5 5 5 5 4 5 98 4 0 0 5 0 5 4""",
}
# o co nhung dang co nha / quay (loai o khac 80) o khu giai tri: cot bi chiem tren hang 1
BAN_9 = set([1, 2, 3, 6, 7, 8, 11, 12, 13, 14, 17, 18, 21, 22, 23, 28, 29, 30, 31, 34, 36, 37, 39])


def co(map_, x, y):
    if map_ not in LUOI:
        return True
    hang = [[int(v) for v in l.split()] for l in LUOI[map_].split('\n')]
    c, r = x // 24, y // 24
    if r < 0 or r >= len(hang) or c < 0 or c >= len(hang[r]):
        return False
    if map_ == 9 and c in BAN_9:
        return False
    return hang[r][c] in (4, 5)


# ================= Cong vien (11): 1056 x 192. Tham co: hang o 1 - 2 (y 24..72), 3 khoang: x 24..240, 432..624, 768..1032;
# 2 loi vao lat gach: x 240..432 va 624..768; san gach y 72..167.
CV = 11
# app 74: vat trang tri ve lai (to va chi tiet hon) -> gian cho: trai 60 / 130 / 204, giua 474 / 528 / 598, phai 806 / 850 / 924 / 996 (giua chung la ghe da); vat nho hang tren 228, 780.
# Bo khinh khi cau, xich du, day den long, anh canh, day co, chau hoa chung: da co day giang + cong chao rieng cua tung chu de (HdTrangTri.giangDay)
def cv(cd, to, haiBen, trai, phai, nho, them=()):
    """to: vat giua ; haiBen: 2 ben vat giua ; trai: (60, 204) ; phai: (806, 850, 924, 996) ; nho: (228, 780)"""
    dat(CV, cd, to, 528, 70); dat(CV, cd, haiBen, 474, 66, 598, 66)
    for t, x, y in zip(trai, (50, 212), (62, 66)): dat(CV, cd, t, x, y)          # app 86: 60 -> 50, 204 -> 212: khong che NPC Than Tai Xiu (80, 50), bien KHU (188)
    for t, x, y in zip(phai, (806, 850, 924, 996), (66, 68, 66, 62)): dat(CV, cd, t, x, y)
    for t, x in zip(nho, (228, 780)): dat(CV, cd, t, x, 46)
    for t in them: dat(CV, cd, *t)


cv(1, 'cay_bang', 'nguoi_tuyet2', ('thong_tuyet', 'gau_trang'), ('nguoi_tuyet', 'xe_tuyet', 'hop_qua', 'ong_noel'), ('canh_cut', 'canh_cut'))
dat(0, 1, 'hop_qua', 356, 100); dat(0, 1, 'qua_nho', 342, 106)
cv(2, 'cay_tinh_yeu', 'gau_tim', ('bong_tim', 'bo_hoa'), ('bong_tim', 'chu_love', 'hom_thu_tinh', 'ghe_tim'), ('hop_socola', 'nen_tim'))
cv(3, 'banh_kem_to', 'sao_vui', ('chum_bong', 'hop_lo_xo'), ('hop_lo_xo', 'xe_bong_ngo', 'keo_bong_gon', 'banh_kem'), ('keo_bong_gon', 'mu_tiec'))
cv(4, 'bi_khong_lo', 'nen', ('bu_nhin_bi', 'bi_chong'), ('bia_mo', 'vac_thuoc', 'cay_ma', 'bu_nhin_bi'), ('bi_chong', 'bi_chong'), [('mang_nhen', 444, 40, 1012, 40)])
dat(CV, 4, 'la_thu', 210, 120, 360, 110, 540, 150, 760, 130, 920, 150)
cv(6, 'dau_lau_to', 'nen', ('cay_ma', 'bia_mo'), ('bia_mo', 'mam_cung', 'lo_hoa_vang', 'den_long_trang'), ('nen', 'bat_huong'), [('mang_nhen', 444, 40)])
cv(5, 'thap_hoa', 'chau_tulip', ('huong_duong', 'xe_hoa'), ('chau_hoa', 'xe_hoa', 'binh_tuoi', 'huong_duong'), ('chau_tulip', 'chau_tulip'))
cv(7, 'mai_to', 'dao_chau', ('den_long_tet', 'chau_quat'), ('chau_quat', 'banh_chung', 'dao_chau', 'den_long_tet'), ('cuc_vang', 'cuc_vang'), [('hop_mut', 156, 66)])
cv(8, 'bang_2027', 'den_sao', ('gian_phao', 'chum_bong'), ('chum_bong', 'hop_qua_vang', 'gian_phao', 'den_sao'), ('mu_tiec', 'keo_no'))
cv(9, 'nha_keo', 'keo_mut_cao', ('cay_keo_bong', 'kem_que'), ('cay_keo_bong', 'cupcake_to', 'kem_que', 'keo_mut_cao'), ('keo_gay2', 'keo_gay2'), [('keo_deo', 156, 66)])
cv(10, 'anh_dao_to', 'den_da', ('den_da', 'chau_anh_dao'), ('chau_anh_dao', 'o_giay', 'den_giay', 'den_da'), ('den_giay', 'den_giay'))
cv(11, 'den_ong_sao_to', 'den_ca_chep', ('den_ca_chep', 'tho_ngoc'), ('tho_ngoc', 'mam_banh', 'den_sao_nho', 'den_ca_chep'), ('den_sao_nho', 'den_sao_nho'), [('banh_tt', 156, 66)])
cv(12, 'dua_bien_to', 'phao_boi', ('van_luot', 'lau_cat'), ('du_bien', 'lau_cat', 'phao_boi', 'van_luot'), ('bong_bien', 'xo_cat'), [('dua_nuoc', 156, 66)])
cv(13, 'cay_phong_to', 'dong_la', ('bu_nhin', 'xe_bi_ngo'), ('xe_bi_ngo', 'gio_tao', 'dong_la', 'bu_nhin'), ('nam_thu', 'qua_thong'), [('la_thu', 290, 140, 620, 120, 920, 150)])
cv(14, 'vong_quay_ngua', 'gau_bong', ('chong_chong', 'ngua_bap_benh'), ('ngua_bap_benh', 'gau_bong', 'khoi_go', 'chong_chong'), ('khoi_go', 'bong_da'))
cv(15, 'lau_dai_bien', 'rong_bien', ('rong_bien', 'san_ho'), ('san_ho', 'ruong_bau', 'sao_bien_da', 'rong_bien'), ('vo_so', 'ngoc_trai'))
cv(16, 'nha_nam', 'den_tien', ('den_tien', 'nam_sang'), ('nam_sang', 'hoa_pha_le', 'nam_sang', 'den_tien'), ('hoa_pha_le', 'dom_dom_lo'), [('dom_dom_lo', 156, 66)])

cv(17, 'den_tang', 'cot_den_mau', ('tu_cau_hong', 'tu_cau'), ('hd_rao', 'den_sen_to', 'cot_den_mau', 'hd_rao'), ('den_sen', 'den_sen_vang'), [('den_xanh', 156, 66)])

# ================= Khu giai tri (9): 1008 x 192. Chi co 1 dai co hep truoc day nha (hang o 1, y 24..48), con lai la san gach.
# O co trong (khong co nha / quay): x 96..144, 240..264, 360..384, 456..504, 576..672, 768..816, 840..864, 912..936, 960..1008
GT = 9
dat(GT, 1, 'thong_tuyet', 612, 44); dat(GT, 1, 'nguoi_tuyet2', 252, 46, 804, 46); dat(GT, 1, 'nguoi_tuyet', 468, 46)
dat(GT, 1, 'keo_gay', 132, 44, 372, 44, 660, 44, 972, 44)
dat(GT, 1, 'hop_qua', 588, 46, 852, 46); dat(GT, 1, 'gau_noel', 492, 46); dat(GT, 1, 'qua_cau', 924, 46)
dat(GT, 2, 'bo_hoa', 252, 46, 468, 46, 804, 46, 972, 46); dat(GT, 2, 'bong_tim', 132, 44, 372, 44, 660, 44, 924, 44)
dat(GT, 2, 'gau_tim', 588, 46, 852, 46); dat(GT, 2, 'nen_tim', 612, 46)
dat(GT, 3, 'sao_vui', 252, 46, 468, 46, 804, 46); dat(GT, 3, 'banh_kem', 852, 46)
dat(GT, 3, 'bong_tim', 132, 44, 372, 44, 972, 44); dat(GT, 3, 'hop_lo_xo', 612, 46); dat(GT, 3, 'keo_bong_gon', 924, 46, 660, 44)
dat(GT, 4, 'bi_to', 612, 46); dat(GT, 4, 'bi_chong', 252, 46, 468, 46, 804, 46, 972, 46); dat(GT, 4, 'nen', 132, 46, 372, 46, 660, 46, 924, 46)
dat(GT, 4, 'bu_nhin_bi', 852, 46); dat(GT, 4, 'vac_thuoc', 588, 46)
dat(GT, 4, 'la_thu', 420, 120, 480, 160, 600, 110, 660, 160, 380, 150, 700, 130)
dat(GT, 6, 'nen', 132, 46, 372, 46, 660, 46, 924, 46); dat(GT, 6, 'bia_mo', 612, 46, 252, 46); dat(GT, 6, 'cay_ma', 852, 46)
dat(GT, 6, 'den_long_trang', 468, 46, 804, 46); dat(GT, 6, 'bat_huong', 972, 46)
dat(GT, 5, 'chau_tulip', 252, 46, 804, 46, 468, 46); dat(GT, 5, 'binh_tuoi', 372, 44, 924, 46); dat(GT, 5, 'xe_hoa', 624, 46)
dat(GT, 7, 'bang_tet', 624, 46); dat(GT, 7, 'dao_chau', 252, 46, 804, 46); dat(GT, 7, 'chau_quat', 480, 46); dat(GT, 7, 'den_long_tet', 120, 44, 984, 44)
dat(GT, 7, 'cuc_vang', 372, 44, 924, 46); dat(GT, 7, 'den_long_nho', 852, 46)
dat(GT, 8, 'gian_phao', 624, 46); dat(GT, 8, 'den_sao', 252, 46, 804, 46); dat(GT, 8, 'chum_bong', 480, 46, 120, 44, 984, 44)
dat(GT, 8, 'hop_qua_vang', 372, 44, 924, 46); dat(GT, 8, 'keo_no', 852, 46)
dat(GT, 9, 'cay_keo_bong', 624, 46); dat(GT, 9, 'keo_mut_cao', 252, 46, 804, 46); dat(GT, 9, 'cupcake_to', 480, 46); dat(GT, 9, 'kem_que', 120, 44, 984, 44)
dat(GT, 9, 'keo_deo', 372, 44, 924, 46); dat(GT, 9, 'banh_quy', 852, 46)
dat(GT, 10, 'chau_anh_dao', 624, 46); dat(GT, 10, 'den_da', 252, 46, 804, 46); dat(GT, 10, 'o_giay', 480, 46); dat(GT, 10, 'den_giay', 120, 44, 984, 44, 372, 44, 924, 46)
dat(GT, 10, 'canh_hoa_dong', 420, 120, 600, 110, 700, 150)
dat(GT, 11, 'mam_banh', 624, 46); dat(GT, 11, 'den_ca_chep', 252, 46, 804, 46); dat(GT, 11, 'tho_ngoc', 480, 46); dat(GT, 11, 'den_sao_nho', 120, 44, 984, 44, 372, 44, 924, 46)
dat(GT, 11, 'banh_tt', 852, 46)
dat(GT, 12, 'du_bien', 624, 46, 252, 46, 804, 46); dat(GT, 12, 'lau_cat', 480, 46); dat(GT, 12, 'van_luot', 120, 44, 984, 44); dat(GT, 12, 'bong_bien', 372, 44)
dat(GT, 12, 'dua_nuoc', 924, 46, 852, 46)
dat(GT, 13, 'xe_bi_ngo', 624, 46); dat(GT, 13, 'dong_la', 252, 46, 804, 46); dat(GT, 13, 'bu_nhin', 480, 46); dat(GT, 13, 'gio_tao', 120, 44, 984, 44)
dat(GT, 13, 'nam_thu', 372, 44, 924, 46); dat(GT, 13, 'qua_thong', 852, 46); dat(GT, 13, 'la_thu', 420, 120, 600, 110, 700, 150)
dat(GT, 14, 'ngua_bap_benh', 624, 46); dat(GT, 14, 'chong_chong', 252, 46, 804, 46, 120, 44, 984, 44); dat(GT, 14, 'gau_bong', 480, 46)
dat(GT, 14, 'khoi_go', 372, 44, 924, 46); dat(GT, 14, 'bong_da', 852, 46)
dat(GT, 15, 'san_ho', 624, 46, 252, 46, 804, 46); dat(GT, 15, 'rong_bien', 480, 46, 120, 44, 984, 44); dat(GT, 15, 'ruong_bau', 372, 44)
dat(GT, 15, 'sao_bien_da', 924, 46); dat(GT, 15, 'vo_so', 852, 46)
dat(GT, 16, 'nam_sang', 624, 46, 480, 46); dat(GT, 16, 'den_tien', 252, 46, 804, 46, 120, 44, 984, 44); dat(GT, 16, 'hoa_pha_le', 372, 44, 924, 46)
dat(GT, 16, 'dom_dom_lo', 852, 46)

dat(GT, 17, 'hd_rao', 624, 46); dat(GT, 17, 'tu_cau', 252, 46); dat(GT, 17, 'tu_cau_hong', 804, 46); dat(GT, 17, 'den_sen_to', 466, 46); dat(GT, 17, 'cot_den_mau', 120, 44, 984, 44)
dat(GT, 17, 'den_xanh', 372, 44); dat(GT, 17, 'den_tim', 924, 46); dat(GT, 17, 'den_sen', 852, 46)

# ================= Nong trai chung (25): 648 x 168; cong FARM cu o (207, 20), duong dat y 68..148, loi qua cong x ~160..255.
# Vat dat tren bo co phia tren duong (y <= 66), ngoai loi qua cong va loi vao CUA HANG (x 360..408, app 74).
# cong_trai = -2: anh cong FARM goc da bi thay bang anh trong suot (hdx/0976e328.png) nen cong moi PHAI luon duoc ve,
# ke ca khi chu de = 0 (truoc day -1 -> quan tri tat chu de la mat cong)
NT = 25
dat(NT, -2, 'cong_trai', 207, 21); dat(NT, -3, 'huong_duong', 148, 60, 266, 62); dat(NT, -3, 'rom_bi', 438, 64); dat(NT, -3, 'bu_nhin', 575, 64)
dat(NT, 1, 'nguoi_tuyet2', 306, 66); dat(NT, 1, 'keo_gay', 120, 64, 345, 64); dat(NT, 1, 'gau_noel', 494, 66); dat(NT, 1, 'hop_qua', 524, 66)
dat(NT, 1, 'thong_tuyet', 148, 60, 266, 62); dat(NT, 1, 'xe_tuyet', 444, 64); dat(NT, 1, 'canh_cut', 575, 64)
dat(NT, 2, 'bo_hoa', 306, 66, 120, 66); dat(NT, 2, 'bong_tim', 470, 66); dat(NT, 2, 'hom_thu_tinh', 508, 66)
dat(NT, 3, 'sao_vui', 306, 66); dat(NT, 3, 'banh_kem', 470, 66); dat(NT, 3, 'xe_bong_ngo', 508, 66); dat(NT, 3, 'keo_bong_gon', 120, 64)
dat(NT, 5, 'chau_tulip', 306, 66, 120, 64); dat(NT, 5, 'xe_hoa', 470, 66); dat(NT, 5, 'binh_tuoi', 508, 66)
dat(NT, 4, 'bi_chong', 306, 66, 120, 66); dat(NT, 4, 'nen', 100, 66, 286, 66); dat(NT, 4, 'bu_nhin_bi', 470, 66)
dat(NT, 4, 'la_thu', 100, 100, 220, 120, 340, 96, 460, 126, 560, 100, 300, 140)
dat(NT, 6, 'nen', 100, 66, 286, 66); dat(NT, 6, 'bia_mo', 306, 66); dat(NT, 6, 'cay_ma', 470, 66); dat(NT, 6, 'mam_cung', 508, 66)
dat(NT, 6, 'den_long_trang', 148, 60, 432, 64)
dat(NT, 7, 'dao_chau', 433, 64); dat(NT, 7, 'chau_quat', 266, 62); dat(NT, 7, 'bang_tet', 116, 64); dat(NT, 7, 'den_long_tet', 306, 66, 575, 64)
dat(NT, 7, 'banh_chung', 508, 66); dat(NT, 7, 'cuc_vang', 345, 64)
dat(NT, 8, 'den_sao', 148, 60, 266, 62); dat(NT, 8, 'gian_phao', 432, 64); dat(NT, 8, 'chum_bong', 306, 66, 575, 64)
dat(NT, 8, 'hop_qua_vang', 508, 66); dat(NT, 8, 'mu_tiec', 120, 64)
dat(NT, 9, 'cay_keo_bong', 148, 60, 575, 64); dat(NT, 9, 'keo_mut_cao', 266, 62); dat(NT, 9, 'cupcake_to', 432, 64); dat(NT, 9, 'kem_que', 306, 66)
dat(NT, 9, 'keo_deo', 508, 66); dat(NT, 9, 'keo_gay2', 120, 64)
dat(NT, 10, 'chau_anh_dao', 148, 60, 432, 64); dat(NT, 10, 'den_da', 266, 62, 575, 64); dat(NT, 10, 'o_giay', 508, 66); dat(NT, 10, 'den_giay', 306, 66, 120, 64)
dat(NT, 10, 'canh_hoa_dong', 100, 100, 340, 96, 560, 100)
dat(NT, 11, 'den_ca_chep', 148, 60, 575, 64); dat(NT, 11, 'tho_ngoc', 266, 62); dat(NT, 11, 'mam_banh', 432, 64); dat(NT, 11, 'den_sao_nho', 306, 66, 120, 64)
dat(NT, 11, 'banh_tt', 508, 66)
dat(NT, 12, 'du_bien', 148, 60, 432, 64); dat(NT, 12, 'van_luot', 266, 62); dat(NT, 12, 'lau_cat', 508, 66); dat(NT, 12, 'phao_boi', 575, 64)
dat(NT, 12, 'bong_bien', 306, 66); dat(NT, 12, 'xo_cat', 120, 64)
dat(NT, 13, 'xe_bi_ngo', 148, 60, 432, 64); dat(NT, 13, 'bu_nhin', 575, 64); dat(NT, 13, 'dong_la', 266, 62); dat(NT, 13, 'gio_tao', 508, 66)
dat(NT, 13, 'nam_thu', 306, 66, 120, 64); dat(NT, 13, 'la_thu', 100, 100, 340, 96, 560, 100)
dat(NT, 14, 'chong_chong', 148, 60, 575, 64); dat(NT, 14, 'ngua_bap_benh', 266, 62); dat(NT, 14, 'gau_bong', 432, 64); dat(NT, 14, 'khoi_go', 508, 66)
dat(NT, 14, 'bong_da', 306, 66, 120, 64)
dat(NT, 15, 'san_ho', 148, 60, 432, 64); dat(NT, 15, 'rong_bien', 266, 62, 575, 64); dat(NT, 15, 'ruong_bau', 508, 66); dat(NT, 15, 'sao_bien_da', 306, 66)
dat(NT, 15, 'vo_so', 120, 64)
dat(NT, 16, 'nam_sang', 148, 60, 432, 64); dat(NT, 16, 'den_tien', 266, 62, 575, 64); dat(NT, 16, 'hoa_pha_le', 306, 66); dat(NT, 16, 'dom_dom_lo', 508, 66)
dat(NT, 16, 'hoa_pha_le', 120, 64)

dat(NT, 17, 'cot_den_mau', 148, 60, 575, 64); dat(NT, 17, 'tu_cau', 266, 62); dat(NT, 17, 'hd_rao', 432, 64); dat(NT, 17, 'den_sen_to', 508, 66); dat(NT, 17, 'den_sen', 306, 66); dat(NT, 17, 'den_tim', 120, 64)

# ---- kiem tra: khong vat nao (tru vat phang / vat treo) dung tren o khong phai co; nong trai: y <= 66 va ngoai loi cong
loi = 0
for (m, cd, t, x, y) in V:
    ten = TEN[t]
    if ten in PHANG or ten in TREO or ten in GIUA or ten == 'cong_trai':
        continue
    if m == 0 and cd == 1 and 330 <= x <= 370 and ten in ('hop_qua', 'qua_nho'):
        continue                    # ban 51: hop qua sat chan cay thong (quan tri yeu cau cho can doi)
    ok = co(m, x, y) if m in LUOI else (y <= 66 and not (160 <= x <= 255))
    if not ok:
        print('VUONG DUONG:', m, cd, ten, x, y); loi += 1
assert loi == 0, 'co vat nam tren duong di'

out = ['/**', ' * Vi tri vat trang tri ban HD - TEP SINH TU DONG boi Scripts/avatar/hd/mkvitri.py (sua o do roi chay lai).',
       ' * Moi vat 5 so: ma ban do, chu de (-2 LUON co ke ca khi quan tri tat chu de - vat thay han anh goc nhu cong nong trai;', ' * -1 vat chung chu de 1..5, -3 vat chung chu de 2..5 (khong Giang sinh), 1 Giang sinh, 2 Tinh nhan, 3 Vui nhon, 4 Halloween, 6 Co hon, 7.. chu de moi),',
       ' * so anh (HdTrangTri.TEN), x, y (diem chan giua, don vi ban do: 1 o = 24).', ' */', 'final class HdViTri {', '    private HdViTri() {', '    }', '',
       '    static final String[] TEN = {' + ', '.join('"%s"' % n for n in TEN) + '};', '', '    static final int[] VT = {']
for i in range(0, len(V), 6):
    out.append('        ' + ' '.join('%d, %d, %d, %d, %d,' % v for v in V[i:i + 6]))
out += ['    };', '}', '']
open(sys.argv[1], 'w').write('\n'.join(out))
print(len(V), 'vat')
