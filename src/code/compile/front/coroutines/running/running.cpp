#include "code/compile/front/coroutines/running/running.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"

int32_t code::running_begin ( translation& t, const char* name ) {

	int32_t ir = t.module.functions.count ( );
	int32_t symbol = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::FUNCTION );
	ir_function& made = t.module.functions.emplace ( );
	ir_symbol& one = t.module.symbols [ symbol ];

	one.function = ir;
	one.defined = true;
	one.shared = true;
	one.firm = true;
	made.symbol = symbol;
	made.parameters.push ( ir_type::I64 );
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );

	return ir;

}

int32_t code::running_resume ( translation& t ) {

	const char* name = "(resume a coroutine)";
	int32_t found = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( found >= 0 )
		return found;

	ir_function& made = t.module.functions [ running_begin ( t, name ) ];
	int32_t given = ir_parameter ( made, 0 );
	int32_t none = ir_constant ( made, ir_type::I64, 0 );
	int32_t head = ir_block_add ( made );
	int32_t passes = ir_block_add ( made );
	int32_t other = ir_block_add ( made );
	int32_t done = ir_block_add ( made );

	ir_jump ( made, head );
	ir_block_enter ( made, head );

	int32_t handle = ir_phi ( made, ir_type::I64 );
	int32_t values [ 2 ] = { handle, ir_constant ( made, ir_type::I32, 0 ) };
	int32_t next = ir_call ( made, ir_type::I64, ir_load ( made, ir_type::I64, ir_offset ( made, handle, RUNNING_FRAME_BODY ) ), -1, values, 2 );

	ir_phi_add ( made, handle, made.entry, given );
	ir_phi_add ( made, handle, passes, next );
	ir_branch ( made, ir_add ( made, ir_op::NE, ir_type::B, next, none ), passes, done );
	ir_block_enter ( made, passes );

	int32_t resumes = ir_load ( made, ir_type::I64, next );

	ir_branch ( made, ir_add ( made, ir_op::EQ, ir_type::B, resumes, ir_symbol_address ( made, made.symbol ) ), head, other );
	ir_block_enter ( made, other );
	ir_call ( made, ir_type::NONE, resumes, -1, &next, 1 );
	ir_jump ( made, done );
	ir_block_enter ( made, done );
	ir_return ( made, -1 );

	return made.symbol;

}

int32_t code::running_destroy ( translation& t ) {

	const char* name = "(destroy a coroutine)";
	int32_t found = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( found >= 0 )
		return found;

	ir_function& made = t.module.functions [ running_begin ( t, name ) ];
	int32_t handle = ir_parameter ( made, 0 );
	int32_t values [ 2 ] = { handle, ir_constant ( made, ir_type::I32, 1 ) };

	ir_call ( made, ir_type::I64, ir_load ( made, ir_type::I64, ir_offset ( made, handle, RUNNING_FRAME_BODY ) ), -1, values, 2 );
	ir_return ( made, -1 );

	return made.symbol;

}

int32_t code::running_nothing ( translation& t ) {

	const char* name = "(no coroutine)";
	const char* frame = "(the frame of no coroutine)";
	int32_t found = ir_symbol_find ( t.module, frame, stock::length ( frame ) );

	if ( found >= 0 )
		return found;

	ir_function& made = t.module.functions [ running_begin ( t, name ) ];

	ir_return ( made, -1 );
	found = ir_symbol_add ( t.module, frame, stock::length ( frame ), ir_symbol_kind::DATA );

	ir_symbol& one = t.module.symbols [ found ];

	one.defined = true;
	one.shared = true;
	one.firm = true;
	one.align = 16;
	one.size = RUNNING_FRAME_PROMISE;
	one.bytes.fill ( RUNNING_FRAME_PROMISE, 0 );
	one.relocations.push ( { RUNNING_FRAME_RESUME, made.symbol } );
	one.relocations.push ( { RUNNING_FRAME_DESTROY, made.symbol } );

	return found;

}

code::operand code::running_supplied ( translation& t, supplied_kind kind, int32_t place ) {

	int32_t pointer = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );

	if ( kind == supplied_kind::COROUTINE_NOTHING )
		return dynamic_value ( pointer, lower_live ( t ) ? lower_symbol ( t, running_nothing ( t ) ) : -1 );

	operand given = convert_to ( t, expressions_assignment ( t ), pointer, place, false );

	if ( expressions_is_bad ( given ) )
		return given;

	int32_t handle = convert_materialize ( t, given );
	operand made;

	made.type = types_builtin ( type_kind::VOID );
	made.place = place;

	if ( kind == supplied_kind::COROUTINE_PROMISE ) {

		operand align;
		operand back;

		if ( !read_expect ( t, "," ) || !expressions_constant ( t, align ) || !read_expect ( t, "," ) || !expressions_constant ( t, back ) )
			return expressions_bad ( );

		return dynamic_value ( pointer, lower_offset ( t, handle, back.number != 0 ? -RUNNING_FRAME_PROMISE : RUNNING_FRAME_PROMISE ) );

	}

	if ( kind == supplied_kind::COROUTINE_DONE ) {

		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::BOOL );
		made.condition = true;
		made.value = lower_add ( t, ir_op::EQ, ir_type::B, lower_load ( t, ir_type::I64, handle ), lower_constant ( t, ir_type::I64, 0 ) );

		return made;

	}

	int32_t called = lower_load ( t, ir_type::I64, lower_offset ( t, handle, kind == supplied_kind::COROUTINE_RESUME ? RUNNING_FRAME_RESUME : RUNNING_FRAME_DESTROY ) );

	pads_guard ( t, lower_call ( t, ir_type::NONE, called, -1, &handle, 1 ) );

	return made;

}