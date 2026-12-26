#include "code/compile/front/statements/loops/loops.h"
#include "code/compile/front/declarations/spaces/spaces.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/statements/conditions/conditions.h"
#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

void code::statements_loop_body ( translation& t, int32_t exit, int32_t step ) {

	if ( t.emit < 0 ) {

		statements_one ( t );

		return;

	}

	int32_t depth = cleanup_depth ( t );

	statements_loop_body_at ( t, exit, step, depth, depth );

}

void code::statements_loop_body_at ( translation& t, int32_t exit, int32_t step, int32_t break_depth, int32_t continue_depth ) {

	if ( t.emit < 0 ) {

		statements_one ( t );

		return;

	}

	t.emissions [ t.emit ].breaks.push ( exit );
	t.emissions [ t.emit ].continues.push ( step );
	t.emissions [ t.emit ].break_depths.push ( break_depth );
	t.emissions [ t.emit ].continue_depths.push ( continue_depth );
	statements_one ( t );
	t.emissions [ t.emit ].breaks.pop ( );
	t.emissions [ t.emit ].continues.pop ( );
	t.emissions [ t.emit ].break_depths.pop ( );
	t.emissions [ t.emit ].continue_depths.pop ( );

}

void code::statements_while ( translation& t ) {

	t.at++;

	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t exit = lower_block ( t );

	lower_jump ( t, head );
	lower_enter ( t, head );

	int32_t value = -1;
	int32_t known = -1;
	int32_t saved = t.current;
	int32_t before = cleanup_depth ( t );

	if ( !statements_condition ( t, value, known ) ) {

		statements_one ( t );
		t.current = saved;

		return;

	}

	if ( known >= 0 )
		lower_jump ( t, known ? body : exit );
	else
		lower_branch ( t, value, body, exit );

	bool discard = t.discard;

	t.discard = discard || ( known == 0 && !statements_entered ( t ) );
	lower_enter ( t, body );
	statements_loop_body_at ( t, exit, head, cleanup_depth ( t ), before );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, false, t.at );

	lower_jump ( t, head );
	t.discard = discard;
	lower_enter ( t, exit );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, true, t.at );

	t.current = saved;

}

void code::statements_do ( translation& t ) {

	t.at++;

	int32_t body = lower_block ( t );
	int32_t test = lower_block ( t );
	int32_t exit = lower_block ( t );

	lower_jump ( t, body );
	lower_enter ( t, body );
	statements_loop_body ( t, exit, test );
	lower_jump ( t, test );
	lower_enter ( t, test );
	lower_at ( t, t.at );

	if ( !read_take ( t, KEYWORD_WHILE ) ) {

		read_problem ( t, t.at, "expected while after the body of do" );
		read_skip_statement ( t );

		return;

	}

	int32_t value = -1;
	int32_t known = -1;
	int32_t saved = t.current;

	if ( statements_condition ( t, value, known ) ) {

		if ( known >= 0 )
			lower_jump ( t, known ? body : exit );
		else
			lower_branch ( t, value, body, exit );

	}

	t.current = saved;
	read_expect ( t, ";" );
	lower_enter ( t, exit );

}

void code::statements_for ( translation& t ) {

	t.at++;

	if ( !read_mark ( t, "(" ) ) {

		read_expect ( t, "(" );
		read_skip_statement ( t );

		return;

	}

	int32_t open = t.at;
	int32_t close = read_close_of ( t, open );
	int32_t colon = -1;
	int32_t start = open + 1;

	for ( int32_t at = start; at < close; at++ ) {

		const piece& one = t.tokens [ at ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ) {

			at = read_close_of ( t, at );

			continue;

		}

		if ( piece_mark ( one, ";" ) && start == open + 1 ) {

			start = at + 1;
			continue;

		}

		if ( piece_mark ( one, ";" ) || piece_mark ( one, "?" ) )
			break;

		if ( piece_mark ( one, ":" ) ) {

			colon = at;

			break;

		}

	}

	int32_t saved = t.current;

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	t.at = open + 1;

	if ( ( colon < 0 || start > t.at ) && !read_take_mark ( t, ";" ) ) {

		if ( read_is ( t, KEYWORD_USING ) )
			declarations_using ( t );
		else if ( statements_starts_declaration ( t ) )
			statements_declaration ( t );
		else {

			statements_expression ( t );
			read_expect ( t, ";" );

		}

	}

	if ( colon >= 0 ) {

		statements_range_for ( t, start, colon, close );
		cleanup_leave_scope ( t, t.current, true, t.at );
		t.current = saved;

		return;

	}

	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t step = lower_block ( t );
	int32_t exit = lower_block ( t );
	int32_t whole = t.current;
	int32_t known = 1;

	lower_jump ( t, head );
	lower_enter ( t, head );

	if ( !read_mark ( t, ";" ) ) {

		int32_t place = t.at;

		lower_at ( t, place );

		int32_t mark = cleanup_mark ( t );
		operand condition = statements_condition_value ( t, false, true );
		int32_t value = -1;

		known = -1;

		bool fine = convert_condition ( t, condition, place, value, known );

		cleanup_flush ( t, mark, place );

		if ( fine && known < 0 )
			lower_branch ( t, value, body, exit );

	}

	if ( known >= 0 )
		lower_jump ( t, known ? body : exit );

	read_expect ( t, ";" );

	int32_t step_first = t.at;

	t.at = close + 1;

	bool discard = t.discard;

	t.discard = discard || ( known == 0 && !statements_entered ( t ) );
	lower_enter ( t, body );
	statements_loop_body ( t, exit, step );
	lower_jump ( t, step );
	lower_enter ( t, step );

	int32_t after = t.at;

	t.at = step_first;
	lower_at ( t, step_first );

	if ( t.at < close )
		statements_expression ( t );

	if ( t.at != close )
		read_problem ( t, t.at, "expected ) after the step of for" );

	t.at = after;

	if ( t.current != whole )
		cleanup_leave_scope ( t, t.current, false, t.at );

	lower_jump ( t, head );
	t.discard = discard;
	lower_enter ( t, exit );

	if ( t.current != whole )
		cleanup_leave_scope ( t, t.current, true, t.at );

	cleanup_leave_scope ( t, whole, true, t.at );
	t.current = saved;

}

bool code::statements_range_ends ( translation& t, const operand& range, int32_t place, operand& first, operand& last ) {

	const char* const words [ 2 ] = { "begin", "end" };
	int32_t members = t.records [ types_at ( t.types, types_unqualified ( t.types, range.type ) ).entity ].members;
	int32_t found [ 2 ];
	operand made [ 2 ];

	for ( int32_t i = 0; i < 2; i++ )
		found [ i ] = scopes_find_here ( t, members, names_intern ( t.names, words [ i ] ) );

	bool own = found [ 0 ] >= 0 && found [ 1 ] >= 0;

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::list < operand > arguments;
		operand callee;

		callee.kind = operand_kind::OVERLOADS;
		callee.type = types_builtin ( type_kind::VOID );

		if ( own ) {

			callee.symbol = found [ i ];
			callee.object = range.value;
			callee.object_type = range.type;

		} else {

			overload_set beside;

			callee.symbol = -1;
			callee.name = names_intern ( t.names, words [ i ] );
			arguments.push ( range );
			overloads_gather_associated ( t, callee, arguments.data ( ), 1, place, beside );

			if ( beside.considered == 0 ) {

				read_problem ( t, place, "a range for needs begin and end, both in this class or both as functions beside it" );

				return false;

			}

		}

		made [ i ] = calls_invoke ( t, callee, arguments, place );

		if ( expressions_is_bad ( made [ i ] ) )
			return false;

	}

	first = made [ 0 ];
	last = made [ 1 ];

	return true;

}

void code::statements_range_for ( translation& t, int32_t declaration, int32_t colon, int32_t close ) {

	int32_t place = colon;

	if ( t.emit >= 0 )
		t.emissions [ t.emit ].guarded++;

	t.at = colon + 1;

	int32_t mark = cleanup_mark ( t );
	operand range = read_mark ( t, "{" ) ? lists_operand ( t, lists_of ( t, t.at ), true, place ) : expressions_parse ( t );

	if ( t.at != close )
		read_problem ( t, t.at, "expected ) after the range of for" );

	t.at = close + 1;

	if ( expressions_is_bad ( range ) ) {

		statements_one ( t );

		return;

	}

	const type_entry shape = types_at ( t.types, types_unqualified ( t.types, range.type ) );

	if ( shape.kind == type_kind::RECORD && !scopes_complete ( t, range.type, place ) ) {

		statements_one ( t );

		return;

	}

	int32_t begin_variable = -1;
	int32_t end_variable = -1;
	bool pointers = false;

	if ( range.fresh )
		cleanup_keep ( t, range.value, types_unqualified ( t.types, range.type ) );

	cleanup_extend ( t, mark );

	if ( shape.kind == type_kind::ARRAY ) {

		operand first = convert_value ( t, range );
		operand last = expressions_arithmetic ( t, mark_of ( "+" ), first, convert_constant ( types_builtin ( type_kind::LLONG ), shape.length ), place );

		begin_variable = statements_adopt ( t, -1, first.type, first, place );
		end_variable = statements_adopt ( t, -1, last.type, last, place );
		pointers = true;

	} else if ( shape.kind == type_kind::RECORD ) {

		operand object = convert_address ( t, range );

		object.lvalue = true;
		object.fresh = false;

		operand first;
		operand last;

		if ( !statements_range_ends ( t, object, place, first, last ) ) {

			statements_one ( t );

			return;

		}

		if ( !types_is_record ( t.types, first.type ) ) {

			first = convert_value ( t, first );
			last = convert_value ( t, last );

		}

		pointers = types_is_pointer ( t.types, first.type );
		begin_variable = statements_adopt ( t, -1, types_unqualified ( t.types, first.type ), first, place );
		end_variable = statements_adopt ( t, -1, types_unqualified ( t.types, last.type ), last, place );

	} else {

		read_problem ( t, place, "a range for needs an array or a class with begin and end" );
		statements_one ( t );

		return;

	}

	cleanup_flush ( t, mark, place );

	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t step = lower_block ( t );
	int32_t exit = lower_block ( t );

	lower_jump ( t, head );
	lower_enter ( t, head );

	operand current = expressions_variable ( t, begin_variable, place );
	operand last = expressions_variable ( t, end_variable, place );
	operand differs;

	if ( pointers ) {

		differs = expressions_compare ( t, mark_of ( "!=" ), current, last, place );

	} else {

		operand pair [ 2 ] = { current, last };
		bool found = false;

		differs = expressions_overloaded ( t, mark_of ( "!=" ), pair, 2, place, found );

		if ( !found )
			read_problem ( t, place, "the iterator has no != operator" );

	}

	int32_t value = -1;
	int32_t known = -1;

	if ( expressions_is_bad ( differs ) || !convert_condition ( t, differs, place, value, known ) ) {

		statements_one ( t );

		return;

	}

	cleanup_flush ( t, mark, place );

	if ( known >= 0 )
		lower_jump ( t, known ? body : exit );
	else
		lower_branch ( t, value, body, exit );

	lower_enter ( t, body );

	int32_t saved = t.current;
	int32_t after = t.at;
	int32_t before = cleanup_depth ( t );

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	operand element = expressions_dereference ( t, expressions_variable ( t, begin_variable, place ), place );

	if ( !expressions_is_bad ( element ) )
		statements_declare_from ( t, declaration, element );

	cleanup_flush ( t, mark, place );
	t.at = after;
	statements_loop_body_at ( t, exit, step, before, before );
	cleanup_leave_scope ( t, t.current, true, t.at );
	t.current = saved;
	lower_jump ( t, step );
	lower_enter ( t, step );
	lower_at ( t, place );

	operand moving = expressions_variable ( t, begin_variable, place );

	expressions_increment ( t, moving, true, false, place );
	cleanup_flush ( t, mark, place );
	lower_jump ( t, head );
	lower_enter ( t, exit );

}