/*
 * vm.c - ban 91 (quan tri 31/12: "tu bay gio co update gi moi thi chi can up len sever, moi thu o app se duoc update tu sever").
 * Gop vao cuoi rt.c.
 *
 * Ma game trong app la ma may dich san (j2c.py). Goi cap nhat (cong cu lam_goi.py so jar moi voi jar goc cua app) chi mang nhung ham doi,
 * lop moi, truong moi, hinh moi. Ham nao co trong goi thi rieng ham do chay bang may chay ma byte o day, moi ham khac van la ma may:
 *   - dau moi ham dich san co 1 phep thu rt_va[so hieu ham]: 0 = chay luon ; khac 0 -> rt_vao().
 *   - goi ham dich san tu day: qua cau goi theo dang tham so (rt_goi, sinh trong meta.c).
 *   - truong them vao lop da co: nam sau phan cu cua doi tuong (jclass.goc), rt_new cap du cho.
 * Lenh da doi san ra dang thanh ghi o cong cu (khong con ngan xep), 8 byte 1 lenh: op, a, b, c.
 * Moi thu nap xong TRUOC khi lop nao cua game khoi tao ; sau do chi doc.
 */
#include <math.h>
#include "vm_lenh.h"

enum {
#define X(n) L_##n,
    VM_LENH(X)
#undef X
    L_SO
};

typedef struct { uint16_t op, a, b, c; } vml;
typedef struct { uint32_t s, e, h; jclass *k; } vmbat;
typedef struct vmm {                /* 1 ham trong goi */
    jclass *lop;
    vml *ma;
    vmbat *bat;
    uint32_t nma;
    uint16_t nreg, ereg, nbat, mna; /* mna: nhieu tham so nhat cua 1 loi goi trong ham */
    uint8_t co, na;                 /* co: 1 tinh, 2 dong bo */
    const char *ten;
} vmm;
typedef struct re {                 /* (lop, so hieu ham hoac khoa ten) -> ham that su phai chay */
    const jclass *cls;
    uint32_t khoa;
    int32_t mid;
    vmm *vm;
} re;
typedef struct { uint8_t loai, na; uint16_t dang; uint32_t x; void *fn; vmm *vm; const void *ic; } vmg;      /* noi goi ham */
typedef struct { int32_t clinit, tao; } vlop;

static struct {
    int co;
    vmm *h; uint32_t nh;
    jclass **lp; uint32_t nlp;
    jobj *ps; uint32_t nps; const uint16_t **sd; int32_t *sn;
    void **fp; uint32_t nfp;
    vmg *g; uint32_t ng;
    jval *tinh; uint32_t ntinh;
    jclass **moi; uint32_t nmoi;
    re *rb; uint32_t nrb;           /* bang bam mo, luy thua 2 */
    vmm **than;                     /* theo so hieu ham cua app */
    uint32_t so;
} V;

static inline const re *re_tim(const jclass *k, uint32_t khoa) {
    uint32_t h = (uint32_t)((uintptr_t)k >> 4) * 2654435761u ^ khoa * 40503u;
    for (;; h++) {
        const re *e = &V.rb[h & (V.nrb - 1)];
        if (!e->cls) return 0;
        if (e->cls == k && e->khoa == khoa) return e;
    }
}

static void chay(jctx *t, const vmm *m, const jval *a, jval *kq);

static void goi_mid(jctx *t, int32_t mid, jval *a, jval *kq, int thang) {
    const rt_mm *q = &rt_mtab[mid];
    if (thang && !(q->co & 5)) t->boqua = mid + 1;
    rt_goi[q->dang](t, q->fn, a, kq);
}

int rt_vao(jctx *t, int32_t mid, jval *a, jval *r) {
    int thang = t->boqua == mid + 1;
    uint8_t c = rt_va[mid];
    t->boqua = 0;
    if ((c & 2) && !thang) {
        const re *e = re_tim(a[0].a->cls, (uint32_t)mid);
        if (e) {
            if (e->vm) chay(t, e->vm, a, r);
            else goi_mid(t, e->mid, a, r, 1);
            return 1;
        }
    }
    if (c & 1) {
        chay(t, V.than[mid], a, r);
        return 1;
    }
    return 0;
}

static jobj chuoi(jctx *t, uint32_t i) {
    static const uint16_t rong = 0;
    pthread_mutex_lock(&g_mu);
    jobj r = V.ps[i];
    if (!r) {
        r = intern_locked(t, V.sn[i] ? V.sd[i] : &rong, V.sn[i], 0);
        __atomic_store_n(&V.ps[i], r, __ATOMIC_RELEASE);
    }
    pthread_mutex_unlock(&g_mu);
    return r;
}

void rt_vm_clinit(jctx *t, jclass *k) {
    const vlop *v = (const vlop *)k->vl;
    jval z;
    if (v && v->clinit >= 0) chay(t, &V.h[v->clinit], 0, &z);
}

jobj rt_vm_moi(jctx *t, jclass *k) {
    const vlop *v = (const vlop *)k->vl;
    if (!v || v->tao < 0) return 0;
    jval a, z;
    a.a = rt_new(t, k);
    if (!a.a) return 0;
    chay(t, &V.h[v->tao], &a, &z);
    return a.a;
}

jclass *rt_vm_lop(const char *ten) {
    for (uint32_t i = 0; i < V.nmoi; i++) if (!strcmp(V.moi[i]->name, ten)) return V.moi[i];
    return 0;
}

static void vm_loi(jctx *t, int loai, uint32_t s) {
    static const char *const K[] = {"java/lang/NoSuchMethodError", "java/lang/NoSuchFieldError", "java/lang/NoClassDefFoundError", "java/lang/AbstractMethodError", "java/lang/VerifyError"};
    rt_err(t, K[loai < 5 ? loai : 4], rt_str_cstr(chuoi(t, s)));
}

/* ------------------------------------------------------------ may chay */
#define R(x) r[x]
#define NE goto *N[(++p)->op]
#define DI(n) do { p += (n); goto *N[p->op]; } while (0)
#define IMM(p) ((int32_t)((uint32_t)(p)->b | (uint32_t)(p)->c << 16))
#define NEM goto bat
#define NNV(o) do { if (UNLIKELY(!(o))) { rt_npe(t); goto bat; } } while (0)
#define ABV(o, i) do { if (UNLIKELY((uint32_t)(i) >= (uint32_t)ALEN(o))) { rt_aioobe(t, (i)); goto bat; } } while (0)
#define SIAO() do { if (UNLIKELY(++t->depth > 3000)) { t->depth--; rt_err(t, "java/lang/StackOverflowError", 0); return; } } while (0)

static void chay(jctx *t, const vmm *m, const jval *a, jval *kq) {
    static const void *const N[] = {
#define X(n) &&o_##n,
        VM_LENH(X)
#undef X
    };
    const vml *p = m->ma;
    jobj khoa = 0;
    jval r[m->nreg + 1 + m->mna], *const x = r + m->nreg + 1, z;
    SIAO();
    if (m->na) memcpy(r, a, m->na * sizeof(jval));
    if (UNLIKELY(m->lop->istate != 2)) {
        rt_clinit(t, m->lop);
        if (t->exc) { t->depth--; return; }
    }
    if (UNLIKELY(m->co & 2)) {
        khoa = m->co & 1 ? rt_mirror(t, m->lop) : r[0].a;
        rt_menter(t, khoa);
    }
    goto *N[p->op];

o_MOV: R(p->a) = R(p->b); NE;
o_KI: R(p->a).i = IMM(p); NE;
o_KJ: memcpy(&R(p->a), p + 1, 8); DI(2);
o_K0: R(p->a).j = 0; NE;
o_KS: { uint32_t i = (uint32_t)IMM(p); jobj s = V.ps[i]; R(p->a).a = LIKELY(s != 0) ? s : chuoi(t, i); } NE;
o_KC: { jobj o = rt_mirror(t, V.lp[(uint32_t)IMM(p)]); if (t->exc) goto bat; R(p->a).a = o; } NE;

#define LA(n, T, f) o_LA##n: { jobj o = R(p->b).a; int32_t i = R(p->c).i; NNV(o); ABV(o, i); R(p->a).f = AD(o, T)[i]; } NE;
    LA(I, int32_t, i) LA(J, int64_t, j) LA(F, float, f) LA(D, double, d) LA(A, jobj, a) LA(B, int8_t, i) LA(C, uint16_t, i) LA(S, int16_t, i)
#define SA(n, T, f) o_SA##n: { jobj o = R(p->a).a; int32_t i = R(p->b).i; NNV(o); ABV(o, i); AD(o, T)[i] = (T)R(p->c).f; } NE;
    SA(I, int32_t, i) SA(J, int64_t, j) SA(F, float, f) SA(D, double, d) SA(B, int8_t, i) SA(C, uint16_t, i) SA(S, int16_t, i)
o_SAA: { jobj o = R(p->a).a, v = R(p->c).a; int32_t i = R(p->b).i; NNV(o); ABV(o, i); ASTORE_CHK(o, v, bat); AD(o, jobj)[i] = v; } NE;

#define TI(n, e) o_##n##I: { uint32_t x = (uint32_t)R(p->b).i, y = (uint32_t)R(p->c).i; R(p->a).i = (int32_t)(e); } NE;
    TI(ADD, x + y) TI(SUB, x - y) TI(MUL, x * y) TI(AND, x & y) TI(OR, x | y) TI(XOR, x ^ y) TI(SHL, x << (y & 31)) TI(SHR, (int32_t)x >> (y & 31)) TI(USHR, x >> (y & 31))
o_NEGI: R(p->a).i = (int32_t)(0u - (uint32_t)R(p->b).i); NE;
#define TIK(n, e) o_##n##IK: { uint32_t x = (uint32_t)R(p->b).i, y = (uint32_t)(int32_t)(int16_t)p->c; R(p->a).i = (int32_t)(e); } NE;
    TIK(ADD, x + y) TIK(MUL, x * y) TIK(AND, x & y) TIK(OR, x | y) TIK(XOR, x ^ y) TIK(SHL, x << (y & 31)) TIK(SHR, (int32_t)x >> (y & 31)) TIK(USHR, x >> (y & 31)) TIK(RSUB, y - x)
o_DIVI: { int32_t x = R(p->b).i, y = R(p->c).i; if (UNLIKELY(!y)) { rt_arith(t); goto bat; } R(p->a).i = y == -1 ? (int32_t)(0u - (uint32_t)x) : x / y; } NE;
o_REMI: { int32_t x = R(p->b).i, y = R(p->c).i; if (UNLIKELY(!y)) { rt_arith(t); goto bat; } R(p->a).i = y == -1 ? 0 : x % y; } NE;
o_DIVIK: { int32_t x = R(p->b).i, y = (int16_t)p->c; R(p->a).i = y == -1 ? (int32_t)(0u - (uint32_t)x) : x / y; } NE;       /* cong cu khong sinh y = 0 */
o_REMIK: { int32_t x = R(p->b).i, y = (int16_t)p->c; R(p->a).i = y == -1 ? 0 : x % y; } NE;

#define TJ(n, e) o_##n##J: { uint64_t x = (uint64_t)R(p->b).j, y = (uint64_t)R(p->c).j; R(p->a).j = (int64_t)(e); } NE;
    TJ(ADD, x + y) TJ(SUB, x - y) TJ(MUL, x * y) TJ(AND, x & y) TJ(OR, x | y) TJ(XOR, x ^ y)
#define TJS(n, e) o_##n##J: { uint64_t x = (uint64_t)R(p->b).j; int32_t y = R(p->c).i & 63; R(p->a).j = (int64_t)(e); } NE;
    TJS(SHL, x << y) TJS(SHR, (int64_t)x >> y) TJS(USHR, x >> y)
o_NEGJ: R(p->a).j = (int64_t)(UINT64_C(0) - (uint64_t)R(p->b).j); NE;
o_DIVJ: { int64_t x = R(p->b).j, y = R(p->c).j; if (UNLIKELY(!y)) { rt_arith(t); goto bat; } R(p->a).j = y == -1 ? (int64_t)(UINT64_C(0) - (uint64_t)x) : x / y; } NE;
o_REMJ: { int64_t x = R(p->b).j, y = R(p->c).j; if (UNLIKELY(!y)) { rt_arith(t); goto bat; } R(p->a).j = y == -1 ? 0 : x % y; } NE;

#define TF(n, k, f, e) o_##n##k: { __typeof__(r[0].f) x = R(p->b).f, y = R(p->c).f; R(p->a).f = (e); } NE;
    TF(ADD, F, f, x + y) TF(SUB, F, f, x - y) TF(MUL, F, f, x * y) TF(DIV, F, f, x / y) TF(REM, F, f, fmodf(x, y))
    TF(ADD, D, d, x + y) TF(SUB, D, d, x - y) TF(MUL, D, d, x * y) TF(DIV, D, d, x / y) TF(REM, D, d, fmod(x, y))
o_NEGF: R(p->a).f = -R(p->b).f; NE;
o_NEGD: R(p->a).d = -R(p->b).d; NE;

#define DOI(n, f, e) o_##n: { R(p->a).f = (e); } NE;
#define B_ R(p->b)
    DOI(I2J, j, (int64_t)B_.i) DOI(I2F, f, (float)B_.i) DOI(I2D, d, (double)B_.i) DOI(J2I, i, (int32_t)B_.j) DOI(J2F, f, (float)B_.j) DOI(J2D, d, (double)B_.j)
    DOI(F2I, i, rt_f2i(B_.f)) DOI(F2J, j, rt_f2l(B_.f)) DOI(F2D, d, (double)B_.f) DOI(D2I, i, rt_d2i(B_.d)) DOI(D2J, j, rt_d2l(B_.d)) DOI(D2F, f, (float)B_.d)
    DOI(I2B, i, (int32_t)(int8_t)B_.i) DOI(I2C, i, (int32_t)(uint16_t)B_.i) DOI(I2S, i, (int32_t)(int16_t)B_.i)
o_CMPJ: { int64_t x = R(p->b).j, y = R(p->c).j; R(p->a).i = (x > y) - (x < y); } NE;
o_CMPFL: { float x = R(p->b).f, y = R(p->c).f; R(p->a).i = x > y ? 1 : x == y ? 0 : -1; } NE;
o_CMPFG: { float x = R(p->b).f, y = R(p->c).f; R(p->a).i = x < y ? -1 : x == y ? 0 : 1; } NE;
o_CMPDL: { double x = R(p->b).d, y = R(p->c).d; R(p->a).i = x > y ? 1 : x == y ? 0 : -1; } NE;
o_CMPDG: { double x = R(p->b).d, y = R(p->c).d; R(p->a).i = x < y ? -1 : x == y ? 0 : 1; } NE;

o_JMP: DI(IMM(p));
#define JC(n, e) o_J##n: { if (R(p->a).i e R(p->b).i) DI((int16_t)p->c); } NE; o_J##n##K: { if (R(p->a).i e (int32_t)(int16_t)p->b) DI((int16_t)p->c); } NE;
    JC(EQ, ==) JC(NE, !=) JC(LT, <) JC(GE, >=) JC(GT, >) JC(LE, <=)
o_JNULL: if (!R(p->a).a) DI((int16_t)p->c); NE;
o_JNNULL: if (R(p->a).a) DI((int16_t)p->c); NE;
o_JAEQ: if (R(p->a).a == R(p->b).a) DI((int16_t)p->c); NE;
o_JANE: if (R(p->a).a != R(p->b).a) DI((int16_t)p->c); NE;
o_TSW: {                                                    /* a, so o ; tiep: goc, mac dinh, tung o */
        const int32_t *d = (const int32_t *)(p + 1);
        uint32_t i = (uint32_t)R(p->a).i - (uint32_t)d[0];
        DI(i < (uint32_t)IMM(p) ? d[2 + i] : d[1]);
    }
o_LSW: {                                                    /* a, so cap ; tiep: mac dinh, 0, (gia tri, cho nhay) tang dan */
        const int32_t *d = (const int32_t *)(p + 1);
        int32_t lo = 0, hi = IMM(p) - 1, v = R(p->a).i;
        while (lo <= hi) {
            int32_t g = (lo + hi) >> 1, w = d[2 + 2 * g];
            if (w == v) DI(d[3 + 2 * g]);
            if (w < v) lo = g + 1; else hi = g - 1;
        }
        DI(d[0]);
    }
o_RET: *kq = R(p->a);
o_RETV:
    if (UNLIKELY(khoa != 0)) rt_mexit_keep(t, khoa);
    t->depth--;
    return;

#define GFX(n, T, f) o_GF##n: { char *o = (char *)R(p->b).a; NNV(o); R(p->a).f = *(T *)(o + p->c); } NE;
    GFX(Z, uint8_t, i) GFX(B, int8_t, i) GFX(C, uint16_t, i) GFX(S, int16_t, i) GFX(I, int32_t, i) GFX(J, int64_t, j) GFX(F, float, f) GFX(D, double, d) GFX(L, jobj, a)
o_GFM: { jobj o = R(p->b).a; NNV(o); R(p->a) = *(jval *)((char *)o + o->cls->goc + p->c * sizeof(jval)); } NE;
#define PFX(n, T, f) o_PF##n: { char *o = (char *)R(p->a).a; NNV(o); *(T *)(o + p->c) = (T)R(p->b).f; } NE;
    PFX(B, int8_t, i) PFX(S, int16_t, i) PFX(I, int32_t, i) PFX(J, int64_t, j) PFX(F, float, f) PFX(D, double, d) PFX(L, jobj, a)
o_PFM: { jobj o = R(p->a).a; NNV(o); *(jval *)((char *)o + o->cls->goc + p->c * sizeof(jval)) = R(p->b); } NE;
#define GSX(n, T, f) o_GS##n: R(p->a).f = *(T *)V.fp[p->c]; NE;
    GSX(Z, uint8_t, i) GSX(B, int8_t, i) GSX(C, uint16_t, i) GSX(S, int16_t, i) GSX(I, int32_t, i) GSX(J, int64_t, j) GSX(F, float, f) GSX(D, double, d) GSX(L, jobj, a)
o_GSM: R(p->a) = *(jval *)V.fp[p->c]; NE;
#define PSX(n, T, f) o_PS##n: *(T *)V.fp[p->c] = (T)R(p->a).f; NE;
    PSX(B, int8_t, i) PSX(S, int16_t, i) PSX(I, int32_t, i) PSX(J, int64_t, j) PSX(F, float, f) PSX(D, double, d) PSX(L, jobj, a)
o_PSM: *(jval *)V.fp[p->c] = R(p->a); NE;

o_KTL: { jclass *k = V.lp[(uint32_t)IMM(p)]; if (UNLIKELY(k->istate != 2)) { rt_clinit(t, k); if (t->exc) goto bat; } } NE;
o_NEW: { jobj o = rt_new(t, V.lp[(uint32_t)IMM(p)]); if (UNLIKELY(!o)) goto bat; R(p->a).a = o; } NE;
o_NEWA: {
        static jclass *const P[] = {&rt_arr_Z, &rt_arr_B, &rt_arr_C, &rt_arr_S, &rt_arr_I, &rt_arr_J, &rt_arr_F, &rt_arr_D};
        jobj o = rt_newarr(t, P[p->c], R(p->b).i);
        if (UNLIKELY(!o)) goto bat;
        R(p->a).a = o;
    } NE;
o_NEWL: { jobj o = rt_newarr(t, V.lp[p->c], R(p->b).i); if (UNLIKELY(!o)) goto bat; R(p->a).a = o; } NE;
o_NEWM: {
        const uint16_t *g = (const uint16_t *)(p + 1);
        int32_t d[256];
        for (int i = 0; i < p->b; i++) d[i] = R(g[i]).i;
        jobj o = rt_multianew(t, V.lp[p->c], p->b, d);
        if (UNLIKELY(t->exc != 0)) goto bat;
        R(p->a).a = o;
        DI(1 + (p->b + 3) / 4);
    }
o_LEN: { jobj o = R(p->b).a; NNV(o); R(p->a).i = ALEN(o); } NE;
o_THROW: { jobj o = R(p->a).a; NNV(o); t->exc = o; goto bat; }
o_CAST: { jobj o = R(p->a).a; if (o) { const jclass *k = V.lp[(uint32_t)IMM(p)]; if (UNLIKELY(!rt_isinst(o, k))) { rt_cce(t, o, k); goto bat; } } } NE;
o_INST: { jobj o = R(p->b).a; R(p->a).i = o ? rt_isinst(o, V.lp[p->c]) : 0; } NE;
o_MENT: { jobj o = R(p->a).a; NNV(o); rt_menter(t, o); } NE;
o_MEXI: { jobj o = R(p->a).a; NNV(o); rt_mexit(t, o); if (UNLIKELY(t->exc != 0)) goto bat; } NE;

    /* goi ham: a = noi nhan ket qua (0xFFFF = bo), b = so tham so (ke ca self), c = noi goi ; tiep: thanh ghi tham so, 4 o 1 lenh */
#define XEP const uint16_t *g = (const uint16_t *)(p + 1); uint32_t n = p->b; for (uint32_t i = 0; i < n; i++) x[i] = R(g[i]);
#define XONG if (UNLIKELY(t->exc != 0)) goto bat; if (p->a != 0xFFFF) R(p->a) = z; DI(1 + ((n + 3) >> 2));
o_GOI0: { XEP const vmg *q = &V.g[p->c]; rt_goi[q->dang](t, q->fn, x, &z); XONG }
o_GOI1: { XEP const vmg *q = &V.g[p->c]; NNV(x[0].a); rt_goi[q->dang](t, q->fn, x, &z); XONG }
o_GOI2: { XEP chay(t, V.g[p->c].vm, x, &z); XONG }
o_GOI3: { XEP NNV(x[0].a); chay(t, V.g[p->c].vm, x, &z); XONG }
o_GOI4: { XEP const vmg *q = &V.g[p->c]; NNV(x[0].a); rt_goi[q->dang](t, x[0].a->cls->vt[q->x], x, &z); XONG }
o_GOI5: {
        XEP vmg *q = &V.g[p->c];
        NNV(x[0].a);
        const itab *e = (const itab *)__atomic_load_n(&q->ic, __ATOMIC_RELAXED);
        if (UNLIKELY(!e || e->cls != x[0].a->cls)) {
            e = rt_ilookup(t, x[0].a, (int32_t)q->x);
            if (!e) goto bat;
            __atomic_store_n(&q->ic, e, __ATOMIC_RELEASE);
        }
        rt_goi[q->dang](t, e->fn, x, &z);
        XONG
    }
o_GOI6: {
        XEP vmg *q = &V.g[p->c];
        NNV(x[0].a);
        const re *e = (const re *)__atomic_load_n(&q->ic, __ATOMIC_RELAXED);
        if (UNLIKELY(!e || e->cls != x[0].a->cls)) {
            e = re_tim(x[0].a->cls, q->x);
            if (UNLIKELY(!e)) { rt_err(t, "java/lang/AbstractMethodError", x[0].a->cls->name); goto bat; }
            __atomic_store_n(&q->ic, e, __ATOMIC_RELEASE);
        }
        if (e->vm) chay(t, e->vm, x, &z);
        else goi_mid(t, e->mid, x, &z, 1);
        XONG
    }
o_GOI7: { XEP const vmg *q = &V.g[p->c]; NNV(x[0].a); t->boqua = (int32_t)q->x + 1; rt_goi[q->dang](t, q->fn, x, &z); XONG }
o_LOI: vm_loi(t, p->b, p->c); goto bat;
o_GF: o_PF: o_GS: o_PS: o_GOI:
    rt_err(t, "java/lang/VerifyError", m->ten);

bat: {                                                      /* co ngoai le: tim cho bat trong ham nay */
        uint32_t i = (uint32_t)(p - m->ma);
        for (int j = 0; j < m->nbat; j++) {
            const vmbat *b = &m->bat[j];
            if (i >= b->s && i < b->e && (!b->k || rt_isinst(t->exc, b->k))) {
                r[m->ereg].a = t->exc;
                t->exc = 0;
                p = m->ma + b->h;
                goto *N[p->op];
            }
        }
        if (khoa) rt_mexit_keep(t, khoa);
        kq->j = 0;
        t->depth--;
    }
}

/* ------------------------------------------------------------ nap goi (da giai ma, da giai nen, da kiem chu ky) */
typedef struct { const uint8_t *p, *e; int hong; } doc_;
static uint32_t d1(doc_ *d) { if (d->p + 1 > d->e) { d->hong = 1; return 0; } return *d->p++; }
static uint32_t d2(doc_ *d) { if (d->p + 2 > d->e) { d->hong = 1; return 0; } uint32_t v = (uint32_t)d->p[0] | (uint32_t)d->p[1] << 8; d->p += 2; return v; }
static uint32_t d4(doc_ *d) { uint32_t a = d2(d); return a | d2(d) << 16; }
static uint64_t d8(doc_ *d) { uint64_t a = d4(d); return a | (uint64_t)d4(d) << 32; }
static char *dten(doc_ *d) {
    uint32_t n = d2(d);
    if (d->p + n > d->e) { d->hong = 1; return strdup(""); }
    char *s = (char *)malloc(n + 1);
    memcpy(s, d->p, n);
    s[n] = 0;
    d->p += n;
    return s;
}
static uint32_t dso(doc_ *d, uint32_t toi) { uint32_t n = d4(d); if (n > toi) { d->hong = 1; return 0; } return n; }

static int nap_lenh(vmm *h, const uint8_t *kf) {            /* doi so hieu trong lenh ra dia chi, kiem moi so deu nam trong bang */
    static const uint16_t G[] = {L_GFZ, L_GFB, L_GFC, L_GFS, L_GFI, L_GFJ, L_GFF, L_GFD, L_GFL}, P[] = {L_PFB, L_PFB, L_PFS, L_PFS, L_PFI, L_PFJ, L_PFF, L_PFD, L_PFL};
    for (uint32_t i = 0; i < h->nma;) {
        vml *l = &h->ma[i];
        uint32_t n = 1, k = (uint32_t)IMM(l);
        switch (l->op) {
        case L_KJ: n = 2; break;
        case L_KS: if (k >= V.nps) return 0; break;
        case L_KC: case L_NEW: case L_CAST: case L_KTL: if (k >= V.nlp) return 0; break;
        case L_INST: case L_NEWL: if (l->c >= V.nlp) return 0; break;
        case L_NEWA: if (l->c > 7) return 0; break;
        case L_NEWM: if (l->c >= V.nlp || l->b > 255) return 0; n = 1 + (l->b + 3u) / 4; break;
        case L_LOI: if (l->c >= V.nps) return 0; break;
        case L_TSW: if (k > h->nma * 2) return 0; n = 1 + (2 + k + 1) / 2; break;
        case L_LSW: if (k > h->nma) return 0; n = 1 + 1 + k; break;
        case L_GF: case L_PF: case L_GS: case L_PS: {
            if (l->c >= V.nfp) return 0;
            int st = l->op == L_GS || l->op == L_PS, lay = l->op == L_GF || l->op == L_GS;
            uint8_t q = kf[l->c];                           /* 0..8 truong cua app theo kieu ; 9 truong moi */
            if (q > 9) return 0;
            uint16_t o = q == 9 ? (lay ? L_GFM : L_PFM) : lay ? G[q] : P[q];
            l->op = (uint16_t)(o + (st ? (lay ? L_GS - L_GF : L_PS - L_PF) : 0));
            if (!st) { uintptr_t v = (uintptr_t)V.fp[l->c]; if (v > 65535) return 0; l->c = (uint16_t)v; }
            break;
        }
        case L_GOI: {
            if (l->c >= V.ng) return 0;
            const vmg *g = &V.g[l->c];
            if (l->b != g->na) return 0;
            n = 1 + (l->b + 3u) / 4;
            if (l->b > h->mna) h->mna = l->b;
            l->op = (uint16_t)(L_GOI0 + g->loai);
            break;
        }
        default: if (l->op >= L_SO || (l->op > L_GF && l->op < L_PF) || (l->op > L_PF && l->op < L_GS) || (l->op > L_GS && l->op < L_PS) || (l->op > L_PS && l->op < L_NEW) || (l->op > L_GOI && l->op < L_LOI)) return 0;
        }
        i += n;
        if (i > h->nma) return 0;
    }
    return 1;
}

static jclass *lop_so(uint32_t i) { return i < V.nlp ? V.lp[i] : 0; }

/* tra ve 1 = da nhan ca goi. Hong o dau cung chua dung vao app: moi thay doi de o cuoi */
int vm_nap(jctx *t, const uint8_t *b, size_t n) {
    doc_ D = {b, b + n, 0}, *d = &D;
    if (V.co || n < 32 || d4(d) != 0x31394D56u || d1(d) != VM_PHIEN) { rt_log("[capnhat] goi khong dung dang"); return 0; }
    char mb[17] = {0};
    for (int i = 0; i < 16; i++) mb[i] = (char)d1(d);
    if (memcmp(mb, rt_ma_ban, 16)) { rt_log("[capnhat] goi cua ban app khac"); return 0; }
    V.so = d4(d);
    /* chuoi */
    V.nps = dso(d, 1u << 20);
    V.ps = (jobj *)GC_MALLOC_UNCOLLECTABLE((V.nps + 1) * sizeof(jobj));
    V.sd = (const uint16_t **)calloc(V.nps + 1, sizeof *V.sd);
    V.sn = (int32_t *)calloc(V.nps + 1, 4);
    for (uint32_t i = 0; i < V.nps && !d->hong; i++) {
        uint32_t m = d2(d);
        uint16_t *u = (uint16_t *)malloc(m * 2 + 2);
        for (uint32_t j = 0; j < m; j++) u[j] = (uint16_t)d2(d);
        V.sd[i] = u;
        V.sn[i] = (int32_t)m;
    }
    /* lop moi: tao vo truoc de bang lop tro toi duoc */
    V.nmoi = dso(d, 20000);
    V.moi = (jclass **)calloc(V.nmoi + 1, sizeof *V.moi);
    for (uint32_t i = 0; i < V.nmoi; i++) {
        jclass *k = (jclass *)GC_MALLOC_UNCOLLECTABLE(sizeof(jclass));
        memset(k, 0, sizeof *k);
        k->name = dten(d);
        V.moi[i] = k;
    }
    /* bang lop */
    V.nlp = dso(d, 65535);
    V.lp = (jclass **)calloc(V.nlp + 1, sizeof *V.lp);
    for (uint32_t i = 0; i < V.nlp && !d->hong; i++) {
        uint32_t l = d1(d), x = d4(d);
        jclass *k = 0;
        static jclass *const P[] = {&rt_arr_Z, &rt_arr_B, &rt_arr_C, &rt_arr_S, &rt_arr_I, &rt_arr_J, &rt_arr_F, &rt_arr_D};
        if (l == 0 && x < (uint32_t)rt_nclasses) k = rt_all_classes[x];
        else if (l == 1 && x < V.nmoi) k = V.moi[x];
        else if (l == 2 && x < i) k = rt_arrof(t, V.lp[x]);
        else if (l == 3 && x < 8) k = P[x];
        if (!k) { d->hong = 1; break; }
        V.lp[i] = k;
    }
    /* chi tiet lop moi + lop cua app co them truong / interface / <clinit> */
    typedef struct { jclass *k; uint32_t them, nif, nit; jclass **ifc; itab *it; vlop *v; } doil;
    uint32_t nd = 0;
    doil *dl = 0;
    for (int w = 0; w < 2 && !d->hong; w++) {               /* w = 0: lop moi, 1: lop cu */
        uint32_t m = w ? dso(d, 20000) : V.nmoi;
        dl = (doil *)realloc(dl, (nd + m + 1) * sizeof *dl);
        for (uint32_t i = 0; i < m && !d->hong; i++) {
            doil *q = &dl[nd++];
            memset(q, 0, sizeof *q);
            if (w) q->k = lop_so(d4(d));
            else {
                jclass *k = q->k = V.moi[i], *s = lop_so(d4(d));
                k->flags = d2(d);
                k->istate = d1(d) ? 0 : 2;
                if (!s || (!s->anc && s != k)) { d->hong = 1; break; }      /* lop cha phai dung truoc */
                k->super = s;
                k->depth = s->depth + 1;
                k->anc = (jclass **)malloc((size_t)(k->depth + 1) * sizeof *k->anc);
                memcpy(k->anc, s->anc, (size_t)k->depth * sizeof *k->anc);
                k->anc[k->depth] = k;
                if (!(k->flags & F_IFACE)) {
                    k->nvt = s->nvt;
                    k->vt = (void **)malloc((size_t)(s->nvt + 1) * sizeof(void *));
                    memcpy(k->vt, s->vt, (size_t)s->nvt * sizeof(void *));
                    k->goc = s->goc ? s->goc : (s->isize + 7) & ~7;
                    k->isize = k->goc;
                }
            }
            if (!q->k) { d->hong = 1; break; }
            q->them = d2(d);
            q->v = (vlop *)malloc(sizeof(vlop));
            q->v->clinit = (int32_t)d4(d);
            q->v->tao = (int32_t)d4(d);
            q->nif = d2(d);
            if (q->nif != 0xFFFF) {
                q->ifc = (jclass **)calloc(q->nif + 1, sizeof(jclass *));
                for (uint32_t j = 0; j < q->nif; j++) if (!(q->ifc[j] = lop_so(d4(d)))) d->hong = 1;
            }
            q->nit = d2(d);
            if (q->nit != 0xFFFF) {
                q->it = (itab *)calloc(q->nit + 1, sizeof(itab));
                for (uint32_t j = 0; j < q->nit; j++) {
                    uint32_t s = d2(d), x = d4(d);
                    if (x >= (uint32_t)rt_nmtab || !rt_mtab[x].fn) { d->hong = 1; break; }
                    q->it[j].cls = q->k;
                    q->it[j].sel = (int32_t)s;
                    q->it[j].fn = rt_mtab[x].fn;
                }
            }
        }
    }
    /* truong tinh moi */
    V.ntinh = dso(d, 65535);
    V.tinh = (jval *)GC_MALLOC_UNCOLLECTABLE((V.ntinh + 1) * sizeof(jval));
    for (uint32_t i = 0; i < V.ntinh && !d->hong; i++) {
        uint32_t l = d1(d);
        uint64_t x = d8(d);
        if (l == 1) V.tinh[i].i = (int32_t)(uint32_t)x;
        else if (l == 2) V.tinh[i].j = (int64_t)x;
        else if (l == 3) { if (x >= V.nps) { d->hong = 1; break; } V.tinh[i].a = chuoi(t, (uint32_t)x); }
    }
    /* bang truong */
    V.nfp = dso(d, 65535);
    V.fp = (void **)calloc(V.nfp + 1, sizeof(void *));
    uint8_t *kf = (uint8_t *)malloc(V.nfp + 1);
    for (uint32_t i = 0; i < V.nfp && !d->hong; i++) {
        uint32_t l = d1(d), x = d4(d);
        kf[i] = 9;
        if (l == 0 && x < (uint32_t)rt_nftab) {
            static const char TG[] = "ZBCSIJFDL";
            const char *c = strchr(TG, rt_ftab[x].k);
            kf[i] = c && *c ? (uint8_t)(c - TG) : 10;
            V.fp[i] = rt_ftab[x].p;
        } else if (l == 1) V.fp[i] = (void *)(uintptr_t)x;
        else if (l == 2 && x < V.ntinh) V.fp[i] = &V.tinh[x];
        else d->hong = 1;
    }
    /* ham */
    V.nh = dso(d, 200000);
    V.h = (vmm *)calloc(V.nh + 1, sizeof(vmm));
    for (uint32_t i = 0; i < V.nh && !d->hong; i++) {
        vmm *h = &V.h[i];
        h->lop = lop_so(d4(d));
        h->co = (uint8_t)d1(d);
        h->na = (uint8_t)d1(d);
        h->nreg = (uint16_t)d2(d);
        h->ereg = (uint16_t)d2(d);
        h->ten = dten(d);
        h->nbat = (uint16_t)d2(d);
        h->bat = (vmbat *)calloc(h->nbat + 1u, sizeof(vmbat));
        for (uint32_t j = 0; j < h->nbat; j++) {
            vmbat *q = &h->bat[j];
            q->s = d4(d);
            q->e = d4(d);
            q->h = d4(d);
            uint32_t c = d4(d);
            q->k = c == 0xFFFFFFFFu ? 0 : lop_so(c);
            if (c != 0xFFFFFFFFu && !q->k) d->hong = 1;
        }
        h->nma = dso(d, 1u << 20);
        if (!h->lop || d->p + (size_t)h->nma * 8 > d->e || h->na > h->nreg || h->ereg > h->nreg) { d->hong = 1; break; }
        h->ma = (vml *)malloc((size_t)h->nma * 8 + 8);
        for (uint32_t j = 0; j < h->nma; j++) { vml *l = &h->ma[j]; l->op = (uint16_t)d2(d); l->a = (uint16_t)d2(d); l->b = (uint16_t)d2(d); l->c = (uint16_t)d2(d); }
        for (uint32_t j = 0; j < h->nbat; j++) if (h->bat[j].h >= h->nma) d->hong = 1;
    }
    /* noi goi */
    V.ng = dso(d, 65535);
    V.g = (vmg *)calloc(V.ng + 1, sizeof(vmg));
    for (uint32_t i = 0; i < V.ng && !d->hong; i++) {
        vmg *g = &V.g[i];
        g->loai = (uint8_t)d1(d);
        g->na = (uint8_t)d1(d);
        uint32_t m = d4(d);
        g->x = d4(d);
        if (g->loai > 7) { d->hong = 1; break; }
        if (g->loai == 2 || g->loai == 3) { if (g->x >= V.nh) { d->hong = 1; break; } g->vm = &V.h[g->x]; }
        else if (g->loai != 6) {                            /* m = 1 ham cua app co cung dang */
            if (m >= (uint32_t)rt_nmtab) { d->hong = 1; break; }
            g->dang = rt_mtab[m].dang;
            if (rt_mtab[m].na != g->na) d->hong = 1;
            if (g->loai == 0 || g->loai == 1 || g->loai == 7) { if (g->x >= (uint32_t)rt_nmtab || !rt_mtab[g->x].fn) { d->hong = 1; break; } g->fn = rt_mtab[g->x].fn; }
        }
    }
    for (uint32_t i = 0; i < V.nh && !d->hong; i++) if (!nap_lenh(&V.h[i], kf)) { rt_log("[capnhat] lenh hong o %s", V.h[i].ten); d->hong = 1; }
    free(kf);
    /* ham thay, bang re, o vtable phai sua */
    uint32_t nt = dso(d, 200000);
    const uint8_t *bt = d->p;
    if (d->p + (size_t)nt * 8 > d->e) d->hong = 1; else d->p += (size_t)nt * 8;
    uint32_t nr = dso(d, 1u << 21);
    const uint8_t *br = d->p;
    if (d->p + (size_t)nr * 13 > d->e) d->hong = 1; else d->p += (size_t)nr * 13;
    uint32_t nv = dso(d, 1u << 21);
    const uint8_t *bv = d->p;
    if (d->p + (size_t)nv * 10 > d->e) d->hong = 1; else d->p += (size_t)nv * 10;
    if (!d->hong) {
        doc_ q = {bt, d->e, 0};
        for (uint32_t i = 0; i < nt; i++) { uint32_t m = d4(&q), v = d4(&q); if (m >= (uint32_t)rt_nmtab || v >= V.nh || (rt_mtab[m].co & 6)) d->hong = 1; }
        q.p = br;
        for (uint32_t i = 0; i < nr; i++) { uint32_t c = d4(&q), k = d4(&q), l = d1(&q), x = d4(&q); if (c >= V.nlp || (k < (1u << 24) && k >= (uint32_t)rt_nmtab) || (l ? x >= V.nh : x >= (uint32_t)rt_nmtab || !rt_mtab[x].fn)) d->hong = 1; }
        q.p = bv;
        for (uint32_t i = 0; i < nv; i++) { uint32_t c = d4(&q), s = d2(&q), m = d4(&q); jclass *k = lop_so(c); if (!k || (int32_t)s >= k->nvt || m >= (uint32_t)rt_nmtab || !rt_mtab[m].fn) d->hong = 1; }
    }
    if (d->hong) { rt_log("[capnhat] goi hong"); return 0; }
    /* ---- tu day khong hong duoc nua: ap vao app */
    V.than = (vmm **)calloc((size_t)rt_nmtab + 1, sizeof(vmm *));
    for (V.nrb = 64; V.nrb < nr * 2 + 2; V.nrb *= 2) { }
    V.rb = (re *)calloc(V.nrb, sizeof(re));
    for (uint32_t i = 0; i < nd; i++) {
        doil *q = &dl[i];
        jclass *k = q->k;
        if (q->nif != 0xFFFF) { k->ifc = q->ifc; k->nifc = (int32_t)q->nif; }
        if (q->nit != 0xFFFF) { k->itab = q->it; k->nitab = (int32_t)q->nit; }
        k->vl = q->v;
        if (q->v->clinit >= 0 && k->istate == 2) k->istate = 0;
        if (q->them) {
            if (!k->goc) k->goc = (k->isize + 7) & ~7;
            k->isize = k->goc + (int32_t)(q->them * sizeof(jval));
        }
    }
    free(dl);
    doc_ q = {bt, d->e, 0};
    for (uint32_t i = 0; i < nt; i++) { uint32_t m = d4(&q), v = d4(&q); V.than[m] = &V.h[v]; rt_va[m] |= 1; }
    q.p = br;
    for (uint32_t i = 0; i < nr; i++) {
        const jclass *k = V.lp[d4(&q)];
        uint32_t kh = d4(&q), l = d1(&q), x = d4(&q), h = (uint32_t)((uintptr_t)k >> 4) * 2654435761u ^ kh * 40503u;
        while (V.rb[h & (V.nrb - 1)].cls) h++;
        re *e = &V.rb[h & (V.nrb - 1)];
        e->cls = k;
        e->khoa = kh;
        e->mid = l ? -1 : (int32_t)x;
        e->vm = l ? &V.h[x] : 0;
        if (kh < (1u << 24)) rt_va[kh] |= 2;
    }
    q.p = bv;
    for (uint32_t i = 0; i < nv; i++) { jclass *k = V.lp[d4(&q)]; uint32_t s = d2(&q), m = d4(&q); k->vt[s] = rt_mtab[m].stub ? rt_mtab[m].stub : rt_mtab[m].fn; }
    V.co = 1;
    rt_log("[capnhat] goi %u: %u ham thay, %u lop moi, %u ham", V.so, nt, V.nmoi, V.nh);
    return 1;
}
int vm_so(void) { return V.co ? (int)V.so : 0; }
