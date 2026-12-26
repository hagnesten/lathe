#include "code/compile/front/expressions/rest/rest.h"
#include "code/compile/front/arm_passing/arm_passing.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/passing/passing.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::expressions_rest_list ( translation& t, int32_t place ) {

	operand list = expressions_assignment ( t );
	bool linux = t.module.system == os::system_kind::LINUX;

	if ( linux && passing_is_arm ( t ) && list.kind == operand_kind::ADDRESS && types_is_record ( t.types, list.type ) )
		return list.value;

	if ( linux && list.kind == operand_kind::ADDRESS && types_kind ( t.types, list.type ) == type_kind::ARRAY )
		return list.value;

	if ( !linux && list.kind == operand_kind::ADDRESS && list.lvalue && types_is_pointer ( t.types, list.type ) )
		return list.value;

	operand pointer = convert_value ( t, list );

	if ( types_is_pointer ( t.types, pointer.type ) && ( linux ? types_is_record ( t.types, types_at ( t.types, pointer.type ).base ) : types_is_pointer ( t.types, types_at ( t.types, pointer.type ).base ) ) )
		return convert_materialize ( t, pointer );

	if ( !expressions_is_bad ( list ) )
		read_problem ( t, place, "this built-in function needs a va_list variable" );

	return -1;

}

code::operand code::expressions_rest_start ( translation& t, int32_t place ) {

	int32_t failures = t.errors + t.quiet_failures;
	int32_t list = expressions_rest_list ( t, place );
	operand made;

	if ( t.errors + t.quiet_failures != failures )
		return made;

	if ( read_take_mark ( t, "," ) && expressions_is_bad ( expressions_assignment ( t ) ) )
		return made;

	if ( t.emit < 0 || !types_at ( t.types, t.functions [ t.emissions [ t.emit ].function ].type ).variadic ) {

		read_problem ( t, place, "only a function whose parameters end with ... can start a va_list" );

		return made;

	}

	made.type = types_builtin ( type_kind::VOID );

	int32_t saved = lower_add ( t, ir_op::REST_ADDRESS, ir_type::I64 );
	ir_function* into = lower_function ( t );

	if ( t.module.system == os::system_kind::WINDOWS ) {

		if ( passing_is_arm ( t ) )
			saved = lower_offset ( t, saved, t.emissions [ t.emit ].passed.integers * PASSING_WORD + t.emissions [ t.emit ].passed.stack );

		lower_store ( t, list, saved );

		return made;

	}

	if ( !into )
		return made;

	if ( passing_is_arm ( t ) ) {

		arm_passing_rest_start ( t, list, saved );

		return made;

	}

	const passing_state named = t.emissions [ t.emit ].passed;

	lower_store ( t, lower_offset ( t, list, REST_INTEGERS ), lower_constant ( t, ir_type::I32, named.integers * PASSING_WORD ) );
	lower_store ( t, lower_offset ( t, list, REST_FLOATS ), lower_constant ( t, ir_type::I32, PASSING_INTEGERS * PASSING_WORD + named.floats * REST_FLOAT_STEP ) );
	lower_store ( t, lower_offset ( t, list, REST_STACKED ), ir_incoming ( *into, named.stack ) );
	lower_store ( t, lower_offset ( t, list, REST_SAVED ), saved );

	return made;

}

code::operand code::expressions_rest_next ( translation& t, int32_t place ) {

	int32_t list = expressions_rest_list ( t, place );
	int32_t type = read_expect ( t, "," ) ? declarations_type_id ( t ) : 0;
	operand made;

	if ( type == 0 || !scopes_complete ( t, type, place ) )
		return made;

	passed_shape shape = passing_shape ( t, type );
	int32_t here = expressions_rest_here ( t, list, shape );

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = type;
	made.value = shape.kind == passed_kind::ADDRESS ? lower_load ( t, ir_type::I64, here ) : here;

	return made;

}

int32_t code::expressions_rest_here ( translation& t, int32_t list, const passed_shape& shape ) {

	if ( t.module.system == os::system_kind::WINDOWS && passing_is_arm ( t ) )
		return arm_passing_rest_next ( t, list, shape );

	if ( t.module.system == os::system_kind::WINDOWS ) {

		int32_t here = lower_load ( t, ir_type::I64, list );

		lower_store ( t, list, lower_offset ( t, here, PASSING_WORD ) );

		return here;

	}

	if ( passing_is_arm ( t ) )
		return arm_passing_rest_here ( t, list, shape );

	if ( shape.kind == passed_kind::NOTHING )
		return lower_slot ( t, PASSING_WORD, shape.align );

	if ( shape.kind == passed_kind::STACK )
		return expressions_rest_stacked ( t, list, shape );

	int32_t floats = 0;

	for ( int32_t i = 0; i < shape.count; i++ )
		if ( passing_floats ( shape.words [ i ] ) )
			floats++;

	int32_t integers = shape.count - floats;
	int32_t saved = lower_block ( t );
	int32_t stacked = lower_block ( t );
	int32_t after = lower_block ( t );

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t count = i == 0 ? integers : floats;

		if ( count == 0 )
			continue;

		int32_t most = i == 0 ? ( PASSING_INTEGERS - count ) * PASSING_WORD : PASSING_INTEGERS * PASSING_WORD + ( PASSING_FLOATS - count ) * REST_FLOAT_STEP;
		int32_t used = lower_load ( t, ir_type::I32, lower_offset ( t, list, i == 0 ? REST_INTEGERS : REST_FLOATS ) );
		int32_t next = i == 0 && floats > 0 ? lower_block ( t ) : saved;

		lower_branch ( t, lower_add ( t, ir_op::LE_U, ir_type::B, used, lower_constant ( t, ir_type::I32, most ) ), next, stacked );
		lower_enter ( t, next );

	}

	int32_t taken = expressions_rest_taken ( t, list, shape );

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

int32_t code::expressions_rest_taken ( translation& t, int32_t list, const passed_shape& shape ) {

	int32_t area = lower_load ( t, ir_type::I64, lower_offset ( t, list, REST_SAVED ) );
	int32_t slot = lower_slot ( t, PASSING_MOST_BYTES, PASSING_STACK_ALIGN );

	for ( int32_t i = 0; i < shape.count; i++ ) {

		bool floating = passing_floats ( shape.words [ i ] );
		int32_t counter = lower_offset ( t, list, floating ? REST_FLOATS : REST_INTEGERS );
		int32_t used = lower_load ( t, ir_type::I32, counter );
		int32_t from = lower_add ( t, ir_op::ADD, ir_type::I64, area, lower_add ( t, ir_op::EXTEND_U, ir_type::I64, used ) );
		int32_t to = lower_offset ( t, slot, shape.places [ i ] );

		lower_store ( t, to, lower_load ( t, shape.words [ i ], from ) );
		lower_store ( t, counter, lower_add ( t, ir_op::ADD, ir_type::I32, used, lower_constant ( t, ir_type::I32, floating ? REST_FLOAT_STEP : PASSING_WORD ) ) );

	}

	return slot;

}

int32_t code::expressions_rest_stacked ( translation& t, int32_t list, const passed_shape& shape ) {

	int32_t place = lower_offset ( t, list, passing_is_arm ( t ) ? ARM_REST_STACKED : REST_STACKED );
	int32_t here = lower_load ( t, ir_type::I64, place );

	if ( shape.align > PASSING_WORD )
		here = lower_add ( t, ir_op::AND, ir_type::I64, lower_offset ( t, here, shape.align - 1 ), lower_constant ( t, ir_type::I64, -shape.align ) );

	lower_store ( t, place, lower_offset ( t, here, shape.kind == passed_kind::ADDRESS ? PASSING_WORD : passing_room ( shape.size ) ) );

	return here;

}

code::operand code::expressions_rest_copy ( translation& t, int32_t place ) {

	int32_t to = expressions_rest_list ( t, place );
	int32_t from = read_expect ( t, "," ) ? expressions_rest_list ( t, place ) : -1;
	operand made;

	if ( t.module.system == os::system_kind::LINUX )
		lower_copy ( t, to, from, passing_is_arm ( t ) ? ARM_REST_LIST : REST_LIST );
	else
		lower_store ( t, to, lower_load ( t, ir_type::I64, from ) );

	made.type = types_builtin ( type_kind::VOID );

	return made;

}