#include "code/compile/front/arm_passing/arm_passing.h"
#include "code/compile/front/expressions/rest/rest.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/passing/passing.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

bool code::arm_passing_alike ( translation& t, int32_t type, ir_type& base, bool& lanes, int32_t& count ) {

	const type_entry one = types_at ( t.types, type );
	int32_t made = 0;

	count = 0;

	if ( one.kind == type_kind::ARRAY ) {

		if ( one.length <= 0 || !arm_passing_alike ( t, one.base, base, lanes, made ) )
			return false;

		count = one.length > ARM_PASSING_MOST_ALIKE ? ARM_PASSING_MOST_ALIKE + 1 : made * static_cast < int32_t > ( one.length );

		return count > 0 && count <= ARM_PASSING_MOST_ALIKE;

	}

	if ( one.kind != type_kind::RECORD ) {

		ir_type given = lower_type ( t, type );

		bool packed = one.kind == type_kind::VECTOR;

		if ( ( !ir_is_float ( given ) && given != ir_type::V128 ) || ( base != ir_type::NONE && ( base != given || lanes != packed ) ) )
			return false;

		base = given;
		lanes = packed;
		count = 1;

		return true;

	}

	const record holder = t.records [ one.entity ];

	for ( int32_t index : holder.bases ) {

		if ( scopes_empty ( t, index ) )
			continue;

		if ( !arm_passing_alike ( t, t.records [ index ].type, base, lanes, made ) )
			return false;

		count += made;

	}

	for ( int32_t index : holder.fields ) {

		const field inner = t.fields [ index ];
		int32_t held = inner.type;

		if ( inner.is_bits && inner.bits.count == 0 )
			continue;

		if ( inner.is_bits )
			return false;

		while ( types_kind ( t.types, held ) == type_kind::ARRAY && types_at ( t.types, held ).length > 0 )
			held = types_at ( t.types, held ).base;

		if ( types_is_record ( t.types, held ) && scopes_empty ( t, types_at ( t.types, held ).entity ) )
			continue;

		if ( !arm_passing_alike ( t, inner.type, base, lanes, made ) )
			return false;

		count = holder.is_union ? ( made > count ? made : count ) : count + made;

	}

	return count > 0 && count <= ARM_PASSING_MOST_ALIKE && holder.size == static_cast < int64_t > ( count ) * ir_size ( base );

}

int32_t code::arm_passing_natural_align ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD )
		return static_cast < int32_t > ( scopes_align ( t, type ) );

	const record holder = t.records [ one.entity ];
	int32_t most = 1;

	for ( int32_t index : holder.bases )
		most = most > t.records [ index ].align ? most : static_cast < int32_t > ( t.records [ index ].align );

	for ( int32_t index : holder.fields ) {

		const field inner = t.fields [ index ];
		int32_t align = static_cast < int32_t > ( scopes_align ( t, inner.type ) );

		align = align > inner.align ? align : inner.align;
		most = most > align ? most : align;

	}

	return most;

}

code::passed_shape code::arm_passing_shape ( translation& t, int32_t type ) {

	passed_shape made;
	ir_type base = ir_type::NONE;
	bool lanes = false;

	instances_finish ( t, type );
	made.addressed = passing_by_address ( t, type );

	if ( !made.addressed ) {

		made.words [ 0 ] = lower_type ( t, type );

		if ( ir_size ( made.words [ 0 ] ) == PASSING_STACK_ALIGN )
			made.size = made.align = PASSING_STACK_ALIGN;

		return made;

	}

	made.size = scopes_size ( t, type );

	if ( !types_is_record ( t.types, type ) ) {

		made.count = 2;

		if ( types_kind ( t.types, type ) != type_kind::MEMBER )
			made.align = PASSING_STACK_ALIGN;

		return made;

	}

	if ( passing_copies_itself ( t, type ) ) {

		made.kind = passed_kind::ADDRESS;

		return made;

	}

	if ( made.size == 0 ) {

		made.kind = passed_kind::NOTHING;
		made.count = 0;

		return made;

	}

	if ( ( t.module.system == os::system_kind::LINUX || arm_passing_permitted ( t, type ) ) && arm_passing_alike ( t, type, base, lanes, made.count ) ) {

		for ( int32_t i = 0; i < made.count; i++ ) {

			made.words [ i ] = base;
			made.places [ i ] = i * ir_size ( base );

		}

		if ( arm_passing_natural_align ( t, type ) >= PASSING_STACK_ALIGN )
			made.align = PASSING_STACK_ALIGN;

		return made;

	}

	if ( made.size > PASSING_MOST_BYTES ) {

		made.kind = passed_kind::ADDRESS;
		made.count = 1;

		return made;

	}

	made.count = made.size > PASSING_WORD ? 2 : 1;

	if ( arm_passing_natural_align ( t, type ) >= PASSING_STACK_ALIGN )
		made.align = PASSING_STACK_ALIGN;

	for ( int32_t i = 0; i < made.count; i++ )
		made.words [ i ] = passing_integer ( made.size - i * PASSING_WORD );

	return made;

}

bool code::arm_passing_permitted ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return arm_passing_permitted ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return true;

	const record holder = t.records [ one.entity ];

	if ( scopes_empty ( t, one.entity ) || !scopes_plain ( t, type ) || initialize_needs_code ( t, type ) )
		return false;

	for ( int32_t index : holder.bases )
		if ( !arm_passing_permitted ( t, t.records [ index ].type ) )
			return false;

	for ( int32_t index : holder.fields )
		if ( !arm_passing_permitted ( t, t.fields [ index ].type ) )
			return false;

	return true;

}

code::passed_shape code::arm_passing_open ( const passed_shape& given ) {

	bool whole = given.words [ 0 ] == ir_type::V128;

	if ( given.kind != passed_kind::WORDS || ( !whole && !ir_is_float ( given.words [ 0 ] ) ) )
		return given;

	passed_shape made;

	if ( !given.addressed && !whole ) {

		made.words [ 0 ] = given.words [ 0 ] == ir_type::F32 ? ir_type::I32 : ir_type::I64;

		return made;

	}

	made.addressed = true;
	made.size = given.size;
	made.align = given.align;

	if ( given.size > PASSING_MOST_BYTES ) {

		made.kind = passed_kind::ADDRESS;

		return made;

	}

	made.count = given.size > PASSING_WORD ? 2 : 1;

	for ( int32_t i = 0; i < made.count && given.addressed; i++ )
		made.words [ i ] = passing_integer ( made.size - i * PASSING_WORD );

	return made;

}

code::passed_shape code::arm_passing_open_value ( translation& t, const passed_shape& given, int32_t& value ) {

	passed_shape made = arm_passing_open ( given );

	if ( !given.addressed && given.words [ 0 ] == ir_type::V128 && given.kind == passed_kind::WORDS ) {

		int32_t slot = lower_slot ( t, PASSING_MOST_BYTES, PASSING_STACK_ALIGN );

		lower_store ( t, slot, value );
		value = slot;

	} else if ( !given.addressed && made.words [ 0 ] != given.words [ 0 ] ) {

		value = lower_add ( t, ir_op::BITS, made.words [ 0 ], value );

	} else if ( made.kind == passed_kind::ADDRESS && given.kind == passed_kind::WORDS ) {

		int32_t slot = lower_slot ( t, given.size, PASSING_STACK_ALIGN );

		lower_copy ( t, slot, value, given.size );
		value = slot;

	}

	return made;

}

uint16_t code::arm_passing_result_flags ( const passed_shape& shape ) {

	if ( !shape.addressed || shape.kind != passed_kind::WORDS || shape.count < 2 )
		return 0;

	if ( shape.words [ 0 ] != ir_type::V128 && !ir_is_float ( shape.words [ 0 ] ) )
		return IR_WIDE;

	int32_t size = ir_size ( shape.words [ 0 ] ) == 16 ? 2 : shape.words [ 0 ] == ir_type::F64 ? 1 : 0;

	return static_cast < uint16_t > ( IR_WIDE | ( shape.count - 1 ) << IR_PIECES_AT | size << IR_PIECE_AT );

}

code::passed_place code::arm_passing_place ( passing_state& state, const passed_shape& shape ) {

	passed_place made;

	if ( shape.kind == passed_kind::NOTHING )
		return made;

	if ( shape.kind == passed_kind::RESULT ) {

		made.first = state.parameters++;

		return made;

	}

	bool floating = !passing_opens ( state ) && shape.kind == passed_kind::WORDS && ( ir_is_float ( shape.words [ 0 ] ) || shape.words [ 0 ] == ir_type::V128 );
	int32_t& used = floating ? state.floats : state.integers;
	int32_t most = floating ? ARM_PASSING_FLOATS : ARM_PASSING_INTEGERS;
	int64_t align = shape.kind == passed_kind::ADDRESS ? PASSING_WORD : shape.align;

	if ( !floating && align > PASSING_WORD && ( used & 1 ) != 0 && used < most ) {

		used++;
		state.parameters++;
		made.skipped = true;

	}

	if ( used + shape.count <= most ) {

		made.first = state.parameters;
		state.parameters += shape.count;
		used += shape.count;

		return made;

	}

	if ( passing_opens ( state ) && used < most ) {

		made.first = state.parameters;
		made.kept = most - used;
		state.parameters += made.kept;
		state.stack = ( shape.count - made.kept ) * PASSING_WORD;
		used = most;

		return made;

	}

	used = most;
	made.stack = ( state.stack + align - 1 ) / align * align;
	state.stack = made.stack + ( shape.kind == passed_kind::ADDRESS ? PASSING_WORD : passing_room ( shape.size ) );

	return made;

}

void code::arm_passing_rest_start ( translation& t, int32_t list, int32_t saved ) {

	const passing_state named = t.emissions [ t.emit ].passed;

	lower_store ( t, lower_offset ( t, list, ARM_REST_STACKED ), ir_incoming ( *lower_function ( t ), named.stack ) );
	lower_store ( t, lower_offset ( t, list, ARM_REST_INTEGERS_END ), lower_offset ( t, saved, ARM_REST_SAVED_INTEGERS ) );
	lower_store ( t, lower_offset ( t, list, ARM_REST_FLOATS_END ), lower_offset ( t, saved, ARM_REST_SAVED_INTEGERS + ARM_REST_SAVED_FLOATS ) );
	lower_store ( t, lower_offset ( t, list, ARM_REST_INTEGERS ), lower_constant ( t, ir_type::I32, ( named.integers - ARM_PASSING_INTEGERS ) * PASSING_WORD ) );
	lower_store ( t, lower_offset ( t, list, ARM_REST_FLOATS ), lower_constant ( t, ir_type::I32, ( named.floats - ARM_PASSING_FLOATS ) * REST_FLOAT_STEP ) );

}

int32_t code::arm_passing_rest_here ( translation& t, int32_t list, const passed_shape& shape ) {

	if ( shape.kind == passed_kind::NOTHING )
		return lower_slot ( t, PASSING_WORD, shape.align );

	bool floating = shape.kind == passed_kind::WORDS && ( ir_is_float ( shape.words [ 0 ] ) || shape.words [ 0 ] == ir_type::V128 );
	int32_t counter = lower_offset ( t, list, floating ? ARM_REST_FLOATS : ARM_REST_INTEGERS );
	int32_t zero = lower_constant ( t, ir_type::I32, 0 );
	int32_t some = lower_block ( t );
	int32_t saved = lower_block ( t );
	int32_t stacked = lower_block ( t );
	int32_t after = lower_block ( t );
	int32_t used = lower_load ( t, ir_type::I32, counter );

	lower_branch ( t, lower_add ( t, ir_op::LT_S, ir_type::B, used, zero ), some, stacked );
	lower_enter ( t, some );

	if ( !floating && shape.kind != passed_kind::ADDRESS && shape.align > PASSING_WORD )
		used = lower_add ( t, ir_op::AND, ir_type::I32, lower_add ( t, ir_op::ADD, ir_type::I32, used, lower_constant ( t, ir_type::I32, PASSING_STACK_ALIGN - 1 ) ), lower_constant ( t, ir_type::I32, -PASSING_STACK_ALIGN ) );

	int32_t next = lower_add ( t, ir_op::ADD, ir_type::I32, used, lower_constant ( t, ir_type::I32, shape.count * ( floating ? REST_FLOAT_STEP : PASSING_WORD ) ) );

	lower_store ( t, counter, next );
	lower_branch ( t, lower_add ( t, ir_op::LE_S, ir_type::B, next, zero ), saved, stacked );
	lower_enter ( t, saved );

	int32_t end = lower_load ( t, ir_type::I64, lower_offset ( t, list, floating ? ARM_REST_FLOATS_END : ARM_REST_INTEGERS_END ) );
	int32_t taken = lower_add ( t, ir_op::ADD, ir_type::I64, end, lower_add ( t, ir_op::EXTEND_S, ir_type::I64, used ) );

	if ( floating && shape.count > 1 )
		taken = arm_passing_rest_taken ( t, taken, shape );

	lower_jump ( t, after );
	lower_enter ( t, stacked );

	int32_t left = expressions_rest_stacked ( t, list, shape );

	lower_jump ( t, after );
	lower_enter ( t, after );

	int32_t made = lower_phi ( t, ir_type::I64 );

	lower_phi_add ( t, made, saved, taken );
	lower_phi_add ( t, made, stacked, left );

	return made;

}

int32_t code::arm_passing_rest_next ( translation& t, int32_t list, const passed_shape& shape ) {

	const passed_shape open = arm_passing_open ( shape );
	int32_t here = lower_load ( t, ir_type::I64, list );

	if ( open.kind == passed_kind::NOTHING )
		return lower_slot ( t, PASSING_WORD, shape.align );

	if ( open.kind == passed_kind::WORDS && open.align > PASSING_WORD )
		here = lower_add ( t, ir_op::AND, ir_type::I64, lower_offset ( t, here, PASSING_WORD ), lower_constant ( t, ir_type::I64, -PASSING_STACK_ALIGN ) );

	lower_store ( t, list, lower_offset ( t, here, open.count * PASSING_WORD ) );

	return open.kind == passed_kind::ADDRESS && shape.kind == passed_kind::WORDS ? lower_load ( t, ir_type::I64, here ) : here;

}

int32_t code::arm_passing_rest_taken ( translation& t, int32_t from, const passed_shape& shape ) {

	int32_t slot = lower_slot ( t, passing_held ( shape ), PASSING_STACK_ALIGN );

	for ( int32_t i = 0; i < shape.count; i++ )
		lower_store ( t, lower_offset ( t, slot, shape.places [ i ] ), lower_load ( t, shape.words [ i ], lower_offset ( t, from, i * REST_FLOAT_STEP ) ) );

	return slot;

}