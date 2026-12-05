#!/usr/bin/env python3
"""Sinh farmfx/HdViTri.java: vi tri vat trang tri ban HD theo ban do + chu de.  python3 mkvitri.py <tep HdViTri.java>"""
import sys
TEN = ["cong_hoa", "khung_anh", "huong_duong", "rom_bi", "bu_nhin", "co_day", "cay_thong", "nguoi_tuyet", "ong_noel", "hop_qua",
       "cong_tim", "chu_love", "gau_tim", "cong_bong", "sao_vui", "bi_ngo", "cay_ma", "bia_mo", "canh_tt", "dai_phun", "khi_cau",
       "xich_du", "den_long", "chau_hoa", "cong_trai", "bi_chong", "nen", "vac_thuoc", "bi_to", "la_thu", "mang_nhen", "bu_nhin_bi",
       "cay_den", "gau_trang", "xe_tuyet", "qua_cau", "bo_hoa", "bong_tim", "banh_kem", "mang_tuyet",
       "cay_thong_to", "bi_khong_lo", "dau_lau_to",
       # ban 36: Giang sinh phu tuyet ca ban do (HdTrangTri.tuDat dat theo bo cuc moi ban do + vai cho dat tay o day)
       "keo_gay", "keo_mut", "keo_mut2", "pha_le", "qua_nho", "tat_noel", "canh_cut", "gau_noel", "thong_tuyet", "nguoi_tuyet2", "cay_bang"]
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
PHANG = ('la_thu', 'mang_tuyet')
# ban 35 (quan tri 05/12 gui anh dung giua bai co hoa vang phia tren quang truong Cong vien: "ve cay thong hoac trang tri theo chu de no o day,
# chinh giua nhu nay, cay thong phai to dep, halowin thi thay bang bi, qua bi, voi ca them chu de co hon ... o day se co mot dau lau to dep"):
# VAT GIUA dat dung giua Cong vien (x 528, chan o mep duoi bai co hang 2) - to hon o nen khong xet o chan
GIUA = ('cay_thong_to', 'bi_khong_lo', 'dau_lau_to', 'cay_bang')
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
dat(CV, 2, 'khung_anh', 540, 44); dat(CV, 3, 'khung_anh', 540, 44); dat(CV, 5, 'khung_anh', 540, 44)
dat(CV, -1, 'den_long', 588, 44); dat(CV, -1, 'canh_tt', 36, 44); dat(CV, -1, 'xich_du', 828, 44)
# Giang sinh (theo anh mau): cot den treo vong hoa + nguoi tuyet dung 2 ben moi loi vao, cay thong + hop qua tren co, mang tuyet tren san
# ban 36 (anh mau Noel quan tri gui 05/12): CAY THONG BANG xanh giua, nguoi tuyet mu Noel 2 ben, bo cot den trang + mang tuyet tren san
# (ca ban do da phu tuyet); vat nho ven loi di do HdTrangTri.tuDat tu dat
dat(CV, 1, 'nguoi_tuyet2', 468, 66, 588, 66); dat(CV, 1, 'nguoi_tuyet', 204, 66, 804, 66)
dat(CV, 1, 'cay_bang', 528, 70); dat(CV, 1, 'thong_tuyet', 60, 62); dat(CV, 1, 'ong_noel', 996, 62); dat(CV, 1, 'hop_qua', 828, 68)
dat(CV, 1, 'gau_noel', 924, 62); dat(CV, 1, 'xe_tuyet', 852, 66); dat(CV, 1, 'canh_cut', 228, 46, 780, 46)
# Tinh nhan
# ban 35 (quan tri: "trang tri bi vuong duong di ... nhu may cong chao nho nho thi bo di"): bo cong tim / cong bong bay
dat(CV, 2, 'chu_love', 828, 68); dat(CV, 2, 'gau_tim', 204, 66, 468, 66)
dat(CV, 2, 'bo_hoa', 228, 46, 444, 44, 612, 46, 780, 46); dat(CV, 2, 'bong_tim', 60, 62, 588, 66, 804, 66, 924, 62, 996, 66)
# Vui nhon
dat(CV, 3, 'sao_vui', 204, 66, 468, 66, 804, 66); dat(CV, 3, 'banh_kem', 828, 66)
dat(CV, 3, 'co_day', 780, 40); dat(CV, 3, 'bong_tim', 60, 62, 228, 46, 444, 44, 612, 46, 924, 62, 996, 66)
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

# ================= Khu giai tri (9): 1008 x 192. Chi co 1 dai co hep truoc day nha (hang o 1, y 24..48), con lai la san gach.
# O co trong (khong co nha / quay): x 96..144, 240..264, 360..384, 456..504, 576..672, 768..816, 840..864, 912..936, 960..1008
GT = 9
dat(GT, 1, 'thong_tuyet', 612, 44); dat(GT, 1, 'nguoi_tuyet2', 252, 46, 804, 46); dat(GT, 1, 'nguoi_tuyet', 468, 46)
dat(GT, 1, 'keo_gay', 132, 44, 372, 44, 660, 44, 972, 44)
dat(GT, 1, 'hop_qua', 588, 46, 852, 46); dat(GT, 1, 'gau_noel', 492, 46); dat(GT, 1, 'qua_cau', 924, 46)
dat(GT, 2, 'bo_hoa', 252, 46, 468, 46, 804, 46, 972, 46); dat(GT, 2, 'bong_tim', 132, 44, 372, 44, 660, 44, 924, 44)
dat(GT, 2, 'gau_tim', 588, 46, 852, 46)
dat(GT, 3, 'sao_vui', 252, 46, 468, 46, 804, 46); dat(GT, 3, 'banh_kem', 852, 46)
dat(GT, 3, 'bong_tim', 132, 44, 372, 44, 972, 44)
dat(GT, 4, 'bi_to', 612, 46); dat(GT, 4, 'bi_chong', 252, 46, 468, 46, 804, 46, 972, 46); dat(GT, 4, 'nen', 132, 46, 372, 46, 660, 46, 924, 46)
dat(GT, 4, 'bu_nhin_bi', 852, 46); dat(GT, 4, 'vac_thuoc', 588, 46)
dat(GT, 4, 'la_thu', 420, 120, 480, 160, 600, 110, 660, 160, 380, 150, 700, 130)
dat(GT, 6, 'nen', 132, 46, 372, 46, 660, 46, 924, 46); dat(GT, 6, 'bia_mo', 612, 46, 252, 46); dat(GT, 6, 'cay_ma', 852, 46)

# ================= Nong trai chung (25): 648 x 168; cong FARM cu o (207, 20), duong dat y 68..148, loi qua cong x ~160..255.
# Vat dat tren bo co phia tren duong (y <= 66), ngoai loi qua cong.
# cong_trai = -2: anh cong FARM goc da bi thay bang anh trong suot (hdx/0976e328.png) nen cong moi PHAI luon duoc ve,
# ke ca khi chu de = 0 (truoc day -1 -> quan tri tat chu de la mat cong)
NT = 25
dat(NT, -2, 'cong_trai', 207, 21); dat(NT, -3, 'huong_duong', 148, 60, 266, 62); dat(NT, -3, 'rom_bi', 400, 64); dat(NT, -3, 'bu_nhin', 575, 64)
dat(NT, 1, 'nguoi_tuyet2', 306, 66); dat(NT, 1, 'keo_gay', 120, 64, 345, 64); dat(NT, 1, 'gau_noel', 452, 66); dat(NT, 1, 'hop_qua', 500, 66)
dat(NT, 1, 'thong_tuyet', 148, 60, 266, 62); dat(NT, 1, 'xe_tuyet', 400, 64); dat(NT, 1, 'canh_cut', 575, 64)
dat(NT, 2, 'bo_hoa', 306, 66, 120, 66); dat(NT, 2, 'bong_tim', 452, 66)
dat(NT, 3, 'sao_vui', 306, 66); dat(NT, 3, 'banh_kem', 452, 66)
dat(NT, 4, 'bi_chong', 306, 66, 120, 66); dat(NT, 4, 'nen', 100, 66, 286, 66); dat(NT, 4, 'bu_nhin_bi', 452, 66)
dat(NT, 4, 'la_thu', 100, 100, 220, 120, 340, 96, 460, 126, 560, 100, 300, 140)
dat(NT, 6, 'nen', 100, 66, 286, 66); dat(NT, 6, 'bia_mo', 306, 66); dat(NT, 6, 'cay_ma', 452, 66)

# ---- kiem tra: khong vat nao (tru vat phang / vat treo) dung tren o khong phai co; nong trai: y <= 66 va ngoai loi cong
loi = 0
for (m, cd, t, x, y) in V:
    ten = TEN[t]
    if ten in PHANG or ten in TREO or ten in GIUA or ten == 'cong_trai':
        continue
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
