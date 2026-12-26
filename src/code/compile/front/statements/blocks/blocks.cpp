#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/exceptions/guards/guards.h"
#include "code/compile/front/exceptions/tries/tries.h"
#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/spaces/spaces.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/assembly/assembly.h"
#include "code/compile/front/statements/computed/computed.h"
#include "code/compile/front/statements/conditions/conditions.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/statements/loops/loops.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/coroutines/starting/starting.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"

void code::statements_block ( translation& t ) {

	if ( !read_expect ( t, "{" ) )
		return;

	int32_t saved = t.current;

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	statements_block_labels ( t );

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t before = t.at;

		statements_one ( t );

		if ( t.at == before )
			t.at++;

	}

	lower_at ( t, t.at );
	cleanup_leave_scope ( t, t.current, true, t.at );
	read_expect ( t, "}" );
	t.current = saved;

}

void code::statements_one ( translation& t ) {

	if ( !read_step ( t ) || !read_enter ( t ) ) {

		read_leave ( t );

		return;

	}

	int32_t first = t.at;

	read_skip_attributes ( t );

	int32_t place = t.at;
	int32_t homes = lower_homes ( t );
	bool declares = false;
	const piece& one = read_peek ( t );

	lower_at ( t, place );

	if ( assembly_naked ( t ) && !piece_mark ( one, ";" ) && one.name != KEYWORD_ASM ) {

		read_problem ( t, place, "a naked function holds only asm statements" );
		read_skip_statement ( t );

	} else if ( piece_mark ( one, "{" ) ) {

		statements_block ( t );

	} else if ( piece_mark ( one, ";" ) ) {

		t.at++;

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_IF ) {

		statements_if ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_WHILE ) {

		statements_while ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_DO ) {

		statements_do ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_FOR ) {

		statements_for ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_SWITCH ) {

		statements_switch ( t );

	} else if ( one.kind == token_kind::NAME && ( one.name == KEYWORD_CASE || one.name == KEYWORD_DEFAULT ) ) {

		statements_case ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_RETURN ) {

		statements_return ( t );

	} else if ( one.kind == token_kind::NAME && ( one.name == KEYWORD_BREAK || one.name == KEYWORD_CONTINUE ) ) {

		bool is_break = one.name == KEYWORD_BREAK;
		emission& here = t.emissions [ t.emit ];

		t.at++;

		if ( is_break ? here.breaks.empty ( ) : here.continues.empty ( ) ) {

			read_problem ( t, place, is_break ? "break is not inside a loop or a switch" : "continue is not inside a loop" );

		} else {

			int32_t target = is_break ? here.breaks.back ( ) : here.continues.back ( );
			int32_t depth = is_break ? here.break_depths.back ( ) : here.continue_depths.back ( );

			cleanup_unwind ( t, depth, place );
			lower_jump ( t, target );

		}

		read_expect ( t, ";" );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_GOTO ) {

		t.at++;

		int32_t target = t.at;
		bool computed = read_mark ( t, "*" );
		int32_t name = computed ? -1 : read_name ( t );

		if ( computed ) {

			computed_goto ( t );
			read_expect ( t, ";" );

		} else if ( name < 0 ) {

			read_problem ( t, target, "goto needs the name of a label" );
			read_skip_statement ( t );

		} else {

			statements_goto ( t, statements_label_name ( t, name ), target );
			read_expect ( t, ";" );

		}

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_ASM ) {

		assembly_statement ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_TRY ) {

		tries_statement ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_GUARDED ) {

		guards_statement ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_LEAVE ) {

		guards_leave ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_CO_RETURN ) {

		starting_co_return ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_STATIC_ASSERT ) {

		declarations_static_assert ( t );

	} else if ( one.kind == token_kind::NAME && ( one.name == KEYWORD_IF_EXISTS || one.name == KEYWORD_IF_NOT_EXISTS ) ) {

		declares = true;

		if ( declarations_if_exists ( t ) ) {

			while ( !read_end ( t ) && !read_mark ( t, "}" ) )
				statements_one ( t );

			read_expect ( t, "}" );

		}

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_USING ) {

		declarations_using ( t );

	} else if ( one.kind == token_kind::NAME && one.name == KEYWORD_NAMESPACE && read_mark ( t, "=", 2 ) ) {

		declarations_namespace ( t );

	} else if ( one.kind == token_kind::NAME && one.name >= KEYWORD_FINAL && read_mark ( t, ":", 1 ) && !read_mark ( t, "::", 1 ) ) {

		int32_t label = statements_label_name ( t, one.name );
		int32_t block = statements_label ( t, label, place, true );

		t.at += 2;
		lower_jump ( t, block );

		for ( int32_t i = 0; t.emit >= 0 && i < t.emissions [ t.emit ].gotos.count ( ); i++ ) {

			if ( t.emissions [ t.emit ].gotos [ i ].name != label )
				continue;

			pending_goto waiting = t.emissions [ t.emit ].gotos [ i ];

			t.emissions [ t.emit ].gotos.remove ( i-- );
			lower_enter ( t, waiting.block );
			cleanup_unwind_list ( t, waiting.live, statements_shared_depth ( waiting.live, t.emissions [ t.emit ].cleanups ), -1, place );
			lower_jump ( t, block );

		}

		lower_enter ( t, block );

		if ( t.emit >= 0 )
			for ( label_entry& made : t.emissions [ t.emit ].labels )
				if ( made.name == label )
					made.live = t.emissions [ t.emit ].cleanups;

	} else if ( statements_starts_declaration ( t ) ) {

		declares = true;
		t.at = first;
		statements_declaration ( t );

	} else {

		if ( !statements_expression ( t ) || !read_expect ( t, ";" ) )
			read_skip_statement ( t );

	}

	if ( !declares )
		lower_close_homes ( t, homes, place, t.at - 1 );

	read_leave ( t );

}

bool code::statements_wrapped_name ( const translation& t, int32_t open ) {

	const char* after [ 7 ] = { "(", "[", "=", "{", ";", ",", ":" };
	int32_t at = open + 1;

	while ( piece_mark ( t.tokens [ at ], "*" ) || piece_mark ( t.tokens [ at ], "&" ) || piece_mark ( t.tokens [ at ], "&&" ) || ( t.tokens [ at ].kind == token_kind::NAME && ( t.tokens [ at ].name == KEYWORD_CONST || t.tokens [ at ].name == KEYWORD_VOLATILE || t.tokens [ at ].name == KEYWORD_ATOMIC ) ) )
		at++;

	if ( at == open + 1 ) {

		const piece& past = t.tokens [ at + 2 ];

		return t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name >= KEYWORD_FINAL && piece_mark ( t.tokens [ at + 1 ], ")" ) && ( piece_mark ( past, ";" ) || piece_mark ( past, "=" ) || piece_mark ( past, "[" ) );

	}

	if ( t.tokens [ at ].kind == token_kind::NAME )
		at++;

	if ( !piece_mark ( t.tokens [ at ], ")" ) && !piece_mark ( t.tokens [ at ], "[" ) && !piece_mark ( t.tokens [ at ], "(" ) )
		return false;

	const piece& next = t.tokens [ read_close_of ( t, open ) + 1 ];

	for ( const char* mark : after )
		if ( piece_mark ( next, mark ) )
			return true;

	return false;

}

bool code::statements_expression ( translation& t ) {

	int32_t place = t.at;
	int32_t mark = cleanup_mark ( t );
	operand value = expressions_parse ( t );

	expressions_unused ( t, value );
	cleanup_flush ( t, mark, place );

	return !expressions_is_bad ( value );

}

bool code::statements_starts_declaration ( translation& t ) {

	const piece& one = read_peek ( t );

	if ( one.kind != token_kind::NAME && !piece_mark ( one, "::" ) )
		return false;

	bool dependent = read_is ( t, KEYWORD_TYPENAME );

	if ( !dependent && one.kind == token_kind::NAME && one.name >= 0 && one.name < KEYWORD_FINAL ) {

		bool opens = one.name == KEYWORD_STRUCT || one.name == KEYWORD_CLASS || one.name == KEYWORD_UNION || one.name == KEYWORD_ENUM;

		return ( opens || !read_mark ( t, "{", 1 ) ) && qualify_starts_type ( t );

	}

	if ( !dependent && abbreviated_constrained ( t ) >= 0 )
		return true;

	int32_t start = t.at;
	int32_t type = 0;

	t.at += dependent ? 1 : 0;

	if ( !qualify_type ( t, type ) ) {

		t.at = start;

		return dependent;

	}

	const piece& next = read_peek ( t );
	bool declaration = next.kind == token_kind::NAME || piece_mark ( next, "*" ) || piece_mark ( next, "&" ) || piece_mark ( next, "&&" );

	if ( piece_mark ( next, "(" ) )
		declaration = statements_wrapped_name ( t, t.at ) || read_is ( t, KEYWORD_STDCALL, 1 ) || read_is ( t, KEYWORD_CDECL, 1 ) || read_is ( t, KEYWORD_VECTORCALL, 1 ) || declarations_member_star ( t, t.at + 1 ) >= 0;

	t.at = start;

	return declaration;

}