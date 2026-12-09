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
GIUA = ('cay_thong_to', 'bi_khong_lo', 'dau_lau_to', 'cay_bang', 'mai_to', 'bang_tet', 'bang_2027', 'nha_keo', 'anh_dao_to', 'den_ong_sao_to', 'dua_bien_to', 'cay_phong_to', 'vong_quay_ngua', 'lau_dai_bien', 'nha_nam', 'cay_tinh_yeu', 'banh_kem_to', 'thap_hoa')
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
# vat chung (co khi bat chu de bat ky): tat ca tren co
# ban 32 (quan tri gui anh Cong vien chu de Noel: "cai cong chao o kia bo di"): bo cong hoa (168, 70) canh bien KHU
# ban 36: chau hoa / huong duong / rom bi / bu nhin la vat mua he - thu: -3 = moi chu de 2..5 (KHONG Giang sinh, Co hon)
dat(CV, -3, 'chau_hoa', 84, 68, 852, 68); dat(CV, -1, 'khi_cau', 1020, 44)
# ban 35: khung anh CHECK-IN o giua chi con o chu de khong co vat giua (Tinh nhan, Vui nhon, Cong vien hoa)
# ban 37: chu de 2, 3, 5 co VAT TO GIUA (cay tinh yeu, banh kem khong lo, thap hoa) -> bo khung anh check-in o giua
dat(CV, -1, 'den_long', 588, 44); dat(CV, -1, 'canh_tt', 36, 44); dat(CV, -1, 'xich_du', 828, 44)
# Giang sinh (theo anh mau): cot den treo vong hoa + nguoi tuyet dung 2 ben moi loi vao, cay thong + hop qua tren co, mang tuyet tren san
# ban 36 (anh mau Noel quan tri gui 05/12): CAY THONG BANG xanh giua, nguoi tuyet mu Noel 2 ben, bo cot den trang + mang tuyet tren san
# (ca ban do da phu tuyet); vat nho ven loi di do HdTrangTri.tuDat tu dat
dat(CV, 1, 'nguoi_tuyet2', 468, 66, 588, 66); dat(CV, 1, 'nguoi_tuyet', 204, 66, 804, 66)
dat(CV, 1, 'cay_bang', 528, 70); dat(CV, 1, 'thong_tuyet', 60, 62); dat(CV, 1, 'ong_noel', 996, 62); dat(CV, 1, 'hop_qua', 828, 68)
# ban 52: hop qua them o ban 51 dat nham cho (cay thong ngoai ben xe) -> chuyen sang KHU SU KIEN (ban do 0), ben phai cay thong Noel (giua ban do, x 312)
dat(0, 1, 'hop_qua', 356, 100); dat(0, 1, 'qua_nho', 342, 106)
dat(CV, 1, 'gau_noel', 924, 62); dat(CV, 1, 'xe_tuyet', 852, 66); dat(CV, 1, 'canh_cut', 228, 46, 780, 46)
# Tinh nhan
# ban 35 (quan tri: "trang tri bi vuong duong di ... nhu may cong chao nho nho thi bo di"): bo cong tim / cong bong bay
# ban 37: CAY TINH YEU (tan ket tu tim) giua, gau om tim 2 ben loi vao, hop so co la, hom thu tinh yeu
dat(CV, 2, 'cay_tinh_yeu', 528, 70); dat(CV, 2, 'chu_love', 828, 68); dat(CV, 2, 'gau_tim', 468, 66, 588, 66)
dat(CV, 2, 'bo_hoa', 228, 46, 780, 46); dat(CV, 2, 'hop_socola', 444, 44, 612, 46); dat(CV, 2, 'bong_tim', 60, 62, 204, 66, 804, 66, 996, 66)
dat(CV, 2, 'hom_thu_tinh', 924, 62)
# Vui nhon
# ban 37: BANH KEM KHONG LO giua, sao vui 2 ben loi vao, hop lo xo, xe bong ngo, keo bong gon
dat(CV, 3, 'banh_kem_to', 528, 70); dat(CV, 3, 'sao_vui', 468, 66, 588, 66); dat(CV, 3, 'hop_lo_xo', 204, 66, 804, 66); dat(CV, 3, 'banh_kem', 828, 66)
dat(CV, 3, 'co_day', 780, 40); dat(CV, 3, 'xe_bong_ngo', 924, 62); dat(CV, 3, 'keo_bong_gon', 228, 46, 444, 44); dat(CV, 3, 'bong_tim', 60, 62, 612, 46, 996, 66)
# Halloween
# ban 35: QUA BI KHONG LO giua cong vien (thay bi to o (564, 68))
dat(CV, 4, 'bi_khong_lo', 528, 70); dat(CV, 4, 'vac_thuoc', 828, 66); dat(CV, 4, 'bu_nhin_bi', 60, 62, 996, 66)
dat(CV, 4, 'bi_chong', 228, 46, 444, 44, 612, 46, 780, 46); dat(CV, 4, 'bia_mo', 804, 66); dat(CV, 4, 'cay_ma', 924, 62)
dat(CV, 4, 'nen', 204, 66, 468, 66, 588, 66)
dat(CV, 4, 'la_thu', 80, 100, 210, 120, 290, 140, 360, 110, 480, 96, 540, 150, 620, 120, 700, 150, 760, 130, 850, 110, 920, 150, 1000, 110)
dat(CV, 4, 'mang_nhen', 444, 40, 852, 40)
# Co hon (chu de 6, ban 35): DAU LAU TO giua cong vien, cay chet, bia mo, nen, mang nhen (troi do tham + tan lua bay do may ve HD lam)
dat(CV, 6, 'dau_lau_to', 528, 70); dat(CV, 6, 'cay_ma', 60, 62, 924, 62); dat(CV, 6, 'bia_mo', 804, 66, 204, 66)
dat(CV, 6, 'nen', 468, 66, 588, 66, 228, 46, 780, 46); dat(CV, 6, 'mang_nhen', 444, 40, 852, 40)
# ban 37: mam cung co hon, den long giay trang, lo hoa vang, bat huong
dat(CV, 6, 'mam_cung', 828, 68); dat(CV, 6, 'den_long_trang', 996, 62); dat(CV, 6, 'lo_hoa_vang', 852, 66); dat(CV, 6, 'bat_huong', 612, 46)
# Cong vien hoa (chu de 5, ban 37): THAP HOA 3 TANG giua, chau tulip 2 ben loi vao, xe hoa, huong duong, binh tuoi
dat(CV, 5, 'thap_hoa', 528, 70); dat(CV, 5, 'chau_tulip', 468, 66, 588, 66, 228, 46, 780, 46); dat(CV, 5, 'xe_hoa', 204, 66, 804, 66)
dat(CV, 5, 'huong_duong', 60, 62, 996, 62); dat(CV, 5, 'binh_tuoi', 924, 62)
# Tet (chu de 7, ban 37): CAY MAI VANG TO giua, chau dao 2 ben loi vao, chau quat, cot den long, banh chung, cuc vang
dat(CV, 7, 'mai_to', 528, 70); dat(CV, 7, 'dao_chau', 468, 66, 588, 66, 924, 62); dat(CV, 7, 'chau_quat', 204, 66, 804, 66)
dat(CV, 7, 'den_long_tet', 60, 62, 996, 62); dat(CV, 7, 'banh_chung', 828, 68); dat(CV, 7, 'hop_mut', 852, 66); dat(CV, 7, 'cuc_vang', 228, 46, 780, 46)
# Nam moi 2027 (chu de 8, ban 37): BIEN 2027 TO giua, den ngoi sao 2 ben loi vao, chum bong, gian phao hoa, hop qua vang
dat(CV, 8, 'bang_2027', 528, 70); dat(CV, 8, 'den_sao', 468, 66, 588, 66); dat(CV, 8, 'chum_bong', 204, 66, 804, 66, 924, 62)
dat(CV, 8, 'gian_phao', 60, 62, 996, 62); dat(CV, 8, 'hop_qua_vang', 828, 68); dat(CV, 8, 'keo_no', 852, 66); dat(CV, 8, 'mu_tiec', 228, 46, 780, 46)
# Keo ngot (chu de 9): NHA KEO GUNG giua, keo mut cao 2 ben loi vao, cupcake, kem que, cay keo bong
dat(CV, 9, 'nha_keo', 528, 70); dat(CV, 9, 'keo_mut_cao', 468, 66, 588, 66); dat(CV, 9, 'cay_keo_bong', 204, 66, 804, 66, 60, 62)
dat(CV, 9, 'cupcake_to', 996, 62, 828, 68); dat(CV, 9, 'kem_que', 924, 62); dat(CV, 9, 'keo_deo', 852, 66); dat(CV, 9, 'keo_gay2', 228, 46, 780, 46)
# Hoa anh dao (chu de 10): CAY ANH DAO TO giua, den da 2 ben loi vao, bonsai, o giay, den giay, dong canh hoa tren san
dat(CV, 10, 'anh_dao_to', 528, 70); dat(CV, 10, 'den_da', 468, 66, 588, 66, 60, 62, 996, 62); dat(CV, 10, 'chau_anh_dao', 204, 66, 804, 66)
dat(CV, 10, 'o_giay', 828, 68); dat(CV, 10, 'den_giay', 924, 62, 228, 46, 780, 46)
dat(CV, 10, 'canh_hoa_dong', 120, 110, 330, 140, 470, 100, 640, 130, 760, 104, 900, 136)
# Trung thu (chu de 11): DEN ONG SAO KHONG LO giua, den ca chep 2 ben loi vao, tho ngoc, mam banh, den sao nho
dat(CV, 11, 'den_ong_sao_to', 528, 70); dat(CV, 11, 'den_ca_chep', 468, 66, 588, 66); dat(CV, 11, 'tho_ngoc', 204, 66, 804, 66)
dat(CV, 11, 'mam_banh', 828, 68, 60, 62); dat(CV, 11, 'den_sao_nho', 996, 62, 924, 62, 228, 46, 780, 46); dat(CV, 11, 'banh_tt', 852, 66)
# Mua he bien (chu de 12): CUM DUA BAI BIEN giua, du bien, phao boi, lau dai cat, van luot
dat(CV, 12, 'dua_bien_to', 528, 70); dat(CV, 12, 'du_bien', 468, 66, 588, 66); dat(CV, 12, 'lau_cat', 204, 66, 804, 66)
dat(CV, 12, 'van_luot', 60, 62, 996, 62); dat(CV, 12, 'phao_boi', 828, 68); dat(CV, 12, 'bong_bien', 852, 66, 228, 46); dat(CV, 12, 'xo_cat', 924, 62, 780, 46)
# Mua thu (chu de 13): CAY PHONG DO TO giua, dong la, gio tao, xe bi ngo, bu nhin, la roi tren san
dat(CV, 13, 'cay_phong_to', 528, 70); dat(CV, 13, 'dong_la', 468, 66, 588, 66); dat(CV, 13, 'xe_bi_ngo', 204, 66, 804, 66)
dat(CV, 13, 'bu_nhin', 60, 62, 996, 62); dat(CV, 13, 'gio_tao', 828, 68, 924, 62); dat(CV, 13, 'nam_thu', 852, 66, 228, 46); dat(CV, 13, 'qua_thong', 780, 46)
dat(CV, 13, 'la_thu', 80, 100, 290, 140, 480, 96, 620, 120, 760, 130, 920, 150)
# Thieu nhi (chu de 14): VONG QUAY NGUA GO giua, chong chong 2 ben loi vao, ngua bap benh, gau bong, khoi go, bong da
dat(CV, 14, 'vong_quay_ngua', 528, 70); dat(CV, 14, 'chong_chong', 468, 66, 588, 66, 60, 62, 996, 62); dat(CV, 14, 'ngua_bap_benh', 204, 66, 804, 66)
dat(CV, 14, 'gau_bong', 828, 68, 924, 62); dat(CV, 14, 'khoi_go', 852, 66, 228, 46); dat(CV, 14, 'bong_da', 780, 46)
# Dai duong (chu de 15): LAU DAI DUOI BIEN giua, rong bien 2 ben loi vao, san ho, ruong bau, sao bien, vo so
dat(CV, 15, 'lau_dai_bien', 528, 70); dat(CV, 15, 'rong_bien', 468, 66, 588, 66, 60, 62, 996, 62); dat(CV, 15, 'san_ho', 204, 66, 804, 66, 924, 62)
dat(CV, 15, 'ruong_bau', 828, 68); dat(CV, 15, 'sao_bien_da', 852, 66); dat(CV, 15, 'vo_so', 228, 46); dat(CV, 15, 'ngoc_trai', 780, 46)
# Rung than tien (chu de 16): NHA NAM giua, den tien 2 ben loi vao, nam phat sang, hoa pha le, lo dom dom
dat(CV, 16, 'nha_nam', 528, 70); dat(CV, 16, 'den_tien', 468, 66, 588, 66, 60, 62, 996, 62); dat(CV, 16, 'nam_sang', 204, 66, 804, 66, 828, 68)
dat(CV, 16, 'hoa_pha_le', 924, 62, 228, 46); dat(CV, 16, 'dom_dom_lo', 852, 66, 780, 46)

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

# ================= Nong trai chung (25): 648 x 168; cong FARM cu o (207, 20), duong dat y 68..148, loi qua cong x ~160..255.
# Vat dat tren bo co phia tren duong (y <= 66), ngoai loi qua cong.
# cong_trai = -2: anh cong FARM goc da bi thay bang anh trong suot (hdx/0976e328.png) nen cong moi PHAI luon duoc ve,
# ke ca khi chu de = 0 (truoc day -1 -> quan tri tat chu de la mat cong)
NT = 25
dat(NT, -2, 'cong_trai', 207, 21); dat(NT, -3, 'huong_duong', 148, 60, 266, 62); dat(NT, -3, 'rom_bi', 400, 64); dat(NT, -3, 'bu_nhin', 575, 64)
dat(NT, 1, 'nguoi_tuyet2', 306, 66); dat(NT, 1, 'keo_gay', 120, 64, 345, 64); dat(NT, 1, 'gau_noel', 452, 66); dat(NT, 1, 'hop_qua', 500, 66)
dat(NT, 1, 'thong_tuyet', 148, 60, 266, 62); dat(NT, 1, 'xe_tuyet', 400, 64); dat(NT, 1, 'canh_cut', 575, 64)
dat(NT, 2, 'bo_hoa', 306, 66, 120, 66); dat(NT, 2, 'bong_tim', 452, 66); dat(NT, 2, 'hom_thu_tinh', 500, 66)
dat(NT, 3, 'sao_vui', 306, 66); dat(NT, 3, 'banh_kem', 452, 66); dat(NT, 3, 'xe_bong_ngo', 500, 66); dat(NT, 3, 'keo_bong_gon', 120, 64)
dat(NT, 5, 'chau_tulip', 306, 66, 120, 64); dat(NT, 5, 'xe_hoa', 452, 66); dat(NT, 5, 'binh_tuoi', 500, 66)
dat(NT, 4, 'bi_chong', 306, 66, 120, 66); dat(NT, 4, 'nen', 100, 66, 286, 66); dat(NT, 4, 'bu_nhin_bi', 452, 66)
dat(NT, 4, 'la_thu', 100, 100, 220, 120, 340, 96, 460, 126, 560, 100, 300, 140)
dat(NT, 6, 'nen', 100, 66, 286, 66); dat(NT, 6, 'bia_mo', 306, 66); dat(NT, 6, 'cay_ma', 452, 66); dat(NT, 6, 'mam_cung', 500, 66)
dat(NT, 6, 'den_long_trang', 148, 60, 400, 64)
dat(NT, 7, 'dao_chau', 148, 60); dat(NT, 7, 'chau_quat', 266, 62); dat(NT, 7, 'bang_tet', 400, 64); dat(NT, 7, 'den_long_tet', 306, 66, 575, 64)
dat(NT, 7, 'banh_chung', 500, 66); dat(NT, 7, 'cuc_vang', 120, 64)
dat(NT, 8, 'den_sao', 148, 60, 266, 62); dat(NT, 8, 'gian_phao', 400, 64); dat(NT, 8, 'chum_bong', 306, 66, 575, 64)
dat(NT, 8, 'hop_qua_vang', 500, 66); dat(NT, 8, 'mu_tiec', 120, 64)
dat(NT, 9, 'cay_keo_bong', 148, 60, 575, 64); dat(NT, 9, 'keo_mut_cao', 266, 62); dat(NT, 9, 'cupcake_to', 400, 64); dat(NT, 9, 'kem_que', 306, 66)
dat(NT, 9, 'keo_deo', 500, 66); dat(NT, 9, 'keo_gay2', 120, 64)
dat(NT, 10, 'chau_anh_dao', 148, 60, 400, 64); dat(NT, 10, 'den_da', 266, 62, 575, 64); dat(NT, 10, 'o_giay', 500, 66); dat(NT, 10, 'den_giay', 306, 66, 120, 64)
dat(NT, 10, 'canh_hoa_dong', 100, 100, 340, 96, 560, 100)
dat(NT, 11, 'den_ca_chep', 148, 60, 575, 64); dat(NT, 11, 'tho_ngoc', 266, 62); dat(NT, 11, 'mam_banh', 400, 64); dat(NT, 11, 'den_sao_nho', 306, 66, 120, 64)
dat(NT, 11, 'banh_tt', 500, 66)
dat(NT, 12, 'du_bien', 148, 60, 400, 64); dat(NT, 12, 'van_luot', 266, 62); dat(NT, 12, 'lau_cat', 500, 66); dat(NT, 12, 'phao_boi', 575, 64)
dat(NT, 12, 'bong_bien', 306, 66); dat(NT, 12, 'xo_cat', 120, 64)
dat(NT, 13, 'xe_bi_ngo', 148, 60, 400, 64); dat(NT, 13, 'bu_nhin', 575, 64); dat(NT, 13, 'dong_la', 266, 62); dat(NT, 13, 'gio_tao', 500, 66)
dat(NT, 13, 'nam_thu', 306, 66, 120, 64); dat(NT, 13, 'la_thu', 100, 100, 340, 96, 560, 100)
dat(NT, 14, 'chong_chong', 148, 60, 575, 64); dat(NT, 14, 'ngua_bap_benh', 266, 62); dat(NT, 14, 'gau_bong', 400, 64); dat(NT, 14, 'khoi_go', 500, 66)
dat(NT, 14, 'bong_da', 306, 66, 120, 64)
dat(NT, 15, 'san_ho', 148, 60, 400, 64); dat(NT, 15, 'rong_bien', 266, 62, 575, 64); dat(NT, 15, 'ruong_bau', 500, 66); dat(NT, 15, 'sao_bien_da', 306, 66)
dat(NT, 15, 'vo_so', 120, 64)
dat(NT, 16, 'nam_sang', 148, 60, 400, 64); dat(NT, 16, 'den_tien', 266, 62, 575, 64); dat(NT, 16, 'hoa_pha_le', 306, 66); dat(NT, 16, 'dom_dom_lo', 500, 66)
dat(NT, 16, 'hoa_pha_le', 120, 64)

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
