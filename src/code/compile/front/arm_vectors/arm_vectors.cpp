#include "code/compile/front/arm_vectors/arm_vectors.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

bool code::arm_vectors_are ( const translation& t ) {

	return t.module.processor == os::processor_kind::ARM64;

}

code::ir_type code::arm_vectors_type ( const translation& t, int32_t type ) {

	return types_builtin_size ( t.types, type ) == ARM_VECTORS_HALF ? ir_type::F64 : ir_type::V128;

}

int32_t code::arm_vectors_make ( translation& t, ir_type type, uint32_t word, int32_t a, int32_t b ) {

	int32_t made = lower_add ( t, ir_op::LANES, type, a, b );

	if ( made >= 0 )
		lower_function ( t )->values [ made ].number = IR_LANES_DIRECT | static_cast < int64_t > ( word );

	return made;

}

uint32_t code::arm_vectors_sized ( const translation& t, int32_t type, uint32_t word ) {

	int32_t size = types_builtin_size ( t.types, types_at ( t.types, type ).base );
	bool whole = types_builtin_size ( t.types, type ) == VECTORS_BYTES;

	if ( types_is_floating ( t.types, types_at ( t.types, type ).base ) )
		word |= size == 8 ? ARM_VECTORS_DOUBLES : 0;
	else
		word |= static_cast < uint32_t > ( size == 8 ? 3 : size / 2 ) << ARM_VECTORS_SIZE_AT;

	return word | ( whole ? ARM_VECTORS_WHOLE : size == 8 ? ARM_VECTORS_WHOLE | ARM_VECTORS_SCALAR : 0 );

}

code::arm_vector_step code::arm_vectors_arithmetic ( const translation& t, uint32_t mark, int32_t type ) {

	int32_t element = types_at ( t.types, type ).base;
	bool floating = types_is_floating ( t.types, element );
	bool lone = types_at ( t.types, type ).length == 1;
	uint32_t sign = types_is_signed ( t.types, element ) ? 0 : ARM_VECTORS_UNSIGNED;
	uint32_t whole = types_builtin_size ( t.types, type ) == VECTORS_BYTES ? ARM_VECTORS_WHOLE : 0;
	arm_vector_step made;

	if ( floating ) {

		uint32_t word = mark == mark_of ( "+" ) ? ARM_VECTORS_FADD : mark == mark_of ( "-" ) ? ARM_VECTORS_FSUB : mark == mark_of ( "*" ) ? ARM_VECTORS_FMUL : mark == mark_of ( "/" ) ? ARM_VECTORS_FDIV : 0;

		made.word = word == 0 || lone ? 0 : arm_vectors_sized ( t, type, word );

		return made;

	}

	if ( mark == mark_of ( "&" ) )
		made.word = ARM_VECTORS_AND | whole;
	else if ( mark == mark_of ( "|" ) )
		made.word = ARM_VECTORS_OR | whole;
	else if ( mark == mark_of ( "^" ) )
		made.word = ARM_VECTORS_FLIP | whole;
	else if ( mark == mark_of ( "+" ) )
		made.word = arm_vectors_sized ( t, type, ARM_VECTORS_ADD );
	else if ( mark == mark_of ( "-" ) )
		made.word = arm_vectors_sized ( t, type, ARM_VECTORS_SUB );
	else if ( mark == mark_of ( "*" ) && types_builtin_size ( t.types, element ) < 8 )
		made.word = arm_vectors_sized ( t, type, ARM_VECTORS_MUL );
	else if ( mark == mark_of ( "<<" ) || mark == mark_of ( ">>" ) )
		made.word = arm_vectors_sized ( t, type, ARM_VECTORS_SHIFT | sign );

	made.negated = mark == mark_of ( ">>" );

	return made;

}

code::arm_vector_step code::arm_vectors_order ( const translation& t, uint32_t mark, int32_t type ) {

	int32_t element = types_at ( t.types, type ).base;
	bool floating = types_is_floating ( t.types, element );
	bool same = mark == mark_of ( "==" ) || mark == mark_of ( "!=" );
	bool reaches = mark == mark_of ( "<=" ) || mark == mark_of ( ">=" );
	arm_vector_step made;

	if ( floating && types_at ( t.types, type ).length == 1 )
		return made;

	if ( floating )
		made.word = same ? ARM_VECTORS_FSAME : reaches ? ARM_VECTORS_FREACH : ARM_VECTORS_FMORE;
	else if ( same )
		made.word = ARM_VECTORS_SAME;
	else
		made.word = ( reaches ? ARM_VECTORS_REACH : ARM_VECTORS_MORE ) | ( types_is_signed ( t.types, element ) ? 0 : ARM_VECTORS_UNSIGNED );

	made.word = arm_vectors_sized ( t, type, made.word );
	made.swapped = mark == mark_of ( "<" ) || mark == mark_of ( "<=" );
	made.inverted = mark == mark_of ( "!=" );

	return made;

}

int32_t code::arm_vectors_spread ( translation& t, int32_t type, ir_type part, int32_t value ) {

	uint32_t lane = static_cast < uint32_t > ( types_builtin_size ( t.types, types_at ( t.types, type ).base ) ) << 16;
	bool whole = types_builtin_size ( t.types, type ) == VECTORS_BYTES;

	if ( !whole && part == ir_type::F64 )
		return value;

	if ( !whole && part == ir_type::I64 )
		return lower_add ( t, ir_op::BITS, ir_type::F64, value );

	return arm_vectors_make ( t, arm_vectors_type ( t, type ), ( ir_is_float ( part ) ? ARM_VECTORS_SPREAD_LANE : ARM_VECTORS_SPREAD ) | lane | ( whole ? ARM_VECTORS_WHOLE : 0 ), value, -1 );

}

int32_t code::arm_vectors_unary ( translation& t, uint32_t mark, int32_t type, int32_t value ) {

	bool floating = types_is_floating ( t.types, types_at ( t.types, type ).base );
	ir_type width = arm_vectors_type ( t, type );

	if ( mark == mark_of ( "~" ) )
		return arm_vectors_make ( t, width, ARM_VECTORS_NOT | ( width == ir_type::V128 ? ARM_VECTORS_WHOLE : 0 ), value, -1 );

	if ( floating && types_at ( t.types, type ).length == 1 )
		return lower_add ( t, ir_op::FNEG, ir_type::F64, value );

	return arm_vectors_make ( t, width, arm_vectors_sized ( t, type, floating ? ARM_VECTORS_FNEG : ARM_VECTORS_NEG ), value, -1 );

}