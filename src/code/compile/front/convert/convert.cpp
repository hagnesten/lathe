#include "code/compile/front/convert/convert.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/plain_c/atomic_values/atomic_values.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/vectors/vectors.h"

code::operand code::convert_constant ( int32_t type, int64_t number ) {

	operand made;

	made.kind = operand_kind::CONSTANT;
	made.type = type;
	made.number = number;
	made.real = static_cast < double > ( number );

	return made;

}

code::operand code::convert_real ( int32_t type, double real ) {

	operand made;

	made.kind = operand_kind::CONSTANT;
	made.type = type;
	made.real = type == types_builtin ( type_kind::FLOAT ) ? static_cast < double > ( static_cast < float > ( real ) ) : real;

	if ( longs_is_kind ( type ) )
		long_reals_write ( ir_type::F128, long_reals_read ( ir_type::F64, optimize_bits ( ir_type::F64, real ), 0 ), made.long_low, made.long_high );

	return made;

}

code::operand code::convert_bool ( bool value ) {

	return convert_constant ( types_builtin ( type_kind::BOOL ), value ? 1 : 0 );

}

code::operand code::convert_answer ( translation& t, const operand& from ) {

	return t.c_year > 0 && types_kind ( t.types, from.type ) == type_kind::BOOL ? convert_arithmetic ( t, from, types_builtin ( type_kind::INT ) ) : from;

}

code::operand code::convert_zero ( translation& t, int32_t type ) {

	int32_t plain = types_unqualified ( t.types, type );

	if ( types_is_member ( t.types, plain ) )
		return member_pointers_null ( t, plain );

	return types_is_floating ( t.types, plain ) ? convert_real ( plain, 0.0 ) : convert_constant ( plain, 0 );

}

int64_t code::convert_wrap ( const translation& t, int64_t value, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );
	type_kind kind = one.kind;

	if ( kind == type_kind::ENUM && one.entity >= 0 )
		return convert_wrap ( t, value, t.enums [ one.entity ].underlying );

	if ( kind == type_kind::BOOL )
		return value != 0 ? 1 : 0;

	int32_t size = types_builtin_size ( t.types, type );
	bool is_signed = types_is_signed ( t.types, type );

	if ( kind == type_kind::SIZED && one.length < 64 ) {

		int32_t spare = static_cast < int32_t > ( 64 - one.length );
		uint64_t raised = static_cast < uint64_t > ( value ) << spare;

		return is_signed ? static_cast < int64_t > ( raised ) >> spare : static_cast < int64_t > ( raised >> spare );

	}

	if ( size == 1 )
		return is_signed ? static_cast < int64_t > ( static_cast < int8_t > ( value ) ) : static_cast < int64_t > ( static_cast < uint8_t > ( value ) );

	if ( size == 2 )
		return is_signed ? static_cast < int64_t > ( static_cast < int16_t > ( value ) ) : static_cast < int64_t > ( static_cast < uint16_t > ( value ) );

	if ( size == 4 )
		return is_signed ? static_cast < int64_t > ( static_cast < int32_t > ( value ) ) : static_cast < int64_t > ( static_cast < uint32_t > ( value ) );

	return value;

}

bool code::convert_counts ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	return types_is_arithmetic ( t.types, type ) || ( one.kind == type_kind::ENUM && !t.enums [ one.entity ].scoped );

}

int32_t code::convert_promote ( translation& t, int32_t type ) {

	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );

	switch ( one.kind ) {

		case type_kind::BOOL:
		case type_kind::CHAR:
		case type_kind::SCHAR:
		case type_kind::UCHAR:
		case type_kind::CHAR8:
		case type_kind::SHORT:
		case type_kind::USHORT:
		case type_kind::WCHAR:
		case type_kind::CHAR16:

			return types_builtin ( type_kind::INT );

		case type_kind::CHAR32:

			return types_builtin ( type_kind::UINT );

		case type_kind::ENUM: {

			if ( one.entity < 0 )
				return types_builtin ( type_kind::INT );

			return t.enums [ one.entity ].promoted != 0 ? t.enums [ one.entity ].promoted : convert_promote ( t, t.enums [ one.entity ].underlying );

		}

		default:

			return plain;

	}

}

int32_t code::convert_common ( translation& t, int32_t a, int32_t b ) {

	int32_t left = types_unqualified ( t.types, a );
	int32_t right = types_unqualified ( t.types, b );
	type_kind left_kind = types_kind ( t.types, left );
	type_kind right_kind = types_kind ( t.types, right );

	if ( left_kind == type_kind::FLOAT128 || right_kind == type_kind::FLOAT128 )
		return types_builtin ( type_kind::FLOAT128 );

	if ( left_kind == type_kind::LDOUBLE || right_kind == type_kind::LDOUBLE )
		return types_builtin ( type_kind::LDOUBLE );

	if ( left_kind == type_kind::DOUBLE || right_kind == type_kind::DOUBLE )
		return types_builtin ( type_kind::DOUBLE );

	if ( left_kind == type_kind::FLOAT || right_kind == type_kind::FLOAT )
		return types_builtin ( type_kind::FLOAT );

	if ( sized_is ( t, left ) || sized_is ( t, right ) )
		return sized_common ( t, left, right );

	left = convert_promote ( t, left );
	right = convert_promote ( t, right );

	if ( left == right )
		return left;

	type_kind lk = types_kind ( t.types, left );
	type_kind rk = types_kind ( t.types, right );
	bool ls = types_is_signed ( t.types, left );
	bool rs = types_is_signed ( t.types, right );
	int32_t lr = types_rank ( lk );
	int32_t rr = types_rank ( rk );

	if ( ls == rs )
		return lr >= rr ? left : right;

	int32_t unsigned_type = ls ? right : left;
	int32_t signed_type = ls ? left : right;
	int32_t unsigned_rank = ls ? rr : lr;
	int32_t signed_rank = ls ? lr : rr;

	if ( unsigned_rank >= signed_rank )
		return unsigned_type;

	if ( types_builtin_size ( t.types, signed_type ) > types_builtin_size ( t.types, unsigned_type ) )
		return signed_type;

	switch ( types_kind ( t.types, signed_type ) ) {

		case type_kind::LONG: return types_builtin ( type_kind::ULONG );
		case type_kind::LLONG: return types_builtin ( type_kind::ULLONG );
		default: return types_builtin ( type_kind::UINT );

	}

}

code::operand code::convert_value ( translation& t, const operand& from ) {

	if ( from.kind == operand_kind::OVERLOADS && from.symbol >= 0 )
		return calls_only ( t, from );

	if ( from.kind == operand_kind::CONSTANT && from.named >= 0 ) {

		operand plain = from;
		plain.type = types_unqualified ( t.types, from.type );
		plain.lvalue = false;
		plain.named = -1;

		return plain;

	}

	if ( from.kind != operand_kind::ADDRESS )
		return types_is_short_pointer ( t.types, from.type ) ? convert_lengthen ( t, from ) : from;

	const type_entry one = types_at ( t.types, from.type );
	operand made = from;

	made.lvalue = false;

	if ( one.kind == type_kind::ARRAY ) {

		made.type = types_pointer ( t.types, one.base );

		if ( from.global >= 0 ) {

			made.kind = operand_kind::CONSTANT;

			return made;

		}

		made.kind = operand_kind::VALUE;

		return made;

	}

	if ( one.kind == type_kind::FUNCTION ) {

		made.type = types_pointer ( t.types, from.type );
		made.kind = from.global >= 0 ? operand_kind::CONSTANT : operand_kind::VALUE;

		return made;

	}

	if ( atomic_values_are ( t, from.type ) && lower_live ( t ) && atomic_values_outside ( t, from.type ) ) {

		made.type = types_unqualified ( t.types, from.type );
		made.value = atomic_values_read ( t, made.type, from.value, from.place );
		made.global = -1;

		return one.kind == type_kind::RECORD ? made : convert_value ( t, made );

	}

	if ( one.kind == type_kind::RECORD )
		return from;

	made.kind = operand_kind::VALUE;
	made.type = vectors_plain ( t, types_unqualified ( t.types, from.type ) );
	made.global = -1;
	made.value = lower_load ( t, from.bits.count > 0 ? bitfields_unit ( from.bits ) : lower_type ( t, from.type ), from.value );

	if ( types_qualifiers ( t.types, from.type ) & ( TYPES_VOLATILE | TYPES_ATOMIC ) )
		lower_volatile ( t, made.value );

	if ( types_qualifiers ( t.types, from.type ) & TYPES_ATOMIC )
		lower_ordered ( t, made.value );

	if ( from.bits.count > 0 )
		made.value = bitfields_read ( t, made.value, made.type, from.bits );

	made.bits = { };

	if ( sized_is ( t, made.type ) )
		return sized_settled ( t, made );

	return types_is_short_pointer ( t.types, made.type ) ? convert_lengthen ( t, made ) : made;

}

code::operand code::convert_lengthen ( translation& t, const operand& from ) {

	const type_entry one = types_at ( t.types, from.type );
	operand made = from;

	made.type = types_pointer ( t.types, one.base );

	if ( made.kind == operand_kind::VALUE )
		made.value = lower_add ( t, one.length == TYPES_SHORT_SIGNED ? ir_op::EXTEND_S : ir_op::EXTEND_U, ir_type::I64, from.value );

	return made;

}

code::operand code::convert_shorten ( translation& t, const operand& from, int32_t to, int32_t place ) {

	operand made = from;

	made.type = to;

	if ( made.kind == operand_kind::CONSTANT && made.global < 0 ) {

		made.number = types_at ( t.types, to ).length == TYPES_SHORT_SIGNED ? static_cast < int32_t > ( from.number ) : static_cast < uint32_t > ( from.number );

		return made;

	}

	if ( !lower_live ( t ) ) {

		read_problem ( t, place, "an address does not fit in a pointer of 32 bits here" );

		return operand ( );

	}

	int32_t whole = convert_materialize ( t, from );

	made.kind = operand_kind::VALUE;
	made.global = -1;
	made.value = lower_add ( t, ir_op::TRUNCATE, ir_type::I32, whole );

	return made;

}

int32_t code::convert_materialize ( translation& t, const operand& from ) {

	if ( from.kind == operand_kind::VALUE )
		return from.condition ? lower_add ( t, ir_op::EXTEND_U, ir_type::I8, from.value ) : from.value;

	if ( from.kind == operand_kind::ADDRESS )
		return convert_materialize ( t, convert_value ( t, from ) );

	if ( from.kind != operand_kind::CONSTANT )
		return -1;

	if ( types_is_member ( t.types, from.type ) )
		return member_pointers_materialize ( t, from );

	if ( from.global >= 0 )
		return lower_offset ( t, lower_symbol ( t, from.global ), from.number );

	ir_type type = lower_type ( t, from.type );

	if ( type == ir_type::F32 || type == ir_type::F64 )
		return lower_real ( t, type, from.real );

	if ( ir_is_long_real ( type ) )
		return longs_lower ( t, from );

	return lower_constant ( t, type == ir_type::NONE ? ir_type::I32 : type, from.number );

}

code::operand code::convert_address ( translation& t, const operand& from ) {

	if ( from.bits.count > 0 )
		return convert_address ( t, convert_value ( t, from ) );

	if ( from.kind == operand_kind::ADDRESS )
		return from;

	if ( from.named >= 0 )
		return expressions_variable_place ( t, from.named, from.place );

	operand made = from;
	int64_t size = scopes_size ( t, from.type );
	int32_t slot = lower_slot ( t, size > 0 ? size : 8, scopes_align ( t, from.type ) );
	int32_t value = convert_materialize ( t, from );

	lower_store ( t, slot, value );
	made.kind = operand_kind::ADDRESS;
	made.value = slot;
	made.lvalue = false;
	made.fresh = true;
	made.global = -1;

	return made;

}

bool code::convert_is_null ( const translation& t, const operand& from ) {

	type_kind kind = types_kind ( t.types, from.type );

	return kind == type_kind::NULLPTR || ( from.kind == operand_kind::CONSTANT && from.global < 0 && types_is_integer ( t.types, from.type ) && kind != type_kind::BOOL && from.number == 0 );

}

double code::convert_float_value ( const translation& t, const operand& from ) {

	if ( types_is_floating ( t.types, from.type ) )
		return from.real;

	if ( !types_is_signed ( t.types, from.type ) && types_builtin_size ( t.types, from.type ) == 8 )
		return static_cast < double > ( static_cast < uint64_t > ( from.number ) );

	return static_cast < double > ( from.number );

}

int64_t code::convert_float_to_integer ( double value, int32_t size, bool is_signed ) {

	if ( value != value )
		return size == 8 || !is_signed ? static_cast < int64_t > ( 0x8000000000000000ull ) : static_cast < int64_t > ( static_cast < int32_t > ( 0x80000000u ) );

	if ( is_signed || size < 8 ) {

		if ( value >= 9223372036854775808.0 || value < -9223372036854775808.0 )
			return static_cast < int64_t > ( 0x8000000000000000ull );

		return static_cast < int64_t > ( value );

	}

	if ( value >= 18446744073709551616.0 || value <= -1.0 )
		return 0;

	return static_cast < int64_t > ( static_cast < uint64_t > ( value ) );

}

code::operand code::convert_arithmetic ( translation& t, const operand& from, int32_t to ) {

	int32_t target = types_unqualified ( t.types, to );
	operand made = from;
	type_kind to_kind = types_kind ( t.types, target );

	made.type = target;
	made.lvalue = false;

	if ( to_kind == type_kind::BOOL ) {

		int32_t value = -1;
		int32_t known = -1;

		return convert_condition ( t, from, from.place, value, known ) ? convert_from_condition ( t, value, known ) : operand ( );

	}

	if ( sized_is ( t, from.type ) )
		return types_unqualified ( t.types, from.type ) == target ? made : convert_arithmetic ( t, sized_open ( t, from ), target );

	if ( sized_is ( t, target ) )
		return sized_close ( t, from, target );

	made.condition = false;

	bool from_float = types_is_floating ( t.types, from.type );
	bool to_float = types_is_floating ( t.types, target );
	bool from_signed = types_is_signed ( t.types, from.type );
	bool to_signed = types_is_signed ( t.types, target );
	int32_t from_size = types_builtin_size ( t.types, from.type );
	int32_t to_size = types_builtin_size ( t.types, target );

	if ( types_kind ( t.types, from.type ) == type_kind::ENUM ) {

		const type_entry one = types_at ( t.types, from.type );
		int32_t under = one.entity >= 0 ? t.enums [ one.entity ].underlying : types_builtin ( type_kind::INT );

		from_signed = types_is_signed ( t.types, under );
		from_size = types_builtin_size ( t.types, under );

	}

	if ( to_kind == type_kind::ENUM ) {

		const type_entry one = types_at ( t.types, target );
		int32_t under = one.entity >= 0 ? t.enums [ one.entity ].underlying : types_builtin ( type_kind::INT );

		to_signed = types_is_signed ( t.types, under );
		to_size = types_builtin_size ( t.types, under );

	}

	bool unsigned_top = !from_signed && from.number < 0;
	bool fits = to_size == 16 ? from_float ? from.real > -9223372036854775808.0 && from.real < 9223372036854775808.0 : !( unsigned_top && from_size == 8 ) : !( to_float && unsigned_top && from_size == 16 );

	operand known;

	if ( longs_convert ( t, from, target, known ) ) {

		known.place = from.place;

		return known;

	}

	if ( from.kind == operand_kind::CONSTANT && fits && !longs_is ( t, from.type ) && !longs_is ( t, target ) ) {

		if ( to_float ) {

			double value = convert_float_value ( t, from );

			if ( !from_float && !from_signed && from_size == 8 )
				return convert_real ( target, to_kind == type_kind::FLOAT ? static_cast < double > ( static_cast < float > ( static_cast < uint64_t > ( from.number ) ) ) : static_cast < double > ( static_cast < uint64_t > ( from.number ) ) );

			if ( !from_float )
				return convert_real ( target, to_kind == type_kind::FLOAT ? static_cast < double > ( static_cast < float > ( from.number ) ) : static_cast < double > ( from.number ) );

			return convert_real ( target, value );

		}

		if ( from_float )
			return convert_constant ( target, convert_wrap ( t, convert_float_to_integer ( from.real, to_size, to_signed ), target ) );

		return convert_constant ( target, convert_wrap ( t, from.number, target ) );

	}

	int32_t value = convert_materialize ( t, from );
	ir_type to_ir = lower_type ( t, target );
	ir_type from_ir = lower_type ( t, from.type );

	made.kind = operand_kind::VALUE;

	if ( from_float && to_float ) {

		if ( from_ir == to_ir )
			made.value = value;
		else
			made.value = lower_add ( t, to_ir > from_ir ? ir_op::FLOAT_WIDEN : ir_op::FLOAT_NARROW, to_ir, value );

		return made;

	}

	if ( !from_float && to_float ) {

		if ( from_size < 4 ) {

			value = lower_add ( t, from_signed ? ir_op::EXTEND_S : ir_op::EXTEND_U, ir_type::I32, value );
			from_ir = ir_type::I32;
			from_size = 4;
			from_signed = true;

		}

		if ( !from_signed && from_size == 4 ) {

			value = lower_add ( t, ir_op::EXTEND_U, ir_type::I64, value );
			from_signed = true;

		}

		made.value = lower_add ( t, from_signed ? ir_op::INT_TO_FLOAT_S : ir_op::INT_TO_FLOAT_U, to_ir, value );

		return made;

	}

	if ( from_float && !to_float ) {

		if ( to_size >= 8 ) {

			made.value = lower_add ( t, to_signed ? ir_op::FLOAT_TO_INT_S : ir_op::FLOAT_TO_INT_U, to_ir, value );

			return made;

		}

		int32_t wide = lower_add ( t, ir_op::FLOAT_TO_INT_S, to_size == 4 && !to_signed ? ir_type::I64 : ir_type::I32, value );

		made.value = to_size == 4 && to_signed ? wide : lower_add ( t, ir_op::TRUNCATE, to_ir, wide );

		return made;

	}

	if ( to_size == from_size || to_ir == from_ir ) {

		made.value = value;

		return made;

	}

	if ( to_size < from_size )
		made.value = lower_add ( t, ir_op::TRUNCATE, to_ir, value );
	else
		made.value = lower_add ( t, from_signed ? ir_op::EXTEND_S : ir_op::EXTEND_U, to_ir, value );

	return made;

}

bool code::convert_condition ( translation& t, const operand& given, int32_t place, int32_t& value, int32_t& known ) {

	operand from = convert_value ( t, given );
	type_kind kind = types_kind ( t.types, from.type );

	value = -1;
	known = -1;

	if ( complex_part ( t, from.type ) != 0 )
		return convert_condition ( t, complex_compare ( t, mark_of ( "!=" ), from, convert_constant ( types_builtin ( type_kind::INT ), 0 ), place ), place, value, known );

	if ( kind == type_kind::RECORD && t.user_conversions == 0 ) {

		int32_t chosen = conversions_find ( t, given, types_builtin ( type_kind::BOOL ), conversion_result::VALUE, true );

		if ( chosen >= 0 ) {

			if ( !conversions_settle ( t, given, types_builtin ( type_kind::BOOL ), true, place ) )
				return false;

			operand result = conversions_call ( t, given, chosen, place );

			if ( result.kind == operand_kind::NONE && result.type == 0 )
				return false;

			t.user_conversions++;

			bool fine = convert_condition ( t, result, place, value, known );

			t.user_conversions--;

			return fine;

		}

	}

	if ( from.kind == operand_kind::VALUE && from.condition ) {

		value = from.value;

		return true;

	}

	if ( kind == type_kind::MEMBER && from.kind != operand_kind::NONE ) {

		if ( from.kind == operand_kind::CONSTANT )
			known = from.global >= 0 || ( !member_pointers_calls ( t, from.type ) && from.number != member_pointers_null ( t, from.type ).number ) ? 1 : 0;
		else
			value = member_pointers_holds ( t, from );

		return true;

	}

	if ( from.kind == operand_kind::CONSTANT ) {

		if ( from.global >= 0 )
			known = 1;
		else if ( types_is_floating ( t.types, from.type ) )
			known = longs_is ( t, from.type ) ? longs_of ( t, from ).kind != long_real_kind::ZERO ? 1 : 0 : from.real != 0.0 ? 1 : 0;
		else
			known = from.number != 0 ? 1 : 0;

		return true;

	}

	if ( from.kind != operand_kind::VALUE || !( types_is_scalar ( t.types, from.type ) ) ) {

		stock::writer message;

		message.add ( "a value of type " );
		scopes_write_type ( t, from.type, message );
		message.add ( " cannot be used as a condition" );
		read_problem ( t, place, message );

		return false;

	}

	ir_type type = lower_type ( t, from.type );

	if ( kind == type_kind::FLOAT || kind == type_kind::DOUBLE || kind == type_kind::LDOUBLE || kind == type_kind::FLOAT128 )
		value = lower_add ( t, ir_op::FNE, ir_type::B, from.value, lower_real ( t, type, 0.0 ) );
	else
		value = lower_add ( t, ir_op::NE, ir_type::B, from.value, lower_constant ( t, type, 0 ) );

	return true;

}

code::operand code::convert_from_condition ( translation& t, int32_t value, int32_t known ) {

	if ( known >= 0 )
		return convert_bool ( known != 0 );

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::BOOL );
	made.value = lower_add ( t, ir_op::EXTEND_U, ir_type::I8, value );

	return made;

}

bool code::convert_same_unqualified ( translation& t, int32_t a, int32_t b ) {

	return types_unqualified ( t.types, a ) == types_unqualified ( t.types, b );

}

code::operand code::convert_to ( translation& t, const operand& given, int32_t to, int32_t place, bool cast ) {

	int32_t target = types_unqualified ( t.types, types_referred ( t.types, to ) );
	const type_entry target_entry = types_at ( t.types, target );

	if ( types_is_short_pointer ( t.types, target ) ) {

		operand whole = convert_to ( t, given, types_pointer ( t.types, target_entry.base ), place, cast );

		return whole.kind == operand_kind::NONE ? whole : convert_shorten ( t, whole, target, place );

	}

	if ( given.kind == operand_kind::OVERLOADS ) {

		bool calls = ( target_entry.kind == type_kind::POINTER || target_entry.kind == type_kind::MEMBER ) && types_kind ( t.types, target_entry.base ) == type_kind::FUNCTION;

		if ( calls && t.c_year == 0 ) {

			int32_t wanted = target_entry.base;
			int32_t chosen = calls_matching ( t, given, wanted );

			if ( chosen >= 0 && calls_is_member ( t, chosen ) == ( target_entry.kind == type_kind::MEMBER ) )
				return convert_to ( t, calls_pointer ( t, chosen ), to, place, cast );

			stock::writer message;

			message.add ( "no " ).add ( names_letters ( t.names, t.symbols [ given.symbol ].name ) ).add ( " has the type " );
			scopes_write_type ( t, wanted, message );
			read_problem ( t, place, message );

			return operand ( );

		}

		operand only = convert_value ( t, given );

		if ( only.kind != operand_kind::OVERLOADS )
			return convert_to ( t, only, to, place, cast );

		read_problem ( t, place, "a function name is used where a value is needed" );

		return operand ( );

	}

	operand from = convert_value ( t, given );
	int32_t source = types_unqualified ( t.types, from.type );
	type_kind from_kind = types_kind ( t.types, source );
	type_kind to_kind = target_entry.kind;

	from.place = place;

	if ( source == target ) {

		operand made = from;

		made.type = target;
		made.lvalue = false;

		return made;

	}

	if ( to_kind != type_kind::VOID && ( complex_part ( t, source ) != 0 || complex_part ( t, target ) != 0 ) )
		return complex_convert ( t, from, target, place, cast );

	if ( broad_vectors_match ( t, source, target, cast ) ) {

		operand made = convert_address ( t, from );

		made.type = target;
		made.lvalue = false;
		made.named = -1;

		return made;

	}

	if ( vectors_match ( t, source, target, cast ) ) {

		operand made = from;

		made.type = vectors_plain ( t, target );
		made.lvalue = false;

		return made;

	}

	if ( cast && vectors_as_whole ( t, source, target ) )
		return vectors_retyped ( t, from, target );

	if ( to_kind == type_kind::VOID && cast ) {

		operand made;

		made.type = types_builtin ( type_kind::VOID );

		return made;

	}

	bool from_arithmetic = types_is_arithmetic ( t.types, source ) || ( from_kind == type_kind::ENUM );
	bool to_arithmetic = types_is_arithmetic ( t.types, target ) || to_kind == type_kind::ENUM;

	if ( from_arithmetic && to_arithmetic ) {

		bool scoped_from = from_kind == type_kind::ENUM && t.enums [ types_at ( t.types, source ).entity ].scoped;

		if ( !cast && ( ( to_kind == type_kind::ENUM && t.c_year == 0 ) || ( scoped_from && to_kind != type_kind::BOOL ) ) ) {

			stock::writer message;

			message.add ( "cannot convert " );
			scopes_write_type ( t, source, message );
			message.add ( " to " );
			scopes_write_type ( t, target, message );
			message.add ( " without a cast" );
			read_problem ( t, place, message );

			return operand ( );

		}

		if ( !cast && scoped_from ) {

			read_problem ( t, place, "a scoped enum needs a cast to become bool" );

			return operand ( );

		}

		return convert_arithmetic ( t, from, target );

	}

	if ( to_kind == type_kind::BOOL && ( from_kind == type_kind::POINTER || from_kind == type_kind::MEMBER || from_kind == type_kind::NULLPTR ) )
		return convert_arithmetic ( t, from, target );

	if ( to_kind == type_kind::MEMBER && convert_is_null ( t, from ) )
		return member_pointers_known ( t, target, place ) ? member_pointers_null ( t, target ) : operand ( );

	if ( to_kind == type_kind::MEMBER && from_kind == type_kind::MEMBER && ( cast || member_pointers_rank ( t, source, target ) != CONVERT_NONE ) )
		return member_pointers_convert ( t, from, target, cast, place );

	if ( to_kind == type_kind::NULLPTR && convert_is_null ( t, from ) ) {

		operand made = convert_constant ( target, 0 );

		made.place = place;

		return made;

	}

	if ( to_kind == type_kind::POINTER ) {

		if ( convert_is_null ( t, from ) ) {

			operand made = convert_constant ( target, 0 );

			made.place = place;

			return made;

		}

		if ( from_kind == type_kind::POINTER ) {

			int32_t from_base = types_at ( t.types, source ).base;
			int32_t to_base = target_entry.base;
			bool adds_const = !types_is_const ( t.types, from_base ) || types_is_const ( t.types, to_base );
			bool same = convert_only_qualifies ( t, from_base, to_base ) || types_throwing ( t.types, from_base ) == to_base;
			bool to_void = types_kind ( t.types, to_base ) == type_kind::VOID;

			int64_t offset = 0;

			if ( !same && adds_const && convert_base_offset ( t, from_base, to_base, cast, offset ) ) {

				operand made = from;

				made.type = target;

				if ( convert_virtual_path ( t, types_unqualified ( t.types, from_base ), types_unqualified ( t.types, to_base ) ) ) {

					if ( made.kind == operand_kind::CONSTANT && made.number == 0 && made.global < 0 )
						return made;

					int32_t pointer = convert_materialize ( t, from );

					made.kind = operand_kind::VALUE;
					made.value = convert_null_safe ( t, pointer, types_unqualified ( t.types, from_base ), types_unqualified ( t.types, to_base ) );

					return made;

				}

				if ( offset == 0 || ( made.kind == operand_kind::CONSTANT && made.number == 0 && made.global < 0 ) )
					return made;

				if ( made.kind == operand_kind::CONSTANT ) {

					made.number += offset;

					return made;

				}

				int32_t pointer = convert_materialize ( t, from );
				int32_t moved = lower_add ( t, ir_op::ADD, ir_type::I64, pointer, lower_constant ( t, ir_type::I64, offset ) );
				int32_t present = lower_add ( t, ir_op::NE, ir_type::B, pointer, lower_constant ( t, ir_type::I64, 0 ) );

				made.kind = operand_kind::VALUE;
				made.value = lower_add ( t, ir_op::SELECT, ir_type::I64, present, moved, lower_constant ( t, ir_type::I64, 0 ) );

				return made;

			}

			if ( cast && !same && convert_virtual_path ( t, types_unqualified ( t.types, to_base ), types_unqualified ( t.types, from_base ) ) ) {

				read_problem ( t, place, "a cast cannot go down from a virtual base, whose place in the object is only known at run time" );

				return operand ( );

			}

			if ( cast || ( ( same || to_void ) && adds_const ) || ( t.c_year > 0 && c_pointers_mix ( t, source, target, place ) ) ) {

				operand made = from;

				made.type = target;

				return made;

			}

		}

		if ( cast && types_is_integer ( t.types, source ) ) {

			operand wide = convert_arithmetic ( t, from, types_builtin ( type_kind::ULLONG ) );

			wide.type = target;

			return wide;

		}

	}

	if ( cast && types_is_integer ( t.types, target ) && from_kind == type_kind::POINTER ) {

		operand made = from;

		made.type = types_builtin ( type_kind::ULLONG );

		if ( made.kind == operand_kind::CONSTANT && made.global >= 0 ) {

			if ( !lower_live ( t ) ) {

				read_problem ( t, place, "the address of a global is not a constant integer" );

				return operand ( );

			}

			made.value = convert_materialize ( t, from );
			made.kind = operand_kind::VALUE;
			made.global = -1;

		}

		return convert_arithmetic ( t, made, target );

	}

	if ( to_kind == type_kind::RECORD && from_kind == type_kind::RECORD && types_at ( t.types, source ).entity == target_entry.entity ) {

		operand made = from;

		made.type = target;

		return made;

	}

	if ( from_kind == type_kind::RECORD && t.user_conversions == 0 ) {

		int32_t chosen = conversions_find ( t, given, to, conversion_result::VALUE, cast );

		if ( chosen >= 0 ) {

			if ( !conversions_settle ( t, given, to, cast, place ) )
				return operand ( );

			operand result = conversions_call ( t, given, chosen, place );

			if ( result.kind == operand_kind::NONE && result.type == 0 )
				return operand ( );

			t.user_conversions++;

			operand made = convert_to ( t, result, to, place, cast );

			t.user_conversions--;

			return made;

		}

	}

	stock::writer message;

	message.add ( "cannot convert " );
	scopes_write_type ( t, source, message );
	message.add ( " to " );
	scopes_write_type ( t, target, message );
	read_problem ( t, place, message );

	return operand ( );

}

bool code::convert_base_offset ( translation& t, int32_t from, int32_t to, bool both_ways, int64_t& offset ) {

	instances_finish ( t, from );

	if ( both_ways )
		instances_finish ( t, to );

	const type_entry source = types_at ( t.types, from );
	const type_entry target = types_at ( t.types, to );

	offset = 0;

	if ( source.kind != type_kind::RECORD || target.kind != type_kind::RECORD || source.entity < 0 || target.entity < 0 || source.entity == target.entity )
		return false;

	int32_t vbase = -1;

	if ( scopes_base_path ( t, source.entity, target.entity, vbase, offset ) )
		return true;

	if ( both_ways && scopes_base_offset ( t, target.entity, source.entity, offset ) ) {

		offset = -offset;

		return true;

	}

	return false;

}

bool code::convert_virtual_path ( translation& t, int32_t from, int32_t to ) {

	const type_entry source = types_at ( t.types, from );
	const type_entry target = types_at ( t.types, to );
	int32_t vbase = -1;
	int64_t offset = 0;

	if ( source.kind != type_kind::RECORD || target.kind != type_kind::RECORD || source.entity < 0 || target.entity < 0 || source.entity == target.entity )
		return false;

	return scopes_base_path ( t, source.entity, target.entity, vbase, offset ) && vbase >= 0;

}

int32_t code::convert_null_safe ( translation& t, int32_t pointer, int32_t from, int32_t to ) {

	if ( !lower_live ( t ) )
		return pointer;

	int32_t yes = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t null = lower_constant ( t, ir_type::I64, 0 );
	int32_t start = lower_here ( t );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, pointer, null ), yes, done );
	lower_enter ( t, yes );

	int32_t moved = convert_base_address ( t, pointer, from, to );
	int32_t yes_end = lower_here ( t );

	lower_jump ( t, done );
	lower_enter ( t, done );

	int32_t made = lower_phi ( t, ir_type::I64 );

	lower_phi_add ( t, made, start, null );
	lower_phi_add ( t, made, yes_end, moved );

	return made;

}

int32_t code::convert_base_address ( translation& t, int32_t address, int32_t from, int32_t to ) {

	const type_entry source = types_at ( t.types, from );
	const type_entry target = types_at ( t.types, to );
	int64_t offset = 0;

	if ( source.kind != type_kind::RECORD || target.kind != type_kind::RECORD || source.entity < 0 || target.entity < 0 || source.entity == target.entity )
		return address;

	if ( scopes_is_base ( t, source.entity, target.entity ) )
		return bases_address ( t, address, source.entity, target.entity );

	if ( scopes_base_offset ( t, target.entity, source.entity, offset ) )
		return lower_offset ( t, address, -offset );

	return address;

}

bool code::convert_as_c_does ( translation& t, int32_t from, int32_t to ) {

	int32_t source = types_unqualified ( t.types, from );
	int32_t target = types_unqualified ( t.types, to );
	type_kind from_kind = types_kind ( t.types, source );
	type_kind to_kind = types_kind ( t.types, target );

	if ( source == target || from_kind == type_kind::VOID || to_kind == type_kind::VOID )
		return true;

	if ( from_kind == type_kind::POINTER && to_kind == type_kind::POINTER )
		return convert_as_c_does ( t, types_at ( t.types, source ).base, types_at ( t.types, target ).base );

	if ( from_kind == type_kind::FUNCTION && to_kind == type_kind::FUNCTION )
		return c_functions_agree ( t, source, target );

	if ( from_kind == type_kind::ARRAY && to_kind == type_kind::ARRAY ) {

		int64_t held = types_at ( t.types, source ).length;
		int64_t wanted = types_at ( t.types, target ).length;

		return ( held == wanted || held < 0 || wanted < 0 ) && convert_as_c_does ( t, types_at ( t.types, source ).base, types_at ( t.types, target ).base );

	}

	bool numbers = ( types_is_integer ( t.types, source ) || from_kind == type_kind::ENUM ) && ( types_is_integer ( t.types, target ) || to_kind == type_kind::ENUM );

	return numbers && scopes_size ( t, source ) == scopes_size ( t, target );

}

bool code::convert_opens_array ( translation& t, int32_t from, int32_t to ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, from ) );
	const type_entry other = types_at ( t.types, types_unqualified ( t.types, to ) );

	if ( t.c_year > 0 || one.kind != type_kind::ARRAY || other.kind != type_kind::ARRAY || one.length < 0 || other.length >= 0 )
		return false;

	return types_unqualified ( t.types, one.base ) == types_unqualified ( t.types, other.base ) && ( types_qualifiers ( t.types, from ) & ~types_qualifiers ( t.types, to ) ) == 0;

}

bool code::convert_only_qualifies ( translation& t, int32_t from, int32_t to ) {

	bool all_const = true;

	for ( ;; ) {

		uint8_t held = types_qualifiers ( t.types, from );
		uint8_t wanted = types_qualifiers ( t.types, to );

		if ( ( held & ~wanted ) != 0 || ( held != wanted && !all_const ) )
			return false;

		if ( types_unqualified ( t.types, from ) == types_unqualified ( t.types, to ) || convert_opens_array ( t, from, to ) )
			return true;

		if ( !types_is_pointer ( t.types, from ) || !types_is_pointer ( t.types, to ) )
			return false;

		all_const = all_const && ( wanted & TYPES_CONST ) != 0;
		from = types_at ( t.types, from ).base;
		to = types_at ( t.types, to ).base;

	}

}

int32_t code::convert_standard_rank ( translation& t, const operand& given, int32_t to ) {

	int32_t target = types_unqualified ( t.types, types_referred ( t.types, to ) );
	const type_entry target_entry = types_at ( t.types, target );

	if ( types_is_short_pointer ( t.types, target ) )
		return convert_standard_rank ( t, given, types_pointer ( t.types, target_entry.base ) );

	if ( given.kind == operand_kind::OVERLOADS ) {

		if ( ( target_entry.kind == type_kind::POINTER || target_entry.kind == type_kind::MEMBER ) && types_kind ( t.types, target_entry.base ) == type_kind::FUNCTION ) {

			int32_t chosen = calls_matching ( t, given, target_entry.base );

			return chosen >= 0 && calls_is_member ( t, chosen ) == ( target_entry.kind == type_kind::MEMBER ) ? CONVERT_EXACT : CONVERT_NONE;

		}

		return CONVERT_NONE;

	}

	int32_t source = types_unqualified ( t.types, given.type );
	const type_entry source_entry = types_at ( t.types, source );

	if ( source_entry.kind == type_kind::ARRAY )
		source = types_pointer ( t.types, types_at ( t.types, given.type ).base );
	else if ( source_entry.kind == type_kind::FUNCTION )
		source = types_pointer ( t.types, source );
	else if ( types_is_short_pointer ( t.types, source ) )
		source = types_pointer ( t.types, source_entry.base );

	if ( source == target )
		return CONVERT_EXACT;

	if ( complex_part ( t, source ) != 0 || complex_part ( t, target ) != 0 )
		return complex_rank ( t, source, target );

	if ( broad_vectors_match ( t, source, target, false ) )
		return broad_vectors_element ( t, source ) == broad_vectors_element ( t, target ) ? CONVERT_EXACT : CONVERT_STANDARD;

	if ( vectors_match ( t, source, target, false ) )
		return types_at ( t.types, source ).base == target_entry.base ? CONVERT_EXACT : CONVERT_STANDARD;

	type_kind from_kind = types_kind ( t.types, source );
	type_kind to_kind = target_entry.kind;

	if ( from_kind == type_kind::POINTER && to_kind == type_kind::POINTER ) {

		int32_t from_base = types_at ( t.types, source ).base;
		int32_t to_base = target_entry.base;
		bool adds_const = !types_is_const ( t.types, from_base ) || types_is_const ( t.types, to_base );

		if ( convert_only_qualifies ( t, from_base, to_base ) || types_throwing ( t.types, from_base ) == to_base )
			return CONVERT_EXACT;

		if ( !adds_const )
			return CONVERT_NONE;

		if ( types_kind ( t.types, to_base ) == type_kind::VOID )
			return CONVERT_STANDARD;

		int64_t offset = 0;

		if ( convert_base_offset ( t, from_base, to_base, false, offset ) )
			return CONVERT_STANDARD;

		return CONVERT_NONE;

	}

	if ( to_kind == type_kind::MEMBER && from_kind == type_kind::MEMBER )
		return member_pointers_rank ( t, source, target );

	if ( ( to_kind == type_kind::POINTER || to_kind == type_kind::MEMBER || to_kind == type_kind::NULLPTR ) && convert_is_null ( t, given ) )
		return CONVERT_STANDARD;

	if ( to_kind == type_kind::BOOL && ( from_kind == type_kind::POINTER || from_kind == type_kind::MEMBER || from_kind == type_kind::NULLPTR ) )
		return CONVERT_STANDARD;

	bool scoped_from = from_kind == type_kind::ENUM && source_entry.entity >= 0 && t.enums [ source_entry.entity ].scoped;
	bool from_arithmetic = types_is_arithmetic ( t.types, source ) || ( from_kind == type_kind::ENUM && !scoped_from );

	if ( from_arithmetic && types_is_arithmetic ( t.types, target ) ) {

		if ( convert_promote ( t, source ) == target && source != target )
			return CONVERT_PROMOTION;

		if ( from_kind == type_kind::FLOAT && to_kind == type_kind::DOUBLE )
			return CONVERT_PROMOTION;

		return CONVERT_STANDARD;

	}

	return CONVERT_NONE;

}