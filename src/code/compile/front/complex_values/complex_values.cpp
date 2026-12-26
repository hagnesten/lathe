#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expand/expand.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/front/types/types.h"

const char code::complex_text [ ] = R"(
namespace __lathe_complex {

	inline double __like ( double __size, double __sign ) { return __builtin_signbit ( __sign ) ? -__size : __size; }

	template < typename __number > inline __number __unit ( __number __a ) { return static_cast < __number > ( __like ( __builtin_isinf ( __a ) ? 1.0 : 0.0, __a ) ); }

	template < typename __number > inline __number __known ( __number __a ) { return __builtin_isnan ( __a ) ? static_cast < __number > ( __like ( 0.0, __a ) ) : __a; }

	template < typename __number > inline void __times ( __number __a, __number __b, __number __c, __number __d, __number* __answer ) {
		bool __endless = false;
		if ( __builtin_isinf ( __a * __c ) || __builtin_isinf ( __b * __d ) || __builtin_isinf ( __a * __d ) || __builtin_isinf ( __b * __c ) ) __endless = true;
		if ( __builtin_isinf ( __a ) || __builtin_isinf ( __b ) ) { __a = __unit ( __a ); __b = __unit ( __b ); __c = __known ( __c ); __d = __known ( __d ); __endless = true; }
		if ( __builtin_isinf ( __c ) || __builtin_isinf ( __d ) ) { __c = __unit ( __c ); __d = __unit ( __d ); __a = __known ( __a ); __b = __known ( __b ); __endless = true; }
		if ( !__endless ) return;
		__a = __known ( __a ); __b = __known ( __b ); __c = __known ( __c ); __d = __known ( __d );
		__number __most = static_cast < __number > ( __builtin_inf ( ) );
		__answer [ 0 ] = __most * ( __a * __c - __b * __d );
		__answer [ 1 ] = __most * ( __a * __d + __b * __c );
	}

	inline void __times_float ( float __a, float __b, float __c, float __d, float* __answer ) { __times ( __a, __b, __c, __d, __answer ); }

	inline void __times_double ( double __a, double __b, double __c, double __d, double* __answer ) { __times ( __a, __b, __c, __d, __answer ); }

	inline double __fitting ( double __a, double __b, double __most ) {
		double __c = __builtin_fabs ( __a );
		double __d = __builtin_fabs ( __b );
		if ( __most >= 0x1p1022 ) return 0.5;
		if ( __most < 0x1p-52 ) return 0x1p52;
		return __most < 0x1p970 && ( ( __c < 0x1p-1022 && __d < 0x1p970 ) || ( __d < 0x1p-1022 && __c < 0x1p970 ) ) ? 0x1p52 : 1.0;
	}

	inline double __quotient ( double __a, double __b, double __c, double __d, double __ratio, double __size ) {
		return ( __builtin_fabs ( __ratio ) > 0x1p-1022 ? __b * __ratio + __a : __d * ( __b / __c ) + __a ) / __size;
	}

	inline void __settle ( double __a, double __b, double __c, double __d, double __size, double* __answer ) {
		if ( !__builtin_isnan ( __answer [ 0 ] ) || !__builtin_isnan ( __answer [ 1 ] ) ) return;
		double __most = __builtin_inf ( );
		if ( __size == 0.0 && ( !__builtin_isnan ( __a ) || !__builtin_isnan ( __b ) ) ) {
			__answer [ 0 ] = __like ( __most, __c ) * __a;
			__answer [ 1 ] = __like ( __most, __c ) * __b;
		} else if ( ( __builtin_isinf ( __a ) || __builtin_isinf ( __b ) ) && __builtin_isfinite ( __c ) && __builtin_isfinite ( __d ) ) {
			__answer [ 0 ] = __most * ( __unit ( __a ) * __c + __unit ( __b ) * __d );
			__answer [ 1 ] = __most * ( __unit ( __b ) * __c - __unit ( __a ) * __d );
		} else if ( ( __builtin_isinf ( __c ) || __builtin_isinf ( __d ) ) && __builtin_isfinite ( __a ) && __builtin_isfinite ( __b ) ) {
			__answer [ 0 ] = 0.0 * ( __a * __unit ( __c ) + __b * __unit ( __d ) );
			__answer [ 1 ] = 0.0 * ( __b * __unit ( __c ) - __a * __unit ( __d ) );
		}
	}

	inline void __over_double ( double __a, double __b, double __c, double __d, double* __answer ) {
		double __first = __a;
		double __second = __b;
		double __third = __c;
		double __fourth = __d;
		bool __turns = __builtin_fabs ( __c ) < __builtin_fabs ( __d );
		double __scale = __fitting ( __a, __b, __builtin_fabs ( __turns ? __d : __c ) );
		__a *= __scale; __b *= __scale;
		double __more = ( __turns ? __d : __c ) * __scale;
		double __less = ( __turns ? __c : __d ) * __scale;
		double __ratio = __less / __more;
		double __size = __less * __ratio + __more;
		__answer [ 0 ] = __turns ? __quotient ( __b, __a, __more, __less, __ratio, __size ) : __quotient ( __a, __b, __more, __less, __ratio, __size );
		__answer [ 1 ] = __turns ? __quotient ( -__a, __b, __more, __less, __ratio, __size ) : __quotient ( __b, -__a, __more, __less, __ratio, __size );
		__settle ( __first, __second, __third, __fourth, __more, __answer );
	}

	inline void __over_float ( float __a, float __b, float __c, float __d, float* __answer ) {
		double __first = __a;
		double __second = __b;
		double __third = __c;
		double __fourth = __d;
		double __size = __third * __third + __fourth * __fourth;
		double __wide [ 2 ] = { ( __first * __third + __second * __fourth ) / __size, ( __second * __third - __first * __fourth ) / __size };
		__settle ( __first, __second, __third, __fourth, __size, __wide );
		__answer [ 0 ] = static_cast < float > ( __wide [ 0 ] );
		__answer [ 1 ] = static_cast < float > ( __wide [ 1 ] );
	}

#if __SIZEOF_LONG_DOUBLE__ == 16

	template < typename __number > inline __number __long_size ( __number __a ) { return __builtin_signbit ( __a ) ? -__a : __a; }

	template < typename __number > inline __number __long_quotient ( __number __a, __number __b, __number __c, __number __d, __number __ratio, __number __size ) {
		return ( __long_size ( __ratio ) > 0x1p-16382L ? __b * __ratio + __a : __d * ( __b / __c ) + __a ) / __size;
	}

	template < typename __number > inline void __long_over ( __number __a, __number __b, __number __c, __number __d, __number* __answer ) {
		__number __first = __a;
		__number __second = __b;
		bool __turns = __long_size ( __c ) < __long_size ( __d );
		__number __most = __long_size ( __turns ? __d : __c );
		__number __e = __long_size ( __a );
		__number __f = __long_size ( __b );
		__number __scale = 1.0L;
		if ( __most >= 0x1p16382L ) __scale = 0.5L;
		else if ( __most < 0x1p-112L || ( __most < 0x1p16270L && ( ( __e < 0x1p-16382L && __f < 0x1p16270L ) || ( __f < 0x1p-16382L && __e < 0x1p16270L ) ) ) ) __scale = 0x1p112L;
		__a *= __scale; __b *= __scale;
		__number __more = ( __turns ? __d : __c ) * __scale;
		__number __less = ( __turns ? __c : __d ) * __scale;
		__number __ratio = __less / __more;
		__number __size = __less * __ratio + __more;
		__answer [ 0 ] = __turns ? __long_quotient ( __b, __a, __more, __less, __ratio, __size ) : __long_quotient ( __a, __b, __more, __less, __ratio, __size );
		__answer [ 1 ] = __turns ? __long_quotient ( -__a, __b, __more, __less, __ratio, __size ) : __long_quotient ( __b, -__a, __more, __less, __ratio, __size );
		if ( !__builtin_isnan ( __answer [ 0 ] ) || !__builtin_isnan ( __answer [ 1 ] ) ) return;
		__number __endless = __builtin_infl ( );
		if ( __more == 0.0L && ( !__builtin_isnan ( __first ) || !__builtin_isnan ( __second ) ) ) {
			__endless = __builtin_signbit ( __c ) ? -__endless : __endless;
			__answer [ 0 ] = __endless * __first;
			__answer [ 1 ] = __endless * __second;
		} else if ( ( __builtin_isinf ( __first ) || __builtin_isinf ( __second ) ) && __builtin_isfinite ( __c ) && __builtin_isfinite ( __d ) ) {
			__answer [ 0 ] = __endless * ( __unit ( __first ) * __c + __unit ( __second ) * __d );
			__answer [ 1 ] = __endless * ( __unit ( __second ) * __c - __unit ( __first ) * __d );
		} else if ( ( __builtin_isinf ( __c ) || __builtin_isinf ( __d ) ) && __builtin_isfinite ( __first ) && __builtin_isfinite ( __second ) ) {
			__answer [ 0 ] = 0.0L * ( __first * __unit ( __c ) + __second * __unit ( __d ) );
			__answer [ 1 ] = 0.0L * ( __second * __unit ( __c ) - __first * __unit ( __d ) );
		}
	}

	inline void __times_long ( const long double* __given, long double* __answer ) { __times ( __given [ 0 ], __given [ 1 ], __given [ 2 ], __given [ 3 ], __answer ); }

	inline void __over_long ( const long double* __given, long double* __answer ) { __long_over ( __given [ 0 ], __given [ 1 ], __given [ 2 ], __given [ 3 ], __answer ); }

#ifdef __SIZEOF_FLOAT128__

	inline void __times_quad ( const __float128* __given, __float128* __answer ) { __times ( __given [ 0 ], __given [ 1 ], __given [ 2 ], __given [ 3 ], __answer ); }

	inline void __over_quad ( const __float128* __given, __float128* __answer ) { __long_over ( __given [ 0 ], __given [ 1 ], __given [ 2 ], __given [ 3 ], __answer ); }

#endif
#endif

}
)";

int32_t code::complex_part ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	return one.kind == type_kind::RECORD ? t.records [ one.entity ].complex_part : 0;

}

bool code::complex_counts ( const translation& t, int32_t type ) {

	return complex_part ( t, type ) != 0 || convert_counts ( t, type );

}

int32_t code::complex_type ( translation& t, int32_t given, int32_t place ) {

	int32_t part = types_unqualified ( t.types, given );

	if ( !types_is_arithmetic ( t.types, part ) || types_kind ( t.types, part ) == type_kind::BOOL ) {

		read_problem ( t, place, "_Complex needs a floating or an integer type" );

		return 0;

	}

	stock::writer spelled;

	spelled.add ( "_Complex " );
	scopes_write_type ( t, part, spelled );

	int32_t name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	int32_t known = scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, name );

	if ( known >= 0 )
		return t.symbols [ known ].type;

	int32_t index = t.records.count ( );
	int32_t members = scopes_add ( t, scope_kind::RECORD, ENTITIES_GLOBAL_SCOPE, name, index );
	int32_t type = types_record ( t.types, index );
	int32_t size = types_builtin_size ( t.types, part );
	record& made = t.records.emplace ( );

	made.name = name;
	made.scope = ENTITIES_GLOBAL_SCOPE;
	made.members = members;
	made.type = type;
	made.complete = true;
	made.data_size = size * 2;
	made.size = size * 2;
	made.nv_size = size * 2;
	made.align = size;
	made.nv_align = size;
	made.complex_part = part;

	for ( int32_t i = 0; i < 2; i++ ) {

		field& one = t.fields.emplace ( );

		one.name = names_intern ( t.names, i == 0 ? "__real__" : "__imag__" );
		one.type = part;
		one.offset = i * size;
		one.record = index;
		made.fields.push ( t.fields.count ( ) - 1 );

	}

	int32_t declared = scopes_declare ( t, ENTITIES_GLOBAL_SCOPE, name, symbol_kind::TYPE );

	t.symbols [ declared ].type = type;

	return type;

}

bool code::complex_literal ( const piece& literal, stock::text& plain ) {

	int32_t at = literal.size - 1;

	while ( at > 0 && complex_suffix ( literal.letters [ at ] ) )
		at--;

	char letter = stock::lower ( literal.letters [ at ] );

	if ( at == 0 || ( letter != 'i' && letter != 'j' ) )
		return false;

	int32_t before = at - 1;

	while ( before > 0 && complex_suffix ( literal.letters [ before ] ) )
		before--;

	if ( literal.letters [ before ] != '.' && digit_value ( literal.letters [ before ] ) < 0 )
		return false;

	plain = stock::writer ( ).add ( literal.letters, at ).add ( literal.letters + at + 1, literal.size - at - 1 ).take ( );

	return true;

}

bool code::complex_suffix ( char letter ) {

	char low = stock::lower ( letter );

	return low == 'f' || low == 'l' || low == 'u';

}

void code::complex_opening ( translation& t ) {

	bool wanted = false;
	stock::text plain;

	for ( const piece& one : t.source.out )
		wanted = wanted || ( one.kind == token_kind::NAME && one.name == KEYWORD_COMPLEX ) || ( one.kind == token_kind::NUMBER && complex_literal ( one, plain ) );

	if ( !wanted )
		return;

	stock::list < piece > written = static_cast < stock::list < piece >&& > ( t.source.out );
	int32_t packs = t.source.packing.changes.count ( );
	int32_t hides = t.source.hiding.changes.count ( );

	t.source.out = stock::list < piece > ( );
	expand_run_text ( t.source, EXPAND_OPENING, complex_text, stock::length ( complex_text ), true );
	t.source.out.remove ( t.source.out.count ( ) - 1 );

	int32_t added = t.source.out.count ( );
	stock::list < int32_t > plain_names;

	plain_names.fill ( KEYWORD_COUNT, -1 );

	for ( piece& one : t.source.out )
		if ( one.kind == token_kind::NAME )
			translate_name ( t, one, plain_names );

	for ( const piece& one : written )
		t.source.out.push ( one );

	for ( int32_t i = 0; i < packs; i++ )
		t.source.packing.changes [ i ].at += added;

	for ( int32_t i = 0; i < hides; i++ )
		t.source.hiding.changes [ i ].at += added;

}

code::operand code::complex_made ( translation& t, int32_t part, const operand& real, const operand& imaginary, int32_t place ) {

	int32_t size = types_builtin_size ( t.types, part );
	operand made;

	made.kind = operand_kind::ADDRESS;
	made.type = complex_type ( t, part, place );
	made.value = lower_slot ( t, size * 2, size );
	made.fresh = true;
	made.place = place;

	int32_t first = convert_materialize ( t, real );
	int32_t second = convert_materialize ( t, imaginary );

	lower_store ( t, made.value, first );
	lower_store ( t, lower_offset ( t, made.value, size ), second );

	return made;

}

code::operand code::complex_side ( translation& t, const operand& value, bool imaginary, int32_t place ) {

	if ( complex_part ( t, value.type ) == 0 )
		return imaginary ? convert_arithmetic ( t, convert_constant ( types_builtin ( type_kind::INT ), 0 ), value.type ) : value;

	int32_t index = t.records [ types_at ( t.types, value.type ).entity ].fields [ imaginary ? 1 : 0 ];

	return expressions_field ( t, convert_address ( t, value ), index, place );

}

code::complex_sides code::complex_split ( translation& t, const operand& value, int32_t part, int32_t place ) {

	complex_sides made;

	made.pair = complex_part ( t, value.type ) != 0;

	operand real = convert_value ( t, complex_side ( t, value, false, place ) );

	made.real = convert_arithmetic ( t, real, part );

	if ( made.pair ) {

		operand imaginary = convert_value ( t, complex_side ( t, value, true, place ) );

		made.imaginary = convert_arithmetic ( t, imaginary, part );

	} else {

		made.imaginary = convert_arithmetic ( t, convert_constant ( types_builtin ( type_kind::INT ), 0 ), part );

	}

	return made;

}

code::operand code::complex_convert ( translation& t, const operand& from, int32_t to, int32_t place, bool cast ) {

	int32_t part = complex_part ( t, to );

	if ( part == 0 && types_kind ( t.types, to ) == type_kind::BOOL ) {

		int32_t value = -1;
		int32_t known = -1;

		return convert_condition ( t, from, place, value, known ) ? convert_from_condition ( t, value, known ) : expressions_bad ( );

	}

	if ( !complex_counts ( t, from.type ) || !complex_counts ( t, to ) || ( part == 0 && !cast && t.c_year == 0 ) ) {

		stock::writer message;

		message.add ( "cannot convert " );
		scopes_write_type ( t, from.type, message );
		message.add ( " to " );
		scopes_write_type ( t, to, message );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( part == 0 )
		return convert_to ( t, complex_side ( t, from, false, place ), to, place, cast );

	complex_sides sides = complex_split ( t, from, part, place );

	return complex_made ( t, part, sides.real, sides.imaginary, place );

}

int32_t code::complex_rank ( translation& t, int32_t from, int32_t to ) {

	if ( !complex_counts ( t, from ) || !complex_counts ( t, to ) )
		return CONVERT_NONE;

	return complex_part ( t, to ) != 0 || t.c_year > 0 ? CONVERT_STANDARD : CONVERT_NONE;

}

int32_t code::complex_shared ( translation& t, int32_t a, int32_t b, int32_t place ) {

	int32_t first = complex_part ( t, a );
	int32_t second = complex_part ( t, b );

	if ( !complex_counts ( t, a ) || !complex_counts ( t, b ) ) {

		stock::writer message;

		message.add ( "an operator on complex values does not take " );
		scopes_write_type ( t, complex_counts ( t, a ) ? b : a, message );
		read_problem ( t, place, message );

		return 0;

	}

	return convert_common ( t, first != 0 ? first : a, second != 0 ? second : b );

}

void code::complex_call ( translation& t, bool divides, int32_t part, const complex_sides& a, const complex_sides& b, int32_t address ) {

	bool single = types_kind ( t.types, part ) == type_kind::FLOAT;
	const char* times [ 4 ] = { "__times_float", "__times_double", "__times_long", "__times_quad" };
	const char* over [ 4 ] = { "__over_float", "__over_double", "__over_long", "__over_quad" };
	int32_t width = single ? 0 : !longs_is ( t, part ) ? 1 : types_kind ( t.types, part ) == type_kind::LDOUBLE ? 2 : 3;
	const char* name = divides ? over [ width ] : times [ width ];
	int32_t space = t.symbols [ scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, COMPLEX_SPACE ) ) ].entity;
	int32_t called = calls_symbol ( t, t.symbols [ scopes_find_here ( t, space, names_intern ( t.names, name ) ) ].entity );
	int32_t given [ 5 ] = { convert_materialize ( t, a.real ), convert_materialize ( t, a.imaginary ), convert_materialize ( t, b.real ), convert_materialize ( t, b.imaginary ), address };

	if ( longs_is ( t, part ) ) {

		int32_t slot = lower_slot ( t, 64, 16 );

		for ( int32_t i = 0; i < 4; i++ )
			lower_store ( t, lower_offset ( t, slot, i * 16 ), given [ i ] );

		given [ 0 ] = slot;
		given [ 1 ] = address;

	}

	lower_call ( t, ir_type::NONE, -1, called, given, longs_is ( t, part ) ? 2 : 5 );

}

code::operand code::complex_multiply ( translation& t, int32_t part, const complex_sides& a, const complex_sides& b, int32_t place ) {

	uint32_t times = mark_of ( "*" );

	if ( !a.pair || !b.pair ) {

		operand real = expressions_arithmetic ( t, times, a.real, b.real, place );
		operand imaginary = a.pair ? expressions_arithmetic ( t, times, a.imaginary, b.real, place ) : expressions_arithmetic ( t, times, a.real, b.imaginary, place );

		return complex_made ( t, part, real, imaginary, place );

	}

	operand first = expressions_arithmetic ( t, times, a.real, b.real, place );
	operand second = expressions_arithmetic ( t, times, a.imaginary, b.imaginary, place );
	operand third = expressions_arithmetic ( t, times, a.real, b.imaginary, place );
	operand fourth = expressions_arithmetic ( t, times, a.imaginary, b.real, place );
	operand real = expressions_arithmetic ( t, mark_of ( "-" ), first, second, place );
	operand imaginary = expressions_arithmetic ( t, mark_of ( "+" ), third, fourth, place );
	operand made = complex_made ( t, part, real, imaginary, place );

	if ( !types_is_floating ( t.types, part ) || !lower_live ( t ) )
		return made;

	int32_t more = lower_block ( t );
	int32_t unknown = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t x = convert_materialize ( t, real );
	int32_t y = convert_materialize ( t, imaginary );

	lower_branch ( t, lower_add ( t, ir_op::FNE, ir_type::B, x, x ), more, done );
	lower_enter ( t, more );
	lower_branch ( t, lower_add ( t, ir_op::FNE, ir_type::B, y, y ), unknown, done );
	lower_enter ( t, unknown );
	complex_call ( t, false, part, a, b, made.value );
	lower_jump ( t, done );
	lower_enter ( t, done );

	return made;

}

code::operand code::complex_divide ( translation& t, int32_t part, const complex_sides& a, const complex_sides& b, int32_t place ) {

	uint32_t times = mark_of ( "*" );
	uint32_t over = mark_of ( "/" );

	if ( !b.pair ) {

		operand real = expressions_arithmetic ( t, over, a.real, b.real, place );
		operand imaginary = expressions_arithmetic ( t, over, a.imaginary, b.real, place );

		return complex_made ( t, part, real, imaginary, place );

	}

	if ( types_is_floating ( t.types, part ) ) {

		operand made = complex_made ( t, part, a.real, a.imaginary, place );

		complex_call ( t, true, part, a, b, made.value );

		return made;

	}

	operand first = expressions_arithmetic ( t, times, a.real, b.real, place );
	operand second = expressions_arithmetic ( t, times, a.imaginary, b.imaginary, place );
	operand third = expressions_arithmetic ( t, times, a.imaginary, b.real, place );
	operand fourth = expressions_arithmetic ( t, times, a.real, b.imaginary, place );
	operand square = expressions_arithmetic ( t, times, b.real, b.real, place );
	operand other = expressions_arithmetic ( t, times, b.imaginary, b.imaginary, place );
	operand size = expressions_arithmetic ( t, mark_of ( "+" ), square, other, place );
	operand real = expressions_arithmetic ( t, mark_of ( "+" ), first, second, place );
	operand imaginary = expressions_arithmetic ( t, mark_of ( "-" ), third, fourth, place );

	real = expressions_arithmetic ( t, over, real, size, place );
	imaginary = expressions_arithmetic ( t, over, imaginary, size, place );

	return complex_made ( t, part, real, imaginary, place );

}

code::operand code::complex_arithmetic ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place ) {

	int32_t part = complex_shared ( t, left.type, right.type, place );
	bool minus = mark == mark_of ( "-" );

	if ( part == 0 )
		return expressions_bad ( );

	if ( !minus && mark != mark_of ( "+" ) && mark != mark_of ( "*" ) && mark != mark_of ( "/" ) ) {

		stock::writer message;

		message.add ( "the operator " );
		expressions_mark_text ( mark, message );
		message.add ( " does not take complex values" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	complex_sides a = complex_split ( t, left, part, place );
	complex_sides b = complex_split ( t, right, part, place );

	if ( mark == mark_of ( "*" ) )
		return complex_multiply ( t, part, a, b, place );

	if ( mark == mark_of ( "/" ) )
		return complex_divide ( t, part, a, b, place );

	operand real = expressions_arithmetic ( t, mark, a.real, b.real, place );
	operand imaginary = a.imaginary;

	if ( a.pair && b.pair )
		imaginary = expressions_arithmetic ( t, mark, a.imaginary, b.imaginary, place );
	else if ( b.pair )
		imaginary = minus ? expressions_unary_operation ( t, mark, b.imaginary, place ) : b.imaginary;

	return complex_made ( t, part, real, imaginary, place );

}

code::operand code::complex_compare ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place ) {

	int32_t part = complex_shared ( t, left.type, right.type, place );
	bool equal = mark == mark_of ( "==" );

	if ( part == 0 )
		return expressions_bad ( );

	if ( !equal && mark != mark_of ( "!=" ) ) {

		read_problem ( t, place, "complex values have no order; they compare with == and !=" );

		return expressions_bad ( );

	}

	complex_sides a = complex_split ( t, left, part, place );
	complex_sides b = complex_split ( t, right, part, place );
	operand real = expressions_compare ( t, mark, a.real, b.real, place );
	operand imaginary = expressions_compare ( t, mark, a.imaginary, b.imaginary, place );
	operand both = expressions_arithmetic ( t, equal ? mark_of ( "&" ) : mark_of ( "|" ), real, imaginary, place );

	return convert_arithmetic ( t, both, types_builtin ( type_kind::BOOL ) );

}

code::operand code::complex_unary ( translation& t, uint32_t mark, const operand& value, int32_t place ) {

	int32_t part = complex_part ( t, value.type );
	complex_sides sides = complex_split ( t, value, part, place );

	if ( mark == mark_of ( "-" ) )
		sides.real = expressions_unary_operation ( t, mark, sides.real, place );

	if ( mark == mark_of ( "-" ) || mark == mark_of ( "~" ) )
		sides.imaginary = expressions_unary_operation ( t, mark_of ( "-" ), sides.imaginary, place );

	return complex_made ( t, part, sides.real, sides.imaginary, place );

}

code::operand code::complex_named_side ( translation& t ) {

	int32_t place = t.at;
	bool imaginary = read_is ( t, KEYWORD_IMAGINARY_PART );

	t.at++;

	operand value = expressions_unary ( t );

	if ( expressions_is_bad ( value ) )
		return value;

	if ( !complex_counts ( t, value.type ) ) {

		read_problem ( t, place, "__real__ and __imag__ need a number" );

		return expressions_bad ( );

	}

	return complex_side ( t, value, imaginary, place );

}

code::operand code::complex_pair ( translation& t, int32_t place ) {

	operand real = convert_value ( t, expressions_assignment ( t ) );

	if ( !read_expect ( t, "," ) )
		return expressions_bad ( );

	operand imaginary = convert_value ( t, expressions_assignment ( t ) );
	int32_t part = types_unqualified ( t.types, real.type );

	if ( !types_is_floating ( t.types, part ) || !convert_same_unqualified ( t, part, imaginary.type ) ) {

		read_problem ( t, place, "__builtin_complex needs two values of the same floating type" );

		return expressions_bad ( );

	}

	return complex_made ( t, part, real, imaginary, place );

}