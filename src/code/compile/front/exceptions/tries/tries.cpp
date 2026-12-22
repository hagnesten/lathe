#include "code/compile/front/exceptions/tries/tries.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/exceptions/thrown/thrown.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/types/types.h"

void code::tries_statement ( translation& t ) {

	int32_t index = tries_open ( t, t.at++ );

	statements_block ( t );
	tries_close ( t, index, false );

}

int32_t code::tries_open ( translation& t, int32_t place ) {

	stock::list < try_entry >& tries = t.emissions [ t.emit ].tries;

	if ( !t.exceptions )
		read_problem ( t, place, "try needs the option -fexceptions" );

	tries.emplace ( ).depth = cleanup_depth ( t );

	return tries.count ( ) - 1;

}

void code::tries_close ( translation& t, int32_t index, bool passes_on ) {

	int32_t after = lower_block ( t );

	cleanup_unwind ( t, t.emissions [ t.emit ].tries [ index ].depth, t.at );
	t.emissions [ t.emit ].cleanups.cut ( t.emissions [ t.emit ].tries [ index ].depth );
	t.emissions [ t.emit ].tries [ index ].done = true;
	lower_jump ( t, after );

	if ( !read_is ( t, KEYWORD_CATCH ) )
		read_problem ( t, t.at, "try needs a catch after its block" );

	while ( read_take ( t, KEYWORD_CATCH ) ) {

		bool everything = read_mark ( t, "(" ) && read_mark ( t, "...", 1 );

		tries_catch ( t, index, after, passes_on );

		if ( everything && read_is ( t, KEYWORD_CATCH ) )
			read_problem ( t, t.at, "catch ( ... ) takes everything, so it comes last" );

	}

	lower_enter ( t, after );

}

void code::tries_catch ( translation& t, int32_t index, int32_t after, bool passes_on ) {

	int32_t saved = t.current;
	int32_t place = t.at + 1;
	try_handler made;
	declarator named;
	int32_t type = 0;

	if ( !read_expect ( t, "(" ) )
		return;

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	if ( read_take_mark ( t, "..." ) ) {

		made.flags = IR_CATCH_ANY;

	} else {

		specifiers given;

		if ( !declarations_specifiers ( t, given ) || given.type == 0 || !declarations_declarator ( t, given.type, named, true ) ) {

			read_problem ( t, place, "catch needs a type or ..." );
			read_skip_statement ( t );
			t.current = saved;

			return;

		}

		type = declarations_parameter_type ( t, declarations_full_type ( t, named ) );
		int32_t caught = tries_caught_type ( t, type, made.flags );

		if ( types_kind ( t.types, type ) == type_kind::RVALUE )
			read_problem ( t, place, "catch cannot take an rvalue reference" );
		else if ( types_is_record ( t.types, caught ) )
			scopes_complete ( t, caught, place );

		made.symbol = lower_live ( t ) ? rtti_descriptor ( t, caught ) : -1;

	}

	read_expect ( t, ")" );

	if ( t.exceptions && lower_live ( t ) ) {

		cleanup_entry held;

		made.block = lower_block ( t );
		made.choice = ++t.emissions [ t.emit ].choices;
		t.emissions [ t.emit ].tries [ index ].handlers.push ( made );
		held.address = lower_slot ( t, SUPPORT_CATCH_SIZE, 8 );
		held.kind = cleanup_kind::CAUGHT;
		held.scope = t.current;
		lower_enter ( t, made.block );

		int32_t object = support_call ( t, SUPPORT_CATCH, held.address, pads_slot ( t ) );

		t.emissions [ t.emit ].cleanups.push ( held );
		tries_name ( t, named.name, type, object, place );

	} else {

		tries_name ( t, named.name, type, -1, place );

	}

	statements_block ( t );

	if ( passes_on && lower_open ( t ) )
		tries_raise ( t, SUPPORT_THROW, lower_constant ( t, ir_type::I64, 0 ), lower_constant ( t, ir_type::I64, 0 ) );

	cleanup_leave_scope ( t, t.current, true, t.at );
	t.current = saved;
	lower_jump ( t, after );

}

int32_t code::tries_caught_type ( translation& t, int32_t type, int32_t& flags ) {

	bool reference = types_is_reference ( t.types, type );
	int32_t referred = types_referred ( t.types, type );
	uint8_t qualifiers = types_qualifiers ( t.types, referred );
	int32_t caught = types_unqualified ( t.types, referred );

	if ( types_is_pointer ( t.types, caught ) ) {

		int32_t pointee = types_at ( t.types, caught ).base;

		qualifiers = types_qualifiers ( t.types, pointee );
		caught = types_pointer ( t.types, types_unqualified ( t.types, pointee ) );

	}

	flags = ( reference ? IR_CATCH_REFERENCE : 0 ) | ( qualifiers & TYPES_CONST ? IR_CATCH_CONST : 0 ) | ( qualifiers & TYPES_VOLATILE ? IR_CATCH_VOLATILE : 0 );

	return caught;

}

void code::tries_name ( translation& t, int32_t name, int32_t type, int32_t object, int32_t place ) {

	operand value;

	if ( name < 0 )
		return;

	value.kind = operand_kind::ADDRESS;
	value.lvalue = true;
	value.type = types_referred ( t.types, type );
	value.value = object;
	value.place = place;

	if ( types_is_reference ( t.types, type ) )
		statements_bind_reference ( t, name, type, value, place );
	else
		statements_adopt ( t, name, type, value, place );

}

code::operand code::tries_throw ( translation& t ) {

	int32_t place = t.at++;
	operand made;
	int32_t object = -1;
	int32_t info = -1;

	made.type = types_builtin ( type_kind::VOID );
	made.place = place;
	made.thrown = true;
	t.throws = t.throws || t.asks_throws;

	if ( !t.exceptions ) {

		read_problem ( t, place, "throw needs the option -fexceptions" );

		return expressions_bad ( );

	}

	if ( !read_mark ( t, ";" ) && !read_mark ( t, ")" ) && !read_mark ( t, "," ) && !read_mark ( t, ":" ) ) {

		operand value = expressions_assignment ( t );

		if ( expressions_is_bad ( value ) )
			return value;

		int32_t type = types_unqualified ( t.types, lists_decayed ( t, value ) );
		init_place at;

		if ( types_kind ( t.types, type ) == type_kind::VOID || ( types_is_record ( t.types, type ) && !scopes_complete ( t, type, place ) ) ) {

			read_problem ( t, place, "throw needs a value of a complete type" );

			return expressions_bad ( );

		}

		at.address = lower_slot ( t, scopes_size ( t, type ), scopes_align ( t, type ) );
		initialize_from ( t, at, type, value, place );

		if ( lower_live ( t ) ) {

			object = at.address;
			info = lower_symbol ( t, thrown_info ( t, type, place ) );

		}

	}

	if ( !lower_live ( t ) )
		return made;

	if ( object < 0 )
		object = info = lower_constant ( t, ir_type::I64, 0 );

	tries_raise ( t, SUPPORT_THROW, object, info );

	return made;

}

void code::tries_raise ( translation& t, const char* name, int32_t first, int32_t second ) {

	pads_guard ( t, support_call ( t, name, first, second ) );
	lower_add ( t, ir_op::TRAP, ir_type::NONE );

}