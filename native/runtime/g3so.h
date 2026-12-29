/* g3so.h - so chinh canh, doi duoc bang goi do hoa may chu gui (tep "ct/so.txt" trong goi), khong phai len app. Moi dong: ten so so so ; dong dau # la ghi chu.
 * Khong co tep, thieu ten, so hong: dung so san o day. Ngoai khoang: kep lai. Them "sanh." truoc ten = chi doi o sanh cho, khong ghi thi sanh theo tran.
 *   nang x y z         huong tu dat len mat troi          mau_nang r g b      mau_troi r g b     mau_dat r g b     suong r g b xa (met)
 *   phoi v             do sang ca canh, san co .60        canh_to v           co canh, 1 = san co (.5 .. 1.6)      canh_day v     do day canh (.3 .. 3)
 *   canh_vay v         canh vay manh nhe, 1 = san co (0 .. 2)      canh_cong v    do khum chu S (0 .. 2)      canh_duong v   vao tran canh giuong cao them, rad (-.3 .. .4)
 *   hq_to v            co hao quang (.4 .. 1.8)           hq_dam v            do dam hao quang (0 .. 1)
 * Lop Java CtVe3.napSo doc cung tep nay: sanh.cho x z huong ; sanh.nguoi a b ; sanh.may xa cao ; may xa cao */
typedef struct { float nang[3], mN[3], mT[3], mD[3], suong[4], phoi[1], canh[1], day[1], hq[1], dam[1], vay[1], cong[1], duong[1]; } g3so;
#define G3_SO_SAN {{-.6113f, .743f, -.272f}, {3.30f, 2.95f, 2.42f}, {.56f, .72f, .98f}, {.34f, .32f, .25f}, {.72f, .86f, 1.02f, 920}, {.60f}, {1}, {1}, {1}, {1}, {1}, {1}, {0}}
static g3so g3_so[2] = {G3_SO_SAN, G3_SO_SAN};          /* 0 tran, 1 sanh */
#define G3_NANG g3_so[c3_sanh].nang
static const struct { const char *ten; short cho, so; float nho, lon; } G3_SO_TEN[] = {
#define S_(t, v, n, a, b) {t, offsetof(g3so, v) / sizeof(float), n, a, b}
    S_("nang", nang, 3, -1, 1), S_("mau_nang", mN, 3, 0, 12), S_("mau_troi", mT, 3, 0, 6), S_("mau_dat", mD, 3, 0, 6), S_("suong", suong, 4, 0, 20000), S_("phoi", phoi, 1, .05f, 4), S_("canh_to", canh, 1, .5f, 1.6f), S_("canh_day", day, 1, .3f, 3), S_("hq_to", hq, 1, .4f, 1.8f), S_("hq_dam", dam, 1, 0, 1), S_("canh_vay", vay, 1, 0, 2), S_("canh_cong", cong, 1, 0, 2), S_("canh_duong", duong, 1, -.3f, .4f)
#undef S_
};
/* doc 1 so thap phan (khong theo ngon ngu may nhu strtof) ; 0 = khong phai so */
static int g3_so_doc(const char **p, float *v) {
    const char *s = *p; while (*s == ' ' || *s == '\t' || *s == ',') s++; int am = *s == '-', co = 0; if (*s == '-' || *s == '+') s++; double x = 0, k = 1; while (*s >= '0' && *s <= '9') { if (x < 1e7) x = x * 10 + (*s - '0'); s++; co = 1; } if (*s == '.') { s++; while (*s >= '0' && *s <= '9') { if (k > 1e-7) { k *= .1; x += k * (*s - '0'); } s++; co = 1; } }
    if (!co || (*s && *s != ' ' && *s != '\t' && *s != ',' && *s != '\r' && *s != '\n')) return 0; *v = (float)(am ? -x : x); *p = s; return 1;
}
static void g3_so_nap(char *chu) {          /* chu = 0: ve so san */
    static const g3so san = G3_SO_SAN; g3so q[2] = {san, san}; for (int lan = 0; chu && lan < 2; lan++) { if (lan) q[1] = q[0]; for (const char *s = chu; *s;) {
        const char *d = s; while (*s && *s != '\n') s++; const char *het = s; if (*s) s++; while (d < het && (*d == ' ' || *d == '\t')) d++; int sanh = het - d > 5 && !memcmp(d, "sanh.", 5); if (sanh != lan) continue; if (sanh) d += 5; int l = 0; while (d + l < het && d[l] != ' ' && d[l] != '\t' && d[l] != '\r') l++;
        for (unsigned i = 0; i < sizeof G3_SO_TEN / sizeof G3_SO_TEN[0]; i++) if ((int)strlen(G3_SO_TEN[i].ten) == l && !memcmp(G3_SO_TEN[i].ten, d, (size_t)l)) { float v[4]; int k = 0; const char *p = d + l; while (k < G3_SO_TEN[i].so && p < het && g3_so_doc(&p, v + k)) k++; if (k == G3_SO_TEN[i].so) for (k = 0; k < G3_SO_TEN[i].so; k++) ((float *)&q[lan])[G3_SO_TEN[i].cho + k] = v[k] < G3_SO_TEN[i].nho ? G3_SO_TEN[i].nho : v[k] > G3_SO_TEN[i].lon ? G3_SO_TEN[i].lon : v[k]; break; } } }
    for (int i = 0; i < 2; i++) { float *n = q[i].nang, l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (l < .1f || n[1] < .12f * l || n[0] * n[0] + n[2] * n[2] < .003f * l * l) memcpy(n, san.nang, sizeof san.nang); else for (int k = 0; k < 3; k++) n[k] /= l; for (int k = 0; k < 3; k++) if (q[i].suong[k] > 12) q[i].suong[k] = 12; if (q[i].suong[3] < 60) q[i].suong[3] = 60; }
    memcpy(g3_so, q, sizeof q);
}
