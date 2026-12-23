#include "code/compile/front/expressions/rooms/rooms.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"

code::operand code::rooms ( translation& t, const supplied_function& called, int32_t place ) {

	operand size = convert_to ( t, expressions_assignment ( t ), types_builtin ( type_kind::ULLONG ), place, false );
	operand align;

	if ( expressions_is_bad ( size ) )
		return size;

	if ( called.kind == supplied_kind::ROOM_ALIGNED && ( !read_expect ( t, "," ) || !expressions_constant ( t, align ) ) )
		return expressions_bad ( );

	if ( align.number > 128 ) {

		read_problem ( t, place, "memory on the stack is aligned to 16 bytes at most" );

		return expressions_bad ( );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );

	if ( size.kind == operand_kind::CONSTANT && static_cast < uint64_t > ( size.number ) <= ROOMS_PAGE - 16 ) {

		made.value = lower_add ( t, ir_op::TAKE_STACK, ir_type::I64, lower_constant ( t, ir_type::I64, ( size.number + 15 ) & -16 ) );

		return made;

	}

	int32_t rounded = lower_add ( t, ir_op::ADD, ir_type::I64, convert_materialize ( t, size ), lower_constant ( t, ir_type::I64, 15 ) );

	made.value = rooms_take ( t, lower_add ( t, ir_op::AND, ir_type::I64, rounded, lower_constant ( t, ir_type::I64, -16 ) ) );

	return made;

}

int32_t code::rooms_take ( translation& t, int32_t size ) {

	int32_t page = lower_constant ( t, ir_type::I64, ROOMS_PAGE );
	int32_t rest = lower_slot ( t, 8, 8 );
	int32_t ask = lower_block ( t );
	int32_t more = lower_block ( t );
	int32_t last = lower_block ( t );

	lower_store ( t, rest, size );
	lower_jump ( t, ask );
	lower_enter ( t, ask );
	lower_branch ( t, lower_add ( t, ir_op::GE_U, ir_type::B, lower_load ( t, ir_type::I64, rest ), page ), more, last );
	lower_enter ( t, more );
	lower_add ( t, ir_op::TAKE_STACK, ir_type::I64, page );
	lower_store ( t, rest, lower_add ( t, ir_op::SUB, ir_type::I64, lower_load ( t, ir_type::I64, rest ), page ) );
	lower_jump ( t, ask );
	lower_enter ( t, last );

	return lower_add ( t, ir_op::TAKE_STACK, ir_type::I64, lower_load ( t, ir_type::I64, rest ) );

}

void code::rooms_finish ( translation& t ) {

	bool takes = false;
	bool lifts = false;

	for ( const ir_instruction& one : lower_function ( t )->values ) {

		takes = takes || one.op == ir_op::TAKE_STACK;
		lifts = lifts || ( one.op == ir_op::SET_STACK && one.a < 0 );

	}

	if ( takes && lifts )
		read_problem ( t, t.at, "on Windows a function that takes memory from the stack with alloca cannot catch exceptions" );

}