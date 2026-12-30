/* gop8.h - ban 88: tron mau 8 diem 1 luc (SSE2 / NEON), ket qua y het cong thuc tung diem o phan duoi moi ham. Dung cho tone co (ngco.c) va mat nuoc (song.c). */
#ifndef GOP8_H
#define GOP8_H
#if defined(__SSE2__)
#include <emmintrin.h>
typedef __m128i g8;                                     /* 8 so 16 bit */
#define G8_1(x) _mm_set1_epi16((short)(x))
#define G8_BYTE(p) _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(p)), _mm_setzero_si128())
#define G8_CONG _mm_add_epi16
#define G8_TRU _mm_sub_epi16
#define G8_NHAN _mm_mullo_epi16
#define G8_PHAI(a, n) _mm_srli_epi16(a, n)
#define G8_MIN _mm_min_epi16
#define G8_MAX _mm_max_epi16
#define G8_TRUKEP _mm_subs_epu16
#define G8_NHANCAO _mm_mulhi_epu16                      /* a * b >> 16 */
static inline g8 g8_nhan8(g8 a, int s) { return _mm_mulhi_epu16(_mm_slli_epi16(a, 7), _mm_set1_epi16((short)(s * 2))); }          /* a * s >> 8, a < 512 */
static inline g8 g8_chon(g8 a, int n, g8 lon, g8 be) { __m128i c = _mm_cmpgt_epi16(a, _mm_set1_epi16((short)n)); return _mm_or_si128(_mm_and_si128(c, lon), _mm_andnot_si128(c, be)); }
static inline void g8_doc(const uint32_t *p, g8 *r, g8 *g, g8 *b) {
    const __m128i m = _mm_set1_epi32(255), x = _mm_loadu_si128((const __m128i *)p), y = _mm_loadu_si128((const __m128i *)(p + 4));
    *r = _mm_packs_epi32(_mm_and_si128(_mm_srli_epi32(x, 16), m), _mm_and_si128(_mm_srli_epi32(y, 16), m)); *g = _mm_packs_epi32(_mm_and_si128(_mm_srli_epi32(x, 8), m), _mm_and_si128(_mm_srli_epi32(y, 8), m)); *b = _mm_packs_epi32(_mm_and_si128(x, m), _mm_and_si128(y, m)); }
static inline void g8_ghi(uint32_t *p, g8 r, g8 g, g8 b) {
    __m128i u = _mm_or_si128(b, _mm_slli_epi16(g, 8)), v = _mm_or_si128(r, _mm_set1_epi16((short)0xFF00)); _mm_storeu_si128((__m128i *)p, _mm_unpacklo_epi16(u, v)); _mm_storeu_si128((__m128i *)(p + 4), _mm_unpackhi_epi16(u, v)); }
static inline int g8_het(g8 a) { return _mm_movemask_epi8(_mm_cmpeq_epi8(a, _mm_setzero_si128())) == 0xFFFF; }          /* ca 8 so deu 0 */
#define G8_CO 1
#elif defined(__ARM_NEON) || defined(__aarch64__)
#include <arm_neon.h>
typedef uint16x8_t g8;
#define G8_1(x) vdupq_n_u16((uint16_t)(x))
#define G8_BYTE(p) vmovl_u8(vld1_u8(p))
#define G8_CONG vaddq_u16
#define G8_TRU vsubq_u16
#define G8_NHAN vmulq_u16
#define G8_PHAI(a, n) vshrq_n_u16(a, n)
#define G8_MIN vminq_u16
#define G8_MAX vmaxq_u16
#define G8_TRUKEP vqsubq_u16
static inline g8 G8_NHANCAO(g8 a, g8 b) { return vcombine_u16(vshrn_n_u32(vmull_u16(vget_low_u16(a), vget_low_u16(b)), 16), vshrn_n_u32(vmull_u16(vget_high_u16(a), vget_high_u16(b)), 16)); }
static inline g8 g8_nhan8(g8 a, int s) { return vcombine_u16(vshrn_n_u32(vmull_n_u16(vget_low_u16(a), (uint16_t)s), 8), vshrn_n_u32(vmull_n_u16(vget_high_u16(a), (uint16_t)s), 8)); }
static inline g8 g8_chon(g8 a, int n, g8 lon, g8 be) { return vbslq_u16(vcgtq_u16(a, vdupq_n_u16((uint16_t)n)), lon, be); }
static inline void g8_doc(const uint32_t *p, g8 *r, g8 *g, g8 *b) { uint8x8x4_t v = vld4_u8((const uint8_t *)p); *b = vmovl_u8(v.val[0]); *g = vmovl_u8(v.val[1]); *r = vmovl_u8(v.val[2]); }
static inline void g8_ghi(uint32_t *p, g8 r, g8 g, g8 b) { uint8x8x4_t v; v.val[0] = vmovn_u16(b); v.val[1] = vmovn_u16(g); v.val[2] = vmovn_u16(r); v.val[3] = vdup_n_u8(255); vst4_u8((uint8_t *)p, v); }
static inline int g8_het(g8 a) { uint64x2_t v = vreinterpretq_u64_u16(a); return (vgetq_lane_u64(v, 0) | vgetq_lane_u64(v, 1)) == 0; }
#define G8_CO 1
#endif
#endif
