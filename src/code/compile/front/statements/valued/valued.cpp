#include "code/compile/front/statements/valued/valued.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/types/types.h"

code::operand code::statements_valued ( translation& t ) {

	int32_t place = t.at;
	operand made;

	if ( t.emit < 0 ) {

		read_problem ( t, place, "a block inside an expression needs a function around it" );
		read_skip_balanced ( t );

		return expressions_bad ( );

	}

	int32_t saved = t.current;
	bool angle = t.in_angle;

	made.type = types_builtin ( type_kind::VOID );
	t.at += 2;
	t.in_angle = false;
	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );
	statements_block_labels ( t );

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t before = t.at;

		if ( statements_ends_in_value ( t ) )
			made = statements_value ( t );
		else
			statements_one ( t );

		if ( t.at == before )
			t.at++;

	}

	cleanup_leave_scope ( t, t.current, true, t.at );
	t.current = saved;
	t.in_angle = angle;

	if ( made.fresh )
		cleanup_temporary ( t, made.value, made.type );

	return read_expect ( t, "}" ) && read_expect ( t, ")" ) ? made : expressions_bad ( );

}

bool code::statements_ends_in_value ( translation& t ) {

	const keyword others [ ] = { KEYWORD_IF, KEYWORD_WHILE, KEYWORD_DO, KEYWORD_FOR, KEYWORD_SWITCH, KEYWORD_CASE, KEYWORD_DEFAULT, KEYWORD_RETURN, KEYWORD_BREAK, KEYWORD_CONTINUE, KEYWORD_GOTO, KEYWORD_ASM, KEYWORD_TRY, KEYWORD_USING, KEYWORD_STATIC_ASSERT };
	const piece& first = read_peek ( t );
	int32_t end = t.at;

	if ( piece_mark ( first, "{" ) || piece_mark ( first, ";" ) || read_mark ( t, ":", 1 ) )
		return false;

	for ( keyword other : others )
		if ( first.kind == token_kind::NAME && first.name == other )
			return false;

	while ( end < t.token_count && !piece_mark ( t.tokens [ end ], ";" ) && !piece_mark ( t.tokens [ end ], "}" ) )
		end = piece_mark ( t.tokens [ end ], "(" ) || piece_mark ( t.tokens [ end ], "[" ) || piece_mark ( t.tokens [ end ], "{" ) ? read_close_of ( t, end ) + 1 : end + 1;

	return end + 1 < t.token_count && piece_mark ( t.tokens [ end ], ";" ) && piece_mark ( t.tokens [ end + 1 ], "}" ) && !statements_starts_declaration ( t );

}

code::operand code::statements_value ( translation& t ) {

	int32_t place = t.at;
	int32_t mark = cleanup_mark ( t );
	operand made = expressions_settled ( t, expressions_parse ( t ) );

	if ( types_is_record ( t.types, made.type ) && !expressions_is_bad ( made ) ) {

		init_place at;

		at.address = lower_slot ( t, scopes_size ( t, made.type ), scopes_align ( t, made.type ) );
		initialize_from ( t, at, types_unqualified ( t.types, made.type ), made, place );
		made.kind = operand_kind::ADDRESS;
		made.type = types_unqualified ( t.types, made.type );
		made.value = at.address;
		made.global = -1;
		made.lvalue = false;
		made.fresh = true;

	} else if ( types_kind ( t.types, made.type ) != type_kind::VOID ) {

		made = convert_value ( t, made );

	}

	cleanup_flush ( t, mark, place );
	read_expect ( t, ";" );

	return made;

}