#include "code/compile/front/exceptions/guards/guards.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/coroutines/finding/finding.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/types/types.h"

bool code::guards_written ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	for ( int32_t at = one.body_first; at >= 0 && at < one.body_end; at++ )
		if ( t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name == KEYWORD_GUARDED )
			return true;

	return false;

}

void code::guards_check ( translation& t, int32_t place ) {

	emission& here = t.emissions [ t.emit ];
	bool destroys = !here.temporaries.empty ( );

	for ( const cleanup_entry& one : here.cleanups )
		destroys = destroys || ( one.kind != cleanup_kind::FINALLY && one.kind != cleanup_kind::FINISHING );

	if ( destroys )
		read_problem ( t, place, "with -fexceptions, a function with __try cannot hold objects that need a destructor" );

}

void code::guards_statement ( translation& t ) {

	int32_t place = t.at++;
	bool linux = t.module.system == os::system_kind::LINUX;

	if ( linux || coroutines_inside ( t ) )
		read_problem ( t, place, linux ? "__try works only in programs for Windows" : "a function that suspends cannot hold __try" );

	int32_t next = read_mark ( t, "{" ) ? read_close_of ( t, t.at ) + 1 : t.token_count;
	bool finally = next < t.token_count && t.tokens [ next ].kind == token_kind::NAME && t.tokens [ next ].name == KEYWORD_FINALLY;
	int32_t index = t.emissions [ t.emit ].guards.count ( );

	guards_open ( t, index );

	int32_t pad = guards_pad ( t );
	int32_t body = finally ? -1 : guards_pad ( t );

	if ( ir_function* into = lower_function ( t ) )
		into->guards.push ( { t.emissions [ t.emit ].guard, finally ? -1 : into->pads.count ( ) - 2, into->pads.count ( ) - 1 } );

	if ( finally ) {

		cleanup_entry held;

		held.kind = cleanup_kind::FINALLY;
		held.address = t.emissions [ t.emit ].guards [ index ].state;
		held.extra = index;
		held.scope = t.current;
		t.emissions [ t.emit ].cleanups.push ( held );

	} else {

		t.emissions [ t.emit ].guards [ index ].body = body;

	}

	guards_body ( t, index );
	t.emissions [ t.emit ].cleanups.cut ( t.emissions [ t.emit ].guards [ index ].depth );

	if ( read_take ( t, KEYWORD_FINALLY ) )
		guards_finally ( t, index, pad );
	else if ( read_take ( t, KEYWORD_EXCEPT ) )
		guards_except ( t, index, pad );
	else
		read_problem ( t, t.at, "__try needs __except or __finally after its block" );

	lower_enter ( t, t.emissions [ t.emit ].guards [ index ].after );

}

void code::guards_open ( translation& t, int32_t index ) {

	guard_entry made;

	made.parent = t.emissions [ t.emit ].guard;
	made.around = t.emissions [ t.emit ].finishing;
	made.depth = cleanup_depth ( t );
	made.leave = lower_block ( t );
	made.body = lower_block ( t );
	made.choose = lower_block ( t );
	made.after = lower_block ( t );
	made.code = lower_slot ( t, 4, 4 );
	made.state = lower_slot ( t, 4, 4 );
	made.back = lower_slot ( t, 8, 8 );
	made.stack = lower_slot ( t, 8, 8 );
	t.emissions [ t.emit ].guards.push ( made );

	if ( !lower_live ( t ) || t.module.system == os::system_kind::LINUX )
		return;

	if ( lower_function ( t )->exception_slot < 0 ) {

		int32_t handler = support_function ( t, SUPPORT_GUARD );
		int32_t slot = lower_slot ( t, SUPPORT_LANDING_SIZE, 16 );

		lower_volatile ( t, slot );
		lower_function ( t )->exception_slot = slot;
		lower_function ( t )->handler = handler;
		lower_function ( t )->pinned = true;

	}

}

int32_t code::guards_pad ( translation& t ) {

	ir_function* into = lower_function ( t );

	if ( !into )
		return -1;

	int32_t pad = ir_block_add ( *into );
	int32_t next = ir_block_add ( *into );
	int32_t told = ir_add ( *into, ir_op::GUARD, ir_type::NONE );
	ir_pad made;

	into->values [ told ].flags |= IR_INVOKE;
	into->values [ told ].extra = pad;
	made.block = pad;
	into->pads.push ( made );
	ir_jump ( *into, next );
	lower_enter ( t, next );

	return pad;

}

void code::guards_body ( translation& t, int32_t index ) {

	int32_t start = lower_block ( t );
	int32_t leave = t.emissions [ t.emit ].guards [ index ].leave;

	lower_jump ( t, start );
	t.emissions [ t.emit ].guard = index;
	lower_enter ( t, start );
	statements_block ( t );

	if ( lower_open ( t ) )
		lower_jump ( t, leave );

	t.emissions [ t.emit ].guard = t.emissions [ t.emit ].guards [ index ].parent;
	lower_enter ( t, leave );

}

void code::guards_except ( translation& t, int32_t index, int32_t filter ) {

	const guard_entry one = t.emissions [ t.emit ].guards [ index ];
	int32_t before = t.emissions [ t.emit ].held;
	int32_t mark = cleanup_mark ( t );
	int32_t place = t.at;

	lower_jump ( t, one.after );
	t.emissions [ t.emit ].held = index;
	t.emissions [ t.emit ].filtering = true;

	if ( lower_live ( t ) ) {

		pads_enter ( t, filter );
		lower_store ( t, one.code, lower_load ( t, ir_type::I32, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_CODE ) ) );

	}

	read_expect ( t, "(" );

	operand asked = expressions_parse ( t );
	operand value = expressions_is_bad ( asked ) ? asked : convert_to ( t, asked, types_builtin ( type_kind::INT ), place, false );

	read_expect ( t, ")" );

	if ( !expressions_is_bad ( value ) && lower_live ( t ) ) {

		lower_store ( t, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_CHOICE ), convert_materialize ( t, value ) );
		cleanup_flush ( t, mark, place );
		guards_back ( t, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_BACK ) );

	}

	t.emissions [ t.emit ].filtering = false;
	lower_enter ( t, one.body );
	guards_lift_stack ( t, index );
	statements_block ( t );
	t.emissions [ t.emit ].held = before;

	if ( lower_open ( t ) )
		lower_jump ( t, one.after );

}

void code::guards_finally ( translation& t, int32_t index, int32_t landing ) {

	const guard_entry one = t.emissions [ t.emit ].guards [ index ];
	cleanup_entry held;

	guards_go ( t, index, 0, one.after );

	if ( lower_live ( t ) ) {

		pads_enter ( t, landing );
		lower_store ( t, one.back, lower_load ( t, ir_type::I64, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_BACK ) ) );
		guards_go ( t, index, GUARDS_UNWINDING, one.body );

	}

	held.kind = cleanup_kind::FINISHING;
	held.extra = index;
	held.scope = t.current;
	t.emissions [ t.emit ].cleanups.push ( held );
	t.emissions [ t.emit ].finishing = index;
	statements_block ( t );
	t.emissions [ t.emit ].finishing = one.around;
	t.emissions [ t.emit ].cleanups.cut ( one.depth );

	if ( lower_open ( t ) )
		lower_jump ( t, one.choose );

}

void code::guards_go ( translation& t, int32_t index, int32_t state, int32_t next ) {

	const guard_entry one = t.emissions [ t.emit ].guards [ index ];
	int32_t stack = -1;

	if ( state == GUARDS_UNWINDING )
		stack = lower_load ( t, ir_type::I64, lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_STACK ) );
	else if ( one.around >= 0 )
		stack = lower_load ( t, ir_type::I64, t.emissions [ t.emit ].guards [ one.around ].stack );
	else
		stack = lower_constant ( t, ir_type::I64, 0 );

	lower_store ( t, one.stack, stack );
	lower_store ( t, one.state, lower_constant ( t, ir_type::I32, state ) );
	lower_jump ( t, one.body );
	lower_enter ( t, next );

}

void code::guards_lift_stack ( translation& t, int32_t index ) {

	int32_t around = t.emissions [ t.emit ].guards [ index ].around;

	if ( around < 0 ) {

		lower_add ( t, ir_op::SET_STACK, ir_type::NONE );

		return;

	}

	int32_t stack = lower_load ( t, ir_type::I64, t.emissions [ t.emit ].guards [ around ].stack );
	int32_t called = lower_block ( t );
	int32_t reached = lower_block ( t );
	int32_t next = lower_block ( t );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, stack, lower_constant ( t, ir_type::I64, 0 ) ), reached, called );
	lower_enter ( t, called );
	lower_add ( t, ir_op::SET_STACK, ir_type::NONE, stack );
	lower_jump ( t, next );
	lower_enter ( t, reached );
	lower_add ( t, ir_op::SET_STACK, ir_type::NONE );
	lower_jump ( t, next );
	lower_enter ( t, next );

}

void code::guards_run ( translation& t, int32_t index ) {

	int32_t next = lower_block ( t );

	t.emissions [ t.emit ].guards [ index ].goes.push ( next );
	guards_go ( t, index, t.emissions [ t.emit ].guards [ index ].goes.count ( ), next );

}

void code::guards_leave ( translation& t ) {

	int32_t place = t.at++;
	int32_t index = t.emissions [ t.emit ].guard;

	if ( index < 0 ) {

		read_problem ( t, place, "__leave is not inside the block of a __try" );

	} else {

		const guard_entry one = t.emissions [ t.emit ].guards [ index ];
		const stock::list < cleanup_entry >& live = t.emissions [ t.emit ].cleanups;
		bool finally = one.depth < live.count ( ) && live [ one.depth ].kind == cleanup_kind::FINALLY && live [ one.depth ].extra == index;

		cleanup_unwind ( t, one.depth + ( finally ? 1 : 0 ), place );
		lower_jump ( t, one.leave );

	}

	read_expect ( t, ";" );

}

void code::guards_back ( translation& t, int32_t from ) {

	int32_t values [ 2 ] = { lower_load ( t, ir_type::I64, from ), lower_constant ( t, ir_type::I64, 0 ) };

	lower_call ( t, ir_type::NONE, -1, support_function ( t, SUPPORT_RESUME ), values, 2 );
	lower_add ( t, ir_op::TRAP, ir_type::NONE );

}

void code::guards_finish ( translation& t ) {

	if ( !lower_live ( t ) )
		return;

	for ( int32_t i = 0; i < t.emissions [ t.emit ].guards.count ( ); i++ ) {

		const guard_entry one = t.emissions [ t.emit ].guards [ i ];

		lower_enter ( t, one.choose );

		if ( lower_function ( t )->guards [ i ].filter >= 0 ) {

			lower_add ( t, ir_op::TRAP, ir_type::NONE );

			continue;

		}

		int32_t state = lower_load ( t, ir_type::I32, one.state );
		int32_t unwinding = lower_block ( t );

		for ( int32_t k = 0; k < one.goes.count ( ); k++ ) {

			int32_t next = lower_block ( t );

			lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, state, lower_constant ( t, ir_type::I32, k + 1 ) ), one.goes [ k ], next );
			lower_enter ( t, next );

		}

		lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, state, lower_constant ( t, ir_type::I32, 0 ) ), one.after, unwinding );
		lower_enter ( t, unwinding );
		guards_back ( t, one.back );

	}

}

code::operand code::guards_supplied ( translation& t, supplied_kind kind, int32_t place ) {

	const emission& here = t.emissions [ t.emit ];
	int32_t index = kind == supplied_kind::LEFT_EARLY ? here.finishing : here.held;
	const char* where = "this can only be asked in __except";
	operand made;

	if ( kind == supplied_kind::LEFT_EARLY )
		where = "this can only be asked in a __finally block";
	else if ( kind == supplied_kind::EXCEPTION_PLACE )
		where = "this can only be asked in the parentheses of __except";

	if ( index < 0 || ( kind == supplied_kind::EXCEPTION_PLACE && !here.filtering ) ) {

		read_problem ( t, place, where );

		return expressions_bad ( );

	}

	const guard_entry one = here.guards [ index ];

	made.kind = operand_kind::VALUE;

	if ( kind == supplied_kind::EXCEPTION_PLACE ) {

		made.type = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );
		made.value = lower_live ( t ) ? lower_offset ( t, pads_slot ( t ), SUPPORT_LANDING_THROWN ) : -1;

	} else if ( kind == supplied_kind::EXCEPTION_CODE ) {

		made.type = types_builtin ( type_kind::ULONG );
		made.value = lower_load ( t, ir_type::I32, one.code );

	} else {

		made.type = types_builtin ( type_kind::INT );
		made.value = lower_add ( t, ir_op::EXTEND_U, ir_type::I32, lower_add ( t, ir_op::NE, ir_type::B, lower_load ( t, ir_type::I32, one.state ), lower_constant ( t, ir_type::I32, 0 ) ) );

	}

	return made;

}