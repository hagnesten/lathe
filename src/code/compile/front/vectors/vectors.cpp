#include "code/compile/front/vectors/vectors.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/arm_vectors/arm_vectors.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/lanes/lanes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

int32_t code::vectors_of ( translation& t, int32_t element, int32_t bytes, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, element );
	type_kind kind = types_kind ( t.types, plain );

	if ( bytes == 0 || types_is_dependent ( t.types, element ) )
		return element;

	int32_t size = types_builtin_size ( t.types, plain );

	if ( !types_is_arithmetic ( t.types, plain ) || kind == type_kind::BOOL || size > 8 ) {

		read_problem ( t, place, "vector_size needs a type of integers or floating numbers of 8 bytes at most" );

		return element;

	}

	if ( bytes == BROAD_VECTORS_LEAST || bytes == BROAD_VECTORS_MOST )
		return types_qualified ( t.types, broad_vectors_of ( t, plain, bytes ), types_qualifiers ( t.types, element ) );

	if ( bytes != VECTORS_BYTES && bytes != VECTORS_HALF ) {

		stock::writer message;

		message.add ( "vectors have 8, 16, 32 or 64 bytes, and this one asks for " ).number ( bytes );
		read_problem ( t, place, message );

		return element;

	}

	type_entry shape;

	shape.kind = type_kind::VECTOR;
	shape.base = plain;
	shape.length = bytes / size;

	return types_qualified ( t.types, types_intern ( t.types, shape, nullptr, nullptr ), types_qualifiers ( t.types, element ) );

}

int32_t code::vectors_aligned ( translation& t, int32_t type, int32_t align ) {

	type_entry shape = types_at ( t.types, type );

	if ( shape.kind != type_kind::VECTOR || align == 0 )
		return type;

	shape.entity = align == types_builtin_size ( t.types, type ) ? -1 : align;

	return types_intern ( t.types, shape, nullptr, nullptr );

}

int32_t code::vectors_plain ( translation& t, int32_t type ) {

	return vectors_is ( t, type ) ? vectors_aligned ( t, type, types_builtin_size ( t.types, type ) ) : type;

}

int32_t code::vectors_mask ( translation& t, int32_t type ) {

	type_entry shape = types_at ( t.types, type );

	switch ( types_builtin_size ( t.types, shape.base ) ) {

		case 1: shape.base = types_builtin ( type_kind::CHAR ); break;
		case 2: shape.base = types_builtin ( type_kind::SHORT ); break;
		case 4: shape.base = types_builtin ( t.module.system == os::system_kind::WINDOWS ? type_kind::LONG : type_kind::INT ); break;
		default: shape.base = types_builtin ( type_kind::LLONG ); break;

	}

	shape.qualifiers = 0;
	shape.entity = -1;

	return types_intern ( t.types, shape, nullptr, nullptr );

}

bool code::vectors_is ( const translation& t, int32_t type ) {

	return types_kind ( t.types, type ) == type_kind::VECTOR;

}

bool code::vectors_match ( translation& t, int32_t from, int32_t to, bool cast ) {

	if ( !vectors_is ( t, from ) || !vectors_is ( t, to ) || types_builtin_size ( t.types, from ) != types_builtin_size ( t.types, to ) )
		return false;

	int32_t source = types_at ( t.types, from ).base;
	int32_t target = types_at ( t.types, to ).base;

	return cast || source == target || ( types_is_integer ( t.types, source ) && types_is_integer ( t.types, target ) );

}

bool code::vectors_as_whole ( translation& t, int32_t from, int32_t to ) {

	int32_t other = vectors_is ( t, from ) ? to : vectors_is ( t, to ) ? from : 0;

	if ( other == 0 || !types_is_integer ( t.types, other ) || types_kind ( t.types, other ) == type_kind::SIZED )
		return false;

	return types_builtin_size ( t.types, from ) == types_builtin_size ( t.types, to );

}

code::operand code::vectors_retyped ( translation& t, const operand& value, int32_t type ) {

	operand held = convert_address ( t, value );

	if ( expressions_is_bad ( held ) )
		return held;

	return vectors_made ( type, lower_load ( t, lower_type ( t, type ), held.value ) );

}

int32_t code::vectors_widened ( translation& t, const operand& value ) {

	int32_t held = convert_materialize ( t, value );

	return types_builtin_size ( t.types, value.type ) == VECTORS_HALF ? lanes_widen ( t, ir_type::F64, held ) : held;

}

int32_t code::vectors_narrowed ( translation& t, int32_t type, int32_t value ) {

	return types_builtin_size ( t.types, type ) == VECTORS_HALF ? lower_add ( t, ir_op::BITS, ir_type::F64, value ) : value;

}

int32_t code::vectors_prefix ( const translation& t, int32_t element ) {

	return types_kind ( t.types, element ) == type_kind::FLOAT ? 0 : IR_LANES_66;

}

int32_t code::vectors_ones ( translation& t ) {

	return lanes_again ( t, VECTORS_EQUAL_LONGS, 0, lower_constant ( t, ir_type::V128, 0 ) );

}

code::vector_step code::vectors_arithmetic_step ( const translation& t, uint32_t mark, int32_t element ) {

	const uint8_t adds [ 9 ] = { 0, 0xFC, 0xFD, 0, 0xFE, 0, 0, 0, 0xD4 };
	const uint8_t subtracts [ 9 ] = { 0, 0xF8, 0xF9, 0, 0xFA, 0, 0, 0, 0xFB };
	int32_t size = types_builtin_size ( t.types, element );
	bool floating = types_is_floating ( t.types, element );
	int32_t opcode = 0;
	vector_step made;

	if ( mark == mark_of ( "+" ) )
		opcode = floating ? 0x58 : adds [ size ];
	else if ( mark == mark_of ( "-" ) )
		opcode = floating ? 0x5C : subtracts [ size ];
	else if ( mark == mark_of ( "*" ) )
		opcode = floating ? 0x59 : size == 2 ? 0xD5 : 0;
	else if ( mark == mark_of ( "/" ) )
		opcode = floating ? 0x5E : 0;
	else if ( !floating )
		opcode = mark == mark_of ( "&" ) ? 0xDB : mark == mark_of ( "|" ) ? 0xEB : mark == mark_of ( "^" ) ? 0xEF : 0;

	if ( opcode != 0 )
		made.form = vectors_prefix ( t, element ) | IR_LANES_BOTH | opcode;

	return made;

}

code::vector_step code::vectors_order_step ( const translation& t, uint32_t mark, int32_t element ) {

	int32_t size = types_builtin_size ( t.types, element );
	bool same = mark == mark_of ( "==" ) || mark == mark_of ( "!=" );
	bool above = mark == mark_of ( ">" ) || mark == mark_of ( ">=" );
	bool reaches = mark == mark_of ( "<=" ) || mark == mark_of ( ">=" );
	vector_step made;

	if ( types_is_floating ( t.types, element ) ) {

		made.form = vectors_prefix ( t, element ) | VECTORS_ORDER_FLOATS;
		made.byte = same ? ( mark == mark_of ( "==" ) ? 0 : 4 ) : reaches ? 2 : 1;
		made.swapped = above;

		return made;

	}

	if ( size == 8 || ( !same && !types_is_signed ( t.types, element ) ) )
		return made;

	made.form = IR_LANES_66 | IR_LANES_BOTH | ( ( same ? 0x74 : 0x64 ) + size / 2 );
	made.swapped = !same && above == reaches;
	made.inverted = same ? mark == mark_of ( "!=" ) : reaches;

	return made;

}

code::operand code::vectors_made ( int32_t type, int32_t value ) {

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = value;

	return made;

}

code::operand code::vectors_lane ( translation& t, const operand& from, int32_t lane ) {

	int32_t element = types_at ( t.types, from.type ).base;
	operand made = from;

	made.type = element;
	made.global = -1;
	made.value = lower_offset ( t, from.value, lane * types_builtin_size ( t.types, element ) );

	return made;

}

code::operand code::vectors_spread ( translation& t, const operand& value, int32_t type, int32_t place ) {

	operand lane = convert_to ( t, value, types_at ( t.types, type ).base, place, false );

	if ( expressions_is_bad ( lane ) )
		return lane;

	int32_t given = convert_materialize ( t, lane );

	if ( arm_vectors_are ( t ) )
		return vectors_made ( type, arm_vectors_spread ( t, type, lower_type ( t, lane.type ), given ) );

	return vectors_made ( type, vectors_narrowed ( t, type, lanes_spread ( t, lower_type ( t, lane.type ), given ) ) );

}

code::operand code::vectors_by_lane ( translation& t, uint32_t mark, const operand& left, const operand& right, bool compare, int32_t place ) {

	const type_entry shape = types_at ( t.types, left.type );
	int32_t type = compare ? vectors_mask ( t, left.type ) : left.type;
	operand a = convert_address ( t, left );
	operand b = convert_address ( t, right );
	operand made = expressions_temporary ( t, type, place );

	for ( int32_t i = 0; i < shape.length; i++ ) {

		operand from = vectors_lane ( t, a, i );
		operand with = vectors_lane ( t, b, i );
		operand lane = compare ? expressions_compare ( t, mark, from, with, place ) : expressions_arithmetic ( t, mark, from, with, place );

		if ( compare && !expressions_is_bad ( lane ) )
			lane = expressions_unary_operation ( t, mark_of ( "-" ), lane, place );

		if ( expressions_is_bad ( lane ) )
			return lane;

		operand to = vectors_lane ( t, made, i );
		operand kept = convert_to ( t, lane, to.type, place, true );

		lower_store ( t, to.value, convert_materialize ( t, kept ) );

	}

	return convert_value ( t, made );

}

code::operand code::vectors_binary ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, bool compare, int32_t place ) {

	operand left = convert_value ( t, given_left );
	operand right = convert_value ( t, given_right );

	if ( !vectors_is ( t, left.type ) )
		left = vectors_spread ( t, left, right.type, place );
	else if ( !vectors_is ( t, right.type ) )
		right = vectors_spread ( t, right, left.type, place );

	if ( expressions_is_bad ( left ) || expressions_is_bad ( right ) )
		return expressions_bad ( );

	int32_t element = types_at ( t.types, left.type ).base;

	if ( !vectors_match ( t, left.type, right.type, false ) || types_at ( t.types, left.type ).length != types_at ( t.types, right.type ).length ) {

		stock::writer message;

		message.add ( "these vectors differ: " );
		scopes_write_type ( t, left.type, message );
		message.add ( " and " );
		scopes_write_type ( t, right.type, message );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( arm_vectors_are ( t ) ) {

		arm_vector_step way = compare ? arm_vectors_order ( t, mark, left.type ) : arm_vectors_arithmetic ( t, mark, left.type );
		int32_t type = compare ? vectors_mask ( t, left.type ) : left.type;

		if ( way.word == 0 )
			return vectors_by_lane ( t, mark, left, right, compare, place );

		int32_t first = convert_materialize ( t, left );
		int32_t second = convert_materialize ( t, right );

		if ( way.negated )
			second = arm_vectors_unary ( t, mark_of ( "-" ), right.type, second );

		int32_t whole = arm_vectors_make ( t, lower_type ( t, type ), way.word, way.swapped ? second : first, way.swapped ? first : second );

		return vectors_made ( type, way.inverted ? arm_vectors_unary ( t, mark_of ( "~" ), type, whole ) : whole );

	}

	vector_step step = compare ? vectors_order_step ( t, mark, element ) : vectors_arithmetic_step ( t, mark, element );

	if ( step.form == 0 )
		return vectors_by_lane ( t, mark, left, right, compare, place );

	int32_t a = vectors_widened ( t, left );
	int32_t b = vectors_widened ( t, right );
	int32_t made = lanes_make ( t, ir_type::V128, step.form, step.byte, step.swapped ? b : a, step.swapped ? a : b );

	if ( step.inverted )
		made = lanes_make ( t, ir_type::V128, VECTORS_FLIP, 0, made, vectors_ones ( t ) );

	return vectors_made ( compare ? vectors_mask ( t, left.type ) : left.type, vectors_narrowed ( t, left.type, made ) );

}

code::operand code::vectors_unary ( translation& t, uint32_t mark, const operand& given, int32_t place ) {

	operand value = convert_value ( t, given );
	int32_t element = types_at ( t.types, value.type ).base;
	bool floating = types_is_floating ( t.types, element );

	if ( mark == mark_of ( "+" ) )
		return value;

	if ( mark == mark_of ( "~" ) && floating ) {

		read_problem ( t, place, "~ needs an integer" );

		return expressions_bad ( );

	}

	operand zero = vectors_made ( value.type, lower_constant ( t, lower_type ( t, value.type ), 0 ) );

	if ( mark == mark_of ( "!" ) )
		return vectors_binary ( t, mark_of ( "==" ), value, zero, true, place );

	if ( arm_vectors_are ( t ) )
		return vectors_made ( value.type, arm_vectors_unary ( t, mark, value.type, convert_materialize ( t, value ) ) );

	if ( mark == mark_of ( "-" ) && !floating )
		return vectors_binary ( t, mark, zero, value, false, place );

	int32_t flips = floating ? vectors_widened ( t, vectors_spread ( t, convert_real ( element, -0.0 ), value.type, place ) ) : vectors_ones ( t );

	return vectors_made ( value.type, vectors_narrowed ( t, value.type, lanes_make ( t, ir_type::V128, VECTORS_FLIP, 0, vectors_widened ( t, value ), flips ) ) );

}

code::operand code::vectors_index ( translation& t, const operand& vector, const operand& index, int32_t place ) {

	type_entry shape = types_at ( t.types, vector.type );
	operand at = convert_value ( t, index );

	if ( !types_is_integer ( t.types, at.type ) ) {

		read_problem ( t, place, "a lane of a vector is chosen by an integer" );

		return expressions_bad ( );

	}

	if ( broad_vectors_is ( t, vector.type ) ) {

		shape = broad_vectors_shape ( t, vector.type );
		shape.qualifiers = types_qualifiers ( t.types, vector.type );

	}

	operand whole = convert_address ( t, vector );
	int64_t size = types_builtin_size ( t.types, shape.base );
	operand made = whole;

	made.type = types_qualified ( t.types, shape.base, shape.qualifiers );
	made.global = -1;
	made.place = place;

	if ( at.kind == operand_kind::CONSTANT ) {

		if ( at.number < 0 || at.number >= shape.length ) {

			read_problem ( t, place, "this vector has no such lane" );

			return expressions_bad ( );

		}

		made.value = lower_offset ( t, whole.value, at.number * size );

		return made;

	}

	int32_t wide = convert_materialize ( t, convert_arithmetic ( t, at, types_builtin ( type_kind::LLONG ) ) );
	int32_t offset = lower_add ( t, ir_op::MUL, ir_type::I64, wide, lower_constant ( t, ir_type::I64, size ) );

	made.value = lower_add ( t, ir_op::ADD, ir_type::I64, whole.value, offset );

	return made;

}

code::operand code::vectors_supplied ( translation& t, supplied_kind kind, int32_t place ) {

	if ( kind == supplied_kind::LANES_SHUFFLED )
		return vectors_shuffle ( t, place );

	operand value = convert_value ( t, expressions_assignment ( t ) );
	bool converts = kind == supplied_kind::LANES_CONVERTED;
	int32_t type = value.type;

	if ( expressions_is_bad ( value ) || ( converts && !read_expect ( t, "," ) ) )
		return expressions_bad ( );

	if ( converts )
		type = types_unqualified ( t.types, declarations_type_id ( t ) );

	bool fits = broad_vectors_any ( t, value.type ) && broad_vectors_any ( t, type ) && broad_vectors_count ( t, type ) == broad_vectors_count ( t, value.type );

	if ( !fits || ( !converts && !types_is_floating ( t.types, broad_vectors_element ( t, type ) ) ) ) {

		read_problem ( t, place, converts ? "__builtin_convertvector needs a vector and a type of vectors with as many lanes" : "__builtin_elementwise_sqrt needs a vector of floating numbers" );

		return expressions_bad ( );

	}

	if ( broad_vectors_is ( t, value.type ) || broad_vectors_is ( t, type ) )
		return broad_vectors_lanes ( t, kind, value, type, place );

	if ( converts )
		return vectors_convert ( t, value, vectors_plain ( t, type ) );

	if ( arm_vectors_are ( t ) )
		return vectors_made ( type, types_at ( t.types, type ).length == 1 ? lower_add ( t, ir_op::FSQRT, ir_type::F64, convert_materialize ( t, value ) ) : arm_vectors_make ( t, lower_type ( t, type ), arm_vectors_sized ( t, type, ARM_VECTORS_ROOT ), convert_materialize ( t, value ), -1 ) );

	int32_t form = vectors_prefix ( t, types_at ( t.types, type ).base ) | VECTORS_ROOT;

	return vectors_made ( type, vectors_narrowed ( t, type, lanes_make ( t, ir_type::V128, form, 0, vectors_widened ( t, value ), -1 ) ) );

}

code::operand code::vectors_shuffle ( translation& t, int32_t place ) {

	operand a = convert_value ( t, expressions_assignment ( t ) );

	if ( expressions_is_bad ( a ) || !read_expect ( t, "," ) )
		return expressions_bad ( );

	operand b = convert_value ( t, expressions_assignment ( t ) );
	int64_t lanes [ BROAD_VECTORS_LANES ];
	int32_t count = 0;

	while ( read_take_mark ( t, "," ) ) {

		int32_t start = t.at;
		int32_t end = read_element_end ( t, start, false );
		pack_expansion packs;
		bool expands = piece_mark ( t.tokens [ end - 1 ], "..." ) && templates_expansion ( t, start, end - 1, end - 1, packs ) && !packs.placeholder;

		for ( int32_t k = 0; k < ( expands ? packs.length : 1 ); k++ ) {

			operand lane;

			templates_element_begin ( t, packs, k );
			t.at = start;

			bool fine = expressions_constant ( t, lane );

			templates_element_end ( t, packs );

			if ( !fine )
				return expressions_bad ( );

			if ( count < BROAD_VECTORS_LANES )
				lanes [ count ] = lane.number;

			count++;

		}

		t.at = expands ? end : t.at;

	}

	if ( expressions_is_bad ( b ) )
		return b;

	bool fits = broad_vectors_any ( t, a.type ) && types_unqualified ( t.types, a.type ) == types_unqualified ( t.types, b.type ) && count <= BROAD_VECTORS_LANES;
	int32_t given = fits ? broad_vectors_count ( t, a.type ) : 0;

	for ( int32_t i = 0; fits && i < count; i++ )
		fits = lanes [ i ] >= -1 && lanes [ i ] < given * 2;

	if ( !fits ) {

		read_problem ( t, place, "__builtin_shufflevector needs two vectors of one type and the numbers of lanes of the two" );

		return expressions_bad ( );

	}

	if ( broad_vectors_is ( t, a.type ) || count != given )
		return broad_vectors_shuffle ( t, a, b, lanes, count, place );

	return vectors_made ( a.type, vectors_shuffled ( t, a, b, lanes ) );

}

int32_t code::vectors_shuffled ( translation& t, const operand& a, const operand& b, const int64_t* lanes ) {

	int32_t count = static_cast < int32_t > ( types_at ( t.types, a.type ).length );
	bool whole = types_builtin_size ( t.types, a.type ) == VECTORS_BYTES;
	bool halves = whole && ( count == 2 || count == 4 );
	bool low = true;
	bool high = true;
	int32_t byte = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t side = i < count / 2 ? 0 : count;
		int64_t lane = lanes [ i ] < 0 ? side : lanes [ i ];

		halves = halves && lane >= side && lane < side + count;
		low = low && lane == i / 2 + i % 2 * count;
		high = high && lane == count / 2 + i / 2 + i % 2 * count;
		byte |= static_cast < int32_t > ( lane & ( count - 1 ) ) << ( count == 2 ? i : i * 2 );

	}

	bool joins = whole && count == 4 && ( low || high );

	if ( joins || halves ) {

		int32_t form = joins ? IR_LANES_BOTH | ( low ? 0x14 : 0x15 ) : count == 2 ? LANES_SHUFFLE_DOUBLES : LANES_SHUFFLE_FLOATS;
		int32_t first = convert_materialize ( t, a );
		int32_t second = convert_materialize ( t, b );

		return lanes_make ( t, ir_type::V128, form, joins ? 0 : byte, first, second );

	}

	operand from [ 2 ];

	from [ 0 ] = convert_address ( t, a );
	from [ 1 ] = convert_address ( t, b );

	int32_t slot = lower_slot ( t, VECTORS_BYTES, VECTORS_BYTES );
	int32_t size = types_builtin_size ( t.types, a.type ) / count;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t lane = lanes [ i ] < 0 ? 0 : lanes [ i ];

		int32_t held = convert_materialize ( t, vectors_lane ( t, from [ lane / count ], static_cast < int32_t > ( lane % count ) ) );

		lower_store ( t, lower_offset ( t, slot, i * size ), held );

	}

	return lower_load ( t, lower_type ( t, a.type ), slot );

}

code::operand code::vectors_convert ( translation& t, const operand& value, int32_t type ) {

	int32_t from = types_at ( t.types, value.type ).base;
	int32_t to = types_at ( t.types, type ).base;
	type_kind from_kind = types_kind ( t.types, from );
	type_kind to_kind = types_kind ( t.types, to );

	bool full = types_builtin_size ( t.types, value.type ) == VECTORS_BYTES && types_builtin_size ( t.types, type ) == VECTORS_BYTES;

	if ( full && from_kind == type_kind::INT && to_kind == type_kind::FLOAT )
		return vectors_made ( type, lanes_make ( t, ir_type::V128, VECTORS_FLOATS_FROM_INTEGERS, 0, convert_materialize ( t, value ), -1 ) );

	if ( full && from_kind == type_kind::FLOAT && to_kind == type_kind::INT )
		return vectors_made ( type, lanes_make ( t, ir_type::V128, VECTORS_INTEGERS_FROM_FLOATS, 0, convert_materialize ( t, value ), -1 ) );

	operand whole = convert_address ( t, value );
	operand made = vectors_made ( type, lower_slot ( t, VECTORS_BYTES, VECTORS_BYTES ) );

	made.kind = operand_kind::ADDRESS;

	for ( int32_t i = 0; i < types_at ( t.types, type ).length; i++ ) {

		operand lane = convert_value ( t, vectors_lane ( t, whole, i ) );
		int32_t held = convert_materialize ( t, convert_arithmetic ( t, lane, to ) );

		lower_store ( t, vectors_lane ( t, made, i ).value, held );

	}

	return convert_value ( t, made );

}