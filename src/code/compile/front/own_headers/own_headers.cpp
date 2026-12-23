#include "code/compile/front/own_headers/own_headers.h"

const code::own_header own_headers [ ] = {

	{ OWN_HEADERS_FOLDER "/stdarg.h", R"(#pragma once
#include_next <stdarg.h>
#undef va_start
#define va_start( __list, ... ) __builtin_c23_va_start ( __list __VA_OPT__ ( , ) __VA_ARGS__ )
#define __STDC_VERSION_STDARG_H__ 202311L
)", true },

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
)", true },

	{ OWN_HEADERS_FOLDER "/stddef.h", R"(#pragma once
#include_next <stddef.h>
#define unreachable( ) __builtin_unreachable ( )
#define __STDC_VERSION_STDDEF_H__ 202311L
typedef typeof ( nullptr ) nullptr_t;
typedef double max_align_t;
)", true },

	{ OWN_HEADERS_FOLDER "/float.h", R"(#pragma once
#include_next <float.h>
#define FLT_NORM_MAX FLT_MAX
#define DBL_NORM_MAX DBL_MAX
#define LDBL_NORM_MAX LDBL_MAX
#define __STDC_VERSION_FLOAT_H__ 202311L
)", true },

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
)", true },

	{ OWN_HEADERS_FOLDER "/stdckdint.h", R"(#pragma once
#define __STDC_VERSION_STDCKDINT_H__ 202311L
#define ckd_add( __result, __a, __b ) ( ( bool ) __builtin_add_overflow ( __a, __b, __result ) )
#define ckd_sub( __result, __a, __b ) ( ( bool ) __builtin_sub_overflow ( __a, __b, __result ) )
#define ckd_mul( __result, __a, __b ) ( ( bool ) __builtin_mul_overflow ( __a, __b, __result ) )
)" },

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
)" }

};

const char* code::own_headers_text ( const stock::text& path ) {

	for ( const own_header& one : own_headers )
		if ( path == one.path )
			return one.letters;

	return nullptr;

}

bool code::own_headers_find ( const expander& into, const stock::text& asked, bool before_system, stock::text& found ) {

	if ( into.c_year < 2023 || ( before_system && into.system != os::system_kind::WINDOWS ) )
		return false;

	stock::text path = stock::writer ( ).add ( OWN_HEADERS_FOLDER ).letter ( '/' ).add ( asked ).take ( );

	for ( const own_header& one : own_headers )
		if ( one.before_system == before_system && path == one.path )
			found = path;

	return !found.empty ( );

}