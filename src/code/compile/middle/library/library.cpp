#include "code/compile/middle/library/library.h"
#include "code/compile/middle/optimize/optimize.h"
#include "stock/math/scalar/scalar.h"

constinit const code::library_function code::library_functions [ LIBRARY_COUNT ] = {

	{ "strlen", library_kind::LENGTH, 1 },
	{ "wcslen", library_kind::LENGTH, LIBRARY_WIDE },
	{ "memcmp", library_kind::COMPARE, 1 },
	{ "wmemcmp", library_kind::COMPARE, LIBRARY_WIDE },
	{ "memchr", library_kind::FIND, 1 },
	{ "wmemchr", library_kind::FIND, LIBRARY_WIDE },
	{ "memcpy", library_kind::COPY, 1 },
	{ "memmove", library_kind::COPY, 1 },
	{ "memset", library_kind::FILL, 1 },
	{ "floorf", library_kind::FLOOR, 4 },
	{ "floor", library_kind::FLOOR, 8 },
	{ "ceilf", library_kind::CEIL, 4 },
	{ "ceil", library_kind::CEIL, 8 },
	{ "truncf", library_kind::TRUNC, 4 },
	{ "trunc", library_kind::TRUNC, 8 },
	{ "roundf", library_kind::ROUND, 4 },
	{ "round", library_kind::ROUND, 8 },
	{ "copysignf", library_kind::COPY_SIGN, 4 },
	{ "copysign", library_kind::COPY_SIGN, 8 }

};

bool code::library_call ( evaluate_state& s, int32_t symbol, const evaluate_value* given, evaluate_value& result ) {

	const stock::text& name = s.module->symbols [ symbol ].name;

	for ( const library_function& called : library_functions ) {

		if ( !stock::equal ( name.get ( ), called.name ) )
			continue;

		if ( called.kind < library_kind::FLOOR )
			return library_memory ( s, called.kind, called.width != LIBRARY_WIDE ? called.width : s.module->system == os::system_kind::WINDOWS ? 2 : 4, given, result );

		ir_type type = called.width == 4 ? ir_type::F32 : ir_type::F64;

		result.bits = optimize_bits ( type, library_real ( called.kind, optimize_real ( type, given [ 0 ].bits ), called.kind == library_kind::COPY_SIGN ? optimize_real ( type, given [ 1 ].bits ) : 0.0 ) );

		return true;

	}

	return evaluate_fail ( s, "calls a function of the C library that cannot run at compile time" );

}

int64_t code::library_narrow ( int64_t value, int32_t width ) {

	return width == 4 ? static_cast < int32_t > ( value ) : value & ( width == 1 ? 0xFF : 0xFFFF );

}

bool code::library_letter ( evaluate_state& s, const evaluate_value& from, int64_t index, int32_t width, int64_t& letter ) {

	evaluate_value at = from;
	evaluate_value found;
	ir_type type = width == 1 ? ir_type::I8 : width == 2 ? ir_type::I16 : ir_type::I32;

	at.bits += index * width;

	if ( !evaluate_step ( s ) || !evaluate_load ( s, at, type, found ) )
		return false;

	letter = library_narrow ( found.bits, width );

	return true;

}

bool code::library_memory ( evaluate_state& s, library_kind kind, int32_t width, const evaluate_value* given, evaluate_value& result ) {

	int64_t letter = 0;
	int64_t other = 0;
	int64_t count = kind == library_kind::LENGTH ? 0 : given [ 2 ].bits;

	switch ( kind ) {

		case library_kind::LENGTH:

			for ( ; library_letter ( s, given [ 0 ], count, width, letter ); count++ ) {

				if ( letter != 0 )
					continue;

				result.bits = count;

				return true;

			}

			return false;

		case library_kind::COMPARE:

			for ( int64_t i = 0; i < count && letter == other; i++ )
				if ( !library_letter ( s, given [ 0 ], i, width, letter ) || !library_letter ( s, given [ 1 ], i, width, other ) )
					return false;

			result.bits = letter < other ? -1 : letter > other ? 1 : 0;

			return true;

		case library_kind::FIND:

			other = library_narrow ( given [ 1 ].bits, width );

			for ( int64_t i = 0; i < count; i++ ) {

				if ( !library_letter ( s, given [ 0 ], i, width, letter ) )
					return false;

				if ( letter != other )
					continue;

				result = given [ 0 ];
				result.bits += i * width;

				return true;

			}

			return true;

		case library_kind::COPY:

			result = given [ 0 ];

			return count == 0 || evaluate_copy ( s, given [ 0 ], given [ 1 ], count, false );

		default: {

			evaluate_value at = given [ 0 ];

			for ( ; count > 0; count--, at.bits++ ) {

				if ( !evaluate_step ( s ) || !evaluate_store ( s, at, ir_type::I8, given [ 1 ] ) )
					return false;

			}

			result = given [ 0 ];

			return true;

		}

	}

}

double code::library_real ( library_kind kind, double value, double sign ) {

	switch ( kind ) {

		case library_kind::FLOOR: return stock::floor ( value );
		case library_kind::CEIL: return stock::ceil ( value );
		case library_kind::TRUNC: return stock::trunc ( value );
		case library_kind::ROUND: return stock::round ( value );
		default: return __builtin_bit_cast ( double, ( __builtin_bit_cast ( uint64_t, value ) & ~( 1ull << 63 ) ) | ( __builtin_bit_cast ( uint64_t, sign ) & 1ull << 63 ) );

	}

}