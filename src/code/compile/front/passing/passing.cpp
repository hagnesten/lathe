#include "code/compile/front/passing/passing.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/arm_passing/arm_passing.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

code::ir_type code::passing_integer ( int64_t size ) {

	switch ( size ) {

		case 1: return ir_type::I8;
		case 2: return ir_type::I16;
		case 4: return ir_type::I32;
		default: return ir_type::I64;

	}

}

int64_t code::passing_room ( int64_t size ) {

	return ( size + PASSING_WORD - 1 ) / PASSING_WORD * PASSING_WORD;

}

int64_t code::passing_held ( const passed_shape& shape ) {

	if ( shape.kind != passed_kind::WORDS )
		return shape.size;

	int64_t end = shape.places [ shape.count - 1 ] + ir_size ( shape.words [ shape.count - 1 ] );

	return end > shape.size ? end : shape.size;

}

int64_t code::passing_result_room ( const passed_shape& shape ) {

	return shape.kind == passed_kind::WORDS && shape.count > 1 && shape.size <= PASSING_MOST_BYTES ? PASSING_MOST_BYTES : passing_held ( shape );

}

bool code::passing_is_arm ( const translation& t ) {

	return t.module.processor == os::processor_kind::ARM64;

}

bool code::passing_placed ( translation& t, int32_t result, bool member ) {

	return passing_is_arm ( t ) && ( t.module.system == os::system_kind::LINUX || ( !member && scopes_open_return ( t, result ) ) );

}

bool code::passing_opens ( const passing_state& state ) {

	return state.open && state.processor == os::processor_kind::ARM64 && state.system == os::system_kind::WINDOWS;

}

code::passed_shape code::passing_result_place ( translation& t, int32_t result, bool member ) {

	passed_shape made;

	if ( passing_placed ( t, result, member ) )
		made.kind = passed_kind::RESULT;

	return made;

}

bool code::passing_by_address ( translation& t, int32_t type ) {

	return types_is_record ( t.types, type ) || lower_type ( t, type ) == ir_type::I128 || ( vectors_is ( t, type ) && t.module.system == os::system_kind::WINDOWS && !passing_is_arm ( t ) );

}

bool code::passing_copies_itself ( translation& t, int32_t type ) {

	return initialize_copy_nontrivial ( t, type ) || ( t.module.system == os::system_kind::LINUX && cleanup_needed ( t, type ) );

}

bool code::passing_classify ( translation& t, int32_t type, int64_t offset, passed_class* classes ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY ) {

		int64_t step = scopes_size ( t, one.base );

		for ( int64_t i = 0; i < one.length; i++ )
			if ( !passing_classify ( t, one.base, offset + i * step, classes ) )
				return false;

		return true;

	}

	if ( offset % scopes_align ( t, type ) != 0 )
		return false;

	if ( lower_type ( t, type ) == ir_type::F80 )
		return false;

	if ( lower_type ( t, type ) == ir_type::V128 || lower_type ( t, type ) == ir_type::F128 ) {

		classes [ 0 ] = classes [ 0 ] > passed_class::FLOATS ? classes [ 0 ] : passed_class::FLOATS;
		classes [ 1 ] = classes [ 1 ] > passed_class::CARRIED ? classes [ 1 ] : passed_class::CARRIED;

		return true;

	}

	if ( one.kind != type_kind::RECORD ) {

		passed_class made = types_is_floating ( t.types, type ) || one.kind == type_kind::VECTOR ? passed_class::FLOATS : passed_class::INTEGERS;
		int64_t last = offset + scopes_size ( t, type ) - 1;

		for ( int64_t i = offset / PASSING_WORD; i <= last / PASSING_WORD; i++ )
			classes [ i ] = made > classes [ i ] ? made : classes [ i ];

		return true;

	}

	const record holder = t.records [ one.entity ];

	for ( int32_t i = 0; i < holder.bases.count ( ); i++ )
		if ( !scopes_empty ( t, holder.bases [ i ] ) && !passing_classify ( t, t.records [ holder.bases [ i ] ].type, offset + holder.base_offsets [ i ], classes ) )
			return false;

	for ( int32_t index : holder.fields ) {

		const field inner = t.fields [ index ];

		if ( inner.is_bits && inner.bits.count > 0 )
			classes [ ( ( offset + inner.offset ) * 8 + inner.bits.first ) / ( PASSING_WORD * 8 ) ] = passed_class::INTEGERS;
		else if ( !inner.is_bits && !passing_classify ( t, inner.type, offset + inner.offset, classes ) )
			return false;

	}

	return true;

}

void code::passing_words ( translation& t, int32_t type, passed_shape& out ) {

	passed_class classes [ 2 ] = { passed_class::PADDING, passed_class::PADDING };
	int64_t size = out.size;

	if ( size > PASSING_MOST_BYTES || !passing_classify ( t, type, 0, classes ) ) {

		out.kind = passed_kind::STACK;

		return;

	}

	out.count = 0;

	if ( classes [ 1 ] == passed_class::CARRIED ) {

		out.words [ out.count++ ] = ir_type::V128;
		out.kind = passed_kind::WORDS;

		return;

	}

	for ( int32_t i = 0; i * PASSING_WORD < size; i++ ) {

		int64_t left = size - i * PASSING_WORD;

		if ( classes [ i ] == passed_class::PADDING )
			continue;

		out.words [ out.count ] = classes [ i ] == passed_class::INTEGERS ? passing_integer ( left ) : left > 4 ? ir_type::F64 : ir_type::F32;
		out.places [ out.count++ ] = i * PASSING_WORD;

	}

	out.kind = out.count > 0 ? passed_kind::WORDS : passed_kind::NOTHING;

}

code::passed_shape code::passing_shape ( translation& t, int32_t type ) {

	if ( passing_is_arm ( t ) )
		return arm_passing_shape ( t, type );

	passed_shape made;
	bool linux = t.module.system == os::system_kind::LINUX;

	instances_finish ( t, type );
	made.addressed = passing_by_address ( t, type );

	if ( !made.addressed ) {

		made.words [ 0 ] = lower_type ( t, type );

		if ( ir_size ( made.words [ 0 ] ) == PASSING_STACK_ALIGN )
			made.size = made.align = PASSING_STACK_ALIGN;

		if ( made.words [ 0 ] == ir_type::F80 )
			made.kind = passed_kind::STACK;

		if ( linux && ( made.words [ 0 ] == ir_type::I8 || made.words [ 0 ] == ir_type::I16 ) )
			made.widened = types_is_signed ( t.types, type ) ? ir_op::EXTEND_S : ir_op::EXTEND_U;

		return made;

	}

	made.size = scopes_size ( t, type );

	bool whole = made.size == 1 || made.size == 2 || made.size == 4 || made.size == 8;

	if ( linux && scopes_align ( t, type ) > made.align )
		made.align = scopes_align ( t, type );

	if ( passing_copies_itself ( t, type ) || ( !linux && !whole ) ) {

		made.kind = passed_kind::ADDRESS;

		return made;

	}

	if ( !linux ) {

		made.words [ 0 ] = passing_integer ( made.size );

		return made;

	}

	if ( types_is_record ( t.types, type ) )
		passing_words ( t, type, made );
	else
		made.count = 2;

	return made;

}

bool code::passing_lanes ( const translation& t, int32_t type ) {

	if ( t.module.system != os::system_kind::WINDOWS || passing_is_arm ( t ) || !types_is_record ( t.types, type ) )
		return false;

	const record& one = t.records [ types_at ( t.types, type ).entity ];

	return one.lanes && one.size == 16;

}

bool code::passing_in_memory ( translation& t, int32_t result, bool member ) {

	instances_finish ( t, result );

	if ( t.module.system == os::system_kind::LINUX ) {

		passed_kind kind = types_is_record ( t.types, result ) ? passing_shape ( t, result ).kind : passed_kind::WORDS;

		return kind == passed_kind::ADDRESS || ( kind == passed_kind::STACK && longs_returned ( t, result ) == 0 );

	}

	if ( passing_is_arm ( t ) && types_is_record ( t.types, result ) )
		return member || !scopes_open_return ( t, result ) || passing_shape ( t, result ).kind == passed_kind::ADDRESS;

	if ( types_is_member ( t.types, result ) || sized_is ( t, result ) )
		return !passing_is_arm ( t ) && lower_type ( t, result ) == ir_type::I128;

	return types_is_record ( t.types, result ) && !passing_lanes ( t, result ) && ( member || !scopes_trivial_return ( t, result ) );

}

code::ir_type code::passing_result ( translation& t, int32_t result, bool member ) {

	if ( types_kind ( t.types, result ) == type_kind::VOID )
		return ir_type::NONE;

	if ( passing_in_memory ( t, result, member ) )
		return ir_type::I64;

	if ( !types_is_record ( t.types, result ) )
		return lower_type ( t, result );

	if ( passing_lanes ( t, result ) )
		return ir_type::V128;

	if ( longs_returned ( t, result ) != 0 )
		return ir_type::F80;

	passed_shape shape = passing_shape ( t, result );

	return shape.kind == passed_kind::WORDS && shape.count == 1 ? shape.words [ 0 ] : ir_type::NONE;

}

uint16_t code::passing_result_flags ( translation& t, int32_t result ) {

	if ( ( t.module.system != os::system_kind::LINUX && !passing_is_arm ( t ) ) || !types_is_record ( t.types, result ) )
		return 0;

	passed_shape shape = passing_shape ( t, result );

	if ( passing_is_arm ( t ) )
		return arm_passing_result_flags ( shape );

	if ( longs_returned ( t, result ) == LONG_DOUBLES_PAIR )
		return IR_LONG_PAIR;

	if ( shape.kind != passed_kind::WORDS || shape.count < 2 )
		return 0;

	return static_cast < uint16_t > ( IR_WIDE | ( ir_is_float ( shape.words [ 0 ] ) ? IR_LOW_FLOAT : 0 ) | ( ir_is_float ( shape.words [ 1 ] ) ? IR_HIGH_FLOAT : 0 ) );

}

code::passed_shape code::passing_flag ( ) {

	passed_shape made;

	made.words [ 0 ] = ir_type::I32;

	return made;

}

int32_t code::passing_returned ( translation& t, int32_t result, int32_t address ) {

	if ( passing_lanes ( t, result ) )
		return lower_load ( t, ir_type::V128, address );

	if ( longs_returned ( t, result ) != 0 )
		return longs_returned ( t, result ) == LONG_DOUBLES_PAIR ? address : lower_load ( t, ir_type::F80, address );

	passed_shape shape = passing_shape ( t, result );

	if ( shape.kind != passed_kind::WORDS )
		return -1;

	return shape.count > 1 ? address : lower_load ( t, shape.words [ 0 ], lower_offset ( t, address, shape.places [ 0 ] ) );

}

int32_t code::passing_keep ( translation& t, int32_t result, int32_t called ) {

	if ( passing_lanes ( t, result ) || longs_returned ( t, result ) == 1 ) {

		int32_t kept = lower_slot ( t, 16, 16 );

		lower_store ( t, kept, called );

		return kept;

	}

	passed_shape shape = passing_shape ( t, result );
	int32_t slot = lower_slot ( t, passing_result_room ( shape ), scopes_align ( t, result ) );
	uint16_t flags = passing_result_flags ( t, result );

	if ( called >= 0 && flags != 0 ) {

		ir_instruction& call = lower_function ( t )->values [ called ];

		call.flags |= flags;
		call.c = slot;

	} else if ( shape.kind == passed_kind::WORDS ) {

		lower_store ( t, lower_offset ( t, slot, shape.places [ 0 ] ), called );

	}

	return slot;

}

bool code::passing_floats ( ir_type word ) {

	return ir_is_float ( word ) || word == ir_type::V128;

}

code::passed_place code::passing_place ( passing_state& state, const passed_shape& shape ) {

	if ( state.processor == os::processor_kind::ARM64 )
		return arm_passing_place ( state, shape );

	passed_place made;
	int32_t floats = 0;

	if ( shape.kind == passed_kind::NOTHING )
		return made;

	for ( int32_t i = 0; i < shape.count; i++ )
		if ( passing_floats ( shape.words [ i ] ) )
			floats++;

	bool fits = shape.kind != passed_kind::STACK && state.integers + shape.count - floats <= PASSING_INTEGERS && state.floats + floats <= PASSING_FLOATS;

	if ( fits || state.system == os::system_kind::WINDOWS ) {

		made.first = state.parameters;
		state.parameters += shape.count;
		state.integers += shape.count - floats;
		state.floats += floats;

		return made;

	}

	int64_t align = shape.kind == passed_kind::ADDRESS ? PASSING_WORD : shape.align;

	made.stack = ( state.stack + align - 1 ) / align * align;
	state.stack = made.stack + ( shape.kind == passed_kind::ADDRESS ? PASSING_WORD : passing_room ( shape.size ) );

	return made;

}

int32_t code::passing_take ( translation& t, const passed_shape& given, bool used ) {

	emission& here = t.emissions [ t.emit ];
	const passed_shape shape = passing_opens ( here.passed ) ? arm_passing_open ( given ) : given;
	ir_type word = given.addressed ? shape.words [ 0 ] : given.words [ 0 ];
	ir_function& into = t.module.functions [ here.ir ];
	passed_place place = passing_place ( here.passed, shape );
	bool copied = shape.addressed && shape.kind != passed_kind::ADDRESS;

	here.shapes.push ( shape );

	if ( shape.kind == passed_kind::RESULT )
		into.returning |= IR_PLACED;

	if ( place.skipped )
		into.parameters.push ( ir_type::I64 );

	if ( place.stack >= 0 ) {

		int32_t address = ir_incoming ( into, place.stack );

		return copied && given.addressed ? address : ir_load ( into, word, address );

	}

	int32_t slot = copied && used ? ir_slot ( into, passing_held ( shape ), shape.align ) : -1;

	for ( int32_t i = 0; place.first >= 0 && i < shape.count; i++ ) {

		if ( i >= place.kept ) {

			if ( used )
				ir_store ( into, ir_offset ( into, slot, shape.places [ i ] ), ir_load ( into, shape.words [ i ], ir_incoming ( into, ( i - place.kept ) * PASSING_WORD ) ) );

			continue;

		}

		into.parameters.push ( shape.words [ i ] );

		int32_t value = ir_parameter ( into, place.first + i );

		if ( !copied )
			return shape.words [ 0 ] != word ? ir_add ( into, ir_op::BITS, word, value ) : value;

		if ( used )
			ir_store ( into, ir_offset ( into, slot, shape.places [ i ] ), value );

	}

	if ( slot >= 0 && !given.addressed )
		return ir_load ( into, word, slot );

	return slot;

}

void code::passing_give ( translation& t, passing_call& call, const passed_shape& given, int32_t value ) {

	const passed_shape shape = passing_opens ( call.state ) ? arm_passing_open_value ( t, given, value ) : given;
	passed_place place = passing_place ( call.state, shape );
	bool copied = shape.addressed && shape.kind != passed_kind::ADDRESS;

	if ( shape.kind == passed_kind::STACK ) {

		call.stacked.push ( { place.stack, value, shape.addressed ? shape.size : 0 } );

		return;

	}

	if ( place.skipped )
		call.values.push ( lower_constant ( t, ir_type::I64, 0 ) );

	for ( int32_t i = 0; i < shape.count; i++ ) {

		int32_t word = value;

		if ( copied )
			word = lower_load ( t, shape.words [ i ], lower_offset ( t, value, shape.places [ i ] ) );
		else if ( shape.widened != ir_op::NOP )
			word = lower_add ( t, shape.widened, ir_type::I32, value );

		if ( place.first >= 0 && i < place.kept )
			call.values.push ( word );
		else if ( place.first >= 0 )
			call.stacked.push ( { ( i - place.kept ) * PASSING_WORD, word, 0 } );
		else
			call.stacked.push ( { place.stack + ( copied ? shape.places [ i ] : 0 ), word, 0 } );

	}

}

void code::passing_finish ( translation& t, passing_call& call ) {

	ir_function* into = lower_function ( t );
	int64_t total = ( call.state.stack + PASSING_STACK_ALIGN - 1 ) / PASSING_STACK_ALIGN * PASSING_STACK_ALIGN;

	if ( !into )
		return;

	for ( const passed_stack& one : call.stacked ) {

		int32_t to = ir_outgoing ( *into, one.offset, total );

		if ( one.size > 0 )
			lower_copy ( t, to, one.value, one.size );
		else
			lower_store ( t, to, one.value );

	}

}

void code::passing_insert ( translation& t, int32_t at, bool placed ) {

	emission& here = t.emissions [ t.emit ];
	ir_function& into = t.module.functions [ here.ir ];
	const stock::list < passed_shape > before = here.shapes;
	passing_state old_state;
	passing_state new_state;
	stock::list < passed_place > from;
	stock::list < passed_place > to;
	int32_t values = into.values.count ( );
	int32_t returned = -1;

	old_state.system = here.passed.system;
	old_state.processor = here.passed.processor;
	new_state.system = here.passed.system;
	new_state.processor = here.passed.processor;
	old_state.open = here.passed.open;
	new_state.open = here.passed.open;

	passed_shape result;

	if ( placed )
		result.kind = passed_kind::RESULT;

	here.shapes.insert ( at, result );
	into.returning |= placed ? IR_PLACED : 0;
	into.parameters.clear ( );

	for ( int32_t i = 0; i < here.shapes.count ( ); i++ ) {

		const passed_shape& shape = here.shapes [ i ];
		passed_place place = passing_place ( new_state, shape );

		if ( place.skipped )
			into.parameters.push ( ir_type::I64 );

		for ( int32_t k = 0; place.first >= 0 && k < shape.count; k++ )
			into.parameters.push ( shape.words [ k ] );

		if ( i == at )
			returned = place.first;
		else
			to.push ( place );

	}

	for ( const passed_shape& shape : before )
		from.push ( passing_place ( old_state, shape ) );

	here.passed = new_state;

	for ( int32_t v = 0; v < values; v++ ) {

		const ir_op op = into.values [ v ].op;
		int64_t number = into.values [ v ].number;

		for ( int32_t i = 0; i < from.count ( ) && ( op == ir_op::PARAMETER || op == ir_op::INCOMING ); i++ ) {

			int64_t first = op == ir_op::PARAMETER ? from [ i ].first : from [ i ].stack;
			int64_t length = op == ir_op::PARAMETER ? before [ i ].count : passing_room ( before [ i ].size );

			if ( first < 0 || number < first || number >= first + length )
				continue;

			if ( op == ir_op::INCOMING ) {

				into.values [ v ].number += to [ i ].stack - first;

			} else if ( to [ i ].first >= 0 ) {

				into.values [ v ].number = to [ i ].first + number - first;

			} else {

				int32_t address = ir_incoming ( into, to [ i ].stack + before [ i ].places [ number - first ] );

				into.values [ v ].op = ir_op::LOAD;
				into.values [ v ].number = 0;
				into.values [ v ].a = address;
				into.values [ v ].block = into.entry;
				into.blocks [ into.entry ].code.insert ( 0, v );

			}

			break;

		}

	}

	here.sret = ir_parameter ( into, returned );

}