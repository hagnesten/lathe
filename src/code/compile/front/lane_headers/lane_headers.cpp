#include "code/compile/front/lane_headers/lane_headers.h"

constinit const char code::lane_headers_mmintrin [ ] = R"lathe(#pragma once
typedef int __m64 __attribute__ ( ( vector_size ( 8 ), may_alias ) );
typedef int __v2si __attribute__ ( ( vector_size ( 8 ) ) );
typedef short __v4hi __attribute__ ( ( vector_size ( 8 ) ) );
typedef char __v8qi __attribute__ ( ( vector_size ( 8 ) ) );
typedef long long __v1di __attribute__ ( ( vector_size ( 8 ) ) );
typedef float __v2sf __attribute__ ( ( vector_size ( 8 ) ) );
typedef signed char __v16qs __attribute__ ( ( vector_size ( 16 ) ) );
static __inline__ void _mm_empty ( void ) { }
#define _m_empty _mm_empty
static __inline__ __m64 _mm_cvtsi32_si64 ( int __a ) { return ( __m64 ) ( long long ) ( unsigned ) __a; }
static __inline__ int _mm_cvtsi64_si32 ( __m64 __a ) { return ( ( __v2si ) __a ) [ 0 ]; }
static __inline__ __m64 _mm_cvtsi64_m64 ( long long __a ) { return ( __m64 ) __a; }
static __inline__ long long _mm_cvtm64_si64 ( __m64 __a ) { return ( long long ) __a; }
#define _mm_cvtsi64x_si64 _mm_cvtsi64_m64
#define _mm_cvtsi64_si64x _mm_cvtm64_si64
#define _m_from_int _mm_cvtsi32_si64
#define _m_to_int _mm_cvtsi64_si32
#define _m_from_int64 _mm_cvtsi64_m64
#define _m_to_int64 _mm_cvtm64_si64
#define _mm_set_pi64x _mm_cvtsi64_m64
static __inline__ __m64 _mm_setzero_si64 ( void ) { return ( __m64 ) 0ll; }
static __inline__ __m64 _mm_set_pi32 ( int __b, int __a ) { __v2si __r = { __a, __b }; return ( __m64 ) __r; }
static __inline__ __m64 _mm_set_pi16 ( short __d, short __c, short __b, short __a ) { __v4hi __r = { __a, __b, __c, __d }; return ( __m64 ) __r; }
static __inline__ __m64 _mm_set_pi8 ( char __h, char __g, char __f, char __e, char __d, char __c, char __b, char __a ) { __v8qi __r = { __a, __b, __c, __d, __e, __f, __g, __h }; return ( __m64 ) __r; }
#define _mm_setr_pi32( __a, __b ) _mm_set_pi32 ( __b, __a )
#define _mm_setr_pi16( __a, __b, __c, __d ) _mm_set_pi16 ( __d, __c, __b, __a )
#define _mm_setr_pi8( __a, __b, __c, __d, __e, __f, __g, __h ) _mm_set_pi8 ( __h, __g, __f, __e, __d, __c, __b, __a )
static __inline__ __m64 _mm_set1_pi32 ( int __a ) { return _mm_set_pi32 ( __a, __a ); }
static __inline__ __m64 _mm_set1_pi16 ( short __a ) { return _mm_set_pi16 ( __a, __a, __a, __a ); }
static __inline__ __m64 _mm_set1_pi8 ( char __a ) { return _mm_set_pi8 ( __a, __a, __a, __a, __a, __a, __a, __a ); }
static __inline__ __m64 _mm_add_pi8 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v8qi ) __a + ( __v8qi ) __b ); }
#define _m_paddb _mm_add_pi8
static __inline__ __m64 _mm_sub_pi8 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v8qi ) __a - ( __v8qi ) __b ); }
#define _m_psubb _mm_sub_pi8
static __inline__ __m64 _mm_cmpeq_pi8 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v8qi ) __a == ( __v8qi ) __b ); }
#define _m_pcmpeqb _mm_cmpeq_pi8
static __inline__ __m64 _mm_cmpgt_pi8 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( signed char __attribute__ ( ( vector_size ( 8 ) ) ) ) __a > ( signed char __attribute__ ( ( vector_size ( 8 ) ) ) ) __b ); }
#define _m_pcmpgtb _mm_cmpgt_pi8
static __inline__ __m64 _mm_add_pi16 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v4hi ) __a + ( __v4hi ) __b ); }
#define _m_paddw _mm_add_pi16
static __inline__ __m64 _mm_sub_pi16 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v4hi ) __a - ( __v4hi ) __b ); }
#define _m_psubw _mm_sub_pi16
static __inline__ __m64 _mm_cmpeq_pi16 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v4hi ) __a == ( __v4hi ) __b ); }
#define _m_pcmpeqw _mm_cmpeq_pi16
static __inline__ __m64 _mm_cmpgt_pi16 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v4hi ) __a > ( __v4hi ) __b ); }
#define _m_pcmpgtw _mm_cmpgt_pi16
static __inline__ __m64 _mm_add_pi32 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v2si ) __a + ( __v2si ) __b ); }
#define _m_paddd _mm_add_pi32
static __inline__ __m64 _mm_sub_pi32 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v2si ) __a - ( __v2si ) __b ); }
#define _m_psubd _mm_sub_pi32
static __inline__ __m64 _mm_cmpeq_pi32 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v2si ) __a == ( __v2si ) __b ); }
#define _m_pcmpeqd _mm_cmpeq_pi32
static __inline__ __m64 _mm_cmpgt_pi32 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v2si ) __a > ( __v2si ) __b ); }
#define _m_pcmpgtd _mm_cmpgt_pi32
static __inline__ __m64 _mm_add_si64 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v1di ) __a + ( __v1di ) __b ); }
static __inline__ __m64 _mm_sub_si64 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v1di ) __a - ( __v1di ) __b ); }
static __inline__ __m64 _mm_mullo_pi16 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v4hi ) __a * ( __v4hi ) __b ); }
#define _m_pmullw _mm_mullo_pi16
static __inline__ __m64 _mm_and_si64 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v1di ) __a & ( __v1di ) __b ); }
#define _m_pand _mm_and_si64
static __inline__ __m64 _mm_or_si64 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v1di ) __a | ( __v1di ) __b ); }
#define _m_por _mm_or_si64
static __inline__ __m64 _mm_xor_si64 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ( __v1di ) __a ^ ( __v1di ) __b ); }
#define _m_pxor _mm_xor_si64
static __inline__ __m64 _mm_andnot_si64 ( __m64 __a, __m64 __b ) { return ( __m64 ) ( ~( __v1di ) __a & ( __v1di ) __b ); }
#define _m_pandn _mm_andnot_si64
static __inline__ __m64 _mm_slli_pi16 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return __n > 15u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned short __attribute__ ( ( vector_size ( 8 ) ) ) ) __a << ( unsigned short ) __n ); }
static __inline__ __m64 _mm_sll_pi16 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return __n > 15u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned short __attribute__ ( ( vector_size ( 8 ) ) ) ) __a << ( unsigned short ) __n ); }
#define _m_psllw _mm_sll_pi16
#define _m_psllwi _mm_slli_pi16
static __inline__ __m64 _mm_srli_pi16 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return __n > 15u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned short __attribute__ ( ( vector_size ( 8 ) ) ) ) __a >> ( unsigned short ) __n ); }
static __inline__ __m64 _mm_srl_pi16 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return __n > 15u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned short __attribute__ ( ( vector_size ( 8 ) ) ) ) __a >> ( unsigned short ) __n ); }
#define _m_psrlw _mm_srl_pi16
#define _m_psrlwi _mm_srli_pi16
static __inline__ __m64 _mm_srai_pi16 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return ( __m64 ) ( ( __v4hi ) __a >> ( short ) ( __n > 15u ? 15 : __n ) ); }
static __inline__ __m64 _mm_sra_pi16 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return ( __m64 ) ( ( __v4hi ) __a >> ( short ) ( __n > 15u ? 15 : __n ) ); }
#define _m_psraw _mm_sra_pi16
#define _m_psrawi _mm_srai_pi16
static __inline__ __m64 _mm_slli_pi32 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return __n > 31u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned __attribute__ ( ( vector_size ( 8 ) ) ) ) __a << ( unsigned ) __n ); }
static __inline__ __m64 _mm_sll_pi32 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return __n > 31u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned __attribute__ ( ( vector_size ( 8 ) ) ) ) __a << ( unsigned ) __n ); }
#define _m_pslld _mm_sll_pi32
#define _m_pslldi _mm_slli_pi32
static __inline__ __m64 _mm_srli_pi32 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return __n > 31u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned __attribute__ ( ( vector_size ( 8 ) ) ) ) __a >> ( unsigned ) __n ); }
static __inline__ __m64 _mm_srl_pi32 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return __n > 31u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned __attribute__ ( ( vector_size ( 8 ) ) ) ) __a >> ( unsigned ) __n ); }
#define _m_psrld _mm_srl_pi32
#define _m_psrldi _mm_srli_pi32
static __inline__ __m64 _mm_srai_pi32 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return ( __m64 ) ( ( __v2si ) __a >> ( int ) ( __n > 31u ? 31 : __n ) ); }
static __inline__ __m64 _mm_sra_pi32 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return ( __m64 ) ( ( __v2si ) __a >> ( int ) ( __n > 31u ? 31 : __n ) ); }
#define _m_psrad _mm_sra_pi32
#define _m_psradi _mm_srai_pi32
static __inline__ __m64 _mm_slli_si64 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return __n > 63u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned long long __attribute__ ( ( vector_size ( 8 ) ) ) ) __a << ( unsigned long long ) __n ); }
static __inline__ __m64 _mm_sll_si64 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return __n > 63u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned long long __attribute__ ( ( vector_size ( 8 ) ) ) ) __a << ( unsigned long long ) __n ); }
#define _m_psllq _mm_sll_si64
#define _m_psllqi _mm_slli_si64
static __inline__ __m64 _mm_srli_si64 ( __m64 __a, int __b ) { unsigned long long __n = ( unsigned ) __b; return __n > 63u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned long long __attribute__ ( ( vector_size ( 8 ) ) ) ) __a >> ( unsigned long long ) __n ); }
static __inline__ __m64 _mm_srl_si64 ( __m64 __a, __m64 __b ) { unsigned long long __n = ( unsigned long long ) __b; return __n > 63u ? _mm_setzero_si64 ( ) : ( __m64 ) ( ( unsigned long long __attribute__ ( ( vector_size ( 8 ) ) ) ) __a >> ( unsigned long long ) __n ); }
#define _m_psrlq _mm_srl_si64
#define _m_psrlqi _mm_srli_si64
)lathe";

constinit const char code::lane_headers_xmmintrin [ ] = R"lathe(#pragma once
#include <mmintrin.h>
#include <mm_malloc.h>
enum _mm_hint { _MM_HINT_ET0 = 7, _MM_HINT_ET1 = 6, _MM_HINT_T0 = 3, _MM_HINT_T1 = 2, _MM_HINT_T2 = 1, _MM_HINT_NTA = 0 };
#define _MM_SHUFFLE( __d, __c, __b, __a ) ( ( __d ) << 6 | ( __c ) << 4 | ( __b ) << 2 | ( __a ) )
#ifdef __cplusplus
extern "C" {
#endif
typedef float __m128 __attribute__ ( ( vector_size ( 16 ), may_alias ) );
typedef double __m128d __attribute__ ( ( vector_size ( 16 ), may_alias ) );
typedef long long __m128i __attribute__ ( ( vector_size ( 16 ), may_alias ) );
typedef float __m128_u __attribute__ ( ( vector_size ( 16 ), may_alias, aligned ( 1 ) ) );
typedef double __m128d_u __attribute__ ( ( vector_size ( 16 ), may_alias, aligned ( 1 ) ) );
typedef long long __m128i_u __attribute__ ( ( vector_size ( 16 ), may_alias, aligned ( 1 ) ) );
typedef float __v4sf __attribute__ ( ( vector_size ( 16 ) ) );
typedef double __v2df __attribute__ ( ( vector_size ( 16 ) ) );
typedef long long __v2di __attribute__ ( ( vector_size ( 16 ) ) );
typedef unsigned long long __v2du __attribute__ ( ( vector_size ( 16 ) ) );
typedef int __v4si __attribute__ ( ( vector_size ( 16 ) ) );
typedef unsigned __v4su __attribute__ ( ( vector_size ( 16 ) ) );
typedef short __v8hi __attribute__ ( ( vector_size ( 16 ) ) );
typedef unsigned short __v8hu __attribute__ ( ( vector_size ( 16 ) ) );
typedef char __v16qi __attribute__ ( ( vector_size ( 16 ) ) );
typedef unsigned char __v16qu __attribute__ ( ( vector_size ( 16 ) ) );
void _mm_prefetch ( void const*, int );
__m128 _mm_setzero_ps ( void );
typedef __m128 __lathe_xmm_2 ( __m128, __m128 ); __lathe_xmm_2 _mm_add_ss, _mm_sub_ss, _mm_mul_ss, _mm_div_ss, _mm_min_ss, _mm_max_ss, _mm_add_ps, _mm_sub_ps, _mm_mul_ps, _mm_div_ps, _mm_min_ps, _mm_max_ps,
	_mm_and_ps, _mm_andnot_ps, _mm_or_ps, _mm_xor_ps, _mm_cmpeq_ss, _mm_cmplt_ss, _mm_cmple_ss, _mm_cmpgt_ss, _mm_cmpge_ss, _mm_cmpneq_ss, _mm_cmpnlt_ss, _mm_cmpnle_ss, _mm_cmpngt_ss, _mm_cmpnge_ss,
	_mm_cmpord_ss, _mm_cmpunord_ss, _mm_cmpeq_ps, _mm_cmplt_ps, _mm_cmple_ps, _mm_cmpgt_ps, _mm_cmpge_ps, _mm_cmpneq_ps, _mm_cmpnlt_ps, _mm_cmpnle_ps, _mm_cmpngt_ps, _mm_cmpnge_ps, _mm_cmpord_ps, _mm_cmpunord_ps,
	_mm_unpackhi_ps, _mm_unpacklo_ps, _mm_movehl_ps, _mm_movelh_ps, _mm_move_ss;
typedef __m128 __lathe_xmm_3 ( __m128 ); __lathe_xmm_3 _mm_sqrt_ss, _mm_rcp_ss, _mm_rsqrt_ss, _mm_sqrt_ps, _mm_rcp_ps, _mm_rsqrt_ps;
typedef int __lathe_xmm_4 ( __m128, __m128 ); __lathe_xmm_4 _mm_comieq_ss, _mm_comilt_ss, _mm_comile_ss, _mm_comigt_ss, _mm_comige_ss, _mm_comineq_ss, _mm_ucomieq_ss, _mm_ucomilt_ss, _mm_ucomile_ss,
	_mm_ucomigt_ss, _mm_ucomige_ss, _mm_ucomineq_ss;
typedef int __lathe_xmm_5 ( __m128 ); __lathe_xmm_5 _mm_cvt_ss2si, _mm_cvtt_ss2si, _mm_movemask_ps;
typedef long long __lathe_xmm_6 ( __m128 ); __lathe_xmm_6 _mm_cvtss_si64, _mm_cvttss_si64;
__m128 _mm_cvt_si2ss ( __m128, int );
__m128 _mm_cvtsi64_ss ( __m128, long long );
__m128 _mm_shuffle_ps ( __m128, __m128, int );
typedef __m128 __lathe_xmm_10 ( __m128, __m64 const* ); __lathe_xmm_10 _mm_loadh_pi, _mm_loadl_pi;
typedef void __lathe_xmm_11 ( __m64*, __m128 ); __lathe_xmm_11 _mm_storeh_pi, _mm_storel_pi;
typedef __m128 __lathe_xmm_12 ( float ); __lathe_xmm_12 _mm_set_ss, _mm_set_ps1;
typedef __m128 __lathe_xmm_13 ( float const* ); __lathe_xmm_13 _mm_load_ss, _mm_load_ps1, _mm_load_ps, _mm_loadu_ps, _mm_loadr_ps;
typedef __m128 __lathe_xmm_14 ( float, float, float, float ); __lathe_xmm_14 _mm_set_ps, _mm_setr_ps;
typedef void __lathe_xmm_15 ( float*, __m128 ); __lathe_xmm_15 _mm_store_ss, _mm_store_ps, _mm_storeu_ps, _mm_store_ps1, _mm_storer_ps, _mm_stream_ps;
float _mm_cvtss_f32 ( __m128 );
void _mm_sfence ( void );
__m128i _mm_setzero_si128 ( void );

#ifdef __cplusplus
}
#endif
static __inline__ void _mm_pause ( void ) { __asm__ __volatile__ ( "pause" : : : "memory" ); }
#define _MM_PICK_OUT_PS( __a, __n ) _mm_set_ss ( ( ( __v4sf ) ( __a ) ) [ __n ] )
static __inline__ unsigned int _mm_getcsr ( void ) { unsigned int __r; __asm__ __volatile__ ( "stmxcsr %0" : "=m" ( __r ) ); return __r; }
static __inline__ void _mm_setcsr ( unsigned int __a ) { __asm__ __volatile__ ( "ldmxcsr %0" : : "m" ( __a ) ); }
#define _MM_EXCEPT_MASK 0x003F
#define _MM_EXCEPT_INVALID 0x0001
#define _MM_EXCEPT_DENORM 0x0002
#define _MM_EXCEPT_DIV_ZERO 0x0004
#define _MM_EXCEPT_OVERFLOW 0x0008
#define _MM_EXCEPT_UNDERFLOW 0x0010
#define _MM_EXCEPT_INEXACT 0x0020
#define _MM_MASK_MASK 0x1F80
#define _MM_MASK_INVALID 0x0080
#define _MM_MASK_DENORM 0x0100
#define _MM_MASK_DIV_ZERO 0x0200
#define _MM_MASK_OVERFLOW 0x0400
#define _MM_MASK_UNDERFLOW 0x0800
#define _MM_MASK_INEXACT 0x1000
#define _MM_ROUND_MASK 0x6000
#define _MM_ROUND_NEAREST 0x0000
#define _MM_ROUND_DOWN 0x2000
#define _MM_ROUND_UP 0x4000
#define _MM_ROUND_TOWARD_ZERO 0x6000
#define _MM_FLUSH_ZERO_MASK 0x8000
#define _MM_FLUSH_ZERO_ON 0x8000
#define _MM_FLUSH_ZERO_OFF 0x0000
#define _MM_DENORMALS_ZERO_MASK 0x0040
#define _MM_DENORMALS_ZERO_ON 0x0040
#define _MM_DENORMALS_ZERO_OFF 0x0000
#define _MM_GET_EXCEPTION_MASK( ) ( _mm_getcsr ( ) & _MM_MASK_MASK )
#define _MM_SET_EXCEPTION_MASK( __a ) _mm_setcsr ( ( _mm_getcsr ( ) & ~_MM_MASK_MASK ) | ( __a ) )
#define _MM_GET_EXCEPTION_STATE( ) ( _mm_getcsr ( ) & _MM_EXCEPT_MASK )
#define _MM_SET_EXCEPTION_STATE( __a ) _mm_setcsr ( ( _mm_getcsr ( ) & ~_MM_EXCEPT_MASK ) | ( __a ) )
#define _MM_GET_ROUNDING_MODE( ) ( _mm_getcsr ( ) & _MM_ROUND_MASK )
#define _MM_SET_ROUNDING_MODE( __a ) _mm_setcsr ( ( _mm_getcsr ( ) & ~_MM_ROUND_MASK ) | ( __a ) )
#define _MM_GET_FLUSH_ZERO_MODE( ) ( _mm_getcsr ( ) & _MM_FLUSH_ZERO_MASK )
#define _MM_SET_FLUSH_ZERO_MODE( __a ) _mm_setcsr ( ( _mm_getcsr ( ) & ~_MM_FLUSH_ZERO_MASK ) | ( __a ) )
#define _MM_GET_DENORMALS_ZERO_MODE( ) ( _mm_getcsr ( ) & _MM_DENORMALS_ZERO_MASK )
#define _MM_SET_DENORMALS_ZERO_MODE( __a ) _mm_setcsr ( ( _mm_getcsr ( ) & ~_MM_DENORMALS_ZERO_MASK ) | ( __a ) )
#define _mm_cvtsi32_ss _mm_cvt_si2ss
#define _mm_load1_ps _mm_load_ps1
#define _mm_store1_ps _mm_store_ps1
#define _mm_set1_ps _mm_set_ps1
#define _mm_cvtss_si32 _mm_cvt_ss2si
#define _mm_cvttss_si32 _mm_cvtt_ss2si
#define _mm_cvtsi64x_ss _mm_cvtsi64_ss
#define _mm_cvtss_si64x _mm_cvtss_si64
#define _mm_cvttss_si64x _mm_cvttss_si64
#define _MM_TRANSPOSE4_PS( __a, __b, __c, __d ) do { __m128 __e = _mm_unpacklo_ps ( __a, __b ), __f = _mm_unpacklo_ps ( __c, __d ), __g = _mm_unpackhi_ps ( __a, __b ), __h = _mm_unpackhi_ps ( __c, __d ); ( __a ) = _mm_movelh_ps ( __e, __f ); ( __b ) = _mm_movehl_ps ( __f, __e ); ( __c ) = _mm_movelh_ps ( __g, __h ); ( __d ) = _mm_movehl_ps ( __h, __g ); } while ( 0 )
static __inline__ __m128 _mm_undefined_ps ( void ) { return _mm_setzero_ps ( ); }
)lathe";

constinit const char code::lane_headers_emmintrin [ ] = R"lathe(#pragma once
#include <xmmintrin.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef __m128d __lathe_emm_0 ( double ); __lathe_emm_0 _mm_set_sd, _mm_set1_pd;
typedef __m128d __lathe_emm_1 ( double, double ); __lathe_emm_1 _mm_set_pd, _mm_setr_pd;
__m128d _mm_setzero_pd ( void );
typedef __m128d __lathe_emm_3 ( __m128d, __m128d ); __lathe_emm_3 _mm_move_sd, _mm_add_pd, _mm_add_sd, _mm_sub_pd, _mm_sub_sd, _mm_mul_pd, _mm_mul_sd, _mm_div_pd, _mm_div_sd, _mm_sqrt_sd, _mm_min_pd,
	_mm_min_sd, _mm_max_pd, _mm_max_sd, _mm_and_pd, _mm_andnot_pd, _mm_or_pd, _mm_xor_pd, _mm_cmpeq_pd, _mm_cmplt_pd, _mm_cmple_pd, _mm_cmpgt_pd, _mm_cmpge_pd, _mm_cmpneq_pd, _mm_cmpnlt_pd, _mm_cmpnle_pd,
	_mm_cmpngt_pd, _mm_cmpnge_pd, _mm_cmpord_pd, _mm_cmpunord_pd, _mm_cmpeq_sd, _mm_cmplt_sd, _mm_cmple_sd, _mm_cmpgt_sd, _mm_cmpge_sd, _mm_cmpneq_sd, _mm_cmpnlt_sd, _mm_cmpnle_sd, _mm_cmpngt_sd, _mm_cmpnge_sd,
	_mm_cmpord_sd, _mm_cmpunord_sd, _mm_unpackhi_pd, _mm_unpacklo_pd;
typedef __m128d __lathe_emm_4 ( double const* ); __lathe_emm_4 _mm_load_pd, _mm_loadu_pd, _mm_load1_pd, _mm_load_sd, _mm_loadr_pd;
typedef void __lathe_emm_5 ( double*, __m128d ); __lathe_emm_5 _mm_store_pd, _mm_storeu_pd, _mm_store_sd, _mm_storel_pd, _mm_storeh_pd, _mm_store1_pd, _mm_storer_pd, _mm_stream_pd;
double _mm_cvtsd_f64 ( __m128d );
typedef int __lathe_emm_7 ( __m128i ); __lathe_emm_7 _mm_cvtsi128_si32, _mm_movemask_epi8;
long long _mm_cvtsi128_si64 ( __m128i );
__m128d _mm_sqrt_pd ( __m128d );
typedef int __lathe_emm_10 ( __m128d, __m128d ); __lathe_emm_10 _mm_comieq_sd, _mm_comilt_sd, _mm_comile_sd, _mm_comigt_sd, _mm_comige_sd, _mm_comineq_sd, _mm_ucomieq_sd, _mm_ucomilt_sd, _mm_ucomile_sd,
	_mm_ucomigt_sd, _mm_ucomige_sd, _mm_ucomineq_sd;
__m128i _mm_set_epi64x ( long long, long long );
typedef __m128i __lathe_emm_12 ( int, int, int, int ); __lathe_emm_12 _mm_set_epi32, _mm_setr_epi32;
typedef __m128i __lathe_emm_13 ( short, short, short, short, short, short, short, short ); __lathe_emm_13 _mm_set_epi16, _mm_setr_epi16;
typedef __m128i __lathe_emm_14 ( char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char ); __lathe_emm_14 _mm_set_epi8, _mm_setr_epi8;
typedef __m128i __lathe_emm_15 ( long long ); __lathe_emm_15 _mm_set1_epi64x, _mm_cvtsi64_si128;
typedef __m128i __lathe_emm_16 ( int ); __lathe_emm_16 _mm_set1_epi32, _mm_cvtsi32_si128;
__m128i _mm_set1_epi16 ( short );
__m128i _mm_set1_epi8 ( char );
__m128i _mm_load_si128 ( __m128i const* );
typedef __m128i __lathe_emm_20 ( void const* ); __lathe_emm_20 _mm_loadu_si128, _mm_loadl_epi64;
typedef void __lathe_emm_21 ( __m128i*, __m128i ); __lathe_emm_21 _mm_store_si128, _mm_stream_si128;
typedef void __lathe_emm_22 ( void*, __m128i ); __lathe_emm_22 _mm_storeu_si128, _mm_storel_epi64;
__m128i _mm_move_epi64 ( __m128i );
__m128i _mm_setzero_si128 ( void );
typedef __m128d __lathe_emm_25 ( __m128i ); __lathe_emm_25 _mm_cvtepi32_pd, _mm_castsi128_pd;
typedef __m128 __lathe_emm_26 ( __m128i ); __lathe_emm_26 _mm_cvtepi32_ps, _mm_castsi128_ps;
typedef __m128i __lathe_emm_27 ( __m128d ); __lathe_emm_27 _mm_cvtpd_epi32, _mm_cvttpd_epi32, _mm_castpd_si128;
typedef __m128 __lathe_emm_28 ( __m128d ); __lathe_emm_28 _mm_cvtpd_ps, _mm_castpd_ps;
typedef __m128i __lathe_emm_29 ( __m128 ); __lathe_emm_29 _mm_cvtps_epi32, _mm_cvttps_epi32, _mm_castps_si128;
typedef __m128d __lathe_emm_30 ( __m128 ); __lathe_emm_30 _mm_cvtps_pd, _mm_castps_pd;
typedef int __lathe_emm_31 ( __m128d ); __lathe_emm_31 _mm_cvtsd_si32, _mm_cvttsd_si32, _mm_movemask_pd;
typedef long long __lathe_emm_32 ( __m128d ); __lathe_emm_32 _mm_cvtsd_si64, _mm_cvttsd_si64;
__m128 _mm_cvtsd_ss ( __m128, __m128d );
__m128d _mm_cvtsi32_sd ( __m128d, int );
__m128d _mm_cvtsi64_sd ( __m128d, long long );
__m128d _mm_cvtss_sd ( __m128d, __m128 );
__m128d _mm_shuffle_pd ( __m128d, __m128d, int );
typedef __m128d __lathe_emm_38 ( __m128d, double const* ); __lathe_emm_38 _mm_loadh_pd, _mm_loadl_pd;
typedef __m128i __lathe_emm_39 ( __m128i, __m128i ); __lathe_emm_39 _mm_packs_epi16, _mm_packs_epi32, _mm_packus_epi16, _mm_unpackhi_epi8, _mm_unpackhi_epi16, _mm_unpackhi_epi32, _mm_unpackhi_epi64,
	_mm_unpacklo_epi8, _mm_unpacklo_epi16, _mm_unpacklo_epi32, _mm_unpacklo_epi64, _mm_add_epi8, _mm_add_epi16, _mm_add_epi32, _mm_add_epi64, _mm_adds_epi8, _mm_adds_epi16, _mm_adds_epu8, _mm_adds_epu16,
	_mm_sub_epi8, _mm_sub_epi16, _mm_sub_epi32, _mm_sub_epi64, _mm_subs_epi8, _mm_subs_epi16, _mm_subs_epu8, _mm_subs_epu16, _mm_madd_epi16, _mm_mulhi_epi16, _mm_mullo_epi16, _mm_mul_epu32, _mm_sll_epi16,
	_mm_sll_epi32, _mm_sll_epi64, _mm_sra_epi16, _mm_sra_epi32, _mm_srl_epi16, _mm_srl_epi32, _mm_srl_epi64, _mm_and_si128, _mm_andnot_si128, _mm_or_si128, _mm_xor_si128, _mm_cmpeq_epi8, _mm_cmpeq_epi16,
	_mm_cmpeq_epi32, _mm_cmplt_epi8, _mm_cmplt_epi16, _mm_cmplt_epi32, _mm_cmpgt_epi8, _mm_cmpgt_epi16, _mm_cmpgt_epi32, _mm_max_epi16, _mm_max_epu8, _mm_min_epi16, _mm_min_epu8, _mm_mulhi_epu16, _mm_avg_epu8,
	_mm_avg_epu16, _mm_sad_epu8;
typedef __m128i __lathe_emm_40 ( __m128i, int ); __lathe_emm_40 _mm_slli_epi16, _mm_slli_epi32, _mm_slli_epi64, _mm_srai_epi16, _mm_srai_epi32, _mm_srli_si128, _mm_slli_si128, _mm_srli_epi16, _mm_srli_epi32,
	_mm_srli_epi64, _mm_shufflehi_epi16, _mm_shufflelo_epi16, _mm_shuffle_epi32;
int _mm_extract_epi16 ( __m128i, int );
__m128i _mm_insert_epi16 ( __m128i, int, int );
void _mm_stream_si32 ( int*, int );
void _mm_lfence ( void );
#ifdef __cplusplus
}
#endif
#define _MM_SHUFFLE2( __b, __a ) ( ( __b ) << 1 | ( __a ) )
#define _mm_bslli_si128 _mm_slli_si128
#define _mm_bsrli_si128 _mm_srli_si128
#define _mm_cvtsd_si64x _mm_cvtsd_si64
#define _mm_cvttsd_si64x _mm_cvttsd_si64
#define _mm_cvtsi128_si64x _mm_cvtsi128_si64
#define _mm_cvtsi64x_sd _mm_cvtsi64_sd
#define _mm_cvtsi64x_si128 _mm_cvtsi64_si128
#define _mm_load_pd1 _mm_load1_pd
#define _mm_store_pd1 _mm_store1_pd
#define _mm_set_pd1 _mm_set1_pd
static __inline__ void _mm_mfence ( void ) { __asm__ __volatile__ ( "mfence" : : : "memory" ); }
static __inline__ __m128d _mm_undefined_pd ( void ) { return _mm_setzero_pd ( ); }
static __inline__ __m128i _mm_undefined_si128 ( void ) { return _mm_setzero_si128 ( ); }
static __inline__ void _mm_clflush ( void const* __p ) { __asm__ __volatile__ ( "clflush %0" : "+m" ( *( char* ) __p ) ); }
static __inline__ void _mm_stream_si64 ( long long* __p, long long __a ) { __asm__ __volatile__ ( "movnti %1, %0" : "=m" ( *__p ) : "r" ( __a ) ); }
static __inline__ __m128i _mm_loadu_si64 ( void const* __p ) { return _mm_loadl_epi64 ( ( __m128i const* ) __p ); }
static __inline__ __m128i _mm_loadu_si32 ( void const* __p ) { int __a; __builtin_memcpy ( &__a, __p, 4 ); return _mm_cvtsi32_si128 ( __a ); }
static __inline__ __m128i _mm_loadu_si16 ( void const* __p ) { unsigned short __a; __builtin_memcpy ( &__a, __p, 2 ); return _mm_cvtsi32_si128 ( __a ); }
static __inline__ void _mm_storeu_si64 ( void* __p, __m128i __a ) { _mm_storel_epi64 ( ( __m128i* ) __p, __a ); }
static __inline__ void _mm_storeu_si32 ( void* __p, __m128i __a ) { int __b = _mm_cvtsi128_si32 ( __a ); __builtin_memcpy ( __p, &__b, 4 ); }
static __inline__ void _mm_storeu_si16 ( void* __p, __m128i __a ) { int __b = _mm_cvtsi128_si32 ( __a ); __builtin_memcpy ( __p, &__b, 2 ); }
static __inline__ void _mm_maskmoveu_si128 ( __m128i __a, __m128i __b, char* __p ) { __asm__ __volatile__ ( "maskmovdqu %1, %0" : : "x" ( __a ), "x" ( __b ), "D" ( __p ) : "memory" ); }
static __inline__ __m128i _mm_movpi64_epi64 ( __m64 __a ) { return _mm_cvtsi64_si128 ( ( long long ) __a ); }
static __inline__ __m64 _mm_movepi64_pi64 ( __m128i __a ) { return ( __m64 ) _mm_cvtsi128_si64 ( __a ); }
static __inline__ __m64 _mm_adds_pi8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_adds_epi8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_paddsb _mm_adds_pi8
static __inline__ __m64 _mm_adds_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_adds_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_paddsw _mm_adds_pi16
static __inline__ __m64 _mm_adds_pu8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_adds_epu8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_paddusb _mm_adds_pu8
static __inline__ __m64 _mm_adds_pu16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_adds_epu16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_paddusw _mm_adds_pu16
static __inline__ __m64 _mm_subs_pi8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_subs_epi8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_psubsb _mm_subs_pi8
static __inline__ __m64 _mm_subs_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_subs_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_psubsw _mm_subs_pi16
static __inline__ __m64 _mm_subs_pu8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_subs_epu8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_psubusb _mm_subs_pu8
static __inline__ __m64 _mm_subs_pu16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_subs_epu16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_psubusw _mm_subs_pu16
static __inline__ __m64 _mm_madd_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_madd_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pmaddwd _mm_madd_pi16
static __inline__ __m64 _mm_mulhi_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_mulhi_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pmulhw _mm_mulhi_pi16
static __inline__ __m64 _mm_mulhi_pu16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_mulhi_epu16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pmulhuw _mm_mulhi_pu16
static __inline__ __m64 _mm_max_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_max_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pmaxsw _mm_max_pi16
static __inline__ __m64 _mm_max_pu8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_max_epu8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pmaxub _mm_max_pu8
static __inline__ __m64 _mm_min_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_min_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pminsw _mm_min_pi16
static __inline__ __m64 _mm_min_pu8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_min_epu8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pminub _mm_min_pu8
static __inline__ __m64 _mm_avg_pu8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_avg_epu8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pavgb _mm_avg_pu8
static __inline__ __m64 _mm_avg_pu16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_avg_epu16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_pavgw _mm_avg_pu16
static __inline__ __m64 _mm_sad_pu8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_sad_epu8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_psadbw _mm_sad_pu8
static __inline__ __m64 _mm_unpacklo_pi8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_unpacklo_epi8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_punpcklbw _mm_unpacklo_pi8
static __inline__ __m64 _mm_unpacklo_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_unpacklo_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_punpcklwd _mm_unpacklo_pi16
static __inline__ __m64 _mm_unpacklo_pi32 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_unpacklo_epi32 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
#define _m_punpckldq _mm_unpacklo_pi32
static __inline__ __m64 _mm_mul_su32 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_mul_epu32 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
static __inline__ __m64 _mm_unpackhi_pi8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_srli_si128 ( _mm_unpacklo_epi8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ), 8 ) ); }
#define _m_punpckhbw _mm_unpackhi_pi8
static __inline__ __m64 _mm_unpackhi_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_srli_si128 ( _mm_unpacklo_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ), 8 ) ); }
#define _m_punpckhwd _mm_unpackhi_pi16
static __inline__ __m64 _mm_unpackhi_pi32 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_srli_si128 ( _mm_unpacklo_epi32 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ), 8 ) ); }
#define _m_punpckhdq _mm_unpackhi_pi32
static __inline__ __m64 _mm_packs_pi16 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_packs_epi16 ( __c, __c ) ); }
#define _m_packsswb _mm_packs_pi16
static __inline__ __m64 _mm_packs_pi32 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_packs_epi32 ( __c, __c ) ); }
#define _m_packssdw _mm_packs_pi32
static __inline__ __m64 _mm_packs_pu16 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_packus_epi16 ( __c, __c ) ); }
#define _m_packuswb _mm_packs_pu16
static __inline__ int _mm_movemask_pi8 ( __m64 __a ) { return _mm_movemask_epi8 ( _mm_movpi64_epi64 ( __a ) ) & 255; }
#define _m_pmovmskb _mm_movemask_pi8
#define _mm_extract_pi16( __a, __n ) ( ( int ) ( unsigned short ) ( ( __v4hi ) ( __m64 ) ( __a ) ) [ ( __n ) & 3 ] )
#define _m_pextrw _mm_extract_pi16
#define _mm_insert_pi16( __a, __b, __n ) __extension__ ( { __v4hi __r = ( __v4hi ) ( __m64 ) ( __a ); __r [ ( __n ) & 3 ] = ( short ) ( __b ); ( __m64 ) __r; } )
#define _m_pinsrw _mm_insert_pi16
#define _mm_shuffle_pi16( __a, __n ) _mm_movepi64_pi64 ( _mm_shufflelo_epi16 ( _mm_movpi64_epi64 ( __a ), __n ) )
#define _m_pshufw _mm_shuffle_pi16
static __inline__ void _mm_maskmove_si64 ( __m64 __a, __m64 __b, char* __p ) { for ( int __i = 0; __i < 8; __i++ ) if ( ( ( __v8qi ) __b ) [ __i ] & 128 ) __p [ __i ] = ( ( __v8qi ) __a ) [ __i ]; }
#define _m_maskmovq _mm_maskmove_si64
static __inline__ void _mm_stream_pi ( __m64* __p, __m64 __a ) { *__p = __a; }
static __inline__ __m128 _mm_cvtpi32_ps ( __m128 __a, __m64 __b ) { return _mm_movelh_ps ( _mm_cvtepi32_ps ( _mm_movpi64_epi64 ( __b ) ), _mm_movehl_ps ( __a, __a ) ); }
#define _mm_cvt_pi2ps _mm_cvtpi32_ps
static __inline__ __m64 _mm_cvtps_pi32 ( __m128 __a ) { return _mm_movepi64_pi64 ( _mm_cvtps_epi32 ( __a ) ); }
static __inline__ __m64 _mm_cvttps_pi32 ( __m128 __a ) { return _mm_movepi64_pi64 ( _mm_cvttps_epi32 ( __a ) ); }
#define _mm_cvt_ps2pi _mm_cvtps_pi32
#define _mm_cvtt_ps2pi _mm_cvttps_pi32
static __inline__ __m128 _mm_cvtpi16_ps ( __m64 __a ) { return _mm_cvtepi32_ps ( _mm_srai_epi32 ( _mm_unpacklo_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __a ) ), 16 ) ); }
static __inline__ __m128 _mm_cvtpu16_ps ( __m64 __a ) { return _mm_cvtepi32_ps ( _mm_unpacklo_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_setzero_si128 ( ) ) ); }
static __inline__ __m128 _mm_cvtpi8_ps ( __m64 __a ) { __m128i __b = _mm_unpacklo_epi8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __a ) ); return _mm_cvtepi32_ps ( _mm_srai_epi32 ( _mm_unpacklo_epi16 ( __b, __b ), 24 ) ); }
static __inline__ __m128 _mm_cvtpu8_ps ( __m64 __a ) { __m128i __z = _mm_setzero_si128 ( ); return _mm_cvtepi32_ps ( _mm_unpacklo_epi16 ( _mm_unpacklo_epi8 ( _mm_movpi64_epi64 ( __a ), __z ), __z ) ); }
static __inline__ __m128 _mm_cvtpi32x2_ps ( __m64 __a, __m64 __b ) { return _mm_cvtepi32_ps ( _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
static __inline__ __m64 _mm_cvtps_pi16 ( __m128 __a ) { __m128i __b = _mm_cvtps_epi32 ( __a ); return _mm_movepi64_pi64 ( _mm_packs_epi32 ( __b, __b ) ); }
static __inline__ __m64 _mm_cvtps_pi8 ( __m128 __a ) { __m128i __b = _mm_cvtps_epi32 ( __a ); __b = _mm_packs_epi32 ( __b, _mm_setzero_si128 ( ) ); return _mm_movepi64_pi64 ( _mm_packs_epi16 ( __b, __b ) ); }
static __inline__ __m128d _mm_cvtpi32_pd ( __m64 __a ) { return _mm_cvtepi32_pd ( _mm_movpi64_epi64 ( __a ) ); }
static __inline__ __m64 _mm_cvtpd_pi32 ( __m128d __a ) { return _mm_movepi64_pi64 ( _mm_cvtpd_epi32 ( __a ) ); }
static __inline__ __m64 _mm_cvttpd_pi32 ( __m128d __a ) { return _mm_movepi64_pi64 ( _mm_cvttpd_epi32 ( __a ) ); }
static __inline__ __m128i _mm_set_epi64 ( __m64 __b, __m64 __a ) { return _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); }
#define _mm_setr_epi64( __a, __b ) _mm_set_epi64 ( __b, __a )
static __inline__ __m128i _mm_set1_epi64 ( __m64 __a ) { return _mm_set_epi64 ( __a, __a ); }
)lathe";

constinit const char code::lane_headers_pmmintrin [ ] = R"lathe(#pragma once
#include <emmintrin.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef __m128 __lathe_pmm_0 ( __m128, __m128 ); __lathe_pmm_0 _mm_addsub_ps, _mm_hadd_ps, _mm_hsub_ps;
typedef __m128 __lathe_pmm_1 ( __m128 ); __lathe_pmm_1 _mm_movehdup_ps, _mm_moveldup_ps;
typedef __m128d __lathe_pmm_2 ( __m128d, __m128d ); __lathe_pmm_2 _mm_addsub_pd, _mm_hadd_pd, _mm_hsub_pd;
__m128d _mm_loaddup_pd ( double const* );
__m128d _mm_movedup_pd ( __m128d );
__m128i _mm_lddqu_si128 ( __m128i const* );
#ifdef __cplusplus
}
#endif
)lathe";

constinit const char code::lane_headers_tmmintrin [ ] = R"lathe(#pragma once
#include <pmmintrin.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef __m128i __lathe_tmm_0 ( __m128i, __m128i ); __lathe_tmm_0 _mm_hadd_epi16, _mm_hadd_epi32, _mm_hadds_epi16, _mm_hsub_epi16, _mm_hsub_epi32, _mm_hsubs_epi16, _mm_maddubs_epi16, _mm_mulhrs_epi16,
	_mm_shuffle_epi8, _mm_sign_epi8, _mm_sign_epi16, _mm_sign_epi32;
__m128i _mm_alignr_epi8 ( __m128i, __m128i, int );
typedef __m128i __lathe_tmm_2 ( __m128i ); __lathe_tmm_2 _mm_abs_epi8, _mm_abs_epi16, _mm_abs_epi32;
#ifdef __cplusplus
}
#endif
static __inline__ __m64 _mm_abs_pi8 ( __m64 __a ) { return _mm_movepi64_pi64 ( _mm_abs_epi8 ( _mm_movpi64_epi64 ( __a ) ) ); }
static __inline__ __m64 _mm_abs_pi16 ( __m64 __a ) { return _mm_movepi64_pi64 ( _mm_abs_epi16 ( _mm_movpi64_epi64 ( __a ) ) ); }
static __inline__ __m64 _mm_abs_pi32 ( __m64 __a ) { return _mm_movepi64_pi64 ( _mm_abs_epi32 ( _mm_movpi64_epi64 ( __a ) ) ); }
static __inline__ __m64 _mm_sign_pi8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_sign_epi8 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
static __inline__ __m64 _mm_sign_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_sign_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
static __inline__ __m64 _mm_sign_pi32 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_sign_epi32 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
static __inline__ __m64 _mm_maddubs_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_maddubs_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
static __inline__ __m64 _mm_mulhrs_pi16 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_mulhrs_epi16 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ) ); }
static __inline__ __m64 _mm_hadd_pi16 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_hadd_epi16 ( __c, __c ) ); }
static __inline__ __m64 _mm_hadd_pi32 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_hadd_epi32 ( __c, __c ) ); }
static __inline__ __m64 _mm_hadds_pi16 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_hadds_epi16 ( __c, __c ) ); }
static __inline__ __m64 _mm_hsub_pi16 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_hsub_epi16 ( __c, __c ) ); }
static __inline__ __m64 _mm_hsub_pi32 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_hsub_epi32 ( __c, __c ) ); }
static __inline__ __m64 _mm_hsubs_pi16 ( __m64 __a, __m64 __b ) { __m128i __c = _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __a ), _mm_movpi64_epi64 ( __b ) ); return _mm_movepi64_pi64 ( _mm_hsubs_epi16 ( __c, __c ) ); }
static __inline__ __m64 _mm_shuffle_pi8 ( __m64 __a, __m64 __b ) { return _mm_movepi64_pi64 ( _mm_shuffle_epi8 ( _mm_movpi64_epi64 ( __a ), _mm_and_si128 ( _mm_movpi64_epi64 ( __b ), _mm_set1_epi8 ( ( char ) 0x87 ) ) ) ); }
#define _mm_alignr_pi8( __a, __b, __n ) _mm_movepi64_pi64 ( _mm_alignr_epi8 ( _mm_setzero_si128 ( ), _mm_unpacklo_epi64 ( _mm_movpi64_epi64 ( __b ), _mm_movpi64_epi64 ( __a ) ), __n ) )
)lathe";

constinit const char code::lane_headers_popcntintrin [ ] = R"lathe(#pragma once
#ifdef __cplusplus
extern "C" {
#endif
int _mm_popcnt_u32 ( unsigned int );
long long _mm_popcnt_u64 ( unsigned long long );
#ifdef __cplusplus
}
#endif
)lathe";

constinit const char code::lane_headers_smmintrin [ ] = R"lathe(#pragma once
#include <tmmintrin.h>
#include <popcntintrin.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef int __lathe_smm_0 ( __m128i, __m128i ); __lathe_smm_0 _mm_testz_si128, _mm_testc_si128, _mm_testnzc_si128;
__m128d _mm_round_pd ( __m128d, int );
typedef __m128d __lathe_smm_2 ( __m128d, __m128d, int ); __lathe_smm_2 _mm_round_sd, _mm_blend_pd, _mm_dp_pd;
__m128 _mm_round_ps ( __m128, int );
typedef __m128 __lathe_smm_4 ( __m128, __m128, int ); __lathe_smm_4 _mm_round_ss, _mm_blend_ps, _mm_dp_ps, _mm_insert_ps;
typedef __m128i __lathe_smm_5 ( __m128i, __m128i, int ); __lathe_smm_5 _mm_blend_epi16, _mm_mpsadbw_epu8, _mm_cmpistrm;
__m128i _mm_blendv_epi8 ( __m128i, __m128i, __m128i );
__m128 _mm_blendv_ps ( __m128, __m128, __m128 );
__m128d _mm_blendv_pd ( __m128d, __m128d, __m128d );
typedef __m128i __lathe_smm_9 ( __m128i, __m128i ); __lathe_smm_9 _mm_cmpeq_epi64, _mm_min_epi8, _mm_max_epi8, _mm_min_epu16, _mm_max_epu16, _mm_min_epi32, _mm_max_epi32, _mm_min_epu32, _mm_max_epu32,
	_mm_mullo_epi32, _mm_mul_epi32, _mm_packus_epi32, _mm_cmpgt_epi64;
int _mm_extract_ps ( __m128, int );
typedef __m128i __lathe_smm_11 ( __m128i, int, int ); __lathe_smm_11 _mm_insert_epi8, _mm_insert_epi32;
__m128i _mm_insert_epi64 ( __m128i, long long, int );
typedef int __lathe_smm_13 ( __m128i, int ); __lathe_smm_13 _mm_extract_epi8, _mm_extract_epi32;
long long _mm_extract_epi64 ( __m128i, int );
typedef __m128i __lathe_smm_15 ( __m128i ); __lathe_smm_15 _mm_minpos_epu16, _mm_cvtepi8_epi32, _mm_cvtepi16_epi32, _mm_cvtepi8_epi64, _mm_cvtepi32_epi64, _mm_cvtepi16_epi64, _mm_cvtepi8_epi16,
	_mm_cvtepu8_epi32, _mm_cvtepu16_epi32, _mm_cvtepu8_epi64, _mm_cvtepu32_epi64, _mm_cvtepu16_epi64, _mm_cvtepu8_epi16;
__m128i _mm_stream_load_si128 ( __m128i* );
typedef int __lathe_smm_17 ( __m128i, __m128i, int ); __lathe_smm_17 _mm_cmpistri, _mm_cmpistra, _mm_cmpistrc, _mm_cmpistro, _mm_cmpistrs, _mm_cmpistrz;
__m128i _mm_cmpestrm ( __m128i, int, __m128i, int, int );
typedef int __lathe_smm_19 ( __m128i, int, __m128i, int, int ); __lathe_smm_19 _mm_cmpestri, _mm_cmpestra, _mm_cmpestrc, _mm_cmpestro, _mm_cmpestrs, _mm_cmpestrz;
unsigned int _mm_crc32_u8 ( unsigned int, unsigned char );
unsigned int _mm_crc32_u16 ( unsigned int, unsigned short );
unsigned int _mm_crc32_u32 ( unsigned int, unsigned int );
unsigned long long _mm_crc32_u64 ( unsigned long long, unsigned long long );
#ifdef __cplusplus
}
#endif
#define _MM_FROUND_TO_NEAREST_INT 0
#define _MM_FROUND_TO_NEG_INF 1
#define _MM_FROUND_TO_POS_INF 2
#define _MM_FROUND_TO_ZERO 3
#define _MM_FROUND_CUR_DIRECTION 4
#define _MM_FROUND_RAISE_EXC 0
#define _MM_FROUND_NO_EXC 8
#define _MM_FROUND_NINT 0
#define _MM_FROUND_FLOOR 1
#define _MM_FROUND_CEIL 2
#define _MM_FROUND_TRUNC 3
#define _MM_FROUND_RINT 4
#define _MM_FROUND_NEARBYINT 12
#define _mm_floor_ps( __a ) _mm_round_ps ( __a, 1 )
#define _mm_floor_pd( __a ) _mm_round_pd ( __a, 1 )
#define _mm_floor_ss( __a, __b ) _mm_round_ss ( __a, __b, 1 )
#define _mm_floor_sd( __a, __b ) _mm_round_sd ( __a, __b, 1 )
#define _mm_ceil_ps( __a ) _mm_round_ps ( __a, 2 )
#define _mm_ceil_pd( __a ) _mm_round_pd ( __a, 2 )
#define _mm_ceil_ss( __a, __b ) _mm_round_ss ( __a, __b, 2 )
#define _mm_ceil_sd( __a, __b ) _mm_round_sd ( __a, __b, 2 )
#define _mm_test_all_zeros( __a, __b ) _mm_testz_si128 ( __a, __b )
#define _mm_test_mix_ones_zeros( __a, __b ) _mm_testnzc_si128 ( __a, __b )
#define _mm_test_all_ones( __a ) _mm_testc_si128 ( __a, _mm_set1_epi32 ( -1 ) )
#define _MM_MK_INSERTPS_NDX( __a, __b, __c ) ( ( __a ) << 6 | ( __b ) << 4 | ( __c ) )
#define _MM_EXTRACT_FLOAT( __a, __b, __n ) ( ( __a ) = ( ( __v4sf ) ( __b ) ) [ __n ] )
#define _SIDD_UBYTE_OPS 0
#define _SIDD_UWORD_OPS 1
#define _SIDD_SBYTE_OPS 2
#define _SIDD_SWORD_OPS 3
#define _SIDD_CMP_EQUAL_ANY 0
#define _SIDD_CMP_RANGES 4
#define _SIDD_CMP_EQUAL_EACH 8
#define _SIDD_CMP_EQUAL_ORDERED 12
#define _SIDD_POSITIVE_POLARITY 0
#define _SIDD_NEGATIVE_POLARITY 16
#define _SIDD_MASKED_POSITIVE_POLARITY 32
#define _SIDD_MASKED_NEGATIVE_POLARITY 48
#define _SIDD_LEAST_SIGNIFICANT 0
#define _SIDD_MOST_SIGNIFICANT 64
#define _SIDD_BIT_MASK 0
#define _SIDD_UNIT_MASK 64
)lathe";

constinit const char code::lane_headers_nmmintrin [ ] = R"lathe(#pragma once
#include <smmintrin.h>
)lathe";

constinit const char code::lane_headers_wmmintrin [ ] = R"lathe(#pragma once
#include <emmintrin.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef __m128i __lathe_wmm_0 ( __m128i, __m128i ); __lathe_wmm_0 _mm_aesdec_si128, _mm_aesdeclast_si128, _mm_aesenc_si128, _mm_aesenclast_si128;
__m128i _mm_aesimc_si128 ( __m128i );
__m128i _mm_aeskeygenassist_si128 ( __m128i, int );
__m128i _mm_clmulepi64_si128 ( __m128i, __m128i, int );
#ifdef __cplusplus
}
#endif
)lathe";

constinit const char code::lane_headers_ia32intrin [ ] = R"lathe(#pragma once
static __inline__ void __pause ( void ) { __asm__ __volatile__ ( "pause" ); }
static __inline__ unsigned long long __readeflags ( void ) { unsigned long long __r; __asm__ __volatile__ ( "pushfq; popq %0" : "=r" ( __r ) : : "memory" ); return __r; }
static __inline__ void __writeeflags ( unsigned long long __a ) { __asm__ __volatile__ ( "pushq %0; popfq" : : "r" ( __a ) : "cc", "memory" ); }
static __inline__ unsigned int __crc32b ( unsigned int __a, unsigned char __b ) { __asm__ ( "crc32b %1, %0" : "+r" ( __a ) : "r" ( __b ) ); return __a; }
static __inline__ unsigned int __crc32w ( unsigned int __a, unsigned short __b ) { __asm__ ( "crc32w %1, %0" : "+r" ( __a ) : "r" ( __b ) ); return __a; }
static __inline__ unsigned int __crc32d ( unsigned int __a, unsigned int __b ) { __asm__ ( "crc32l %1, %0" : "+r" ( __a ) : "r" ( __b ) ); return __a; }
static __inline__ unsigned long long __crc32q ( unsigned long long __a, unsigned long long __b ) { __asm__ ( "crc32q %1, %0" : "+r" ( __a ) : "r" ( __b ) ); return __a; }
static __inline__ unsigned long long __rdtsc ( void ) { unsigned __a, __d; __asm__ __volatile__ ( "rdtsc" : "=a" ( __a ), "=d" ( __d ) ); return ( unsigned long long ) __d << 32 | __a; }
static __inline__ unsigned long long __rdtscp ( unsigned int* __p ) { unsigned __a, __d, __c; __asm__ __volatile__ ( "rdtscp" : "=a" ( __a ), "=d" ( __d ), "=c" ( __c ) ); *__p = __c; return ( unsigned long long ) __d << 32 | __a; }
static __inline__ unsigned long long __rdpmc ( int __n ) { unsigned __a, __d; __asm__ __volatile__ ( "rdpmc" : "=a" ( __a ), "=d" ( __d ) : "c" ( __n ) ); return ( unsigned long long ) __d << 32 | __a; }
static __inline__ unsigned long long _xgetbv ( unsigned int __n ) { unsigned __a, __d; __asm__ __volatile__ ( "xgetbv" : "=a" ( __a ), "=d" ( __d ) : "c" ( __n ) ); return ( unsigned long long ) __d << 32 | __a; }
#define _rdtsc __rdtsc
#define _rdtscp __rdtscp
#define _rdpmc __rdpmc
#define __bsfd( __a ) __builtin_ctz ( __a )
#define __bsfq( __a ) __builtin_ctzll ( __a )
#define __bsrd( __a ) ( 31 - __builtin_clz ( __a ) )
#define __bsrq( __a ) ( 63 - __builtin_clzll ( __a ) )
#define _bit_scan_forward __bsfd
#define _bit_scan_reverse __bsrd
#define __bswapd( __a ) __builtin_bswap32 ( __a )
#define __bswapq( __a ) __builtin_bswap64 ( __a )
#define _bswap __bswapd
#define _bswap64 __bswapq
#define __popcntd( __a ) __builtin_popcount ( __a )
#define __popcntq( __a ) __builtin_popcountll ( __a )
#define _popcnt32 __popcntd
#define _popcnt64 __popcntq
static __inline__ unsigned char __rolb ( unsigned char __a, int __n ) { return ( unsigned char ) ( __a << ( __n & 7 ) | __a >> ( -__n & 7 ) ); }
static __inline__ unsigned short __rolw ( unsigned short __a, int __n ) { return ( unsigned short ) ( __a << ( __n & 15 ) | __a >> ( -__n & 15 ) ); }
static __inline__ unsigned int __rold ( unsigned int __a, int __n ) { return ( unsigned int ) ( __a << ( __n & 31 ) | __a >> ( -__n & 31 ) ); }
static __inline__ unsigned long long __rolq ( unsigned long long __a, int __n ) { return ( unsigned long long ) ( __a << ( __n & 63 ) | __a >> ( -__n & 63 ) ); }
static __inline__ unsigned char __rorb ( unsigned char __a, int __n ) { return ( unsigned char ) ( __a >> ( __n & 7 ) | __a << ( -__n & 7 ) ); }
static __inline__ unsigned short __rorw ( unsigned short __a, int __n ) { return ( unsigned short ) ( __a >> ( __n & 15 ) | __a << ( -__n & 15 ) ); }
static __inline__ unsigned int __rord ( unsigned int __a, int __n ) { return ( unsigned int ) ( __a >> ( __n & 31 ) | __a << ( -__n & 31 ) ); }
static __inline__ unsigned long long __rorq ( unsigned long long __a, int __n ) { return ( unsigned long long ) ( __a >> ( __n & 63 ) | __a << ( -__n & 63 ) ); }
#define _rotl( __a, __n ) __rold ( __a, __n )
#define _rotr( __a, __n ) __rord ( __a, __n )
#define _rotwl __rolw
#define _rotwr __rorw
#define _lrotl __rolq
#define _lrotr __rorq
)lathe";

constinit const char code::lane_headers_x86gprintrin [ ] = R"lathe(#pragma once
#include <ia32intrin.h>
static __inline__ unsigned int __blsr_u32 ( unsigned int __a ) { return __a & ( __a - 1 ); }
static __inline__ unsigned int __blsi_u32 ( unsigned int __a ) { return __a & -__a; }
static __inline__ unsigned int __blsmsk_u32 ( unsigned int __a ) { return __a ^ ( __a - 1 ); }
static __inline__ unsigned int __andn_u32 ( unsigned int __a, unsigned int __b ) { return ~__a & __b; }
static __inline__ unsigned int __bextr_u32 ( unsigned int __a, unsigned int __b ) { unsigned int __r; __asm__ ( "bextr %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) : "cc" ); return __r; }
static __inline__ unsigned int _bextr_u32 ( unsigned int __a, unsigned int __b, unsigned int __c ) { return __bextr_u32 ( __a, ( __b & 255 ) | ( __c & 255 ) << 8 ); }
static __inline__ unsigned int _bzhi_u32 ( unsigned int __a, unsigned int __b ) { unsigned int __r, __n = __b; __asm__ ( "bzhi %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __n ) : "cc" ); return __r; }
static __inline__ unsigned int _pdep_u32 ( unsigned int __a, unsigned int __b ) { unsigned int __r; __asm__ ( "pdep %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ unsigned int _pext_u32 ( unsigned int __a, unsigned int __b ) { unsigned int __r; __asm__ ( "pext %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
#define _blsr_u32 __blsr_u32
#define _blsi_u32 __blsi_u32
#define _blsmsk_u32 __blsmsk_u32
#define _andn_u32 __andn_u32
static __inline__ unsigned int __tzcnt_u32 ( unsigned int __a ) { return __a ? __builtin_ctzll ( __a ) : 32; }
#define _tzcnt_u32 __tzcnt_u32
static __inline__ unsigned int _lzcnt_u32 ( unsigned int __a ) { return __a ? __builtin_clzll ( __a ) - 32 : 32; }
static __inline__ unsigned long long __blsr_u64 ( unsigned long long __a ) { return __a & ( __a - 1 ); }
static __inline__ unsigned long long __blsi_u64 ( unsigned long long __a ) { return __a & -__a; }
static __inline__ unsigned long long __blsmsk_u64 ( unsigned long long __a ) { return __a ^ ( __a - 1 ); }
static __inline__ unsigned long long __andn_u64 ( unsigned long long __a, unsigned long long __b ) { return ~__a & __b; }
static __inline__ unsigned long long __bextr_u64 ( unsigned long long __a, unsigned long long __b ) { unsigned long long __r; __asm__ ( "bextr %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) : "cc" ); return __r; }
static __inline__ unsigned long long _bextr_u64 ( unsigned long long __a, unsigned int __b, unsigned int __c ) { return __bextr_u64 ( __a, ( __b & 255 ) | ( __c & 255 ) << 8 ); }
static __inline__ unsigned long long _bzhi_u64 ( unsigned long long __a, unsigned int __b ) { unsigned long long __r, __n = __b; __asm__ ( "bzhi %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __n ) : "cc" ); return __r; }
static __inline__ unsigned long long _pdep_u64 ( unsigned long long __a, unsigned long long __b ) { unsigned long long __r; __asm__ ( "pdep %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ unsigned long long _pext_u64 ( unsigned long long __a, unsigned long long __b ) { unsigned long long __r; __asm__ ( "pext %2, %1, %0" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
#define _blsr_u64 __blsr_u64
#define _blsi_u64 __blsi_u64
#define _blsmsk_u64 __blsmsk_u64
#define _andn_u64 __andn_u64
static __inline__ unsigned long long __tzcnt_u64 ( unsigned long long __a ) { return __a ? __builtin_ctzll ( __a ) : 64; }
#define _tzcnt_u64 __tzcnt_u64
static __inline__ unsigned long long _lzcnt_u64 ( unsigned long long __a ) { return __a ? __builtin_clzll ( __a ) : 64; }
static __inline__ unsigned short __tzcnt_u16 ( unsigned short __a ) { return __builtin_ctz ( __a | 65536u ); }
#define _tzcnt_u16 __tzcnt_u16
#define __lzcnt32 _lzcnt_u32
#define __lzcnt64 _lzcnt_u64
static __inline__ unsigned short __lzcnt16 ( unsigned short __a ) { return __builtin_clz ( ( unsigned ) __a << 16 | 32768u ); }
static __inline__ unsigned long long _mulx_u64 ( unsigned long long __a, unsigned long long __b, unsigned long long* __p ) { unsigned __int128 __r = ( unsigned __int128 ) __a * __b; *__p = ( unsigned long long ) ( __r >> 64 ); return ( unsigned long long ) __r; }
static __inline__ unsigned int _mulx_u32 ( unsigned int __a, unsigned int __b, unsigned int* __p ) { unsigned long long __r = ( unsigned long long ) __a * __b; *__p = ( unsigned int ) ( __r >> 32 ); return ( unsigned int ) __r; }
unsigned char _addcarry_u32 ( unsigned char, unsigned int, unsigned int, unsigned int* ), _subborrow_u32 ( unsigned char, unsigned int, unsigned int, unsigned int* );
unsigned char _addcarry_u64 ( unsigned char, unsigned long long, unsigned long long, unsigned long long* ), _subborrow_u64 ( unsigned char, unsigned long long, unsigned long long, unsigned long long* );
#define _addcarryx_u32 _addcarry_u32
#define _addcarryx_u64 _addcarry_u64
static __inline__ int _rdrand16_step ( unsigned short* __p ) { unsigned char __c; unsigned short __r; __asm__ __volatile__ ( "rdrand %0\n\tsetc %1" : "=&r" ( __r ), "=q" ( __c ) : : "cc" ); *__p = __r; return __c; }
static __inline__ int _rdseed16_step ( unsigned short* __p ) { unsigned char __c; unsigned short __r; __asm__ __volatile__ ( "rdseed %0\n\tsetc %1" : "=&r" ( __r ), "=q" ( __c ) : : "cc" ); *__p = __r; return __c; }
static __inline__ int _rdrand32_step ( unsigned int* __p ) { unsigned char __c; unsigned int __r; __asm__ __volatile__ ( "rdrand %0\n\tsetc %1" : "=&r" ( __r ), "=q" ( __c ) : : "cc" ); *__p = __r; return __c; }
static __inline__ int _rdseed32_step ( unsigned int* __p ) { unsigned char __c; unsigned int __r; __asm__ __volatile__ ( "rdseed %0\n\tsetc %1" : "=&r" ( __r ), "=q" ( __c ) : : "cc" ); *__p = __r; return __c; }
static __inline__ int _rdrand64_step ( unsigned long long* __p ) { unsigned char __c; unsigned long long __r; __asm__ __volatile__ ( "rdrand %0\n\tsetc %1" : "=&r" ( __r ), "=q" ( __c ) : : "cc" ); *__p = __r; return __c; }
static __inline__ int _rdseed64_step ( unsigned long long* __p ) { unsigned char __c; unsigned long long __r; __asm__ __volatile__ ( "rdseed %0\n\tsetc %1" : "=&r" ( __r ), "=q" ( __c ) : : "cc" ); *__p = __r; return __c; }
)lathe";

constinit const char code::lane_headers_immintrin [ ] = R"lathe(#pragma once
#include <x86gprintrin.h>
#include <wmmintrin.h>
#include <smmintrin.h>
typedef float __m256 __attribute__ ( ( vector_size ( 32 ), may_alias ) );
typedef double __m256d __attribute__ ( ( vector_size ( 32 ), may_alias ) );
typedef long long __m256i __attribute__ ( ( vector_size ( 32 ), may_alias ) );
typedef float __v8sf __attribute__ ( ( vector_size ( 32 ) ) );
typedef double __v4df __attribute__ ( ( vector_size ( 32 ) ) );
typedef long long __v4di __attribute__ ( ( vector_size ( 32 ) ) );
typedef unsigned long long __v4du __attribute__ ( ( vector_size ( 32 ) ) );
typedef int __v8si __attribute__ ( ( vector_size ( 32 ) ) );
typedef unsigned int __v8su __attribute__ ( ( vector_size ( 32 ) ) );
typedef short __v16hi __attribute__ ( ( vector_size ( 32 ) ) );
typedef unsigned short __v16hu __attribute__ ( ( vector_size ( 32 ) ) );
typedef char __v32qi __attribute__ ( ( vector_size ( 32 ) ) );
typedef unsigned char __v32qu __attribute__ ( ( vector_size ( 32 ) ) );
typedef float __v16sf __attribute__ ( ( vector_size ( 64 ) ) );
typedef double __v8df __attribute__ ( ( vector_size ( 64 ) ) );
typedef long long __v8di __attribute__ ( ( vector_size ( 64 ) ) );
typedef unsigned long long __v8du __attribute__ ( ( vector_size ( 64 ) ) );
typedef int __v16si __attribute__ ( ( vector_size ( 64 ) ) );
typedef unsigned int __v16su __attribute__ ( ( vector_size ( 64 ) ) );
typedef short __v32hi __attribute__ ( ( vector_size ( 64 ) ) );
typedef unsigned short __v32hu __attribute__ ( ( vector_size ( 64 ) ) );
typedef char __v64qi __attribute__ ( ( vector_size ( 64 ) ) );
typedef unsigned char __v64qu __attribute__ ( ( vector_size ( 64 ) ) );
typedef float __m512 __attribute__ ( ( vector_size ( 64 ), may_alias ) );
typedef double __m512d __attribute__ ( ( vector_size ( 64 ), may_alias ) );
typedef long long __m512i __attribute__ ( ( vector_size ( 64 ), may_alias ) );
typedef float __m256_u __attribute__ ( ( vector_size ( 32 ), may_alias, aligned ( 1 ) ) );
typedef double __m256d_u __attribute__ ( ( vector_size ( 32 ), may_alias, aligned ( 1 ) ) );
typedef long long __m256i_u __attribute__ ( ( vector_size ( 32 ), may_alias, aligned ( 1 ) ) );
#ifdef __cplusplus
extern "C" {
#endif
typedef __m256d __lathe_avx_0 ( __m256d, __m256d ); __lathe_avx_0 _mm256_add_pd, _mm256_addsub_pd, _mm256_and_pd, _mm256_andnot_pd, _mm256_div_pd, _mm256_hadd_pd, _mm256_hsub_pd, _mm256_max_pd, _mm256_min_pd,
	_mm256_mul_pd, _mm256_or_pd, _mm256_sub_pd, _mm256_xor_pd, _mm256_unpackhi_pd, _mm256_unpacklo_pd;
typedef __m256 __lathe_avx_1 ( __m256, __m256 ); __lathe_avx_1 _mm256_add_ps, _mm256_addsub_ps, _mm256_and_ps, _mm256_andnot_ps, _mm256_div_ps, _mm256_hadd_ps, _mm256_hsub_ps, _mm256_max_ps, _mm256_min_ps,
	_mm256_mul_ps, _mm256_or_ps, _mm256_sub_ps, _mm256_xor_ps, _mm256_unpackhi_ps, _mm256_unpacklo_ps;
typedef __m256d __lathe_avx_2 ( __m256d, __m256d, int ); __lathe_avx_2 _mm256_blend_pd, _mm256_shuffle_pd, _mm256_cmp_pd, _mm256_permute2f128_pd;
typedef __m256 __lathe_avx_3 ( __m256, __m256, int ); __lathe_avx_3 _mm256_blend_ps, _mm256_dp_ps, _mm256_shuffle_ps, _mm256_cmp_ps, _mm256_permute2f128_ps;
__m256d _mm256_blendv_pd ( __m256d, __m256d, __m256d );
__m256 _mm256_blendv_ps ( __m256, __m256, __m256 );
typedef __m128d __lathe_avx_6 ( __m128d, __m128d, int ); __lathe_avx_6 _mm_cmp_pd, _mm_cmp_sd;
typedef __m128 __lathe_avx_7 ( __m128, __m128, int ); __lathe_avx_7 _mm_cmp_ps, _mm_cmp_ss;
__m256d _mm256_cvtepi32_pd ( __m128i );
typedef __m256 __lathe_avx_9 ( __m256i ); __lathe_avx_9 _mm256_cvtepi32_ps, _mm256_castsi256_ps;
__m128 _mm256_cvtpd_ps ( __m256d );
typedef __m256i __lathe_avx_11 ( __m256 ); __lathe_avx_11 _mm256_cvtps_epi32, _mm256_cvttps_epi32, _mm256_castps_si256;
__m256d _mm256_cvtps_pd ( __m128 );
typedef __m128i __lathe_avx_13 ( __m256d ); __lathe_avx_13 _mm256_cvttpd_epi32, _mm256_cvtpd_epi32;
__m128d _mm256_extractf128_pd ( __m256d, int );
__m128 _mm256_extractf128_ps ( __m256, int );
__m128i _mm256_extractf128_si256 ( __m256i, int );
typedef int __lathe_avx_17 ( __m256i, int ); __lathe_avx_17 _mm256_extract_epi32, _mm256_extract_epi16, _mm256_extract_epi8;
long long _mm256_extract_epi64 ( __m256i, int );
typedef void __lathe_avx_19 ( void ); __lathe_avx_19 _mm256_zeroall, _mm256_zeroupper;
__m128d _mm_permutevar_pd ( __m128d, __m128i );
__m256d _mm256_permutevar_pd ( __m256d, __m256i );
__m128 _mm_permutevar_ps ( __m128, __m128i );
__m256 _mm256_permutevar_ps ( __m256, __m256i );
__m128d _mm_permute_pd ( __m128d, int );
typedef __m256d __lathe_avx_25 ( __m256d, int ); __lathe_avx_25 _mm256_permute_pd, _mm256_round_pd;
__m128 _mm_permute_ps ( __m128, int );
typedef __m256 __lathe_avx_27 ( __m256, int ); __lathe_avx_27 _mm256_permute_ps, _mm256_round_ps;
__m256i _mm256_permute2f128_si256 ( __m256i, __m256i, int );
__m128 _mm_broadcast_ss ( float const* );
typedef __m256d __lathe_avx_30 ( double const* ); __lathe_avx_30 _mm256_broadcast_sd, _mm256_load_pd, _mm256_loadu_pd;
typedef __m256 __lathe_avx_31 ( float const* ); __lathe_avx_31 _mm256_broadcast_ss, _mm256_load_ps, _mm256_loadu_ps;
__m256d _mm256_broadcast_pd ( __m128d const* );
__m256 _mm256_broadcast_ps ( __m128 const* );
__m256d _mm256_insertf128_pd ( __m256d, __m128d, int );
__m256 _mm256_insertf128_ps ( __m256, __m128, int );
__m256i _mm256_insertf128_si256 ( __m256i, __m128i, int );
typedef __m256i __lathe_avx_37 ( __m256i, int, int ); __lathe_avx_37 _mm256_insert_epi32, _mm256_insert_epi16, _mm256_insert_epi8;
__m256i _mm256_insert_epi64 ( __m256i, long long, int );
typedef void __lathe_avx_39 ( double*, __m256d ); __lathe_avx_39 _mm256_store_pd, _mm256_storeu_pd, _mm256_stream_pd;
typedef void __lathe_avx_40 ( float*, __m256 ); __lathe_avx_40 _mm256_store_ps, _mm256_storeu_ps, _mm256_stream_ps;
typedef __m256i __lathe_avx_41 ( __m256i const* ); __lathe_avx_41 _mm256_load_si256, _mm256_lddqu_si256;
typedef void __lathe_avx_42 ( __m256i*, __m256i ); __lathe_avx_42 _mm256_store_si256, _mm256_stream_si256;
__m256i _mm256_loadu_si256 ( void const* );
void _mm256_storeu_si256 ( void*, __m256i );
__m128d _mm_maskload_pd ( double const*, __m128i );
void _mm_maskstore_pd ( double*, __m128i, __m128d );
__m256d _mm256_maskload_pd ( double const*, __m256i );
void _mm256_maskstore_pd ( double*, __m256i, __m256d );
__m128 _mm_maskload_ps ( float const*, __m128i );
void _mm_maskstore_ps ( float*, __m128i, __m128 );
__m256 _mm256_maskload_ps ( float const*, __m256i );
void _mm256_maskstore_ps ( float*, __m256i, __m256 );
typedef __m256 __lathe_avx_53 ( __m256 ); __lathe_avx_53 _mm256_movehdup_ps, _mm256_moveldup_ps, _mm256_rcp_ps, _mm256_rsqrt_ps, _mm256_sqrt_ps;
typedef __m256d __lathe_avx_54 ( __m256d ); __lathe_avx_54 _mm256_movedup_pd, _mm256_sqrt_pd;
typedef int __lathe_avx_55 ( __m128d, __m128d ); __lathe_avx_55 _mm_testz_pd, _mm_testc_pd, _mm_testnzc_pd;
typedef int __lathe_avx_56 ( __m128, __m128 ); __lathe_avx_56 _mm_testz_ps, _mm_testc_ps, _mm_testnzc_ps;
typedef int __lathe_avx_57 ( __m256d, __m256d ); __lathe_avx_57 _mm256_testz_pd, _mm256_testc_pd, _mm256_testnzc_pd;
typedef int __lathe_avx_58 ( __m256, __m256 ); __lathe_avx_58 _mm256_testz_ps, _mm256_testc_ps, _mm256_testnzc_ps;
typedef int __lathe_avx_59 ( __m256i, __m256i ); __lathe_avx_59 _mm256_testz_si256, _mm256_testc_si256, _mm256_testnzc_si256;
int _mm256_movemask_pd ( __m256d );
int _mm256_movemask_ps ( __m256 );
__m256d _mm256_setzero_pd ( void );
__m256 _mm256_setzero_ps ( void );
__m256i _mm256_setzero_si256 ( void );
typedef __m256d __lathe_avx_65 ( double, double, double, double ); __lathe_avx_65 _mm256_set_pd, _mm256_setr_pd;
typedef __m256 __lathe_avx_66 ( float, float, float, float, float, float, float, float ); __lathe_avx_66 _mm256_set_ps, _mm256_setr_ps;
typedef __m256i __lathe_avx_67 ( int, int, int, int, int, int, int, int ); __lathe_avx_67 _mm256_set_epi32, _mm256_setr_epi32;
typedef __m256i __lathe_avx_68 ( short, short, short, short, short, short, short, short, short, short, short, short, short, short, short, short ); __lathe_avx_68 _mm256_set_epi16, _mm256_setr_epi16;
typedef __m256i __lathe_avx_69 ( char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char, char ); __lathe_avx_69
	_mm256_set_epi8, _mm256_setr_epi8;
typedef __m256i __lathe_avx_70 ( long long, long long, long long, long long ); __lathe_avx_70 _mm256_set_epi64x, _mm256_setr_epi64x;
__m256d _mm256_set1_pd ( double );
__m256 _mm256_set1_ps ( float );
__m256i _mm256_set1_epi32 ( int );
__m256i _mm256_set1_epi16 ( short );
__m256i _mm256_set1_epi8 ( char );
__m256i _mm256_set1_epi64x ( long long );
__m256 _mm256_castpd_ps ( __m256d );
__m256i _mm256_castpd_si256 ( __m256d );
__m256d _mm256_castps_pd ( __m256 );
__m256d _mm256_castsi256_pd ( __m256i );
__m128d _mm256_castpd256_pd128 ( __m256d );
__m128 _mm256_castps256_ps128 ( __m256 );
__m128i _mm256_castsi256_si128 ( __m256i );
typedef __m256d __lathe_avx_84 ( __m128d ); __lathe_avx_84 _mm256_castpd128_pd256, _mm256_zextpd128_pd256;
typedef __m256 __lathe_avx_85 ( __m128 ); __lathe_avx_85 _mm256_castps128_ps256, _mm256_zextps128_ps256;
typedef __m256i __lathe_avx_86 ( __m128i ); __lathe_avx_86 _mm256_castsi128_si256, _mm256_zextsi128_si256;
typedef __m256i __lathe_avx2_0 ( __m256i, __m256i, int ); __lathe_avx2_0 _mm256_mpsadbw_epu8, _mm256_alignr_epi8, _mm256_blend_epi16, _mm256_blend_epi32, _mm256_permute2x128_si256;
typedef __m256i __lathe_avx2_1 ( __m256i ); __lathe_avx2_1 _mm256_abs_epi8, _mm256_abs_epi16, _mm256_abs_epi32;
typedef __m256i __lathe_avx2_2 ( __m256i, __m256i ); __lathe_avx2_2 _mm256_packs_epi32, _mm256_packs_epi16, _mm256_packus_epi32, _mm256_packus_epi16, _mm256_add_epi8, _mm256_add_epi16, _mm256_add_epi32,
	_mm256_add_epi64, _mm256_adds_epi8, _mm256_adds_epi16, _mm256_adds_epu8, _mm256_adds_epu16, _mm256_and_si256, _mm256_andnot_si256, _mm256_avg_epu8, _mm256_avg_epu16, _mm256_cmpeq_epi8, _mm256_cmpeq_epi16,
	_mm256_cmpeq_epi32, _mm256_cmpeq_epi64, _mm256_cmpgt_epi8, _mm256_cmpgt_epi16, _mm256_cmpgt_epi32, _mm256_cmpgt_epi64, _mm256_hadd_epi16, _mm256_hadd_epi32, _mm256_hadds_epi16, _mm256_hsub_epi16,
	_mm256_hsub_epi32, _mm256_hsubs_epi16, _mm256_maddubs_epi16, _mm256_madd_epi16, _mm256_max_epi8, _mm256_max_epi16, _mm256_max_epi32, _mm256_max_epu8, _mm256_max_epu16, _mm256_max_epu32, _mm256_min_epi8,
	_mm256_min_epi16, _mm256_min_epi32, _mm256_min_epu8, _mm256_min_epu16, _mm256_min_epu32, _mm256_mul_epi32, _mm256_mulhrs_epi16, _mm256_mulhi_epu16, _mm256_mulhi_epi16, _mm256_mullo_epi16, _mm256_mullo_epi32,
	_mm256_mul_epu32, _mm256_or_si256, _mm256_sad_epu8, _mm256_shuffle_epi8, _mm256_sign_epi8, _mm256_sign_epi16, _mm256_sign_epi32, _mm256_sub_epi8, _mm256_sub_epi16, _mm256_sub_epi32, _mm256_sub_epi64,
	_mm256_subs_epi8, _mm256_subs_epi16, _mm256_subs_epu8, _mm256_subs_epu16, _mm256_unpackhi_epi8, _mm256_unpackhi_epi16, _mm256_unpackhi_epi32, _mm256_unpackhi_epi64, _mm256_unpacklo_epi8,
	_mm256_unpacklo_epi16, _mm256_unpacklo_epi32, _mm256_unpacklo_epi64, _mm256_xor_si256, _mm256_permutevar8x32_epi32, _mm256_sllv_epi32, _mm256_sllv_epi64, _mm256_srav_epi32, _mm256_srlv_epi32,
	_mm256_srlv_epi64;
__m256i _mm256_blendv_epi8 ( __m256i, __m256i, __m256i );
int _mm256_movemask_epi8 ( __m256i );
typedef __m256i __lathe_avx2_5 ( __m128i ); __lathe_avx2_5 _mm256_cvtepi8_epi16, _mm256_cvtepi8_epi32, _mm256_cvtepi8_epi64, _mm256_cvtepi16_epi32, _mm256_cvtepi16_epi64, _mm256_cvtepi32_epi64,
	_mm256_cvtepu8_epi16, _mm256_cvtepu8_epi32, _mm256_cvtepu8_epi64, _mm256_cvtepu16_epi32, _mm256_cvtepu16_epi64, _mm256_cvtepu32_epi64, _mm256_broadcastsi128_si256, _mm256_broadcastb_epi8,
	_mm256_broadcastw_epi16, _mm256_broadcastd_epi32, _mm256_broadcastq_epi64;
typedef __m256i __lathe_avx2_6 ( __m256i, int ); __lathe_avx2_6 _mm256_shuffle_epi32, _mm256_shufflehi_epi16, _mm256_shufflelo_epi16, _mm256_slli_si256, _mm256_slli_epi16, _mm256_slli_epi32, _mm256_slli_epi64,
	_mm256_srai_epi16, _mm256_srai_epi32, _mm256_srli_si256, _mm256_srli_epi16, _mm256_srli_epi32, _mm256_srli_epi64, _mm256_permute4x64_epi64;
typedef __m256i __lathe_avx2_7 ( __m256i, __m128i ); __lathe_avx2_7 _mm256_sll_epi16, _mm256_sll_epi32, _mm256_sll_epi64, _mm256_sra_epi16, _mm256_sra_epi32, _mm256_srl_epi16, _mm256_srl_epi32,
	_mm256_srl_epi64;
__m256i _mm256_stream_load_si256 ( __m256i const* );
__m128 _mm_broadcastss_ps ( __m128 );
__m256 _mm256_broadcastss_ps ( __m128 );
__m256d _mm256_broadcastsd_pd ( __m128d );
__m128i _mm_blend_epi32 ( __m128i, __m128i, int );
typedef __m128i __lathe_avx2_13 ( __m128i ); __lathe_avx2_13 _mm_broadcastb_epi8, _mm_broadcastw_epi16, _mm_broadcastd_epi32, _mm_broadcastq_epi64;
__m256d _mm256_permute4x64_pd ( __m256d, int );
__m256 _mm256_permutevar8x32_ps ( __m256, __m256i );
__m128i _mm256_extracti128_si256 ( __m256i, int );
__m256i _mm256_inserti128_si256 ( __m256i, __m128i, int );
__m256i _mm256_maskload_epi32 ( int const*, __m256i );
__m256i _mm256_maskload_epi64 ( long long const*, __m256i );
__m128i _mm_maskload_epi32 ( int const*, __m128i );
__m128i _mm_maskload_epi64 ( long long const*, __m128i );
void _mm256_maskstore_epi32 ( int*, __m256i, __m256i );
void _mm256_maskstore_epi64 ( long long*, __m256i, __m256i );
void _mm_maskstore_epi32 ( int*, __m128i, __m128i );
void _mm_maskstore_epi64 ( long long*, __m128i, __m128i );
typedef __m128i __lathe_avx2_26 ( __m128i, __m128i ); __lathe_avx2_26 _mm_sllv_epi32, _mm_sllv_epi64, _mm_srav_epi32, _mm_srlv_epi32, _mm_srlv_epi64;
typedef __m128d __lathe_avx2_27 ( double const*, __m128i, int ); __lathe_avx2_27 _mm_i32gather_pd, _mm_i64gather_pd;
typedef __m128d __lathe_avx2_28 ( __m128d, double const*, __m128i, __m128d, int ); __lathe_avx2_28 _mm_mask_i32gather_pd, _mm_mask_i64gather_pd;
__m256d _mm256_i32gather_pd ( double const*, __m128i, int );
__m256d _mm256_mask_i32gather_pd ( __m256d, double const*, __m128i, __m256d, int );
__m256d _mm256_i64gather_pd ( double const*, __m256i, int );
__m256d _mm256_mask_i64gather_pd ( __m256d, double const*, __m256i, __m256d, int );
typedef __m128 __lathe_avx2_33 ( float const*, __m128i, int ); __lathe_avx2_33 _mm_i32gather_ps, _mm_i64gather_ps;
typedef __m128 __lathe_avx2_34 ( __m128, float const*, __m128i, __m128, int ); __lathe_avx2_34 _mm_mask_i32gather_ps, _mm_mask_i64gather_ps;
__m256 _mm256_i32gather_ps ( float const*, __m256i, int );
__m256 _mm256_mask_i32gather_ps ( __m256, float const*, __m256i, __m256, int );
__m128 _mm256_i64gather_ps ( float const*, __m256i, int );
__m128 _mm256_mask_i64gather_ps ( __m128, float const*, __m256i, __m128, int );
typedef __m128i __lathe_avx2_39 ( long long const*, __m128i, int ); __lathe_avx2_39 _mm_i32gather_epi64, _mm_i64gather_epi64;
typedef __m128i __lathe_avx2_40 ( __m128i, long long const*, __m128i, __m128i, int ); __lathe_avx2_40 _mm_mask_i32gather_epi64, _mm_mask_i64gather_epi64;
__m256i _mm256_i32gather_epi64 ( long long const*, __m128i, int );
__m256i _mm256_mask_i32gather_epi64 ( __m256i, long long const*, __m128i, __m256i, int );
__m256i _mm256_i64gather_epi64 ( long long const*, __m256i, int );
__m256i _mm256_mask_i64gather_epi64 ( __m256i, long long const*, __m256i, __m256i, int );
typedef __m128i __lathe_avx2_45 ( int const*, __m128i, int ); __lathe_avx2_45 _mm_i32gather_epi32, _mm_i64gather_epi32;
typedef __m128i __lathe_avx2_46 ( __m128i, int const*, __m128i, __m128i, int ); __lathe_avx2_46 _mm_mask_i32gather_epi32, _mm_mask_i64gather_epi32;
__m256i _mm256_i32gather_epi32 ( int const*, __m256i, int );
__m256i _mm256_mask_i32gather_epi32 ( __m256i, int const*, __m256i, __m256i, int );
__m128i _mm256_i64gather_epi32 ( int const*, __m256i, int );
__m128i _mm256_mask_i64gather_epi32 ( __m128i, int const*, __m256i, __m128i, int );
typedef __m128d __lathe_fma_0 ( __m128d, __m128d, __m128d ); __lathe_fma_0 _mm_fmadd_pd, _mm_fmadd_sd, _mm_fmsub_pd, _mm_fmsub_sd, _mm_fnmadd_pd, _mm_fnmadd_sd, _mm_fnmsub_pd, _mm_fnmsub_sd, _mm_fmaddsub_pd,
	_mm_fmsubadd_pd;
typedef __m256d __lathe_fma_1 ( __m256d, __m256d, __m256d ); __lathe_fma_1 _mm256_fmadd_pd, _mm256_fmsub_pd, _mm256_fnmadd_pd, _mm256_fnmsub_pd, _mm256_fmaddsub_pd, _mm256_fmsubadd_pd;
typedef __m128 __lathe_fma_2 ( __m128, __m128, __m128 ); __lathe_fma_2 _mm_fmadd_ps, _mm_fmadd_ss, _mm_fmsub_ps, _mm_fmsub_ss, _mm_fnmadd_ps, _mm_fnmadd_ss, _mm_fnmsub_ps, _mm_fnmsub_ss, _mm_fmaddsub_ps,
	_mm_fmsubadd_ps;
typedef __m256 __lathe_fma_3 ( __m256, __m256, __m256 ); __lathe_fma_3 _mm256_fmadd_ps, _mm256_fmsub_ps, _mm256_fnmadd_ps, _mm256_fnmsub_ps, _mm256_fmaddsub_ps, _mm256_fmsubadd_ps;
__m128 _mm_cvtph_ps ( __m128i );
__m256 _mm256_cvtph_ps ( __m128i );
__m128i _mm_cvtps_ph ( __m128, int );
__m128i _mm256_cvtps_ph ( __m256, int );
__m128i _mm_sha1msg1_epu32 ( __m128i, __m128i ), _mm_sha1msg2_epu32 ( __m128i, __m128i ), _mm_sha1nexte_epu32 ( __m128i, __m128i ), _mm_sha256msg1_epu32 ( __m128i, __m128i ), _mm_sha256msg2_epu32 ( __m128i, __m128i );
__m128i _mm_sha1rnds4_epu32 ( __m128i, __m128i, int ), _mm_sha256rnds2_epu32 ( __m128i, __m128i, __m128i );
#ifdef __cplusplus
}
#endif
#define _CMP_EQ_OQ 0
#define _CMP_LT_OS 1
#define _CMP_LE_OS 2
#define _CMP_UNORD_Q 3
#define _CMP_NEQ_UQ 4
#define _CMP_NLT_US 5
#define _CMP_NLE_US 6
#define _CMP_ORD_Q 7
#define _CMP_EQ_UQ 8
#define _CMP_NGE_US 9
#define _CMP_NGT_US 10
#define _CMP_FALSE_OQ 11
#define _CMP_NEQ_OQ 12
#define _CMP_GE_OS 13
#define _CMP_GT_OS 14
#define _CMP_TRUE_UQ 15
#define _CMP_EQ_OS 16
#define _CMP_LT_OQ 17
#define _CMP_LE_OQ 18
#define _CMP_UNORD_S 19
#define _CMP_NEQ_US 20
#define _CMP_NLT_UQ 21
#define _CMP_NLE_UQ 22
#define _CMP_ORD_S 23
#define _CMP_EQ_US 24
#define _CMP_NGE_UQ 25
#define _CMP_NGT_UQ 26
#define _CMP_FALSE_OS 27
#define _CMP_NEQ_OS 28
#define _CMP_GE_OQ 29
#define _CMP_GT_OQ 30
#define _CMP_TRUE_US 31
#define _mm256_floor_ps( __a ) _mm256_round_ps ( __a, 1 )
#define _mm256_ceil_ps( __a ) _mm256_round_ps ( __a, 2 )
#define _mm256_floor_pd( __a ) _mm256_round_pd ( __a, 1 )
#define _mm256_ceil_pd( __a ) _mm256_round_pd ( __a, 2 )
#define _mm256_bslli_epi128 _mm256_slli_si256
#define _mm256_bsrli_epi128 _mm256_srli_si256
#define _mm_broadcastsi128_si256 _mm256_broadcastsi128_si256
#define _mm_broadcastsd_pd _mm_movedup_pd
static __inline__ __m256 _mm256_set_m128 ( __m128 __b, __m128 __a ) { return _mm256_insertf128_ps ( _mm256_castps128_ps256 ( __a ), __b, 1 ); }
static __inline__ __m256 _mm256_setr_m128 ( __m128 __a, __m128 __b ) { return _mm256_set_m128 ( __b, __a ); }
static __inline__ __m256 _mm256_loadu2_m128 ( float const* __b, float const* __a ) { return _mm256_set_m128 ( _mm_loadu_ps ( __b ), _mm_loadu_ps ( __a ) ); }
static __inline__ void _mm256_storeu2_m128 ( float* __q, float* __p, __m256 __a ) { _mm_storeu_ps ( __p, _mm256_extractf128_ps ( __a, 0 ) ); _mm_storeu_ps ( __q, _mm256_extractf128_ps ( __a, 1 ) ); }
static __inline__ __m256 _mm256_undefined_ps ( void ) { return _mm256_setzero_ps ( ); }
static __inline__ __m256d _mm256_set_m128d ( __m128d __b, __m128d __a ) { return _mm256_insertf128_pd ( _mm256_castpd128_pd256 ( __a ), __b, 1 ); }
static __inline__ __m256d _mm256_setr_m128d ( __m128d __a, __m128d __b ) { return _mm256_set_m128d ( __b, __a ); }
static __inline__ __m256d _mm256_loadu2_m128d ( double const* __b, double const* __a ) { return _mm256_set_m128d ( _mm_loadu_pd ( __b ), _mm_loadu_pd ( __a ) ); }
static __inline__ void _mm256_storeu2_m128d ( double* __q, double* __p, __m256d __a ) { _mm_storeu_pd ( __p, _mm256_extractf128_pd ( __a, 0 ) ); _mm_storeu_pd ( __q, _mm256_extractf128_pd ( __a, 1 ) ); }
static __inline__ __m256d _mm256_undefined_pd ( void ) { return _mm256_setzero_pd ( ); }
static __inline__ __m256i _mm256_set_m128i ( __m128i __b, __m128i __a ) { return _mm256_insertf128_si256 ( _mm256_castsi128_si256 ( __a ), __b, 1 ); }
static __inline__ __m256i _mm256_setr_m128i ( __m128i __a, __m128i __b ) { return _mm256_set_m128i ( __b, __a ); }
static __inline__ __m256i _mm256_loadu2_m128i ( void const* __b, void const* __a ) { return _mm256_set_m128i ( _mm_loadu_si128 ( ( __m128i const* ) __b ), _mm_loadu_si128 ( ( __m128i const* ) __a ) ); }
static __inline__ void _mm256_storeu2_m128i ( void* __q, void* __p, __m256i __a ) { _mm_storeu_si128 ( ( __m128i* ) __p, _mm256_extractf128_si256 ( __a, 0 ) ); _mm_storeu_si128 ( ( __m128i* ) __q, _mm256_extractf128_si256 ( __a, 1 ) ); }
static __inline__ __m256i _mm256_undefined_si256 ( void ) { return _mm256_setzero_si256 ( ); }
static __inline__ float _cvtsh_ss ( unsigned short __a ) { return _mm_cvtss_f32 ( _mm_cvtph_ps ( _mm_cvtsi32_si128 ( __a ) ) ); }
#define _cvtss_sh( __a, __n ) ( ( unsigned short ) _mm_cvtsi128_si32 ( _mm_cvtps_ph ( _mm_set_ss ( __a ), __n ) ) )
static __inline__ double _mm256_cvtsd_f64 ( __m256d __a ) { return __a [ 0 ]; }
static __inline__ float _mm256_cvtss_f32 ( __m256 __a ) { return __a [ 0 ]; }
static __inline__ int _mm256_cvtsi256_si32 ( __m256i __a ) { return ( int ) __a [ 0 ]; }
)lathe";

constinit const char code::lane_headers_x86intrin [ ] = R"lathe(#pragma once
#include <immintrin.h>
static __inline__ __v4sf __builtin_ia32_andnps ( __v4sf __a, __v4sf __b ) { return ( __v4sf ) _mm_andnot_ps ( ( __m128 ) __a, ( __m128 ) __b ); }
static __inline__ __v2df __builtin_ia32_andnpd ( __v2df __a, __v2df __b ) { return ( __v2df ) _mm_andnot_pd ( ( __m128d ) __a, ( __m128d ) __b ); }
static __inline__ __v2di __builtin_ia32_pandn128 ( __v2di __a, __v2di __b ) { return ~__a & __b; }
static __inline__ __v4sf __builtin_ia32_blendvps ( __v4sf __a, __v4sf __b, __v4sf __c ) { return ( __v4sf ) _mm_blendv_ps ( ( __m128 ) __a, ( __m128 ) __b, ( __m128 ) __c ); }
static __inline__ __v2df __builtin_ia32_blendvpd ( __v2df __a, __v2df __b, __v2df __c ) { return ( __v2df ) _mm_blendv_pd ( ( __m128d ) __a, ( __m128d ) __b, ( __m128d ) __c ); }
static __inline__ __v16qi __builtin_ia32_pblendvb128 ( __v16qi __a, __v16qi __b, __v16qi __c ) { return ( __v16qi ) _mm_blendv_epi8 ( ( __m128i ) __a, ( __m128i ) __b, ( __m128i ) __c ); }
)lathe";