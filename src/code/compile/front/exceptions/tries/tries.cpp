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
#include "code/compile/front/system_layout/images/images.h"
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
	else if ( t.emissions [ t.emit ].has_guards )
		read_problem ( t, place, "try and __try cannot stand in one function" );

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
	bool linux = t.module.system == os::system_kind::LINUX;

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

		if ( lower_live ( t ) )
			made.symbol = linux ? support_held ( t, rtti_descriptor ( t, type ) ) : rtti_descriptor ( t, caught );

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

		bool copies = linux && types_is_record ( t.types, type ) && initialize_copy_nontrivial ( t, type );
		int32_t object = support_call ( t, copies ? SUPPORT_CATCH_HELD : SUPPORT_CATCH, held.address, pads_slot ( t ) );

		if ( linux && types_is_pointer ( t.types, types_referred ( t.types, type ) ) )
			object = tries_pointer ( t, type, object );

		t.emissions [ t.emit ].cleanups.push ( held );

		bool unwinding = t.emissions [ t.emit ].unwinding;

		t.emissions [ t.emit ].unwinding = unwinding || copies;
		tries_name ( t, named.name, type, object, place );
		t.emissions [ t.emit ].unwinding = unwinding;

		if ( copies )
			support_call ( t, SUPPORT_CATCH, held.address, pads_slot ( t ) );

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

int32_t code::tries_pointer ( translation& t, int32_t type, int32_t pointer ) {

	int32_t pointee = types_at ( t.types, types_referred ( t.types, type ) ).base;

	if ( types_is_reference ( t.types, type ) && !types_is_record ( t.types, pointee ) )
		return lower_offset ( t, lower_load ( t, ir_type::I64, pads_slot ( t ) ), SUPPORT_THROWN_HEADER );

	int32_t slot = lower_slot ( t, 8, 8 );

	lower_store ( t, slot, pointer );

	return slot;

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

	if ( name < 0 && !( types_is_record ( t.types, type ) && ( initialize_copy_nontrivial ( t, type ) || cleanup_needed ( t, type ) ) ) )
		return;

	if ( name < 0 )
		name = names_intern ( t.names, "(caught)" );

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

		thrown_room room = tries_room ( t );
		operand value = expressions_assignment ( t );
		int32_t type = expressions_is_bad ( value ) ? 0 : types_unqualified ( t.types, lists_decayed ( t, value ) );

		if ( type == 0 ) {

			cleanup_let_go ( t, room.depth );

			return value;

		}

		if ( types_kind ( t.types, type ) == type_kind::VOID || ( types_is_record ( t.types, type ) && !scopes_complete ( t, type, place ) ) ) {

			read_problem ( t, place, "throw needs a value of a complete type" );
			cleanup_let_go ( t, room.depth );

			return expressions_bad ( );

		}

		if ( t.module.system == os::system_kind::LINUX ) {

			tries_launch ( t, room, type, value, place );

			return made;

		}

		init_place at;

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

code::thrown_room code::tries_room ( translation& t ) {

	thrown_room made;
	cleanup_entry held;

	made.depth = cleanup_depth ( t );

	if ( t.module.system == os::system_kind::WINDOWS || !lower_live ( t ) )
		return made;

	made.size = lower_constant ( t, ir_type::I64, 0 );
	made.object = lower_call ( t, ir_type::I64, -1, images_outside ( t, SUPPORT_ALLOCATE, ir_symbol_kind::FUNCTION ), &made.size, 1 );
	held.address = made.object;
	held.kind = cleanup_kind::UNTHROWN;
	held.scope = t.current;
	held.only_thrown = true;
	t.emissions [ t.emit ].cleanups.push ( held );

	return made;

}

void code::tries_launch ( translation& t, const thrown_room& room, int32_t type, const operand& value, int32_t place ) {

	init_place at;

	at.address = room.object;
	initialize_from ( t, at, type, value, place );
	cleanup_let_go ( t, room.depth );

	if ( !lower_live ( t ) )
		return;

	lower_function ( t )->values [ room.size ].number = scopes_size ( t, type );

	int32_t destroy = cleanup_needed ( t, type ) ? lower_symbol ( t, thrown_function ( t, type, function_made::THROWN_DESTROY, place ) ) : lower_constant ( t, ir_type::I64, 0 );
	int32_t values [ 3 ] = { at.address, lower_symbol ( t, rtti_descriptor ( t, type ) ), destroy };

	pads_guard ( t, lower_call ( t, ir_type::NONE, -1, images_outside ( t, SUPPORT_RAISE, ir_symbol_kind::FUNCTION ), values, 3 ) );
	lower_add ( t, ir_op::TRAP, ir_type::NONE );

}

void code::tries_raise ( translation& t, const char* name, int32_t first, int32_t second ) {

	pads_guard ( t, support_call ( t, name, first, second ) );
	lower_add ( t, ir_op::TRAP, ir_type::NONE );

}