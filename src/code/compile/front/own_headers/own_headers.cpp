#include "code/compile/front/own_headers/own_headers.h"
#include "code/compile/front/lane_headers/lane_headers.h"

const code::own_header code::own_headers [ OWN_HEADERS_COUNT ] = {

	{ OWN_HEADERS_FOLDER "/stdarg.h", R"(#pragma once
#include_next <stdarg.h>
#undef va_start
#define va_start( __list, ... ) __builtin_c23_va_start ( __list __VA_OPT__ ( , ) __VA_ARGS__ )
#define __STDC_VERSION_STDARG_H__ 202311L
)", own_place::BEFORE_WINDOWS, 2023 },

	{ OWN_HEADERS_FOLDER "/limits.h", R"(#pragma once
#include_next <limits.h>
#define BOOL_WIDTH 1
#define CHAR_WIDTH 8
#define SCHAR_WIDTH 8
#define UCHAR_WIDTH 8
#define SHRT_WIDTH 16
#define USHRT_WIDTH 16
#define INT_WIDTH 32
#define UINT_WIDTH 32
#define LONG_WIDTH 32
#define ULONG_WIDTH 32
#define LLONG_WIDTH 64
#define ULLONG_WIDTH 64
#define BITINT_MAXWIDTH __BITINT_MAXWIDTH__
#define __STDC_VERSION_LIMITS_H__ 202311L
)", own_place::BEFORE_WINDOWS, 2023 },

	{ OWN_HEADERS_FOLDER "/stddef.h", R"(#pragma once
#include_next <stddef.h>
#define unreachable( ) __builtin_unreachable ( )
#define __STDC_VERSION_STDDEF_H__ 202311L
typedef typeof ( nullptr ) nullptr_t;
typedef double max_align_t;
)", own_place::BEFORE_WINDOWS, 2023 },

	{ OWN_HEADERS_FOLDER "/float.h", R"(#pragma once
#include_next <float.h>
#define FLT_NORM_MAX FLT_MAX
#define DBL_NORM_MAX DBL_MAX
#define LDBL_NORM_MAX LDBL_MAX
#define __STDC_VERSION_FLOAT_H__ 202311L
)", own_place::BEFORE_WINDOWS, 2023 },

	{ OWN_HEADERS_FOLDER "/stdint.h", R"(#pragma once
#include_next <stdint.h>
#define INT8_WIDTH 8
#define UINT8_WIDTH 8
#define INT16_WIDTH 16
#define UINT16_WIDTH 16
#define INT32_WIDTH 32
#define UINT32_WIDTH 32
#define INT64_WIDTH 64
#define UINT64_WIDTH 64
#define INT_LEAST8_WIDTH 8
#define UINT_LEAST8_WIDTH 8
#define INT_LEAST16_WIDTH 16
#define UINT_LEAST16_WIDTH 16
#define INT_LEAST32_WIDTH 32
#define UINT_LEAST32_WIDTH 32
#define INT_LEAST64_WIDTH 64
#define UINT_LEAST64_WIDTH 64
#define INT_FAST8_WIDTH 8
#define UINT_FAST8_WIDTH 8
#define INT_FAST16_WIDTH 32
#define UINT_FAST16_WIDTH 32
#define INT_FAST32_WIDTH 32
#define UINT_FAST32_WIDTH 32
#define INT_FAST64_WIDTH 64
#define UINT_FAST64_WIDTH 64
#define INTPTR_WIDTH 64
#define UINTPTR_WIDTH 64
#define INTMAX_WIDTH 64
#define UINTMAX_WIDTH 64
#define PTRDIFF_WIDTH 64
#define SIZE_WIDTH 64
#define SIG_ATOMIC_WIDTH 32
#define WCHAR_WIDTH 16
#define WINT_WIDTH 16
#define __STDC_VERSION_STDINT_H__ 202311L
)", own_place::BEFORE_WINDOWS, 2023 },

	{ OWN_HEADERS_FOLDER "/stdckdint.h", R"(#pragma once
#define __STDC_VERSION_STDCKDINT_H__ 202311L
#define ckd_add( __result, __a, __b ) ( ( bool ) __builtin_add_overflow ( __a, __b, __result ) )
#define ckd_sub( __result, __a, __b ) ( ( bool ) __builtin_sub_overflow ( __a, __b, __result ) )
#define ckd_mul( __result, __a, __b ) ( ( bool ) __builtin_mul_overflow ( __a, __b, __result ) )
)", own_place::BEHIND_SYSTEM, 2023 },

	{ OWN_HEADERS_FOLDER "/stdbit.h", "#pragma once\n#include <stdint.h>\n" R"(
#define __STDC_VERSION_STDBIT_H__ 202311L
#define __STDC_ENDIAN_LITTLE__ __ORDER_LITTLE_ENDIAN__
#define __STDC_ENDIAN_BIG__ __ORDER_BIG_ENDIAN__
#define __STDC_ENDIAN_NATIVE__ __BYTE_ORDER__
#define __lathe_bits( __end, __type ) \
	static inline unsigned stdc_count_ones_##__end ( __type __v ) { return __builtin_popcountll ( __v ); } \
	static inline unsigned stdc_count_zeros_##__end ( __type __v ) { return stdc_count_ones_##__end ( ( __type ) ~__v ); } \
	static inline unsigned stdc_bit_width_##__end ( __type __v ) { return __v ? 64 - __builtin_clzll ( __v ) : 0; } \
	static inline unsigned stdc_leading_zeros_##__end ( __type __v ) { return sizeof ( __type ) * 8 - stdc_bit_width_##__end ( __v ); } \
	static inline unsigned stdc_leading_ones_##__end ( __type __v ) { return stdc_leading_zeros_##__end ( ( __type ) ~__v ); } \
	static inline unsigned stdc_trailing_zeros_##__end ( __type __v ) { return __v ? __builtin_ctzll ( __v ) : sizeof ( __type ) * 8; } \
	static inline unsigned stdc_trailing_ones_##__end ( __type __v ) { return stdc_trailing_zeros_##__end ( ( __type ) ~__v ); } \
	static inline unsigned stdc_first_leading_one_##__end ( __type __v ) { return __v ? stdc_leading_zeros_##__end ( __v ) + 1 : 0; } \
	static inline unsigned stdc_first_leading_zero_##__end ( __type __v ) { return stdc_first_leading_one_##__end ( ( __type ) ~__v ); } \
	static inline unsigned stdc_first_trailing_one_##__end ( __type __v ) { return __v ? stdc_trailing_zeros_##__end ( __v ) + 1 : 0; } \
	static inline unsigned stdc_first_trailing_zero_##__end ( __type __v ) { return stdc_first_trailing_one_##__end ( ( __type ) ~__v ); } \
	static inline bool stdc_has_single_bit_##__end ( __type __v ) { return stdc_count_ones_##__end ( __v ) == 1; } \
	static inline __type stdc_bit_floor_##__end ( __type __v ) { return __v ? ( __type ) 1 << ( stdc_bit_width_##__end ( __v ) - 1 ) : 0; } \
	static inline __type stdc_bit_ceil_##__end ( __type __v ) { return __v > 1 ? ( __type ) 2 << ( stdc_bit_width_##__end ( ( __type ) ( __v - 1 ) ) - 1 ) : 1; }
__lathe_bits ( uc, unsigned char )
__lathe_bits ( us, unsigned short )
__lathe_bits ( ui, unsigned )
__lathe_bits ( ul, unsigned long )
__lathe_bits ( ull, unsigned long long )
#undef __lathe_bits
#define __lathe_bits_of( __name, __v ) _Generic ( ( __v ), unsigned char: __name##_uc, unsigned short: __name##_us, unsigned: __name##_ui, unsigned long: __name##_ul, unsigned long long: __name##_ull ) ( __v )
#define stdc_count_ones( __v ) __lathe_bits_of ( stdc_count_ones, __v )
#define stdc_count_zeros( __v ) __lathe_bits_of ( stdc_count_zeros, __v )
#define stdc_bit_width( __v ) __lathe_bits_of ( stdc_bit_width, __v )
#define stdc_leading_zeros( __v ) __lathe_bits_of ( stdc_leading_zeros, __v )
#define stdc_leading_ones( __v ) __lathe_bits_of ( stdc_leading_ones, __v )
#define stdc_trailing_zeros( __v ) __lathe_bits_of ( stdc_trailing_zeros, __v )
#define stdc_trailing_ones( __v ) __lathe_bits_of ( stdc_trailing_ones, __v )
#define stdc_first_leading_one( __v ) __lathe_bits_of ( stdc_first_leading_one, __v )
#define stdc_first_leading_zero( __v ) __lathe_bits_of ( stdc_first_leading_zero, __v )
#define stdc_first_trailing_one( __v ) __lathe_bits_of ( stdc_first_trailing_one, __v )
#define stdc_first_trailing_zero( __v ) __lathe_bits_of ( stdc_first_trailing_zero, __v )
#define stdc_has_single_bit( __v ) __lathe_bits_of ( stdc_has_single_bit, __v )
#define stdc_bit_floor( __v ) __lathe_bits_of ( stdc_bit_floor, __v )
#define stdc_bit_ceil( __v ) __lathe_bits_of ( stdc_bit_ceil, __v )
)", own_place::BEHIND_SYSTEM, 2023 },

	{ OWN_HEADERS_FOLDER "/complex.h", R"(#pragma once
#include_next <complex.h>
#ifndef CMPLX
#define CMPLX( __real, __other ) __builtin_complex ( ( double ) ( __real ), ( double ) ( __other ) )
#define CMPLXF( __real, __other ) __builtin_complex ( ( float ) ( __real ), ( float ) ( __other ) )
#endif
)", own_place::BEFORE_LINUX, 2011 },

	{ OWN_HEADERS_FOLDER "/tgmath.h", "#pragma once\n#include <math.h>\n#include <complex.h>\n" R"(
#if __SIZEOF_LONG_DOUBLE__ == 16
#define __lathe_kind( __x ) _Generic ( ( __x ), float: 0.0f, long double: 0.0L, float _Complex: ( float _Complex ) 0, double _Complex: ( double _Complex ) 0, long double _Complex: ( long double _Complex ) 0, default: 0.0 )
#define __lathe_real( __kind, __name ) _Generic ( ( __kind ), float: __name##f, long double: __name##l, default: __name )
#define __lathe_any( __kind, __name, __complex_name ) _Generic ( ( __kind ), float: __name##f, long double: __name##l, float _Complex: __complex_name##f, double _Complex: __complex_name, long double _Complex: __complex_name##l, default: __name )
#define __lathe_side( __x, __name ) _Generic ( ( __x ), float: __name##f, long double: __name##l, float _Complex: __name##f, long double _Complex: __name##l, default: __name ) ( __x )
#else
#define __lathe_kind( __x ) _Generic ( ( __x ), float: 0.0f, float _Complex: ( float _Complex ) 0, double _Complex: ( double _Complex ) 0, long double _Complex: ( double _Complex ) 0, default: 0.0 )
#define __lathe_real( __kind, __name ) _Generic ( ( __kind ), float: __name##f, default: __name )
#define __lathe_any( __kind, __name, __complex_name ) _Generic ( ( __kind ), float: __name##f, float _Complex: __complex_name##f, double _Complex: __complex_name, default: __name )
#define __lathe_side( __x, __name ) _Generic ( ( __x ), float: __name##f, float _Complex: __name##f, default: __name ) ( __x )
#endif
#undef ceil
#define ceil( __x ) __lathe_real ( __lathe_kind ( __x ), ceil ) ( __x )
#undef cbrt
#define cbrt( __x ) __lathe_real ( __lathe_kind ( __x ), cbrt ) ( __x )
#undef erf
#define erf( __x ) __lathe_real ( __lathe_kind ( __x ), erf ) ( __x )
#undef erfc
#define erfc( __x ) __lathe_real ( __lathe_kind ( __x ), erfc ) ( __x )
#undef exp2
#define exp2( __x ) __lathe_real ( __lathe_kind ( __x ), exp2 ) ( __x )
#undef expm1
#define expm1( __x ) __lathe_real ( __lathe_kind ( __x ), expm1 ) ( __x )
#undef floor
#define floor( __x ) __lathe_real ( __lathe_kind ( __x ), floor ) ( __x )
#undef lgamma
#define lgamma( __x ) __lathe_real ( __lathe_kind ( __x ), lgamma ) ( __x )
#undef log10
#define log10( __x ) __lathe_real ( __lathe_kind ( __x ), log10 ) ( __x )
#undef log1p
#define log1p( __x ) __lathe_real ( __lathe_kind ( __x ), log1p ) ( __x )
#undef log2
#define log2( __x ) __lathe_real ( __lathe_kind ( __x ), log2 ) ( __x )
#undef logb
#define logb( __x ) __lathe_real ( __lathe_kind ( __x ), logb ) ( __x )
#undef nearbyint
#define nearbyint( __x ) __lathe_real ( __lathe_kind ( __x ), nearbyint ) ( __x )
#undef rint
#define rint( __x ) __lathe_real ( __lathe_kind ( __x ), rint ) ( __x )
#undef round
#define round( __x ) __lathe_real ( __lathe_kind ( __x ), round ) ( __x )
#undef tgamma
#define tgamma( __x ) __lathe_real ( __lathe_kind ( __x ), tgamma ) ( __x )
#undef trunc
#define trunc( __x ) __lathe_real ( __lathe_kind ( __x ), trunc ) ( __x )
#undef ilogb
#define ilogb( __x ) __lathe_real ( __lathe_kind ( __x ), ilogb ) ( __x )
#undef llrint
#define llrint( __x ) __lathe_real ( __lathe_kind ( __x ), llrint ) ( __x )
#undef llround
#define llround( __x ) __lathe_real ( __lathe_kind ( __x ), llround ) ( __x )
#undef lrint
#define lrint( __x ) __lathe_real ( __lathe_kind ( __x ), lrint ) ( __x )
#undef lround
#define lround( __x ) __lathe_real ( __lathe_kind ( __x ), lround ) ( __x )
#undef acos
#define acos( __x ) __lathe_any ( __lathe_kind ( __x ), acos, cacos ) ( __x )
#undef asin
#define asin( __x ) __lathe_any ( __lathe_kind ( __x ), asin, casin ) ( __x )
#undef atan
#define atan( __x ) __lathe_any ( __lathe_kind ( __x ), atan, catan ) ( __x )
#undef acosh
#define acosh( __x ) __lathe_any ( __lathe_kind ( __x ), acosh, cacosh ) ( __x )
#undef asinh
#define asinh( __x ) __lathe_any ( __lathe_kind ( __x ), asinh, casinh ) ( __x )
#undef atanh
#define atanh( __x ) __lathe_any ( __lathe_kind ( __x ), atanh, catanh ) ( __x )
#undef cos
#define cos( __x ) __lathe_any ( __lathe_kind ( __x ), cos, ccos ) ( __x )
#undef sin
#define sin( __x ) __lathe_any ( __lathe_kind ( __x ), sin, csin ) ( __x )
#undef tan
#define tan( __x ) __lathe_any ( __lathe_kind ( __x ), tan, ctan ) ( __x )
#undef cosh
#define cosh( __x ) __lathe_any ( __lathe_kind ( __x ), cosh, ccosh ) ( __x )
#undef sinh
#define sinh( __x ) __lathe_any ( __lathe_kind ( __x ), sinh, csinh ) ( __x )
#undef tanh
#define tanh( __x ) __lathe_any ( __lathe_kind ( __x ), tanh, ctanh ) ( __x )
#undef exp
#define exp( __x ) __lathe_any ( __lathe_kind ( __x ), exp, cexp ) ( __x )
#undef log
#define log( __x ) __lathe_any ( __lathe_kind ( __x ), log, clog ) ( __x )
#undef sqrt
#define sqrt( __x ) __lathe_any ( __lathe_kind ( __x ), sqrt, csqrt ) ( __x )
#undef fabs
#define fabs( __x ) __lathe_any ( __lathe_kind ( __x ), fabs, cabs ) ( __x )
#undef pow
#define pow( __x, __y ) __lathe_any ( __lathe_kind ( __x ) + __lathe_kind ( __y ), pow, cpow ) ( __x, __y )
#undef atan2
#define atan2( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), atan2 ) ( __x, __y )
#undef copysign
#define copysign( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), copysign ) ( __x, __y )
#undef fdim
#define fdim( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), fdim ) ( __x, __y )
#undef fmax
#define fmax( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), fmax ) ( __x, __y )
#undef fmin
#define fmin( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), fmin ) ( __x, __y )
#undef fmod
#define fmod( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), fmod ) ( __x, __y )
#undef hypot
#define hypot( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), hypot ) ( __x, __y )
#undef nextafter
#define nextafter( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), nextafter ) ( __x, __y )
#undef remainder
#define remainder( __x, __y ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), remainder ) ( __x, __y )
#undef frexp
#define frexp( __x, __y ) __lathe_real ( __lathe_kind ( __x ), frexp ) ( __x, __y )
#undef ldexp
#define ldexp( __x, __y ) __lathe_real ( __lathe_kind ( __x ), ldexp ) ( __x, __y )
#undef scalbn
#define scalbn( __x, __y ) __lathe_real ( __lathe_kind ( __x ), scalbn ) ( __x, __y )
#undef scalbln
#define scalbln( __x, __y ) __lathe_real ( __lathe_kind ( __x ), scalbln ) ( __x, __y )
#undef remquo
#define remquo( __x, __y, __at ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ), remquo ) ( __x, __y, __at )
#undef fma
#define fma( __x, __y, __z ) __lathe_real ( __lathe_kind ( __x ) + __lathe_kind ( __y ) + __lathe_kind ( __z ), fma ) ( __x, __y, __z )
#undef carg
#define carg( __x ) __lathe_side ( __x, carg )
#undef cimag
#define cimag( __x ) __lathe_side ( __x, cimag )
#undef conj
#define conj( __x ) __lathe_side ( __x, conj )
#undef cproj
#define cproj( __x ) __lathe_side ( __x, cproj )
#undef creal
#define creal( __x ) __lathe_side ( __x, creal )
)", own_place::BEFORE_LINUX, 1999 },

	{ OWN_HEADERS_FOLDER "/arm_neon.h", "#pragma once\n#include <stdint.h>\n" R"(
typedef enum { __lathe_neon_on } __lathe_neon;
typedef float float32_t;
typedef double float64_t;
typedef uint8_t poly8_t;
typedef uint16_t poly16_t;
typedef uint64_t poly64_t;
typedef __uint128_t poly128_t;
#define __lathe_neon_types( __element, __name, __half, __whole ) \
	typedef __element __name##x##__half##_t __attribute__ ( ( __vector_size__ ( 8 ) ) ); \
	typedef __element __name##x##__whole##_t __attribute__ ( ( __vector_size__ ( 16 ) ) ); \
	typedef struct __name##x##__half##x2_t { __name##x##__half##_t val [ 2 ]; } __name##x##__half##x2_t; \
	typedef struct __name##x##__half##x3_t { __name##x##__half##_t val [ 3 ]; } __name##x##__half##x3_t; \
	typedef struct __name##x##__half##x4_t { __name##x##__half##_t val [ 4 ]; } __name##x##__half##x4_t; \
	typedef struct __name##x##__whole##x2_t { __name##x##__whole##_t val [ 2 ]; } __name##x##__whole##x2_t; \
	typedef struct __name##x##__whole##x3_t { __name##x##__whole##_t val [ 3 ]; } __name##x##__whole##x3_t; \
	typedef struct __name##x##__whole##x4_t { __name##x##__whole##_t val [ 4 ]; } __name##x##__whole##x4_t;
__lathe_neon_types ( int8_t, int8, 8, 16 )
__lathe_neon_types ( uint8_t, uint8, 8, 16 )
__lathe_neon_types ( int16_t, int16, 4, 8 )
__lathe_neon_types ( uint16_t, uint16, 4, 8 )
__lathe_neon_types ( int32_t, int32, 2, 4 )
__lathe_neon_types ( uint32_t, uint32, 2, 4 )
__lathe_neon_types ( int64_t, int64, 1, 2 )
__lathe_neon_types ( uint64_t, uint64, 1, 2 )
__lathe_neon_types ( float, float32, 2, 4 )
__lathe_neon_types ( double, float64, 1, 2 )
__lathe_neon_types ( uint8_t, poly8, 8, 16 )
__lathe_neon_types ( uint16_t, poly16, 4, 8 )
__lathe_neon_types ( uint64_t, poly64, 1, 2 )
#undef __lathe_neon_types
)", own_place::BEFORE_ARM, 0 },

	{ OWN_HEADERS_FOLDER "/arm_acle.h", "#pragma once\n#include <stdint.h>\n" R"(
static __inline__ uint32_t __crc32b ( uint32_t __a, uint8_t __b ) { uint32_t __r; __asm__ ( "crc32b %w0, %w1, %w2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ uint32_t __crc32cb ( uint32_t __a, uint8_t __b ) { uint32_t __r; __asm__ ( "crc32cb %w0, %w1, %w2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ uint32_t __crc32h ( uint32_t __a, uint16_t __b ) { uint32_t __r; __asm__ ( "crc32h %w0, %w1, %w2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ uint32_t __crc32ch ( uint32_t __a, uint16_t __b ) { uint32_t __r; __asm__ ( "crc32ch %w0, %w1, %w2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ uint32_t __crc32w ( uint32_t __a, uint32_t __b ) { uint32_t __r; __asm__ ( "crc32w %w0, %w1, %w2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ uint32_t __crc32cw ( uint32_t __a, uint32_t __b ) { uint32_t __r; __asm__ ( "crc32cw %w0, %w1, %w2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ uint32_t __crc32d ( uint32_t __a, uint64_t __b ) { uint32_t __r; __asm__ ( "crc32x %w0, %w1, %x2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
static __inline__ uint32_t __crc32cd ( uint32_t __a, uint64_t __b ) { uint32_t __r; __asm__ ( "crc32cx %w0, %w1, %x2" : "=r" ( __r ) : "r" ( __a ), "r" ( __b ) ); return __r; }
#define __dmb( __n ) __asm__ volatile ( "dmb %0" : : "n" ( __n ) : "memory" )
#define __dsb( __n ) __asm__ volatile ( "dsb %0" : : "n" ( __n ) : "memory" )
#define __isb( __n ) __asm__ volatile ( "isb %0" : : "n" ( __n ) : "memory" )
static __inline__ void __nop ( void ) { __asm__ volatile ( "nop" ); }
static __inline__ void __yield ( void ) { __asm__ volatile ( "yield" ); }
static __inline__ void __wfe ( void ) { __asm__ volatile ( "wfe" ); }
static __inline__ void __wfi ( void ) { __asm__ volatile ( "wfi" ); }
static __inline__ void __sev ( void ) { __asm__ volatile ( "sev" ); }
static __inline__ void __sevl ( void ) { __asm__ volatile ( "sevl" ); }
static __inline__ uint32_t __rev ( uint32_t __a ) { return __builtin_bswap32 ( __a ); }
static __inline__ unsigned long __revl ( unsigned long __a ) { return __builtin_bswap64 ( __a ); }
static __inline__ uint64_t __revll ( uint64_t __a ) { return __builtin_bswap64 ( __a ); }
static __inline__ uint32_t __rev16 ( uint32_t __a ) { return ( __a & 0xFF00FFu ) << 8 | ( __a >> 8 & 0xFF00FFu ); }
static __inline__ int16_t __revsh ( int16_t __a ) { return ( int16_t ) __builtin_bswap16 ( ( uint16_t ) __a ); }
static __inline__ uint32_t __ror ( uint32_t __a, uint32_t __n ) { return __a >> ( __n & 31 ) | __a << ( -__n & 31 ); }
static __inline__ uint64_t __rorll ( uint64_t __a, uint32_t __n ) { return __a >> ( __n & 63 ) | __a << ( -__n & 63 ); }
static __inline__ uint32_t __rbit ( uint32_t __a ) { uint32_t __r; __asm__ ( "rbit %w0, %w1" : "=r" ( __r ) : "r" ( __a ) ); return __r; }
static __inline__ uint64_t __rbitll ( uint64_t __a ) { uint64_t __r; __asm__ ( "rbit %x0, %x1" : "=r" ( __r ) : "r" ( __a ) ); return __r; }
static __inline__ unsigned int __clz ( uint32_t __a ) { return __a ? __builtin_clz ( __a ) : 32; }
static __inline__ unsigned int __clzll ( uint64_t __a ) { return __a ? __builtin_clzll ( __a ) : 64; }
)", own_place::BEFORE_ARM, 0 },

	{ OWN_HEADERS_FOLDER "/bits/math-vector.h", "#pragma once\n#include <bits/libm-simd-decl-stubs.h>\n", own_place::BEFORE_ARM, 0 },
	{ OWN_HEADERS_FOLDER "/mmintrin.h", lane_headers_mmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/xmmintrin.h", lane_headers_xmmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/emmintrin.h", lane_headers_emmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/pmmintrin.h", lane_headers_pmmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/tmmintrin.h", lane_headers_tmmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/popcntintrin.h", lane_headers_popcntintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/smmintrin.h", lane_headers_smmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/nmmintrin.h", lane_headers_nmmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/wmmintrin.h", lane_headers_wmmintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/ia32intrin.h", lane_headers_ia32intrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/x86gprintrin.h", lane_headers_x86gprintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/immintrin.h", lane_headers_immintrin, own_place::BEFORE_X64_LINUX, 0 },
	{ OWN_HEADERS_FOLDER "/x86intrin.h", lane_headers_x86intrin, own_place::BEFORE_X64_LINUX, 0 }

};

const char* code::own_headers_text ( const stock::text& path ) {

	for ( const own_header& one : own_headers )
		if ( path == one.path )
			return one.letters;

	return nullptr;

}

bool code::own_headers_find ( const expander& into, const stock::text& asked, bool behind, stock::text& found ) {

	stock::text path = stock::writer ( ).add ( OWN_HEADERS_FOLDER ).letter ( '/' ).add ( asked ).take ( );
	bool arm = into.processor == os::processor_kind::ARM64;
	own_place place = behind ? own_place::BEHIND_SYSTEM : into.system == os::system_kind::LINUX ? own_place::BEFORE_LINUX : own_place::BEFORE_WINDOWS;

	for ( const own_header& one : own_headers )
		if ( ( one.place == place || ( one.place == own_place::BEFORE_ARM && !behind && arm ) || ( one.place == own_place::BEFORE_X64_LINUX && place == own_place::BEFORE_LINUX && !arm ) ) && into.c_year >= one.year && path == one.path )
			found = path;

	return !found.empty ( );

}